#include "Game.hpp"
#include "FlightRecord.hpp"
#include "FlightInput.hpp"
#include "FlightPacing.hpp"
#include "Menu.hpp"
#include "Presentation.hpp"
#include "Sound.hpp"

#include <Tsukino/Core/Input/InputActionMap.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Core/Window.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/EngineIntegration.hpp>
#include <Tsukino/Renderer/Renderer.hpp>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string_view>

namespace {
using namespace Tsukino::EngineIntegration;
using Key = Tsukino::Input::KeyCode;
using Pad = Tsukino::Input::GamepadButton;
using neon::Screen;

bool suspended(const Tsukino::Core::Window& window) {
    return window.IsInBackground() || (SDL_GetWindowFlags(window.GetSDLWindow()) & SDL_WINDOW_MINIMIZED) != 0;
}

class FlightScene final : public GameSceneBase {
public:
    FlightScene(EngineContext& context, bool& running, bool checkLaunch)
        : context_(context), running_(running), checkLaunch_(checkLaunch), sound_(context) {}

    void startPracticeCheck(neon::Pilot pilot) { game_.pilot=pilot; game_.startPractice(1); }
    bool playingScore() const { return sound_.playingScore(game_); }
    bool effectsReady() const { return sound_.effectsReady(); }
    bool graphicsReady() const { return presentation_.graphicsReady(); }

private:
    enum Action : Tsukino::u16 { Fire, Focus, Bomb, Launch, Pause, Mute, Fullscreen, AdvanceDialogue,
                                 Practice, Extra, Up, Down, Left, Right, Options, Training, History, SkipRadio,
                                 PreviousBar, NextBar, RestartPractice, ChangeLanguage, Express, PreviousTape, NextTape, PreviewBomb };
    static constexpr double Tick = 1.0 / 60.0;
    Tsukino::Input::InputAxisBinding movement_{};
    EngineContext& context_;
    bool& running_;
    bool checkLaunch_;
    neon::FlightRecord record_;
    std::filesystem::path recordDirectory_;
    bool recordDirty_{};
    neon::Game game_{static_cast<std::uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count())};
    neon::Sound sound_;
    neon::Presentation presentation_;
    Tsukino::Input::InputActionMap actions_;
    Tsukino::ECS::ScopedConnection visuals_, feedback_;
    neon::Input pending_{};
    neon::FlightDevices devices_{};
    double accumulated_{};
    bool fullscreen_{};
    bool menuArmed_{true};
    bool pointerActive_{true};
    bool titlePointerArmed_{};
    bool pointerSkipping_{}, keySkipping_{};
    neon::MenuDwell menuDwell_;
    neon::PromptDevice prompts_{neon::PromptDevice::Keyboard};
    neon::TitlePress titlePress_;
    neon::VolumeDrag fader_;
    neon::ReviewShuttle shuttle_;
    neon::FrameWinder winder_;
    neon::RadioShuttle tapeHead_;
    neon::MenuWheel wheel_;
    neon::ResultLever resultLever_;
    int previousMouseX_{}, previousMouseY_{};

    void loadRecord() {
        char* folder = SDL_GetPrefPath("District Zero Rain", "Pilot");
        if (!folder) return;
        recordDirectory_ = std::filesystem::u8path(folder);
        SDL_free(folder);
        std::ifstream file(recordDirectory_ / "record.txt");
        record_ = neon::FlightRecord::read(file);
    }

    bool saveRecord() {
        const auto before=record_;
        record_.capture(game_,sound_.muted(),game_.settings.music(),game_.settings.effects());
        const bool handoff=game_.intermission.pending();
        if(!recordDirectory_.empty()) {
            if(!handoff && before==record_ && !recordDirty_) return true;
            if(record_.store(recordDirectory_,handoff)) {
                recordDirty_=false;
                return true;
            }
        }
        // A failed handoff must not be committed by a subsequent volume
        // change or shutdown. Keep the current flight and the old slot.
        record_.suspended=before.suspended;
        recordDirty_=true;
        if(!recordDirectory_.empty() || handoff)
            Tsukino::Core::Log::Warn("Could not save the pilot record.");
        return false;
    }

    void setLevels(int music, int effects) {
        // Options has already applied the notch and queued its own MenuMove.
        // Pause auditions a change here, even when returning to the saved level.
        const int previous=game_.settings.effects();
        game_.settings.set(neon::Setting::Music,music);
        game_.settings.set(neon::Setting::Effects,effects);
        music=game_.settings.music();
        effects=game_.settings.effects();
        const bool preview = effects > 0 && effects != previous;
        sound_.setLevels(music, effects);
        if (preview) sound_.previewEffects();
        presentation_.setLevels(music, effects);
        // Audition every stop. Commit the resulting levels once on release.
        if(!fader_.grabbed) saveRecord();
    }

    void bindControls() {
        const auto& map=game_.settings.controls;
        using Slot=neon::FlightControls;
        movement_=neon::controls::directions(map);
        actions_.SetBinding(Fire,neon::controls::binding(map,Slot::Shot));
        actions_.SetBinding(Focus,neon::controls::binding(map,Slot::Focus));
        actions_.SetBinding(Bomb,neon::controls::binding(map,Slot::Bomb));
    }

