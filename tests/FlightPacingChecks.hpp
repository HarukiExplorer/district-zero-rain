#pragma once

#include "FlightPacing.hpp"
#include <cmath>
#include <stdexcept>

namespace neon::flight_pacing_tests {
inline void check() {
    using namespace std::chrono;
    using Mode=FlightPacing::Mode;
    using Clock=FlightPacing::Clock;
    const auto start=Clock::time_point{};
    const auto expect=[](bool ok,const char* detail) {if(!ok)throw std::runtime_error(detail);};
    for(const int hz:{30,60,90,120,144,240,1000}) {
        FlightPacing clock(start);
        float total=0.f;
        for(int i=1;i<=hz;++i) {
            const auto t=start+duration_cast<Clock::duration>(seconds(1))*i/hz;
            const auto frame=clock.poll(t,Mode::Active);
            expect(frame.waitMs==0,"Foreground input was rate limited");
            total+=frame.elapsed;
        }
        expect(std::abs(total-1.f)<.0001f,"Unexpected change to the simulation clock");
        int renders=0;
        for(int i=0;i<hz*2;++i) {
            const auto t=start+seconds(1)+duration_cast<Clock::duration>(seconds(1))*i/hz;
            const auto frame=clock.poll(t,Mode::Unfocused);
            if(!i) expect(frame.waitMs==0,"Focus loss did not immediately reach pause");
            if(frame.waitMs==0)++renders;
            else expect(frame.waitMs<=67 && frame.elapsed==0.f,"Invalid idle wait");
        }
        expect(renders<=30 && renders>=24,"Visible background window ignored the frame budget");
    }
    FlightPacing clock(start);
    expect(!clock.poll(start,Mode::Unfocused).waitMs,"Lost first idle frame");
    expect(clock.poll(start+milliseconds(10),Mode::Unfocused).waitMs==57,
           "Early wake moved the idle deadline");
    expect(!clock.poll(start+milliseconds(11),Mode::Hidden).waitMs,"Minimize was delayed");
    expect(clock.poll(start+milliseconds(21),Mode::Hidden).waitMs==70,"Hidden loop spun");
    const auto resume=clock.poll(start+milliseconds(80),Mode::Active);
    expect(!resume.waitMs && resume.elapsed==1.f/60.f,"Restoring the game replayed stale input");
    const auto shortFrame=clock.poll(start+milliseconds(83),Mode::Active);
    expect(!shortFrame.waitMs && std::abs(shortFrame.elapsed-.003f)<.00001f,
           "Fast input was lost after restore");
    expect(clock.poll(start+seconds(1),Mode::Active).elapsed==.1f,"A stall bypassed catch-up limits");
}
} // namespace neon::flight_pacing_tests
