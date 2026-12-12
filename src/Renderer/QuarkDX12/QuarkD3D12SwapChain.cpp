#include "QuarkD3D12SwapChain.hpp"

#if defined(_WIN32)
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_video.h>

#ifndef DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING
#define DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING 2048u
#endif
#ifndef DXGI_PRESENT_ALLOW_TEARING
#define DXGI_PRESENT_ALLOW_TEARING 0x00000200u
#endif

namespace qci
{
    namespace
    {
        constexpr uint32_t RTV_BACK_BUFFER_BASE = 0;
        constexpr uint32_t RTV_MSAA_INDEX = CD3D12SwapChain::BUFFER_COUNT;
        constexpr uint32_t DSV_DEFAULT_INDEX = 0;
        constexpr uint32_t DSV_MSAA_INDEX = 1;
    } // anonymous

    void CD3D12SwapChain::Initialize(CD3D12Device& device, SDL_Window* pWindow, int width, int height)
    {
        TraceLog(LogLevel::Info, "D3D12",
                 TextFormat("Creating swap chain (%dx%d, Buffers: %u, Format: RGBA8)", width, height, BUFFER_COUNT));

        if (!pWindow)
        {
            throw std::runtime_error("D3D12 requires a valid SDL window");
        }

        const SDL_PropertiesID properties = SDL_GetWindowProperties(pWindow);
        HWND pHwnd = static_cast<HWND>(SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
        if (!pHwnd)
        {
            throw std::runtime_error("SDL did not provide a Win32 window handle");
        }

        m_pDevice = &device;
        m_Width = static_cast<uint32_t>(width > 0 ? width : 1);
        m_Height = static_cast<uint32_t>(height > 0 ? height : 1);

        BOOL allowTearing = FALSE;
        Microsoft::WRL::ComPtr<IDXGIFactory5> factory5;
        if (SUCCEEDED(device.Factory()->QueryInterface(IID_PPV_ARGS(&factory5))) &&
            FAILED(
                factory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof(allowTearing))))
        {
            allowTearing = FALSE;
        }
        m_TearingSupported = allowTearing == TRUE;
        TraceLog(LogLevel::Info, "D3D12",
                 TextFormat("Variable refresh rate / tearing support: %s", m_TearingSupported ? "Yes" : "No"));

        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width = m_Width;
        desc.Height = m_Height;
        desc.Format = D3D12_COLOR_FORMAT;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = BUFFER_COUNT;
        desc.Scaling = DXGI_SCALING_STRETCH;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
        desc.Flags = m_TearingSupported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u;

        Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain1;
        HRESULT result =
            device.Factory()->CreateSwapChainForHwnd(device.Queue(), pHwnd, &desc, nullptr, nullptr, &swapChain1);
        if (FAILED(result) && m_TearingSupported)
        {
            m_TearingSupported = false;
            desc.Flags = 0;
            result =
                device.Factory()->CreateSwapChainForHwnd(device.Queue(), pHwnd, &desc, nullptr, nullptr, &swapChain1);
        }
        d3d12::ThrowIfFailed(result, "IDXGIFactory4::CreateSwapChainForHwnd");
        d3d12::ThrowIfFailed(swapChain1.As(&m_SwapChain), "QueryInterface IDXGISwapChain3");
        device.Factory()->MakeWindowAssociation(pHwnd, DXGI_MWA_NO_ALT_ENTER);

        D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc{};
        rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtvHeapDesc.NumDescriptors = BUFFER_COUNT + 1;
        d3d12::ThrowIfFailed(device.Get()->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&m_RtvHeap)),
                             "ID3D12Device::CreateDescriptorHeap swap chain RTV");
        D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc{};
        dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
        dsvHeapDesc.NumDescriptors = 2;
        d3d12::ThrowIfFailed(device.Get()->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&m_DsvHeap)),
                             "ID3D12Device::CreateDescriptorHeap swap chain DSV");
        m_RtvIncrement = device.Get()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        m_DsvIncrement = device.Get()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

        CreateTargets();
        TraceLog(LogLevel::Trace, "D3D12", "Swap chain created successfully.");
    }

    D3D12_CPU_DESCRIPTOR_HANDLE CD3D12SwapChain::BackBufferView() const
    {
        return d3d12::Offset(m_RtvHeap->GetCPUDescriptorHandleForHeapStart(), RTV_BACK_BUFFER_BASE + CurrentIndex(),
                             m_RtvIncrement);
    }

    D3D12_CPU_DESCRIPTOR_HANDLE CD3D12SwapChain::RenderTargetView() const
    {
        if (HasMsaaTarget())
        {
            return d3d12::Offset(m_RtvHeap->GetCPUDescriptorHandleForHeapStart(), RTV_MSAA_INDEX, m_RtvIncrement);
        }
        return BackBufferView();
    }

    D3D12_CPU_DESCRIPTOR_HANDLE CD3D12SwapChain::DepthStencilView() const
    {
        const uint32_t index = (m_MsaaSamples > 1 && m_MsaaDepth.m_Resource) ? DSV_MSAA_INDEX : DSV_DEFAULT_INDEX;
        return d3d12::Offset(m_DsvHeap->GetCPUDescriptorHandleForHeapStart(), index, m_DsvIncrement);
    }

    bool CD3D12SwapChain::IsSampleCountSupported(uint32_t samples) const
    {
        if (!m_pDevice || samples <= 1)
        {
            return true;
        }

        const DXGI_FORMAT aFormats[] = { D3D12_COLOR_FORMAT, D3D12_DEPTH_FORMAT };
        for (const DXGI_FORMAT format : aFormats)
        {
            D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS levels{};
            levels.Format = format;
            levels.SampleCount = samples;
            if (FAILED(m_pDevice->Get()->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &levels,
                                                             sizeof(levels))) ||
                levels.NumQualityLevels == 0)
            {
                return false;
            }
        }
        return true;
    }

    void CD3D12SwapChain::CreateTargets()
    {
        ID3D12Device* pDevice = m_pDevice->Get();
        for (uint32_t i = 0; i < BUFFER_COUNT; ++i)
        {
            d3d12::ThrowIfFailed(m_SwapChain->GetBuffer(i, IID_PPV_ARGS(&m_aBackBuffers[i].m_Resource)),
                                 "IDXGISwapChain::GetBuffer");
            m_aBackBuffers[i].m_State = D3D12_RESOURCE_STATE_PRESENT;
            pDevice->CreateRenderTargetView(m_aBackBuffers[i].m_Resource.Get(), nullptr,
                                            d3d12::Offset(m_RtvHeap->GetCPUDescriptorHandleForHeapStart(),
                                                          RTV_BACK_BUFFER_BASE + i, m_RtvIncrement));
        }

        const auto createDepth = [&](SD3D12TrackedResource& target, uint32_t samples, uint32_t dsvIndex)
        {
            const D3D12_HEAP_PROPERTIES heap = d3d12::HeapProperties(D3D12_HEAP_TYPE_DEFAULT);
            const D3D12_RESOURCE_DESC desc = d3d12::Texture2DDesc(D3D12_DEPTH_FORMAT, m_Width, m_Height, 1, 1, samples,
                                                                  D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL |
                                                                      D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE);
            D3D12_CLEAR_VALUE clear{};
            clear.Format = D3D12_DEPTH_FORMAT;
            clear.DepthStencil.Depth = 1.0f;
            d3d12::ThrowIfFailed(pDevice->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                                                  D3D12_RESOURCE_STATE_DEPTH_WRITE, &clear,
                                                                  IID_PPV_ARGS(&target.m_Resource)),
                                 "ID3D12Device::CreateCommittedResource depth");
            target.m_State = D3D12_RESOURCE_STATE_DEPTH_WRITE;
            pDevice->CreateDepthStencilView(
                target.m_Resource.Get(), nullptr,
                d3d12::Offset(m_DsvHeap->GetCPUDescriptorHandleForHeapStart(), dsvIndex, m_DsvIncrement));
        };

        createDepth(m_Depth, 1, DSV_DEFAULT_INDEX);

        if (m_MsaaSamples > 1)
        {
            const D3D12_HEAP_PROPERTIES heap = d3d12::HeapProperties(D3D12_HEAP_TYPE_DEFAULT);
            const D3D12_RESOURCE_DESC desc = d3d12::Texture2DDesc(
                D3D12_COLOR_FORMAT, m_Width, m_Height, 1, 1, m_MsaaSamples, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
            D3D12_CLEAR_VALUE clear{};
            clear.Format = D3D12_COLOR_FORMAT;
            d3d12::ThrowIfFailed(pDevice->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                                                  D3D12_RESOURCE_STATE_RENDER_TARGET, &clear,
                                                                  IID_PPV_ARGS(&m_MsaaColor.m_Resource)),
                                 "ID3D12Device::CreateCommittedResource MSAA color");
            m_MsaaColor.m_State = D3D12_RESOURCE_STATE_RENDER_TARGET;
            pDevice->CreateRenderTargetView(
                m_MsaaColor.m_Resource.Get(), nullptr,
                d3d12::Offset(m_RtvHeap->GetCPUDescriptorHandleForHeapStart(), RTV_MSAA_INDEX, m_RtvIncrement));
            createDepth(m_MsaaDepth, m_MsaaSamples, DSV_MSAA_INDEX);
            TraceLog(LogLevel::Info, "D3D12",
                     TextFormat("MSAA render targets created (%ux%u, Samples: %u).", m_Width, m_Height, m_MsaaSamples));
        }

        TraceLog(LogLevel::Info, "D3D12",
                 TextFormat("Back-buffer render targets and depth-stencil created (%ux%u).", m_Width, m_Height));
    }

    void CD3D12SwapChain::ReleaseTargets()
    {
        for (SD3D12TrackedResource& backBuffer : m_aBackBuffers)
        {
            backBuffer.m_Resource.Reset();
            backBuffer.m_State = D3D12_RESOURCE_STATE_PRESENT;
        }
        m_Depth = {};
        m_MsaaColor = {};
        m_MsaaDepth = {};
    }

    void CD3D12SwapChain::SetMSAASamples(uint32_t samples)
    {
        if (samples != 2 && samples != 4 && samples != 8)
        {
            samples = 1;
        }

        if (m_pDevice && !IsSampleCountSupported(samples))
        {
            TraceLog(LogLevel::Warn, "D3D12",
                     TextFormat("Requested MSAA sample count %u is not supported; disabling MSAA.", samples));
            samples = 1;
        }

        if (samples == m_MsaaSamples)
        {
            return;
        }

        m_MsaaSamples = samples;
        if (m_SwapChain)
        {
            m_pDevice->WaitIdle();
            ReleaseTargets();
            CreateTargets();
        }
    }

    void CD3D12SwapChain::Resize(int width, int height)
    {
        TraceLog(LogLevel::Info, "D3D12", TextFormat("Resizing swap chain to %dx%d...", width, height));

        m_pDevice->WaitIdle();
        ReleaseTargets();
        m_Width = static_cast<uint32_t>(width);
        m_Height = static_cast<uint32_t>(height);
        d3d12::ThrowIfFailed(m_SwapChain->ResizeBuffers(BUFFER_COUNT, m_Width, m_Height, DXGI_FORMAT_UNKNOWN,
                                                        m_TearingSupported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u),
                             "IDXGISwapChain::ResizeBuffers");
        CreateTargets();

        TraceLog(LogLevel::Info, "D3D12", TextFormat("Swap chain resized successfully (%dx%d).", width, height));
    }

    void CD3D12SwapChain::Present(bool vsync)
    {
        const UINT syncInterval = vsync ? 1u : 0u;
        const UINT presentFlags = (!vsync && m_TearingSupported) ? DXGI_PRESENT_ALLOW_TEARING : 0u;
        const HRESULT result = m_SwapChain->Present(syncInterval, presentFlags);
        if (result != DXGI_STATUS_OCCLUDED)
        {
            d3d12::ThrowIfFailed(result, "IDXGISwapChain::Present");
        }
    }

    void CD3D12SwapChain::Shutdown()
    {
        TraceLog(LogLevel::Info, "D3D12", "Releasing swap chain resources...");

        ReleaseTargets();
        m_RtvHeap.Reset();
        m_DsvHeap.Reset();
        m_SwapChain.Reset();
        m_pDevice = nullptr;
        m_MsaaSamples = 1;

        TraceLog(LogLevel::Info, "D3D12", "Swap chain shut down successfully.");
    }
} // qci
#endif
