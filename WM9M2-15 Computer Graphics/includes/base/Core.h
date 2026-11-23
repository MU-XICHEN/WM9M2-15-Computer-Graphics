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

class Core
{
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

private:
    // not to copy or move Core
    std::unique_ptr<CoreImpl> impl_;
};
