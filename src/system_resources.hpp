#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace system_resources {
// A bounded ceiling prevents accidental unbounded thread creation while still
// covering multi-group workstations. Existing explicit values remain limits.
constexpr unsigned MaxWorkers = 256;

inline unsigned logicalProcessors() noexcept {
#ifdef _WIN32
    const DWORD all = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    if(all) return std::clamp<unsigned>(static_cast<unsigned>(all),1u,MaxWorkers);
#endif
    const unsigned reported=std::thread::hardware_concurrency();
    return std::clamp(reported?reported:1u,1u,MaxWorkers);
}

inline std::atomic<bool>& fullUtilizationFlag() noexcept {
    static std::atomic<bool> enabled{false};
    return enabled;
}

inline void setFullUtilization(bool enabled) noexcept {
    fullUtilizationFlag().store(enabled,std::memory_order_release);
#ifdef _WIN32
    // Above-normal priority avoids REALTIME/HIGH starvation while preventing
    // long native renders from being demoted behind ordinary background work.
    SetPriorityClass(GetCurrentProcess(),enabled?ABOVE_NORMAL_PRIORITY_CLASS:NORMAL_PRIORITY_CLASS);
    SetThreadPriority(GetCurrentThread(),enabled?THREAD_PRIORITY_ABOVE_NORMAL:THREAD_PRIORITY_NORMAL);
#endif
}

inline bool fullUtilization() noexcept {
    return fullUtilizationFlag().load(std::memory_order_acquire);
}

// Persistent pools call this before every participating task. The ideal-CPU
// hint distributes independently created pools across Windows processor groups
// without hard affinity, so nested prerender pools can still rebalance.
inline unsigned workerTicket() noexcept {
    static std::atomic<unsigned> next{0};
    thread_local const unsigned ticket=next.fetch_add(1,std::memory_order_relaxed);
    return ticket;
}

inline void configureCurrentWorker(unsigned logicalIndex) noexcept {
#ifdef _WIN32
    if(fullUtilization()) {
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);
        const WORD groups=GetActiveProcessorGroupCount();
        if(groups) {
            unsigned remaining=(workerTicket()+logicalIndex)%logicalProcessors();
            for(WORD group=0;group<groups;++group) {
                const DWORD count=GetActiveProcessorCount(group);
                if(remaining<count) {
                    PROCESSOR_NUMBER target{};
                    target.Group=group;
                    target.Number=static_cast<BYTE>(remaining);
                    SetThreadIdealProcessorEx(GetCurrentThread(),&target,nullptr);
                    break;
                }
                remaining-=count;
            }
        }
    } else SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_NORMAL);
#else
    (void)logicalIndex;
#endif
}

inline unsigned rowChunk(unsigned rows,unsigned workers,unsigned targetChunksPerWorker=8) noexcept {
    workers=std::max(1u,workers);targetChunksPerWorker=std::max(1u,targetChunksPerWorker);
    const unsigned denominator=workers*targetChunksPerWorker;
    return std::max(1u,(rows+denominator-1)/denominator);
}
} // namespace system_resources
