#pragma once
#include "Game.hpp"
#include "DistrictMidbosses.hpp"
#include <stdexcept>
#include <string>

namespace neon::signatureCounterTests {

inline void checkGeometry() {
    for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true}) for(auto rank:allDifficulties) {
        SignaturePlan p;
        p.kind=encounterTechnique(sector,1,0,mid); p.difficulty=rank; p.width=FieldWidth; p.height=FieldHeight;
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
                if(path.extinguishAtBend || (path.origin.x>0.f && path.origin.x<FieldWidth &&
                    path.origin.y>0.f && path.origin.y<FieldHeight))
                    throw std::runtime_error("A pursuit gun materialized beside the cockpit");
                const auto end=path.pointAt(path.hold+path.curveTime+3.f);
                if(end.x>=0.f && end.x<=FieldWidth && end.y>=0.f && end.y<=FieldHeight)
                    throw std::runtime_error("A pursuit shot stalled in front of the far rim");
                for(int frame=0;frame<90;++frame) {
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
            const Vec2 corner{11.f,14.f};
            s.arm(p,sector,2,corner,{49.f,52.f},.79f);
            for(int ray=0;ray<s.count();++ray) {
                const auto launch=s.path(ray);
                if(SignatureCounter::distance(corner,launch.origin)<45.f)
                    throw std::runtime_error("A grazing gun on the corner rim fired at point blank range");
            }
        }
    }
}

inline void checkSignatureFronts() {
    // Compare a complete answering bank both ways. Turning a firing
    // strip around cannot turn one move into another on the same hull.
    constexpr int samples=23;
    for(int i=1;i<int(signatureEntries.size());++i) {
        const auto kind=static_cast<BossSignature>(i);
        if(kind==BossSignature::BinaryStar) continue;
        const int district=signatureEntries[i].sector;
        for(int beat=0;beat<4;++beat) {
            float low=1.f,high=0.f;
            for(int n=0;n<samples;++n) {
                const float value=signatureFront(kind,(n+.5f)/samples,beat);
                if(!(value>=0.f && value<=1.00001f)) throw std::runtime_error("Invalid bank contour");
                low=std::min(low,value); high=std::max(high,value);
            }
            if(high-low<.50f) throw std::runtime_error("A named stream lost its relief");
            for(int j=1;j<i;++j) {
                const auto other=static_cast<BossSignature>(j);
                if(signatureEntries[j].sector!=district || other==BossSignature::BinaryStar ||
                   isMidbossSignature(other)!=isMidbossSignature(kind)) continue;
                for(bool mirror:{false,true}) {
                    float d2=0.f;
                    for(int n=0;n<samples;++n) {
                        const float u=(n+.5f)/samples;
                        const float d=signatureFront(kind,u,beat)-signatureFront(other,mirror?1.f-u:u,beat);
                        d2+=d*d;
                    }
                    if(d2<samples*.01f) throw std::runtime_error("Two moves share the same support figure");
                }
            }
            SignatureAperture f;
            f.kind=kind; f.sector=district; f.beat=beat; f.hand=beat%2?-1:1;
            f.flowing=f.phrased=f.contoured=true; f.alongHeight=beat<2;
            f.width=FieldWidth; f.height=FieldHeight;
            f.left=172.f; f.right=308.f; f.top=263.f; f.bottom=377.f;
            for(auto difficulty:allDifficulties) {
                f.rank=int(difficulty);
                auto old=f; old.contoured=false;
                for(int edge=0;edge<4;++edge) for(int j=0;j<f.edgeCount(edge);++j) {
                    const auto p=f.path(edge,j),prior=old.path(edge,j);
                    if(p.origin!=prior.origin || p.kind!=prior.kind || p.hold<0.f || p.hold>.322f)
                        throw std::runtime_error("A figure moved or delayed a fixed firing port");
                    for(float dt:{0.f,p.curveTime*.5f,p.curveTime,f.travelTime()}) {
                        const auto at=p.pointAt(p.hold+dt),was=prior.pointAt(prior.hold+dt);
                        if(f.contains(at) || std::abs(f.alongHeight?at.x-was.x:at.y-was.y)>.001f)
                            throw std::runtime_error("An accent displaced a refuge or swapped transverse lanes");
                    }
                }
            }
        }
    }
}

