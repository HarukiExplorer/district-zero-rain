#pragma once

#include "Menu.hpp"
#include "FlightLayout.hpp"
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

inline void checkMenuFeedback() {
    using namespace neon;
    Game game;
    const auto action = [&](Input input, std::optional<EventKind> expected) {
        game.update(1.f/60.f, input);
        if ((expected && (game.events.size() != 1 || game.events.front().kind != *expected)) ||
            (!expected && !game.events.empty()))
            throw std::runtime_error("Menu input produced a missing, duplicate or unsolicited sound cue");
    };
    {
        Game selector;
        selector.screen=Screen::PracticeSelect;
        selector.practice=true;
        selector.practiceSector=ExtraSector;
        selector.practicePlan={PracticeStart::Guardian,1};
        Input key;
        key.menu.practiceBar=PracticeKeyCount;
        selector.update(1.f/60,key);
        if(selector.practicePlan.firstBar!=observatoryGuardian.phases || selector.screen!=Screen::PracticeSelect ||
           selector.events.size()!=1 || selector.events.front().kind!=EventKind::MenuMove)
            throw std::runtime_error("Phase shortcut launched the stage instead of changing the entry point");
        selector.update(1.f/60,key);
        if(!selector.events.empty()) throw std::runtime_error("The same phase rang twice");
        key.menu.practiceStart=PracticeStart::Midboss;
        key.menu.practiceBar=2;
        selector.update(1.f/60,key);
        if(!selector.practicePlan.interceptor() || selector.practicePlan.firstBar!=1)
            throw std::runtime_error("A stale click armed a different encounter");
        key.menu.practiceStart.reset();
        key.menu.practiceBar=6;
        selector.update(1.f/60,key);
        if(selector.practicePlan.firstBar!=1)
            throw std::runtime_error("A nonexistent sixth midboss phase was selected");
        key.menu.practiceBar=5;
        selector.update(1.f/60,key);
        key={};key.start=true;
        selector.update(1.f/60,key);
        if(selector.practicePlan.firstBar!=5 || selector.screen!=Screen::PilotSelect)
            throw std::runtime_error("The selected approach was lost on the way to the hangar");
    }
    {
        Game menu;
        MenuWheel wheel;
        auto roll=[&](float amount) {
            Input in;
            const bool used=wheel.apply(menu,in,amount,true);
            if(used) menu.update(1.f/60,in);
            return used;
        };
        menu.screen=Screen::Playing;
        if(roll(1)) throw std::runtime_error("Scrolling changed a flight");
        menu.screen=Screen::ListeningRoom;
        if(!roll(-1) || menu.listening.cursor!=music::OldQuarter || menu.listening.playing!=music::CelticDanmaku)
            throw std::runtime_error("Wheel autoplayed a tape or skipped a track");
        menu.listening.cover=true;
        if(roll(-1)) throw std::runtime_error("Hidden album menu took a wheel event");
        menu.screen=Screen::PracticeSelect;
        menu.practice=true;
        if(roll(-.6f) || roll(.6f) || roll(-.6f) || !roll(-.4f) ||
           menu.practiceSector!=2 || menu.screen!=Screen::PracticeSelect)
            throw std::runtime_error("Fractional wheel crossed a change of direction");
        menu.options.open=true;
        if(roll(1)) throw std::runtime_error("Settings allowed a wheel into the list below");
    }
    Input confirm, previous, next, practice, back, row, level, card;
    confirm.start = true;
    previous.menu.direction = -1;
    next.menu.direction = 1;
    practice.menu.openPractice = true;
    back.menu.back = true;
    choosePracticeRow(row.menu,practiceShortcut(4),2);
    level.menu.difficulty = Difficulty::Hard;
    card.menu.pilot = Pilot::Shion;

    {
        Input open,detent;
        open.menu.options=true;
        action(open,EventKind::MenuConfirm);
        detent.menu.setting=Setting::Effects;
        detent.menu.settingNotch=0;
        action(detent,EventKind::MenuMove);
        action(detent,{});
        if(game.settings.effects() || game.settings.music()!=10 || game.options.row!=Setting::Effects)
            throw std::runtime_error("Zero on the effects rail moved the wrong fader");
        detent.menu.settingNotch=14;
        action(detent,EventKind::MenuMove);
        detent.menu.setting.reset();
        detent.menu.settingNotch=1;
        action(detent,{});
        if(game.settings.effects()!=10) throw std::runtime_error("An unowned fader changed after release");
        action(back,EventKind::MenuBack);
    }
    action(practice, EventKind::MenuConfirm);
    action(previous, {}); // Stage 1 is already at the top.
    action(next, EventKind::MenuMove);
    action(row, EventKind::MenuConfirm); // The double chevron still opens a district in one action.
    action(level, EventKind::MenuMove);
    action(level, {});
    action(confirm, EventKind::MenuConfirm);
    action(confirm, {}); // Held confirm cannot skip the new screen.
    action(card, EventKind::MenuMove);
    action(card, {});
    action(back, EventKind::MenuBack);
    action(back, EventKind::MenuBack);
    action(back, EventKind::MenuBack);
    action({}, {});
    action(confirm, EventKind::MenuConfirm);
    action(previous, EventKind::MenuMove);
    action(previous, EventKind::MenuMove);
    action(previous, {}); // At Easy.
    action(confirm, EventKind::MenuConfirm);
    Input chooseAndFly = card;
    chooseAndFly.menu.pilot = Pilot::Kohaku;
    chooseAndFly.start = true;
    action({}, {});
    action(chooseAndFly, EventKind::MenuConfirm);
    if (game.screen != Screen::Prologue || game.pilot != Pilot::Kohaku)
        throw std::runtime_error("Confirming a pilot did not take that selection into the station opening");
    for (Screen screen : {Screen::Paused, Screen::Victory, Screen::GameOver, Screen::PracticeClear}) {
        for (bool training : {false, true}) {
            game.screen = screen;
            game.practice = training;
            game.practiceSector = 4;
            if(screen==Screen::Paused && !training) {
                game.player.score=75319;
                const auto time=game.sectorTime;
                action(back,EventKind::MenuConfirm);
                if(game.exitPrompt!=Game::ExitPrompt::KeepFlying || game.screen!=Screen::Paused)
                    throw std::runtime_error("Pause discarded the campaign on the first press");
                action(previous, {});
                action(next,EventKind::MenuMove);
                action(next, {});
                action(previous,EventKind::MenuMove);
                action(confirm,EventKind::MenuBack);
                if(game.confirmingExit() || game.screen!=Screen::Paused || game.player.score!=75319 || game.sectorTime!=time)
                    throw std::runtime_error("Cancel resumed the scroll or lost this run");
                action(back,EventKind::MenuConfirm);
                action(next,EventKind::MenuMove);
                action(back,EventKind::MenuBack);
                action(back,EventKind::MenuConfirm);
                if(game.exitPrompt!=Game::ExitPrompt::KeepFlying) throw std::runtime_error("Exit guard remembered a risky selection");
                action(next, EventKind::MenuMove);
                action(confirm,EventKind::MenuBack);
            } else action(back, EventKind::MenuBack);
            if (game.screen != (training ? Screen::PracticeSelect : Screen::Title) || game.practice != training ||
                (training && game.practiceSector != 4) || game.difficulty != Difficulty::Easy || game.pilot != Pilot::Kohaku)
                throw std::runtime_error("Leaving a flight lost the selected menu, difficulty or pilot");
        }
    }
    game.screen = Screen::PracticeClear;
    game.practice = true;
    action(confirm, EventKind::SectorChange);
    Input pause;
    pause.pause = true;
    action(pause, EventKind::Pause);
    action(confirm, EventKind::Resume);

    MenuDwell hover;
    using Command = MenuCommand;
    const auto expect = [&](bool expected, Screen screen, Command target, bool moved = false,
                            bool activating = false, bool focused = true) {
        if (hover.update(screen, target, focused, moved, activating, .04f) != expected)
            throw std::runtime_error("Pointer hover tick did not match a deliberate menu entry");
    };
    const auto hold = [&](Screen screen, Command target, int ticks) {
        for (int i = 0; i < ticks; ++i) expect(false, screen, target);
    };
    expect(false, Screen::Title, Command::Launch, true);
    hold(Screen::Title, Command::Launch, 5); // Initial stationary cursor.
    expect(false, Screen::Title, Command::OpenPractice, true);
    hold(Screen::Title, Command::OpenPractice, 2); // Pass over it on the way to Launch.
    expect(false, Screen::Title, Command::Launch, true);
    hold(Screen::Title, Command::Launch, 3);
    expect(true, Screen::Title, Command::Launch);
    hold(Screen::Title, Command::Launch, 8);
    expect(false, Screen::Paused, Command::Resume);
    hold(Screen::Paused, Command::Resume, 6);
    expect(false, Screen::Paused, Command::ReturnToTitle, true);
    hold(Screen::Paused, Command::ReturnToTitle, 3);
    expect(false, Screen::Paused, Command::ReturnToTitle, false, true); // Click wins at dwell expiry.
    hold(Screen::Paused, Command::ReturnToTitle, 5);
    expect(false, Screen::Paused, Command::Resume, true);
    expect(false, Screen::Paused, Command::Resume, false, false, false);
    expect(false, Screen::Paused, Command::Resume, true); // Regaining focus over the button.
    hold(Screen::Paused, Command::Resume, 6);
    expect(false, Screen::Paused, Command::MusicDown); // Layout moved without a mouse gesture.
    hold(Screen::Paused, Command::MusicDown, 5);
    expect(false, Screen::Paused, Command::Resume, true);
    hold(Screen::Paused, Command::Resume, 3);
    expect(true, Screen::Paused, Command::Resume);
    if (canAdjust(Command::MusicUp, 10, 3) || canAdjust(Command::EffectsDown, 1, 0) ||
        !canAdjust(Command::OpenPractice, 0, 0))
        throw std::runtime_error("Disabled audio settings can still trigger the pointer tick");
}

