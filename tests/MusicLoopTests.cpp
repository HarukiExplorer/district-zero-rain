#include "MusicLoopVoice.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>
#include <vector>

namespace {
using Loop = Tsukino::Audio::AudioManager::LoopRegion;
constexpr unsigned fileRate = 48000;
constexpr unsigned fileFrames = 96000;

bool check(ma_engine& engine, const char* path, ma_uint32 flags, bool isLoop, Loop region,
           unsigned expectedBegin, unsigned expectedEnd) {
    ma_sound sound{};
    if (Tsukino::Audio::detail::OpenMusicVoice(&engine, path, flags, nullptr, isLoop, region, &sound) != MA_SUCCESS)
        return false;
    ma_sound_set_looping(&sound, isLoop ? MA_TRUE : MA_FALSE);
    const unsigned rate = ma_engine_get_sample_rate(&engine);
    const auto atRate = [rate](ma_uint64 frame) { return unsigned((frame * rate + fileRate / 2) / fileRate); };
    const unsigned begin = atRate(expectedBegin), end = atRate(expectedEnd);
    // Deliberately cross loop boundaries within a read rather than making a
    // frame update or a Play call at the seam.
    std::vector<float> pcm(3 * fileFrames);
    ma_uint64 count{};
    ma_result result = MA_SUCCESS;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(4);
    while (count < pcm.size() && std::chrono::steady_clock::now() < deadline) {
        ma_uint64 read = 0;
        const auto request = std::min<ma_uint64>(257, pcm.size() - count);
        result = ma_data_source_read_pcm_frames(ma_sound_get_data_source(&sound), pcm.data() + count, request, &read);
        // This first seam is in the middle of a prefetched page. A retry here
        // would leave part of the actual device callback silent.
        if (isLoop && begin && count < end && count + request > end && read != request) {
            std::fprintf(stderr, "Gap at the first loop boundary: %llu of %llu frames read\n",
                static_cast<unsigned long long>(read), static_cast<unsigned long long>(request));
            ma_sound_uninit(&sound);
            return false;
        }
        count += read;
        if (result == MA_BUSY) { // The offline reader can overtake the decoder worker.
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }
        if (result != MA_SUCCESS || !read) break;
    }
    ma_sound_uninit(&sound);
    if ((result != MA_SUCCESS && result != MA_AT_END) || count != (isLoop ? pcm.size() : atRate(fileFrames))) {
        std::fprintf(stderr, "Read result %d, frames %llu, looping %d, marks %llu..%llu at %u Hz\n",
            int(result), static_cast<unsigned long long>(count), int(isLoop),
            static_cast<unsigned long long>(region.beginFrame), static_cast<unsigned long long>(region.endFrame), region.sampleRate);
        return false;
    }
    for (unsigned frame = 0; frame < count; ++frame) {
        const unsigned pos = frame < end ? frame : begin + (frame - end) % (end - begin);
        // The 350-byte mono FLAC contains 4096-frame plateaus, increasing by
        // exactly 1/32. At other device rates its step edges ring for a few
        // samples in the resampler. Compare their interiors at those rates.
        const auto sourcePos = unsigned(ma_uint64(pos) * fileRate / rate);
        const auto stepOffset = sourcePos % 4096;
        if (rate != fileRate && (stepOffset < 64 || stepOffset > 4032 || (frame >= end && pos - begin < 64))) continue;
        const float expected = (1 + sourcePos / 4096) / 32.0f;
        if (std::abs(pcm[frame] - expected) > (rate == fileRate ? .00001f : .001f)) {
            std::fprintf(stderr, "Mismatch at frame %u (source %u): %f, expected %f\n", frame, pos, pcm[frame], expected);
            return false;
        }
    }
    return true;
}

bool testRate(const char* path, unsigned rate) {
    auto setup = ma_engine_config_init();
    setup.noDevice = MA_TRUE;
    setup.channels = 1;
    setup.sampleRate = rate;
    ma_engine engine{};
    if (ma_engine_init(&setup, &engine) != MA_SUCCESS) return false;
    bool ok = true;
    for (auto mode : {MA_SOUND_FLAG_DECODE, MA_SOUND_FLAG_STREAM}) {
        constexpr Loop marked{18000, 72000, fileRate};
        ok = check(engine, path, mode, true, marked, 18000, 72000)
          && check(engine, path, mode, false, marked, 0, fileFrames)
          && check(engine, path, mode, true, {1200, fileFrames + 1000, fileRate}, 0, fileFrames)
          && check(engine, path, mode, true, {0, 100, 0}, 0, fileFrames);
        if (!ok) {
            std::fprintf(stderr, "Loop test failed at %u Hz, flags %u\n", rate, unsigned(mode));
            break;
        }
    }
    ma_engine_uninit(&engine);
    return ok;
}
}

int main(int argc, char** argv) {
    return argc == 2 && testRate(argv[1], fileRate) && testRate(argv[1], 44100) ? 0 : 1;
}
