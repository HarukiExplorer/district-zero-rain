#pragma once

#include "DistrictStreet.hpp"
#include <array>
#include <stdexcept>

namespace neon::district_street_tests {
inline void check() {
    const auto expect=[](bool ok,const char* detail){if(!ok)throw std::runtime_error(detail);};
    std::array<YardExtent,YardSections> blocks{};
    for(int row=0;row<YardRows;++row) {
        const float centre=-330.f+YardRowSpacing*row;
        auto& block=blocks[(YardRows-1-row)/RowsPerSection];
        block.include(0.f,centre-YardRowSpacing*.5f);
        block.include(0.f,centre+YardRowSpacing*.5f);
        block.include(235.f,centre);
    }
    // Test against the actual vertex shader wrap, not the CPU cull formula.
    for(int step=-942;step<=int(YardPeriod)+20;step+=2) {
        const float phase=yardTravelPhase(step);
        int submitted=0;
        for(const auto& block:blocks) {
            if(block.visible(phase,0.f)) ++submitted;
            expect(block.visible(phase,.001f) && block.visible(phase,1.f),
                   "Street missing while looking toward the horizon");
        }
        expect(submitted>=1 && submitted<=2,"Unexpected strip count during overhead flight");
        for(int row=0;row<YardRows;++row) {
            const float z=-330.f+YardRowSpacing*row;
            const float local=z+YardPeriod*std::ceil((phase-990.f-z)/YardPeriod)-phase;
            if(std::abs(local)>(FieldHeight+YardRowSpacing)*.5f) continue;
            expect(blocks[(YardRows-1-row)/RowsPerSection].visible(phase,0.f),
                   "A street lot disappeared before leaving the viewport");
        }
    }
    YardExtent lowered;
    lowered.include(-OverheadAltitude*.5f,0.f);
    expect(lowered.visible(470.f,0.f) && !lowered.visible(510.f,0.f),
           "Below-ground geometry needs the projected viewport");
}
} // namespace neon::district_street_tests