inline void checkResultSelection() {
    using namespace neon;
    static_assert(ConfirmKey.label(PromptDevice::Gamepad)=="A" && ConfirmKey.label(PromptDevice::Keyboard)=="ENTER");
    static_assert(CancelKey.label(PromptDevice::Gamepad)=="B" && ReportBackKey.label(PromptDevice::Gamepad)=="BACK");
    using C=MenuCommand;
    // On a game over the upper key restarts this district. After a
    // rehearsal it advances to the next encounter. Never show both.
    for(Screen s:{Screen::Victory,Screen::GameOver,Screen::PracticeClear,Screen::SectorClear}) {
        for(int flags=0;flags<16;++flags) {
            const bool top=flags&1,review=flags&2;
            const int side=flags>>2;
            const MenuActions options{.express=side==2,.continueDistrict=top,
                                      .relayCourse=side==3,.nextPractice=top};
            for(const auto [w,h]:{std::pair{360,800},std::pair{1280,720},std::pair{1920,820}}) {
                const auto view=practiceViewport(w,h);
                const ResultButtons panel(s,view.compact,side==1,review,top,options);
                if(!panel.count || panel.keys[0].command!=C::Launch)
                    throw std::runtime_error("A result page lost the default action");
                for(int n=0;n<panel.count;++n) {
                    const auto& key=panel.keys[n];
                    const auto& b=key.bounds;
                    const auto hit=menuAt(s,int(view.x+view.scale*(b.x+b.width*.5f)),int(view.y+view.scale*(b.y+b.height*.5f)),
                                          w,h,false,side==1,0,false,false,false,false,review,top,false,options);
                    if(hit!=key.command || panel.move(hit,0,0)!=hit)
                        throw std::runtime_error("Mouse and pad disagree on a visible result action");
                    // Every visible switch is reachable from every other
                    // one without borrowing a hotkey or activating a button.
                    unsigned reachable=1u<<n;
                    for(int pass=0;pass<panel.count;++pass) for(int i=0;i<panel.count;++i) {
                        if(!(reachable&(1u<<i))) continue;
                        for(auto [dy,dx]:{std::pair{-1,0},std::pair{1,0},std::pair{0,-1},std::pair{0,1}}) {
                            const C next=panel.move(panel.keys[i].command,dy,dx);
                            int j=0;
                            while(j<panel.count && panel.keys[j].command!=next)++j;
                            if(j==panel.count) throw std::runtime_error("Result lever moved to a hidden command");
                            reachable|=1u<<j;
                        }
                    }
                    if(reachable!=(1u<<panel.count)-1u) throw std::runtime_error("Unreachable result command");
                }
            }
        }
    }
    ResultLever lever;
    const ResultButtons board(Screen::PracticeClear,true,true,true,false,{.nextPractice=true});
    const auto turn=[&](int y,int x,C want) {
        const bool changed=lever.selection()!=want;
        if(lever.step(Screen::PracticeClear,board,true,C::None,y,x)!=changed || lever.selection()!=want)
            throw std::runtime_error("The red result switch did not follow the key press");
    };
    turn(0,0,C::Launch);turn(-1,0,C::NextPractice);turn(-1,0,C::NextPractice);
    turn(1,0,C::Launch);turn(0,1,C::OpenTechniques);turn(1,0,C::OpenReview);
    lever.step(Screen::PracticeClear,board,false,C::ReturnToTitle,0,-1);
    turn(0,0,C::OpenReview);turn(0,-1,C::ReturnToTitle);
    lever.step(Screen::PracticeClear,board,true,C::None,0,0);
    turn(0,0,C::ReturnToTitle);
    lever.step(Screen::PracticeClear,board,true,C::OpenReview,0,0);
    turn(0,0,C::OpenReview);
    lever.step(Screen::PracticeClear,board,true,C::Launch,0,0);
    turn(0,0,C::Launch);turn(0,1,C::OpenTechniques);
    lever.step(Screen::Playing,{Screen::Playing,false,false,false,false,{}},false,C::None,0,0);
    turn(0,0,C::Launch);turn(0,1,C::OpenTechniques);
    const ResultButtons shortBoard(Screen::PracticeClear,true,false,false,false,{});
    lever.step(Screen::PracticeClear,shortBoard,true,C::None,0,0);
    if(lever.selection()!=C::Launch) throw std::runtime_error("Stale drill selection after changing the report");
}

