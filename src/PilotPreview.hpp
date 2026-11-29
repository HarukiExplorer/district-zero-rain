#pragma once

#include "Game.hpp"

#include <algorithm>
#include <array>

namespace neon {

// Both firing lanes run the real flight simulation with the same two unarmed targets.
class PilotPreview {
public:
    static constexpr float Width = 300.f;
    static constexpr float Height = 320.f;

    void update(Pilot pilot, float dt) {
        const bool newPilot = lanes_[0].screen != Screen::Playing || lanes_[0].pilot != pilot;
        if (newPilot || lanes_[0].elapsed >= Cycle) {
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
        advance(std::clamp(dt, 0.f, .10f));
    }

    const Game& flight(bool focused) const { return lanes_[focused ? 1 : 0]; }

private:
    // Restart before the stage can spawn a formation. Allow the last salvo
    // time to leave the panel before the targets return to their start positions.
    static constexpr float Cycle = 3.5f;
    std::array<Game, 2> lanes_{};

    void advance(float dt) {
        Input input{};
        input.fire = lanes_[0].elapsed < Cycle - .55f;
        lanes_[0].update(dt, input);
        input.focus = true;
        lanes_[1].update(dt, input);
    }
};

} // namespace neon
