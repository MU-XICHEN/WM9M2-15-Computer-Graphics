#include <cmath>
#include <vector>
#include "practices/RenderGEM.h"
#include "GEMLoader.h"
#include "GamesEngineeringBase.h"
#include "Screen.h"
#include "GE_Math.h"
#include "practices/RenderGEMHelpers.h"

float rotateTime = 0.0f;

namespace GE::practices
{
    std::vector<GEMRenderVertex> loadGEMVertices(GEMModel model)
    {
        const bool isCube = model == GEMModel::Cube;
        const char *path = isCube ? "resources/models/Cube.gem" : "resources/models/Bunny.gem";
        std::vector<GEMLoader::GEMMesh> meshes;
        GEMLoader::GEMModelLoader loader;
        loader.load(path, meshes);

        std::vector<GEMRenderVertex> vertices;
        for (const auto &mesh : meshes)
        {
            for (const auto index : mesh.indices)
            {
                const auto &vertex = mesh.verticesStatic[index];
                const auto &p = vertex.position;
                const Vec2 uv = isCube ? cubeUV(vertex) : Vec2(vertex.u, vertex.v);
                vertices.push_back({Vec4(p.x, p.y, p.z, 1.0f), uv});
            }
        }
        return vertices;
    }

    void renderGEMBunny(GamesEngineeringBase::Window &canvas,
                        const Screen &screen,
                        float dt,
                        const std::vector<GEMRenderVertex> &vtList)
    {
        const float bunnyRadius = 0.5f;
        const float bunnyY = 0.1f;

        // calculate camera position
        rotateTime += dt;
        Vec4 from = Vec4(bunnyRadius * std::cos(rotateTime), bunnyY, bunnyRadius * std::sinf(rotateTime), 1);

        // create lookat matrix
        Vec4 to{0.0f, bunnyY, 0.0f, 1.0f};
        Vec4 up{0.0f, 1.0f, 0.0f, 1.0f};

        std::vector<GEMRenderVertex> vtListCpy(vtList.begin(), vtList.end());
        auto lookatMatrix = Matrix::lookAt(from, to, up);

        // transform from world to camera
        for (auto it = vtListCpy.begin(); it < vtListCpy.end(); it++)
        {
            it->position = lookatMatrix.mul(it->position);
        }

        // get triList
        std::vector<Triangle> triList;
        const int triCount = vtListCpy.size() / 3;
        for (size_t i = 0; i < triCount; i++)
        {

            unsigned int baseIndex = i * 3;

            auto vertex0 = vtListCpy[baseIndex];
            auto vertex1 = vtListCpy[baseIndex + 1];
            auto vertex2 = vtListCpy[baseIndex + 2];

            Triangle tri;
            tri.v0 = vertex0.position;
            tri.v1 = vertex1.position;
            tri.v2 = vertex2.position;

            if (!isFrontFacing(tri.v0, tri.v1, tri.v2))
                continue;

            triList.push_back(tri);
        }

        // projection matrix
        Matrix projection = Matrix::createProjectiveMatrix(
            std::numbers::pi_v<float> / 4.0f,                                     // 45 degrees in radians
            static_cast<float>(screen.width) / static_cast<float>(screen.height), // aspect ratio
            0.1f,                                                                 // near plane
            1.0f                                                                  // far plane
        );

        for (size_t i = 0; i < triList.size(); i++)
        {
            // apply projection matrix
            Triangle &tri = triList[i];
            tri.v0 = projection.mul(tri.v0).project();
            tri.v1 = projection.mul(tri.v1).project();
            tri.v2 = projection.mul(tri.v2).project();

            // transform to screen space
            tri.v0 = screen.ndcToScreen(tri.v0);
            tri.v1 = screen.ndcToScreen(tri.v1);
            tri.v2 = screen.ndcToScreen(tri.v2);

            Vec4 tr, bl;
            screen.findBounds(tri.v0, tri.v1, tri.v2, tr, bl);

            for (int y = static_cast<int>(bl.y); y <= static_cast<int>(tr.y); ++y)
            {
                for (int x = static_cast<int>(bl.x); x <= static_cast<int>(tr.x); ++x)
                {
                    Vec4 p = {static_cast<float>(x), static_cast<float>(y), 0.0f, 0.0f};
                    Vec4 bary = tri.baryCoords(p);
                    if (bary.x >= 0 && bary.y >= 0 && bary.z >= 0)
                    {
                        // todo: Perspective Correct Interpolation.
                        // todo: Diffuse light calculation.
                        // interpolate color.
                        canvas.draw(x, y, bary.x * 255, bary.y * 255, bary.z * 255);
                    }
                }
            }
        }
    }

