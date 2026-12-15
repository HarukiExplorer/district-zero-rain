#pragma once

#include "PilotPreview.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

inline void checkBombTrial() {
    using namespace neon;
    constexpr float tick=1.f/60.f;
    Game hangar;
    hangar.screen=Screen::PilotSelect;
    hangar.player.score=27900;
    hangar.player.bombs=2;
    Input preview{};
    preview.menu.previewBomb=true;
    hangar.update(tick,preview);
    for(Pilot pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) {
        Input select{};
        select.menu.pilot=pilot;
        hangar.update(tick,select);
        const auto& trial=hangar.bombTrial;
        const auto& demo=trial.attack;
        if(!trial.open() || trial.repeat || demo.age>=0 || demo.fired || demo.pilot!=pilot)
            throw std::runtime_error("Changing seats skipped the initial bomb cue");
        Game live;
        live.pilot=pilot;
        live.startPractice(1);
        live.player.pos=BombTrial::Origin;
        for(const auto& pos:BombTrial::Targets) {
            auto& target=live.enemies.emplace_back();
            target.kind=EnemyKind::Lancer;
            target.pos=target.origin=pos;
            target.hp=target.maxHp=1;
            target.radius=BombTrial::TargetRadius;
            target.shotTimer=5.f;
        }
        live.update(tick,Input{.bomb=true});
        if(live.bombsInFlight.empty() || live.bombsInFlight.front().count!=demo.count)
            throw std::runtime_error("Range test and sortie launched different payloads");
        int sounds=0;
        for(int i=0;i<demo.count;++i) {
            const auto& a=demo.strikes[i];
            const auto& b=live.bombsInFlight.front().strikes[i];
            if(a.from.x!=b.from.x || a.from.y!=b.from.y || a.to.x!=b.to.x || a.to.y!=b.to.y ||
               a.radius!=b.radius || a.delay!=b.delay || a.trailRadius!=b.trailRadius)
                throw std::runtime_error("The hangar changed the trajectory of a live bomb");
        }
        for(int step=0;step<369;++step) {
            hangar.update(tick,{});
            for(const auto& e:hangar.events) {
                if(e.kind!=EventKind::BombAudition || trial.repeat || (e.value>=0 && e.value!=sounds-1))
                    throw std::runtime_error("Bomb preview leaked a flight event or sounded out of sequence");
                ++sounds;
            }
            int fired=0;
            for(int i=0;i<demo.count;++i) if(demo.age>=demo.strikes[i].delay) ++fired;
            if(fired!=demo.fired || hangar.screen!=Screen::PilotSelect || hangar.player.bombs!=2 ||
               hangar.player.score!=27900 || !hangar.bombsInFlight.empty() || !hangar.enemies.empty())
                throw std::runtime_error("Bomb demonstration skipped a beat or altered a sortie");
            if(demo.age<.55f) continue;
            const auto hit=[&](int i){return trial.hitAt(BombTrial::Targets[i],BombTrial::TargetRadius);};
            if((pilot==Pilot::Nagi && (hit(2)!=0 || hit(5)!=0 || hit(6)!=0 || hit(3)>=0)) ||
               (pilot==Pilot::Kohaku && (hit(2)!=0 || hit(1)!=1 || hit(3)!=2 || hit(0)!=3 || hit(4)!=4)) ||
               (pilot==Pilot::Shion && (hit(6)!=0 || hit(7)!=1 || hit(5)!=2)))
                throw std::runtime_error("The common target rack no longer shows the three distinct bomb shapes");
        }
        if(!trial.repeat || sounds!=(pilot==Pilot::Nagi?1:4))
            throw std::runtime_error("The hangar must audition a pilot only on the first pass");
    }
    hangar.update(tick,preview);
    if(hangar.bombTrial.open() || hangar.pilot!=Pilot::Shion) throw std::runtime_error("Could not close bomb range");
    hangar.update(tick,preview);
    hangar.update(tick,Input{.start=true});
    if(hangar.screen!=Screen::Prologue || hangar.bombTrial.open() || hangar.player.bombs!=2)
        throw std::runtime_error("Bomb test blocked normal departure");
    Input leave{}; leave.menu.back=true;
    hangar.update(tick,leave);
    hangar.update(tick,preview);
    hangar.update(tick,leave);
    if(hangar.screen!=Screen::DifficultySelect || hangar.bombTrial.open())
        throw std::runtime_error("The range stole the Back lever");
}

inline void checkPilotPreview() {
    checkBombTrial();
    using namespace neon;
    PilotPreview preview;
    for (Pilot selected : {Pilot::Nagi, Pilot::Kohaku, Pilot::Shion}) {
        preview.update(selected, 0.f);
        if (preview.flight(false).shots.empty() || preview.flight(true).shots.empty())
            throw std::runtime_error("Changing pilots left the shot comparison blank");
        std::array<float, 2> spread{};
        std::array<bool, 2> hitSideTarget{};
        std::array<bool, 2> wing{};
        for (int tick = 0; tick < 8 * 60; ++tick) {
            preview.update(selected, 1.f / 60.f);
            for (int lane = 0; lane < 2; ++lane) {
                const Game& game = preview.flight(lane != 0);
                if (game.screen != Screen::Playing || game.pilot != selected ||
                    game.player.focused != (lane != 0) || game.enemies.size() != 2 ||
                    !game.bullets.empty() || game.player.lives != 3)
                    throw std::runtime_error("Pilot preview entered combat or displayed the wrong loadout");
                for (const auto& shot : game.shots) {
                    spread[lane] = std::max(spread[lane], std::abs(shot.pos.x - game.player.pos.x));
                    if(shot.fromWing) wing[lane]=true;
                }
                hitSideTarget[lane] |= game.enemies.back().flash > 0.f;
            }
        }
        if(!wing[0] || wing[1])
            throw std::runtime_error("The stored salvo should appear only on the cruise side of the preview");
        if (spread[0] <= spread[1])
            throw std::runtime_error("Normal and focused previews lost their distinct flight paths");
        if (selected == Pilot::Shion && (!hitSideTarget[0] || hitSideTarget[1]))
            throw std::runtime_error("The two seeker previews no longer demonstrate different target priorities");
    }
}
