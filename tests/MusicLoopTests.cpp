#include "MusicLoopVoice.hpp"
#include "AudioStream.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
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

bool independentVoices(ma_vfs* fs, const char* path) {
    ma_vfs_file intro{}, repeat{};
    if (ma_vfs_open(fs, path, MA_OPEN_MODE_WRITE, &intro) != MA_NOT_IMPLEMENTED || intro)
        return false;
    if (ma_vfs_open(fs, path, MA_OPEN_MODE_READ, &intro) != MA_SUCCESS) return false;
    if (ma_vfs_open(fs, path, MA_OPEN_MODE_READ, &repeat) != MA_SUCCESS) {
        ma_vfs_close(fs, intro);
        return false;
    }
    ma_file_info info{};
    ma_int64 pos{};
    size_t n{};
    char data[4]{};
    const bool ok =
        ma_vfs_info(fs, intro, &info) == MA_SUCCESS && info.sizeInBytes > sizeof data &&
        ma_vfs_read(fs, intro, data, sizeof data, &n) == MA_SUCCESS && n == sizeof data &&
        std::memcmp(data, "fLaC", sizeof data) == 0 &&
        ma_vfs_tell(fs, repeat, &pos) == MA_SUCCESS && pos == 0 &&
        ma_vfs_seek(fs, repeat, -2, ma_seek_origin_end) == MA_SUCCESS &&
        ma_vfs_read(fs, repeat, data, sizeof data, &n) == MA_SUCCESS && n == 2 &&
        ma_vfs_read(fs, repeat, data, sizeof data, &n) == MA_AT_END && !n &&
        ma_vfs_read(fs, repeat, data, 0, &n) == MA_SUCCESS && !n &&
        ma_vfs_seek(fs, repeat, (std::numeric_limits<ma_int64>::max)(), ma_seek_origin_current) == MA_BAD_SEEK &&
        ma_vfs_seek(fs, repeat, -1, ma_seek_origin_start) == MA_BAD_SEEK &&
        ma_vfs_tell(fs, repeat, &pos) == MA_SUCCESS && pos == ma_int64(info.sizeInBytes) &&
        ma_vfs_seek(fs, repeat, 0, ma_seek_origin_start) == MA_SUCCESS &&
        ma_vfs_seek(fs, repeat, 1, ma_seek_origin_current) == MA_SUCCESS &&
        ma_vfs_read(fs, repeat, data, 3, &n) == MA_SUCCESS && n == 3 &&
        std::memcmp(data, "LaC", 3) == 0 &&
        ma_vfs_tell(fs, intro, &pos) == MA_SUCCESS && pos == 4;
    const auto first = ma_vfs_close(fs, intro);
    const auto second = ma_vfs_close(fs, repeat);
    return ok && first == MA_SUCCESS && second == MA_SUCCESS;
}

bool checkStereo(ma_engine& engine, const char* path) {
    using Tsukino::Audio::detail::OpenMusicVoice;
    for (float pan : {-.6f, .6f}) {
        ma_sound hit{};
        const auto pitch = 1.f + .03f * pan;
        if (OpenMusicVoice(&engine, path, MA_SOUND_FLAG_DECODE, nullptr, false, {}, &hit, pan, pitch)
            != MA_SUCCESS) return false;
        float pcm[1024]{};
        ma_uint64 count{};
        const bool ok = ma_sound_start(&hit) == MA_SUCCESS &&
                        ma_engine_read_pcm_frames(&engine, pcm, 512, &count) == MA_SUCCESS &&
                        count == 512 && std::abs(ma_sound_get_pitch(&hit) - pitch) < .0001f;
        ma_sound_uninit(&hit);
        float left = 0.f, right = 0.f;
        for (int i = 128; i < 512; ++i) {
            left += std::abs(pcm[2 * i]);
            right += std::abs(pcm[2 * i + 1]);
        }
        if (!ok || std::min(left, right) <= 0.f ||
            (pan < 0.f ? left <= 1.5f * right : right <= 1.5f * left)) return false;
    }
    ma_sound loop{};
    if (OpenMusicVoice(&engine, path, MA_SOUND_FLAG_DECODE, nullptr, true, {}, &loop, .5f, .78f)
        != MA_SUCCESS) return false;
    const bool unchanged = ma_sound_get_pan(&loop) == 0.f && ma_sound_get_pitch(&loop) == 1.f;
    ma_sound_uninit(&loop);
    return unchanged;
}

bool testRate(const char* path, unsigned rate, ma_vfs* fs) {
    auto setup = ma_engine_config_init();
    setup.pResourceManagerVFS = fs;
    setup.noDevice = MA_TRUE;
    setup.channels = 2;
    setup.sampleRate = rate;
    ma_engine engine{};
    if (ma_engine_init(&setup, &engine) != MA_SUCCESS) return false;
    bool ok = checkStereo(engine, path);
    if (!ok) std::fprintf(stderr, "Stereo voice routing failed at %u Hz\n", rate);
    for (auto mode : {MA_SOUND_FLAG_DECODE, MA_SOUND_FLAG_STREAM}) {
        constexpr Loop marked{18000, 72000, fileRate};
        ok = ok && check(engine, path, mode, true, marked, 18000, 72000)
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
    ma_vfs_callbacks streams{};
    Tsukino::Audio::detail::InstallAudioStreams(streams);
    if (argc != 2 || !independentVoices(&streams, argv[1])) {
        std::fprintf(stderr, "Score streams failed independent read, seek or EOF checks\n");
        return 1;
    }
    return testRate(argv[1], fileRate, &streams) && testRate(argv[1], 44100, &streams) ? 0 : 1;
}
