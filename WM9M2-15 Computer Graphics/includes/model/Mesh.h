#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <GEHeader/GE_Math.h>
#include <filesystem>

#include "model/VertexLayoutCache.h"
#include "pipeline/Pipeline.h"
#include "GEM/GEMLoader.h"

using Microsoft::WRL::ComPtr;

struct STATIC_VERTEX
{
    Vec3 pos;
    Vec3 normal;
    Vec4 tangent;
    float tu;
    float tv;
};

class Mesh
{
public:
    ComPtr<ID3D12Resource> vertexBuffer;
    ComPtr<ID3D12Resource> indexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vbView;
    D3D12_INDEX_BUFFER_VIEW ibView;
    unsigned int numMeshIndices;

    void init(std::vector<STATIC_VERTEX> vertices, std::vector<unsigned int> indices)
    {
        init(&vertices[0], sizeof(STATIC_VERTEX), vertices.size(), &indices[0], indices.size());
    }

    void init(void *vertices, int vertexSizeInBytes, int numVertices,
              unsigned int *indices, int numIndices)
    {
        HRESULT hr;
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
        ibDesc.Width = numIndices * sizeof(unsigned int);
        ibDesc.Height = 1;
        ibDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        ibDesc.DepthOrArraySize = 1;
        ibDesc.MipLevels = 1;
        ibDesc.SampleDesc.Count = 1;
        ibDesc.SampleDesc.Quality = 0;
        ibDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        hr = g_pipeline.device()->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &ibDesc,
                                                          D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&indexBuffer));
        g_pipeline.uploadResource(indexBuffer.Get(), indices, numIndices * sizeof(unsigned int),
                                  D3D12_RESOURCE_STATE_INDEX_BUFFER);

        ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
        ibView.Format = DXGI_FORMAT_R32_UINT;
        ibView.SizeInBytes = numIndices * sizeof(unsigned int);
        numMeshIndices = numIndices;
    }

    void draw()
    {
        g_pipeline.getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        g_pipeline.getCommandList()->IASetVertexBuffers(0, 1, &vbView);
        g_pipeline.getCommandList()->IASetIndexBuffer(&ibView);
        g_pipeline.getCommandList()->DrawIndexedInstanced(numMeshIndices, 1, 0, 0, 0);
    }
};

class StaticMesh
{

public:
    std::vector<Mesh *> meshes;

    void load(const char *filename)
    {

        // check exist
        if (!std::filesystem::exists(filename))
        {
            MessageBoxA(NULL, "Mesh file not found", "Error", MB_OK);
            return;
        }

        GEMLoader::GEMModelLoader loader;
        std::vector<GEMLoader::GEMMesh> gemmeshes;
        loader.load(filename, gemmeshes);
        for (int i = 0; i < gemmeshes.size(); i++)
        {
            Mesh *mesh = new Mesh();
            std::vector<STATIC_VERTEX> vertices;
            for (int j = 0; j < gemmeshes[i].verticesStatic.size(); j++)
            {
                STATIC_VERTEX v;
                memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
                vertices.push_back(v);
            }
            mesh->init(vertices, gemmeshes[i].indices);
            meshes.push_back(mesh);
        }
    }

    void draw()
    {
        for (int i = 0; i < meshes.size(); i++)
        {
            meshes[i]->draw();
        }
    }
};