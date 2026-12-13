#pragma once

#include "Music.hpp"

#include <algorithm>
#include <array>

namespace neon::music {

struct Transition {
    struct Voice {
        Track track{TrackCount};
        float position{};

        float gain() const { return position * position * (3.f - 2.f * position); }
    };

    std::array<Voice, 2> voices{};

    // Keep the balance of the streams during a handoff but reserve space
    // for coincident peaks. A lone voice, and the beginning of a transition,
    // stay at their intended level. Approach a combined gain of 1.12 softly.
    float headroom() const {
        constexpr float knee=1.04f, margin=.08f;
        const float sum=voices[0].gain()+voices[1].gain();
        if(sum<=knee) return 1.f;
        const float excess=sum-knee;
        return (knee+margin*excess/(margin+excess))/sum;
    }

    Track strongest() const { return voices[louderSlot()].track; }

    bool needsStart(Track target) const {
        const auto slot = slotFor(target);
        return slot < voices.size() && voices[slot].track == TrackCount;
    }

    // The caller starts a new stream at zero volume before advancing the mix.
    void advance(Track target, float dt) {
        const auto slot = slotFor(target);
        if (slot == voices.size()) {
            // A third cue was requested mid-transition. Keep the more audible
            // performance and clear the other slot before starting the new cue.
            const auto keep = louderSlot();
            voices[keep].position = std::min(1.f, voices[keep].position + dt / .8f);
            // Releasing the quieter voice also lifts the shared headroom trim.
            // Ease that change over 21 frames on a second immediate switch.
            release(voices[1 - keep], dt / .35f);
            return;
        }

        auto& incoming = voices[slot];
        auto& outgoing = voices[1 - slot];
        incoming.track = target;
        if (outgoing.track == TrackCount) {
            incoming.position = std::min(1.f, incoming.position + dt / .58f);
            return;
        }

        // Keep the old score at its current gain while the next intro enters.
        // Spend only the part of this tick beyond that threshold on the exit.
        constexpr float arrival = .55f;
        constexpr float attackRate = arrival / .8f;
        constexpr float releaseTime = .9f;
        const float attack = std::min(dt, std::max(0.f, arrival - incoming.position) / attackRate);
        const float exit = dt - attack;
        incoming.position = std::min(1.f, incoming.position + attackRate * attack +
                                          (1.f - arrival) * exit / releaseTime);
        release(outgoing, exit / releaseTime);
    }

private:
    std::size_t louderSlot() const {
        if (voices[0].track == TrackCount) return 1;
        return voices[1].position > voices[0].position ? 1 : 0;
    }

    std::size_t slotFor(Track target) const {
        for (std::size_t i = 0; i < voices.size(); ++i)
            if (voices[i].track == target) return i;
        for (std::size_t i = 0; i < voices.size(); ++i)
            if (voices[i].track == TrackCount) return i;
        return voices.size();
    }

    static void release(Voice& voice, float amount) {
        voice.position = std::max(0.f, voice.position - amount);
        if (voice.position == 0.f) voice = {};
    }
};

} // namespace neon::music
