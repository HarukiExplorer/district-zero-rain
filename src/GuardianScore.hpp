#pragma once

#include "BossBarrage.hpp"

#include <array>

namespace neon {

// Each bar opens with ordinary fire. Only its lower half reads this score.
inline constexpr BossSignature guardianTechnique(int sector, int phase, int volley) {
    using enum BossSignature;
    constexpr std::array spire{RelayEcho, Interference, Backscatter, Doppler};
    constexpr std::array tide{Counterflow, Spillway, Maelstrom, Siphon, Breakwater};
    constexpr std::array core{Seal, RoseWindow, Palimpsest, Quire, Pendulum, Oculus, Rubric, Coda};
    if (phase < 1) return None;
    switch (sector) {
    case 1: return phase == 1 ? Crossing : None;
    case 2: return phase == 1 ? WingDive : phase == 2 ? ScissorDive : None;
    case 3:
        if (phase == 4 && volley % 2 == 1) return PhaseKey;
        return phase <= static_cast<int>(spire.size()) ? spire[phase-1] : None;
    case 4:
        if (phase == 2 && volley % 2 == 1) return ValveWake;
        return phase <= static_cast<int>(tide.size()) ? tide[phase-1] : None;
    case 5:
        return phase <= static_cast<int>(core.size()) ? core[phase-1] : None;
    default: return None;
    }
}

} // namespace neon
