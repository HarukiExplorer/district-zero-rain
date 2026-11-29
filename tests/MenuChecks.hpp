#pragma once

#include "Menu.hpp"
#include "FlightLayout.hpp"
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

inline void checkMenuGeometry() {
    using namespace neon;
    using Command = MenuCommand;
    static_assert(cyclePilot(Pilot::Nagi, -1) == Pilot::Shion && cyclePilot(Pilot::Shion, 1) == Pilot::Nagi);
    const std::array sizes{std::pair{1280,720}, std::pair{540,720}, std::pair{1920,800}, std::pair{1024,768}};
    for (const auto& [w, h] : sizes) {
        const auto flight = flightLayout(w, h);
        const auto field = flight.field;
        if (field.width <= 0 || field.height <= 0 || field.x < 0 || field.y < 0 ||
            field.x + field.width > w || field.y + field.height > h ||
            std::abs(flight.worldWidth() * flight.scale() - field.width) > .01f)
            throw std::runtime_error("Flight simulation and viewport dimensions disagree");
        if (w > h) {
            if (!flight.sidePanels || flight.left.width != field.x || flight.right.x != field.x + field.width ||
                std::abs(flight.left.width - flight.right.width) > 1.f ||
                std::abs(flight.worldWidth() - FieldHeight * .75f) > .01f)
                throw std::runtime_error("Flight panels encroach on the portrait playfield");
        } else if (flight.sidePanels || field.width != w || flight.topHud.height < 1 ||
                   flight.topHud.height != field.y || field.y + field.height != h) {
            throw std::runtime_error("Compact status strip overlaps the flight area");
        }
        const auto base = menuViewport(w, h);
        const auto select = practiceViewport(w, h);
        const auto pause = pauseViewport(w, h);
        const auto hit = [=](Screen screen, const MenuViewport& view, const MenuButton& button, bool practice = false) {
            const int x = std::lround(view.x + (button.x + .5f * button.width) * view.scale);
            const int y = std::lround(view.y + (button.y + .5f * button.height) * view.scale);
            if (x < 0 || x >= w || y < 0 || y >= h) throw std::runtime_error("Menu button outside the screen");
            return menuAt(screen, x, y, w, h, practice);
        };
        if (hit(Screen::Title, select, LaunchButton) != Command::Launch ||
            hit(Screen::Title, select, PracticeButton) != Command::OpenPractice ||
            hit(Screen::Title, select, PilotButton) != Command::NextPilot ||
            hit(Screen::Title, select, PreviousSectorButton) != Command::PreviousSector ||
            hit(Screen::Title, select, NextSectorButton) != Command::NextSector)
            throw std::runtime_error("Title activities share an input target");
        for (int i = 1; i <= FinalSector; ++i) {
            if (practiceStageFor(hit(Screen::PracticeSelect, select, practiceRow(i))) != i)
                throw std::runtime_error("Practice selection opened a different sector");
        }
        if (hit(Screen::PracticeSelect, select, PracticeBackButton) != Command::ReturnToTitle ||
            hit(Screen::PracticeClear, select, RetryButton) != Command::Launch ||
            hit(Screen::PracticeClear, select, ResultReturnButton) != Command::ReturnToTitle ||
            hit(Screen::GameOver, select, RetryButton, true) != Command::Launch ||
            hit(Screen::GameOver, select, ResultReturnButton, true) != Command::ReturnToTitle ||
            hit(Screen::GameOver, base, RetryButton) != Command::Launch)
            throw std::runtime_error("Practice retry or back is unreachable");
        if (hit(Screen::Paused, pause, MusicDownButton) != Command::MusicDown ||
            hit(Screen::Paused, pause, MusicUpButton) != Command::MusicUp ||
            hit(Screen::Paused, pause, EffectsDownButton) != Command::EffectsDown ||
            hit(Screen::Paused, pause, EffectsUpButton) != Command::EffectsUp ||
            hit(Screen::Paused, pause, ResumeButton) != Command::Resume ||
            hit(Screen::Paused, pause, PauseReturnButton) != Command::ReturnToTitle)
            throw std::runtime_error("Pause menu has an unreachable action");
        if (hit(Screen::Playing, pause, MusicDownButton) != Command::None ||
            hit(Screen::Dialogue, base, LaunchButton) != Command::None ||
            menuAt(Screen::PracticeSelect, 0, 0, w, h) != Command::None ||
            menuAt(Screen::Title, 69, 540, 0, h) != Command::None)
            throw std::runtime_error("Inactive menu accepted a click");
    }
}
