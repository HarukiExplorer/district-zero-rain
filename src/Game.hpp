#pragma once

#include "UltimateCrossfire.hpp"
#include "ObservatoryNormal.hpp"
#include "PhaseSeal.hpp"
#include "RainCollection.hpp"
#include "FlightSettings.hpp"
#include "FlightReport.hpp"
#include "FlightTraining.hpp"
#include "TestFlight.hpp"
#include "ListeningRoom.hpp"
#include "RadioPlayback.hpp"
#include "PracticePlan.hpp"
#include "EncounterLog.hpp"
#include "ContactReview.hpp"
#include "CathedralPress.hpp"
#include "DistrictBattery.hpp"
#include "InstrumentSet.hpp"
#include "SignatureCounter.hpp"
#include "SignatureAperture.hpp"
#include "Pilots.hpp"
#include "StoryState.hpp"
#include "TechniqueJournal.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <vector>

namespace neon {

inline constexpr float FieldHeight = 640.0f;
inline constexpr float FieldWidth = 480.0f;
inline constexpr float PlayerHitRadius = 3.0f;
inline constexpr float PlayerGrazeRadius = 18.0f;
inline constexpr float RadioWindow = 4.0f;
inline constexpr float SectorDuration = 28.0f;
inline constexpr float MidbossTime = SectorDuration * .5f;
inline constexpr float ExtraMidbossTime = 24.f;
inline constexpr float ExtraSectorDuration = 52.f;
inline constexpr float SignalOpen = 7.0f;
inline constexpr float SignalClose = 23.0f;
inline constexpr float SignalHold = 0.8f;
inline constexpr float WithdrawalLimit = 9.0f;  // Longest wait for the sky to empty after a district.
inline constexpr float PlayerCruiseSpeed = 420.0f;
inline constexpr float PlayerFocusSpeed = 135.0f;
inline constexpr float GrazeWindow = 2.0f;
inline constexpr float DeathbombWindow = 0.11f;
inline constexpr int MaxPower = 4;
inline constexpr int MaxPowerBonus = 250;
inline constexpr int StartingBombs = 3;
inline constexpr int MaxBombs = 8;
inline constexpr int MaxLives = 8;
inline constexpr int ExtendScoreInterval = 50'000;
inline constexpr int ScorePickupValue = 200;
inline constexpr int FullBombBonus = 600;
inline constexpr float BossFinale = 3.0f;      // Duration of the stage boss's wreck sequence.
inline constexpr float DepartureDuration = 1.05f;
inline constexpr float ArrivalDuration = .85f;
inline constexpr float BossPhaseBreak = 1.65f; // Shield time between two health bars.
inline constexpr float BossRuptureTime = .64f;   // Elapsed time from the fatal hit.
inline constexpr float BossCoreBurstTime = 2.16f;
inline constexpr float ViaductRelightTime = 1.38f; // First bank of carriage lights after the viaduct guardian falls.
// Score for bringing down a district guardian on the way to the cathedral.
inline constexpr int districtClearBonus(int sector) { return 1200 * sector; }
inline constexpr float BossIntroDuration = 1.30f; // From closing the radio to restoring control.
inline constexpr float PracticeApproach = .42f; // Begin as the enemy enters the overhead frame.
inline constexpr float PracticeGuard = .90f;    // Keep time for the first shot to reach the shield.

class BossIntro {
public:
    bool active() const { return phase_ == Phase::Returning; }
    float progress() const { return active() ? returnProgress_ : 1.f; }
    float shotProgress() const;
    float cameraBlend() const;
    double flightDistance() const;
    float flightSpeed() const;
    float thrust() const;
    float bossVisibility() const;
    float bossY() const;
    void begin();
    void updateDialogue(float dt);
    void beginReturn();
    void update(float dt, bool skip);
    void updateCombat(float dt);

private:
    enum class Phase { Idle, Radio, Returning, Combat };
    Phase phase_{Phase::Idle};
    double radioAge_{}; // An open radio can be left on the same line indefinitely.
    double combatAge_{};
    double entryDistance_{};
    float entrySpeed_{};
    float returnAge_{};
    float returnProgress_{};
    float skipAt_{-1.f};
};


inline constexpr float BombGuardRadius = 72.f;
inline constexpr float BombAfterglow = .36f;
struct BombStrike {
    Vec2 from{}, to{};
    float delay{}, trailRadius{}, radius{}; // Firing time, corridor half-width, and impact radius.
    Vec2 nearestPoint(Vec2 position) const;
    bool contains(Vec2 position, float hitRadius) const;
};
struct BombAttack {
    Pilot pilot{};
    Vec2 origin{};
    float age{};
    int count{}, fired{}, bossDamageLeft{};
    std::array<BombStrike, 5> strikes{};
    // Both fuses of a pair share the same beat and impact cue.
    int wave(int i) const {
        if(i && strikes[i-1].delay==strikes[i].delay) return -1;
        return pilot==Pilot::Kohaku ? (i+1)/2 : i;
    }
    float clearDuration() const { return pilot == Pilot::Nagi ? .30f : .085f; }
};

enum class SignalKind { None, Carriage, Sluice };
struct SignalObjective {
    SignalKind kind{SignalKind::None};
    Vec2 pos{};
    float radius{48.0f}, progress{}; // progress is the fraction of the required focused contact.
    bool syncing{};
    float confirmed{}, expired{};   // Seconds remaining in the success or missed-signal display.
};

enum class Screen { Title, Playing, Paused, GameOver, Victory, Dialogue, PracticeSelect, PracticeClear, PilotSelect, DifficultySelect, TechniqueSelect, SectorClear, Prologue, ListeningRoom };
enum class EnemyKind { Scout, Lancer, Relay, Boss, Midboss, Warden };
enum class AttackPattern { None, Fan, Ring, Curtain, Signature };
enum class EnemyAttack { Needle, Fan, Ring, BossSalvo, BossSpiral, Curtain, WardenSalvo, Signature };
struct RayGrouping {
    int size{1};
    float spacing{};                     // Radians between shots within one group.
    float centreGap{};                   // Extra angular opening between the two middle groups.
};
struct VolleyRays {
    int count{};
    BulletKind kind{};
    float angle{}, spacing{}, speed{};
    RayGrouping group{};
    float angleAt(int ray) const {
        const float split = (ray < count / 2 ? -.5f : .5f) * group.centreGap;
        const float base = angle + (ray - (count - 1) * .5f) * spacing + split;
        if (group.size <= 1) return base;
        const float offset = ray % group.size - (group.size - 1) * .5f;
        return base + offset * (group.spacing - spacing);
    }
};
// A patrol locks its formation's hand and district rhythm when the guns charge.
// A zero district leaves ordinary guardian trajectories untouched.
struct PatrolSalvo {
    int district{}, hand{1}, pulse{};
    bool splitJaws{}, pairedLance{};
    float ringAxis() const;
    BarragePath path(Vec2 hull,const VolleyRays& bank,AttackPattern pattern,bool reply,int ray) const;
};
// The pilot sees each patrol bank charge and flash on the same ports that
// produce the rounds. A negative half span reverses the order of the bank.
struct PatrolLamps {
    struct Bank {
        BulletKind kind{};
        int count{};
        float halfSpan{};
        int lamps() const { return halfSpan==0.f && count ? 1 : count; }
        float offset(int ray) const {
            return count<2 ? 0.f : halfSpan*(2.f*ray/(count-1)-1.f);
        }
    };
    Bank primary{},echo{};
};

struct AttackTell {
    AttackPattern pattern{AttackPattern::None};
    BulletKind kind{};
    int count{};
    float angle{}, spacing{};            // Center angle and distance between adjacent rays, radians.
    float gateX{}, gateHalfWidth{};      // Curtain bullets skip this horizontal opening.
    float progress{}, duration{};        // 0..1 and seconds.
    float speed{}, interval{};           // Projectile speed and time to the next volley.
    VolleyRays echo{};                   // Second set of rays, locked at the same time.
    int curtainRows{1};                  // Each row leaves the advertised gate open.
    RayGrouping group{};
    SignaturePlan signature{};
    EncounterCurtain curtain{};
    UltimateCrossfire crossfire{};
    VolleyRays primary() const { return {count, kind, angle, spacing, speed, group}; }
    int mountSector{}, mountBeat{};
    std::optional<Vec2> releaseHull; // Firing position locked when a guardian's normal volley is announced.
    bool chasingKnots{};
    bool tuningTines{};
    CathedralPress press{};
    OpticalNormal optics{};
    std::uint32_t instrumentId{};
    PatrolSalvo patrol{};
    bool interceptionMount{};
    float engravingWidth{};
    // A nameplate latches once. It never follows a tracking reticle or
    // chases a moving rack across the field.
    static constexpr float MiddleName = FieldHeight*.52f, LowName = FieldHeight*.89f;
    static constexpr float ShortTitleTime=.63f;
    bool lowerCaption{}, leftCaption{};
    void placeName(float pilotY,float hullX) {
        lowerCaption=pilotY<(MiddleName+LowName)*.5f;
        leftCaption=hullX>=signature.width*.5f;
    }
    bool besideRack() const {
        // The observatory sends two wings through the middle display band.
        return !lowerCaption && signature.orderedPreviewCount() &&
               (signature.kind==BossSignature::Catalogue || signature.kind==BossSignature::Saros);
    }
    float nameY() const { return lowerCaption?LowName:besideRack()?FieldHeight*.121f:MiddleName; }
    BarragePath rayPath(Vec2 hull, bool echoBank, int ray) const;
    PatrolLamps patrolLamps() const;
    static constexpr float CurtainPitch = 20.f;
    static constexpr float curtainFirstX(int row) { return 8.f + row * CurtainPitch * .5f; }
    bool curtainFiresAt(float x) const {
        const float offset = x - gateX;
        return offset <= -gateHalfWidth || offset >= gateHalfWidth;
    }
    void refitWidth(float ratio);
};
struct BossDischarge {
    AttackTell attack{};
    float firedAt{};
    int beat{};
    float opticalAge{}; // The first bullet tick already consumed part of the relay delay.
};
enum class EventKind { Start, PlayerShot, EnemyShot, Destroy, Graze, Bomb, PlayerHit,
                       SectorChange, BossPhase, Pause, Resume, Victory, GameOver, SignalAcquired,
                       GrazeTier, CriticalContact, Deathbomb, CurtainWarning, ShotImpact, PracticeClear, BossDown,
                       PowerCollected, PowerMaxBonus, BombStrike, MidbossDown, BossRupture, BossCoreBurst,
                       ShieldDeflect, MenuMove, MenuConfirm, MenuBack, SignatureWarning,
                       LinkStep, LinkBridge, RelayCut, RelaySpark, RelayReturn, PhaseDecoded, InkRelease, ValveOpen, ValveHit,
                       TechniqueShift, DialogueAdvance, BombCollected, ScoreCollected, ViaductPowerRestored,
                       LifeExtended, DawnSiren, ObservatoryLock, SignaturePreview, InstrumentOpening, BatteryShot, CounterShot,
                       StellarShot, ReentryBeat, RainCollected, PracticeReturn, WingVolley, CleanDrill, TicketStamped, ExpressSplit, WingArmed, BombAudition };

// One detent on the study console. Keep the command until the renderer
// has sampled it, even when several simulation ticks share a screen refresh.
struct StudySeek {
    std::uint32_t serial{};
    int mark{-1}, direction{};
};

struct MenuInput {
    bool openPractice{}, back{}, openExtra{}, openExpress{};
    int direction{}, practiceStage{};
    std::optional<PracticeStart> practiceStart{};
    std::optional<Pilot> pilot{};
    std::optional<Difficulty> difficulty{};
    bool toggleGhost{}, previewBomb{};
    bool studyTechnique{};
    int studyMark{-1}, studyJump{};
    bool techniques{};  // Open the district journal, retry a drill, or revisit the last collision.
    int techniqueRow{-1}, techniquePage{};
    int techniqueHover{-1}, techniqueTurn{};
    bool options{}, changeLanguage{};
    int horizontal{};
    std::optional<Setting> setting{};
    std::optional<int> settingNotch{};
    bool training{}, campaign{}, relayCourse{};
    std::optional<TitleAction> titleFocus{};
    int practiceBarStep{},practiceBar{};
    bool restartPractice{},nextPractice{};
    bool review{}, toggleReview{};
    int reviewFrame{-1};
    bool suspend{},continueDistrict{};
    std::optional<bool> secondChoice{};
    BindingInput bindings{};
    bool openMusic{}, showCover{}, changeRepeat{};
    int musicTab{-1}, musicRow{-1}, tapeStep{};
};

// Movement and fire are held. Menu commands, start, pause, bomb and advance are pressed edges.
struct Input {
    float moveX{}, moveY{};
    bool fire{}, focus{}, bomb{}, start{}, pause{}, advance{};
    MenuInput menu{};
    RadioInput radio{};
    bool lostPad{};
};

struct SignalLink {
    static constexpr float Window = 2.25f;
    static constexpr float Bridge = .80f;
    int count{}, best{};
    float remaining{};
    bool bridged{};

