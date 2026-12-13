#pragma once

#include "Game.hpp"

namespace neon {

// The pilot can change speed between two rounds of the primary guns.
// Both the launch and the pilot-select display use these wing sockets.
template<class Emit>
inline void wingVolley(Pilot pilot,Vec2 centre,Emit emit) {
    for(float side:{-1.f,1.f}) {
        const auto send=[&](float x,float vx,float vy,ShotKind kind) {
            emit(PlayerShot{.pos={centre.x+side*x,centre.y-3.f},.velocity={side*vx,-vy},
                            .kind=kind,.fromWing=true});
        };
        switch(pilot) {
        case Pilot::Nagi:
            // Meet exactly 210 field units ahead, then cut opposite lanes.
            send(14.f,-60.f,900.f,ShotKind::Lance);
            break;
        case Pilot::Kohaku:
            // Trisect each half of her normal fan in lateral velocity.
            send(12.f,105.f,765.f,ShotKind::Fan);
            send(16.f,210.f,765.f,ShotKind::Fan);
            break;
        case Pilot::Shion:
            // Open outside the primary needles, then arc back to a target.
            send(16.f,230.f,565.f,ShotKind::Seeker);
            break;
        }
    }
}

} // namespace neon
