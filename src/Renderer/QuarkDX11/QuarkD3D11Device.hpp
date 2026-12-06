#ifndef __QUARK_D3D11_DEVICE__
#define __QUARK_D3D11_DEVICE__

#if defined(_WIN32)
#include "QuarkD3D11Common.hpp"
#include <wrl/client.h>
#include <string>

struct SDL_Window;

namespace qci
{
    class D3D11Device
    {
    public:
        void Initialize(int gpuPreference, SDL_Window* pWindow);
        void Shutdown();

        ID3D11Device* Get() const
        {
            return m_Device.Get();
        }
        ID3D11DeviceContext* Context() const
        {
            return m_Context.Get();
        }
        const std::string& AdapterName() const
        {
            return m_AdapterName;
        }

    private:
        Microsoft::WRL::ComPtr<ID3D11Device> m_Device;
        Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_Context;
        std::string m_AdapterName;
    };
} // qci
#endif
#endif // __QUARK_D3D11_DEVICE__
