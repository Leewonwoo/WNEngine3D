#include "Graphics/D3D12Context.h"

#include <stdexcept>
#include <string>

namespace
{
void ThrowIfFailed(HRESULT result, const char* operation)
{
    if (FAILED(result))
    {
        throw std::runtime_error(std::string(operation) + " failed (HRESULT " + std::to_string(result) + ").");
    }
}
} // namespace

namespace wn
{
D3D12Context::~D3D12Context()
{
    WaitForGpu();
    if (fenceEvent_ != nullptr)
    {
        CloseHandle(fenceEvent_);
    }
}

void D3D12Context::Initialize(HWND windowHandle, std::uint32_t width, std::uint32_t height)
{
    width_ = width;
    height_ = height;

    UINT factoryFlags = 0;
#if defined(_DEBUG)
    Microsoft::WRL::ComPtr<ID3D12Debug> debugController;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
    {
        debugController->EnableDebugLayer();
        factoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
    }
#endif

    ThrowIfFailed(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&factory_)), "CreateDXGIFactory2");

    Microsoft::WRL::ComPtr<IDXGIFactory5> factory5;
    if (SUCCEEDED(factory_.As(&factory5)))
    {
        BOOL allowTearing = FALSE;
        if (SUCCEEDED(factory5->CheckFeatureSupport(
                DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof(allowTearing))))
        {
            tearingSupported_ = allowTearing == TRUE;
        }
    }

    CreateDevice();

#if defined(_DEBUG)
    Microsoft::WRL::ComPtr<ID3D12InfoQueue> infoQueue;
    if (SUCCEEDED(device_.As(&infoQueue)))
    {
        infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
        infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
    }
#endif

    D3D12_COMMAND_QUEUE_DESC queueDescription{};
    queueDescription.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    queueDescription.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    ThrowIfFailed(
        device_->CreateCommandQueue(&queueDescription, IID_PPV_ARGS(&commandQueue_)), "CreateCommandQueue");

    CreateSwapChain(windowHandle);

    D3D12_DESCRIPTOR_HEAP_DESC heapDescription{};
    heapDescription.NumDescriptors = FrameCount;
    heapDescription.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    ThrowIfFailed(
        device_->CreateDescriptorHeap(&heapDescription, IID_PPV_ARGS(&renderTargetHeap_)),
        "CreateDescriptorHeap(RTV)");
    renderTargetDescriptorSize_ =
        device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    CreateRenderTargetViews();

    for (auto& allocator : commandAllocators_)
    {
        ThrowIfFailed(
            device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)),
            "CreateCommandAllocator");
    }

    ThrowIfFailed(
        device_->CreateCommandList(
            0,
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            commandAllocators_[frameIndex_].Get(),
            nullptr,
            IID_PPV_ARGS(&commandList_)),
        "CreateCommandList");
    ThrowIfFailed(commandList_->Close(), "Close initial command list");

    ThrowIfFailed(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)), "CreateFence");
    fenceEvent_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (fenceEvent_ == nullptr)
    {
        throw std::runtime_error("CreateEvent for the GPU fence failed.");
    }
}

void D3D12Context::CreateDevice()
{
    Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
    for (UINT adapterIndex = 0;
         factory_->EnumAdapterByGpuPreference(
             adapterIndex,
             DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
             IID_PPV_ARGS(&adapter)) != DXGI_ERROR_NOT_FOUND;
         ++adapterIndex)
    {
        DXGI_ADAPTER_DESC1 description{};
        adapter->GetDesc1(&description);
        if ((description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0)
        {
            adapter.Reset();
            continue;
        }

        if (SUCCEEDED(D3D12CreateDevice(
                adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_))))
        {
            return;
        }
        adapter.Reset();
    }

    ThrowIfFailed(factory_->EnumWarpAdapter(IID_PPV_ARGS(&adapter)), "EnumWarpAdapter");
    ThrowIfFailed(
        D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_)),
        "D3D12CreateDevice(WARP)");
}

void D3D12Context::CreateSwapChain(HWND windowHandle)
{
    DXGI_SWAP_CHAIN_DESC1 swapChainDescription{};
    swapChainDescription.Width = width_;
    swapChainDescription.Height = height_;
    swapChainDescription.Format = BackBufferFormat;
    swapChainDescription.SampleDesc.Count = 1;
    swapChainDescription.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDescription.BufferCount = FrameCount;
    swapChainDescription.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDescription.Flags =
        tearingSupported_ ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : static_cast<UINT>(0);

    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;
    ThrowIfFailed(
        factory_->CreateSwapChainForHwnd(
            commandQueue_.Get(), windowHandle, &swapChainDescription, nullptr, nullptr, &swapChain),
        "CreateSwapChainForHwnd");
    ThrowIfFailed(
        factory_->MakeWindowAssociation(windowHandle, DXGI_MWA_NO_ALT_ENTER),
        "MakeWindowAssociation");
    ThrowIfFailed(swapChain.As(&swapChain_), "Query IDXGISwapChain3");
    frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
}

