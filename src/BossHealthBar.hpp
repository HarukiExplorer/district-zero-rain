#pragma once

#include "Game.hpp"
#include <algorithm>
#include <cmath>

namespace neon {

struct BossHealthBar {
    int phase;
    float fill, opacity;
};

inline BossHealthBar bossHealthBar(int phase, int hp, int capacity, float shieldLeft, float finaleLeft,
                                   int firstBar = 1) {
    if (finaleLeft > 0.f) {
        const float age = BossFinale - finaleLeft;
        return {phase, 0.f, std::clamp((.52f - age) / .22f, 0.f, 1.f)};
    }
    const float health = static_cast<float>(hp) / std::max(capacity, 1);
    if (phase > firstBar && shieldLeft > 0.f) {
        const float age = BossPhaseBreak - shieldLeft;
        constexpr float emptyHold = .24f, fullHold = .14f;
        if (age < emptyHold) return {phase - 1, 0.f, 1.f};
        const float t = std::clamp((age - emptyHold) / (BossPhaseBreak - emptyHold - fullHold), 0.f, 1.f);
        return {phase, health * t * t * (3.f - 2.f * t), 1.f};
    }
    return {phase, health, 1.f};
}

// The hard-edged gauge never lags behind a technique trigger. Only the slim
// strip left on the empty track decays, on the same clock as the encounter.
struct BossDamageTrace {
    EnemyKind target{};
    int phase{};
    float lastTime{}, lastFill{}, scar{};

    float update(EnemyKind kind, int bar, float fill, float elapsed, bool protectedHull) {
        const float dt = elapsed - lastTime;
        if (kind != target || bar != phase || protectedHull || dt < 0.f || dt > .5f || fill > lastFill)
            scar = 0.f;
        else {
            scar = std::min(.16f, scar * std::exp(-3.1f * dt) + (lastFill - fill));
            if (scar < .0005f) scar = 0.f;
        }
        target = kind;
        phase = bar;
        lastFill = fill;
        lastTime = elapsed;
        return scar;
    }
};

} // namespace neon
