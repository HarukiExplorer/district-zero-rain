#include "Sound.hpp"
#include "Game.hpp"

#include <Tsukino/Audio/AudioManager.hpp>
#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Audio/AudioAsset.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>

#include <algorithm>
#include <array>

namespace neon {
namespace {

using Tsukino::Asset::AudioAsset;
using Tsukino::Audio::AudioBus;
constexpr AudioBus MusicBus = 1;
constexpr AudioBus EffectsBus = 2;

enum Clip : std::size_t {
    Skyline, CelticDanmaku, Core1, Core2, Core3, Sunrise, Aftermath,
    OldQuarter, Viaduct, RelayDistrict, Tideworks, Cathedral,
    RollCallMusic, VoicesMusic, KnocksMusic, FirstTrainMusic,
    Pulse, Tracer, Shatter, NearMiss, Overload, Breach, Signal, Redline,
    Transmission, Blackout, Hold, Resume, GateKnocks, CarriageReceiver, ClipCount
};
constexpr std::array<const char*, ClipCount> Files{
    "skyline.flac", "celtic-danmaku.flac",
    "core-1.flac", "core-2.flac", "core-3.flac", "sunrise.flac", "aftermath.flac",
    "stage-01.wav", "stage-02.wav", "stage-03.wav", "stage-04.wav", "stage-05.wav",
    "ending-rollcall.wav", "ending-voices.wav", "ending-knocks.wav", "ending-first-train.wav",
    "pulse.wav", "tracer.wav", "shatter.wav", "near-miss.wav", "overload.wav",
    "breach.wav", "signal.wav", "redline.wav", "transmission.wav", "blackout.wav",
    "hold.wav", "resume.wav", "gate-knocks.wav", "carriage-receiver.wav"
};

Clip composerTrack(const Game& game) {
    if (game.screen == Screen::Victory) {
        switch (game.story.ending()) {
        case Ending::RollCall: return RollCallMusic;
        case Ending::Voices: return VoicesMusic;
        case Ending::Knocks: return KnocksMusic;
        case Ending::FirstTrain: return FirstTrainMusic;
        }
    }
    if (game.screen == Screen::Dialogue || game.screen == Screen::Playing || game.screen == Screen::Paused) {
        constexpr std::array<Clip, FinalSector> stages{OldQuarter, Viaduct, RelayDistrict, Tideworks, Cathedral};
        return stages.at(game.sector - 1);
    }
    return ClipCount;
}

Clip soundtrack(const Game& game) {
    switch (game.screen) {
    case Screen::Title: return Skyline;
    case Screen::Victory: return Sunrise;
    case Screen::GameOver: return Aftermath;
    case Screen::Dialogue:
    case Screen::Playing:
    case Screen::Paused:
        if (game.sector == FinalSector && game.bossPhase > 0)
            return Clip(Core1 + std::clamp(game.bossPhase, 1, 3) - 1);
        return CelticDanmaku;
    }
    return Skyline;
}

struct Effect { Clip clip; float cooldown; };
Effect cue(EventKind event, SignalKind signal) {
    switch (event) {
    case EventKind::Start:
    case EventKind::SectorChange: return {Signal, .15f};
    case EventKind::SignalAcquired: return {signal == SignalKind::Sluice ? GateKnocks : CarriageReceiver, .15f};
    case EventKind::PlayerShot: return {Pulse, .052f};
    case EventKind::EnemyShot: return {Tracer, .16f};
    case EventKind::Destroy: return {Shatter, .070f};
    case EventKind::Graze: return {NearMiss, .080f};
    case EventKind::Bomb: return {Overload, .28f};
    case EventKind::PlayerHit: return {Breach, .19f};
    case EventKind::BossPhase: return {Redline, .22f};
    case EventKind::Pause: return {Hold, .12f};
    case EventKind::Resume: return {Resume, .12f};
    case EventKind::Victory: return {Transmission, .5f};
    case EventKind::GameOver: return {Blackout, .5f};
    }
    return {ClipCount, 0};
}

}  // namespace

struct Sound::Impl {
    Tsukino::Audio::AudioManager* mixer{};
    std::array<std::shared_ptr<AudioAsset>, ClipCount> clips{};
    std::array<float, Pulse> levels{};
    std::array<bool, Pulse> playing{};
    std::array<float, ClipCount> cooldowns{};
    float musicVolume{.86f};
    bool muted{};

