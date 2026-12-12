#include <GEHeader/GE_Math.h>
#include <stdexcept>
#include <vector>
#include <wrl/client.h>

#include "pipeline/Pipeline.h"
#include "pipeline/Helpers.h"

using Microsoft::WRL::ComPtr;

extern "C"
{
    _declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
}

namespace Alder
{
    // PipelineImpl is the implementation class for Pipeline,
    // making sure that pipeline only exports necessary interfaces to the user.
    class PipelineImpl
    {

        friend class Pipeline;

    public:
        Pipeline *host_ = nullptr;
        ComPtr<IDXGIFactory6> factory_;

        explicit PipelineImpl(Pipeline *host)
            : host_(host) {}

        ~PipelineImpl()
        {
            if (graphicsQueue_)
            {
                flushGraphicsQueue();
            }
        }
        void initialize(HWND hwnd, int width, int height)
        {

            // create factory
            CreateDXGIFactory1(IID_PPV_ARGS(&factory_));

            initializeState(hwnd, width, height);

            initializeDevice();

            initSrvHeap();

            initializeCommandQueues();

            initSwapchain();

            initializeAllocatorAndCommandLists();

            initBackbuffers();

            initFence();

            initDsv();

            initViewport();

            initRootSignature();

            // release factory.
            factory_.Reset();
        }

    private:
        int width_ = 0;
        int height_ = 0;
        HWND hwnd_ = nullptr;
        int bufferCount_ = 2;
        float clearColor_[4] = {0.0f, 0.0f, 1.0f, 1.0f};

        ComPtr<IDXGIAdapter1> adapter_;
        ComPtr<ID3D12Device5> device_;
        ComPtr<ID3D12CommandQueue> graphicsQueue_;
        ComPtr<ID3D12CommandQueue> copyQueue_;
        ComPtr<ID3D12CommandQueue> computeQueue_;
        GPUFence graphicsQueueFence_[2];
        ComPtr<IDXGISwapChain3> swapchain_;

        ComPtr<ID3D12CommandAllocator> graphicsCommandAllocator_[2];
        ComPtr<ID3D12GraphicsCommandList4> graphicsCommandList_[2];

        ComPtr<ID3D12DescriptorHeap> backbufferHeap_;
        std::vector<ComPtr<ID3D12Resource>> backbuffers_;

        ComPtr<ID3D12DescriptorHeap> dsvHeap_;
        ComPtr<ID3D12Resource> dsRes_;
        D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_ = {};

        ComPtr<ID3D12RootSignature> rootSignature_;
        DescriptorHeap srvHeap_;

        // viewport and scissor rect
        D3D12_VIEWPORT viewport_ = {};
        D3D12_RECT scissorRect_ = {};

        void initFence()
        {
            graphicsQueueFence_[0].create(device_.Get());
            graphicsQueueFence_[1].create(device_.Get());
        }

        void initializeState(HWND hwnd, int width, int height)
        {
            hwnd_ = hwnd;
            width_ = width;
            height_ = height;
        }

        void initializeDevice()
        {
            // enumerate adapters
            std::vector<ComPtr<IDXGIAdapter1>> adapters;
            ComPtr<IDXGIAdapter1> adapterf;
            int i = 0;
            // ReleaseAndGetAddressOf makes sure the ComPtr of previous adapter is released before getting the new one.
            while (factory_->EnumAdapters1(i, adapterf.ReleaseAndGetAddressOf()) != DXGI_ERROR_NOT_FOUND)
            {
                adapters.push_back(std::move(adapterf));
                ++i;
            }
            // find best adapter
            long long maxVideoMemory = 0;
            int useAdapterIndex = 0;
            for (int j = 0; j < adapters.size(); ++j)
            {
                DXGI_ADAPTER_DESC1 desc = {};
                adapters[j]->GetDesc1(&desc);
                if (desc.DedicatedVideoMemory > maxVideoMemory)
                {
                    maxVideoMemory = desc.DedicatedVideoMemory;
                    useAdapterIndex = j;
                }
            }
            if (!adapters.empty())
            {
                adapter_ = adapters[useAdapterIndex];
            }

            // device
            D3D12CreateDevice(adapter_.Get(), D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(&device_));
        }

        void initSrvHeap()
        {
            srvHeap_.init(device_.Get(), 16384);
        }

