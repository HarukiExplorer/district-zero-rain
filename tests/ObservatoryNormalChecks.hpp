#pragma once

#include "Game.hpp"
#include "DistrictMidbosses.hpp"
#include <stdexcept>
#include <string>

namespace neon::observatoryNormalTests {

inline void require(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
inline float range(Vec2 a,Vec2 b) { return std::hypot(a.x-b.x,a.y-b.y); }
inline float missDistance(const BarragePath& shot,Vec2 target) {
    if(shot.curveTime>0.f) {
        float nearest=10000.f;
        Vec2 a=shot.origin;
        // Subdivide the quadratic, then test the entire exit ray.
        for(int i=1;i<=64;++i) {
            const auto b=shot.pointAt(shot.hold+shot.curveTime*i/64.f);
            const float dx=b.x-a.x,dy=b.y-a.y;
            const float u=std::clamp(((target.x-a.x)*dx+(target.y-a.y)*dy)/std::max(.0001f,dx*dx+dy*dy),0.f,1.f);
            nearest=std::min(nearest,range(target,{a.x+u*dx,a.y+u*dy}));
            a=b;
        }
        return std::min(nearest,missDistance({a,shot.velocityAt(shot.hold+shot.curveTime)},target));
    }
    const float x=target.x-shot.origin.x,y=target.y-shot.origin.y;
    const auto v=shot.velocity;
    const float time=std::max(0.f,(x*v.x+y*v.y)/(v.x*v.x+v.y*v.y));
    return std::hypot(x-time*v.x,y-time*v.y);
}

inline void checkWavefronts() {
    using enum OpticalNormal::Figure;
    for(const auto figure:{Wind,Balance,Rotor,Distance,Occulted,Horizon})
        for(int beat:{0,1}) {
            OpticalNormal opt{figure,beat,480.f,{208.f,540.f},{208.f,540.f}};
            for(int i=0;i<23;++i) {
                auto path=opt.ray(false,i,23,360.f,BulletKind::Diamond);
                const auto speed=range(path.velocity,{});
                require(speed>227.f && speed<505.f,"An optical wavefront folded back over its source");
                if(i==11) {
                    require(missDistance(path,opt.first)<.015f,"The central sight did not stay on the captured location");
                    continue;
                }
                if(figure==Rotor) {
                    const float turn=path.hold+path.curveTime;
                    const auto tangent=path.velocityAt(turn);
                    require(path.turnRate*opt.hand()>0.f && std::abs(range(tangent,{})-speed)<.002f &&
                            range(tangent,path.velocityAt(turn+.2f))<.002f,
                            "The rotor changed speed or kept steering beyond its arc");
                }
                if(figure==Wind || figure==Balance) {
                    const float t=path.curveTime;
                    const auto p=path.pointAt(t);
                    const auto v=path.velocityAt(t);
                    const Vec2 axis{(p.x-path.origin.x)/t,(p.y-path.origin.y)/t};
                    require(t>.5f && range(v,path.velocity)>1.f &&
                            range(axis,{(v.x+path.velocity.x)*.5f,(v.y+path.velocity.y)*.5f})<.003f,
                            "An optical cross-current lost its equal and opposite transverse speeds");
                }
            }
        }
}

// Compare every pair in the same pencil. A neighbour in the next
// graduation can be closer than the next entry in firing order. The
// hourglass primary intentionally converges at a single sight.
inline void checkOpticalSeparation() {
    for(bool mid:{false,true}) for(int bar=1;bar<=(mid?5:10);++bar) {
        const int count=2*(mid ? 6+bar : 8+bar)+1;
        const float speed=(mid ? 305.f : 331.f)+bar*5.f;
        for(int pass=0;pass<4;++pass) for(float x:{55.f,230.f,423.f}) for(float y:{120.f,358.f,530.f}) {
            const Vec2 sight{x,y};
            OpticalNormal opt{OpticalNormal::chart(mid,bar),pass,480.f,sight,sight};
            const auto resolve=[&](int n,float delay,const auto& ray) {
                for(float t:{.58f,.76f}) {
                    std::array<Vec2,48> samples{};
                    int size=0;
                    for(int i=0;i<n;++i) {
                        const auto p=ray(i).pointAt(delay+t);
                        if(p.x<5.f || p.x>475.f || p.y<5.f || p.y>635.f) continue;
                        for(int j=0;j<size;++j)
                            require(range(p,samples[j])>5.f,"Two optical rounds collapsed into a single point");
                        samples.at(size++)=p;
                    }
                }
            };
            if(opt.figure!=OpticalNormal::Figure::Hourglass)
                resolve(count,0.f,[&](int i) { return opt.ray(false,i,count,speed,BulletKind::Diamond); });
            if(opt.twoSources() || opt.figure==OpticalNormal::Figure::Prism)
                resolve(count-2,opt.echoDelay(),[&](int i) {
                    const float pace=opt.figure==OpticalNormal::Figure::Sextant ? speed : speed*.86f;
                    return opt.ray(true,i,count-2,pace,BulletKind::Orb);
                });
            for(int beat=0;beat<opt.relayBeats();++beat) for(int k=0;k<opt.relayPorts(beat);++k) {
                const int n=opt.raysPerPort(beat,count);
                resolve(n,opt.relayDelay(beat),[&](int i) { return opt.relayRay(beat,k,i,n,speed); });
            }
        }
    }
}

// Follow the real scale up from the bottom corner. When the next socket
// lights, a change of course at focus speed must clear the return train.
inline void checkScaleEscape() {
    constexpr float dt=1.f/60.f;
    for(int bar:{1,5}) for(int side:{-1,1}) {
        Game g(2100);
        g.screen=Screen::PilotSelect;
        g.practice=true;
        g.practiceSector=ExtraSector;
        g.difficulty=Difficulty::Ultimate;
        g.practicePlan={PracticeStart::Midboss,bar};
        g.update(dt,Input{.start=true});
        int step=0;
        for(;step<176 && (g.enemies.empty() || g.enemies.front().tell.progress<.73f);++step) {
            Input x{};
            if(g.screen==Screen::Playing && !g.bossIntro.active()) {
                x.moveX=float(side);
                if(std::abs(g.player.pos.x-240.f)>224.f && g.player.pos.y<625.f) x.moveY=1.f;
            }
            g.update(dt,x);
        }
        require(step<176 && g.enemies.front().tell.optics.rulers() && g.player.pos.y>=625.f &&
                std::abs(g.player.pos.x-240.f)>224.f,"A live scale did not take a reading at the edge");
        const auto& ruler=g.enemies.front().tell.optics;
        require((ruler.node(ruler.emitter(false)).x-240.f)*side<0.f,
                "A horizontal scale selected the gun beneath the pilot");
        bool route=false;
        for(int turn:{25,20,30}) {
            auto flight=g;
            for(int i=0;i<129;++i) {
                Input escape{};
                escape.focus=true;
                escape.moveY=-1.f;
                if(i>=turn) escape.moveX=-float(side);
                flight.update(dt,escape);
                if(flight.player.lives<g.player.lives || flight.player.deathbombTime>0.f) break;
                if(i==128) route=true;
            }
            if(route) break;
        }
        require(route,"Both scale banks closed off the focused turn from a corner");
    }
}

inline void checkRimReflections() {
    OpticalNormal optics;
    optics.figure=OpticalNormal::Figure::Alignment;
    optics.first={210.f,460.f};
    for(int volley=0;volley<4;++volley) {
        optics.volley=volley;
        const bool vertical=volley%2==0;
        for(int beat=0;beat<2;++beat) {
            const bool nearEdge=(beat==0)==(volley<2);
            for(int i:{0,6,12}) {
                const auto ray=optics.relayRay(beat,0,i,13,300.f);
                const float arrival=ray.hold+ray.curveTime;
                const auto a=ray.pointAt(arrival),b=ray.pointAt(arrival+.20f);
                const float lateral=vertical?a.x:a.y, extent=vertical?480.f:640.f;
                const float margin=nearEdge ? lateral : extent-lateral;
                require(margin>=6.9f && margin<=61.1f &&
                        std::abs(vertical ? b.x-a.x : b.y-a.y)<.001f && range(a,b)>45.f,
                        "A triple-mirror reflection failed to reach and skim its advertised edge");
            }
        }
    }
}

inline void checkOppositeEdge() {
    using enum OpticalNormal::Figure;
    for(bool mid:{true,false}) for(int bar=1;bar<=(mid?5:10);++bar)
    for(int side:{-1,1}) for(Vec2 start:{Vec2{240,550},Vec2{22,320},Vec2{455,320},Vec2{240,14}}) {
        const bool vertical=start.y==320.f;
        const auto move=[&](float length){
            return vertical ? Vec2{start.x,start.y+side*length} : Vec2{start.x+side*length,start.y};
        };
        OpticalNormal opt{OpticalNormal::chart(mid,bar),bar%2,480.f,start,move(96.f)};
        require(!opt.reflectedWing(0,19),"A focused sidestep recruited the opposite edge");
        opt.second=move(165.f);
        if(opt.figure==Alignment) {
            require(!opt.reflectedWing(0,19),"A second turn was superimposed on the alignment train");
            continue;
        }
        for(int beat=0;beat<opt.relayBeats();++beat) {
            const int n=opt.raysPerPort(beat,2*(mid ? 6+bar : 8+bar)+1);
            const int wing=opt.reflectedWing(0,n);
            const auto lamp=opt.port(opt.relayPort(beat,0));
            require(wing>=2 && n-2*wing>=3 && !opt.reflectedWing(1,n),"The original sight lost its fan");
            const auto centre=opt.relayRay(beat,0,n/2,n,370.f);
            require(missDistance(centre,opt.relayTarget(beat))<.04f,"The centre spoke missed its relay sight");
            float previous=0.f;
            for(int i=0;i<2*wing;++i) {
                const auto shot=opt.relayRay(beat,0,i<wing ? i : n-2*wing+i,n,370.f);
                const auto guide=opt.reflectedRay(beat,lamp,i,2*wing,370.f);
                require(range(shot.pointAt(shot.hold),lamp)<.01f && shot.hold==opt.relayDelay(beat)
                        && range(shot.velocity,{})<=900.01f,"An outer sliver left its socket early or too fast");
                for(int j=0;j<=8;++j) {
                    const float t=shot.hold+shot.curveTime*j/8.f;
                    const auto p=shot.pointAt(t);
                    require(p.x>=0 && p.x<=480 && p.y>=0 && p.y<=640 && range(p,guide.pointAt(t))<.02f,
                            "The announced arc left the plate before the bend or drifted off the guide");
                }
                const float turn=shot.hold+shot.curveTime;
                const auto a=shot.pointAt(turn),b=shot.pointAt(turn+.16f);
                const float gap=vertical ? a.x : a.y;
                const bool high=vertical ? start.x>240.f : start.y>320.f;
                const float depth=high ? gap : (vertical ? 480.f : 640.f)-gap;
                require(depth>=10.f && depth<=123.f && std::abs(gap-(vertical ? b.x : b.y))<.01f &&
                        (vertical ? b.y-a.y : b.x-a.x)*side>0.f,
                        "The mirror did not turn against the orbit at the opposing rim");
                if(i) require(i%2 ? depth-previous<10.f : depth-previous>22.f,
                              "A reflected pair closed the focus lane");
                previous=depth;
            }
        }
    }
}

// Start with the same full-speed bank. After reading the warning, a pilot
// should be able to escape with a focused step instead of orbiting forever.
inline void checkChangingCourse() {
    constexpr float dt=1.f/60.f;
    for(bool mid:{true,false}) for(int bar=1;bar<=(mid?5:10);++bar) for(int side:{-1,1}) {
        Game game(9193+bar);
        game.practice=true;
        game.practiceSector=ExtraSector;
        game.practicePlan={mid?PracticeStart::Midboss:PracticeStart::Guardian,bar};
        game.difficulty=Difficulty::Ultimate;
        game.screen=Screen::PilotSelect;
        game.update(dt,Input{.start=true});
        for(int i=0;i<240 && (game.bossIntro.active() || game.phaseBreak>0.f);++i) game.update(dt,{});
        const auto orbit=[&](int i) {
            Input fly{};
            fly.moveX=side*std::cos(i*dt*1.34f);
            fly.moveY=-std::sin(i*dt*1.34f);
            return fly;
        };
        const auto hit=[](const Game& g){return g.player.deathbombTime>0.f || g.player.lives<3;};
        int read=0;
        while(read<110 && !game.enemies.empty() && game.enemies.front().tell.progress<.67f)
            game.update(dt,orbit(read++));
        require(read<110 && !game.enemies.empty(),"The mirror never reached the relay warning");
        const auto sight=game.enemies.front().tell.optics.second;
        for(int i=0;i<18;++i)game.update(dt,orbit(read++));
        const auto& glass=game.bossDischarge.attack.optics.active() ?
            game.bossDischarge.attack.optics : game.enemies.front().tell.optics;
        require(!hit(game) && glass.active() && glass.sweepSense() &&
                range(sight,glass.second)<.01f,"The mirror tracked the pilot after locking");
        auto cruise=game;
        for(int i=read;i<720 && !hit(cruise);++i)cruise.update(dt,orbit(i));
        require(hit(cruise),"One continuous orbit solved an entire observational sequence");
        bool route=false;
        for(int d=0;d<8 && !route;++d) {
            auto change=game;
            Input focus{};
            focus.focus=true;
            focus.moveX=std::cos(d*.78539816f); focus.moveY=std::sin(d*.78539816f);
            for(int i=read;i<180 && !hit(change);++i) change.update(dt,focus);
            route=!hit(change);
        }
        require(route,"A telegraphed mirror sweep sealed every focused exit");
    }
}

inline void live(bool mid,int bar) {
    constexpr float dt=1.f/60.f;
    Game game;
    game.startPractice(1);
    game.extra=true; game.sector=ExtraSector; game.difficulty=Difficulty::Ultimate;
    if(mid) {
        game.sectorTime=game.interceptionTime()-.5f*dt;
        game.update(dt,{});
        require(game.midbossActive(),"The observatory interception did not engage");
        game.screen=Screen::Playing;
        game.bossIntro={};
        game.enemies.clear();
    }
    game.bossPhase=mid ? 0 : bar; game.midbossPhase=mid ? bar : 0;
    game.player.pos={230.f,537.f};
    auto& enemy=game.enemies.emplace_back();
    enemy.kind=mid ? EnemyKind::Midboss : EnemyKind::Boss;
    enemy.pos=enemy.origin={240.f,98.f}; enemy.radius=mid ? 28.f : 41.f;
    enemy.hp=enemy.maxHp=(mid ? midbossFor(ExtraSector) : bossFor(ExtraSector)).phaseHp(bar);
    enemy.shotTimer=1.65f;
    const auto figure=OpticalNormal::chart(mid,bar);
    Vec2 observed{};
    for(int frame=0;frame<280;++frame) {
        Input input{};
        const auto& warning=game.enemies.front().tell;
        if(figure==OpticalNormal::Figure::Parallax && warning.optics.active()) {
            input.focus=true;
            input.moveX=warning.progress<OpticalNormal::capture ? 1.f : -.8f;
            if(warning.progress>=OpticalNormal::capture && observed.x==0.f) observed=warning.optics.second;
        }
        game.update(dt,input);
        const auto& attack=game.bossDischarge.attack;
        if(!attack.optics.active()) continue;
        require(attack.optics.figure==figure && !attack.curtain.count() && !attack.crossfire.count(),
                "An unrelated curtain or the wrong optical assembly fired");
        if(figure==OpticalNormal::Figure::Parallax)
            require(range(attack.optics.first,observed)>45.f && range(attack.optics.second,observed)<.01f &&
                    range(observed,game.player.pos)>32.f,"Two telescopes did not keep independent sightings");
        int offset=0;
        for(bool echo:{false,true}) {
            const int n=echo?attack.echo.count:attack.count;
            for(int ray=0;ray<n;++ray) {
                const auto path=attack.rayPath({},echo,ray);
                if(path.hold>0.f) {
                    const auto read=[&](float t) {
                        return attack.optics.guideProgress(echo,attack.duration,t,path.hold);
                    };
                    require(read(-dt)<read(0.f) && read(0.f)<read(dt) &&
                            read(path.hold-.001f)<1.f && read(path.hold)==1.f,
                            "A delayed arrow ended at the primary flash or missed its own beat");
                }
                const auto& bullet=game.bullets.at(offset++);
                require(bullet.opticalRound && bullet.guardianRound &&
                        range(bullet.pos,path.pointAt(dt))<.025f,
                        "A live normal round missed its optical source or fired at the wrong instant");
            }
        }
        const auto soundsAt=[&](const Game& simulation,bool echo) {
            const auto lamp=attack.optics.field(attack.optics.node(attack.optics.emitter(echo)));
            return std::count_if(simulation.events.begin(),simulation.events.end(),[&](const Event& event) {
                return event.kind==EventKind::EnemyShot && event.value==ExtraSector &&
                       event.impactTarget==(mid ? EnemyKind::Midboss : EnemyKind::Boss) && range(event.pos,lamp)<.025f;
            });
        };
        require(soundsAt(game,false)==1,"The first optical shot was not voiced at its lamp");
        const auto& optics=attack.optics;
        std::vector<std::pair<float,Vec2>> expected;
        std::array<bool,11> sockets{};
        sockets[2*optics.emitter(false)]=true;
        if(optics.twoSources()) expected.emplace_back(optics.echoDelay(),optics.field(optics.node(optics.emitter(true))));
        for(int beat=0;beat<optics.relayBeats();++beat) {
            const int n=optics.raysPerPort(beat,attack.count);
            for(int station=0;station<optics.relayPorts(beat);++station) {
                const auto port=optics.relayPort(beat,station);
                const auto origin=optics.field(optics.port(port));
                sockets.at(port)=true;
                if(station==0) expected.emplace_back(optics.relayDelay(beat),origin);
                for(int i=0;i<n;++i) {
                    const auto& bullet=game.bullets.at(offset++);
                    const auto ray=optics.relayRay(beat,station,i,n,attack.speed);
                    require(bullet.guardianRound && bullet.opticalRound && bullet.concealUntilRelease &&
                            range(bullet.pos,origin)<.02f && range(bullet.velocity,ray.velocity)<.02f &&
                            std::abs(bullet.holdTime+dt-optics.relayDelay(beat))<.002f,
                            "A splice emitted a live projectile before it lit or away from its drawn source");
                }
            }
        }
        require(offset==int(game.bullets.size()) && offset>=2.75f*(attack.count+attack.echo.count) &&
                std::all_of(sockets.begin(),sockets.begin()+optics.portCount(),[](bool fired){return fired;}),
                "The denser optical score omitted a physical joint or lost a firing beat");
        auto sounding=game;
        sounding.player.invulnerable=4.f;
        if(optics.twoSources()) sounding.bullets.at(attack.count+1).holdTime+=.09f;
        for(int step=0;step<int(std::ceil(optics.releaseTail()/dt));++step) {
            sounding.update(dt,{});
            for(const auto& event:sounding.events) if(event.kind==EventKind::EnemyShot && event.value==ExtraSector) {
                const float age=sounding.elapsed-game.bossDischarge.firedAt;
                const auto entry=std::find_if(expected.begin(),expected.end(),[&](const auto& shot) {
                    return std::abs(shot.first-age)<dt*1.2f && range(shot.second,event.pos)<.03f;
                });
                require(entry!=expected.end(),"A joint sounded twice or away from its advertised tick");
                const float since=sounding.bossDischarge.opticalAge-entry->first;
                require(since>=-.0001f && since<=dt+.0001f,"A delayed muzzle flashed on the wrong tick");
                expected.erase(entry);
            }
        }
        require(expected.empty(),"An optical firing beat was silent");
        // Parking after one familiar sidestep must not solve successive bars'
        // normal patterns. The next circuit re-observes the pilot's new lane.
        for(int escapeTicks:{0,22}) {
            auto waiting=game;
            waiting.player.invulnerable=0.f;
            bool hit=false;
            for(int step=0;step<6*60 && !hit;++step) {
                Input move;
                move.focus=true;
                move.moveX=step<escapeTicks ? (waiting.player.pos.x<360.f ? 1.f : -1.f) : 0.f;
                waiting.update(dt,move);
                hit=waiting.player.deathbombTime>0.f || waiting.player.lives<game.player.lives;
            }
            require(hit,"Holding one lane throughout an optical assembly still solved successive readings");
        }
        auto& target=game.enemies.front();
        target.hp=target.maxHp/2+1;
        game.shots.push_back({target.pos,{}});
        game.update(dt,{});
        require(game.enemies.front().techniqueActive && !game.bossDischarge.attack.optics.active() &&
                std::none_of(game.bullets.begin(),game.bullets.end(),[](const auto& b){return b.opticalRound;}),
                "A spent optical assembly or delayed mirror remained active after the half bar");
        return;
    }
    throw std::runtime_error("An observatory instrument never opened fire");
}

inline void checkReading(OpticalNormal opt) {
    using enum OpticalNormal::Figure;
    if(opt.figure==Sextant) {
        const auto axle=opt.node(1);
        for(int frame=0;frame<=60;++frame) for(int slot:{0,2})
            require(std::abs(range(axle,opt.node(slot,frame/60.f))-OpticalNormal::armLength)<.01f,
                    "An arm slipped off its graduation");
        const auto first=opt.ray(false,11,23,346.f,BulletKind::Diamond);
        const auto echo=opt.ray(true,10,21,346.f,BulletKind::Orb);
        const float reach=(opt.first.y-first.origin.y)/first.velocity.y;
        require(range(first.origin,echo.origin)>300.f && echo.hold>.30f &&
                range(first.pointAt(reach),opt.first)<.01f &&
                range(echo.pointAt(reach+echo.hold),opt.reading(true,0))<.01f,
                "The second observation failed to divide the original spacing in half");
        for(bool right:{false,true}) {
            const int rays=right ? 21 : 23;
            for(int i=0;i<rays;++i) {
                const auto path=opt.ray(right,i,rays,346.f,BulletKind::Orb);
                const float flight=(opt.first.y-path.origin.y)/path.velocity.y;
                const auto mark=path.pointAt(flight+path.hold);
                const int tick=int(std::lround((mark.x-opt.reading(right,0).x)/OpticalNormal::division));
                require(flight>.7f && std::abs(tick)<=3 && range(mark,opt.reading(right,float(tick)))<2.7f,
                        "An arm filled the unmarked space between ticks");
            }
        }
    }
    if(opt.figure==Hourglass) {
        for(int b=0;b<4;++b) {
            const auto a=opt.port(opt.relayPort(b,0)),z=opt.port(opt.relayPort(b,1)),neck=opt.node(2);
            require(range({(a.x+z.x)/2.f,(a.y+z.y)/2.f},neck)<.01f,"The two feeds no longer share an axis");
        }
        for(int i=0;i<35;++i) {
            const auto ray=opt.ray(false,i,35,376.f,BulletKind::Diamond);
            const auto at=ray.pointAt(ray.curveTime);
            const auto half=ray.pointAt(ray.curveTime*.5f);
            require(ray.curveTime>.65f && range(at,opt.first)<.01f && half.x>=0 && half.x<=480,
                    "A rib failed to meet the announced waist");
            if(i!=17) {
                const float before=half.x-(ray.origin.x+opt.first.x)*.5f;
                const float after=ray.pointAt(ray.curveTime*1.5f).x-(1.5f*opt.first.x-.5f*ray.origin.x);
                require(before*after<0.f,"The rib stopped or reflected at the waist instead of crossing it");
            }
        }
    }
}

inline void checkInterruptedArm() {
    constexpr float dt=1.f/60.f;
    Game ready(6209);
    ready.practice=true; ready.practiceSector=ExtraSector;
    ready.practicePlan={PracticeStart::Guardian,3};
    ready.difficulty=Difficulty::Ultimate;
    ready.screen=Screen::PilotSelect;
    ready.update(dt,Input{.start=true});
    for(int i=0;i<220 && ready.enemies.front().tell.progress<.74f;++i) ready.update(dt,{});
    const auto& tell=ready.enemies.front().tell;
    require(tell.optics.figure==OpticalNormal::Figure::Sextant && tell.instrumentId,"Missing the sextant deployment");
    const auto secondTag=ready.enemies.front().instruments.tag(0,1);
    for(int slot:{0,1}) {
        auto g=ready;
        auto& arm=g.enemies.front().instruments.banks.front()[slot];
        require(arm.visible && arm.hp>0 && !arm.armoured,"Both arms must be initially interruptible");
        const auto silent=tell.optics.node(tell.optics.emitter(slot==1));
        const auto other=tell.optics.node(tell.optics.emitter(slot==0));
        const auto emitter=g.enemies.front().instruments.tag(0,slot);
        for(int i=0;i<arm.hp;++i)g.shots.push_back({arm.centre,{}});
        g.update(dt,{});
        require(!arm.hp && g.enemies.front().instruments.banks.front()[1-slot].armoured,
                "Breaking one arm did not protect its opposite");
        bool heard=false;
        for(int frame=0;frame<84;++frame) {
            g.update(dt,{});
            for(const auto& e:g.events) if(e.kind==EventKind::EnemyShot) {
                require(range(e.pos,silent)>1.f,"A destroyed arm still sounded");
                heard|=range(e.pos,other)<.1f;
            }
            for(const auto& b:g.bullets) require(b.instrumentTag!=emitter,"The destroyed arm left its own shot");
        }
        require(heard,"Losing the first arm muted the second one");
    }
    // The right arm has a second beat. Destroy it after the blue train
    // leaves but before the final response. Its flying shots must survive.
    auto after=ready;
    for(int i=0;i<70 && after.bossDischarge.opticalAge<.39f;++i) after.update(dt,{});
    const auto count=[&](bool waiting) {
        return std::count_if(after.bullets.begin(),after.bullets.end(),[&](const auto& b) {
            return b.instrumentTag==secondTag && (b.holdTime>0.f)==waiting;
        });
    };
    const auto* set=after.enemies.front().instrumentSet(tell.instrumentId);
    require(set && set->instrument(0,1),"Lost the released sextant");
    const auto& second=set->banks.front()[1];
    const int live=count(false);
    require(live==tell.echo.count && count(true)>0 && second.visible && !second.armoured,
            "No chance to cut the last reading after the second train");
    for(int i=0;i<second.hp;++i)after.shots.push_back({second.centre,{}});
    after.update(.001f,{});
    require(!second.hp && count(false)==live && !count(true),
            "The last reading survived interception or a live train was erased");
}

inline void check() {
    std::array<bool,16> used{};
    for(bool mid:{false,true}) for(int i=1;i<=(mid?5:10);++i) {
        const auto id=int(OpticalNormal::chart(mid,i));
        require(id>0 && id<int(used.size()) && !used[id],"Two bars shared one optical instrument");
        used[id]=true;
    }
    checkWavefronts();
    checkOpticalSeparation();
    checkScaleEscape();
    checkRimReflections();
    checkOppositeEdge();
    checkChangingCourse();
    checkInterruptedArm();
    using enum OpticalNormal::Figure;
    for(bool mid:{true,false}) for(int phase=1;phase<=(mid?5:10);++phase) {
        live(mid,phase);
        for(Vec2 start:{Vec2{240,537},Vec2{15,20},Vec2{460,315},
                        Vec2{11,11},Vec2{469,11},Vec2{11,629},Vec2{469,629}}) for(int hand:{0,1}) {
            OpticalNormal opt{OpticalNormal::chart(mid,phase),hand,480.f,start,start};
            checkReading(opt);
            if(opt.figure==Prism) {
                const auto seam=opt.prismSeam();
                for(bool echo:{false,true}) for(int i=0;i<19;++i)
                    require(missDistance(opt.ray(echo,i,19,332.f,BulletKind::Needle),seam)>8.f,
                            "A refracted ray sealed the announced seam");
            }
            const auto midShot=opt.ray(false,9,19,332.f,BulletKind::Diamond);
            if(opt.rulers()) require(range(midShot.origin,start)>=72.f,
                    "A horizontal scale opened on the cockpit at the field edge");
            if(missDistance(midShot,start)>=.015f)
                throw std::runtime_error("An optical sight missed its station on figure "+std::to_string(int(opt.figure))+
                    " x "+std::to_string(start.x)+" y "+std::to_string(start.y));
            for(bool echo:{false,true}) {
                const auto shot=opt.ray(echo,6,19,332.f,BulletKind::Diamond);
                const auto lamp=opt.node(opt.emitter(echo));
                require(range(lamp,shot.origin)<.01f,"Optical ray originated outside the lit facet");
                auto resized=opt; resized.width=960.f;
                const auto wide=resized.ray(echo,6,19,332.f,BulletKind::Diamond);
                const auto here=shot.pointAt(.67f);
                require(range(wide.pointAt(.67f),{here.x*2.f,here.y})<.015f,
                        "Resizing moved a marked mirror or its sightline");
            }
            if(opt.figure==Distance) require(opt.echoDelay()>.24f && opt.echoDelay()<.55f,
                    "The far mirror released at the same time as the near mirror");
            if(opt.figure==Balance) {
                const int low=opt.emitter(false);
                require(opt.node(low).y>opt.node(3-low).y+28.f,"The upper end of the balance fired");
            }
            if(opt.figure==Alignment) {
                const auto a=opt.node(0),b=opt.node(1),c=opt.node(2);
                require(std::abs((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x))<.1f &&
                        range(c,opt.node(2,0))>50.f,"The mirror train fired without forming one optical path");
            }
            // Allow a quarter second to recognise the cue, then fly to any
            // reachable pocket at focus speed. Check whole ray lines, not
            // just a convenient animation frame.
            bool refuge=false;
            for(int ring=1;ring<=3 && !refuge;++ring) for(int i=0;i<64 && !refuge;++i) {
                const float a=i*6.2831853f/64;
                const Vec2 mark{start.x+ring*24.f*std::cos(a),start.y+ring*24.f*std::sin(a)};
                if(mark.x<11 || mark.x>469 || mark.y<11 || mark.y>629) continue;
                bool safe=true;
                for(bool echo:{false,true}) {
                    if(echo && !opt.twoSources() && opt.figure!=Prism) continue;
                    const int n=2*(mid ? 6+phase : 8+phase)+1-(echo?2:0);
                    for(int ray=0;ray<n && safe;++ray)
                        safe=missDistance(opt.ray(echo,ray,n,332.f,BulletKind::Orb),mark)>7.3f;
                }
                refuge=safe;
            }
            if(!refuge) throw std::runtime_error("No nearby optical opening: bar "+std::to_string(phase)+
                " mid "+std::to_string(mid)+" side "+std::to_string(hand)+" x "+std::to_string(start.x));
        }
    }
}
} // namespace neon::observatoryNormalTests
