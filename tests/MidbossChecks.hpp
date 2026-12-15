#pragma once
#include "ReentryChecks.hpp"

#include "CampaignDialogue.hpp"
#include "Game.hpp"
#include "GuardianScore.hpp"
#include "Music.hpp"
#include "FlightLayout.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>

namespace neon::midboss_tests {

inline void checkMaximumPower(bool withWings=false) {
    constexpr float tick=1.f/60.f;
    for (int sector=1;sector<=FinalSector;++sector) for (Pilot pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) {
        Game game;
        game.setFieldWidth(480.f);
        game.startPractice(sector);
        game.pilot=pilot;
        game.difficulty=Difficulty::Easy; // Longest warnings, giving the attacker the greatest head start.
        game.sectorTime=MidbossTime-tick*.5f;
        game.player.power=MaxPower;
        game.player.invulnerable=120.f;
        std::array<bool,3> finished{};
        std::array<int,3> lastBeatFrame{-1,-1,-1};
        for (int frame=0;frame<120*60 && !game.midbossCleared();++frame) {
            Input attack;
            attack.advance=frame%2==0;
            if (game.screen==Screen::Playing && !game.bossIntro.active() && game.midbossActive()) {
                const auto& enemy=game.enemies.front();
                game.player.pos={enemy.pos.x,enemy.pos.y+48.f};
                attack.fire=attack.focus=true;
                // Invulnerability suppresses real grazing. Supply one charge
                // every 90 ticks, phased to catch the second viaduct bar at
                // its shortest window, and release through the normal input.
                if(withWings && (frame+75)%90==0) {
                    game.player.wingsReady=true;
                    attack.focus=false;
                }
            }
            const int bar=game.midbossPhase;
            game.update(tick,attack);
            for (const auto& e:game.events) {
                if (bar<=0 || e.kind!=EventKind::EnemyShot || e.signature!=midbossTechnique(sector,bar)) continue;
                const auto& score=game.bossDischarge.attack.signature;
                if (e.beat+1!=score.beats) continue;
                finished.at(bar-1)=true;
                if(score.hasActionVariant() && lastBeatFrame[bar-1]<0)
                    lastBeatFrame[bar-1]=frame;
            }
            if(bar>0 && (bar!=game.midbossPhase || game.midbossCleared()) &&
               lastBeatFrame[bar-1]>=0 && frame-lastBeatFrame[bar-1]<33)
                throw std::runtime_error("The interception changed bar before its final action played out");
        }
        if (!game.midbossCleared() || std::find(finished.begin(),finished.end(),false)!=finished.end())
            throw std::runtime_error("Maximum focused fire skipped the last beat of an interception technique, district "+
                                     std::to_string(sector)+", pilot "+std::to_string(int(pilot)));
        if (game.journal.size()!=3 || game.phaseSeal.taken!=3 ||
            !std::all_of(game.journal.begin(),game.journal.end(),[&](const TechniqueTake& t){
                return t.valid() && t.midboss() && t.kind==midbossTechnique(sector,t.phase);
            }))
            throw std::runtime_error("A clean interception failed to award and record its three bars");
        if (pilot==Pilot::Nagi) {
            Game replay;
            replay.journal=game.journal;
            Input menu,library,select;
            menu.menu.openPractice=true; library.menu.techniques=true; select.menu.techniqueRow=1;
            for (const auto& input:{menu,library,select}) replay.update(tick,input);
            if (replay.drillIndex<0 || !replay.midbossActive() || replay.bossPhase!=0 || replay.midbossPhase!=2 ||
                replay.enemies.size()!=1 || replay.enemies.front().kind!=EnemyKind::Midboss)
                throw std::runtime_error("Replaying a recorded interception opened the stage guardian");
        }
    }
}

inline void check() {
    checkMaximumPower();
    checkMaximumPower(true);
    constexpr float tick = 1.f / 60.f;
    const auto require = [](bool valid, const char* message) {
        if (!valid) throw std::runtime_error(message);
    };
    for (int sector = 1; sector <= FinalSector; ++sector) {
        Game game;
        game.startPractice(sector);
        game.pilot = static_cast<Pilot>((sector - 1) % pilots.size());
        game.sectorTime = MidbossTime - tick * .5f;
        const bool signalStage = sector == 2 || sector == 4;
        for (auto kind : {PickupKind::Power, PickupKind::Bomb, PickupKind::Score})
            game.pickups.push_back({.pos=game.player.pos, .kind=kind});
        if (signalStage) {
            game.signal.kind = sector == 2 ? SignalKind::Carriage : SignalKind::Sluice;
            game.signal.pos = game.player.pos;
            game.signal.progress = .5f;
            game.signal.syncing = true;
        }
        game.update(tick, {});
        require(game.screen == Screen::Dialogue && game.midbossActive() && game.scene() == midbossScene(sector) &&
                game.pickups.empty() && game.player.power == 1 && game.player.score == 0 &&
                game.enemies.size() == 1 && game.enemies.front().kind == EnemyKind::Midboss &&
                game.enemies.front().hp == midbossFor(sector).phaseHp(1) && music::selectedTrack(game) == music::StageTracks[sector-1],
                "The mid-stage radio did not connect the district's interception craft");
        Input turn{};
        turn.advance = true;
        for (int n = 0; game.screen == Screen::Dialogue && n < 30; ++n) {
            game.update(tick, turn);
            game.update(tick, {});
        }
        require(game.bossIntro.active() && game.bossPhase == 0 && game.screen == Screen::Playing &&
                music::selectedTrack(game) == music::StageTracks[sector-1], "Midboss used the guardian encounter");
        game.setFieldWidth(480.f);
        bool sawRounds = false;
        for (int n = 0; n < 260; ++n) {
            game.update(tick, {});
            sawRounds |= !game.bullets.empty();
        }
        const auto dial=routeDial(game);
        require(dial.fromRoad && dial.stop==RouteDial::Intercept && dial.progress==.5f && dial.interception==dial.progress,
                "Marker moved past the interception while scenery was moving");
        require(game.midbossActive() && game.enemies.size() == 1 && game.enemies.front().volley >= 1 &&
                sawRounds && game.sectorTime == MidbossTime && game.sceneryTime() > game.sectorTime + 1.f,
                "Midboss did not fight independently of the next formation and its flight scenery");
        if (signalStage) require(game.signal.progress == .5f && !game.signal.syncing,
                                 "A mid-stage interruption consumed the rescue signal");
        Input pause{};
        pause.pause = true;
        game.update(tick, pause);
        const float age = game.enemies.front().age;
        game.update(.25f, {});
        require(game.screen == Screen::Paused && game.enemies.front().age == age, "A paused interception kept firing");
        game.update(tick, pause);
        reentry_tests::finishCountdown(game);
        auto& enemy = game.enemies.front();
        const auto& hull=midbossFor(sector);
        for (int phase=1;phase<=hull.phases;++phase) {
            require(game.midbossPhase==phase && game.bossPhase==0 && enemy.hp==hull.phaseHp(phase) &&
                    !enemy.techniqueActive && game.phaseSeal.attempted==phase,
                    "The interception did not start its next full bar and phase challenge");
            game.player.pos.x=enemy.pos.x;
            game.shots.assign(enemy.hp-enemy.maxHp/2,PlayerShot{enemy.pos,{}});
            game.update(tick,{});
            require(enemy.techniqueActive && enemy.hp==enemy.maxHp/2 &&
                    std::count_if(game.events.begin(),game.events.end(),[&](const Event& e) {
                        return e.kind==EventKind::TechniqueShift && e.signature==midbossTechnique(sector,phase);
                    })==1,"Midboss did not switch to its own technique at half health");
            game.shots.assign(enemy.hp+2,PlayerShot{enemy.pos,{}});
            game.update(tick,{});
            if (phase<hull.phases) {
                require(game.midbossActive() && game.midbossPhase==phase+1 && !enemy.retreat &&
                        enemy.hp==hull.phaseHp(phase+1) && game.phaseBreak>0.f &&
                        std::none_of(game.events.begin(),game.events.end(),[](const Event& e) {
                            return e.kind==EventKind::MidbossDown;
                        }),"An intermediate bar yielded or passed damage through its shield");
                while (game.phaseBreak>0.f) game.update(tick,{});
            }
        }
        const auto yielded = std::count_if(game.events.begin(), game.events.end(), [](const auto& event) {
            return event.kind == EventKind::MidbossDown;
        });
        require(yielded == 1 && game.midbossCleared() && !game.midbossActive() && !game.epilogue &&
                !game.enemies.empty() && game.enemies.front().retreat && game.enemies.front().hp == 0 &&
                game.finale == 0 && game.bossPhase == 0 && game.sector == sector && game.pickups.size() == 2 &&
                game.pickups[0].kind == PickupKind::Power && game.pickups[1].kind == PickupKind::Bomb,
                "Disabling the interceptor did not return the pilot to the district");
        for (int n = 0; n < 120; ++n) game.update(tick, {});
        require(game.screen == Screen::Playing && game.scene() == sector && game.sectorTime > MidbossTime + 1.9f &&
                std::none_of(game.enemies.begin(), game.enemies.end(), [](const auto& e) { return e.kind == EnemyKind::Midboss; }),
                "The disabled interceptor did not leave the remaining road clear");
        require(routeDial(game).progress>.5f && routeDial(game).stop==RouteDial::Inbound,
                "Route did not reopen after clearing the interception");
        const double before = game.bossIntro.flightDistance();
        const float speed = game.bossIntro.flightSpeed();
        game.enemies.clear();
        game.bullets.clear();
        game.sectorTime = SectorDuration;
        game.update(tick, {});
        require(routeDial(game).stop==RouteDial::Guardian && routeDial(game).progress==1.f,
                "The route marker slipped beyond its end stop");
        require(game.screen == Screen::Dialogue && game.scene() == sector &&
                game.enemies.front().kind == EnemyKind::Boss && game.enemies.front().hp == bossFor(sector).phaseHp(1) &&
                game.bossIntro.flightDistance() >= before && std::abs(game.bossIntro.flightSpeed() - speed) < .5f,
                "The second radio encounter rewound flight distance or skipped the stage guardian");
    }
}

} // namespace neon::midboss_tests
