#pragma once
#include "Game.hpp"
#include "CathedralOverprintChecks.hpp"
#include <stdexcept>

namespace neon::cathedralPressTests {
inline void check() {
    checkOverprint();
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
                require(ray.origin==p.typeMuzzle(p.typePort(second,i)) && ray.hold==p.typeRelease(second,i),
                        "A type slug left a different tooth or beat than the muzzle flash");
            }
            if(bar==7) {
                const int tooth=i%p.penTeeth();
                const auto muzzle=p.penMuzzle(tooth),mark=p.penLanding(tooth,second);
                const float crossing=(mark.y-muzzle.y)/ray.velocity.y;
                require(ray.origin==p.paper(muzzle) && ray.velocity.y>0.f &&
                        distance(ray.pointAt(ray.hold+crossing),mark)<.01f &&
                        ray.hold>=p.penWaveLead(second),"A nib fired outside its visible bore or crossing");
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
        if(bar==7) {
            for(float flank:{14.f,182.146f,297.854f,466.f}) for(float height:{14.f,233.424f,406.576f,625.f}) {
                auto pen=p;
                pen.lock={flank,height};
                const bool wall=height<300.f;
                const auto gap=pen.margin();
                require(pen.penWall()==wall && pen.penLanding(0)==pen.lock &&
                        distance(pen.lock,gap)<PlayerFocusSpeed*.5f,
                        "A locked pilot has no reachable dry seam or visible leading cartridge");
                float closestCharger=999.f,closestGap=999.f;
                for(bool echo:{false,true}) for(int i=0;i<pen.count(echo);++i) {
                    const auto shot=pen.path(echo,i);
                    const int tooth=i%pen.penTeeth();
                    const auto socket=pen.penMuzzle(tooth),crossing=pen.penLanding(tooth,echo);
                    const float approach=wall ? shot.velocity.x : shot.velocity.y;
                    const float dx=pen.lock.x-socket.x,dy=pen.lock.y-socket.y;
                    const float flight=(wall ? dx : dy)/approach;
                    require(socket.y>=CathedralPress::RoofLip && socket.y<=636.f &&
                            socket.x>=4.f && socket.x<=476.f && shot.origin==socket &&
                            flight>.2f && ((echo && pen.penOverprint()) || shot.velocity.x*dx+shot.velocity.y*dy>0.f) &&
                            distance(shot.pointAt(shot.hold+flight),crossing)<.01f,
                            "A stroke was aimed behind the ship or was hidden by the top HUD");
                    if(wall) require((socket.x<240.f)==(pen.lock.x>=240.f) && shot.velocity.x*dx>0.f &&
                                     ((echo && pen.penOverprint()) || std::abs(shot.velocity.x)>std::abs(shot.velocity.y)),
                                     "The upper pilot was not covered from the far wall");
                    else require(socket.y==CathedralPress::RoofLip && shot.velocity.y>0.f,
                                 "The upper rail sent a cartridge into the empty roof");
                    const auto opening=pen.penGate(1.f,echo);
                    const auto dd=Vec2{opening.x-socket.x,opening.y-socket.y};
                    const float speed2=shot.velocity.x*shot.velocity.x+shot.velocity.y*shot.velocity.y;
                    const float closest=std::max(0.f,(dd.x*shot.velocity.x+dd.y*shot.velocity.y)/speed2);
                    closestGap=std::min(closestGap,distance(opening,shot.pointAt(shot.hold+closest)));
                    if(!wall && tooth==0) {
                        // Charge directly toward the upper rail from the lock at cruise speed.
                        const float lead=pen.cruiseReach/PlayerCruiseSpeed;
                        for(int tick=0;tick<=210;++tick) {
                            const float t=tick/120.f;
                            if(t<shot.hold) continue;
                            const Vec2 charger{flank,std::max(14.f,height-PlayerCruiseSpeed*(lead+t))};
                            closestCharger=std::min(closestCharger,distance(charger,shot.pointAt(t)));
                        }
                    }
                }
                require(closestGap>8.5f && (wall || closestCharger<6.5f),
                        "The aimed press missed a blind charge or closed the marked opening");
            }
        }
        if(bar==3) {
            for(Vec2 start:{Vec2{11,14},Vec2{469,119},Vec2{11,120},Vec2{469,414},
                            Vec2{224,315},Vec2{256,320},Vec2{240,625}}) {
                auto type=p; type.lock=start;
                const float windup=1.18f*difficultyTuning(rank).warningTime*(rank==Difficulty::Easy ? 1.12f : 1.f);
                const float lead=(1.f-type.aimLock())*windup;
                const float direction=type.typeDirection(),depth=type.typeDepth(),across=type.typeAcross();
                const auto registration=type.path(false,0);
                const float crossing=CathedralPress::TypeRun/272.f;
                require(distance(registration.pointAt(crossing),start)<.02f &&
                        type.typeVertical()==(start.y<120.f),"The first type slug missed the captured pilot");
                float rushDistance=999.f;
                for(int frame=0;frame<=120;++frame) {
                    const float t=frame/120.f;
                    const auto rush=type.typePoint(across,depth-direction*PlayerCruiseSpeed*(lead+t));
                    rushDistance=std::min(rushDistance,distance(rush,registration.pointAt(t)));
                }
                require(rushDistance<6.f,"A full-speed rush crossed the type block before its first slug");
                for(bool second:{false,true}) for(int i=0;i<type.count(second);++i) {
                    const auto ray=type.path(second,i);
                    const auto target=type.margin();
                    require(ray.origin==type.typeMuzzle(type.typePort(second,i)) &&
                            ray.origin.x>=6.f && ray.origin.x<=474.f && ray.origin.y>=62.f && ray.origin.y<=635.f,
                            "A type cartridge left the field or fired underneath the status bar");
                    const float time=ray.hold+CathedralPress::TypeRun/(second ? 213.f : 272.f);
                    require(type.sourceDuration()>=time && distance(start,target)<PlayerFocusSpeed*(lead+time-.08f) &&
                            distance(ray.pointAt(time),target)>=16.9f,
                            "The focused crossing did not clear both type banks in time");
                }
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
                    const auto opening=bar==7 ? edge.penGate(1.f,echo) : clear;
                    const Vec2 delta{opening.x-ray.origin.x,opening.y-ray.origin.y};
                    const auto speed=std::hypot(ray.velocity.x,ray.velocity.y);
                    const float along=std::max(0.f,(delta.x*ray.velocity.x+delta.y*ray.velocity.y)/(speed*speed));
                    require(distance(opening,ray.pointAt(ray.hold+along))>8.f,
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
            if(tell.progress>=tell.press.aimLock()) {
                if(!sawLock) { locked=tell.press.lock; sawLock=true; }
                require(distance(tell.press.lock,locked)<.01f,"The ink followed the pilot after the nib touched paper");
            }
        }
        const auto& shot=game.bossDischarge.attack;
        require(warned && sawLock && shot.press.bar==bar && shot.curtain.count()==0 && shot.crossfire.count()==0,
                "A cathedral bar did not run its own announced volley in a live encounter");
        require(bar==5 ? distance(first,locked)<.01f : distance(first,locked)>12.f,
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
