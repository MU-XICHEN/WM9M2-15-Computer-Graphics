#include <stdexcept>

#include "pipeline/DescriptorHeap.h"

namespace Alder
{
    void DescriptorHeap::init(ID3D12Device *device, unsigned int numDescriptors)
    {
        // create shader-visible descriptor heap and cache start handles.
        D3D12_DESCRIPTOR_HEAP_DESC desc = {};
        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        desc.NumDescriptors = numDescriptors;
        desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

        HRESULT hr = device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&heap_));
        if (FAILED(hr))
            throw std::runtime_error("Failed to create descriptor heap");

        cpuHandle_ = heap_->GetCPUDescriptorHandleForHeapStart();
        gpuHandle_ = heap_->GetGPUDescriptorHandleForHeapStart();
        incrementSize_ = device->GetDescriptorHandleIncrementSize(desc.Type);
        used_ = 0;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE DescriptorHeap::nextCPUHandle(unsigned int &heapOffset)
    {
        // keep the slot index for later GPU handle lookup
        heapOffset = used_++;
        return {cpuHandle_.ptr + static_cast<SIZE_T>(heapOffset) * incrementSize_};
    }

    D3D12_GPU_DESCRIPTOR_HANDLE DescriptorHeap::getGPUHandle(unsigned int heapOffset) const
    {
        return {gpuHandle_.ptr + static_cast<UINT64>(heapOffset) * incrementSize_};
    }
}
