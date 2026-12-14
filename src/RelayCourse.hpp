#pragma once

#include "BossBarrage.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

namespace neon {

// The two curved approaches exchange sides. The last section descends
// vertically one graze away from each inlay. The lane, charge and outgoing
// round use this same curve, including the vertical tangent at arrival.
struct RelayCourse {
    static constexpr float LaunchY=239.f, SettleY=447.f, GateY=535.f;
    static constexpr float Inbound=.96f, Beat=.25f, Travel=1.f;
    static constexpr float Radius=4.5f, Offset=15.f, HalfWidth=6.f;
    static constexpr int Run=10;
    static constexpr float Rest=1.76f, Salute=1.3f;
    struct Bank {
        bool returned{},cleared{};
        float rebuild{};
    };
    std::array<Bank,3> banks{};
    bool started{},grazed{};
    float closing{},direct{};
    int pulses{},rounds{};

    static int index(std::uint32_t id) { return static_cast<int>(id)-1; }
    static int hand(int i) { return i==1 ? -1 : 1; }
    static float mount(int i,float width) { return width*.5f-hand(i)*(width*.5f-40.f); }
    static float lane(int i,float width) { return width*(i==0?.50f:i==1?.43f:.57f); }
    static BarragePath path(int i,float width) {
        const float start=mount(i,width);
        const float dx=lane(i,width)+hand(i)*Offset-start;
        return {{start,LaunchY},{2*dx/Travel,(SettleY-LaunchY)/Travel},
                {-2*dx/(Travel*Travel),0.f},Travel,BulletKind::Orb};
    }
    static float due(int i,int shot) {
        return Inbound+1.28f+(i==2?.50f:0.f)+(shot/Run)*(Run*Beat+Rest)+(shot%Run)*Beat;
    }
    bool needs(int i) const {
        return !banks[i].cleared && (i==0 || banks[0].cleared);
    }
    int cuts() const {
        return int(banks[0].cleared)+int(banks[1].cleared)+int(banks[2].cleared);
    }
    int step() const { return cuts() ? 2+cuts() : pulses ? 2 : int(grazed); }
};

} // namespace neon
