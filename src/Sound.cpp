#include "Sound.hpp"
#include "CombatAudio.hpp"
#include "Music.hpp"
#include "MusicLoop.hpp"
#include "MusicTransition.hpp"

#include <Tsukino/Audio/AudioManager.hpp>
#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Audio/AudioAsset.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace neon {
namespace {

using Tsukino::Asset::AudioAsset;
using Tsukino::Audio::AudioBus;
constexpr AudioBus MusicBus = 1;
constexpr AudioBus EffectsBus = 2;
constexpr AudioBus WeaponBus = 3;
constexpr float DawnSirenGain = .58f;

using Clip = std::size_t;
enum EffectClip : Clip {
    LastTrack = music::TrackCount - 1,
#define DZR_EFFECT(id, name, mode) id,
#include "EffectBank.inc"
#undef DZR_EFFECT
    ClipCount
};
constexpr std::array<const char*, ClipCount> Files{
    "celtic-danmaku.flac",
    "stage-01.flac", "stage-02.flac", "stage-03.flac", "stage-04.flac", "stage-05.flac", "extra-observatory.flac",
    "boss-01.flac", "boss-02.flac", "boss-03.flac", "boss-04.flac", "boss-05.flac", "boss-observatory.flac",
    "ending-rollcall.flac", "ending-voices.flac", "ending-knocks.flac", "ending-first-train.flac",
#define DZR_EFFECT(id, name, mode) name ".wav",
#include "EffectBank.inc"
#undef DZR_EFFECT
};
static_assert(Pulse == music::TrackCount);
static_assert(std::ranges::all_of(Files, [](const char* file) { return file != nullptr; }));

bool isBossMusic(Clip clip) {
    return clip >= music::BossOldQuarter && clip <= music::BossObservatory;
}

enum class Priority { None, Weapon, Contact, Wing, EnemyVolley, WardenVolley, HeavyVolley, Graze, Destroy, Notice,
                      Resupply, LifeAward, MenuMove, MenuAction, Warning, Radio, Critical, Finale, Result };

using Takes = std::array<EffectClip,3>;

struct Effect {
    Clip clip{ClipCount};
    Priority priority{Priority::None};
    float volume{}, cooldown{}, quietTime{}, pan{};
    float depth{}, passSpeed{};
    int sector{};
    bool interceptor{};
    const Takes* takes{}; // Optional static bank. The first clip owns the cooldown.

