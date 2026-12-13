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
} // namespace neon::controls
