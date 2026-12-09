#pragma once

// the legacy vector overload narrows counts before forwarding to the mesh upload.
#include "model/Mesh.h"

namespace GE
{

    // Plane
    class Plane
    {
    public:
        bool init(float width, float depth, float tileU = 1.0f, float tileV = 1.0f);
        void draw();
        D3D12_INPUT_LAYOUT_DESC inputLayout() const;

    private:
        Mesh mesh_;
    };

    // Cube
    class Cube
    {
    public:
        bool init(float width, float height, float depth);
        void draw();
        D3D12_INPUT_LAYOUT_DESC inputLayout() const;

    private:
        Mesh mesh_;
    };

    // Sphere
    class Sphere
    {
    public:
        bool init(float radius, int rings, int segments);
        void draw();
        D3D12_INPUT_LAYOUT_DESC inputLayout() const;

    private:
        Mesh mesh_;
    };
}
