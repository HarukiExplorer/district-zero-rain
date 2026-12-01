#pragma once

#include "Game.hpp"
#include "DistrictBosses.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace neon::late_barrage_tests {

inline constexpr std::array lateTechniques{
    BossSignature::Interference,BossSignature::Backscatter,BossSignature::Spillway,
    BossSignature::Maelstrom,BossSignature::RoseWindow,BossSignature::Palimpsest,
    BossSignature::Doppler,BossSignature::PhaseKey,BossSignature::Siphon,BossSignature::Breakwater,
    BossSignature::Quire,BossSignature::Pendulum,BossSignature::Oculus,BossSignature::Rubric,BossSignature::Coda,
    BossSignature::ScissorDive,BossSignature::ValveWake,BossSignature::GateLatch,BossSignature::RouteSwitch,
    BossSignature::RavenSlip,BossSignature::TicketPunch,BossSignature::Perforation,BossSignature::FareFold,
    BossSignature::Tightrope,BossSignature::Slackline,BossSignature::Counterweight,BossSignature::ForkProngs,
    BossSignature::BeatNote,BossSignature::Overtone,BossSignature::Bobline,BossSignature::Sounding,
    BossSignature::Mooring,BossSignature::WaxDrip,BossSignature::Signet,BossSignature::WickFlame
};

inline void require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

inline float distance(Vec2 a,Vec2 b) { return std::hypot(a.x-b.x,a.y-b.y); }

inline void checkCrossfireRoutes() {
    for(float width:{240.f,480.f,1680.f}) for(int side:{-1,1}) {
        SignaturePlan s;
        s.phase=3; s.difficulty=Difficulty::Ultimate; s.width=width; s.height=640.f; s.side=side;
        s.focus={side>0 ? width-12.f : width*.5f,side>0 ? 570.f : 320.f};
        for(auto kind:{BossSignature::Crossing,BossSignature::RelayEcho,BossSignature::Counterflow,BossSignature::Coda}) {
            s.kind=kind; s.beats=s.authoredBeats();
            for(int beat=0;beat<s.beats;++beat) {
                const auto pair=signatureCrossfire(s,signatureEntries[static_cast<unsigned>(kind)].sector,beat);
                require(pair.count()>=20 && pair.count()<=36,"Crossfire pair absent or over budget");
                if(kind==BossSignature::Crossing) for(int i=0;i<s.beats;++i)
                    require(std::abs(pair.gap.x-s.anchor(i).x)>s.trainHalfWidth()+7.f,"Crossfire marked an occupied track");
                for(int ray=0;ray<pair.count();++ray) {
                    const auto path=pair.path(ray);
                    for(int tick=0;tick<160;++tick) {
                        const auto bullet=path.pointAt(tick/32.f);
                        // Later banks are already in flight while the pilot walks to the next notch.
                        for(int i=1;i<pair.markCount;++i) {
                            const Vec2 a=pair.marks[i-1],b=pair.marks[i];
                            const float dx=b.x-a.x,dy=b.y-a.y;
                            const float along=std::clamp(((bullet.x-a.x)*dx+(bullet.y-a.y)*dy)/std::max(.001f,dx*dx+dy*dy),0.f,1.f);
                            require(distance(bullet,{a.x+along*dx,a.y+along*dy})>7.7f,"Crossfire clipped the walk between two announced marks");
                        }
                    }
                }
            }
        }
    }
    for(int sector:{2,3}) {
        SignaturePlan s;
        s.kind=sector==2 ? BossSignature::WingDive : BossSignature::RelayEcho;
        s.phase=1; s.difficulty=Difficulty::Ultimate; s.focus={11,619}; s.width=480; s.height=640; s.beats=s.authoredBeats();
        auto p=signatureCrossfire(s,sector,0);
        const auto needle=p.path(p.guideRay(1));
        require(distance(needle.pointAt(.58f),s.focus)<.1f && distance(p.gap,s.focus)>20.f,
                "The opening wing or carrier allowed a stationary pilot to ignore the lock");
        s.crossfireEnabled=false;
        require(s.echoTarget(0).x==s.focus.x && signatureCrossfire(s,sector,0).count()==0,
                "An old recording acquired the revised receiver or its pin");
    }
}

