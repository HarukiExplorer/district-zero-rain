#include "Game.hpp"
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
        if (std::ifstream(directory / "record.txt") >> score >> silence) {
            best = std::max(0, score);
            muted = silence == 1;
        }
    }

    void save(int score, bool silence) {
        if (score <= best && muted == silence) return;
        best = std::max(best, score);
        muted = silence;
        if (directory.empty()) return;
        const auto temporary = directory / "record.tmp";
        std::ofstream file(temporary, std::ios::trunc);
        file << best << ' ' << static_cast<int>(muted) << '\n';
        file.close();
        if (!file) return;
        std::error_code error;
        std::filesystem::rename(temporary, directory / "record.txt", error);
        if (error) Tsukino::Core::Log::Warn("Could not save the pilot record.");
    }

    int best{};
    bool muted{};
private:
    std::filesystem::path directory;
};

class FlightScene final : public GameSceneBase {
public:
    FlightScene(EngineContext& context, bool& running)
        : context_(context), running_(running), sound_(context) {}

private:
    enum Action : Tsukino::u16 { Fire, Focus, Bomb, Launch, Pause, Mute, Fullscreen, AdvanceDialogue,
                                  PreviousSector, NextSector };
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

    void OnInitialize(EngineAPI&) override {
        actions_.SetBinding(Fire, {{Key::Z, Key::Space}, {Pad::A}});
        actions_.SetBinding(Focus, {{Key::Shift}, {Pad::LeftShoulder}});
        actions_.SetBinding(Bomb, {{Key::X}, {Pad::B}});
        actions_.SetBinding(Launch, {{Key::Enter}, {Pad::Start, Pad::A}});
        actions_.SetBinding(Pause, {{Key::Escape, Key::P}, {Pad::Start}});
        actions_.SetBinding(Mute, {{Key::M}, {}});
        actions_.SetBinding(Fullscreen, {{Key::F11}, {}});
        actions_.SetBinding(AdvanceDialogue, {{Key::LButton, Key::Enter, Key::Space}, {Pad::A}});
        actions_.SetBinding(PreviousSector, {{Key::Left, Key::A}, {Pad::DPadLeft}});
        actions_.SetBinding(NextSector, {{Key::Right, Key::D}, {Pad::DPadRight}});
        presentation_.initialize(m_scene);
        auto& bus = m_scene.GetEventBus();
        visuals_ = bus.Subscribe<neon::Event>([this](const auto& event) { presentation_.onEvent(event); });
        feedback_ = bus.Subscribe<neon::Event>([this](const auto& event) {
            auto& input = *context_.inputSystem;
            using Kind = neon::EventKind;
            switch (event.kind) {
            case Kind::Bomb: input.SetGamepadVibration(.58f, .26f, .30f); break;
            case Kind::PlayerHit: input.SetGamepadVibration(.80f, .52f, .23f); break;
            case Kind::BossPhase: input.SetGamepadVibration(.26f, .12f, .19f); break;
            case Kind::Pause: input.StopGamepadVibration(); break;
            default: break;
            }
        });
        if (record_.muted) sound_.toggleMute();
        sound_.update(game_, 0.f);
        Tsukino::Core::Log::Info("District Zero Rain: flight deck ready.");
    }

    void OnUpdate(EngineAPI&, float dt) override {
        const auto& input = *context_.inputSystem;
        const float fieldWidth = neon::FieldHeight * context_.window->GetWidth() /
                                 std::max(1, context_.window->GetHeight());
        game_.setFieldWidth(fieldWidth);
        Tsukino::i32 mouseX{}, mouseY{};
        input.GetMousePosition(&mouseX, &mouseY);
        const auto hover = neon::menuAt(game_.screen, mouseX, mouseY, context_.window->GetWidth(), context_.window->GetHeight());
        presentation_.setHover(hover);
        const bool focused = context_.window->IsFocused() && !suspended(*context_.window);
        const auto clicked = focused && input.IsKeyPressed(Key::LButton) ? hover : neon::MenuCommand::None;
        // A pad held through Alt-Tab is reported as a new press when polling restarts.
        if (!focused) menuArmed_ = false;
        else if (!actions_.IsDown(input, Pause) && !actions_.IsDown(input, Launch) &&
                 !actions_.IsDown(input, AdvanceDialogue) &&
                 !input.IsButtonDown(Pad::Back)) menuArmed_ = true;
        const bool result = game_.screen == Screen::Victory || game_.screen == Screen::GameOver;
        const bool escape = focused && menuArmed_ && input.IsKeyPressed(Key::Escape);
        bool returnedToTitle = false;
        if (game_.screen == Screen::Title && escape) {
            running_ = false;
            return;
        }
        const bool backOnPad = focused && menuArmed_ && input.IsButtonPressed(Pad::Back) &&
                               (result || game_.screen == Screen::Paused);
        if ((result && escape) || (game_.screen == Screen::Paused && input.IsKeyPressed(Key::Q)) ||
            backOnPad || clicked == neon::MenuCommand::ReturnToTitle) {
            record_.save(game_.recordScore(), sound_.muted());
            const int startSector = game_.startSector;
            game_ = {};
            game_.chooseStartSector(startSector);
            game_.setFieldWidth(fieldWidth);
            pending_ = {};
            returnedToTitle = true;
        }
        if (actions_.IsPressed(input, Mute)) {
            sound_.toggleMute();
            record_.save(record_.best, sound_.muted());
        }
        if (actions_.IsPressed(input, Fullscreen)) {
            fullscreen_ = !fullscreen_;
            context_.window->SetFullscreen(fullscreen_);
        }

        const auto axis = Tsukino::Input::ReadAxis(input, movement_);
        pending_.moveX = static_cast<float>(axis.x);
        pending_.moveY = -static_cast<float>(axis.y);
        pending_.fire = actions_.IsDown(input, Fire);
        pending_.focus = actions_.IsDown(input, Focus);
        pending_.bomb |= actions_.IsPressed(input, Bomb);
        if (focused && !returnedToTitle) {
            if (game_.screen == Screen::Title || result)
                pending_.start |= (menuArmed_ && actions_.IsPressed(input, Launch)) || clicked == neon::MenuCommand::Launch;
            if (game_.screen == Screen::Title && pending_.chooseSector == 0) {
                if (actions_.IsPressed(input, PreviousSector) || clicked == neon::MenuCommand::PreviousSector)
                    pending_.chooseSector = -1;
                else if (actions_.IsPressed(input, NextSector) || clicked == neon::MenuCommand::NextSector)
                    pending_.chooseSector = 1;
            }
            if (game_.screen == Screen::Dialogue)
                pending_.advance |= menuArmed_ && actions_.IsPressed(input, AdvanceDialogue);
            if (game_.screen == Screen::Playing || game_.screen == Screen::Paused)
                pending_.pause |= (menuArmed_ && actions_.IsPressed(input, Pause)) || clicked == neon::MenuCommand::Resume ||
                                  (game_.screen == Screen::Paused && menuArmed_ && input.IsKeyPressed(Key::Enter));
        } else if (!focused) {
            pending_.advance = pending_.start = false;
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
                    record_.save(game_.recordScore(), sound_.muted());
            }
            sound_.update(game_, static_cast<float>(Tick));
            accumulated_ -= Tick;
        }
        if (!suspended(*context_.window))
            presentation_.draw(game_, dt, std::max(game_.recordScore(), record_.best), sound_.muted());
    }

    void OnExit() override {
        record_.save(game_.recordScore(), sound_.muted());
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
