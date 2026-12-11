#include <numbers>
#include <utility>
#include <variant>
#include <vector>

#include "CelestialBody.h"
#include "GameScene.h"
#include "LevelLoader.h"
#include "Player.h"
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/Shader.h"
#include "pipeline/ShaderManager.h"
#include "render/Camera.h"
#include "texture/TextureManager.h"

namespace
{
    using LevelObjectType = LevelLoader::LevelObjectType;
    using SceneMesh = std::variant<Alder::Plane, Alder::Cube, Alder::Sphere, Alder::StaticMesh>;

    struct SceneObject
    {
        Matrix world;
        SceneMesh mesh;
        const Alder::Texture *tex = nullptr;
        bool alphaTest = false;
    };

    const Vec4 whiteTint(1, 1, 1, 1);

    bool initMesh(const LevelLoader::LevelObjectDesc &desc, SceneObject &obj);
    void drawMesh(const SceneMesh &mesh, const Alder::Texture *tex, Alder::Shader &ps);

}

class GameSceneImpl
{
    friend class GameScene;

public:
    bool init(int width, int height)
    {
        const std::string levelPath = "resources/levels/solar_system.lvl";

        LevelLoader::LevelDesc level;
        if (!LevelLoader::load(levelPath, level))
            return false;

        if (!initBodies(level.bodies))
            return false;

        if (!initObjects(level.objects))
            return false;

        initPipeline();

        const CelestialBody *home = findBody(level.homeBody);
        if (!home)
            return false;

        initPlayerAndCamera(*home, width, height);

        return true;
    }

    void update(float dt)
    {
        player_.update(dt);
        camera_.setPose(player_.eyePosition(), player_.viewForward(), player_.up());
        viewProj_ = camera_.viewProjMatrix();
    }

    void draw() const
    {
        Alder::g_pipeline.beginRenderPass();

        // draw emissive objects.
        Alder::g_pso_manager.bind("CelestialEmissive");

        for (const auto &body : bodies_)
        {
            if (!body.emissive)
                continue;

            applyTransform(Matrix::translation(body.position));

            emissive_ps_shader_->updateConstant("colour", body.colour.v);
            emissive_ps_shader_->apply(CB_PS_SLOT_INDEX);

            emissive_ps_shader_->updateTexturePS("tex", body.albedo->heapOffset());

            // apply advances each shader's constant buffer ring for the next body.
            body.mesh.draw();
        }

        // draw non-emissive bodies.
        // non-emissive bodies and opaque scenery use the same material shader.
        Alder::g_pso_manager.bind("OpaqueLit");

        for (const auto &body : bodies_)
        {
            if (body.emissive)
                continue;

            applyLit(*lit_ps_shader_, Matrix::translation(body.position), body.colour);

            lit_ps_shader_->updateTexturePS("tex", body.albedo->heapOffset());

            // apply advances each shader's constant buffer ring for the next body.
            body.mesh.draw();
        }

        // draw opaque scenery objects.
        for (const auto &obj : objects_)
        {
            if (obj.alphaTest)
                continue;

            applyLit(*lit_ps_shader_, obj.world, whiteTint);
            drawMesh(obj.mesh, obj.tex, *lit_ps_shader_);
        }

        // draw cutout foliage against the depth written by the opaque objects.
        Alder::g_pso_manager.bind("AlphaTest");

        for (const auto &obj : objects_)
        {
            if (!obj.alphaTest)
                continue;

            applyLit(*alpha_test_ps_, obj.world, whiteTint);
            drawMesh(obj.mesh, obj.tex, *alpha_test_ps_);
        }
    }

private:
    const CelestialBody *findBody(const std::string &name) const
    {
        const CelestialBody *body = nullptr;
        for (const auto &b : bodies_)
        {
            if (b.name == name)
            {
                body = &b;
                break;
            }
        }
        return body;
    }

    bool initBodies(const std::vector<LevelLoader::LevelBodyDesc> &descs)
    {
        bodies_.reserve(descs.size());

        for (const auto &desc : descs)
        {
            auto &body = bodies_.emplace_back(desc.name, desc.radius, desc.position, Vec4(desc.colour, 1), desc.emissive);

            if (!body.mesh.init(body.radius, 64, 96))
                return false;

            body.albedo = Alder::g_texture_manager.load(desc.texturePath);
            if (!body.albedo)
                return false;

            if (body.emissive)
                sunPos_ = body.position;
        }
        return true;
    }

    bool initObjects(const std::vector<LevelLoader::LevelObjectDesc> &descs)
    {
        objects_.reserve(descs.size());

        for (const auto &desc : descs)
        {
            auto &obj = objects_.emplace_back();
            if (desc.bodyName.empty())
            {
                obj.world = desc.worldMatrix();
            }
            else
            {
                const CelestialBody *body = findBody(desc.bodyName);
                if (!body)
                    return false;
                obj.world = desc.surfaceWorldMatrix(*body);
            }

            if (desc.type == LevelObjectType::Grass)
            {
                obj.alphaTest = true;
                // stand the plane upright with v = 1 at the surface before applying the object transform.
                const Matrix upright = Matrix::translation(Vec3(0, 0.5f, 0)) *
                                       Matrix::rotationX(std::numbers::pi_v<float> * 0.5f);
                obj.world = obj.world * upright;
            }

            if (!initMesh(desc, obj))
                return false;
        }
        return true;
    }