inline void checkMotion() {
    SignaturePlan plan{};
    plan.width=480.f; plan.height=FieldHeight; plan.focus={240.f,540.f};
    plan.phase=3; plan.difficulty=Difficulty::Hard;
    for (const auto technique : lateTechniques) {
        plan.kind=technique;
        plan.beats=plan.authoredBeats();
        for (int beat=0;beat<plan.beats;++beat) {
            const int count=plan.count(beat);
            require(count>8 && count<=115,"Late technique lost its shot budget");
            require(beat==0 ? plan.delay(beat)==0.f : plan.delay(beat)-plan.delay(beat-1)>.30f,
                    "Late technique released a beat before its warning could be read");
            for (int ray=0;ray<count;ray+=3) {
                const auto shot=plan.path(beat,ray);
                auto stepping=shot;
                constexpr float dt=1.f/60.f;
                for (int n=1;n<=162;++n) {
                    const auto end=stepping.pointAt(dt), velocity=stepping.velocityAt(dt);
                    const float released=std::max(0.f,dt-stepping.hold);
                    stepping.hold=std::max(0.f,stepping.hold-dt);
                    stepping.curveTime=std::max(0.f,stepping.curveTime-released);
                    stepping.origin=end; stepping.velocity=velocity;
                    require(distance(end,shot.pointAt(n*dt))<.024f,
                            "Live late technique diverged from its continuous warning");
                }
            }
        }
    }
    plan.kind=BossSignature::Maelstrom;
    const auto whirl=plan.path(0,4);
    auto wide=whirl;
    wide.origin.x*=2.8f; wide.velocity.x*=2.8f; wide.turnAspect*=2.8f;
    const auto hub=plan.anchor(0);
    const float radius=distance(whirl.origin,hub);
    for (float t : {.05f,.31f,.72f}) {
        const auto p=whirl.pointAt(t),w=wide.pointAt(t);
        require(std::abs(distance(p,hub)-radius)<.012f && distance(w,{p.x*2.8f,p.y})<.015f,
                "A resized whirlpool lost its orbit or the announced exit tangent");
    }
    plan.kind=BossSignature::Backscatter;
    const auto echo=plan.path(0,0);
    const auto returning=echo.velocityAt(echo.curveTime);
    require(returning.x*echo.velocity.x+returning.y*echo.velocity.y<0.f && echo.curveTime>0.f,
            "The returning echo never reversed towards its receiver");
    plan.kind=BossSignature::Palimpsest;
    const auto glyph=plan.path(2,0);
    require(glyph.hold>=.45f && distance(glyph.origin,glyph.pointAt(glyph.hold))==0.f &&
            distance(glyph.origin,glyph.pointAt(glyph.hold+.10f))>18.f && glyph.velocity.x==0.f,
            "The final vertical stroke moved before its ink dried");
    for (auto kind : {BossSignature::Seal,BossSignature::RelayEcho,BossSignature::Backscatter,
                      BossSignature::RoseWindow,BossSignature::Palimpsest}) {
        plan.kind=kind;
        plan.phase=3;
        auto reprise=plan;
        reprise.phase=8;
        require(plan.authoredBeats()==reprise.authoredBeats(),"A later reprise grew extra beats");
        for (int beat=0;beat<plan.authoredBeats();++beat) {
            require(plan.count(beat)==reprise.count(beat) && plan.delay(beat)==reprise.delay(beat),
                    "A later reprise lost its authored tempo or shot budget");
            for (int ray=0;ray<plan.count(beat);++ray)
                require(distance(plan.path(beat,ray).pointAt(.83f),reprise.path(beat,ray).pointAt(.83f))<.01f,
                        "A later reprise changed its announced geometry");
        }
    }
}

struct Emission {
    BarragePath path;
    float release;
};

