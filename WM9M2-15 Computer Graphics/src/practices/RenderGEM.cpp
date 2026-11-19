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

    const auto toByte = [](float c)
    {
        return static_cast<unsigned char>(std::clamp(c, 0.0f, 1.0f) * 255.0f + 0.5f);
    };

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
                const auto &n = vertex.normal;
                const Vec2 uv = isCube ? cubeUV(vertex) : Vec2(vertex.u, vertex.v);
                vertices.push_back({Vec4(p.x, p.y, p.z, 1.0f),
                                    Vec4(n.x, n.y, n.z, 0.0f),
                                    uv});
            }
        }
        return vertices;
    }

    void renderGEMCore(GamesEngineeringBase::Window &canvas,
                       const Screen &screen,
                       float dt,
                       const std::vector<GEMRenderVertex> &vertexList,
                       float nearPlane,
                       float farPlane,
                       float cubeRadius,
                       float cubeY)
    {
        // zbuffer
        std::vector<float> zbuffer(screen.width * screen.height, 1.0f);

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
            // transform vertices to camera space
            auto v0 = view.mul(vertexList[i].position);
            auto v1 = view.mul(vertexList[i + 1].position);
            auto v2 = view.mul(vertexList[i + 2].position);

            // If the transform includes non-uniform scaling, transform normals
            // using the inverse transpose of its linear part.
            auto n0 = view.mul(vertexList[i].normal);
            auto n1 = view.mul(vertexList[i + 1].normal);
            auto n2 = view.mul(vertexList[i + 2].normal);

            // skip back faces
            if (!isFrontFacing(v0, v1, v2))
                continue;

            // clip against the near and far planes
            std::vector<GEMRenderVertex> inputVertices;
            inputVertices = {{v0, n0, vertexList[i].uv},
                             {v1, n1, vertexList[i + 1].uv},
                             {v2, n2, vertexList[i + 2].uv}};

            auto outputVertices = clipToDepthPlane(inputVertices, nearPlane, farPlane);
            if (outputVertices.size() < 3)
                continue;

            // apply projection
            for (GEMRenderVertex &vertex : outputVertices)
            {
                vertex.position = projection.mul(vertex.position).project();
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
                const Triangle triNormal{a.normal, b.normal, c.normal};

                // convert from NDC to screen space
                Vec4 tr, bl;
                screen.findBounds(tri.v0, tri.v1, tri.v2, tr, bl);

                for (int y = static_cast<int>(bl.y); y <= static_cast<int>(tr.y); ++y)
                {
                    for (int x = static_cast<int>(bl.x); x <= static_cast<int>(tr.x); ++x)
                    {
                        // restore screen space coordinates to NDC
                        const Vec4 p(
                            2.0f * (x + 0.5f) / screen.width - 1.0f,
                            1.0f - 2.0f * (y + 0.5f) / screen.height,
                            0.0f, 0.0f);
                        const Vec4 bary = tri.baryCoords(p);
                        const Vec4 interpolatedBary = tri.baryCoordsInterpolated(p);

                        // check if the pixel center is inside the triangle
                        if (interpolatedBary.x >= 0 && interpolatedBary.y >= 0 && interpolatedBary.z >= 0)
                        {
                            // interpolate normal
                            const Vec4 N = (triNormal.v0 * interpolatedBary.x + triNormal.v1 * interpolatedBary.y + triNormal.v2 * interpolatedBary.z).normalize();

                            // shading
                            Vec4 omega_i = Vec4(1, 1, 0, 0).normalize();
                            Colour rho(0, 1.0f, 0);
                            Colour L(1.0f, 1.0f, 1.0f);
                            Colour ambient(0.5f, 0.5f, 0.5f);

                            auto rgb = (rho / M_PI) * (L * std::max(Dot(omega_i, N), 0.0f) + ambient);

                            // depth test
                            const float depth = tri.v0.z * bary.x + tri.v1.z * bary.y + tri.v2.z * bary.z;
                            const float currentDepth = zbuffer[y * screen.width + x];
                            if (depth >= currentDepth)
                                continue;
                            zbuffer[y * screen.width + x] = depth;

                            // draw
                            canvas.draw(x, y, toByte(rgb.r), toByte(rgb.g), toByte(rgb.b));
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
        renderGEMCore(canvas, screen, dt, vertexList, nearPlane, farPlane, 5.0f, 0.5f);
    }

    void renderGEMCubeCommon(GamesEngineeringBase::Window &canvas,
                             const Screen &screen,
                             float dt,
                             const std::vector<GEMRenderVertex> &vertexList)
    {
        renderGEMCore(canvas, screen, dt, vertexList, 0.1f, 10.0f, 5.0f, 0.5f);
    }

    void renderGEMCube(GamesEngineeringBase::Window &canvas,
                       const Screen &screen,
                       float dt,
                       const std::vector<GEMRenderVertex> &vertexList)
    {
        renderGEMCubeCommon(canvas, screen, dt, vertexList);
    }

    void renderGEMBunny(GamesEngineeringBase::Window &canvas,
                        const Screen &screen,
                        float dt,
                        const std::vector<GEMRenderVertex> &vtList)
    {
        renderGEMCore(canvas, screen, dt, vtList, 0.1f, 10.0f, 0.5f, 0.1f);
    }
}
