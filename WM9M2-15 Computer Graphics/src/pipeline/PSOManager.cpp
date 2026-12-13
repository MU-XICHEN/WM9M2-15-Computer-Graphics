#include <unordered_map>
#include <utility>
#include <wrl/client.h>

#include "pipeline/PSOManager.h"
#include "pipeline/Pipeline.h"

namespace Alder
{
    using Microsoft::WRL::ComPtr;

    struct PSOManagerImpl
    {
        std::unordered_map<std::string, ComPtr<ID3D12PipelineState>> psos_;
    };

    PSOManager::PSOManager() noexcept = default;
    PSOManager::~PSOManager() = default;

    void PSOManager::startUp()
    {
        impl_ = std::make_unique<PSOManagerImpl>();
    }

    void PSOManager::shutDown()
    {
        impl_.reset();
    }

    void PSOManager::createPSO(const std::string &name,
                               ID3DBlob *vs,
                               ID3DBlob *ps,
                               D3D12_INPUT_LAYOUT_DESC layout,
                               const PSOState &state)
    {
        // skip if this pipeline state is already cached.
        if (impl_->psos_.find(name) != impl_->psos_.end())
        {
            return;
        }

        D3D12_GRAPHICS_PIPELINE_STATE_DESC plDesc = {};
        plDesc.InputLayout = layout;
        plDesc.pRootSignature = g_pipeline.rootSignature();
        plDesc.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
        plDesc.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};

        // rasterizer desc.
        D3D12_RASTERIZER_DESC rasterDesc = {};
        rasterDesc.FillMode = D3D12_FILL_MODE_SOLID;
        rasterDesc.CullMode = state.cullMode;
        rasterDesc.FrontCounterClockwise = FALSE;
        rasterDesc.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
        rasterDesc.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
        rasterDesc.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
        rasterDesc.DepthClipEnable = TRUE;
        rasterDesc.MultisampleEnable = FALSE;
        rasterDesc.AntialiasedLineEnable = FALSE;
        rasterDesc.ForcedSampleCount = 0;
        rasterDesc.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
        plDesc.RasterizerState = rasterDesc;

        // depthstencil desc.
        D3D12_DEPTH_STENCIL_DESC depthStencilDesc = {};
        depthStencilDesc.DepthEnable = TRUE;
        depthStencilDesc.DepthWriteMask = state.depthWrite ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
        depthStencilDesc.DepthFunc = state.depthFunc;
        depthStencilDesc.StencilEnable = FALSE;
        plDesc.DepthStencilState = depthStencilDesc;

        // blend desc.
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

        auto &target = blendDesc.RenderTarget[0];
        if (state.blendMode == BlendMode::Alpha)
        {
            target.BlendEnable = TRUE;
            target.SrcBlend = D3D12_BLEND_SRC_ALPHA;
            target.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
            target.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
        }
        else if (state.blendMode == BlendMode::Additive)
        {
            // source and destination colors add directly.
            target.BlendEnable = TRUE;
            target.DestBlend = D3D12_BLEND_ONE;
            target.DestBlendAlpha = D3D12_BLEND_ONE;
        }
        plDesc.BlendState = blendDesc;

        // set output formats and create the graphics pso.
        plDesc.SampleMask = UINT_MAX;
        plDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        plDesc.NumRenderTargets = 1;
        plDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        plDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
        plDesc.SampleDesc.Count = 1;

        ComPtr<ID3D12PipelineState> pso;
        HRESULT hr = g_pipeline.device()
                         ->CreateGraphicsPipelineState(&plDesc,
                                                       IID_PPV_ARGS(&pso));

        if (FAILED(hr))
        {
            MessageBoxA(NULL, "Failed to create PSO", "Error", MB_OK);
            return;
        }

        impl_->psos_.emplace(name, std::move(pso));
    }

    void PSOManager::bind(const std::string &name)
    {
        auto it = impl_->psos_.find(name);
        if (it != impl_->psos_.end())
        {
            g_pipeline.getCommandList()->SetPipelineState(it->second.Get());
        }
    }
}
