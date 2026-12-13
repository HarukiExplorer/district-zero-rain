#pragma once

#include "BossBarrage.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace neon {

// A local view of the last contact. Only armed collision shapes enter the
// rolling history. No game objects, future trajectories or random state are
// copied into the player record.
enum class ContactKind { Needle, Orb, Diamond, Hull, Funnel };
enum class ContactResult { Pending, Miss, Saved };

struct ContactMark {
    Vec2 centre{};
    float radius{};
    std::uint32_t id{};
    ContactKind kind{};
};

struct ContactFrame {
    std::vector<ContactMark> marks;
    Vec2 player{};
    float time{};
    const ContactMark* find(std::uint32_t id) const {
        for(const auto& mark:marks) if(mark.id==id) return &mark;
        return nullptr;
    }
};

class ContactReview {
public:
    static constexpr int Frames=55; // 0.90 s at 60 Hz including the contact frame.
    static constexpr int Limit=512;
    static constexpr float HalfWidth=96.f;
    static constexpr float Speed=.25f;

    bool available() const { return !clip_.empty() && outcome_!=ContactResult::Pending; }
    bool open() const { return open_; }
    bool playing() const { return playing_; }
    int index() const { return cursor_; }
    int lastIndex() const { return static_cast<int>(clip_.size())-1; }
    ContactResult outcome() const { return outcome_; }
    std::uint32_t source() const { return source_; }
    const ContactFrame& frame(int index) const { return clip_[index]; }
    float timeLeft() const { return clip_.back().time-clip_[cursor_].time; }

    void show() {
        if(!available()) return;
        open_=true;
        seek(0);
        playing_=lastIndex()>0;
    }
    void close() { open_=playing_=false; }
    void seek(int index) {
        if(!open_) return;
        cursor_=std::clamp(index,0,lastIndex());
        playing_=false;
        playhead_=clip_[cursor_].time;
    }
    void toggle() {
        if(!open_) return;
        if(cursor_==lastIndex()) seek(0);
        playing_=!playing_ && lastIndex()>0;
    }
    void update(float dt) {
        if(!open_ || !playing_) return;
        playhead_+=std::clamp(dt,0.f,.1f)*Speed;
        while(cursor_<lastIndex() && clip_[cursor_+1].time<=playhead_+.00001f) ++cursor_;
        if(cursor_==lastIndex()) playing_=false;
    }

    // Drop incomplete history across a cut. Keep the most recent complete
    // review until a new contact or the next sector.
    void cut() { count_=next_=0; }
    void begin(Vec2 player,float time) {
        if(history_.empty()) history_.resize(Frames);
        auto& frame=history_[next_];
        frame.marks.clear();
        frame.player=player;
        frame.time=time;
    }
    void plot(std::uint32_t& id,Vec2 centre,float radius,ContactKind kind,bool source) {
        auto& frame=history_[next_];
        const float span=HalfWidth+radius;
        if (!source && (std::abs(centre.x-frame.player.x)>span ||
                        std::abs(centre.y-frame.player.y)>span)) return;
        if(id==0) id=++serial_;
        // The actual colliding shape has a reserved place, even in Extra.
        if(source) sourceId_=id;
        if(frame.marks.size()<Limit || source)
            frame.marks.push_back({centre,radius,id,kind});
    }
    void commit() {
        next_=(next_+1)%Frames;
        count_=std::min(count_+1,Frames);
        if(!sourceId_) return;
        clip_.resize(count_);
        for(int i=0;i<count_;++i)
            clip_[i]=history_[(next_+Frames-count_+i)%Frames];
        source_=sourceId_;
        sourceId_=0;
        outcome_=ContactResult::Pending;
        cut();
    }
    void resolve(ContactResult result) {
        if(!clip_.empty() && outcome_==ContactResult::Pending) outcome_=result;
    }
private:
    std::vector<ContactFrame> history_,clip_;
    int count_{},next_{},cursor_{};
    std::uint32_t serial_{},source_{},sourceId_{};
    float playhead_{};
    bool open_{},playing_{};
    ContactResult outcome_{};
};

} // namespace neon
