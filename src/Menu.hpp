#pragma once

#include "Game.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace neon {
struct KeyLegend {
    std::string_view keyboard,gamepad;
    constexpr std::string_view label(PromptDevice device) const {
        return device==PromptDevice::Gamepad?gamepad:keyboard;
    }
};
inline constexpr KeyLegend ConfirmKey{"ENTER","A"},CancelKey{"ESC","B"},ReportBackKey{"ESC","BACK"};

inline constexpr int PracticeKeyCount=[] {
    int count=0;
    for(int d=1;d<=ExtraSector;++d)
        count=std::max({count,bossFor(d).phases,midbossFor(d).phases});
    return count;
}();
enum class MenuCommand {
    None, Launch, Resume, ReturnToTitle, OpenPractice,
    Practice1, Practice2, Practice3, Practice4, Practice5, PracticeExtra,
    QuickPractice, QuickPracticeLast=QuickPractice+ExtraSector-1,
    MusicDown, MusicUp, EffectsDown, EffectsUp, PilotNagi, PilotKohaku, PilotShion,
    DifficultyEasy, DifficultyNormal, DifficultyHard, DifficultySavage, DifficultyUltimate,
    PracticeApproach, PracticeGuardian, OpenTechniques, Technique1, Technique2, Technique3, Technique4, Technique5,
    TechniquePrevious, TechniqueNext, OpenExtra, OpenOptions, CloseOptions, OpenTraining, OpenTestFlight, PreviewBomb, RelayCourse,
    SettingFirst, SettingLast = SettingFirst + SettingCount - 1,
    History, HoldSkip, OlderLine, NewerLine,
    PracticeIntercept, PreviousBar, NextBar, RestartPractice, NextPractice,
    OpenReview, CloseReview, PlayReview, StepBack, StepForward, SeekReview, TraceStart, TraceImpact,
    SuspendFlight, RestPrimary, RestSecondary, RestBack, RetryContact, KeepFlight, LeaveFlight, ToggleMute,
    OpenBindings, BindingFirst, BindingLast=BindingFirst+FlightControls::Count, ChangeLanguage, StudyTechnique,
    StudyPrevious, StudyNext, StudyPlay, OpenExpress, ToggleGhost, ContinueDistrict,
    OpenMusic, CoverArt, RepeatMode, PreviousTape, NextTape, TapeTab, TapeTabLast=TapeTab+2, TapeRow, TapeRowLast=TapeRow+6,
    FirstPracticeBar, LastPracticeBar=FirstPracticeBar+PracticeKeyCount-1,
    StudyEarlier, StudyLater, FirstStudyMark, LastStudyMark=FirstStudyMark+15,
    EarlierOpponent, LaterOpponent, SeekRadio, ToggleFullscreen, QuitTitle
};

inline constexpr bool canAdjust(MenuCommand command, int music, int effects) {
    switch (command) {
    case MenuCommand::MusicDown: return music > 0;
    case MenuCommand::MusicUp: return music < 10;
    case MenuCommand::EffectsDown: return effects > 0;
    case MenuCommand::EffectsUp: return effects < 10;
    default: return true;
    }
}

class MenuDwell {
public:
    bool update(Screen screen, MenuCommand target, bool focused, bool moved, bool activating, float dt) {
        if (!focused || screen_ != screen) {
            // A new screen or a regained focus can move a button under a stationary pointer.
            screen_ = focused ? std::optional{screen} : std::nullopt;
            target_ = target;
            remaining_ = 0.f;
            return false;
        }
        const bool entered = target != target_;
        target_ = target;
        if (activating || target == MenuCommand::None) {
            remaining_ = 0.f;
        } else if (entered) {
            remaining_ = moved ? .125f : 0.f;
        } else if (remaining_ > 0.f) {
            remaining_ -= std::clamp(dt, 0.f, .05f);
            return remaining_ <= 0.f;
        }
        return false;
    }

private:
    std::optional<Screen> screen_;
    MenuCommand target_{MenuCommand::None};
    float remaining_{};
};

// The engine reports the wheel in detents, including fractions on
// touchpads. Carry a fraction only on the surface that received it.
class MenuWheel {
    enum class Surface { None, Speech, Log, Tracks, Practice, Journal, Study, Replay };
    Surface previous_{Surface::None};
    float rest_{};

    static Surface surface(const Game& game) {
        if(game.options.open || game.intermission.visible()) return Surface::None;
        if(game.review.open()) return Surface::Replay;
        if(game.onRadio()) return game.radio.history?Surface::Log:Surface::Speech;
        if(game.screen==Screen::ListeningRoom && !game.listening.cover) return Surface::Tracks;
        if(game.screen==Screen::PracticeSelect) return Surface::Practice;
        if(game.screen==Screen::TechniqueSelect) {
            if(!game.studyingTechnique) return Surface::Journal;
            if(game.studyPaused) return Surface::Study;
        }
        return Surface::None;
    }

public:
    bool apply(const Game& game,Input& input,float delta,bool enabled) {
        const auto& m=input.menu;
        const bool occupied=input.pause || input.start || input.advance || input.radio.history ||
            input.radio.skipHeld || input.radio.step || input.radio.mark>=0 || m.back || m.direction || m.horizontal ||
            m.showCover || m.tapeStep || m.changeRepeat || m.techniques || m.studyTechnique || m.techniqueTurn || m.techniquePage ||
            m.practiceBarStep || m.reviewFrame>=0 || m.toggleReview || m.openPractice || m.restartPractice;
        const auto now=enabled && !occupied?surface(game):Surface::None;
        if(now!=previous_ || (delta && rest_*delta<0.f)) rest_=0.f;
        previous_=now;
        if(now==Surface::None || !delta || !std::isfinite(delta)) return false;
        rest_+=delta;
        if(std::abs(rest_)<.99999f) return false;
        // One physical gesture must not skip a whole menu or carry on
        // scrolling after the user changes screens.
        const int step=rest_>0.f?-1:1;
        rest_=std::abs(rest_)<1.f?0.f:std::fmod(rest_,1.f);
        switch(now) {
        case Surface::Speech:
            if(step>0 || game.radio.held>0.f) return false;
            input.radio.history=true;
            break;
        case Surface::Log: input.radio.step=step; break;
        case Surface::Replay: case Surface::Study: input.menu.horizontal=step; break;
        case Surface::Tracks: case Surface::Practice: case Surface::Journal: input.menu.direction=step; break;
        default: return false;
        }
        return true;
    }
};

