#include "base/Core.h"

extern "C"
{
    _declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
}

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
        commandList->ResourceBarrier(1, &rb);
    }
};

class GPUFence
{
public:
    ID3D12Fence *fence;
    HANDLE eventHandle;
    UINT64 value = 0;

    void create(ID3D12Device5 *device)
    {
        device->CreateFence(value, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
        eventHandle = CreateEvent(NULL, FALSE, FALSE, NULL);
    }

    void signal(ID3D12CommandQueue *queue)
    {
        queue->Signal(fence, ++value);
    }

    void wait()
    {
        if (fence->GetCompletedValue() < value)
        {
            fence->SetEventOnCompletion(value, eventHandle);
            WaitForSingleObject(eventHandle, INFINITE);
        }
    }

    ~GPUFence()
    {
        CloseHandle(eventHandle);
        fence->Release();
    }
};

class CoreImpl
{
public:
    explicit CoreImpl(Core *host)
        : host_(host) {}

    int width_;
    int height_;
    HWND hwnd_;
    int bufferCount_ = 2;

    IDXGIAdapter1 *adapter_;
    ID3D12Device5 *device_;
    ID3D12CommandQueue *graphicsQueue_;
    ID3D12CommandQueue *copyQueue_;
    ID3D12CommandQueue *computeQueue_;
    IDXGISwapChain3 *swapchain_;

    ID3D12CommandAllocator *graphicsCommandAllocator_[2];
    ID3D12GraphicsCommandList4 *graphicsCommandList_[2];

    ID3D12DescriptorHeap *backbufferHeap_;
    ID3D12Resource **backbuffers_;

    GPUFence graphicsQueueFence_[2];

    ID3D12DescriptorHeap *dsvHeap_;
    ID3D12Resource *dsv_;
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_;

    // viewport and scissor rect
    D3D12_VIEWPORT viewport_;
    D3D12_RECT scissorRect_;

