#pragma once

#include "PilotPreview.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

inline void checkPilotPreview() {
    using namespace neon;
    PilotPreview preview;
    for (Pilot selected : {Pilot::Nagi, Pilot::Kohaku, Pilot::Shion}) {
        preview.update(selected, 0.f);
        if (preview.flight(false).shots.empty() || preview.flight(true).shots.empty())
            throw std::runtime_error("Changing pilots left the shot comparison blank");
        std::array<float, 2> spread{};
        std::array<bool, 2> hitSideTarget{};
        std::array<bool, 2> wing{};
        for (int tick = 0; tick < 8 * 60; ++tick) {
            preview.update(selected, 1.f / 60.f);
            for (int lane = 0; lane < 2; ++lane) {
                const Game& game = preview.flight(lane != 0);
                if (game.screen != Screen::Playing || game.pilot != selected ||
                    game.player.focused != (lane != 0) || game.enemies.size() != 2 ||
                    !game.bullets.empty() || game.player.lives != 3)
                    throw std::runtime_error("Pilot preview entered combat or displayed the wrong loadout");
                for (const auto& shot : game.shots) {
                    spread[lane] = std::max(spread[lane], std::abs(shot.pos.x - game.player.pos.x));
                    if(shot.fromWing) wing[lane]=true;
                }
                hitSideTarget[lane] |= game.enemies.back().flash > 0.f;
            }
        }
        if(!wing[0] || wing[1])
            throw std::runtime_error("The stored salvo should appear only on the cruise side of the preview");
        if (spread[0] <= spread[1])
            throw std::runtime_error("Normal and focused previews lost their distinct flight paths");
        if (selected == Pilot::Shion && (!hitSideTarget[0] || hitSideTarget[1]))
            throw std::runtime_error("The two seeker previews no longer demonstrate different target priorities");
    }
}
