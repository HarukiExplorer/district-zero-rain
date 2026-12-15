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
        marks_.clear();
        pending_=-1;
        serial_=0;
        debt_=0.f;
        frame_=requested_=0;
    }

    const Game& update(const TechniqueTake& take,float dt,bool study,bool paused=false,int offset=0,StudySeek seek={}) {
        if(!flight_ || flight_->practiceJournal().front()!=take) {
            clear();
            begin(take);
        }
        if(paused) {
            if(seek.serial && seek.serial!=serial_) request(seek,take.cueCount()+take.beats,offset);
            if(pending_>=0 && offset==requested_) {
                wind();
                return *flight_;
            }
            pending_=-1;
            const int step=std::clamp(offset-requested_,-6,6);
            requested_+=step;
            if(step<0) rewind(std::max(0,frame_+step));
            else for(int i=0;i<step && !finished();++i) advance();
            return *flight_;
        }
        requested_=0;
        pending_=-1;
        serial_=0;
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
    int frameOf(int mark) const { return mark>=0 && mark<int(marks_.size()) ? marks_[mark] : -1; }
    int lastMark() const { return int(std::upper_bound(marks_.begin(),marks_.end(),frame_)-marks_.begin())-1; }
    int pendingMark() const { return pending_; }
    bool atEnd() const { return flight_ && finished(); }

private:
    // One state twice per simulated second bounds reverse stepping. Keep
    // only one cycle. Playback revisits existing marks instead of growing.
    static constexpr int Interval=30, MaxPoints=32;
    bool finished() const { return flight_->drillResetIn>0.f && flight_->drillResetIn<=.48f; }
    // Index the simulation's announcements, including its deliberate blank
    // after the third cue. Never infer times from equal divisions of a bar.
    void indexEvents() {
        if(!marks_.empty() && frame_<=marks_.back()) return;
        for(const auto& event:flight_->events) {
            if(event.kind==EventKind::SignatureWarning || event.kind==EventKind::SignaturePreview ||
               (event.kind==EventKind::EnemyShot && event.enemyAttack==EnemyAttack::Signature)) {
                marks_.push_back(frame_);
                break;
            }
        }
    }

    void request(StudySeek seek,int count,int offset) {
        serial_=seek.serial;
        requested_=offset;
        debt_=0.f;
        if(seek.mark>=0) {
            pending_=seek.mark<count ? seek.mark : -1;
        } else if(seek.direction && count>0) {
            // A second click can advance past a mark still being wound in.
            int index=pending_;
            if(index>=0) index+=seek.direction;
            else if(seek.direction>0) index=lastMark()+1;
            else index=int(std::lower_bound(marks_.begin(),marks_.end(),frame_)-marks_.begin())-1;
            pending_=(index+count)%count;
        }
    }

    void wind() {
        if(frameOf(pending_)>=0) {
            rewind(frameOf(pending_));
        } else {
            // Reuse the last checkpoint, then meter out the unseen part.
            // No synchronous pass over a whole pattern on the first click.
            const int last=Interval*(int(checkpoints_.size())-1);
            if(last>frame_) rewind(last);
            for(int n=0;n<12 && !finished() && frameOf(pending_)<0;++n) advance();
            if(frameOf(pending_)<0 && !finished()) return;
        }
        pending_=-1;
    }
    void advance() {
        flight_->update(Tick,{});
        ++frame_;
        indexEvents();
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
    std::vector<int> marks_;
    std::uint32_t serial_{};
    int pending_{-1};
    float debt_{};
    int frame_{},requested_{};
};

} // namespace neon
