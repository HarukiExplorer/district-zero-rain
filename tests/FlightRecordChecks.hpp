#pragma once

#include "FlightRecord.hpp"
#include "Music.hpp"
#include "TechniquePracticeChecks.hpp"

#include <limits>
#include <sstream>
#include <stdexcept>

namespace neon::flight_record_tests {

inline void check() {
    technique_practice_tests::check();
    const auto require = [](bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
    };
    const auto read = [](const char* text) {
        std::istringstream file(text);
        return FlightRecord::read(file);
    };
    const auto oldest = read("1200 1");
    require(oldest.bestFor(Difficulty::Normal) == 1200 && oldest.muted && oldest.musicLevel == 10 &&
            oldest.pilot == Pilot::Nagi && oldest.difficulty == Difficulty::Normal, "Oldest pilot record lost settings");
    const auto levels = read("2000 0 2 8");
    require(levels.musicLevel == 2 && levels.effectsLevel == 8 && levels.bestFor(Difficulty::Normal) == 2000,
            "Four-field pilot record lost its volume settings");
    auto record = read("7300 0 3 6 2\n");
    require(record.pilot == Pilot::Shion && record.musicLevel == 3 && record.effectsLevel == 6,
            "Legacy pilot or levels were lost");
    for (const auto level : allDifficulties)
        require(record.bestFor(level) == (level == Difficulty::Normal ? 7300 : 0),
                "A legacy record escaped the Normal table");

    Game game;
    game.screen = Screen::Playing;
    for (const auto level : allDifficulties) {
        game.difficulty = level;
        game.player.score = 10000 + static_cast<int>(difficultyIndex(level)) * 80;
        record.capture(game, false, 2, 5);
        require(record.bestFor(level) == game.player.score, "Score landed in the wrong difficulty table");
    }
    const auto records = record.bestScores;
    game.player.score = 999999;
    game.difficulty = Difficulty::Hard;
    game.practice = true;
    game.pilot = Pilot::Kohaku;
    record.capture(game, true, 7, 8);
    require(record.bestScores == records && record.displayedBest(game) == record.bestFor(Difficulty::Hard),
            "A practice session replaced or displayed a campaign best");
    game.practice = false;
    game.screen = Screen::DifficultySelect;
    game.difficulty = Difficulty::Easy;
    record.capture(game, false, 1, 2);
    require(record.bestScores == records && record.displayedBest(game) == record.bestFor(Difficulty::Easy) &&
            music::selectedTrack(game) == music::CelticDanmaku, "Difficulty menu imported a past sortie or switched music");

    std::stringstream saved;
    record.write(saved);
    const auto restored = FlightRecord::read(saved);
    Game reopened;
    restored.restoreSelections(reopened);
    require(restored == record && reopened.difficulty == Difficulty::Easy && reopened.pilot == Pilot::Kohaku,
            "Restart lost a difficulty score, choice or pilot");
    Input selectExtra;
    selectExtra.menu.openExtra=true;
    reopened.update(1.f/60.f,selectExtra);
    reopened.screen=Screen::Victory;
    reopened.player.score=140000;
    record.capture(reopened,false,1,2);
    require(record.extraBest==140000 && record.bestScores==records && record.difficulty==Difficulty::Easy,
            "An Extra score replaced a story score or its difficulty selection");
    std::stringstream extraFile;
    record.write(extraFile);
    require(FlightRecord::read(extraFile)==record,"The independent Extra record did not survive a reboot");
    const auto corrupt = read("-8 5 -100 101 71\ndifficulties-v1 177 -77 9 6000000000");
    require(corrupt.bestFor(Difficulty::Easy) == 0 && corrupt.bestFor(Difficulty::Normal) == 9 &&
            corrupt.bestFor(Difficulty::Hard) == std::numeric_limits<int>::max() &&
            corrupt.bestFor(Difficulty::Ultimate) == 0 && corrupt.difficulty == Difficulty::Normal &&
            corrupt.musicLevel == 0 && corrupt.effectsLevel == 10 && corrupt.pilot == Pilot::Nagi,
            "A damaged or partial record produced an invalid selection or score");
}

} // namespace neon::flight_record_tests
