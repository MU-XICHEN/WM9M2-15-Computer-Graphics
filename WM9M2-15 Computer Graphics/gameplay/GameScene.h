#pragma once

#include "model/ProceduralGeometry.h"
#include "pipeline/Shader.h"
#include "render/Camera.h"

namespace Alder
{
    class Texture;
    class Window;
}

class GameScene
{
public:
    bool init(int width, int height);
    void update(const Alder::Window &window, float dt);
    void draw() const;

private:
    Alder::Cube cube_;
    Alder::Shader *vs_shader_ = nullptr;
    Alder::Shader *ps_shader_ = nullptr;
    const Alder::Texture *cubeTexture_ = nullptr;
    Alder::Camera camera_;
    Matrix world_;
    Matrix viewProj_;
    Vec3 cameraPos_;
};