    Clip cooldownKey() const {
        if (priority == Priority::Weapon) return Pulse;
        if (priority == Priority::MenuMove) return MenuStep;
        if (clip == ScoreDrop || clip == RainDrop) return PowerOverflow;
        // A deflection on the last protected tick must not mute the first
        // real hit. Keep each material rate-limited and the per-tick mix cap.
        if (priority == Priority::Contact && clip != ValveStrike && clip != ShieldDeflect)
            return ArmorRivet;
        return clip;
    }
};

struct GuardianSound {
    Clip warning, discharge;
};
// Only normal volleys rotate. Signature releases keep the same call
// on the same beat so the player can recognise the pattern by ear.
constexpr std::array<Takes,6> Cannons{{
    {BossSalvo,RailPiston,RailFlange}, {RavenWingbanks,WingTipshot,WingDownstroke},
    {RelayTransmit,MastPulse,MastTripole}, {TidePressure,SluicePump,SluiceRam},
    {CrownSalvo,CrownReed,CrownArch}, {MirrorSalvo,MirrorCrescent,MirrorPlane}
}};
constexpr std::array<Takes,6> Spinners{{
    {GateCrank,GateCam,GateReturn}, {WingSweep,WingBank,WingLoop},
    {MastWave,MastChannel,MastArc}, {SluiceEddy,SluiceWhorl,SluiceSiphon},
    {BossSpiral,CrownTurn,CrownOrbit}, {MirrorOrbit,MirrorPhase,MirrorEclipse}
}};
constexpr std::array<Takes,5> Batteries{{
    {RailRatchet,RailLever,RailTooth}, {WingFlap,WingQuill,WingShearshot},
    {MastFlash,MastCathode,MastAnode}, {SluiceTap,SluiceRecoil,SluiceKnuckle},
    {CrownClasp,CrownCatch,CrownClaw}
}};
constexpr Takes ObservatoryRail{RailDischarge,RailPiston,RailFlange};

Effect gunReport(const Takes& barrel, float volume, float cooldown) {
    return {.clip=barrel.front(), .priority=Priority::HeavyVolley,
            .volume=volume, .cooldown=cooldown, .takes=&barrel};
}

constexpr std::array<GuardianSound, 6> GuardianSounds{{
    {CrossingBell, Cannons[0][0]}, {WireTension, Cannons[1][0]}, {RelayTriplet, Cannons[2][0]},
    {ValveIntake, Cannons[3][0]}, {RegisterSeal, Cannons[4][0]}, {ReturnScan, Cannons[5][0]}
}};

struct WreckSound { Clip trip, rupture, core; };
constexpr std::array<WreckSound, 6> WreckSounds{{
    {ReactorTrip,RailRupture,RailCore}, {WingTrip,WingRupture,WingCore},
    {MastTrip,RelayRupture,RelayCore}, {SluiceTrip,SluiceRupture,SluiceCore},
    {CrownTrip,CrownRupture,CrownCore}, {MirrorTrip,ObservatoryRingFall,MirrorCore}
}};

GuardianSound guardianSound(const Event& event) {
    using enum BossSignature;
    if(isObservatoryArt(event.signature)) {
        SignaturePlan score{};
        score.kind=event.signature;
        switch(observatory::measure(score,event.beat).instrument) {
        case observatory::Wire: return {PracticeLock,RailDischarge};
        case observatory::Horizon: return {ReturnScan,FanCenter};
        case observatory::Parallax:
            return {isMidbossSignature(event.signature) ? ObservatoryFocus : RelayTriplet, RavenWingbanks};
        case observatory::Iris: return {RoseGlass,PressureReversal};
        case observatory::Gear: return {ObservatoryGear,BossSpiral};
        case observatory::Prism: return {CarrierBeat,FanWings};
        case observatory::Twin: return {ReturnScan,EchoLink3};
        }
    }
    switch (event.signature) {
    case Interference: return {CarrierBeat, event.beat == 0 ? RelayTransmit : EchoLink2};
    case Backscatter:  return {ReturnScan, event.beat == 0 ? EchoQuery : EchoLink1};
    case Spillway:     return {SpringHead, event.beat == 2 ? FanCenter : TidePressure};
    case Maelstrom:    return {VortexIntake, event.beat == 1 ? CurtainRelease : BossSpiral};
    case RoseWindow:   return {RoseGlass, event.beat == 0 ? EchoLink2 : EchoLink3};
    case Palimpsest:   return {TypeRegister, event.beat == 2 ? FanCenter : FanRack};
    case Doppler:      return {CarrierBeat, event.beat % 2 == 0 ? EchoLink1 : EchoLink3};
    case PhaseKey:     return {RelayTriplet, event.beat % 2 == 0 ? EchoQuery : RelayTransmit};
    case Siphon:       return {ValveIntake, event.beat == 0 ? PressureReversal : TidePressure};
    case Breakwater:   return {SpringHead, event.beat == 0 ? TidePressure : CurtainRelease};
    case Quire:        return {TypeRegister, event.beat % 2 == 0 ? FanWings : FanCenter};
    case Pendulum:     return {WireTension, event.beat % 2 == 0 ? FanWings : EchoLink2};
    case Oculus:       return {RoseGlass, event.beat == 0 ? EchoQuery : BossSpiral};
    case Rubric:       return {RegisterSeal, event.beat % 2 == 0 ? RailDischarge : FanRack};
    case Coda:         return {RoseGlass, event.beat == 0 ? FanRack : event.beat == 1 ? EchoLink2 : FanCenter};
    case ScissorDive:  return {WireTension, event.beat == 0 ? RavenWingbanks : FanWings};
    case ValveWake:    return {ValveIntake, event.beat == 0 ? PressureReversal : TidePressure};
    case GateLatch:    return {GateKnocks, event.beat == 0 ? BossSalvo : CurtainRelease};
    case RouteSwitch:  return {CrossingBell, event.beat % 2 == 0 ? FanRack : RailDischarge};
    case RavenSlip:    return {WireTension, event.beat == 0 ? FanWings : RavenWingbanks};
    case TicketPunch:  return {PracticeLock, event.beat == 0 ? ArmorSeam : FanCenter};
    case Perforation:  return {TypeRegister, event.beat == 0 ? FanRack : EnemyNeedle};
    case FareFold:     return {RegisterSeal, event.beat == 0 ? FanWings : BossSalvo};
    case Tightrope:    return {WireTension, event.beat == 0 ? EnemyNeedle : RavenWingbanks};
    case Slackline:    return {VortexIntake, event.beat == 0 ? SlacklineSnap : FanWings};
    case Counterweight:return {GateKnocks, event.beat == 0 ? FanCenter : PressureReversal};
    case ForkProngs:   return {RelayTriplet, event.beat == 0 ? EchoLink1 : EchoLink2};
    case BeatNote:     return {CarrierBeat, event.beat == 0 ? EchoQuery : RelayTransmit};
    case Overtone:     return {ReturnScan, event.beat == 0 ? EchoLink2 : EchoLink3};
    case Bobline:      return {SpringHead, event.beat == 0 ? EnemyRing : TidePressure};
    case Sounding:     return {ValveIntake, event.beat == 0 ? TidePressure : FanCenter};
    case Mooring:      return {WireTension, event.beat == 0 ? PressureReversal : CurtainRelease};
    case WaxDrip:      return {TypeRegister, event.beat == 0 ? ArmorSeam : EnemyFan};
    case Signet:       return {RegisterSeal, event.beat == 0 ? EchoQuery : FanCenter};
    case WickFlame:    return {VortexIntake, event.beat == 0 ? BossSpiral : FanWings};
    case BlockToken:   return {CrossingBell, event.beat == 0 ? GateKnocks : CarriageContactor};
    case WakeShadow:   return {WireTension, event.beat == 0 ? RavenWingbanks : FanWings};
    case RelayMute:    return {RelayTriplet, event.beat == 0 ? RelayTransmit : EchoQuery};
    case FloodLock:    return {ValveIntake, event.beat == 0 ? TidePressure : PressureReversal};
    case CarbonCopy:   return {TypeRegister, event.beat == 2 ? RegisterSeal : FanRack};
    default:           return GuardianSounds[event.value-1];
    }
}

Effect armorContact(EnemyKind target) {
    switch (target) {
    case EnemyKind::Scout:
    case EnemyKind::Lancer:  return {ArmorRivet, Priority::Contact, .66f, .115f};
    case EnemyKind::Relay:   return {ArmorPlate, Priority::Contact, .71f, .15f};
    case EnemyKind::Warden:  return {ArmorPlate, Priority::Contact, .73f, .17f};
    case EnemyKind::Midboss: return {ArmorBoss, Priority::Contact, .74f, .165f};
    case EnemyKind::Boss:    return {ArmorBoss, Priority::Contact, .82f, .215f};
    }
    return {};
}

Effect enemyVolley(const Event& event) {
    using enum Priority;
    const int bossSector = event.value;
    switch (event.enemyAttack) {
    case EnemyAttack::Needle:     return {EnemyNeedle, EnemyVolley, .54f, .18f};
    case EnemyAttack::Fan:        return {EnemyFan, EnemyVolley, .61f, .22f};
    case EnemyAttack::Ring:       return {EnemyRing, EnemyVolley, .64f, .26f};
    case EnemyAttack::WardenSalvo: return {WardenTurret, WardenVolley, .68f, .28f};
    case EnemyAttack::Signature:
        if (bossSector < 1 || bossSector > static_cast<int>(GuardianSounds.size())) return {};
        if(event.signature==BossSignature::BinaryStar) return {EchoLink3,HeavyVolley,.61f,.07f};
        return {guardianSound(event).discharge, HeavyVolley, .76f, .11f};
    case EnemyAttack::BossSalvo:
        if (bossSector < 1 || bossSector > int(Cannons.size())) return {};
        if (bossSector == ExtraSector)
            return gunReport(event.impactTarget==EnemyKind::Midboss ? ObservatoryRail : Cannons.back(), .64f, .08f);
        return gunReport(Cannons[bossSector-1], .71f, .25f);
    case EnemyAttack::BossSpiral:
        if (bossSector < 1 || bossSector > int(Spinners.size())) return {};
        return gunReport(Spinners[bossSector-1], .73f, .29f);
    case EnemyAttack::Curtain:    return {CurtainRelease, HeavyVolley, .76f, .33f};
    }
    return {};
}

Clip bombLaunch(Pilot pilot) {
    switch (pilot) {
    case Pilot::Nagi:   return PilotRail;
    case Pilot::Kohaku: return PilotRack;
    case Pilot::Shion:  return PilotEcho;
    }
    return PilotRail;
}

Clip escapeVent(Pilot pilot) {
    switch (pilot) {
    case Pilot::Nagi:   return RescueRail;
    case Pilot::Kohaku: return RescueRack;
    case Pilot::Shion:  return RescueEcho;
    }
    return RescueRail;
}

Clip panelStep(const Game& game) {
    if (game.options.open) return GaugeStep;
    if (game.onRadio() && game.radio.history) return RadioKey;
    switch (game.screen) {
    case Screen::PilotSelect: return PilotStep;
    case Screen::DifficultySelect: return GaugeStep;
    case Screen::PracticeSelect:
    case Screen::TechniqueSelect: return BoardStep;
    case Screen::ListeningRoom: return TapeStep;
    default: return MenuStep;
    }
}

Effect cue(const Event& event, SignalKind signal, Pilot pilot = Pilot::Nagi, bool focused = false) {
    using enum Priority;
    switch (event.kind) {
    case EventKind::MenuMove: return {MenuStep, MenuMove, .84f, .075f};
    case EventKind::MenuConfirm: return {MenuConfirm, MenuAction, .82f, .095f};
    case EventKind::MenuBack: return {MenuBack, MenuAction, .76f, .095f};
    case EventKind::DialogueAdvance: return {RadioKey, MenuMove, event.value ? .50f : .38f, .075f};
    case EventKind::DawnSiren: return {DawnSiren, Radio, DawnSirenGain, 0.f};
    case EventKind::Start:
    case EventKind::SectorChange: return {Signal, Radio, .90f, .15f, .18f};
    case EventKind::SignalAcquired:
        return {signal == SignalKind::Sluice ? GateKnocks : CarriageReceiver, Radio, .94f, .15f, .38f};
    case EventKind::WingVolley:
        // The wing has a separate sound, independent of focus and barrel cadence.
        return {pilot==Pilot::Kohaku?FlankWing:pilot==Pilot::Shion?TraceWing:ArcWing, Wing, .74f, .12f};
    case EventKind::PlayerShot:
        if (pilot == Pilot::Kohaku) return {focused ? FanFocused : FanDischarge, Weapon, .60f, .11f};
        if (pilot == Pilot::Shion) return {focused ? SeekerFocused : SeekerCarrier, Weapon, .65f, .09f};
        return {focused ? PulseFocused : Pulse, Weapon, .62f, .077f};
    case EventKind::EnemyShot: return enemyVolley(event);
    case EventKind::StellarShot:
        // Cool rings carry a short echo. The amber fan answers with a dry
        // attack so both muzzles remain distinct over the boss music.
        return {event.value ? EnemyNeedle : EchoLink3, HeavyVolley, event.value ? .50f : .53f, .07f};
    case EventKind::BatteryShot: {
        // The answering mounts have shorter attacks than the main cannons.
        // Keep their rhythm audible under the next lock and the player's fire.
        if(event.value<1 || event.value>int(Batteries.size())) return {};
        return gunReport(Batteries[event.value-1], .54f, .095f);
    }
    case EventKind::CounterShot: {
        constexpr std::array replies{GateKnocks,SlacklineSnap,EchoLink2,PressureReversal,RegisterSeal,ObservatoryGear};
        if(event.value<1 || event.value>int(replies.size())) return {};
        return {replies[event.value-1], HeavyVolley, .57f, .10f};
    }
    case EventKind::InkRelease: return {ArmorSeam, HeavyVolley, .58f, .10f};
    case EventKind::ValveOpen: return {ValveUnlock, Notice, .86f, .18f, .10f};
    case EventKind::ValveHit: return {ValveStrike, Contact, .89f, .14f};
    case EventKind::PowerCollected: return {PowerCoupler, Notice, .89f, .10f, .12f};
    case EventKind::PowerMaxBonus: return {PowerOverflow, Graze, .82f, .10f};
    case EventKind::BombCollected: return {BombReload, Resupply, .77f, .18f, .08f};
    case EventKind::ScoreCollected: return {ScoreDrop, Graze, .56f, .14f};
    case EventKind::RainCollected: return {RainDrop, Graze, .64f, .18f};
    case EventKind::LifeExtended: return {LifeChime, LifeAward, .82f, .35f, .12f};
    case EventKind::ShotImpact: return armorContact(event.impactTarget);
    case EventKind::ShieldDeflect: return {ShieldDeflect, Contact, .62f, .32f};
    case EventKind::Graze: return {NearMiss, Graze, .76f, .17f};
    case EventKind::Destroy:
        // Reserve the bright cutoff for the early interception bonus.
        if(event.droneBreak && event.value==400) return {RelayCutoff, Destroy, .67f, .11f};
        if(event.droneBreak) return {DroneBreakClip, Destroy, .76f, .15f};
        if(event.impactTarget==EnemyKind::Warden || event.impactTarget==EnemyKind::Relay)
            return {HeavyBreak, Destroy, .84f, .21f};
        return {Shatter, Destroy, .78f, .12f};
    case EventKind::LinkStep:
        if (event.value == 3 || event.value == 6 || event.value == 9)
            return {EchoLink1 + Clip(event.value / 3 - 1), Destroy, .58f, .16f};
        return {};
    case EventKind::LinkBridge:
    case EventKind::RelaySpark: return {}; // The graze and cut already have a voice.
    case EventKind::RelayReturn: return {EchoLink1, Wing, .44f, .14f};
    case EventKind::RelayCut: return {event.boostedCut?EchoLink3:RelayCutoff, Notice, .80f, .11f};
    case EventKind::TicketStamped:
        return {Clip(EchoLink1+std::clamp(event.value-1,0,2)), Notice, .72f, .12f};
    case EventKind::ExpressSplit: return {event.value==3?Decoded:CarriageReceiver, Radio, .78f, .24f, .20f};
    case EventKind::CleanDrill:
        if(event.value==TechniqueTake::CleanGoal) return {Decoded, Notice, .72f, .20f};
        return {Clip(EchoLink1+(event.value==2?1:0)), Notice, .58f, .18f};
    case EventKind::PhaseDecoded: return {Decoded, Notice, .86f, .20f};
    case EventKind::TechniqueShift: return {ArmorSeam, Notice, .70f, .10f};
    case EventKind::WingArmed:
        // Up to ten the scoring tier already sounds on this frame.
        if(event.value>10) return {Slipstream4, Notice, .78f, .30f, .12f};
        return {};
    case EventKind::GrazeTier:
        return {Clip(Slipstream2 + std::clamp(event.value, 2, 4) - 2), Notice, .96f, .30f, .15f};
    case EventKind::CurtainWarning: return {CurtainCoils, Warning, .92f, .42f, .28f};
    case EventKind::SignaturePreview:
        return {EchoLink1 + Clip(std::clamp(event.beat,0,2)), Warning, .68f, .08f, .055f};
    case EventKind::InstrumentOpening:
        switch(event.signature) {
        case BossSignature::Interference: return {RelayCutoff,Notice,.68f,.10f};
        case BossSignature::ForkProngs: return {EchoQuery,Notice,.56f,.10f};
        case BossSignature::Overtone: return {EchoLink3,Notice,.54f,.10f};
        case BossSignature::Bobline: return {PressureReversal,Notice,.57f,.10f};
        case BossSignature::Mooring: return {SlacklineSnap,Notice,.65f,.10f};
        default: return {};
        }
    case EventKind::ObservatoryLock:
    case EventKind::SignatureWarning: {
        if (event.value < 1 || event.value > static_cast<int>(GuardianSounds.size())) return {};
        if(event.kind==EventKind::ObservatoryLock && event.signature==BossSignature::None && event.value==ExtraSector)
            return {event.impactTarget==EnemyKind::Midboss ? ObservatoryFocus : ObservatoryGear, Warning, .77f, .19f, .09f};
        const auto clip = guardianSound(event).warning;
        // Only the two physical instruments have a fresh audible lock on each marked opening.
        if (event.kind == EventKind::ObservatoryLock && clip != ObservatoryFocus && clip != ObservatoryGear) return {};
        return {clip, Warning, .94f, .28f, .16f};
    }
    case EventKind::BombAudition: {
        // Use the flight recordings at a much lower level. Never duck the
        // music or reserve the live contact channel for a hangar preview.
        Effect sound=cue({event.value<0?EventKind::Bomb:EventKind::BombStrike,{},event.value},signal,pilot);
        sound.volume*=.39f;
        sound.priority=Notice;
        sound.cooldown=0.f;
        sound.quietTime=0.f;
        return sound;
    }
    case EventKind::Bomb:
    case EventKind::Deathbomb: return {bombLaunch(pilot), Critical, .92f, 0.f, .30f};
    case EventKind::BombStrike:
        if (pilot == Pilot::Kohaku) return {PilotCenter + Clip(audio::bombBeat(event)), Notice, .74f, .05f, .075f};
        if (pilot == Pilot::Shion) return {PilotLink1 + Clip(audio::bombBeat(event)), Notice, .79f, .05f, .075f};
        return {}; // The rail discharges and hits on the same tick.
    case EventKind::CriticalContact: return {CanopyStrike, Critical, .94f, .10f, .15f};
    case EventKind::PlayerHit: return {Breach, Critical, .96f, .19f, .28f};
    case EventKind::MidbossDown: return {Disengage, Finale, .82f, .24f, .14f};
    case EventKind::ViaductPowerRestored: return {CarriageContactor, Notice, .80f, .20f};
    case EventKind::BossDown:
    case EventKind::BossRupture:
    case EventKind::BossCoreBurst: {
        const auto rig = event.value>=1 && event.value<=int(WreckSounds.size()) ?
                         WreckSounds[event.value-1] : WreckSound{ReactorTrip,HullRupture,Overload};
        if(event.kind==EventKind::BossDown) return {rig.trip, Finale, .89f, .20f, .26f};
        if(event.kind==EventKind::BossRupture) return {rig.rupture, Finale, .90f, .26f, .23f};
        return {rig.core, Finale, .96f, .28f, .42f};
    }
    case EventKind::BossPhase:
        if(event.impactTarget==EnemyKind::Midboss) return {ArmorPlate, Warning, .83f, .18f, .14f};
        return {Redline, Warning, .93f, .22f, .25f};
    case EventKind::Pause: return {Hold, Radio, .90f, .12f, .12f};
    case EventKind::Resume: return {Resume, Radio, .90f, .12f, .12f};
    case EventKind::PracticeReturn: return {}; // ReentryBeat or Resume follows on the same tick.
    case EventKind::ReentryBeat: {
        constexpr std::array pulses{ClockHigh,ClockMid,ClockLow};
        const int count = std::clamp(event.value,1,3);
        return {pulses[count-1], MenuMove, .41f + .055f*(3-count), .075f};
    }
    case EventKind::Victory: return {Transmission, Result, .94f, .5f, .38f};
    case EventKind::GameOver: return {Blackout, Result, .96f, .5f, .34f};
    case EventKind::PracticeClear: return {PracticeLock, Result, .95f, .5f, .25f};
    }
    return {};
}

}  // namespace

