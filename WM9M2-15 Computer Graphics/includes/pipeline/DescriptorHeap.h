#pragma once

#include <d3d12.h>
#include <wrl/client.h>

namespace Alder
{
    class DescriptorHeap
    {
    public:
        DescriptorHeap() = default;
        DescriptorHeap(const DescriptorHeap &) = delete;
        DescriptorHeap &operator=(const DescriptorHeap &) = delete;

        void init(ID3D12Device *device, unsigned int numDescriptors);
        D3D12_CPU_DESCRIPTOR_HANDLE nextCPUHandle(unsigned int &heapOffset);
        D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(unsigned int heapOffset) const;
        ID3D12DescriptorHeap *heap() const { return heap_.Get(); }

    private:
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> heap_;
        D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle_ = {};
        D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle_ = {};
        unsigned int incrementSize_ = 0;
        unsigned int used_ = 0;
    };
}
