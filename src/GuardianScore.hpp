#pragma once

#include "BossBarrage.hpp"

namespace neon {

inline BossSignature guardianTechnique(int sector, int phase, int volley) {
    using enum BossSignature;
    if (sector == 1)
        return volley==1 || volley%6==4 ? Crossing : None;
    if (sector == 2)
        return volley%6==1 ? WingDive : None;
    const int slot = volley % 12;
    if (sector == 3) {
        // One call introduces the receiver. Later calls alternate waiting in
        // the carrier gap and leaving the place the scanner was aiming at.
        if (slot == (phase == 1 ? 1 : 5)) return RelayEcho;
        if (slot == (phase == 1 ? 7 : 1) || (phase == 2 && slot == 9)) return Backscatter;
        if (slot == 4 || (phase == 1 && slot == 10)) return Interference;
        return None;
    }
    if (sector==4) {
        // The pump vents its last fountain, exposes the feeding valve, then winds a vortex.
        if (slot==(phase==1 ? 1 : 5)) return Counterflow;
        if (slot==(phase==1 ? 4 : 9)) return Spillway;
        if (slot==(phase==1 ? 5 : 10) || (phase==2 && slot==1)) return Maelstrom;
        return None;
    }
    if (sector == 5) {
        if (phase == 1) return slot == 1 || slot == 7 ? Seal : None;
        if (slot == 5) return Seal;
        if (phase == 2) return slot == 1 || slot == 8 ? RoseWindow : None;
        if (slot == 1 || slot == 7) return Palimpsest;
        if (slot == 10) return RoseWindow;
    }
    return None;
}

} // namespace neon
