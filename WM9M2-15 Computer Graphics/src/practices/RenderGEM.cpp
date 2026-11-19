#include <cmath>
#include "practices/RenderGEM.h"
#include "GEMLoader.h"
#include "GamesEngineeringBase.h"
#include "Screen.h"
#include "GE_Math.h"

float rotateTime = 0.0f;

Vec2 cubeUV(const GEMLoader::GEMStaticVertex &vertex)
{
    const auto &p = vertex.position;
    const auto &n = vertex.normal;

    if (n.x != 0.0f)
        return {0.5f + (n.x > 0.0f ? p.z : -p.z), 1.0f - p.y};

    if (n.z != 0.0f)
        return {0.5f + (n.z < 0.0f ? p.x : -p.x), 1.0f - p.y};

    return {0.5f + (n.y > 0.0f ? p.x : -p.x), 0.5f - p.z};
}

bool isFrontFacing(const Vec4 &v0, const Vec4 &v1, const Vec4 &v2)
{
    const Vec4 normal = Cross(v1 - v0, v2 - v0);
    const Vec4 toCamera(-v0.x, -v0.y, -v0.z, 0.0f);
    return Dot(normal, toCamera) > 0.0f;
}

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
            tri.v0 = screen.ndcToScreen(projection.mul(tri.v0).project());
            tri.v1 = screen.ndcToScreen(projection.mul(tri.v1).project());
            tri.v2 = screen.ndcToScreen(projection.mul(tri.v2).project());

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

    void renderGEMCube(GamesEngineeringBase::Window &canvas,
                       const Screen &screen,
                       float dt,
                       const std::vector<GEMRenderVertex> &vertexList)
    {
        const float cubeRadius = 5.0f;
        const float cubeY = 0.5f;
        const int cellCount = 10;

        // calculate camera position
        rotateTime += dt;
        Vec4 from = Vec4(cubeRadius * std::cos(rotateTime), cubeY, cubeRadius * std::sinf(rotateTime), 1);

        const Vec4 to(0.0f, cubeY, 0.0f, 1.0f);
        const Vec4 up(0.0f, 1.0f, 0.0f, 0.0f);
        const Matrix view = Matrix::lookAt(from, to, up);

        // create projection matrix
        const Matrix projection = Matrix::createProjectiveMatrix(
            std::numbers::pi_v<float> / 4.0f,
            static_cast<float>(screen.width) / static_cast<float>(screen.height),
            0.1f, 10.0f);

        for (size_t i = 0; i + 2 < vertexList.size(); i += 3)
        {
            const auto &a = vertexList[i];
            const auto &b = vertexList[i + 1];
            const auto &c = vertexList[i + 2];
            const Vec4 v0 = view.mul(a.position);
            const Vec4 v1 = view.mul(b.position);
            const Vec4 v2 = view.mul(c.position);

            if (!isFrontFacing(v0, v1, v2))
                continue;

            // get triangle in screen space
            const Triangle tri{
                screen.ndcToScreen(projection.mul(v0).project()),
                screen.ndcToScreen(projection.mul(v1).project()),
                screen.ndcToScreen(projection.mul(v2).project())};

            if (edgeFunction(tri.v0, tri.v1, tri.v2) == 0.0f)
                continue;

            Vec4 tr, bl;
            screen.findBounds(tri.v0, tri.v1, tri.v2, tr, bl);

            for (int y = static_cast<int>(bl.y); y <= static_cast<int>(tr.y); ++y)
            {
                for (int x = static_cast<int>(bl.x); x <= static_cast<int>(tr.x); ++x)
                {
                    const Vec4 p(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, 0.0f, 0.0f);
                    const Vec4 bary = tri.baryCoords(p);
                    if (bary.x >= 0 && bary.y >= 0 && bary.z >= 0)
                    {
                        // Interpolate UVs.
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
