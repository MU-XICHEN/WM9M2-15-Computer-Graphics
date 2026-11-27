#pragma once
#include <cmath>
#include <numbers>
#include <GEHeader/GE_Math.h>
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/ShaderManager.h"
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

struct PRIM_VERTEX
{
    Vec3 position;
    Colour colour;
};

class ScreenSpaceTriangle
{
public:
    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vbView;

    D3D12_INPUT_ELEMENT_DESC inputLayout[2];
    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;

    // note: resetcommendlist before this.
    void init(void *vertices, int vertexSizeInBytes, int numVertices)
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

        inputLayout[0] = {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
                          D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0};
        inputLayout[1] = {"COLOUR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
                          D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0};
        inputLayoutDesc.NumElements = 2;
        inputLayoutDesc.pInputElementDescs = inputLayout;
    }

    void draw()
    {
        g_pipeline.getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        g_pipeline.getCommandList()->IASetVertexBuffers(0, 1, &vbView);
        g_pipeline.getCommandList()->DrawInstanced(3, 1, 0, 0);
    }
};

class DrawHolder
{
public:
    ScreenSpaceTriangle prim;
    Shader *vs_shader_ = nullptr;
    Shader *ps_shader_ = nullptr;
    float time_ = 0.0f;

    bool init()
    {
        vs_shader_ = g_shader_manager.load(ShaderType::Vertex, "triangle_vs.txt", "resources/shaders/");
        ps_shader_ = g_shader_manager.load(ShaderType::Pixel, "pulse_ps.txt", "resources/shaders/");

        if (!vs_shader_ || !ps_shader_)
            return false;

        PRIM_VERTEX vertices[3];
        vertices[0].position = Vec3(0, 1.0f, 0);
        vertices[0].colour = Colour(0, 1.0f, 0);
        vertices[1].position = Vec3(-1.0f, -1.0f, 0);
        vertices[1].colour = Colour(1.0f, 0, 0);
        vertices[2].position = Vec3(1.0f, -1.0f, 0);
        vertices[2].colour = Colour(0, 0, 1.0f);

        prim.init(vertices, sizeof(PRIM_VERTEX), 3);

        g_pso_manager.createPSO("Triangle", vs_shader_->bytecode(), ps_shader_->bytecode(), prim.inputLayoutDesc);
        return true;
    }

    void draw(float dt, int width, int height)
    {
        time_ += dt;

        g_pipeline.beginRenderPass();
        g_pso_manager.bind("Triangle"); // set pso.
        // vs shader
        vs_shader_->apply();

        // ps shader
        ps_shader_->updateConstant("time", &time_);
        ps_shader_->apply();
        prim.draw();
    }
};
