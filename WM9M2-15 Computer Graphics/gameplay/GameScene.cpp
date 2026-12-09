#include "GameScene.h"
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/ShaderManager.h"
#include "texture/TextureManager.h"

bool GameScene::init(int width, int height)
{

    if (!cube_.init(1.0f, 1.0f, 1.0f))
        return false;
    // load shaders.
    vs_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Vertex, "textured_cube_vs.txt", "resources/shaders/");
    ps_shader_ = Alder::g_shader_manager.load(Alder::ShaderType::Pixel, "textured_cube_ps.txt", "resources/shaders/");
    if (!vs_shader_ || !ps_shader_)
        return false;

    /**
     * load textures:
     *
     * Make sure the number of textures loaded is at least as many as the register indices used in the shader.
     * For example, if the shader uses t1, at least two textures should be loaded, because the load() function in the texture manager increments internally.
     *
     * Otherwise, if only one texture is loaded but the shader uses t1, the heapOffset in `updateTexturePS()` will be 0,
     * and the bind point will be 1, resulting in an incorrect calculation of the descriptor heap address with `heapOffset - it->second`.
     */
    cubeTexture_ = Alder::g_texture_manager.load("resources/models/Textures/Textures1_alb.png");
    if (!cubeTexture_)
        return false;

    Alder::g_pso_manager.createPSO("TexturedCube", vs_shader_->bytecode(), ps_shader_->bytecode(), cube_.inputLayout());

    // set up camera and matrices
    const Vec3 cubePos(0.0f, 0.5f, 5.5f);
    camera_.setPosition(Vec3(0.0f, 1.85f, 1.2f));
    camera_.lookAt(cubePos);
    const float fov = 52.0f * std::numbers::pi_v<float> / 180.0f;
    camera_.setProjection(fov, static_cast<float>(width) / height, 0.1f, 10.0f);

    viewProj_ = camera_.viewProjMatrix();
    cameraPos_ = camera_.position();

    // world matrix: rotate, then translate.
    world_ = Matrix::translation(cubePos) * Matrix::rotationY(0.4f);

    Alder::g_pipeline.setClearColor(0.84f, 0.87f, 0.91f, 1.0f);
    return true;
}

void GameScene::update(const Alder::Window &window, float dt)
{
    camera_.update(window, dt);
    viewProj_ = camera_.viewProjMatrix();
    cameraPos_ = camera_.position();
}

void GameScene::draw() const
{
    Alder::g_pipeline.beginRenderPass();
    Alder::g_pso_manager.bind("TexturedCube");

    vs_shader_->updateConstant("world", &world_);
    vs_shader_->updateConstant("viewProj", &viewProj_);
    vs_shader_->apply(CB_VS_SLOT_INDEX);

    // upload the world-space lighting and material values for this draw.
    const Vec3 lightDir = Vec3(-0.5f, 1.0f, -0.5f).normalize();
    const float lightIntensity = 1.0f;
    const Vec3 lightColor = Vec3(1.0f, 0.95f, 0.9f);
    const float specularStrength = 0.35f;
    const Vec3 ambient = Vec3(0.2f, 0.2f, 0.2f);
    const float specularPower = 32.0f;
    const float materialOpacity = 1.0f;

    ps_shader_->updateConstant("lightDir", lightDir.v);
    ps_shader_->updateConstant("lightIntensity", &lightIntensity);
    ps_shader_->updateConstant("lightColor", lightColor.v);
    ps_shader_->updateConstant("specularStrength", &specularStrength);
    ps_shader_->updateConstant("ambient", ambient.v);
    ps_shader_->updateConstant("specularPower", &specularPower);
    ps_shader_->updateConstant("cameraPos", cameraPos_.v);
    ps_shader_->updateConstant("materialOpacity", &materialOpacity);
    ps_shader_->apply(CB_PS_SLOT_INDEX);

    ps_shader_->updateTexturePS("tex", cubeTexture_->heapOffset());
    cube_.draw();
}
