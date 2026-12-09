#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <memory>
#include <algorithm>

#include "base/Singleton.h"
#include "pipeline/DescriptorHeap.h"
#include "pipeline/Shader.h"

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

// relavant constants and helper functions for shader slot management

#define CB_VS_SLOT_COUNT 2
#define CB_PS_SLOT_COUNT 2
#define SRV_TABLE_SLOT_COUNT 1

#define CB_VS_SLOT_INDEX 0
#define CB_PS_SLOT_INDEX (CB_VS_SLOT_INDEX + CB_VS_SLOT_COUNT)
#define SRV_TABLE_SLOT_INDEX (CB_PS_SLOT_INDEX + CB_PS_SLOT_COUNT)

namespace Alder
{
    inline unsigned int registerCount()
    {
        int maxCount = 0;
        maxCount = (std::max)(maxCount, CB_VS_SLOT_COUNT);
        maxCount = (std::max)(maxCount, CB_PS_SLOT_COUNT);
        maxCount = (std::max)(maxCount, SRV_TABLE_SLOT_COUNT);
        return maxCount;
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
        DescriptorHeap &srvHeap();
        unsigned int frameIndex();

    private:
        std::unique_ptr<PipelineImpl> impl_ = nullptr;
    };

    extern Pipeline g_pipeline;
}