void D3D12Context::CreateRenderTargetViews()
{
    D3D12_CPU_DESCRIPTOR_HANDLE descriptor = renderTargetHeap_->GetCPUDescriptorHandleForHeapStart();
    for (std::uint32_t index = 0; index < FrameCount; ++index)
    {
        ThrowIfFailed(swapChain_->GetBuffer(index, IID_PPV_ARGS(&renderTargets_[index])), "Get swap-chain buffer");
        device_->CreateRenderTargetView(renderTargets_[index].Get(), nullptr, descriptor);
        descriptor.ptr += renderTargetDescriptorSize_;
    }
}

void D3D12Context::Resize(std::uint32_t width, std::uint32_t height)
{
    if (width == 0 || height == 0 || (width == width_ && height == height_))
    {
        return;
    }

    WaitForGpu();
    for (auto& renderTarget : renderTargets_)
    {
        renderTarget.Reset();
    }

    const UINT flags = tearingSupported_ ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
    ThrowIfFailed(
        swapChain_->ResizeBuffers(FrameCount, width, height, BackBufferFormat, flags),
        "ResizeBuffers");

    width_ = width;
    height_ = height;
    frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
    frameFenceValues_.fill(0);
    CreateRenderTargetViews();
}

void D3D12Context::Render()
{
    ThrowIfFailed(commandAllocators_[frameIndex_]->Reset(), "Reset command allocator");
    ThrowIfFailed(
        commandList_->Reset(commandAllocators_[frameIndex_].Get(), nullptr), "Reset command list");

    D3D12_RESOURCE_BARRIER toRenderTarget{};
    toRenderTarget.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    toRenderTarget.Transition.pResource = renderTargets_[frameIndex_].Get();
    toRenderTarget.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    toRenderTarget.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    toRenderTarget.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    commandList_->ResourceBarrier(1, &toRenderTarget);

    D3D12_CPU_DESCRIPTOR_HANDLE renderTarget = renderTargetHeap_->GetCPUDescriptorHandleForHeapStart();
    renderTarget.ptr += static_cast<SIZE_T>(frameIndex_) * renderTargetDescriptorSize_;
    constexpr float clearColor[] = {0.015f, 0.025f, 0.055f, 1.0f};
    commandList_->ClearRenderTargetView(renderTarget, clearColor, 0, nullptr);

    D3D12_RESOURCE_BARRIER toPresent = toRenderTarget;
    toPresent.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    toPresent.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    commandList_->ResourceBarrier(1, &toPresent);
    ThrowIfFailed(commandList_->Close(), "Close command list");

    ID3D12CommandList* commandLists[] = {commandList_.Get()};
    commandQueue_->ExecuteCommandLists(1, commandLists);
    ThrowIfFailed(swapChain_->Present(1, 0), "Present");

    const std::uint32_t submittedFrame = frameIndex_;
    const std::uint64_t signalValue = nextFenceValue_++;
    ThrowIfFailed(commandQueue_->Signal(fence_.Get(), signalValue), "Signal frame fence");
    frameFenceValues_[submittedFrame] = signalValue;

    frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
    WaitForFrame(frameIndex_);
}

void D3D12Context::WaitForFrame(std::uint32_t frameIndex)
{
    const std::uint64_t value = frameFenceValues_[frameIndex];
    if (value != 0 && fence_->GetCompletedValue() < value)
    {
        ThrowIfFailed(fence_->SetEventOnCompletion(value, fenceEvent_), "SetEventOnCompletion");
        if (WaitForSingleObject(fenceEvent_, INFINITE) != WAIT_OBJECT_0)
        {
            throw std::runtime_error("Waiting for the frame fence failed.");
        }
    }
}

void D3D12Context::WaitForGpu() noexcept
{
    if (commandQueue_ == nullptr || fence_ == nullptr || fenceEvent_ == nullptr)
    {
        return;
    }

    const std::uint64_t signalValue = nextFenceValue_++;
    if (SUCCEEDED(commandQueue_->Signal(fence_.Get(), signalValue)) &&
        SUCCEEDED(fence_->SetEventOnCompletion(signalValue, fenceEvent_)))
    {
        WaitForSingleObject(fenceEvent_, INFINITE);
    }
}
} // namespace wn
