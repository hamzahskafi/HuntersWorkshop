// SPDX-License-Identifier: GPL-2.0-or-later
// 0.4.7 (precise_pacing.h, Signal): the flip thread's wait for "a flip was queued" up to a deadline,
// with real threads. Checked: a wait with nothing set ends at its deadline, not before it and not
// long after; a signal set before the wait is taken at once, and once; a signal set during the wait
// ends it early; several sets make one wake-up; and a run of waits shorter than a millisecond
// sleeps through them (the condition variable this replaces busy-looped through such waits on
// Windows: its timed wait counts whole milliseconds).
#include "precise_pacing.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

namespace {
using Clock = PrecisePacing::Clock;
using namespace std::chrono_literals;

int g_fail = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        ++g_fail;
        std::printf("FAIL: %s\n", what);
    }
}

double Ms(Clock::duration d) {
    return std::chrono::duration<double, std::milli>(d).count();
}

/// The calling thread's CPU time so far, in milliseconds.
double ThreadCpuMs() {
#ifdef _WIN32
    FILETIME creation, exit, kernel, user;
    if (!GetThreadTimes(GetCurrentThread(), &creation, &exit, &kernel, &user)) {
        return 0.0;
    }
    const auto ticks = [](const FILETIME& t) {
        return (std::uint64_t(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    };
    return double(ticks(kernel) + ticks(user)) / 1e4;
#else
    timespec t{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return double(t.tv_sec) * 1e3 + double(t.tv_nsec) / 1e6;
#endif
}
} // namespace

int main() {
    PrecisePacing::Signal signal;

    // Nothing set: false, at the deadline. Late by the timer's accuracy; 15 ms allows a loaded machine.
    double worst_late = 0.0;
    for (const auto wait : {300us, 900us, 2500us, 7000us}) {
        for (int i = 0; i < 20; ++i) {
            const auto start = Clock::now();
            const bool set = signal.WaitUntil(start + wait);
            const auto took = Clock::now() - start;
            check(!set, "a wait with nothing set returns false");
            check(took >= wait, "a wait with nothing set does not end before its deadline");
            check(took < wait + 15ms, "a wait with nothing set ends near its deadline");
            worst_late = std::max(worst_late, Ms(took - wait));
        }
    }
    std::printf("deadline waits: worst %.3f ms late\n", worst_late);

    // A deadline already past: false at once; true when set.
    {
        const auto start = Clock::now();
        check(!signal.WaitUntil(start - 1ms), "a past deadline with nothing set returns false");
        check(Clock::now() - start < 5ms, "a past deadline returns at once");
        signal.Set();
        check(signal.WaitUntil(Clock::now() - 1ms), "a past deadline with the signal set returns true");
    }

    // Set before the wait: taken at once, and only once. Several sets are one wake-up.
    {
        signal.Set();
        signal.Set();
        signal.Set();
        const auto start = Clock::now();
        check(signal.WaitUntil(start + 200ms), "a signal set before the wait is taken");
        check(Clock::now() - start < 20ms, "a signal set before the wait is taken at once");
        const auto again = Clock::now();
        check(!signal.WaitUntil(again + 2ms), "a taken signal is not taken again");
        check(Clock::now() - again >= 2ms, "the wait after a taken signal runs to its deadline");
    }

    // Set during the wait, from another thread: the wait ends early.
    for (int i = 0; i < 20; ++i) {
        const auto start = Clock::now();
        std::thread setter([&] {
            std::this_thread::sleep_for(3ms);
            signal.Set();
        });
        const bool set = signal.WaitUntil(start + 2s);
        const auto took = Clock::now() - start;
        setter.join();
        check(set, "a signal set during the wait ends it");
        check(took < 500ms, "a signal set during the wait ends it early");
    }

    // Waits under a millisecond sleep: the thread's CPU time stays far below the time waited.
    {
        const double cpu_start = ThreadCpuMs();
        const auto start = Clock::now();
        for (int i = 0; i < 400; ++i) {
            check(!signal.WaitUntil(Clock::now() + 900us), "a short wait with nothing set returns false");
        }
        const double wall = Ms(Clock::now() - start), cpu = ThreadCpuMs() - cpu_start;
        std::printf("400 waits of 0.9 ms: %.0f ms, %.0f ms of CPU\n", wall, cpu);
        check(wall >= 360.0, "the short waits run to their deadlines");
        check(cpu < wall * 0.25, "the short waits sleep (no busy loop)");
    }

    if (g_fail) {
        std::printf("pacing-signal-test: %d failed\n", g_fail);
        return 1;
    }
    std::printf("pacing-signal-test: ok\n");
    return 0;
}