    void OnInitialize(EngineAPI&) override {
        if (!checkLaunch_) loadRecord();
        record_.restoreSelections(game_);
        bindControls();
        actions_.SetBinding(Launch, {{Key::Enter}, {Pad::Start, Pad::A}});
        actions_.SetBinding(Pause, {{Key::Escape, Key::P}, {Pad::Start}});
        actions_.SetBinding(Mute, {{Key::M}, {}});
        actions_.SetBinding(Fullscreen, {{Key::F11}, {}});
        actions_.SetBinding(AdvanceDialogue, {{Key::LButton, Key::Enter, Key::Space}, {Pad::A}});
        actions_.SetBinding(Practice, {{Key::T}, {Pad::Y}});
        actions_.SetBinding(Extra, {{Key::E}, {Pad::X}});
        actions_.SetBinding(Express, {{Key::R}, {Pad::LeftThumb}});
        actions_.SetBinding(Options, {{Key::O}, {Pad::RightShoulder}});
        actions_.SetBinding(PreviewBomb, {{Key::X}, {Pad::X}});
        actions_.SetBinding(Training, {{Key::H}, {Pad::LeftShoulder}});
        actions_.SetBinding(History, {{Key::L}, {Pad::Y}});
        actions_.SetBinding(ChangeLanguage, {{Key::L}, {Pad::RightThumb}});
        actions_.SetBinding(SkipRadio, {{Key::E}, {Pad::X}});
        actions_.SetBinding(PreviousTape, {{Key::Z}, {Pad::LeftTrigger}});
        actions_.SetBinding(NextTape, {{Key::X}, {Pad::RightTrigger}});
        actions_.SetBinding(PreviousBar, {{Key::Q}, {Pad::LeftShoulder}});
        actions_.SetBinding(NextBar, {{Key::E}, {Pad::RightShoulder}});
        actions_.SetBinding(RestartPractice, {{Key::R}, {Pad::X}});
        actions_.SetBinding(Up, {{Key::Up, Key::W}, {Pad::DPadUp, Pad::LeftStickUp}});
        actions_.SetBinding(Down, {{Key::Down, Key::S}, {Pad::DPadDown, Pad::LeftStickDown}});
        actions_.SetBinding(Left, {{Key::Left, Key::A}, {Pad::DPadLeft, Pad::LeftStickLeft}});
        actions_.SetBinding(Right, {{Key::Right, Key::D}, {Pad::DPadRight, Pad::LeftStickRight}});
        presentation_.initialize(m_scene);
        auto& bus = m_scene.GetEventBus();
        visuals_ = bus.Subscribe<neon::Event>([this](const auto& event) { presentation_.onEvent(event); });
        feedback_ = bus.Subscribe<neon::Event>([this](const auto& event) {
            auto& input = *context_.inputSystem;
            const auto vibrate = [&](float low, float high, float duration) {
                const float gain=game_.settings.rumble();
                if (gain>0) input.SetGamepadVibration(low*gain,high*gain,duration);
            };
            using Kind = neon::EventKind;
            switch (event.kind) {
            case Kind::Bomb:
                switch (game_.pilot) {
                case neon::Pilot::Nagi:   vibrate(.68f, .39f, .20f); break;
                case neon::Pilot::Kohaku: vibrate(.34f, .24f, .075f); break;
                case neon::Pilot::Shion:  vibrate(.14f, .42f, .045f); break;
                }
                break;
            case Kind::BombStrike:
                if (game_.pilot == neon::Pilot::Kohaku)
                    vibrate(.44f + .09f * event.value, .18f, .095f);
                if (game_.pilot == neon::Pilot::Shion)
                    vibrate(.12f, .36f + .08f * event.value, .068f);
                break;
            case Kind::CriticalContact: vibrate(.18f, .45f, .085f); break;
            case Kind::WingArmed: vibrate(.03f, .24f, .038f); break;
            case Kind::WingVolley: vibrate(.07f, .14f, .055f); break;
            case Kind::Deathbomb: vibrate(.72f, .36f, .32f); break;
            case Kind::PlayerHit: vibrate(.80f, .52f, .23f); break;
            case Kind::MidbossDown: vibrate(.32f, .14f, .15f); break;
            case Kind::BossDown: vibrate(.12f, .28f, .07f); break;
            case Kind::BossRupture: vibrate(.36f, .22f, .14f); break;
            case Kind::BossCoreBurst: vibrate(.69f, .24f, .28f); break;
            case Kind::BossPhase: vibrate(.26f, .12f, .19f); break;
            case Kind::Pause: input.StopGamepadVibration(); break;
            default: break;
            }
        });
        if (record_.muted) sound_.toggleMute();
        setLevels(game_.settings.music(), game_.settings.effects());
        sound_.update(game_, 0.f);
        Tsukino::Core::Log::Info("District Zero Rain: flight deck ready.");
    }

