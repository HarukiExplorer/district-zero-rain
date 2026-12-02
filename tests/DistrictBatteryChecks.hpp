#pragma once
#include "Game.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace neon::districtBatteryTests {
inline void checkGeometry() {
    for(int sector=1;sector<=5;++sector) for(bool mid:{false,true}) for(int rank:{0,2,4}) {
        for(float width:{320.f,480.f,720.f}) for(int beat:{0,1}) {
            DistrictBattery rack{};
            rack.sector=sector; rack.midboss=mid; rack.phase=mid?3:7; rack.rank=rank;
            rack.beat=beat; rack.volley=1; rack.width=width;
            for(Vec2 point:{Vec2{14,30},Vec2{464,62},Vec2{240,490},Vec2{15,625},Vec2{466,621}}) {
                const auto start=Vec2{point.x*rack.aspect(),point.y};
                rack.charge(start);
                const auto refuge=rack.fieldPoint(rack.escapeStep(),0.f);
                const auto head=rack.path(rack.lanes()/2);
                const auto impact=head.pointAt(rack.passageTime());
                if(std::hypot(impact.x-start.x,impact.y-start.y)>.003f)
                    throw std::runtime_error("A district battery let the captured position stand still");
                // Wait for the wind-up, then move at focus speed until clear.
                // A 0.18 s reaction even on the shortest late-bar wind-ups
                // leaves the charge plus the real flight of the leading tooth.
                for(int i=0;i<rack.count();++i) {
                    const auto ray=rack.path(i);
                    const int port=(i%rack.lanes())%rack.portsPerRow();
                    const auto bore=rack.path(i/rack.lanes()*rack.lanes()+port);
                    if(ray.origin!=bore.origin)
                        throw std::runtime_error("A district battery released a round outside its drilled row");
                    const auto a=ray.pointAt(ray.curveTime), b=ray.pointAt(ray.curveTime+.2f);
                    if(ray.extinguishAtBend || std::hypot(b.x-a.x,b.y-a.y)<8.f)
                        throw std::runtime_error("A secondary battery round stopped at the end of its burn");
                    for(int frame=0;frame<=300;++frame) {
                        const float t=frame/60.f;
                        const auto live=ray.pointAt(t);
                        if(t>ray.curveTime && (live.x<0.f || live.x>width || live.y<0.f || live.y>FieldHeight)) break;
                        const float length=std::hypot(refuge.x-start.x,refuge.y-start.y);
                        const float progress=std::min(1.f,(t+.02f)*PlayerFocusSpeed/length);
                        const Vec2 pilot{std::lerp(start.x,refuge.x,progress),std::lerp(start.y,refuge.y,progress)};
                        if(std::hypot(pilot.x-live.x,pilot.y-live.y)<=7.2f)
                            throw std::runtime_error("A battery tooth blocked its moving opening in district "+
                                std::to_string(sector)+" phase "+std::to_string(rack.phase)+" beat "+std::to_string(beat)+
                                " at "+std::to_string(point.x)+","+std::to_string(point.y)+" width "+std::to_string(width));
                    }
                }
            }
        }
    }
}
inline void check() {
    checkGeometry();
    // A volley viewed at the original centre contact must already have a
    // visible longitudinal silhouette, even on the narrower interception hull.
    for(int district=1;district<=5;++district) for(bool mid:{false,true}) {
        DistrictBattery rack{};
        rack.sector=district; rack.midboss=mid; rack.phase=2; rack.rank=4;
        rack.charge({240.f,490.f});
        float low=1000.f,high=-1000.f;
        for(int lane=0;lane<rack.lanes();++lane) {
            const auto at=rack.path(lane).pointAt(rack.passageTime());
            const float depth=rack.broadside() ? at.x : at.y;
            low=std::min(low,depth); high=std::max(high,depth);
        }
        if(high-low<19.f)
            throw std::runtime_error("A district's normal battery collapsed to a flat front");
    }
    constexpr float dt=1.f/60.f;
    for(int sector=1;sector<=5;++sector) for(bool mid:{false,true}) {
        Game game;
        game.startPractice(sector);
        game.difficulty=Difficulty::Ultimate;
        if(mid) {
            game.sectorTime=game.interceptionTime()-dt*.5f;
            game.update(dt,{});
            if(!game.midbossActive()) throw std::runtime_error("Expected the district interception");
            game.screen=Screen::Playing;
            game.bossIntro={};
            game.enemies.clear();
        }
        game.bossPhase=mid ? 0 : 1; game.midbossPhase=mid ? 1 : 0;
        if(!mid) game.sectorTime=SectorDuration+1.f;
        game.player.invulnerable=60.f;
        auto& boss=game.enemies.emplace_back();
        boss.kind=mid ? EnemyKind::Midboss : EnemyKind::Boss;
        boss.pos=boss.origin={240.f,98.f};
        boss.radius=mid?28.f:41.f; boss.hp=boss.maxHp=400; boss.shotTimer=.4f;
        int launch=0,auxiliary=0;
        float first=-1.f,interval=0.f;
        for(int step=0;step<600 && launch<2;++step) {
            const auto charging=boss.battery;
            game.update(dt,{});
            for(const auto& event:game.events) {
                if(event.kind==EventKind::EnemyShot && event.impactTarget==boss.kind && event.bossPhase==1) {
                    if(!launch) {first=game.elapsed; interval=boss.shotTimer;}
                    ++launch;
                }
                if(event.kind==EventKind::BatteryShot) {
                    ++auxiliary;
                    if(launch!=1 || std::abs(game.elapsed-first-auxiliary*interval/3.f)>dt+.0003f)
                        throw std::runtime_error("The secondary mount missed its third of the district beat");
                    const auto& recoil=boss.releasedBattery;
                    if(!charging.sighted || !recoil.sighted || recoil.beat!=charging.beat ||
                       recoil.target!=charging.target || std::abs(boss.batteryFiredAt-boss.age)>.0001f)
                        throw std::runtime_error("A firing battery lost its charged sockets on the release tick");
                    for(int i=0;i<recoil.count();++i)
                        if(recoil.path(i).origin!=charging.path(i).origin)
                            throw std::runtime_error("A battery muzzle moved between charge and recoil");
                }
            }
        }
        if(launch!=2 || auxiliary!=2) throw std::runtime_error("An Ultimate district lost its triple firing cadence");
    }
}
} // namespace neon::districtBatteryTests
