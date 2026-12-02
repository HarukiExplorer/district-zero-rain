#pragma once

#include "CampaignDialogue.hpp"
#include "FlightRecord.hpp"
#include "Music.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace neon::extraFlightChecks {

inline void checkDawnSiren(Pilot pilot) {
    Game game;
    Input select,confirm;
    select.menu.openExtra=true;
    confirm.menu.pilot=pilot;
    confirm.start=true;
    game.update(1.f/60.f,select);
    game.update(1.f/60.f,confirm);
    int heard=0;
    // Hold advance for two ticks, release for one: finish typing and turn the page.
    for(int frame=0;frame<30 && game.screen==Screen::Prologue;++frame) {
        Input read;
        read.advance=frame%3<2;
        const int before=game.dialogueLine;
        game.update(1.f/60.f,read);
        const int count=static_cast<int>(std::count_if(game.events.begin(),game.events.end(),
            [](const Event& e){return e.kind==EventKind::DawnSiren;}));
        const bool openedWarning=game.screen==Screen::Prologue && game.dialogueLine!=before &&
            pilotDialogueLine(game.scene(),game.story,pilot,game.dialogueLine).soundsFloodSiren;
        if(count!=int(openedWarning)) throw std::runtime_error("Dawn siren did not coincide with the warning page");
        heard+=count;
    }
    if(heard!=1 || game.screen!=Screen::Playing || game.pilot!=pilot)
        throw std::runtime_error("The Extra prologue missed or repeated its siren");
}

