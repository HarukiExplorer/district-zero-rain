#include "Game.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace neon;
constexpr float Tick = 1.0f / 60.0f;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void start(Game& game) {
    Input input{};
    input.start = true;
    game.update(Tick, input);
}

void checkControlsAndDamage() {
    Game game;
    require(game.screen == Screen::Title, "New game did not open on title");
    start(game);
    require(game.screen == Screen::Playing && game.player.lives == 3, "Start failed to create a fresh run");
    Input pause{};
    pause.pause = true;
    game.update(Tick, pause);
    game.update(Tick, {});
    require(game.screen == Screen::Paused && game.elapsed == 0.0f, "Simulation advanced while paused");
    game.update(Tick, pause);
    require(game.screen == Screen::Playing, "Pause key failed to resume");

    Input move{};
    move.moveX = move.moveY = 1.0f;
    move.focus = move.fire = true;
    const Vec2 spawn = game.player.pos;
    game.update(Tick, move);
    const float distance = std::hypot(game.player.pos.x - spawn.x, game.player.pos.y - spawn.y);
    require(std::abs(distance - 135.0f * Tick) < 0.001f, "Focused diagonal movement exceeded its speed");
    require(game.shots.size() == 2, "Primary fire did not produce a shot pair");

    // Only this unit test places stationary threats explicitly, to exercise exact collision boundaries.
    game.player.invulnerable = 0;
    game.bullets.push_back({{game.player.pos.x + 14.0f, game.player.pos.y}, {}, BulletKind::Orb, 3.0f});
    game.update(Tick, {});
    game.update(Tick, {});
    require(game.player.grazes == 1 && game.player.lives == 3, "One grazing bullet must count exactly once");
    Input bomb{};
    bomb.bomb = true;
    game.update(Tick, bomb);
    require(game.player.bombs == 2 && game.bullets.empty(), "Bomb did not consume stock and clear bullets");
    for (int lives = 2; lives >= 0; --lives) {
        game.player.invulnerable = 0;
        game.bullets.push_back({game.player.pos, {}, BulletKind::Orb, 3.0f});
        game.update(Tick, {});
        require(game.player.lives == lives, "Direct hit did not cost exactly one life");
        if (lives > 0) {
            game.bullets.push_back({game.player.pos, {}, BulletKind::Orb, 3.0f});
            game.update(Tick, {});
            require(game.player.lives == lives, "Respawn did not protect the player");
        }
    }
    require(game.screen == Screen::GameOver, "Final hit did not end the run");
    start(game);
    require(game.player.lives == 3 && game.player.bombs == 3 && game.player.score == 0 &&
            game.sector == 1 && game.bullets.empty(), "Retry carried state from the previous run");
}

void checkResize() {
    Game game;
    game.setFieldWidth(800.0f);
    start(game);
    require(game.fieldWidth == 800.0f && game.player.pos.x == 400.0f, "Starting a run lost the window aspect");
    game.bullets.push_back({{200.0f, 90.0f}, {60.0f, 80.0f}, BulletKind::Orb, 4.0f});
    game.shots.push_back({{300.0f, 80.0f}, {0.0f, -600.0f}});
    Enemy enemy{};
    enemy.origin = {50.0f, -40.0f}; enemy.pos = {70.0f, 65.0f}; enemy.radius = 15.0f; enemy.hp = 2;
    game.enemies.push_back(enemy);
    game.events.push_back({EventKind::Graze, {100.0f, 40.0f}});
    game.setFieldWidth(1600.0f);
    const EnemyBullet& bullet = game.bullets.front();
    require(game.player.pos.x == 800.0f && game.enemies[0].pos.x == 140.0f &&
            game.enemies[0].origin.x == 100.0f && game.shots[0].pos.x == 600.0f &&
            game.events.back().pos.x == 200.0f, "Resize displaced a live object or event from its relative lane");
    require(bullet.pos.x == 400.0f && bullet.pos.y == 90.0f && bullet.radius == 4.0f &&
            std::abs(std::hypot(bullet.velocity.x, bullet.velocity.y) - 100.0f) < 0.001f &&
            std::abs(bullet.velocity.x / bullet.velocity.y - 1.5f) < 0.001f, "Resize changed projectile speed, radius or aim");
    game.setFieldWidth(0.0f);
    require(game.fieldWidth == 1600.0f, "Minimizing the window changed the world width");
    Input right{}; right.moveX = 1.0f;
    for (int tick = 0; tick < 180; ++tick) game.update(Tick, right);
    require(game.player.pos.x == 1589.0f, "Player could not reach the new right edge");
    game.setFieldWidth(400.0f);
    require(game.player.pos.x == 389.0f, "Narrowing the playfield pushed player inside the edge margin");
}

