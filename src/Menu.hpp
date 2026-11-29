#pragma once

#include "Game.hpp"
#include <algorithm>

namespace neon {
enum class MenuCommand { None, Launch, Resume, ReturnToTitle, PreviousSector, NextSector };

struct MenuButton {
    float x, y, width, height;
    bool contains(float px, float py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
};

inline constexpr MenuButton LaunchButton{69, 540, 310, 57};
inline constexpr MenuButton PreviousSectorButton{398, 540, 46, 57};
inline constexpr MenuButton NextSectorButton{676, 540, 46, 57};
inline constexpr MenuButton RetryButton{74, 587, 262, 51};
inline constexpr MenuButton ResumeButton{495, 380, 264, 38};
inline constexpr MenuButton PauseReturnButton{495, 424, 264, 38};
inline constexpr MenuButton ResultReturnButton{68, 657, 182, 40};

inline MenuCommand menuAt(Screen screen, int px, int py, int width, int height) {
    if (width <= 0 || height <= 0 || screen == Screen::Playing) return MenuCommand::None;
    const float scale = std::min(width / 1280.f, height / 720.f);
    const float x = (px - (width - 1280.f * scale) * .5f) / scale;
    const float y = (py - (height - 720.f * scale) * .5f) / scale;
    if (screen == Screen::Title) {
        if (LaunchButton.contains(x, y)) return MenuCommand::Launch;
        if (PreviousSectorButton.contains(x, y)) return MenuCommand::PreviousSector;
        if (NextSectorButton.contains(x, y)) return MenuCommand::NextSector;
    }
    if (screen == Screen::Paused) {
        if (ResumeButton.contains(x, y)) return MenuCommand::Resume;
        if (PauseReturnButton.contains(x, y)) return MenuCommand::ReturnToTitle;
    }
    if (screen == Screen::GameOver || screen == Screen::Victory) {
        if (RetryButton.contains(x, y)) return MenuCommand::Launch;
        if (ResultReturnButton.contains(x, y)) return MenuCommand::ReturnToTitle;
    }
    return MenuCommand::None;
}
} // namespace neon
