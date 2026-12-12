#include <algorithm>
#include <cstddef>
#include <utility>

#include "SceneRenderer.h"
#include "CelestialBody.h"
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

    void setEmissive(const RenderItem &item, const Matrix &, const FrameParams &)
    {
        item.material->ps->updateConstant("colour", item.tint.v);
    }

    void setLighting(const RenderItem &item, const Matrix &world, const FrameParams &frame)
    {
        // approximate sunlight with a constant direction across each mesh.
        const Vec3 lightDir = (frame.sunPos - world.mulPoint(Vec3())).normalize();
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

    void setNormalLighting(const RenderItem &item, const Matrix &world, const FrameParams &frame)
    {
        setLighting(item, world, frame);
        auto &ps = *item.material->ps;
        ps.updateTexturePS("normalTex", item.normal->heapOffset());
    }

    void setGrassWind(const RenderItem &item, const Matrix &world, const FrameParams &frame)
    {
        const float swayAmp = 0.18f;
        const float swaySpeed = 2.0f;
        const Vec2 windDir(0.8f, 0.6f);

        auto &vs = *item.material->vs;
        vs.updateConstant("time", &frame.time);
        vs.updateConstant("swayAmp", &swayAmp);
        vs.updateConstant("swaySpeed", &swaySpeed);
        vs.updateConstant("swayPhase", &item.phase);
        vs.updateConstant("windDir", windDir.v);
        setLighting(item, world, frame);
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
        const Matrix world = item.body ? Matrix::translation(item.body->position) : item.world;
        vs->updateConstant("world", &world);
        vs->updateConstant("viewProj", &frame.viewProj);
        setParams(item, world, frame);
    }

    // apply advances each shader's constant buffer ring for the next item.
    vs->apply(CB_VS_SLOT_INDEX);
    ps->apply(CB_PS_SLOT_INDEX);
}

SceneRenderer::SceneRenderer()
    : emissive_{RenderStage::Emissive, "CelestialEmissive", "lit_textured_vs.txt", "emissive_ps.txt", setEmissive},
      opaque_{RenderStage::Opaque, "OpaqueLit", "lit_textured_vs.txt", "lit_textured_ps.txt", setLighting},
      normalMapped_{RenderStage::Opaque, "OpaqueNormal", "lit_normal_vs.txt", "lit_normal_ps.txt", setNormalLighting},
      grass_{RenderStage::AlphaTest, "AlphaTest", "grass_wind_vs.txt", "alpha_test_ps.txt", setGrassWind},
      skybox_{RenderStage::Skybox, "Skybox", "skybox_vs.txt", "skybox_ps.txt", nullptr, {skyboxElements, 2}, {D3D12_CULL_MODE_NONE, D3D12_COMPARISON_FUNC_LESS_EQUAL, false}}
{
}

bool SceneRenderer::addBody(const CelestialBody &body, const LevelLoader::LevelBodyDesc &desc)
{
    RenderItem item{body.emissive ? &emissive_ : &opaque_};
    item.body = &body;
    item.tint = Vec4(desc.colour, 1);

    Alder::Sphere sphere;
    if (!sphere.init(body.radius, 64, 96) || !addTexturedMesh(item.mesh, sphere.mesh(), desc.texturePath))
        return false;

    if (!body.emissive && !desc.normalPath.empty())
    {
        item.normal = Alder::g_texture_manager.load(desc.normalPath);
        if (!item.normal)
            return false;
        item.material = &normalMapped_;
    }

    items_.push_back(std::move(item));
    return true;
}

bool SceneRenderer::addObject(const LevelLoader::LevelObjectDesc &desc, const CelestialBody *body)
{
    using Type = LevelLoader::LevelObjectType;
    RenderItem item{&opaque_};
    bool loaded = false;

    // select geometry and material once, while reading the level.
    switch (desc.type)
    {
    case Type::Grass:
    {
        item.material = &grass_;
        item.phase = nextGrassPhase_++;
        if (!planeMesh_.vertexBuffer)
        {
            Alder::Plane plane;
            plane.init(1, 1);
            planeMesh_ = plane.mesh();
        }
        loaded = addTexturedMesh(item.mesh, planeMesh_, desc.texturePath);
        break;
    }
    case Type::StaticMesh:
    {
        // copies share the uploaded buffers, while texture overrides keep their own entries.
        const auto key = std::make_pair(desc.modelPath, desc.texturePath);
        const auto cached = staticMeshes_.find(key);
        if (cached != staticMeshes_.end())
        {
            item.mesh = cached->second;
            loaded = true;
        }
        else
        {
            // cache
            loaded = item.mesh.load(desc.modelPath, desc.texturePath);
            if (loaded)
                staticMeshes_.emplace(key, item.mesh);
        }
        break;
    }
    }

    if (!loaded)
        return false;

    // all surface objects use yaw around their local radial up.
    item.world = body ? desc.surfaceWorldMatrix(*body) : desc.worldMatrix();
    items_.push_back(std::move(item));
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

bool SceneRenderer::init()
{
    std::sort(items_.begin(), items_.end(),
              [](const RenderItem &a,
                 const RenderItem &b)
              { return a.material->stage < b.material->stage; });

    for (const auto &item : items_)
    {
        if (!item.material->init())
            return false;
    }
    return true;
}

void SceneRenderer::draw(const FrameParams &frame) const
{
    Alder::g_pipeline.beginRenderPass();
    const Material *bound = nullptr;
    for (const auto &item : items_)
    {
        if (item.material != bound)
        {
            bound = item.material;
            Alder::g_pso_manager.bind(bound->psoName);
        }
        bound->apply(item, frame);
        item.mesh.draw(*bound->ps);
    }
}
