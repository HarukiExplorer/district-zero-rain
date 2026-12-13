#pragma once

#include "Game.hpp"

#include <algorithm>
#include <memory>

namespace neon {

// A silent demonstration owns one drill. The live journal, reward ledger,
// random route bags and controls never enter the preview simulation.
class TechniquePreview {
public:
    static constexpr float Tick=1.f/60.f;

    void clear() {
        flight_.reset();
        debt_=0.f;
    }

    const Game& update(const TechniqueTake& take,float dt,bool study) {
        if(!flight_ || flight_->journal.front()!=take) {
            clear();
            begin(take);
        }
        debt_+=std::clamp(dt,0.f,.10f)*(study?.5f:1.f);
        while(debt_>=Tick) {
            debt_-=Tick;
            if(flight_->drillResetIn>0.f && flight_->drillResetIn<=.48f) begin(take);
            else flight_->update(Tick,{});
        }
        return *flight_;
    }

    const Game* flight() const { return flight_.get(); }

private:
    void begin(const TechniqueTake& take) {
        // Keep a single example legible across rewatches. A real sortie
        // still draws its own route when the tell starts.
        flight_=std::make_unique<Game>(0x71A1u);
        flight_->journal.push_back(take);
        flight_->screen=Screen::TechniqueSelect;
        flight_->update(Tick,Input{.start=true});
        // A hit on the recorded starting mark must not hide later shots.
        flight_->player.invulnerable=60.f;
    }
    std::unique_ptr<Game> flight_;
    float debt_{};
};

} // namespace neon
