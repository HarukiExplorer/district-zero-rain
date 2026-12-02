#pragma once

#include "BossBarrage.hpp"
#include <numbers>

namespace neon {

// The flight is sampled by the moving carriage and its folding rails. The
// nose reaches the recorded bore exactly; subsequent rounds use that point.
struct DroneFlightPose {
    Vec2 socket{}, nose{};
    float angle{};
};

inline DroneFlightPose droneFlightPose(Vec2 hull,Vec2 muzzle,Vec2 bearing,bool midboss,int slot,float travel) {
    const float side=std::abs(muzzle.x-hull.x)>30.f ? (muzzle.x<hull.x ? -1.f : 1.f) : (slot%2 ? 1.f : -1.f);
    const Vec2 socket{hull.x+side*((midboss ? 18.f : 28.f)+3.f*(slot%3)),
                      hull.y+(midboss ? 9.f : 13.f)-3.f*(slot%2)};
    const float speed=std::hypot(bearing.x,bearing.y);
    const Vec2 aim=speed>.001f ? Vec2{bearing.x/speed,bearing.y/speed} : Vec2{0.f,1.f};
    const float distance=std::hypot(muzzle.x-socket.x,muzzle.y-socket.y);
    const float throwLength=std::min(midboss ? 40.f : 54.f,distance*.37f);
    const float approach=std::min(34.f,distance*.25f);
    const Vec2 kick{socket.x+side*throwLength,socket.y+throwLength*.42f};
    const Vec2 brake{muzzle.x-aim.x*approach,muzzle.y-aim.y*approach};
    const float u=std::clamp(travel,0.f,1.f), t=u*u*(3.f-2.f*u), back=1.f-t;
    const Vec2 nose{back*back*back*socket.x+3.f*back*back*t*kick.x+3.f*back*t*t*brake.x+t*t*t*muzzle.x,
                    back*back*back*socket.y+3.f*back*back*t*kick.y+3.f*back*t*t*brake.y+t*t*t*muzzle.y};
    const Vec2 tangent{back*back*(kick.x-socket.x)+2.f*back*t*(brake.x-kick.x)+t*t*(muzzle.x-brake.x),
                       back*back*(kick.y-socket.y)+2.f*back*t*(brake.y-kick.y)+t*t*(muzzle.y-brake.y)};
    constexpr float pi=std::numbers::pi_v<float>;
    const float heading=std::hypot(tangent.x,tangent.y)>.01f ? std::atan2(tangent.y,tangent.x) : std::atan2(aim.y,aim.x);
    const float align=std::clamp((u-.65f)/.35f,0.f,1.f);
    const float angle=heading+align*align*(3.f-2.f*align)*std::remainder(std::atan2(aim.y,aim.x)-heading,2.f*pi);
    return {socket,nose,angle-pi*.5f};
}

} // namespace neon
