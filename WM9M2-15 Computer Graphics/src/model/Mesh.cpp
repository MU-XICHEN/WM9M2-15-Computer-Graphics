#include <filesystem>
#include <map>

#include "model/Mesh.h"
#include "GEM/GEMLoader.h"
#include "texture/TextureManager.h"
#include "pipeline/Pipeline.h"

namespace Alder
{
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
        D3D12_HEAP_PROPERTIES heapprops = {};
        heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapprops.CreationNodeMask = 1;
        heapprops.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC vbDesc = {};
        vbDesc.Width = numVertices * vertexSizeInBytes;
        vbDesc.Height = 1;
        vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        vbDesc.DepthOrArraySize = 1;
        vbDesc.MipLevels = 1;
        vbDesc.SampleDesc.Count = 1;
        vbDesc.SampleDesc.Quality = 0;
        vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        g_pipeline.device()->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &vbDesc,
                                                     D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&vertexBuffer));

        g_pipeline.uploadResource(vertexBuffer.Get(), vertices, numVertices * vertexSizeInBytes,
                                  D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

        vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
        vbView.StrideInBytes = vertexSizeInBytes;
        vbView.SizeInBytes = numVertices * vertexSizeInBytes;

        D3D12_RESOURCE_DESC ibDesc;
        memset(&ibDesc, 0, sizeof(D3D12_RESOURCE_DESC));
        const auto indexDataSize = static_cast<unsigned int>(numIndices * sizeof(unsigned int));
        ibDesc.Width = indexDataSize;
        ibDesc.Height = 1;
        ibDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        ibDesc.DepthOrArraySize = 1;
        ibDesc.MipLevels = 1;
        ibDesc.SampleDesc.Count = 1;
        ibDesc.SampleDesc.Quality = 0;
        ibDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        g_pipeline.device()->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &ibDesc,
                                                     D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&indexBuffer));
        g_pipeline.uploadResource(indexBuffer.Get(), indices, indexDataSize,
                                  D3D12_RESOURCE_STATE_INDEX_BUFFER);

        ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
        ibView.Format = DXGI_FORMAT_R32_UINT;
        ibView.SizeInBytes = indexDataSize;
        numMeshIndices = numIndices;
    }

    void Mesh::draw() const
    {
        g_pipeline.getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        g_pipeline.getCommandList()->IASetVertexBuffers(0, 1, &vbView);
        g_pipeline.getCommandList()->IASetIndexBuffer(&ibView);
        g_pipeline.getCommandList()->DrawIndexedInstanced(numMeshIndices, 1, 0, 0, 0);
    }

    // StaticMesh implementation
    bool StaticMesh::load(const std::string &filename, const std::string &texturePath)
    {
        if (!std::filesystem::is_regular_file(filename))
            return false;

        GEMLoader::GEMModelLoader loader;
        std::vector<GEMLoader::GEMMesh> gemMeshes;
        loader.load(filename, gemMeshes);
        if (gemMeshes.empty())
            return false;

        // transfer GEM meshes to submeshes
        std::vector<Submesh> submeshes;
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

            std::vector<STATIC_VERTEX> vertices;
            vertices.reserve(gemMesh.verticesStatic.size());
            for (const auto &v : gemMesh.verticesStatic)
            {
                vertices.push_back({.pos = {v.position.x, v.position.y, v.position.z},
                                    .normal = {v.normal.x, v.normal.y, v.normal.z},
                                    .tangent = {v.tangent.x, v.tangent.y, v.tangent.z, v.tangent.w},
                                    .tu = v.u,
                                    .tv = v.v});
            }

            auto &submesh = submeshes.emplace_back();
            submesh.mesh.init(vertices, gemMesh.indices);
            submesh.albedo = albedo;
        }

        submeshes_.swap(submeshes);
        return true;
    }

    void StaticMesh::addSubmesh(const Mesh &mesh, const Texture *albedo)
    {
        submeshes_.push_back({mesh, albedo});
    }

    void StaticMesh::draw() const
    {
        for (const auto &submesh : submeshes_)
            submesh.mesh.draw();
    }

    void StaticMesh::draw(const Shader &pixelShader, const std::string &textureName) const
    {
        for (const auto &submesh : submeshes_)
        {
            pixelShader.updateTexturePS(textureName, submesh.albedo->heapOffset());
            submesh.mesh.draw();
        }
    }

    D3D12_INPUT_LAYOUT_DESC StaticMesh::inputLayout() const
    {
        return VertexLayoutCache::getStaticLayout();
    }

    std::size_t StaticMesh::submeshCount() const
    {
        return submeshes_.size();
    }
}
