#include "GameScene.h"
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/ShaderManager.h"

bool GameScene::init(int width, int height)
{
    vs_shader_ = g_shader_manager.load(ShaderType::Vertex, "basic_cube_vs.txt", "resources/shaders/");
    ps_shader_ = g_shader_manager.load(ShaderType::Pixel, "basic_cube_ps.txt", "resources/shaders/");
    if (!vs_shader_ || !ps_shader_)
        return false;

    if (!cube_.init())
        return false;

    g_pso_manager.createPSO("BasicCube", vs_shader_->bytecode(), ps_shader_->bytecode(), cube_.inputLayout());

    Vec4 cameraPos = Vec4(0.0f, 1.85f, 1.2f, 1.0f);
    Vec4 cubePos = Vec4(0.0f, 0.5f, 5.5f, 1.0f);
    Vec4 up = Vec4(0.0f, 1.0f, 0.0f, 0.0f);
    // view matrix
    const Matrix view = Matrix::lookAt(cameraPos, cubePos, up);

    // projection matrix
    const float fov = 52.0f * std::numbers::pi_v<float> / 180.0f;
    const Matrix projection = Matrix::createProjectiveMatrix(fov, static_cast<float>(width) / height, 0.1f, 10.0f);

    // view-projection matrix
    viewProj_ = projection * view;

    // world matrix: rotate, then translate.
    world_ = Matrix::translation(Vec3(cubePos.x, cubePos.y, cubePos.z)) * Matrix::rotationY(0.4f);

    g_pipeline.setClearColor(0.84f, 0.87f, 0.91f, 1.0f);
    return true;
}

void GameScene::draw()
{
    g_pipeline.beginRenderPass();
    g_pso_manager.bind("BasicCube");

    vs_shader_->updateConstant("world", &world_);
    vs_shader_->updateConstant("viewProj", &viewProj_);
    vs_shader_->apply(slotIndex(ShaderType::Vertex));

    ps_shader_->updateConstant("rho", &rho_);
    ps_shader_->updateConstant("lightDir", &lightDir_);
    ps_shader_->updateConstant("lightColor", &lightColor_);
    ps_shader_->updateConstant("ambient", &ambient_);
    ps_shader_->apply(slotIndex(ShaderType::Pixel));
    cube_.draw();
}
