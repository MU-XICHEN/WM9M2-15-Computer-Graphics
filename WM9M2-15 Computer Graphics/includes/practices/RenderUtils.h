#pragma once

#include <algorithm>
#include <vector>
#include <GEM/GEMLoader.h>
#include <GEHeader/GE_Math.h>

#include "practices/RenderCore.h"

namespace GE
{
    enum class ClipPlane
    {
        Left,
        Right,
        Bottom,
        Top,
        Near,
        Far
    };

    const auto toByte = [](float c)
    {
        return static_cast<unsigned char>(std::clamp(c, 0.0f, 1.0f) * 255.0f + 0.5f);
    };

    inline float clipDistance(const Vec4 &p, ClipPlane plane)
    {
        switch (plane)
        {
        case ClipPlane::Left:
            return p.w + p.x; // x >= -w
        case ClipPlane::Right:
            return p.w - p.x; // x <= w
        case ClipPlane::Bottom:
            return p.w + p.y; // y >= -w
        case ClipPlane::Top:
            return p.w - p.y; // y <= w
        case ClipPlane::Near:
            return p.z; // z >= 0
        case ClipPlane::Far:
            return p.w - p.z; // z <= w
        }

        return 0.0f;
    }

    inline std::vector<GEMRenderVertex> clipPolygon(const std::vector<GEMRenderVertex> &input, ClipPlane plane)
    {
        std::vector<GEMRenderVertex> output;

        if (input.empty())
            return output;

        for (size_t i = 0; i < input.size(); ++i)
        {
            const GEMRenderVertex &a = input[i];
            const GEMRenderVertex &b = input[(i + 1) % input.size()]; // next vertex

            float da = clipDistance(a.position, plane);
            float db = clipDistance(b.position, plane);

            bool insideA = da >= 0.0f;
            bool insideB = db >= 0.0f;

            if (insideA && insideB)
            {
                output.push_back(b);
            }
            else if (insideA != insideB)
            {
                /**
                 * da = clipDistance(a, plane)
                 * db = clipDistance(b, plane)
                 * xi = xa + t * (xb - xa)
                 * wi = wa + t * (wb - wa)
                 * if on the clipping plane : xi - wi = 0
                 * t = da / (da - db)
                 */
                float t = da / (da - db);
                GEMRenderVertex intersection = a;
                // Interpolation.
                // No need to correct interpolation here because we haven't performed perspective divide yet.
                intersection.position = a.position + (b.position - a.position) * t;
                intersection.normal = a.normal + (b.normal - a.normal) * t;
                intersection.uv = a.uv + (b.uv - a.uv) * t;

                output.push_back(intersection);

                if (insideB)
                    output.push_back(b);
            }
        }

        return output;
    }

    inline std::vector<GEMRenderVertex> clipTriangle(Triangle<GEMRenderVertex> &triangle)
    {
        std::vector<GEMRenderVertex> vertices = {triangle.v0, triangle.v1, triangle.v2};

        constexpr ClipPlane planes[] = {
            ClipPlane::Left,
            ClipPlane::Right,
            ClipPlane::Bottom,
            ClipPlane::Top,
            ClipPlane::Near,
            ClipPlane::Far};

        for (ClipPlane plane : planes)
        {
            vertices = clipPolygon(vertices, plane);

            /**
             * three cases in which the size of output is lower than 3:
             * 1. all vertices are outside. -> 0
             * 2. one point is on the plane. -> 1
             * 3. one edge is on the plane. -> 2
             */
            if (vertices.size() < 3)
                return {};
        }

        return vertices;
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
