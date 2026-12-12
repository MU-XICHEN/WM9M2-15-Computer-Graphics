#pragma once

#include <d3d12.h>
#include <memory>
#include <string>

#include "base/Singleton.h"

namespace Alder
{
    struct PSOManagerImpl;

    enum class BlendMode
    {
        Opaque,
        Alpha,
        Additive
    };

    struct PSOState
    {
        D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_NONE;
        D3D12_COMPARISON_FUNC depthFunc = D3D12_COMPARISON_FUNC_LESS;
        bool depthWrite = true;
        BlendMode blendMode = BlendMode::Opaque;
    };

    class PSOManager : public Singleton
    {
    public:
        PSOManager() noexcept;
        virtual ~PSOManager();

        void startUp() override;
        void shutDown() override;

        void createPSO(const std::string &name, ID3DBlob *vs, ID3DBlob *ps, D3D12_INPUT_LAYOUT_DESC layout,
                       const PSOState &state = {});
        void bind(const std::string &name);

    private:
        std::unique_ptr<PSOManagerImpl> impl_ = nullptr;
    };

    extern PSOManager g_pso_manager;
}
