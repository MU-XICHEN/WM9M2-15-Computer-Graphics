#pragma once

#include <GEHeader/GE_Math.h>

#include "Cube.h"
#include "pipeline/Shader.h"

class GameScene
{
public:
    bool init(int width, int height);
    void draw();

private:
    Cube cube_;
    Shader *vs_shader_ = nullptr;
    Shader *ps_shader_ = nullptr;
    Matrix world_;
    Matrix viewProj_;
    Colour rho_ = Colour(0.12f, 0.14f, 0.18f, 1.0f);
    Vec4 lightDir_ = Vec4(0.45f, 0.85f, -0.35f, 0.0f);
    Colour lightColor_ = Colour(1.5f, 1.5f, 1.5f, 1.0f);
    Colour ambient_ = Colour(0.25f, 0.25f, 0.25f, 1.0f);
};
