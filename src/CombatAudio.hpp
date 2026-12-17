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

// Index by audible contact, not by simulation frame. A double hit on the
// same tick should never skip one of the three contact materials.
struct Alternates {
    unsigned index{};
    unsigned next() {
        constexpr std::array<unsigned,12> phrase{0,1,2,1,0,2,0,2,1,0,1,2};
        const auto take = phrase[index];
        index = (index + 1) % phrase.size();
        return take;
    }
};

inline float depth(Vec2 at, Vec2 listener) {
    // Keep the near field dry and strong. Do not make the top edge silent
    // when a pilot hugs the bottom of the playfield.
    return std::clamp((std::hypot(at.x-listener.x,at.y-listener.y) - 52.f) / 500.f,0.f,1.f);
}

enum class Pass { Centre, Left, Right, Overhead, FastLeft, FastRight };
inline Pass passing(float pan, float speed) {
    const bool fast = speed >= 305.f;
    if (pan < -.15f) return fast ? Pass::FastLeft : Pass::Left;
    if (pan >  .15f) return fast ? Pass::FastRight : Pass::Right;
    return fast ? Pass::Overhead : Pass::Centre;
}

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

// Mix the music against the sounds that actually got a voice, never
// against held buttons. Bridge the gap between shots so the score does
// not pulse at the firing rate. Neither envelope gates a gameplay cue.
struct ImpactEnvelope {
    float hold{}, depth{}, presence{};

    void foreground() { presence = .64f; }

    float activity(int effectsLevel) const {
        // 240 ms hold and a smooth 400 ms release.
        const float t = std::clamp(presence / .40f, 0.f, 1.f);
        return t*t*(3.f - 2.f*t) * (effectsLevel / 10.f);
    }

    void trigger(float seconds, float amount) {
        hold = std::max(hold, seconds);
        depth = std::max(depth, amount);
    }

    void advance(float dt) {
        presence = std::max(0.f, presence - dt);
        const float release = std::max(0.f, dt - hold);
        hold = std::max(0.f, hold - dt);
        depth = std::max(0.f, depth - release / .42f);
    }

    float target(bool alert, int effectsLevel) const {
        const float accent = std::max(alert ? .22f : 0.f, .43f * depth);
        return .72f - std::max(.19f * activity(effectsLevel), accent * (effectsLevel / 10.f));
    }
};

} // namespace neon::audio
