#pragma once

#include "BossHealthBar.hpp"
#include "DistrictBosses.hpp"
#include <algorithm>
#include <stdexcept>

namespace neon::boss_health_tests {

inline void check() {
    constexpr float tick = 1.f / 60.f;
    const auto require = [](bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
    };
    for (int sector = 1; sector <= FinalSector; ++sector) {
        const auto& guardian = bossFor(sector);
        Game game;
        game.startPractice(sector);
        game.bossPhase = 1;
        Enemy boss;
        boss.kind = EnemyKind::Boss;
        boss.origin = boss.pos = {game.fieldWidth * .5f, 98.f};
        boss.radius = 41.f;
        boss.hp = boss.maxHp = guardian.phaseHp(1);
        game.enemies.push_back(boss);

        const auto shoot = [&](int shots) {
            game.shots.insert(game.shots.end(), shots, PlayerShot{game.enemies.front().pos, {}});
            game.update(tick, {});
        };
        const auto eventCount = [&](EventKind kind) {
            return std::count_if(game.events.begin(), game.events.end(),
                                 [kind](const Event& e) { return e.kind == kind; });
        };
        const auto gauge = [&]() {
            return bossHealthBar(game.bossPhase, game.enemies.front().hp, game.enemies.front().maxHp,
                                 game.phaseBreak, game.finale);
        };
        int damage = 0;
        for (int phase = 1; phase <= guardian.phases; ++phase) {
            const int capacity = guardian.phaseHp(phase);
            require(game.bossPhase == phase && game.enemies.front().hp == capacity &&
                    game.enemies.front().maxHp == capacity && gauge().phase == phase && gauge().fill == 1.f,
                    "A guardian phase did not start with a full independent bar");
            shoot(capacity - 1);
            require(game.enemies.front().hp == 1 && game.bossPhase == phase && gauge().fill == 1.f / capacity,
                    "The boss changed phase with health still available on the current bar");
            shoot(8); // Seven simultaneous overflow hits must never reach the next bar.
            damage += capacity;
            if (phase < guardian.phases) {
                require(eventCount(EventKind::BossPhase) == 1 && eventCount(EventKind::BossDown) == 0 &&
                        game.enemies.front().hp == guardian.phaseHp(phase + 1) &&
                        gauge().phase == phase && gauge().fill == 0.f, "A depleted bar was skipped or damaged the next bar");
                Input pause;
                pause.pause = true;
                game.update(tick, pause);
                game.update(.25f, {});
                require(gauge().phase == phase && gauge().fill == 0.f && game.phaseBreak == BossPhaseBreak,
                        "Pausing advanced the bar exchange");
                game.update(tick, pause);
                bool refilling = false, fullWhileShielded = false;
                float last = 0.f;
                while (game.phaseBreak > 0.f) {
                    if (game.phaseBreak > tick * 2.f) shoot(2);
                    else game.update(tick, {});
                    const auto shown = gauge();
                    require(shown.fill >= last && game.enemies.front().hp == guardian.phaseHp(phase + 1),
                            "Hits leaked into the new health bar during the exchange");
                    if (shown.fill > 0.f) require(shown.phase == phase + 1, "Refill used the depleted phase's number");
                    refilling |= shown.fill > 0.f && shown.fill < 1.f;
                    fullWhileShielded |= shown.fill == 1.f && game.phaseBreak > 0.f;
                    last = shown.fill;
                }
                require(refilling && fullWhileShielded, "A new bar did not finish loading before combat resumed");
            } else {
                require(eventCount(EventKind::BossPhase) == 0 && eventCount(EventKind::BossDown) == 1 &&
                        game.enemies.empty() && game.finale > 0.f, "The final bar failed to trigger a single defeat");
                const auto empty = bossHealthBar(phase, 0, capacity, 0.f, game.finale);
                const auto faded = bossHealthBar(phase, 0, capacity, 0.f, BossFinale - .6f);
                require(empty.phase == phase && empty.fill == 0.f && empty.opacity == 1.f && faded.opacity == 0.f,
                        "The last emptied bar did not linger then disappear at the wreck");
            }
        }
        require(damage == guardian.hp, "Rounding the phase bars changed the encounter's total durability");
    }
}

} // namespace neon::boss_health_tests
