#pragma once

#include "BossBarrage.hpp"

#include <array>

namespace neon {

// Each bar opens with ordinary fire. Only its lower half reads this score.
inline constexpr BossSignature guardianTechnique(int sector, int phase, int volley, bool includeEncore=true) {
    using enum BossSignature;
    constexpr std::array spire{RelayEcho, Interference, Backscatter, Doppler};
    constexpr std::array tide{Counterflow, Spillway, Maelstrom, Siphon, Breakwater};
    constexpr std::array core{Seal, RoseWindow, Palimpsest, Quire, Pendulum, Oculus, Rubric, Coda};
    if (phase < 1) return None;
    if(sector==6 && phase<=10)
        return static_cast<BossSignature>(static_cast<int>(Meridian)+phase-1);
    if(includeEncore && volley%2==1) {
        constexpr std::array bars{2,2,2,3,4};
        constexpr std::array replies{BlockToken,WakeShadow,RelayMute,FloodLock,CarbonCopy};
        if(sector>=1 && sector<=int(bars.size()) && phase==bars[sector-1]) return replies[sector-1];
    }
    switch (sector) {
    case 1: {
        constexpr std::array hound{Crossing, GateLatch, RouteSwitch};
        return phase<=int(hound.size()) ? hound[phase-1] : None;
    }
    case 2: {
        constexpr std::array raven{WingDive, ScissorDive, RavenSlip};
        return phase<=int(raven.size()) ? raven[phase-1] : None;
    }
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

inline constexpr std::array<std::array<BossSignature,3>,5> interceptionScore{{
    {BossSignature::TicketPunch, BossSignature::Perforation, BossSignature::FareFold},
    {BossSignature::Tightrope, BossSignature::Slackline, BossSignature::Counterweight},
    {BossSignature::ForkProngs, BossSignature::BeatNote, BossSignature::Overtone},
    {BossSignature::Bobline, BossSignature::Sounding, BossSignature::Mooring},
    {BossSignature::WaxDrip, BossSignature::Signet, BossSignature::WickFlame}
}};

inline constexpr BossSignature midbossTechnique(int sector,int phase) {
    if(sector==6 && phase>=1 && phase<=5)
        return static_cast<BossSignature>(static_cast<int>(BossSignature::SightWire)+phase-1);
    if (sector<1 || sector>int(interceptionScore.size()) || phase<1 || phase>int(interceptionScore.front().size()))
        return BossSignature::None;
    return interceptionScore[sector-1][phase-1];
}

inline constexpr BossSignature encounterTechnique(int sector,int phase,int volley,bool midboss) {
    return midboss ? midbossTechnique(sector,phase) : guardianTechnique(sector,phase,volley);
}

} // namespace neon
