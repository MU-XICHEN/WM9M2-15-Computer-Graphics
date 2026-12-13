#pragma once

#include <d3d12.h>
#include <wrl/client.h>
#include <string>

namespace Alder
{
    class Texture
    {
    public:
        unsigned int heapOffset() const { return heapOffset_; }

    private:
        friend class TextureManager;

        bool load(const std::string &filename);

        Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
        unsigned int heapOffset_ = 0;
        DXGI_FORMAT format_ = DXGI_FORMAT_R8G8B8A8_UNORM;
    };
}
