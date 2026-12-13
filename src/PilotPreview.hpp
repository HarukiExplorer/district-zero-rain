#pragma once

#include "Game.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace neon {

// Both firing lanes run the real flight simulation with the same two unarmed targets.
class PilotPreview {
public:
    static constexpr float Width = 300.f;
    static constexpr float Height = 320.f;

    void update(Pilot pilot, float dt) {
        const bool newPilot = lanes_[0].screen != Screen::Playing || lanes_[0].pilot != pilot;
        if (newPilot || lanes_[0].elapsed >= Cycle) {
            for (auto& sample : trail_) sample.counts = {};
            nextSlot_ = 0;
            nextSampleAt_ = SampleInterval;
            for (Game& game : lanes_) {
                game.pilot = pilot;
                game.setFieldWidth(Width);
                game.startPractice(1);
                game.player.pos = {Width * .5f, Height - 25.f};
                // The closer contact is off-axis. Shion's unfocused needles can
                // take it while her focused needles prioritize the central contact.
                for (const int variant : {0, 2}) {
                    Enemy target{};
                    target.kind = EnemyKind::Lancer;
                    target.variant = variant;
                    target.pos = target.origin = variant == 0 ? Vec2{150.f,105.f} : Vec2{206.f,161.f};
                    target.hp = target.maxHp = 1000;
                    target.radius = 12.f;
                    target.shotTimer = RadioWindow;
                    game.enemies.push_back(target);
                }
            }
            // Show a visible salvo on the first frame after changing seats.
            if (newPilot) advance(.18f);
        }
        // Slow both lanes together for one launch from the wings.
        advance(std::clamp(dt, 0.f, .10f)*(showingWings()?.48f:1.f));
    }

    const Game& flight(bool focused) const { return lanes_[focused ? 1 : 0]; }
    bool showingWings() const { return lanes_[0].elapsed>=Release && lanes_[0].elapsed<Release+.52f; }

    template<class Draw>
    void forEachTrail(bool focused, Draw&& draw) const {
        const std::size_t lane = focused ? 1 : 0;
        for (const auto& sample : trail_) {
            const float opacity = 1.f - (lanes_[lane].elapsed - sample.time) / TrailLifetime;
            if (opacity <= 0.f) continue;
            for (std::size_t i = 0; i < sample.counts[lane]; ++i)
                draw(sample.positions[lane][i], opacity);
        }
    }

private:
    // Restart before the stage can spawn a formation. Allow the last salvo
    // time to leave the panel before the targets return to their start positions.
    static constexpr float Cycle = 3.5f,Release=1.61f;
    static constexpr float SampleInterval = .04f, TrailLifetime = .20f;
    struct TrailSample {
        float time{};
        std::array<std::size_t, 2> counts{};
        std::array<std::array<Vec2, 32>, 2> positions{};
    };
    std::array<Game, 2> lanes_{};
    std::array<TrailSample, 6> trail_{};
    std::size_t nextSlot_{};
    float nextSampleAt_{SampleInterval};

    void advance(float dt) {
        Input input{};
        input.fire = lanes_[0].elapsed < Cycle - .55f;
        // The two targets are unarmed. Give the cruise lane one stored
        // charge, then use the same release and guidance as live play.
        if(lanes_[0].elapsed<Release && lanes_[0].elapsed+dt>=Release)
            lanes_[0].player.wingsReady=true;
        lanes_[0].update(dt, input);
        input.focus = true;
        lanes_[1].update(dt, input);

        const float now = lanes_[0].elapsed;
        if (now < nextSampleAt_) return;
        nextSampleAt_ = (std::floor(now / SampleInterval) + 1.f) * SampleInterval;
        auto& sample = trail_[nextSlot_];
        nextSlot_ = (nextSlot_ + 1) % trail_.size();
        sample.time = now;
        for (std::size_t lane = 0; lane < lanes_.size(); ++lane) {
            const auto& shots = lanes_[lane].shots;
            sample.counts[lane] = std::min(shots.size(), sample.positions[lane].size());
            for (std::size_t i = 0; i < sample.counts[lane]; ++i)
                sample.positions[lane][i] = shots[i].pos;
        }
    }
};

} // namespace neon
