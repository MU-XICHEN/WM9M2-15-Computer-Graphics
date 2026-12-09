#pragma once

#include <d3d12.h>
#include <wrl/client.h>
#include <string>

namespace Alder
{
    class Texture
    {
    public:
        ID3D12Resource *resource() const { return resource_.Get(); }
        unsigned int heapOffset() const { return heapOffset_; }
        int width() const { return width_; }
        int height() const { return height_; }
        DXGI_FORMAT format() const { return format_; }

    private:
        friend class TextureManager;

        bool load(const std::string &filename);

        Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
        unsigned int heapOffset_ = 0;
        int width_ = 0;
        int height_ = 0;
        DXGI_FORMAT format_ = DXGI_FORMAT_R8G8B8A8_UNORM;
    };
}