void checkOpeningPace() {
    Game game;
    start(game);
    float firstContact = 0.0f, firstVolley = 0.0f;
    int arrivals = 0, volleys = 0;
    for (int tick = 0; tick < 10 * 60; ++tick) {
        game.update(Tick, {});
        for (const Enemy& e : game.enemies) {
            if (e.age <= Tick) ++arrivals;
            if (!firstContact && e.pos.y >= 0.0f) firstContact = game.elapsed;
        }
        for (const Event& e : game.events) {
            if (e.kind == EventKind::EnemyShot) {
                ++volleys;
                if (!firstVolley) firstVolley = game.elapsed;
            }
        }
    }
    require(firstContact > 0.0f && firstContact < 0.50f, "Opening enemies did not enter on the first beat");
    require(firstVolley > 0.4f && firstVolley < 2.0f, "Opening volley did not have the intended windup");
    require(arrivals >= 11 && volleys >= 16, "Opening formations left too much empty time");

    Game moving;
    start(moving);
    const Vec2 spawn = moving.player.pos;
    Input launch{};
    launch.moveX = 1.0f;
    launch.fire = true;
    int shotPairs = 0;
    for (int tick = 0; tick < 30; ++tick) {
        moving.update(Tick, launch);
        for (const Event& event : moving.events) shotPairs += event.kind == EventKind::PlayerShot;
    }
    require(std::abs(moving.player.pos.x - spawn.x - 210.0f) < 0.01f, "Normal movement lost its new response");
    require(shotPairs >= 6, "Primary fire did not sustain its faster cadence");
}

void checkAttackTells() {
    for (int phase = 1; phase <= 3; ++phase) {
        // Isolate the first attack of each boss phase, then steer after it has committed.
        Game game;
        start(game);
        game.sector = 4;
        game.bossPhase = phase;
        Enemy boss{};
        boss.kind = EnemyKind::Boss;
        boss.origin = {game.fieldWidth * 0.5f, -60.0f};
        boss.age = 2.0f;
        boss.hp = boss.maxHp = 540;
        boss.radius = 41.0f;
        boss.shotTimer = 0.75f;
        game.enemies.push_back(boss);
        AttackTell locked{};
        float previous = 0.0f;
        int warningTicks = 0;
        for (int tick = 0; tick < 60 && game.bullets.empty(); ++tick) {
            Input input{};
            input.moveX = warningTicks ? 1.0f : 0.0f;
            game.update(Tick, input);
            const auto& tell = game.enemies.front().tell;
            if (tell.pattern == AttackPattern::None) continue;
            if (warningTicks == 0) locked = tell;
            ++warningTicks;
            require(tell.angle == locked.angle && tell.echo.angle == locked.echo.angle && tell.gateX == locked.gateX,
                    "Enemy retargeted while displaying its warning");
            require(tell.progress >= previous && tell.progress < 1.0f, "Attack warning did not advance monotonically");
            require(game.bullets.empty(), "Live projectile appeared while its attack was still winding up");
            previous = tell.progress;
        }
        require(warningTicks >= 23 && !game.bullets.empty(), "Boss fired without a readable warning or never fired");
        require(game.enemies.front().tell.pattern == AttackPattern::None, "Warning outlived its volley");
        if (phase == 3) {
            require(locked.pattern == AttackPattern::Curtain && locked.curtainRows == 2, "Final gate did not announce both rows");
            std::size_t shot = 0;
            for (int row = 0; row < locked.curtainRows; ++row) {
                for (float x = 8.0f + row * 10.0f; x < game.fieldWidth; x += 20.0f) {
                    if (std::abs(x - locked.gateX) < locked.gateHalfWidth) continue;
                    require(shot < game.bullets.size() && game.bullets[shot].pos.x == x, "Curtain disagreed with the advertised opening");
                    ++shot;
                }
            }
            require(shot == game.bullets.size(), "Unexpected projectile inside the safe opening");
        } else {
            require(locked.pattern == (phase == 1 ? AttackPattern::Fan : AttackPattern::Ring) && locked.echo.count > 0 &&
                    int(game.bullets.size()) == locked.count + locked.echo.count, "Volley layers or shape disagreed with its warning");
            int shot = 0;
            const VolleyRays first{locked.count, locked.kind, locked.angle, locked.spacing, locked.speed};
            for (const auto& rays : {first, locked.echo}) {
                for (int i = 0; i < rays.count; ++i) {
                    const auto& bullet = game.bullets[shot++];
                    const float angle = rays.angle + (i - (rays.count - 1) * 0.5f) * rays.spacing;
                    require(bullet.kind == rays.kind &&
                            std::abs(bullet.velocity.x - std::cos(angle) * rays.speed) < 0.01f &&
                            std::abs(bullet.velocity.y - std::sin(angle) * rays.speed) < 0.01f, "Projectile did not follow its telegraphed ray");
                }
            }
            if (phase == 1) {
                const auto origin = game.enemies.front().pos;
                const float currentAim = std::atan2(game.player.pos.y - origin.y, game.player.pos.x - origin.x);
                require(std::abs(currentAim - locked.angle) > 0.15f, "Player did not get time to evade the locked shot");
            }
        }
    }
}

