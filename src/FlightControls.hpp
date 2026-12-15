#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace neon {

enum class PromptDevice { Keyboard, Gamepad };

// A parked cursor or a spare controller doesn't decide which label to show.
constexpr PromptDevice promptDevice(bool lastWasPad,bool connected,bool clicked) {
    return lastWasPad && connected && !clicked ? PromptDevice::Gamepad : PromptDevice::Keyboard;
}

// These are flight commands only. Arrows, the stick, D-pad and menu navigation
// stay available even when a pilot experiments with a new layout.
struct FlightControls {
    enum Slot { Shot, Focus, Bomb, Alternate, Up, Left, Down, Right, PadShot, PadFocus, PadBomb, Count };
    static constexpr int KeyCount=PadShot;
    static constexpr int PadCount=Count-KeyCount;
    static constexpr auto Keys=std::to_array<std::string_view>({
        "Z","SHIFT","X","SPACE","W","A","S","D",
        "CTRL","TAB","B","C","E","F","G","H","I","J","K","L","N","O","Q","R","U","V","Y",
        "0","1","2","3","4","5","6","7","8","9"
    });
    static constexpr auto Buttons=std::to_array<std::string_view>({"A","LB","B","X","RB","LT","RT","LS","RS"});
    std::array<int,Count> codes{0,1,2,3,4,5,6,7,0,1,2};
    bool operator==(const FlightControls&) const = default;

    static constexpr bool allowed(int slot,int code) {
        return slot>=0 && slot<Count && code>=0 && code<(slot<KeyCount?int(Keys.size()):int(Buttons.size()));
    }
    bool valid() const {
        for(int i=0;i<Count;++i) {
            if(!allowed(i,codes[i])) return false;
            for(int j=i<KeyCount?0:KeyCount;j<i;++j) if(codes[i]==codes[j]) return false;
        }
        return true;
    }
    std::string_view label(int slot) const {
        return slot<KeyCount ? Keys[codes[slot]] : Buttons[codes[slot]];
    }
    std::string hint(Slot action,PromptDevice device,bool alternate=false) const {
        if(action<=Bomb && device==PromptDevice::Gamepad) return std::string(label(PadShot+int(action)));
        std::string keys(label(action));
        if(action==Shot && alternate) keys.append(" / ").append(label(Alternate));
        return keys;
    }
    std::string hint(Slot action,bool alternate=false) const {
        auto keys=hint(action,PromptDevice::Keyboard,alternate);
        if(action>Bomb) return keys;
        return keys.append("  /  ").append(label(PadShot+int(action)));
    }
    // Swapping within one device leaves every action reachable.
    int assign(int slot,int code) {
        if(!allowed(slot,code)) return -1;
        const int end=slot<KeyCount?KeyCount:Count;
        for(int i=slot<KeyCount?0:KeyCount;i<end;++i) {
            if(i!=slot && codes[i]==code) {
                std::swap(codes[slot],codes[i]);
                return i;
            }
        }
        codes[slot]=code;
        return -1;
    }
};

// Connected pads are a bitset of Tsukino slots, not a count. Unplugging
// a spare should not interrupt a run, even when another pad is in use.
struct FlightDevices {
    std::uint32_t piloting{};

    bool update(std::uint32_t connected,std::uint32_t used,bool usedKeyboard) {
        const bool lost=(piloting&~connected)!=0;
        used&=connected;
        if(used) piloting=used;
        else if(usedKeyboard) piloting=0;
        else piloting&=connected; // Stay armed while coasting or using automatic fire.
        return lost;
    }
};

struct BindingInput {
    bool open{}, fromPad{}, select{}, rejected{};
    int clicked{-1}, code{-1};
    std::uint16_t held{};
};

struct BindingMenu {
    enum class Mode { Closed, Browse, Capture, Reset };
    enum class Response { None, Move, Confirm, Back };
    Mode mode{};
    int row{};
    bool pad{}, rejected{};
    int swapped{-1};
    std::uint16_t held{};
    static constexpr int ResetRow=FlightControls::KeyCount;
    bool visible() const { return mode!=Mode::Closed; }
    bool capturing() const { return mode==Mode::Capture; }
    bool confirmingReset() const { return mode==Mode::Reset; }
    int slot() const {
        return row==ResetRow ? FlightControls::Count :
               row+(pad && row<FlightControls::PadCount ? FlightControls::KeyCount : 0);
    }
    Response step(FlightControls& map,const BindingInput& input,bool back,int vertical,int horizontal) {
        if(!visible()) {
            *this={Mode::Browse,0,input.fromPad};
            return Response::Confirm;
        }
        held=input.held;
        if(back) {
            mode=mode==Mode::Browse ? Mode::Closed : Mode::Browse;
            rejected=false;
            swapped=-1;
            return Response::Back;
        }
        if(capturing()) {
            if(FlightControls::allowed(slot(),input.code)) {
                swapped=map.assign(slot(),input.code);
                mode=Mode::Browse;
                rejected=false;
                held=0;
                return Response::Confirm;
            }
            if(input.rejected) rejected=true;
            return Response::None;
        }
        if(confirmingReset()) {
            if(input.select || input.clicked==FlightControls::Count) {
                map={};
                mode=Mode::Browse;
                row=0;
                held=0;
                return Response::Confirm;
            }
            return Response::None;
        }
        const int previous=slot();
        if(input.clicked>=0 && input.clicked<=FlightControls::Count) {
            if(input.clicked==FlightControls::Count) row=ResetRow;
            else {
                pad=input.clicked>=FlightControls::KeyCount;
                row=input.clicked-(pad?FlightControls::KeyCount:0);
            }
        } else {
            row=std::clamp(row+std::clamp(vertical,-1,1),0,ResetRow);
            if(horizontal && row<FlightControls::PadCount) pad=horizontal>0;
        }
        if(input.select || input.clicked==slot()) {
            mode=row==ResetRow?Mode::Reset:Mode::Capture;
            rejected=false;
            swapped=-1;
            return Response::Confirm;
        }
        if(slot()==previous) return Response::None;
        swapped=-1;
        return Response::Move;
    }
};

} // namespace neon
