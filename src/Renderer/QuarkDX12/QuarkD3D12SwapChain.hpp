#ifndef __QUARK_D3D12_SWAP_CHAIN__
#define __QUARK_D3D12_SWAP_CHAIN__

#if defined(_WIN32)
#include "QuarkD3D12Common.hpp"
#include "QuarkD3D12Device.hpp"
#include <array>

struct SDL_Window;

namespace qci
{
    class CD3D12SwapChain
    {
    public:
        static constexpr uint32_t BUFFER_COUNT = 3;

        void Initialize(CD3D12Device& device, SDL_Window* pWindow, int width, int height);
        void Shutdown();
        void Resize(int width, int height);
        void Present(bool vsync);
        void SetMSAASamples(uint32_t samples);

        uint32_t MSAASamples() const
        {
            return m_MsaaSamples;
        }
        uint32_t CurrentIndex() const
        {
            return m_SwapChain ? m_SwapChain->GetCurrentBackBufferIndex() : 0u;
        }
        SD3D12TrackedResource& BackBuffer()
        {
            return m_aBackBuffers[CurrentIndex()];
        }
        SD3D12TrackedResource& MsaaColor()
        {
            return m_MsaaColor;
        }
        bool HasMsaaTarget() const
        {
            return m_MsaaSamples > 1 && m_MsaaColor.m_Resource;
        }
        D3D12_CPU_DESCRIPTOR_HANDLE BackBufferView() const;
        D3D12_CPU_DESCRIPTOR_HANDLE RenderTargetView() const;
        D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilView() const;
        uint32_t Width() const
        {
            return m_Width;
        }
        uint32_t Height() const
        {
            return m_Height;
        }
        IDXGISwapChain3* Get() const
        {
            return m_SwapChain.Get();
        }

    private:
        void CreateTargets();
        void ReleaseTargets();
        bool IsSampleCountSupported(uint32_t samples) const;

        CD3D12Device* m_pDevice = nullptr;
        Microsoft::WRL::ComPtr<IDXGISwapChain3> m_SwapChain;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_RtvHeap;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_DsvHeap;
        std::array<SD3D12TrackedResource, BUFFER_COUNT> m_aBackBuffers{};
        SD3D12TrackedResource m_Depth;
        SD3D12TrackedResource m_MsaaColor;
        SD3D12TrackedResource m_MsaaDepth;
        uint32_t m_RtvIncrement = 0;
        uint32_t m_DsvIncrement = 0;
        uint32_t m_MsaaSamples = 1;
        uint32_t m_Width = 0;
        uint32_t m_Height = 0;
        bool m_TearingSupported = false;
    };
} // qci
#endif
#endif // __QUARK_D3D12_SWAP_CHAIN__
