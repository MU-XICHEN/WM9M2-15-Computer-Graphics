#include <filesystem>
#include <map>

#include "model/Mesh.h"
#include "GEM/GEMLoader.h"
#include "texture/TextureManager.h"
#include "pipeline/Pipeline.h"

namespace Alder
{
    namespace
    {
        HRESULT createBuffer(unsigned int size, ID3D12Resource **buffer)
        {
            D3D12_HEAP_PROPERTIES heapProps = {};
            heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;
            heapProps.CreationNodeMask = 1;
            heapProps.VisibleNodeMask = 1;

            D3D12_RESOURCE_DESC desc = {};
            desc.Width = size;
            desc.Height = 1;
            desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            desc.DepthOrArraySize = 1;
            desc.MipLevels = 1;
            desc.SampleDesc.Count = 1;
            desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

            return g_pipeline.device()->CreateCommittedResource(
                &heapProps, D3D12_HEAP_FLAG_NONE, &desc,
                D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(buffer));
        }
    }

    void Mesh::init(const std::vector<STATIC_VERTEX> &vertices,
                    const std::vector<unsigned int> &indices)
    {
        init(vertices.data(), sizeof(STATIC_VERTEX), static_cast<int>(vertices.size()),
             indices.data(), static_cast<int>(indices.size()));
    }

    // Mesh implementation
    void Mesh::init(const void *vertices, int vertexSizeInBytes, int numVertices,
                    const unsigned int *indices, int numIndices)
    {
        // create and upload vertex buffer.
        const auto vertexDataSize = static_cast<unsigned int>(numVertices * vertexSizeInBytes);
        createBuffer(vertexDataSize, vertexBuffer.ReleaseAndGetAddressOf());
        g_pipeline.uploadResource(vertexBuffer.Get(), vertices, vertexDataSize,
                                  D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

        vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
        vbView.StrideInBytes = vertexSizeInBytes;
        vbView.SizeInBytes = vertexDataSize;

        // create and upload index buffer.
        const auto indexDataSize = static_cast<unsigned int>(numIndices * sizeof(unsigned int));
        createBuffer(indexDataSize, indexBuffer.ReleaseAndGetAddressOf());
        g_pipeline.uploadResource(indexBuffer.Get(), indices, indexDataSize,
                                  D3D12_RESOURCE_STATE_INDEX_BUFFER);

        ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
        ibView.Format = DXGI_FORMAT_R32_UINT;
        ibView.SizeInBytes = indexDataSize;
        numMeshIndices = numIndices;
    }

    void Mesh::draw(unsigned int instanceCount) const
    {
        g_pipeline.getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        g_pipeline.getCommandList()->IASetVertexBuffers(0, 1, &vbView);
        g_pipeline.getCommandList()->IASetIndexBuffer(&ibView);
        g_pipeline.getCommandList()->DrawIndexedInstanced(numMeshIndices, instanceCount, 0, 0, 0);
    }

    // StaticMesh implementation
    bool StaticMesh::load(const std::string &filename, const std::string &texturePath)
    {
        if (!std::filesystem::is_regular_file(filename))
            return false;

        // read mesh data from the GEM file.
        GEMLoader::GEMModelLoader loader;
        std::vector<GEMLoader::GEMMesh> gemMeshes;
        loader.load(filename, gemMeshes);
        if (gemMeshes.empty())
            return false;

        // transfer GEM meshes to submeshes
        std::vector<Submesh> submeshes;
        AABB bounds;
        submeshes.reserve(gemMeshes.size());
        for (auto &gemMesh : gemMeshes)
        {
            if (gemMesh.verticesStatic.empty() || gemMesh.indices.empty())
                return false;

            /**
             * Note:
             * make sure the albedo path is relative to the runtime working directory.
             * For example, model's path is "resources/models/MyModel.gem",
             * then the albedo texture should be "resources/models/Textures/MyTexture_alb.png"
             *
             * This way, `albedoPath` will directly load the correct texture.
             */
            const std::string path = texturePath.empty() ? gemMesh.material.find("albedo").getValue() : texturePath;
            const Texture *albedo = g_texture_manager.load(path);
            if (!albedo)
                return false;

            // convert vertices and expand local bounds.
            std::vector<STATIC_VERTEX> vertices;
            vertices.reserve(gemMesh.verticesStatic.size());
            for (const auto &v : gemMesh.verticesStatic)
            {
                const Vec3 pos(v.position.x, v.position.y, v.position.z);
                bounds.expand(pos);
                vertices.push_back({.pos = pos,
                                    .normal = {v.normal.x, v.normal.y, v.normal.z},
                                    .tangent = {v.tangent.x, v.tangent.y, v.tangent.z, v.tangent.w},
                                    .tu = v.u,
                                    .tv = v.v});
            }

            // upload submesh buffers to GPU.
            auto &submesh = submeshes.emplace_back();
            submesh.mesh.init(vertices, gemMesh.indices);
            submesh.albedo = albedo;
        }

        submeshes_.swap(submeshes);
        localBounds_ = bounds;
        return true;
    }

    void StaticMesh::addSubmesh(const Mesh &mesh, const Texture *albedo)
    {
        submeshes_.push_back({mesh, albedo});
    }

    bool StaticMesh::setInstances(const std::vector<MeshInstance> &instances)
    {
        // create GPU buffer and upload per-instance data.
        const auto size = static_cast<unsigned int>(instances.size() * sizeof(MeshInstance));
        ComPtr<ID3D12Resource> buffer;
        if (FAILED(createBuffer(size, buffer.GetAddressOf())))
            return false;

        g_pipeline.uploadResource(buffer.Get(), instances.data(), size,
                                  D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
        instanceView_ = {buffer->GetGPUVirtualAddress(), size, sizeof(MeshInstance)};
        instanceCount_ = static_cast<unsigned int>(instances.size());
        instanceBuffer_.Swap(buffer);
        return true;
    }

    void StaticMesh::bindInstances() const
    {
        if (isInstanced())
            g_pipeline.getCommandList()->IASetVertexBuffers(1, 1, &instanceView_);
    }

    void StaticMesh::draw() const
    {
        bindInstances();
        for (const auto &submesh : submeshes_)
            submesh.mesh.draw(instanceCount_);
    }

    void StaticMesh::draw(const Shader &pixelShader, const std::string &textureName) const
    {
        bindInstances();
        for (const auto &submesh : submeshes_)
        {
            pixelShader.updateTexturePS(textureName, submesh.albedo->heapOffset());
            submesh.mesh.draw(instanceCount_);
        }
    }
}
