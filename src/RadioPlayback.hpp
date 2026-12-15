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
