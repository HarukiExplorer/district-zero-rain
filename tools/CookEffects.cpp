// Stereo edits made once at build time. Keep the cue player and sound files
// out of the real-time mixer's hot path. No new oscillator or noise sources.
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_stdinc.h>
#include "Acoustics.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
namespace fs = std::filesystem;
using namespace studio;

struct Layer {
    std::string_view recording;
    int in, at, length;          // Source offset, cue offset and duration, in ms.
    double speed, low, high;     // Playback ratio and passband in Hz.
    double trim, pan = 0.;       // Relative RMS in dB, stereo balance.
    int fade = 0;                // Release in ms, or automatic.
    double endSpeed = 0.;        // Optional varispeed sweep.
    Motion motion{};
    Body body{};
    int attack = 1;
    bool backwards = false;

    Layer pass(double via, double end, double turn, double depth = 0.) const {
        auto copy = *this;
        copy.motion = {via, end, turn, depth};
        return copy;
    }
    Layer ring(double hz, int decayMs, double amount) const {
        auto copy = *this;
        copy.body = {hz, decayMs, amount};
        return copy;
    }
    Layer swell(int riseMs, bool reverse = false) const {
        auto copy = *this;
        copy.attack = riseMs;
        copy.backwards = reverse;
        return copy;
    }
};
struct Cue {
    std::string_view name;
    double rms, peak;            // Final stereo dBFS targets.
    std::vector<Layer> layers;
    Send space{};
};

#include "EffectScore.inl"

Sound load(const fs::path& file) {
    SDL_AudioSpec format{};
    Uint8* data = nullptr;
    Uint32 size = 0;
    if (!SDL_LoadWAV(reinterpret_cast<const char*>(file.u8string().c_str()), &format, &data, &size))
        throw std::runtime_error("Cannot read " + file.filename().string());
    std::unique_ptr<Uint8, decltype(&SDL_free)> storage(data, SDL_free);
    if (format.channels != 2 || format.freq != Rate || format.format != SDL_AUDIO_S16LE ||
        !size || size % 4 || size > 4 * Rate * 15)
        throw std::runtime_error("Expected a 48 kHz stereo PCM16 cue: " + file.filename().string());
    Sound audio(size / 4);
    for (auto& frame : audio) for (double& v : frame) {
        v = static_cast<std::int16_t>(data[0] | data[1] << 8) / 32768.;
        data += 2;
    }
    return audio;
}

void save(const fs::path& file, const Sound& audio) {
    std::ofstream stream(file, std::ios::binary);
    stream.exceptions(std::ios::badbit | std::ios::failbit);
    const auto u16 = [&](std::uint16_t v) { stream.put(char(v & 255)); stream.put(char(v >> 8)); };
    const auto u32 = [&](std::uint32_t v) { u16(std::uint16_t(v)); u16(std::uint16_t(v >> 16)); };
    const auto bytes = std::uint32_t(audio.size() * 4);
    stream << "RIFF"; u32(36 + bytes);
    stream << "WAVEfmt "; u32(16); u16(1); u16(2); u32(Rate); u32(Rate * 4); u16(4); u16(16);
    stream << "data"; u32(bytes);
    for (const auto& frame : audio) for (double v : frame) {
        if (!std::isfinite(v) || std::abs(v) >= 1.) throw std::runtime_error("Invalid output sample");
        u16(std::uint16_t(std::lround(v * 32767.)));
    }
    stream.close();
}

// Second-order Butterworth sections. Reject rumble and isolate the material
// of each recording before balancing transients against the longer tails.
void filter(Sound& audio, double hz, bool highPass) {
    const double w = 2. * std::numbers::pi * hz / Rate;
    const double c = std::cos(w), alpha = std::sin(w) / std::numbers::sqrt2;
    const double sign = highPass ? -1. : 1.;
    const double b0 = .5 * (1. - sign * c) / (1. + alpha);
    const double a1 = -2. * c / (1. + alpha), a2 = (1. - alpha) / (1. + alpha);
    Frame z1{}, z2{};
    for (auto& frame : audio) for (int ch = 0; ch < 2; ++ch) {
        const double x = b0 * frame[ch];
        frame[ch] = x + z1[ch];
        z1[ch] = 2. * sign * x - a1 * frame[ch] + z2[ch];
        z2[ch] = x - a2 * frame[ch];
    }
}

double rms(const Sound& audio) {
    double energy = 0.;
    for (const auto& frame : audio) for (double v : frame) energy += v * v;
    return std::sqrt(energy / (2. * audio.size()));
}

