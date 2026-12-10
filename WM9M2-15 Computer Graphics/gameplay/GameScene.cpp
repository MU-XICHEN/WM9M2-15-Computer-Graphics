#include <numbers>
#include <vector>

#include "CelestialBody.h"
#include "Player.h"
#include "pipeline/Shader.h"
#include "render/Camera.h"

#include "GameScene.h"
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/ShaderManager.h"

class GameSceneImpl
{
    friend class GameScene;

public:
    bool init(int width, int height)
    {

        if (!initBodies())
            return false;

        if (!initPipeline())
            return false;

        initPlayerAndCamera(width, height);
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

        // emissive objects.
        Alder::g_pso_manager.bind("CelestialEmissive");
        for (const auto &body : bodies_)
        {
            if (!body.emissive)
                continue;

            const Matrix world = Matrix::translation(body.position);
            vs_shader_->updateConstant("world", &world);
            vs_shader_->updateConstant("viewProj", &viewProj_);
            vs_shader_->apply(CB_VS_SLOT_INDEX);

            emissive_ps_shader_->updateConstant("colour", body.colour.v);
            emissive_ps_shader_->apply(CB_PS_SLOT_INDEX);

            // apply advances each shader's constant buffer ring for the next body.
            body.mesh.draw();
        }

        //  non-emissive objects.
        Alder::g_pso_manager.bind("CelestialLit");
        for (const auto &body : bodies_)
        {
            if (body.emissive)
                continue;

            const Matrix world = Matrix::translation(body.position);
            vs_shader_->updateConstant("world", &world);
            vs_shader_->updateConstant("viewProj", &viewProj_);
            vs_shader_->apply(CB_VS_SLOT_INDEX);

            // approximate sunlight with a constant direction across each sphere.
            const Vec4 lightDir((bodies_[0].position - body.position).normalize(), 0.0f);
            const Vec4 lightColor(3.0f, 2.85f, 2.7f, 0.0f);
            const Vec4 ambient(0.3f, 0.3f, 0.3f, 0.0f);
            lit_ps_shader_->updateConstant("rho", body.colour.v);
            lit_ps_shader_->updateConstant("lightDir", lightDir.v);
            lit_ps_shader_->updateConstant("lightColor", lightColor.v);
            lit_ps_shader_->updateConstant("ambient", ambient.v);
            lit_ps_shader_->apply(CB_PS_SLOT_INDEX);

            // apply advances each shader's constant buffer ring for the next body.
            body.mesh.draw();
        }
    }
    bool initBodies()
    {
        const Vec3 sunPosition(0.0f, 0.0f, 0.0f);
        const Vec3 earthPosition(900.0f, 0.0f, 0.0f);

        const int bodyCount = 3;
        bodies_.resize(bodyCount);

        const Vec3 moonPosition = earthPosition + Vec3(-156.0f, 0.0f, 208.0f);
        bodies_[0] = {"Sun", 120.0f, sunPosition, Vec4(1.0f, 0.55f, 0.08f, 1.0f), true};
        bodies_[1] = {"Earth", 45.0f, earthPosition, Vec4(0.08f, 0.35f, 0.8f, 1.0f)};
        bodies_[2] = {"Moon", 15.0f, moonPosition, Vec4(0.6f, 0.6f, 0.65f, 1.0f)};

        for (auto &body : bodies_)
        {
            if (!body.mesh.init(body.radius, 64, 96))
                return false;
        }
        return true;
    }

    bool initPipeline()
    {
        // reuse the existing vertex shader and static vertex layout for both materials.
        vs_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Vertex, "basic_cube_vs.txt", "resources/shaders/");
        emissive_ps_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Pixel, "emissive_ps.txt", "resources/shaders/");
        lit_ps_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Pixel, "basic_cube_ps.txt", "resources/shaders/");
        if (!vs_shader_ || !emissive_ps_shader_ || !lit_ps_shader_)
            return false;

        Alder::g_pso_manager.createPSO("CelestialEmissive", vs_shader_->bytecode(), emissive_ps_shader_->bytecode(), bodies_[0].mesh.inputLayout());
        Alder::g_pso_manager.createPSO("CelestialLit", vs_shader_->bytecode(), lit_ps_shader_->bytecode(), bodies_[0].mesh.inputLayout());
        Alder::g_pipeline.setClearColor(0.01f, 0.01f, 0.02f, 1.0f);
        return true;
    }

    void initPlayerAndCamera(int width, int height)
    {
        // start at the top of earth facing the sun (-x).
        player_.init(bodies_[1], kWorldUp, -kWorldRight);
        camera_.setPose(player_.eyePosition(), player_.viewForward(), player_.up());

        const float fov = 75.0f * std::numbers::pi_v<float> / 180.0f;
        camera_.setProjection(fov, static_cast<float>(width) / height, 0.1f, 5000.0f);
        viewProj_ = camera_.viewProjMatrix();
    }

private:
    std::vector<CelestialBody> bodies_;
    Player player_;
    Alder::Shader *vs_shader_ = nullptr;
    Alder::Shader *emissive_ps_shader_ = nullptr;
    Alder::Shader *lit_ps_shader_ = nullptr;
    Alder::Camera camera_;
    Matrix viewProj_;
};

GameScene::GameScene() { impl_ = std::make_unique<GameSceneImpl>(); }

GameScene::~GameScene() = default;

bool GameScene::init(int width, int height) { return impl_->init(width, height); }

void GameScene::update(float dt) { impl_->update(dt); }

void GameScene::draw() const { impl_->draw(); }
