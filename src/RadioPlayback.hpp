#pragma once

#include <algorithm>

namespace neon {

struct RadioInput {
    bool history{}, skipHeld{};
    int step{}, mark{-1};
};

// History is a view onto the received part of the current exchange. Moving
// through it never rewinds the actors, camera, story flags or one-shot cues.
struct RadioPlayback {
    static constexpr float HoldTime=.9f;
    bool history{}, waitForRelease{};
    int cursor{};
    float held{};

    // Fit the active line first, then a question and a reply. If one
    // end of the tape runs out, keep filling from the other direction.
    struct Window { int first,last; };
    template<class Height>
    static Window window(int current,int latest,float space,const Height& height) {
        Window range{current,current};
        space-=height(current);
        const auto fit=[&](int line) {
            const auto cost=height(line);
            if(cost>space) return false;
            space-=cost;
            return true;
        };
        bool earlier=true,later=true;
        while(earlier || later) {
            earlier=earlier && range.first>0 && fit(range.first-1);
            if(earlier) --range.first;
            later=later && range.last<latest && fit(range.last+1);
            if(later) ++range.last;
        }
        return range;
    }

    void toggle(int latest,bool skipHeld) {
        history=!history;
        cursor=latest;
        held=0.f;
        waitForRelease=skipHeld;
    }
    bool scroll(int delta,int latest,int mark=-1) {
        const int previous=cursor;
        cursor=mark>=0 ? std::min(mark,latest) : std::clamp(cursor+std::clamp(delta,-1,1),0,latest);
        return previous!=cursor;
    }
    bool skip(bool down,float dt) {
        if(!down) waitForRelease=false;
        held=down && !waitForRelease ? std::min(held+dt,HoldTime) : 0.f;
        return held>=HoldTime-.00001f;
    }
};

} // namespace neon
