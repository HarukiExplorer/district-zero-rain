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

// The punch strip follows the bar under the glass. During the short hold
// on zero HP the simulation has already opened the next challenge.
struct SealStrip {
    int first{}, count{}, bar{}, potential{};
    bool open{};

    PhaseSeal::Mark stamp(const PhaseSeal& seals,int slot) const {
        if(slot<1 || slot>bar || (slot==bar && open)) return PhaseSeal::Mark::Blank;
        return seals.mark(first+slot-1);
    }
};

inline SealStrip sealStrip(const Game& g) {
    const bool mid=g.midbossPhase>0;
    const int phase=mid?g.midbossPhase:g.bossPhase;
    if(phase<=0 || g.drillIndex>=0) return {};
    const int count=(mid?midbossFor(g.sector):bossFor(g.sector)).phases;
    const int bar=bossHealthBar(phase,0,1,g.phaseBreak,g.finale,g.practicePlan.firstBar).phase;
    const bool open=bar==phase && g.phaseSeal.eligible;
    return {g.stationBar(g.sector,mid,1),count,bar,PhaseSeal::reward(g.sector,bar,g.difficulty),open};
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
