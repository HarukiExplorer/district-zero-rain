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
        // Fly opposite sides during the same carrier entry. The lock is a formation
        // decision at dispatch, well before each separate aimed fan is painted.
        const auto approach=[&](float direction) {
            auto route=encounter(rank,2);
            route.enemies.front().pos.y=-70.f;
            for(int frame=0;frame<160 && route.enemies.front().funnels.empty();++frame)
                route.update(tick,{.moveX=direction});
            return route;
        };
        auto fromLeft=approach(-1.f),fromRight=approach(1.f);
        const auto& lhs=fromLeft.enemies.front().funnels;
        const auto& rhs=fromRight.enemies.front().funnels;
        require(!lhs.empty() && lhs.size()==rhs.size(),"Mirrored legal approaches did not launch the same formation");
        for(int i=0;i<int(lhs.size());++i) {
            require(std::abs(lhs[i].target.x+rhs[i].target.x-fromLeft.fieldWidth)<.02f &&
                    std::abs(lhs[i].target.y-rhs[i].target.y)<.02f &&
                    std::abs(lhs[i].target.x-rhs[i].target.x)>60.f,
                    "Pilot lane did not move each physical Spire station to its mirrored sortie");
            require(lhs[i].target.x>35.f && rhs[i].target.x<fromRight.fieldWidth-35.f &&
                    std::max(lhs[i].target.y,rhs[i].target.y)<FieldHeight*.43f,
                    "Edge bait placed a relay at the rim or closed the lower flight corridor");
            if(i>0) require(std::hypot(lhs[i].target.x-lhs.front().target.x,lhs[i].target.y-lhs.front().target.y)>65.f,
                            "Spire gun sites overlapped after an edge bait");
        }
        const Vec2 anchor=lhs.front().patrolAnchor,landing=lhs.front().target;
        for(int i=0;i<22;++i) fromLeft.update(tick,{.moveX=1.f});
        require(lhs.front().patrolAnchor==anchor && lhs.front().target==landing,
                "Crossing during a launch dragged the already assigned turret");
        fromLeft.setFieldWidth(600.f);
        require(lhs.front().patrolAnchor==anchor && std::abs(lhs.front().target.x-landing.x*1.25f)<.01f,
                "Resizing changed a baited lane instead of scaling its committed landing site");
        auto high=encounter(rank,2);
        high.player.pos={.24f*high.fieldWidth,FieldHeight*.33f};
        high.update(tick,{});
        for(const auto& gun:high.enemies.front().funnels)
            require(std::hypot(gun.target.x-high.player.pos.x,gun.target.y-high.player.pos.y)>=82.f &&
                    gun.target.y<=FieldHeight*.405f,"A high approach placed a relay directly on its pilot");
        for(float neutral:{.48f,.50f,.52f}) {
            auto centreRun=encounter(rank,2);
            centreRun.player.pos.x=centreRun.fieldWidth*neutral;
            centreRun.update(tick,{});
            const auto& lead=centreRun.enemies.front().funnels.front();
            const auto seat=lead.target;
            require(lead.patrolAnchor.x<.5f,"Small corrections in the centre lane flipped the lead relay");
            for(int frame=0;frame<20;++frame) centreRun.update(tick,{.moveX=1.f});
            require(centreRun.player.pos.x>.58f*centreRun.fieldWidth && lead.mode==FunnelMode::Launching &&
                    lead.target==seat,"Crossing the centreline during launch redirected a relay in midair");
            centreRun.shots.push_back({lead.bodyCentre(),{}});
            centreRun.update(.001f,{});
            require(lead.hp==lead.maxHp-1 && lead.hitFlash>0.f && lead.flash==0.f &&
                    !centreRun.phaseSeal.interception,"A hull hit flashed the muzzle or paid before the kill");
            centreRun.player.score=ExtendScoreInterval-400;
            const auto where=lead.bodyCentre();
            for(int i=0;i<lead.hp;++i) centreRun.shots.push_back({where,{}});
            centreRun.update(.001f,{});
            require(!lead.hp && centreRun.phaseSeal.interception==400 &&
                    centreRun.player.score==ExtendScoreInterval && centreRun.player.lives==4,
                    "An outbound interception must pay double and count towards the next life");
            centreRun.phaseSeal.begin();
            require(!centreRun.phaseSeal.interception,"New health bar inherited the previous interception");
        }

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
        require(wing[0].persistent && wing[0].exposed() && wing[0].pulses==1 && !wing[1].persistent,
                "The standing relay must stay on station while the other guns use sorties");
        const auto fanCentroid=[](const RelayFunnel& f) {
            return f.rayAngle(f.rays/2)-std::atan2(f.target.y-f.pos.y,f.target.x-f.pos.x);
        };
        require(fanCentroid(locked)>.15f && fanCentroid(wing[0])<-.15f,
                "The standing relay's first two warnings must rake opposite flanks");
        // The right station is still warning. A lethal hit cancels its pending shot,
        // leaves the carrier and left volley intact, then dispatches a replacement.
        auto& right=wing[1];
        require(right.exposed(),"Second repeater was not an independent target");
        const int hp=boss.hp;
        for (int i=0;i<right.hp;++i) g.shots.push_back({{right.pos.x,right.pos.y+12.f},{0.f,-860.f}});
        g.update(tick,{});
        require(right.mode==FunnelMode::Rebuilding && boss.hp==hp &&
                g.bullets.size()==static_cast<size_t>(locked.rays),"Destroying a repeater damaged its owner or erased a live salvo");
        require(g.phaseSeal.interception==200,"A returning repeater counted as an outbound interception");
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
        for(int frame=0;frame<100 && right.mode!=FunnelMode::Returning;++frame) g.update(tick,{});
        require(right.mode==FunnelMode::Returning && right.pos==right.returnFrom && right.timer==right.duration,
                "Last shot must release a flanking repeater on its return course immediately");
        const auto from=right.returnFrom,bearing=right.returnBearing;
        g.update(tick,{});
        const auto returning=droneRecovery(from,bearing,boss.pos,false,1,right.launchSide).sample(1.f-right.timer/right.duration);
        require(right.pos==returning.nose && right.pos!=from,"Returning gun did not follow its moving carrier");
        for(int frame=0;frame<45 && right.mode==FunnelMode::Returning;++frame) g.update(tick,{});
        require(right.mode==FunnelMode::Docked && right.pos==droneBay(boss.pos,false,1,right.launchSide),
                "A flanking repeater disappeared before docking at its actual bay");
        for(int frame=0;frame<170 && right.mode!=FunnelMode::Charging;++frame) g.update(tick,{});
        require(right.mode==FunnelMode::Charging,"Docked repeater failed to fly a second sortie");
        BombAttack bomb{};
        bomb.count=1;
        bomb.strikes[0]={.from=right.pos,.to=right.pos,.radius=25.f};
        g.bombsInFlight.push_back(bomb);
        g.update(tick,{});
        require(right.mode==FunnelMode::Rebuilding && wing[0].exposed() && boss.hp==hp,
                "Local bomb strike failed to remove only the repeater it touched");
        const auto persistentShots=wing[0].pulses;
        require(persistentShots>=2,"Standing relay did not issue repeated waves");
        const auto centre=wing[0].bodyCentre();
        const int previousScore=g.player.score;
        for(int shot=0;shot<wing[0].hp;++shot) g.shots.push_back({centre,{}});
        g.update(.001f,{});
        require(wing[0].mode==FunnelMode::Destroyed && !wing[0].vulnerable(),"Standing relay failed to break under sustained fire");
        require(g.player.score==previousScore,"A later drone paid the same bar's bonus twice");
        for(int frame=0;frame<430;++frame) g.update(tick,{});
        require(wing[0].mode==FunnelMode::Destroyed && wing[0].pulses==persistentShots,
                "Destroyed standing relay reappeared or fired again during the same HP bar");
        boss.hp=boss.maxHp/2+1;
        g.shots.push_back({boss.pos,{}});
        g.update(tick,{});
        require(boss.techniqueActive && wing.empty(),"Detached guns remained after the carrier switched techniques");
    }
}
} // namespace neon::boss_pattern_tests
