// SPDX-License-Identifier: GPL-2.0-or-later
// Hunter's Workshop: frame pacing (precise_pacing.h).
#include "precise_pacing.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>
#include <immintrin.h>
#ifdef _WIN32
#include <windows.h>
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
#else
#include <time.h>
#endif

namespace PrecisePacing {
namespace {
using namespace std::chrono_literals;

/// How late the last timer sleeps woke, in microseconds: a small ring shared by the threads
/// that wait (the present thread, frame generation). The spin margin is its 90th percentile, so
/// one slow wake-up does not make every later wait spin long, and a run of them does.
struct Lateness {
    static constexpr std::size_t Size = 32;
    std::array<std::atomic<std::uint32_t>, Size> us{};
    std::atomic<std::uint32_t> next{0};

    Lateness() {
        for (auto& v : us) {
            v.store(300, std::memory_order_relaxed); // until measured: 0.3 ms
        }
    }
    void Add(std::chrono::nanoseconds late) {
        const auto value = std::clamp<std::int64_t>(late.count() / 1000, 0, 4000);
        us[next.fetch_add(1, std::memory_order_relaxed) % Size].store(
            static_cast<std::uint32_t>(value), std::memory_order_relaxed);
    }
    std::chrono::nanoseconds Margin() const {
        std::array<std::uint32_t, Size> copy;
        for (std::size_t i = 0; i < Size; ++i) {
            copy[i] = us[i].load(std::memory_order_relaxed);
        }
        constexpr std::size_t P90 = Size * 9 / 10;
        std::nth_element(copy.begin(), copy.begin() + P90, copy.end());
        return std::chrono::microseconds(copy[P90] + 50);
    }
};
Lateness lateness;

#ifdef _WIN32
HANDLE ThreadTimer() {
    thread_local const HANDLE timer = [] {
        HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                          TIMER_ALL_ACCESS);
        return t ? t : CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
    }();
    return timer;
}
#endif
} // namespace

bool Enabled() {
    static const bool on = [] {
        const char* env = std::getenv("BB_PRECISE_PACING");
        if (env && env[0]) {
            return !(env[0] == '0' || env[0] == 'n' || env[0] == 'N' || env[0] == 'f' ||
                     env[0] == 'F');
        }
        return true; // 0.4.4 beta 28: on Linux too (the launchers passed 1 there already)
    }();
    return on;
}

bool Sleep(std::chrono::nanoseconds duration, bool alertable) {
    if (duration <= 0ns) {
        std::this_thread::yield();
        return true;
    }
#ifdef _WIN32
    if (const HANDLE timer = ThreadTimer()) {
        LARGE_INTEGER due{.QuadPart = -std::max<LONGLONG>(1, duration.count() / 100)};
        if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
            return WaitForSingleObjectEx(timer, INFINITE, alertable ? TRUE : FALSE) ==
                   WAIT_OBJECT_0;
        }
    }
    return SleepEx(static_cast<DWORD>(std::max<std::int64_t>(1, duration.count() / 1'000'000)),
                   alertable ? TRUE : FALSE) == 0;
