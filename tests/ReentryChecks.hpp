#pragma once

#include "Game.hpp"
#include "ReentryLayout.hpp"
#include <stdexcept>

namespace neon::reentry_tests {

inline void finishCountdown(Game& game) {
    const float initial=game.elapsed;
    for(int i=0;i<10 && game.reentryLeft>0.f;++i) game.update(.25f,{});
    if(game.reentryLeft!=0.f || game.elapsed!=initial) throw std::runtime_error("Resume consumed flight time");
}

inline void check() {
    const auto require=[](bool condition,const char* message) { if(!condition) throw std::runtime_error(message); };
    constexpr float tick=1.f/60.f;
    const Input pause{.pause=true};
    {
        Game stage;
        stage.player.pos={210,560};
        auto& boss=stage.enemies.emplace_back();
        boss.hp=1;
        boss.kind=EnemyKind::Boss;
        boss.pos={FieldWidth*.5f,99.f};
        const auto a=reentryAnchor(stage);
        require(a.y<190.f && std::abs(a.x-boss.pos.x)>127.f,"Countdown covered the boss launch ports");
        stage.bullets.push_back({a,{},BulletKind::Orb,4.f});
        const auto b=reentryAnchor(stage);
        require(std::abs(a.x-b.x)>100.f && b.y==a.y,"Countdown hid a projectile despite a free corner");
        stage.player.pos.y=60.f;
        require(reentryAnchor(stage).y>FieldHeight*.7f,"Countdown stayed in the player's escape lane");
    }
    for(int duration:{0,1,2}) {
        Game game;
        game.settings.set(Setting::Reentry,duration);
        game.startPractice(3);
        for(int i=0;i<600 && game.bullets.empty();++i) game.update(tick,{});
        require(!game.bullets.empty(),"Test did not reach a live salvo");
        const auto pilot=game.player;
        const auto bullet=game.bullets.front().pos;
        const auto time=game.elapsed;
        game.update(tick,pause);
        game.update(tick,pause);
        require(game.screen==Screen::Playing && game.reentryBeat()==(duration?3:0),"Wrong resume mode");
        if(duration>0) {
            game.update(.2f,{.moveX=1.f,.bomb=true});
            game.update(tick,pause);
            require(game.screen==Screen::Paused && game.reentryLeft==0.f,"A second pause did not cancel the count");
            game.update(tick,pause);
            for(int i=0;i<72*duration;++i) {
                const int beat=3-i/(24*duration);
                require(game.reentryBeat()==beat,"Reentry beats do not have equal durations");
                if(i%(24*duration)==0)
                    require(game.events.size()==1 && game.events.front().kind==EventKind::ReentryBeat &&
                            game.events.front().value==beat,"Missing count-in sound");
                game.update(tick,{.moveX=-1.f,.fire=true,.bomb=true});
                require(game.elapsed==time && game.player.pos.x==pilot.pos.x && game.player.bombs==pilot.bombs &&
                        game.shots.empty() && game.bullets.front().pos.y==bullet.y,"A frozen countdown spent stock or moved a body");
            }
        }
        require(game.reentryLeft==0.f && game.events.size()==1 && game.events.front().kind==EventKind::Resume,
                "Flight did not resume on the final beat");
        game.update(tick,{.moveX=-1.f,.fire=true});
        require(game.elapsed>time && game.player.pos.x<pilot.pos.x && !game.shots.empty(),"Lost the first movement after returning");
    }
}

} // namespace neon::reentry_tests
