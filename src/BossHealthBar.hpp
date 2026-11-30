#pragma once

#include "Game.hpp"
#include <algorithm>

namespace neon {

struct BossHealthBar {
    int phase;
    float fill, opacity;
};

inline BossHealthBar bossHealthBar(int phase, int hp, int capacity, float shieldLeft, float finaleLeft) {
    if (finaleLeft > 0.f) {
        const float age = BossFinale - finaleLeft;
        return {phase, 0.f, std::clamp((.52f - age) / .22f, 0.f, 1.f)};
    }
    const float health = static_cast<float>(hp) / std::max(capacity, 1);
    if (phase > 1 && shieldLeft > 0.f) {
        const float age = BossPhaseBreak - shieldLeft;
        constexpr float emptyHold = .24f, fullHold = .14f;
        if (age < emptyHold) return {phase - 1, 0.f, 1.f};
        const float t = std::clamp((age - emptyHold) / (BossPhaseBreak - emptyHold - fullHold), 0.f, 1.f);
        return {phase, health * t * t * (3.f - 2.f * t), 1.f};
    }
    return {phase, health, 1.f};
}

} // namespace neon
