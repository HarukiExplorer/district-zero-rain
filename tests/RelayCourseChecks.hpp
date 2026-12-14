#pragma once

#include "Game.hpp"
#include "Menu.hpp"

#include <cmath>
#include <stdexcept>

inline void checkRelayCourse() {
    using namespace neon;
    using Course=RelayCourse;
    constexpr float tick=1.f/60.f;
    const Input school{.menu={.training=true}},learn{.menu={.relayCourse=true}};
    const auto expect=[](bool ok,const char* why){ if(!ok) throw std::runtime_error(why); };
    for(int width:{540,899,900,1200,1280,1712}) {
        for(auto screen:{Screen::PilotSelect,Screen::PracticeClear}) {
            const auto view=screen==Screen::PilotSelect?titleViewport(width,720):practiceViewport(width,720);
            const auto b=screen==Screen::PilotSelect?HangarLayout(width/view.scale).option():HitPracticeButton;
            const auto click=[&](bool active){
                return menuAt(screen,int(view.x+(b.x+b.width/2)*view.scale),int(view.y+(b.y+b.height/2)*view.scale),
                              width,720,false,false,0,false,false,false,false,false,false,false,{.relayCourse=active});
            };
            expect(click(true)==MenuCommand::RelayCourse && click(false)==MenuCommand::None,
                   "Relay course invisible button or missed selection");
        }
    }
    for(int i=0;i<3;++i) {
        const auto curve=Course::path(i,480);
        for(float offset:{-Course::HalfWidth,Course::HalfWidth}) {
            const float lane=Course::lane(i,480)+offset;
            const float dx=std::abs(curve.pointAt(curve.curveTime).x-lane);
            expect(std::abs(curve.velocityAt(curve.curveTime).x)<.0001f &&
                   dx>PlayerHitRadius+Course::Radius && dx<PlayerGrazeRadius+Course::Radius,
                   "The outside of the highlighted strip must count as a graze, not a hit");
        }
    }
    {
        Game practice;
        practice.update(tick,school);
        practice.update(tick,learn);
        for(int t=0;t<240 && !practice.training.course.direct;++t) {
            const float dx=Course::mount(0,practice.fieldWidth)-practice.player.pos.x;
            Input in;
            in.moveX=std::abs(dx)<1.f?0.f:dx<0?-1.f:1.f;
            in.focus=std::abs(dx)<35.f;
            in.fire=true;
            practice.update(tick,in);
        }
        const auto& course=practice.training.course;
        expect(course.direct>0.f && course.needs(0) && !course.needs(1) && !course.cuts() &&
               practice.enemies.empty(),"A direct hit passed the drill or hid the waiting strip");
        const float ready=course.direct;
        practice.update(tick,Input{.pause=true});
        for(int f=0;f<40;++f) practice.update(tick,{});
        expect(practice.screen==Screen::Paused && course.direct==ready,"A paused course kept running");
        practice.update(tick,Input{.pause=true});
        for(int f=0;f<210;++f) practice.update(tick,{});
        expect(practice.enemies.size()==1 && practice.enemies.front().relayId==1 &&
               !course.direct && !course.banks[0].returned,"Direct kill failed to rebuild only the target");
    }
    for(Pilot pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion})
        for(bool automatic:{false,true}) for(int first:{1,2}) {
            Game game;
            game.pilot=pilot;
            game.difficulty=Difficulty::Savage;
            game.settings.set(Setting::AutoShot,automatic);
            game.update(tick,learn);
            expect(game.screen==Screen::Title,"Relay drill leaked outside the school");
            game.update(tick,school);
            game.update(tick,learn);
            expect(game.training.returning() && game.practice && !game.player.bombs,"No relay drill at the school");
            const auto& drill=game.training.course;
            int launch=0,hits=0,mask=0;
            bool keptOther=false;
            for(int t=0;t<1300 && game.screen==Screen::Playing;++t) {
                const int i=!drill.banks[0].cleared ? 0 : drill.banks[first].cleared ? 3-first : first;
                const float dx=Course::lane(i,game.fieldWidth)-game.player.pos.x;
                Input in;
                in.moveX=std::abs(dx)<1.f || drill.cuts()==3 ? 0.f : dx<0.f?-1.f:1.f;
                in.fire=!automatic;
                in.focus=true;
                game.update(tick,in);
                for(const auto& e:game.events) {
                    if(e.kind==EventKind::PlayerHit) ++hits;
                    if(e.kind==EventKind::EnemyShot) {
                        const auto path=Course::path(Course::index(e.relayId),game.fieldWidth);
                        expect(e.pos.x==path.origin.x && e.pos.y==path.origin.y && t>120,
                               "A training round did not wait for the transmitting lens");
                        ++launch;
                    }
                    if(e.kind==EventKind::RelayCut && e.boostedCut) {
                        mask|=1<<Course::index(e.relayId);
                        for(const auto& b:game.bullets) {
                            expect(b.relayId!=e.relayId,"A broken transmitter kept firing");
                            keptOther=true;
                        }
                    }
                }
            }
            expect(game.screen==Screen::PracticeClear && !hits && mask==7 && keptOther &&
                   launch>10 && drill.pulses>=3 && drill.rounds>=3 && drill.cuts()==3 && game.player.score==0,
                   "Both routes must finish on normal controls and preserve the other stream");
            game.update(tick,learn);
            expect(game.training.returning() && !game.training.course.cuts() && !game.training.course.pulses &&
                   game.player.power==1 && game.pilot==pilot,"Relay replay reused previous hits or supplies");
            game.update(tick,Input{.pause=true});
            game.update(tick,Input{.menu={.back=true}});
            expect(game.screen==Screen::Title && !game.training.course.started && game.difficulty==Difficulty::Savage &&
                   game.journal.empty() && game.settings.get(Setting::AutoShot)==int(automatic),
                   "Training leaked achievements, difficulty or settings into a campaign");
        }
}