struct Sound::Impl {
    Tsukino::Audio::AudioManager* mixer{};
    std::array<std::shared_ptr<AudioAsset>, ClipCount> clips{};
    std::array<std::optional<music::LoopPoints>, Pulse> musicLoops{};
    music::Transition score;
    std::array<double,music::TrackCount> played{};
    std::array<bool, music::TrackCount> musicQueued{};
    std::array<float, ClipCount> cooldowns{};
    audio::ImpactEnvelope impact;
    float musicVolume{.86f};
    static constexpr float WeaponLevel = .87f;
    float quietTime{}, grazeQuietTime{}, enemyVolleyCooldown{}, weaponVolume{WeaponLevel};
    bool ducking() const { return quietTime>0.f || grazeQuietTime>0.f; }
    float engineLevel{}, wakeLevel{}, previousDepth{}, returnSpeed{};
    float sirenGain{};
    int musicLevel{10}, effectsLevel{10};
    music::Track lastTape{music::CelticDanmaku};
    Clip lastKey{MenuStep};
    audio::GunCycle barrels;
    std::array<audio::Alternates,ClipCount> rotations{};
    bool muted{};

    void setBusGains() const {
        const float music = muted ? 0.f : musicLevel / 10.f;
        const float effects = muted ? 0.f : effectsLevel / 10.f;
        mixer->SetBusVolume(MusicBus, musicVolume * music);
        mixer->SetBusVolume(EffectsBus, .89f * effects);
        mixer->SetBusVolume(WeaponBus, weaponVolume * effects);
    }

