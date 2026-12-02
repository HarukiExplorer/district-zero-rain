#pragma once

#include "Game.hpp"

#include <stdexcept>

namespace neon::boss_pattern_tests {

inline void checkRelayFunnels() {
    constexpr float tick=1.f/60.f;
    const auto require=[](bool ok,const char* why) { if (!ok) throw std::runtime_error(why); };
    const auto encounter=[](Difficulty rank,int phase) {
        Game g;
        g.screen=Screen::Playing;
        g.setFieldWidth(480.f);
        g.difficulty=rank;
        g.sector=3;
        g.bossPhase=phase;
        g.player.pos={240.f,550.f};
        g.player.invulnerable=100.f;
        auto& boss=g.enemies.emplace_back();
        boss.kind=EnemyKind::Boss;
        boss.pos=boss.origin={240.f,98.f};
        boss.hp=boss.maxHp=200;
        boss.radius=41.f;
        boss.shotTimer=100.f; // Listen to the detached emitters in isolation.
        return g;
    };
    for (auto rank:allDifficulties) {
        auto g=encounter(rank,2);
        g.update(tick,{});
        auto& boss=g.enemies.front();
        auto& wing=boss.funnels;
        require(wing.size()==(rank>=Difficulty::Hard ? 3u : 2u),"Spire repeaters ignoring difficulty");
        require(wing[0].launchHull==boss.pos && wing[0].pos.x<boss.pos.x-20.f && wing[1].pos.x>boss.pos.x+20.f,
                "Spire repeaters did not separate from physical carrier sockets");
        for (int i=0;i<180 && wing[0].mode!=FunnelMode::Charging;++i) g.update(tick,{});
        require(wing[0].mode==FunnelMode::Charging && wing[0].pos.x<boss.pos.x-50.f,
                "Repeater failed to launch and lock a separate firing station");
        const float before=wing[0].pos.x,lock=wing[0].target.x;
        g.setFieldWidth(600.f);
        require(std::abs(wing[0].pos.x-before*1.25f)<.01f && wing[0].target.x==lock*1.25f,
                "Locked repeater and aim did not resize together");
        const auto locked=wing[0];
        g.player.pos.x+=75.f;
        for (int i=0;i<80 && g.bullets.empty();++i) g.update(tick,{});
        require(g.bullets.size()==static_cast<size_t>(locked.rays),"Repeater release did not match its warning");
        for (int ray=0;ray<locked.rays;++ray) {
            const auto& b=g.bullets[ray];
            require(b.guardianRound && std::abs(std::atan2(b.velocity.y,b.velocity.x)-locked.rayAngle(ray))<.001f &&
                    std::hypot(b.pos.x-b.travel.x-locked.pos.x,b.pos.y-b.travel.y-locked.pos.y)<.01f,
                    "Repeater fired from the hull or followed a target after lock");
        }
        // The right station is still warning. A lethal hit cancels its pending shot,
        // leaves the carrier and left volley intact, then dispatches a replacement.
        auto& right=wing[1];
        require(right.exposed(),"Second repeater was not an independent target");
        const int hp=boss.hp;
        for (int i=0;i<right.hp;++i) g.shots.push_back({{right.pos.x,right.pos.y+12.f},{0.f,-860.f}});
        g.update(tick,{});
        require(right.mode==FunnelMode::Rebuilding && boss.hp==hp &&
                g.bullets.size()==static_cast<size_t>(locked.rays),"Destroying a repeater damaged its owner or erased a live salvo");
        int leftShots=0;
        for (int frame=0;frame<420 && right.mode==FunnelMode::Rebuilding;++frame) {
            g.update(tick,{});
            for (const auto& event:g.events) {
                if (event.kind!=EventKind::EnemyShot) continue;
                require(event.pos.x<g.fieldWidth*.7f,"Destroyed repeater fired during its rebuild");
                if (event.pos.x<g.fieldWidth*.4f) ++leftShots;
            }
        }
        require(right.mode==FunnelMode::Launching && leftShots>0 && right.hp==right.maxHp,
                "Independent repeater denial and re-dispatch cycle failed");
        for (int frame=0;frame<320 && right.mode!=FunnelMode::Charging;++frame) g.update(tick,{});
        require(right.mode==FunnelMode::Charging,"Rebuilt repeater never resumed firing");

        BombAttack bomb{};
        bomb.count=1;
        bomb.strikes[0]={.from=right.pos,.to=right.pos,.radius=25.f};
        g.bombsInFlight.push_back(bomb);
        g.update(tick,{});
        require(right.mode==FunnelMode::Rebuilding && wing[0].exposed() && boss.hp==hp,
                "Local bomb strike failed to remove only the repeater it touched");
        boss.hp=boss.maxHp/2+1;
        g.shots.push_back({boss.pos,{}});
        g.update(tick,{});
        require(boss.techniqueActive && wing.empty(),"Detached guns remained after the carrier switched techniques");
    }
}
} // namespace neon::boss_pattern_tests
