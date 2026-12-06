#include "QuarkGpuSelect.hpp"

#include <SDL3/SDL.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi.h>
#endif

namespace qci::gpu
{
    int ClampPreference(int preference)
    {
        return (preference >= GPU_PREFERENCE_DISPLAY && preference <= GPU_PREFERENCE_LOW_POWER)
            ? preference
            : GPU_PREFERENCE_DISPLAY;
    }

    SAdapterId FindDisplayAdapter(SDL_Window* pWindow)
    {
        SAdapterId result{};
#if defined(_WIN32)
        HMONITOR hMonitor = nullptr;
        if (pWindow != nullptr)
        {
            HWND hWnd = static_cast<HWND>(SDL_GetPointerProperty(
                SDL_GetWindowProperties(pWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
            if (hWnd != nullptr)
            {
                hMonitor = MonitorFromWindow(hWnd, MONITOR_DEFAULTTOPRIMARY);
            }
        }
        if (hMonitor == nullptr)
        {
            hMonitor = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
        }

        using FCreateDxgiFactory1 = HRESULT(WINAPI*)(REFIID, void**);
        HMODULE hDxgi = LoadLibraryA("dxgi.dll");
        if (hDxgi == nullptr)
        {
            return result;
        }
        const auto pfnCreateFactory = reinterpret_cast<FCreateDxgiFactory1>(
            reinterpret_cast<void*>(GetProcAddress(hDxgi, "CreateDXGIFactory1")));
        IDXGIFactory1* pFactory = nullptr;
        if (pfnCreateFactory == nullptr ||
            FAILED(pfnCreateFactory(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&pFactory))) ||
            pFactory == nullptr)
        {
            FreeLibrary(hDxgi);
            return result;
        }

        IDXGIAdapter1* pAdapter = nullptr;
        for (UINT adapterIndex = 0;
             !result.m_Valid && pFactory->EnumAdapters1(adapterIndex, &pAdapter) != DXGI_ERROR_NOT_FOUND;
             ++adapterIndex)
        {
            DXGI_ADAPTER_DESC1 adapterDesc{};
            const bool isHardware = SUCCEEDED(pAdapter->GetDesc1(&adapterDesc)) &&
                (adapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0;
            IDXGIOutput* pOutput = nullptr;
            for (UINT outputIndex = 0;
                 isHardware && !result.m_Valid &&
                 pAdapter->EnumOutputs(outputIndex, &pOutput) != DXGI_ERROR_NOT_FOUND;
                 ++outputIndex)
            {
                DXGI_OUTPUT_DESC outputDesc{};
                if (SUCCEEDED(pOutput->GetDesc(&outputDesc)) && outputDesc.Monitor == hMonitor)
                {
                    result.m_Low = adapterDesc.AdapterLuid.LowPart;
                    result.m_High = adapterDesc.AdapterLuid.HighPart;
                    result.m_Valid = true;
                }
                pOutput->Release();
            }
            pAdapter->Release();
        }
        pFactory->Release();
        FreeLibrary(hDxgi);
#else
        (void)pWindow;
#endif
        return result;
    }

    const char* PreferenceName(int preference)
    {
        switch (ClampPreference(preference))
        {
        case GPU_PREFERENCE_HIGH_PERFORMANCE:
            return "high performance";
        case GPU_PREFERENCE_LOW_POWER:
            return "low power";
        default:
            return "display adapter";
        }
    }
} // qci::gpu
