#pragma once

#include <memory>

namespace Tsukino::ECS { class Scene; }

namespace neon {
class Game;
struct Event;
enum class MenuCommand;
enum class PromptDevice;

class Presentation {
public:
    Presentation();
    ~Presentation();
    Presentation(const Presentation&) = delete;
    Presentation& operator=(const Presentation&) = delete;

    void initialize(Tsukino::ECS::Scene& scene);
    bool graphicsReady() const;
    void onEvent(const Event& event);
    void setHover(MenuCommand command,MenuCommand resultSelection={},int point=-1);
    void setControls(PromptDevice device,bool fullscreen,MenuCommand pressed);
    void setLevels(int music, int effects);
    void draw(const Game& game, float realDeltaSeconds, int bestScore, bool muted = false);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace neon
