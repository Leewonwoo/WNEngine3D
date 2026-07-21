#pragma once

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <array>
#include <cstdint>

namespace wn
{
class D3D12Context final
{
public:
    D3D12Context() = default;
    ~D3D12Context();

    D3D12Context(const D3D12Context&) = delete;
    D3D12Context& operator=(const D3D12Context&) = delete;

    void Initialize(HWND windowHandle, std::uint32_t width, std::uint32_t height);
    void Resize(std::uint32_t width, std::uint32_t height);
    void Render();
    void WaitForGpu() noexcept;

private:
    static constexpr std::uint32_t FrameCount = 2;
    static constexpr DXGI_FORMAT BackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

    void CreateDevice();
    void CreateSwapChain(HWND windowHandle);
    void CreateRenderTargetViews();
    void WaitForFrame(std::uint32_t frameIndex);

    Microsoft::WRL::ComPtr<IDXGIFactory6> factory_;
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
    Microsoft::WRL::ComPtr<IDXGISwapChain3> swapChain_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> renderTargetHeap_;
    std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, FrameCount> renderTargets_;
    std::array<Microsoft::WRL::ComPtr<ID3D12CommandAllocator>, FrameCount> commandAllocators_;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;

    std::array<std::uint64_t, FrameCount> frameFenceValues_{};
    std::uint64_t nextFenceValue_ = 1;
    HANDLE fenceEvent_ = nullptr;
    std::uint32_t renderTargetDescriptorSize_ = 0;
    std::uint32_t frameIndex_ = 0;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    bool tearingSupported_ = false;
};
} // namespace wn
