#pragma once

#include "Game.hpp"
#include <algorithm>
#include <cmath>

namespace neon {

// A practice run can begin halfway down the street with the scoring
// clock still at zero. Only open the cockpit at the actual launch site.
inline float launchCanopyProgress(const Game& game) {
    if (game.sector != 1 || game.training.testing()) return 1.f;
    return std::clamp(game.sceneryTime() / .57f, 0.f, 1.f);
}

// Window pixels, using the same coordinate system as Tsukino's sprite commands.
struct FlightRect {
    float x{}, y{}, width{}, height{};
};

struct FlightLayout {
    FlightRect field, left, right, topHud;
    bool sidePanels{};

    float scale() const { return field.height / FieldHeight; }
    float worldWidth() const { return field.height > 0 ? field.width / scale() : 0.f; }
};

inline FlightLayout flightLayout(int windowWidth, int windowHeight) {
    if (windowWidth <= 0 || windowHeight <= 0) return {};
    const float w = static_cast<float>(windowWidth), h = static_cast<float>(windowHeight);
    FlightLayout layout{};
    constexpr float panelAspect = 1.28f;
    constexpr float standardAspect = 16.f / 9.f;
    const float aspect = w / h;
    const float strip = std::min({h - 1.f, std::round(h * .085f), std::round(w * 54.f / 480.f)});
    // As the side panels gain room, ease the field back to the original 16:9
    // composition. Crossing the HUD breakpoint should not make the ship jump.
    const float spread = std::clamp((aspect - panelAspect) / (standardAspect - panelAspect), 0.f, 1.f);
    const float top = (1.f - spread) * strip;
    const float available = std::min(w * (FieldHeight / FieldWidth), std::lerp(h - strip, h * .94f, spread));
    const float height = available >= 4.f ? std::floor(available / 4.f) * 4.f : available;
    const float width = height * (FieldWidth / FieldHeight);
    const float x = std::floor((w - width) * .5f);
    const float y = std::floor((h - height + top) * .5f);
    layout.field = {x, y, width, height};
    if (aspect >= panelAspect) {
        layout.left = {0.f, 0.f, x, h};
        layout.right = {x + width, 0.f, w - x - width, h};
        layout.sidePanels = true;
    } else {
        layout.topHud = {x, y - strip, width, strip};
    }
    return layout;
}

} // namespace neon
