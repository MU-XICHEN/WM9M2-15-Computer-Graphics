#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <memory>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

/**
 * IID_PPV_ARGS
 * eg. IID_PPV_ARGS(&adapter_)
 */

class CoreImpl;

// Implementation for pipeline.
class Core
{

    friend class ScreenSpaceTriangle;

public:
    Core();
    ~Core();

    void init(HWND hwnd, int width, int height);
    void resetCommandLists();
    ID3D12GraphicsCommandList4 *getCommandList();
    void runCommandList();
    void beginFrame();
    void finishFrame();
    void flushGraphicsQueue();
    void uploadResource(ID3D12Resource *dstResource,
                        const void *data,
                        unsigned int size,
                        D3D12_RESOURCE_STATES targetState,
                        D3D12_PLACED_SUBRESOURCE_FOOTPRINT *texFootprint = NULL);
    void beginRenderPass();

    ID3D12RootSignature *rootSignature();
    ID3D12Device5 *device();

private:
    // not to copy or move Core
    std::unique_ptr<CoreImpl> impl_;
};
