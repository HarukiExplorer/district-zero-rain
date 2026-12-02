#pragma once
#include "Game.hpp"
#include "DistrictMidbosses.hpp"
#include <stdexcept>
#include <string>

namespace neon::signatureCounterTests {

inline void checkGeometry() {
    for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true}) for(auto rank:allDifficulties) {
        SignaturePlan p;
        p.kind=encounterTechnique(sector,1,0,mid); p.difficulty=rank;
        for(int hand:{-1,1}) {
            p.side=hand;
            SignatureCounter s;
            const Vec2 from{240,521},to{from.x+hand*49.f,from.y-25.f};
            s.arm(p,sector,2,from,to,.79f);
            if(!s.active() || s.count()>40) throw std::runtime_error("Incorrect crossing-bank capacity");
            float idle=1.e6f,moving=1.e6f;
            auto wider=s; wider.refit(1.65f);
            for(int ray=0;ray<s.count();++ray) {
                const auto path=s.path(ray);
                const auto widePath=wider.path(ray);
                for(int frame=0;frame<32;++frame) {
                    const float t=frame/90.f;
                    if(t<path.hold || t>path.hold+path.curveTime) continue;
                    const auto point=path.pointAt(t);
                    idle=std::min(idle,SignatureCounter::distance(from,point));
                    moving=std::min(moving,SignatureCounter::distance(to,point));
                    const auto scaled=widePath.pointAt(t);
                    if(SignatureCounter::distance({point.x*1.65f,point.y},scaled)>.01f)
                        throw std::runtime_error("Resize moved a crossing stroke off its warning");
                }
            }
            if(idle>5.4f || moving<8.f)
                throw std::runtime_error("A crossing bank missed its old lock or overran the new refuge");
        }
    }
}

// In every live half-bar, fly once to its initial shelter and then park.
// Original primary volleys, projectiles, player collisions and valve timing
// remain enabled, including the time needed for the final Spillway crest.
inline void checkParking() {
    constexpr float dt=1.f/60.f;
    for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true}) {
        const auto& boss=mid ? midbossFor(sector) : bossFor(sector);
        for(int bar=1;bar<=boss.phases;++bar) for(int volley=0;volley<=1;++volley) {
            Game game(241); game.screen=Screen::Playing;
            game.extra=sector==ExtraSector; game.sector=sector; game.difficulty=Difficulty::Ultimate;
            if(mid) {
                game.sectorTime=game.interceptionTime()-.5f*dt;
                game.update(dt,{});
                if(!game.midbossActive()) throw std::runtime_error("Missing real midboss encounter");
                game.screen=Screen::Playing; game.bossIntro={}; game.enemies.clear();
            }
            game.bossPhase=mid?0:bar; game.midbossPhase=mid?bar:0;
            game.player.pos={FieldWidth*.5f,545.f}; game.player.invulnerable=0.f;
            auto& e=game.enemies.emplace_back();
            e.kind=mid?EnemyKind::Midboss:EnemyKind::Boss; e.radius=mid?28.f:41.f;
            e.pos=e.origin={FieldWidth*.5f,98.f}; e.maxHp=boss.phaseHp(bar);
            e.hp=e.maxHp/2; e.volley=volley; e.techniqueActive=true; e.shotTimer=1.4f;
            int warning=-1;
            Vec2 shelter=game.player.pos;
            bool hit=false,complete=false;
            for(int tick=0;tick<900 && !hit && !complete;++tick) {
                if(e.tell.pattern==AttackPattern::Signature && warning<0) {
                    warning=tick; shelter=e.tell.signature.refugePoint(0);
                }
                Input input; input.focus=true;
                if(warning>=0 && tick-warning>=15) {
                    input.moveX=(shelter.x-game.player.pos.x)/(PlayerFocusSpeed*dt);
                    input.moveY=(shelter.y-game.player.pos.y)/(PlayerFocusSpeed*dt);
                }
                game.update(dt,input);
                for(const auto& event:game.events) {
                    if(event.kind==EventKind::CriticalContact || event.kind==EventKind::PlayerHit) hit=true;
                    if(event.kind==EventKind::SignatureWarning && warning>=0) complete=true;
                }
            }
            if(!hit) throw std::runtime_error("A parked pilot survived district "+std::to_string(sector)+
                (mid?" midboss ":" boss ")+std::to_string(bar)+" variation "+std::to_string(volley));
        }
    }
}
inline void check() {checkGeometry(); checkParking();}
}