inline void checkMenuGeometry() {
    checkResultSelection();
    using namespace neon;
    using Command = MenuCommand;
    for(int width:{540,720,1280,1920}) {
        const auto view=journalLayout(width,720).view;
        const auto tab=[&](MenuButton b,bool several) {
            return menuAt(Screen::TechniqueSelect,int(view.x+view.scale*(b.x+b.width*.5f)),
                          int(view.y+view.scale*(b.y+b.height*.5f)),width,720,true,true,5,
                          true,true,false,false,false,false,false,{.changeOpponent=several});
        };
        if(tab(EarlierOpponentButton,true)!=Command::EarlierOpponent ||
           tab(LaterOpponentButton,true)!=Command::LaterOpponent ||
           tab(EarlierOpponentButton,false)!=Command::None || tab(LaterOpponentButton,false)!=Command::None ||
           tab(OpponentPlate,true)!=Command::None || tab(JournalVolumeButton,true)!=Command::OpenTechniques ||
           tab(journalRow(1),true)!=Command::Technique1 || tab(StudyButton,true)!=Command::StudyTechnique)
            throw std::runtime_error("Opponent switches overlap the volume, first entry or viewer");
    }
    static_assert(cyclePilot(Pilot::Nagi, -1) == Pilot::Shion && cyclePilot(Pilot::Shion, 1) == Pilot::Nagi);
    {
        TitlePress keys;
        for(auto cmd:{Command::ToggleFullscreen,Command::ToggleMute,Command::QuitTitle}) {
            constexpr auto idle=Command::None;
            if(keys.update(true,cmd,cmd,true)!=idle || keys.update(true,cmd,idle,true)!=idle ||
               keys.update(true,cmd,idle,false)!=cmd || keys.update(true,cmd,idle,false)!=idle ||
               titleFocus(cmd))
                throw std::runtime_error("Title switch replaced the active route or fired more than once");
            keys.update(true,cmd,cmd,true);
            keys.update(true,Command::Launch,idle,true);
            if(keys.update(true,cmd,idle,false)!=idle)
                throw std::runtime_error("Returning the pointer armed a cancelled title switch");
            keys.update(true,cmd,cmd,true);
            keys.update(false,cmd,idle,true);
            if(keys.update(true,cmd,idle,false)!=idle)
                throw std::runtime_error("An unfocused title kept a pressed switch");
        }
        if(keys.update(false,Command::ToggleMute,Command::ToggleMute,true)!=Command::ToggleMute ||
           keys.update(true,Command::Launch,Command::Launch,true)!=Command::Launch)
            throw std::runtime_error("Title footer swallowed a regular menu click");
    }
    for(const auto& entry:titleEntries) {
        Game selection;
        selection.update(1.f/60.f,Input{.menu={.titleFocus=titleFocus(entry.command)}});
        if(selection.titleAction!=entry.action || !selection.events.empty())
            throw std::runtime_error("Pointer focus fired an action or lost the selected strip");
        const auto language=selection.settings.language;
        selection.update(1.f/60.f,Input{.start=true});
        const auto landed=[&] {
            using A=TitleAction;
            switch(entry.action) {
            case A::Campaign: return selection.screen==Screen::DifficultySelect;
            case A::Practice: return selection.screen==Screen::PracticeSelect;
            case A::Music: return selection.screen==Screen::ListeningRoom;
            case A::Extra: return selection.screen==Screen::PilotSelect && selection.extra;
            case A::Express: return selection.screen==Screen::PilotSelect && selection.express.selected();
            case A::Training: return selection.canLearnReturns();
            case A::Settings: return selection.options.open;
            case A::Language: return selection.settings.language!=language && selection.screen==Screen::Title;
            }
            return false;
        };
        if(!landed()) throw std::runtime_error("Confirm activated a different route from the highlighted strip");
        if(selection.screen==Screen::PilotSelect) {
            selection.update(1.f/60.f,Input{.menu={.back=true}});
            if(selection.screen!=Screen::Title || selection.titleAction!=entry.action)
                throw std::runtime_error("Backing out of the roster lost the selected route");
        }
    }
    for(int w=641;w<=1280;++w) {
        const auto previous=titleViewport(w-1,720),current=titleViewport(w,720);
        const DifficultyLayout a((w-1)/previous.scale),b(w/current.scale);
        if(std::abs(a.back().x-b.back().x)>.5f || std::abs(a.next().x-b.next().x)>.5f)
            throw std::runtime_error("The difficulty selector jumped when resizing the cockpit");
        const HangarLayout small((w-1)/previous.scale),large(w/current.scale);
        for(const auto p:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) {
            const auto a=small.card(p),b=large.card(p);
            if(std::abs(a.x-b.x)>1.f || std::abs(a.width-b.width)>1.f ||
               menuAt(Screen::PilotSelect,int(b.x+2),int(b.y+2),w,720)!=pilotCommand(p) ||
               menuAt(Screen::PilotSelect,int(b.x+b.width-2),int(b.y+b.height-2),w,720)!=pilotCommand(p))
                throw std::runtime_error("Roster clipping or a moving click target while resizing");
        }
        if(current.scale!=previous.scale || current.x!=previous.x || current.y!=previous.y)
            throw std::runtime_error("Title hit areas jumped when the window changed aspect");
    }
    const std::array sizes{std::pair{1280,720}, std::pair{921,720}, std::pair{922,720},
                           std::pair{540,720}, std::pair{540,960}, std::pair{360,800}, std::pair{720,1280}, std::pair{720,720}, std::pair{899,720}, std::pair{1920,800},
                           std::pair{3440,1440}, std::pair{1024,768}, std::pair{1366,769}};
    for (const auto& [w, h] : sizes) {
        const auto flight = flightLayout(w, h);
        const auto field = flight.field;
        const auto rail=flight.encounterRail();
        const auto status=flight.compactStatus(true);
        const auto shelf=flight.routeShelf(true);
        if(flight.hasRouteShelf()) {
            const auto road=flight.compactStatus(false);
            if(road.y!=status.y || status.y<0.f || status.height!=road.height ||
               std::abs(status.y+status.height-shelf.y)>.001f ||
               std::abs(shelf.y+shelf.height-rail.y)>.001f ||
               std::abs(shelf.y+flight.routeShelf(false).height-field.y)>.001f ||
               shelf.height<32.f*flight.scale())
                throw std::runtime_error("Portrait route displaced the pilot, score or health rail");
        } else if(shelf.height!=0.f || (!flight.sidePanels && w*16<=h*9))
            throw std::runtime_error("Portrait route did not follow available headroom");
        if(rail.y<-.001f || rail.x<field.x-.001f || rail.width>field.width+.001f ||
           rail.height<19.f*flight.scale() || std::abs(rail.y+rail.height-field.y)>.001f ||
           (!flight.sidePanels && (status.height<33.f*flight.scale() ||
                                  std::abs(status.y+status.height+shelf.height-rail.y)>.001f ||
                                  flight.compactStatus(false).height!=flight.topHud.height)))
            throw std::runtime_error("The encounter rail covered the playfield or pilot instruments");
        if (field.width <= 0 || field.height <= 0 || field.x < 0 || field.y < 0 ||
            field.x + field.width > w + .01f || field.y + field.height > h + .01f ||
            std::abs(flight.worldWidth() - FieldWidth) > .001f ||
            std::abs(field.x + field.width * .5f - w * .5f) > 1.f)
            throw std::runtime_error("The centred 3:4 playfield changed shape at this window size");
        if (w >= 1.28f * h) {
            if (!flight.sidePanels || flight.left.width != field.x || flight.right.x != field.x + field.width ||
                std::abs(flight.left.width - flight.right.width) > 1.f ||
                std::abs(flight.right.x + flight.right.width - w) > .01f)
                throw std::runtime_error("Flight panels did not fill the available space beside the field");
        } else {
            const float top = flight.topHud.y + flight.topHud.height;
            if (flight.sidePanels || flight.topHud.height < 1 || std::abs(top - field.y) > 1.f ||
                std::abs(flight.topHud.y - (h - field.y - field.height)) > 1.f ||
                (field.width < w - 4.f && field.height < h - flight.topHud.height - 4.f))
                throw std::runtime_error("The compact playfield was cropped, overlapped by its HUD, or unnecessarily small");
        }
        const auto base = menuViewport(w, h);
        const auto config = settingsViewport(w,h);
        const auto glass=settingsGlass(config.compact);
        if(config.x+glass.x*config.scale<-.01f || config.y+glass.y*config.scale<-.01f ||
           config.x+(glass.x+glass.width)*config.scale>w+.01f ||
           config.y+(glass.y+glass.height)*config.scale>h+.01f ||
           (config.compact?glass.y<settingsBackButton(true).y+settingsBackButton(true).height:
                           glass.x<SettingsEdge))
            throw std::runtime_error("The inspection window covered a control or fell off the faceplate");
        for (int i=0; i<SettingCount; ++i) {
            const auto id=static_cast<Setting>(i);
            const auto row=settingRow(id,config.compact);
            for (int step : {-1,0,1}) {
                const int px=std::lround(config.x+(row.x+row.width-128+step*101)*config.scale);
                const int py=std::lround(config.y+(row.y+24)*config.scale);
                const auto target=settingsAt(px,py,w,h);
                if(target.row!=id || target.step!=step || target.target!=settingCommand(id))
                    throw std::runtime_error("Preference arrows lost their targets after resizing");
            }
        }
        // The labels are a safe place to move focus. Only the handle,
        // detents and the arrows may change a preference.
        for(int i=0;i<SettingCount;++i) {
            const auto id=Setting(i);
            const auto box=settingRow(id,config.compact);
            const auto pixel=[&](float x){return int(std::lround(config.x+x*config.scale));};
            const int y=int(std::lround(config.y+(box.y+21)*config.scale));
            const auto label=settingsAt(pixel(box.x+54),y,w,h);
            FlightSettings mix;
            if(label.step || label.row!=id || label.selection(mix))
                throw std::runtime_error("Setting label unexpectedly changed its control");
            SettingsMenu menu;
            if(!volumeRow(id)) {
                const auto value=settingsAt(pixel(box.x+box.width-128),y,w,h);
                for(int at=0;at<=mix.Limits[i];++at) {
                    mix.set(id,at);
                    menu.step(mix,0,0,value.row,value.selection(mix));
                    if(mix.get(id)!=(at+1)%(mix.Limits[i]+1))
                        throw std::runtime_error("Rotary selector skipped a position");
                }
                continue;
            }
            const VolumeRail rail(box);
            for(int step:{-1,1}) {
                const int x=pixel(box.x+box.width-arrowInset(id,step));
                if(settingsAt(x,y,w,h).step!=step) throw std::runtime_error("A volume arrow landed in the fader rail");
            }
            VolumeDrag drag;
            drag.start(label);
            if(drag.grabbed) throw std::runtime_error("Dragging a caption changed a volume");
            for(int v=0;v<=10;++v) {
                const int x=pixel(rail.at(v));
                const auto hit=settingsAt(x,y,w,h);
                if(hit.step || hit.selection(mix)!=v || hit.row!=id)
                    throw std::runtime_error("Volume slider notch disagreed with its hit map");
                drag.start(hit);
                menu.step(mix,0,0,hit.row,hit.selection(mix));
                if(mix.get(id)!=v || drag.release(true) || drag.position(pixel(rail.at(10-v)),y,w,h)!=10-v)
                    throw std::runtime_error("Drag lost its original fader");
            }
            if(drag.position(-500,y,w,h)!=0 || drag.position(w+500,y,w,h)!=10 ||
               drag.position(1,y,0,h) || !drag.release(false) || drag.grabbed || drag.release(false))
                throw std::runtime_error("Volume capture survived focus loss or failed to clamp");
        }
        for(Setting id:{Setting::Music,Setting::Effects}) {
            const VolumeDial dial(config.compact,id);
            const auto px=[&](float v){return int(std::lround(config.x+v*config.scale));};
            const auto py=[&](float v){return int(std::lround(config.y+v*config.scale));};
            VolumeDrag turn;
            for(int v=0;v<=10;++v) {
                const float a=VolumeDial::angle(v*.1f);
                const int x=px(dial.centre.x+46.f*std::cos(a));
                const int y=py(dial.centre.y+46.f*std::sin(a));
                const auto hit=settingsAt(x,y,w,h,{},true);
                if(!hit.dial || hit.row!=id || hit.notch!=v ||
                   settingsAt(x,y,w,h).target!=Command::None ||
                   settingsAt(x,y,w,h,{BindingMenu::Mode::Browse},true).dial)
                    throw std::runtime_error("Turnable dial disagreed with its visible graduations");
                if(!v) turn.start(hit);
                if(!turn.onDial() || turn.grabbed!=id || turn.position(x,y,w,h)!=v)
                    throw std::runtime_error("A captured dial lost its original channel or angle");
            }
            const int x=px(dial.centre.x);
            for(float delta:{0.f,39.f}) {
                const int y=py(dial.centre.y+delta);
                if(settingsAt(x,y,w,h,{},true).dial || turn.position(x,y,w,h))
                    throw std::runtime_error("The axle or the gap under the dial changed volume");
            }
            if(!turn.release(false) || turn.grabbed || turn.onDial())
                throw std::runtime_error("A hidden dial held the mouse");
        }
        const auto settingsHit=[&](MenuButton box,BindingMenu bindings) {
            const int x=std::lround(config.x+(box.x+.5f*box.width)*config.scale);
            const int y=std::lround(config.y+(box.y+.5f*box.height)*config.scale);
            if(x<0 || x>=w || y<0 || y>=h) throw std::runtime_error("Flight input editor was clipped");
            return settingsAt(x,y,w,h,bindings).target;
        };
        const auto mute=settingsMuteButton(config.compact);
        if(settingsHit(mute,{})!=Command::ToggleMute ||
           settingsHit(mute,{BindingMenu::Mode::Browse})!=Command::None ||
           settingsHit(mute,{BindingMenu::Mode::Capture})!=Command::None)
            throw std::runtime_error("Mute must only respond on the main settings panel");
        if(settingsHit(bindingsButton(config.compact),{})!=Command::OpenBindings)
            throw std::runtime_error("Control layout cannot be opened with the mouse");
        for(int slot=0;slot<=FlightControls::Count;++slot) {
            const auto cell=bindingBox(slot,config.compact);
            if(clickedBinding(settingsHit(cell,{BindingMenu::Mode::Browse}))!=slot ||
               settingsHit(cell,{BindingMenu::Mode::Capture})!=Command::None ||
               settingsHit(cell,{BindingMenu::Mode::Reset})!=(slot==FlightControls::Count?bindingCommand(slot):Command::None))
                throw std::runtime_error("Flight controls accepted an inactive cell or lost the selected button");
        }
        for(auto mode:{BindingMenu::Mode::Browse,BindingMenu::Mode::Capture,BindingMenu::Mode::Reset})
            if(settingsHit(settingsBackButton(config.compact),{mode})!=Command::CloseOptions)
                throw std::runtime_error("Capture cannot be cancelled after resizing");
        const auto select = practiceViewport(w, h);
        const auto pause = pauseViewport(w, h);
        if(pause.scale!=std::min(w/540.f,h/720.f) ||
           std::abs(pause.x+640.f*pause.scale-w*.5f)>.001f ||
           pause.x+401.f*pause.scale<0.f)
            throw std::runtime_error("Pause controls jumped at a menu breakpoint");
        for(auto [b,expected]:std::array{
            std::pair{KeepFlightButton,Command::KeepFlight},std::pair{LeaveFlightButton,Command::LeaveFlight},
            std::pair{PauseOptionsButton,Command::None},std::pair{ResumeButton,Command::None},
            std::pair{PauseMuteButton,Command::None},
            std::pair{PauseReturnButton,Command::None},std::pair{RestartPracticeButton,Command::None}}) {
            const int x=int(pause.x+pause.scale*(b.x+b.width*.5f));
            const int y=int(pause.y+pause.scale*(b.y+b.height*.5f));
            if(menuAt(Screen::Paused,x,y,w,h,false,true,0,false,false,false,true,true,false,false,
                      {.confirmingExit=true})!=expected)
                throw std::runtime_error("Exit screen let a hidden pause action through");
        }
        const auto hit = [=](Screen screen, const MenuViewport& view, const MenuButton& button, bool practice = false) {
            const int x = std::lround(view.x + (button.x + .5f * button.width) * view.scale);
            const int y = std::lround(view.y + (button.y + .5f * button.height) * view.scale);
            if (x < 0 || x >= w || y < 0 || y >= h) throw std::runtime_error("Menu button outside the screen");
            return menuAt(screen, x, y, w, h, practice);
        };
        if(hit(Screen::ListeningRoom,select,TapeLayout{select.compact}.mute())!=Command::ToggleMute)
            throw std::runtime_error("Sound switch on the tape deck became unreachable");
        if (hit(Screen::SectorClear, select, sectorContinueButton(select.compact)) != Command::Launch)
            throw std::runtime_error("District clear confirmation is unreachable at this window size");
        const auto poster=titleViewport(w,h);
        if(hit(Screen::Paused,pause,PauseOptionsButton)!=Command::OpenOptions ||
           hit(Screen::Paused,pause,PauseMuteButton)!=Command::ToggleMute)
            throw std::runtime_error("Pause options lost their hit target");
        const auto titleAt=[&](float x,float y) {
            return menuAt(Screen::Title,std::lround(poster.x+x*poster.scale),std::lround(poster.y+y*poster.scale),w,h);
        };
        const TitleFooter strip(w/poster.scale);
        const auto switchAt=[&](MenuButton key,Command action) {
            const float cx=key.x+key.width*.5f,cy=key.y+key.height*.5f;
            const auto pad=menuAt(Screen::Title,std::lround(poster.x+cx*poster.scale),std::lround(poster.y+cy*poster.scale),
                                  w,h,false,false,0,false,false,false,false,false,false,false,{.padTitle=true});
            if(titleAt(cx,cy)!=action || titleAt(key.x+2,key.y+2)!=action ||
               titleAt(key.x+key.width-2,key.y+key.height-2)!=action ||
               titleAt(key.x-3,cy)!=Command::None || titleAt(cx,key.y-3)!=Command::None ||
               pad!=Command::None)
                throw std::runtime_error("Title footer missed a switch face, an inert gap or a pad hint");
        };
        switchAt(strip.display,Command::ToggleFullscreen);
        switchAt(strip.sound,Command::ToggleMute);
        switchAt(strip.quit,Command::QuitTitle);
        for(std::size_t i=0;i<titleEntries.size();++i) {
            const auto& [action,command,b]=titleEntries[i];
            if(i!=std::size_t(action) || titleFocus(command)!=action ||
               hit(Screen::Title,poster,b)!=command ||
               titleAt(b.x+2,b.y+2)!=command || titleAt(b.x+b.width-2,b.y+b.height-2)!=command)
                throw std::runtime_error("Title strip, cursor and corners disagree");
            if(titleAt(b.x+b.width+3,b.y+b.height*.5f)!=Command::None ||
               titleAt(b.x+b.width*.5f,b.y+b.height+3)!=Command::None)
                throw std::runtime_error("The gap between title controls should be inert");
            if(navigateTitle(action,1,0)!=titleEntries[(i+2)%8].action ||
               navigateTitle(action,-1,0)!=titleEntries[(i+6)%8].action ||
               navigateTitle(action,0,i%2?-1:1)!=titleEntries[i^1].action)
                throw std::runtime_error("Title navigation left the selected column or skipped a row");
        }
        const DifficultyLayout layout(w/poster.scale);
        for (Difficulty level : allDifficulties) {
            const auto row = layout.row(level);
            const auto outside = MenuButton{row.x + 8, row.y + row.height + 2, row.width - 16, 6};
            if (difficultyForCommand(hit(Screen::DifficultySelect, poster, row)) != level ||
                hit(Screen::DifficultySelect, poster, outside) != Command::None)
                throw std::runtime_error("Difficulty rows do not match their click targets and gaps");
        }
        if (hit(Screen::DifficultySelect, poster, layout.next()) != Command::Launch ||
            hit(Screen::DifficultySelect, poster, layout.back()) != Command::ReturnToTitle ||
            difficultyForCommand(Command::Launch) || difficultyForCommand(Command::ReturnToTitle))
            throw std::runtime_error("Changing difficulty and confirming it share an input target");
        const HangarLayout hangar(w/poster.scale);
        for (auto pilot : {Pilot::Nagi, Pilot::Kohaku, Pilot::Shion}) {
            const auto tab = hangar.card(pilot);
            if (pilotForCommand(hit(Screen::PilotSelect, poster, tab)) != pilot)
                throw std::runtime_error("Pilot tab selected a different pilot");
        }
        if (hit(Screen::PilotSelect, poster, hangar.launch()) != Command::Launch ||
            hit(Screen::PilotSelect, poster, hangar.test()) != Command::OpenTestFlight ||
            hit(Screen::PilotSelect, poster, hangar.bomb()) != Command::PreviewBomb ||
            hit(Screen::PilotSelect, poster, {hangar.bomb().x+8,534,20,9}) != Command::None ||
            hit(Screen::PilotSelect, poster, hangar.back()) != Command::ReturnToTitle ||
            hit(Screen::PilotSelect, poster, {270, 290, 30, 30}) != Command::None)
            throw std::runtime_error("Pilot selection controls are misplaced");
        const auto rack=practiceLayout(w,h);
        const auto& route=rack.view;
        if(rack.lift>0.f) {
            const auto glass=rack.photograph();
            const float left=glass.x+glass.scale*PracticeGlass.x;
            const float top=glass.y+glass.scale*PracticeGlass.y;
            if(left<0.f || left+glass.scale*PracticeGlass.width>w || top<0.f ||
               top+glass.scale*PracticeGlass.height>=route.y+PracticeRack.y*route.scale ||
               hit(Screen::PracticeSelect,glass,PracticeGlass)!=Command::None)
                throw std::runtime_error("A district photo took input or covered the station keys");
        }
        for(float dx:{23.f,125.f,222.f}) for(float dy:{13.f,JournalButton.height-9.f}) {
            const int x=std::lround(route.x+(JournalButton.x+dx)*route.scale);
            const int y=std::lround(route.y+(JournalButton.y+dy)*route.scale);
            if(x<0 || x>=w || y<0 || y>=h ||
               menuAt(Screen::PracticeSelect,x,y,w,h,true,false)!=Command::None ||
               menuAt(Screen::PracticeSelect,x,y,w,h,true,true)!=Command::OpenTechniques)
                throw std::runtime_error("An empty reel took input or part of its recorded label was unreachable");
        }
        for (int i = 1; i <= ExtraSector; ++i) {
            const auto name=hit(Screen::PracticeSelect,route,practiceRow(i));
            const auto quick=hit(Screen::PracticeSelect,route,practiceShortcutButton(i));
            if(practiceStageFor(name)!=i || quick!=practiceShortcut(i))
                throw std::runtime_error("A district name or its quick arrow opened the wrong sector");
            for(int current=1;current<=ExtraSector;++current) {
                MenuInput pin,direct;
                choosePracticeRow(pin,name,current);
                choosePracticeRow(direct,quick,current);
                if(pin.practiceStage || current+pin.direction!=i || direct.direction || direct.practiceStage!=i)
                    throw std::runtime_error("The practice selector confused a choice with a shortcut");
            }
        }
        for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true}) {
            const int count=(mid?midbossFor(sector):bossFor(sector)).phases;
            if(practiceKey(1,count).width<32.f)
                throw std::runtime_error("A high-bar district squeezed its last numbered key");
            for(bool forward:{false,true}) {
                const auto key=barStepButton(count,forward);
                const int x=std::lround(route.x+(key.x+key.width*.5f)*route.scale);
                const int y=std::lround(route.y+(key.y+key.height*.5f)*route.scale);
                const auto stepAt=[&](int first) {
                    return menuAt(Screen::PracticeSelect,x,y,w,h,true,false,0,false,false,true,false,false,
                                  false,false,{.practiceBars=count,.practiceFirstBar=first});
                };
                if(stepAt(forward?count:1)!=Command::None ||
                   stepAt(forward?1:count)!=(forward?Command::NextBar:Command::PreviousBar))
                    throw std::runtime_error("A muted navigation key could still be pressed or its neighbour was lost");
            }
            for(int i=1;i<=count;++i) for(bool onPortrait:{false,true}) {
                const auto b=onPortrait?practiceLamp(i,count):practiceKey(i,count);
                const int mx=std::lround(route.x+(b.x+b.width*.5f)*route.scale);
                const int my=std::lround(route.y+(b.y+b.height*.5f)*route.scale);
                const auto bar=[&](bool direct) {
                    return practiceBarFor(menuAt(Screen::PracticeSelect,mx,my,w,h,true,true,0,false,false,
                                                direct,false,false,false,false,{.practiceBars=count}));
                };
                if(bar(false) || bar(true)!=(onPortrait && route.compact?0:i))
                    throw std::runtime_error("An HP selector lamp is clipped, aliased or active on the route");
            }
        }
        if (hit(Screen::PracticeSelect, route, PracticeBackButton) != Command::ReturnToTitle ||
            hit(Screen::PracticeSelect, route, PracticeConfirmButton) != Command::Launch ||
            hit(Screen::PracticeClear, select, RetryButton) != Command::Launch ||
            hit(Screen::PracticeClear, select, ResultReturnButton) != Command::ReturnToTitle ||
            hit(Screen::GameOver, select, RetryButton, true) != Command::Launch ||
            hit(Screen::GameOver, select, ResultReturnButton, true) != Command::ReturnToTitle ||
            hit(Screen::GameOver, select, RetryButton) != Command::Launch ||
            hit(Screen::Victory, select, RetryButton) != Command::Launch ||
            hit(Screen::Victory, select, ResultReturnButton) != Command::ReturnToTitle)
            throw std::runtime_error("Practice retry or back is unreachable");
        for(auto id:{Setting::Music,Setting::Effects}) {
            const auto row=id==Setting::Music?MusicDownButton:EffectsDownButton;
            const auto px=[&](float x){return int(std::lround(pause.x+x*pause.scale));};
            const int y=int(std::lround(pause.y+(row.y+row.height*.5f)*pause.scale));
            VolumeDrag drag;
            drag.startPause(Command::EffectsUp);
            if(drag.grabbed) throw std::runtime_error("The plus key grabbed a lever");
            for(int n=0;n<=10;++n) {
                const int x=px(PauseVolumeRail.at(n));
                const auto command=menuAt(Screen::Paused,x,y,w,h);
                drag.startPause(command);
                if(command!=settingCommand(id) || !drag.onPause() || drag.grabbed!=id ||
                   drag.position(x,y,w,h)!=n || drag.position(px(PauseVolumeRail.at(10-n)),0,w,h)!=10-n)
                    throw std::runtime_error("Pause volume changed rows or missed a detent");
            }
            if(drag.release(true) || drag.position(w+50,-1,w,h)!=10 || drag.position(-50,h,w,h)!=0 ||
               !drag.release(false) || drag.position(0,0,w,h) || drag.onPause())
                throw std::runtime_error("A pause fader failed to clamp or kept the mouse");
        }
        if (hit(Screen::Paused, pause, MusicDownButton) != Command::MusicDown ||
            hit(Screen::Paused, pause, MusicUpButton) != Command::MusicUp ||
            hit(Screen::Paused, pause, EffectsDownButton) != Command::EffectsDown ||
            hit(Screen::Paused, pause, EffectsUpButton) != Command::EffectsUp ||
            hit(Screen::Paused, pause, ResumeButton) != Command::Resume ||
            hit(Screen::Paused, pause, PauseReturnButton) != Command::ReturnToTitle)
            throw std::runtime_error("Pause menu has an unreachable action");
        if (hit(Screen::Playing, pause, MusicDownButton) != Command::None ||
            hit(Screen::Dialogue, base, LaunchButton) != Command::None ||
            menuAt(Screen::PracticeSelect, 0, 0, w, h) != Command::None ||
            menuAt(Screen::Title, 69, 540, 0, h) != Command::None)
            throw std::runtime_error("Inactive menu accepted a click");
    }
    const auto normal = flightLayout(1280,720), wide = flightLayout(1920,720);
    if (normal.field.height != wide.field.height || normal.field.width != wide.field.width ||
        wide.left.width <= normal.left.width || wide.right.width <= normal.right.width)
        throw std::runtime_error("Widening a landscape display did not expand only the side panels");
    const auto before = flightLayout(921,720), after = flightLayout(922,720);
    if (before.sidePanels || !after.sidePanels || before.field.width != after.field.width ||
        before.field.height != after.field.height || std::abs(before.field.y - after.field.y) > 1.f)
        throw std::runtime_error("Switching HUDs made the playfield jump at the window breakpoint");
}
