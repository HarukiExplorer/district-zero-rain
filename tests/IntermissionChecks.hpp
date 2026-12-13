#pragma once

#include "FlightRecord.hpp"
#include "Menu.hpp"
#include <sstream>
#include <stdexcept>

namespace neon::intermission_tests {

inline void check() {
    constexpr float step=1.f/60.f;
    const Input bank{.menu={.suspend=true}}, enter{.start=true}, cancel{.menu={.back=true}};
    const Input primary{.menu={.secondChoice=false}}, secondary{.menu={.secondChoice=true}};
    const auto expect=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    const auto roundtrip=[](const FlightRecord& record) {
        std::stringstream text;
        record.write(text);
        return FlightRecord::read(text);
    };
    for(const auto [w,h]:std::array{std::pair{1280,720},std::pair{540,720},std::pair{2560,1080}}) {
        const auto layout=intermissionLayout(w,h);
        const auto centre=[&](MenuButton b) {
            return std::pair{int(layout.view.x+layout.view.scale*(b.x+b.width*.5f)),
                             int(layout.view.y+layout.view.scale*(b.y+b.height*.5f))};
        };
        for(const auto& [button,command]:std::array{std::pair{layout.primary,MenuCommand::RestPrimary},
            std::pair{layout.secondary,MenuCommand::RestSecondary},std::pair{layout.back,MenuCommand::RestBack}}) {
            const auto [x,y]=centre(button);
            expect(intermissionAt(x,y,w,h)==command,"Intermission controls do not match the drawn choices");
        }
        const auto [x,y]=centre(sectorSuspendButton(layout.view.compact));
        expect(menuAt(Screen::SectorClear,x,y,w,h)==MenuCommand::None &&
               menuAt(Screen::SectorClear,x,y,w,h,false,false,0,false,false,false,false,false,true)==MenuCommand::SuspendFlight,
               "Suspending must require the visible control");
    }
    Game g(55123);
    for(int sector=1;sector<=FinalSector;++sector) {
        g.screen=Screen::SectorClear;
        g.sector=sector;
        expect(g.canSuspend()==(sector<FinalSector),"Wrong district for an intermission");
        for(int mode:{1,2}) {
            g.practice=mode==1;
            g.extra=mode==2;
            g.update(step,bank);
            expect(!g.canSuspend() && !g.intermission.pending(),"Non-campaign flight can replace a bookmark");
        }
        g.practice=g.extra=false;
    }
    g.update(step,bank);
    expect(!g.intermission.pending(),"Final story district has no successor");
    g.sector=3;
    g.pilot=Pilot::Shion;
    g.difficulty=Difficulty::Savage;
    g.player.score=149999;
    g.player.bombs=5;
    g.player.lives=2;
    g.player.power=3;
    g.player.grazes=327;
    g.player.link.best=16;
    g.player.bestGrazeChain=42;
    g.player.invulnerable=.125f;
    g.elapsed=273.8216f;
    g.story.carriageVoice=true;
    g.phaseSeal.attempted=19;
    g.phaseSeal.decoded=0x41b;
    g.phaseSeal.taken=5;
    g.phaseSeal.newDecodes=1;
    g.update(step,bank);
    expect(g.intermission.pending() && !g.intermission.slot,"Uncommitted checkpoint was published");
    g.update(step,enter);
    g.finishIntermission(false);
    expect(g.canSuspend() && !g.intermission.slot && g.intermission.failed && g.player.score==149999,
           "Lost the live result after a failed save");
    g.update(step,bank);
    FlightRecord stage;
    stage.capture(g,true,5,9);
    const auto original=stage.suspended;
    expect(original && original->nextSector==4 && original->bombs==5 && original->signals==1 &&
           stage==roundtrip(stage),"Incomplete flight slot round trip");
    g.finishIntermission(true);
    expect(g.screen==Screen::Title && g.intermission.slot==original && !g.intermission.pending(),
           "Successful handoff did not return to title");
    g.update(step,enter);
    expect(g.intermission.visible() && !g.intermission.second,"Continue should be selected by default");
    g.update(step,cancel);
    expect(g.screen==Screen::Title && !g.intermission.visible(),"Cancel should retain the slot");
    g.update(step,enter);
    g.update(step,secondary);
    expect(g.screen==Screen::DifficultySelect && g.slotForSave()==original,
           "Starting over cannot silently discard the previous flight");
    g.screen=Screen::SectorClear;
    g.sector=1;
    g.update(step,bank);
    expect(g.intermission.visible() && g.intermission.second,"Overwrite must default to cancel");
    g.update(step,enter);
    expect(!g.intermission.visible() && !g.intermission.pending() && g.canSuspend(),"Default overwrite was destructive");
    g.update(step,bank);
    g.update(step,Input{.menu={.horizontal=-1}});
    g.update(step,enter);
    expect(g.intermission.pending() && g.slotForSave()->nextSector==2,"No explicit replacement");
    g.finishIntermission(false);
    expect(g.intermission.second && g.intermission.failed && g.slotForSave()==original,"Lost slot on failed replacement");
    g.update(step,primary);
    g.finishIntermission(true);
    expect(g.intermission.slot && g.intermission.slot->nextSector==2,"Replacement not published");

    // Pilot and difficulty may have changed while the player practised.
    Game resumed(7);
    roundtrip(stage).restoreSelections(resumed);
    resumed.startPractice(2);
    expect(resumed.slotForSave()==original,"Practice cleared the slot");
    resumed=Game(7);
    roundtrip(stage).restoreSelections(resumed);
    resumed.pilot=Pilot::Nagi;
    resumed.difficulty=Difficulty::Easy;
    resumed.update(step,enter);
    resumed.update(step,Input{.menu={.direction=1}});
    resumed.update(step,primary);
    expect(resumed.intermission.pending() && !resumed.slotForSave(),"Resume didn't stage consumption");
    resumed.finishIntermission(false);
    expect(resumed.intermission.visible() && resumed.intermission.failed && !resumed.intermission.second &&
           resumed.slotForSave()==original,
           "Failed resume consumed saved progress");
    resumed.update(step,enter);
    stage.capture(resumed,false,7,6);
    expect(!roundtrip(stage).suspended,"A used slot will be loaded twice");
    resumed.finishIntermission(true);
    resumed.finishIntermission(true);
    expect(!resumed.intermission.slot && resumed.screen==Screen::Playing && resumed.sector==4 &&
           !resumed.practice && !resumed.extra && resumed.arrival>0.f && resumed.sectorScore()==0 &&
           resumed.pilot==Pilot::Shion && resumed.difficulty==Difficulty::Savage &&
           resumed.player.lives==2 && resumed.player.bombs==6 && resumed.player.power==3 &&
           resumed.player.score==149999 && resumed.scoreToNextExtend()==1 && resumed.player.grazes==327 &&
           resumed.player.bestGrazeChain==42 && resumed.player.link.best==16 &&
           resumed.player.invulnerable==.125f && resumed.elapsed==273.8216f &&
           resumed.story.carriageVoice && !resumed.story.gateLink && resumed.phaseSeal.attempted==19 &&
           resumed.phaseSeal.taken==5 && resumed.phaseSeal.decoded.to_ullong()==0x41b &&
           resumed.phaseSeal.newDecodes==1,"Restored district differs from a continuous flight");
    stage.suspended=original;
    stage.suspended->bags[2]={{2,3,1},1};
    stage.suspended->routes.discard(128);
    expect(stage==roundtrip(stage),"Lost the order of the next patterns");
    stage.suspended->bags[2].cards[0]=1;
    expect(!roundtrip(stage).suspended,"Duplicate attack order accepted");
    stage.suspended=original;
    stage.suspended->nextSector=ExtraSector;
    expect(!roundtrip(stage).suspended,"Malformed district accepted");
    stage.suspended=original;
    std::ostringstream exported;
    stage.write(exported);
    auto bytes=exported.str();
    bytes[bytes.find("intermission-v1 ")+16]='x';
    std::istringstream bad(bytes);
    const auto recovered=FlightRecord::read(bad);
    stage.suspended.reset();
    expect(recovered==stage,"A corrupt checkpoint spoiled unrelated records");
    expect(!stage.store({},true),"An empty storage path must never write into the working directory");
}

} // namespace neon::intermission_tests