        void initSwapchain()
        {
            // swapchain
            DXGI_SWAP_CHAIN_DESC1 scDesc = {};
            scDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            scDesc.Width = width_;
            scDesc.Height = height_;
            scDesc.SampleDesc.Count = 1;
            scDesc.SampleDesc.Quality = 0;
            scDesc.BufferCount = bufferCount_;
            scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            // FLIP_DISCARD: discard the contents of the back buffer after presenting.
            // because ClearRenderTargetView in beginFrame will clear the back buffer anyway,
            // so contents of last frame's back buffer can be discarded.
            scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

            ComPtr<IDXGISwapChain1> swapchain1;
            factory_->CreateSwapChainForHwnd(graphicsQueue_.Get(), hwnd_, &scDesc, nullptr, nullptr, &swapchain1);
            swapchain1.As(&swapchain_);
        }

        void initializeCommandQueues()
        {
            // command queues
            D3D12_COMMAND_QUEUE_DESC desc = {};
            desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
            device_->CreateCommandQueue(&desc, IID_PPV_ARGS(&graphicsQueue_));

            D3D12_COMMAND_QUEUE_DESC desc1 = {};

            desc1.Type = D3D12_COMMAND_LIST_TYPE_COPY;
            device_->CreateCommandQueue(&desc1, IID_PPV_ARGS(&copyQueue_));

            D3D12_COMMAND_QUEUE_DESC desc2 = {};

            desc2.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
            device_->CreateCommandQueue(&desc2, IID_PPV_ARGS(&computeQueue_));
        }

        void initializeAllocatorAndCommandLists()
        {
            // command allocators and command lists for graphics queue
            // allocators store the memory for commands.
            device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                            IID_PPV_ARGS(&graphicsCommandAllocator_[0]));
            device_->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE,
                                        IID_PPV_ARGS(&graphicsCommandList_[0]));

