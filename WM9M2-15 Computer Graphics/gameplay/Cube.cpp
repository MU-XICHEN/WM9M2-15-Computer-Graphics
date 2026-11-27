#include "Cube.h"
#include "pipeline/Pipeline.h"

bool Cube::init()
{
    // two triangles per face, 6 faces, 36 vertices in total.
    const CUBE_VERTEX vertices[] = {
        // Front (-Z).
        {{-0.5f, -0.5f, -0.5f}, {0, 0, -1}},
        {{-0.5f, 0.5f, -0.5f}, {0, 0, -1}},
        {{0.5f, 0.5f, -0.5f}, {0, 0, -1}},
        {{-0.5f, -0.5f, -0.5f}, {0, 0, -1}},
        {{0.5f, 0.5f, -0.5f}, {0, 0, -1}},
        {{0.5f, -0.5f, -0.5f}, {0, 0, -1}},
        // Back (+Z).
        {{-0.5f, -0.5f, 0.5f}, {0, 0, 1}},
        {{0.5f, -0.5f, 0.5f}, {0, 0, 1}},
        {{0.5f, 0.5f, 0.5f}, {0, 0, 1}},
        {{-0.5f, -0.5f, 0.5f}, {0, 0, 1}},
        {{0.5f, 0.5f, 0.5f}, {0, 0, 1}},
        {{-0.5f, 0.5f, 0.5f}, {0, 0, 1}},
        // Left (-X).
        {{-0.5f, -0.5f, 0.5f}, {-1, 0, 0}},
        {{-0.5f, 0.5f, 0.5f}, {-1, 0, 0}},
        {{-0.5f, 0.5f, -0.5f}, {-1, 0, 0}},
        {{-0.5f, -0.5f, 0.5f}, {-1, 0, 0}},
        {{-0.5f, 0.5f, -0.5f}, {-1, 0, 0}},
        {{-0.5f, -0.5f, -0.5f}, {-1, 0, 0}},
        // Right (+X).
        {{0.5f, -0.5f, -0.5f}, {1, 0, 0}},
        {{0.5f, 0.5f, -0.5f}, {1, 0, 0}},
        {{0.5f, 0.5f, 0.5f}, {1, 0, 0}},
        {{0.5f, -0.5f, -0.5f}, {1, 0, 0}},
        {{0.5f, 0.5f, 0.5f}, {1, 0, 0}},
        {{0.5f, -0.5f, 0.5f}, {1, 0, 0}},
        // Top (+Y).
        {{-0.5f, 0.5f, -0.5f}, {0, 1, 0}},
        {{-0.5f, 0.5f, 0.5f}, {0, 1, 0}},
        {{0.5f, 0.5f, 0.5f}, {0, 1, 0}},
        {{-0.5f, 0.5f, -0.5f}, {0, 1, 0}},
        {{0.5f, 0.5f, 0.5f}, {0, 1, 0}},
        {{0.5f, 0.5f, -0.5f}, {0, 1, 0}},
        // Bottom (-Y).
        {{-0.5f, -0.5f, 0.5f}, {0, -1, 0}},
        {{-0.5f, -0.5f, -0.5f}, {0, -1, 0}},
        {{0.5f, -0.5f, -0.5f}, {0, -1, 0}},
        {{-0.5f, -0.5f, 0.5f}, {0, -1, 0}},
        {{0.5f, -0.5f, -0.5f}, {0, -1, 0}},
        {{0.5f, -0.5f, 0.5f}, {0, -1, 0}}};

    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;
    heapProps.CreationNodeMask = 1;
    heapProps.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC vbDesc = {};
    vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    vbDesc.Width = sizeof(vertices);
    vbDesc.Height = 1;
    vbDesc.DepthOrArraySize = 1;
    vbDesc.MipLevels = 1;
    vbDesc.SampleDesc.Count = 1;
    vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    HRESULT hr = g_pipeline.device()->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &vbDesc,
        D3D12_RESOURCE_STATE_COMMON,
        NULL,
        IID_PPV_ARGS(&vertexBuffer_));

    if (FAILED(hr))
        return false;

    g_pipeline.uploadResource(vertexBuffer_.Get(), vertices, sizeof(vertices),
                              D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

    vbView_.BufferLocation = vertexBuffer_->GetGPUVirtualAddress();
    vbView_.StrideInBytes = sizeof(CUBE_VERTEX);
    vbView_.SizeInBytes = sizeof(vertices);

    return true;
}

D3D12_INPUT_LAYOUT_DESC Cube::inputLayout() const
{
    static const D3D12_INPUT_ELEMENT_DESC elements[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}};
    return {elements, 2};
}

void Cube::draw()
{
    g_pipeline.getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_pipeline.getCommandList()->IASetVertexBuffers(0, 1, &vbView_);
    g_pipeline.getCommandList()->DrawInstanced(36, 1, 0, 0);
}