    void clear() { count = 0; remaining = 0.f; bridged = false; }
    int addKill() {
        ++count;
        best = std::max(best, count);
        remaining = Window;
        bridged = false;
        return 25 * std::min(count - 1, 8);
    }
    bool bridge() {
        if (count == 0 || bridged) return false;
        remaining += Bridge;
        bridged = true;
        return true;
    }
};

struct Player {
    Vec2 pos{FieldWidth * 0.5f, 550.0f};
    int lives{3}, bombs{StartingBombs}, score{}, grazes{};
    int power{1};
    float invulnerable{};
    bool focused{}, firing{};
    int grazeChain{}, bestGrazeChain{};
    float chainTime{}, deathbombTime{}; // Remaining simulation seconds; both freeze while paused.
    SignalLink link{};
    bool wingsReady{}; // One salvo, never a stockpile.
    // The sight and the arming tick read the same sequence. Holding one
    // salvo never changes the next milestone or the scoring multiplier.
    struct GrazeStep {
        int filled, total, multiplier;
        bool lastPassNext() const { return filled+1==total; }
    };
    GrazeStep grazeStep() const {
        if(grazeChain<3) return {grazeChain,3,1};
        if(grazeChain<6) return {grazeChain-3,3,2};
        if(grazeChain<10) return {grazeChain-6,4,3};
        return {grazeChain%10,10,4};
    }
    int grazeMultiplier() const { return grazeStep().multiplier; }
    int collectionTier() const { return focused ? grazeMultiplier() : 1; }
    void resetGrazeChain() { grazeChain=0; chainTime=0.f; wingsReady=false; }
};

struct TideValve {
    static constexpr float Window = 2.10f;
    static constexpr float Radius = 14.f;
    int side{};
    float remaining{}, hitFlash{};
    bool open() const { return remaining>0.f && remaining<=Window; }
    static Vec2 port(Vec2 hull,int bank) { return {hull.x+bank*51.f,hull.y+21.f}; }
    Vec2 position(Vec2 hull) const { return port(hull,side); }
};

struct WreckImpact {
    Vec2 contact{};
    float hullAge{}, dischargeAge{1.f};
    TideValve valve{};
    float bank{};
};

enum class FunnelMode { Launching, Patrolling, Charging, Rebuilding, Returning, Docked, Destroyed };
struct RelayFunnel {
    static constexpr float Radius = 13.f;
    Vec2 pos{}, target{}, launchHull{};
    Vec2 returnFrom{},returnBearing{};
    Vec2 patrolAnchor{}; // Normalized field position captured on this sortie, separate from firing aim.
    int launchSide{};
    float dockWait{};
    bool redeployed{}, persistent{};
    FunnelMode mode{FunnelMode::Launching};
    int hp{}, maxHp{}, rays{},pulses{};
    float timer{}, duration{}, flash{}, heading{}, hitFlash{};
    std::uint32_t trace{};
    DroneStep step{};
    bool exposed() const { return hp>0 && (mode==FunnelMode::Patrolling || mode==FunnelMode::Charging); }
    bool vulnerable() const { return mode!=FunnelMode::Docked && mode!=FunnelMode::Rebuilding && hp>0; }
    Vec2 bodyCentre() const { return DroneFlightPose{{},pos,heading}.bodyCentre(31.f); }
    float rayAngle(int ray) const {
        const float aim=std::atan2(target.y-pos.y,target.x-pos.x);
        const float hand=pulses%2 ? -1.f : 1.f;
        return aim+(persistent ? hand*.19f : 0.f)+(ray-(rays-1)*.5f)*(persistent ? .13f : .16f);
    }
};

// A near pass identifies one live transmitter for as long as a normal
// graze would last. Only another close pass from the same unit renews it.
struct RelayWindow {
    static constexpr int MaxContacts=12;
    static constexpr int Boost=4;
    static constexpr int PulseDamage=4;
    static constexpr float Interval=.2f;
    float left{},cooldown{};
    void step(float dt) {
        left=std::max(0.f,left-dt);
        cooldown=std::max(0.f,cooldown-dt);
    }
    bool lit() const { return left>.00001f; }
    bool ready() const { return lit() && cooldown<=.00001f; }
    static int cutScore(int contacts,bool lit) {
        return 10*std::min(contacts,MaxContacts)*(lit?Boost:1);
    }
};

struct Enemy {
    EnemyKind kind{};
    Vec2 pos{}, origin{};
    int hp{}, maxHp{}, variant{}, volley{};
    float radius{}, age{}, shotTimer{}, flash{}, leaving{};
    bool retreat{};
    AttackTell tell{};
    bool impactSent{};
    SignaturePlan sequence{};
    float sequenceAge{};
    int nextBeat{};
    std::uint32_t relayId{};  // Only road relays tag their fire. Zero belongs to ordinary rounds.
    bool opensInboard{};    // Lead relay flies into the open arena for its first ring.
    TideValve tideValve{};
    bool techniqueActive{};   // Latched from half HP until this bar breaks.
    std::vector<RelayFunnel> funnels; // Only the Spire guardian deploys these.
    InstrumentSet instruments{}, releasedInstruments{};
    std::vector<ReturningDrone> returningDrones;
    std::uint32_t trace{};
    void recoverDrone(Vec2 from,Vec2 bearing,int slot,int side,float size,int hp,int maxHp,bool armoured,float duration=.52f) {
        if(hp>0) returningDrones.push_back({from,droneDirection(bearing),slot,side,0.f,duration,size,hp,maxHp,armoured});
    }
    const InstrumentSet* instrumentSet(std::uint32_t id) const {
        if(!id) return nullptr;
        return instruments.id==id ? &instruments : releasedInstruments.id==id ? &releasedInstruments : nullptr;
    }
    struct CurtainContact { float at{-1.f}, gateX{}, halfWidth{}; int rows{1}; };
    CurtainContact releasedCurtain{};
    DistrictBattery battery{};
    DistrictBattery releasedBattery{};
    float batteryFiredAt{};
    SignatureCounter counter{};
    SignatureAperture aperture{};
    SignaturePlan partingScore{};
    float partingWait{};
    int partingStep{}, partingRetries{};
    Vec2 flightVelocity{}; // Last movement of this hull, in field units per second.
    float flightBank{};     // Visual steering follows the last few movement ticks.
    RelayWindow relayWindow{};

