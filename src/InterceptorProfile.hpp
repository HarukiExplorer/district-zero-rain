#pragma once

#include "Pilots.hpp"
#include <cmath>

namespace neon {

// One deck in field units, shared by the sprite, 3D model and engine lights.
// The nose points up. The paired outlets are at (+/- spacing, aft).
// This only describes the art. All three pilots use PlayerHitRadius.
struct InterceptorProfile {
    float span,spacing,aft,nozzleRadius;
    float glassZ,glassRadius;
    float wingX,wingY;
    float squeeze(float bank) const { return 1.f-.40f*std::abs(bank); }
};

inline constexpr InterceptorProfile interceptorProfile(Pilot pilot) {
    switch(pilot) {
    case Pilot::Kohaku: return {42.f,4.12f,15.6f,1.30f,6.9f,2.5f,14.f,4.5f};
    case Pilot::Shion:  return {40.5f,4.86f,18.05f,1.36f,1.7f,2.45f,16.f,5.f};
    default:            return {45.f,5.8f,13.2f,1.55f,7.7f,2.65f,12.f,8.5f};
    }
}

} // namespace neon