// Wait a quarter second after the lamp, then use real focused movement to
// reach the advertised opening. Test closest approach between ticks as well.
inline void fly(const SignaturePlan& plan) {
    constexpr float dt=1.f/30.f;
    const float warning=.92f;
    std::vector<Emission> pattern;
    const int sector=signatureEntries[static_cast<unsigned>(plan.kind)].sector;
    for (int beat=0;beat<plan.beats;++beat) {
        for (int ray=0;ray<plan.count(beat);++ray) pattern.push_back({plan.path(beat,ray),warning+plan.delay(beat)});
        // Columns move monotonically to their exit X and then fall straight.
        // Checking both endpoints proves that every point of the focused
        // approach and the subsequent moves between refuges stay open.
        const auto field=plan.fieldCurtain(sector,beat);
        if(!field.count()) continue;
        for(int i=0;i<plan.beats;++i) {
            const float mark=plan.refugePoint(i).x;
            require(mark>=field.safeLeft && mark<=field.safeRight &&
                    plan.focus.x>=field.safeLeft && plan.focus.x<=field.safeRight,
                    "The column warning excluded a step of the route to the refuge");
        }
        for(int ray=0;ray<field.count();++ray) {
            const auto path=field.path(ray);
            const float a=path.origin.x,b=path.pointAt(4.f).x;
            require((std::min(a,b)>field.safeRight || std::max(a,b)<field.safeLeft) &&
                    std::abs(path.velocityAt(4.f).x)<.001f,
                    "A curling field column entered the advertised route");
        }
    }
    Vec2 pilot=plan.focus;
    int visibleBeat=0;
    Vec2 goal=plan.refugePoint(visibleBeat);
    for (int frame=0;frame<219;++frame) {
        const float time=frame*dt;
        if (visibleBeat+1<plan.beats && time>=warning+plan.delay(visibleBeat))
            goal=plan.refugePoint(++visibleBeat);
        const Vec2 previous=pilot;
        const float left=distance(goal,pilot);
        if (time>=.25f && left>0.f) {
            const float step=std::min(1.f,PlayerFocusSpeed*dt/left);
            pilot.x+=(goal.x-pilot.x)*step; pilot.y+=(goal.y-pilot.y)*step;
        }
        for (const auto& emission : pattern) {
            const auto& p=emission.path;
            const float age=time-emission.release;
            if (age+dt<=p.hold) continue;
            const float start=std::max(age,p.hold);
            const auto first=p.pointAt(start),last=p.pointAt(age+dt);
            const float active=std::min(1.f,(age+dt-start)/dt);
            const Vec2 a{first.x-pilot.x+active*(pilot.x-previous.x),first.y-pilot.y+active*(pilot.y-previous.y)};
            const Vec2 b{last.x-pilot.x,last.y-pilot.y};
            const float dx=b.x-a.x,dy=b.y-a.y,sq=dx*dx+dy*dy;
            const float along=sq>0.f ? std::clamp(-(a.x*dx+a.y*dy)/sq,0.f,1.f) : 0.f;
            const float hit=PlayerHitRadius+(p.kind==BulletKind::Orb ? 4.2f : 3.5f);
            if (std::hypot(a.x+along*dx,a.y+along*dy)<hit+.5f) {
                throw std::runtime_error("Late barrage sealed its announced route: pattern="+std::to_string(int(plan.kind))+
                    " phase="+std::to_string(plan.phase)+" width="+std::to_string(plan.width)+
                    " rank="+std::to_string(int(plan.difficulty))+" side="+std::to_string(plan.side)+
                    " x="+std::to_string(plan.focus.x)+" y="+std::to_string(plan.focus.y));
            }
        }
    }
    require(distance(goal,pilot)<.01f,"Advertised quiet point is outside the pilot's reachable area");
}

inline bool threatensLock(const SignaturePlan& plan) {
    for (int beat=0;beat<plan.beats;++beat) for (int ray=0;ray<plan.count(beat);++ray) {
        const auto shot=plan.path(beat,ray);
        const float hit=PlayerHitRadius+(shot.kind==BulletKind::Orb ? 4.2f : 3.5f);
        for (int tick=0;tick<600;++tick)
            if (distance(shot.pointAt(tick/120.f),plan.focus)<hit) return true;
    }
    return false;
}

