#pragma once

namespace neon {

enum class Ending { RollCall, Voices, Knocks, FirstTrain };

struct StoryState {
    bool carriageVoice{};
    bool gateLink{};

    constexpr Ending ending() const {
        if (carriageVoice && gateLink) return Ending::FirstTrain;
        if (carriageVoice) return Ending::Voices;
        if (gateLink) return Ending::Knocks;
        return Ending::RollCall;
    }
};

} // namespace neon
