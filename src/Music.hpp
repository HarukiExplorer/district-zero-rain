#pragma once

#include "Game.hpp"

#include <array>
#include <cstddef>

namespace neon::music {

enum Track : std::size_t {
    CelticDanmaku,
    OldQuarter, Viaduct, RelayDistrict, Tideworks, Cathedral, Observatory,
    BossOldQuarter, BossViaduct, BossRelay, BossTideworks, BossCathedral, BossObservatory,
    RollCallMusic, VoicesMusic, KnocksMusic, FirstTrainMusic, TrackCount
};

inline constexpr std::array<Track, ExtraSector> StageTracks{OldQuarter, Viaduct, RelayDistrict, Tideworks, Cathedral, Observatory};
inline constexpr std::array<Track, ExtraSector> BossTracks{BossOldQuarter, BossViaduct, BossRelay, BossTideworks, BossCathedral, BossObservatory};

inline Track selectedTrack(const Game& game) {
    if(game.training.testing()) return CelticDanmaku;
    if(game.extra) {
        switch(game.screen) {
        case Screen::SectorClear: case Screen::Victory: return RollCallMusic;
        case Screen::Dialogue: return game.epilogue ? RollCallMusic : Observatory;
        case Screen::Playing: case Screen::Paused:
            if(game.finale>0.f || game.departure>0.f) return RollCallMusic;
            if(game.midbossPhase>0) return BossRelay;
            break;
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
    case Screen::PracticeSelect: return CelticDanmaku;
    case Screen::Victory: return RollCallMusic;
    case Screen::GameOver: return VoicesMusic;
    case Screen::Dialogue:
    case Screen::PracticeClear: return StageTracks.at(game.sector - 1);
    case Screen::SectorClear:
    case Screen::Playing:
    case Screen::Paused:
        // Phase one starts on the last radio click, while the camera is still returning.
        return (game.bossPhase > 0 ? BossTracks : StageTracks).at(game.sector - 1);
    }
    return CelticDanmaku;
}

}  // namespace neon::music