    void OnUpdate(EngineAPI&, float dt) override {
        const auto& input = *context_.inputSystem;
        Tsukino::i32 mouseX{}, mouseY{};
        input.GetMousePosition(&mouseX, &mouseY);
        const bool techniqueSelect=game_.screen==Screen::TechniqueSelect;
        const int takeCount=techniqueSelect ? game_.techniqueCount() : 0;
        const bool quickDrill=game_.screen==Screen::PracticeSelect ? game_.knownTechniques()>0 :
            techniqueSelect ? game_.hasBothJournals() :
            game_.drillIndex>=0 || (game_.canRevisitHit() && (game_.screen!=Screen::Paused || game_.practice));
        const int firstTake=game_.techniqueCursor/5*5;
        const bool configuring=game_.options.open;
        const auto bindings=game_.options.bindings;
        const bool reviewing=game_.review.open();
        const bool stopping=game_.intermission.visible();
        const bool leaving=game_.confirmingExit();
        const auto reviewHit=reviewing ? neon::reviewAt(mouseX,mouseY,context_.window->GetWidth(),
                                                       context_.window->GetHeight(),game_.review.lastIndex(),
                                                       game_.canRetryContact() || game_.canStudyDefeat()) : neon::ReviewHit{};
        const int optionW=context_.window->GetWidth(),optionH=context_.window->GetHeight();
        const bool dials=configuring && !sound_.muted() && neon::volumeRow(game_.options.row) &&
                         neon::hasInspectionGlass(game_,neon::settingsViewport(optionW,optionH).compact);
        const auto optionHit=configuring ? neon::settingsAt(mouseX,mouseY,optionW,optionH,bindings,dials) :
                                           neon::SettingsHit{};
        const auto* study=techniqueSelect && game_.studyingTechnique && takeCount ?
            &game_.practiceJournal()[game_.techniqueAt(game_.techniqueCursor)] : nullptr;
        const neon::MenuActions extras{.express=game_.express.entered(),.toggleGhost=game_.canCompareLine(),
            .continueDistrict=game_.canContinueDistrict(),
            .tapeRows=neon::music::ListeningRoom::rows(game_.listening.tab()),
            .cover=game_.listening.cover,.relayCourse=game_.canLearnReturns(),
            .moreTapes=game_.listening.records.count()>1,
            .practiceBars=game_.screen==Screen::PracticeSelect?game_.practicePlan.barCount(game_.practiceSector):0,
            .practiceFirstBar=game_.practicePlan.firstBar,
            .confirmingExit=leaving,.nextPractice=game_.nextPractice().has_value(),
            .studyCues=study?study->cueCount():0,.studySalvos=study?study->beats:0,
            .studyPaused=game_.studyPaused,.changeOpponent=techniqueSelect && !study && game_.canTurnOpponent(),
            .padTitle=prompts_==neon::PromptDevice::Gamepad};
        const auto target = stopping ? neon::intermissionAt(mouseX,mouseY,context_.window->GetWidth(),context_.window->GetHeight()) :
            reviewing ? reviewHit.target : configuring ? optionHit.target :
            game_.onRadio() ? neon::radioAt(mouseX,mouseY,context_.window->GetWidth(),context_.window->GetHeight(),game_.radio.history) :
            neon::menuAt(game_.screen, mouseX, mouseY, context_.window->GetWidth(),
                                         context_.window->GetHeight(), game_.practice,quickDrill,
                                         std::clamp(takeCount-firstTake,0,5),firstTake>0,firstTake+5<takeCount,
                                         game_.practicePlan.direct(),game_.canRestart(),game_.canReview(),game_.canSuspend(),game_.studyingTechnique,
                                         extras);
        const auto hover = neon::canAdjust(target, game_.settings.music(), game_.settings.effects()) ? target : neon::MenuCommand::None;
        const bool mouseMoved = mouseX != previousMouseX_ || mouseY != previousMouseY_;
        const bool mousePressed = input.IsKeyPressed(Key::LButton);
        if (mouseMoved || mousePressed)
            pointerActive_ = true;
        previousMouseX_ = mouseX;
        previousMouseY_ = mouseY;
        const bool focused = checkLaunch_ || (context_.window->IsFocused() && !suspended(*context_.window));
        // A pad held through Alt-Tab is reported as a new press when polling restarts.
        if (!focused) menuArmed_ = false;
        else if (!actions_.IsDown(input, Pause) && !actions_.IsDown(input, Launch) &&
                 !actions_.IsDown(input, AdvanceDialogue) && !actions_.IsDown(input, Practice) && !actions_.IsDown(input,Extra) &&
                 !actions_.IsDown(input,Express) &&
                 !actions_.IsDown(input, Options) && !actions_.IsDown(input,Training) &&
                 !actions_.IsDown(input,History) && !actions_.IsDown(input,SkipRadio) && !actions_.IsDown(input,ChangeLanguage) &&
                 ((game_.screen!=Screen::ListeningRoom && !techniqueSelect) ||
                  (!actions_.IsDown(input, PreviousTape) && !actions_.IsDown(input, NextTape))) &&
                 !input.IsKeyDown(Key::Q) && !input.IsButtonDown(Pad::Back) && !input.IsButtonDown(Pad::B)) menuArmed_ = true;
        const bool mixing=game_.screen==Screen::Paused && !configuring && !reviewing && !leaving && !stopping;
        const bool holdingFader=focused && menuArmed_ && !bindings.visible() && input.IsKeyDown(Key::LButton);
        const bool samePanel=fader_.onPause()?mixing:configuring;
        if(fader_.release(holdingFader && samePanel && (!fader_.onDial() || dials))) saveRecord();
        auto clicked = focused && menuArmed_ && mousePressed ? hover : neon::MenuCommand::None;
        const auto radioMark=tapeHead_.update(clicked,game_.onRadio() && game_.radio.history &&
            focused && menuArmed_ && input.IsKeyDown(Key::LButton),mouseX,
            context_.window->GetWidth(),context_.window->GetHeight(),game_.dialogueLine+1);
        const auto seek=shuttle_.update(clicked,reviewing && focused && menuArmed_ && input.IsKeyDown(Key::LButton),
                                         mouseX,context_.window->GetWidth(),context_.window->GetHeight(),game_.review.lastIndex());
        const bool atTitle=game_.screen==Screen::Title && focused && !configuring && !stopping;
        clicked=titlePress_.update(atTitle && menuArmed_ && !extras.padTitle,hover,clicked,input.IsKeyDown(Key::LButton));
        // A parked pointer or the initial mouse sample must not steal
        // focus from a returning pilot. Consume motion on the logic tick.
        if(atTitle && ((titlePointerArmed_ && mouseMoved) || clicked!=neon::MenuCommand::None))
            pending_.menu.titleFocus=neon::titleFocus(hover);
        titlePointerArmed_=atTitle;
        const auto screenAtInput = game_.screen;
        const bool result = game_.screen == Screen::Victory || game_.screen == Screen::GameOver ||
                            game_.screen == Screen::PracticeClear;
        const bool stageSelect = game_.screen == Screen::PracticeSelect;
        const bool pilotSelect = game_.screen == Screen::PilotSelect;
        const bool difficultySelect = game_.screen == Screen::DifficultySelect;
        const bool selector = stageSelect || techniqueSelect || pilotSelect || difficultySelect;
        const auto pressed = [&](Action action) { return focused && menuArmed_ && actions_.IsPressed(input, action); };
        const auto windFrames=[&](neon::MenuCommand previous,neon::MenuCommand next,bool enabled) {
            const int edge=int(pressed(Right) || clicked==next)-int(pressed(Left) || clicked==previous);
            if(!enabled || !focused || !menuArmed_ || pressed(Up) || pressed(Down) ||
               pressed(NextTape) || pressed(PreviousTape) || pressed(Practice) ||
               (mousePressed && clicked!=previous && clicked!=next)) {
                winder_={};
                return edge;
            }
            const int down=input.IsKeyDown(Key::LButton) ? int(hover==next)-int(hover==previous) :
                int(actions_.IsDown(input,Right))-int(actions_.IsDown(input,Left));
            return winder_.step(edge,down,dt);
        };
        if(!reviewing && !(study && game_.studyPaused)) winder_={};
        const bool escape = focused && menuArmed_ && input.IsKeyPressed(Key::Escape);
        const bool frontReport=(result || game_.screen==Screen::SectorClear) && !reviewing &&
                               !configuring && !stopping;
        const bool armed=frontReport && focused && menuArmed_ && !mousePressed;
        const int rowStep=armed ? int(pressed(Down))-int(pressed(Up)) : 0;
        const int columnStep=armed ? int(pressed(Right))-int(pressed(Left)) : 0;
        const bool navigating=rowStep || columnStep;
        const bool compact=frontReport && neon::practiceViewport(context_.window->GetWidth(),
                                                                 context_.window->GetHeight()).compact;
        const neon::ResultButtons report(screenAtInput,compact,quickDrill,game_.canReview(),game_.canSuspend(),extras);
        const bool moved=resultLever_.step(screenAtInput,report,frontReport,clicked,rowStep,columnStep);
        if(navigating) pointerActive_=false;
        if(moved) sound_.previewEffects(.65f);
        // Directions never activate a switch on their own, even if a
        // confirm edge arrives in that same input sample.
        const bool chosen=armed && !navigating && pressed(Launch);
        if(chosen) clicked=resultLever_.selection();
        bool changedMenu=navigating || (chosen && clicked!=neon::MenuCommand::Launch);
        if (atTitle && (escape || clicked==neon::MenuCommand::QuitTitle)) {
            running_ = false;
            return;
        }
        const bool backOnPad = focused && menuArmed_ && input.IsButtonPressed(Pad::Back);
        const bool back = clicked == neon::MenuCommand::ReturnToTitle || backOnPad || escape;
        if(!game_.onRadio() || !focused || hover!=neon::MenuCommand::HoldSkip || !input.IsKeyDown(Key::LButton))
            pointerSkipping_=false;
        if(!game_.onRadio() || !focused || !actions_.IsDown(input,SkipRadio)) keySkipping_=false;
        const bool musicKey=backOnPad || (focused && menuArmed_ && input.IsKeyPressed(Key::Q));
        if(game_.screen==Screen::ListeningRoom) {
            using Command=neon::MenuCommand;
            auto& menu=pending_.menu;
            const int wind=int(pressed(NextTape) || clicked==Command::NextTape)
                         - int(pressed(PreviousTape) || clicked==Command::PreviousTape);
            if(back || musicKey || (focused && menuArmed_ && input.IsButtonPressed(Pad::B))) menu.back=true;
            else if(wind) menu.tapeStep=wind;
            else if(pressed(Training) || clicked==Command::CoverArt) menu.showCover=true;
            else if(pressed(Practice) || clicked==Command::RepeatMode) menu.changeRepeat=true;
            else if(clicked>=Command::TapeTab && clicked<=Command::TapeTabLast)
                menu.musicTab=int(clicked)-int(Command::TapeTab);
            else if(clicked>=Command::TapeRow && clicked<=Command::TapeRowLast)
                menu.musicRow=int(clicked)-int(Command::TapeRow);
            else {
                pending_.start|=pressed(Launch);
                const int vertical=int(pressed(Down))-int(pressed(Up));
                const int horizontal=int(pressed(Right))-int(pressed(Left));
                if(vertical || horizontal) {
                    menu.direction=vertical;
                    menu.horizontal=horizontal;
                    pointerActive_=false;
                }
            }
            changedMenu=true;
        } else if(leaving) {
            using Command=neon::MenuCommand;
            if(escape || musicKey || (focused && menuArmed_ && (input.IsButtonPressed(Pad::B) || input.IsKeyPressed(Key::P))))
                pending_.menu.back=true;
            else if(clicked==Command::KeepFlight || clicked==Command::LeaveFlight)
                pending_.menu.secondChoice=clicked==Command::LeaveFlight;
            else {
                pending_.start|=pressed(Launch);
                const int step=int(pressed(Right) || pressed(Down))-int(pressed(Left) || pressed(Up));
                if(step) {
                    pending_.menu.horizontal=step;
                    pointerActive_=false;
                }
            }
            changedMenu=true;
        } else if(stopping) {
            using Command=neon::MenuCommand;
            if(back || clicked==Command::RestBack || (focused && menuArmed_ && input.IsButtonPressed(Pad::B)))
                pending_.menu.back=true;
            else if(clicked==Command::RestPrimary || clicked==Command::RestSecondary)
                pending_.menu.secondChoice=clicked==Command::RestSecondary;
            else {
                pending_.start|=pressed(Launch);
                const int step=int(pressed(Down)||pressed(Right))-int(pressed(Up)||pressed(Left));
                if(step) pending_.menu.direction=step;
            }
            changedMenu=true;
        } else if(!reviewing && !bindings.visible() && (configuring || game_.screen==Screen::Title) &&
                  (pressed(ChangeLanguage) || clicked==neon::MenuCommand::ChangeLanguage)) {
            pending_.menu.changeLanguage=true;
            changedMenu=true;
        } else if(game_.canSuspend() && (clicked==neon::MenuCommand::SuspendFlight || backOnPad ||
                                        (focused && menuArmed_ && input.IsKeyPressed(Key::Q)))) {
            pending_.menu.suspend=true;
            changedMenu=true;
        } else if (reviewing) {
            using Command=neon::MenuCommand;
            if (back || pressed(Training) || pressed(Pause) || clicked==Command::CloseReview ||
                (focused && menuArmed_ && input.IsButtonPressed(Pad::B))) pending_.menu.back=true;
            else if(game_.canStudyDefeat() && (pressed(Practice) || clicked==Command::RetryContact))
                pending_.menu.openPractice=true;
            else if(game_.canRetryContact() && (pressed(RestartPractice) || clicked==Command::RetryContact))
                pending_.menu.restartPractice=true;
            else if (pressed(Launch) || clicked==Command::PlayReview) {
                winder_={};
                pending_.menu.toggleReview=true;
            } else if (seek>=0) {
                winder_={};
                pending_.menu.reviewFrame=seek;
            } else {
                const int step=windFrames(Command::StepBack,Command::StepForward,true);
                if(step) pending_.menu.horizontal=step;
                else if(pressed(Up) || clicked==Command::TraceStart) pending_.menu.direction=-1;
                else if(pressed(Down) || clicked==Command::TraceImpact) pending_.menu.direction=1;
            }
            changedMenu=true;
        } else if (!configuring && game_.canReview() && (pressed(Training) || clicked==neon::MenuCommand::OpenReview)) {
            pending_.menu.review=true;
            changedMenu=true;
        } else if (game_.onRadio()) {
            using Command=neon::MenuCommand;
            if(clicked==Command::HoldSkip) pointerSkipping_=true;
            if(pressed(SkipRadio)) keySkipping_=true;
            pending_.radio.skipHeld=focused && menuArmed_ && (pointerSkipping_ || keySkipping_);
            pending_.radio.history|=pressed(History) || clicked==Command::History;
            pending_.menu.back|=back || (focused && menuArmed_ && input.IsButtonPressed(Pad::B));
            if(game_.radio.history) {
                const int step=int(pressed(Down)||pressed(Right)||clicked==Command::NewerLine)-
                    int(pressed(Up)||pressed(Left)||clicked==Command::OlderLine);
                if(radioMark>=0) pending_.radio.mark=radioMark;
                else if(step) pending_.radio.step=step;
            }
            changedMenu=clicked!=Command::None || pending_.radio.history || pending_.radio.skipHeld ||
                        pending_.radio.step || pending_.radio.mark>=0 || pending_.menu.back;
        } else if (configuring) {
            if(bindings.visible()) {
                auto& edit=pending_.menu.bindings;
                if(focused && menuArmed_) {
                    neon::controls::read(input,game_.settings.controls,bindings,edit);
                    if(escape || backOnPad || clicked==neon::MenuCommand::CloseOptions ||
                       (!bindings.capturing() && input.IsButtonPressed(Pad::B))) pending_.menu.back=true;
                    else if(!bindings.capturing()) {
                        const int slot=neon::clickedBinding(clicked);
                        if(slot>=0) edit.clicked=slot;
                        edit.select|=pressed(Launch);
                        const int vertical=int(pressed(Down))-int(pressed(Up));
                        const int horizontal=int(pressed(Right))-int(pressed(Left));
                        if(vertical || horizontal) {
                            pending_.menu.direction=vertical;
                            pending_.menu.horizontal=horizontal;
                            pointerActive_=false;
                        }
                    }
                }
            } else if(pressed(Practice) || clicked==neon::MenuCommand::OpenBindings) {
                pending_.menu.bindings.open=true;
                pending_.menu.bindings.fromPad=input.IsButtonPressed(Pad::Y);
            } else if (clicked==neon::MenuCommand::CloseOptions || back || pressed(Options) || pressed(Launch) ||
                (focused && menuArmed_ && input.IsButtonPressed(Pad::B))) pending_.menu.back=true;
            else if (clicked!=neon::MenuCommand::None && optionHit.row) {
                if(holdingFader) fader_.start(optionHit);
                pending_.menu.setting=optionHit.row;
                pending_.menu.horizontal=optionHit.step;
                pending_.menu.settingNotch=optionHit.selection(game_.settings);
            } else if(fader_.grabbed && mouseMoved) {
                pending_.menu.setting=fader_.grabbed;
                pending_.menu.settingNotch=fader_.position(mouseX,mouseY,optionW,optionH);
            } else {
                const int vertical=int(pressed(Down))-int(pressed(Up));
                const int horizontal=int(pressed(Right))-int(pressed(Left));
                if (vertical || horizontal) {
                    pending_.menu.direction=vertical;
                    pending_.menu.horizontal=horizontal;
                    pointerActive_=false;
                }
            }
            changedMenu=true;
        } else if ((game_.screen==Screen::Title || game_.screen==Screen::Paused) &&
                   (pressed(Options) || clicked==neon::MenuCommand::OpenOptions)) {
            pending_.menu.options=true;
            changedMenu=true;
        } else if (game_.screen==Screen::Playing && game_.training.testing() && back) {
            pending_.menu.back=true;
            changedMenu=true;
        } else if (selector && (back || (focused && menuArmed_ && input.IsButtonPressed(Pad::B)))) {
            pending_.menu.back = true;
        } else if ((result && back) || (game_.screen == Screen::Paused && (backOnPad ||
                   clicked == neon::MenuCommand::ReturnToTitle || (focused && menuArmed_ && input.IsKeyPressed(Key::Q))))) {
            saveRecord();
            pending_ = {};
            pending_.menu.back = true;
            changedMenu = true;
        } else if(game_.nextPractice() && (pressed(RestartPractice) || clicked==neon::MenuCommand::NextPractice)) {
            pending_.menu.nextPractice=true;
            changedMenu=true;
        } else if(game_.canContinueDistrict() && (pressed(RestartPractice) || clicked==neon::MenuCommand::ContinueDistrict)) {
            pending_.menu.continueDistrict=true;
            changedMenu=true;
        } else if(result && game_.express.entered() && (pressed(Practice) || clicked==neon::MenuCommand::OpenExpress)) {
            pending_.menu.openExpress=true;
            changedMenu=true;
        } else if(game_.screen==Screen::Title && (musicKey || clicked==neon::MenuCommand::OpenMusic)) {
            pending_.menu.openMusic=true;
            changedMenu=true;
        } else if (game_.screen == Screen::Title && (pressed(Extra) || clicked == neon::MenuCommand::OpenExtra)) {
            pending_.menu.openExtra = true;
        } else if(game_.screen==Screen::Title && (pressed(Express) || clicked==neon::MenuCommand::OpenExpress)) {
            pending_.menu.openExpress=true;
        } else if (game_.screen == Screen::Title && (pressed(Practice) || clicked == neon::MenuCommand::OpenPractice)) {
            pending_.menu.openPractice = true;
        } else if (game_.screen == Screen::Title) {
            pending_.menu.training|=pressed(Training) || clicked==neon::MenuCommand::OpenTraining;
            pending_.menu.campaign|=clicked==neon::MenuCommand::Launch;
            const int vertical=int(pressed(Down))-int(pressed(Up));
            const int horizontal=int(pressed(Right))-int(pressed(Left));
            if(vertical || horizontal) {
                pending_.menu.direction=vertical;
                pending_.menu.horizontal=horizontal;
                pointerActive_=false;
            }
        } else if(techniqueSelect && (pressed(Training) || clicked==neon::MenuCommand::StudyTechnique)) {
            pending_.menu.studyTechnique=true;
            pending_.menu.techniqueRow=pointerActive_?neon::techniqueRowFor(hover):-1;
            changedMenu=true;
        } else if(game_.canLearnReturns() && (pressed(Practice) || clicked==neon::MenuCommand::RelayCourse)) {
            pending_.menu.relayCourse=true;
            changedMenu=true;
        } else if(game_.canCompareLine() && (pressed(Practice) || clicked==neon::MenuCommand::ToggleGhost)) {
            pending_.menu.toggleGhost=true;
            changedMenu=true;
        } else if(pilotSelect && (pressed(PreviewBomb) || clicked==neon::MenuCommand::PreviewBomb)) {
            pending_.menu.previewBomb=true;
            changedMenu=true;
        } else if (pilotSelect && (pressed(Training) || clicked==neon::MenuCommand::OpenTestFlight)) {
            pending_.menu.training=true;
            changedMenu=true;
        } else if (selector) {
            const int direction = int(pressed(Down) || (!stageSelect && !techniqueSelect && pressed(Right))) -
                                  int(pressed(Up) || (!stageSelect && !techniqueSelect && pressed(Left)));
            if (direction) {
                pending_.menu.direction = direction;
                pointerActive_ = false;
            }
            if (stageSelect) {
                using Command=neon::MenuCommand;
                neon::choosePracticeRow(pending_.menu,clicked,game_.practiceSector);
                if(clicked==Command::PracticeApproach) pending_.menu.practiceStart=neon::PracticeStart::Road;
                if(clicked==Command::PracticeIntercept) pending_.menu.practiceStart=neon::PracticeStart::Midboss;
                if(clicked==Command::PracticeGuardian) pending_.menu.practiceStart=neon::PracticeStart::Guardian;
                const int horizontal=int(pressed(Right))-int(pressed(Left));
                const int bar=int(pressed(NextBar) || clicked==Command::NextBar)-
                              int(pressed(PreviousBar) || clicked==Command::PreviousBar);
                if(horizontal) pending_.menu.horizontal=horizontal;
                if(bar) pending_.menu.practiceBarStep=bar;
                if(const int first=neon::practiceBarFor(clicked)) pending_.menu.practiceBar=first;
                if(horizontal || (bar && !mousePressed)) pointerActive_=false;
            }
            if (const auto pilot = neon::pilotForCommand(clicked)) pending_.menu.pilot = pilot;
            if (const auto difficulty = neon::difficultyForCommand(clicked)) pending_.menu.difficulty = difficulty;
            if(techniqueSelect && game_.studyingTechnique) {
                const int step=windFrames(neon::MenuCommand::StudyPrevious,neon::MenuCommand::StudyNext,game_.studyPaused);
                const int jump=int(pressed(NextTape) || clicked==neon::MenuCommand::StudyLater)-
                               int(pressed(PreviousTape) || clicked==neon::MenuCommand::StudyEarlier);
                if(step) pending_.menu.horizontal=step;
                if(jump) pending_.menu.studyJump=jump;
                if(const int mark=neon::studyMarkFor(clicked);mark>=0) pending_.menu.studyMark=mark;
                if((jump || step) && !mousePressed) pointerActive_=false;
                pending_.menu.techniques|=pressed(Practice) || clicked==neon::MenuCommand::StudyPlay;
            } else if(techniqueSelect) {
                pending_.menu.techniques|=pressed(Practice) || clicked==neon::MenuCommand::OpenTechniques;
                using Command=neon::MenuCommand;
                const int turn=int(pressed(NextTape) || clicked==Command::LaterOpponent)-
                               int(pressed(PreviousTape) || clicked==Command::EarlierOpponent);
                const int page=int(pressed(Right) || clicked==Command::TechniqueNext)-
                               int(pressed(Left) || clicked==Command::TechniquePrevious);
                if(turn && extras.changeOpponent) pending_.menu.techniqueTurn=turn;
                if(page) pending_.menu.techniquePage=page;
                if((turn || page || pending_.menu.techniques) && !mousePressed) pointerActive_=false;
                if(const int row=neon::techniqueRowFor(clicked);row>=0) pending_.menu.techniqueRow=row;
            }
        } else if (game_.screen == Screen::Paused) {
            using Command = neon::MenuCommand;
            if(game_.canRestart() && (pressed(RestartPractice) || clicked==Command::RestartPractice)) {
                pending_.menu.restartPractice=true;
                changedMenu=true;
            }
            const int musicDelta = int(pressed(Right) || clicked == Command::MusicUp) -
                                   int(pressed(Left) || clicked == Command::MusicDown);
            const int effectsDelta = int(pressed(Up) || clicked == Command::EffectsUp) -
                                     int(pressed(Down) || clicked == Command::EffectsDown);
            if(mixing && holdingFader && mousePressed) fader_.startPause(clicked);
            if(fader_.onPause()) {
                if(mouseMoved || mousePressed) {
                    if(const auto value=fader_.position(mouseX,mouseY,optionW,optionH);
                       value && *value!=game_.settings.get(*fader_.grabbed)) {
                        const bool music=*fader_.grabbed==neon::Setting::Music;
                        setLevels(music?*value:game_.settings.music(),music?game_.settings.effects():*value);
                    }
                }
            } else if (musicDelta || effectsDelta) {
                if (clicked == Command::None) pointerActive_ = false;
                setLevels(game_.settings.music() + musicDelta, game_.settings.effects() + effectsDelta);
            }
        }
        // L3 selects Express on the title and can fire a remapped shot in flight.
        // Only the three consoles which expose the audio switch may consume it.
        const bool deskMute=menuArmed_ && !bindings.visible() && !leaving && !stopping && !reviewing &&
                            (configuring || screenAtInput==Screen::Paused || screenAtInput==Screen::ListeningRoom) &&
                            input.IsButtonPressed(Pad::LeftThumb);
        if (focused && !bindings.capturing() && (deskMute || actions_.IsPressed(input, Mute) ||
                                                 clicked==neon::MenuCommand::ToggleMute)) {
            sound_.toggleMute();
            saveRecord();
        }
        if (focused && !bindings.capturing() &&
            (actions_.IsPressed(input, Fullscreen) || clicked==neon::MenuCommand::ToggleFullscreen)) {
            fullscreen_ = !fullscreen_;
            context_.window->SetFullscreen(fullscreen_);
        }

        const auto axis = Tsukino::Input::ReadAxis(input, movement_);
        if(!reviewing && !configuring && !stopping && !leaving && quickDrill && (stageSelect || result || game_.screen==Screen::Paused ||
           (game_.screen==Screen::Playing && game_.drillIndex>=0)))
            pending_.menu.techniques|=pressed(Practice) || clicked==neon::MenuCommand::OpenTechniques;
        pending_.moveX = static_cast<float>(axis.x);
        pending_.moveY = -static_cast<float>(axis.y);
        pending_.fire = actions_.IsDown(input, Fire);
        pending_.focus = actions_.IsDown(input, Focus);
        pending_.bomb |= focused && game_.screen == Screen::Playing && !game_.bossIntro.active() && actions_.IsPressed(input, Bomb);
        if (focused && !changedMenu) {
            if (game_.screen == Screen::Title || game_.screen == Screen::SectorClear || selector || result)
                pending_.start |= pressed(Launch) || clicked == neon::MenuCommand::Launch;
            if (game_.screen == Screen::Prologue || game_.screen == Screen::Dialogue ||
                (game_.screen == Screen::Playing && game_.bossIntro.active()))
                pending_.advance |= menuArmed_ && actions_.IsPressed(input, AdvanceDialogue);
            if (game_.screen == Screen::Playing || game_.screen == Screen::Paused)
                pending_.pause |= (menuArmed_ && actions_.IsPressed(input, Pause)) || clicked == neon::MenuCommand::Resume ||
                                  (game_.screen == Screen::Paused && menuArmed_ && input.IsKeyPressed(Key::Enter));
        } else if (!focused) {
            pending_.advance = pending_.start = pending_.bomb = false;
            pending_.menu = {};
            pending_.radio = {};
            if (game_.screen == Screen::Playing) pending_.pause = true;
            if(leaving || bindings.capturing() || bindings.confirmingReset()) pending_.menu.back=true;
        }

        const bool lost=neon::controls::lostPad(input,game_.settings.controls,devices_,game_.screen==Screen::Playing);
        if(pending_.lostPad || (lost && focused && game_.screen==Screen::Playing)) {
            // Keep the disconnect until the next fixed tick. Discard clicks,
            // bombs and drill retries arriving on the same polling frame.
            pending_={};
            pending_.lostPad=true;
            menuArmed_=false;
        }
        const bool canScroll=focused && menuArmed_ && !mousePressed && !input.IsKeyDown(Key::LButton);
        if(wheel_.apply(game_,pending_,input.GetWheelDelta(),canScroll)) pointerActive_=false;
        const bool menuAction = mousePressed || input.IsKeyDown(Key::LButton) || pending_.start || pending_.pause ||
                                pending_.menu.openPractice || pending_.menu.openExtra || pending_.menu.openExpress || pending_.menu.training || pending_.menu.relayCourse ||
                                pending_.menu.options || pending_.menu.back || pending_.menu.suspend || pending_.menu.previewBomb ||
                                pending_.menu.openMusic || pending_.menu.showCover || pending_.menu.changeRepeat ||
                                pending_.menu.changeLanguage || !pointerActive_;
        accumulated_ += std::clamp(dt, 0.f, .1f);
        while (accumulated_ >= Tick) {
            const auto knownTechniques=game_.knownTechniques();
            const auto before=game_.screen;
            const auto previousPilot = game_.pilot;
            const auto previousDifficulty = game_.difficulty;
            const bool showGhost=game_.bests.express.showGhost;
            const auto tapes=game_.listening.records;
            const auto preferences = game_.settings;
            if (pending_.start && (game_.screen == Screen::GameOver || game_.screen == Screen::Victory))
                saveRecord();
            game_.update(static_cast<float>(Tick), pending_);
            if(game_.intermission.pending()) {
                const bool saved=saveRecord();
                game_.finishIntermission(saved);
            }
            if (game_.settings!=preferences) {
                if(preferences.controls!=game_.settings.controls) bindControls();
                setLevels(game_.settings.music(),game_.settings.effects());
                if (preferences.rumble()!=game_.settings.rumble()) {
                    const float gain=game_.settings.rumble();
                    if (gain>0) context_.inputSystem->SetGamepadVibration(.43f*gain,.25f*gain,.10f);
                    else context_.inputSystem->StopGamepadVibration();
                }
            }
            const bool districtCleared=before!=Screen::SectorClear && game_.screen==Screen::SectorClear;
            if (districtCleared || tapes!=game_.listening.records || showGhost!=game_.bests.express.showGhost || game_.pilot != previousPilot || game_.difficulty != previousDifficulty ||
                game_.knownTechniques()!=knownTechniques) saveRecord();
            pending_.lostPad = pending_.bomb = pending_.start = pending_.pause = pending_.advance = false;
            pending_.menu = {};
            pending_.menu.bindings.held=game_.options.bindings.held;
            pending_.radio = {.skipHeld=game_.onRadio() && pending_.radio.skipHeld};
            for (const auto& event : game_.events) {
                m_scene.GetEventBus().Publish(event);
                const bool clearedBar=event.kind==neon::EventKind::BossPhase ||
                    event.kind==neon::EventKind::BossDown || event.kind==neon::EventKind::MidbossDown;
                if ((clearedBar && game_.encounters!=record_.encounters) ||
                    (event.kind==neon::EventKind::CleanDrill && game_.drillRecord) ||
                    (event.kind==neon::EventKind::ExpressSplit && event.value==3) ||
                    event.kind == neon::EventKind::Victory || event.kind == neon::EventKind::GameOver)
                    saveRecord();
            }
            game_.listening.head=sound_.update(game_, static_cast<float>(Tick));
            accumulated_ -= Tick;
        }
        const bool sameMenu=screenAtInput==game_.screen && configuring==game_.options.open &&
                            (!techniqueSelect || bool(study)==game_.studyingTechnique) &&
                            bindings.mode==game_.options.bindings.mode &&
                            reviewing==game_.review.open() && stopping==game_.intermission.visible() && leaving==game_.confirmingExit();
        const auto cursor=fader_.grabbed?neon::settingCommand(*fader_.grabbed):hover;
        // Use Tsukino's activity thresholds for the stick, triggers and
        // mouse. A disconnected pad must not leave a START hint on pause.
        if(focused) {
            const bool lastWasPad=input.GetLastInputDevice()==Tsukino::Input::InputDevice::Gamepad;
            prompts_=neon::promptDevice(lastWasPad,lastWasPad && input.IsAnyGamepadConnected(),
                                        mousePressed || input.GetWheelDelta()!=0.f);
            presentation_.setControls(prompts_,fullscreen_,titlePress_.held);
        }
        const bool showLever=(result || screenAtInput==Screen::SectorClear) && game_.screen==screenAtInput &&
                             !game_.review.open() && !game_.intermission.visible() && !game_.options.open;
        const auto over=pointerActive_ && sameMenu ? cursor : neon::MenuCommand::None;
        const int point=over==neon::MenuCommand::SeekRadio ?
            neon::radioIndex(mouseX,optionW,optionH,game_.dialogueLine+1) : reviewHit.frame;
        presentation_.setHover(over,showLever ? resultLever_.selection() : neon::MenuCommand::None,point);
        const auto pointed=pointerActive_?hover:neon::MenuCommand::None;
        if(menuDwell_.update(game_.screen,pointed,focused && menuArmed_ && sameMenu,mouseMoved,menuAction,dt)) {
            // Let the card click into place before changing the loop. Crossing
            // other cards on the way to the viewer must not wind a new one.
            if(techniqueSelect && !game_.studyingTechnique) pending_.menu.techniqueHover=neon::techniqueRowFor(pointed);
            sound_.previewEffects(.55f);
        }
        if (!suspended(*context_.window))
            presentation_.draw(game_, dt, record_.displayedBest(game_), sound_.muted());
    }

