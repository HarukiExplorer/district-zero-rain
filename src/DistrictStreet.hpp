#pragma once

#include "Game.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace neon {

inline constexpr int YardRows = 24;
inline constexpr float YardRowSpacing = 138.f;
inline constexpr float YardPeriod = YardRows * YardRowSpacing;
inline constexpr float OverheadAltitude = 730.f;
inline constexpr int YardSections = 4;
inline constexpr int RowsPerSection = YardRows / YardSections;
static_assert(YardSections*RowsPerSection==YardRows);

inline float yardTravelPhase(double totalDistance) {
    return static_cast<float>(std::fmod(totalDistance, static_cast<double>(YardPeriod)));
}

// In the overhead shot the vertical field edges at altitude y are
// cameraZ ± FieldHeight/2 * (1 - y / OverheadAltitude). Bound a complete
// section, including the undersides of bridges and every raised fixture.
struct YardExtent {
    float first=std::numeric_limits<float>::max();
    float last=std::numeric_limits<float>::lowest();

    void include(float y,float z) {
        const float reach=FieldHeight*.5f*std::max(1.f,1.f-y/OverheadAltitude);
        first=std::min(first,z-reach);
        last=std::max(last,z+reach);
    }

    bool visible(float phase,float blend) const {
        // The camera sees down the street and into reflections during radio.
        if(blend!=0.f) return true;
        // Match the lot repetition in DistrictFacades.vs.sc, including the
        // negative approach and the section straddling the end of the period.
        const float centre=(first+last)*.5f;
        const float radius=(last-first)*.5f;
        return std::abs(std::remainder(phase-centre,YardPeriod))<=radius+4.f;
    }
};

} // namespace neon