    void setBusGains() const {
        mixer->SetBusVolume(MusicBus, muted ? 0.0f : musicVolume);
        mixer->SetBusVolume(EffectsBus, muted ? 0.0f : .84f);
    }

    void advanceMusic(const Game& game, float dt) {
        const Clip custom = composerTrack(game);
        const Clip next = custom != ClipCount && clips[custom] && mixer->IsPrepared(*clips[custom]) ?
            custom : soundtrack(game);
        // Prepare streams ahead of a sector change. Until its first frames are
        // ready, let the existing track finish the phrase it is playing.
        if (!clips[next] || !mixer->IsPrepared(*clips[next])) return;
        if (!playing[next]) {
            mixer->Play(*clips[next], true, 0.0f, MusicBus);
            playing[next] = mixer->IsPlaying(*clips[next]);
            if (!playing[next]) return;
            Tsukino::Core::Log::Info("Music: " + Tsukino::Core::Path(clips[next]->filePath).filename());
        }
        for (std::size_t i = 0; i < levels.size(); ++i) {
            if (!playing[i]) continue;
            const float level = std::clamp(levels[i] + (i == next ? 1.75f : -1.75f) * dt, 0.0f, 1.0f);
            if (level == levels[i] && i == next) continue;
            levels[i] = level;
            if (level == 0 && i != next) {
                mixer->Stop(*clips[i]);
                playing[i] = false;
            } else {
                mixer->SetVolume(*clips[i], level);
            }
        }
    }
};

Sound::Sound(Tsukino::EngineIntegration::EngineContext& context) : impl_(std::make_unique<Impl>()) {
    impl_->mixer = context.audioManager;
    if (!impl_->mixer || !context.assetManager) return;

#ifdef DISTRICT_ZERO_AUDIO_SOURCE_DIR
    const Tsukino::Core::Path directory(DISTRICT_ZERO_AUDIO_SOURCE_DIR);
#else
    const auto directory = Tsukino::IO::FileSystem::GetAssetRootPath() / "Assets/Audio";
#endif
    for (std::size_t i = 0; i < Files.size(); ++i) {
        auto path = directory / Files[i];
        if (i >= OldQuarter && i <= FirstTrainMusic && !Tsukino::IO::FileSystem::Exists(path)) {
            path.replace_extension(".flac");
            if (!Tsukino::IO::FileSystem::Exists(path)) continue;
        }
        const auto handle = context.assetManager->Load(path);
        impl_->clips[i] = std::dynamic_pointer_cast<AudioAsset>(context.assetManager->Get(handle));
        if (impl_->clips[i]) impl_->mixer->Prepare(*impl_->clips[i]);
    }
    impl_->setBusGains();
}

Sound::~Sound() {
    if (impl_->mixer) {
        for (const auto& clip : impl_->clips)
            if (clip) impl_->mixer->Stop(*clip);
    }
}

void Sound::update(const Game& game, float deltaTime) {
    if (!impl_->mixer) return;
    const float dt = std::clamp(deltaTime, 0.0f, .25f);
    const float target = game.screen == Screen::Paused ? .24f : game.screen == Screen::Dialogue ? .42f : .86f;
    const float gain = impl_->musicVolume + std::clamp(target - impl_->musicVolume, -2.5f * dt, 2.5f * dt);
    if (gain != impl_->musicVolume) {
        impl_->musicVolume = gain;
        impl_->setBusGains();
    }
    impl_->advanceMusic(game, dt);
    for (float& cooldown : impl_->cooldowns) cooldown = std::max(0.0f, cooldown - dt);
    if (impl_->muted) return;
    for (const auto& event : game.events) {
        const auto [clip, cooldown] = cue(event.kind, game.signal.kind);
        if (clip == ClipCount || !impl_->clips[clip] || impl_->cooldowns[clip] > 0) continue;
        impl_->mixer->Play(*impl_->clips[clip], false, 1.0f, EffectsBus);
        impl_->cooldowns[clip] = cooldown;
    }
}

void Sound::toggleMute() {
    impl_->muted = !impl_->muted;
    if (impl_->mixer) impl_->setBusGains();
}

bool Sound::muted() const { return impl_->muted; }

}  // namespace neon
