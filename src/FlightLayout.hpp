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

// Logical playfield coordinates. Fix the brass tally to the opening at
// capture time. It must not chase a pilot who moves during the exposure.
// Leave room for the focus ring and the row of wing lamps above the hull.
inline Vec2 orderTagAnchor(Vec2 gap,Vec2 captured,float width) {
    constexpr float edge=15.f,clear=42.f;
    const float maxX=std::max(edge,width-edge);
    const Vec2 above{std::clamp(gap.x,edge,maxX),gap.y<32.f?gap.y+21.f:gap.y-21.f};
    if(std::abs(above.x-captured.x)>=clear || std::abs(above.y-captured.y)>=36.f) return above;
    const float left=std::min(gap.x,captured.x)-clear;
    const float right=std::max(gap.x,captured.x)+clear;
    const bool useLeft=right>maxX || (gap.x<captured.x && left>=edge);
    return {std::clamp(useLeft?left:right,edge,maxX),gap.y};
}

// Drive the route strip with the formation clock. Scenery, music and the
// flight timer keep running during the interception. A direct practice run
// visits just one stop, even as its defeated opponent flies out of view.
struct RouteDial {
    enum Stop { Outbound, Intercept, Inbound, Guardian };
    float progress,interception;
    Stop stop;
    bool fromRoad;
};

inline RouteDial routeDial(const Game& g) {
    const float mid=g.interceptionTime()/g.roadDuration();
    if(g.practicePlan.interceptor()) return {mid,mid,RouteDial::Intercept,false};
    if(g.practicePlan.direct()) return {1.f,mid,RouteDial::Guardian,false};
    const float t=std::clamp(g.sectorTime/g.roadDuration(),0.f,1.f);
    const auto stop=t>=1.f?RouteDial::Guardian:g.midbossCleared()?RouteDial::Inbound:
                    t>=mid?RouteDial::Intercept:RouteDial::Outbound;
    return {t,mid,stop,true};
}

// Window pixels, using the same coordinate system as Tsukino's sprite commands.
struct FlightRect {
    float x{}, y{}, width{}, height{};
};

struct FlightLayout {
    FlightRect field, left, right, topHud;
    bool sidePanels{};

    // A dedicated twenty-unit rail above the field. Its lower edge stays
    // exactly on the playfield border, including during a resize.
    static constexpr float RailHeight=20.f;
    FlightRect encounterRail() const {
        const float unit=std::min(scale(),sidePanels ? field.y/RailHeight : topHud.height/54.f);
        const float w=FieldWidth*unit,h=RailHeight*unit;
        return {field.x+(field.width-w)*.5f,field.y-h,w,h};
    }
    // Reclaim a strip of the upper letterbox on a tall monitor. The
    // field is fixed before this decision, including across resizes.
    bool hasRouteShelf() const {
        return !sidePanels && topHud.height>0.f && topHud.y>=topHud.height;
    }
    FlightRect compactStatus(bool encounter) const {
        auto status=topHud;
        if(hasRouteShelf()) status.y-=topHud.height;
        else if(!sidePanels && encounter) status.height=std::max(0.f,encounterRail().y-status.y);
        return status;
    }
    FlightRect routeShelf(bool encounter) const {
        if(!hasRouteShelf()) return {};
        auto shelf=topHud;
        if(encounter) shelf.height=encounterRail().y-shelf.y;
        return shelf;
    }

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
