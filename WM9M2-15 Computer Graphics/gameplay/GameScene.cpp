#include "GameScene.h"
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/ShaderManager.h"
#include "texture/TextureManager.h"

bool GameScene::init(int width, int height)
{

    if (!cube_.init())
        return false;
    // load shaders.
    vs_shader_ = g_shader_manager.load(ShaderType::Vertex, "textured_cube_vs.txt", "resources/shaders/");
    ps_shader_ = g_shader_manager.load(ShaderType::Pixel, "textured_cube_ps.txt", "resources/shaders/");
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
    cubeTexture_ = g_texture_manager.load("resources/models/Textures/Textures1_alb.png");
    if (!cubeTexture_)
        return false;

    g_pso_manager.createPSO("TexturedCube", vs_shader_->bytecode(), ps_shader_->bytecode(), cube_.inputLayout());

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

void GameScene::draw() const
{
    g_pipeline.beginRenderPass();
    g_pso_manager.bind("TexturedCube");

    vs_shader_->updateConstant("world", &world_);
    vs_shader_->updateConstant("viewProj", &viewProj_);
    vs_shader_->apply(CB_VS_SLOT_INDEX);

    ps_shader_->updateTexturePS("tex", cubeTexture_->heapOffset());
    cube_.draw();
}