struct MenuButton {
    float x, y, width, height;
    constexpr bool contains(float px, float py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
};

struct TapeLayout {
    bool compact;
    constexpr float left() const { return compact?40.f:64.f; }
    constexpr float width() const { return compact?560.f:484.f; }
    constexpr MenuButton tab(int i) const {
        const float step=(width()+9.f)/3.f;
        return {left()+step*i,compact?180.f:124.f,step-9.f,40.f};
    }
    constexpr MenuButton row(int i) const {
        return {left(),compact?226.f+39.f*i:170.f+47.f*i,width(),compact?38.f:46.f};
    }
    constexpr MenuButton mute() const { return {left()+173,520,154,35}; }
    constexpr MenuButton wind(bool next) const {
        return {left()+(next?82.f:3.f),598,75,36};
    }
    constexpr MenuButton footer(int i) const {
        const float step=(width()+8.f)/3.f;
        return {left()+step*i,650.f,step-8.f,40.f};
    }
};
inline constexpr MenuCommand musicTab(int i) { return MenuCommand(int(MenuCommand::TapeTab)+i); }
inline constexpr MenuCommand musicRow(int i) { return MenuCommand(int(MenuCommand::TapeRow)+i); }
inline constexpr MenuButton LaunchButton{68,426,253,56};
inline constexpr MenuButton PracticeButton{331,426,247,56};
inline constexpr MenuButton ExtraButton{68,489,253,54};
inline constexpr MenuButton ExpressButton{331,489,247,54};
inline constexpr MenuButton MusicButton{68,557,253,43};
inline constexpr MenuButton LanguageButton{331,557,247,43};
inline constexpr MenuButton TrainingButton{68,606,253,43};
inline constexpr MenuButton OptionsButton{331,606,247,43};

struct TitleEntry {
    TitleAction action;
    MenuCommand command;
    MenuButton bounds;
};
inline constexpr std::array titleEntries{
    TitleEntry{TitleAction::Campaign,MenuCommand::Launch,LaunchButton},
    TitleEntry{TitleAction::Practice,MenuCommand::OpenPractice,PracticeButton},
    TitleEntry{TitleAction::Extra,MenuCommand::OpenExtra,ExtraButton},
    TitleEntry{TitleAction::Express,MenuCommand::OpenExpress,ExpressButton},
    TitleEntry{TitleAction::Music,MenuCommand::OpenMusic,MusicButton},
    TitleEntry{TitleAction::Language,MenuCommand::ChangeLanguage,LanguageButton},
    TitleEntry{TitleAction::Training,MenuCommand::OpenTraining,TrainingButton},
    TitleEntry{TitleAction::Settings,MenuCommand::OpenOptions,OptionsButton}
};
constexpr std::optional<TitleAction> titleFocus(MenuCommand command) {
    for(const auto& entry:titleEntries) if(entry.command==command) return entry.action;
    return {};
}
inline constexpr MenuButton KeepFlightButton{440,406,193,52},LeaveFlightButton{647,406,193,52};
inline constexpr MenuButton PauseMuteButton{530,490,220,40};
inline constexpr MenuButton PauseOptionsButton{651,195,172,45};
inline constexpr MenuButton NextPracticeButton{74,519,536,53};
inline constexpr MenuButton RetryButton{74, 587, 262, 51};
inline constexpr MenuButton ResumeButton{457,258,366,51};
inline constexpr MenuButton PauseReturnButton{457,318,366,46};
inline constexpr MenuButton ResultReturnButton{74,652,262,45};
inline constexpr MenuButton PracticeBackButton{74, 603, 186, 46};
inline constexpr MenuButton ApproachButton{74, 457, 145, 45};
inline constexpr MenuButton InterceptButton{229, 457, 145, 45};
inline constexpr MenuButton GuardianButton{384, 457, 145, 45};
// Share the rail with the shoulder buttons. Give the numerals more
// travel on eight- and ten-bar tickets, keeping room for both LB and RB.
inline constexpr MenuButton PracticeKeyRail{74,517,455,49};
inline constexpr MenuButton barStepButton(int count,bool next) {
    const auto b=PracticeKeyRail;
    const float side=std::clamp((b.width-14.f-count*41.f)*.5f,57.f,93.f);
    return {b.x+(next?b.width-side:0.f),b.y,side,b.height};
}
// The little keys below the selector and the larger lights under the
// portrait address the very same bar. Indices run from one to count.
inline constexpr MenuButton PracticeWindow{598,100,610,376};
inline constexpr MenuButton practiceKey(int index,int count) {
    const auto b=PracticeKeyRail;
    const float room=b.width-2.f*(barStepButton(count,false).width+7.f);
    const float pitch=std::min(55.f,room/std::max(1,count));
    return {b.x+b.width*.5f+(index-1-count*.5f)*pitch,b.y,pitch,45};
}
inline constexpr MenuButton practiceLamp(int index,int count) {
    const auto b=PracticeWindow;
    const float pitch=(b.width-44)/std::max(1,count);
    return {b.x+22+(index-1)*pitch,b.y+b.height+59,pitch,49};
}
inline constexpr MenuCommand practiceBarKey(int bar) {
    return MenuCommand(int(MenuCommand::FirstPracticeBar)+bar-1);
}
inline constexpr int practiceBarFor(MenuCommand command) {
    if(command<MenuCommand::FirstPracticeBar || command>MenuCommand::LastPracticeBar) return 0;
    return int(command)-int(MenuCommand::FirstPracticeBar)+1;
}
inline constexpr MenuButton PracticeConfirmButton{277,603,252,46};
inline constexpr MenuButton JournalButton{277,656,252,54};
inline constexpr MenuButton JournalVolumeButton{374,33,155,45};
inline constexpr MenuButton EarlierOpponentButton{74,97,76,70},LaterOpponentButton{453,97,76,70};
inline constexpr MenuButton OpponentPlate{158,94,287,76};
inline constexpr MenuButton StudyButton{277,603,252,46};

struct PatternStudyLayout {
    MenuButton field, back, play, start, previous, next;
    bool compact;
    float casing;

