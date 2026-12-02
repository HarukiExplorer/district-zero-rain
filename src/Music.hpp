#pragma once

#include "Game.hpp"

#include <array>
#include <cstddef>

namespace neon::music {

enum Track : std::size_t {
    Skyline, CelticDanmaku, Core1, Core2, Core3, Sunrise, Aftermath,
    OldQuarter, Viaduct, RelayDistrict, Tideworks, Cathedral,
    BossOldQuarter, BossViaduct, BossRelay, BossTideworks, BossCathedral,
    RollCallMusic, VoicesMusic, KnocksMusic, FirstTrainMusic, TrackCount
};

inline constexpr std::array<Track, FinalSector> StageTracks{OldQuarter, Viaduct, RelayDistrict, Tideworks, Cathedral};
inline constexpr std::array<Track, FinalSector> BossTracks{BossOldQuarter, BossViaduct, BossRelay, BossTideworks, BossCathedral};

inline Track selectedTrack(const Game& game) {
    if(game.extra) {
        switch(game.screen) {
        case Screen::SectorClear: case Screen::Victory: return Sunrise;
        case Screen::Dialogue: return game.epilogue ? Sunrise : CelticDanmaku;
        case Screen::Playing: case Screen::Paused:
            if(game.finale>0.f || game.departure>0.f) return Sunrise;
            if(game.bossPhase>0) return BossCathedral;
            if(game.midbossPhase>0) return BossRelay;
            return CelticDanmaku;
        default: break;
        }
    }
    if (!game.practice && game.sector == FinalSector &&
        (game.screen == Screen::Victory || game.screen == Screen::SectorClear || game.finale > 0.f || game.departure > 0.f || game.epilogue)) {
        switch (game.story.ending()) {
        case Ending::RollCall: return RollCallMusic;
        case Ending::Voices: return VoicesMusic;
        case Ending::Knocks: return KnocksMusic;
        case Ending::FirstTrain: return FirstTrainMusic;
        }
    }
    switch (game.screen) {
    case Screen::Title:
    case Screen::DifficultySelect:
    case Screen::PilotSelect:
    case Screen::Prologue:
    case Screen::TechniqueSelect:
    case Screen::PracticeSelect: return Skyline;
    case Screen::Victory: return Sunrise;
    case Screen::GameOver: return Aftermath;
    case Screen::Dialogue:
    case Screen::PracticeClear: return StageTracks.at(game.sector - 1);
    case Screen::SectorClear:
    case Screen::Playing:
    case Screen::Paused:
        // Phase one starts on the last radio click, while the camera is still returning.
        return (game.bossPhase > 0 ? BossTracks : StageTracks).at(game.sector - 1);
    }
    return Skyline;
}

}  // namespace neon::music
