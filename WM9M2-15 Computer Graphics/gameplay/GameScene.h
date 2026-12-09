#pragma once

#include "Cube.h"
#include "pipeline/Shader.h"
#include "render/Camera.h"

class Texture;
class Window;

class GameScene
{
public:
    bool init(int width, int height);
    void update(const Window &window, float dt);
    void draw() const;

private:
    Cube cube_;
    Shader *vs_shader_ = nullptr;
    Shader *ps_shader_ = nullptr;
    const Texture *cubeTexture_ = nullptr;
    GE::Camera camera_;
    Matrix world_;
    Matrix viewProj_;
    Vec3 cameraPos_;
};
