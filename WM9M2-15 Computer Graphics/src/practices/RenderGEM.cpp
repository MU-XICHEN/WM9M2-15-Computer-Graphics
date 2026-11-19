#include <cmath>
#include "practices/RenderGEM.h"
#include "GEMLoader.h"
#include "GamesEngineeringBase.h"
#include "Screen.h"
#include "GE_Math.h"

const float bunnyRadius = 0.5f;
const float bunnyY = 0.1f;
const float cubeRadius = 5.0f;
const float cubeY = 0.5f;
float rotateTime = 0.0f;

namespace GE::practices
{
    void loadGEMVertices(
        std::vector<GEMLoader::GEMMesh> &meshes,
        std::vector<Vec4> &vertexList)
    {
        // load vertices
        GEMLoader::GEMModelLoader loader;
        loader.load("resources/models/Cube.gem", meshes);
        for (int i = 0; i < meshes.size(); i++)
        {
            for (int j = 0; j < meshes[i].indices.size(); j++)
            {
                GEMLoader::GEMVec3 vec;
                int index = meshes[i].indices[j];
                vec = meshes[i].verticesStatic[index].position;
                vertexList.push_back(Vec4(vec.x, vec.y, vec.z, 1.0f));
            }
        }
    }

    void renderGEMVertices(GamesEngineeringBase::Window &canvas,
                           const Screen &screen,
                           float dt,
                           const std::vector<GEMLoader::GEMMesh> &meshes,
                           const std::vector<Vec4> &vtList)
    {
        // calculate camera position
        rotateTime += dt;
        Vec4 from = Vec4(cubeRadius * std::cos(rotateTime), cubeY, cubeRadius * std::sinf(rotateTime), 1);

        // create lookat matrix
        Vec4 to{0.0f, cubeY, 0.0f, 1.0f};
        Vec4 up{0.0f, 1.0f, 0.0f, 1.0f};

        std::vector<Vec4> vtListCpy(vtList.begin(), vtList.end());
        auto lookatMatrix = Matrix::lookAt(from, to, up);

        // transform from world to camera
        for (auto it = vtListCpy.begin(); it < vtListCpy.end(); it++)
        {
            *it = lookatMatrix.mul(*it);
        }

        // get triList
        std::vector<Triangle> triList;
        const int triCount = vtListCpy.size() / 3;
        for (size_t i = 0; i < triCount; i++)
        {

            unsigned int baseIndex = i * 3;

            auto v0 = vtListCpy[baseIndex];
            auto v1 = vtListCpy[baseIndex + 1];
            auto v2 = vtListCpy[baseIndex + 2];

            // check whether this triangle face to camera.
            const Vec4 triDir = Cross(v1 - v0, v2 - v0);
            const Vec4 toCamera(-v0.x, -v0.y, -v0.z, 0.0f); // the camera is now at the origin.
            const float facing = Dot(triDir, toCamera);

            if (facing < 0)
                continue;

            Triangle tri;
            tri.v0 = v0;
            tri.v1 = v1;
            tri.v2 = v2;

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
}
