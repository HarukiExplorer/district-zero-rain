#pragma once
#include "ReentryChecks.hpp"

#include "BossHealthBar.hpp"
#include "DistrictBosses.hpp"
#include "GuardianScore.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace neon::boss_health_tests {

inline void checkRepertoireAtFullPower() {
    constexpr float tick = 1.f / 60.f;
    for (int sector = 1; sector <= FinalSector; ++sector) {
        const int bars=bossFor(sector).phases;
        Game game;
        game.setFieldWidth(480.f);
        Input open, district, confirm, fire;
        open.menu.openPractice = true;
        district.menu.practiceStart = PracticeStart::Guardian;
        district.menu.practiceStage = sector;
        confirm.start = true;
        fire.focus = fire.fire = true;
        for (const Input& command : {open, district, confirm, Input{}, confirm})
            game.update(tick, command);
        game.player.power = MaxPower;
        const int deadline=40*bars;
        game.player.invulnerable = float(deadline);
        std::vector<bool> fired(bars);
        for (int frame = 0; frame < deadline * 60 && game.screen == Screen::Playing; ++frame) {
            // Give the focused lance a direct line on every shot, even as the guardian drifts.
            if (!game.bossIntro.active() && !game.enemies.empty())
                game.player.pos = {game.enemies.front().pos.x, 135.f};
            game.update(tick, fire);
            for (const auto& e : game.events) {
                if (e.kind != EventKind::EnemyShot || e.enemyAttack != EnemyAttack::Signature) continue;
                const auto& plan=game.bossDischarge.attack.signature;
                if (e.signature==guardianTechnique(sector,game.bossPhase,0) && e.beat+1==plan.beats)
                    fired.at(game.bossPhase-1)=true;
            }
        }
        if (game.screen != Screen::PracticeClear || std::find(fired.begin(),fired.end(),false)!=fired.end())
            throw std::runtime_error("Sustained maximum-power fire skipped a late guardian technique");
    }
}

inline void check() {
    checkRepertoireAtFullPower();
    constexpr float tick = 1.f / 60.f;
    const auto require = [](bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
    };
    // A direct practice entry has no preceding bar to display or refill.
    for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true}) {
        const auto& guardian=mid?midbossFor(sector):bossFor(sector);
        for(int bar=1;bar<=guardian.phases;++bar) {
            const int hp=guardian.phaseHp(bar);
            for(float guard : {1.9f, 1.4f, .72f, .12f, 0.f}) {
                const auto entry=bossHealthBar(bar,hp,hp,guard,0.f,bar);
                require(entry.phase==bar && entry.fill==1.f, "Practice showed a phantom previous HP bar");
            }
        }
    }

    BossDamageTrace trace;
    constexpr auto boss = EnemyKind::Boss;
    require(trace.update(boss,1,1.f,0.f,false)==0.f, "Damage on arrival");
    const float hit=trace.update(boss,1,.90f,tick,false);
    require(hit>.099f && hit<.101f && trace.update(boss,1,.90f,tick,false)==hit,
            "The damage strip drifted during pause");
    auto slow = trace;
    for(int i=2;i<=13;++i) trace.update(boss,1,.90f,i*tick,false);
    require(trace.scar<hit && trace.scar>0.f &&
            std::abs(slow.update(boss,1,.90f,13*tick,false)-trace.scar)<.00001f,
            "Damage feedback depended on render cadence");
    require(trace.update(boss,1,.70f,14*tick,false)<=.16f &&
            trace.update(boss,1,.70f,15*tick,true)==0.f, "Shield inherited an old impact");
    trace.update(boss,1,.63f,16*tick,false);
    require(trace.update(boss,2,.5f,17*tick,false)==0.f &&
            trace.update(EnemyKind::Midboss,2,.4f,18*tick,false)==0.f,
            "HP damage bled into a new bar or a different guardian");
    trace.update(EnemyKind::Midboss,2,.38f,19*tick,false);
    require(trace.update(EnemyKind::Midboss,2,.3f,tick,false)==0.f, "Practice rewind kept future damage");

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
                reentry_tests::finishCountdown(game);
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
