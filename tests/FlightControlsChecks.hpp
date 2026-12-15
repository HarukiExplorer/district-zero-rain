#pragma once

#include "FlightRecord.hpp"
#include <sstream>
#include <stdexcept>

namespace neon::binding_tests {

inline void check() {
    using C=FlightControls;
    const auto require=[](bool ok,const char* message) { if(!ok) throw std::runtime_error(message); };
    constexpr auto keys=PromptDevice::Keyboard,pad=PromptDevice::Gamepad;
    static_assert(promptDevice(false,true,false)==keys && promptDevice(true,true,false)==pad);
    static_assert(promptDevice(true,false,false)==keys && promptDevice(true,true,true)==keys);
    const C defaults;
    require(defaults.valid() && defaults.hint(C::Shot,true)=="Z / SPACE  /  A" &&
            defaults.hint(C::Focus)=="SHIFT  /  LB" && defaults.hint(C::Bomb)=="X  /  B",
            "The factory layout or its coaching hints changed");
    for(int slot=0;slot<C::Count;++slot) for(int i=-1;i<=int(C::Keys.size());++i) {
        auto map=defaults;
        const int swap=map.assign(slot,i);
        if(!C::allowed(slot,i)) {
            require(map==defaults && swap<0,"An invalid flight binding changed the layout");
            continue;
        }
        require(map.valid() && map.codes[slot]==i,"A binding left an action unreachable");
        for(const auto action:{C::Shot,C::Focus,C::Bomb}) {
            const auto caption=std::string(map.label(action))+
                (action==C::Shot?" / "+std::string(map.label(C::Alternate)):"");
            require(map.hint(action,keys,true)==caption && map.hint(action,pad,true)==map.label(C::PadShot+int(action)),
                    "The key on the flight desk disagrees with the selected device or the active binding");
        }
        for(int j=0;j<C::Count;++j) if(j!=slot) {
            const int expected=j==swap?defaults.codes[slot]:defaults.codes[j];
            require(map.codes[j]==expected,"Assigning a flight input changed an unrelated action");
        }
    }

    Game g;
    constexpr float dt=1.f/60.f;
    const auto send=[&](BindingInput edit={},bool back=false,int y=0,int x=0) {
        Input input;
        input.menu.bindings=edit;
        input.menu.back=back;
        input.menu.direction=y;
        input.menu.horizontal=x;
        g.update(dt,input);
    };
    Input options;
    options.menu.options=true;
    g.update(dt,options);
    send({.open=true});
    auto& menu=g.options.bindings;
    auto& controls=g.settings.controls;
    require(menu.visible() && menu.slot()==C::Shot && g.screen==Screen::Title,"Layout left the title");
    send({.select=true});
    send({.rejected=true});
    require(menu.capturing() && menu.rejected && controls==defaults,"Reserved key escaped capture");
    send({.code=defaults.codes[C::Bomb]});
    require(!menu.capturing() && menu.swapped==C::Bomb && controls.hint(C::Bomb)=="Z  /  B",
            "Duplicate key did not trade places");
    send({.clicked=C::PadFocus});
    send({.code=5});
    require(controls.hint(C::Focus)=="SHIFT  /  LT","A trigger was not reflected in training");
    send({.clicked=C::Up});
    send({.code=9});
    require(controls.label(C::Up)=="TAB","The alternate movement keys cannot be edited");
    send({.clicked=C::PadBomb});
    send({},true);
    require(menu.visible() && !menu.capturing() && controls.label(C::PadBomb)=="B","Back during capture changed a button");
    send({},true);
    require(!menu.visible() && g.options.open && g.screen==Screen::Title,"Back left two menus");
    send({},true);
    require(!g.options.open,"The options panel cannot be dismissed");

    const auto chosen=controls;
    FlightRecord record;
    record.capture(g,false,7,9);
    std::ostringstream stream;
    record.write(stream);
    auto text=stream.str();
    std::istringstream saved(text);
    const auto loaded=FlightRecord::read(saved);
    require(loaded.settings.controls==chosen && loaded.settings.music()==7,"Lost bindings at startup");
    const auto first=text.find("bindings-v1");
    require(first!=std::string::npos,"Layout has no record");
    const auto rest=text.substr(text.find('\n',first));
    for(const auto line:{"","bindings-v1 1","bindings-v1 0 0 2 3 4 5 6 7 0 1 2",
                         "bindings-v1 0 1 2 3 4 5 6 7 0 -1 2","bindings-v1 3 1 2 0 4 5 6 7 0 1 2 3"}) {
        std::istringstream legacy(text.substr(0,first)+line+rest);
        const auto safe=FlightRecord::read(legacy);
        require(safe.settings.controls==defaults && safe.settings.effects()==9,"Damaged layout poisoned other settings");
    }
    g.startPractice(1);
    require(controls==chosen,"Starting practice erased control remapping");
    g.update(dt,Input{.pause=true});
    g.update(dt,options);
    const auto age=g.elapsed;
    send({.open=true,.fromPad=true});
    require(menu.slot()==C::PadShot && g.screen==Screen::Paused,"Pad setup did not select the gamepad");
    send({},false,0,-1);
    require(menu.slot()==C::Shot,"Switching devices changed the selected action");
    send({.clicked=C::Count});
    send({},true);
    require(menu.visible() && !menu.confirmingReset() && controls==chosen,"Reset had no cancellation");
    send({.select=true});
    send({.select=true});
    require(menu.visible() && controls==defaults && g.screen==Screen::Paused && g.elapsed==age,
            "Reset advanced combat or failed to restore the factory layout");

    FlightDevices devices;
    require(!devices.update(3,1,false) && !devices.update(1,0,false) && devices.piloting==1,
            "Disconnecting an unused pad interrupted the flight");
    require(devices.update(0,0,false) && !devices.update(0,0,false),
            "A released pad failed to pause on disconnect or paused twice");
    devices.update(2,2,false);
    devices.update(2,0,true);
    require(!devices.update(0,0,false),"An old pad interrupted the keyboard pilot");
    devices.update(3,1,false);
    devices.update(3,2,false);
    require(!devices.update(2,0,false) && devices.update(0,0,false),"Pad handoff used the device count as identity");

    Game active;
    active.startPractice(1);
    active.player.invulnerable=0.f;
    active.bullets.push_back({active.player.pos,{},BulletKind::Orb,3.f});
    active.bullets.push_back({{140.f,200.f},{0.f,145.f},BulletKind::Orb,3.f});
    active.update(dt,{});
    const auto timer=active.player.deathbombTime,when=active.elapsed;
    require(timer>0.f && !active.bullets.empty(),"Disconnect test did not start with live rounds");
    const float y=active.bullets.back().pos.y;
    active.update(dt,Input{.lostPad=true});
    require(active.screen==Screen::Paused && active.pausedByDisconnect &&
            active.events.size()==1 && active.events.front().kind==EventKind::Pause,
            "A pad disconnect did not pause before the next tick");
    for(int i=0;i<30;++i)active.update(.1f,{});
    require(active.player.deathbombTime==timer && active.player.bombs==3 && active.player.lives==3 &&
            active.bullets.back().pos.y==y && active.elapsed==when,"A disconnect spent an input or advanced a round");
    active.update(dt,Input{.pause=true});
    require(!active.pausedByDisconnect && active.reentryLeft>0.f,"A reconnect skipped normal reentry");
    for(int i=0;i<180 && active.reentryLeft>0.f;++i)active.update(dt,{});
    active.update(dt,Input{.bomb=true});
    require(active.screen==Screen::Playing && active.player.bombs==2 && active.player.lives==3 &&
            active.player.deathbombTime==0.f,"A buffered contact became unavoidable on reconnection");
    active.update(dt,Input{.pause=true});
    require(!active.pausedByDisconnect,"Manual pause repeated a stale disconnect warning");
}

} // namespace neon::binding_tests