    static constexpr bool showSteps(bool multiple,bool paused) { return paused || multiple; }
    constexpr MenuButton cabinet(bool shots) const {
        if(compact) return {shots?558.f:82.f-casing,66,casing,554};
        return {shots?961.f:319.f-casing,84,casing,548};
    }
    constexpr MenuButton jump(bool forward) const {
        const auto box=cabinet(forward);
        if(compact) {
            if(casing>=160.f) return {box.x+10,520,casing-20,63};
            const float w=std::min(casing-14,89.f);
            return {box.x+(casing-w)*.5f,509,w,96};
        }
        return {box.x+18,549,box.width-36,57};
    }
    constexpr MenuButton key(bool shots,int index,int count) const {
        const auto box=cabinet(shots);
        const float pitch=std::min(55.f,253.f/float(std::max(1,count)));
        const float mid=!shots && count==1 ? (compact?149.f:302.f) : (compact?239.f:396.f);
        const float top=mid+(index-count*.5f)*pitch;
        const float inset=compact?7.f:18.f;
        return {box.x+inset,top+2.f,box.width-inset*2,pitch-4.f};
    }
};
inline constexpr PatternStudyLayout patternStudyLayout(bool compact,float visibleWidth) {
    const float cx=compact?320.f:640.f;
    const float y=compact?377.f:295.f;
    const float h=compact?114.f:110.f;
    const float width=compact ? std::clamp(visibleWidth*.5f-248.f,72.f,190.f) :
                                std::clamp(visibleWidth*.5f-334.f,238.f,272.f);
    const float offset=compact?238.f+width*.5f:262.f;
    return {{cx-216,62,432,576},{cx-290,652,162,46},{cx-114,652,184,46},{cx+84,652,206,46},
            {cx-offset-27,y,54,h},{cx+offset-27,y,54,h},compact,width};
}
inline constexpr MenuCommand studyCommand(int mark) {
    return static_cast<MenuCommand>(int(MenuCommand::FirstStudyMark)+mark);
}
inline constexpr int studyMarkFor(MenuCommand command) {
    if(command<MenuCommand::FirstStudyMark || command>MenuCommand::LastStudyMark) return -1;
    return int(command)-int(MenuCommand::FirstStudyMark);
}
inline constexpr MenuButton TechniquePreviousButton{74,531,102,45}, TechniqueNextButton{427,531,102,45};
inline constexpr MenuButton HitPracticeButton{350,587,260,51};
inline constexpr MenuButton RestartPracticeButton{457,542,366,47};
inline constexpr MenuButton PauseTechniqueButton{457,598,366,47};
inline constexpr MenuButton sectorContinueButton(bool compact) {
    return compact ? MenuButton{42,591,272,54} : MenuButton{64,560,250,56};
}

inline constexpr MenuButton sectorSuspendButton(bool compact) {
    return compact ? MenuButton{328,591,270,54} : MenuButton{328,560,236,56};
}

inline constexpr int techniqueRowFor(MenuCommand command) {
    return command>=MenuCommand::Technique1 && command<=MenuCommand::Technique5 ?
        static_cast<int>(command)-static_cast<int>(MenuCommand::Technique1) : -1;
}
inline constexpr MenuButton MusicDownButton{571,394,44,38};
inline constexpr MenuButton MusicUpButton{779,394,44,38};
inline constexpr MenuButton EffectsDownButton{571,440,44,38};
inline constexpr MenuButton EffectsUpButton{779,440,44,38};

inline constexpr MenuButton practiceRow(int sector) {
    return {74,154.f+49.f*(sector-1),402,42};
}
inline constexpr MenuButton practiceShortcutButton(int sector) {
    const auto row=practiceRow(sector);
    return {row.x+row.width+5,row.y,48,row.height};
}
inline constexpr MenuCommand practiceShortcut(int sector) {
    return MenuCommand(int(MenuCommand::QuickPractice)+sector-1);
}

inline constexpr MenuButton journalRow(int sector) {
    return {74, 190.f + 68.f * (sector - 1), 455, 52};
}

inline constexpr float posterSpread(float width) {
    const float t=std::clamp((width-760.f)/440.f,0.f,1.f);
    return t*t*(3.f-2.f*t);
}

struct DifficultyLayout {
    float spread;
    explicit constexpr DifficultyLayout(float width) : spread(posterSpread(width)) {}
    constexpr MenuButton row(Difficulty level) const {
        return {27.f+43.f*spread,167.f+78.f*difficultyIndex(level),586.f+37.f*spread,66.f};
    }
    constexpr MenuButton back() const {
        return {row(Difficulty::Easy).x,604.f,161.f,55.f};
    }
    constexpr MenuButton next() const {
        const auto first=row(Difficulty::Easy);
        return {first.x+first.width-287.f,604.f,287.f,55.f};
    }
};

inline constexpr MenuCommand difficultyCommand(Difficulty level) {
    return static_cast<MenuCommand>(static_cast<int>(MenuCommand::DifficultyEasy) + difficultyIndex(level));
}

inline constexpr std::optional<Difficulty> difficultyForCommand(MenuCommand command) {
    if (command < MenuCommand::DifficultyEasy || command > MenuCommand::DifficultyUltimate) return {};
    return allDifficulties[static_cast<int>(command) - static_cast<int>(MenuCommand::DifficultyEasy)];
}

// The roster grows from a narrow portrait window to a 16:9 hangar.
// Clamping the canvas also keeps the same hit map on ultrawide monitors.
struct HangarLayout {
    float width, mix, margin;
    explicit constexpr HangarLayout(float span)
        : width(std::clamp(span,640.f,1280.f)),mix((width-640.f)/640.f),margin(24.f+40.f*mix) {}
    constexpr float fit(float minimum,float maximum) const {
        return minimum+(maximum-minimum)*mix;
    }
    constexpr MenuButton bomb() const {
        const float x=fit(193,464);
        return {x,477,width-margin-x,56};
    }
    constexpr MenuButton card(Pilot pilot) const {
        const float gap=fit(14,24);
        const float w=(width-2.f*(margin+gap))/3.f;
        return {margin+(gap+w)*static_cast<int>(pilot),545.f,w,54.f};
    }
    constexpr MenuButton option() const {
        return {fit(306,650),fit(79,81),fit(179,271),fit(37,42)};
    }
    constexpr MenuButton back() const {
        return {margin,622.f,fit(158,180),54.f};
    }
    constexpr MenuButton launch() const {
        const float w=fit(216,260);
        return {width-margin-w,622.f,w,54.f};
    }
    constexpr MenuButton test() const {
        return {fit(198,532),622.f,fit(186,216),54.f};
    }
};

inline constexpr MenuCommand pilotCommand(Pilot pilot) {
    return static_cast<MenuCommand>(static_cast<int>(MenuCommand::PilotNagi) + static_cast<int>(pilot));
}

inline constexpr std::optional<Pilot> pilotForCommand(MenuCommand command) {
    if (command < MenuCommand::PilotNagi || command > MenuCommand::PilotShion) return {};
    return static_cast<Pilot>(static_cast<int>(command) - static_cast<int>(MenuCommand::PilotNagi));
}

inline constexpr int practiceStageFor(MenuCommand command) {
    if (command < MenuCommand::Practice1 || command > MenuCommand::PracticeExtra) return 0;
    return 1 + static_cast<int>(command) - static_cast<int>(MenuCommand::Practice1);
}

// The station name moves the selector. Only the separate double chevron
// takes the one-click route, just like confirming a district immediately.
inline constexpr void choosePracticeRow(MenuInput& menu,MenuCommand click,int current) {
    if(const int sector=practiceStageFor(click))
        menu.direction=sector-current;
    else if(click>=MenuCommand::QuickPractice && click<=MenuCommand::QuickPracticeLast)
        menu.practiceStage=1+int(click)-int(MenuCommand::QuickPractice);
}

struct MenuViewport {
    float scale, x, y;
    bool compact;
};

inline MenuViewport menuViewport(int width, int height, bool compact = false) {
    const float canvasWidth = compact ? 640.f : 1280.f;
    const float scale = std::min(width / canvasWidth, height / 720.f);
    return {scale, (width - canvasWidth * scale) * .5f, (height - 720.f * scale) * .5f, compact};
}

// The title fills the space available between the 640-unit poster and
// the 1280-unit desktop layout. No jump in type or hit areas at 5:4.
inline MenuViewport titleViewport(int w,int h) {
    const float scale=std::min(w/640.f,h/720.f);
    return {scale,std::max(0.f,(w-1280.f*scale)*.5f),(h-720.f*scale)*.5f,w<1.25f*h};
}

// Only the three auxiliary switches below the console wait for release.
// Keep the active route latched while the pilot changes sound or display.
struct TitleFooter {
    MenuButton display,sound,quit;
    float margin;
    explicit TitleFooter(float span) {
        const float w=std::clamp(span,640.f,1280.f);
        const float room=std::clamp((w-640.f)/240.f,0.f,1.f);
        margin=std::lerp(38.f,68.f,room);
        const float gap=std::lerp(6.f,9.f,room);
        float edge=w-margin;
        const auto place=[&](float narrow,float wide) {
            const float width=std::lerp(narrow,wide,room);
            const MenuButton key{edge-width,682,width,31};
            edge-=width+gap;
            return key;
        };
        quit=place(88,102);
        sound=place(120,141);
        display=place(112,136);
    }
    MenuCommand at(float x,float y) const {
        if(display.contains(x,y)) return MenuCommand::ToggleFullscreen;
        if(sound.contains(x,y)) return MenuCommand::ToggleMute;
        if(quit.contains(x,y)) return MenuCommand::QuitTitle;
        return MenuCommand::None;
    }
    static bool includes(MenuCommand command) {
        return command==MenuCommand::ToggleFullscreen || command==MenuCommand::ToggleMute ||
               command==MenuCommand::QuitTitle;
    }
};

// A drag off a key, a change of input device or a focus loss cancels
// the press. In particular never close the window on mouse-down.
struct TitlePress {
    MenuCommand held{};
    MenuCommand update(bool active,MenuCommand hover,MenuCommand press,bool down) {
        if(!active || hover!=held) held=MenuCommand::None;
        if(!active || (press!=MenuCommand::None && !TitleFooter::includes(press))) return press;
        if(press!=MenuCommand::None) held=press;
        if(down) return MenuCommand::None;
        const auto released=held;
        held=MenuCommand::None;
        return released;
    }
};

// The reel stays centred at the same scale as the window crosses the
// breakpoint. Only the two outboard cabinets change shape.
inline MenuViewport studyViewport(int width,int height) {
    auto view=menuViewport(width,height,true);
    if(width>=1144.f*view.scale) {
        view.compact=false;
        view.x-=320.f*view.scale;
    }
    return view;
}

inline MenuViewport practiceViewport(int width, int height) {
    return menuViewport(width, height, width < 1.25f * height);
}

inline constexpr MenuButton PracticeRack{55,136,493,322};
inline constexpr MenuButton PracticeGlass{PracticeWindow.x-19,PracticeWindow.y-20,
                                         PracticeWindow.width+38,PracticeWindow.height+40};
struct PracticeLayout {
    MenuViewport view;  // The ticket and keys. Only this surface accepts input.
    float lift{};       // Room above the selector for the district photograph.

