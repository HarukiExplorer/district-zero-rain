#pragma once

#include "Game.hpp"
#include <algorithm>
#include <cmath>

namespace neon {

// Window pixels, using the same coordinate system as Tsukino's sprite commands.
struct FlightRect {
    float x{}, y{}, width{}, height{};
};

struct FlightLayout {
    FlightRect field, left, right, topHud;
    bool sidePanels{};

    float scale() const { return field.height / FieldHeight; }
    float worldWidth() const { return field.height > 0 ? field.width / scale() : 0.f; }
    // During a drawn boss attack the ship, bullets and openings keep their
    // original distances. Fit that whole field inside the current viewport.
    void fitField(float logicalWidth) {
        if(field.height<=0.f || logicalWidth<=0.f || std::abs(worldWidth()-logicalWidth)<.001f) return;
        const float fit=std::min(field.width/logicalWidth,scale());
        const float w=logicalWidth*fit,h=FieldHeight*fit;
        field={field.x+(field.width-w)*.5f,field.y+(field.height-h)*.5f,w,h};
    }
};

inline FlightLayout flightLayout(int windowWidth, int windowHeight) {
    if (windowWidth <= 0 || windowHeight <= 0) return {};
    const float w = static_cast<float>(windowWidth), h = static_cast<float>(windowHeight);
    FlightLayout layout{};
    if (w >= 1.28f * h && windowHeight >= 8) {
        // Four-pixel steps keep the playing field exactly 3:4 at all landscape resolutions.
        const float height = std::max(4.f, std::floor(h * .94f / 4.f) * 4.f);
        const float width = height * .75f;
        const float x = std::floor((w - width) * .5f);
        layout.field = {x, std::floor((h - height) * .5f), width, height};
        layout.left = {0.f, 0.f, x, h};
        layout.right = {x + width, 0.f, w - x - width, h};
        layout.sidePanels = true;
    } else {
        const float strip = std::min(h - 1.f, std::round(h * .085f));
        layout.topHud = {0.f, 0.f, w, strip};
        layout.field = {0.f, strip, w, h - strip};
    }
    return layout;
}

} // namespace neon