    bool canReceive(float width) const {
        return relayId && hp>0 && relayWindow.lit() &&
               pos.x>=0 && pos.x<=width && pos.y>=0 && pos.y<=FieldHeight;
    }
};

struct EnemyBullet {
    Vec2 pos{}, velocity{};
    BulletKind kind{};
    float radius{};
    bool grazed{};
    BossSignature signature{};
    Vec2 acceleration{}, travel{};
    float curveTime{};
    std::uint32_t relayId{};
    float turnRate{}, holdTime{}, turnAspect{1.f};
    float activeFraction{1.f}; // Armed portion of the most recent collision step.
    int trainingVolley{-1};
    bool guardianRound{}; // Fire owned by the active guardian or midboss bar.
    bool batteryRound{};  // A secondary cable or jet can bend back onto the plate.
    std::uint64_t instrumentTag{}; // Set only on rounds powered by a destructible source.
    bool fieldRound{};    // Projectile emitted by the outer field curtain.
    bool crossfireRound{};
    bool rimRound{}; // The visible counter-battery sleeve follows the shot through any delay.
    bool extinguishAtBend{}; // The closed shutter absorbs its own exposure.
    float endFraction{1.f}; // Last active instant of the current collision step.
    bool opticalRound{}; // The plate coordinate system also applies while a ray is in flight.
    bool pressRound{};
    bool concealUntilRelease{}; // The instrument draws its own tell while this round is unarmed.
    bool opticalEchoMuzzle{}; // The first ray of the delayed receiver voices that physical muzzle once.
    int stellarEmitter{-1};  // Only the first grain of a delayed stellar pulse voices its source.
    std::uint32_t trace{};
    // Only armed motion exposes the rain. After a bend, walk back along
    // the tangent first, then rewind the original arc in its own aspect.
    float flight{}, coast{};
    Vec2 pastPosition(float seconds) const {
        const float age=std::clamp(seconds,0.f,flight);
        const float straight=std::min(age,coast);
        const Vec2 join{pos.x-velocity.x*straight,pos.y-velocity.y*straight};
        const float bend=age-straight;
        if(bend<=0.f) return join;
        return BarragePath{.origin=join,.velocity={-velocity.x,-velocity.y},.acceleration=acceleration,
                          .curveTime=bend,.turnRate=-turnRate,.turnAspect=turnAspect}.pointAt(bend);
    }
    // Recover the firing path after the score has moved on. The flying
    // shell owns its own lamp and never borrows the next gun's position.
    BarragePath launchPath() const {
        const float bend=flight-coast;
        const auto reverse=BarragePath{.velocity={-velocity.x,-velocity.y},.acceleration=acceleration,
            .curveTime=bend,.turnRate=-turnRate,.turnAspect=turnAspect}.velocityAt(bend);
        return {.origin=pastPosition(flight),.velocity={-reverse.x,-reverse.y},
                .acceleration=acceleration,.curveTime=curveTime+bend,.kind=kind,
                .turnRate=turnRate,.turnAspect=turnAspect};
    }
    bool carriesReturn(float width) const {
        return relayId && holdTime<=0.f && pos.x>=0 && pos.x<=width && pos.y>=0 && pos.y<=FieldHeight;
    }
    // Relative to pos. Used by both shot interception and pilot contact.
    BarragePath motion() const {
        return {.velocity=velocity,.acceleration=acceleration,.curveTime=curveTime,
                .turnRate=turnRate,.turnAspect=turnAspect};
    }
};

enum class ShotKind { Lance, Fan, Seeker };
struct PlayerShot {
    Vec2 pos{}, velocity{};
    ShotKind kind{ShotKind::Lance};
    float nextScan{}, aimVelocityX{}; // Only seekers receive course updates.
    bool fromWing{};
};
enum class PickupKind { Power, Bomb, Score };
struct Pickup {
    static constexpr float Front=FieldHeight*.325f;
    static constexpr float Ejection=.16f;
    Vec2 pos{};
    float age{};
    bool attracted{};
    PickupKind kind{PickupKind::Power};
    int scoreMultiplier{1}; // Locked when the chip is caught, before its flight to the player.
    bool swept{}; // Acquired beyond the normal magnet radius by flying forward.
    Vec2 approach(Vec2 delta,float distance,float width) const;
    bool visible(float width) const {
        return pos.x>=0.f && pos.x<=width && pos.y>=0.f && pos.y<=FieldHeight;
    }
};
struct HullBreak {
    Vec2 velocity;
    float age;
    int variant;
    float bank{};
};
struct DroneBreak {
    Vec2 velocity;
    float span,heading;
    bool midboss;
};
struct Event {
    EventKind kind{};
    Vec2 pos{};
    int value{};               // GrazeTier carries the new multiplier.
    EnemyAttack enemyAttack{}; // EnemyShot value is the firing boss's sector, or zero for regular enemies.
    EnemyKind impactTarget{};  // Hull struck on impact, or the emitter for boss fire and bar events.
    std::uint32_t relayId{};   // Links a gate warning or cut to the antenna that emitted it.
    BossSignature signature{};
    int beat{};
    int bossPhase{};
    std::optional<HullBreak> hullBreak{}; // Drones also emit Destroy, but have no formation hull.
    float impactAngle{}; // Contact normal at impact, or nearest approach for a graze.
    std::optional<DroneBreak> droneBreak{}; // Destroy.value carries just this interception's award.
    PatrolLamps patrol{};   // Only road patrols leave a coloured muzzle flash.
    bool boostedCut{};      // Only the transmitter whose own shot was grazed.
    Vec2 echoTarget{};      // Receiver at the instant a shot conducts back to it.
    bool lastBombWave{};    // A short chain can end on its first or second lock.
    float passSpeed{};      // Graze only. Speed relative to the cockpit, in field units/s.
};

// A flight can be banked only between districts. The next district creates
// its own actors, clocks and arrival animation through enterSector().
struct RouteBag {
    std::array<int,3> cards{};
    std::size_t next{cards.size()};
    int peek(std::minstd_rand& random);
    bool operator==(const RouteBag&) const = default;
};

struct SuspendedFlight {
    int nextSector{};
    Pilot pilot{};
    Difficulty difficulty{};
    int score{},lives{},bombs{},power{},grazes{},bestChain{},bestLink{};
    int powerInterval{},bombInterval{},signals{},attempted{},taken{},newDecodes{};
    std::uint64_t decoded{};
    float elapsed{},shield{};
    std::minstd_rand routes{};
    std::array<RouteBag,ExtraSector> bags{};
    FlightReport report{};
    bool operator==(const SuspendedFlight&) const = default;
};

struct Intermission {
    enum class Prompt { None, Resume, Replace, Continue };
    enum class Write { None, Suspend, Resume };
    std::optional<SuspendedFlight> slot;
    Prompt prompt{};
    Write write{};
    bool second{},failed{};
    bool visible() const { return prompt!=Prompt::None; }
    bool pending() const { return write!=Write::None; }
};

// The three pilots share an unarmed rack of targets. The clock is in
// flight seconds. Only the turn of the drum is slowed in the hangar.
struct BombTrial {
    static constexpr Vec2 Origin{FieldWidth*.5f,389.f};
    static constexpr std::array<Vec2,8> Targets{{
        {34,111},{138,58},{240,26},{342,58},{446,111},
        {240,166},{207,296},{326,257}
    }};
    static constexpr float TargetRadius=12.f;
    static constexpr float Lead=.11f, End=.89f, Rate=1.f/3.f;
    BombAttack attack{};
    bool repeat{};
    bool open() const { return attack.count>0; }
    void start(Pilot pilot);
    void advance(float dt,std::vector<Event>& events);
    int hitAt(Vec2 point,float radius) const {
        for(int i=0;i<attack.fired;++i)
            if(attack.strikes[i].contains(point,radius)) return i;
        return -1;
    }
};

class Game {
public:
    Game() = default;
    explicit Game(std::uint32_t routeSeed) : routeRandom_(routeSeed) {}
    // Call on a fixed timestep (1/60 s recommended). Events describe this call only.
    void update(float dt, const Input& input);
    void setFieldWidth(float width);
    // Start the selected 1-based stage with a fresh ship and local practice score.
    void startPractice(int number);
    bool ranked() const { return !practice && !report.restarts; }
    int recordScore() const {
        switch(screen) {
        case Screen::Playing: case Screen::Paused: case Screen::Dialogue:
        case Screen::SectorClear: case Screen::Victory: case Screen::GameOver:
            return ranked()?player.score:0;
        default: return 0; // Selection screens can already show another pilot or rank.
        }
    }
    void bankFlight(FlightBests& book) const;
    int sectorScore() const { return player.score - sectorStartScore_; }
    int scoreToNextExtend() const { return ExtendScoreInterval - player.score % ExtendScoreInterval; }
    float transitThrust() const;
    float fieldWidth{FieldWidth};
    Screen screen{Screen::Title};
    FlightSettings settings{};
    FlightBests bests{};
    FlightReport report{};
    ContactReview review{};
    Intermission intermission{};
    bool canSuspend() const { return screen==Screen::SectorClear && !practice && !extra && sector<FinalSector; }
    bool canContinueDistrict() const {
        return screen==Screen::GameOver && !practice && !extra && districtEntry_ && districtEntry_->nextSector==sector;
    }
    const SuspendedFlight& intermissionPreview() const {
        return intermission.prompt==Intermission::Prompt::Continue ? *districtEntry_ : *intermission.slot;
    }
    std::optional<SuspendedFlight> slotForSave() const;
    void finishIntermission(bool saved);
    // The window freezes the field. At 60 Hz this gives trainees 30 input
    // ticks, Easy pilots 15, and the other pilots their original 7.
    float rescueWindow() const {
        if(training.active()) return .495f;
        return difficulty==Difficulty::Easy?.245f:DeathbombWindow;
    }
    float rescueRemaining() const {
        return std::clamp(player.deathbombTime/rescueWindow(),0.f,1.f);
    }
    bool canReview() const {
        return review.available() && (screen==Screen::Paused || screen==Screen::GameOver || screen==Screen::PracticeClear);
    }
    SettingsMenu options{};
    music::ListeningRoom listening{};
    TitleAction titleAction{TitleAction::Campaign};
    ExpressRun express{};
    FlightTraining training{};
    TestFlight testFlight{};
    BombTrial bombTrial{};
    Pilot pilot{Pilot::Nagi};
    Difficulty difficulty{Difficulty::Normal};
    bool practice{};
    bool extra{};
    Difficulty campaignDifficulty() const { return express.entered() ? express.previousRank : extra ? beforeExtra_ : difficulty; }
    float interceptionTime() const { return extra ? ExtraMidbossTime : MidbossTime; }
    float roadDuration() const { return extra ? ExtraSectorDuration : SectorDuration; }
    int practiceSector{1};
    PracticePlan practicePlan{};
    bool canLearnReturns() const {
        return (screen==Screen::PilotSelect && training.lesson==Lesson::ChoosePilot) ||
               (screen==Screen::PracticeClear && training.lesson==Lesson::Complete);
    }
    bool canCompareLine() const {
        if(screen==Screen::PilotSelect && express.selected()) return bests.express.best(pilot).line.complete();
        return screen==Screen::Paused && express.flying() && express.record.line.complete();
    }
    int practiceSealGoal() const { return practicePlan.sealGoal(sector); }
    bool canRestartPractice() const { return practice && !training.active() && drillIndex<0 && !express.entered(); }
    bool canRestart() const { return canRestartPractice() || express.flying(); }
    struct NextPractice { int district; PracticeStart start; };
    std::optional<NextPractice> nextPractice() const {
        if(screen!=Screen::PracticeClear || !canRestartPractice() || training.lesson!=Lesson::Off ||
           review.open() || intermission.visible()) return {};
        if(practicePlan.interceptor()) return NextPractice{sector,PracticeStart::Guardian};
        // The observatory is its own route. Never switch the player's
        // difficulty or move between a story district and Extra here.
        if(extra || sector>=FinalSector) return {};
        return NextPractice{sector+1,practicePlan.direct()?PracticeStart::Midboss:PracticeStart::Road};
    }
    bool canRetryContact() const {
        return canRestartPractice() && canReview() && practiceMemory_.contact && practiceMemory_.lead>0.f;
    }
    bool canStudyDefeat() const {
        return !practice && screen==Screen::GameOver && canReview() && practiceMemory_.contact &&
               practiceMemory_.lead>0.f;
    }
    float contactLead() const { return canRetryContact() || canStudyDefeat() ? practiceMemory_.lead : 0.f; }
    TechniqueJournal journal, observatoryJournal;
    bool observatoryPage{};
    TechniqueDirectory directory{};
    struct JournalStart { bool observatory; int index; };
    JournalStart journalStart() const;
    const TechniqueTake* journalCover() const;
    bool canTurnOpponent() const { return TechniqueDirectory::canTurn(practiceJournal()); }
    bool hasBothJournals() const { return !journal.empty() && !observatoryJournal.empty(); }
    std::size_t knownTechniques() const { return journal.size()+observatoryJournal.size(); }
    const TechniqueJournal& practiceJournal() const {
        const bool useObservatory=screen==Screen::TechniqueSelect ? observatoryPage : extra;
        return useObservatory ? observatoryJournal : journal;
    }
    EncounterLog encounters;
    int techniqueCursor{}, drillIndex{-1}, hitTechnique{-1};
    bool studyingTechnique{}, studyPaused{};
    int studyStep{};
    StudySeek studySeek{};
    float drillResetIn{};
    int drillStreak{};
    bool drillRecord{};
    float reentryLeft{};
    bool pausedByDisconnect{};
    enum class ExitPrompt { Closed, KeepFlying, Leave };
    ExitPrompt exitPrompt{ExitPrompt::Closed};
    bool confirmingExit() const { return exitPrompt!=ExitPrompt::Closed; }
    int reentryBeat() const {
        const float beat=settings.reentryDuration()/3.f;
        return reentryLeft<=0.f ? 0 : reentryLeft>beat*2.f+.00001f ? 3 : reentryLeft>beat+.00001f ? 2 : 1;
    }
    int techniqueCount() const;
    int techniqueAt(int row) const;
    bool canRevisitHit() const { return hitTechnique>=0 && static_cast<std::size_t>(hitTechnique)<practiceJournal().size(); }
    Player player{};
    StoryState story{};
    SignalObjective signal{};
    int sector{1};
    int dialogueLine{};        // Zero-based index into dialogueFor(scene(), story).
    float dialogueAge{};       // Seconds the current line has been shown.
    RadioPlayback radio{};
    bool onRadio() const { return screen==Screen::Dialogue || screen==Screen::Prologue; }
    bool withdrawing{};        // Approach complete; hostiles cease fire and leave before the boss conversation.
    bool epilogue{};           // The closing conversation after the Sentinel falls.
    BossIntro bossIntro{};
    BossDischarge bossDischarge{}; // Last volley that actually produced hostile bullets.
    AttackTell tidePrimer{}; // A single sluice opens along the road after the fourth midboss.
    float finale{};            // Counts down after a sector boss is defeated.
    float departure{}, arrival{}; // Remaining flight time off/on screen between districts.
    Vec2 wreck{};
    WreckImpact wreckImpact{};
    int scene() const;         // Conversation shown on the dialogue screen.
    bool midbossActive() const { return midbossState_ == MidbossState::Engaged; }
    bool midbossCleared() const { return midbossState_ == MidbossState::Cleared; }
    // Scenery keeps moving while the mid-stage interception suspends the formation clock.
    float sceneryTime() const { return training.active() ? elapsed : sectorTime + midbossFlightTime_; }
    int bossPhase{};           // 0 during the approach and pre-boss dialogue.
    int midbossPhase{};        // Kept separate so the interception can resume the same road and music.
    PhaseSeal phaseSeal{};
    // Within each station the midboss comes before the guardian. A road
    // rehearsal and Extra each use their own, single-station page.
    int stationBar(int district,bool interceptor,int bar) const {
        const int start=practice || extra?0:PilotRecord::available(false,district-1);
        return start+(interceptor?0:midbossFor(district).phases)+bar-1;
    }
    float elapsed{}, sectorTime{}, phaseBreak{}, bombFlash{};
    std::vector<BombAttack> bombsInFlight;
    std::vector<Enemy> enemies;
    std::vector<EnemyBullet> bullets;
    std::vector<PlayerShot> shots;
    std::vector<Pickup> pickups;
    RainCollection collection;
    std::vector<Event> events;
    int relayContacts(std::uint32_t source) const;

private:
    enum class MidbossState { Ahead, Clearing, Engaged, Cleared };
    MidbossState midbossState_{MidbossState::Ahead};
    Difficulty beforeExtra_{Difficulty::Normal};
    float midbossFlightTime_{};
    int sectorStartScore_{};
    float pendingFieldWidth_{};
    float departureStartY_{};
    // A shuffle bag per district. Peeking again while the previous bullets
    // clear does not consume a route or silently change the next attack.
    std::minstd_rand routeRandom_{};
    std::array<RouteBag,ExtraSector> routeBags_{};
    std::uint32_t nextRelayId_{1};
    std::uint32_t nextInstrumentId_{1};
    bool startHeld_{}, advanceHeld_{}, bombHeld_{}, signalReceived_{};
    int formation_{};
    int killsUntilPower_{1};
    static constexpr int ArmoredKillsPerBomb = 8;
    int armoredKillsUntilBomb_{ArmoredKillsPerBomb};
    int volleysUntilSupport_{};
    float nextFormation_{}, fireTimer_{}, bossDriftPhase_{};
    float signalGrace_{};
    std::optional<TechniqueTake> pendingTake_;
    struct RecordedVolley { int id, journalEntry; TechniqueTake take; };
    std::vector<RecordedVolley> liveTakes_;
    std::optional<TechniqueTake> hitTake_;
    int firingTake_{-1};
    Pilot drillReturnPilot_{};
    Difficulty drillReturnDifficulty_{};
    void startDrill(int index);
    void startExpress();
    void advanceExpress(float dt,const Input& input);