    MenuViewport photograph() const {
        const float z=view.scale*PracticeRack.width/PracticeGlass.width;
        return {z,view.x+PracticeRack.x*view.scale-PracticeGlass.x*z,
                view.y+(PracticeRack.y-lift)*view.scale-PracticeGlass.y*z,true};
    }
};

inline PracticeLayout practiceLayout(int width,int height) {
    auto view=practiceViewport(width,height);
    if(!view.compact || width<=0 || height<=0) return {view};
    // In portrait the glazed picture fits above the levers. Keep the case
    // at the width of the district rack and leave a gap below its rim.
    constexpr float picture=PracticeGlass.height*PracticeRack.width/PracticeGlass.width+10.f;
    const float lift=width*1.6f<=height?picture:0.f;
    view.scale=std::min(width/540.f,height/(720.f+lift));
    view.x=(width-PracticeRack.width*view.scale)*.5f-PracticeRack.x*view.scale;
    view.y=(height-(720.f+lift)*view.scale)*.5f+lift*view.scale;
    return {view,lift};
}

struct JournalLayout {
    MenuViewport view;
    MenuButton preview;
};

// Keep the rack at reading size on 5:4 and 4:3 monitors. The glass can
// give up its margins first, then shrink at exactly the field aspect.
inline JournalLayout journalLayout(int width,int height) {
    constexpr float rackLeft=59.f,rackRight=544.f;
    constexpr float rack=rackRight-rackLeft;
    const float scale=std::min(width/540.f,height/720.f);
    const float top=(height-720.f*scale)*.5f;
    if(width<1.25f*height || scale<=0.f)
        return {{scale,width*.5f-(rackLeft+rackRight)*scale*.5f,top,true},{}};
    const float span=width/scale;
    constexpr float side=17.f;
    const float gap=std::clamp((span-rack-396.f-2*side)*.42f,32.f,153.f);
    const float glass=std::min(396.f,span-rack-48.f-gap-2*side);
    const float h=glass*4.f/3.f;
    const float inset=(span-rack-gap-glass-2*side)*.5f;
    return {{scale,(inset-rackLeft)*scale,top,false},
            {rackRight+gap+side,336.f-h*.5f,glass,h}};
}

// A short console keeps both faders and their inspection glass on one
// surface. Its origin never responds to hover, opening a lens or dragging.
inline MenuViewport settingsViewport(int width,int height) {
    const auto wide=practiceViewport(width,height);
    if(!wide.compact) return wide;
    constexpr float canvasWidth=640.f,canvasHeight=942.f;
    const float scale=std::min(width/canvasWidth,height/canvasHeight);
    // Allow a square display to uncover the pilot to the right of the
    // console. Preserve the full control size on portrait windows.
    const float inset=std::min(22.f*scale,(width-canvasWidth*scale)*.5f);
    return {scale,inset,(height-canvasHeight*scale)*.5f,true};
}

inline constexpr MenuButton settingsGlass(bool compact) {
    return {compact?58.f:688.f,compact?682.f:412.f,524.f,245.f};
}

inline MenuViewport pauseViewport(int width, int height) {
    // The casting is always 478 wide. Centre it at x=640, reserving
    // 31 units for its outer trim at the narrowest portrait width.
    const float scale=std::min(width/540.f,height/720.f);
    return {scale,width*.5f-640.f*scale,(height-720.f*scale)*.5f,width<1.25f*height};
}

inline constexpr MenuButton PauseReviewButton{457,195,184,45};
inline constexpr MenuButton districtRetryButton(bool compact) {
    return compact?MenuButton{44,171,552,40}:MenuButton{74,273,536,46};
}
inline constexpr MenuButton ResultReviewButton{350,652,260,45};

struct IntermissionLayout {
    MenuViewport view;
    MenuButton primary,secondary,back;
};

inline IntermissionLayout intermissionLayout(int width,int height) {
    const auto view=practiceViewport(width,height);
    const float x=view.compact?50.f:84.f;
    return {view,{x,511,263,60},{x+277,511,263,60},{x,613,164,44}};
}

inline MenuCommand intermissionAt(int px,int py,int width,int height) {
    if(width<=0 || height<=0) return MenuCommand::None;
    const auto area=intermissionLayout(width,height);
    const float x=(px-area.view.x)/area.view.scale,y=(py-area.view.y)/area.view.scale;
    if(area.primary.contains(x,y)) return MenuCommand::RestPrimary;
    if(area.secondary.contains(x,y)) return MenuCommand::RestSecondary;
    if(area.back.contains(x,y)) return MenuCommand::RestBack;
    return MenuCommand::None;
}

struct ReviewLayout {
    MenuViewport view;
    MenuButton chart,track,previous,play,next,close,trace,impact;
};

inline ReviewLayout reviewLayout(int width,int height) {
    const auto view=practiceViewport(width,height);
    if(view.compact) {
        return {view,{125,112,390,390},{62,533,516,56},
                {62,601,139,54},{211,601,218,54},{439,601,139,54},{462,29,148,46},
                {13,279,81,66},{546,279,81,66}};
    }
    return {view,{123,109,500,500},{693,463,461,63},
            {693,537,120,57},{823,537,201,57},{1034,537,120,57},{1006,49,148,45},
            {365,642,124,45},{499,642,124,45}};
}

inline constexpr MenuButton reviewReturnButton(bool compact) {
    return compact?MenuButton{62,666,516,43}:MenuButton{693,610,461,54};
}

struct ReviewHit {
    MenuCommand target{};
    int frame{-1};
};

inline int reviewIndex(const ReviewLayout& area,int px,int last) {
    if(last<0 || area.view.scale<=0.f) return -1;
    const float x=(px-area.view.x)/area.view.scale;
    const float ratio=std::clamp((x-area.track.x-7.f)/(area.track.width-14.f),0.f,1.f);
    return static_cast<int>(ratio*last+.5f);
}

// The transport accepts one frame on a tap, then winds in quarter-speed
// time. Never arm from a held direction when opening a different page.
struct FrameWinder {
    int direction{};
    float remaining{};
    int step(int edge,int down,float dt) {
        if(edge) {
            direction=edge;
            remaining=.32f;
            return edge;
        }
        if(!down || down!=direction) {
            direction=0;
            return 0;
        }
        remaining-=std::clamp(dt,0.f,.1f);
        if(remaining>1e-6f) return 0;
        remaining=std::max(0.f,remaining+1.f/(60.f*ContactReview::Speed));
        return direction;
    }
};

// Once the head has been grabbed, follow the horizontal position even if
// the hand slips off the rail. A press on Play must never turn into a seek.
struct ReviewShuttle {
    bool grabbed{};
    int update(MenuCommand clicked,bool holding,int x,int width,int height,int last) {
        grabbed=holding && width>0 && height>0 && last>=0 &&
                (clicked==MenuCommand::SeekReview || (clicked==MenuCommand::None && grabbed));
        return grabbed?reviewIndex(reviewLayout(width,height),x,last):-1;
    }
};

inline ReviewHit reviewAt(int px,int py,int width,int height,int last,bool retry=false) {
    if(width<=0 || height<=0) return {};
    const auto area=reviewLayout(width,height);
    const float x=(px-area.view.x)/area.view.scale,y=(py-area.view.y)/area.view.scale;
    if(retry && reviewReturnButton(area.view.compact).contains(x,y)) return {MenuCommand::RetryContact};
    if(area.close.contains(x,y)) return {MenuCommand::CloseReview};
    if(area.trace.contains(x,y)) return {MenuCommand::TraceStart};
    if(area.impact.contains(x,y)) return {MenuCommand::TraceImpact};
    if(area.play.contains(x,y)) return {MenuCommand::PlayReview};
    if(area.previous.contains(x,y)) return {MenuCommand::StepBack};
    if(area.next.contains(x,y)) return {MenuCommand::StepForward};
    if(area.track.contains(x,y)) return {MenuCommand::SeekReview,reviewIndex(area,px,last)};
    return {};
}

struct RadioLayout {
    MenuViewport view;
    float width,margin,pad,bottom;
    bool shortLabels;
    MenuButton history,skip,panel,older,newer,close;
    MenuButton tape() const { return {panel.x+pad,524,panel.width-2*pad,56}; }
    // Each notch is centred in a clickable interval. The two spools
    // wind to the first and last received messages.
    MenuButton channel() const {
        const auto b=tape();
        const float rim=width<440.f?36.f:54.f;
        return {b.x+rim,b.y,b.width-2*rim,b.height};
    }
    float mark(int i,int count) const {
        const auto lane=channel();
        return lane.x+lane.width*(i+.5f)/float(count);
    }
    int seek(float x,int count) const {
        const auto lane=channel();
        if(count<1 || lane.width<=0.f) return -1;
        const float fraction=std::clamp((x-lane.x)/lane.width,0.f,1.f);
        return std::min(count-1,int(fraction*count));
    }
};

inline RadioLayout radioLayout(int width,int height) {
    const bool narrow=width<1.55f*height;
    auto view=menuViewport(width,height);
    if(narrow) {
        const float scale=std::min(height/720.f,width/360.f);
        view={scale,0.f,(height-720.f*scale)*.5f,true};
    }
    const float w=narrow?width/view.scale:1280.f;
    const float margin=narrow?std::clamp(w*.035f,10.f,38.f):56.f;
    const float pad=narrow?std::clamp(w*.036f,14.f,28.f):32.f;
    const float bottom=narrow?704.f:688.f;
    const bool shortLabels=w<700.f;
    const float x=margin+pad;
    const float panelWidth=std::min(1040.f,w-2*margin);
    const float left=(w-panelWidth)*.5f;
    const float button=shortLabels?std::min(106.f,(panelWidth-2*pad-20.f)/3.f):146.f;
    const MenuButton history{x,bottom-48,shortLabels?78.f:127.f,38};
    return {view,w,margin,pad,bottom,shortLabels,history,
            {x+history.width+(shortLabels?7.f:14.f),bottom-48,shortLabels?(w<440?125.f:161.f):202.f,38},
            {left,54,panelWidth,612},
            {left+pad,601,button,42},{left+pad+button+9,601,button,42},
            {left+panelWidth-pad-button,601,button,42}};
}

inline int radioIndex(int px,int width,int height,int count) {
    if(width<1 || height<1 || count<1) return -1;
    const auto layout=radioLayout(width,height);
    return layout.seek((px-layout.view.x)/layout.view.scale,count);
}

struct RadioShuttle {
    bool grabbed{};
    int update(MenuCommand clicked,bool holding,int px,int width,int height,int count) {
        grabbed=holding && width>0 && height>0 && count>0 &&
                (clicked==MenuCommand::SeekRadio || (clicked==MenuCommand::None && grabbed));
        return grabbed?radioIndex(px,width,height,count):-1;
    }
};

inline MenuCommand radioAt(int px,int py,int width,int height,bool inHistory) {
    if(width<=0 || height<=0) return MenuCommand::None;
    const auto boxes=radioLayout(width,height);
    const float x=(px-boxes.view.x)/boxes.view.scale,y=(py-boxes.view.y)/boxes.view.scale;
    if(inHistory) {
        if(boxes.tape().contains(x,y)) return MenuCommand::SeekRadio;
        if(boxes.older.contains(x,y)) return MenuCommand::OlderLine;
        if(boxes.newer.contains(x,y)) return MenuCommand::NewerLine;
        if(boxes.close.contains(x,y)) return MenuCommand::History;
    } else {
        if(boxes.history.contains(x,y)) return MenuCommand::History;
        if(boxes.skip.contains(x,y)) return MenuCommand::HoldSkip;
    }
    return MenuCommand::None;
}

inline constexpr MenuButton settingRow(Setting setting, bool compact) {
    return {compact?26.f:68.f, 126.f+48.f*static_cast<int>(setting),compact?588.f:564.f,43.f};
}

inline constexpr MenuButton setupLanguageButton(bool compact) {
    const auto first=settingRow(Setting::Music,compact);
    return {first.x+first.width-192,23,192,42};
}
inline constexpr MenuButton settingsBackButton(bool compact) {
    return {compact?26.f:68.f,620.f,177.f,55.f};
}
inline constexpr MenuButton settingsMuteButton(bool compact) {
    const auto table=settingRow(Setting::Music,compact);
    return {table.x+table.width-192,68,192,37};
}
inline constexpr MenuButton bindingsButton(bool compact) {
    const auto table=settingRow(Setting::Music,compact);
    return {table.x+125.f,65.f,201.f,40.f};
}
inline constexpr MenuButton bindingBox(int slot,bool compact) {
    const auto table=settingRow(Setting::Music,compact);
    if(slot==FlightControls::Count) return {table.x+table.width-210.f,620.f,210.f,55.f};
    const bool pad=slot>=FlightControls::KeyCount;
    const int row=slot-(pad?FlightControls::KeyCount:0);
    return {table.x+table.width-(pad?154.f:324.f),154.f+48.f*row,154.f,41.f};
}
inline constexpr MenuCommand bindingCommand(int slot) {
    return static_cast<MenuCommand>(int(MenuCommand::BindingFirst)+slot);
}
inline constexpr int clickedBinding(MenuCommand command) {
    return command>=MenuCommand::BindingFirst && command<=MenuCommand::BindingLast ?
           int(command)-int(MenuCommand::BindingFirst):-1;
}

inline constexpr float SettingsEdge = settingRow(Setting::Music,false).x + settingRow(Setting::Music,false).width + 24.f;

inline constexpr MenuCommand settingCommand(Setting row) {
    return static_cast<MenuCommand>(static_cast<int>(MenuCommand::SettingFirst)+static_cast<int>(row));
}

// Pin the mouse to the rail it grabbed. A vertical drift onto Effects
// must never change that volume while dragging the music control.
struct VolumeRail {
    float zero;
    static constexpr float Pitch=11.5f;
    explicit constexpr VolumeRail(float start) : zero(start) {}
    explicit constexpr VolumeRail(MenuButton row) : zero(row.x+row.width-216.f) {}
    constexpr float at(int notch) const { return zero+Pitch*notch; }
    // The options arrows sit closer to the track than the separate pause keys.
    constexpr bool contains(float x,float reach=10.f) const { return x>=zero-reach && x<=at(10)+reach; }
    int nearest(float x) const { return static_cast<int>(std::lround(std::clamp((x-zero)/Pitch,0.f,10.f))); }
};
inline constexpr VolumeRail PauseVolumeRail{
    (MusicDownButton.x+MusicDownButton.width+MusicUpButton.x-10*VolumeRail::Pitch)*.5f};
inline constexpr bool volumeRow(Setting id) { return id==Setting::Music || id==Setting::Effects; }
inline constexpr float arrowInset(Setting id,int sign) {
    return sign>0?27.f:volumeRow(id)?249.f:229.f;
}

inline bool hasInspectionGlass(const Game& g,bool compact) {
    return g.options.open && !g.options.bindings.visible() &&
           (g.screen==Screen::Title || compact || g.bossIntro.active());
}

inline constexpr MenuButton inspectionLens(MenuButton box,bool right) {
    return {box.x+27.f+(right?239.f:0.f),box.y+26.f,231.f,151.f};
}

// One 240-degree arc for the etched scale, the moving pointer and its
// inverse hit test. The bottom gap and the axle are deliberate dead zones.
struct VolumeDial {
    static constexpr float Start=-7.f*std::numbers::pi_v<float>/6.f;
    static constexpr float Sweep=4.f*std::numbers::pi_v<float>/3.f;
    static constexpr float Diameter=126.f;
    static constexpr float angle(float amount) { return Start+Sweep*std::clamp(amount,0.f,1.f); }

