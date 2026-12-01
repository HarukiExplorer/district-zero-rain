#pragma once

#include "TechniqueNames.hpp"

namespace neon {

struct PhaseSeal {
    int taken{}, attempted{};
    bool eligible{};

    void begin() {
        ++attempted;
        eligible = true;
    }

    int finish(int sector, int phase, Difficulty difficulty) {
        if (!eligible) return 0;
        eligible = false;
        ++taken;
        return (sector + phase) * 250 * (2 + int(difficultyIndex(difficulty)));
    }
};

} // namespace neon
