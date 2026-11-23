#pragma once
#include <vector>
#include <GEHeader/GE_Math.h>

namespace GamesEngineeringBase
{
    class Window;
}
class Screen;

namespace GE
{
    enum class GEMModel
    {
        Cube,
        Bunny
    };

    struct Fragment
    {
        Vec4 worldPosition;
        float depth;
        Vec2 screenPosition;
        Vec2 uv;
        Vec3 normal;
        Colour colour;
    };

    struct GEMRenderVertex
    {
        Vec4 position;
        Vec3 normal;
        Vec2 uv;
        Vec4 worldPosition;
    };

    std::vector<GEMRenderVertex> loadGEMVertices(GEMModel model);

    void renderGEMCore(GamesEngineeringBase::Window &canvas,
                       const Screen &screen,
                       float dt,
                       const std::vector<GEMRenderVertex> &modelVertices);
}