inline void check() {
    constexpr float tick=1.f/60.f;
    const auto require=[](bool condition,const char* reason) {
        if(!condition) throw std::runtime_error(reason);
    };
    for(Pilot pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) checkDawnSiren(pilot);
    Game game;
    game.setFieldWidth(480.f);
    game.difficulty=Difficulty::Hard;
    Input extra,confirm,back;
    extra.menu.openExtra=true;
    confirm.start=true;
    back.menu.back=true;
    game.update(tick,extra);
    require(game.extra && game.screen==Screen::PilotSelect && game.difficulty==Difficulty::Ultimate,
            "Extra did not go directly from the title to the pilot roster");
    game.update(tick,back);
    require(!game.extra && game.screen==Screen::Title && game.difficulty==Difficulty::Hard,
            "Leaving Extra changed the campaign selection");
    game.update(tick,extra);
    game.update(tick,confirm);
    require(game.screen==Screen::Prologue && game.scene()==ExtraPrologueScene &&
            music::selectedTrack(game)==music::CelticDanmaku,"Missing Extra opening or title theme");
    bool roadBefore=false,roadAfter=false,midRadio=false,bossRadio=false,ending=false,scorecard=false;
    int midBars=0,guardianBars=0;
    for(int frame=0;frame<60*440 && game.screen!=Screen::Victory;++frame) {
        Input input;
        const bool encounterRadio=game.screen==Screen::Dialogue && !game.epilogue;
        if(game.screen==Screen::Dialogue || game.screen==Screen::Prologue) {
            input.advance=(frame%2==0);
            const int scene=game.scene();
            midRadio|=scene==ExtraMidbossScene;
            bossRadio|=scene==ExtraBossScene;
            ending|=scene==ExtraEpilogueScene;
            require(!dialogueFor(scene,game.story).empty(),"Missing radio lines in Extra");
            if(scene==ExtraMidbossScene || scene==ExtraBossScene)
                require(music::selectedTrack(game)==music::Observatory,"Extra encounter music started during the conversation");
            if(scene==ExtraEpilogueScene)
                require(music::selectedTrack(game)==music::RollCallMusic,"Extra epilogue lost its ending theme");
        } else if(game.screen==Screen::SectorClear) {
            scorecard=true;
            require(music::selectedTrack(game)==music::RollCallMusic,"Extra results interrupted the ending theme");
            input.start=true;
        } else if(game.screen==Screen::Playing) {
            require(game.extra && game.sector==ExtraSector && !game.practice,"Extra escaped into the campaign");
            game.player.invulnerable=5.f;
            const bool mid=game.midbossPhase>0;
            const int phase=mid ? game.midbossPhase : game.bossPhase;
            const auto kind=mid ? EnemyKind::Midboss : EnemyKind::Boss;
            if(game.finale>0.f || game.departure>0.f) {
                require(music::selectedTrack(game)==music::RollCallMusic,"Extra departure kept playing the battle theme");
            } else if(phase==0) {
                require(music::selectedTrack(game)==music::Observatory,"Extra road lost its dedicated flight theme");
            } else {
                const auto battleTheme=mid?music::BossRelay:music::BossObservatory;
                require(music::selectedTrack(game)==battleTheme,"Extra encounter selected the wrong battle theme");
            }
            for(auto& enemy:game.enemies) {
                if(enemy.kind!=EnemyKind::Midboss && enemy.kind!=EnemyKind::Boss) {
                    roadBefore|=!midRadio;
                    roadAfter|=game.midbossCleared() && !bossRadio;
                }
                if(phase==0 || enemy.kind!=kind || enemy.hp<=0 || game.phaseBreak>0.f) continue;
                int& bars=mid ? midBars : guardianBars;
                if(!enemy.techniqueActive && enemy.volley>0) {
                    require(enemy.maxHp==(mid?midbossFor(ExtraSector):bossFor(ExtraSector)).phaseHp(phase),
                            "Extra encounter used another district's health");
                    enemy.hp=enemy.maxHp/2+1;
                    game.shots.push_back({enemy.pos,{}});
                } else if(enemy.techniqueActive && bars<phase && enemy.volley>0 && enemy.sequence.kind==BossSignature::None) {
                    const auto& fired=game.bossDischarge.attack.signature;
                    require(phase==bars+1 && fired.kind==encounterTechnique(ExtraSector,phase,0,mid) &&
                            fired.kind!=BossSignature::None && game.bossDischarge.beat==fired.beats-1 &&
                            !phaseTitle(ExtraSector,phase,mid).empty(),"Extra skipped a named attack or a health bar");
                    ++bars;
                    enemy.hp=1;
                    game.shots.push_back({enemy.pos,{}});
                }
            }
        }
        game.update(tick,input);
        if(encounterRadio && game.screen==Screen::Playing) {
            const auto battleTheme=game.midbossPhase>0?music::BossRelay:music::BossObservatory;
            require(music::selectedTrack(game)==battleTheme,"The last Extra radio line did not start the encounter music");
            Input pause; pause.pause=true;
            game.update(tick,pause);
            require(game.screen==Screen::Paused && music::selectedTrack(game)==battleTheme,
                    "Pausing the Extra encounter handoff interrupted its battle theme");
            game.update(tick,confirm);
        }
    }
    require(game.screen==Screen::Victory && midBars==5 && guardianBars==10 && roadBefore && midRadio &&
            roadAfter && bossRadio && scorecard && ending,"Incomplete Extra flight");
    require(music::selectedTrack(game)==music::RollCallMusic,"Extra victory interrupted the ending theme");
    require(game.journal.empty(),"Extra polluted the campaign practice list");
    FlightRecord saved;
    saved.bestScores[difficultyIndex(Difficulty::Ultimate)]=765;
    saved.capture(game,false,7,8);
    std::stringstream file;
    saved.write(file);
    const auto loaded=FlightRecord::read(file);
    require(loaded.extraBest==game.player.score && loaded.extraBest>0 && loaded.bestFor(Difficulty::Ultimate)==765 &&
            loaded.difficulty==Difficulty::Hard,"Extra score or campaign rank did not survive a restart");
    game.update(tick,{}); game.update(tick,confirm);
    require(game.extra && game.screen==Screen::Playing && game.sector==ExtraSector && game.player.score==0,
            "Extra retry started the campaign");
    require(std::none_of(game.events.begin(),game.events.end(),[](const Event& e){return e.kind==EventKind::DawnSiren;}),
            "An Extra retry played the morning siren over the road");
    Input pause; pause.pause=true;
    game.update(tick,pause);
    require(game.screen==Screen::Paused && music::selectedTrack(game)==music::Observatory,
            "Pausing the Extra retry lost its flight theme");
    game.update(tick,back);
    require(game.screen==Screen::Title && !game.extra && game.difficulty==Difficulty::Hard,"Could not return from Extra");
}

} // namespace neon::extraFlightChecks
