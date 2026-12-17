#include "Game.hpp"
#include "CampaignDialogue.hpp"
#include "Difficulty.hpp"
#include "DistrictBosses.hpp"
#include "DistrictMidbosses.hpp"
#include "DroneFlight.hpp"
#include "GuardianScore.hpp"
#include "MidbossExit.hpp"
#include "WingVolley.hpp"
#include "Music.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace neon {
namespace {
constexpr float Pi = 3.14159265f;
constexpr float Tau = 2.0f * Pi;
constexpr float BossHoverY = 98.f;
constexpr float BossEntrySpeed = 118.f;

float guardianDriftRate(float width) { return std::min(.48f,72.f/(width*.12f)); }

Vec2 interceptionPosition(float age, int sector, float width) {
    const float angle=age*(.54f+.046f*sector);
    return {width*.5f+std::min(76.f,width*.17f)*std::sin(angle),
            BossHoverY+13.f*std::sin(angle*1.5f)};
}

float distanceSquared(Vec2 a, Vec2 b) {
    const float x = a.x - b.x;
    const float y = a.y - b.y;
    return x * x + y * y;
}

bool overlaps(Vec2 a, Vec2 b, float radius) {
    return distanceSquared(a, b) <= radius * radius;
}

EnemyAttack volleyKind(EnemyKind enemy, AttackPattern pattern) {
    if (pattern == AttackPattern::Curtain) return EnemyAttack::Curtain;
    if (enemy == EnemyKind::Warden) return EnemyAttack::WardenSalvo;
    if (enemy == EnemyKind::Boss)
        return pattern == AttackPattern::Ring ? EnemyAttack::BossSpiral : EnemyAttack::BossSalvo;
    if (pattern == AttackPattern::Ring) return EnemyAttack::Ring;
    return enemy == EnemyKind::Scout ? EnemyAttack::Needle : EnemyAttack::Fan;
}

void tuneRayBank(int& count, float& spacing, float& speed, RayGrouping& group,
                 AttackPattern pattern, DifficultyTuning tuning, bool lateGuardian) {
    if (count == 0) return;
    // Add complete groups. Banks split around a safe aisle must have two equal halves.
    const int unit = group.size * (group.centreGap > 0.f ? 2 : 1);
    const int newCount = unit * std::max(1, static_cast<int>(std::lround(count * tuning.rayCount / unit)));
    // Rings still wrap exactly once and fans still cover their authored arc.
    const float scale = pattern == AttackPattern::Ring ? static_cast<float>(count) / newCount :
                        static_cast<float>(count - 1) / std::max(1, newCount - 1);
    count = newCount;
    spacing *= scale;
    group.spacing *= scale;
    if (lateGuardian && pattern == AttackPattern::Fan && group.centreGap > 0.f) {
        // Widen the two wings as they gain ink. The distance from the last
        // nib in one cluster to the first in the next stays readable up close.
        constexpr float alley = .205f; // 30.7 units at a distance of 150.
        spacing = std::max(spacing,(alley+(group.size-1)*group.spacing)/group.size);
    }
    speed *= tuning.bulletSpeed;
}

bool shiftsFieldGate(Difficulty difficulty,EnemyKind kind,int sector,int volley) {
    if(difficulty<Difficulty::Savage) return false;
    if(sector==1 && (kind==EnemyKind::Midboss || kind==EnemyKind::Boss)) return volley%4==2;
    return sector==4 && kind==EnemyKind::Midboss && volley%5==3;
}

EnemyBullet movingRound(const BarragePath& path,float radius) {
    EnemyBullet bullet{path.origin,path.velocity,path.kind,radius};
    bullet.acceleration=path.acceleration;
    bullet.curveTime=path.curveTime;
    bullet.turnRate=path.turnRate;
    bullet.holdTime=path.hold;
    bullet.turnAspect=path.turnAspect;
    bullet.extinguishAtBend=path.extinguishAtBend;
    return bullet;
}

struct MarkedRoute {
    float left,right,top,bottom;
    explicit MarkedRoute(Vec2 pilot) : left(pilot.x),right(pilot.x),top(pilot.y),bottom(pilot.y) {}
    void include(Vec2 mark) {
        left=std::min(left,mark.x); right=std::max(right,mark.x);
        top=std::min(top,mark.y); bottom=std::max(bottom,mark.y);
    }
};

bool crossesTransfer(Vec2 pos,Vec2 velocity,const MarkedRoute& route,float seconds,float clearance=15.f) {
    float from=0.f,to=seconds;
    if(std::abs(velocity.y)<.001f) {
        if(pos.y<route.top-clearance || pos.y>route.bottom+clearance) return false;
    } else {
        const float a=(route.top-clearance-pos.y)/velocity.y, c=(route.bottom+clearance-pos.y)/velocity.y;
        from=std::max(0.f,std::min(a,c));
        to=std::min(seconds,std::max(a,c));
        if(from>to) return false;
    }
    const float first=pos.x+velocity.x*from,last=pos.x+velocity.x*to;
    return std::min(first,last)<=route.right+clearance && std::max(first,last)>=route.left-clearance;
}

bool crossesGate(const EnemyBullet& b,const MarkedRoute& route,float window) {
    const float active=window-b.holdTime;
    if(active<=0.f) return false;
    const BarragePath path{b.pos,b.velocity,b.acceleration,b.curveTime};
    const float bend=std::min(active,b.curveTime);
    if(bend>0.f) {
        const Vec2 average{b.velocity.x+.5f*b.acceleration.x*bend,b.velocity.y+.5f*b.acceleration.y*bend};
        // A constant-acceleration arc deviates from its chord by at most |a| t²/8 on each axis.
        const float slack=std::max(std::abs(b.acceleration.x),std::abs(b.acceleration.y))*bend*bend*.125f;
        if(crossesTransfer(b.pos,average,route,bend,15.f+slack)) return true;
    }
    return active>bend && crossesTransfer(path.pointAt(bend),path.velocityAt(bend),route,active-bend);
}

bool routeOccupied(const AttackTell& next,Vec2 pilot,const std::vector<EnemyBullet>& bullets) {
    const bool shift=next.curtain.lockX>=0.f;
    if(bullets.empty() || (!shift && next.pattern!=AttackPattern::Signature)) return false;
    MarkedRoute route{pilot};
    if(shift) {
        route.left=std::min(pilot.x-9.f,next.curtain.safeLeft);
        route.right=std::max(pilot.x+9.f,next.curtain.safeRight);
    } else {
        for(int beat=0;beat<next.signature.beats;++beat)
            route.include(next.signature.kind==BossSignature::RelayEcho ?
                          next.signature.echoTarget(beat) : next.signature.refugePoint(beat));
    }
    return std::any_of(bullets.begin(),bullets.end(),[&](const EnemyBullet& b) {
        const bool preceding=shift ? b.guardianRound : b.fieldRound || b.crossfireRound;
        return preceding && crossesGate(b,route,next.duration+next.interval);
    });
}

float warningTime(Difficulty difficulty, EnemyKind kind, int sector, int phase, int volley, bool techniqueActive = false) {
    auto tuning = difficultyTuning(difficulty);
    if(difficulty==Difficulty::Easy && (kind==EnemyKind::Boss || kind==EnemyKind::Midboss)) {
        tuning.warningTime*=1.12f;
        tuning.gateWarningTime*=1.12f;
    }
    const auto technique = techniqueActive ? encounterTechnique(sector,phase,volley,kind==EnemyKind::Midboss) : BossSignature::None;
    if (technique != BossSignature::None) {
        if (hasOrderedPreview(technique)) return 2.26f * tuning.warningTime;
        if (technique==BossSignature::TicketPunch || (technique==BossSignature::WingDive && phase==1))
            return 1.62f*tuning.warningTime;
        constexpr std::array lead{.98f, 1.10f, 1.02f, 1.15f, 1.08f};
        // Side launchers and the low spillway can be close to the ship. Reserve
        // a full reading window even at the fastest setting.
        const float seconds = technique > BossSignature::Seal ? 1.28f : lead[sector-1];
        return seconds * tuning.warningTime;
    }
    if(sector==ExtraSector && (kind==EnemyKind::Midboss || kind==EnemyKind::Boss))
        return OpticalNormal::warningLength(kind==EnemyKind::Midboss,phase);
    if(shiftsFieldGate(difficulty,kind,sector,volley)) return difficulty==Difficulty::Ultimate ? .84f : .94f;
    if(kind==EnemyKind::Boss && CathedralPress::uses(sector,phase))
        return (phase==7 ? 1.55f : 1.18f)*tuning.warningTime;
    if (kind == EnemyKind::Warden) return (volley % 2 == 0 ? .82f : .66f) * tuning.warningTime;
    const bool relayGate = kind == EnemyKind::Relay && sector == 4;
    const bool bossGate = kind == EnemyKind::Boss && (sector == 4 || (sector == FinalSector && phase >= 3));
    if (volley % 2 == 0 && (relayGate || bossGate)) {
        // The fastest walls reach the top edge on their launch tick. Keep the
        // full focused sidestep reachable even after a quarter-second reaction.
        const float base = relayGate ? .80f : sector == FinalSector ? .84f : .70f;
        return base * tuning.gateWarningTime;
    }
    const float base = relayGate ? .80f : kind == EnemyKind::Boss ? (phase == 2 ? .40f : .65f) :
                       kind == EnemyKind::Scout ? .40f : .55f;
    return base * tuning.warningTime;
}

void guideSeeker(PlayerShot& shot, const std::vector<Enemy>& enemies, bool focused, float dt) {
    shot.nextScan -= dt;
    if (shot.nextScan <= 0.f) {
        shot.nextScan = 0.1f;
        shot.aimVelocityX = shot.velocity.x;
        float best = std::numeric_limits<float>::max();
        for (const Enemy& enemy : enemies) {
            if (enemy.hp <= 0 || enemy.pos.y < 0.f) continue;
            const auto consider=[&](Vec2 target,float radius) {
                const float ahead=shot.pos.y-target.y, dx=target.x-shot.pos.x, offset=std::abs(dx);
                if (ahead<=0.f || offset>radius+ahead*(focused ? .48f : 1.4f)) return;
                const float rank=ahead+offset*(focused ? 3.f : .7f);
                if (rank>=best) return;
                best=rank;
                shot.aimVelocityX=std::clamp(dx*-shot.velocity.y/std::max(24.f,ahead),-455.f,455.f);
            };
            Vec2 target = enemy.pos;
            if (enemy.tideValve.open()) {
                const auto valve = enemy.tideValve.position(enemy.pos);
                if (std::abs(valve.x-shot.pos.x)<std::abs(target.x-shot.pos.x)) target=valve;
            }
            consider(target,enemy.radius);
            for (const auto& funnel:enemy.funnels)
                if (funnel.vulnerable()) consider(funnel.bodyCentre(),RelayFunnel::Radius);
            if(enemy.battery.deployed()) for(int s=0;s<enemy.battery.carriers();++s)
                if(enemy.battery.alive(s) && !enemy.battery.armoured(s)) consider(enemy.battery.bodyCentre(s),enemy.battery.radius());
            for(const auto* wing:{&enemy.instruments,&enemy.releasedInstruments}) {
                for(const auto& bank:wing->banks) for(const auto& carrier:bank)
                    if(carrier.visible && carrier.hp && !carrier.armoured) consider(carrier.centre,carrier.radius);
            }
        }
    }
    const float turn = 1750.f * dt;
    shot.velocity.x += std::clamp(shot.aimVelocityX - shot.velocity.x, -turn, turn);
}

bool outside(Vec2 p, float margin, float width) {
    return p.x < -margin || p.x > width + margin ||
           p.y < -margin || p.y > FieldHeight + margin;
}

float clampPlayerX(float x, float width) {
    const float margin = std::min(11.0f, width * 0.5f);
    return std::clamp(x, margin, width - margin);
}

BombAttack armBomb(Pilot pilot, Vec2 origin, float fieldWidth, const std::vector<Enemy>& enemies) {
    BombAttack bomb{};
    bomb.origin = origin;
    bomb.pilot = pilot;
    if (pilot == Pilot::Nagi) {
        bomb.bossDamageLeft = 34;
        bomb.strikes[bomb.count++] = {origin, {origin.x, -8.f}, 0.f, 32.f, 0.f};
    } else if (pilot == Pilot::Kohaku) {
        bomb.bossDamageLeft = 26;
        const float spread = std::min(248.f, fieldWidth * .43f);
        const float aim = std::clamp(origin.x, spread, fieldWidth - spread);
        const float reach = std::min(460.f, origin.y);
        for (int spoke : {0, -1, 1, -2, 2}) {
            const int pair = std::abs(spoke);
            const Vec2 target{aim + .5f * spoke * spread, origin.y - reach * (1.f - .14f * pair)};
            constexpr std::array<float, 3> delay{.12f, .26f, .42f};
            bomb.strikes[bomb.count++] = {origin, target, delay[pair], 13.f, 92.f};
        }
    } else {
        bomb.bossDamageLeft = 24;
        Vec2 previous = origin;
        std::array<const Enemy*, 3> locked{};
        for (int link = 0; link < static_cast<int>(locked.size()); ++link) {
            const Enemy* nearest = nullptr;
            float best = std::numeric_limits<float>::max();
            for (const Enemy& enemy : enemies) {
                if (enemy.hp <= 0 || outside(enemy.pos, 0.f, fieldWidth) ||
                    std::find(locked.begin(), locked.begin() + link, &enemy) != locked.begin() + link) continue;
                const float distance = distanceSquared(previous, enemy.pos);
                if (distance < best) { nearest = &enemy; best = distance; }
            }
            if (!nearest) break;
            locked[link] = nearest;
            bomb.strikes[bomb.count++] = {previous, nearest->pos, .06f + .17f * link, 24.f, 68.f};
            previous = nearest->pos;
        }
        if (bomb.count == 0)
            bomb.strikes[bomb.count++] = {origin, origin, .06f, 0.f, 145.f};
    }
    return bomb;
}

float smoothUnit(float value) {
    const float t = std::clamp(value, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

constexpr float RadioTiltTime = 1.15f;
constexpr float RadioFlightTime = 2.20f;
constexpr float RadioCruiseSpeed = 90.f;
constexpr float PursuitSpeed = 216.f;
constexpr float CombatCruiseSpeed = 72.f;
constexpr float BoostRiseTime = .95f;
constexpr float BoostHoldTime = 2.25f;
constexpr float BoostSettleTime = 2.4f;
constexpr float SkippedReturnTime = .52f;
constexpr float DistantBossY = -1050.f;
constexpr float RadioBossY = -75.f;

float smootherUnit(float t) {
    t = std::clamp(t, 0.f, 1.f);
    const float x = std::min(t,1.f-t);
    const float eased = x*x*x*(10.f+x*(-15.f+6.f*x));
    return t <= .5f ? eased : 1.f-eased;
}

// Exact integral of smoothUnit(seconds/duration), including its constant-speed tail.
double rampTravel(double seconds, double duration) {
    const double t = std::clamp(seconds / duration, 0.0, 1.0);
    return duration * t*t*t * (1.0 - .5*t) + std::max(0.0, seconds - duration);
}

Enemy makeEnemy(EnemyKind kind, Vec2 origin, int variant, int sector, Difficulty difficulty) {
    Enemy enemy;
    enemy.kind = kind;
    enemy.pos = enemy.origin = origin;
    enemy.variant = variant;
    enemy.shotTimer = 0.76f + 0.16f * static_cast<float>(variant % 4);
    if (sector == 4 && kind == EnemyKind::Relay)
        enemy.shotTimer = 0.95f;
    enemy.shotTimer = std::max(enemy.shotTimer, warningTime(difficulty, kind, sector, 1, 0));
    switch (kind) {
    case EnemyKind::Scout:  enemy.maxHp = 2 + sector; enemy.radius = 13.0f; break;
    case EnemyKind::Lancer: enemy.maxHp = 5 + sector * 2; enemy.radius = 17.0f; break;
    case EnemyKind::Relay:  enemy.maxHp = 10 + sector * 3; enemy.radius = 21.0f; break;
    case EnemyKind::Warden: enemy.maxHp = 24 + sector * 4; enemy.radius = 23.0f; break;
    case EnemyKind::Boss:   enemy.maxHp = bossFor(sector).phaseHp(1); enemy.radius = 41.0f; break;
    case EnemyKind::Midboss: enemy.maxHp = midbossFor(sector).phaseHp(1); enemy.radius = 28.f; break;
    }
    enemy.hp = enemy.maxHp;
    return enemy;
}
}  // namespace

Vec2 BombStrike::nearestPoint(Vec2 position) const {
    if (trailRadius <= 0.f) return to;
    const Vec2 d{to.x - from.x, to.y - from.y};
    const float lengthSquared = d.x * d.x + d.y * d.y;
    const float dot = (position.x - from.x) * d.x + (position.y - from.y) * d.y;
    const float t = lengthSquared > 0.f ? std::clamp(dot / lengthSquared, 0.f, 1.f) : 0.f;
    return {from.x + t * d.x, from.y + t * d.y};
}

bool BombStrike::contains(Vec2 position, float hitRadius) const {
    return (radius > 0.f && overlaps(to, position, radius + hitRadius)) ||
           (trailRadius > 0.f && overlaps(nearestPoint(position), position, trailRadius + hitRadius));
}

void BombTrial::start(Pilot pilot) {
    static const auto rack=[] {
        std::vector<Enemy> targets(Targets.size());
        for(std::size_t i=0;i<Targets.size();++i) {
            auto& target=targets[i];
            target.pos=Targets[i];
            target.hp=1;
            target.radius=TargetRadius;
        }
        return targets;
    }();
    attack=armBomb(pilot,Origin,FieldWidth,rack);
    attack.age=-Lead;
    repeat=false;
}

void BombTrial::advance(float dt,std::vector<Event>& events) {
    const float before=attack.age;
    attack.age+=std::clamp(dt,0.f,.1f)*Rate;
    if(attack.age>=End) {
        attack.age-=Lead+End;
        attack.fired=0;
        repeat=true; // Audition once per selection, then show the pattern in silence.
    }
    if(!repeat && before<0.f && attack.age>=0.f)
        events.push_back({EventKind::BombAudition,{},-1});
    while(attack.fired<attack.count && attack.age>=attack.strikes[attack.fired].delay) {
        const int wave=attack.wave(attack.fired++);
        if(!repeat && wave>=0 && attack.pilot!=Pilot::Nagi)
            events.push_back({EventKind::BombAudition,{},wave});
    }
}

void BossIntro::begin() {
    const double distance = flightDistance();
    const float speed = flightSpeed();
    *this = BossIntro{};
    entryDistance_ = distance;
    entrySpeed_ = speed;
    phase_ = Phase::Radio;
}

void BossIntro::updateDialogue(float dt) {
    if (phase_ == Phase::Radio) radioAge_ += dt;
}

void BossIntro::beginReturn() {
    phase_ = Phase::Returning;
}

void BossIntro::update(float dt, bool skip) {
    if (!active()) return;
    if (skip && skipAt_ < 0.f && BossIntroDuration - returnAge_ > SkippedReturnTime)
        skipAt_ = returnAge_;
    returnAge_ += dt;
    returnProgress_ = std::min(returnAge_ / BossIntroDuration, 1.f);
    if (skipAt_ >= 0.f) {
        // Accelerate the remaining clock from its current rate, preserving the
        // lens velocity on the input frame. A second press cannot restart it.
        const float u = std::clamp((returnAge_ - skipAt_) / SkippedReturnTime, 0.f, 1.f);
        const float start = skipAt_ / BossIntroDuration;
        const float extra = 1.f - start - SkippedReturnTime / BossIntroDuration;
        returnProgress_ = u >= 1.f ? 1.f : returnProgress_ + extra * u * u;
    }
    if (returnProgress_ >= 1.f) phase_ = Phase::Combat;
}

void BossIntro::updateCombat(float dt) {
    if (phase_ == Phase::Combat) combatAge_ += dt;
}

double BossIntro::flightDistance() const {
    const double entry = entryDistance_ + entrySpeed_ * radioAge_
                       + (RadioCruiseSpeed - entrySpeed_) * rampTravel(radioAge_, RadioFlightTime);
    const float radioSpeed = std::lerp(entrySpeed_, RadioCruiseSpeed, smoothUnit(static_cast<float>(radioAge_ / RadioFlightTime)));
    const double chase = returnAge_ + combatAge_;
    return entry + radioSpeed * chase + (PursuitSpeed - radioSpeed) * rampTravel(chase, BoostRiseTime)
           - (PursuitSpeed - CombatCruiseSpeed) * rampTravel(combatAge_ - BoostHoldTime, BoostSettleTime);
}

float BossIntro::flightSpeed() const {
    const float radioSpeed = std::lerp(entrySpeed_, RadioCruiseSpeed, smoothUnit(static_cast<float>(radioAge_ / RadioFlightTime)));
    const float boost = smoothUnit(static_cast<float>((returnAge_ + combatAge_) / BoostRiseTime));
    const float settle = smoothUnit(static_cast<float>((combatAge_ - BoostHoldTime) / BoostSettleTime));
    return std::lerp(radioSpeed, PursuitSpeed, boost) - (PursuitSpeed - CombatCruiseSpeed) * settle;
}

float BossIntro::thrust() const { return flightSpeed() / PursuitSpeed; }

float BossIntro::bossVisibility() const {
    const float age = static_cast<float>(radioAge_ + returnAge_);
    const float sighted = smoothUnit((age - .65f) / .42f);
    return std::lerp(sighted, 1.f, smoothUnit(returnProgress_ / .55f));
}

float BossIntro::bossY() const {
    const float age = static_cast<float>(radioAge_ + returnAge_);
    const float approach = smootherUnit((age - .60f) / 3.4f);
    const float radioY = std::lerp(DistantBossY, RadioBossY, approach);
    return std::lerp(radioY, BossHoverY, smootherUnit(returnProgress_ / .95f));
}

float BossIntro::cameraBlend() const {
    return smootherUnit(static_cast<float>(radioAge_ / RadioTiltTime)) * (1.f - smootherUnit(returnProgress_));
}

float BossIntro::shotProgress() const {
    const float entry = .5f * smootherUnit(static_cast<float>(radioAge_ / RadioFlightTime));
    return std::lerp(entry, 1.f, smootherUnit(returnProgress_));
}

void AttackTell::refitWidth(float ratio) {
    press.aspect*=ratio;
    engravingWidth*=ratio;
    if(optics.active()) optics.width*=ratio;
    if(releaseHull) releaseHull->x*=ratio;
    if (pattern == AttackPattern::Signature) {
        signature.refitWidth(ratio);
        // Signature rounds are composed on the new grid when they fire. Its
        // column count and the width of the opening both depend on field width.
        if(curtain.sector) curtain=signature.fieldCurtain(curtain.sector,curtain.pulse);
        if(crossfire.count()) crossfire=signatureCrossfire(signature,crossfire.sector,crossfire.pulse);
        return;
    }
    curtain.refitWidth(ratio);
    crossfire.refitWidth(ratio);
    if (pattern == AttackPattern::Curtain) {
        gateX *= ratio;
    } else if (pattern == AttackPattern::Fan) {
        angle = std::atan2(std::sin(angle), std::cos(angle) * ratio);
        if (echo.count > 0) echo.angle = std::atan2(std::sin(echo.angle), std::cos(echo.angle) * ratio);
    }
}

void Game::setFieldWidth(float width) {
    if (!std::isfinite(width) || width < 1.f) return;
    pendingFieldWidth_=0.f;
    if(width==fieldWidth) return;
    if((screen==Screen::Playing || screen==Screen::Paused) && drillResetIn<=0.f) {
        const auto drawn=[](const SignaturePlan& p) {
            return isObservatoryArt(p.kind) || (isEncore(p.kind) && p.routeVariant!=0);
        };
        const auto& last=bossDischarge.attack.signature;
        // Resizing must not move an announced opening to the other side of the
        // ship. Keep its flight distances until the final local strokes clear.
        const bool locked=std::any_of(enemies.begin(),enemies.end(),[&](const Enemy& e) {
            const int phase=phaseOf(e.kind);
            if(phase<=0 || !e.techniqueActive) return false;
            if((e.tell.pattern==AttackPattern::Signature && drawn(e.tell.signature)) || drawn(e.sequence)) return true;
            // The volley timer already includes its measured projectile tail
            // before the next warning. Use the same recovery in practice too.
            return drawn(last) && last.phase==phase && bossDischarge.beat==last.beats-1 &&
                   (e.aperture.active() || (last.fieldControl && e.partingScore.kind!=BossSignature::None) ||
                    e.shotTimer>warningTime(difficulty,e.kind,sector,phase,e.volley,true));
        });
        if(locked) {
            pendingFieldWidth_=width;
            return;
        }
    }
    practiceMemory_={};
    const float ratio = width / fieldWidth;
    fieldWidth = width;
    player.pos.x = clampPlayerX(player.pos.x * ratio, width);
    signal.pos.x *= ratio;
    training.gateX *= ratio;
    collection.center.x*=ratio;
    for(int i=0;i<collection.count;++i) collection.traces[i].pos.x*=ratio;
    bossDischarge.attack.refitWidth(ratio);
    tidePrimer.refitWidth(ratio);
    // The hull moves with the field, but its ports stay the same distance from its centre.
    const float impactOffset = wreckImpact.contact.x - wreck.x;
    wreck.x *= ratio;
    wreckImpact.contact.x = wreck.x + impactOffset;
    for (auto& bomb : bombsInFlight) {
        bomb.origin.x *= ratio;
        for (int i = 0; i < bomb.count; ++i) {
            bomb.strikes[i].from.x *= ratio;
            bomb.strikes[i].to.x *= ratio;
        }
    }
    for (auto& item : pickups) item.pos.x = clampPlayerX(item.pos.x * ratio, width);
    for (auto& enemy : enemies) {
        enemy.pos.x *= ratio;
        if(enemy.counter.active()) enemy.counter.refit(ratio);
        if(enemy.aperture.active()) enemy.aperture.refit(ratio);
        if(enemy.partingScore.kind!=BossSignature::None) enemy.partingScore.refitWidth(ratio);
        enemy.origin.x *= ratio;
        enemy.tell.refitWidth(ratio);
        enemy.battery.width*=ratio;
        enemy.releasedBattery.width*=ratio;
        enemy.battery.launchHull.x*=ratio;
        enemy.releasedBattery.launchHull.x*=ratio;
        enemy.instruments.refitWidth(ratio); enemy.releasedInstruments.refitWidth(ratio);
        for(auto& returning:enemy.returningDrones) {
            returning.from.x*=ratio; returning.bearing=droneDirection({returning.bearing.x*ratio,returning.bearing.y});
        }
        for(auto* rack:{&enemy.battery,&enemy.releasedBattery}) {
            for(auto& port:rack->lastPorts) port.x*=ratio;
            for(auto& bearing:rack->lastBearings) bearing.x*=ratio;
        }
        enemy.releasedCurtain={}; // A resized field has a different firing grid.
        for (auto& funnel:enemy.funnels) {
            funnel.pos.x*=ratio;
            funnel.target.x*=ratio;
            funnel.launchHull.x*=ratio;
            funnel.returnFrom.x*=ratio;
            funnel.returnBearing=droneDirection({funnel.returnBearing.x*ratio,funnel.returnBearing.y});
        }
        if (enemy.sequence.kind != BossSignature::None) enemy.sequence.refitWidth(ratio);
    }
    // A shot aimed at the player should still point at the refitted target, at the
    // same speed in world units. Hit radii and the vertical coordinate are unchanged.
    auto refitShot = [&](auto& shot) {
        shot.pos.x *= ratio;
        auto& v = shot.velocity;
        const float speed = std::hypot(v.x, v.y);
        if (speed == 0.0f) return;
        v.x *= ratio;
        const float correction = speed / std::hypot(v.x, v.y);
        v.x *= correction;
        v.y *= correction;
    };
    for (auto& shot : shots) {
        refitShot(shot);
        shot.nextScan = 0.f;
    }
    for (auto& bullet : bullets) {
        if (bullet.signature == BossSignature::None && !bullet.fieldRound && !bullet.crossfireRound &&
            !bullet.opticalRound && !bullet.pressRound && bullet.curveTime==0.f)
            refitShot(bullet);
        else {
            bullet.pos.x *= ratio;
            bullet.velocity.x *= ratio;
            bullet.acceleration.x *= ratio;
            if (bullet.turnRate != 0.f) bullet.turnAspect *= ratio;
        }
    }
    for (auto& event : events) event.pos.x *= ratio;
}

int Game::scene() const {
    if(extra) {
        if(screen==Screen::Prologue) return ExtraPrologueScene;
        if(epilogue) return ExtraEpilogueScene;
        return midbossActive() ? ExtraMidbossScene : ExtraBossScene;
    }
    if (screen == Screen::Prologue) return PrologueScene;
    if (epilogue) return EpilogueScene;
    return midbossActive() ? midbossScene(sector) : sector;
}

void Game::startPractice(int number) {
    startRun(std::clamp(number, 1, ExtraSector), true);
}

void Game::bankFlight(FlightBests& book) const {
    const int points=recordScore();
    if(points<=0) return;
    // A lost flight still owns the seals earned in its last district.
    // The final bar can fall before the departure animation is finished.
    const bool landed=screen==Screen::SectorClear || screen==Screen::Victory || epilogue;
    const int completed=extra?int(landed):std::clamp(sector-1+int(landed),0,FinalSector);
    book.credit(difficulty,extra,points);
    book.creditPilot(pilot,difficulty,extra,{points,completed,phaseSeal.taken});
}

void Game::resetFlight() {
    const float width = pendingFieldWidth_>0.f ? pendingFieldWidth_ : fieldWidth;
    const Pilot selected = drillIndex>=0 ? drillReturnPilot_ : pilot;
    const Difficulty selectedDifficulty = drillIndex>=0 ? drillReturnDifficulty_ : campaignDifficulty();
    auto savedJournal = std::move(journal);
    auto savedObservatory = std::move(observatoryJournal);
    const auto log=encounters;
    const auto records=listening.records;
    const auto bags=routeBags_;
    const auto random=routeRandom_;
    const auto preferences=settings;
    const auto slot=intermission.slot;
    auto book=bests;
    bankFlight(book);
    *this = Game{};
    bests=book;
    intermission.slot=slot;
    settings=preferences;
    routeBags_=bags;
    routeRandom_=random;
    journal = std::move(savedJournal);
    observatoryJournal = std::move(savedObservatory);
    encounters=log;
    listening.records=records;
    pilot = selected;
    difficulty = selectedDifficulty;
    setFieldWidth(width);
}

Game::JournalStart Game::journalStart() const {
    const bool observatory=journal.empty() || (practiceSector==ExtraSector && !observatoryJournal.empty());
    const auto& volume=observatory ? observatoryJournal : journal;
    const int newest=int(volume.size())-1;
    int pick=newest,match=0;
    for(int i=newest;i>=0;--i) {
        const auto& t=volume[i];
        if(t.sector!=practiceSector) continue;
        if(!practicePlan.direct()) return {observatory,i};
        const int priority=t.midboss()!=practicePlan.interceptor()?1:t.phase==practicePlan.firstBar?3:2;
        if(priority>match) {pick=i;match=priority;}
        if(match==3) break;
    }
    return {observatory,pick};
}

// The reel on the district desk and its artwork must describe the same
// page the shortcut opens, even if this district has no recordings yet.
const TechniqueTake* Game::journalCover() const {
    const auto start=journalStart();
    if(start.index<0) return nullptr;
    const auto& volume=start.observatory ? observatoryJournal : journal;
    return &volume[start.index];
}

int Game::techniqueCount() const {
    return directory.count(practiceJournal());
}

int Game::techniqueAt(int row) const {
    return directory.index(practiceJournal(),row);
}

void Game::startDrill(int index) {
    if(index<0 || index>=int(practiceJournal().size())) return;
    const auto take=practiceJournal()[index];
    const auto selectedDirectory=directory;
    // A confirmed result carries to the next loop, including a manual
    // skip of the result hold. Restarting a live attempt breaks the run.
    const int streak=drillIndex==index && drillResetIn>0.f ? drillStreak : 0;
    const int selectedDistrict=practiceSector;
    const auto route=practicePlan;
    const bool interceptor=take.midboss();
    startRun(take.sector,true,{interceptor?PracticeStart::Midboss:PracticeStart::Guardian,take.phase});
    // The live fight uses sector. These two fields belong to the district selector.
    practiceSector=selectedDistrict;
    practicePlan=route;
    drillReturnPilot_=pilot;
    drillReturnDifficulty_=campaignDifficulty();
    pilot=take.pilot; difficulty=take.difficulty;
    directory=selectedDirectory;
    drillIndex=index;
    drillStreak=streak;
    player.pos={clampPlayerX(take.playerX*fieldWidth,fieldWidth),take.playerY};
    player.power=take.power;
    player.invulnerable=phaseBreak=0.f;
    bossIntro={};
    bossDriftPhase_=take.drift;
    auto& boss=enemies.front();
    if (interceptor) {
        midbossPhase=take.phase;
        boss.age=take.drift;
    } else bossPhase=take.phase;
    boss.maxHp=(interceptor ? midbossFor(sector) : bossFor(sector)).phaseHp(take.phase);
    boss.hp=boss.maxHp/2;
    boss.techniqueActive=true;
    boss.pos=interceptor ? interceptionPosition(take.drift,sector,fieldWidth) :
             Vec2{fieldWidth*(.5f+.12f*std::sin(take.drift)),take.bossY};
    boss.volley=take.volley;
    boss.shotTimer=take.warning+.22f;
    events.clear();
}

void Game::startRun(int number, bool isPractice, PracticePlan plan) {
    resetFlight();
    if(number==ExtraSector) {
        extra=true;
        beforeExtra_=difficulty;
        difficulty=Difficulty::Ultimate;
        player.power=2;
    }
    practice = isPractice;
    report.previousBest=bests.bestFor(difficulty,extra);
    practiceSector = number;
    practicePlan=isPractice ? plan : PracticePlan{};
    practicePlan.select(practicePlan.start,number);
    player.invulnerable = 2.0f;
    enterSector(number);
    if (practicePlan.direct()) {
        const bool intercept=practicePlan.interceptor();
        sectorTime=intercept?interceptionTime():roadDuration();
        midbossState_=intercept?MidbossState::Engaged:MidbossState::Cleared;
        player.power=extra?4:intercept?2:3;
        beginBossDialogue();
        launchBoss();
        // Skip the empty sky in a direct rehearsal. The end of this pass
        // still has the normal approach curve, boost and first live tick.
        bossIntro.update(BossIntroDuration-PracticeApproach,false);
        auto& enemy=enemies.front();
        enemy.pos.y=bossIntro.bossY();
        if(!intercept) {
            // Take out only the idle part of the initial shield. Keep the
            // guardian's horizontal position when the first volley starts.
            bossDriftPhase_=(phaseBreak-PracticeGuard)*guardianDriftRate(fieldWidth);
            enemy.pos.x=fieldWidth*(.5f+.12f*std::sin(bossDriftPhase_));
            phaseBreak=PracticeGuard;
        }
        player.invulnerable=phaseBreak;
    }
    events.push_back({practice ? EventKind::SectorChange : EventKind::Start, player.pos});
}

std::optional<SuspendedFlight> Game::slotForSave() const {
    if(intermission.write==Intermission::Write::Resume) return std::nullopt;
    if(intermission.write!=Intermission::Write::Suspend) return intermission.slot;
    return captureEntry(sector+1);
}

SuspendedFlight Game::captureEntry(int nextSector) const {
    return SuspendedFlight{
        .nextSector=nextSector,.pilot=pilot,.difficulty=difficulty,
        .score=player.score,.lives=player.lives,.bombs=player.bombs,.power=player.power,
        .grazes=player.grazes,.bestChain=player.bestGrazeChain,.bestLink=player.link.best,
        .powerInterval=killsUntilPower_,.bombInterval=armoredKillsUntilBomb_,
        .signals=int(story.carriageVoice)+2*int(story.gateLink),
        .attempted=phaseSeal.attempted,.taken=phaseSeal.taken,.newDecodes=phaseSeal.newDecodes,
        .decoded=phaseSeal.decoded.to_ullong(),.elapsed=elapsed,.shield=player.invulnerable,
        .routes=routeRandom_,.bags=routeBags_,.report=report
    };
}

void Game::finishIntermission(bool saved) {
    if(!intermission.pending()) return;
    if(!saved) {
        intermission.write=Intermission::Write::None;
        intermission.failed=true;
        intermission.second=intermission.prompt==Intermission::Prompt::Replace;
        events.push_back({EventKind::MenuBack});
        return;
    }
    if(intermission.write==Intermission::Write::Suspend) {
        intermission.slot=slotForSave();
        resetFlight();
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    const auto state=*intermission.slot;
    intermission.slot.reset();
    resumeEntry(state);
}

void Game::resumeEntry(SuspendedFlight state) {
    // Taken by value because resetFlight replaces both possible sources.
    resetFlight();
    pilot=state.pilot;
    difficulty=state.difficulty;
    report=state.report;
    report.resume(state.score,bests.bestFor(difficulty));
    player.score=state.score;
    player.lives=state.lives;
    player.bombs=state.bombs; // enterSector grants the next bomb exactly once.
    player.power=state.power;
    player.grazes=state.grazes;
    player.bestGrazeChain=state.bestChain;
    player.link.best=state.bestLink;
    killsUntilPower_=state.powerInterval;
    armoredKillsUntilBomb_=state.bombInterval;
    story={bool(state.signals&1),bool(state.signals&2)};
    phaseSeal.attempted=state.attempted;
    phaseSeal.taken=state.taken;
    phaseSeal.newDecodes=state.newDecodes;
    phaseSeal.decoded=state.decoded;
    elapsed=state.elapsed;
    player.invulnerable=state.shield;
    routeRandom_=state.routes;
    routeBags_=state.bags;
    events.push_back({EventKind::MenuConfirm});
    enterSector(state.nextSector);
}

void Game::chooseIntermission(const MenuInput& menu,bool confirm) {
    auto& rest=intermission;
    const bool replace=rest.prompt==Intermission::Prompt::Replace;
    const bool retry=rest.prompt==Intermission::Prompt::Continue;
    if(menu.back) {
        rest.prompt=Intermission::Prompt::None;
        rest.failed=false;
        events.push_back({EventKind::MenuBack});
    } else if(confirm || menu.secondChoice.has_value()) {
        const bool second=menu.secondChoice.value_or(rest.second);
        if(retry) {
            if(second || !canContinueDistrict()) {
                rest.prompt=Intermission::Prompt::None;
                events.push_back({EventKind::MenuBack});
            } else resumeEntry(*districtEntry_);
        } else if(second) {
            rest.prompt=Intermission::Prompt::None;
            rest.failed=false;
            if(!replace) {
                practice=false;
                practicePlan={};
                screen=Screen::DifficultySelect;
            }
            events.push_back({replace?EventKind::MenuBack:EventKind::MenuConfirm});
        } else {
            rest.write=replace?Intermission::Write::Suspend:Intermission::Write::Resume;
        }
    } else if(menu.direction || menu.horizontal) {
        const bool down=menu.direction ? menu.direction>0 : menu.horizontal>0;
        if(down!=rest.second) events.push_back({EventKind::MenuMove});
        rest.second=down;
    }
}

void Game::enterSector(int number) {
    // Capture before the arrival bomb, signals and route draws. A district
    // retry is in memory only and never consumes a separate saved flight.
    districtEntry_.reset();
    if(!practice && !extra && number>1 && number<=FinalSector) {
        auto& start=districtEntry_.emplace(captureEntry(number));
        start.report.restarts=std::min(report.restarts+1,9999);
        start.lives=std::max(3,start.lives);
        start.bombs=std::max(2,start.bombs); // Arrival supplies one more.
        start.shield=std::max(2.f,start.shield);
    }
    review={};
    practiceMemory_={};
    pendingTake_.reset();
    liveTakes_.clear();
    firingTake_=-1;
    sector = number;
    sectorStartScore_ = player.score;
    collection={};
    departure = arrival = 0.f;
    screen = Screen::Playing;
    dialogueLine = 0;
    dialogueAge = 0.0f;
    withdrawing = false;
    sectorTime = 0.0f;
    midbossState_ = MidbossState::Ahead;
    midbossFlightTime_ = 0.f;
    bossPhase = 0;
    midbossPhase = 0;
    phaseSeal.eligible = false;
    phaseBreak = bossDriftPhase_ = 0.0f;
    finale = 0.0f;
    bossIntro = {};
    epilogue = false;
    bossDischarge = {};
    tidePrimer = {};
    wreck = {};
    wreckImpact = {};
    signal = {};
    signalGrace_ = 0.0f;
    signalReceived_ = false;
    formation_ = 0;
    nextFormation_ = RadioWindow;
    player.link.clear();
    volleysUntilSupport_ = 0;
    fireTimer_ = 0.0f;
    enemies.clear();
    bullets.clear();
    shots.clear();
    pickups.clear();
    bombFlash = 0.0f;
    bombsInFlight.clear();
    player.resetGrazeChain();
    player.firing = player.focused = false;
    if (sector > 1 && !practice) {
        arrival = ArrivalDuration;
        player.pos = {fieldWidth * .5f, FieldHeight + 64.f};
        if(!extra) player.bombs = std::min(player.bombs + 1, MaxBombs);
        events.push_back({EventKind::SectorChange, player.pos});
    }
}

void Game::beginBossDialogue() {
    review.cut();
    practiceMemory_.previous.reset();
    practiceMemory_.recent.reset();
    screen = Screen::Dialogue;
    tidePrimer = {};
    bossDischarge = {};
    player.link.clear();
    bossIntro.begin();
    dialogueLine = 0;
    dialogueAge = 0.0f;
    enemies.clear();
    const auto kind = midbossActive() ? EnemyKind::Midboss : EnemyKind::Boss;
    enemies.push_back(makeEnemy(kind, {fieldWidth * .5f, bossIntro.bossY()}, 0, sector, difficulty));
    bullets.clear();
    shots.clear();
    closePickupField();
    if (!midbossActive()) signal = {};
    bombFlash = 0.0f;
    bombsInFlight.clear();
    player.resetGrazeChain();
    player.firing = player.focused = false;
}

void Game::launchBoss() {
    screen = Screen::Playing;
    bossIntro.beginReturn();
    fireTimer_ = 0.0f;
    const int first=practicePlan.firstBar;
    if (midbossActive()) {
        midbossPhase = first;
        phaseBreak = .72f;
    } else {
        bossPhase = first;
        phaseBreak = 1.9f;
        events.push_back({.kind=EventKind::BossPhase, .pos={fieldWidth*.5f,100.f},
                          .impactTarget=EnemyKind::Boss, .bossPhase=first});
    }
    if(first>1) {
        auto& enemy=enemies.front();
        enemy.hp=enemy.maxHp=practicePlan.opponent(sector).phaseHp(first);
        enemy.shotTimer=std::max(.7f,warningTime(difficulty,enemy.kind,sector,first,0));
    }
    phaseSeal.begin(practice?stationBar(sector,midbossActive(),first):0);
}

void Game::update(float dt, const Input& input) {
    stepFrame(dt,input);
    if(bombTrial.open()) {
        if(screen==Screen::PilotSelect) bombTrial.advance(dt,events);
        else bombTrial={};
    }
    music::collect(*this);
}

void Game::stepFrame(float dt, const Input& input) {
    if(pendingFieldWidth_>0.f && screen!=Screen::Playing) setFieldWidth(pendingFieldWidth_);
    events.clear();
    const bool launchPressed = input.start && !startHeld_;
    const bool advanceLine = input.advance && !advanceHeld_;
    const bool bombPressed = input.bomb && !bombHeld_;
    startHeld_ = input.start;
    advanceHeld_ = input.advance;
    bombHeld_ = input.bomb;
    if(intermission.pending()) return;
    if(screen==Screen::ListeningRoom) {
        const auto& menu=input.menu;
        if(menu.back || input.pause || menu.openMusic) {
            if(listening.cover) listening.cover=false;
            else screen=Screen::Title;
            events.push_back({EventKind::MenuBack});
        } else if(menu.tapeStep) {
            if(listening.skip(menu.tapeStep)) events.push_back({EventKind::MenuConfirm});
        } else if(menu.showCover || listening.cover) {
            if(menu.showCover || launchPressed) {
                listening.cover=!listening.cover;
                events.push_back({listening.cover?EventKind::MenuConfirm:EventKind::MenuBack});
            }
        } else if(menu.changeRepeat) {
            listening.records.sequence=!listening.records.sequence;
            events.push_back({EventKind::MenuConfirm});
        } else if(menu.musicTab>=0) {
            if(listening.browse(menu.musicTab,0)) events.push_back({EventKind::MenuMove});
        } else if(launchPressed || menu.musicRow>=0) {
            if(menu.musicRow>=music::ListeningRoom::rows(listening.tab())) return;
            if(menu.musicRow>=0) listening.browse(listening.tab(),menu.musicRow);
            events.push_back({listening.choose()?EventKind::MenuConfirm:EventKind::MenuBack});
        } else if(listening.step(menu.horizontal,menu.direction)) events.push_back({EventKind::MenuMove});
        // Resolve manual input against the list that was actually visible.
        // Switching songs clears the old playhead before sequence advance.
        if(screen==Screen::ListeningRoom && !menu.changeRepeat) listening.turnOver();
        return;
    }
    if(intermission.visible()) {
        chooseIntermission(input.menu,launchPressed);
        return;
    }
    if (confirmingExit()) {
        if (input.pause || input.menu.back) {
            exitPrompt=ExitPrompt::Closed;
            events.push_back({EventKind::MenuBack});
        } else if (input.menu.secondChoice.has_value() || launchPressed) {
            const bool leave=input.menu.secondChoice.value_or(exitPrompt==ExitPrompt::Leave);
            exitPrompt=ExitPrompt::Closed;
            if(leave) {
                const bool wasExtra=extra;
                resetFlight();
                if(wasExtra) titleAction=TitleAction::Extra;
                startHeld_=input.start;
            }
            events.push_back({EventKind::MenuBack});
        } else if (input.menu.horizontal || input.menu.direction) {
            const int step=input.menu.horizontal?input.menu.horizontal:input.menu.direction;
            const auto choice=step>0?ExitPrompt::Leave:ExitPrompt::KeepFlying;
            if(choice!=exitPrompt) events.push_back({EventKind::MenuMove});
            exitPrompt=choice;
        }
        return;
    }
    if (review.open()) {
        if((input.menu.restartPractice && canRetryContact()) ||
           (input.menu.openPractice && canStudyDefeat())) {
            retryContact(input);
            return;
        }
        if (input.menu.back || input.menu.review || input.pause) {
            review.close();
            events.push_back({EventKind::MenuBack});
        } else if (input.menu.reviewFrame>=0 || input.menu.horizontal!=0) {
            const int target=input.menu.reviewFrame>=0 ? input.menu.reviewFrame : review.index()+input.menu.horizontal;
            review.seek(target);
        } else if (input.menu.direction) {
            const int cue=input.menu.direction<0?review.traceStart():review.lastIndex();
            if(review.playing() || cue!=review.index()) events.push_back({EventKind::MenuMove});
            review.seek(cue);
        } else if (input.menu.toggleReview || launchPressed) {
            review.toggle();
            events.push_back({EventKind::MenuConfirm});
        } else review.update(dt);
        return;
    }
    if (input.menu.review && canReview() && !options.open) {
        review.show(fieldWidth,FieldHeight);
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    if(screen==Screen::Title && !options.open && input.menu.titleFocus) titleAction=*input.menu.titleFocus;
    const bool titleConfirm=screen==Screen::Title && !options.open && launchPressed && !input.menu.campaign &&
        !input.menu.openExtra && !input.menu.openExpress && !input.menu.openPractice && !input.menu.training &&
        !input.menu.openMusic && !input.menu.options;
    if((input.menu.changeLanguage || (titleConfirm && titleAction==TitleAction::Language)) &&
       !options.bindings.visible() && (options.open || screen==Screen::Title)) {
        settings.language=settings.language==Language::English ? Language::Japanese : Language::English;
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    if (options.open) {
        if (options.bindings.visible() || input.menu.bindings.open) {
            const auto& menu=input.menu;
            const auto result=options.bindings.step(settings.controls,menu.bindings,menu.back || input.pause,
                                                     menu.direction,menu.horizontal);
            using Result=BindingMenu::Response;
            if(result!=Result::None)
                events.push_back({result==Result::Move?EventKind::MenuMove:
                                  result==Result::Back?EventKind::MenuBack:EventKind::MenuConfirm});
            return;
        }
        if (input.menu.back || input.menu.options || input.pause || launchPressed) {
            options.open = false;
            events.push_back({EventKind::MenuBack});
        } else if (options.step(settings,input.menu.direction,input.menu.horizontal,input.menu.setting,input.menu.settingNotch)) {
            events.push_back({EventKind::MenuMove});
        }
        return;
    }
    if(input.menu.toggleGhost && canCompareLine()) {
        bests.express.showGhost=!bests.express.showGhost;
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    if ((input.menu.options || (titleConfirm && titleAction==TitleAction::Settings)) &&
        (screen == Screen::Title || screen == Screen::Paused)) {
        options.open = true;
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    if (screen == Screen::SectorClear) {
        if(input.menu.suspend && canSuspend()) {
            intermission.failed=false;
            if(intermission.slot) {
                intermission.prompt=Intermission::Prompt::Replace;
                intermission.second=true;
                events.push_back({EventKind::MenuConfirm});
            } else intermission.write=Intermission::Write::Suspend;
            return;
        }
        if (launchPressed) {
            intermission.failed=false;
            events.push_back({EventKind::MenuConfirm});
            if (sector < FinalSector) {
                enterSector(sector + 1);
            } else {
                epilogue = true;
                bossIntro = {};
                screen = Screen::Dialogue;
                dialogueLine = 0;
                dialogueAge = 0.f;
            }
        }
        return;
    }
    const bool result = screen == Screen::GameOver || screen == Screen::Victory || screen == Screen::PracticeClear;
    if(input.menu.continueDistrict && canContinueDistrict()) {
        intermission.prompt=Intermission::Prompt::Continue;
        intermission.failed=intermission.second=false;
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    if(input.menu.relayCourse && canLearnReturns() && !input.menu.back) {
        startRelayCourse();
        startHeld_=input.start;
        bombHeld_=input.bomb;
        return;
    }
    if(input.menu.nextPractice && !input.menu.back) {
        if(const auto next=nextPractice()) {
            startRun(next->district,true,{next->start,1});
            startHeld_=input.start;
            advanceHeld_=input.advance;
            bombHeld_=input.bomb;
            return;
        }
    }
    if(screen==Screen::PracticeClear && express.entered() && input.menu.openExpress) {
        resetFlight();
        screen=Screen::PilotSelect;
        titleAction=TitleAction::Express;
        express.step=ExpressRun::Step::Select;
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    if(input.menu.techniques && ((drillIndex>=0 && (screen==Screen::Playing || screen==Screen::Paused)) ||
       (canRevisitHit() && (result || (practice && screen==Screen::Paused))))) {
        if(drillIndex<0 && hitTake_) (extra?observatoryJournal:journal)[hitTechnique]=*hitTake_;
        startDrill(drillIndex>=0 ? drillIndex : hitTechnique);
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    if (input.menu.back && training.testing() && (screen==Screen::Playing || screen==Screen::Paused)) {
        leaveTestFlight();
        startHeld_=input.start;
        return;
    }
    // A run that began at the title can represent a long flight. Keep
    // the one-press route back to the stage list for practice sessions.
    if (input.menu.back && screen==Screen::Paused && !practice && !express.entered() && !training.active()) {
        exitPrompt=ExitPrompt::KeepFlying;
        events.push_back({EventKind::MenuConfirm});
        return;
    }
    if (input.menu.back && (screen == Screen::Paused || result)) {
        const bool fromExpress=express.entered();
        const bool selectStage = !fromExpress && practice && training.lesson==Lesson::Off;
        const int stage = practiceSector;
        const auto plan = practicePlan;
        const int previousDrill=drillIndex;
        const auto previousDirectory=directory;
        const bool fromObservatory=extra;
        resetFlight();
        if(fromExpress) titleAction=TitleAction::Express;
        if (selectStage) {
            screen = Screen::PracticeSelect;
            practice = true;
            practiceSector = stage;
            practicePlan = plan;
            if(previousDrill>=0) {
                screen=Screen::TechniqueSelect;
                observatoryPage=fromObservatory;
                directory=previousDirectory;
                techniqueCursor=directory.row(practiceJournal(),previousDrill);
            }
        }
        startHeld_ = input.start;
        events.push_back({EventKind::MenuBack});
        return;
    }
    if (screen == Screen::Title) {
        if(input.menu.openMusic || (titleConfirm && titleAction==TitleAction::Music)) {
            listening={.records=listening.records};
            screen=Screen::ListeningRoom;
            events.push_back({EventKind::MenuConfirm});
        } else if(input.menu.training || (titleConfirm && titleAction==TitleAction::Training)) {
            training.lesson=Lesson::ChoosePilot;
            screen=Screen::PilotSelect;
            events.push_back({EventKind::MenuConfirm});
        } else if(input.menu.openExpress || (titleConfirm && titleAction==TitleAction::Express)) {
            express.step=ExpressRun::Step::Select;
            titleAction=TitleAction::Express;
            screen=Screen::PilotSelect;
            events.push_back({EventKind::MenuConfirm});
        } else if(input.menu.openExtra || (titleConfirm && titleAction==TitleAction::Extra)) {
            extra=true;
            sector=ExtraSector;
            beforeExtra_=difficulty;
            difficulty=Difficulty::Ultimate;
            screen=Screen::PilotSelect;
            events.push_back({EventKind::MenuConfirm});
        } else if (input.menu.openPractice || launchPressed) {
            practice = input.menu.openPractice || (titleConfirm && titleAction==TitleAction::Practice);
            practicePlan = {};
            if(!practice && intermission.slot) {
                intermission.prompt=Intermission::Prompt::Resume;
                intermission.second=false;
                intermission.failed=false;
            } else screen = practice ? Screen::PracticeSelect : Screen::DifficultySelect;
            events.push_back({EventKind::MenuConfirm});
        } else {
            const auto choice=navigateTitle(titleAction,input.menu.direction,input.menu.horizontal);
            if(choice!=titleAction) events.push_back({EventKind::MenuMove});
            titleAction=choice;
        }
        return;
    }
    if (screen == Screen::PracticeSelect) {
        if(input.menu.techniques && knownTechniques()>0) {
            screen=Screen::TechniqueSelect;
            directory={};
            const auto opening=journalStart();
            observatoryPage=opening.observatory;
            techniqueCursor=directory.row(practiceJournal(),opening.index);
            studyingTechnique=studyPaused=false;
            studyStep=0;
            studySeek={};
            events.push_back({EventKind::MenuConfirm});
            return;
        }
        if (input.menu.back) {
            screen = Screen::Title;
            practice = false;
            events.push_back({EventKind::MenuBack});
            return;
        }
        const int previous = practiceSector;
        const auto previousStart = practicePlan;
        const int choice = input.menu.practiceStage ? input.menu.practiceStage : practiceSector + input.menu.direction;
        practiceSector = std::clamp(choice, 1, ExtraSector);
        if(previous!=practiceSector) practicePlan.firstBar=1;
        const auto point=input.menu.practiceStart.value_or(practicePlan.step(input.menu.horizontal));
        practicePlan.select(point,practiceSector,input.menu.practiceBarStep);
        // A click left over from the previous row must not select a bar
        // belonging to a different opponent on the same simulation tick.
        if(previous==practiceSector && point==previousStart.start && practicePlan.direct() &&
           input.menu.practiceBar>=1 && input.menu.practiceBar<=practicePlan.barCount(practiceSector))
            practicePlan.firstBar=input.menu.practiceBar;
        if (input.menu.practiceStage || launchPressed) {
            practice = true;
            screen = practiceSector==ExtraSector ? Screen::PilotSelect : Screen::DifficultySelect;
            events.push_back({EventKind::MenuConfirm});
        } else if (practiceSector != previous || practicePlan != previousStart)
            events.push_back({EventKind::MenuMove});
        return;
    }
    if(screen==Screen::TechniqueSelect) {
        // The row stays selected when the pointer travels from the rack to
        // the viewer. Hover is silent and never starts a flight by itself.
        if(!studyingTechnique && !input.menu.direction && !input.menu.techniquePage) {
            const int pointed=input.menu.studyTechnique && input.menu.techniqueRow>=0 ?
                              input.menu.techniqueRow : input.menu.techniqueHover;
            const int row=techniqueCursor/5*5+pointed;
            if(pointed>=0 && pointed<5 && row<techniqueCount()) techniqueCursor=row;
        }
        if(input.menu.studyTechnique || (studyingTechnique && input.menu.back)) {
            studyingTechnique=!studyingTechnique && techniqueCount()>0;
            studyPaused=false;
            studyStep=0;
            studySeek={};
            events.push_back({studyingTechnique?EventKind::MenuConfirm:EventKind::MenuBack});
            return;
        }
        if(input.menu.back) {
            screen=Screen::PracticeSelect;
            events.push_back({EventKind::MenuBack});
            return;
        }
        if(!studyingTechnique && input.menu.techniques && hasBothJournals()) {
            observatoryPage=!observatoryPage;
            directory={};
            techniqueCursor=0;
            events.push_back({EventKind::MenuMove});
            return;
        }
        if(!studyingTechnique && input.menu.techniqueTurn && canTurnOpponent()) {
            const int index=techniqueAt(techniqueCursor);
            directory.turn(practiceJournal(),input.menu.techniqueTurn);
            techniqueCursor=std::max(0,directory.row(practiceJournal(),index));
            events.push_back({EventKind::MenuMove});
            return;
        }
        if(studyingTechnique && input.menu.techniques) {
            studyPaused=!studyPaused;
            studyStep=0;
            studySeek={};
            events.push_back({EventKind::MenuConfirm});
            return;
        }
        if(studyingTechnique && (input.menu.studyMark>=0 || input.menu.studyJump) && techniqueCount()>0) {
            const auto& take=practiceJournal()[techniqueAt(techniqueCursor)];
            if(input.menu.studyMark>=take.cueCount()+take.beats) return;
            studyPaused=true;
            studySeek={studySeek.serial+1,input.menu.studyMark,std::clamp(input.menu.studyJump,-1,1)};
            events.push_back({EventKind::MenuMove});
            return;
        }
        if(studyPaused && input.menu.horizontal) {
            studyStep+=input.menu.horizontal;
            return;
        }
        const int count=techniqueCount();
        const int previous=techniqueCursor;
        const int direction=input.menu.direction ? input.menu.direction : input.menu.horizontal;
        const int choice=input.menu.techniqueRow>=0 ? (techniqueCursor/5)*5+input.menu.techniqueRow :
                         techniqueCursor+direction+input.menu.techniquePage*5;
        techniqueCursor=std::clamp(choice,0,std::max(0,count-1));
        if((launchPressed || (input.menu.techniqueRow>=0 && choice<count)) && count) {
            startDrill(techniqueAt(techniqueCursor));
            startHeld_=input.start;
            events.push_back({EventKind::MenuConfirm});
        } else if(previous!=techniqueCursor) {
            studyPaused=false;
            studyStep=0;
            studySeek={};
            events.push_back({EventKind::MenuMove});
        }
        return;
    }
    if (screen == Screen::DifficultySelect) {
        if (input.menu.back) {
            screen = practice ? Screen::PracticeSelect : Screen::Title;
            events.push_back({EventKind::MenuBack});
            return;
        }
        const Difficulty previous = difficulty;
        if (input.menu.difficulty) difficulty = *input.menu.difficulty;
        else if (input.menu.direction) {
            const int index = static_cast<int>(difficultyIndex(difficulty)) + std::clamp(input.menu.direction, -1, 1);
            difficulty = allDifficulties[std::clamp(index, 0, static_cast<int>(allDifficulties.size()) - 1)];
        }
        if (launchPressed) {
            screen = Screen::PilotSelect;
            events.push_back({EventKind::MenuConfirm});
        } else if (difficulty != previous) events.push_back({EventKind::MenuMove});
        return;
    }
    if (screen == Screen::PilotSelect) {
        if (input.menu.back) {
            if(express.selected()) {
                resetFlight();
                titleAction=TitleAction::Express;
            } else if(extra || training.lesson==Lesson::ChoosePilot) {
                const auto returnTo=extra?TitleAction::Extra:TitleAction::Training;
                resetFlight();
                titleAction=returnTo;
            }
            else if(practice && practiceSector==ExtraSector) screen=Screen::PracticeSelect;
            else screen = Screen::DifficultySelect;
            events.push_back({EventKind::MenuBack});
            return;
        }
        if(input.menu.training) {
            startTestFlight();
            startHeld_=input.start;
            bombHeld_=input.bomb;
            return;
        }
        const Pilot previous = pilot;
        if (input.menu.pilot) pilot = *input.menu.pilot;
        else if (input.menu.direction) pilot = cyclePilot(pilot, input.menu.direction);
        if(input.menu.previewBomb && !launchPressed) {
            if(bombTrial.open()) bombTrial={};
            else bombTrial.start(pilot);
            events.push_back({bombTrial.open()?EventKind::MenuConfirm:EventKind::MenuBack});
        } else if(pilot!=previous && !launchPressed) {
            if(bombTrial.open()) bombTrial.start(pilot);
            events.push_back({EventKind::MenuMove});
        }
    }
    if (screen == Screen::PilotSelect || result) {
        if (launchPressed) {
            if (express.selected() || express.entered()) {
                startExpress();
            } else if (training.lesson==Lesson::ChoosePilot) {
                startTraining();
            } else if (training.lesson==Lesson::Complete) {
                resetFlight();
                screen=Screen::DifficultySelect;
                events.push_back({EventKind::MenuConfirm});
            } else if (screen == Screen::PilotSelect && !practice) {
                screen = Screen::Prologue;
                dialogueLine = 0;
                dialogueAge = 0.f;
                events.push_back({EventKind::MenuConfirm});
            } else {
                startRun(extra ? ExtraSector : practice ? practiceSector : 1, practice, practicePlan);
            }
            startHeld_ = input.start;
            advanceHeld_ = input.advance;
            bombHeld_ = input.bomb;
        }
        return;
    }
    if (onRadio()) {
        const float readingTime = std::clamp(dt, 0.f, .25f);
        if (screen == Screen::Dialogue && !epilogue) {
            bossIntro.updateDialogue(readingTime);
            enemies.front().pos.y = bossIntro.bossY();
        }
        if(input.radio.history || (radio.history && (advanceLine || input.menu.back))) {
            radio.toggle(dialogueLine,input.radio.skipHeld);
            events.push_back({radio.history ? EventKind::MenuConfirm : EventKind::MenuBack});
            return;
        }
        if(radio.history) {
            if(radio.scroll(input.radio.step,dialogueLine,input.radio.mark)) events.push_back({EventKind::MenuMove});
            return;
        }
        if(screen==Screen::Prologue && input.menu.back) {
            screen=Screen::PilotSelect;
            radio={};
            events.push_back({EventKind::MenuBack});
            return;
        }
        const bool skip=radio.skip(input.radio.skipHeld,readingTime);
        const auto lines = dialogueFor(scene(), story);
        const float reveal = dialogueLine < static_cast<int>(lines.size()) ?
            revealSeconds(pilotDialogueLine(scene(), story, pilot, dialogueLine, settings.language).text, settings.language) : 0.0f;
        dialogueAge += readingTime;
        if (advanceLine && !input.radio.skipHeld) {
            // The radio key answers every press that changes the page: 0 completes
            // the line being typed, 1 turns to the next one.
            if (dialogueAge < reveal) {
                dialogueAge = reveal;
                events.push_back({EventKind::DialogueAdvance, player.pos, 0});
                return;
            } else if (dialogueLine + 1 < static_cast<int>(lines.size())) {
                ++dialogueLine;
                dialogueAge = 0.0f;
                events.push_back({EventKind::DialogueAdvance, player.pos, 1});
                if (lines[dialogueLine].soundsFloodSiren)
                    events.push_back({EventKind::DawnSiren, player.pos});
                return;
            }
        } else if(!skip) return;
        radio={};
        if (screen == Screen::Prologue) {
            startRun(extra ? ExtraSector : 1, false);
            startHeld_ = input.start;
            advanceHeld_ = input.advance;
            bombHeld_ = input.bomb;
        } else if (epilogue) {
            screen = Screen::Victory;
            events.push_back({EventKind::Victory, player.pos});
        } else {
            launchBoss();
        }
        return;
    }
    if (screen == Screen::Paused) {
        if(input.menu.restartPractice && canRestart()) {
            if(express.flying()) startExpress();
            else startRun(practiceSector,true,practicePlan);
            startHeld_=input.start;
            bombHeld_=input.bomb;
            return;
        }
        if (input.pause || input.start) {
            const bool threats=!bullets.empty() || !enemies.empty() || training.barrier() || player.deathbombTime>0.f;
            beginReentry(threats && !bossIntro.active() && departure==0.f && arrival==0.f && finale==0.f && drillResetIn<=0.f);
        }
        return;
    }
    if (input.pause || input.lostPad) {
        pausedByDisconnect=input.lostPad;
        reentryLeft=0.f;
        screen = Screen::Paused;
        events.push_back({EventKind::Pause, player.pos});
        return;
    }
    // The count has a separate clock. A paused trace, a contact's last-chance
    // window and the warning that led to it all resume on the same next tick.
    if(reentryLeft>0.f) {
        const int previous=reentryBeat();
        reentryLeft-=std::clamp(dt,0.f,.25f);
        if(reentryLeft<=.00001f) {
            reentryLeft=0.f;
            events.push_back({EventKind::Resume,player.pos});
        } else if(reentryBeat()!=previous) {
            events.push_back({EventKind::ReentryBeat,player.pos,reentryBeat()});
        }
        return;
    }
    if(drillIndex>=0 && drillResetIn>0.f) {
        const float step=std::clamp(dt,0.f,.25f);
        if(step>=drillResetIn) startDrill(drillIndex);
        else drillResetIn-=step;
        return;
    }

    if (bossIntro.active()) {
        bossIntro.update(std::clamp(dt, 0.f, .25f), advanceLine);
        enemies.front().pos.y = bossIntro.bossY();
        if (!bossIntro.active()) player.invulnerable = std::max(player.invulnerable, phaseBreak);
        return;
    }

    if(!express.entered() && (practice || player.lives==1)) rememberPractice();
    if (bombPressed && player.bombs > 0 && finale == 0.f && arrival == 0.f && departure == 0.f &&
        (!training.active() || training.bombLive() || training.testing())) useBomb();
    for (auto& e : enemies) e.impactSent = false;
    // A slow render frame still runs small collision steps. Ignore time lost to a suspended window.
    float remaining = std::clamp(dt, 0.0f, 0.25f);
    const int currentSector = sector;
    while (remaining > 0.000001f && screen == Screen::Playing && sector == currentSector) {
        const float step = std::min(remaining, 1.0f / 60.0f);
        advance(step, input);
        remaining -= step;
        if(drillIndex>=0 && !enemies.empty()) {
            const auto& boss=enemies.front();
            const bool emitted=boss.volley!=practiceJournal()[drillIndex].volley;
            // Give the last discharge time to cross the field, including the Tide's counterattack.
            if(player.lives<3 || (emitted && boss.sequence.kind==BossSignature::None && boss.tideValve.remaining<=0.f &&
               !boss.counter.active() && !boss.aperture.active() && boss.partingScore.kind==BossSignature::None &&
               bullets.empty() && player.deathbombTime<=0.f && elapsed-bossDischarge.firedAt>=.65f)) {
                drillResetIn=.85f;
                // Phase eligibility is lost at first contact or bomb use,
                // including a rescue on the last projectile. A demonstration
                // plays with an invulnerable ghost and cannot win marks.
                if(phaseSeal.eligible && player.lives==3 && player.invulnerable<=0.f) {
                    auto& saved=(extra?observatoryJournal:journal)[drillIndex];
                    drillStreak=std::min(TechniqueTake::CleanGoal,drillStreak+1);
                    drillRecord=drillStreak>saved.perfectRun;
                    if(drillRecord) saved.perfectRun=drillStreak;
                    events.push_back({EventKind::CleanDrill,player.pos,drillStreak});
                } else drillStreak=0;
                break;
            }
        }
    }
    if(pendingFieldWidth_>0.f) setFieldWidth(pendingFieldWidth_);
}

void Game::finishPractice() {
    player.link.clear();
    enemies.clear();
    bullets.clear();
    shots.clear();
    pickups.clear();
    player.resetGrazeChain();
    player.firing = player.focused = false;
    screen = Screen::PracticeClear;
    events.push_back({EventKind::PracticeClear, player.pos});
}

float Game::transitThrust() const {
    if (departure > 0.f) return 1.f - departure / DepartureDuration;
    return arrival / ArrivalDuration;
}

void Game::advanceTransit(float dt) {
    elapsed += dt;
    sectorTime += dt;
    if (arrival > 0.f) {
        arrival = std::max(0.f, arrival - dt);
        const float remaining = arrival / ArrivalDuration;
        player.pos.y = std::lerp(Player{}.pos.y, FieldHeight + 64.f, remaining * remaining);
        return;
    }
    departure = std::max(0.f, departure - dt);
    const float travel = 1.f - departure / DepartureDuration;
    player.pos.y = std::lerp(departureStartY_, -105.f, travel * travel);
    if (departure == 0.f) {
        if (practice) finishPractice();
        else {
            if(!extra) report.complete(bests,difficulty,sector,sectorScore());
            screen = Screen::SectorClear;
        }
    }
}

void Game::advance(float dt, const Input& input) {
    if (departure > 0.f || arrival > 0.f) {
        advanceTransit(dt);
        return;
    }
    bossIntro.updateCombat(dt);
    if (player.deathbombTime > 0.0f) {
        // Resolve contact before ships, stage boundaries or boss health can advance.
        player.deathbombTime = std::max(0.0f, player.deathbombTime - dt);
        if (player.deathbombTime == 0.0f) hurtPlayer();
        return;
    }
    elapsed += dt;
    if(express.flying()) {
        advanceExpress(dt,input);
        return;
    }
    if(training.active()) {
        advanceTraining(dt,input);
        return;
    }
    if(practicePlan.interceptor() && drillIndex<0 && midbossCleared()) {
        // Let the defeated interceptor climb out before the departure. The
        // back half of the route and its formations never start in this mode.
        sectorTime+=dt;
        moveEnemies(dt,0.f);
        if(enemies.empty()) {
            departure=DepartureDuration;
            departureStartY_=player.pos.y;
            player.firing=player.focused=false;
            shots.clear();
        }
        return;
    }
    if (midbossState_ == MidbossState::Clearing || midbossActive()) {
        midbossFlightTime_ += dt;
    } else {
        const float previous = sectorTime;
        sectorTime += dt;
        if (sector==4 && bossPhase==0 && midbossCleared()) updateTidePrimer(previous,dt);
        if (bossPhase == 0 && midbossState_ == MidbossState::Ahead && previous <= interceptionTime() && sectorTime >= interceptionTime()) {
            midbossState_ = MidbossState::Clearing;
            sectorTime = interceptionTime();
            signal.syncing = false;
        }
    }
    if (finale > 0.0f) {
        const float previous = finale;
        finale = std::max(0.0f, finale - dt);
        const auto crossed = [&](float beat) { return previous > BossFinale - beat && finale <= BossFinale - beat; };
        if (crossed(BossRuptureTime)) events.push_back({EventKind::BossRupture, wreck, sector});
        if (sector == 2 && crossed(ViaductRelightTime)) events.push_back({EventKind::ViaductPowerRestored, {}, sector});
        if (crossed(BossCoreBurstTime)) events.push_back({EventKind::BossCoreBurst, wreck, sector});
        if (finale == 0.0f) {
            departure = DepartureDuration;
            departureStartY_ = player.pos.y;
            player.firing = player.focused = false;
            shots.clear();
            pickups.clear();
            return;
        }
    }
    if (midbossState_ == MidbossState::Clearing) {
        if ((enemies.empty() && bullets.empty()) || midbossFlightTime_ >= WithdrawalLimit) {
            midbossState_ = MidbossState::Engaged;
            beginBossDialogue();
            return;
        }
    } else if (bossPhase == 0 && !midbossActive()) {
        if (sectorTime >= roadDuration()) withdrawing = true;
        if (withdrawing && ((enemies.empty() && bullets.empty()) || sectorTime >= roadDuration() + WithdrawalLimit)) {
            withdrawing = false;
            beginBossDialogue();
            return;
        }
        // Let the last wave enter the field before the interception orders everyone offscreen.
        const bool roadOpen = midbossCleared() || sectorTime < interceptionTime() - .8f;
        if (roadOpen && sectorTime >= nextFormation_ && sectorTime < roadDuration() - 2.0f) spawnFormation();
    }

    advanceFlight(dt,input);
}

void Game::advanceFlight(float dt,const Input& input) {
    phaseBreak = std::max(0.0f, phaseBreak - dt);
    bombFlash = std::max(0.0f, bombFlash - dt);
    collection.remaining=std::max(0.f,collection.remaining-dt);
    player.invulnerable = std::max(0.0f, player.invulnerable - dt);
    if (player.grazeChain > 0) {
        player.chainTime -= dt;
        if (player.chainTime <= 0.00001f) player.resetGrazeChain();
    }
    if (player.link.count > 0) {
        player.link.remaining -= dt;
        if (player.link.remaining <= .00001f) player.link.clear();
    }
    player.focused = input.focus;
    player.firing = settings.firing(input.fire) && finale == 0.f;
    const float length = std::max(1.0f, std::hypot(input.moveX, input.moveY));
    const float travel = dt * (input.focus ? PlayerFocusSpeed : PlayerCruiseSpeed);
    const Vec2 playerStart = player.pos;
    Vec2 drift{};
    const auto& pressure=bossDischarge.attack.signature;
    if(pressure.kind==BossSignature::Maelstrom && pressure.distinctFigures && bossDischarge.beat==1 &&
       phaseBreak==0.f && finale==0.f) {
        const float age=elapsed-bossDischarge.firedAt;
        const float stroke=pressure.pumpStroke(age)-pressure.pumpStroke(age-dt);
        if(stroke>0.f) {
            const auto flow=pressure.pumpOffset();
            drift={flow.x*stroke,flow.y*stroke};
        }
    }
    player.pos.x = clampPlayerX(player.pos.x + input.moveX / length * travel+drift.x, fieldWidth);
    player.pos.y = std::clamp(player.pos.y + input.moveY / length * travel+drift.y, 14.0f, FieldHeight - 15.0f);
    fireTimer_ = std::max(0.0f, fireTimer_ - dt);
    if(player.firing) {
        if(fireTimer_<=0.f) firePlayerVolley();
        // A single tick at cruise is enough to release the wings. Do not
        // borrow a beat from either the primary guns or the power cores.
        if(player.wingsReady && !player.focused) {
            player.wingsReady=false;
            wingVolley(pilot,player.pos,[&](PlayerShot shot){shots.push_back(shot);});
            if(training.testing()) ++testFlight.volleys;
            events.push_back({EventKind::WingVolley,player.pos});
        }
    }
    if(!training.active()) moveEnemies(dt,(player.pos.y-playerStart.y)/std::max(.0001f,dt));
    for(auto& enemy:enemies) if(enemy.instruments.id || enemy.releasedInstruments.id) moveInstruments(enemy,dt);
    for (auto& bomb : bombsInFlight) advanceBomb(bomb, dt);
    std::erase_if(bombsInFlight, [](const BombAttack& b) {
        return b.age >= b.strikes[b.count - 1].delay + BombAfterglow;
    });
    updateShots(dt);
    if (screen == Screen::Playing) updateThreats(dt, playerStart);
    if (screen == Screen::Playing && player.deathbombTime == 0.0f && finale == 0.0f) {
        if (!training.active() && !express.entered() && !midbossActive() && midbossState_ != MidbossState::Clearing) updateSignal(dt);
        updatePickups(dt);
    }
}

void Game::firePlayerVolley() {
    const auto shot = [&](float offset, float lateralSpeed, float speed = 840.f, ShotKind kind = ShotKind::Lance) {
        shots.push_back({{player.pos.x + offset, player.pos.y - 12.f}, {lateralSpeed, -speed}, kind});
    };
    const bool focused = player.focused;
    const int extra = volleysUntilSupport_ == 0 ? player.power - 1 : 0;
    switch (pilot) {
    case Pilot::Nagi:
        fireTimer_ = .08f;
        for (float side : {-1.f, 1.f}) shot(side * (focused ? 5.f : 10.f), side * (focused ? 0.f : 20.f));
        if (extra == 1 || extra == 3) shot(0.f, 0.f);
        if (extra >= 2) {
            for (float side : {-1.f, 1.f})
                shot(side * (focused ? 11.f : 16.f), side * (focused ? 0.f : 125.f));
        }
        break;
    case Pilot::Kohaku: {
        fireTimer_ = .115f;
        const int rays = 3 + extra;
        for (int i = 0; i < rays; ++i) {
            const float lane = 2.f * i / (rays - 1) - 1.f;
            shot(lane * 5.f, lane * (focused ? 45.f : 315.f), 765.f, ShotKind::Fan);
        }
        break;
    }
    case Pilot::Shion: {
        fireTimer_ = .095f;
        shot(0.f, 0.f);
        const int seekers = 1 + extra;
        const float rail = volleysUntilSupport_ % 2 == 0 ? -1.f : 1.f;
        for (int i = 0; i < seekers; ++i) {
            const float lane = seekers == 1 ? rail : 2.f * i / (seekers - 1) - 1.f;
            shot(lane * (focused ? 5.f : 11.f), lane * (focused ? 20.f : 115.f), 565.f, ShotKind::Seeker);
        }
        break;
    }
    }
    // Every fourth volley brings the power cores' support bank online.
    volleysUntilSupport_ = volleysUntilSupport_ == 0 ? 3 : volleysUntilSupport_ - 1;
    events.push_back({EventKind::PlayerShot, player.pos});
}

void Game::dropPickup(Vec2 position,PickupKind kind,bool sweep) {
    if (position.y < 0.f || position.y > FieldHeight) return;
    position.x = clampPlayerX(position.x, fieldWidth);
    pickups.push_back({.pos=position,.attracted=sweep,.kind=kind,.swept=sweep});
}

void Game::dropSupplyPair(Vec2 position,bool sweep) {
    const float edge = clampPlayerX(0.f, fieldWidth);
    const float spread = std::min(15.f, fieldWidth * .5f - edge);
    const float left = std::clamp(position.x - spread, edge, fieldWidth - edge - 2.f * spread);
    dropPickup({left, position.y}, PickupKind::Power,sweep);
    dropPickup({left + 2.f * spread, position.y}, PickupKind::Bomb,sweep);
}

void Game::creditPickup(const Pickup& item) {
    switch (item.kind) {
    case PickupKind::Power:
        if (player.power < MaxPower) {
            ++player.power;
            volleysUntilSupport_ = 0;
            events.push_back({EventKind::PowerCollected, player.pos, player.power});
        } else {
            awardScore(MaxPowerBonus);
            events.push_back({EventKind::PowerMaxBonus, player.pos, MaxPowerBonus});
        }
        break;
    case PickupKind::Bomb:
        if (player.bombs < MaxBombs) {
            ++player.bombs;
            events.push_back({EventKind::BombCollected, player.pos, player.bombs});
        } else {
            awardScore(FullBombBonus);
            events.push_back({EventKind::ScoreCollected, player.pos, FullBombBonus});
        }
        break;
    case PickupKind::Score: {
        const int value=ScorePickupValue*item.scoreMultiplier;
        awardScore(value);
        events.push_back({EventKind::ScoreCollected, player.pos, value});
        break;
    }
    }
}

void Game::closePickupField() {
    // Radio cuts and the final explosion remove the playfield. A supply
    // already steered to this ship must arrive exactly once, even on that beat.
    for(const auto& item:pickups) if(item.attracted) creditPickup(item);
    pickups.clear();
}

Vec2 Pickup::approach(Vec2 delta,float distance,float width) const {
    if(distance<=.001f) return {};
    // Opposing banks keep a paired core and bomb apart on their way in.
    // Taper the turn at the rim and at the hull so it cannot orbit the pilot.
    const float room=std::min({pos.x,width-pos.x,pos.y,FieldHeight-pos.y});
    const float bank=(kind==PickupKind::Bomb?-.36f:kind==PickupKind::Power?.36f:.24f)*
        std::clamp(std::min((distance-28.f)/105.f,room/60.f),0.f,1.f);
    const float length=distance*std::sqrt(1.f+bank*bank);
    return {(delta.x-bank*delta.y)/length,(delta.y+bank*delta.x)/length};
}

void Game::updatePickups(float dt) {
    constexpr float collectionRadius=14.f;
    const float attractionRadius=player.focused?84.f:46.f;
    std::erase_if(pickups,[&](Pickup& item) {
        item.age+=dt;
        const bool rising=item.age<Pickup::Ejection;
        if(!item.attracted || (item.swept && rising))
            item.pos.y+=std::min(138.f,-50.f+215.f*item.age)*dt;
        if(!item.attracted) {
            const int tier=player.collectionTier();
            const bool reached=overlaps(item.pos,player.pos,attractionRadius);
            const bool forward=player.pos.y<=Pickup::Front && item.visible(fieldWidth);
            const bool boost=item.kind==PickupKind::Score &&
                RainCollection::reaches(player.pos,item.pos,fieldWidth,FieldHeight,tier);
            // Lock the entire visible field on crossing, even if the pilot
            // retreats immediately. Fresh drops still lift off their carriers.
            item.swept=forward && !reached;
            item.attracted=reached || forward || (boost && !rising);
            if(item.attracted && item.kind==PickupKind::Score && (boost || forward))
                item.scoreMultiplier=tier;
        }
        if(!item.attracted) return item.pos.y>FieldHeight+12.f;
        if(item.swept && rising && !overlaps(item.pos,player.pos,attractionRadius)) return false;
        const Vec2 delta{player.pos.x-item.pos.x,player.pos.y-item.pos.y};
        const float distance=std::hypot(delta.x,delta.y);
        const float speed=510.f+120.f*(item.scoreMultiplier-1);
        const float travel=(item.swept?std::max(850.f,speed):speed)*dt;
        if(distance>collectionRadius+travel) {
            if(item.swept) {
                const auto along=item.approach(delta,distance,fieldWidth);
                item.pos.x+=along.x*travel;
                item.pos.y+=along.y*travel;
            } else {
                item.pos.x+=delta.x*travel/distance;
                item.pos.y+=delta.y*travel/distance;
            }
            return false;
        }
        creditPickup(item);
        return true;
    });
}

void Game::updateSignal(float dt) {
    if (sector != 2 && sector != 4) return;
    if (signal.confirmed > 0.0f || signal.expired > 0.0f) {
        signal.confirmed = std::max(0.0f, signal.confirmed - dt);
        signal.expired = std::max(0.0f, signal.expired - dt);
        if (signal.confirmed == 0.0f && signal.expired == 0.0f) signal = {};
        return;
    }

    if (signalReceived_ || sectorTime < SignalOpen) return;
    if (sectorTime >= SignalClose) {
        if (signal.kind != SignalKind::None) {
            signal.expired = 0.65f;
            signal.progress = 0.0f;
            signal.syncing = false;
        }
        return;
    }
    if (signal.kind == SignalKind::None) {
        signal.kind = sector == 2 ? SignalKind::Carriage : SignalKind::Sluice;
        signal.pos = sector == 2 ? Vec2{fieldWidth * 0.32f, 472.0f} : Vec2{fieldWidth * 0.68f, 456.0f};
    }
    tuneSignal(dt);
}

void Game::tuneSignal(float dt) {
    signal.syncing = player.focused && overlaps(player.pos, signal.pos, signal.radius);
    if (signal.syncing) {
        signalGrace_ = 0.30f;
        signal.progress += dt / SignalHold;
        if (signal.progress >= 1.0f - 0.000001f) {
            signalReceived_ = true;
            if (!practice) {
                if (sector == 2) story.carriageVoice = true;
                else story.gateLink = true;
            }
            signal.progress = 1.0f;
            signal.syncing = false;
            signal.confirmed = 1.6f;
            events.push_back({EventKind::SignalAcquired, signal.pos});
        }
    } else {
        // A short dodge keeps the tuning intact. Beyond that grace period,
        // the station fades over two seconds from a full lock.
        const float graceUsed = std::min(dt, signalGrace_);
        signalGrace_ -= graceUsed;
        signal.progress = std::max(0.0f, signal.progress - (dt - graceUsed) * 0.5f);
    }
}

#include "RelayCourse.inl"
#include "FlightTraining.inl"
#include "TestFlight.inl"
#include "ExpressRun.inl"
#include "PracticeReturn.inl"
#include "PatrolRoutes.inl"

void Game::spawnFormation() {
    const int wave = formation_++;
    const auto waveStart = enemies.size();
    const int side = wave % 2 == 0 ? 1 : -1;
    constexpr std::array districtBeats{3.f, 2.8f, 2.55f, 3.15f, 2.9f, 2.40f};
    constexpr std::array rankCadence{1.14f, 1.f, .92f, .80f, .69f};
    const float interval = districtBeats[sector - 1] * rankCadence[difficultyIndex(difficulty)];
    const float scheduled = nextFormation_;
    nextFormation_ += interval;
    // Formation slots are authored on a 480-unit grid and distributed across the arena.
    auto spawn = [&](EnemyKind kind, float slotX, float y, int index, bool opensInboard=false) {
        auto& enemy = enemies.emplace_back(makeEnemy(kind, {fieldWidth * (slotX / 480.0f), y}, wave + index, sector, difficulty));
        if (kind == EnemyKind::Relay) {
            enemy.relayId = nextRelayId_++;
            enemy.opensInboard = opensInboard;
        }
        if(kind==EnemyKind::Scout || kind==EnemyKind::Lancer) {
            // Sister ships at equal distances from the nave or signal mast
            // answer together. On the railway and at the pump the charge
            // instead travels from one flank to the other in formation order.
            const float shoulder=std::abs(slotX-240.f)/240.f;
            const float pass=(1.f+side*(slotX-240.f)/240.f)*.5f;
            const float phrasing=sector==2 || sector==4 ? pass : shoulder;
            enemy.shotTimer=std::max(warningTime(difficulty,kind,sector,1,0),.80f+.40f*phrasing);
        }
    };
    auto wedge = [&](float center, int count) {
        for (int i = 0; i < count; ++i) {
            const float slot = static_cast<float>(i) - (count - 1) * 0.5f;
            spawn(EnemyKind::Scout, center + slot * 43.0f, -20.0f - std::abs(slot) * 19.0f, i);
        }
    };
    if(express.flying()) {
        // Two groups for every ticket. The first bank descends on the
        // same side as the gold pickup. Its reply comes from across the rail.
        const int ticket=wave/2, leg=ticket/5;
        const bool reply=wave%2!=0;
        const int flank=express.path(.0f,480.f).x<240.f ? -1 : 1;
        const float bank=240.f+flank*104.f;
        const float opposite=480.f-bank;
        nextFormation_=scheduled+3.f;
        if(!reply) {
            if(leg==2 && ticket%2==0) spawn(EnemyKind::Warden,opposite,-32,6);
            else if(leg>0) spawn(EnemyKind::Lancer,opposite,-29,6);
            if(ticket%3==2) {
                spawn(EnemyKind::Relay,bank,-31,0,true);
                for(int i:{-1,1}) spawn(EnemyKind::Scout,bank+i*58.f,-73,2+i);
            } else {
                wedge(bank,3+leg);
            }
        } else if(leg==0) {
            spawn(EnemyKind::Lancer,opposite,-28,0);
            wedge(bank,3);
        } else if(ticket%2!=0) {
            spawn(EnemyKind::Relay,opposite,-26,0);
            for(int i:{-1,1}) spawn(EnemyKind::Lancer,bank+i*56.f,-40-(i+1)*27.f,3+i);
        } else {
            for(int i=0;i<4+leg;++i) {
                const float offset=i-(3+leg)*.5f;
                spawn(i%3==1?EnemyKind::Lancer:EnemyKind::Scout,
                      240.f+flank*offset*62.f,-20.f-i*22.f,i);
            }
        }
        traffic::route(enemies,waveStart,sector,fieldWidth);
        return;
    }
    if (sector == 1) {
        // Let the first ring reach the pilot before the intercept calls
        // the patrol home. Trade slots with the pair, not an extra wave.
        const int slot=wave==1 ? 3 : wave==3 ? 1 : wave%4;
        switch (slot) {
        case 0: wedge(240.0f, wave == 0 ? 3 : 5); break;
        case 1: spawn(EnemyKind::Lancer, 145.0f, -24.0f, 0); spawn(EnemyKind::Lancer, 335.0f, -65.0f, 1); break;
        case 2: wedge(175.0f, 4); break;
        case 3: spawn(EnemyKind::Relay, 275.0f, -27.0f, 0,wave==1); break;
        }
    } else if (sector == 2) {
        // The first escort comes before the lancer screen for the same reason.
        const int slot=wave==1 ? 2 : wave==2 ? 1 : wave%3;
        switch (slot) {
        case 0:
            for (int i = 0; i < 5; ++i)
                spawn(EnemyKind::Scout, 240.0f + side * (25.0f + 32.0f * i), -22.0f - i * 24.0f, i);
            spawn(EnemyKind::Lancer, 240.0f - side * 112.0f, -34.0f, 5);
            break;
        case 1:
            spawn(EnemyKind::Lancer, 100.0f, -32.0f, 0);
            spawn(EnemyKind::Lancer, 240.0f, -78.0f, 1);
            spawn(EnemyKind::Lancer, 380.0f, -32.0f, 2);
            break;
        case 2:
            spawn(EnemyKind::Relay, 240.0f, -25.0f, 0,wave==1);
            spawn(EnemyKind::Scout, 145.0f, -52.0f, 1);
            spawn(EnemyKind::Scout, 335.0f, -52.0f, 2);
            break;
        }
    } else if (sector == 3) {
        // Paired relay crossfire and wide lancer screens leave different lanes open each wave.
        switch (wave % 4) {
        case 0:
            spawn(EnemyKind::Relay, 127.0f, -22.0f, 0, wave==0);
            spawn(EnemyKind::Relay, 353.0f, wave==0 ? -103.f : -63.f, 1);
            break;
        case 1: wedge(240.0f, 7); break;
        case 2:
            for (int i = 0; i < 4; ++i)
                spawn(EnemyKind::Lancer, 76.0f + 108.0f * i, -26.0f - (i % 2) * 54.0f, i);
            break;
        case 3:
            spawn(EnemyKind::Relay, 240.0f + 85.0f * side, -24.0f, 0);
            wedge(240.0f - 85.0f * side, 4);
            break;
        }
    } else if (sector == 4) {
        // A switching relay closes the floodgate. Learn its single clear lane
        // before crossing the flanking guns and the cathedral's double gates.
        switch (wave % 4) {
        case 0:
            spawn(EnemyKind::Relay, 174.0f, -29.0f, 0);
            break;
        case 1:
            spawn(EnemyKind::Lancer, 95.0f, -28.0f, 0);
            spawn(EnemyKind::Lancer, 385.0f, -82.0f, 1);
            break;
        case 2:
            spawn(EnemyKind::Relay, 306.0f, -26.0f, 0);
            spawn(EnemyKind::Scout, 207.0f, -62.0f, 1);
            spawn(EnemyKind::Scout, 405.0f, -62.0f, 2);
            break;
        case 3:
            wedge(156.0f, 4);
            spawn(EnemyKind::Lancer, 357.0f, -46.0f, 4);
            break;
        }
    } else if(extra) {
        // The observatory's survey wings expose one flank, then close that
        // side with a second, staggered pass after the astrolabe intercept.
        const bool returnPass=midbossCleared();
        const int bank=(wave/4)%2 ? -1 : 1;
        switch(wave%4) {
        case 0:
            wedge(240.f-76.f*bank,5);
            spawn(EnemyKind::Relay,240.f+134.f*bank,-40.f,6,wave==0);
            break;
        case 1:
            for(int i=0;i<4;++i)
                spawn(EnemyKind::Lancer,240.f+bank*(i*66.f-99.f),-19.f-25.f*i,i);
            spawn(EnemyKind::Warden,240.f-172.f*bank,-86.f,5);
            break;
        case 2:
            spawn(EnemyKind::Relay,116.f,-22.f,0);
            spawn(EnemyKind::Relay,364.f,-82.f,1);
            wedge(240.f,returnPass?5:3);
            break;
        default:
            wedge(240.f+80.f*bank,5);
            spawn(returnPass?EnemyKind::Warden:EnemyKind::Lancer,240.f-154.f*bank,-37.f,5);
            break;
        }
    } else {
        // Cathedral escorts rotate in shifts: a relay holds one side while
        // the next formation leaves a lane through the other half of the nave.
        switch (wave % 3) {
        case 0:
            spawn(EnemyKind::Relay, 240.0f + side * 105.0f, -26.0f, 0, wave==0);
            wedge(240.0f - side * 105.0f, 3);
            break;
        case 1:
            spawn(EnemyKind::Lancer, 116.0f, -30.0f, 0);
            spawn(EnemyKind::Lancer, 364.0f, -88.0f, 1);
            break;
        case 2: wedge(240.0f, 7); break;
        }
    }

    if (difficulty == Difficulty::Easy) {
        if (enemies.size() > waveStart + 1) enemies.pop_back();
        traffic::route(enemies,waveStart,sector,fieldWidth);
        return;
    }

    int escorts;
    switch (difficulty) {
    case Difficulty::Normal:
        // Give sparse patrols an escort, after the district's opening formation.
        escorts = wave > 0 && enemies.size() - waveStart <= 3 ? (sector == 4 ? 2 : 1) : 0;
        break;
    case Difficulty::Hard:   escorts = 1 + wave % 2; break;
    case Difficulty::Savage: escorts = 2 + wave % 2; break;
    case Difficulty::Ultimate: escorts = 4 + wave % 2 + (midbossCleared() ? 1 : 0); break;
    default: return;
    }

    // The first patrol comes from the left. The first wave due after the
    // post-interception marker brings its counterpart from the right.
    const float secondPatrolTime = interceptionTime() + 3.f;
    const bool secondPatrol = scheduled >= secondPatrolTime && scheduled - interval < secondPatrolTime;
    const bool warden = difficulty == Difficulty::Ultimate && (wave == 1 || secondPatrol);
    const int leadFlank = warden ? (wave == 1 ? -1 : 1) : side;
    for (int i = 0; i < escorts; ++i) {
        // Pairs enter from the shoulders in sequence, moving inward on each row.
        const int row = i / 2;
        const int flank = i % 2 == 0 ? leadFlank : -leadFlank;
        const float slot = 240.f + flank * (178.f - 43.f * row);
        const float height = -83.f - 42.f * row - 24.f * (i % 2);
        EnemyKind kind = EnemyKind::Scout;
        if (i == 0 && warden) kind = EnemyKind::Warden;
        if (i == 2 && (wave + sector) % 2 == 0) kind = EnemyKind::Lancer;
        spawn(kind, slot, height, 8 + i);
    }
    traffic::route(enemies,waveStart,sector,fieldWidth);
}

void Game::updateTidePrimer(float previous,float dt) {
    // Let the retreating midboss clear the foreground before the pump lights up.
    constexpr float trigger=MidbossTime+1.15f;
    if (previous<trigger && sectorTime>=trigger) {
        tidePrimer.pattern=AttackPattern::Signature;
        tidePrimer.duration=1.28f*difficultyTuning(difficulty).warningTime;
        auto& plan=tidePrimer.signature;
        plan.kind=BossSignature::Spillway;
        plan.fullField=false; // The district pump demonstrates its own nozzles during the approach.
        plan.phase=plan.beats=1;
        plan.side=player.pos.x<fieldWidth*.5f ? 1 : -1;
        plan.width=fieldWidth; plan.height=FieldHeight;
        plan.focus=player.pos; plan.difficulty=difficulty;
        events.push_back({.kind=EventKind::SignatureWarning,.pos=plan.anchor(0),.value=sector,.signature=plan.kind});
        return;
    }
    if (tidePrimer.pattern==AttackPattern::Signature) {
        tidePrimer.progress+=dt/tidePrimer.duration;
        if (tidePrimer.progress>=1.f) {
            fireSignatureBeat(tidePrimer.signature,0);
            tidePrimer={};
        }
    }
}

#include "PatrolSalvo.inl"
#include "ShotContact.inl"
#include "BossNormalFlight.inl"

#include "SignatureCounterFlight.inl"

static void recallBatteryWing(Enemy& enemy) {
    auto& rack=enemy.battery;
    if(!rack.deployed()) return;
    for(int slot=0;slot<rack.carriers();++slot) {
        if(!rack.alive(slot)) continue;
        const auto pose=rack.carrierCourse(slot).sample(rack.carrierTravel());
        const Vec2 bearing{-std::sin(pose.angle),std::cos(pose.angle)};
        enemy.recoverDrone(pose.nose,bearing,slot,slot ? 1 : -1,rack.carrierSize(),
                           rack.carrierHp[slot],rack.maxCarrierHp(),rack.armoured(slot),DistrictBattery::DockTime);
        rack.dockingLeft=DistrictBattery::DockTime;
    }
    rack.flightAge=-1.f;
    rack.stationed=false;
}

static bool aimedWingFor(const AttackTell& tell,Difficulty rank) {
    if(tell.pattern!=AttackPattern::Fan || tell.interceptionMount) return false;
    if(tell.mountSector==2) return true; // Raven's aimed feather banks.
    if(tell.mountSector!=1) return false;
    // Keep the signal lamps on their fixed rail when a neighbouring stroke
    // needs the crossing. A guarded shutter must not inherit a hunting wing.
    return !shiftsFieldGate(rank,EnemyKind::Boss,1,tell.mountBeat+1) &&
           !shiftsFieldGate(rank,EnemyKind::Boss,1,tell.mountBeat-1);
}

void Game::moveEnemies(float dt,float pilotVelocityY) {
    for (Enemy& e : enemies) {
        const auto previous=e.pos;
        ShotContact::sampleDrones(e,true,!shots.empty());
        for(auto& returning:e.returningDrones) returning.age+=dt;
        std::erase_if(e.returningDrones,[](const auto& flight){return flight.age>=flight.duration || !flight.hp;});
        const bool awaitingLock=drillIndex>=0 && e.volley==practiceJournal()[drillIndex].volley && e.tell.pattern==AttackPattern::None;
        if (!awaitingLock) e.age += dt;
        if(e.relayId) e.relayWindow.step(dt);
        e.flash = std::max(0.0f, e.flash - dt);
        if (e.tideValve.remaining>0.f) {
            const bool wasOpen=e.tideValve.open();
            e.tideValve.remaining=std::max(0.f,e.tideValve.remaining-dt);
            if (!wasOpen && e.tideValve.open())
                events.push_back({EventKind::ValveOpen,e.tideValve.position(e.pos),sector});
        }
        e.tideValve.hitFlash=std::max(0.f,e.tideValve.hitFlash-dt);
        if (midbossState_ == MidbossState::Clearing) {
            // Escorts peel out of the centre before the pilot opens a channel.
            e.retreat = true;
            e.leaving += dt;
            const float side = e.pos.x < fieldWidth * .5f ? -1.f : 1.f;
            e.pos.x += side * (130.f + 180.f * e.leaving) * dt;
            e.pos.y -= 100.f * dt;
        } else if (e.kind == EnemyKind::Midboss) {
            if (e.retreat) {
                MidbossExit::advance(e,sector,dt);
            } else {
                e.pos=interceptionPosition(e.age,sector,fieldWidth);
            }
        } else if (e.kind == EnemyKind::Boss) {
            const float amplitude = fieldWidth * 0.12f;
            // Hold the recorded emitter in place during the drill's short count-in.
            if(!awaitingLock) {
                e.pos.y=std::min(BossHoverY,e.pos.y+dt*BossEntrySpeed);
                bossDriftPhase_+=guardianDriftRate(fieldWidth)*dt;
            }
            e.pos.x = fieldWidth * 0.5f + amplitude * std::sin(bossDriftPhase_);
        } else if (e.kind==EnemyKind::Warden && (withdrawing || e.age>=traffic::GuardEnd)) {
            e.retreat=true;
            e.pos.x+=(e.origin.x<fieldWidth*.5f?-108.f:108.f)*dt;
            e.pos.y-=195.f*dt;
        } else {
            if(e.kind==EnemyKind::Lancer || e.kind==EnemyKind::Relay) {
                e.retreat=withdrawing || e.age>traffic::exitTime(e);
                if(withdrawing) e.leaving+=dt;
            }
            e.pos=traffic::flight(e,e.age,sector,fieldWidth);
        }
        if(dt>0.f) e.flightVelocity={(e.pos.x-previous.x)/dt,(e.pos.y-previous.y)/dt};
        e.flightBank=steerAirframe(e,dt);
        if (e.pos.y < 25.0f || e.pos.y > FieldHeight - 92.0f || e.retreat || withdrawing || phaseBreak > 0.0f) {
            e.tell = {};
            e.sequence = {};
            recallBatteryWing(e);
            e.battery = {};
            e.releasedBattery = {};
            recallInstruments(e);
            continue;
        }
        if (e.kind==EnemyKind::Boss && sector==3 && !e.techniqueActive && e.hp>0 &&
            e.pos.y>=BossHoverY-10.f && drillIndex<0) moveFunnels(e,dt);
        e.shotTimer -= dt;
        e.battery.dockingLeft=std::max(0.f,e.battery.dockingLeft-dt);
        if(e.battery.deployed()) {
            e.battery.flightAge+=dt;
            for(auto& flash:e.battery.carrierFlash) flash=std::max(0.f,flash-dt);
        }
        else if(e.battery.issued && e.battery.dockingLeft==0.f &&
                (e.battery.running() || (e.tell.pattern!=AttackPattern::None &&
                 DistrictBattery::responses(int(difficulty),e.volley)>0))) {
            if(!e.battery.running()) e.battery.aimedWing=aimedWingFor(e.tell,difficulty);
            e.battery.launch(e.pos,player.pos);
        }
        if(e.techniqueActive) updateCounter(e,dt);
        if(e.partingScore.kind!=BossSignature::None) continue;
        if(e.battery.running()) updateBattery(e,dt);
        if (e.sequence.kind != BossSignature::None) {
            const float previousAge=e.sequenceAge;
            e.sequenceAge += dt;
            const float progress=e.sequence.beatProgress(e.nextBeat,e.sequenceAge);
            if(signalWater::active(e.sequence) && e.nextBeat==1) {
                const float open=signalWater::openingTime(e.sequence);
                if(previousAge<open && e.sequenceAge>=open)
                    events.push_back({.kind=EventKind::InstrumentOpening,.pos=e.sequence.anchor(0),.signature=e.sequence.kind});
            }
            if (isObservatoryArt(e.sequence.kind)) {
                const float previous=e.sequence.beatProgress(e.nextBeat,previousAge);
                if (e.sequence.markedOpeningBeat(e.nextBeat,previous)!=e.sequence.markedOpeningBeat(e.nextBeat,progress)) {
                    events.push_back({.kind=EventKind::ObservatoryLock, .pos=e.sequence.anchor(e.nextBeat), .value=sector,
                                      .impactTarget=e.kind, .signature=e.sequence.kind, .beat=e.nextBeat, .bossPhase=phaseOf(e.kind)});
                }
            }
            if (progress>=1.f) {
                fireSignatureBeat(e.sequence,e.nextBeat++,&e);
                if (e.nextBeat == e.sequence.beats) {
                    if(e.sequence.mobileCounter && !(e.sequence.liveAmmunition && e.sequence.kind==BossSignature::BinaryStar)) {
                        e.partingScore=e.sequence; e.partingStep=e.partingRetries=0;
                        e.partingWait=std::max(e.sequence.recoveryAfterLastBeat(),e.tideValve.remaining);
                    }
                    e.sequence = {};
                } else cueCounter(e,e.sequence,e.nextBeat,e.sequence.delay(e.nextBeat)-e.sequence.delay(e.nextBeat-1));
            }
            if (e.sequence.kind!=BossSignature::None || e.partingScore.kind!=BossSignature::None) continue;
        }
        // Only the captured score and its remaining beats may play in a single-technique flight.
        if(drillIndex>=0 && e.volley!=practiceJournal()[drillIndex].volley) continue;
        const int phase=phaseOf(e.kind);
        const float duration = drillIndex>=0 ? practiceJournal()[drillIndex].warning :
            warningTime(difficulty, e.kind, sector, phase, e.volley, e.techniqueActive);
        if (e.shotTimer <= duration) {
            if (e.tell.pattern == AttackPattern::None) {
                // Apply a deferred field size between scores, before lighting
                // the next draw. Both actions can occur in this same tick.
                if(pendingFieldWidth_>0.f) setFieldWidth(pendingFieldWidth_);
                AttackTell next;
                if(drillIndex>=0) {
                    next.pattern=AttackPattern::Signature;
                    next.duration=duration;
                    next.signature=practiceJournal()[drillIndex].plan(fieldWidth,FieldHeight);
                } else {
                    next=planVolley(e,duration);
                }
                // A drill remembers the technique and loadout; both modes draw a
                // fresh route. Only commit the draw when its warning can appear.
                const bool draw=isEncore(next.signature.kind) ||
                                (isObservatoryArt(next.signature.kind) && next.signature.orderedPreviewCount());
                if(draw) next.signature.routeVariant=routeBags_[sector-1].peek(routeRandom_);
                if(drillIndex<0 && routeOccupied(next,player.pos,bullets)) {
                    e.shotTimer=duration+.10f;
                    continue;
                }
                e.tell=next;
                if(next.pattern==AttackPattern::Signature)
                    e.tell.placeName(player.pos.y,guardianAt(e,AttackTell::ShortTitleTime*.5f).x);
                // The formation leaves on the primary warning. It does not
                // learn the player's position until each separate firing lock.
                if(phase>0 && sector<=FinalSector && !e.techniqueActive && !e.battery.deployed() &&
                   e.battery.dockingLeft==0.f &&
                   DistrictBattery::responses(int(difficulty),e.volley)>0) {
                    auto& rack=e.battery;
                    rack.sector=sector; rack.phase=phase; rack.rank=int(difficulty);
                    rack.midboss=e.kind==EnemyKind::Midboss; rack.width=fieldWidth;
                    rack.aimedWing=aimedWingFor(next,difficulty);
                    rack.launch(e.pos,player.pos);
                }
                if(next.pattern==AttackPattern::Signature && !next.signature.trackingRailAim())
                    cueCounter(e,e.tell.signature,0,duration);
                if(e.tell.optics.active() || e.tell.press.bar ||
                   (e.tell.signature.kind!=BossSignature::None && e.tell.signature.mobileCounter))
                    e.shotTimer=std::max(e.shotTimer,duration);
                if((e.tell.signature.orderedPreviewCount() || e.tell.signature.trackingRailAim()) && e.shotTimer<duration-dt)
                    e.shotTimer=duration;
                if(draw) ++routeBags_[sector-1].next;
                if(e.kind==EnemyKind::Boss || e.kind==EnemyKind::Midboss) lockEncounter(e);
                if (e.tell.pattern == AttackPattern::Curtain)
                    events.push_back({.kind=EventKind::CurtainWarning, .pos={e.tell.gateX, 0.f},
                                      .impactTarget=e.kind, .relayId=e.relayId, .bossPhase=phase});
                else if (e.tell.pattern == AttackPattern::Signature) {
                    const auto& p=e.tell.signature;
                    if(drillIndex<0 && phase>0) {
                        pendingTake_=TechniqueTake{p.kind,difficulty,pilot,sector,phase,p.beats,p.side,e.volley,
                            player.power,p.focus.x/fieldWidth,p.focus.y,player.pos.x/fieldWidth,player.pos.y,
                            e.pos.y,e.kind==EnemyKind::Midboss ? e.age : bossDriftPhase_,duration};
                    }
                    events.push_back({.kind=EventKind::SignatureWarning, .pos=e.tell.signature.anchor(0),
                                      .value=sector, .impactTarget=e.kind, .signature=e.tell.signature.kind, .bossPhase=phase});
                }
            }
            const float previousProgress=e.tell.progress;
            e.tell.progress=std::clamp(1.f-e.shotTimer/duration,0.f,1.f);
            auto& seal=e.tell.signature;
            if(seal.rulesMargin() && seal.sealStroke==SealStroke::Reading && e.tell.progress>=SignaturePlan::SealLock) {
                seal.lockSealStroke(player.pos.y,pilotVelocityY,std::max(0.f,e.shotTimer)+seal.delay(1));
                if(!e.instruments.charts.empty() && e.instruments.id==e.tell.instrumentId)
                    e.instruments.charts.front()=SignatureMounts(seal);
                if(drillIndex<0 && pendingTake_ && pendingTake_->kind==BossSignature::Seal)
                    pendingTake_->sealStroke=seal.sealStroke;
            }
            if(e.tell.signature.trackingRailAim() && previousProgress<SignaturePlan::RailAimLock) {
                e.tell.signature.focus=player.pos;
                lockEncounter(e);
                if(e.tell.progress>=SignaturePlan::RailAimLock) cueCounter(e,e.tell.signature,0,e.shotTimer);
            }
            if(previousProgress<e.tell.press.aimLock())
                e.tell.press.aim(player.pos);
            if(e.tell.optics.active()) {
                auto& optics=e.tell.optics;
                if(previousProgress<OpticalNormal::capture) optics.second=optics.plate(player.pos);
                const float lock=optics.figure==OpticalNormal::Figure::Parallax ? OpticalNormal::capture : .83f;
                if(previousProgress<lock && e.tell.progress>=lock)
                    events.push_back({.kind=EventKind::ObservatoryLock,.pos=optics.field(optics.node(optics.emitter(false))),
                                      .value=sector,.impactTarget=e.kind,.bossPhase=phase});
            }
            if (e.tell.signature.orderedPreviewCount()) {
                const int beat=orderExposure(e.tell.progress).beat;
                // The initial warning voices the first card. Subsequent clicks
                // follow the same clock as the displayed card, including pauses.
                if (beat>0 && beat!=orderExposure(previousProgress).beat)
                    events.push_back({.kind=EventKind::SignaturePreview, .pos=e.tell.signature.anchor(beat),
                                      .value=sector, .impactTarget=e.kind, .signature=e.tell.signature.kind,
                                      .beat=beat, .bossPhase=phase});
            }
            commissionInstruments(e);
            if(e.tell.progress>=1.f) fireVolley(e);
        }
    }
    std::erase_if(enemies, [&](const Enemy& e) {
        return e.pos.y > FieldHeight + 40.f || (e.retreat && outside(e.pos, 64.f, fieldWidth));
    });
}

int RouteBag::peek(std::minstd_rand& random) {
    if(next==cards.size()) {
        const int last=cards.back();
        cards={1,2,3};
        std::shuffle(cards.begin(),cards.end(),random);
        if(cards.front()==last)
            std::swap(cards.front(),cards[std::uniform_int_distribution<int>(1,2)(random)]);
        next=0;
    }
    return cards[next];
}

AttackTell Game::planTechnique(const Enemy& e, int phase, float duration) const {
    AttackTell tell;
    tell.pattern = AttackPattern::Signature;
    tell.duration = duration;
    auto& plan = tell.signature;
    plan.kind = encounterTechnique(sector, phase, e.volley, e.kind==EnemyKind::Midboss);
    plan.phase = phase;
    plan.setReprise(e.volley);
    plan.beats = plan.authoredBeats();
    plan.width = fieldWidth;
    plan.height = FieldHeight;
    plan.focus = player.pos;
    plan.difficulty = difficulty;
    plan.side = ((e.volley + phase) % 2) ? 1 : -1;
    if (plan.kind == BossSignature::Crossing) {
        if (e.volley==0) plan.beats=1;
        if (player.pos.x < fieldWidth*.23f) plan.side = 1;
        if (player.pos.x > fieldWidth*.77f) plan.side = -1;
    } else if (plan.kind==BossSignature::ValveWake && e.tideValve.side!=0) {
        // The valve drives this bar's return stroke from the bank which just closed.
        plan.side=-e.tideValve.side;
    } else if (plan.kind == BossSignature::Counterflow) {
        // Put the first relief channel within a short vertical sidestep.
        plan.side = player.pos.y > FieldHeight*.5f ? -1 : 1;
        plan.focus.y = std::clamp(player.pos.y + 50.f*plan.side, 60.f, FieldHeight-60.f);
    } else if (plan.kind == BossSignature::Seal) {
        plan.focus.y = std::clamp(player.pos.y, 140.f, FieldHeight-30.f);
        if(plan.rulesMargin() && player.pos.y!=plan.focus.y) plan.sealSightY=player.pos.y;
    }
    const float recovery = plan.kind == BossSignature::Seal ? .72f : 1.15f;
    tell.interval = plan.delay(plan.beats-1) + recovery*difficultyTuning(difficulty).volleyInterval;
    return tell;
}

AttackTell Game::planVolley(const Enemy& e, float duration) {
    const int n = e.volley;
    const float aim = std::atan2(player.pos.y - e.pos.y, player.pos.x - e.pos.x);
    auto tuning = difficultyTuning(difficulty);
    const int phase=phaseOf(e.kind);
    if (e.techniqueActive) return planTechnique(e,phase,duration);
    if(e.kind==EnemyKind::Boss && CathedralPress::uses(sector,phase)) {
        AttackTell tell;
        tell.press={phase,n,int(difficulty),fieldWidth/FieldWidth};
        tell.press.cruiseReach=(1.f-CathedralPress::PenLock)*duration*PlayerCruiseSpeed;
        tell.press.aim(player.pos);
        tell.pattern=AttackPattern::Fan; tell.kind=BulletKind::Diamond;
        // Leave the return swing or second pen stroke time to clear the page.
        tell.interval=(phase==5 ? 2*tell.press.swingTime()+CathedralPress::Rest+.18f :
                       phase==7 ? 1.22f : 1.14f)+duration;
        tell.press.cadence=tell.interval;
        tell.press.plateWidth=fieldWidth;
        tell.duration=duration; tell.count=tell.press.count(false); tell.speed=272.f;
        tell.echo={tell.press.count(true),BulletKind::Diamond,0.f,0.f,230.f};
        return tell;
    }
    if(fieldWidth>=180.f && shiftsFieldGate(difficulty,e.kind,sector,n)) {
        const float step=sector==1 ? 70.f : 76.f;
        const int cycle=sector==1 ? n/4 : n/5;
        const float side=player.pos.x<step+18.f ? 1.f : player.pos.x>fieldWidth-step-18.f ? -1.f :
            (cycle%2 ? -1.f : 1.f);
        const float mark=std::clamp(player.pos.x+side*step,11.f,fieldWidth-11.f);
        const auto field=encounterCurtain(difficulty,sector,n,fieldWidth,mark,mark,false);
        AttackTell gate;
        gate.pattern=AttackPattern::Curtain; gate.kind=BulletKind::Diamond;
        gate.angle=Pi*.5f; gate.duration=duration;
        gate.gateX=std::midpoint(field.safeLeft,field.safeRight);
        gate.gateHalfWidth=(field.safeRight-field.safeLeft)*.5f;
        gate.speed=sector==1 ? 548.f : 438.f; gate.curtainRows=sector==1 ? 1 : 2;
        gate.curtain=field; gate.curtain.lockX=player.pos.x;
        // The next aimed fan is allowed back after the last round in the old
        // track has crossed the altitude where this transfer was announced.
        const auto tail=gate.curtain.path(gate.curtain.count()-1);
        gate.interval=std::max(1.15f,(player.pos.y-tail.origin.y+24.f)/tail.velocity.y+.18f);
        return gate;
    }
    const int spentBars = std::max(0,phase-1);
    if(difficulty==Difficulty::Easy && (e.kind==EnemyKind::Boss || e.kind==EnemyKind::Midboss))
        tuning.volleyInterval*=1.09f;
    // Keep each fan's angular coverage and the full gate warning as the score accelerates.
    tuning.rayCount *= 1.f + .09f * spentBars;
    tuning.bulletSpeed *= 1.f + .027f * spentBars;
    tuning.volleyInterval /= 1.f + .063f * spentBars;
    auto radial = [&](AttackPattern pattern, BulletKind kind, int count, float angle, float spacing, float speed, float interval,
                      VolleyRays echo = {}, RayGrouping group = {}) {
        if (difficulty != Difficulty::Normal || spentBars > 0) {
            tuneRayBank(count, spacing, speed, group, pattern, tuning, spentBars>0);
            tuneRayBank(echo.count, echo.spacing, echo.speed, echo.group, pattern, tuning, spentBars>0);
        }
        AttackTell tell{pattern, kind, count, angle, spacing, 0.0f, 0.0f, 0.0f, duration, speed,
                        interval * tuning.volleyInterval, echo, 1, group};
        if (e.kind==EnemyKind::Boss || e.kind==EnemyKind::Midboss) {
            tell.mountSector=sector;
            tell.mountBeat=n;
            tell.interceptionMount=e.kind==EnemyKind::Midboss;
            if(sector==5 && fieldWidth>=180.f && pattern==AttackPattern::Ring &&
               (tell.interceptionMount ? n%3==0 : n%4==0)) {
                // Spend the difficulty's existing round budget on complete
                // repeating faces. The remaining beats keep their groups.
                const int faces=tell.interceptionMount ? 3 : 5;
                const int total=std::lround(float(tell.count+tell.echo.count)/faces);
                const int front=std::max(3,int(std::lround(float(tell.count)/faces)));
                tell.engravingWidth=fieldWidth;
                tell.count=faces*front;
                tell.spacing=Tau/tell.count;
                tell.group={};
                if(tell.echo.count) {
                    tell.echo.count=faces*std::max(3,total-front);
                    tell.echo.spacing=Tau/tell.echo.count;
                    tell.echo.group={};
                }
            }
        }
        if(e.kind!=EnemyKind::Boss && e.kind!=EnemyKind::Midboss) {
            const int wing=e.origin.x<fieldWidth*.5f ? 1 : e.origin.x>fieldWidth*.5f ? -1 : (e.variant%2 ? -1 : 1);
            tell.patrol={sector,wing,n,e.kind==EnemyKind::Warden && n%2==0,e.kind==EnemyKind::Lancer};
            if(tell.patrol.pairedLance) {
                // One pearl in every space between two diamonds. Rounding
                // each row separately at higher ranks broke that contract.
                const int budget=tell.count+tell.echo.count;
                const int blades=(budget+(difficulty==Difficulty::Easy ? 1 : 2))/2;
                tell.spacing*=float(tell.count-1)/(blades-1);
                tell.count=blades;
                tell.echo.count=blades-1;
                tell.echo.spacing=tell.spacing;
            }
        }
        return tell;
    };
    if(sector==6 && (e.kind==EnemyKind::Boss || e.kind==EnemyKind::Midboss)) {
        const bool astrolabe=e.kind==EnemyKind::Midboss;
        OpticalNormal optics{OpticalNormal::chart(astrolabe,phase),n,fieldWidth};
        optics.first=optics.second=optics.plate(player.pos);
        AttackTell tell{};
        tell.pattern=AttackPattern::Fan;
        tell.kind=astrolabe ? BulletKind::Needle : BulletKind::Diamond;
        tell.count=2*(astrolabe ? 6+phase : 8+phase)+1;
        tell.duration=duration;
        tell.speed=(astrolabe ? 305.f : 331.f)+phase*5.f;
        // Finish the far mirror and its launch flash before feeding the next lamp.
        tell.interval=duration+.31f+optics.echoDelay();
        if(optics.twoSources() || optics.figure==OpticalNormal::Figure::Prism)
            tell.echo={tell.count-2, BulletKind::Orb,0.f,0.f,
                       optics.figure==OpticalNormal::Figure::Sextant ? tell.speed : tell.speed*.86f};
        tell.optics=optics;
        return tell;
    }
    switch (e.kind) {
    case EnemyKind::Warden: {
        if (n % 2 == 0) {
            // Paired lances bracket the original aim, leaving a route between the jaws.
            return radial(AttackPattern::Fan, BulletKind::Diamond, 4, aim - .37f, .088f, 238.f, 1.02f,
                          {4, BulletKind::Needle, aim + .37f, .088f, 238.f});
        }
        // Lock a fresh, slower fan from the shoulder this patrol occupies.
        const float flank = e.origin.x < fieldWidth * .5f ? 1.f : -1.f;
        return radial(AttackPattern::Fan, BulletKind::Orb, 7, aim + flank * .43f, .086f, 168.f, 1.86f);
    }
    case EnemyKind::Midboss: {
        const float side = n % 2 == 0 ? 1.f : -1.f;
        switch (sector) {
        case 1: {
            // Clipper opens and closes its two jaws around the position it locks.
            const float jaw = n % 2 == 0 ? .48f : .26f;
            const float pivot = phase>=2 ? side*(phase==2 ? .08f : .14f) : 0.f;
            return radial(AttackPattern::Fan, BulletKind::Diamond, 3, aim + pivot - jaw, .105f, 165.f, 1.24f,
                          {3, BulletKind::Diamond, aim + pivot + jaw, .105f, 165.f});
        }
        case 2: {
            // Highwire lays angled strands in two weights across the railway.
            const float lean=phase>=2 && n%4>=2 ? .50f : .34f;
            if(phase>=3 && n%3==2) {
                auto knots=radial(AttackPattern::Fan,BulletKind::Needle,6,Pi*.5f+side*.19f,.145f,230.f,1.21f,
                                  {6,BulletKind::Orb,Pi*.5f+side*.19f,.145f,139.f});
                knots.chasingKnots=true;
                return knots;
            }
            return radial(AttackPattern::Fan, BulletKind::Needle, 6, Pi * .5f + side * lean, .125f, 212.f, 1.12f,
                          {5, BulletKind::Orb, Pi * .5f - side * lean, .16f, 134.f});
        }
        case 3: {
            // One tuning pulse overtakes the slower response from the previous beat.
            const int winding=phase>=3 ? (n%8<=4 ? n%8 : 8-n%8) : n;
            auto vibration=radial(AttackPattern::Ring, BulletKind::Orb, 16, winding * .18f, Tau / 16.f, 182.f, 1.32f,
                          {12, BulletKind::Diamond, -winding * .14f + .2f, Tau / 12.f, 114.f});
            vibration.tuningTines=true;
            return vibration;
        }
        case 4:
            // Buoy's staggered wave leaves an aisle on alternating sides of its target.
            return radial(AttackPattern::Fan, BulletKind::Orb, 12, aim + side * .18f, .15f, 165.f, 1.12f,
                          {8, BulletKind::Needle, aim + side * .18f, .20f, 202.f, {2, .08f, .32f}}, {3, .066f, .32f});
        default:
            // Wax Seal stamps broken circular arcs; every third impression leaves the centre line open.
            if (n % 3 == 2)
                return radial(AttackPattern::Fan, BulletKind::Needle, 12, aim, .13f, 220.f, 1.25f, {}, {2, .052f, .32f});
            return radial(AttackPattern::Ring, BulletKind::Diamond, 24, n * .17f, Tau / 24.f, 166.f, .88f,
                          {}, {3, .080f});
        }
    }
    case EnemyKind::Scout: {
        // Mirrored patrols share a four-beat phrase, rotated one beat per district.
        constexpr std::array<float, 4> intervals{2.25f, 2.55f, 2.55f, 2.25f};
        return radial(AttackPattern::Fan, BulletKind::Needle, sector == 1 ? 3 : 5, aim, 0.15f,
                      158.0f + 10.0f * sector, intervals[(n + sector - 1) % intervals.size()]);
    }
    case EnemyKind::Lancer:
        // Fast blades cut the aimed lanes first. Slower orbs arrive between them.
        return radial(AttackPattern::Fan, BulletKind::Diamond, 3 + sector * 2, aim, 0.16f,
                      166.0f + 8.0f * sector, 1.85f,
                      {2 + sector * 2, BulletKind::Orb, aim, 0.16f, 117.0f + sector * 5.0f});
    case EnemyKind::Relay: {
        if (sector == 4) {
            if (n % 2 != 0)
                return radial(AttackPattern::Fan, BulletKind::Orb, 7, aim, 0.21f, 135.0f, 1.75f);
            const bool openingGate = e.variant == 0 && n == 0;
            const float halfGap = std::min((openingGate ? 88.0f : 72.0f) * tuning.gateWidth, fieldWidth * 0.35f);
            // The first opening meets the pilot. Later gates alternate a short
            // sidestep from their locked position, even on ultrawide windows.
            const float sideStep = (e.variant + n) % 4 == 0 ? -94.0f : 94.0f;
            const float target = openingGate ? player.pos.x : player.pos.x + sideStep;
            const float gate = std::clamp(target, halfGap, fieldWidth - halfGap);
            return {AttackPattern::Curtain, BulletKind::Diamond, 0, Pi * 0.5f, 0.0f, gate,
                    halfGap, 0.0f, duration, (openingGate ? 300.f : 565.f) * tuning.bulletSpeed,
                    1.85f * tuning.volleyInterval, {}, 1};
        }
        const int count = 10 + sector * 4;
        const float twist = n * 0.24f;
        auto tell=radial(AttackPattern::Ring, BulletKind::Orb, count, Pi * 0.5f + twist, Tau / count,
                         112.0f + 9.0f * sector, 1.65f,
                         {count / 2, BulletKind::Diamond, -twist, Tau / (count / 2), 93.0f + sector * 5.0f});
        if(sector==3 || sector==5 || sector==ExtraSector) {
            // Spend the original density budget in complete rotationally
            // symmetric sets. Every lobe gets the same number of spokes.
            const int outerFold=sector==3 ? 3 : sector==5 ? 6 : 2;
            const int innerFold=sector==ExtraSector ? 2 : 3;
            const int total=(tell.count+tell.echo.count)/innerFold*innerFold;
            tell.count=outerFold*((tell.count+outerFold/2)/outerFold);
            tell.echo.count=total-tell.count;
            tell.spacing=Tau/tell.count;
            tell.echo.spacing=Tau/tell.echo.count;
            const float axis=tell.patrol.ringAxis();
            tell.angle=axis+.5f*(tell.count-1)*tell.spacing;
            tell.echo.angle=axis+Pi/outerFold+.5f*(tell.echo.count-1)*tell.echo.spacing;
        }
        return tell;
    }
    case EnemyKind::Boss:
        if (sector == 1) {
            // A single searchlight fan teaches the aim lock. Its two replies rake either side in triplets.
            if (n % 3 == 0)
                return radial(AttackPattern::Fan, BulletKind::Needle, 7, aim, .16f, 190.f, 1.00f);
            const float sweep = n % 3 == 1 ? .25f : -.25f;
            const VolleyRays lamps = phase==1 ? VolleyRays{} :
                VolleyRays{phase==2 ? 3 : 5,BulletKind::Orb,aim-sweep,.11f,phase==2 ? 124.f : 146.f};
            return radial(AttackPattern::Fan, BulletKind::Needle, 9, aim + sweep, .135f, 248.f,
                          n % 3 == 2 ? 1.30f : .90f, lamps, {3, .062f});
        }
        if (sector == 2) {
            const float bank = (n % 2 == 0 ? 1.f : -1.f) * (phase>=3 && n%4>=2 ? .57f : .42f);
            const RayGrouping feathers = n % 3 == 0 ? RayGrouping{} : RayGrouping{2, .055f};
            // In the opening bar each pass comes from one bank. On the second
            // bar the other wing stays in play, with a slower flight to cross.
            const VolleyRays otherWing = bossPhase == 1 ? VolleyRays{} :
                VolleyRays{8, BulletKind::Needle, aim - bank, .135f, 170.f, feathers};
            return radial(AttackPattern::Fan, BulletKind::Diamond, 8, aim + bank, .14f, 260.f, 1.04f,
                          otherWing, feathers);
        }
        if (sector == 3) {
            // The returning station changes frequency, then reverses its sweep every four calls.
            const int sweep = bossPhase >= 4 ? (n%8 <= 4 ? n%8 : 8-n%8) : n;
            const float twist = sweep * (bossPhase >= 3 ? .27f : .19f);
            const RayGrouping pulse = n % 4 == 0 ? RayGrouping{} : RayGrouping{3, .061f};
            const VolleyRays echo = bossPhase >= 2 ?
                VolleyRays{15, BulletKind::Diamond, -twist + .18f, Tau / 15, 122.f, pulse} : VolleyRays{};
            return radial(AttackPattern::Ring, BulletKind::Orb, 24, twist, Tau / 24, 194.f,
                          bossPhase >= 2 ? .89f : 1.02f, echo, pulse);
        }
        if (sector == 4) {
            // The sluice alternates marked gates with a pressure burst while the player crosses.
            if (n % 2 == 1) {
                const float surge = bossPhase >= 4 ? (n%4 == 1 ? .16f : -.16f) : 0.f;
                auto burst = radial(AttackPattern::Fan, BulletKind::Orb, bossPhase >= 2 ? 15 : 9,
                                    aim+surge, .14f, bossPhase >= 2 ? 236.f : 199.f, 1.42f, {}, {3, .055f});
                if (bossPhase >= 2) {
                    // The undertow follows every burst from the second bar: slow needles
                    // drift down the alleys between the triplets and are still in the
                    // water when the next gate is called. Each bar adds a strand. On the
                    // last bar it pulls against the surge without leaving its alley, so
                    // the open side of every alley changes from one burst to the next.
                    const int strands = std::min(3, bossPhase - 1);
                    const int alleys = burst.count / burst.group.size - 1;
                    const float alley = burst.spacing * burst.group.size;
                    const float pull = bossPhase >= 5 ? (surge > 0.f ? -.18f : .18f) * alley : 0.f;
                    burst.echo = {alleys * strands, BulletKind::Needle, aim + surge + pull, alley / strands,
                                  128.f * tuning.bulletSpeed, {strands, burst.group.spacing}};
                }
                return burst;
            }
            const float halfGap = std::min((bossPhase >= 2 ? 69.f : 85.f) * tuning.gateWidth, fieldWidth * 0.35f);
            const float offset = n == 0 ? 0.f : (n % 4 == 0 ? -112.f : 112.f);
            const float gate = std::clamp(player.pos.x + offset, halfGap, fieldWidth - halfGap);
            return {AttackPattern::Curtain, BulletKind::Diamond, 0, Pi * 0.5f, 0, gate, halfGap, 0,
                    duration, (bossPhase >= 2 ? 1370.f : 810.f) * tuning.bulletSpeed,
                    1.55f * tuning.volleyInterval, {}, std::min(3,bossPhase)};
        }
        if (bossPhase == 1) {
            const float interval = n % 4 == 3 ? 1.08f : 0.68f;
            if (n % 2 == 0)
                return radial(AttackPattern::Fan, BulletKind::Needle, 12, aim, .125f, 229.f, interval,
                              {8, BulletKind::Orb, aim, .19f, 142.f});
            return radial(AttackPattern::Fan, BulletKind::Orb, 18, Pi * .5f, .123f, 188.f, interval,
                          {10, BulletKind::Diamond, Pi * .5f, .20f, 119.f, {2, .075f}}, {3, .048f});
        }
        if (bossPhase == 2) {
            // A fast clockwise spiral crosses a slower counter-clockwise spiral.
            const float twist = .116f * n;
            const RayGrouping outer = n % 8 == 0 ? RayGrouping{} : RayGrouping{4, .052f};
            const RayGrouping inner = n % 8 == 0 ? RayGrouping{} : RayGrouping{3, .074f};
            return radial(AttackPattern::Ring, BulletKind::Diamond, 32, twist, Tau / 32.f, 199.f,
                          n % 8 == 7 ? 1.58f : 1.40f,
                          {21, BulletKind::Orb, -twist + .19f, Tau / 21.f, 128.f, inner}, outer);
        }
        const bool lastUltimateBar=difficulty==Difficulty::Ultimate && bossPhase==8;
        if(lastUltimateBar && n%4==2) {
            // Between shutters the two nibs cut across the last aimed fan:
            // a quick grouped downstroke followed by the wider diamond stroke.
            const float hand=n/4%2 ? 1.f : -1.f;
            return radial(AttackPattern::Fan,BulletKind::Needle,18,aim+hand*.24f,.081f,318.f,1.24f,
                          {24,BulletKind::Diamond,aim-hand*.28f,.074f,189.f,{3,.026f}},{2,.036f});
        }
        if (n % 2 != 0) {
            // Two curtains of raked feathers lean past one another between gates.
            // Both banks leave the centre open; the slower bank stays on screen into the next cycle.
            // On later bars the pen banks swing outward. Every fourth stroke
            // from bar five becomes two broken rings moving in opposite directions.
            if (bossPhase >= 5 && n%8 == 7)
                return radial(AttackPattern::Ring, BulletKind::Diamond, 36, .19f*n, Tau/36.f, 211.f, 1.16f,
                              {36, BulletKind::Orb, -.19f*n, Tau/36.f, 123.f, {3,.035f}}, {3,.039f});
            const float tilt = bossPhase >= 4 ? .15f : .09f;
            const float lean = n % 4 == 1 ? tilt : -tilt;
            return radial(AttackPattern::Fan, BulletKind::Needle, 32, aim + lean, .068f, 229.f, 1.20f,
                          {40, BulletKind::Orb, aim - lean, .065f, 103.f, {4, .019f, .42f}}, {4, .021f, .42f});
        }
        const float halfGap = std::min(64.f * tuning.gateWidth, fieldWidth * .35f);
        // Alternate the dodge across the pilot's course. At the rim the open side always wins.
        const int gatePeriod=lastUltimateBar ? 8 : 4;
        float shift = n % gatePeriod == 0 ? 124.f : -124.f;
        const float aimX = player.pos.x + shift;
        if ((aimX < halfGap || aimX > fieldWidth - halfGap) &&
            std::abs(player.pos.x - shift - fieldWidth * .5f) < std::abs(aimX - fieldWidth * .5f)) shift = -shift;
        const float gateX = std::clamp(player.pos.x + shift, halfGap, fieldWidth - halfGap);
        return {AttackPattern::Curtain, BulletKind::Diamond, 0, Pi * .5f, 0.f, gateX, halfGap, 0.f,
                duration, 2280.f * tuning.bulletSpeed, 1.23f * tuning.volleyInterval, {}, 2};
    }
    return {};
}

#include "InstrumentCombat.inl"

void Game::fireCurtain(const AttackTell& attack) {
    for (int row=0;row<attack.curtainRows;++row) {
        const float y=-8.f-row*10.f;
        const float speed=attack.speed*(row==0 ? 1.f : .84f);
        for(float x=AttackTell::curtainFirstX(row);x<fieldWidth;x+=AttackTell::CurtainPitch)
            if(attack.curtainFiresAt(x))
                bullets.push_back({{x,y},{0.f,speed},attack.kind,4.f});
    }
}

void Game::fireVolley(Enemy& e) {
    if(e.tell.instrumentId) {
        moveInstruments(e,0.f);
        e.instruments.firedAt=e.age;
    }
    const AttackTell attack = e.tell;
    e.tell = {};
    ++e.volley;
    const int phase=phaseOf(e.kind);
    const float nextWarning = warningTime(difficulty, e.kind, sector, phase, e.volley, e.techniqueActive);
    e.shotTimer = std::max(attack.interval, nextWarning);
    if (attack.pattern == AttackPattern::Signature) {
        e.sequence = attack.signature;
        // Finish the accent before the next warning lights up. In particular,
        // the double stamp must not share its last sound with the upper gate.
        e.shotTimer = std::max(e.shotTimer, e.sequence.delay(e.sequence.beats-1) +
                               e.sequence.recoveryAfterLastBeat() + nextWarning);
        e.sequenceAge = 0.f;
        e.nextBeat = 1;
        fireSignatureBeat(e.sequence,0,&e);
        if (e.sequence.kind==BossSignature::Spillway) {
            const int last=e.sequence.beats-1;
            const auto crest=e.sequence.path(last,e.sequence.count(last)-1);
            // The highest jet returns to nozzle height exactly at the end of its gravity arc.
            const float landing=e.sequence.delay(last)+crest.curveTime;
            const int bank=e.sequence.readPoint(last).x<e.pos.x ? -1 : 1;
            e.tideValve={bank,landing+TideValve::Window};
            // Let the closing shutter settle before the first vortex warning.
            e.shotTimer=std::max(e.shotTimer,e.tideValve.remaining+.08f+nextWarning);
        }
        if (e.sequence.kind==BossSignature::ValveWake) e.tideValve={};
        if (e.nextBeat>=e.sequence.beats) {
            if(e.sequence.mobileCounter && !(e.sequence.liveAmmunition && e.sequence.kind==BossSignature::BinaryStar)) {
                e.partingScore=e.sequence; e.partingStep=e.partingRetries=0; e.partingWait=e.sequence.recoveryAfterLastBeat();
            }
            e.sequence={};
        } else cueCounter(e,e.sequence,1,e.sequence.delay(1));
        return;
    }
    const auto before = bullets.size();
    if (attack.pattern == AttackPattern::Curtain) {
        fireCurtain(attack);
    } else if (attack.optics.active() || attack.press.bar || !overlaps(player.pos, e.pos, 70.0f)) {
        auto emitRays = [&](const VolleyRays& rays,bool echoBank) {
            const int slot=attack.optics.twoSources() && echoBank ? 1 : 0;
            const auto* carrier=attack.optics.active() ? e.instruments.instrument(0,slot) : nullptr;
            if(carrier && !carrier->hp) return;
            for (int i = 0; i < rays.count; ++i) {
                const auto ray=attack.rayPath(e.pos,echoBank,i);
                bullets.push_back(movingRound(ray,ray.kind==BulletKind::Orb ? 4.2f : 3.5f));
                if(carrier) {
                    bullets.back().instrumentTag=e.instruments.tag(0,slot);
                    auto& c=e.instruments.banks[0][slot];
                    c.lastStrike=std::max(c.lastStrike,ray.hold);
                }
                bullets.back().concealUntilRelease=attack.tuningTines || attack.optics.active() || attack.press.bar;
                bullets.back().opticalEchoMuzzle=echoBank && i==0 && attack.optics.twoSources();
            }
        };
        emitRays(attack.primary(),false);
        emitRays(attack.echo,true);
        if(attack.optics.active()) {
            const auto& optics=attack.optics;
            for(int beat=0;beat<optics.relayBeats();++beat) {
                const int n=optics.raysPerPort(beat,attack.count);
                for(int port=0;port<optics.relayPorts(beat);++port) for(int i=0;i<n;++i) {
                    // A powered terminal owns all later relays fired from its
                    // physical bore. Other mirror facets have their own tell.
                    const int station=optics.relayPort(beat,port);
                    const int slot=station==2*optics.emitter(false) ? 0 :
                        optics.twoSources() && station==2*optics.emitter(true) ? 1 : -1;
                    const auto* carrier=e.instruments.instrument(0,slot);
                    if(carrier && !carrier->hp) continue;
                    auto bullet=movingRound(optics.relayRay(beat,port,i,n,attack.speed),3.5f);
                    if(carrier) {
                        bullet.instrumentTag=e.instruments.tag(0,slot);
                        auto& c=e.instruments.banks[0][slot];
                        c.lastStrike=std::max(c.lastStrike,bullet.holdTime);
                    }
                    bullet.concealUntilRelease=true;
                    bullet.opticalEchoMuzzle=port==0 && i==n/2;
                    bullets.push_back(bullet);
                }
            }
        }
    }
    fireFieldCurtain(attack.curtain);
    fireCrossfire(attack.crossfire);
    if (bullets.size() != before) {
        if(attack.pattern==AttackPattern::Curtain)
            e.releasedCurtain={elapsed,attack.gateX,attack.gateHalfWidth,attack.curtainRows};
        const bool boss = phase>0;
        for (auto index = before; index < bullets.size(); ++index) {
            bullets[index].guardianRound = boss;
            bullets[index].opticalRound = attack.optics.active();
            bullets[index].pressRound = attack.press.bar!=0;
            bullets[index].relayId = e.relayId;
        }
        if (boss) bossDischarge = {attack, elapsed};
        const Vec2 muzzle=attack.optics.active() ? attack.optics.field(attack.optics.node(attack.optics.emitter(false))) : e.pos;
        // A destroyed arm can leave delayed shots on the other mirrors.
        // Keep their clock, but do not sound a shot at the empty mount.
        const auto* primary=attack.optics.active() ? e.instruments.instrument(0,0) : nullptr;
        if(!primary || primary->hp)
            events.push_back({.kind=EventKind::EnemyShot, .pos=muzzle, .value=boss ? sector : 0,
                              .enemyAttack=volleyKind(e.kind,attack.pattern), .impactTarget=e.kind, .relayId=e.relayId,
                              .bossPhase=phase,.patrol=attack.patrolLamps()});
    }
    if(phase>0 && sector<=FinalSector && !e.techniqueActive) {
        auto& rack=e.battery;
        // The cathedral's main press and shutters have their own score. Their
        // next stroke can sound while a previously issued wing is still firing.
        const bool independentPress=sector==FinalSector && e.kind==EnemyKind::Boss;
        if(independentPress && rack.running()) return;
        rack.aimedWing=aimedWingFor(attack,difficulty);
        rack.sector=sector; rack.phase=phase; rack.rank=int(difficulty);
        rack.midboss=e.kind==EnemyKind::Midboss; rack.width=fieldWidth;
        rack.volley=e.volley-1;
        rack.beat=0; rack.age=0.f; rack.sighted=false; rack.guarded=false; rack.gateUntil=0.f;
        rack.beats=DistrictBattery::responses(rack.rank,rack.volley);
        rack.period=e.shotTimer/(rack.beats+1);
        // A subsequent primary can fire during recovery. Its remote packet
        // still owes the surviving guns a physical re-launch and targeting
        // interval before its first strike. Keep space for its last response.
        if(rack.beats) {
            const float flightLeft=std::max(0.f,DistrictBattery::MinSortieTime-std::max(0.f,rack.flightAge));
            rack.age=std::min(0.f,rack.period-rack.dockingLeft-flightLeft);
            if(!independentPress)
                e.shotTimer=std::max(e.shotTimer,rack.beats*rack.period-rack.age+1.f/30.f);
        }
        if(attack.pattern==AttackPattern::Curtain)
            rack.gateUntil=rack.age+(player.pos.y+32.f)/(attack.speed*.84f)+.14f;
    }
}

void Game::updateBattery(Enemy& enemy,float dt) {
    auto& rack=enemy.battery;
    rack.age+=dt;
    if(!rack.deployed()) return;
    if(!rack.sighted && rack.age>=rack.fireAt()-rack.lead()) {
        rack.charge(player.pos);
        const auto& previous=bossDischarge.attack;
        const auto& upcoming=enemy.tell;
        rack.guarded=false;
        if(previous.pattern==AttackPattern::Curtain && rack.age<rack.gateUntil) {
            rack.guard(previous.gateX-previous.gateHalfWidth,previous.gateX+previous.gateHalfWidth);
        } else if(upcoming.pattern==AttackPattern::Curtain) {
            rack.guard(std::min(player.pos.x,upcoming.gateX-upcoming.gateHalfWidth)-12.f,
                       std::max(player.pos.x,upcoming.gateX+upcoming.gateHalfWidth)+12.f);
        }
    }
    if(!rack.sighted || rack.age<rack.fireAt()) return;
    int firstLive=-1;
    for(int i=0;i<rack.count();++i) {
        const int port=(i%rack.lanes())%rack.portsPerRow();
        if(!rack.alive(rack.groupForPort(port))) continue;
        if(firstLive<0) firstLive=i;
        const auto path=rack.path(i);
        auto round=movingRound(path,path.kind==BulletKind::Orb ? 4.f : 3.4f);
        round.guardianRound=true;
        round.batteryRound=true;
        bullets.push_back(round);
    }
    if(firstLive>=0) {
        const int middle=rack.lanes()/2;
        const int cue=rack.alive(rack.groupForPort(middle%rack.portsPerRow())) ? middle : firstLive;
        events.push_back({.kind=EventKind::BatteryShot,.pos=rack.path(cue).origin,.value=sector,
                          .enemyAttack=sector==3 ? EnemyAttack::BossSpiral : EnemyAttack::BossSalvo,
                          .impactTarget=enemy.kind,.bossPhase=rack.phase});
    }
    enemy.releasedBattery=rack;
    enemy.batteryFiredAt=enemy.age;
    if(rack.beat+1==rack.beats) recallBatteryWing(enemy);
    else rack.retainPorts();
    ++rack.beat;
    rack.sighted=false;
}

Vec2 Game::guardianAt(const Enemy& enemy,float seconds) const {
    if(enemy.kind==EnemyKind::Midboss) return interceptionPosition(enemy.age+seconds,sector,fieldWidth);
    return {fieldWidth*(.5f+.12f*std::sin(bossDriftPhase_+seconds*guardianDriftRate(fieldWidth))),
            std::min(BossHoverY,enemy.pos.y+BossEntrySpeed*seconds)};
}

void Game::lockEncounter(Enemy& enemy) {
    auto& tell=enemy.tell;
    if(tell.press.bar) {
        tell.releaseHull=enemy.pos;
        return;
    }
    if(tell.optics.active()) return; // The mounted instruments carry their own fixed positions and telegraphs.
    float left=player.pos.x,right=player.pos.x;
    const bool shift=tell.curtain.lockX>=0.f;
    if(!shift && tell.pattern==AttackPattern::Curtain) {
        left=std::min(left,tell.gateX-tell.gateHalfWidth);
        right=std::max(right,tell.gateX+tell.gateHalfWidth);
    }
    if(!shift) tell.curtain=tell.pattern==AttackPattern::Signature ? tell.signature.fieldCurtain(sector,0)
            : encounterCurtain(difficulty,sector,enemy.volley,fieldWidth,left,right,false);
    if(tell.pattern!=AttackPattern::Signature && tell.pattern!=AttackPattern::Curtain) {
        if(tell.curtain.count())
            tell.curtain.gallery=enemy.kind==EnemyKind::Midboss ? EncounterCurtain::Gallery::Midboss :
                                                               EncounterCurtain::Gallery::Boss;
        // The hull keeps flying, but its announced firing line stays put while the pilot moves.
        const float leftToFire=std::max(0.f,enemy.shotTimer);
        tell.releaseHull=guardianAt(enemy,leftToFire);
        tell.crossfire=normalCrossfire(difficulty,sector,enemy.kind==EnemyKind::Midboss,phaseOf(enemy.kind),
                                      enemy.volley,fieldWidth,player.pos);
        return;
    }
    if(tell.pattern==AttackPattern::Signature) tell.crossfire=signatureCrossfire(tell.signature,sector,0);
}

void Game::fireFieldCurtain(const EncounterCurtain& curtain,BossSignature signature) {
    for(int i=0;i<curtain.count();++i) {
        const auto path=curtain.path(i);
        auto b=movingRound(path,3.f);
        b.guardianRound=true; b.fieldRound=true; b.signature=signature;
        b.concealUntilRelease=curtain.gallery!=EncounterCurtain::Gallery::None;
        if(signature!=BossSignature::None && drillIndex<0) b.trainingVolley=firingTake_;
        bullets.push_back(b);
    }
}

void Game::fireCrossfire(const UltimateCrossfire& crossfire,BossSignature signature) {
    for(int i=0;i<crossfire.count();++i) {
        const auto path=crossfire.path(i);
        auto b=movingRound(path,path.kind==BulletKind::Orb ? 3.7f : 3.f);
        b.guardianRound=true;
        b.crossfireRound=true;
        b.signature=signature;
        if(signature!=BossSignature::None && drillIndex<0) b.trainingVolley=firingTake_;
        bullets.push_back(b);
    }
}

void Game::recordFiringTake(BossSignature kind) {
    if(drillIndex<0 && pendingTake_ && pendingTake_->kind==kind && (bossPhase>0 || midbossPhase>0)) {
        // A later copy of the same move may lock before an earlier bullet lands.
        // Keep the actual origin for each volley that still has projectiles on screen.
        std::erase_if(liveTakes_,[&](const auto& v){
            return std::none_of(bullets.begin(),bullets.end(),[&](const auto& b){return b.trainingVolley==v.id;});
        });
        ++firingTake_;
        auto& volume=extra?observatoryJournal:journal;
        const int entry=recordTechnique(volume,*pendingTake_);
        liveTakes_.push_back({firingTake_,entry,volume[entry]});
        pendingTake_.reset();
    }
}

void Game::fireSignatureBeat(const SignaturePlan& plan,int beat,Enemy* owner) {
    const bool inEncounter=bossPhase>0 || midbossPhase>0;
    const bool binary=plan.kind==BossSignature::BinaryStar && plan.liveAmmunition;
    if(!beat) recordFiringTake(plan.kind);
    const int count = plan.count(beat);
    auto* set=owner && owner->instruments.id ? &owner->instruments : nullptr;
    if(set) set->lastBeat=beat;
    for (int i=0; i<count; ++i) {
        const int bank=binary ? 0 : beat;
        const int slot=!set ? -1 : binary ? i/observatory::binaryRays%2 : set->raySlot(beat,i);
        const auto* carrier=set ? set->instrument(bank,slot) : nullptr;
        if(carrier && !carrier->hp) continue;
        const auto path = plan.path(beat,i);
        auto bullet=movingRound(path,path.kind==BulletKind::Orb ? 4.2f : 3.5f);
        bullet.signature = plan.kind;
        if(carrier) {
            bullet.instrumentTag=set->tag(bank,slot);
            auto& c=set->banks[bank][slot];
            c.finalRelease=std::max(c.finalRelease,owner->age+path.hold);
        }
        bullet.concealUntilRelease=binary || (plan.authoredActions && (plan.kind==BossSignature::Bobline || sealWorkshop::used(plan)));
        if(binary && path.hold>0.f && i%observatory::binaryRays==0) bullet.stellarEmitter=i/observatory::binaryRays%2;
        bullet.guardianRound = inEncounter;
        if(inEncounter && drillIndex<0) bullet.trainingVolley=firingTake_;
        bullets.push_back(bullet);
    }
    AttackTell attack;
    if(set) attack.instrumentId=set->id;
    attack.curtain=plan.fieldCurtain(sector,beat);
    fireFieldCurtain(attack.curtain,plan.kind);
    attack.pattern = AttackPattern::Signature;
    attack.progress=1.f;
    attack.signature = plan;
    attack.crossfire=signatureCrossfire(plan,sector,beat);
    fireCrossfire(attack.crossfire,plan.kind);
    bossDischarge = {attack, elapsed, beat};
    events.push_back({.kind=EventKind::EnemyShot, .pos=binary ? plan.path(beat,0).origin : plan.anchor(beat), .value=sector,
                      .enemyAttack=EnemyAttack::Signature, .impactTarget=midbossPhase>0 ? EnemyKind::Midboss : EnemyKind::Boss,
                      .signature=plan.kind, .beat=beat, .bossPhase=inEncounter ? plan.phase : 0});
}

bool Game::hasPhaseShield(const Enemy& e) const {
    return phaseBreak > 0.f && (e.kind == EnemyKind::Boss || e.kind == EnemyKind::Midboss);
}

int Game::relayContacts(std::uint32_t source) const {
    if(!source) return 0;
    return static_cast<int>(std::count_if(bullets.begin(),bullets.end(),[&](const auto& b) {
        return b.relayId==source && !outside(b.pos,0.f,fieldWidth);
    }));
}

void Game::cutRelay(const Enemy& relay) {
    if (relay.relayId == 0) return;
    const auto visible = [&](const EnemyBullet& bullet) {
        return bullet.relayId == relay.relayId && !outside(bullet.pos, 0.f, fieldWidth);
    };
    const int contacts=relayContacts(relay.relayId);
    if (contacts > 0) {
        awardScore(RelayWindow::cutScore(contacts,relay.relayWindow.lit()));
        events.push_back({.kind=EventKind::RelayCut,.pos=relay.pos,.value=contacts,.relayId=relay.relayId,
                          .boostedCut=relay.relayWindow.lit()});
    }
    // Space the sparks across the entire volley even on a screen-wide curtain.
    const int samples = std::min(contacts, 10);
    int seen = 0, emitted = 0;
    std::erase_if(bullets, [&](const EnemyBullet& bullet) {
        if (bullet.relayId != relay.relayId) return false;
        if (visible(bullet)) {
            if (emitted < samples && seen == (emitted * (contacts - 1)) / std::max(1, samples - 1)) {
                events.push_back({.kind=EventKind::RelaySpark, .pos=bullet.pos, .relayId=relay.relayId});
                ++emitted;
            }
            ++seen;
        }
        return true;
    });
}

void Game::beginTechnique(Enemy& e,DamageSource source) {
    const int phase=phaseOf(e.kind);
    e.releasedCurtain={};
    e.counter={}; e.aperture={}; e.partingScore={};
    recallBatteryWing(e);
    e.battery={};
    e.releasedBattery={};
    recallInstruments(e);
    e.techniqueActive = true;
    e.volley = 0;
    e.tell = {};
    bossDischarge = {};
    // Shots resolve after enemy fire. Remove that emitter's just-cancelled
    // sound as well as its rounds before showing the first technique warning.
    std::erase_if(events, [&](const Event& event) {
        return event.impactTarget==e.kind && event.bossPhase==phase &&
               (event.kind==EventKind::CurtainWarning || event.kind==EventKind::EnemyShot ||
                event.kind==EventKind::BatteryShot || event.kind==EventKind::ObservatoryLock);
    });
    // This is the same withdrawal the signature already performs. Sampling
    // *before* erasing never widens a gap or cancels someone else's volley.
    const int tier=player.collectionTier();
    if(source==DamageSource::Shot && tier>=2 && drillIndex<0) {
        collection={.center=player.pos,.multiplier=tier};
        for(const auto& b:bullets) {
            // A socket waiting for its beat or a volley cancelled on its own
            // launch tick was never a live round on screen.
            if(!b.guardianRound || b.holdTime>0.f || (b.travel.x==0.f && b.travel.y==0.f)) continue;
            if(RainCollection::reaches(player.pos,b.pos,fieldWidth,FieldHeight,tier)) collection.include(b.pos);
        }
        if(collection.count) {
            collection.remaining=RainCollection::Lifetime;
            awardScore(collection.points());
            events.push_back({EventKind::RainCollected,player.pos,collection.points()});
        }
    }
    std::erase_if(bullets, [](const EnemyBullet& bullet) { return bullet.guardianRound; });
    e.shotTimer = .18f + warningTime(difficulty, e.kind, sector, phase, 0, true);
    events.push_back({.kind=EventKind::TechniqueShift, .pos=e.pos, .value=sector, .impactTarget=e.kind,
                      .signature=encounterTechnique(sector,phase,0,e.kind==EnemyKind::Midboss), .bossPhase=phase});
}

void Game::damageEnemy(Enemy& e, int damage, DamageSource source, Vec2 contact) {
    if (e.hp <= 0 || hasPhaseShield(e)) return;
    const bool interceptor = e.kind==EnemyKind::Midboss;
    const int phase = phaseOf(e.kind);
    if(drillIndex>=0 && phase>0) {
        e.hp=std::max(1,e.hp-damage);
        e.flash=.07f;
        return;
    }
    if (phase>0 && source == DamageSource::Bomb) phaseSeal.eligible = false;
    e.hp -= damage;
    e.flash = 0.07f;
    if (e.hp > 0) {
        if (phase>0 && !e.techniqueActive && e.hp <= e.maxHp/2) {
            beginTechnique(e,source);
        }
        return;
    }
    // Enemies choose their tells before player shots resolve. Withdraw only this
    // emitter's pending warning if a lethal hit cancels it on the very same tick.
    if (e.tell.pattern == AttackPattern::Curtain) {
        std::erase_if(events, [&](const Event& event) {
            return event.kind == EventKind::CurtainWarning && event.relayId == e.relayId;
        });
    } else if (phase>0 && (e.tell.pattern == AttackPattern::Signature || isObservatoryArt(e.sequence.kind) || e.tell.optics.active())) {
        std::erase_if(events, [&](const Event& event) {
            return (event.kind==EventKind::SignatureWarning || event.kind==EventKind::SignaturePreview ||
                    event.kind==EventKind::ObservatoryLock) &&
                   event.value==sector && event.impactTarget==e.kind && event.bossPhase==phase;
        });
    }
    const auto& opponent=interceptor ? midbossFor(sector) : bossFor(sector);
    if (e.kind==EnemyKind::Boss && phase==opponent.phases) {
        // A blast can reach the hull from outside its radius. Anchor its mark
        // on the near skin; a direct hit on an exposed valve keeps that port.
        if (source==DamageSource::Bomb) {
            const Vec2 d{contact.x-e.pos.x,contact.y-e.pos.y};
            const float distance=std::hypot(d.x,d.y);
            if (distance>e.radius && distance>0.f)
                contact={e.pos.x+d.x*(e.radius/distance),e.pos.y+d.y*(e.radius/distance)};
        }
        wreckImpact={contact,e.age,bossDischarge.attack.pattern==AttackPattern::None ? 1.f : elapsed-bossDischarge.firedAt,e.tideValve,e.flightBank};
    }
    if (phase>0) {
        e.tideValve={};
        recallInstruments(e);
        if(phase<opponent.phases || interceptor) recallBatteryWing(e);
        e.battery={};
        e.releasedBattery={};
        std::erase_if(events,[&](const Event& event) {
            return event.kind==EventKind::BatteryShot && event.impactTarget==e.kind && event.bossPhase==phase;
        });
        pendingTake_.reset();
        const int bonus = phaseSeal.finish(sector, phase, difficulty);
        if(encounters.mark(sector,difficulty,interceptor,phase,bonus>0,!ranked()) && bonus>0)
            ++phaseSeal.newDecodes;
        if (bonus > 0) {
            awardScore(bonus);
            events.push_back({.kind=EventKind::PhaseDecoded, .pos=e.pos, .value=bonus, .impactTarget=e.kind, .bossPhase=phase});
        }
    }
    if (phase>0 && phase < opponent.phases) {
        // Excess damage belongs to the broken bar, including simultaneous shots and delayed bomb strikes.
        const int nextPhase=phase+1;
        if (interceptor) midbossPhase=nextPhase;
        else bossPhase=nextPhase;
        phaseSeal.begin();
        e.hp = e.maxHp = opponent.phaseHp(nextPhase);
        e.techniqueActive = false;
        e.counter={}; e.aperture={}; e.partingScore={};
        player.resetGrazeChain();
        phaseBreak = BossPhaseBreak;
        e.volley = 0;
        e.tell = {};
        e.sequence = {};
        bossDischarge = {};
        e.shotTimer = .7f;
        e.shotTimer = std::max(e.shotTimer, warningTime(difficulty, e.kind, sector, nextPhase, 0));
        bullets.clear();
        if (!interceptor) {
            awardScore(1500);
            dropPickup(e.pos, PickupKind::Power);
        }
        events.push_back({.kind=EventKind::BossPhase, .pos=e.pos, .impactTarget=e.kind, .bossPhase=nextPhase});
        return;
    }
    e.hp = 0;
    if (e.kind != EnemyKind::Midboss && e.kind != EnemyKind::Boss) {
        events.push_back({.kind=EventKind::Destroy,.pos=e.pos,.impactTarget=e.kind,.relayId=e.relayId,
                          .hullBreak=HullBreak{e.flightVelocity,e.age,e.variant,e.flightBank}});
        if(training.testing()) {
            ++testFlight.destroyed;
            testFlight.rebuild[e.variant]=.80f;
            return;
        }
        if (source == DamageSource::Shot) {
            awardScore(player.link.addKill());
            if (player.link.count >= 2) events.push_back({EventKind::LinkStep, e.pos, player.link.count});
            if (e.kind == EnemyKind::Relay) cutRelay(e);
        }
    }
    if (e.kind == EnemyKind::Relay || e.kind == EnemyKind::Warden) {
        // A tuned kill calls home only this supply. Do not move existing
        // drops or change the armour count, even if the last round just left.
        const bool sweep=e.relayId && source==DamageSource::Shot && e.relayWindow.lit();
        if (!training.active() && --armoredKillsUntilBomb_ == 0) {
            dropSupplyPair(e.pos,sweep);
            armoredKillsUntilBomb_ = ArmoredKillsPerBomb;
        } else dropPickup(e.pos,PickupKind::Power,sweep);
    } else if (e.kind == EnemyKind::Scout || e.kind == EnemyKind::Lancer) {
        if (--killsUntilPower_ == 0) {
            dropPickup(e.pos, PickupKind::Power);
            killsUntilPower_ = 4;
        } else if (killsUntilPower_ % 2 == 1) dropPickup(e.pos, PickupKind::Score);
    }
    switch (e.kind) {
    case EnemyKind::Scout: awardScore(120); break;
    case EnemyKind::Lancer: awardScore(260); break;
    case EnemyKind::Relay: awardScore(420); break;
    case EnemyKind::Warden: awardScore(650); break;
    case EnemyKind::Midboss:
        // The pilot yields and climbs out of the district. The road resumes at the
        // same formation and the same point in its rescue-signal window.
        e.retreat = true;
        e.tell = {};
        e.sequence = {};
        bossDischarge = {};
        midbossPhase = 0;
        midbossState_ = MidbossState::Cleared;
        nextFormation_ = std::max(nextFormation_, sectorTime + (sector==4 ? 2.6f : 1.f));
        bullets.clear();
        awardScore(700 * sector);
        if(!practicePlan.interceptor()) dropSupplyPair(e.pos);
        events.push_back({EventKind::MidbossDown, e.pos});
        break;
    case EnemyKind::Boss:
        bullets.clear();
        bossDischarge = {};
        closePickupField();
        player.resetGrazeChain();
        if (!practice)
            awardScore(sector >= FinalSector ? 10000 + 1000 * player.lives : districtClearBonus(sector) + 1000);
        finale = BossFinale;
        wreck = e.pos;
        player.firing = false;
        player.invulnerable = std::max(player.invulnerable, BossFinale);
        events.push_back({EventKind::BossDown, e.pos, sector});
        break;
    }
}

void Game::updateShots(float dt) {
    for(auto& e:enemies) ShotContact::sampleDrones(e,false,!shots.empty());
    std::erase_if(shots, [&](PlayerShot& shot) {
        const Vec2 start = shot.pos;
        if (shot.kind == ShotKind::Seeker) guideSeeker(shot, enemies, player.focused, dt);
        shot.pos.x += shot.velocity.x * dt;
        shot.pos.y += shot.velocity.y * dt;
        ShotContact hit{start,shot.pos,dt};
        for(auto& enemy:enemies) {
            hit.scan(enemy);
            if(player.focused && !shot.fromWing && enemy.relayId)
                hit.echo(enemy,bullets,fieldWidth);
        }
        if(!hit.target.owner) return outside(shot.pos,16.f,fieldWidth);
        if(!outside(hit.point(),16.f,fieldWidth)) applyShot(hit);
        return true;
    });
    std::erase_if(enemies, [](const Enemy& e) { return e.hp == 0 && e.kind != EnemyKind::Midboss; });
}

namespace {
// All three threats are traced relative to the same moving pilot. Rounds
// may be dormant at the beginning or absorbed before the end of a tick.
struct ThreatPath {
    Vec2 pos,travel;
    float radius,active{1.f},until{1.f};
    ThreatPath(const Enemy& e,float dt)
        : pos(e.pos),travel{e.flightVelocity.x*dt,e.flightVelocity.y*dt},radius(e.radius) {}
    explicit ThreatPath(const RelayFunnel& f)
        : pos(f.step.centre),travel(f.step.travel),radius(RelayFunnel::Radius) {}
    explicit ThreatPath(const EnemyBullet& b)
        : pos(b.pos),travel(b.travel),radius(b.radius),active(b.activeFraction),until(b.endFraction) {}

    Vec2 at(float fraction) const {
        if(fraction>=until || active<=0.f) return pos;
        const float back=std::min(1.f,(until-fraction)/active);
        return {pos.x-back*travel.x,pos.y-back*travel.y};
    }

    struct Pass {
        Vec2 normal{};
        float back{};
    };
    bool touches(Vec2 pilot,Vec2 motion,float pilotRadius,float* entry,Pass* pass=nullptr) const {
        if(active<=0.f) return false;
        const float reach=pilotRadius+radius;
        const Vec2 end{pos.x-pilot.x+motion.x*(1.f-until),pos.y-pilot.y+motion.y*(1.f-until)};
        const Vec2 step{travel.x-motion.x*active,travel.y-motion.y*active};
        if(std::abs(end.x)>reach+std::abs(step.x) || std::abs(end.y)>reach+std::abs(step.y)) return false;
        const float length2=step.x*step.x+step.y*step.y;
        const float projection=length2>0.f ? (end.x*step.x+end.y*step.y)/length2 : 0.f;
        const float t=std::clamp(projection,0.f,1.f);
        const Vec2 closest{end.x-t*step.x,end.y-t*step.y};
        if(closest.x*closest.x+closest.y*closest.y>reach*reach) return false;
        if(pass) *pass={closest,t};
        if(entry) {
            // Project backwards from the end to the first contact, even
            // if both ends of the segment are outside the collision core.
            float back=1.f;
            if(length2>0.f) {
                const Vec2 normal{end.x-projection*step.x,end.y-projection*step.y};
                const float inside=reach*reach-normal.x*normal.x-normal.y*normal.y;
                back=std::clamp(projection+std::sqrt(std::max(0.f,inside)/length2),0.f,1.f);
            }
            *entry=std::clamp(until-back*active,0.f,1.f);
        }
        return true;
    }
};
}

void Game::recordContact(float dt, Vec2 playerStart, float fraction, const std::uint32_t* source) {
    const Vec2 centre{std::lerp(playerStart.x,player.pos.x,fraction),
                      std::lerp(playerStart.y,player.pos.y,fraction)};
    review.begin(centre,elapsed-dt*(1.f-fraction),player.invulnerable);
    for(auto& e:enemies) if(e.hp>0) {
        review.plot(e.trace,ThreatPath(e,dt).at(fraction),e.radius,ContactKind::Hull,source==&e.trace);
        for(auto& f:e.funnels) if(f.exposed())
            review.plot(f.trace,ThreatPath(f).at(fraction),RelayFunnel::Radius,ContactKind::Funnel,source==&f.trace);
    }
    for(auto& b:bullets) {
        const bool struck=source==&b.trace;
        if(b.activeFraction<=0.f || (!struck && (fraction>b.endFraction ||
                                               fraction<b.endFraction-b.activeFraction))) continue;
        const auto position=ThreatPath(b).at(fraction);
        const auto kind=b.kind==BulletKind::Needle ? ContactKind::Needle :
                        b.kind==BulletKind::Diamond ? ContactKind::Diamond : ContactKind::Orb;
        review.plot(b.trace,position,b.radius,kind,struck);
    }
    if(source && !express.entered() && (practice || player.lives==1)) pinPractice(elapsed-dt*(1.f-fraction));
    review.commit(source && player.bombs>0 ? rescueWindow() : 0.f);
}

void Game::updateThreats(float dt, Vec2 playerStart) {
    if(bossDischarge.attack.optics.active())
        bossDischarge.opticalAge+=dt;
    const Vec2 travel{player.pos.x - playerStart.x, player.pos.y - playerStart.y};
    const bool vulnerable=player.invulnerable==0.f && (!training.active() || training.barrier() || training.testing() || training.returning());
    float fraction=1.f;
    const std::uint32_t* source=nullptr;
    const EnemyBullet* round=nullptr;
    const auto consider=[&](const ThreatPath& path,const std::uint32_t& trace,const EnemyBullet* shot=nullptr) {
        if(source && fraction<=0.f) return;
        float entry{};
        if(path.touches(player.pos,travel,PlayerHitRadius,&entry) && (!source || entry<fraction)) {
            source=&trace;
            fraction=entry;
            round=shot;
        }
    };
    if(vulnerable && !training.testing()) for(const auto& e:enemies) if(e.hp>0) {
        consider(ThreatPath(e,dt),e.trace);
        for(const auto& f:e.funnels) if(f.exposed()) consider(ThreatPath(f),f.trace);
    }
    bool releasedInk = false;
    for (auto& b : bullets) {
        float moving = dt;
        b.activeFraction = 1.f;
        b.endFraction = 1.f;
        if (b.holdTime > 0.f) {
            const float waiting = std::min(b.holdTime, dt);
            b.holdTime -= waiting;
            moving -= waiting;
            b.activeFraction = moving / dt;
            if(b.holdTime==0.f && b.opticalEchoMuzzle) {
                events.push_back({.kind=EventKind::EnemyShot,.pos=b.pos,.value=ExtraSector,.enemyAttack=EnemyAttack::BossSalvo,
                                  .impactTarget=midbossPhase ? EnemyKind::Midboss : EnemyKind::Boss,
                                  .bossPhase=midbossPhase ? midbossPhase : bossPhase});
            }
            if(b.holdTime==0.f && b.stellarEmitter>=0) {
                events.push_back({.kind=EventKind::StellarShot,.pos=b.pos,.value=b.stellarEmitter,
                                  .impactTarget=EnemyKind::Boss,.signature=b.signature,.bossPhase=bossPhase});
            }
            if (b.holdTime == 0.f && !b.crossfireRound && !b.concealUntilRelease && !releasedInk) {
                events.push_back({EventKind::InkRelease, b.pos});
                releasedInk = true;
            }
        }
        if(b.extinguishAtBend && moving>b.curveTime) {
            b.endFraction-=(moving-b.curveTime)/dt;
            moving=b.curveTime;
            b.activeFraction=moving/dt;
        }
        b.flight+=moving;
        b.coast+=std::max(0.f,moving-b.curveTime);
        b.travel = {b.velocity.x * moving, b.velocity.y * moving};
        if (b.curveTime > 0.f) {
            const auto path=b.motion();
            b.travel = path.pointAt(moving);
            b.velocity = path.velocityAt(moving);
            b.curveTime = std::max(0.f, b.curveTime - moving);
        }
        b.pos.x += b.travel.x;
        b.pos.y += b.travel.y;
        if(vulnerable) consider(ThreatPath(b),b.trace,&b);
    }
    // Only the first crossing chooses the replay and the technique drill.
    // A later shot in the vector can be earlier on the simulation clock.
    if(source && (round || drillIndex<0)) {
        const auto take=round ? std::find_if(liveTakes_.begin(),liveTakes_.end(),
            [&](const auto& v){return v.id==round->trainingVolley;}) : liveTakes_.end();
        hitTechnique=take!=liveTakes_.end() ? take->journalEntry : -1;
        if(take!=liveTakes_.end()) hitTake_=take->take;
        else hitTake_.reset();
    }
    // A shot may hit on the first tick after respawn protection expires.
    // Preserve the approach through the shield and show its timing on the tape.
    if(!training.active() && drillIndex<0) recordContact(dt,playerStart,fraction,source);
    else review.cut();
    if (source) {
        phaseSeal.eligible = false;
        player.link.clear();
        player.resetGrazeChain();
        for(auto& e:enemies) e.relayWindow={};
        if (player.bombs > 0) {
            player.deathbombTime = rescueWindow();
            events.push_back({EventKind::CriticalContact, player.pos});
        } else {
            hurtPlayer();
        }
    } else if (vulnerable) {
        for (auto& b : bullets) {
            ThreatPath::Pass pass{};
            if(b.grazed || !ThreatPath(b).touches(player.pos,travel,PlayerGrazeRadius,nullptr,&pass)) continue;
            const Vec2 point{b.pos.x-pass.back*b.travel.x,b.pos.y-pass.back*b.travel.y};
            b.grazed = true;
            if(b.relayId) {
                for(auto& e:enemies) if(e.relayId==b.relayId && e.hp>0) {
                    e.relayWindow.left=GrazeWindow;
                    break;
                }
            }
            const auto previous=player.grazeStep();
            ++player.grazes;
            ++player.grazeChain;
            player.bestGrazeChain = std::max(player.bestGrazeChain, player.grazeChain);
            player.chainTime = GrazeWindow;
            const int multiplier = player.grazeMultiplier();
            // Earn on 3/6/10, then once per ten more. A long chain never
            // needs to be dropped deliberately to earn another release.
            if(player.focused && !player.wingsReady && previous.lastPassNext()) {
                player.wingsReady=true;
                events.push_back({EventKind::WingArmed,player.pos,player.grazeChain});
            }
            awardScore(50 * multiplier);
            // Only the armed fraction of a delayed projectile moved this tick.
            const float active = b.activeFraction * dt;
            const float passSpeed = active > 0.f ? std::hypot(b.travel.x - b.activeFraction * travel.x,
                                                                b.travel.y - b.activeFraction * travel.y) / active : 0.f;
            events.push_back({.kind=EventKind::Graze,.pos=point,.relayId=b.relayId,
                              .impactAngle=std::atan2(pass.normal.y,pass.normal.x),.passSpeed=passSpeed});
            if (player.link.bridge()) events.push_back({EventKind::LinkBridge, point});
            if (multiplier > previous.multiplier) events.push_back({EventKind::GrazeTier, player.pos, multiplier});
        }
    }
    // The leading row can cross a bottom-edge pilot and leave the field in the same tick.
    std::erase_if(bullets, [&](const auto& b) {
        if(b.extinguishAtBend && b.curveTime<=0.f) return true;
        // Returning scans and fountain crests can briefly leave the glass.
        // Once the authored turn has ended, normal offscreen culling resumes.
        if ((b.signature > BossSignature::Seal || b.batteryRound) && b.curveTime > 0.f) return false;
        if(b.pressRound) {
            // A chain can swing back onto the plate. A line of type can also
            // start just beyond the rim and enter on a later tick.
            if(b.curveTime>0.f) return false;
            const auto inbound=[](float pos,float speed,float limit) {
                if(pos < -20.f) return speed>0.f;
                if(pos > limit+20.f) return speed<0.f;
                return true;
            };
            return !inbound(b.pos.x,b.velocity.x,fieldWidth) || !inbound(b.pos.y,b.velocity.y,FieldHeight);
        }
        return outside(b.pos, 20.f, fieldWidth);
    });
}

void Game::awardScore(int points) {
    if(training.testing() || training.returning()) return;
    const int previousScore = player.score;
    player.score += std::min(points, std::numeric_limits<int>::max() - previousScore);
    const int crossed = player.score / ExtendScoreInterval - previousScore / ExtendScoreInterval;
    const int gained = std::min(crossed, MaxLives - player.lives);
    if (gained > 0 && player.lives > 0 && drillIndex < 0 && !express.entered()) {
        player.lives += gained;
        if(!practice) practiceMemory_={};
        events.push_back({EventKind::LifeExtended, player.pos, gained});
    }
}

void Game::hurtPlayer() {
    review.resolve(ContactResult::Miss);
    events.push_back({EventKind::PlayerHit, player.pos});
    bullets.clear();
    if(training.testing() || training.returning()) {
        if(training.returning()) training.retry=.9f;
        player.invulnerable=.9f;
        return;
    }
    if(training.barrier()) {
        repeatGate();
        return;
    }
    if(express.flying()) {
        express.hit();
        player.pos={fieldWidth*.5f,550.f};
        player.invulnerable=express.recovery;
        return;
    }
    if (--player.lives == 0) {
        player.firing = false;
        pickups.clear();
        screen = Screen::GameOver;
        events.push_back({EventKind::GameOver, player.pos});
        return;
    }
    player.pos = {fieldWidth * 0.5f, 550.0f};
    player.invulnerable = 3.4f;
    player.bombs = std::max(2, player.bombs);
}

void Game::useBomb() {
    phaseSeal.eligible = false;
    --player.bombs;
    player.link.clear();
    for(auto& e:enemies) e.relayWindow={};
    const bool lastChance = player.deathbombTime > 0.0f;
    if(lastChance) {
        review.resolve(ContactResult::Saved,player.deathbombTime);
        if(training.active()) training.saved=true;
    }
    events.push_back({lastChance ? EventKind::Deathbomb : EventKind::Bomb, player.pos});
    player.deathbombTime = 0.0f;
    player.resetGrazeChain();
    bombFlash = 0.65f;
    player.invulnerable = std::max(player.invulnerable, 1.5f);
    std::erase_if(bullets, [&](const EnemyBullet& b) {
        return overlaps(b.pos, player.pos, BombGuardRadius + b.radius);
    });
    auto& bomb = bombsInFlight.emplace_back(armBomb(pilot, player.pos, fieldWidth, enemies));
    advanceBomb(bomb, 0.f);
}

void Game::advanceBomb(BombAttack& bomb, float dt) {
    bomb.age += dt;
    for (int i = 0; i < bomb.count; ++i) {
        const auto& strike = bomb.strikes[i];
        if (bomb.age < strike.delay) break;
        if (bomb.age > strike.delay + bomb.clearDuration()) continue;
        std::erase_if(bullets, [&](const EnemyBullet& b) { return strike.contains(b.pos, b.radius); });
        if (i < bomb.fired) continue;
        ++bomb.fired;
        if(const int wave=bomb.wave(i); wave>=0)
            events.push_back({.kind=EventKind::BombStrike, .pos=strike.to, .value=wave,
                              .lastBombWave=strike.delay == bomb.strikes[bomb.count-1].delay});
        for (Enemy& enemy : enemies) {
            for (auto& f:enemy.funnels)
                if (f.vulnerable() && strike.contains(f.bodyCentre(),RelayFunnel::Radius)) damageFunnel(f,f.hp);
            if(enemy.battery.deployed()) for(int slot=0;slot<enemy.battery.carriers();++slot)
                if(enemy.battery.alive(slot) && strike.contains(enemy.battery.bodyCentre(slot),enemy.battery.radius()))
                    damageBatteryCarrier(enemy,slot,100);
            for(auto* set:{&enemy.instruments,&enemy.releasedInstruments}) {
                for(int beat=0;beat<int(set->banks.size());++beat) for(int slot=0;slot<3;++slot) {
                    auto& c=set->banks[beat][slot];
                    if(c.visible && c.hp && strike.contains(c.centre,c.radius)) damageInstrument(*set,beat,slot,c.hp);
                }
            }
            if (enemy.hp <= 0 || enemy.pos.y < 0.f || !strike.contains(enemy.pos, enemy.radius)) continue;
            if (enemy.kind != EnemyKind::Boss && enemy.kind != EnemyKind::Midboss) {
                damageEnemy(enemy, enemy.maxHp, DamageSource::Bomb,strike.to);
            } else if (bomb.bossDamageLeft > 0 && phaseBreak == 0.f) {
                const int damage = bomb.pilot == Pilot::Kohaku ? std::min(13, bomb.bossDamageLeft) : bomb.bossDamageLeft;
                damageEnemy(enemy, damage, DamageSource::Bomb,strike.nearestPoint(enemy.pos));
                bomb.bossDamageLeft -= damage;
            }
        }
        std::erase_if(enemies, [](const Enemy& e) { return e.hp == 0 && e.kind != EnemyKind::Midboss; });
    }
}

}  // namespace neon
