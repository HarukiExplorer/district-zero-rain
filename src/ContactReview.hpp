#pragma once

#include "BossBarrage.hpp"
#include <algorithm>
#include <optional>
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
    float shield{};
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
    static constexpr float Pan=64.f;
    static constexpr float Speed=.25f;
    static constexpr float segment(float seconds,int index) {
        return std::clamp(seconds/.30f-index,0.f,1.f);
    }

    bool available() const { return !clip_.empty() && outcome_!=ContactResult::Pending; }
    bool open() const { return open_; }
    bool playing() const { return playing_; }
    int index() const { return cursor_; }
    int traceStart() const { return traceStart_; }
    int lastIndex() const { return static_cast<int>(clip_.size())-1; }
    ContactResult outcome() const { return outcome_; }
    int rescueFrames() const { return static_cast<int>(std::ceil(rescueWindow_*60.f)); }
    int rescueInput() const { return rescueInput_; }
    std::uint32_t source() const { return source_; }
    const ContactFrame& frame(int index) const { return clip_[index]; }
    float timeLeft() const { return clip_.back().time-clip_[cursor_].time; }

    // Measure the edge-to-edge clearance only on the final visible pass.
    // The chart must break at a missing mark rather than join two fly-bys.
    std::optional<float> clearance(int index,float playerRadius) const {
        if(!open_ || index<traceStart_ || index>lastIndex()) return std::nullopt;
        const auto& f=clip_[index];
        const auto* mark=f.find(source_);
        if(!mark) return std::nullopt;
        return std::max(0.f,std::hypot(mark->centre.x-f.player.x,mark->centre.y-f.player.y)
                               -mark->radius-playerRadius);
    }

    // A short dodge should move the fighter across a stationary grid. Pan
    // only as far as needed during a longer run, with room to see the edge.
    Vec2 viewCentre(float width,float height) const {
        const auto axis=[](float anchor,float player,float extent) {
            const float inset=std::min(extent*.5f,HalfWidth-20.f);
            const float focus=std::clamp(anchor,inset,extent-inset);
            return std::clamp(focus,player-Pan,player+Pan);
        };
        const Vec2 p=clip_[cursor_].player;
        return {axis(centre_.x,p.x,width),axis(centre_.y,p.y,height)};
    }

    void show(float width,float height) {
        if(!available()) return;
        open_=true;
        // Mark the last uninterrupted approach on this chart. Earlier
        // passes, unarmed shots and markers outside the pan are not visible.
        traceStart_=lastIndex();
        for(cursor_=lastIndex()-1;cursor_>=0;--cursor_) {
            const auto* mark=clip_[cursor_].find(source_);
            if(!mark) break;
            const Vec2 origin=viewCentre(width,height);
            const float inset=HalfWidth-mark->radius-1.f;
            if(std::abs(mark->centre.x-origin.x)>inset || std::abs(mark->centre.y-origin.y)>inset) break;
            traceStart_=cursor_;
        }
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
    void begin(Vec2 player,float time,float shield=0.f) {
        if(history_.empty()) history_.resize(Frames);
        auto& frame=history_[next_];
        frame.marks.clear();
        frame.player=player;
        frame.time=time;
        frame.shield=shield;
    }
    void plot(std::uint32_t& id,Vec2 centre,float radius,ContactKind kind,bool source) {
        auto& frame=history_[next_];
        const float span=HalfWidth+Pan+radius;
        if (!source && (std::abs(centre.x-frame.player.x)>span ||
                        std::abs(centre.y-frame.player.y)>span)) return;
        if(id==0) id=++serial_;
        // The actual colliding shape has a reserved place, even in Extra.
        if(source) sourceId_=id;
        if(frame.marks.size()<Limit || source)
            frame.marks.push_back({centre,radius,id,kind});
    }
    void commit(float rescueWindow=0.f) {
        next_=(next_+1)%Frames;
        count_=std::min(count_+1,Frames);
        if(!sourceId_) return;
        clip_.resize(count_);
        Vec2 lo=history_[0].player,hi=lo;
        for(int i=0;i<count_;++i) {
            clip_[i]=history_[(next_+Frames-count_+i)%Frames];
            const auto p=clip_[i].player;
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y)};
        }
        centre_={(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f};
        const float end=clip_.back().time;
        for(auto& frame:clip_) frame.time-=end;
        source_=sourceId_;
        sourceId_=0;
        outcome_=ContactResult::Pending;
        rescueWindow_=rescueWindow;
        rescueInput_=0;
        cut();
    }
    void resolve(ContactResult result,float remaining=0.f) {
        if(clip_.empty() || outcome_!=ContactResult::Pending) return;
        outcome_=result;
        // Display the input tick, starting at 1 on the first update after contact.
        if(result==ContactResult::Saved && rescueFrames()>0)
            rescueInput_=std::clamp(1+int(std::lround((rescueWindow_-remaining)*60.f)),1,rescueFrames());
    }
private:
    std::vector<ContactFrame> history_,clip_;
    int count_{},next_{},cursor_{},traceStart_{};
    std::uint32_t serial_{},source_{},sourceId_{};
    Vec2 centre_{};
    float playhead_{},rescueWindow_{};
    int rescueInput_{};
    bool open_{},playing_{};
    ContactResult outcome_{};
};

} // namespace neon
