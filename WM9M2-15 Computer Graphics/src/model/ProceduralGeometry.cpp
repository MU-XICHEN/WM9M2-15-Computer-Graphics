#include <cmath>
#include <iterator>
#include <numbers>
#include <utility>
#include <vector>
#include <GEHeader/GE_Math.h>

#include "model/ProceduralGeometry.h"

namespace Alder
{
    // Plane
    bool Plane::init(float width, float depth, float tileU, float tileV)
    {
        if (!(width > 0.0f && depth > 0.0f && tileU > 0.0f && tileV > 0.0f))
            return false;

        const float x = width * 0.5f;
        const float z = depth * 0.5f;
        const Vec3 normal = kWorldUp;
        // v grows along +Z, opposite to the cross product of normal and tangent.
        const Vec4 tangent(kWorldRight, -1.0f);
        STATIC_VERTEX vertices[] = {
            {{-x, 0, -z}, normal, tangent, 0, 0},
            {{x, 0, -z}, normal, tangent, tileU, 0},
            {{-x, 0, z}, normal, tangent, 0, tileV},
            {{x, 0, z}, normal, tangent, tileU, tileV}};
        unsigned int indices[] = {2, 1, 0, 1, 2, 3};

        Mesh mesh;
        mesh.init(vertices, sizeof(STATIC_VERTEX), static_cast<int>(std::size(vertices)),
                  indices, static_cast<int>(std::size(indices)));
        mesh_ = std::move(mesh);
        return true;
    }

    void Plane::draw() const
    {
        mesh_.draw();
    }

    D3D12_INPUT_LAYOUT_DESC Plane::inputLayout() const
    {
        return VertexLayoutCache::getStaticLayout();
    }

    // Cube
    bool Cube::init(float width, float height, float depth)
    {
        if (!(width > 0.0f && height > 0.0f && depth > 0.0f))
            return false;

        const float x = width * 0.5f;
        const float y = height * 0.5f;
        const float z = depth * 0.5f;
        const Vec3 p0(-x, -y, -z);
        const Vec3 p1(x, -y, -z);
        const Vec3 p2(x, y, -z);
        const Vec3 p3(-x, y, -z);
        const Vec3 p4(-x, -y, z);
        const Vec3 p5(x, -y, z);
        const Vec3 p6(x, y, z);
        const Vec3 p7(-x, y, z);

        std::vector<STATIC_VERTEX> vertices;
        std::vector<unsigned int> indices;
        vertices.reserve(24);
        indices.reserve(36);

        // give each face its own normal, tangent and full UV rectangle.
        auto addFace = [&](const Vec3 &a, const Vec3 &b, const Vec3 &c, const Vec3 &d,
                           const Vec3 &normal, const Vec3 &uAxis)
        {
            const auto first = static_cast<unsigned int>(vertices.size());
            const Vec4 tangent(uAxis, 1.0f);
            vertices.insert(vertices.end(), {{a, normal, tangent, 0, 1},
                                             {b, normal, tangent, 1, 1},
                                             {c, normal, tangent, 1, 0},
                                             {d, normal, tangent, 0, 0}});
            indices.insert(indices.end(), {first, first + 3, first + 2, first, first + 2, first + 1});
        };

        addFace(p0, p1, p2, p3, -kWorldForward, kWorldRight);
        addFace(p5, p4, p7, p6, kWorldForward, -kWorldRight);
        addFace(p4, p0, p3, p7, -kWorldRight, -kWorldForward);
        addFace(p1, p5, p6, p2, kWorldRight, kWorldForward);
        addFace(p3, p2, p6, p7, kWorldUp, kWorldRight);
        addFace(p4, p5, p1, p0, -kWorldUp, kWorldRight);

        Mesh mesh;
        mesh.init(vertices.data(), sizeof(STATIC_VERTEX), static_cast<int>(vertices.size()),
                  indices.data(), static_cast<int>(indices.size()));
        mesh_ = std::move(mesh);
        return true;
    }

    void Cube::draw() const
    {
        mesh_.draw();
    }

    D3D12_INPUT_LAYOUT_DESC Cube::inputLayout() const
    {
        return VertexLayoutCache::getStaticLayout();
    }

    // Sphere
    bool Sphere::init(float radius, int rings, int segments)
    {
        if (!(radius > 0.0f) || rings < 2 || segments < 3)
            return false;

        const float pi = std::numbers::pi_v<float>;
        const int stride = segments + 1;
        std::vector<STATIC_VERTEX> vertices;
        std::vector<unsigned int> indices;
        vertices.reserve((static_cast<size_t>(rings) + 1) * stride);
        indices.reserve(6ull * (rings - 1) * segments);

        for (int lat = 0; lat <= rings; ++lat)
        {
            const float v = static_cast<float>(lat) / rings;
            const float theta = v * pi;
            const float sinTheta = (lat == 0 || lat == rings) ? 0.0f : std::sin(theta);
            const float cosTheta = std::cos(theta);
            for (int lon = 0; lon <= segments; ++lon)
            {
                const float u = static_cast<float>(lon) / segments;
                // repeat the first position and tangent at the UV seam.
                const float phi = lon == segments ? 0.0f : u * 2.0f * pi;
                const float sinPhi = std::sin(phi);
                const float cosPhi = std::cos(phi);
                const Vec3 normal(sinTheta * cosPhi, cosTheta, sinTheta * sinPhi);
                // tangent follows increasing texture u. cross(normal, tangent) follows increasing texture v.
                const Vec4 tangent(sinPhi, 0, -cosPhi, 1);
                vertices.push_back({normal * radius, normal, tangent, 1.0f - u, 1.0f - v});
            }
        }

        for (int lat = 0; lat < rings; ++lat)
        {
            for (int lon = 0; lon < segments; ++lon)
            {
                const unsigned int current = lat * stride + lon;
                const unsigned int next = current + stride;

                // each polar segment has one triangle because the pole vertices coincide.
                if (lat != 0)
                    indices.insert(indices.end(), {current, current + 1, next});
                if (lat != rings - 1)
                    indices.insert(indices.end(), {current + 1, next + 1, next});
            }
        }

        Mesh mesh;
        mesh.init(vertices.data(), sizeof(STATIC_VERTEX), static_cast<int>(vertices.size()),
                  indices.data(), static_cast<int>(indices.size()));
        mesh_ = std::move(mesh);
        return true;
    }

    void Sphere::draw() const
    {
        mesh_.draw();
    }

    D3D12_INPUT_LAYOUT_DESC Sphere::inputLayout() const
    {
        return VertexLayoutCache::getStaticLayout();
    }
}