    void initPipeline()
    {
        lit_vs_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Vertex, "lit_textured_vs.txt", "resources/shaders/");
        lit_ps_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Pixel, "lit_textured_ps.txt", "resources/shaders/");

        emissive_ps_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Pixel, "emissive_ps.txt", "resources/shaders/");

        alpha_test_ps_ = Alder::g_shader_manager.load(Alder::ShaderType::Pixel, "alpha_test_ps.txt", "resources/shaders/");

        const auto layout = Alder::VertexLayoutCache::getStaticLayout();
        Alder::g_pso_manager.createPSO("CelestialEmissive", lit_vs_shader_->bytecode(), emissive_ps_shader_->bytecode(), layout);
        Alder::g_pso_manager.createPSO("OpaqueLit", lit_vs_shader_->bytecode(), lit_ps_shader_->bytecode(), layout);
        Alder::g_pso_manager.createPSO("AlphaTest", lit_vs_shader_->bytecode(), alpha_test_ps_->bytecode(), layout);
        Alder::g_pipeline.setClearColor(0.01f, 0.01f, 0.02f, 1.0f);
    }

    void initPlayerAndCamera(const CelestialBody &home, int width, int height)
    {
        // start at the top of the home body facing -x, toward the sun in the main level.
        player_.init(home, kWorldUp, -kWorldRight);
        camera_.setPose(player_.eyePosition(), player_.viewForward(), player_.up());

        const float fov = 75.0f * std::numbers::pi_v<float> / 180.0f;
        camera_.setProjection(fov, static_cast<float>(width) / height, 0.1f, 5000.0f);
        viewProj_ = camera_.viewProjMatrix();
    }

    void applyTransform(const Matrix &world) const
    {
        lit_vs_shader_->updateConstant("world", &world);
        lit_vs_shader_->updateConstant("viewProj", &viewProj_);
        lit_vs_shader_->apply(CB_VS_SLOT_INDEX);
    }

    void applyLit(Alder::Shader &ps, const Matrix &world, const Vec4 &tint) const
    {
        applyTransform(world);

        // approximate sunlight with a constant direction across each mesh.
        const Vec3 lightDir = (sunPos_ - world.mulPoint(Vec3())).normalize();
        const Vec3 lightColor(3.0f, 2.85f, 2.7f);
        const Vec3 ambient(0.45f, 0.45f, 0.45f);
        const float specularStrength = 0.12f;
        const float specularPower = 32.0f;

        ps.updateConstant("tint", tint.v);
        ps.updateConstant("lightDir", lightDir.v);
        ps.updateConstant("lightColor", lightColor.v);
        ps.updateConstant("ambient", ambient.v);
        ps.updateConstant("cameraPos", player_.eyePosition().v);
        ps.updateConstant("specularStrength", &specularStrength);
        ps.updateConstant("specularPower", &specularPower);
        ps.apply(CB_PS_SLOT_INDEX);
    }

    std::vector<CelestialBody> bodies_;
    std::vector<SceneObject> objects_;
    Vec3 sunPos_;
    Player player_;
    Alder::Shader *emissive_ps_shader_ = nullptr;
    Alder::Shader *lit_vs_shader_ = nullptr;
    Alder::Shader *lit_ps_shader_ = nullptr;
    Alder::Shader *alpha_test_ps_ = nullptr;
    Alder::Camera camera_;
    Matrix viewProj_;
};

GameScene::GameScene() = default;
GameScene::~GameScene() = default;

bool GameScene::init(int width, int height)
{
    auto scene = std::make_unique<GameSceneImpl>();
    if (!scene->init(width, height))
        return false;
    impl_ = std::move(scene);
    return true;
}

void GameScene::update(float dt) { impl_->update(dt); }

void GameScene::draw() const { impl_->draw(); }

// helper functions.
namespace
{
    bool initMesh(const LevelLoader::LevelObjectDesc &desc, SceneObject &obj)
    {
        switch (desc.type)
        {
        case LevelObjectType::Plane:
        case LevelObjectType::Grass:
            obj.mesh.emplace<Alder::Plane>().init(1, 1);
            break;
        case LevelObjectType::Cube:
            obj.mesh.emplace<Alder::Cube>().init(1, 1, 1);
            break;
        case LevelObjectType::Sphere:
            obj.mesh.emplace<Alder::Sphere>().init(1, 32, 48);
            break;
        case LevelObjectType::StaticMesh:
            return obj.mesh.emplace<Alder::StaticMesh>().load(desc.modelPath, desc.texturePath);
        }

        obj.tex = Alder::g_texture_manager.load(desc.texturePath);
        return obj.tex != nullptr;
    }

    void drawMesh(const SceneMesh &mesh, const Alder::Texture *tex, Alder::Shader &ps)
    {
        if (const auto *staticMesh = std::get_if<Alder::StaticMesh>(&mesh))
        {
            staticMesh->draw(ps);
            return;
        }

        ps.updateTexturePS("tex", tex->heapOffset());
        if (const auto *plane = std::get_if<Alder::Plane>(&mesh))
            plane->draw();
        else if (const auto *cube = std::get_if<Alder::Cube>(&mesh))
            cube->draw();
        else if (const auto *sphere = std::get_if<Alder::Sphere>(&mesh))
            sphere->draw();
    }
}
