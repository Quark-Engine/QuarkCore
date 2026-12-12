#include "QuarkD3D12Device.hpp"

#if defined(_WIN32)
#include "../QuarkGpuSelect.hpp"
#include <cstdlib>
#include <string>

namespace qci
{
    namespace
    {
        const char* VendorName(UINT vendorId)
        {
            switch (vendorId)
            {
                case 0x10DE:
                    return "NVIDIA";
                case 0x1002:
                    return "AMD";
                case 0x8086:
                    return "Intel";
                case 0x1414:
                    return "Microsoft";
                default:
                    return "Unknown";
            }
        }

        std::string WideAdapterName(const wchar_t* pName)
        {
            if (!pName)
            {
                return {};
            }

            const int size = WideCharToMultiByte(CP_UTF8, 0, pName, -1, nullptr, 0, nullptr, nullptr);
            if (size <= 1)
            {
                return {};
            }

            std::string result(static_cast<size_t>(size), '\0');
            WideCharToMultiByte(CP_UTF8, 0, pName, -1, result.data(), size, nullptr, nullptr);
            result.resize(static_cast<size_t>(size - 1));
            return result;
        }

        bool IsHardwareAdapter(IDXGIAdapter1* pAdapter)
        {
            DXGI_ADAPTER_DESC1 desc{};
            return pAdapter && SUCCEEDED(pAdapter->GetDesc1(&desc)) && (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0;
        }

        Microsoft::WRL::ComPtr<IDXGIAdapter1> SelectAdapter(IDXGIFactory4* pFactory, int gpuPreference,
                                                            SDL_Window* pWindow)
        {
            Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
            const int preference = gpu::ClampPreference(gpuPreference);
            if (preference == GPU_PREFERENCE_DISPLAY)
            {
                const gpu::SAdapterId displayAdapter = gpu::FindDisplayAdapter(pWindow);
                for (UINT i = 0; displayAdapter.m_Valid; ++i)
                {
                    Microsoft::WRL::ComPtr<IDXGIAdapter1> candidate;
                    if (FAILED(pFactory->EnumAdapters1(i, &candidate)))
                    {
                        break;
                    }
                    DXGI_ADAPTER_DESC1 desc{};
                    if (SUCCEEDED(candidate->GetDesc1(&desc)) && desc.AdapterLuid.LowPart == displayAdapter.m_Low &&
                        desc.AdapterLuid.HighPart == displayAdapter.m_High)
                    {
                        return candidate;
                    }
                }
            }

            Microsoft::WRL::ComPtr<IDXGIFactory6> factory6;
            if (SUCCEEDED(pFactory->QueryInterface(IID_PPV_ARGS(&factory6))))
            {
                const DXGI_GPU_PREFERENCE dxgiPreference = preference == GPU_PREFERENCE_LOW_POWER
                    ? DXGI_GPU_PREFERENCE_MINIMUM_POWER
                    : DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE;
                for (UINT i = 0;; ++i)
                {
                    Microsoft::WRL::ComPtr<IDXGIAdapter1> candidate;
                    if (FAILED(factory6->EnumAdapterByGpuPreference(i, dxgiPreference, IID_PPV_ARGS(&candidate))))
                    {
                        break;
                    }
                    if (IsHardwareAdapter(candidate.Get()))
                    {
                        return candidate;
                    }
                }
            }

            SIZE_T bestVram = 0;
            for (UINT i = 0;; ++i)
            {
                Microsoft::WRL::ComPtr<IDXGIAdapter1> candidate;
                if (FAILED(pFactory->EnumAdapters1(i, &candidate)))
                {
                    break;
                }
                DXGI_ADAPTER_DESC1 desc{};
                if (SUCCEEDED(candidate->GetDesc1(&desc)) && (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 &&
                    (!adapter || desc.DedicatedVideoMemory > bestVram))
                {
                    bestVram = desc.DedicatedVideoMemory;
                    adapter = candidate;
                }
            }
            return adapter;
        }
    } // anonymous

    void CD3D12Device::Initialize(int gpuPreference, SDL_Window* pWindow)
    {
        TraceLog(LogLevel::Info, "D3D12",
                 TextFormat("Creating Direct3D 12 device (GPU preference: %s)...", gpu::PreferenceName(gpuPreference)));

        m_pLibrary = LoadLibraryW(L"d3d12.dll");
        if (!m_pLibrary)
        {
            throw std::runtime_error("d3d12.dll is not available");
        }

        const auto pfnCreateDevice = reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(
            reinterpret_cast<void*>(GetProcAddress(m_pLibrary, "D3D12CreateDevice")));
        const auto pfnGetDebugInterface = reinterpret_cast<PFN_D3D12_GET_DEBUG_INTERFACE>(
            reinterpret_cast<void*>(GetProcAddress(m_pLibrary, "D3D12GetDebugInterface")));
        m_pfnSerializeRootSignature = reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(
            reinterpret_cast<void*>(GetProcAddress(m_pLibrary, "D3D12SerializeRootSignature")));
        if (!pfnCreateDevice || !m_pfnSerializeRootSignature)
        {
            throw std::runtime_error("d3d12.dll does not export the required entry points");
        }

        bool debugLayer = false;
        UINT factoryFlags = 0;
        const char* pDebugEnv = std::getenv("QUARK_D3D12_DEBUG");
        if (pDebugEnv && pDebugEnv[0] == '1' && pfnGetDebugInterface)
        {
            Microsoft::WRL::ComPtr<ID3D12Debug> debug;
            if (SUCCEEDED(pfnGetDebugInterface(IID_PPV_ARGS(&debug))))
            {
                debug->EnableDebugLayer();
                debugLayer = true;
                factoryFlags = DXGI_CREATE_FACTORY_DEBUG;
            }
        }

        if (FAILED(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&m_Factory))))
        {
            d3d12::ThrowIfFailed(CreateDXGIFactory2(0, IID_PPV_ARGS(&m_Factory)), "CreateDXGIFactory2");
        }

        Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter = SelectAdapter(m_Factory.Get(), gpuPreference, pWindow);
        HRESULT result = E_FAIL;
        if (adapter)
        {
            result = pfnCreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_Device));
        }
        if (FAILED(result))
        {
            TraceLog(LogLevel::Warn, "D3D12", "Hardware device creation failed; falling back to WARP.");
            Microsoft::WRL::ComPtr<IDXGIAdapter> warpAdapter;
            d3d12::ThrowIfFailed(m_Factory->EnumWarpAdapter(IID_PPV_ARGS(&warpAdapter)), "EnumWarpAdapter");
            d3d12::ThrowIfFailed(pfnCreateDevice(warpAdapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_Device)),
                                 "D3D12CreateDevice");
            warpAdapter.As(&adapter);
        }

        DXGI_ADAPTER_DESC1 adapterDesc{};
        if (adapter && SUCCEEDED(adapter->GetDesc1(&adapterDesc)))
        {
            m_AdapterName = WideAdapterName(adapterDesc.Description);
            TraceLog(LogLevel::Info, "D3D12",
                     TextFormat("GPU: %s (%s, Vendor ID: 0x%04X, Device ID: 0x%04X)", m_AdapterName.c_str(),
                                VendorName(adapterDesc.VendorId), adapterDesc.VendorId, adapterDesc.DeviceId));
            TraceLog(LogLevel::Trace, "D3D12",
                     TextFormat("Memory: Dedicated %.2f GB, Shared %.2f GB",
                                static_cast<double>(adapterDesc.DedicatedVideoMemory) / (1024.0 * 1024.0 * 1024.0),
                                static_cast<double>(adapterDesc.SharedSystemMemory) / (1024.0 * 1024.0 * 1024.0)));
        }

        D3D12_COMMAND_QUEUE_DESC queueDesc{};
        queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        d3d12::ThrowIfFailed(m_Device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_Queue)),
                             "ID3D12Device::CreateCommandQueue");
        d3d12::ThrowIfFailed(m_Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_Fence)),
                             "ID3D12Device::CreateFence");
        m_pFenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!m_pFenceEvent)
        {
            throw std::runtime_error("CreateEvent failed for the D3D12 fence");
        }
        m_NextFenceValue = 1;

        TraceLog(LogLevel::Info, "D3D12",
                 TextFormat("Device created successfully (Feature Level: 11.0+, Debug: %s)",
                            debugLayer ? "enabled" : "disabled"));
        TraceLog(LogLevel::Info, "D3D12", "API: Direct3D 12.");
    }

    uint64_t CD3D12Device::Signal()
    {
        const uint64_t value = m_NextFenceValue++;
        d3d12::ThrowIfFailed(m_Queue->Signal(m_Fence.Get(), value), "ID3D12CommandQueue::Signal");
        return value;
    }

    bool CD3D12Device::IsComplete(uint64_t value) const
    {
        return !m_Fence || m_Fence->GetCompletedValue() >= value;
    }

    void CD3D12Device::WaitForValue(uint64_t value)
    {
        if (!m_Fence || value == 0 || m_Fence->GetCompletedValue() >= value)
        {
            return;
        }
        d3d12::ThrowIfFailed(m_Fence->SetEventOnCompletion(value, m_pFenceEvent), "ID3D12Fence::SetEventOnCompletion");
        WaitForSingleObject(m_pFenceEvent, INFINITE);
    }

    void CD3D12Device::WaitIdle()
    {
        if (!m_Queue || !m_Fence)
        {
            return;
        }
        WaitForValue(Signal());
    }

    HRESULT CD3D12Device::SerializeRootSignature(const D3D12_ROOT_SIGNATURE_DESC& desc, ID3DBlob** ppBlob,
                                                 ID3DBlob** ppError) const
    {
        if (!m_pfnSerializeRootSignature)
        {
            return E_FAIL;
        }
        return m_pfnSerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, ppBlob, ppError);
    }

    void CD3D12Device::Shutdown()
    {
        TraceLog(LogLevel::Info, "D3D12", "Shutting down Direct3D 12 device...");

        WaitIdle();
        if (m_pFenceEvent)
        {
            CloseHandle(m_pFenceEvent);
            m_pFenceEvent = nullptr;
        }
        m_Fence.Reset();
        m_Queue.Reset();
        m_Device.Reset();
        m_Factory.Reset();
        m_pfnSerializeRootSignature = nullptr;
        if (m_pLibrary)
        {
            FreeLibrary(m_pLibrary);
            m_pLibrary = nullptr;
        }
        m_AdapterName.clear();

        TraceLog(LogLevel::Info, "D3D12", "Direct3D 12 device shut down successfully.");
    }
} // qci
#endif
