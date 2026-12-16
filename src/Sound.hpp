#pragma once

#include "ListeningRoom.hpp"
#include <memory>

namespace Tsukino::EngineIntegration { struct EngineContext; }

namespace neon {

class Game;

class Sound {
public:
    explicit Sound(Tsukino::EngineIntegration::EngineContext& context);
    ~Sound();
    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;

    // Call once after each simulation tick, while its events are still available.
    music::Readout update(const Game& game, float deltaTime = 1.0f / 60.0f);
    void setLevels(int music, int effects);
    void previewEffects(float gain = 1.f);
    void toggleMute();
    bool muted() const;
    bool playingScore(const Game& game) const;
    bool effectsReady() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace neon