// Follow the marks actually visible in a live encounter. A new warning can
// turn the pilot back towards the last volley even if both scores pass in
// isolation. Use real focus input, collision, boss timing and projectile culling.
inline void checkRepeatedWarnings() {
    constexpr std::array encounters{std::pair{1,2},std::pair{1,3},std::pair{2,2},std::pair{2,3},
        std::pair{3,2},std::pair{3,3},std::pair{3,4},
        std::pair{4,2},std::pair{4,3},std::pair{4,4},std::pair{4,5},std::pair{5,2},std::pair{5,3},
        std::pair{5,4},std::pair{5,5},std::pair{5,6},std::pair{5,7},std::pair{5,8}};
    constexpr float dt=1.f/60.f;
    for(auto [sector,phase]:encounters) for(float width:{320.f,795.f}) for(auto rank:{Difficulty::Easy,Difficulty::Ultimate}) {
        Game game;
        game.difficulty=rank;
        game.startPractice(sector);
        game.setFieldWidth(width);
        game.bossPhase=phase;
        game.player.pos={width*.32f,540.f};
        game.player.invulnerable=0.f;
        Enemy boss;
        boss.kind=EnemyKind::Boss;
        boss.pos={width*.5f,98.f};
        boss.radius=41.f;
        boss.maxHp=bossFor(sector).phaseHp(phase);
        boss.hp=boss.maxHp/2;
        boss.techniqueActive=true;
        boss.shotTimer=1.7f;
        game.enemies.push_back(boss);
        Vec2 goal=game.player.pos;
        int warnings=0, warnedAt=0;
        for(int frame=0;frame<5100 && warnings<5;++frame) {
            const auto& enemy=game.enemies.front();
            if(enemy.tell.pattern==AttackPattern::Signature && frame-warnedAt>=15)
                goal=enemy.tell.signature.refugePoint(0);
            if(enemy.sequence.kind!=BossSignature::None) goal=enemy.sequence.refugePoint(enemy.nextBeat);
            Input input;
            input.focus=true;
            input.moveX=(goal.x-game.player.pos.x)/(dt*PlayerFocusSpeed);
            input.moveY=(goal.y-game.player.pos.y)/(dt*PlayerFocusSpeed);
            game.update(dt,input);
            for(const auto& event:game.events) {
                if(event.kind==EventKind::SignatureWarning) {warnedAt=frame; ++warnings;}
                if(event.kind==EventKind::CriticalContact || event.kind==EventKind::PlayerHit)
                    throw std::runtime_error("Previous barrage obstructed next mark in district "+std::to_string(sector)+
                                             " bar "+std::to_string(phase)+" warning "+std::to_string(warnings));
            }
        }
        require(warnings==5,"Late guardian stopped issuing moves between the marked steps");
    }
}

inline void check() {
    checkCrossfireRoutes();
    checkMotion();
    for (float width : {360.f,795.f,1680.f}) for (auto rank : allDifficulties) {
        for (Vec2 start : {Vec2{11.f,619.f},Vec2{width*.5f,FieldHeight*.5f},Vec2{width-11.f,19.f}}) {
            for (auto kind : lateTechniques) {
                SignaturePlan plan{};
                plan.kind=kind; plan.phase=kind>=BossSignature::Doppler ? 8 : kind>=BossSignature::RoseWindow ? 3 : 2;
                plan.width=width; plan.height=FieldHeight; plan.focus=start;
                plan.difficulty=rank; plan.side=start.x<width*.5f ? -1 : 1;
                plan.beats=plan.authoredBeats();
                fly(plan);
                if (kind>=BossSignature::Doppler)
                    require(threatensLock(plan),"A late guardian allowed the pilot to ignore its warning");
            }
        }
    }
}
} // namespace neon::late_barrage_tests