            device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                            IID_PPV_ARGS(&graphicsCommandAllocator_[1]));
            device_->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE,
                                        IID_PPV_ARGS(&graphicsCommandList_[1]));
        }

        void initBackbuffers()
        {
            // create descriptor heap
            D3D12_DESCRIPTOR_HEAP_DESC renderTargetViewHeapDesc = {};
            renderTargetViewHeapDesc.NumDescriptors = bufferCount_;
            renderTargetViewHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
            device_->CreateDescriptorHeap(&renderTargetViewHeapDesc, IID_PPV_ARGS(&backbufferHeap_));
            // get first slot.
            D3D12_CPU_DESCRIPTOR_HANDLE renderTargetViewHandle = backbufferHeap_->GetCPUDescriptorHandleForHeapStart();
            unsigned int renderTargetViewDescriptorSize = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

            backbuffers_.resize(bufferCount_);
            for (int i = 0; i < bufferCount_; i++)
            {
                swapchain_->GetBuffer(i, IID_PPV_ARGS(&backbuffers_[i]));
                D3D12_RENDER_TARGET_VIEW_DESC rtvDesc = {};
                rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
                // bind render target view to corresponding slot in the descriptor heap.
                device_->CreateRenderTargetView(backbuffers_[i].Get(), &rtvDesc, renderTargetViewHandle);
                renderTargetViewHandle.ptr += renderTargetViewDescriptorSize;
            }
        }

        void initDsv()
        {
            // dsv
            D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc;
            memset(&dsvHeapDesc, 0, sizeof(D3D12_DESCRIPTOR_HEAP_DESC));
            dsvHeapDesc.NumDescriptors = 1;
            dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
            dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
            device_->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsvHeap_));
            dsvHandle_ = dsvHeap_->GetCPUDescriptorHandleForHeapStart();

            D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
            dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;                // Each pixel stores a 32-bit float depth value.
            dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D; // SampleDesc.Count == 1
            dsvDesc.Flags = D3D12_DSV_FLAG_NONE;

            D3D12_CLEAR_VALUE depthClearValue = {};
            depthClearValue.Format = DXGI_FORMAT_D32_FLOAT;
            depthClearValue.DepthStencil.Depth = 1.0f;
            depthClearValue.DepthStencil.Stencil = 0;

            D3D12_HEAP_PROPERTIES heapprops = {};
            /**
             * TYPE_DEFAULT(VRAM): GPU local memory, optimal for GPU access.
             * TYPE_UPLOAD(RAM): CPU accessible memory, optimal for uploading data to GPU.
             *  - will copy data from UPLOAD heap to DEFAULT heap for GPU access.
             * TYPE_READBACK(RAM): CPU accessible memory, optimal for reading data back from GPU.
             */
            heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
            heapprops.CreationNodeMask = 1;
            heapprops.VisibleNodeMask = 1;

            D3D12_RESOURCE_DESC dsResDesc = {};
            dsResDesc.Format = DXGI_FORMAT_D32_FLOAT;
            dsResDesc.Width = width_;
            dsResDesc.Height = height_;
            dsResDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
            dsResDesc.DepthOrArraySize = 1;
            dsResDesc.MipLevels = 1;
            dsResDesc.SampleDesc.Count = 1;
            dsResDesc.SampleDesc.Quality = 0;
            dsResDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
            dsResDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

            device_->CreateCommittedResource(
                &heapprops,
                D3D12_HEAP_FLAG_NONE,
                &dsResDesc,
                D3D12_RESOURCE_STATE_DEPTH_WRITE,
                &depthClearValue,
                IID_PPV_ARGS(&dsRes_));

            device_->CreateDepthStencilView(dsRes_.Get(), &dsvDesc, dsvHandle_);
        }

        void initViewport()
        {
            viewport_.TopLeftX = 0.0f;
            viewport_.TopLeftY = 0.0f;
            viewport_.Width = static_cast<float>(width_);
            viewport_.Height = static_cast<float>(height_);
            viewport_.MinDepth = 0.0f;
            viewport_.MaxDepth = 1.0f;

            scissorRect_.left = 0;
            scissorRect_.top = 0;
            scissorRect_.right = width_;
            scissorRect_.bottom = height_;
        }

        void initRootSignature()
        {
            unsigned int slotCount = CB_VS_SLOT_COUNT + CB_PS_SLOT_COUNT + SRV_TABLE_SLOT_COUNT;
            std::vector<D3D12_ROOT_PARAMETER> parameters(slotCount);

            for (unsigned i = 0; i < CB_VS_SLOT_COUNT; ++i)
            {
                auto &parameter = parameters[i];
                parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
                parameter.Descriptor.ShaderRegister = i;
                parameter.Descriptor.RegisterSpace = 0;
                parameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
            }

            unsigned int offset = CB_VS_SLOT_COUNT;
            for (unsigned i = 0; i < CB_PS_SLOT_COUNT; ++i)
            {
                auto &parameter = parameters[offset + i];
                parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
                parameter.Descriptor.ShaderRegister = i;
                parameter.Descriptor.RegisterSpace = 0;
                parameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
            }

            // give each pixel texture register its own table so SRVs can be bound independently.
            D3D12_DESCRIPTOR_RANGE srvRanges[SRV_TABLE_SLOT_COUNT] = {};
            for (unsigned i = 0; i < SRV_TABLE_SLOT_COUNT; ++i)
            {
                auto &range = srvRanges[i];
                range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
                range.NumDescriptors = 1;
                range.BaseShaderRegister = i;

                auto &table = parameters[SRV_TABLE_SLOT_INDEX + i];
                table.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
                table.DescriptorTable.NumDescriptorRanges = 1;
                table.DescriptorTable.pDescriptorRanges = &range;
                table.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
            }

            // use linear filtering and wrap addressing at s0
            D3D12_STATIC_SAMPLER_DESC staticSampler = {};
            staticSampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
            staticSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            staticSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            staticSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            staticSampler.MaxAnisotropy = 1;
            staticSampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
            staticSampler.BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_BLACK;
            staticSampler.MaxLOD = D3D12_FLOAT32_MAX;
            staticSampler.ShaderRegister = 0;
            staticSampler.RegisterSpace = 0;
            staticSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

            D3D12_ROOT_SIGNATURE_DESC desc = {};
            desc.NumParameters = slotCount;
            desc.pParameters = parameters.data();
            desc.NumStaticSamplers = 1;
            desc.pStaticSamplers = &staticSampler;
            desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

            ComPtr<ID3DBlob> serialized;
            ComPtr<ID3DBlob> error;
            HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &serialized, &error);
            if (error)
                OutputDebugStringA(static_cast<const char *>(error->GetBufferPointer()));
            if (FAILED(hr))
                throw std::runtime_error("Failed to serialize root signature");

            hr = device_->CreateRootSignature(0,
                                              serialized->GetBufferPointer(),
                                              serialized->GetBufferSize(),
                                              IID_PPV_ARGS(&rootSignature_));
            if (FAILED(hr))
                throw std::runtime_error("Failed to create root signature");
        }

        /**
         * Uploads data from CPU memory to a GPU resource.
         */
        void uploadResource(ID3D12Resource *dstResource,
                            const void *data,
                            unsigned int size,
                            D3D12_RESOURCE_STATES targetState,
                            D3D12_PLACED_SUBRESOURCE_FOOTPRINT *texFootprint = NULL)
        {
            /**
             * Note:
             * the state of `dstResource` now is D3D12_RESOURCE_STATE_COPY_DEST(writable),
             * which is promoted from D3D12_RESOURCE_STATE_COMMON automatically.
             */

            resetCommandLists();

            D3D12_HEAP_PROPERTIES heapProps = {};
            heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

            ID3D12Resource *uploadBuffer;
            D3D12_RESOURCE_DESC bufferDesc = {};
            bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            bufferDesc.Width = size;
            bufferDesc.Height = 1;
            bufferDesc.DepthOrArraySize = 1;
            bufferDesc.MipLevels = 1;
            bufferDesc.SampleDesc.Count = 1;
            bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

            // create an upload buffer.
            device_->CreateCommittedResource(&heapProps,
                                             D3D12_HEAP_FLAG_NONE,
                                             &bufferDesc,
                                             D3D12_RESOURCE_STATE_GENERIC_READ,
                                             NULL,
                                             IID_PPV_ARGS(&uploadBuffer));

            // map the upload buffer to current CPU address space, which allows CPU to write data into it.
            void *mappeddata = NULL;
            uploadBuffer->Map(0, NULL, &mappeddata);
            memcpy(mappeddata, data, size); // write data to the upload buffer by using mapped pointer(mappeddata).
            uploadBuffer->Unmap(0, NULL);

            // add copy commands to the command list.
            if (texFootprint != NULL)
            {
                D3D12_TEXTURE_COPY_LOCATION src = {};
                src.pResource = uploadBuffer;
                src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
                src.PlacedFootprint = *texFootprint;

                D3D12_TEXTURE_COPY_LOCATION dst = {};
                dst.pResource = dstResource;
                dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
                dst.SubresourceIndex = 0;

                // copy texture.
                getCommandList()->CopyTextureRegion(&dst, 0, 0, 0, &src, NULL);
            }
            else
            {
                // copy buffer.
                getCommandList()->CopyBufferRegion(dstResource, 0, uploadBuffer, 0, size);
            }

            // transition resource's state, eg. to XXX_VERTEX_AND_CONSTANT_BUFFER(read only),
            // which tells the GPU that the resource is ready for the next usage.
            Barrier::add(dstResource, D3D12_RESOURCE_STATE_COPY_DEST, targetState, getCommandList());

            runCommandList();

            flushGraphicsQueue();

            uploadBuffer->Release();
            uploadBuffer = nullptr;
        }

        void resetCommandLists()
        {
            unsigned int frameIndex = swapchain_->GetCurrentBackBufferIndex();
            graphicsCommandAllocator_[frameIndex]->Reset();
            graphicsCommandList_[frameIndex]->Reset(graphicsCommandAllocator_[frameIndex].Get(), nullptr);
        }

        unsigned int frameIndex()
        {
            return swapchain_->GetCurrentBackBufferIndex();
        }

        ID3D12GraphicsCommandList4 *getCommandList()
        {
            unsigned int frameIndex = swapchain_->GetCurrentBackBufferIndex();
            return graphicsCommandList_[frameIndex].Get();
        }

        void runCommandList()
        {
            getCommandList()->Close(); // control command list state.
            ID3D12CommandList *lists[] = {getCommandList()};
            graphicsQueue_->ExecuteCommandLists(1, lists);
        }

        void flushGraphicsQueue()
        {
            // When exiting(destroying the Pipeline instance), ensure all GPU work is completed before closing the application.
            // Otherwise, resources like allocator_, backbuffers which are still in use by the GPU
            // may be released.

            // signal is similar as ExecuteCommandLists which adds a command to the GPU queue.
            // so what flushGraphicsQueue() does is to add a signal command and wait for its completion.
            graphicsQueueFence_[0].signal(graphicsQueue_.Get());
            graphicsQueueFence_[0].wait();
        }

        void beginFrame()
        {
            unsigned int frameIndex = swapchain_->GetCurrentBackBufferIndex();
            /**
             * ❗Note:
             * wait() doesn't wait for N-1 frame's signal, but for the N-2 frame's signal.
             */
            graphicsQueueFence_[frameIndex].wait();
            resetCommandLists();

            D3D12_CPU_DESCRIPTOR_HANDLE renderTargetViewHandle =
                backbufferHeap_->GetCPUDescriptorHandleForHeapStart();

            unsigned int renderTargetViewDescriptorSize =
                device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

            renderTargetViewHandle.ptr += frameIndex * renderTargetViewDescriptorSize;

            // control the resource state, eg. only readable or writable at a given time.
            // STATE_PRESENT: only readable.
            // STATE_RENDER_TARGET: writable.
            Barrier::add(backbuffers_[frameIndex].Get(), D3D12_RESOURCE_STATE_PRESENT,
                         D3D12_RESOURCE_STATE_RENDER_TARGET, getCommandList());

            // make sure that output results to the correct render/depth targets.
            // renderTargetViewHandle specifies the corresponding render target in swap chain.
            getCommandList()->OMSetRenderTargets(1, &renderTargetViewHandle, FALSE, &dsvHandle_);

            getCommandList()->ClearRenderTargetView(renderTargetViewHandle, clearColor_, 0, NULL);
            getCommandList()->ClearDepthStencilView(dsvHandle_, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, NULL);
        }

        void finishFrame()
        {
            unsigned int frameIndex = swapchain_->GetCurrentBackBufferIndex();
            // transition the writable buffer to readable state for presentation.
            Barrier::add(backbuffers_[frameIndex].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT, getCommandList());
            runCommandList();
            graphicsQueueFence_[frameIndex].signal(graphicsQueue_.Get());
            // first parameter: 1 -> VSync
            swapchain_->Present(1, 0);
        }

        void beginRenderPass()
        {
            getCommandList()->RSSetViewports(1, &viewport_);
            getCommandList()->RSSetScissorRects(1, &scissorRect_);
            getCommandList()->SetGraphicsRootSignature(rootSignature_.Get());

            ID3D12DescriptorHeap *heaps[] = {srvHeap_.heap()};
            getCommandList()->SetDescriptorHeaps(1, heaps);
        }
    };

    // Pipeline class implementation
    Pipeline::Pipeline() = default;
    Pipeline::~Pipeline() = default;

    void Pipeline::startUp() { impl_ = std::make_unique<PipelineImpl>(this); }
    void Pipeline::shutDown() { impl_.reset(); }

    // Use PipelineImpl to wrap details of Direct3D, providing a simplified interface for Pipeline class.
    ID3D12Device5 *Pipeline::device() { return impl_->device_.Get(); }
    ID3D12RootSignature *Pipeline::rootSignature() { return impl_->rootSignature_.Get(); }
    DescriptorHeap &Pipeline::srvHeap() { return impl_->srvHeap_; }
    unsigned int Pipeline::frameIndex() { return impl_->frameIndex(); }

    void Pipeline::init(HWND hwnd, int width, int height) { impl_->initialize(hwnd, width, height); }
    void Pipeline::resetCommandLists() { impl_->resetCommandLists(); }
    ID3D12GraphicsCommandList4 *Pipeline::getCommandList() { return impl_->getCommandList(); }
    void Pipeline::runCommandList() { impl_->runCommandList(); }
    void Pipeline::beginFrame() { impl_->beginFrame(); }
    void Pipeline::finishFrame() { impl_->finishFrame(); }
    void Pipeline::flushGraphicsQueue() { impl_->flushGraphicsQueue(); }
    void Pipeline::uploadResource(ID3D12Resource *dstResource,
                                  const void *data,
                                  unsigned int size,
                                  D3D12_RESOURCE_STATES targetState,
                                  D3D12_PLACED_SUBRESOURCE_FOOTPRINT *texFootprint)
    {
        impl_->uploadResource(dstResource, data, size, targetState, texFootprint);
    }

    void Pipeline::beginRenderPass() { impl_->beginRenderPass(); }

    void Pipeline::setClearColor(float r, float g, float b, float a)
    {
        impl_->clearColor_[0] = r;
        impl_->clearColor_[1] = g;
        impl_->clearColor_[2] = b;
        impl_->clearColor_[3] = a;
    }
}
