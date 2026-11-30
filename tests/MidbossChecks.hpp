#pragma once

#include "CampaignDialogue.hpp"
#include "Game.hpp"
#include "Music.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace neon::midboss_tests {

inline void check() {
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
        if (signalStage) {
            game.signal.kind = sector == 2 ? SignalKind::Carriage : SignalKind::Sluice;
            game.signal.pos = game.player.pos;
            game.signal.progress = .5f;
            game.signal.syncing = true;
        }
        game.update(tick, {});
        require(game.screen == Screen::Dialogue && game.midbossActive() && game.scene() == midbossScene(sector) &&
                game.enemies.size() == 1 && game.enemies.front().kind == EnemyKind::Midboss &&
                game.enemies.front().hp == midbossFor(sector).hp && music::selectedTrack(game) == music::StageTracks[sector-1],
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
        for (int n = 0; n < 260; ++n) game.update(tick, {});
        require(game.midbossActive() && game.enemies.size() == 1 && game.enemies.front().volley >= 1 &&
                !game.bullets.empty() && game.sectorTime == MidbossTime && game.sceneryTime() > game.sectorTime + 1.f,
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
        auto& enemy = game.enemies.front();
        game.player.pos.x = enemy.pos.x;
        game.shots.push_back({enemy.pos, {}});
        enemy.hp = 1;
        game.update(tick, {});
        const auto yielded = std::count_if(game.events.begin(), game.events.end(), [](const auto& event) {
            return event.kind == EventKind::MidbossDown;
        });
        require(yielded == 1 && game.midbossCleared() && !game.midbossActive() && !game.epilogue &&
                !game.enemies.empty() && game.enemies.front().retreat && game.enemies.front().hp == 0 &&
                game.finale == 0 && game.bossPhase == 0 && game.sector == sector && !game.powerItems.empty(),
                "Disabling the interceptor did not return the pilot to the district");
        for (int n = 0; n < 120; ++n) game.update(tick, {});
        require(game.screen == Screen::Playing && game.scene() == sector && game.sectorTime > MidbossTime + 1.9f &&
                std::none_of(game.enemies.begin(), game.enemies.end(), [](const auto& e) { return e.kind == EnemyKind::Midboss; }),
                "The disabled interceptor did not leave the remaining road clear");
        const double before = game.bossIntro.flightDistance();
        const float speed = game.bossIntro.flightSpeed();
        game.enemies.clear();
        game.bullets.clear();
        game.sectorTime = SectorDuration;
        game.update(tick, {});
        require(game.screen == Screen::Dialogue && game.scene() == sector &&
                game.enemies.front().kind == EnemyKind::Boss && game.enemies.front().hp == bossFor(sector).phaseHp(1) &&
                game.bossIntro.flightDistance() >= before && std::abs(game.bossIntro.flightSpeed() - speed) < .5f,
                "The second radio encounter rewound flight distance or skipped the stage guardian");
    }
}

} // namespace neon::midboss_tests
