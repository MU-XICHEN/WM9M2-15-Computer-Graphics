#pragma once

#include <d3d12.h>
#include <wrl/client.h>

class Cube
{
public:
    bool init();
    void draw() const;
    D3D12_INPUT_LAYOUT_DESC inputLayout() const;

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexBuffer_;
    D3D12_VERTEX_BUFFER_VIEW vbView_ = {};
};
