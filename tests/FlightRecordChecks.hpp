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
    {
        Game game;
        for(int sector=1;sector<=ExtraSector;++sector) for(const auto rank:allDifficulties) {
            if(sector==ExtraSector && rank!=Difficulty::Ultimate) continue;
            for(bool mid : {false,true}) {
                const auto& target=mid?midbossFor(sector):bossFor(sector);
                for(int bar=1;bar<=target.phases;++bar) {
                    const int goal=(sector+bar+int(rank)+int(mid))%4;
                    if(goal==0) continue;
                    require(game.encounters.mark(sector,rank,mid,bar,false,true),"First clear was lost");
                    if(goal>=2) require(game.encounters.mark(sector,rank,mid,bar,true,true),"A clean retry did not upgrade a bar");
                    if(goal==3) require(game.encounters.mark(sector,rank,mid,bar,true,false),"Clean sortie did not earn a gold seal");
                    require(!game.encounters.mark(sector,rank,mid,bar,false,false) &&
                            game.encounters.marks(sector,rank,mid).grade(bar)==BarGrade(goal),
                            "A later failure downgraded a seal");
                }
            }
        }
        FlightRecord record;
        record.capture(game,true,4,3);
        record.extraBest=3200;
        std::stringstream stream;
        record.write(stream);
        const auto restored=FlightRecord::read(stream);
        Game replay;
        restored.restoreSelections(replay);
        require(record==restored && replay.encounters==game.encounters,
                "Saving mixed up a stage, difficulty, midboss or Extra bar");
        const std::string prefix="123 0 8 7 0\ndifficulties-v1 1 0 123 0 0 0\ntechniques-v15 0\nextra-best-v1 432\n";
        const auto damaged=read((prefix+
            "encounter-v1 9 2 1 1 1 0\nencounter-v1 1 -1 0 1 0 0\nencounter-v1 1 1 0 15 7 0\n"
            "encounter-v1 1 1 0 1 2 0\nencounter-v1 1 0 0 1 1 2\nencounter-v1 6 2 0 4 4 4\n"
            "encounter-v1 1 0 1 2 0\nencounter-v1 6 4 0 512 512 0\n").c_str());
        EncounterLog expected;
        expected.mark(ExtraSector,Difficulty::Ultimate,false,10,true,true);
        require(damaged.encounters==expected && damaged.bestFor(Difficulty::Normal)==123 && damaged.extraBest==432,
                "An invalid encounter row changed another record");
    }
    const auto oldest = read("1200 1");
    require(oldest.bestFor(Difficulty::Normal) == 1200 && oldest.muted && oldest.settings.music() == 10 &&
            oldest.pilot == Pilot::Nagi && oldest.difficulty == Difficulty::Normal, "Oldest pilot record lost settings");
    const auto levels = read("2000 0 2 8");
    require(levels.settings.music() == 2 && levels.settings.effects() == 8 && levels.bestFor(Difficulty::Normal) == 2000,
            "Four-field pilot record lost its volume settings");
    {
        Game setup;
        constexpr float dt=1.f/60.f;
        Input open,close,right,left;
        open.menu.options=true;
        close.menu.back=true;
        right.menu.horizontal=1;
        left.menu.horizontal=-1;
        setup.update(dt,open);
        setup.update(dt,left);
        require(setup.options.open && setup.settings.music()==9 && setup.screen==Screen::Title,
                "Setting a title volume launched a game");
        for (const auto key : {Setting::AutoShot,Setting::Core,Setting::Shade,Setting::Glow,Setting::Shake,Setting::Rumble,Setting::Reentry}) {
            Input step=setup.settings.get(key)>0 ? left : right;
            step.menu.setting=key;
            setup.update(dt,step);
        }
        const auto preset=setup.settings;
        require(preset.firing(false) && !preset.firing(true) && preset.alwaysShowCore() && preset.shade()>0.f &&
                preset.glow()<1.f && preset.shake()<1.f && preset.rumble()<1.f && preset.reentryDuration()==0.f,
                "An assistance control did not change");
        setup.update(dt,close);
        setup.startPractice(1);
        setup.update(dt,{});
        require(setup.settings==preset && setup.player.firing && !setup.shots.empty(),"Auto shot did not survive a sortie");
        setup.update(dt,Input{.fire=true});
        require(!setup.player.firing,"Held fire cannot interrupt automatic shots");
        setup.update(dt,Input{.pause=true});
        const float at=setup.elapsed;
        setup.update(dt,open);
        for(int i=0;i<15;++i) setup.update(dt,left);
        setup.update(dt,close);
        require(setup.screen==Screen::Paused && !setup.options.open && setup.elapsed==at &&
                setup.settings.music()==0,"Editing options unpaused the flight or passed the volume limit");
        FlightRecord saved;
        saved.capture(setup,false,0,10);
        std::stringstream stream;
        saved.write(stream);
        Game restored;
        FlightRecord::read(stream).restoreSelections(restored);
        require(restored.settings==setup.settings && !restored.options.open,"Flight settings did not survive a reboot");
        auto damaged=stream.str();
        damaged.replace(damaged.find("controls-v1"),std::string::npos,"controls-v1 1 1 1 -5");
        const auto recovered=read(damaged.c_str());
        require(recovered.settings.music()==0 && !recovered.settings.firing(false) && !recovered.settings.alwaysShowCore(),
                "A truncated controls row silently enabled automatic shots");
    }
    auto record = read("7300 0 3 6 2\n");
    require(record.pilot == Pilot::Shion && record.settings.music() == 3 && record.settings.effects() == 6,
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

    // Closing the window between districts must bank the score before the next launch.
    for(bool extra:{false,true}) {
        auto savedAtExit=record;
        Game cleared;
        cleared.screen=Screen::SectorClear;
        cleared.difficulty=Difficulty::Ultimate;
        cleared.extra=extra;
        cleared.player.score=98200;
        savedAtExit.capture(cleared,false,7,8);
        std::stringstream disk;
        savedAtExit.write(disk);
        auto next=FlightRecord::read(disk);
        require(next.extraBest==(extra?98200:record.extraBest) &&
                next.bestFor(Difficulty::Ultimate)==(extra?record.bestFor(Difficulty::Ultimate):98200),
                "Closing on a district result lost the high score or mixed Extra into the campaign table");
    }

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
            corrupt.settings.music() == 0 && corrupt.settings.effects() == 10 && corrupt.pilot == Pilot::Nagi,
            "A damaged or partial record produced an invalid selection or score");
}

} // namespace neon::flight_record_tests
