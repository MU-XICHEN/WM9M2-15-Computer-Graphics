#pragma once

#include <d3d12.h>
#include <wrl/client.h>
#include <map>
#include <string>

namespace Alder
{
    using Microsoft::WRL::ComPtr;

    struct ConstantBufferVariable
    {
        unsigned int offset;
        unsigned int size;
    };

    typedef std::map<std::string, ConstantBufferVariable> ConstantBufferData;

    // reuse buffer slots in a fixed loop.
    class ConstantBuffer
    {
    public:
        ConstantBuffer() = default;
        virtual ~ConstantBuffer();

        // prevent copies so two objects cannot own the same buffer.
        ConstantBuffer(const ConstantBuffer &) = delete;
        ConstantBuffer &operator=(const ConstantBuffer &) = delete;

        // for std::vector::push_back
        ConstantBuffer(ConstantBuffer &&other) noexcept;
        ConstantBuffer &operator=(ConstantBuffer &&other) noexcept;

        void init(unsigned int sizeInBytes, unsigned int maxDrawCalls = 1024);
        void update(const std::string &varName, const void *data);
        D3D12_GPU_VIRTUAL_ADDRESS getGPUAddress() const;
        void next();

        void setBindPoint(unsigned int bindPoint) { bindPoint_ = bindPoint; }
        unsigned int bindPoint() const { return bindPoint_; }

        void insertCbData(const std::string &varName,
                          const ConstantBufferVariable &cbVariable) { constantBufferData_.insert({varName, cbVariable}); }

    private:
        ConstantBufferData constantBufferData_{};
        ComPtr<ID3D12Resource> constantBuffer_ = nullptr;
        unsigned char *buffer_ = nullptr;
        unsigned int cbSizeInBytes_ = 0;
        unsigned int maxDrawCalls_ = 0;
        unsigned int offsetIndex_ = 0;
        unsigned int bindPoint_ = 0;
    };
}
