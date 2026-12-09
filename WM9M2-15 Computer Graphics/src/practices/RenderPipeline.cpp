
#include "practices/RenderPipeline.h"
#include <algorithm>
#include <utility>
#include <vector>
#include "base/GamesEngineeringBase.h"
#include "base/Screen.h"
#include "practices/RenderUtils.h"

namespace GE::RenderPipeline
{

    // Implementations for the rendering pipeline stages follow.
    void vertexShading(GEMRenderVertex &vertex, const Matrix &modelView, const Matrix &projection)
    {
        vertex.position = projection.mul(modelView.mul(vertex.position));

        // Properties in camera space, used for lighting calculations.
        vertex.worldPosition = modelView.mul(vertex.position);
        vertex.normal = modelView.mulVec(vertex.normal);
    }

    void fragmentShading(Fragment &fragment)
    {
        const Vec3 N = fragment.normal.normalize();
        Vec3 omega_i = Vec3(1, 1, 0).normalize();
        Colour rho(0, 1.0f, 0);
        Colour L(1.0f, 1.0f, 1.0f);
        Colour ambient(0.5f, 0.5f, 0.5f);
        auto rgb = (rho / static_cast<float>(M_PI)) * (L * std::max(Dot(omega_i, N), 0.0f) + ambient);
        fragment.colour = rgb;
    }
    void primitiveAssembly(const std::vector<GEMRenderVertex> &vertexList, std::vector<Triangle<GEMRenderVertex>> &triangles)
    {
        for (size_t i = 0; i < vertexList.size(); i += 3)
        {
            const auto &v0 = vertexList[i];
            const auto &v1 = vertexList[i + 1];
            const auto &v2 = vertexList[i + 2];

            Triangle<GEMRenderVertex> tri{v0, v1, v2};
            triangles.push_back(tri);
        }
    }

    void fragmentShader(std::vector<Fragment> &fragments)
    {
        for (auto &fragment : fragments)
        {
            fragmentShading(fragment);
        }
    }

    void postVertexProcessing(std::vector<Triangle<GEMRenderVertex>> &triangles)
    {
        // clipping
        std::vector<Triangle<GEMRenderVertex>> clippedTriangles;
        for (auto &triangle : triangles)
        {
            auto clippedVertices = GE::clipTriangle(triangle);
            if (clippedVertices.empty())
                continue;

            for (size_t i = 1; i + 1 < clippedVertices.size(); ++i)
            {
                Triangle<GEMRenderVertex> clippedTri;
                clippedTri.v0 = clippedVertices[0];
                clippedTri.v1 = clippedVertices[i];
                clippedTri.v2 = clippedVertices[i + 1];
                clippedTriangles.push_back(clippedTri);
            }
        }
        triangles = std::move(clippedTriangles);

        // perspective divide and viewport transform
        for (auto &triangle : triangles)
        {
            // convert to ndc
            triangle.v0.position = triangle.v0.position.project();
            triangle.v1.position = triangle.v1.position.project();
            triangle.v2.position = triangle.v2.position.project();
        }
    }

    void vertexShader(std::vector<GEMRenderVertex> &vertexList, const Matrix &view, const Matrix &projection)
    {
        for (size_t i = 0; i < vertexList.size(); i++)
        {
            vertexShading(vertexList[i], view, projection);
        }
    }

    std::vector<Fragment> rasterize(
        const Screen &screen,
        std::vector<Triangle<GEMRenderVertex>> &triangles)
    {
        std::vector<Fragment> fragments;
        for (auto &triangle : triangles)
        {
            // convert to screen space
            Triangle triScreen{triangle.v0.position, triangle.v1.position, triangle.v2.position};
            triScreen.v0 = screen.ndcToScreen(triangle.v0.position);
            triScreen.v1 = screen.ndcToScreen(triangle.v1.position);
            triScreen.v2 = screen.ndcToScreen(triangle.v2.position);

            Vec4 tr, bl;
            screen.findBounds(triScreen.v0, triScreen.v1, triScreen.v2, tr, bl);

            for (int y = static_cast<int>(bl.y); y <= static_cast<int>(tr.y); ++y)
            {
                for (int x = static_cast<int>(bl.x); x <= static_cast<int>(tr.x); ++x)
                {
                    // restore screen space coordinates to NDC
                    const Vec4 p(x + 0.5f, y + 0.5f, 0.0f, 0.0f);
                    const Vec4 bary = triScreen.barycentrics(p);
                    const Vec4 interpolatedBary = triScreen.perspectiveBarycentrics(p);

                    // check if the pixel center is inside the triangle
                    if (interpolatedBary.x >= 0 && interpolatedBary.y >= 0 && interpolatedBary.z >= 0)
                    {
                        // interpolate normal
                        Fragment fragment;
                        fragment.screenPosition = Vec2(static_cast<float>(x), static_cast<float>(y));
                        // Properties, using barycentric coordinates.
                        // Interpolated NDC-Z using barycentric coordinates, not perspective-correct barycentric coordinates.
                        fragment.depth = triangle.v0.position.z * bary.x + triangle.v1.position.z * bary.y + triangle.v2.position.z * bary.z;
                        // Properties, using interpolated barycentric coordinates.
                        fragment.uv = triangle.v0.uv * interpolatedBary.x + triangle.v1.uv * interpolatedBary.y + triangle.v2.uv * interpolatedBary.z;
                        fragment.normal = (triangle.v0.normal * interpolatedBary.x + triangle.v1.normal * interpolatedBary.y + triangle.v2.normal * interpolatedBary.z).normalize();
                        fragment.worldPosition = triangle.v0.worldPosition * interpolatedBary.x + triangle.v1.worldPosition * interpolatedBary.y + triangle.v2.worldPosition * interpolatedBary.z;
                        fragments.push_back(fragment);
                    }
                }
            }
        }
        return fragments;
    }

    void outputFragments(
        GamesEngineeringBase::Window &canvas,
        const Screen &screen,
        const std::vector<Fragment> &fragments)
    {
        // zbuffer
        std::vector<std::pair<float, Fragment>> zbuffer(screen.width * screen.height, {1.0f, Fragment()});
        for (auto &fragment : fragments)
        {
            const int x = static_cast<int>(fragment.screenPosition.x);
            const int y = static_cast<int>(fragment.screenPosition.y);
            if (fragment.depth >= zbuffer[y * screen.width + x].first)
                continue;
            zbuffer[y * screen.width + x] = {fragment.depth, fragment};
        }

        // draw
        for (int y = 0; y < screen.height; ++y)
        {
            for (int x = 0; x < screen.width; ++x)
            {
                const auto &fragW = zbuffer[y * screen.width + x];
                if (fragW.first >= 1)
                    continue;
                const auto &fragment = fragW.second;
                canvas.draw(x, y, toByte(fragment.colour.r), toByte(fragment.colour.g), toByte(fragment.colour.b));
            }
        }
    }

}
