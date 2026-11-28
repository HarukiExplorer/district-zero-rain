#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineIntegration.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <SDL3/SDL_main.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <memory>

namespace {
using namespace Tsukino::EngineIntegration;

class StarterScene final : public GameSceneBase {
    void OnInitialize(EngineAPI&) override {
        AddDefaultSystems(m_scene);
        AddCamera(m_scene, {3.0f, 2.5f, -4.0f}, {0.0f, 0.5f, 0.0f});
        AddDirectionalLight(m_scene);
        CreatePrimitive(m_scene, PrimitiveShape::Plane, {0.0f, 0.0f, 0.0f}, {6.0f, 1.0f, 6.0f});
        CreatePrimitive(m_scene, PrimitiveShape::Cube, {0.0f, 0.5f, 0.0f});
    }

    void OnUpdate(EngineAPI&, float deltaTime) override { m_scene.Update(deltaTime); }
    void OnExit() override {}
};
}  // namespace

int main(int, char*[]) {
    Tsukino::Core::Log::SetLogFile("Logs/Tsukino.log");
    Tsukino::EngineIntegration::EngineIntegration engine;
    if (!engine.Initialize(1280, 720, "零番街の電子雨")) {
        Tsukino::Core::Log::Error("Failed to initialize TsukinoEngine.");
        return EXIT_FAILURE;
    }

    Tsukino::EngineIntegration::EngineAPI api(engine.GetContext());
    api.ChangeScene(std::make_unique<StarterScene>());
    auto previous = std::chrono::steady_clock::now();
    while (api.ProcessMessages()) {
        const auto now = std::chrono::steady_clock::now();
        const float deltaTime = std::chrono::duration<float>(now - previous).count();
        previous = now;
        api.Update(std::min(deltaTime, 1.0f / 15.0f));
        api.Render();
    }
    return EXIT_SUCCESS;
}
