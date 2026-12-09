#pragma once
#include <wrl/client.h>
#include <d3d12.h>

namespace Alder
{
    using Microsoft::WRL::ComPtr;

    // Helper class.
    class Barrier
    {
    public:
        static void add(ID3D12Resource *res, D3D12_RESOURCE_STATES first,
                        D3D12_RESOURCE_STATES second, ID3D12GraphicsCommandList4 *commandList)
        {
            D3D12_RESOURCE_BARRIER rb = {};
            rb.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            rb.Transition.pResource = res;
            rb.Transition.StateBefore = first;
            rb.Transition.StateAfter = second;
            rb.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            // add a barrier command to the commans list.
            commandList->ResourceBarrier(1, &rb);
        }
    };

    class GPUFence
    {
    public:
        GPUFence() = default;
        ~GPUFence()
        {
            CloseHandle(eventHandle_);
            eventHandle_ = nullptr;
        }

        ID3D12Fence *fence() const { return fence_.Get(); }

        void create(ID3D12Device5 *device)
        {
            device->CreateFence(value_, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
            eventHandle_ = CreateEvent(NULL, FALSE, FALSE, NULL);
        }

        void signal(ID3D12CommandQueue *queue)
        {
            queue->Signal(fence_.Get(), ++value_);
        }

        void wait()
        {
            if (fence_->GetCompletedValue() < value_)
            {
                fence_->SetEventOnCompletion(value_, eventHandle_);
                WaitForSingleObject(eventHandle_, INFINITE);
            }
        }

    private:
        ComPtr<ID3D12Fence> fence_;
        HANDLE eventHandle_ = nullptr;
        UINT64 value_ = 0;
    };
}
