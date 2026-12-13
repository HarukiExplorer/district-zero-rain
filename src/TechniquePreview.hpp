#pragma once

#include "Game.hpp"

#include <algorithm>
#include <memory>
#include <vector>

namespace neon {

// A silent demonstration owns one drill. The live journal, reward ledger,
// random route bags and controls never enter the preview simulation.
class TechniquePreview {
public:
    static constexpr float Tick=1.f/60.f;

    void clear() {
        flight_.reset();
        checkpoints_.clear();
        debt_=0.f;
        frame_=requested_=0;
    }

    const Game& update(const TechniqueTake& take,float dt,bool study,bool paused=false,int offset=0) {
        if(!flight_ || flight_->practiceJournal().front()!=take) {
            clear();
            begin(take);
        }
        if(paused) {
            const int step=std::clamp(offset-requested_,-6,6);
            requested_+=step;
            if(step<0) rewind(std::max(0,frame_+step));
            else for(int i=0;i<step && !finished();++i) advance();
            return *flight_;
        }
        requested_=0;
        debt_+=std::clamp(dt,0.f,.10f)*(study?.5f:1.f);
        while(debt_>=Tick) {
            debt_-=Tick;
            if(finished()) {
                *flight_=*checkpoints_.front();
                frame_=0;
            } else advance();
        }
        return *flight_;
    }

    const Game* flight() const { return flight_.get(); }
    int frame() const { return frame_; }

private:
    // One state twice per simulated second bounds reverse stepping. Keep
    // only one cycle. Playback revisits existing marks instead of growing.
    static constexpr int Interval=30, MaxPoints=32;
    bool finished() const { return flight_->drillResetIn>0.f && flight_->drillResetIn<=.48f; }
    void advance() {
        flight_->update(Tick,{});
        ++frame_;
        if(frame_%Interval==0 && frame_/Interval==int(checkpoints_.size()) && int(checkpoints_.size())<MaxPoints)
            checkpoints_.push_back(std::make_unique<Game>(*flight_));
    }
    void rewind(int target) {
        if(target==frame_) return;
        const int index=std::min(target/Interval,int(checkpoints_.size())-1);
        *flight_=*checkpoints_[index];
        frame_=index*Interval;
        while(frame_<target) advance();
    }
    void begin(const TechniqueTake& take) {
        // Keep a single example legible across rewatches. A real sortie
        // still draws its own route when the tell starts.
        flight_=std::make_unique<Game>(0x71A1u);
        flight_->observatoryPage=take.sector==ExtraSector;
        (flight_->observatoryPage?flight_->observatoryJournal:flight_->journal).push_back(take);
        flight_->screen=Screen::TechniqueSelect;
        flight_->update(Tick,Input{.start=true});
        // A hit on the recorded starting mark must not hide later shots.
        flight_->player.invulnerable=60.f;
        checkpoints_.push_back(std::make_unique<Game>(*flight_));
    }
    std::unique_ptr<Game> flight_;
    std::vector<std::unique_ptr<Game>> checkpoints_;
    float debt_{};
    int frame_{},requested_{};
};

} // namespace neon
