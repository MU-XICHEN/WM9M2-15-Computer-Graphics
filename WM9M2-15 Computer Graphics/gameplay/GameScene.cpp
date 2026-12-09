#include "GameScene.h"
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/ShaderManager.h"

#include <numbers>

bool GameScene::init(int width, int height)
{
    const Vec3 sunPosition(0.0f, 0.0f, 0.0f);
    const Vec3 earthPosition(450.0f, 0.0f, 0.0f);
    // the 3:4:5 offset places the moon 130 units from earth.
    const Vec3 moonPosition = earthPosition + Vec3(-78.0f, 0.0f, 104.0f);
    bodies_[0] = {"Sun", 120.0f, sunPosition, Vec4(1.0f, 0.55f, 0.08f, 1.0f), true};
    bodies_[1] = {"Earth", 45.0f, earthPosition, Vec4(0.08f, 0.35f, 0.8f, 1.0f)};
    bodies_[2] = {"Moon", 15.0f, moonPosition, Vec4(0.6f, 0.6f, 0.65f, 1.0f)};

    for (auto &body : bodies_)
    {
        if (!body.mesh.init(body.radius, 64, 96))
            return false;
    }

    // reuse the existing colour material and static vertex layout.
    vs_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Vertex, "basic_cube_vs.txt", "resources/shaders/");
    ps_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Pixel, "basic_cube_ps.txt", "resources/shaders/");
    if (!vs_shader_ || !ps_shader_)
        return false;

    Alder::g_pso_manager.createPSO("CelestialBody", vs_shader_->bytecode(), ps_shader_->bytecode(), bodies_[0].mesh.inputLayout());

    // start above earth with all three bodies in view.
    camera_.setPosition(earthPosition + Vec3(100.0f, 100.0f, 0.0f));
    camera_.lookAt(earthPosition + Vec3(-80.0f, 0.0f, 25.0f));
    const float fov = 80.0f * std::numbers::pi_v<float> / 180.0f;
    camera_.setProjection(fov, static_cast<float>(width) / height, 0.1f, 3000.0f);
    viewProj_ = camera_.viewProjMatrix();

    Alder::g_pipeline.setClearColor(0.01f, 0.01f, 0.02f, 1.0f);
    return true;
}

void GameScene::update(const Alder::Window &window, float dt)
{
    camera_.update(window, dt);
    viewProj_ = camera_.viewProjMatrix();
}

void GameScene::draw() const
{
    Alder::g_pipeline.beginRenderPass();
    Alder::g_pso_manager.bind("CelestialBody");

    for (const auto &body : bodies_)
    {
        const Matrix world = Matrix::translation(body.position);
        vs_shader_->updateConstant("world", &world);
        vs_shader_->updateConstant("viewProj", &viewProj_);
        vs_shader_->apply(CB_VS_SLOT_INDEX);

        // approximate sunlight with a constant direction across each sphere.
        const Vec4 lightDir = body.emissive ? Vec4(0.0f, 1.0f, 0.0f, 0.0f)
                                           : Vec4((bodies_[0].position - body.position).normalize(), 0.0f);
        const Vec4 lightColor = body.emissive ? Vec4(0.0f, 0.0f, 0.0f, 0.0f)
                                             : Vec4(3.0f, 2.85f, 2.7f, 0.0f);
        // the material divides by pi; cancel it for the sun's unlit colour.
        const float ambientLevel = body.emissive ? std::numbers::pi_v<float> : 0.3f;
        const Vec4 ambient(ambientLevel, ambientLevel, ambientLevel, 0.0f);
        ps_shader_->updateConstant("rho", body.colour.v);
        ps_shader_->updateConstant("lightDir", lightDir.v);
        ps_shader_->updateConstant("lightColor", lightColor.v);
        ps_shader_->updateConstant("ambient", ambient.v);
        ps_shader_->apply(CB_PS_SLOT_INDEX);

        // apply advances each shader's constant buffer ring for the next body.
        body.mesh.draw();
    }
}
