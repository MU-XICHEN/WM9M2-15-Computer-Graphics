#pragma once
#include <string>
#include <vector>
#include <d3d12.h>
#include <wrl.h>

#include "model/AABB.h"
#include "model/VertexLayoutCache.h"

namespace Alder
{
    using Microsoft::WRL::ComPtr;

    class Shader;
    class Texture;

    class Mesh
    {
    public:
        ComPtr<ID3D12Resource> vertexBuffer;
        ComPtr<ID3D12Resource> indexBuffer;
        D3D12_VERTEX_BUFFER_VIEW vbView;
        D3D12_INDEX_BUFFER_VIEW ibView;
        unsigned int numMeshIndices;

        void init(const std::vector<STATIC_VERTEX> &vertices,
                  const std::vector<unsigned int> &indices);

        void init(const void *vertices, int vertexSizeInBytes, int numVertices,
                  const unsigned int *indices, int numIndices);

        void draw(unsigned int instanceCount = 1) const;
    };

    class StaticMesh
    {
    public:
        // load or replace the mesh while the graphics queue is idle
        bool load(const std::string &filename, const std::string &texturePath = {});
        void addSubmesh(const Mesh &mesh, const Texture *albedo);
        // upload a nonempty batch while the graphics queue is idle.
        bool setInstances(const std::vector<MeshInstance> &instances);
        bool isInstanced() const { return instanceBuffer_ != nullptr; }
        // bounds of the vertices read by load().
        const AABB &localBounds() const { return localBounds_; }
        void draw() const;
        void draw(const Shader &pixelShader, const std::string &textureName = "tex") const;
        D3D12_INPUT_LAYOUT_DESC inputLayout() const;
        std::size_t submeshCount() const;

    private:
        struct Submesh
        {
            Mesh mesh;
            const Texture *albedo;
        };

        std::vector<Submesh> submeshes_;
        AABB localBounds_;
        ComPtr<ID3D12Resource> instanceBuffer_;
        D3D12_VERTEX_BUFFER_VIEW instanceView_ = {};
        unsigned int instanceCount_ = 1;

        void bindInstances() const;
    };
}