    Vec2 centre{};
    VolumeDial(bool compact,Setting row) {
        const auto b=inspectionLens(settingsGlass(compact),row==Setting::Effects);
        centre={b.x+b.width*.5f,b.y+b.height*.5f};
    }
    std::optional<int> read(float x,float y,bool dragging=false) const {
        const float dx=x-centre.x,dy=y-centre.y;
        const float r2=dx*dx+dy*dy;
        if(r2<14.f*14.f || (!dragging && r2>Diameter*Diameter*.25f)) return {};
        float a=std::atan2(dy,dx);
        if(a>std::numbers::pi_v<float>*.5f) a-=2.f*std::numbers::pi_v<float>;
        const int step=int(std::lround((a-Start)*10.f/Sweep));
        if(step<0 || step>10) return {};
        return step;
    }
};

struct SettingsHit {
    MenuCommand target{};
    std::optional<Setting> row{};
    int step{};
    std::optional<int> notch{};
    bool cycle{}, dial{};

    std::optional<int> selection(const FlightSettings& settings) const {
        if(cycle && row && *row<Setting::Count && !volumeRow(*row))
            return (settings.get(*row)+1)%(FlightSettings::Limits[int(*row)]+1);
        return notch;
    }
};

struct VolumeDrag {
    std::optional<Setting> grabbed{};
    enum class Surface { Rail, Dial, Pause };
    Surface surface{};
    bool onPause() const { return surface==Surface::Pause; }
    bool onDial() const { return surface==Surface::Dial; }

