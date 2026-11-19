#pragma once

#include <algorithm>
#include <cmath>
#include <vector>
#include "practices/RenderGEM.h"
#include "GEMLoader.h"
#include "GamesEngineeringBase.h"
#include "Screen.h"
#include "GE_Math.h"

namespace GE::practices
{
    enum class DepthPlane
    {
        Near,
        Far
    };

    inline GEMRenderVertex intersectDepthPlane(const GEMRenderVertex &a,
                                               const GEMRenderVertex &b,
                                               float planeZ)
    {
        // find how far along the edge the plane is
        const float t = (planeZ - a.position.z) / (b.position.z - a.position.z);
        // note: still working in view space, so interpolating linearly is fine.
        Vec4 position = a.position + (b.position - a.position) * t;
        position.z = planeZ;
        const Vec2 uv(std::lerp(a.uv.x, b.uv.x, t), std::lerp(a.uv.y, b.uv.y, t));
        const Vec4 normal(std::lerp(a.normal.x, b.normal.x, t),
                          std::lerp(a.normal.y, b.normal.y, t),
                          std::lerp(a.normal.z, b.normal.z, t),
                          0.0f);
        return {position, normal, uv};
    }

    inline void clipToDepthPlane(const std::vector<GEMRenderVertex> &input,
                                 std::vector<GEMRenderVertex> &output,
                                 DepthPlane plane,
                                 float planeZ)
    {
        output.clear();
        if (input.size() < 3)
            return;

        // iterate over the triangle’s edges in order.
        GEMRenderVertex previousVtx = input.back();
        for (const GEMRenderVertex &endVtx : input)
        {
            const float startZ = previousVtx.position.z;
            const float endZ = endVtx.position.z;

            // add the intersection if the plane is between the two vertices
            if (std::min(startZ, endZ) < planeZ && planeZ < std::max(startZ, endZ))
                output.push_back(intersectDepthPlane(previousVtx, endVtx, planeZ));

            // keep the endpoint vertex if it is inside
            const bool inside = (plane == DepthPlane::Near) ? endZ >= planeZ : endZ <= planeZ;
            if (inside)
                output.push_back(endVtx);

            previousVtx = endVtx;
        }
    }

    inline void rasterizeCubeTriangle(GamesEngineeringBase::Window &canvas,
                                      const Screen &screen,
                                      const GEMRenderVertex &a,
                                      const GEMRenderVertex &b,
                                      const GEMRenderVertex &c,
                                      int cellCount)
    {
    }

    inline std::vector<GEMRenderVertex> clipToDepthPlane(const std::vector<GEMRenderVertex> &input,
                                                         float nearPlaneZ,
                                                         float farPlaneZ)
    {
        std::vector<GEMRenderVertex> tempInput = input;
        std::vector<GEMRenderVertex> tempOutput;
        clipToDepthPlane(tempInput, tempOutput, DepthPlane::Near, nearPlaneZ);
        tempInput.swap(tempOutput);
        clipToDepthPlane(tempInput, tempOutput, DepthPlane::Far, farPlaneZ);

        /**
         * three cases in which the size of output is lower than 3:
         * 1. all vertices are outside. -> 0
         * 2. one point is on the plane. -> 1
         * 3. one edge is on the plane. -> 2
         */
        return tempOutput;
    }

    inline Vec2 cubeUV(const GEMLoader::GEMStaticVertex &vertex)
    {
        const auto &p = vertex.position;
        const auto &n = vertex.normal;

        if (n.x != 0.0f)
            return {0.5f + (n.x > 0.0f ? p.z : -p.z), 1.0f - p.y};

        if (n.z != 0.0f)
            return {0.5f + (n.z < 0.0f ? p.x : -p.x), 1.0f - p.y};

        return {0.5f + (n.y > 0.0f ? p.x : -p.x), 0.5f - p.z};
    }

    inline bool isFrontFacing(const Vec4 &v0, const Vec4 &v1, const Vec4 &v2)
    {
        const Vec4 normal = Cross(v1 - v0, v2 - v0);
        const Vec4 toCamera(-v0.x, -v0.y, -v0.z, 0.0f);
        return Dot(normal, toCamera) > 0.0f;
    }
}
