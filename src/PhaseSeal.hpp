#pragma once

#include "TechniqueNames.hpp"

namespace neon {

struct PhaseSeal {
    int taken{}, attempted{};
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
        ++taken;
        return (sector + phase) * 250 * (2 + int(difficultyIndex(difficulty)));
    }
};

} // namespace neon
