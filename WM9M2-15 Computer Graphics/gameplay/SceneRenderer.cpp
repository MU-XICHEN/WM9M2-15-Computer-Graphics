#include <algorithm>
#include <cstddef>
#include <utility>

#include "SceneRenderer.h"
#include "model/ProceduralGeometry.h"
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/ShaderManager.h"
#include "texture/TextureManager.h"

namespace
{
    // the skybox reads only position and uv from the static vertex.
    const D3D12_INPUT_ELEMENT_DESC skyboxElements[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Alder::STATIC_VERTEX, pos),
         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Alder::STATIC_VERTEX, tu),
         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}};

    bool addTexturedMesh(Alder::StaticMesh &model, const Alder::Mesh &mesh, const std::string &path)
    {
        const Alder::Texture *albedo = Alder::g_texture_manager.load(path);
        if (!albedo)
            return false;

        model.addSubmesh(mesh, albedo);
        return true;
    }

    void setColour(const RenderItem &item, const FrameParams &)
    {
        item.material->ps->updateConstant("colour", item.tint.v);
    }

    void setLighting(const RenderItem &item, const FrameParams &frame)
    {
        // approximate sunlight with one direction per mesh or instance batch.
        const Vec3 lightDir = (frame.sunPos - item.origin).normalize();
        const Vec3 lightColor(3.0f, 2.85f, 2.7f);
        const Vec3 ambient(0.45f, 0.45f, 0.45f);
        const float specularStrength = 0.12f;
        const float specularPower = 32.0f;

        auto &ps = *item.material->ps;
        ps.updateConstant("tint", item.tint.v);
        ps.updateConstant("lightDir", lightDir.v);
        ps.updateConstant("lightColor", lightColor.v);
        ps.updateConstant("ambient", ambient.v);
        ps.updateConstant("cameraPos", frame.eye.v);
        ps.updateConstant("specularStrength", &specularStrength);
        ps.updateConstant("specularPower", &specularPower);
    }

    void setNormalLighting(const RenderItem &item, const FrameParams &frame)
    {
        setLighting(item, frame);
        auto &ps = *item.material->ps;
        ps.updateTexturePS("normalTex", item.normal->heapOffset());
    }

    void setGrassWind(const RenderItem &item, const FrameParams &frame)
    {
        const float swayAmp = 0.18f;
        const float swaySpeed = 2.0f;
        const Vec2 windDir(0.8f, 0.6f);

        auto &vs = *item.material->vs;
        vs.updateConstant("time", &frame.time);
        vs.updateConstant("swayAmp", &swayAmp);
        vs.updateConstant("swaySpeed", &swaySpeed);
        vs.updateConstant("windDir", windDir.v);
        setLighting(item, frame);
    }
}

bool Material::init()
{
    if (vs && ps)
        return true;

    vs = Alder::g_shader_manager.load(Alder::ShaderType::Vertex, vsFile, "resources/shaders/");
    ps = Alder::g_shader_manager.load(Alder::ShaderType::Pixel, psFile, "resources/shaders/");
    if (!vs || !ps)
        return false;

    Alder::g_pso_manager.createPSO(psoName, vs->bytecode(), ps->bytecode(), layout, psoState);
    return true;
}

void Material::apply(const RenderItem &item, const FrameParams &frame) const
{
    if (stage == RenderStage::Skybox)
        vs->updateConstant("skyViewProj", &frame.skyViewProj);
    else
    {
        // send per-object transforms and material constants.
        if (item.character)
        {
            vs->updateConstant("world", &item.character->world());
            vs->updateConstant("bones", item.character->boneMatrices());
        }
        else if (!item.mesh.isInstanced())
        {
            const Matrix world = Matrix::translation(item.origin);
            vs->updateConstant("world", &world);
        }
        vs->updateConstant("viewProj", &frame.viewProj);
        setParams(item, frame);
    }

    // apply advances each shader's constant buffer ring for the next item.
    vs->apply(CB_VS_SLOT_INDEX);
    ps->apply(CB_PS_SLOT_INDEX);
}

