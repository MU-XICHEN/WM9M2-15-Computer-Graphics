#pragma once

#include "model/Mesh.h"

namespace Alder
{
    /**
     * Generates procedural geometry(Mesh) for basic shapes like planes, cubes, and spheres.
     */

    // Plane
    class Plane
    {
    public:
        bool init(float width, float depth, float tileU = 1.0f, float tileV = 1.0f);
        const Mesh &mesh() const { return mesh_; }

    private:
        Mesh mesh_;
    };

    // Cube
    class Cube
    {
    public:
        bool init(float width, float height, float depth);
        const Mesh &mesh() const { return mesh_; }

    private:
        Mesh mesh_;
    };

    // Sphere
    class Sphere
    {
    public:
        bool init(float radius, int rings, int segments);
        const Mesh &mesh() const { return mesh_; }

    private:
        Mesh mesh_;
    };
}