    void startPause(MenuCommand press) {
        for(auto row:{Setting::Music,Setting::Effects}) {
            if(press!=settingCommand(row)) continue;
            grabbed=row;
            surface=Surface::Pause;
        }
    }
    void start(const SettingsHit& press) {
        if(press.row && volumeRow(*press.row) && press.notch) {
            grabbed=press.row;
            surface=press.dial?Surface::Dial:Surface::Rail;
        }
    }
    bool release(bool holding) {
        if(holding || !grabbed) return false;
        grabbed.reset();
        surface=Surface::Rail;
        return true;
    }
    std::optional<int> position(int px,int py,int width,int height) const {
        if(!grabbed || width<=0 || height<=0) return {};
        if(onPause()) {
            const auto view=pauseViewport(width,height);
            return PauseVolumeRail.nearest((px-view.x)/view.scale);
        }
        const auto view=settingsViewport(width,height);
        if(onDial()) return VolumeDial(view.compact,*grabbed).read((px-view.x)/view.scale,(py-view.y)/view.scale,true);
        const VolumeRail rail(settingRow(*grabbed,view.compact));
        return rail.nearest((px-view.x)/view.scale);
    }
};

inline SettingsHit settingsAt(int px,int py,int width,int height,BindingMenu bindings={},bool dials=false) {
    if (width<=0 || height<=0) return {};
    const auto view=settingsViewport(width,height);
    const float x=(px-view.x)/view.scale, y=(py-view.y)/view.scale;
    if (settingsBackButton(view.compact).contains(x,y)) return {MenuCommand::CloseOptions};
    if(bindings.visible()) {
        if(bindings.capturing()) return {};
        const int first=bindings.confirmingReset()?FlightControls::Count:0;
        for(int slot=first;slot<=FlightControls::Count;++slot)
            if(bindingBox(slot,view.compact).contains(x,y)) return {bindingCommand(slot)};
        return {};
    }
    if(dials) {
        for(const auto id:{Setting::Music,Setting::Effects}) {
            if(auto value=VolumeDial(view.compact,id).read(x,y))
                return {settingCommand(id),id,0,value,false,true};
        }
    }
    if(setupLanguageButton(view.compact).contains(x,y)) return {MenuCommand::ChangeLanguage};
    if(bindingsButton(view.compact).contains(x,y)) return {MenuCommand::OpenBindings};
    if(settingsMuteButton(view.compact).contains(x,y)) return {MenuCommand::ToggleMute};
    for (int i=0;i<SettingCount;++i) {
        const auto row=static_cast<Setting>(i);
        const auto bounds=settingRow(row,view.compact);
        if (!bounds.contains(x,y)) continue;
        const float distance=bounds.x+bounds.width-x;
        // The two arrows occupy the outer ends of the value column. A click
        // on the label just places keyboard focus, without changing volume.
        const int step=std::abs(distance-arrowInset(row,1))<=27.f?1:
                       std::abs(distance-arrowInset(row,-1))<=27.f?-1:0;
        const VolumeRail rail(bounds);
        if(volumeRow(row) && rail.contains(x)) return {settingCommand(row),row,0,rail.nearest(x)};
        return {settingCommand(row),row,step,{},!volumeRow(row) && distance>=60.f && distance<=196.f};
    }
    return {};
}

struct MenuActions {
    bool express{},toggleGhost{},continueDistrict{};
    int tapeRows{};
    bool cover{},relayCourse{},moreTapes{};
    int practiceBars{},practiceFirstBar{1};
    bool confirmingExit{},nextPractice{};
    int studyCues{},studySalvos{};
    bool studyPaused{},changeOpponent{},padTitle{};
};
// One layout for hit testing and directional focus. The wide action
// above the grid spans both columns. Only add switches visible on paper.
struct ResultButtons {
    using Command=MenuCommand;
    struct Switch { Command command; MenuButton bounds; int row,column; };
    std::array<Switch,5> keys{};
    int count{};

