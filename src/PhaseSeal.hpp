#pragma once

#include "TechniqueNames.hpp"
#include <bitset>

namespace neon {

struct PhaseSeal {
    int taken{}, attempted{}, newDecodes{};
    std::bitset<64> decoded; // Order in the current flight, independent of personal bests.
    bool eligible{};
    int interception{}; // The first drone shot down on this health bar.

    void begin() {
        ++attempted;
        eligible = true;
        interception = 0;
    }

    int finish(int sector, int phase, Difficulty difficulty) {
        if (!eligible) return 0;
        eligible = false;
        if(attempted>0 && attempted<=int(decoded.size())) decoded.set(attempted-1);
        ++taken;
        return (sector + phase) * 250 * (2 + int(difficultyIndex(difficulty)));
    }
};

} // namespace neon
