#pragma once

#include "Game.hpp"

#include <algorithm>
#include <cmath>

namespace neon {

// A yielding interceptor turns through a banked half loop. The extra lift
// starts and ends at zero displacement and blends back into the climb
// before the hull reaches the upper edge of the field. Only spent hulls fly it.
struct MidbossExit {
    static constexpr float Turn=.32f, Settle=.46f, Radius=31.f;
    static constexpr float Rate=3.14159265f/Turn;
    static constexpr float Dive=420.f, Climb=185.f, Acceleration=440.f;

    static Vec2 offset(float t,int sector) {
        const float side=sector%2 ? 1.f : -1.f;
        const float u=std::min(1.f,t/Settle),q=1.f-u*u;
        return {side*Radius*(1.f-std::cos(Rate*std::min(t,Turn))),Dive*t*q*q*q};
    }
    static void advance(Enemy& e,int sector,float dt) {
        const auto start=offset(e.leaving,sector);
        e.leaving+=dt;
        const auto end=offset(e.leaving,sector);
        e.pos.x+=end.x-start.x;
        e.pos.y+=end.y-start.y-(Climb+Acceleration*e.leaving)*dt;
    }

    // The nose, the socket lights and the exhaust follow the tangent.
    // The derivative of t * (1-u²)³ is (1-u²)² * (1-7u²).
    static float heading(float t,int sector) {
        const float u=std::min(t/Settle,1.f),q=1.f-u*u;
        const float dx=t<Turn ? Radius*Rate*std::sin(Rate*t) : 0.f;
        const float dy=Dive*q*q*(1.f-7.f*u*u)-Climb-Acceleration*t;
        return (sector%2 ? -1.f : 1.f)*std::atan2(dx,dy);
    }
};

} // namespace neon
