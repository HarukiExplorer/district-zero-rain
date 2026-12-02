#pragma once

#include <algorithm>
#include <cmath>

namespace neon {

// Longitudinal relief of a row of shots, in firing order from -1 to +1.
// The mounts can share a sightline while their leading edges draw distinct
// figures in flight. Successive rows are the answering voice of the same gun.
inline float guardianFront(int district,bool interception,float slot,int row,int beat) {
    constexpr float pi=3.14159265f;
    const float x=std::clamp(slot,-1.f,1.f), w=std::abs(x);
    const float u=.5f+.5f*((row+beat)%2 ? -x : x);
    switch(district) {
    case 1:
        // The clipper shuts two straight jaws. The signalman answers from
        // three stepped blocks as though raising the signal lamps in order.
        return interception ? w : .5f*std::min(2.f,std::floor(3.f*u));
    case 2:
        // A slack cable hangs in a single arc; the bird's two pinions lift,
        // crest at the wrists, then turn down at the tips.
        return interception ? w*w : std::sin(pi*.78f*w);
    case 3:
        // Matched fork prongs return to the centre together. Three displaced
        // carrier crests pass from dish to dish in a travelling wave.
        return interception ? .5f-.5f*std::cos(2.f*pi*w) :
               .5f+.5f*std::sin(3.f*pi*x+1.05f*(row+beat));
    case 4:
        // The float rolls over one rounded swell. The sluice compresses a
        // whole cross-current at its leading edge before the trailing water.
        return interception ? std::sqrt(std::max(0.f,1.f-x*x)) : u*u*u;
    case 5:
        // The wax drop tapers into a point. Each nib on the final guardian
        // embosses the page with a repeating sharply faceted impression.
        return interception ? (1.f-w)*(1.f-w)*(1.f-w) :
               std::abs(2.f*std::remainder(2.5f*x+.25f*row,1.f));
    default:
        // Survey marks step around the graduated dial; mirror segments
        // fold each half of their caustic into a pointed petal.
        return interception ? std::floor(w*4.f)*.25f :
               std::abs(std::sin(pi*(w+.18f*(row%2))));
    }
}

} // namespace neon
