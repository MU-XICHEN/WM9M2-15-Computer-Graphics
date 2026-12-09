#pragma once

#include <vector>
#include "practices/RenderCore.h"

namespace GE::RenderPipeline
{

    // Function declarations for the rendering pipeline stages.
    void vertexShader(std::vector<GEMRenderVertex> &vertexList, const Matrix &view, const Matrix &projection);
    void primitiveAssembly(const std::vector<GEMRenderVertex> &vertexList, std::vector<Triangle<GEMRenderVertex>> &triangles);
    void postVertexProcessing(std::vector<Triangle<GEMRenderVertex>> &triangles);
    std::vector<Fragment> rasterize(const Screen &screen,
                                    std::vector<Triangle<GEMRenderVertex>> &triangles);
    void fragmentShader(std::vector<Fragment> &fragments);
    void outputFragments(
        GamesEngineeringBase::Window &canvas,
        const Screen &screen,
        const std::vector<Fragment> &fragments);

}
