#pragma once

#include <GEHeader/GE_Math.h>

#include "Cube.h"
#include "pipeline/Shader.h"

class Texture;

class GameScene
{
public:
    bool init(int width, int height);
    void draw() const;

private:
    Cube cube_;
    Shader *vs_shader_ = nullptr;
    Shader *ps_shader_ = nullptr;
    const Texture *cubeTexture_ = nullptr;
    Matrix world_;
    Matrix viewProj_;
    Vec3 cameraPos_;
};