SceneRenderer::SceneRenderer()
    : emissive_{RenderStage::Emissive, "CelestialEmissive", "lit_textured_vs.txt", "emissive_ps.txt", setColour},
      opaque_{RenderStage::Opaque, "OpaqueLit", "lit_textured_vs.txt", "lit_textured_ps.txt", setLighting},
      instancedOpaque_{RenderStage::Opaque, "InstancedOpaque", "lit_instanced_vs.txt", "lit_textured_ps.txt",
                       setLighting, Alder::VertexLayoutCache::getInstancedLayout()},
      animated_{RenderStage::Opaque, "AnimatedOpaque", "lit_animated_vs.txt", "lit_textured_ps.txt",
                setLighting, Alder::VertexLayoutCache::getAnimatedLayout()},
      normalMapped_{RenderStage::Opaque, "OpaqueNormal", "lit_normal_vs.txt", "lit_normal_ps.txt", setNormalLighting},
      grass_{RenderStage::AlphaTest, "AlphaTest", "grass_wind_vs.txt", "alpha_test_ps.txt",
             setGrassWind, Alder::VertexLayoutCache::getInstancedLayout()},
      skybox_{RenderStage::Skybox, "Skybox", "skybox_vs.txt", "skybox_ps.txt", nullptr, {skyboxElements, 2}, {D3D12_CULL_MODE_NONE, D3D12_COMPARISON_FUNC_LESS_EQUAL, false}},
      collisionBoxes_{RenderStage::CollisionBoxes, "CollisionBoxes", "lit_instanced_vs.txt", "solid_colour_ps.txt", setColour, Alder::VertexLayoutCache::getInstancedLayout(), {D3D12_CULL_MODE_BACK, D3D12_COMPARISON_FUNC_LESS, false, Alder::BlendMode::Alpha}}
{
}

bool SceneRenderer::addBody(const LevelLoader::LevelBodyDesc &desc)
{
    RenderItem item{desc.emissive ? &emissive_ : &opaque_};
    item.origin = desc.position;
    item.tint = Vec4(desc.colour, 1);

    // build sphere mesh and load base texture.
    Alder::Sphere sphere;
    if (!sphere.init(desc.radius, 64, 96) || !addTexturedMesh(item.mesh, sphere.mesh(), desc.texturePath))
        return false;

    // load normal map for non-emissive bodies if provided.
    if (!desc.emissive && !desc.normalPath.empty())
    {
        item.normal = Alder::g_texture_manager.load(desc.normalPath);
        if (!item.normal)
            return false;
        item.material = &normalMapped_;
    }

    items_.push_back(std::move(item));
    return true;
}

void SceneRenderer::setObjectSurface(const Vec3 &center, float radius)
{
    surfaceCenter_ = center;
    surfaceRadius_ = radius;
}

bool SceneRenderer::addCharacter(const LevelLoader::LevelObjectDesc &desc, const Matrix &world, Alder::OBB &worldBounds)
{
    RenderItem item{&animated_};
    item.character = std::make_unique<AnimatedCharacter>();
    if (!item.character->init(desc.modelPath, desc.texturePath, world))
        return false;

    if (desc.hasCollider)
        worldBounds = Alder::OBB::fromBounds(item.character->localBounds(), world);
    item.origin = world.mulPoint(Vec3());
    items_.push_back(std::move(item));
    return true;
}

SceneRenderer::InstanceBatch *SceneRenderer::findOrCreateBatch(const LevelLoader::LevelObjectDesc &desc, Material *material)
{
    // share geometry and lighting among matching surface objects.
    for (auto &batch : batches_)
    {
        if (batch.item.material == material &&
            batch.modelPath == desc.modelPath && batch.texturePath == desc.texturePath)
            return &batch;
    }

    // create a new batch and load its geometry.
    RenderItem item{material};
    item.origin = surfaceCenter_;
    if (desc.type == LevelLoader::LevelObjectType::Grass)
    {
        if (!planeMesh_.vertexBuffer)
        {
            Alder::Plane plane;
            plane.init(1, 1);
            planeMesh_ = plane.mesh();
        }
        if (!addTexturedMesh(item.mesh, planeMesh_, desc.texturePath))
            return nullptr;
    }
    else if (!item.mesh.load(desc.modelPath, desc.texturePath))
        return nullptr;

    batches_.push_back({std::move(item), desc.modelPath, desc.texturePath, {}});
    return &batches_.back();
}

