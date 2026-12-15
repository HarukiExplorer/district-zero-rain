#pragma once

#include "CampaignDialogue.hpp"
#include "Game.hpp"
#include "Menu.hpp"
#include <stdexcept>

inline void checkRadioPlayback() {
    using namespace neon;
    const auto check=[](bool ok,const char* message) { if(!ok) throw std::runtime_error(message); };
    constexpr float tick=1.f/60.f;
    const Input next{.advance=true},back{.menu={.back=true}},confirm{.start=true};
    const Input log{.radio={.history=true}},skip{.radio={.skipHeld=true}};
    const auto read=[&](Game& game){
        const int line=game.dialogueLine;
        for(int i=0;i<2 && game.onRadio() && game.dialogueLine==line;++i) {
            game.update(tick,next);
            game.update(tick,{});
        }
    };
    const auto hold=[&](Game& game){
        for(int i=0;i<53;++i) game.update(tick,skip);
        check(game.onRadio(),"Radio was skipped by a short press");
        game.update(tick,skip);
        check(!game.onRadio() && game.radio.held==0 && !game.radio.history,"Hold did not end exactly one conversation");
    };
    {
        int queries=0;
        auto height=[&](int i) {
            check(i>=0 && i<=5,"Log read an unreceived reply");
            ++queries;
            return i==3?3.f:1.f;
        };
        const auto first=RadioPlayback::window(0,5,4.f,height);
        const auto middle=RadioPlayback::window(1,5,3.f,height);
        const auto last=RadioPlayback::window(5,5,4.f,height);
        const auto longLine=RadioPlayback::window(3,5,2.f,height);
        check(first.first==0 && first.last==2 && middle.first==0 && middle.last==2 &&
              last.first==4 && last.last==5 && longLine.first==3 && longLine.last==3 && queries>0,
              "Tape lost the surrounding exchange or pushed the chosen line out of view");
        const auto firstOnly=RadioPlayback::window(0,0,1000.f,[&](int i){
            check(i==0,"Tape included a future speaker");
            return 1.f;
        });
        check(firstOnly.first==0 && firstOnly.last==0,"First line was lost");
    }
    for(bool extra:{false,true}) {
        Game g;
        g.pilot=Pilot::Shion;
        if(extra) g.update(tick,{.menu={.openExtra=true}});
        else {
            g.update(tick,confirm);
            g.update(tick,{});
            g.update(tick,confirm);
        }
        g.update(tick,{});
        g.update(tick,confirm);
        check(g.screen==Screen::Prologue,"Radio test failed to open prologue");
        g.update(tick,back);
        check(g.screen==Screen::PilotSelect && g.extra==extra,"Cannot go back to the roster from the station");
        g.update(tick,confirm);
        read(g);read(g);
        check(g.dialogueLine==2,"Normal dialogue control lost its reveal and advance rhythm");
        MenuWheel wheel;
        const auto roll=[&](float detents,bool focused=true) {
            Input in;
            const bool used=wheel.apply(g,in,detents,focused);
            g.update(tick,in);
            return used;
        };
        check(!roll(-2.f) && !roll(.5f) && !roll(.7f,false) && !roll(.55f) && roll(.45f) &&
              g.radio.history && g.radio.cursor==2,"Opening history used an old partial scroll or turned the page");
        const auto heldAt=g.dialogueAge;
        check(roll(5) && g.radio.cursor==1 && roll(1) && g.radio.cursor==0 &&
              roll(-1) && roll(-1) && roll(-1) && g.radio.cursor==2 && g.radio.history &&
              g.dialogueLine==2 && g.dialogueAge==heldAt,"Wheel lost the live line or read ahead");
        g.update(tick,log);
        Input advance=next;
        check(!wheel.apply(g,advance,1.f,true) && !advance.radio.history,
              "A simultaneous wheel opened the radio over a click");
        for(int i=0;i<30;++i) g.update(tick,skip);
        g.update(tick,{.radio={.history=true,.skipHeld=true}});
        const float age=g.dialogueAge;
        for(int i=0;i<60;++i) g.update(tick,{.radio={.skipHeld=true,.step=-1}});
        check(g.radio.history && g.radio.cursor==0 && g.dialogueLine==2 && g.dialogueAge==age && g.radio.held==0,
              "Reading older lines changed the live conversation");
        for(int i=0;i<4;++i) g.update(tick,{.radio={.step=1}});
        check(g.radio.cursor==2,"Log allowed reading future lines");
        g.update(tick,{.radio={.mark=0}});
        check(g.radio.cursor==0 && g.dialogueLine==2 && g.dialogueAge==age && g.radio.history &&
              g.events.size()==1 && g.events.front().kind==EventKind::MenuMove,
              "Seeking the log rewound the live performance");
        g.update(tick,{.radio={.mark=0}});
        check(g.events.empty(),"Staying on a mark repeated its sound");
        g.update(tick,{.radio={.step=-1,.mark=9999}});
        check(g.radio.cursor==2 && g.radio.history && g.dialogueAge==age,"Tape crossed the received boundary");
        Input scrubbing;
        scrubbing.radio.mark=0;
        check(!wheel.apply(g,scrubbing,1.f,true),"Wheel stole a held tape");
        g.update(tick,{.menu={.back=true},.radio={.skipHeld=true}});
        for(int i=0;i<60;++i) g.update(tick,skip);
        check(g.onRadio() && !g.radio.history && g.radio.held==0,"Closing the log accepted an old skip hold");
        g.update(tick,{});
        hold(g);
        check(g.screen==Screen::Playing && g.player.score==0 && g.elapsed==0 &&
              g.extra==extra && g.pilot==Pilot::Shion,"Prologue skip advanced the campaign or changed route");
        for(int i=0;i<4200 && g.screen==Screen::Playing;++i) {
            g.player.invulnerable=.2f;
            g.update(tick,{});
        }
        check(g.screen==Screen::Dialogue && g.midbossActive(),"Radio test missed the first interception");
        read(g);
        g.update(tick,log);
        const double initial=g.bossIntro.flightDistance();
        const float combatTime=g.elapsed;
        for(int i=0;i<90;++i) g.update(tick,{});
        check(g.bossIntro.flightDistance()>initial && g.elapsed==combatTime && g.bullets.empty(),
              "Flight scenery stopped or combat ran while looking at the log");
        g.update(tick,next);
        check(!g.radio.history && g.dialogueLine==1,"Closing the log turned the live page");
        g.update(tick,{});
        hold(g);
        check(g.screen==Screen::Playing && g.bossIntro.active() && g.midbossPhase==1 && g.bullets.empty(),
              "Skipping cut through the approach into live bullets");
        g.epilogue=true;
        g.screen=Screen::Dialogue;
        g.dialogueLine=0;
        hold(g);
        check(g.screen==Screen::Victory && g.events.size()==1 && g.events[0].kind==EventKind::Victory,
              "Skipping the final exchange lost its result or emitted skipped cues");
    }
    for(auto [w,h]:{std::pair{360,800},std::pair{540,720},std::pair{1280,720},std::pair{2560,1080}}) {
        const auto layout=radioLayout(w,h);
        const auto hit=[&](MenuButton b,bool history){
            return radioAt(int(layout.view.x+(b.x+b.width*.5f)*layout.view.scale),
                           int(layout.view.y+(b.y+b.height*.5f)*layout.view.scale),w,h,history);
        };
        check(hit(layout.tape(),true)==MenuCommand::SeekRadio && hit(layout.tape(),false)==MenuCommand::None &&
              layout.tape().y+layout.tape().height<layout.older.y,"Radio tape stole a live control");
        for(int count=1;count<=20;++count) {
            RadioShuttle shuttle;
            for(int i=0;i<count;++i) {
                const int px=int(layout.view.x+layout.mark(i,count)*layout.view.scale);
                check(shuttle.update(i?MenuCommand::None:MenuCommand::SeekRadio,true,px,w,h,count)==i,
                      "A radio notch selected another line");
            }
            check(shuttle.update(MenuCommand::None,true,-90,w,h,count)==0 &&
                  shuttle.update(MenuCommand::None,true,w+90,w,h,count)==count-1 &&
                  shuttle.update(MenuCommand::None,false,w,w,h,count)<0 &&
                  shuttle.update(MenuCommand::None,true,w,w,h,count)<0 &&
                  shuttle.update(MenuCommand::History,true,w,w,h,count)<0,
                  "Radio tape missed an endpoint or kept a released drag");
        }
        check(hit(layout.history,false)==MenuCommand::History && hit(layout.skip,false)==MenuCommand::HoldSkip &&
              hit(layout.close,true)==MenuCommand::History && hit(layout.older,true)==MenuCommand::OlderLine &&
              hit(layout.newer,true)==MenuCommand::NewerLine && layout.skip.x+layout.skip.width<layout.width-layout.margin-layout.pad-68.f &&
              layout.newer.x+layout.newer.width<layout.close.x,"Dialogue buttons overlap or miss their targets");
    }
}
