#pragma once
#include "Game.hpp"
#include <stdexcept>

namespace neon::cathedralPressTests {
inline void check() {
    const auto require=[](bool ok,const char* error){ if(!ok) throw std::runtime_error(error); };
    const auto distance=[](Vec2 a,Vec2 b){ return std::hypot(a.x-b.x,a.y-b.y); };
    for(auto rank:allDifficulties) for(int bar:{3,5,7}) for(int volley:{0,1}) {
        CathedralPress p{bar,volley,int(rank),1.f,{240.f,485.f}};
        const auto gap=p.margin();
        for(bool second:{false,true}) for(int i=0;i<p.count(second);++i) {
            const auto ray=p.path(second,i);
            require(p.sourceDuration()>=ray.hold+CathedralPress::SourceAfterglow-.0001f,
                    "The press disappeared before its last outlet finished firing");
            if(bar==3) {
                const float setback=(p.typeHead()-ray.origin.x)*p.hand();
                require(setback>=0.f && setback<=24.f && (ray.origin.y==p.lock.y || std::abs(gap.y-ray.origin.y)<=55.f),
                        "A type slug appeared outside the carriage teeth");
            }
            if(bar==7 && second) {
                const float depth=(p.lock.y-ray.origin.y)*p.vertical();
                require(ray.origin.x==p.penColumn(i%26) && depth>=92.f && depth<=104.f,
                        "A delayed ink stroke missed its feeder nozzle");
            }
        }
        for(int i=0;i<p.count(false);++i) {
            const auto shot=p.path(false,i);
            if(bar==3) require(std::abs(shot.origin.y-gap.y)>=16.f && shot.velocity.y==0.f,
                               "A letter entered the blank printing row");
            if(bar==5) {
                const auto back=p.path(true,i);
                require(shot.extinguishAtBend && back.extinguishAtBend &&
                        distance(shot.pointAt(shot.hold+p.swingTime()),back.origin)<.01f &&
                        distance(back.pointAt(back.hold+back.curveTime),shot.origin)<.01f &&
                        back.hold>=shot.curveTime+.18f,"Censer did not turn on the advertised chain");
            }
        }
        if(bar==7) for(int i=0;i<p.count(true);++i) {
            const auto second=p.path(true,i);
            require(second.hold>=.5f && std::abs(second.origin.x-gap.x)>=18.f,
                    "The wet diagonal and second pen stroke lost their dry margin");
        }
        if(bar==7) {
            // P7, 61% through the warning: the pilot can cross the entire gold
            // rack before release at cruise speed. Its back bores must still
            // reach that escape while the focus-speed diagonal remains open.
            for(float flank:{182.146f,297.854f}) for(float height:{233.424f,406.576f}) {
                auto pen=p;pen.lock={flank,height};
                const auto gap=pen.margin();
                const float direction=pen.vertical();
                const Vec2 start{flank+(flank<240.f ? 4.729f : -4.729f),height+direction*15.687f};
                const float gapLength=distance(start,gap);
                const int firstBack=pen.count(false)-pen.penReturnCount();
                float oldShortcut=999.f,shortcut=999.f,oldBehind=999.f,behind=999.f,dry=999.f;
                for(bool echo:{false,true}) for(int i=0;i<pen.count(echo);++i) {
                    const auto shot=pen.path(echo,i);
                    const bool back=!echo && i>=firstBack;
                    if(back) {
                        const auto tooth=pen.penReturnMuzzle(i-firstBack);
                        require(tooth.x>=4.f && tooth.x<=476.f && shot.origin==pen.paper(tooth) &&
                                shot.velocity.y*direction<0.f && shot.hold>=pen.penReturnLead(),
                                "A counterstroke missed the announced back face of the nib");
                    }
                    for(int frame=0;frame<=145;++frame) {
                        const float t=frame/120.f;
                        if(t<shot.hold) continue;
                        const auto ink=shot.pointAt(t);
                        const float travel=.533f+t;
                        const Vec2 blind{start.x,std::clamp(start.y-direction*PlayerCruiseSpeed*travel,14.f,625.f)};
                        const Vec2 parked{start.x,start.y-direction*std::min(PlayerCruiseSpeed*travel,147.687f)};
                        const float progress=std::min(1.f,travel*PlayerFocusSpeed/gapLength);
                        const Vec2 aimed{std::lerp(start.x,gap.x,progress),std::lerp(start.y,gap.y,progress)};
                        const float d=distance(ink,blind);
                        const float parkedDistance=distance(ink,parked);
                        if(!back) {
                            oldShortcut=std::min(oldShortcut,d);
                            oldBehind=std::min(oldBehind,parkedDistance);
                        }
                        shortcut=std::min(shortcut,d);
                        behind=std::min(behind,parkedDistance);
                        dry=std::min(dry,distance(ink,aimed));
                    }
                }
                require(oldShortcut>10.f && shortcut<6.5f && oldBehind>10.f && behind<6.5f && dry>8.5f,
                        "Blind reverse escape or marked precision exit disagreed with the Cathedral pen");
            }
        }
        if(bar==5) {
            // The end of the chain sweeps the same patch of floor twice.
            // A pilot can cross its footprint between those passes.
            const auto footprint=p.path(false,14).origin;
            const auto clearance=[&](float time) {
                float nearest=999.f;
                for(bool returning:{false,true}) for(int i=0;i<p.count(returning);++i) {
                    const auto ray=p.path(returning,i);
                    if(time>=ray.hold && time<=ray.hold+ray.curveTime)
                        nearest=std::min(nearest,distance(footprint,ray.pointAt(time)));
                }
                return nearest;
            };
            require(clearance(.01f)<6.f && clearance(p.swingTime()*.72f)>18.f &&
                    clearance(2*p.swingTime()+CathedralPress::Rest-.01f)<6.f,
                    "The chain's first footprint did not open and close on the return swing");
        } else {
            for(Vec2 start:{Vec2{12,16},Vec2{468,41},Vec2{240,86},Vec2{18,146},Vec2{468,627}}) {
                auto edge=p; edge.lock=start;
                const auto clear=edge.margin();
                require(distance(clear,start)<PlayerFocusSpeed*.58f,"The edge pushed the dry margin out of reach");
                for(bool echo:{false,true}) for(int i=0;i<edge.count(echo);++i) {
                    const auto ray=edge.path(echo,i);
                    const Vec2 delta{clear.x-ray.origin.x,clear.y-ray.origin.y};
                    const auto speed=std::hypot(ray.velocity.x,ray.velocity.y);
                    const float along=std::max(0.f,(delta.x*ray.velocity.x+delta.y*ray.velocity.y)/(speed*speed));
                    require(distance(clear,ray.pointAt(ray.hold+along))>8.f,
                            "A live nib passed through the marked dry margin at the edge");
                }
            }
        }
        auto wide=p; wide.aspect=1.65f;
        const auto shot=p.path(false,5), resized=wide.path(false,5);
        for(float t:{.15f,.45f,.9f}) {
            const auto a=shot.pointAt(t),b=resized.pointAt(t);
            require(distance({a.x*wide.aspect,a.y},b)<.02f,"Resizing moved the engraving away from the live shot");
        }
    }
    constexpr float dt=1.f/60.f;
    for(int bar:{3,5,7}) {
        Game game;
        game.startPractice(5);
        game.bossPhase=bar; game.player.pos={240.f,478.f}; game.player.invulnerable=15.f;
        auto& boss=game.enemies.emplace_back();
        boss.kind=EnemyKind::Boss; boss.pos=boss.origin={240.f,98.f};
        boss.radius=41.f; boss.hp=boss.maxHp=bossFor(5).phaseHp(bar); boss.shotTimer=.24f;
        Vec2 first{},locked{};
        bool warned=false,sawLock=false;
        for(int frame=0;frame<200 && !game.bossDischarge.attack.press.bar;++frame) {
            Input in; in.moveX=frame<47 ? .65f : -.72f; game.update(dt,in);
            const auto& tell=game.enemies.front().tell;
            if(!tell.press.bar) continue;
            if(!warned) { first=tell.press.lock; warned=true; }
            if(tell.progress>=CathedralPress::PenLock) {
                if(!sawLock) { locked=tell.press.lock; sawLock=true; }
                require(distance(tell.press.lock,locked)<.01f,"The ink followed the pilot after the nib touched paper");
            }
        }
        const auto& shot=game.bossDischarge.attack;
        require(warned && sawLock && shot.press.bar==bar && shot.curtain.count()==0 && shot.crossfire.count()==0,
                "A cathedral bar did not run its own announced volley in a live encounter");
        require(bar==7 ? distance(first,locked)>12.f : distance(first,locked)<.01f,
                "A press preview used the wrong tracking interval");
        require(!game.bullets.empty() && distance(game.bullets.front().pos,shot.rayPath({},false,0).pointAt(dt))<.02f,
                "Released ink missed the position engraved by the warning");
    }
    for(auto kind:{BossSignature::WaxDrip,BossSignature::WickFlame}) {
        SignaturePlan p;
        p.kind=kind;p.width=480.f;p.height=640.f;p.focus={240.f,534.f};
        for(int beat=0;beat<2;++beat) {
            const auto head=p.path(beat,0);
            const int index=kind==BossSignature::WaxDrip ? 6 : 3;
            const auto burst=p.path(beat,index);
            require(head.extinguishAtBend && burst.hold>=head.curveTime &&
                    distance(p.refugePoint(0),p.refugePoint(1))>=40.f,
                    "Seal release no longer follows the movement of its wax or flame");
            if(kind==BossSignature::WickFlame)
                require(distance(head.pointAt(head.curveTime),burst.origin)<.02f,
                        "The firework opened on the unlit fuse");
        }
    }
}
} // namespace neon::cathedralPressTests
