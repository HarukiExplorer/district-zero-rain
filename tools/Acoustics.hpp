#pragma once

// Offline acoustics for CookEffects. All excitation comes from the supplied
// recordings. These delay lines and filters never run on the game audio thread.
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace studio {

constexpr int Rate = 48000;
constexpr int samples(int ms) { return ms * (Rate / 1000); }
inline double amplitude(double db) { return std::pow(10., db / 20.); }
using Frame = std::array<double, 2>;
using Sound = std::vector<Frame>;

inline double energy(const Sound& audio) {
    double sum = 0.;
    for (const auto& f : audio) sum += f[0]*f[0] + f[1]*f[1];
    return sum;
}

// A short, recorded strike excites a material. A pair of poles controls its
// centre frequency and decay time. Blend by energy so the same instruction
// works for a tiny metal click and the much louder pressure recordings.
struct Body {
    double frequency = 0.;
    int decay = 0; // milliseconds to -60 dB
    double amount = 0.;
};

inline void resonate(Sound& audio, Body body) {
    if (!body.amount) return;
    if (body.frequency < 25. || body.frequency > 12000. || body.decay <= 0 ||
        body.decay > 2500 || !(body.amount > 0. && body.amount <= 1.))
        throw std::runtime_error("Invalid material resonance");
    const double pole = std::exp(std::log(.001) / samples(body.decay));
    const double k = 2. * pole * std::cos(2. * std::numbers::pi * body.frequency / Rate);
    Sound wet(audio.size());
    Frame prev{}, prev2{}, x1{}, x2{};
    for (std::size_t i = 0; i < audio.size(); ++i) {
        for (int ch = 0; ch < 2; ++ch)
            wet[i][ch] = audio[i][ch] - x2[ch] + k * prev[ch] - pole * pole * prev2[ch];
        x2 = x1;
        x1 = audio[i];
        prev2 = prev;
        prev = wet[i];
    }
    const double level = std::sqrt(energy(audio) / std::max(energy(wet), 1.e-15));
    for (std::size_t i = 0; i < audio.size(); ++i) for (int ch = 0; ch < 2; ++ch)
        audio[i][ch] = std::lerp(audio[i][ch], wet[i][ch] * level, body.amount);
}

// Azimuth over one moving detail, independent of the pitch sweep. The
// nearest point can be much earlier than the end of a fly-by. Keep the dry
// source in front at zero and only delay the far ear, never the muzzle.
struct Motion {
    double via{}, end{}, turn{}; // fraction of the recording at the nearest point
    double depth{};              // air absorption before/after the pass
};

inline double ease(double x) { return x * x * (3. - 2. * x); }

inline void travel(Sound& audio, double start, Motion path) {
    if (std::abs(start)>1. || std::abs(path.via)>1. || std::abs(path.end)>1. ||
        path.depth < 0. || path.depth > 1. || path.turn < 0. || path.turn >= 1.)
        throw std::runtime_error("Invalid sound path");
    if (!path.turn) {
        const Frame gains{std::sqrt(1. - start), std::sqrt(1. + start)};
        for (auto& f : audio) for (int ch = 0; ch < 2; ++ch) f[ch] *= gains[ch];
        return;
    }
    // A short fractional delay and a high-frequency shadow give direction
    // even at low playback level. Centre the deepest bass in the final pass.
    Sound direct(audio);
    Frame shadow{}, air{};
    constexpr double earDelay = .00046 * Rate;
    const double shadowRate = 1. - std::exp(-2. * std::numbers::pi * 2200. / Rate);
    for (std::size_t i = 0; i < audio.size(); ++i) {
        const double t = double(i) / (audio.size() - 1);
        const double u = t < path.turn ? (t - path.turn) / path.turn : (t - path.turn) / (1. - path.turn);
        const double a = ease(std::abs(u));
        const double x = std::lerp(path.via, u < 0. ? start : path.end, a);
        const double d = path.depth * a;
        const double airRate = 1. - std::exp(-2. * std::numbers::pi * (15000. - 13300. * d) / Rate);
        for (int ch = 0; ch < 2; ++ch) {
            const double nearSide = ch ? x : -x;
            const double far = std::max(0., -nearSide);
            const double pos = double(i) - earDelay * far;
            const auto j = std::size_t(std::max(0., pos));
            const double v = pos < 0. ? 0. : std::lerp(direct[j][ch], direct[std::min(j+1,direct.size()-1)][ch], pos-j);
            shadow[ch] += (v - shadow[ch]) * shadowRate;
            air[ch] += (std::lerp(v,shadow[ch],.81 * far) - air[ch]) * airRate;
            audio[i][ch] = air[ch] * std::sqrt(1. + .82 * nearSide) * (1. - .71 * d);
        }
    }
}

enum class Room { Dry, Canopy, Alley, Span, Tower, Sluice, Nave, Dome, Open };
struct Send {
    Room room = Room::Dry;
    double db = -14.;
};
struct Space {
    int firstMs, decayMs;
    double size, highCut, diffusion;
};

constexpr Space geometry(Room room) {
    switch(room) {
    case Room::Canopy: return { 2,  100, .21, 5900., .54}; // cockpit glass
    case Room::Alley:  return {14,  410, .72, 3800., .65}; // shop fronts
    case Room::Span:   return {30,  445, 1.21, 5100., .40}; // underside of the viaduct
    case Room::Tower:  return {26,  795, 1.36, 6800., .78}; // steel mast
    case Room::Sluice: return {10,  910, .96, 1870., .94}; // submerged concrete
    case Room::Nave:   return {47, 1770, 1.82, 4010., 1.32};
    case Room::Dome:   return {37, 1350, 1.56, 7920., 1.02};
    case Room::Open:   return {58,  620, 1.92, 2600., .55};
    default: return {};
    }
}

// Four audible first reflections feed an eight-line diffuse field. A
// Householder matrix redistributes energy without gain. The feedback is
// set per line, so the requested decay is independent of room dimensions.
inline void reflect(Sound& mix, Send send) {
    if (send.room == Room::Dry) return;
    const auto room = geometry(send.room);
    if (!room.decayMs || !(send.db <= 0.)) throw std::runtime_error("Invalid room");
    struct Line {
        std::vector<double> delay;
        std::size_t read{};
        double gain{}, damped{};
    };
    std::array<Line,8> lines{};
    constexpr int lengths[]{577, 733, 877, 1033, 1217, 1409, 1619, 1847};
    for (int k = 0; k < 8; ++k) {
        auto& line = lines[k];
        line.delay.resize(std::size_t(lengths[k] * room.size) | 1u);
        line.gain = std::exp(std::log(.001) * line.delay.size() / samples(room.decayMs));
    }
    const int pre = samples(room.firstMs);
    const double damping = 1. - std::exp(-2. * std::numbers::pi * room.highCut / Rate);
    const double rumble = 1. - std::exp(-2. * std::numbers::pi * 164. / Rate);
    Frame hp{}, lp{};
    Sound wet(mix.size() + pre + samples(room.decayMs * 3 / 4));
    const auto tap = [&](int at, int ch, double gain, double value) {
        if (at < int(wet.size())) wet[at][ch] += gain * value;
    };
    for (int i = pre; i < int(wet.size()); ++i) {
        Frame input{};
        if (i-pre < int(mix.size())) input = mix[i-pre];
        for (int ch = 0; ch < 2; ++ch) {
            hp[ch] += (input[ch] - hp[ch]) * rumble;
            lp[ch] += (input[ch] - hp[ch] - lp[ch]) * damping;
        }
        tap(i, 0, .85, lp[1]);
        tap(i + pre / 3 + 17, 1, .82, lp[0]);
        tap(i + pre + 47, 1, .57, lp[1]);
        tap(i + pre * 5 / 3 + 73, 0, .52, lp[0]);
        double sum = 0.;
        for (auto& line : lines) {
            line.damped += (line.delay[line.read] - line.damped) * damping;
            sum += line.damped;
        }
        constexpr int signs[]{1,1,-1,-1,1,-1,-1,1};
        for (int k = 0; k < 8; ++k) {
            auto& line = lines[k];
            wet[i][(k/2)%2] += room.diffusion * .38 * line.damped;
            line.delay[line.read] = lp[k%2] * signs[k] + (.25 * sum - line.damped) * line.gain;
            if (++line.read == line.delay.size()) line.read = 0;
        }
    }
    // Meter reflected energy against the whole dry event. A lingering tail
    // must not make the mastering pass turn up the first transient.
    const double gain = amplitude(send.db) * std::sqrt(energy(mix) / std::max(1.e-15, energy(wet)));
    mix.resize(wet.size());
    for (std::size_t i = 0; i < mix.size(); ++i) for (int ch = 0; ch < 2; ++ch)
        mix[i][ch] += gain * wet[i][ch];
}

} // namespace studio
