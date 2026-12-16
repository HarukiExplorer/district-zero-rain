#pragma once

#include "Game.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>

namespace neon {

// Meter the four corners independently. Bilinear splats keep a row
// crossing the centre line from switching a whole half of the street.
struct BarrageLight {
    // A socket can be visible for several beats before it releases.
    // Its preview never contributes the shell's light or break-up.
    static bool onGlass(const EnemyBullet& b,float width) {
        return b.holdTime<=0.f && b.pos.x>=0.f && b.pos.x<=width &&
               b.pos.y>=0.f && b.pos.y<=FieldHeight;
    }
    std::array<float,4> exposure{};
    std::array<const EnemyBullet*,2> emitters(std::span<const EnemyBullet> rounds,float width,float dt) {
        std::array<const EnemyBullet*,2> lamps{};
        std::array<float,4> area{};
        for(const auto& b:rounds) {
            if(b.flight<=0.f || !onGlass(b,width)) continue;
            const float u=std::clamp(b.pos.x/width*1.7f-.35f,0.f,1.f);
            const float v=std::clamp(b.pos.y/FieldHeight*1.7f-.35f,0.f,1.f);
            const float weight=b.radius*b.radius;
            const float top=(1.f-v)*weight,bottom=v*weight;
            area[0]+=top*(1.f-u);
            area[1]+=top*u;
            area[2]+=bottom*(1.f-u);
            area[3]+=bottom*u;
            // One reflection per side. Use the actual source, never a
            // centroid between two guns or an intersection of their rays.
            if(b.flight>=.21f || b.fieldRound || b.crossfireRound) continue;
            const auto port=b.pastPosition(b.flight);
            if(port.y<0.f || port.y>FieldHeight || port.x<0.f || port.x>width) continue;
            auto& lamp=lamps[port.x>=width*.5f];
            if(!lamp || b.flight<lamp->flight) lamp=&b;
        }
        // Fast iris, slower recovery. The field cannot flash back to full
        // brightness on the frame a bomb takes out several hundred rounds.
        const float close=-std::expm1(-9.f*dt),open=-std::expm1(-3.f*dt);
        for(int i=0;i<4;++i) {
            const float target=area[i]/(area[i]+396.f);
            exposure[i]=std::lerp(exposure[i],target,target>exposure[i]?close:open);
        }
        return lamps;
    }
};

} // namespace neon