    Clip weaponTake(Clip gun) {
        const auto stroke = barrels.fire(gun);
        switch(gun) {
        case Pulse: return std::array{Pulse,PulseJack,PulseRecoil,PulseBolt,PulseVent}[stroke];
        case PulseFocused: return std::array{PulseFocused,PulseFocusedTap,PulseFocusedGuide,PulseFocusedArc,PulseFocusedDrive}[stroke];
        case FanDischarge: return std::array{FanDischarge,FanDischargePort,FanDischargeStarboard,FanDischargeBreech,FanDischargeShell}[stroke];
        case FanFocused: return std::array{FanFocused,FanFocusedFeed,FanFocusedPiston,FanFocusedRam,FanFocusedLatch}[stroke];
        case SeekerCarrier: return std::array{SeekerCarrier,SeekerCarrierCall,SeekerCarrierAnswer,SeekerCarrierBend,SeekerCarrierOrbit}[stroke];
        case SeekerFocused: return std::array{SeekerFocused,SeekerFocusedPing,SeekerFocusedBeam,SeekerFocusedTrace,SeekerFocusedSpark}[stroke];
        default: return gun;
        }
    }

    Clip detailTake(const Effect& effect) {
        const auto clip=effect.clip;
        const auto pick = [&](const Takes& layers) {
            return layers[rotations[clip].next()];
        };
        if (effect.takes) return pick(*effect.takes);
        if (effect.priority == Priority::Weapon) return weaponTake(clip);
        if (clip == ScoreDrop) return pick({ScoreDrop,ScoreNotch,ScoreTick});
        if (clip == RainDrop) return pick({RainDrop,RainBead,RainRipple});
        // Leave the hangar preview on the opening take. Only the last
        // live strike can touch a long tail, including a single-target link.
        if (effect.quietTime > 0.f) {
            switch(clip) {
            case CanopyStrike: return pick({CanopyStrike,CanopySplit,CanopyPing});
            case PilotRail: return pick({PilotRail,RailSplit,RailVapour});
            case PilotWings: return pick({PilotWings,WingsChase,WingsFlank});
            case PilotLink3: return pick({PilotLink3,EchoFold,EchoCascade});
            }
        }
        if (effect.priority == Priority::EnemyVolley) {
            // Restrict this to road formations. A signature might use the
            // same opening sample to teach the order of a later barrage.
            switch(clip) {
            case EnemyNeedle: return pick({EnemyNeedle,NeedleGlint,NeedleSting});
            case EnemyFan: return pick({EnemyFan,FanClamp,FanHiss});
            case EnemyRing: return pick({EnemyRing,RingWash,RingGlow});
            }
        }
        if (effect.priority == Priority::Contact) {
            switch(clip) {
            case ArmorRivet: return pick({ArmorRivet,ArmorSeam,RivetStrip});
            case ArmorPlate: return pick({ArmorPlate,PlateDuct,PlateSpall});
            case ShieldDeflect: return pick({ShieldDeflect,ShieldSkip,ShieldFlare});
            case ArmorBoss: {
                constexpr std::array<std::array<EffectClip,3>,6> skins{{
                    {ArmorBoss,RailAxle,RailBrake}, {WingSpar,WingTip,WingShear},
                    {MastCoil,MastFork,MastLens}, {SluicePipe,SluiceGate,SluiceVent},
                    {CrownBell,CrownRib,CrownSeal}, {MirrorLip,MirrorFacet,MirrorFrost}
                }};
                if (effect.sector >= 1 && effect.sector <= int(skins.size())) return pick(skins[effect.sector-1]);
                break;
            }
            }
        }
        if (effect.priority == Priority::Destroy) {
            switch(clip) {
            case Shatter: return pick({Shatter,ShatterSplit,ShatterFall});
            case HeavyBreak: return pick({HeavyBreak,HeavyVent,HeavyFold});
            case DroneBreakClip: return pick({DroneBreakClip,DroneShell,DroneSplit});
            }
        }
        if (clip == NearMiss) {
            using enum audio::Pass;
            switch(audio::passing(effect.pan,effect.passSpeed)) {
            case Centre: return NearMiss;
            case Left: return RushLeft;
            case Right: return RushRight;
            case Overhead: return RushClose;
            case FastLeft: return CrackLeft;
            case FastRight: return CrackRight;
            }
        }
        return clip;
    }

