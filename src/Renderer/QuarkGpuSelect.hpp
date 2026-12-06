#ifndef __QUARK_GPU_SELECT__
#define __QUARK_GPU_SELECT__

#include "QuarkCore/QuarkCore.hpp"

#include <cstdint>

struct SDL_Window;

namespace qci::gpu
{
    /**
     * @brief Identifies a GPU adapter independently of the graphics API (Windows LUID).
     */
    struct SAdapterId
    {
        std::uint32_t m_Low = 0;
        std::int32_t m_High = 0;
        bool m_Valid = false;
    };

    /**
     * @brief Clamp a raw preference value to a valid GpuPreference.
     */
    int ClampPreference(int preference);

    /**
     * @brief Find the adapter that drives the monitor showing the window.
     *
     * Rendering on any other adapter forces a cross-adapter copy of every presented frame
     * (hybrid-graphics laptops), which costs several milliseconds and keeps the display GPU busy.
     *
     * @param pWindow Window to look up; the primary monitor is used if null.
     * @return The adapter LUID; m_Valid is false when it cannot be determined (non-Windows, no DXGI).
     */
    SAdapterId FindDisplayAdapter(SDL_Window* pWindow);

    /**
     * @brief Human-readable name of a preference, for logs.
     */
    const char* PreferenceName(int preference);
} // qci::gpu

#endif // __QUARK_GPU_SELECT__
