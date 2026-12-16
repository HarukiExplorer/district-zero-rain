#pragma once

#include <Tsukino/Audio/AudioManager.hpp>
#include <miniaudio.h>
#include <algorithm>
#include <limits>

namespace Tsukino::Audio::detail {

inline ma_result OpenMusicVoice(ma_engine* engine, const char* path, ma_uint32 flags, ma_sound_group* group,
                                bool isLoop, AudioManager::LoopRegion loop, ma_sound* sound,
                                float pan = 0.f, float pitch = 1.f) {
    auto config = ma_sound_config_init_2(engine);
    config.pFilePath = path;
    config.flags = flags;
    config.pInitialAttachment = group;
    // Interpolate score gain between game ticks on the audio device.
    if (isLoop && (flags & MA_SOUND_FLAG_STREAM))
        config.volumeSmoothTimeInPCMFrames = ma_engine_get_sample_rate(engine) / 125; // 8 ms
    if (!isLoop) {
        // Each trigger owns its voice. Never retune an earlier overlapping
        // shot, a prepared source or either stream of a music crossfade.
        const auto result = ma_sound_init_ex(engine, &config, sound);
        if (result == MA_SUCCESS) {
            if (pan != 0.f) ma_sound_set_pan(sound, std::clamp(pan, -.8f, .8f));
            if (pitch != 1.f) ma_sound_set_pitch(sound, std::clamp(pitch, .75f, 1.25f));
        }
        return result;
    }
    if (loop.sampleRate == 0 || loop.beginFrame >= loop.endFrame)
        return ma_sound_init_ex(engine, &config, sound);

    // Tsukino uses the engine's built-in resource manager, which decodes at
    // the output device's sample rate even for a buffered, uncompressed WAV.
    const auto rate = ma_engine_get_sample_rate(engine);
    const auto half = loop.sampleRate / 2;
    if (!rate || loop.endFrame > (std::numeric_limits<ma_uint64>::max() - half) / rate)
        return ma_sound_init_ex(engine, &config, sound);
    const auto begin = (loop.beginFrame * rate + half) / loop.sampleRate;
    const auto end = (loop.endFrame * rate + half) / loop.sampleRate;
    if (begin >= end) return ma_sound_init_ex(engine, &config, sound);

    // Set the points and flag before init: a FLAC stream fills two pages on
    // its decoder worker before playback starts, including any wraps in them.
    config.loopPointBegInPCMFrames = begin;
    config.loopPointEndInPCMFrames = end;
    config.flags |= MA_SOUND_FLAG_LOOPING;
    const auto result = ma_sound_init_ex(engine, &config, sound);
    if (result != MA_SUCCESS) return result;

    ma_uint64 frames = 0;
    if (ma_sound_get_length_in_pcm_frames(sound, &frames) == MA_SUCCESS && end > frames) {
        // Older copies of a track can be shorter. Reopen with whole-file
        // looping so no buffered pages retain an unreachable seek target.
        ma_sound_uninit(sound);
        return ma_sound_init_from_file(engine, path, flags | MA_SOUND_FLAG_LOOPING, group, nullptr, sound);
    }
    if (flags & MA_SOUND_FLAG_STREAM) {
        // The stream's decoder has already wrapped *inside* its prefetched
        // pages. A second seek from the outer reader at loopEnd discards
        // those pages and returns MA_BUSY in the middle of the audio callback.
        // Only this inactive voice changes dispatch tables. Native read,
        // explicit seek, stop and cleanup retain the same callbacks.
        auto* stream = static_cast<ma_data_source_base*>(ma_sound_get_data_source(sound));
        static const auto pagedLoop = [native = *stream->vtable] {
            auto table = native;
            table.flags |= MA_DATA_SOURCE_SELF_MANAGED_RANGE_AND_LOOP_POINT;
            return table;
        }();
        stream->vtable = &pagedLoop;
    }
    return MA_SUCCESS;
}

} // namespace Tsukino::Audio::detail