    void play(const Effect& effect, float gain = 1.f) {
        const auto clip = effect.clip;
        if (!clips[clip] || !mixer->IsPrepared(*clips[clip])) return;
        if ((effect.priority == Priority::MenuAction || clip == Signal) && clips[lastKey] &&
            mixer->IsPlaying(*clips[lastKey]))
            mixer->Stop(*clips[lastKey]);
        if (effect.priority == Priority::MenuMove) lastKey = clip;
        // The wing answer has already passed the foreground gate. Keep
        // it at its normal level when the main guns duck behind a charge.
        const auto bus = effect.priority < Priority::Notice && effect.priority != Priority::Wing
                       ? WeaponBus : EffectsBus;
        // The actual take can vary. Keep logical cooldowns, bus ownership
        // and warning holds independent of which recording was available.
        const auto edit = detailTake(effect);
        const auto take = edit != clip && clips[edit] && mixer->IsPrepared(*clips[edit]) ? edit : clip;
        float pan=effect.pan, pitch=1.f;
        if (clip == NearMiss) {
            // The travel is already in the stereo edit. Retain just the
            // last bit of balance from the precise contact normal.
            if (take != clip) pan *= .4f;
            pitch = std::lerp(.90f,1.13f,std::clamp(effect.passSpeed/555.f,0.f,1.f));
        } else if (effect.priority==Priority::Contact || effect.priority==Priority::Destroy) {
            gain *= std::lerp(1.07f,.80f,effect.depth);
            pitch = std::lerp(1.025f,.95f,effect.depth) * (effect.interceptor ? 1.115f : 1.f);
        } else if (effect.priority>=Priority::EnemyVolley && effect.priority<=Priority::HeavyVolley) {
            // A close bank is forward of the main guns. A warning never
            // moves with its muzzle or inherits this distance attenuation.
            gain *= std::lerp(1.18f,.94f,effect.depth);
            pitch = std::lerp(1.045f,.985f,effect.depth) * (effect.interceptor ? 1.09f : 1.f);
        }
        mixer->Play(*clips[take], false, gain * effect.volume, bus, {}, pan, pitch);
        if (effect.priority == Priority::Finale || effect.priority == Priority::Critical)
            impact.trigger(effect.quietTime * 1.42f, clip == CanopyStrike ? .68f : 1.f);
        else if (effect.quietTime > 0.f && ((clip >= PilotCenter && clip <= PilotWings) ||
                                           (clip >= PilotLink1 && clip <= PilotLink3)))
            impact.trigger(.24f, .84f);
        if (effect.priority != Priority::Radio && clip != DawnSiren) impact.foreground();
        if (clip == DawnSiren) sirenGain = gain * effect.volume;
        cooldowns[effect.cooldownKey()] = effect.cooldown;
        if (effect.priority == Priority::MenuAction)
            cooldowns[MenuStep] = std::max(cooldowns[MenuStep], .075f);
        if (effect.priority >= Priority::EnemyVolley && effect.priority <= Priority::HeavyVolley)
            enemyVolleyCooldown = .12f;
    }