    void renderGEMCubeCore(GamesEngineeringBase::Window &canvas,
                           const Screen &screen,
                           float dt,
                           const std::vector<GEMRenderVertex> &vertexList,
                           float nearPlane,
                           float farPlane)
    {
        // zbuffer
        std::vector<float> zbuffer(screen.width * screen.height, 1.0f);

        const float cubeRadius = 5.0f;
        const float cubeY = 0.5f;
        const int cellCount = 10;

        // calculate camera position
        rotateTime += dt;
        Vec4 from = Vec4(cubeRadius * std::cos(rotateTime), cubeY, cubeRadius * std::sinf(rotateTime), 1);
        const Vec4 to(0.0f, cubeY, 0.0f, 1.0f);
        const Vec4 up(0.0f, 1.0f, 0.0f, 0.0f);

        // lookAt matrix
        const Matrix view = Matrix::lookAt(from, to, up);

        // create projection matrix
        const Matrix projection = Matrix::createProjectiveMatrix(
            std::numbers::pi_v<float> / 4.0f,
            static_cast<float>(screen.width) / static_cast<float>(screen.height),
            nearPlane,
            farPlane);

        for (size_t i = 0; i + 2 < vertexList.size(); i += 3)
        {
            auto v0 = vertexList[i].position;
            auto v1 = vertexList[i + 1].position;
            auto v2 = vertexList[i + 2].position;

            // transform vertices to camera space
            v0 = view.mul(v0);
            v1 = view.mul(v1);
            v2 = view.mul(v2);

            // skip back faces
            if (!isFrontFacing(v0, v1, v2))
                continue;

            // clip against the near and far planes
            std::vector<GEMRenderVertex> inputVertices;
            inputVertices = {{v0, vertexList[i].uv}, {v1, vertexList[i + 1].uv}, {v2, vertexList[i + 2].uv}};
            auto outputVertices = clipToDepthPlane(inputVertices, nearPlane, farPlane);
            if (outputVertices.size() < 3)
                continue;

            // apply projection
            for (GEMRenderVertex &vertex : outputVertices)
            {
                vertex.position = screen.ndcToScreen(projection.mul(vertex.position).project());
            }

            // use the first vertex to draw each triangle
            // eg. if outputVertices = [A, B, C, D], then we get triangles [A, B, C] and [A, C, D].
            for (size_t j = 1; j + 1 < outputVertices.size(); ++j)
            {
                // find the triangle bounds on screen
                const auto &a = outputVertices[0];
                const auto &b = outputVertices[j];
                const auto &c = outputVertices[j + 1];
                const Triangle tri{a.position, b.position, c.position};

                // convert from NDC to screen space
                Vec4 tr, bl;
                screen.findBounds(tri.v0, tri.v1, tri.v2, tr, bl);

                for (int y = static_cast<int>(bl.y); y <= static_cast<int>(tr.y); ++y)
                {
                    for (int x = static_cast<int>(bl.x); x <= static_cast<int>(tr.x); ++x)
                    {
                        // check if the pixel center is inside the triangle
                        const Vec4 p(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, 0.0f, 0.0f);
                        const Vec4 bary = tri.baryCoordsInterpolated(p);
                        if (bary.x >= 0 && bary.y >= 0 && bary.z >= 0)
                        {
                            // use UV to get the checkerboard color
                            const float u = bary.x * a.uv.x + bary.y * b.uv.x + bary.z * c.uv.x;
                            const float v = bary.x * a.uv.y + bary.y * b.uv.y + bary.z * c.uv.y;
                            const int col = std::clamp(static_cast<int>(u * cellCount), 0, cellCount - 1);
                            const int row = std::clamp(static_cast<int>(v * cellCount), 0, cellCount - 1);
                            const unsigned char green = (col + row) % 2 == 0 ? 255 : 128;
                            canvas.draw(x, y, 0, green, 0);
                        }
                    }
                }
            }
        }
    }

    void renderGEMCubeWithClippingEffect(GamesEngineeringBase::Window &canvas,
                                         const Screen &screen,
                                         float dt,
                                         const std::vector<GEMRenderVertex> &vertexList)
    {
        constexpr float nearPlane = 4.5f; // near clipping plane distance
        constexpr float farPlane = 10.0f; // far clipping plane distance
        renderGEMCubeCore(canvas, screen, dt, vertexList, nearPlane, farPlane);
    }

    void renderGEMCubeCommon(GamesEngineeringBase::Window &canvas,
                             const Screen &screen,
                             float dt,
                             const std::vector<GEMRenderVertex> &vertexList)
    {
        renderGEMCubeCore(canvas, screen, dt, vertexList, 0.1f, 10.0f);
    }

    void renderGEMCube(GamesEngineeringBase::Window &canvas,
                       const Screen &screen,
                       float dt,
                       const std::vector<GEMRenderVertex> &vertexList)
    {
        renderGEMCubeCommon(canvas, screen, dt, vertexList);
    }
}