inline void checkStreamFlight() {
    for(int district=1;district<=ExtraSector;++district) {
        for(bool mid:{false,true}) {
            SignaturePlan score;
            score.kind=encounterTechnique(district,1,0,mid);
            score.phase=1; score.beats=score.authoredBeats(); score.width=FieldWidth;
            score.height=FieldHeight; score.focus={240.f,490.f}; score.side=1;
            SignatureAperture current,archived;
            current.arm(score,district,0,.9f,true);
            score.phrasedBanks=false;
            archived.arm(score,district,0,.9f,true);
            int changed=0;
            for(int edge=0;edge<4;++edge) for(int i=0;i<current.edgeCount(edge);++i) {
                const auto ray=current.path(edge,i), previous=archived.path(edge,i);
                const int group=district==1 ? 4 : district==3 ? 3 : 5;
                const float oldDelay=archived.releaseDelay(edge)+(district==3 ? .040f*(i%group) :
                    district==5 ? .034f*(i/group%4) : .020f*(i%group));
                if(std::abs(previous.hold-oldDelay)>.0001f)
                    throw std::runtime_error("An archived field gun lost its original cadence");
                const auto now=ray.pointAt(.50f),then=previous.pointAt(.50f);
                if(std::hypot(now.x-then.x,now.y-then.y)>16.f) ++changed;
                for(float age: {ray.hold,ray.hold+.25f,ray.hold+ray.curveTime,ray.hold+1.3f}) {
                    if(current.contains(ray.pointAt(age)))
                        throw std::runtime_error("A shaped field gun entered its advertised passage");
                }
            }
            if(changed<2) throw std::runtime_error("A live hull lost its named bank figure");
        }
        SignaturePlan p;
        p.kind=encounterTechnique(district,1,0,false);
        p.width=FieldWidth; p.height=FieldHeight; p.focus={240.f,470.f};
        p.phase=1; p.beats=p.authoredBeats(); p.side=1;
        SignatureAperture bank;
        for(bool coda:{false,true}) {
            bank.arm(p,district,0,.9f,coda);
            if(!coda && !bank.active()) continue; // An authored solo has no accompanying stream.
            int liveBanks=0;
            for(int edge=0;edge<4;++edge) {
                const int ports=bank.edgeCount(edge);
                if(!ports) continue;
                ++liveBanks;
                for(int port=0;port<ports;++port) {
                    const auto round=bank.path(edge,port);
                    const float bend=round.hold+round.curveTime;
                    const auto turning=round.pointAt(bend);
                    const auto gone=round.pointAt(bend+2.5f);
                    if(round.extinguishAtBend || turning.x<0.f || turning.x>FieldWidth ||
                       turning.y<0.f || turning.y>FieldHeight ||
                       (gone.x>=0.f && gone.x<=FieldWidth && gone.y>=0.f && gone.y<=FieldHeight))
                        throw std::runtime_error("A support stream failed to travel through the field and leave the far side");
                }
            }
            if(liveBanks==0 || liveBanks>2) throw std::runtime_error("Invalid number of surface batteries");
        }
        p.liveAmmunition=false;
        bank.arm(p,district,0,.9f);
        for(int edge=0;edge<4;++edge) if(bank.edgeCount(edge)>0 &&
           (bank.flowing || !bank.path(edge,0).extinguishAtBend))
                throw std::runtime_error("A historical practice score lost its original exposure");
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

inline Game startHalfBar(int sector,bool mid,int bar,int volley,Vec2 start) {
    constexpr float dt=1.f/60.f;
    Game game(241);
    game.screen=Screen::Playing;
    game.extra=sector==ExtraSector;
    game.sector=sector;
    game.difficulty=Difficulty::Ultimate;
    if(mid) {
        game.sectorTime=game.interceptionTime()-.5f*dt;
        game.update(dt,{});
        if(!game.midbossActive()) throw std::runtime_error("Missing real midboss encounter");
        game.screen=Screen::Playing; game.bossIntro={}; game.enemies.clear();
    }
    game.bossPhase=mid?0:bar;
    game.midbossPhase=mid?bar:0;
    game.player.pos=start;
    game.player.invulnerable=0.f;
    auto& enemy=game.enemies.emplace_back();
    enemy.kind=mid?EnemyKind::Midboss:EnemyKind::Boss;
    enemy.radius=mid?28.f:41.f;
    enemy.pos=enemy.origin={FieldWidth*.5f,98.f};
    enemy.maxHp=(mid?midbossFor(sector):bossFor(sector)).phaseHp(bar);
    enemy.hp=enemy.maxHp/2;
    enemy.volley=volley;
    enemy.techniqueActive=true;
    enemy.shotTimer=1.4f;
    return game;
}

// Same encounter and seed for both pilots. One moves to its first shelter
// and parks; the other flies the advertised transfers through one whole cast.
// Primary bullets, hulls, hitboxes and valve timing are all live.
inline void checkFlights() {
    constexpr float dt=1.f/60.f;
    for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true}) {
        const auto& boss=mid ? midbossFor(sector) : bossFor(sector);
        for(int bar=1;bar<=boss.phases;++bar) for(int volley=0;volley<=1;++volley) for(bool move:{false,true}) {
            Game game=startHalfBar(sector,mid,bar,volley,{FieldWidth*.5f,545.f});
            const auto& e=game.enemies.front();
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
                    if(event.kind==EventKind::EnemyShot && event.signature!=BossSignature::None) {
                        const auto& release=game.bossDischarge;
                        const auto bank=release.attack.signature.fieldCurtain(sector,release.beat);
                        if(release.attack.curtain!=bank)
                            throw std::runtime_error("An outer flight lost its mounted launch positions at release");
                    }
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
// These legal cruise inputs formerly cleared a cast without following it.
// The observatory's two-star case first flies the real marked transfers for
// three seconds, then tries to abandon its working area on a straight diagonal.
inline void checkPerimeterEscape() {
    struct Trial { int sector,bar,volley; bool mid; Vec2 start; int guidedFrames; };
    constexpr Trial cases[]{
        {1,1,0,false,{240,545},0}, {2,2,0,true,{240,545},0},
        {3,2,1,false,{240,545},0}, {4,3,0,true,{240,545},0},
        {5,1,0,false,{240,545},0}, {6,3,0,false,{136,396},0},
        {6,2,0,false,{240,545},180}
    };
    constexpr std::array<Vec2,4> corners{{{15,181},{465,181},{465,614},{15,614}}};
    constexpr float dt=1.f/60.f;
    for(const auto& run:cases) {
        Game game=startHalfBar(run.sector,run.mid,run.bar,run.volley,run.start);
        const auto& enemy=game.enemies.front();
        int warning=-1,corner=2,dx=1,dy=-1;
        Vec2 target=run.start;
        bool blindFlight=false,hit=false;
        for(int frame=0;frame<900 && !hit;++frame) {
            Input in;
            const auto pos=game.player.pos;
            if(warning>=0) {
                const int age=frame-warning;
                if(age<run.guidedFrames) {
                    target=followWarnings(game,enemy,target);
                    in.focus=true;
                    if(age>=15) {
                        in.moveX=(target.x-pos.x)/(PlayerFocusSpeed*dt);
                        in.moveY=(target.y-pos.y)/(PlayerFocusSpeed*dt);
                    }
                } else if(run.guidedFrames) {
                    blindFlight=true;
                    if(pos.x<=16.f) dx=1;
                    if(pos.x>=464.f) dx=-1;
                    if(pos.y<=187.f) dy=1;
                    if(pos.y>=608.f) dy=-1;
                    in.moveX=.84f*dx; in.moveY=.5426f*dy;
                } else {
                    blindFlight=true;
                    if(std::hypot(pos.x-corners[corner].x,pos.y-corners[corner].y)<.01f)
                        corner=(corner+1)%4;
                    in.moveX=(corners[corner].x-pos.x)/(PlayerCruiseSpeed*dt);
                    in.moveY=(corners[corner].y-pos.y)/(PlayerCruiseSpeed*dt);
                }
            }
            game.update(dt,in);
            for(const auto& ev:game.events) {
                if(ev.kind==EventKind::CriticalContact || ev.kind==EventKind::PlayerHit) hit=true;
                if(ev.kind==EventKind::SignatureWarning) {
                    if(warning>=0) throw std::runtime_error("Perimeter flight cleared a whole technique in district "+
                        std::to_string(run.sector)+" bar "+std::to_string(run.bar));
                    warning=frame;
                }
            }
        }
        if(!blindFlight || !hit) throw std::runtime_error("Escape regression missed the challenged movement");
    }
}
inline void check() {checkGeometry(); checkSignatureFronts(); checkStreamFlight(); checkFlights(); checkPerimeterEscape();}
}
