#pragma once
#include <vector>
#include "GE_Math.h"
#include "GEMLoader.h"

namespace GamesEngineeringBase
{
    class Window;
}
class Screen;

namespace GE::practices
{
    void loadGEMVertices(
        std::vector<GEMLoader::GEMMesh> &meshes,
        std::vector<Vec4> &vertexList);
    void renderGEMVertices(GamesEngineeringBase::Window &canvas,
                           const Screen &screen,
                           float dt,
                           const std::vector<GEMLoader::GEMMesh> &meshes,
                           const std::vector<Vec4> &vertexList);
}
