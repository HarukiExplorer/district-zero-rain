#pragma once

#include "Game.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace neon::late_barrage_tests {

inline constexpr std::array lateTechniques{
    BossSignature::Interference,BossSignature::Backscatter,BossSignature::Spillway,
    BossSignature::Maelstrom,BossSignature::RoseWindow,BossSignature::Palimpsest
};

inline void require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

inline float distance(Vec2 a,Vec2 b) { return std::hypot(a.x-b.x,a.y-b.y); }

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
    for (int beat=0;beat<plan.beats;++beat)
        for (int ray=0;ray<plan.count(beat);++ray) pattern.push_back({plan.path(beat,ray),warning+plan.delay(beat)});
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

inline void check() {
    checkMotion();
    for (float width : {360.f,795.f,1680.f}) for (auto rank : allDifficulties) {
        for (Vec2 start : {Vec2{11.f,619.f},Vec2{width*.5f,327.f},Vec2{width-11.f,19.f}}) {
            for (auto kind : lateTechniques) {
                SignaturePlan plan{};
                plan.kind=kind; plan.phase=kind>=BossSignature::RoseWindow ? 3 : 2;
                plan.width=width; plan.height=FieldHeight; plan.focus=start;
                plan.difficulty=rank; plan.side=start.x<width*.5f ? -1 : 1;
                plan.beats=plan.authoredBeats();
                fly(plan);
            }
        }
    }
}
} // namespace neon::late_barrage_tests