    ResultButtons(Screen screen,bool compact,bool drill,bool review,bool suspend,MenuActions options) {
        const auto add=[&](Command command,MenuButton box,int row,int column) {
            keys[count++]={command,box,row,column};
        };
        if(screen==Screen::SectorClear) {
            add(Command::Launch,sectorContinueButton(compact),1,0);
            if(suspend) add(Command::SuspendFlight,sectorSuspendButton(compact),1,1);
            return;
        }
        if(screen!=Screen::Victory && screen!=Screen::GameOver && screen!=Screen::PracticeClear) return;
        add(Command::Launch,RetryButton,1,0);
        if(screen==Screen::GameOver && options.continueDistrict)
            add(Command::ContinueDistrict,districtRetryButton(compact),0,0);
        if(screen==Screen::PracticeClear && options.nextPractice)
            add(Command::NextPractice,NextPracticeButton,0,0);
        if(screen==Screen::PracticeClear && options.relayCourse) add(Command::RelayCourse,HitPracticeButton,1,1);
        else if(options.express) add(Command::OpenExpress,HitPracticeButton,1,1);
        else if(drill) add(Command::OpenTechniques,HitPracticeButton,1,1);
        add(Command::ReturnToTitle,ResultReturnButton,2,0);
        if(review) add(Command::OpenReview,ResultReviewButton,2,1);
    }

