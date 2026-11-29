#include "Game.hpp"
#include "FlightLayout.hpp"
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
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>

namespace {
using namespace Tsukino::EngineIntegration;
using Key = Tsukino::Input::KeyCode;
using Pad = Tsukino::Input::GamepadButton;
using neon::Screen;

bool suspended(const Tsukino::Core::Window& window) {
    return window.IsInBackground() || (SDL_GetWindowFlags(window.GetSDLWindow()) & SDL_WINDOW_MINIMIZED) != 0;
}

class PilotRecord {
public:
    PilotRecord() {
        char* folder = SDL_GetPrefPath("District Zero Rain", "Pilot");
        if (!folder) return;
        directory = std::filesystem::u8path(folder);
        SDL_free(folder);
        int score = 0, silence = 0;
        std::ifstream file(directory / "record.txt");
        if (file >> score >> silence) {
            best = std::max(0, score);
            muted = silence == 1;
            int music, effects;
            if (file >> music >> effects) {
                musicLevel = std::clamp(music, 0, 10);
                effectsLevel = std::clamp(effects, 0, 10);
                int selection;
                if (file >> selection && selection >= 0 && selection < static_cast<int>(neon::pilots.size()))
                    pilot = static_cast<neon::Pilot>(selection);
            }
        }
    }

    void save(int score, bool silence, int music, int effects, neon::Pilot selected) {
        if (score <= best && muted == silence && musicLevel == music && effectsLevel == effects && pilot == selected && !dirty) return;
        best = std::max(best, score);
        muted = silence;
        musicLevel = music;
        effectsLevel = effects;
        pilot = selected;
        if (directory.empty()) return;
        dirty = true;
        const auto temporary = directory / "record.tmp";
        std::ofstream file(temporary, std::ios::trunc);
        file << best << ' ' << static_cast<int>(muted) << ' ' << music << ' ' << effects << ' ' << static_cast<int>(pilot) << '\n';
        file.close();
        if (!file) return;
        std::error_code error;
        std::filesystem::rename(temporary, directory / "record.txt", error);
        dirty = static_cast<bool>(error);
        if (error) Tsukino::Core::Log::Warn("Could not save the pilot record.");
    }

    int best{};
    bool muted{};
    int musicLevel{10}, effectsLevel{10};
    neon::Pilot pilot{neon::Pilot::Nagi};
private:
    bool dirty{};
    std::filesystem::path directory;
};

class FlightScene final : public GameSceneBase {
public:
    FlightScene(EngineContext& context, bool& running)
        : context_(context), running_(running), sound_(context) {}

private:
    enum Action : Tsukino::u16 { Fire, Focus, Bomb, Launch, Pause, Mute, Fullscreen, AdvanceDialogue,
                                 Practice, Up, Down, Left, Right };
    static constexpr double Tick = 1.0 / 60.0;
    const Tsukino::Input::InputAxisBinding movement_{
        {{Key::Up, Key::W}, {Pad::DPadUp}}, {{Key::Down, Key::S}, {Pad::DPadDown}},
        {{Key::Left, Key::A}, {Pad::DPadLeft}}, {{Key::Right, Key::D}, {Pad::DPadRight}},
        Tsukino::Input::GamepadStick::Left
    };
    EngineContext& context_;
    bool& running_;
    PilotRecord record_;
    neon::Game game_;
    neon::Sound sound_;
    neon::Presentation presentation_;
    Tsukino::Input::InputActionMap actions_;
    Tsukino::ECS::ScopedConnection visuals_, feedback_;
    neon::Input pending_{};
    double accumulated_{};
    bool fullscreen_{};
    bool menuArmed_{true};
    bool pointerActive_{true};
    int previousMouseX_{}, previousMouseY_{};

    void saveRecord() {
        record_.save(game_.recordScore(), sound_.muted(),
                     record_.musicLevel, record_.effectsLevel, game_.pilot);
    }

    void setLevels(int music, int effects) {
        music = std::clamp(music, 0, 10);
        effects = std::clamp(effects, 0, 10);
        const bool preview = effects > 0 && effects != record_.effectsLevel;
        sound_.setLevels(music, effects);
        if (preview) sound_.previewEffects();
        presentation_.setLevels(music, effects);
        record_.save(record_.best, sound_.muted(), music, effects, game_.pilot);
    }

    void leaveFlight(float fieldWidth) {
        saveRecord();
        const bool selectPractice = game_.practice && game_.screen != Screen::PracticeSelect;
        const int sector = game_.practiceSector;
        const int chosen = game_.startSector;
        game_ = {};
        game_.pilot = record_.pilot;
        game_.chooseStartSector(chosen);
        game_.setFieldWidth(fieldWidth);
        if (selectPractice) {
            game_.screen = Screen::PracticeSelect;
            game_.practiceSector = sector;
        }
        pending_ = {};
    }