// A player that reads the same ships and projectiles the renderer sees. It selects among
// nine keyboard directions, checking short look-ahead positions at ordinary focus speed.
Input pilot(const Game& game) {
    Input input{};
    input.fire = input.focus = true;
    float targetX = game.fieldWidth / 2.0f;
    auto targetCost = [&](const Enemy& enemy) {
        const bool reachable = enemy.pos.y >= 0.0f && enemy.pos.y <= 450.0f;
        return std::abs(enemy.pos.x - game.player.pos.x) * 0.5f -
               std::min(320.0f, enemy.pos.y) * 0.13f + (reachable ? 0.0f : 150.0f);
    };
    if (!game.enemies.empty()) {
        const auto target = std::min_element(game.enemies.begin(), game.enemies.end(),
            [&](const Enemy& a, const Enemy& b) { return targetCost(a) < targetCost(b); });
        targetX = target->pos.x;
    }

    const Vec2 player = game.player.pos;
    float bestCost = 1.0e9f;
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            const float magnitude = std::max(1.0f, std::hypot(float(dx), float(dy)));
            float cost = 0.0f;
            for (float t : {0.04f, 0.12f, 0.25f, 0.4f}) {
                const float x = std::clamp(player.x + dx / magnitude * 135.0f * t, 11.0f, game.fieldWidth - 11.0f);
                const float y = std::clamp(player.y + dy / magnitude * 135.0f * t, 14.0f, FieldHeight - 15.0f);
                cost += std::abs(x - targetX) * 0.012f + std::abs(y - 540.0f) * 0.008f;
                for (const auto& b : game.bullets) {
                    const float gap = std::hypot(x - b.pos.x - b.velocity.x * t, y - b.pos.y - b.velocity.y * t) - b.radius;
                    cost += std::max(0.0f, 20.0f - gap) * (0.75f - t);
                }
                for (const auto& e : game.enemies) {
                    const float speed = e.kind == EnemyKind::Scout ? 88.0f : (e.retreat ? 135.0f : 0.0f);
                    const float gap = std::hypot(x - e.pos.x, y - e.pos.y - speed * t) - e.radius;
                    cost += std::max(0.0f, 26.0f - gap) * (0.75f - t);
                }
            }
            if (cost < bestCost) {
                bestCost = cost;
                input.moveX = float(dx);
                input.moveY = float(dy);
            }
        }
    }
    auto close = [&](const auto& object) {
        return std::hypot(object.pos.x - player.x, object.pos.y - player.y) < object.radius + 13.0f;
    };
    input.bomb = game.player.invulnerable <= 0.0f && game.player.bombs > 0 &&
                 (std::any_of(game.bullets.begin(), game.bullets.end(), close) ||
                  std::any_of(game.enemies.begin(), game.enemies.end(), close));
    return input;
}

void checkBossWait(Game game) {
    // Branch from the state reached by playing, then withhold all attacks for 15 seconds.
    const int maxHp = game.enemies.front().maxHp;
    for (int tick = 0; tick < 15 * 60; ++tick) {
        Input input = pilot(game);
        input.fire = input.bomb = false;
        game.update(Tick, input);
    }
    require(game.screen == Screen::Playing && game.bossPhase == 1 && game.enemies.size() == 1 &&
            game.enemies.front().hp == maxHp, "Boss lost health or progressed without player attacks");
}

void checkFullClear(float width) {
    Game game;
    game.setFieldWidth(width);
    start(game);
    int sectors = 1, phases = 0;
    std::vector<std::size_t> streetCounts, bossCounts;
    for (int tick = 0; tick < 150 * 60 && game.screen == Screen::Playing; ++tick) {
        game.update(Tick, pilot(game));
        (game.sector == 4 ? bossCounts : streetCounts).push_back(game.bullets.size());
        for (const Event& event : game.events) {
            if (event.kind == EventKind::SectorChange)
                require(game.sector == ++sectors, "Sector order skipped or repeated a sector");
            if (event.kind == EventKind::BossPhase) {
                require(game.bossPhase == ++phases, "Boss phase order skipped or repeated a phase");
                require(game.phaseBreak > 1.0f && game.bullets.empty(), "Boss phase transition did not clear the field");
                if (phases == 1) checkBossWait(game);
            }
        }
    }
    require(game.screen == Screen::Victory && phases == 3 && sectors == 4, "Pilot could not clear all sectors and boss phases");
    require(game.player.score > 10000 && game.player.lives > 0, "Clear did not award score or preserve a surviving player");
    if (width == FieldWidth) {
        std::sort(streetCounts.begin(), streetCounts.end());
        std::sort(bossCounts.begin(), bossCounts.end());
        require(streetCounts[streetCounts.size()/2] >= 30 && streetCounts.back() >= 100,
                "Street combat lost its sustained overlapping volleys");
        require(bossCounts[bossCounts.size()/2] >= 65 && bossCounts.back() >= 155,
                "Boss patterns lost their sustained density");
    }
    std::cout << "Width " << width << ": cleared in " << game.elapsed << " s with " << game.player.lives
              << " lives, " << game.player.grazes << " grazes and " << game.player.score << " points.\n";
}
}  // namespace

int main() {
    try {
        checkControlsAndDamage();
        checkResize();
        checkOpeningPace();
        checkAttackTells();
        checkFullClear(FieldWidth);
        checkFullClear(480.0f);
    } catch (const std::exception& error) {
        std::cerr << "Gameplay test failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
