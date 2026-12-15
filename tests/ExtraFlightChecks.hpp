#pragma once

#include "CampaignDialogue.hpp"
#include "FlightRecord.hpp"
#include "Music.hpp"
#include "FlightLayout.hpp"
#include "TechniquePreview.hpp"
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

inline void checkObservatoryDrills(const FlightRecord& book) {
    constexpr float tick=TechniquePreview::Tick;
    const auto require=[](bool ok,const char* reason){ if(!ok) throw std::runtime_error(reason); };
    require(book.journal.empty() && book.observatoryJournal.size()==15,"Extra did not preserve all 15 techniques after restart");
    Input open,patterns,confirm,back,pause,step;
    open.menu.openPractice=true; patterns.menu.techniques=true;
    confirm.start=true; back.menu.back=true; pause.pause=true; step.menu.direction=1;
    Game replay(126);
    book.restoreSelections(replay);
    replay.update(tick,open); replay.update(tick,patterns);
    require(replay.screen==Screen::TechniqueSelect && replay.observatoryPage && replay.techniqueCount()==15,
            "First Extra take was unreachable without campaign records");
    TechniquePreview preview;
    for(int i=0;i<15;++i) {
        const auto& t=book.observatoryJournal[14-i];
        require(t.valid() && t.midboss()==(i>=10) && t.phase==(i>=10?15-i:10-i) &&
                t.kind==encounterTechnique(ExtraSector,t.phase,0,t.midboss()),"Wrong Extra bar or machine");
        const auto& flight=preview.update(t,0.f,false);
        require(flight.extra && flight.practice && flight.sector==ExtraSector && flight.drillIndex==0 &&
                flight.practiceJournal().front()==t,"Extra preview borrowed another journal");
        if(i) replay.update(tick,step);
        replay.update(tick,confirm);
        require(replay.screen==Screen::Playing && replay.extra && replay.practice && replay.drillIndex==14-i &&
                replay.pilot==t.pilot && replay.player.power==t.power && replay.campaignDifficulty()==book.difficulty &&
                replay.difficulty==Difficulty::Ultimate && replay.recordScore()==0,
                "Extra drill lost the lock, difficulty or campaign selection");
        replay.player.invulnerable=30;
        for(int j=0;j<1200 && replay.drillResetIn<=0;++j) replay.update(tick,{});
        require(replay.drillResetIn>0 && replay.bossDischarge.attack.signature.kind==t.kind &&
                replay.bossDischarge.beat==t.beats-1 && replay.bullets.empty() && replay.player.lives==3,
                "Extra rehearsal cut a late beat, lost its counter or never finished");
        replay.update(tick,patterns);
        require(replay.drillResetIn<=0 && replay.drillIndex==14-i && replay.campaignDifficulty()==book.difficulty &&
                replay.practiceJournal()==book.observatoryJournal && replay.journal.empty(),"Retry changed the original lock");
        replay.update(tick,pause); replay.update(tick,back);
        require(replay.screen==Screen::TechniqueSelect && replay.observatoryPage && replay.techniqueCursor==i &&
                !replay.extra && replay.difficulty==book.difficulty,"Return from Extra lost the selected row or rank");
    }
    replay.update(tick,back);
    require(replay.practiceSector==1 && replay.screen==Screen::PracticeSelect,"Repeated drills changed district selection");

    // Two volumes can use the same row number. Opening, switching, then
    // retrying must always return to the same volume, including after save.
    auto story=book.observatoryJournal.front();
    story.kind=BossSignature::Crossing; story.sector=1; story.phase=1; story.beats=1;
    story.volley=0; story.difficulty=Difficulty::Normal;
    require(story.valid(),"Invalid mixed record fixture");
    replay.journal.push_back(story);
    FlightRecord mixed=book;
    mixed.capture(replay,false,7,8);
    std::stringstream file;
    mixed.write(file);
    const auto loaded=FlightRecord::read(file);
    require(loaded==mixed && loaded.extraBest==book.extraBest,"Mixed record corrupted combat or story data");
    replay.update(tick,patterns);
    require(!replay.observatoryPage && replay.techniqueCount()==1 && replay.practiceJournal().front()==story,
            "Campaign district opened the observatory");
    replay.update(tick,patterns);
    require(replay.observatoryPage && replay.techniqueCursor==0 && replay.techniqueCount()==15,
            "Could not switch journals");
    replay.update(tick,patterns);
    require(!replay.observatoryPage && replay.techniqueCount()==1,"Could not return to the story journal");
    replay.update(tick,back);
    for(int i=1;i<ExtraSector;++i) replay.update(tick,step);
    replay.update(tick,patterns);
    require(replay.observatoryPage && replay.techniqueCount()==15,"Extra district did not open the Extra list");
    auto invalid=book.observatoryJournal.back();
    invalid.difficulty=Difficulty::Hard;
    require(!invalid.valid(),"A corrupted Extra record exposed a non-Extra difficulty");
    invalid.difficulty=Difficulty::Ultimate; invalid.sector=1;
    require(!invalid.valid(),"An observatory pattern leaked into the campaign");

    // An Extra projectile can still be in flight when a newer copy of
    // that pattern updates its saved lock. Revisit the hit, not the new lock.
    Game struck(118);
    struck.difficulty=Difficulty::Savage;
    struck.screen=Screen::PilotSelect;
    struck.practice=true;
    struck.practiceSector=ExtraSector;
    struck.practicePlan={PracticeStart::Guardian,9};
    struck.journal.push_back(story);
    struck.update(tick,confirm);
    for(int i=0;i<300 && (struck.bossIntro.active() || struck.phaseBreak>0);++i) struck.update(tick,{});
    auto& target=struck.enemies.front();
    target.hp=target.maxHp/2+1;
    struck.player.pos={107,511};
    struck.player.invulnerable=30.f;
    struck.shots.push_back({{target.pos.x,target.pos.y+16},{0,-840},ShotKind::Lance});
    bool warned=false;
    for(int i=0;i<520 && struck.observatoryJournal.empty();++i) {
        struck.update(tick,{});
        if(struck.enemies.front().tell.pattern==AttackPattern::Signature && struck.observatoryJournal.empty())
            warned=true;
    }
    require(warned && struck.observatoryJournal.size()==1 && !struck.bullets.empty(),
            "An Extra warning unlocked too early or the first discharge never unlocked");
    const auto lock=struck.observatoryJournal.front();
    auto hit=struck.bullets.front(); hit.pos=struck.player.pos; hit.velocity={}; hit.holdTime=0;
    struck.bullets.assign(1,hit); struck.player.invulnerable=0; struck.update(tick,{});
    require(struck.canRevisitHit(),"Extra projectile was detached from its encounter");
    struck.observatoryJournal.front().playerX=.8f;
    struck.update(tick,pause); struck.update(tick,patterns);
    require(struck.extra && struck.drillIndex==0 && struck.campaignDifficulty()==Difficulty::Savage &&
            struck.player.pos.x==lock.playerX*struck.fieldWidth && struck.practiceJournal().front()==lock &&
            struck.journal.front()==story,"Hit retry targeted the wrong volume, lock or pilot");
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
    int lastStop=RouteDial::Outbound;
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
            const auto dial=routeDial(game);
            require(dial.fromRoad && dial.stop>=lastStop && dial.stop<=lastStop+1 &&
                    dial.interception==24.f/52.f && (!game.midbossActive() || dial.progress==dial.interception) &&
                    (!game.bossPhase || dial.progress==1.f),"Observatory dial skipped a stop or lost the off-centre mark");
            lastStop=dial.stop;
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
    require(game.journal.empty() && game.observatoryJournal.size()==15,
            "Extra must record every technique separately from the campaign practice list");
    FlightRecord saved;
    saved.bestScores[difficultyIndex(Difficulty::Ultimate)]=765;
    saved.capture(game,false,7,8);
    std::stringstream file;
    saved.write(file);
    const auto loaded=FlightRecord::read(file);
    checkObservatoryDrills(loaded);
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
    require(game.confirmingExit() && game.extra && music::selectedTrack(game)==music::Observatory,
            "Extra was lost or its theme interrupted when asking to quit");
    game.update(tick,{.menu={.secondChoice=false}});
    require(game.screen==Screen::Paused && !game.confirmingExit() && game.extra,"Cancel did not keep the Extra flight paused");
    game.update(tick,back);
    game.update(tick,{.menu={.secondChoice=true}});
    require(game.screen==Screen::Title && !game.extra && game.difficulty==Difficulty::Hard &&
            game.titleAction==TitleAction::Extra && !game.confirmingExit(),"Could not return from Extra");
}

} // namespace neon::extraFlightChecks
