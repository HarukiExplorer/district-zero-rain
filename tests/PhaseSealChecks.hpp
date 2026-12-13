#pragma once
#include "ReentryChecks.hpp"

#include "DistrictBosses.hpp"
#include "FlightLayout.hpp"
#include "Menu.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace neon::phase_seal_tests {

inline void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

inline void check() {
    constexpr float tick = 1.f / 60.f;
    Input open, direct, confirm, bomb, pause, back;
    open.menu.openPractice = true;
    direct.menu.practiceStart = PracticeStart::Guardian;
    confirm.start = true;
    bomb.bomb = true;
    pause.pause = true;
    back.menu.back = true;

    {
        Game road;
        road.startPractice(1);
        require(launchCanopyProgress(road)==0.f, "Old Quarter lost its opening cockpit");
        for(int f=0;f<18;++f) road.update(tick,{});
        const float half=launchCanopyProgress(road);
        require(half>.48f && half<.60f,"Old Quarter canopy stopped moving");
        for(int f=0;f<18;++f) road.update(tick,{});
        require(launchCanopyProgress(road)==1.f,"Cockpit covered the first patrol");
    }
    for(const auto start : {PracticeStart::Midboss,PracticeStart::Guardian}) {
        Game drill;
        drill.update(tick,open);
        Input row;
        row.menu.practiceStage=1;
        row.menu.practiceStart=start;
        drill.update(tick,row);
        drill.update(tick,confirm);
        drill.update(tick,{});
        drill.update(tick,confirm);
        require(drill.bossIntro.active() && drill.elapsed==0.f,"Expected a fresh practice launch");
        for(int f=0;f<125;++f) {
            require(launchCanopyProgress(drill)==1.f,"Title artwork covered a direct boss encounter");
            drill.update(tick,{});
        }
    }

    for (auto [width,height] : {std::pair{540,720}, std::pair{1280,720}}) {
        const auto view = practiceViewport(width,height);
        for (const bool fromBoss : {false,true}) {
            const auto& btn = fromBoss ? GuardianButton : ApproachButton;
            const int x = std::lround(view.x + (btn.x + btn.width*.5f)*view.scale);
            const int y = std::lround(view.y + (btn.y + btn.height*.5f)*view.scale);
            require(menuAt(Screen::PracticeSelect,x,y,width,height) ==
                    (fromBoss ? MenuCommand::PracticeGuardian : MenuCommand::PracticeApproach),
                    "Practice starting point cannot be selected with a pointer");
        }
    }

    for (int district = 1; district <= FinalSector; ++district) {
        Game game;
        game.update(tick,open);
        game.update(tick,direct);
        require(game.screen == Screen::PracticeSelect && game.practicePlan.direct(),
                "Selecting the starting point prematurely confirmed the district");
        Input row;
        row.menu.practiceStage = district;
        game.update(tick,row);
        game.update(tick,confirm);
        game.update(tick,{});
        game.update(tick,confirm);
        require(game.screen == Screen::Playing && game.practicePlan.direct() && game.bossPhase == 1 &&
                game.enemies.size() == 1 && game.enemies.front().kind == EnemyKind::Boss &&
                game.midbossCleared() && game.player.power == 3 && game.recordScore() == 0,
                "Boss practice did not start a fresh scoring-isolated guardian encounter");
        const auto waitForControl = [&]() {
            for (int i = 0; i < 250 && (game.bossIntro.active() || game.phaseBreak > 0.f); ++i)
                game.update(tick,{});
            require(!game.bossIntro.active() && game.phaseBreak == 0.f, "Boss failed to expose its new bar");
        };
        const auto phases = bossFor(district).phases;
        int won = 0;
        for (int phase = 1; phase <= phases; ++phase) {
            waitForControl();
            require(game.phaseSeal.eligible && game.phaseSeal.attempted == phase &&
                    !phaseTitle(district,phase).empty(), "A fresh boss bar has no challenge");
            const bool clean = !(district == 4 && phase == 1) && !(district == 5 && phase == 2);
            if (!clean) {
                if (district == 5) {
                    game.player.invulnerable = 0;
                    game.bullets.push_back({game.player.pos,{},BulletKind::Orb,3.f});
                    game.update(tick,{});
                    require(!game.phaseSeal.eligible && game.player.deathbombTime > 0.f,
                            "Contact must spoil the current capture even during the deathbomb window");
                }
                game.update(tick,bomb);
                require(!game.phaseSeal.eligible, "A bomb preserved the phase bonus");
            }
            game.update(tick,pause);
            game.update(.25f,{});
            require(game.phaseSeal.eligible == clean, "Pausing changed the current phase challenge");
            game.update(tick,pause);
            reentry_tests::finishCountdown(game);
            const int before = game.player.score;
            const Enemy& boss = game.enemies.front();
            game.shots.insert(game.shots.end(),boss.hp + 3,PlayerShot{boss.pos,{}});
            game.update(tick,{});
            if (clean) ++won;
            require(game.encounters.marks(district,game.difficulty,false).grade(phase)==
                    (clean?BarGrade::Rehearsed:BarGrade::Cleared) && game.phaseSeal.newDecodes==won &&
                    game.phaseSeal.decoded.test(phase-1)==clean,
                    "A broken seal was promoted to a clean clear");
            const int award = (district + phase)*750; // Normal
            const int phaseChange = phase < phases ? 1500 : 0;
            const auto successes = std::count_if(game.events.begin(),game.events.end(),[&](const Event& e) {
                return e.kind == EventKind::PhaseDecoded && e.value == award;
            });
            require(successes == int(clean) && game.phaseSeal.taken == won &&
                    game.player.score == before + phaseChange + (clean ? award : 0),
                    "Bonus was missing, duplicated, or carried over from the previous bar");
        }
        for (int i = 0; i < (BossFinale+DepartureDuration+.1f)/tick && game.screen == Screen::Playing; ++i)
            game.update(tick,{});
        require(game.screen == Screen::PracticeClear && game.phaseSeal.attempted == phases &&
                !game.phaseSeal.eligible && game.recordScore() == 0, "Practice results escaped into campaign scores");
        game.update(tick,confirm);
        require(game.bossPhase == 1 && game.phaseSeal.attempted == 1 && game.phaseSeal.taken == 0 &&
                game.player.score == 0, "Retry failed to restart at the chosen boss with fresh seals");
        game.update(tick,pause);
        game.update(tick,back);
        require(game.screen == Screen::PracticeSelect && game.practicePlan.direct() && game.practiceSector == district,
                "Returning from boss practice lost the chosen starting point");
        game.update(tick,back);
        game.update(tick,confirm);
        require(game.screen == Screen::DifficultySelect && !game.practicePlan.direct() && !game.practice,
                "Boss-only training leaked into a subsequent campaign");
    }
}

} // namespace neon::phase_seal_tests
