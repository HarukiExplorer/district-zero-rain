#pragma once

#include "Game.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace neon::audio {

// The hangar demonstrates the full sequence. In combat, a single target
// gets the resolution at its actual strike time, without phantom echoes.
inline int bombBeat(const Event& event) {
    return event.lastBombWave ? 2 : std::clamp(event.value, 0, 2);
}

// Stroke zero is the ignition. A new focus mode or a real gap in audible
// fire seats the next round. The following four strokes each occur three
// times in the running phrase, without doubling at the wrap.
struct GunCycle {
    std::size_t gun{};
    unsigned index{};
    float idle{};

    void advance(float dt) { idle = std::max(0.f, idle - dt); }

    unsigned fire(std::size_t selected) {
        constexpr std::array<unsigned,12> strokes{1,2,3,4,2,1,4,3,1,4,2,3};
        const bool ignition = !idle || selected != gun;
        gun = selected;
        idle = .235f;
        if (ignition) {
            index = 0;
            return 0;
        }
        const auto stroke = strokes[index];
        index = (index + 1) % strokes.size();
        return stroke;
    }
};

// Threats come from a position on the field. A near miss is the exception:
// the side of the cockpit it passes matters even at the edge of the field.
inline float pan(const Event& event, float width, Pilot pilot) {
    const float x = width > 0.f ? std::clamp(2.f * event.pos.x / width - 1.f, -1.f, 1.f) : 0.f;
    using enum EventKind;
    switch (event.kind) {
    case Graze: return .62f * std::cos(event.impactAngle);
    case PlayerShot:
    case WingVolley: return .18f * x;
    case EnemyShot:
    case BatteryShot:
    case StellarShot:
    case CounterShot: return .54f * x;
    case ShotImpact:
    case ShieldDeflect:
    case ValveHit:
    case Destroy:
    case RelayCut: return .44f * x;
    case BombStrike: return pilot == Pilot::Shion ? .48f * x : 0.f;
    default: return 0.f;
    }
}

// Only an audible impact opens a pocket in the score. Do not extend the
// gameplay alert gate: the next warning must still be heard over the tail.
struct ImpactEnvelope {
    float hold{}, depth{};

    void trigger(float seconds, float amount) {
        hold = std::max(hold, seconds);
        depth = std::max(depth, amount);
    }

    void advance(float dt) {
        const float release = std::max(0.f, dt - hold);
        hold = std::max(0.f, hold - dt);
        depth = std::max(0.f, depth - release / .42f);
    }

    float target(bool alert, int effectsLevel) const {
        const float dip = std::max(alert ? .18f : 0.f, .39f * depth);
        return .72f - dip * (effectsLevel / 10.f);
    }
};

} // namespace neon::audio