bool SceneRenderer::addObject(const LevelLoader::LevelObjectDesc &desc, Alder::OBB &worldBounds)
{
    using Type = LevelLoader::LevelObjectType;
    // all surface objects use yaw around their local radial up.
    const Matrix world = desc.surfaceWorldMatrix(surfaceCenter_, surfaceRadius_);
    if (desc.type == Type::Character)
        return addCharacter(desc, world, worldBounds);

    if (desc.type != Type::Grass && desc.type != Type::StaticMesh)
        return false;

    // batch grass and static meshes as instances.
    const bool isGrass = desc.type == Type::Grass;
    // the procedural grass plane has no model bounds.
    if (isGrass && desc.hasCollider)
        return false;

    Material *material = isGrass ? &grass_ : &instancedOpaque_;
    InstanceBatch *batch = findOrCreateBatch(desc, material);
    if (!batch)
        return false;

    if (desc.hasCollider)
        worldBounds = Alder::OBB::fromBounds(batch->item.mesh.localBounds(), world);
    batch->instances.push_back({world, isGrass ? nextGrassPhase_++ : 0.0f});
    return true;
}

bool SceneRenderer::addSkybox(const std::string &path)
{
    RenderItem item{&skybox_};
    Alder::Sphere sphere;
    if (!sphere.init(1.0f, 32, 48) || !addTexturedMesh(item.mesh, sphere.mesh(), path))
        return false;

    items_.push_back(std::move(item));
    return true;
}

bool SceneRenderer::addCollisionBoxes(const std::vector<Alder::OBB> &bounds)
{
    if (bounds.empty())
        return true;

    Alder::Cube cube;
    if (!cube.init(1.0f, 1.0f, 1.0f))
        return false;

    // draw the unit cube using the same center, axes and size as the collider.
    std::vector<Alder::MeshInstance> instances;
    instances.reserve(bounds.size());
    for (const auto &box : bounds)
        instances.push_back({box.cubeTransform()});

    RenderItem item{&collisionBoxes_};
    item.tint = {1.0f, 0.0f, 0.0f, 0.1f};
    item.mesh.addSubmesh(cube.mesh(), nullptr);
    if (!item.mesh.setInstances(instances))
        return false;

    items_.push_back(std::move(item));
    return true;
}

bool SceneRenderer::init()
{
    // upload fixed instance data once, then draw batches alongside the other items.
    for (auto &batch : batches_)
    {
        if (!batch.item.mesh.setInstances(batch.instances))
            return false;
    }
    for (auto &batch : batches_)
        items_.push_back(std::move(batch.item));
    batches_.clear();

    // sort items by render stage.
    std::sort(items_.begin(), items_.end(),
              [](const RenderItem &a,
                 const RenderItem &b)
              { return a.material->stage < b.material->stage; });

    // init shaders and pipeline states for all used materials.
    for (const auto &item : items_)
    {
        if (!item.material->init())
            return false;
    }
    return true;
}

void SceneRenderer::updateCharacters(float dt, const Vec3 &playerPos)
{
    for (auto &item : items_)
    {
        if (item.character)
            item.character->update(dt, playerPos);
    }
}

void SceneRenderer::draw(const FrameParams &frame) const
{
    Alder::g_pipeline.beginRenderPass();
    // bind pipeline, update shader constants, and draw each item.
    const Material *bound = nullptr;
    for (const auto &item : items_)
    {
        bound = item.material;
        Alder::g_pso_manager.bind(bound->psoName);

        bound->apply(item, frame);

        if (item.character)
            item.character->draw(*bound->ps);
        else if (bound->stage == RenderStage::CollisionBoxes)
            item.mesh.draw();
        else
            item.mesh.draw(*bound->ps);
    }
}
