#pragma once

#include "Game.hpp"
#include <array>
#include <limits>

namespace neon {

// The field is frozen during the countdown. Rank a few fixed positions on
// the far half of the board, so the readout stays still for all three beats.
inline Vec2 reentryAnchor(const Game& g) {
    const bool top=g.player.pos.y>=FieldHeight*.5f;
    const float y=top?99.f:FieldHeight-91.f;
    const float inner=y+(top?74.f:-74.f);
    const float c=g.fieldWidth*.5f;
    const float dx=std::max(0.f,c-62.f);
    Vec2 best{c,y};
    float least=std::numeric_limits<float>::max();
    for(auto point:std::array{best,Vec2{c-dx,y},Vec2{c+dx,y},Vec2{c,inner},Vec2{c-dx,inner},Vec2{c+dx,inner}}) {
        float cost=0.f;
        const auto cover=[&](Vec2 pos,float radius,float weight) {
            const float x=pos.x-point.x,y=pos.y-point.y;
            const float limit=39.f+radius;
            if(x*x+y*y<limit*limit) cost+=weight;
        };
        for(const auto& enemy:g.enemies) {
            if(enemy.hp<=0) continue;
            const bool guardian=enemy.kind==EnemyKind::Boss || enemy.kind==EnemyKind::Midboss;
            cover(enemy.pos,guardian?std::max(88.f,enemy.radius):enemy.radius+12.f,guardian?1024.f:24.f);
            for(const auto& drone:enemy.funnels) if(drone.exposed()) cover(drone.bodyCentre(),22.f,8.f);
        }
        if(g.signal.kind!=SignalKind::None) cover(g.signal.pos,g.signal.radius,12.f);
        for(const auto& item:g.pickups) cover(item.pos,11.f,1.f);
        for(const auto& shot:g.bullets) cover(shot.pos,shot.radius,3.f);
        if(cost==0.f) return point;
        if(cost<least) { best=point; least=cost; }
    }
    return best;
}

} // namespace neon
