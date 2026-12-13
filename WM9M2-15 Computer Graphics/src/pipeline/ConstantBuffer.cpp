#include <cstring>
#include <stdexcept>
#include <utility>

#include "pipeline/ConstantBuffer.h"
#include "pipeline/Pipeline.h"

namespace Alder
{
    ConstantBuffer::~ConstantBuffer()
    {
        if (constantBuffer_ && buffer_)
        {
            constantBuffer_->Unmap(0, NULL);
        }
    }

    ConstantBuffer &ConstantBuffer::operator=(ConstantBuffer &&other) noexcept
    {
        if (this != &other)
        {
            if (constantBuffer_ && buffer_)
                constantBuffer_->Unmap(0, NULL);

            cbSizeInBytes_ = other.cbSizeInBytes_;
            maxDrawCalls_ = other.maxDrawCalls_;
            offsetIndex_ = other.offsetIndex_;
            bindPoint_ = other.bindPoint_;

            constantBufferData_ = std::move(other.constantBufferData_);
            constantBuffer_ = std::move(other.constantBuffer_);

            buffer_ = std::exchange(other.buffer_, nullptr);
        }
        return *this;
    }

    ConstantBuffer::ConstantBuffer(ConstantBuffer &&other) noexcept
    {
        *this = std::move(other);
    }

    void ConstantBuffer::init(unsigned int sizeInBytes, unsigned int maxDrawCalls)
    {
        // align each slot to 256 bytes for D3D12 constant buffers.
        cbSizeInBytes_ = (sizeInBytes + 255) & ~255;
        maxDrawCalls_ = maxDrawCalls;
        offsetIndex_ = 0;
        unsigned int cbSizeInBytesAligned = cbSizeInBytes_ * maxDrawCalls_;

        // create upload heap buffer for all ring slots.
        D3D12_HEAP_PROPERTIES heapProps = {};
        heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;
        heapProps.CreationNodeMask = 1;
        heapProps.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC cbDesc = {};
        cbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        cbDesc.Width = cbSizeInBytesAligned;
        cbDesc.Height = 1;
        cbDesc.DepthOrArraySize = 1;
        cbDesc.MipLevels = 1;
        cbDesc.SampleDesc.Count = 1;
        cbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        HRESULT hr = g_pipeline.device()->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &cbDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            NULL,
            IID_PPV_ARGS(&constantBuffer_));

        if (FAILED(hr))
            throw std::runtime_error("Failed to create constant buffer");

        // keep the buffer mapped for direct cpu writes.
        constantBuffer_->Map(0, NULL, reinterpret_cast<void **>(&buffer_));
    }

    void ConstantBuffer::update(const std::string &varName, const void *data)
    {
        // copy variable data into the current ring slot.
        auto it = constantBufferData_.find(varName);
        if (it != constantBufferData_.end())
        {
            const ConstantBufferVariable &cbVariable = it->second;
            const size_t offset = static_cast<size_t>(offsetIndex_) * cbSizeInBytes_;
            memcpy(&buffer_[offset + cbVariable.offset], data, cbVariable.size);
        }
    }

    D3D12_GPU_VIRTUAL_ADDRESS ConstantBuffer::getGPUAddress() const
    {
        return constantBuffer_->GetGPUVirtualAddress() + (static_cast<UINT64>(offsetIndex_) * cbSizeInBytes_);
    }

    void ConstantBuffer::next()
    {
        ++offsetIndex_;
        if (offsetIndex_ >= maxDrawCalls_)
        {
            offsetIndex_ = 0;
        }
    }
}
