#pragma once

#include "BossBarrage.hpp"

#include <array>

namespace neon {

// The same field reaches score chips on the road and cancelling bullets at a
// signature change. Power and bomb drops keep their normal attraction rules.
struct RainCollection {
    static constexpr int Capacity=12;
    static constexpr int PointsPerRound=10;
    static constexpr float TrailTime=.62f;
    static constexpr float Lifetime=1.35f;
    struct Trace { Vec2 pos{}; float distanceSquared{}; };
    std::array<Trace,Capacity> traces{};
    Vec2 center{};
    int count{}, multiplier{};
    float remaining{};

    static bool reaches(Vec2 from,Vec2 to,float width,float height,int tier) {
        if(tier<2 || to.x<0.f || to.x>width || to.y<0.f || to.y>height) return false;
        if(tier>=4) return true;
        const float dx=from.x-to.x,dy=from.y-to.y;
        const float radius=tier==2?132.f:192.f;
        return dx*dx+dy*dy<=radius*radius;
    }

    // Keep the nearest twelve in a stable order. The render budget and the
    // payout are independent of how many more bullets cover the field.
    void include(Vec2 pos) {
        const float dx=pos.x-center.x,dy=pos.y-center.y;
        const float distance=dx*dx+dy*dy;
        if(count==Capacity && distance>=traces.back().distanceSquared) return;
        if(count<Capacity) ++count;
        int slot=count-1;
        while(slot>0 && distance<traces[slot-1].distanceSquared) {
            traces[slot]=traces[slot-1];
            --slot;
        }
        traces[slot]={pos,distance};
    }

    int points() const { return count*multiplier*PointsPerRound; }
};

} // namespace neon
