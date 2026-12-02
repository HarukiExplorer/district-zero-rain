#pragma once

#include "Game.hpp"
#include "DistrictMidbosses.hpp"
#include <stdexcept>
#include <string>

namespace neon::observatoryNormalTests {

inline void require(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
inline float range(Vec2 a,Vec2 b) { return std::hypot(a.x-b.x,a.y-b.y); }
inline float missDistance(const BarragePath& shot,Vec2 target) {
    const float x=target.x-shot.origin.x,y=target.y-shot.origin.y;
    const auto v=shot.velocity;
    const float time=std::max(0.f,(x*v.x+y*v.y)/(v.x*v.x+v.y*v.y));
    return std::hypot(x-time*v.x,y-time*v.y);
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
        if(attack.optics.twoSources()) {
            auto sounding=game;
            // Stagger another pencil in the same delayed bank. Only its leading muzzle voices it.
            sounding.bullets.at(attack.count+1).holdTime+=.09f;
            int echoSounds=0;
            for(int step=0;step<36;++step) {
                sounding.update(dt,{});
                const int voices=static_cast<int>(soundsAt(sounding,true));
                if(voices) require(std::abs(sounding.elapsed-game.bossDischarge.firedAt-
                                           attack.optics.echoDelay())<dt*1.1f,
                                   "The second muzzle sounded away from its actual launch instant");
                echoSounds+=voices;
            }
            require(echoSounds==1,"The delayed receiver must voice a single shot for its whole pencil");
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

inline void check() {
    using enum OpticalNormal::Figure;
    for(bool mid:{true,false}) for(int phase=1;phase<=(mid?5:10);++phase) {
        live(mid,phase);
        for(Vec2 start:{Vec2{240,537},Vec2{15,20},Vec2{460,315}}) for(int hand:{0,1}) {
            OpticalNormal opt{OpticalNormal::chart(mid,phase),hand,480.f,start,start};
            if(opt.figure==Prism) {
                const auto seam=opt.prismSeam();
                for(bool echo:{false,true}) for(int i=0;i<19;++i)
                    require(missDistance(opt.ray(echo,i,19,332.f,BulletKind::Needle),seam)>8.f,
                            "A refracted ray sealed the announced seam");
            }
            const auto midShot=opt.ray(false,9,19,332.f,BulletKind::Diamond);
            require(missDistance(midShot,start)<.015f,"A locked beam ignored the station it had sighted");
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