    // Give the same key a different mechanical response on the receiver,
    // tape deck and switchboard. These borrowed recordings also carry
    // combat information, so never restart one or consume its cooldown.
    void pressSwitch(const Game& game,Effect key) {
        Clip click=CarriageContactor;
        float gain=.44f;
        key.volume=.62f;
        if(game.screen==Screen::ListeningRoom && game.listening.playing!=lastTape) {
            click=ObservatoryGear;
            gain=.23f;
            key.volume=.43f;
        } else if(game.onRadio() && game.radio.history) {
            click=CarriageReceiver;
            gain=.17f;
            key.volume=.39f;
        } else if(game.options.open || game.screen==Screen::PilotSelect) {
            click=ValveUnlock;
            gain=.35f;
        }
        play(key);
        const auto& sample=clips[click];
        if(sample && cooldowns[click]<=0.f && mixer->IsPrepared(*sample) && !mixer->IsPlaying(*sample))
            mixer->Play(*sample,false,gain,EffectsBus);
    }

    void advanceEffects(const Game& game, float dt) {
        // Reading at the normal pace lets the distant siren die away in its own recording.
        // Pull it out over 200 ms if the pilot skips straight to the sortie.
        if (sirenGain > 0.f && !(game.extra && game.screen == Screen::Prologue)) {
            sirenGain = std::max(0.f, sirenGain - DawnSirenGain * dt / .20f);
            mixer->SetVolume(*clips[DawnSiren], sirenGain);
        }
        quietTime = std::max(0.f, quietTime - dt);
        impact.advance(dt);
        barrels.advance(dt);
        grazeQuietTime = std::max(0.f, grazeQuietTime - dt);
        enemyVolleyCooldown = std::max(0.f, enemyVolleyCooldown - dt);
        for (float& cooldown : cooldowns) cooldown = std::max(0.f, cooldown - dt);
        if (muted || effectsLevel == 0) return;

        // These two voices are chosen from the entire tick, independent of collision iteration order.
        Effect first, second;
        const auto consider = [&](const Effect& effect) {
            // A shower of mixed pickups still takes only one slot.
            if (effect.cooldownKey() == first.cooldownKey() || effect.cooldownKey() == second.cooldownKey()) return;
            if (effect.priority > first.priority) {
                second = first;
                first = effect;
            } else if (effect.priority > second.priority) {
                second = effect;
            }
        };
        Effect volley, contact;
        EnemyAttack strongest = EnemyAttack::Needle;
        for (const auto& event : game.events) {
            // The first sight of the boss is underscored by the passing ship.
            // Keep the alarm and its music duck for actual changes of attack.
            if (event.kind == EventKind::BossPhase && game.bossIntro.active()) continue;
            // A shot later in this tick can break the bar and cancel the announced attack.
            if ((event.kind == EventKind::SignatureWarning || event.kind == EventKind::SignaturePreview ||
                 event.kind == EventKind::ObservatoryLock || event.kind == EventKind::InstrumentOpening ||
                 event.kind == EventKind::CurtainWarning ||
                 event.kind == EventKind::InkRelease || event.kind == EventKind::ValveOpen) &&
                (game.phaseBreak > 0.f || game.finale > 0.f)) continue;
            auto effect = cue(event, game.signal.kind, game.pilot, game.player.focused);
            if (event.kind == EventKind::MenuMove) effect.clip = panelStep(game);
            if (effect.clip == ClipCount || !clips[effect.clip]) continue;
            if (effect.cooldown > 0.f && cooldowns[effect.cooldownKey()] > 0.f) continue;
            effect.pan = audio::pan(event, game.fieldWidth, game.pilot);
            effect.sector = game.sector;
            effect.interceptor = event.impactTarget==EnemyKind::Midboss;
            effect.passSpeed = event.passSpeed;
            if (effect.priority==Priority::Contact || effect.priority==Priority::Destroy ||
                (effect.priority>=Priority::EnemyVolley && effect.priority<=Priority::HeavyVolley))
                effect.depth = audio::depth(event.pos,game.player.pos);
            if (event.kind == EventKind::EnemyShot || event.kind==EventKind::BatteryShot ||
                event.kind==EventKind::CounterShot || event.kind==EventKind::StellarShot) {
                // The Warden cuts through ordinary fire. Guardians and gate releases still take precedence.
                if (effect.priority == Priority::EnemyVolley && enemyVolleyCooldown > 0.f) continue;
                if (effect.priority > volley.priority || (effect.priority == volley.priority && event.enemyAttack > strongest)) {
                    volley = effect;
                    strongest = event.enemyAttack;
                }
            } else if (effect.priority == Priority::Contact) {
                // A fan can hit several hulls at once. Keep only the loudest material.
                if (effect.volume > contact.volume) contact = effect;
            } else {
                consider(effect);
                if (event.kind == EventKind::Deathbomb) {
                    const auto vent = escapeVent(game.pilot);
                    if (clips[vent] && cooldowns[vent] == 0.f)
                        consider({vent, Priority::Critical, .55f, .16f, .36f});
                }
            }
        }
        consider(volley);
        consider(contact);
        if(first.clip==MenuConfirm && second.clip==ClipCount && game.screen!=Screen::Playing) {
            pressSwitch(game,first);
            return;
        }
        // Layer the metal only in a spare voice. The warning, graze and
        // enemy volley channels keep their place in a busy interception.
        if(first.clip==RelayCutoff && first.priority==Priority::Destroy && second.clip==ClipCount &&
           clips[Shatter] && cooldowns[Shatter]==0.f)
            consider({Shatter,Priority::Destroy,.56f,.11f,0.f,first.pan,first.depth});
        // A pilot can answer the charge as early as the next tick. Let
        // that response through the graze cue at its regular level,
        // while warnings, damage and other foreground holds still win.
        const bool grazeCue=first.clip>=Slipstream2 && first.clip<=Slipstream4;
        auto& hold=grazeCue?grazeQuietTime:quietTime;
        hold=std::max(hold,first.quietTime);
        for (const auto& effect : {first, second}) {
            if (effect.clip == ClipCount) continue;
            const bool detail = effect.priority < Priority::Notice;
            const bool wing=effect.priority==Priority::Wing;
            if(detail && (quietTime>0.f || (!wing && grazeQuietTime>0.f))) continue;
            // Leave a hit or bomb audible underneath a simultaneous end-of-round cue.
            const bool finalImpact = effect.clip != first.clip && first.priority == Priority::Result &&
                                     effect.priority >= Priority::Critical;
            const bool rescueLayer = effect.clip == escapeVent(game.pilot) && first.clip == bombLaunch(game.pilot);
            const bool phaseChord = effect.clip == Decoded && (first.clip == Redline ||
                std::ranges::any_of(WreckSounds,[&](WreckSound rig) { return rig.trip == first.clip; }));
            if (effect.clip != first.clip && first.priority >= Priority::Notice && !finalImpact && !rescueLayer && !phaseChord && !(wing && grazeCue)) continue;
            const bool backgroundHit = effect.priority == Priority::Contact && first.priority >= Priority::EnemyVolley;
            play(effect, finalImpact ? .72f : backgroundHit ? .62f : 1.f);
        }
    }