    Command hit(float x,float y) const {
        for(int i=0;i<count;++i) if(keys[i].bounds.contains(x,y)) return keys[i].command;
        return Command::None;
    }
    Command move(Command from,int dy,int dx) const {
        if(!count) return Command::None;
        int origin=0;
        for(int i=0;i<count;++i) if(keys[i].command==from) origin=i;
        // On the two-choice station ticket either axis throws the lever.
        if(count==2 && keys[1].command==Command::SuspendFlight && dy) { dx=dy; dy=0; }
        const auto& here=keys[origin];
        int best=origin,cost=10;
        for(int i=0;i<count;++i) {
            const auto& key=keys[i];
            const int a=key.row-here.row,b=key.column-here.column;
            if(dy ? a*dy<=0 : (b*dx<=0 || !here.row || !key.row)) continue;
            // Prefer the next row, then the matching column. An empty
            // right-hand slot leads to the only other visible switch.
            const int distance=dy?2*std::abs(a)+std::abs(b):std::abs(a);
            if(distance<cost) { best=i; cost=distance; }
        }
        return keys[best].command;
    }
};

class ResultLever {
    Screen previous_{Screen::Title};
    MenuCommand key_{MenuCommand::Launch};
public:
    bool step(Screen screen,const ResultButtons& panel,bool onTop,MenuCommand clicked,int dy,int dx) {
        if(screen!=previous_ || !panel.count) key_=MenuCommand::Launch;
        previous_=screen;
        if(!onTop || !panel.count) return false; // Keep the choice while a subpanel is open.
        if(clicked!=MenuCommand::None) {
            key_=panel.move(clicked,0,0);
            return false; // The click plays its own sound.
        }
        const auto previous=panel.move(key_,0,0);
        key_=panel.move(previous,dy,dx);
        return key_!=previous;
    }
    MenuCommand selection() const { return key_; }
};

inline MenuCommand menuAt(Screen screen, int px, int py, int width, int height, bool /*practice*/ = false,
                          bool techniqueAction = false, int visibleRows = 0, bool previousPage=false, bool nextPage=false,
                          bool selectBar=false,bool canRestart=false,bool canReview=false,bool canSuspend=false,
                          bool studying=false,MenuActions actions={}) {
    if (width <= 0 || height <= 0) return MenuCommand::None;
    auto view = menuViewport(width, height);
    if (screen == Screen::Title || screen == Screen::DifficultySelect || screen == Screen::PilotSelect)
        view=titleViewport(width,height);
    else if (screen == Screen::PracticeSelect) view=practiceLayout(width,height).view;
    else if (screen == Screen::ListeningRoom || screen == Screen::PracticeClear ||
        screen == Screen::SectorClear || screen == Screen::Victory || screen == Screen::GameOver) view = practiceViewport(width, height);
    MenuButton preview{};
    if(screen==Screen::TechniqueSelect) {
        const auto list=journalLayout(width,height);
        view=studying?studyViewport(width,height):list.view;
        preview=list.preview;
    }
    if (screen == Screen::Paused) view = pauseViewport(width, height);
    const float x = (px - view.x) / view.scale;
    const float y = (py - view.y) / view.scale;
    switch (screen) {
    case Screen::ListeningRoom: {
        if(actions.cover) return MenuCommand::CoverArt;
        const TapeLayout layout{view.compact};
        for(int i=0;i<3;++i) if(layout.tab(i).contains(x,y)) return musicTab(i);
        for(int i=0;i<actions.tapeRows;++i) if(layout.row(i).contains(x,y)) return musicRow(i);
        if(layout.mute().contains(x,y)) return MenuCommand::ToggleMute;
        if(actions.moreTapes && layout.wind(false).contains(x,y)) return MenuCommand::PreviousTape;
        if(actions.moreTapes && layout.wind(true).contains(x,y)) return MenuCommand::NextTape;
        if(layout.footer(0).contains(x,y)) return MenuCommand::RepeatMode;
        if(layout.footer(1).contains(x,y)) return MenuCommand::CoverArt;
        if(layout.footer(2).contains(x,y)) return MenuCommand::ReturnToTitle;
        break;
    }
    case Screen::Title:
        for(const auto& entry:titleEntries) if(entry.bounds.contains(x,y)) return entry.command;
        return actions.padTitle?MenuCommand::None:TitleFooter(width/view.scale).at(x,y);
    case Screen::DifficultySelect: {
        const DifficultyLayout layout(width/view.scale);
        for (Difficulty level : allDifficulties)
            if (layout.row(level).contains(x, y)) return difficultyCommand(level);
        if (layout.next().contains(x, y)) return MenuCommand::Launch;
        if (layout.back().contains(x, y)) return MenuCommand::ReturnToTitle;
        break;
    }
    case Screen::PilotSelect: {
        const HangarLayout layout(width/view.scale);
        if(actions.relayCourse && layout.option().contains(x,y)) return MenuCommand::RelayCourse;
        if(actions.toggleGhost && layout.option().contains(x,y)) return MenuCommand::ToggleGhost;
        for (std::size_t i = 0; i < pilots.size(); ++i) {
            const auto pilot = static_cast<Pilot>(i);
            if (layout.card(pilot).contains(x, y)) return pilotCommand(pilot);
        }
        if (layout.test().contains(x, y)) return MenuCommand::OpenTestFlight;
        if (layout.bomb().contains(x, y)) return MenuCommand::PreviewBomb;
        if (layout.launch().contains(x, y)) return MenuCommand::Launch;
        if (layout.back().contains(x, y)) return MenuCommand::ReturnToTitle;
        break;
    }
    case Screen::PracticeSelect:
        if (PracticeConfirmButton.contains(x,y)) return MenuCommand::Launch;
        if (techniqueAction && JournalButton.contains(x,y)) return MenuCommand::OpenTechniques;
        if (ApproachButton.contains(x, y)) return MenuCommand::PracticeApproach;
        if (InterceptButton.contains(x,y)) return MenuCommand::PracticeIntercept;
        if (GuardianButton.contains(x, y)) return MenuCommand::PracticeGuardian;
        if(selectBar && actions.practiceBars>0 && actions.practiceBars<=PracticeKeyCount) {
            if(actions.practiceFirstBar>1 && barStepButton(actions.practiceBars,false).contains(x,y))
                return MenuCommand::PreviousBar;
            if(actions.practiceFirstBar<actions.practiceBars && barStepButton(actions.practiceBars,true).contains(x,y))
                return MenuCommand::NextBar;
            for(int i=1;i<=actions.practiceBars;++i) {
                if(practiceKey(i,actions.practiceBars).contains(x,y) ||
                   (!view.compact && practiceLamp(i,actions.practiceBars).contains(x,y)))
                    return practiceBarKey(i);
            }
        }
        for (int sector = 1; sector <= ExtraSector; ++sector) {
            if (practiceShortcutButton(sector).contains(x,y)) return practiceShortcut(sector);
            if (practiceRow(sector).contains(x, y))
                return static_cast<MenuCommand>(static_cast<int>(MenuCommand::Practice1) + sector - 1);
        }
        if (PracticeBackButton.contains(x, y)) return MenuCommand::ReturnToTitle;
        break;
    case Screen::TechniqueSelect:
        if(studying) {
            const auto study=patternStudyLayout(view.compact,width/view.scale);
            if(study.back.contains(x,y)) return MenuCommand::StudyTechnique;
            if(study.start.contains(x,y)) return MenuCommand::Launch;
            if(study.play.contains(x,y)) return MenuCommand::StudyPlay;
            if(study.showSteps(visibleRows>1 || previousPage || nextPage,actions.studyPaused)) {
                if(study.previous.contains(x,y)) return MenuCommand::StudyPrevious;
                if(study.next.contains(x,y)) return MenuCommand::StudyNext;
            }
            if(study.jump(false).contains(x,y)) return MenuCommand::StudyEarlier;
            if(study.jump(true).contains(x,y)) return MenuCommand::StudyLater;
            for(bool shots:{false,true}) {
                const int count=shots?actions.studySalvos:actions.studyCues;
                for(int i=0;i<count;++i)
                    if(study.key(shots,i,count).contains(x,y)) return studyCommand((shots?actions.studyCues:0)+i);
            }
            return MenuCommand::None;
        }
        if(actions.changeOpponent && EarlierOpponentButton.contains(x,y)) return MenuCommand::EarlierOpponent;
        if(actions.changeOpponent && LaterOpponentButton.contains(x,y)) return MenuCommand::LaterOpponent;
        if(techniqueAction && JournalVolumeButton.contains(x,y)) return MenuCommand::OpenTechniques;
        if(visibleRows && (StudyButton.contains(x,y) || (!view.compact && preview.contains(x,y))))
            return MenuCommand::StudyTechnique;
        for(int row=0;row<visibleRows;++row)
            if(journalRow(row+1).contains(x,y)) return static_cast<MenuCommand>(static_cast<int>(MenuCommand::Technique1)+row);
        if(previousPage && TechniquePreviousButton.contains(x,y)) return MenuCommand::TechniquePrevious;
        if(nextPage && TechniqueNextButton.contains(x,y)) return MenuCommand::TechniqueNext;
        if(PracticeBackButton.contains(x,y)) return MenuCommand::ReturnToTitle;
        break;
    case Screen::Paused:
        if(actions.confirmingExit) {
            if(KeepFlightButton.contains(x,y)) return MenuCommand::KeepFlight;
            if(LeaveFlightButton.contains(x,y)) return MenuCommand::LeaveFlight;
            return MenuCommand::None;
        }
        if(canReview && PauseReviewButton.contains(x,y)) return MenuCommand::OpenReview;
        if(actions.toggleGhost && PauseTechniqueButton.contains(x,y)) return MenuCommand::ToggleGhost;
        if (PauseOptionsButton.contains(x,y)) return MenuCommand::OpenOptions;
        if (PauseMuteButton.contains(x,y)) return MenuCommand::ToggleMute;
        if(canRestart && RestartPracticeButton.contains(x,y)) return MenuCommand::RestartPractice;
        if(techniqueAction && PauseTechniqueButton.contains(x,y)) return MenuCommand::OpenTechniques;
        if (ResumeButton.contains(x, y)) return MenuCommand::Resume;
        if (PauseReturnButton.contains(x, y)) return MenuCommand::ReturnToTitle;
        if(PauseVolumeRail.contains(x,14.5f)) {
            for(auto id:{Setting::Music,Setting::Effects}) {
                const auto b=id==Setting::Music?MusicDownButton:EffectsDownButton;
                if(y>=b.y && y<b.y+b.height) return settingCommand(id);
            }
        }
        if (MusicDownButton.contains(x, y)) return MenuCommand::MusicDown;
        if (MusicUpButton.contains(x, y)) return MenuCommand::MusicUp;
        if (EffectsDownButton.contains(x, y)) return MenuCommand::EffectsDown;
        if (EffectsUpButton.contains(x, y)) return MenuCommand::EffectsUp;
        break;
    case Screen::SectorClear:
    case Screen::PracticeClear:
    case Screen::GameOver:
    case Screen::Victory:
        return ResultButtons(screen,view.compact,techniqueAction,canReview,canSuspend,actions).hit(x,y);
    default: break;
    }
    return MenuCommand::None;
}
} // namespace neon