    void initialize(HWND hwnd, int width, int height)
    {
        hwnd_ = hwnd;
        width_ = width;
        height_ = height;

        // enumetate adapters
        IDXGIAdapter1 *adapterf = nullptr;
        std::vector<IDXGIAdapter1 *> adapters;
        IDXGIFactory6 *factory = nullptr;
        CreateDXGIFactory1(__uuidof(IDXGIFactory6), (void **)&factory);
        int i = 0;
        while (factory->EnumAdapters1(i, &adapterf) != DXGI_ERROR_NOT_FOUND)
        {
            adapters.push_back(adapterf);
            ++i;
        }
        // find best adapter
        long long maxVideoMemory = 0;
        int useAdapterIndex = 0;
        for (int j = 0; j < adapters.size(); ++j)
        {
            DXGI_ADAPTER_DESC1 desc;
            adapters[j]->GetDesc1(&desc);
            if (desc.DedicatedVideoMemory > maxVideoMemory)
            {
                maxVideoMemory = desc.DedicatedVideoMemory;
                useAdapterIndex = j;
            }
        }
        adapter_ = adapters[useAdapterIndex];

        // device
        D3D12CreateDevice(adapter_, D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(&device_));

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

        // swapchain
        DXGI_SWAP_CHAIN_DESC1 scDesc = {};
        scDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scDesc.Width = width;
        scDesc.Height = height;
        scDesc.SampleDesc.Count = 1;
        scDesc.SampleDesc.Quality = 0;
        scDesc.BufferCount = bufferCount_;
        scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        // FLIP_DISCARD: discard the contents of the back buffer after presenting.
        scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        IDXGISwapChain1 *swapchain1 = nullptr;
        factory->CreateSwapChainForHwnd(graphicsQueue_, hwnd, &scDesc, nullptr, nullptr, &swapchain1);
        swapchain_ = static_cast<IDXGISwapChain3 *>(swapchain1);
        factory->Release();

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

        // backbuffers
        initBackbuffers();

        // fence
        graphicsQueueFence_[0].create(device_);
        graphicsQueueFence_[1].create(device_);

        // dsv
        initDsv();

        // viewport
        initViewport();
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

        backbuffers_ = new ID3D12Resource *[bufferCount_];
        for (unsigned int i = 0; i < bufferCount_; i++)
        {
            swapchain_->GetBuffer(i, IID_PPV_ARGS(&backbuffers_[i]));
            D3D12_RENDER_TARGET_VIEW_DESC rtvDesc = {};
            rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
            // bind render target view to corresponding slot in the descriptor heap.
            device_->CreateRenderTargetView(backbuffers_[i], &rtvDesc, renderTargetViewHandle);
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

        D3D12_DEPTH_STENCIL_VIEW_DESC depthStencilDesc = {};
        depthStencilDesc.Format = DXGI_FORMAT_D32_FLOAT;
        depthStencilDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
        depthStencilDesc.Flags = D3D12_DSV_FLAG_NONE;

        D3D12_CLEAR_VALUE depthClearValue = {};
        depthClearValue.Format = DXGI_FORMAT_D32_FLOAT;
        depthClearValue.DepthStencil.Depth = 1.0f;
        depthClearValue.DepthStencil.Stencil = 0;

        D3D12_HEAP_PROPERTIES heapprops = {};
        heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapprops.CreationNodeMask = 1;
        heapprops.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC dsvDesc = {};
        dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
        dsvDesc.Width = width_;
        dsvDesc.Height = height_;
        dsvDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        dsvDesc.DepthOrArraySize = 1;
        dsvDesc.MipLevels = 1;
        dsvDesc.SampleDesc.Count = 1;
        dsvDesc.SampleDesc.Quality = 0;
        dsvDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
        dsvDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

        device_->CreateCommittedResource(
            &heapprops,
            D3D12_HEAP_FLAG_NONE,
            &dsvDesc,
            D3D12_RESOURCE_STATE_DEPTH_WRITE,
            &depthClearValue,
            IID_PPV_ARGS(&dsv_));

        device_->CreateDepthStencilView(dsv_, &depthStencilDesc, dsvHandle_);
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

    void resetCommandLists()
    {
        unsigned int frameIndex = swapchain_->GetCurrentBackBufferIndex();
        graphicsCommandAllocator_[frameIndex]->Reset();
        graphicsCommandList_[frameIndex]->Reset(graphicsCommandAllocator_[frameIndex], nullptr);
    }

    ID3D12GraphicsCommandList4 *getCommandList()
    {
        unsigned int frameIndex = swapchain_->GetCurrentBackBufferIndex();
        return graphicsCommandList_[frameIndex];
    }

    void runCommandList()
    {
        getCommandList()->Close();
        ID3D12CommandList *lists[] = {getCommandList()};
        graphicsQueue_->ExecuteCommandLists(1, lists);
    }

    void flushGraphicsQueue()
    {
        graphicsQueueFence_[0].signal(graphicsQueue_);
        graphicsQueueFence_[0].wait();
    }

    void beginFrame()
    {
        unsigned int frameIndex = swapchain_->GetCurrentBackBufferIndex();
        graphicsQueueFence_[frameIndex].wait();
        resetCommandLists();

        D3D12_CPU_DESCRIPTOR_HANDLE renderTargetViewHandle =
            backbufferHeap_->GetCPUDescriptorHandleForHeapStart();

        unsigned int renderTargetViewDescriptorSize =
            device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

        renderTargetViewHandle.ptr += frameIndex * renderTargetViewDescriptorSize;

        Barrier::add(backbuffers_[frameIndex], D3D12_RESOURCE_STATE_PRESENT,
                     D3D12_RESOURCE_STATE_RENDER_TARGET, getCommandList());

        getCommandList()->OMSetRenderTargets(1, &renderTargetViewHandle, FALSE, &dsvHandle_);

        float color[4];
        color[0] = 0;
        color[1] = 0;
        color[2] = 1.0;
        color[3] = 1.0;

        getCommandList()->ClearRenderTargetView(renderTargetViewHandle, color, 0, NULL);
        getCommandList()->ClearDepthStencilView(dsvHandle_, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, NULL);
    }

    void finishFrame()
    {
        unsigned int frameIndex = swapchain_->GetCurrentBackBufferIndex();
        Barrier::add(backbuffers_[frameIndex], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT, getCommandList());
        runCommandList();
        graphicsQueueFence_[frameIndex].signal(graphicsQueue_);
        swapchain_->Present(1, 0);
    }

private:
    Core *host_;
};

// Core class implementation
Core::Core()
    : impl_(new CoreImpl(this))
{
}

Core::~Core()
{
    delete impl_;
}

void Core::init(HWND hwnd, int width, int height)
{
    impl_->initialize(hwnd, width, height);
}

void Core::resetCommandLists()
{
    impl_->resetCommandLists();
}

ID3D12GraphicsCommandList4 *Core::getCommandList()
{
    return impl_->getCommandList();
}

void Core::runCommandList()
{
    impl_->runCommandList();
}

void Core::beginFrame()
{
    impl_->beginFrame();
}

void Core::finishFrame()
{
    impl_->finishFrame();
}

void Core::flushGraphicsQueue()
{
    impl_->flushGraphicsQueue();
}
