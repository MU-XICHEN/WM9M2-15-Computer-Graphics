#pragma once
#include <vector>
#include "GE_Math.h"

namespace GamesEngineeringBase
{
    class Window;
}
class Screen;

namespace GE::practices
{
    enum class GEMModel
    {
        Cube,
        Bunny
    };

    struct GEMRenderVertex
    {
        Vec4 position;
        Vec4 normal;
        Vec2 uv;
    };

    std::vector<GEMRenderVertex> loadGEMVertices(GEMModel model);

    void renderGEMCube(GamesEngineeringBase::Window &canvas,
                       const Screen &screen,
                       float dt,
                       const std::vector<GEMRenderVertex> &vertexList);
    void renderGEMBunny(GamesEngineeringBase::Window &canvas,
                        const Screen &screen,
                        float dt,
                        const std::vector<GEMRenderVertex> &vertexList);
}
