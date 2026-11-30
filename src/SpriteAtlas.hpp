#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace neon::art {

// One texture keeps the entire bullet field, rain and geometric HUD in a single batch.
enum Tile { Solid, Disc, Ring, Halo, FadeX, FadeY, Needle, Gem,
            Scout, Lancer, Relay, Fighter, Crown, Chev, Trail, Rim, Count };
constexpr int Cell = 96;
constexpr int Columns = 8;
constexpr int Rows = 2;
constexpr float RimRadius = .94f;
static_assert(Count <= Rows * Columns);
struct Point { float x, y; };

inline bool inside(float x, float y, std::initializer_list<Point> vertices) {
    bool result = false;
    auto previous = *(vertices.end() - 1);
    for (const auto current : vertices) {
        if ((previous.y > y) != (current.y > y) &&
            x < (current.x - previous.x) * (y - previous.y) / (current.y - previous.y) + previous.x) {
            result = !result;
        }
        previous = current;
    }
    return result;
}

inline std::uint32_t craft(Tile tile, float x, float y) {
    // Half-hulls mirrored about their keel, painted from silhouette to navigation lights.
    x = std::abs(x);
    unsigned color = 0;
    const auto panel = [&](unsigned ink, std::initializer_list<Point> points) {
        if (inside(x, y, points)) color = (ink << 8) | 255;
    };
    if (tile == Scout) {
        panel(0x142733, {{0,-.69f},{.32f,-.55f},{.72f,-.86f},{.95f,-.42f},{.75f,.26f},{.38f,.38f},{0,.92f}});
        panel(0x6e92a1, {{.17f,-.20f},{.72f,-.80f},{.86f,-.43f},{.61f,.13f},{.30f,.25f}});
        panel(0xbde2e3, {{.28f,-.16f},{.72f,-.72f},{.73f,-.55f},{.47f,-.12f}});
        panel(0x32404f, {{0,-.66f},{.27f,-.37f},{.28f,.24f},{0,.80f}});
        panel(0xff778b, {{0,-.32f},{.16f,-.20f},{.11f,.23f},{0,.41f}});
        panel(0xffcdb2, {{.63f,.03f},{.76f,-.17f},{.71f,.06f},{.51f,.25f}});
    } else if (tile == Lancer) {
        panel(0x1c263d, {{0,-.83f},{.13f,-.73f},{.31f,-.15f},{.75f,-.61f},{.92f,-.55f},{.62f,.32f},{.20f,.43f},{0,.95f}});
        panel(0x9fa4c9, {{.17f,.09f},{.76f,-.54f},{.79f,-.38f},{.53f,.22f},{.25f,.39f}});
        panel(0x515d85, {{0,-.74f},{.16f,-.42f},{.19f,.30f},{0,.80f}});
        panel(0xe89aef, {{0,-.39f},{.10f,-.18f},{.09f,.24f},{0,.47f}});
        panel(0xffe1ae, {{.51f,.02f},{.72f,-.31f},{.60f,.03f},{.42f,.23f}});
    } else if (tile == Relay || tile == Crown) {
        panel(0x233340, {{0,-.76f},{.34f,-.64f},{.53f,-.60f},{.84f,-.34f},{.94f,.36f},{.73f,.57f},{.46f,.22f},{.24f,.62f},{0,.79f}});
        panel(0x768c97, {{.28f,-.43f},{.56f,-.52f},{.78f,-.29f},{.81f,.15f},{.63f,.30f},{.44f,.06f}});
        panel(0xc8b8ac, {{.47f,-.39f},{.62f,-.40f},{.72f,-.22f},{.54f,-.21f}});
        panel(0xdb735a, {{.55f,-.12f},{.76f,-.02f},{.77f,.13f},{.58f,.02f}});
        panel(0x455a6c, {{0,-.68f},{.29f,-.42f},{.35f,.15f},{.14f,.52f},{0,.68f}});
        panel(0xfd805b, {{0,-.30f},{.18f,-.14f},{.15f,.19f},{0,.38f}});
        panel(0xffefd5, {{0,-.18f},{.09f,-.03f},{0,.14f}});
    } else {
        panel(0x386f84, {{0,-.97f},{.19f,-.44f},{.30f,-.14f},{.88f,.47f},{.92f,.70f},{.38f,.52f},{.18f,.85f},{0,.65f}});
        panel(0xb3e5e2, {{0,-.91f},{.13f,-.40f},{.15f,.44f},{0,.58f}});
        panel(0x8fb5ca, {{.23f,-.12f},{.80f,.47f},{.81f,.56f},{.32f,.34f}});
        panel(0x06d9db, {{0,-.39f},{.08f,-.20f},{.07f,.16f},{0,.25f}});
        panel(0xff715c, {{.45f,.18f},{.66f,.38f},{.51f,.36f}});
    }
    return color;
}

inline std::vector<std::uint8_t> pixels() {
    constexpr int width = Cell * Columns;
    std::vector<std::uint8_t> out(width * Cell * Rows * 4, 0);
    for (int tileId = 0; tileId < Count; ++tileId) {
        const auto tile = static_cast<Tile>(tileId);
        for (int py = 0; py < Cell; ++py) for (int px = 0; px < Cell; ++px) {
            const float x = (px + .5f) * 2 / Cell - 1, y = (py + .5f) * 2 / Cell - 1;
            const float r = std::sqrt(x*x + y*y);
            const auto edge = [](float distance) { return std::clamp(distance * (Cell*.5f) + .5f, 0.f, 1.f); };
            float alpha = 1.f;
            unsigned rgb = 0xffffff;
            switch (tile) {
            case Disc: alpha = edge(.94f - r); break;
            case Ring: alpha = edge(.94f - r) * edge(r - .80f); break;
            case Rim: alpha = edge(.013f - std::abs(r-RimRadius)); break;
            case Halo: alpha = std::pow(std::max(0.f, 1.f - r*r), 3.4f); break;
            case FadeX: alpha = (1.f - x)*.5f; break;
            case FadeY: alpha = (1.f - y)*.5f; break;
            case Needle: alpha = edge(1.f - std::sqrt(x*x + y*y)); break;
            case Gem: alpha = edge(.97f - std::abs(x) - std::abs(y)); break;
            case Trail: alpha = edge(1.f - std::abs(x) - std::max(0.f, -y)*.7f) * (.5f + y*.5f); break;
            case Chev: alpha = inside(x,y,{{-.9f,-.65f},{0,-.08f},{.9f,-.65f},{.9f,-.16f},{0,.55f},{-.9f,-.16f}}) ? 1.f : 0.f; break;
            case Scout: case Lancer: case Relay: case Fighter: case Crown: {
                const unsigned rgba = craft(tile,x,y);
                rgb = rgba >> 8; alpha = (rgba & 255)/255.f; break;
            }
            default: break;
            }
            const int i = ((py + tileId/Columns*Cell)*width + px + tileId%Columns*Cell)*4;
            out[i] = static_cast<std::uint8_t>(rgb >> 16);
            out[i+1] = static_cast<std::uint8_t>(rgb >> 8);
            out[i+2] = static_cast<std::uint8_t>(rgb);
            out[i+3] = static_cast<std::uint8_t>(alpha * 255.f + .5f);
        }
    }
    return out;
}
} // namespace neon::art
