#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <memory>

#include "base/Singleton.h"
#include "pipeline/Shader.h"

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

#define CB_VS_SLOT_COUNT 2
#define CB_PS_SLOT_COUNT 2

inline unsigned int registerCount()
{
    return (std::max)(CB_VS_SLOT_COUNT, CB_PS_SLOT_COUNT);
}

inline unsigned int slotIndex(ShaderType type)
{
    return type == ShaderType::Vertex ? 0 : CB_VS_SLOT_COUNT;
}

/**
 * IID_PPV_ARGS
 * eg. IID_PPV_ARGS(&adapter_)
 */

class PipelineImpl;

// Implementation for pipeline.
class Pipeline : public Singleton
{

public:
    Pipeline();
    virtual ~Pipeline();

    void startUp() override;
    void shutDown() override;

    void init(HWND hwnd, int width, int height);
    ID3D12GraphicsCommandList4 *getCommandList();
    void resetCommandLists();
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
    void setClearColor(float r, float g, float b, float a);

    ID3D12RootSignature *rootSignature();
    ID3D12Device5 *device();
    unsigned int frameIndex();

private:
    std::unique_ptr<PipelineImpl> impl_ = nullptr;
};

extern Pipeline g_pipeline;
