#pragma once

#include "Difficulty.hpp"
#include <array>
#include <string_view>

namespace neon {

inline constexpr std::string_view phaseTitle(int sector, int phase) {
    constexpr std::array<std::array<std::string_view, 3>, 5> names{{
        {"閉鎖踏切"}, {"架線渡り", "双翼折返し"}, {"三局呼応", "折返信号"}, {"岸壁放流", "逆潮水門"},
        {"二筆照合", "薔薇窓", "最後の署名"}
    }};
    if (sector < 1 || sector > int(names.size()) || phase < 1 || phase > 3) return {};
    return names[sector - 1][phase - 1];
}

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