#else
    timespec ts{static_cast<time_t>(duration.count() / 1'000'000'000),
                static_cast<long>(duration.count() % 1'000'000'000)};
    return nanosleep(&ts, nullptr) == 0;
#endif
}

namespace {
struct VblankWatch {
    std::mutex mutex;
    std::wstring device;       ///< the display to follow (WatchVblank)
    unsigned generation = 0;   ///< WatchVblank calls: the watch starts over at each
    bool started = false;
    std::atomic<std::int64_t> last_ns{0}, period_ns{0};
    std::atomic<bool> steady{false};
};
VblankWatch& Watch() {
    static VblankWatch watch;
    return watch;
}

#ifdef _WIN32
// gdi32's D3DKMT entry points (d3dkmthk.h, declared here): the adapter and video present source
// of a display, and a wait for its next vblank, as DXGI's IDXGIOutput::WaitForVBlank does.
using KmtHandle = UINT;
struct KmtOpenAdapterFromHdc {
    HDC hdc;
    KmtHandle adapter;
    LUID luid;
    UINT source;
};
struct KmtWaitForVblank {
    KmtHandle adapter;
    KmtHandle device;
    UINT source;
};
struct KmtCloseAdapter {
    KmtHandle adapter;
};
using KmtOpen = LONG(APIENTRY*)(KmtOpenAdapterFromHdc*);
using KmtWait = LONG(APIENTRY*)(const KmtWaitForVblank*);
using KmtClose = LONG(APIENTRY*)(const KmtCloseAdapter*);

/// Waits for every vblank of the watched display. The period is the time since the first
/// vblank over the refreshes counted since (wake-up delays shrink as the count grows); the last
/// vblank is predicted on that grid and pulled a tenth of the way towards each wake-up. An
/// interval off the grid now and then is a late wake-up; most intervals off it are a variable
/// refresh (G-Sync/FreeSync, where the refreshes follow the game's flips) or a mode change: the
/// watch then reports nothing until WatchVblank is called again (a mode or display change).
void WatchVblanks() {
    const HMODULE gdi = LoadLibraryW(L"gdi32.dll");
    const auto open = gdi ? reinterpret_cast<KmtOpen>(GetProcAddress(gdi, "D3DKMTOpenAdapterFromHdc")) : nullptr;
    const auto wait = gdi ? reinterpret_cast<KmtWait>(GetProcAddress(gdi, "D3DKMTWaitForVerticalBlankEvent")) : nullptr;
    const auto close = gdi ? reinterpret_cast<KmtClose>(GetProcAddress(gdi, "D3DKMTCloseAdapter")) : nullptr;
    if (!open || !wait || !close) {
        std::printf("VideoOut: the display's vblanks cannot be followed (no D3DKMT)\n");
        return;
    }
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    auto& w = Watch();
    std::wstring device;
    unsigned generation = ~0u;
    KmtWaitForVblank target{};
    bool opened = false, variable = false, was_steady = false;
    double period = 0, predicted = 0, base = 0, refreshes = 0;
    int off_score = 0, failures = 0;
    const auto restart = [&](double now) {
        period = refreshes = 0;
        predicted = base = now;
        off_score = 0;
    };
    const auto close_adapter = [&] {
        if (opened) {
            const KmtCloseAdapter c{target.adapter};
            close(&c);
            opened = false;
        }
    };
    for (;;) {
        {
            std::scoped_lock lock{w.mutex};
            if (w.generation != generation) {
                generation = w.generation;
                device = w.device;
                close_adapter();
                variable = was_steady = false;
            }
        }
        if (!opened) {
            w.steady.store(false, std::memory_order_relaxed);
            restart(0);
            HDC dc = CreateDCW(nullptr, device.c_str(), nullptr, nullptr);
            if (!dc) {
                dc = CreateDCW(device.c_str(), nullptr, nullptr, nullptr);
            }
            KmtOpenAdapterFromHdc o{dc, 0, {}, 0};
            opened = dc && open(&o) == 0;
            if (dc) {
                DeleteDC(dc);
            }
            if (!opened) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
                continue;
            }
            target = {o.adapter, 0, o.source};
        }
        if (wait(&target) != 0) {
            close_adapter();
            if (++failures == 20) {
                std::printf("VideoOut: the display's vblanks cannot be followed (the wait fails)\n");
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(failures < 20 ? 50 : 1000));
            continue;
        }
        failures = 0;
        const double now = double(Clock::now().time_since_epoch().count());
        if (predicted == 0) {
            restart(now);
            continue;
        }
        const double interval = now - predicted;
        if (period == 0) {
            period = interval; // the first interval: refined below
            refreshes = 1;
            predicted = now;
            continue;
        }
        const double whole = std::round(interval / period);
        if (whole < 1 || std::abs(interval - whole * period) > period * 0.1) {
            if (whole >= 1) {
                predicted += whole * period; // a late wake-up: the grid stands
                refreshes += whole;
            } else {
                predicted = now;
            }
            if ((off_score += 2) >= 16) {
                if (was_steady && !variable) {
                    std::printf("VideoOut: the display's refresh varies (G-Sync, FreeSync or a mode "
                                "change): flips are not locked to its vblanks\n");
                }
                variable = variable || was_steady;
                restart(now);
            }
        } else {
            off_score = std::max(0, off_score - 1);
            refreshes += whole;
            period = (now - base) / refreshes;
            predicted += whole * period;
            predicted += (now - predicted) * 0.1;
        }
        const bool steady = period > 0 && refreshes >= 120 && off_score <= 2;
        was_steady = was_steady || steady;
        w.period_ns.store(std::int64_t(period), std::memory_order_relaxed);
        w.last_ns.store(std::int64_t(predicted), std::memory_order_relaxed);
        w.steady.store(steady && !variable, std::memory_order_relaxed);
    }
}
#endif
} // namespace

bool VblankPacing() {
    // Off unless asked for (BB_VBLANK_PACING=1, the launcher's "Fixed-refresh frame lock"). On by
    // default it stuttered, most of all on G-Sync and FreeSync displays that ran steady at their
    // full refresh for a while (menus) and were then held to it.
    static const bool on = [] {
        const char* env = std::getenv("BB_VBLANK_PACING");
        return Enabled() && env && env[0] == '1';
    }();
    return on;
}

void WatchVblank(const wchar_t* device) {
#ifdef _WIN32
    if (!VblankPacing() || !device || !device[0]) {
        return;
    }
    auto& w = Watch();
    std::scoped_lock lock{w.mutex};
    w.device = device;
    ++w.generation;
    if (!w.started) {
        w.started = true;
        std::thread(WatchVblanks).detach();
    }
#else
    (void)device;
#endif
}

std::optional<VblankTime> Vblank() {
    const auto& w = Watch();
    if (!w.steady.load(std::memory_order_relaxed)) {
        return std::nullopt;
    }
    return VblankTime{Clock::time_point(Clock::duration(w.last_ns.load(std::memory_order_relaxed))),
                      std::chrono::nanoseconds(w.period_ns.load(std::memory_order_relaxed))};
}

void WaitUntil(Clock::time_point deadline, bool exact, std::chrono::nanoseconds max_spin) {
    const auto margin =
        exact ? std::clamp<std::chrono::nanoseconds>(lateness.Margin(), 100us,
                                                     std::max<std::chrono::nanoseconds>(max_spin, 100us))
              : 0ns;
    const auto start = Clock::now();
    if (const auto left = deadline - start; left > margin) {
        const auto sleep = std::chrono::duration_cast<std::chrono::nanoseconds>(left - margin);
        if (Sleep(sleep)) {
            lateness.Add(Clock::now() - start - sleep);
        }
    }
    while (Clock::now() < deadline) {
        _mm_pause();
    }
}

#ifdef _WIN32
Signal::Signal() : event{CreateEventW(nullptr, FALSE, FALSE, nullptr)} {}

Signal::~Signal() {
    if (event) {
        CloseHandle(event);
    }
}

void Signal::Set() {
    if (event) {
        SetEvent(event);
    }
}

bool Signal::WaitUntil(Clock::time_point deadline) {
    if (!event) {
        return false; // the caller's own wait for its deadline is all that is left
    }
    for (;;) {
        const auto left = std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - Clock::now());
        // At the deadline, or a hair before it: the timer counts 100 ns steps on a clock of its
        // own, so it can fire that much early (the builder's review of 148). Never back early: the
        // caller's own wait for the rest would be a timer sleep with the signal unwatched.
        if (left <= 20us) {
            while (Clock::now() < deadline) {
                _mm_pause();
            }
            return WaitForSingleObject(event, 0) == WAIT_OBJECT_0;
        }
        const HANDLE timer = ThreadTimer();
        LARGE_INTEGER due{.QuadPart = -std::max<LONGLONG>(1, (left.count() + 99) / 100)};
        if (!timer || !SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
            // No timer: whole milliseconds, rounded up. Late by up to 1 ms rather than a busy loop.
            return WaitForSingleObject(event, static_cast<DWORD>((left.count() + 999'999) / 1'000'000)) ==
                   WAIT_OBJECT_0;
        }
        const HANDLE handles[2] = {event, timer};
        const DWORD woke = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
        if (woke == WAIT_OBJECT_0) {
            return true;
        }
        if (woke != WAIT_OBJECT_0 + 1) {
            return false; // the wait failed: the caller's own wait for its deadline is left
        }
        lateness.Add(Clock::now() - deadline); // the same timer as Sleep's: its margin stays current
    }
}
#else
Signal::Signal() = default;
Signal::~Signal() = default;

void Signal::Set() {
    {
        std::scoped_lock lock{mutex};
        set = true;
    }
    cv.notify_one();
}

bool Signal::WaitUntil(Clock::time_point deadline) {
    std::unique_lock lock{mutex};
    const bool was_set = cv.wait_until(lock, deadline, [this] { return set; });
    set = false;
    return was_set;
}
#endif
} // namespace PrecisePacing