    void followLoop(Clip clip, float& level, float target, float attack, float release, float dt) {
        if ((level == 0.f && target == 0.f) || !clips[clip]) return;
        const float response = -std::expm1(-dt / (target > level ? attack : release));
        float next = level + (target - level) * response;
        if (next < .001f && target < .001f) next = 0.f;
        if (next == level) return;
        const auto& voice = *clips[clip];
        if (next == 0.f) {
            mixer->Stop(voice);
        } else if (level == 0.f) {
            if (!mixer->IsPrepared(voice)) return;
            mixer->Play(voice, true, next, EffectsBus);
            if (!mixer->IsPlaying(voice)) return;
        } else {
            mixer->SetVolume(voice, next);
        }
        level = next;
    }

    void advanceFlyby(const Game& game, float dt) {
        const auto& flight=game.bossIntro;
        const float depth=flight.cameraBlend();
        const float airspeed=std::max(flight.thrust(), game.transitThrust());
        const bool inFlight=game.screen==Screen::Playing || (game.screen==Screen::Dialogue && !game.epilogue);
        const bool audible = inFlight && !muted && effectsLevel > 0;
        if (airspeed==0.f && depth==0.f && previousDepth==0.f && engineLevel==0.f && wakeLevel==0.f) {
            returnSpeed = 0.f;
            return;
        }
        const float pullAway = dt > 0.f ? std::clamp((previousDepth - depth) * .82f / dt, 0.f, 1.f) : 0.f;
        previousDepth = depth;
        if (audible) returnSpeed += (pullAway - returnSpeed) * -std::expm1(-11.f * dt);
        else returnSpeed = 0.f;
        // Motor load follows the ship's real travel, including a skipped
        // approach. Only its proximity and the departing wake follow the lens.
        const float turbine=airspeed*std::lerp(.25f,.76f,airspeed)*std::lerp(.75f,1.f,depth);
        followLoop(FlybyDraft, engineLevel, audible ? turbine : 0.f,
                   .085f, audible ? .14f : .045f, dt);
        const float wake=airspeed*airspeed*(.30f+.22f*returnSpeed*(.66f+.34f*depth));
        followLoop(CanopyWake, wakeLevel, audible ? wake : 0.f,
                   .13f, audible ? .14f * (1.f + depth) : .045f, dt);
    }

    void queueMusic(music::Track track) {
        if (!musicQueued[track] && clips[track]) {
            musicQueued[track] = true;
            mixer->Prepare(*clips[track]);
        }
    }

