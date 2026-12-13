#pragma once

#include "Game.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

inline void checkFlightTraining() {
    using namespace neon;
    constexpr float frame=1.f/60.f;
    const auto check=[](bool ok,const char* why) { if(!ok) throw std::runtime_error(why); };
    const Input confirm{.start=true},back{.menu={.back=true}},school{.menu={.training=true}};
    Game menu;
    menu.update(frame,{.menu={.direction=-1}});
    menu.update(frame,{.menu={.horizontal=1}});
    menu.update(frame,confirm);
    check(menu.options.open,"The title's right utility did not open settings");
    menu.update(frame,back);
    menu.update(frame,{.menu={.horizontal=-1}});
    menu.update(frame,confirm);
    check(menu.screen==Screen::PilotSelect && menu.training.lesson==Lesson::ChoosePilot,"Training skipped pilot selection");
    menu.update(frame,back);
    check(menu.screen==Screen::Title && !menu.practice,"Backing out of training opened difficulty selection");
    menu.update(frame,{.menu={.direction=-1}});
    menu.update(frame,{.start=true,.menu={.campaign=true}});
    check(menu.screen==Screen::DifficultySelect,"Clicking campaign used the focused training shortcut");

    for(Pilot pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) for(bool automatic:{false,true}) {
        Game g;
        g.pilot=pilot;
        g.difficulty=Difficulty::Ultimate;
        g.settings.set(Setting::AutoShot,automatic);
        g.update(frame,school);
        g.update(frame,confirm);
        check(g.practice && g.training.active() && g.player.power==1 && g.player.bombs==0,
              "Training started with campaign credit or granted resources before the lesson");
        for(int i=0;i<30;++i) g.update(frame,{});
        check(g.signal.progress==0.f && !g.midbossActive(),"Training tuned a signal without focus");
        g.update(frame,{.pause=true});
        const float paused=g.training.age;
        g.update(.2f,school);
        check(g.screen==Screen::Paused && g.training.age==paused,"Training progressed while paused");
        g.update(frame,{.pause=true});
        int seen=0, shots=0;
        bool missed=false, missedBomb=false;
        float firstGate=-1.f;
        const bool forceRetry=!automatic;
        for(int i=0;i<2200 && g.screen==Screen::Playing;++i) {
            const auto prior=g.training;
            Input input;
            const auto steer=[&](float x,float y){
                input.moveX=std::clamp((x-g.player.pos.x)*.25f,-1.f,1.f);
                input.moveY=std::clamp((y-g.player.pos.y)*.25f,-1.f,1.f);
            };
            seen|=1<<(int(prior.lesson)-int(Lesson::Receiver));
            switch(prior.lesson) {
            case Lesson::Receiver:
                input.focus=true;
                steer(g.signal.pos.x,g.signal.pos.y);
                break;
            case Lesson::Target:
                input.fire=!automatic;
                steer(g.fieldWidth*.62f,475);
                break;
            case Lesson::Pickup:
                input.focus=true;
                steer(g.fieldWidth*.62f,440);
                break;
            case Lesson::Gate:
                if(prior.retry>0) missed=true;
                if(firstGate<0) firstGate=prior.gateX;
                check(std::abs(prior.gateX-(prior.passed ? g.fieldWidth-firstGate : firstGate))<.01f,
                      "A retry or ship movement shifted the announced opening");
                check(g.player.power==2,"The supply lesson skipped its power pickup");
                steer(forceRetry&&!missed?240.f:prior.gateX,550);
                break;
            case Lesson::Bomb:
                if(prior.retry>0) missedBomb=true;
                steer(240,550);
                if(prior.warning() && prior.age<.08f) input.bomb=true;
                if((!forceRetry||missedBomb) && prior.bombLive() && !g.bullets.empty() &&
                   g.bullets.front().pos.y>440.f) input.bomb=true;
                break;
            default: throw std::runtime_error("Unexpected flight lesson");
            }
            g.update(frame,input);
            if(prior.warning()) {
                if(g.training.releasedAt<0) check(g.bullets.empty(),"Training fired before the guide expired");
                else {
                    ++shots;
                    check(prior.age+frame>=prior.lead() && !g.bullets.empty(),"Curtain release did not match the guide");
                    int index=0;
                    for(int row=0;row<2;++row) for(float x=AttackTell::curtainFirstX(row);x<g.fieldWidth;x+=AttackTell::CurtainPitch) {
                        if(std::abs(x-prior.gateX)<prior.halfGap()) continue;
                        check(index<int(g.bullets.size()) && std::abs(g.bullets[index].pos.x-x)<.01f &&
                              g.bullets[index].pos.y<2.f,"A training round did not start at its advertised launcher");
                        ++index;
                    }
                    check(index==int(g.bullets.size()),"Unmarked rounds filled the training gate");
                }
                if(prior.lesson==Lesson::Bomb) check(g.player.bombs==1,"A pre-launch bomb input spent the training stock");
            }
        }
        check(g.screen==Screen::PracticeClear && g.training.lesson==Lesson::Complete && seen==31 &&
              shots==(forceRetry?5:3) && missed==forceRetry && missedBomb==forceRetry,
              "The five lessons, two gates and local retries were not completable via flight controls");
        check(g.player.lives==3 && !g.story.carriageVoice && !g.story.gateLink && g.journal.empty() && g.practice,
              "Training leaked into the story, journal or score run");
        g.update(frame,automatic?back:confirm);
        check(g.screen==(automatic?Screen::Title:Screen::DifficultySelect) && g.difficulty==Difficulty::Ultimate &&
              g.training.lesson==Lesson::Off && !g.practice && g.player.score==0 && g.pilot==pilot &&
              g.settings.get(Setting::AutoShot)==int(automatic),"Finishing training lost pilot settings or carried rewards forward");
    }
}
