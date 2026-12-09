#include <cmath>
#include <map>
#include <GEM/GEMLoader.h>

#include <numbers>
#include <vector>
#include "base/Screen.h"
#include "practices/RenderPipeline.h"
#include "practices/RenderUtils.h"
#include "practices/RenderCore.h"


float rotateTime = 0.0f;

namespace GE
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
                const auto &n = vertex.normal;
                const Vec2 uv = isCube ? cubeUV(vertex) : Vec2(vertex.u, vertex.v);
                vertices.push_back({Vec4(p.x, p.y, p.z, 1.0f),
                                    Vec3(n.x, n.y, n.z),
                                    uv});
            }
        }
        return vertices;
    }

    void renderGEMCore(GamesEngineeringBase::Window &canvas,
                       const Screen &screen,
                       float dt,
                       const std::vector<GEMRenderVertex> &modelVertices)
    {
        constexpr float nearPlane = 0.1f;
        constexpr float farPlane = 10.0f;
        constexpr float cubeRadius = 0.5f;
        constexpr float cubeY = 0.1f;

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

        // Render pipeline.

        // Step: vertex Shader.
        std::vector<GEMRenderVertex> frameVertices = modelVertices;
        GE::RenderPipeline::vertexShader(frameVertices, view, projection);

        // Step: primitive Assembly
        std::vector<Triangle<GEMRenderVertex>> triangles;
        GE::RenderPipeline::primitiveAssembly(frameVertices, triangles);

        // Step: clipping, perspective divide, viewport transform
        GE::RenderPipeline::postVertexProcessing(triangles);

        // Step: rasterization
        auto fragments = GE::RenderPipeline::rasterize(screen, triangles);

        // Step: fragment shading
        GE::RenderPipeline::fragmentShader(fragments);

        // depth test && draw
        GE::RenderPipeline::outputFragments(canvas, screen, fragments);
    }

}
