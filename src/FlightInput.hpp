#pragma once

#include "FlightControls.hpp"

#include <Tsukino/Core/Input/InputActionMap.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>

namespace neon::controls {

using Key=Tsukino::Input::KeyCode;
using Button=Tsukino::Input::GamepadButton;
using Map=FlightControls;

inline constexpr auto buttons=std::to_array<Button>({
    Button::A,Button::LeftShoulder,Button::B,Button::X,Button::RightShoulder,
    Button::LeftTrigger,Button::RightTrigger,Button::LeftThumb,Button::RightThumb
});
static_assert(buttons.size()==Map::Buttons.size());

inline constexpr auto keys=[] {
    std::array<Key,Map::Keys.size()> result{};
    static_assert(int(Key::A)=='A' && int(Key::Z)=='Z' && int(Key::D0)=='0' && int(Key::D9)=='9');
    for(std::size_t i=0;i<result.size();++i) {
        const auto name=Map::Keys[i];
        result[i]=name=="SHIFT"?Key::Shift:name=="CTRL"?Key::Control:
                  name=="SPACE"?Key::Space:name=="TAB"?Key::Tab:static_cast<Key>(name.front());
    }
    return result;
}();

inline Tsukino::Input::InputBinding binding(const Map& map,Map::Slot shot) {
    Tsukino::Input::InputBinding result;
    result.keys.push_back(keys[map.codes[shot]]);
    if(shot==Map::Shot) result.keys.push_back(keys[map.codes[Map::Alternate]]);
    result.buttons.push_back(buttons[map.codes[Map::PadShot+int(shot)]]);
    return result;
}

inline Tsukino::Input::InputAxisBinding directions(const Map& map) {
    return {
        {{Key::Up,keys[map.codes[Map::Up]]},{Button::DPadUp}},
        {{Key::Down,keys[map.codes[Map::Down]]},{Button::DPadDown}},
        {{Key::Left,keys[map.codes[Map::Left]]},{Button::DPadLeft}},
        {{Key::Right,keys[map.codes[Map::Right]]},{Button::DPadRight}},
        Tsukino::Input::GamepadStick::Left
    };
}

inline void read(const Tsukino::Input::InputSystem& input,const Map& map,const BindingMenu& menu,BindingInput& edit) {
    edit.held=0;
    for(int i=0;i<Map::Count;++i) {
        const bool down=i<Map::KeyCount ? input.IsKeyDown(keys[map.codes[i]]) :
                                        input.IsButtonDown(buttons[map.codes[i]]);
        if(down) edit.held|=std::uint16_t(1u<<i);
    }
    // Only a fresh edge on the selected device can complete capture. In
    // particular, holding the confirm button cannot bind it a second time.
    if(!menu.capturing() || edit.code>=0) return;
    if(menu.slot()<Map::KeyCount) {
        for(int i=0;i<int(keys.size());++i)
            if(input.IsKeyPressed(keys[i])) {edit.code=i;return;}
        edit.rejected|=input.AnyKeyPressed();
    } else {
        for(int i=0;i<int(buttons.size());++i)
            if(input.IsButtonPressed(buttons[i])) {edit.code=i;return;}
        edit.rejected|=input.IsButtonPressed(Button::Start) || input.IsButtonPressed(Button::Y);
    }
}

// Track the controls actually used, including rebound triggers and slight
// stick movements below the threshold for a menu press. Mouse motion and
// volume changes must not mask a disconnect during a volley.
inline bool lostPad(const Tsukino::Input::InputSystem& input,const Map& map,
                    FlightDevices& devices,bool playing) {
    std::uint32_t connected=0,used=0;
    static_assert(Tsukino::Input::kMaxGamepads<=32);
    for(unsigned slot=0;slot<Tsukino::Input::kMaxGamepads;++slot) {
        const auto& pad=input.GetGamepad(slot);
        if(!pad.IsConnected()) continue;
        const auto bit=std::uint32_t{1}<<slot;
        connected|=bit;
        const auto stick=pad.GetLeftStick();
        const float x=static_cast<float>(stick.x),y=static_cast<float>(stick.y);
        bool steering=x*x+y*y>.0025f || pad.IsButtonDown(Button::DPadLeft) || pad.IsButtonDown(Button::DPadRight) ||
                      pad.IsButtonDown(Button::DPadUp) || pad.IsButtonDown(Button::DPadDown);
        for(int i=Map::KeyCount;i<Map::Count;++i) steering|=pad.IsButtonDown(buttons[map.codes[i]]);
        if(steering || (!playing && pad.AnyButtonPressed())) used|=bit;
    }
    bool keyboard=input.IsKeyPressed(Key::Left)||input.IsKeyPressed(Key::Right)||
                  input.IsKeyPressed(Key::Up)||input.IsKeyPressed(Key::Down);
    if(!playing) keyboard|=input.IsKeyPressed(Key::Enter)||input.IsKeyPressed(Key::Space)||input.IsKeyPressed(Key::LButton)||
                           input.IsKeyPressed(Key::Escape)||input.IsKeyPressed(Key::P);
    for(int i=0;i<Map::KeyCount;++i) keyboard|=input.IsKeyPressed(keys[map.codes[i]]);
    return devices.update(connected,used,keyboard);
}
} // namespace neon::controls
