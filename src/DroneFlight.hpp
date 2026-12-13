#pragma once

#include "BossBarrage.hpp"
#include <numbers>

namespace neon {

inline constexpr float droneSpan(float authoredSize) { return authoredSize*1.60f; }
inline constexpr float DroneImpactTime=.12f;

// Sample each visible carrier once on either side of the flight step. A
// newly launched carrier has no path from its old sortie or from (0,0).
struct DroneStep {
    Vec2 centre{},travel{};
    bool visibleBefore{};
    void begin(Vec2 position) { centre=position; visibleBefore=true; }
    void finish(Vec2 position) {
        travel=visibleBefore ? Vec2{position.x-centre.x,position.y-centre.y} : Vec2{};
        centre=position;
        visibleBefore=false;
    }
};

// The flight is sampled by the moving carriage and its folding rails. The
// nose reaches the recorded bore exactly; subsequent rounds use that point.
struct DroneFlightPose {
    Vec2 socket{}, nose{};
    float angle{};
    Vec2 bodyCentre(float authoredSize) const {
        const float offset=droneSpan(authoredSize)*.35f;
        return {nose.x+std::sin(angle)*offset,nose.y-std::cos(angle)*offset};
    }
};

inline int droneLaunchSide(Vec2 hull,Vec2 muzzle,int slot) {
    return std::abs(muzzle.x-hull.x)>30.f ? (muzzle.x<hull.x ? -1 : 1) : (slot%2 ? 1 : -1);
}

// A moving receiver may cross the carrier centreline during a flight. Only
// its destination moves after ejection; the port and departure stay fixed.
struct DroneLaunch {
    Vec2 hull{};
    int side{};
    float previous{-1.f};
    void observe(Vec2 carrier,Vec2 station,int slot,float travel) {
        if(previous<0.f || travel<previous) {
            hull=carrier;
            side=droneLaunchSide(carrier,station,slot);
        }
        previous=travel;
    }
};

inline Vec2 droneDirection(Vec2 vector) {
    const float length=std::hypot(vector.x,vector.y);
    return length>.001f ? Vec2{vector.x/length,vector.y/length} : Vec2{0.f,1.f};
}

struct DroneCourse {
    Vec2 socket,kick,brake,muzzle;
    Vec2 along{};
    float stretch{},departure{},turn{},bank{};

    DroneFlightPose sample(float travel) const {
        const float u=std::clamp(travel,0.f,1.f);
        const float ease=u*u*(3.f-2.f*u);
        // A long cubic already eases along its chord. Applying another
        // smoothstep to it made a crossing disappear for a frame at mid-flight.
        // Keep the authored curve sideways. Along the chord, a short ramp
        // at either end brackets a constant-speed cruise on long transfers.
        constexpr float ramp=.065f;
        const float edge=std::min(u,1.f-u);
        const float v=(edge<ramp ? edge*edge/(2.f*ramp) : edge-ramp*.5f)/(1.f-ramp);
        const float glide=u<=.5f ? v : 1.f-v;
        const float t=ease;
        const float back=1.f-t;
        Vec2 nose{back*back*back*socket.x+3.f*back*back*t*kick.x+3.f*back*t*t*brake.x+t*t*t*muzzle.x,
                        back*back*back*socket.y+3.f*back*back*t*kick.y+3.f*back*t*t*brake.y+t*t*t*muzzle.y};
        if(stretch>0.f && u>0.f && u<1.f) {
            const float progress=(nose.x-socket.x)*along.x+(nose.y-socket.y)*along.y;
            const float advance=(glide-progress)*stretch;
            nose.x+=(muzzle.x-socket.x)*advance;
            nose.y+=(muzzle.y-socket.y)*advance;
        }
        // The chassis can back away from a port without spinning through
        // 180 degrees at each zero of the path derivative. A side thruster
        // banks into the crossing and levels out on the recorded bore.
        const float lean=4.f*u*(1.f-u);
        const float heading=departure+ease*turn+lean*lean*bank;
        return {socket,nose,heading-std::numbers::pi_v<float>*.5f};
    }
};

inline DroneCourse droneTransfer(Vec2 start,Vec2 tangent,Vec2 muzzle,Vec2 bearing,float kickLimit=52.f) {
    const Vec2 aim=droneDirection(bearing);
    const float distance=std::hypot(muzzle.x-start.x,muzzle.y-start.y);
    const float impulse=std::min(kickLimit,distance*.37f);
    const float braking=std::min(34.f,distance*.25f);
    const Vec2 chord{muzzle.x-start.x,muzzle.y-start.y};
    constexpr float tau=2.f*std::numbers::pi_v<float>;
    const float departure=std::atan2(tangent.y,tangent.x);
    const float turn=std::remainder(std::atan2(aim.y,aim.x)-departure,tau);
    const float mid=departure+.5f*turn;
    // The hull turns by at most forty degrees away from its launch-to-aim
    // interpolation. A short backwards transfer keeps the same heading.
    constexpr float maxBank=40.f*std::numbers::pi_v<float>/180.f;
    const float bank=maxBank*(chord.y*std::cos(mid)-chord.x*std::sin(mid))/std::max(90.f,distance);
    const float stretch=std::clamp((distance-96.f)/150.f,0.f,1.f);
    const float length2=std::max(1.f,chord.x*chord.x+chord.y*chord.y);
    const Vec2 along{chord.x/length2,chord.y/length2};
    return {start,{start.x+tangent.x*impulse,start.y+tangent.y*impulse},
            {muzzle.x-aim.x*braking,muzzle.y-aim.y*braking},muzzle,along,stretch,departure,turn,bank};
}

inline Vec2 droneBay(Vec2 hull,bool midboss,int slot,int side) {
    return {hull.x+side*((midboss ? 18.f : 28.f)+3.f*(slot%3)),
            hull.y+(midboss ? 9.f : 13.f)-3.f*(slot%2)};
}

inline DroneCourse droneEjection(Vec2 hull,Vec2 muzzle,Vec2 bearing,bool midboss,int slot,int launchSide=0) {
    const int side=launchSide ? launchSide : droneLaunchSide(hull,muzzle,slot);
    return droneTransfer(droneBay(hull,midboss,slot,side),{float(side),.42f},muzzle,bearing,midboss ? 40.f : 54.f);
}

// The nozzle leaves on its last firing bearing, banks back and enters the
// same flank. The receiving bay follows the carrier throughout the approach.
inline DroneCourse droneRecovery(Vec2 from,Vec2 bearing,Vec2 liveHull,bool midboss,int slot,int launchSide) {
    const int side=launchSide ? launchSide : droneLaunchSide(liveHull,from,slot);
    return droneTransfer(from,droneDirection(bearing),droneBay(liveHull,midboss,slot,side),
                         {-float(side),-.42f},36.f);
}

inline DroneFlightPose droneFlightPose(Vec2 hull,Vec2 muzzle,Vec2 bearing,bool midboss,int slot,float travel,int launchSide=0) {
    return droneEjection(hull,muzzle,bearing,midboss,slot,launchSide).sample(travel);
}

} // namespace neon