    music::Readout advanceMusic(const Game& game, float dt) {
        const auto desired = music::selectedTrack(game);
        if (game.extra) queueMusic(music::Observatory);
        // Direct practice skips the usual approach. Start preparing the
        // chosen stream in the hangar, keeping the title track audible.
        if (game.screen==Screen::PilotSelect && game.practice && game.practicePlan.direct()) {
            if (!game.practicePlan.interceptor()) queueMusic(music::BossTracks.at(game.practiceSector-1));
            else if (game.practiceSector==ExtraSector) queueMusic(music::BossRelay);
        }
        if (game.screen==Screen::ListeningRoom || isBossMusic(desired)) {
            queueMusic(desired);
        } else if (desired >= music::OldQuarter && desired <= music::Observatory) {
            // Warm the upcoming encounter during the approach, before the final click.
            queueMusic(game.extra && !game.midbossCleared() ? music::BossRelay : music::BossTracks.at(game.sector-1));
        }
        const auto ready = [&](Clip clip) { return clips[clip] && mixer->IsPrepared(*clips[clip]); };
        auto next = desired;
        if (!ready(desired)) {
            const auto existing = score.strongest();
            if (clips[desired] && existing != music::TrackCount) {
                // A real destination is still preparing. Keep the audible
                // score until it can start, without introducing a fallback.
                next = existing;
            } else if (isBossMusic(desired) && ready(music::StageTracks.at(game.sector-1))) {
                next = music::StageTracks.at(game.sector-1);
            } else {
                next = existing != music::TrackCount ? existing : music::CelticDanmaku;
                if (!ready(next)) return {};
            }
        }
        if (score.needsStart(next)) {
            if (const auto& loop = musicLoops[next])
                mixer->Play(*clips[next], true, 0.0f, MusicBus, {loop->begin, loop->end, loop->sampleRate});
            else
                mixer->Play(*clips[next], true, 0.0f, MusicBus);
            if (!mixer->IsPlaying(*clips[next])) return {};
            played[next]=0.;
            Tsukino::Core::Log::Info("Music: " + Tsukino::Core::Path(clips[next]->filePath).filename());
        }
        const auto before = score.voices;
        const auto previousTrim=score.headroom();
        score.advance(next, dt);
        const auto trim=score.headroom();
        music::Readout reading;
        for (std::size_t i = 0; i < before.size(); ++i) {
            const auto& voice = score.voices[i];
            if (voice.track == music::TrackCount) {
                if (before[i].track != music::TrackCount) mixer->Stop(*clips[before[i].track]);
                continue;
            }
            if (voice.position != before[i].position || previousTrim!=trim)
                mixer->SetVolume(*clips[voice.track], voice.gain()*trim);
            // The transport follows the two live streams, not the cursor.
            // Keep counting an outgoing voice during a rapid A-B-A switch.
            auto& age=played[voice.track];
            age+=dt;
            double end=0.;
            if(const auto& loop=musicLoops[voice.track]) {
                end=double(loop->end)/loop->sampleRate;
                const double intro=double(loop->begin)/loop->sampleRate;
                if(age>=end) age=intro+std::fmod(age-intro,end-intro);
            }
            if(voice.track==desired) reading={desired,age,end};
        }
        return reading;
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
        if (i < music::TrackCount && !Tsukino::IO::FileSystem::Exists(path)) continue;
        const auto handle = context.assetManager->Load(path);
        impl_->clips[i] = std::dynamic_pointer_cast<AudioAsset>(context.assetManager->Get(handle));
        if (i < music::TrackCount && impl_->clips[i] && path.extension() == ".flac")
            impl_->musicLoops[i] = music::readLoopPoints(Tsukino::IO::FileSystem::ReadBinaryHead(path, music::LoopHeaderBytes));
        if (impl_->clips[i] && i != music::Observatory && !isBossMusic(i)) impl_->mixer->Prepare(*impl_->clips[i]);
    }
    impl_->setBusGains();
}

Sound::~Sound() {
    if (impl_->mixer) {
        for (const auto& clip : impl_->clips)
            if (clip) impl_->mixer->Stop(*clip);
    }
}

bool Sound::playingScore(const Game& game) const {
    const auto& track = impl_->clips[music::selectedTrack(game)];
    return impl_->mixer && track && impl_->mixer->IsPlaying(*track);
}

bool Sound::effectsReady() const {
    if (!impl_->mixer) return false;
    for (Clip i = Pulse; i < ClipCount; ++i) {
        const auto& clip = impl_->clips[i];
        if (!clip || !impl_->mixer->IsPrepared(*clip)) return false;
    }
    return true;
}

music::Readout Sound::update(const Game& game, float deltaTime) {
    if (!impl_->mixer) return {};
    const float dt = std::clamp(deltaTime, 0.0f, .25f);
    impl_->advanceEffects(game, dt);
    impl_->lastTape=game.screen==Screen::ListeningRoom?game.listening.playing:music::CelticDanmaku;
    impl_->advanceFlyby(game, dt);
    float target = .86f;
    if (game.screen == Screen::Paused) target = .24f;
    else if (game.screen == Screen::Dialogue || game.screen == Screen::Prologue) target = .42f;
    else if (game.screen == Screen::PracticeClear) target = .68f;
    else if (game.screen == Screen::Playing) target = impl_->impact.target(impl_->ducking(), impl_->effectsLevel);
    else if (game.screen == Screen::Title || game.screen == Screen::PilotSelect ||
             game.screen == Screen::PracticeSelect || game.screen == Screen::TechniqueSelect ||
             game.screen == Screen::DifficultySelect)
        target -= .20f * impl_->impact.activity(impl_->effectsLevel);
    const float attack = impl_->impact.hold > 0.f ? 13.f : 5.f;
    const float gain = impl_->musicVolume + std::clamp(target - impl_->musicVolume, -attack * dt, 1.15f * dt);
    const float weaponTarget = impl_->ducking() ? .26f : Impl::WeaponLevel;
    const float weaponGain = impl_->weaponVolume + std::clamp(weaponTarget - impl_->weaponVolume, -18.f * dt, 3.5f * dt);
    if (gain != impl_->musicVolume || weaponGain != impl_->weaponVolume) {
        impl_->musicVolume = gain;
        impl_->weaponVolume = weaponGain;
        impl_->setBusGains();
    }
    return impl_->advanceMusic(game, dt);
}

void Sound::setLevels(int music, int effects) {
    impl_->musicLevel = std::clamp(music, 0, 10);
    impl_->effectsLevel = std::clamp(effects, 0, 10);
    if (impl_->mixer) impl_->setBusGains();
}

void Sound::previewEffects(float gain) {
    if (!impl_->mixer || impl_->muted || impl_->effectsLevel == 0 || impl_->cooldowns[MenuStep] > 0.f) return;
    impl_->play({GaugeStep,Priority::MenuMove,.84f,.075f}, std::clamp(gain, 0.f, 1.f));
}

void Sound::toggleMute() {
    impl_->muted = !impl_->muted;
    if (impl_->mixer) impl_->setBusGains();
}

bool Sound::muted() const { return impl_->muted; }

}  // namespace neon