    void OnInitialize(EngineAPI&) override {
        game_.pilot = record_.pilot;
        actions_.SetBinding(Fire, {{Key::Z, Key::Space}, {Pad::A}});
        actions_.SetBinding(Focus, {{Key::Shift}, {Pad::LeftShoulder}});
        actions_.SetBinding(Bomb, {{Key::X}, {Pad::B}});
        actions_.SetBinding(Launch, {{Key::Enter}, {Pad::Start, Pad::A}});
        actions_.SetBinding(Pause, {{Key::Escape, Key::P}, {Pad::Start}});
        actions_.SetBinding(Mute, {{Key::M}, {}});
        actions_.SetBinding(Fullscreen, {{Key::F11}, {}});
        actions_.SetBinding(AdvanceDialogue, {{Key::LButton, Key::Enter, Key::Space}, {Pad::A}});
        actions_.SetBinding(Practice, {{Key::T}, {Pad::Y}});
        actions_.SetBinding(Up, {{Key::Up, Key::W}, {Pad::DPadUp, Pad::LeftStickUp}});
        actions_.SetBinding(Down, {{Key::Down, Key::S}, {Pad::DPadDown, Pad::LeftStickDown}});
        actions_.SetBinding(Left, {{Key::Left, Key::A}, {Pad::DPadLeft, Pad::LeftStickLeft}});
        actions_.SetBinding(Right, {{Key::Right, Key::D}, {Pad::DPadRight, Pad::LeftStickRight}});
        presentation_.initialize(m_scene);
        auto& bus = m_scene.GetEventBus();
        visuals_ = bus.Subscribe<neon::Event>([this](const auto& event) { presentation_.onEvent(event); });
        feedback_ = bus.Subscribe<neon::Event>([this](const auto& event) {
            auto& input = *context_.inputSystem;
            using Kind = neon::EventKind;
            switch (event.kind) {
            case Kind::Bomb: input.SetGamepadVibration(.58f, .26f, .30f); break;
            case Kind::CriticalContact: input.SetGamepadVibration(.18f, .45f, .085f); break;
            case Kind::Deathbomb: input.SetGamepadVibration(.72f, .36f, .32f); break;
            case Kind::PlayerHit: input.SetGamepadVibration(.80f, .52f, .23f); break;
            case Kind::BossPhase: input.SetGamepadVibration(.26f, .12f, .19f); break;
            case Kind::Pause: input.StopGamepadVibration(); break;
            default: break;
            }
        });
        if (record_.muted) sound_.toggleMute();
        setLevels(record_.musicLevel, record_.effectsLevel);
        sound_.update(game_, 0.f);
        Tsukino::Core::Log::Info("District Zero Rain: flight deck ready.");
    }

