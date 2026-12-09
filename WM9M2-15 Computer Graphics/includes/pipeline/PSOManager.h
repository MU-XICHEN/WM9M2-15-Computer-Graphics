#pragma once

#include <d3d12.h>
#include <memory>
#include <string>

#include "base/Singleton.h"

namespace Alder
{
    struct PSOManagerImpl;

    class PSOManager : public Singleton
    {
    public:
        PSOManager() noexcept;
        virtual ~PSOManager();

        void startUp() override;
        void shutDown() override;

        void createPSO(const std::string &name, ID3DBlob *vs, ID3DBlob *ps, D3D12_INPUT_LAYOUT_DESC layout);
        void bind(const std::string &name);

    private:
        std::unique_ptr<PSOManagerImpl> impl_ = nullptr;
    };

    extern PSOManager g_pso_manager;
}
