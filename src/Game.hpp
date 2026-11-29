#pragma once

#include <cstdint>
#include <vector>

namespace neon {

inline constexpr float FieldHeight = 640.0f;
inline constexpr float FieldWidth = FieldHeight * 16.0f / 9.0f;
inline constexpr float PlayerHitRadius = 3.0f;
inline constexpr float PlayerGrazeRadius = 18.0f;
inline constexpr int FinalSector = 5;
inline constexpr float RadioWindow = 4.0f;
inline constexpr float SectorDuration = 28.0f;
inline constexpr float WithdrawalLimit = 9.0f;  // Longest wait for the sky to empty after a district.
inline constexpr float PlayerCruiseSpeed = 420.0f;
inline constexpr float PlayerFocusSpeed = 135.0f;
inline constexpr float BossFinale = 3.0f;      // Seconds the Sentinel takes to break apart.

struct Vec2 { float x{}, y{}; };

enum class Screen { Title, Playing, Paused, GameOver, Victory, Dialogue };
enum class EnemyKind { Scout, Lancer, Relay, Boss };
enum class BulletKind { Needle, Orb, Diamond };
enum class AttackPattern { None, Fan, Ring, Curtain };
struct VolleyRays {
    int count{};
    BulletKind kind{};
    float angle{}, spacing{}, speed{};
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
};
enum class EventKind { Start, PlayerShot, EnemyShot, Destroy, Graze, Bomb, PlayerHit,
                       SectorChange, BossPhase, Pause, Resume, Victory, GameOver, BossDown };

// Movement and fire are held. start, pause, bomb and advance are pressed edges.
// chooseSector is a pressed edge too: -1 or +1 steps the starting district on the title.
struct Input {
    float moveX{}, moveY{};
    bool fire{}, focus{}, bomb{}, start{}, pause{}, advance{};
    int chooseSector{};
};

struct Player {
    Vec2 pos{FieldWidth * 0.5f, 550.0f};
    int lives{3}, bombs{3}, score{}, grazes{};
    float invulnerable{};
    bool focused{}, firing{};
};

struct Enemy {
    EnemyKind kind{};
    Vec2 pos{}, origin{};
    int hp{}, maxHp{}, variant{}, volley{};
    float radius{}, age{}, shotTimer{}, flash{}, leaving{};
    bool retreat{};
    AttackTell tell{};
};

struct EnemyBullet {
    Vec2 pos{}, velocity{};
    BulletKind kind{};
    float radius{};
    bool grazed{};
};

struct PlayerShot { Vec2 pos{}, velocity{}; };
struct Event { EventKind kind{}; Vec2 pos{}; };

class Game {
public:
    // Call on a fixed timestep (1/60 s recommended). Events describe this call only.
    void update(float dt, const Input& input);
    void setFieldWidth(float width);
    // District 1 flies the whole campaign. Any later district is a practice flight of
    // that district alone, which ends on its own result screen and never sets a record.
    void chooseStartSector(int number);
    bool practice() const { return startSector > 1; }
    int recordScore() const { return practice() ? 0 : player.score; }
    float fieldWidth{FieldWidth};
    Screen screen{Screen::Title};
    Player player{};
    int sector{1};             // Four districts, then the Sentinel's cathedral.
    int startSector{1};        // Chosen on the title and kept across retries.
    int dialogueLine{};        // Zero-based index into dialogueFor(scene()).
    float dialogueAge{};       // Seconds the current line has been shown.
    bool withdrawing{};        // District is over: hostiles hold fire and leave before the next scene.
    bool epilogue{};           // The closing conversation after the Sentinel falls.
    float finale{};            // Counts down from BossFinale while the Sentinel breaks apart.
    Vec2 wreck{};              // Where the Sentinel fell.
    int scene() const;         // Conversation shown on the dialogue screen.
    int bossPhase{};           // 0 until boss, then 1..3
    float elapsed{}, sectorTime{}, phaseBreak{}, bombFlash{};
    std::vector<Enemy> enemies;
    std::vector<EnemyBullet> bullets;
    std::vector<PlayerShot> shots;
    std::vector<Event> events;

private:
    std::uint32_t seed_{};
    bool advanceHeld_{};
    int formation_{};
    float nextFormation_{}, fireTimer_{}, bossPhaseTime_{}, bossDriftPhase_{}, nextBlast_{};

    void startRun();
    void enterSector(int number);
    void finishFinale();
    void advance(float dt, const Input& input);
    void spawnFormation();
    void moveEnemies(float dt);
    AttackTell planVolley(const Enemy& enemy, float duration);
    void fireVolley(Enemy& enemy);
    void updateShots(float dt);
    void updateThreats(float dt);
    void hurtPlayer();
    void useBomb();
    void damageEnemy(Enemy& enemy, int damage);
    float jitter();
};

}  // namespace neon