void addLayer(Sound& mix, const Layer& part, const Sound& source) {
    if (part.at < 0 || part.in < 0 || part.length < 2 || part.speed <= 0. ||
        part.low <= 0. || part.low >= part.high || part.high >= Rate / 2 || part.attack < 1)
        throw std::runtime_error("Invalid recording edit: " + std::string(part.recording));
    const int start = samples(part.at);
    const int count = samples(part.length);
    const double end = part.endSpeed > 0. ? part.endSpeed : part.speed;
    double pos = samples(part.in);
    Sound layer;
    layer.reserve(count);
    for (int n = 0; n < count && pos < double(source.size() - 1); ++n) {
        const auto i = std::size_t(pos);
        const double fraction = pos - double(i);
        const auto& a = source[i];
        const auto& b = source[i + 1];
        layer.push_back({std::lerp(a[0],b[0],fraction), std::lerp(a[1],b[1],fraction)});
        pos += std::lerp(part.speed, end, double(n) / count);
    }
    if (layer.size() < samples(2)) throw std::runtime_error("Empty cut: " + std::string(part.recording));
    if (part.backwards) std::reverse(layer.begin(), layer.end());
    filter(layer, part.low, true);
    filter(layer, part.high, false);
    if (part.body.amount) {
        layer.resize(count); // let the struck material ring beyond the end of the recording
        resonate(layer, part.body);
    }
    travel(layer,part.pan,part.motion);
    const int length = int(layer.size());
    const int release = std::min(length / 2, part.fade ? samples(part.fade) : std::clamp(length / 3, samples(6), samples(105)));
    const int attack = std::min(samples(part.attack), length / 2);
    for (int n = 0; n < length; ++n) {
        const double edge = std::min({1., double(n)/attack, double(length-1-n)/release});
        const double window = edge * edge * (3. - 2. * edge);
        for (double& v : layer[n]) v *= window;
    }
    const double level = rms(layer);
    if (level < .00001) throw std::runtime_error("Silent cut: " + std::string(part.recording));
    const double gain = amplitude(part.trim) / level;
    if (mix.size() < start + layer.size()) mix.resize(start + layer.size());
    for (int n = 0; n < length; ++n) {
        auto& frame = mix[start + n];
        frame[0] += gain * layer[n][0];
        frame[1] += gain * layer[n][1];
    }
}

void master(Sound& mix, const Cue& cue) {
    const auto directFrames = mix.size();
    if (!directFrames) throw std::runtime_error("Empty cue");
    reflect(mix, cue.space);
    // Keep the low end coherent on headphones and mono speakers.
    Sound bass = mix;
    filter(bass, 155., false);
    std::reverse(bass.begin(), bass.end());
    filter(bass, 155., false);
    std::reverse(bass.begin(), bass.end());
    for (std::size_t i = 0; i < mix.size(); ++i) {
        const double side = .5 * (bass[i][0] - bass[i][1]);
        mix[i][0] -= side;
        mix[i][1] += side;
    }
    const double level = std::sqrt(energy(mix) / (2. * directFrames));
    if (!(level > .0001)) throw std::runtime_error("Empty mix");
    const double gain = amplitude(cue.rms) / level, ceiling = amplitude(cue.peak);
    // Stereo-linked peak control with a 2 ms look-ahead and 33 ms recovery.
    std::vector<double> reduction(mix.size());
    for (std::size_t i = 0; i < mix.size(); ++i) {
        const auto& s = mix[i];
        const double peak = gain * std::max(std::abs(s[0]),std::abs(s[1]));
        reduction[i] = peak > ceiling ? 1. - ceiling / peak : 0.;
    }
    const double ahead = std::exp(-1. / samples(2)), recover = std::exp(-1. / samples(33));
    for (auto i = mix.size() - 1; i; --i)
        reduction[i-1] = std::max(reduction[i-1], reduction[i] * ahead);
    double hold = 0.;
    for (std::size_t i = 0; i < mix.size(); ++i) {
        hold = std::max(hold * recover, reduction[i]);
        const double edge = std::min({1., double(i) / samples(1), double(mix.size() - 1 - i) / samples(4)});
        for (double& v : mix[i]) v *= gain * (1. - hold) * edge;
    }
}
} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) try {
#else
int main(int argc, char* argv[]) try {
#endif
    if (argc < 4) throw std::runtime_error("Expected source directory, destination and cue names");
    const fs::path input(argv[1]), output(argv[2]);
    fs::create_directories(output);
    if (fs::equivalent(input, output)) throw std::runtime_error("Cue output must be separate from recordings");
    std::map<std::string_view, Sound> library;
    std::map<std::string_view, const Cue*> score;
    for (const auto& cue : Score) {
        if (!score.emplace(cue.name, &cue).second) throw std::runtime_error("Duplicate cue");
    }
    for (int i = 3; i < argc; ++i) {
        const std::string name = fs::path(argv[i]).string();
        const auto found = score.find(name);
        if (found == score.end()) throw std::runtime_error("Missing score for " + name);
        const auto& cue = *found->second;
        Sound mix;
        for (const auto& part : cue.layers) {
            auto& take = library[part.recording];
            if (take.empty()) take = load(input / (std::string(part.recording) + ".wav"));
            addLayer(mix, part, take);
        }
        master(mix, cue);
        save(output / (name + ".wav"), mix);
        score.erase(found);
    }
    if (!score.empty()) throw std::runtime_error("Unused cue: " + std::string(score.begin()->first));
    std::cout << "Mastered " << argc - 3 << " cues from " << library.size() << " recordings\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << "Sound mastering failed: " << e.what() << '\n';
    return 1;
}
