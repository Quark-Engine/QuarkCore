#include "QuarkFramePacer.hpp"

#include <SDL3/SDL.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
#endif

namespace qci
{
    namespace
    {
        constexpr std::uint64_t HIGH_RESOLUTION_SLACK_US = 500;
        constexpr std::uint64_t LOW_RESOLUTION_SLACK_US = 1500;
    } // anonymous

    CFramePacer::~CFramePacer()
    {
        Unload();
    }

    void CFramePacer::Unload()
    {
#if defined(_WIN32)
        if (m_pTimer != nullptr)
        {
            CloseHandle(static_cast<HANDLE>(m_pTimer));
        }
#endif
        m_pTimer = nullptr;
        m_NextDeadline = 0;
        m_TargetFps = 0;
        m_TimerCreated = false;
        m_HighResolutionTimer = false;
    }

    void CFramePacer::SleepFor(std::uint64_t ticks, std::uint64_t frequency)
    {
#if defined(_WIN32)
        if (!m_TimerCreated)
        {
            m_TimerCreated = true;
            m_pTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                              TIMER_ALL_ACCESS);
            m_HighResolutionTimer = m_pTimer != nullptr;
            if (m_pTimer == nullptr)
            {
                m_pTimer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
            }
        }

        if (m_pTimer != nullptr)
        {
            LARGE_INTEGER dueTime{};
            dueTime.QuadPart = -static_cast<LONGLONG>(ticks * 10000000ull / frequency);
            if (dueTime.QuadPart < 0 &&
                SetWaitableTimerEx(static_cast<HANDLE>(m_pTimer), &dueTime, 0, nullptr, nullptr, nullptr, 0))
            {
                WaitForSingleObject(static_cast<HANDLE>(m_pTimer), INFINITE);
                return;
            }
        }
#endif
        SDL_DelayNS(ticks * 1000000000ull / frequency);
    }

    void CFramePacer::WaitForNextFrame(std::uint64_t frameStartCounter, int targetFps)
    {
        if (targetFps <= 0)
        {
            m_NextDeadline = 0;
            return;
        }

        const std::uint64_t frequency = SDL_GetPerformanceFrequency();
        const std::uint64_t period = frequency / static_cast<std::uint64_t>(targetFps);
        std::uint64_t now = SDL_GetPerformanceCounter();

        if (m_NextDeadline == 0 || targetFps != m_TargetFps || now > m_NextDeadline + period)
        {
            m_NextDeadline = frameStartCounter + period;
            m_TargetFps = targetFps;
        }
        const std::uint64_t deadline = m_NextDeadline;
        m_NextDeadline += period;
        if (now >= deadline)
        {
            return;
        }

        const std::uint64_t slackUs = (m_TimerCreated && !m_HighResolutionTimer)
            ? LOW_RESOLUTION_SLACK_US
            : HIGH_RESOLUTION_SLACK_US;
        const std::uint64_t slackTicks = frequency * slackUs / 1000000ull;
        if (deadline - now > slackTicks)
        {
            SleepFor(deadline - now - slackTicks, frequency);
        }

        now = SDL_GetPerformanceCounter();
        while (now < deadline)
        {
            SDL_CPUPauseInstruction();
            now = SDL_GetPerformanceCounter();
        }
    }
} // qci
