#pragma once

#include <array>

#include "CelestialBody.h"
#include "pipeline/Shader.h"
#include "render/Camera.h"

namespace Alder
{
    class Window;
}

class GameScene
{
public:
    bool init(int width, int height);
    void update(const Alder::Window &window, float dt);
    void draw() const;

private:
    std::array<CelestialBody, 3> bodies_;
    Alder::Shader *vs_shader_ = nullptr;
    Alder::Shader *ps_shader_ = nullptr;
    Alder::Camera camera_;
    Matrix viewProj_;
};
