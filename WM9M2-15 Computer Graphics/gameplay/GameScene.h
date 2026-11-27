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
    Colour color_ = Colour(0.035f, 0.04f, 0.05f, 1.0f);
};