    void OnUpdate(EngineAPI&, float dt) override {
        const auto& input = *context_.inputSystem;
        const auto layout = neon::flightLayout(context_.window->GetWidth(), context_.window->GetHeight());
        const float fieldWidth = layout.worldWidth();
        game_.setFieldWidth(fieldWidth);
        Tsukino::i32 mouseX{}, mouseY{};
        input.GetMousePosition(&mouseX, &mouseY);
        const auto hover = neon::menuAt(game_.screen, mouseX, mouseY, context_.window->GetWidth(),
                                        context_.window->GetHeight(), game_.practice);
        if (mouseX != previousMouseX_ || mouseY != previousMouseY_ || input.IsKeyPressed(Key::LButton))
            pointerActive_ = true;
        previousMouseX_ = mouseX;
        previousMouseY_ = mouseY;
        const bool focused = context_.window->IsFocused() && !suspended(*context_.window);
        const auto clicked = focused && input.IsKeyPressed(Key::LButton) ? hover : neon::MenuCommand::None;
        // A pad held through Alt-Tab is reported as a new press when polling restarts.
        if (!focused) menuArmed_ = false;
        else if (!actions_.IsDown(input, Pause) && !actions_.IsDown(input, Launch) &&
                 !actions_.IsDown(input, AdvanceDialogue) && !actions_.IsDown(input, Practice) &&
                 !input.IsButtonDown(Pad::Back)) menuArmed_ = true;
        const bool result = game_.screen == Screen::Victory || game_.screen == Screen::GameOver ||
                            game_.screen == Screen::PracticeClear;
        const bool selector = game_.screen == Screen::PracticeSelect;
        const auto pressed = [&](Action action) { return focused && menuArmed_ && actions_.IsPressed(input, action); };
        const bool escape = focused && menuArmed_ && input.IsKeyPressed(Key::Escape);
        bool changedMenu = false;
        if (game_.screen == Screen::Title && escape) {
            running_ = false;
            return;
        }
        const bool backOnPad = focused && menuArmed_ && input.IsButtonPressed(Pad::Back) &&
                               (result || selector || game_.screen == Screen::Paused);
        if (((result || selector) && escape) || (focused && game_.screen == Screen::Paused && input.IsKeyPressed(Key::Q)) ||
            backOnPad || clicked == neon::MenuCommand::ReturnToTitle) {
            leaveFlight(fieldWidth);
            changedMenu = true;
        } else if (game_.screen == Screen::Title && (pressed(Practice) || clicked == neon::MenuCommand::OpenPractice)) {
            game_.screen = Screen::PracticeSelect;
            pending_ = {};
            changedMenu = true;
        } else if (game_.screen == Screen::Title) {
            const int step = int(pressed(Down) || clicked == neon::MenuCommand::NextPilot) - int(pressed(Up));
            if (step) {
                game_.pilot = neon::cyclePilot(game_.pilot, step);
                saveRecord();
            }
        } else if (selector) {
            const int direction = int(pressed(Down)) - int(pressed(Up));
            if (direction) {
                game_.practiceSector = std::clamp(game_.practiceSector + direction, 1, neon::FinalSector);
                pointerActive_ = false;
            }
            if (const int sector = neon::practiceStageFor(clicked)) {
                game_.practiceSector = sector;
                pending_.start = true;
            }
        } else if (game_.screen == Screen::Paused) {
            using Command = neon::MenuCommand;
            const int musicDelta = int(pressed(Right) || clicked == Command::MusicUp) -
                                   int(pressed(Left) || clicked == Command::MusicDown);
            const int effectsDelta = int(pressed(Up) || clicked == Command::EffectsUp) -
                                     int(pressed(Down) || clicked == Command::EffectsDown);
            if (musicDelta || effectsDelta) setLevels(record_.musicLevel + musicDelta, record_.effectsLevel + effectsDelta);
        }
        presentation_.setHover(pointerActive_ && !changedMenu ? hover : neon::MenuCommand::None);
        if (focused && actions_.IsPressed(input, Mute)) {
            sound_.toggleMute();
            record_.save(record_.best, sound_.muted(), record_.musicLevel, record_.effectsLevel, game_.pilot);
        }
        if (focused && actions_.IsPressed(input, Fullscreen)) {
            fullscreen_ = !fullscreen_;
            context_.window->SetFullscreen(fullscreen_);
        }

        const auto axis = Tsukino::Input::ReadAxis(input, movement_);
        pending_.moveX = static_cast<float>(axis.x);
        pending_.moveY = -static_cast<float>(axis.y);
        pending_.fire = actions_.IsDown(input, Fire);
        pending_.focus = actions_.IsDown(input, Focus);
        pending_.bomb |= focused && game_.screen == Screen::Playing && actions_.IsPressed(input, Bomb);
        if (focused && !changedMenu) {
            if (game_.screen == Screen::Title || selector || result)
                pending_.start |= pressed(Launch) || clicked == neon::MenuCommand::Launch;
            if (game_.screen == Screen::Title && !pending_.chooseSector) {
                const bool next = pressed(Right) || clicked == neon::MenuCommand::NextSector;
                const bool previous = pressed(Left) || clicked == neon::MenuCommand::PreviousSector;
                pending_.chooseSector = int(next) - int(previous);
            }
            if (game_.screen == Screen::Dialogue)
                pending_.advance |= menuArmed_ && actions_.IsPressed(input, AdvanceDialogue);
            if (game_.screen == Screen::Playing || game_.screen == Screen::Paused)
                pending_.pause |= (menuArmed_ && actions_.IsPressed(input, Pause)) || clicked == neon::MenuCommand::Resume ||
                                  (game_.screen == Screen::Paused && menuArmed_ && input.IsKeyPressed(Key::Enter));
        } else if (!focused) {
            pending_.advance = pending_.start = pending_.bomb = false;
            pending_.chooseSector = 0;
            if (game_.screen == Screen::Playing) pending_.pause = true;
        }

        accumulated_ += std::clamp(dt, 0.f, .1f);
        while (accumulated_ >= Tick) {
            game_.update(static_cast<float>(Tick), pending_);
            pending_.bomb = pending_.start = pending_.pause = pending_.advance = false;
            pending_.chooseSector = 0;
            for (const auto& event : game_.events) {
                m_scene.GetEventBus().Publish(event);
                if (event.kind == neon::EventKind::Victory || event.kind == neon::EventKind::GameOver)
                    saveRecord();
            }
            sound_.update(game_, static_cast<float>(Tick));
            accumulated_ -= Tick;
        }
        if (!suspended(*context_.window))
            presentation_.draw(game_, dt, std::max(game_.recordScore(), record_.best), sound_.muted());
    }

    void OnExit() override {
        saveRecord();
        context_.inputSystem->StopGamepadVibration();
    }
};
} // namespace

int main(int, char*[]) {
    Tsukino::Core::Log::SetLogFile("Logs/Tsukino.log");
    bool running = true;
    EngineIntegration engine;
    if (!engine.Initialize(1280, 720, "零番街の電子雨 — District Zero Rain")) return EXIT_FAILURE;
    EngineAPI api(engine.GetContext());
    api.ChangeScene(std::make_unique<FlightScene>(engine.GetContext(), running));
    auto previous = std::chrono::steady_clock::now();
    while (running && api.ProcessMessages()) {
        const auto now = std::chrono::steady_clock::now();
        api.Update(std::min(.1f, std::chrono::duration<float>(now - previous).count()));
        previous = now;
        if (!running) break;
        if (suspended(*engine.GetContext().window)) {
            SDL_Delay(80);
        } else {
            api.Render();
        }
    }
    return EXIT_SUCCESS;
}