    void OnExit() override {
        saveRecord();
        context_.inputSystem->StopGamepadVibration();
    }
};
} // namespace

int main(int argc, char* argv[]) {
    const bool checkLaunch = argc == 2 && std::string_view(argv[1]) == "--check-launch";
    Tsukino::Core::Log::SetLogFile("Logs/Tsukino.log");
    bool running = true;
    EngineIntegration engine;
    if (!engine.Initialize(1280, 720, "零番街の電子雨 — District Zero Rain")) return EXIT_FAILURE;
    EngineAPI api(engine.GetContext());
    auto flight = std::make_unique<FlightScene>(engine.GetContext(), running, checkLaunch);
    auto* scene = flight.get();
    api.ChangeScene(std::move(flight));
    if (checkLaunch) {
        // Each pilot has a separate, lazily loaded skin. Exercise all three
        // against the same route, including packaged builds without PNGs.
        for(int seat=-1;seat<int(neon::pilots.size());++seat) {
            if(seat>=0) scene->startPracticeCheck(static_cast<neon::Pilot>(seat));
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
            int frames = 0;
            do {
                if (!api.ProcessMessages() || suspended(*engine.GetContext().window)) return EXIT_FAILURE;
                api.Update(1.f / 60.f);
                api.Render();
                if (!scene->graphicsReady()) {
                    Tsukino::Core::Log::Error("Launch check: missing artwork or graphics pipeline.");
                    return EXIT_FAILURE;
                }
                if (engine.GetContext().renderer->GetFrameStats().overlayDrawCalls == 0) {
                    Tsukino::Core::Log::Error("Launch check: no overlay draws submitted.");
                    return EXIT_FAILURE;
                }
                if (std::chrono::steady_clock::now() >= deadline) {
                    Tsukino::Core::Log::Error(scene->effectsReady()
                        ? "Launch check: the expected score did not start in time."
                        : "Launch check: missing or undecodable sound effects.");
                    return EXIT_FAILURE;
                }
                ++frames;
                SDL_Delay(16);
            } while (frames < 6 || !scene->playingScore() || !scene->effectsReady());
        }
        Tsukino::Core::Log::Info("Launch check: prepared all embedded sound effects.");
        Tsukino::Core::Log::Info("Launch check: verified all three pilot airframes.");
        Tsukino::Core::Log::Info("Launch check: rendered the title and the Old Quarter.");
        return EXIT_SUCCESS;
    }
    const auto& window=*engine.GetContext().window;
    using Pacing=neon::FlightPacing;
    Pacing pacing(Pacing::Clock::now());
    while (running && api.ProcessMessages()) {
        const auto mode=suspended(window) ? Pacing::Mode::Hidden :
                        window.IsFocused() ? Pacing::Mode::Active : Pacing::Mode::Unfocused;
        const auto frame=pacing.poll(Pacing::Clock::now(),mode);
        if (frame.waitMs>0) {
            // Wake on restore/quit without taking the event from Tsukino's queue.
            SDL_WaitEventTimeout(nullptr,frame.waitMs);
            continue;
        }
        api.Update(frame.elapsed);
        if (!running) break;
        if (mode!=Pacing::Mode::Hidden) api.Render();
    }
    return EXIT_SUCCESS;
}
