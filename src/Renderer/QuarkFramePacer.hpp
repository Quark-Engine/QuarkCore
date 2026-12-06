#ifndef __QUARK_FRAME_PACER__
#define __QUARK_FRAME_PACER__

#include <cstdint>

namespace qci
{
    /**
     * @brief Sleeps the render thread until the next frame of a target frame rate is due.
     *
     * Waits on a high-resolution waitable timer instead of spinning, so a frame cap leaves
     * the CPU core idle. Only the last few hundred microseconds are spun, to keep the frame
     * rate exact.
     */
    class CFramePacer
    {
    public:
        CFramePacer() = default;
        CFramePacer(const CFramePacer&) = delete;
        CFramePacer& operator=(const CFramePacer&) = delete;
        ~CFramePacer();

        /**
         * @brief Block until the next frame of targetFps is due.
         *
         * Frames are scheduled on a fixed grid, so the average frame rate stays exact even when
         * the OS wakes the thread late.
         *
         * @param frameStartCounter SDL performance counter value at the start of the frame; used to
         *        start the schedule and to restart it after a stall.
         * @param targetFps Target frame rate; nothing happens when it is not positive.
         */
        void WaitForNextFrame(std::uint64_t frameStartCounter, int targetFps);

        /**
         * @brief Release the OS timer. Called by the destructor; safe to call more than once.
         */
        void Unload();

    private:
        void SleepFor(std::uint64_t ticks, std::uint64_t frequency);

        void* m_pTimer = nullptr;
        std::uint64_t m_NextDeadline = 0;
        int m_TargetFps = 0;
        bool m_TimerCreated = false;
        bool m_HighResolutionTimer = false;
    };
} // qci

#endif // __QUARK_FRAME_PACER__
