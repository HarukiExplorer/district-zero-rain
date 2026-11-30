#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace neon {

enum class Difficulty { Easy, Normal, Hard, Savage, Ultimate };

inline constexpr std::array allDifficulties{
    Difficulty::Easy, Difficulty::Normal, Difficulty::Hard, Difficulty::Savage, Difficulty::Ultimate
};

inline constexpr std::size_t difficultyIndex(Difficulty difficulty) {
    return static_cast<std::size_t>(difficulty);
}

inline constexpr std::string_view difficultyName(Difficulty difficulty) {
    constexpr std::array<std::string_view, 5> names{"Easy", "Normal", "Hard", "Savage", "Ultimate"};
    return names[difficultyIndex(difficulty)];
}

struct DifficultyTuning {
    float rayCount, bulletSpeed, volleyInterval, gateWidth, warningTime, gateWarningTime;
};

inline constexpr DifficultyTuning difficultyTuning(Difficulty difficulty) {
    constexpr std::array<DifficultyTuning, 5> settings{{
        {0.74f, 0.80f, 1.22f, 1.24f, 1.15f, 1.15f},
        {1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f},
        {1.10f, 1.08f, 0.94f, 0.97f, 0.96f, 0.99f},
        {1.20f, 1.16f, 0.88f, 0.94f, 0.92f, 0.98f},
        {1.31f, 1.25f, 0.82f, 0.91f, 0.88f, 0.97f}
    }};
    return settings[difficultyIndex(difficulty)];
}

} // namespace neon