    struct PracticeMemory {
        std::shared_ptr<const Game> recent,previous,contact;
        float lead{};
    } practiceMemory_;
    void rememberPractice();
    void pinPractice(float contactTime);
    void retryContact(const Input& input);
    void beginReentry(bool count);

    std::optional<SuspendedFlight> districtEntry_;
    SuspendedFlight captureEntry(int nextSector) const;
    void resumeEntry(SuspendedFlight state);
    void chooseIntermission(const MenuInput& menu,bool confirm);
    void stepFrame(float dt,const Input& input);
    void resetFlight();
    void startRun(int number, bool isPractice, PracticePlan plan = {});
    void enterSector(int number);
    void beginBossDialogue();
    void launchBoss();
    void advanceTransit(float dt);
    void finishPractice();
    void advance(float dt, const Input& input);
    void spawnFormation();
    void updateTidePrimer(float previous, float dt);
    void moveEnemies(float dt,float pilotVelocityY);
    void moveFunnels(Enemy& guardian, float dt);
    struct ShotContact;
    void applyShot(const ShotContact& hit);
    void droneImpact(EventKind kind,Vec2 centre,const ShotContact* hit);
    void breakDrone(Vec2 centre,float size,float heading,bool deploying,const ShotContact* hit);
    void damageFunnel(RelayFunnel& funnel,int damage,const ShotContact* hit=nullptr);
    AttackTell planVolley(const Enemy& enemy, float duration);
    AttackTell planTechnique(const Enemy& enemy, int phase, float duration) const;
    void fireVolley(Enemy& enemy);
    void fireSignatureBeat(const SignaturePlan& plan,int beat,Enemy* owner=nullptr);
    void commissionInstruments(Enemy& enemy);
    void moveInstruments(Enemy& enemy,float dt);
    void recallInstruments(Enemy& enemy);
    void damageInstrument(InstrumentSet& set,int beat,int slot,int damage,const ShotContact* hit=nullptr);
    void damageBatteryCarrier(Enemy& enemy,int slot,int damage,const ShotContact* hit=nullptr);
    void recordFiringTake(BossSignature kind);
    void cueCounter(Enemy& enemy,const SignaturePlan& plan,int beat,float duration);
    void updateCounter(Enemy& enemy,float dt);
    Vec2 guardianAt(const Enemy& enemy,float seconds) const;
    void lockEncounter(Enemy& enemy);
    void updateBattery(Enemy& enemy,float dt);
    void fireFieldCurtain(const EncounterCurtain& curtain,BossSignature signature=BossSignature::None);
    void fireCrossfire(const UltimateCrossfire& crossfire,BossSignature signature=BossSignature::None);
    void updateShots(float dt);
    void firePlayerVolley();
    void dropPickup(Vec2 position,PickupKind kind,bool sweep=false);
    void dropSupplyPair(Vec2 position,bool sweep=false);
    void creditPickup(const Pickup& item);
    void closePickupField();
    void updatePickups(float dt);
    void updateThreats(float dt, Vec2 playerStart);
    void recordContact(float dt, Vec2 playerStart, float fraction, const std::uint32_t* source);
    void updateSignal(float dt);
    void tuneSignal(float dt);
    void fireCurtain(const AttackTell& attack);
    void advanceFlight(float dt,const Input& input);
    void startTraining();
    void startRelayCourse();
    void advanceRelayCourse(float dt,const Input& input);
    void startTestFlight();
    void leaveTestFlight();
    void advanceTestFlight(float dt,const Input& input);
    void advanceTraining(float dt,const Input& input);
    void repeatGate();
    void hurtPlayer();
    void awardScore(int points);
    void useBomb();
    void advanceBomb(BombAttack& bomb, float dt);
    enum class DamageSource { Shot, Bomb };
    void damageEnemy(Enemy& enemy, int damage, DamageSource source, Vec2 contact);
    void beginTechnique(Enemy& enemy,DamageSource source);
    int phaseOf(EnemyKind kind) const {
        if (kind == EnemyKind::Midboss) return midbossPhase;
        return kind == EnemyKind::Boss ? bossPhase : 0;
    }
    void cutRelay(const Enemy& relay);
    bool hasPhaseShield(const Enemy& enemy) const;
};

}  // namespace neon
