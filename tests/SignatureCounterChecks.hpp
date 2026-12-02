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

inline Vec2 followWarnings(const Game& game,const Enemy& e,Vec2 previous) {
    if(e.counter.active() && e.counter.age>=.25f &&
       (e.counter.temporary || e.partingScore.kind!=BossSignature::None)) return e.counter.exit;
    if(e.partingStep>0) return previous;
    const bool warning=e.tell.pattern==AttackPattern::Signature;
    const auto& score=warning?e.tell.signature:e.sequence.kind!=BossSignature::None?e.sequence:game.bossDischarge.attack.signature;
    if(score.kind==BossSignature::None) return previous;
    if(score.kind==BossSignature::Seal && !e.counter.active()) {
        // The cross marks two dangerous nib strokes. Slip sideways for two
        // strokes, or through the missing sector if a third stamp is shown.
        const float angle=score.beats>2 ? score.openAngle(2) : score.focus.x<score.width*.5f ? 0.f : 3.141593f;
        return {score.focus.x+85.f*std::cos(angle),score.focus.y+85.f*std::sin(angle)};
    }
    if(warning) return score.refugePoint(0);
    if(score.kind==BossSignature::RelayEcho) {
        // Change receiver after the travelling sound reaches the previous
        // receiver. The emission from the tower itself happens earlier.
        const float age=game.elapsed-game.bossDischarge.firedAt+score.delay(game.bossDischarge.beat);
        int receiver=0;
        for(int j=0;j<score.beats-1;++j) {
            const auto ray=score.path(j,0);
            const float arrival=score.delay(j)+(SignatureCounter::distance(score.echoTarget(j),score.anchor(j))-17.f)/
                                               std::hypot(ray.velocity.x,ray.velocity.y);
            if(age>=arrival-(j==0?.12f:0.f)) receiver=j+1;
        }
        return score.echoTarget(receiver);
    }
    if(e.sequence.kind==BossSignature::None) return previous;
    return score.refugePoint(score.markedOpeningBeat(e.nextBeat,score.beatProgress(e.nextBeat,e.sequenceAge)));
}

// Same encounter and seed for both pilots. One moves to its first shelter
// and parks; the other flies the advertised transfers through one whole cast.
// Primary bullets, hulls, hitboxes and valve timing are all live.
inline void checkFlights() {
    constexpr float dt=1.f/60.f;
    for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true}) {
        const auto& boss=mid ? midbossFor(sector) : bossFor(sector);
        for(int bar=1;bar<=boss.phases;++bar) for(int volley=0;volley<=1;++volley) for(bool move:{false,true}) {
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
                if(move) shelter=followWarnings(game,e,shelter);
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
            if(move ? (hit || !complete) : !hit) throw std::runtime_error(std::string(move?
                "Advertised escape failed in district ":"A parked pilot survived district ")+std::to_string(sector)+
                (mid?" midboss ":" boss ")+std::to_string(bar)+" variation "+std::to_string(volley));
        }
    }
}
inline void check() {checkGeometry(); checkFlights();}
}
