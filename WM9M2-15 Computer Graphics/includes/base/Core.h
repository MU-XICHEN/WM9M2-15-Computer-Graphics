#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <memory>
#include <unordered_map>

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

    // todo:remove
    ID3D12RootSignature *rootSignature();
    ID3D12Device5 *device();

private:
    // not to copy or move Core
    std::unique_ptr<CoreImpl> impl_;
};

class PSOManager
{
public:
    std::unordered_map<std::string, ID3D12PipelineState *> psos;

    void createPSO(Core *core, std::string name, ID3DBlob *vs, ID3DBlob *ps, D3D12_INPUT_LAYOUT_DESC layout)
    {
        if (psos.find(name) != psos.end())
        {
            return;
        }

        D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
        desc.InputLayout = layout;
        desc.pRootSignature = core->rootSignature();
        desc.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
        desc.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};

        D3D12_RASTERIZER_DESC rasterDesc = {};
        rasterDesc.FillMode = D3D12_FILL_MODE_SOLID;
        rasterDesc.CullMode = D3D12_CULL_MODE_NONE;
        rasterDesc.FrontCounterClockwise = FALSE;
        rasterDesc.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
        rasterDesc.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
        rasterDesc.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
        rasterDesc.DepthClipEnable = TRUE;
        rasterDesc.MultisampleEnable = FALSE;
        rasterDesc.AntialiasedLineEnable = FALSE;
        rasterDesc.ForcedSampleCount = 0;
        rasterDesc.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
        desc.RasterizerState = rasterDesc;

        D3D12_DEPTH_STENCIL_DESC depthStencilDesc = {};
        depthStencilDesc.DepthEnable = TRUE;
        depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
        depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
        depthStencilDesc.StencilEnable = FALSE;
        desc.DepthStencilState = depthStencilDesc;

        D3D12_BLEND_DESC blendDesc = {};
        blendDesc.AlphaToCoverageEnable = FALSE;
        blendDesc.IndependentBlendEnable = FALSE;
        const D3D12_RENDER_TARGET_BLEND_DESC defaultRenderTargetBlend = {
            FALSE, FALSE,
            D3D12_BLEND_ONE, D3D12_BLEND_ZERO, D3D12_BLEND_OP_ADD,
            D3D12_BLEND_ONE, D3D12_BLEND_ZERO, D3D12_BLEND_OP_ADD,
            D3D12_LOGIC_OP_NOOP,
            D3D12_COLOR_WRITE_ENABLE_ALL};
        for (int i = 0; i < D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT; i++)
        {
            blendDesc.RenderTarget[i] = defaultRenderTargetBlend;
        }
        desc.BlendState = blendDesc;

        desc.SampleMask = UINT_MAX;
        desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        desc.NumRenderTargets = 1;
        desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
        desc.SampleDesc.Count = 1;

        ID3D12PipelineState *pso;
        HRESULT hr = core->device()->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pso));

        if (FAILED(hr))
        {
            MessageBoxA(NULL, "Failed to create PSO", "Error", MB_OK);
            return;
        }

        psos.insert({name, pso});
    }

    void bind(Core *core, std::string name)
    {
        auto it = psos[name];
        core->getCommandList()->SetPipelineState(it);
    }
};