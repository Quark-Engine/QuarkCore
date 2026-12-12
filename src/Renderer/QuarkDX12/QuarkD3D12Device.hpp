#ifndef __QUARK_D3D12_DEVICE__
#define __QUARK_D3D12_DEVICE__

#if defined(_WIN32)
#include "QuarkD3D12Common.hpp"
#include <string>

struct SDL_Window;

namespace qci
{
    class CD3D12Device
    {
    public:
        void Initialize(int gpuPreference, SDL_Window* pWindow);
        void Shutdown();

        uint64_t Signal();
        void WaitForValue(uint64_t value);
        void WaitIdle();
        bool IsComplete(uint64_t value) const;
        HRESULT SerializeRootSignature(const D3D12_ROOT_SIGNATURE_DESC& desc, ID3DBlob** ppBlob,
                                       ID3DBlob** ppError) const;

        uint64_t NextFenceValue() const
        {
            return m_NextFenceValue;
        }
        ID3D12Device* Get() const
        {
            return m_Device.Get();
        }
        ID3D12CommandQueue* Queue() const
        {
            return m_Queue.Get();
        }
        IDXGIFactory4* Factory() const
        {
            return m_Factory.Get();
        }
        const std::string& AdapterName() const
        {
            return m_AdapterName;
        }

    private:
        HMODULE m_pLibrary = nullptr;
        PFN_D3D12_SERIALIZE_ROOT_SIGNATURE m_pfnSerializeRootSignature = nullptr;
        Microsoft::WRL::ComPtr<IDXGIFactory4> m_Factory;
        Microsoft::WRL::ComPtr<ID3D12Device> m_Device;
        Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_Queue;
        Microsoft::WRL::ComPtr<ID3D12Fence> m_Fence;
        HANDLE m_pFenceEvent = nullptr;
        uint64_t m_NextFenceValue = 1;
        std::string m_AdapterName;
    };
} // qci
#endif
#endif // __QUARK_D3D12_DEVICE__
