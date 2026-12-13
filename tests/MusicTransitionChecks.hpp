#pragma once

#include "MusicTransition.hpp"

#include <cmath>
#include <stdexcept>

inline void checkMusicTransitions() {
    using namespace neon::music;
    constexpr Track stage = OldQuarter, boss = BossOldQuarter, nextStage = Viaduct;
    constexpr float tick = 1.f / 60.f;
    const auto require = [](bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    };
    const auto gain = [](const Transition& mix, Track track) {
        for (const auto& voice : mix.voices)
            if (voice.track == track) return voice.gain();
        return 0.f;
    };
    const auto near = [](float a, float b) { return std::abs(a - b) < .0001f; };

    Transition playing;
    require(playing.needsStart(stage), "The first cue did not request a stream");
    playing.advance(stage, .29f);
    require(near(gain(playing, stage), .5f), "Music did not fade up from silence");
    playing.advance(stage, .29f);
    require(!playing.needsStart(stage) && near(gain(playing, stage), 1.f),
            "The first cue did not settle at full volume");
    playing.advance(stage, tick);
    require(near(gain(playing, stage), 1.f), "Selecting the current cue restarted its fade");

    for(int interval=1;interval<=120;++interval) {
        Transition suite=playing;
        float previousTrim=1.f;
        for(int frame=0;frame<interval*30;++frame) {
            const auto track=Track((frame/interval)%TrackCount);
            suite.advance(track,tick);
            const auto trim=suite.headroom();
            const auto total=suite.voices[0].gain()+suite.voices[1].gain();
            require(trim>0.f && trim<=1.f && total*trim<=1.12f,"Rapid changes can overload the music bus");
            require(std::abs(previousTrim-trim)<.045f,"Handoff headroom changed abruptly");
            if(total<=1.f) require(near(trim,1.f),"Quiet solo playback lost level");
            previousTrim=trim;
        }
    }

    Transition mix = playing;
    require(mix.needsStart(boss), "The incoming cue did not request the second stream");
    for (int i = 0; i < 48; ++i) {
        const float previous = gain(mix, boss);
        mix.advance(boss, tick);
        require(near(gain(mix, stage), 1.f) && gain(mix, boss) > previous,
                "The old cue must hold while the new cue fades in");
    }
    require(near(gain(mix, boss), .57475f), "The incoming cue was too quiet at the handoff");
    const Transition atHandoff = mix;
    mix.advance(boss, .45f);
    require(near(gain(mix, stage), .5f) && gain(mix, boss) > gain(atHandoff, boss),
            "Both cues must remain audible during the outgoing fade");

    Transition reversed = mix;
    require(!reversed.needsStart(stage), "Returning to the outgoing cue requested a restart");
    const float oldStage = gain(reversed, stage), oldBoss = gain(reversed, boss);
    reversed.advance(stage, tick);
    require(gain(reversed, stage) > oldStage && gain(reversed, stage) - oldStage < .04f &&
            near(gain(reversed, boss), oldBoss), "Reversing cues caused an abrupt gain change");
    reversed.advance(stage, 2.f);
    require(near(gain(reversed, stage), 1.f) && reversed.needsStart(boss),
            "Reversing cues did not release the former destination");
    mix.advance(boss, .46f);
    require(near(gain(mix, boss), 1.f) && mix.needsStart(stage),
            "The old stream was not released when the handoff finished");

    Transition uneven = playing, single = playing;
    for (float step : {.09f, .51f, .17f, .36f}) uneven.advance(boss, step);
    single.advance(boss, 1.13f);
    require(near(gain(single, stage), gain(uneven, stage)) &&
            near(gain(single, boss), gain(uneven, boss)),
            "Crossing the handoff in a slow frame changed the mix");

    for (float elapsed : {.35f, 1.25f}) {
        Transition interrupted = playing;
        interrupted.advance(boss, elapsed);
        const Track keep = elapsed < .8f ? stage : boss;
        const Track retiring = keep == stage ? boss : stage;
        const float previous = gain(interrupted, retiring);
        require(interrupted.strongest() == keep && !interrupted.needsStart(nextStage),
                "A third cue requested a stream before either voice had retired");
        interrupted.advance(nextStage, tick);
        require(gain(interrupted, retiring) > 0.f && gain(interrupted, retiring) < previous &&
                gain(interrupted, nextStage) == 0.f, "A third cue cut off an audible stream");
        for (int i = 0; i < 60 && !interrupted.needsStart(nextStage); ++i) {
            interrupted.advance(nextStage, tick);
        }
        require(interrupted.needsStart(nextStage) && interrupted.strongest() == keep,
                "A rapid cue change failed to free the quieter stream");
        const float held = gain(interrupted, keep);
        interrupted.advance(nextStage, .2f);
        require(near(gain(interrupted, keep), held) && gain(interrupted, nextStage) > 0.f,
                "The replacement cue did not fade in over the surviving cue");
    }
}
