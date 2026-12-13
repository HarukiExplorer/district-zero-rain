#pragma once

#include <algorithm>
#include <chrono>

namespace neon {

// Presentation cadence only. The active flight keeps its fixed 60 Hz tick
// and the renderer still controls synchronization with the display.
class FlightPacing {
public:
    using Clock=std::chrono::steady_clock;
    enum class Mode { Active, Unfocused, Hidden };
    struct Frame {
        float elapsed;
        int waitMs;
    };

    explicit FlightPacing(Clock::time_point start) : previous_(start) {}

    Frame poll(Clock::time_point now,Mode mode) {
        using namespace std::chrono;
        const auto elapsed=now-previous_;
        // Always process the transition first, including pause on focus loss.
        // Background mouse traffic may wake the event loop before a draw is due.
        if(mode!=Mode::Active && mode==last_) {
            const auto interval=mode==Mode::Hidden ? duration_cast<Clock::duration>(milliseconds(80))
                                                   : duration_cast<Clock::duration>(seconds(1))/15;
            if(elapsed<interval)
                return {0.f,static_cast<int>(ceil<milliseconds>(interval-elapsed).count())};
        }
        const bool returning=last_!=Mode::Active && mode==Mode::Active;
        previous_=now;
        last_=mode;
        // A new press must never be simulated across the previous idle gap.
        return {std::min(returning ? 1.f/60.f : .1f,duration<float>(elapsed).count()),0};
    }
private:
    Clock::time_point previous_;
    Mode last_{Mode::Active};
};

} // namespace neon
