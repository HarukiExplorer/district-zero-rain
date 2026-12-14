#pragma once

#include "RelayCourse.hpp"

#include <algorithm>

namespace neon {

enum class TitleAction { Training, Settings, Campaign, Practice, Extra, Express, Music };

constexpr TitleAction navigateTitle(TitleAction previous,int vertical,int horizontal) {
    using enum TitleAction;
    const int before=static_cast<int>(previous);
    if(previous==Music) return vertical>0 ? Settings : Music;
    if (vertical<0) return before<2 ? Music : static_cast<TitleAction>(before-2);
    if (vertical>0) return before>=4 ? previous : static_cast<TitleAction>(before+2);
    if (horizontal!=0)
        return static_cast<TitleAction>((before/2)*2 + int(horizontal>0));
    return previous;
}

enum class Lesson { Off, ChoosePilot, Receiver, Target, Pickup, Gate, Bomb, TestFlight, Relay, Complete };

// Only the lesson sequence and the two gate placements are specific to training.
// Movement, signal tuning, shots, the curtain emitter and collisions are shared.
struct FlightTraining {
    Lesson lesson{};
    RelayCourse course{};
    float age{}, retry{}, gateX{}, releasedAt{-1.f};
    int passed{};
    bool crossed{}, usedBomb{}, saved{};

    bool active() const { return lesson>=Lesson::Receiver && lesson<Lesson::Complete; }
    bool returning() const { return lesson==Lesson::Relay; }
    bool testing() const { return lesson==Lesson::TestFlight; }
    bool barrier() const { return lesson==Lesson::Gate || lesson==Lesson::Bomb; }
    float lead() const { return lesson==Lesson::Bomb ? 1.55f : passed ? 1.85f : 2.4f; }
    float halfGap() const { return lesson==Lesson::Bomb ? 0.f : passed ? 36.f : 52.f; }
    float speed() const { return lesson==Lesson::Bomb ? 240.f : passed ? 435.f : 330.f; }
    bool warning() const { return barrier() && retry<=0.f && releasedAt<0.f; }
    float progress() const { return std::clamp(age/lead(),0.f,1.f); }
    bool bombLive() const { return lesson==Lesson::Bomb && releasedAt>=0.f && !usedBomb; }
    void enter(Lesson next) {
        lesson=next;
        age=retry=0.f;
        releasedAt=-1.f;
        crossed=usedBomb=false;
        if(next!=Lesson::Complete) saved=false;
    }
};

} // namespace neon
