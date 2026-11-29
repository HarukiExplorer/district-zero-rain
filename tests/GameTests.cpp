#include "Game.hpp"
#include "CampaignDialogue.hpp"

#include <algorithm>
#include <array>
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

void readBriefing(Game& game) {
    require(game.screen == Screen::Dialogue && game.dialogueLine == 0, "A new sector did not open on its first line");
    const auto lines = dialogueFor(game.scene());
    require(!lines.empty(), "Sector briefing has no lines");
    const Game before = game;
    Input pilotInput{};
    pilotInput.moveX = 1.0f;
    pilotInput.fire = pilotInput.focus = pilotInput.bomb = true;
    Input next{};
    next.advance = true;
    for (std::size_t line = 0; line < lines.size(); ++line) {
        require(!lines[line].text.empty() && !speakerName(lines[line].speaker).empty(), "Briefing has a blank line or speaker");
        // Wait a different amount on each line, including longer than the entire radio window.
        for (std::size_t n = 0; n < 20 + line; ++n) game.update(0.25f, pilotInput);
        require(game.screen == Screen::Dialogue && game.dialogueLine == static_cast<int>(line),
                "Waiting or using a combat control dismissed a line");
        require(game.elapsed == before.elapsed && game.sectorTime == before.sectorTime &&
                game.player.pos.x == before.player.pos.x && game.player.pos.y == before.player.pos.y &&
                game.player.score == before.player.score && game.player.bombs == before.player.bombs &&
                game.shots.size() == before.shots.size() && game.enemies.empty() && game.bullets.empty(),
                "Game advanced or consumed player resources while reading a briefing");
        game.update(Tick, next);
        if (line + 1 < lines.size()) {
            for (int hold = 0; hold < 12; ++hold) game.update(Tick, next);
            require(game.screen == Screen::Dialogue && game.dialogueLine == static_cast<int>(line + 1),
                    "A held advance skipped over another line");
        }
    }
    if (before.epilogue) {
        bool victoryEvent = false;
        for (const Event& event : game.events) victoryEvent |= event.kind == EventKind::Victory;
        require(game.screen == Screen::Victory && victoryEvent && game.elapsed == before.elapsed,
                "Acknowledging the last closing line did not open the result screen");
        return;
    }
    require(game.screen == Screen::Playing && game.sectorTime == 0.0f && game.elapsed == before.elapsed,
            "Acknowledging the last line did not start the sector at time zero");
}

void checkDialogueReveal() {
    Game game;
    start(game);
    const auto lines = dialogueFor(game.scene());
    require(lines.size() >= 2 && revealSeconds(lines[0].text) > 0.5f, "Opening line is too short to test its reveal");
    Input next{};
    next.advance = true;
    game.update(Tick, {});
    game.update(Tick, next);
    require(game.screen == Screen::Dialogue && game.dialogueLine == 0 &&
            game.dialogueAge >= revealSeconds(lines[0].text), "An early press did not show the whole line first");
    game.update(Tick, {});
    game.update(Tick, next);
    require(game.dialogueLine == 1 && game.dialogueAge == 0.0f, "A press on a fully shown line did not move on");
    require(characterCount("凪、") == 2 && characterCount("ab") == 2, "Character count did not follow UTF-8 characters");
}

void checkFinale() {
    for (bool practice : {false, true}) {
        Game game;
        if (practice) game.chooseStartSector(FinalSector);
        start(game);
        for (int sector = game.sector; sector < FinalSector; ++sector) {
            readBriefing(game);
            while (game.screen == Screen::Playing) {
                game.player.invulnerable = 1.0f;
                game.update(Tick, {});
            }
        }
        readBriefing(game);
        while (game.enemies.empty()) game.update(Tick, {});
        // Break the Sentinel's three phases directly, waiting out each phase transition.
        Input fire{};
        bool bossDown = false;
        for (int tick = 0; tick < 60 * 60 && !bossDown; ++tick) {
            for (Enemy& enemy : game.enemies)
                if (enemy.kind == EnemyKind::Boss && game.phaseBreak == 0.0f && enemy.pos.y > 0.0f) enemy.hp = 1;
            game.player.invulnerable = 1.0f;
            game.bullets.clear();
            game.shots.push_back({game.enemies.empty() ? Vec2{} : game.enemies.front().pos, {}});
            game.update(Tick, fire);
            for (const Event& event : game.events) bossDown |= event.kind == EventKind::BossDown;
        }
        require(bossDown && game.bossPhase == 3, "The Sentinel could not be brought down");
        require(game.screen == Screen::Playing && game.finale > BossFinale - 2 * Tick && game.enemies.empty() &&
                game.bullets.empty(), "The Sentinel did not break apart on the field before the result");
        const int score = game.player.score;
        int blasts = 0;
        Input bomb{};
        bomb.bomb = true;
        const int bombs = game.player.bombs;
        while (game.screen == Screen::Playing) {
            game.update(Tick, bomb);
            for (const Event& event : game.events) blasts += event.kind == EventKind::Destroy;
            require(game.enemies.empty() && game.bullets.empty() && game.player.lives > 0, "Threats returned during the finale");
        }
        require(blasts >= 8 && game.player.bombs == bombs && game.player.score == score,
                "The finale lost its chain of explosions or spent a bomb");
        if (practice) {
            require(game.screen == Screen::Victory && !game.epilogue, "A practice flight played the campaign ending");
        } else {
            require(game.screen == Screen::Dialogue && game.epilogue && game.scene() == EpilogueScene &&
                    game.sector == FinalSector, "The campaign did not close with its epilogue");
            readBriefing(game);
            require(game.recordScore() == score, "The epilogue changed the recorded score");
            start(game);
            require(!game.epilogue && game.finale == 0.0f && game.scene() == 1, "Retrying replayed the ending");
        }
    }
}

void checkControlsAndDamage() {
    Game game;
    require(game.screen == Screen::Title, "New game did not open on title");
    Input select{};
    select.start = select.advance = true;
    game.update(Tick, select);
    game.update(Tick, select);
    require(game.screen == Screen::Dialogue && game.dialogueLine == 0,
            "Holding the title selection skipped the opening line");
    readBriefing(game);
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
    readBriefing(game);
    require(game.player.lives == 3 && game.player.bombs == 3 && game.player.score == 0 &&
            game.sector == 1 && game.bullets.empty(), "Retry carried state from the previous run");
}

void checkResize() {
    Game game;
    game.setFieldWidth(800.0f);
    start(game);
    readBriefing(game);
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
    readBriefing(game);
    float firstContact = 0.0f, firstVolley = 0.0f;
    int arrivals = 0, openingFormation = 0, volleys = 0;
    for (int tick = 0; tick < static_cast<int>((RadioWindow + 10.0f) / Tick); ++tick) {
        game.update(Tick, {});
        if (!openingFormation && !game.enemies.empty()) {
            openingFormation = static_cast<int>(game.enemies.size());
            require(std::all_of(game.enemies.begin(), game.enemies.end(), [](const Enemy& e) {
                return e.kind == EnemyKind::Scout;
            }), "The introductory wave stopped teaching scout fire in isolation");
        }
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
    require(firstContact >= RadioWindow && firstContact < RadioWindow + 0.5f, "Opening formation missed the end of the radio window");
    require(firstVolley > firstContact + 0.4f && firstVolley < RadioWindow + 2.0f, "Opening volley did not have its windup");
    require(openingFormation == 3, "The introductory wave did not start with three scouts");
    require(arrivals >= 8 && volleys >= 9, "Opening formations left too much empty time");

    Game moving;
    start(moving);
    readBriefing(moving);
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

void checkBossTell(Game game) {
    const int phase = game.bossPhase;
    const float escapeDirection = game.player.pos.x < game.fieldWidth * 0.5f ? 1.0f : -1.0f;
    AttackTell locked{};
    float previous = 0.0f;
    int warningTicks = 0;
    for (int tick = 0; tick < 5 * 60 && game.bullets.empty(); ++tick) {
        Input input{};
        input.moveX = warningTicks ? escapeDirection : 0.0f;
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

void checkFloodgate(Game game, AttackTell warning) {
    require(warning.curtainRows == 1 && warning.gateHalfWidth > 64.0f && warning.duration >= 0.65f &&
            warning.gateX >= warning.gateHalfWidth && warning.gateX + warning.gateHalfWidth <= game.fieldWidth,
            "Floodgate did not teach a wider, well-telegraphed lane before the double boss gate");
    for (int tick = 0; tick < 90; ++tick) {
        game.update(Tick, {});
        bool left = false, right = false;
        for (const EnemyBullet& bullet : game.bullets) {
            if (bullet.kind != BulletKind::Diamond || std::abs(bullet.velocity.x) > 0.01f ||
                bullet.velocity.y <= 0.0f || bullet.pos.y >= 0.0f) continue;
            const float offset = bullet.pos.x - warning.gateX;
            require(std::abs(offset) >= warning.gateHalfWidth - 0.01f, "Floodgate fired inside the marked safe lane");
            left |= offset < 0.0f;
            right |= offset > 0.0f;
        }
        if (left && right) return;
    }
    require(false, "The floodgate relay never fired its announced curtain");
}

void checkFullClear(float width) {
    Game game;
    game.setFieldWidth(width);
    start(game);
    readBriefing(game);
    int sectors = 1, phases = 0;
    bool gate = false, crossingFan = false, victoryEvent = false;
    std::array<std::vector<std::size_t>, FinalSector> counts;
    float sectorStart = 0.0f;
    bool withdrew = false;
    for (int tick = 0; tick < 250 * 60 && game.screen == Screen::Playing; ++tick) {
        const std::size_t threats = game.enemies.size() + game.bullets.size();
        const bool leaving = game.withdrawing;
        const std::size_t bulletsBefore = game.bullets.size();
        game.update(Tick, pilot(game));
        if (leaving && game.withdrawing) {
            withdrew = true;
            require(game.bullets.size() <= bulletsBefore, "A hostile fired after its district was over");
            for (const Enemy& enemy : game.enemies)
                require(enemy.tell.pattern == AttackPattern::None, "A hostile wound up an attack while withdrawing");
        }
        require(game.sector >= 1 && game.sector <= FinalSector, "Sector index left the campaign");
        if (game.sectorTime < RadioWindow) {
            require(game.enemies.empty() && game.bullets.empty() && game.bossPhase == 0,
                    "Hostiles or a boss phase appeared during a sector's safe radio window");
        } else if (game.screen == Screen::Playing && game.finale == 0.0f && !game.withdrawing) {
            counts[game.sector - 1].push_back(game.bullets.size());
        }
        if (game.sector < FinalSector) {
            require(game.bossPhase == 0, "Boss phases began on a street stage");
            for (const Enemy& enemy : game.enemies) {
                require(enemy.kind != EnemyKind::Boss, "Boss spawned before the fifth stage");
                if (game.sector != 4) continue;
                if (!gate && enemy.kind == EnemyKind::Relay && enemy.tell.pattern == AttackPattern::Curtain) {
                    checkFloodgate(game, enemy.tell);
                    gate = true;
                }
                if (enemy.kind == EnemyKind::Lancer && enemy.tell.pattern == AttackPattern::Fan) crossingFan = true;
            }
        }
        for (const Event& event : game.events) {
            if (event.kind == EventKind::SectorChange) {
                require(game.sector == ++sectors, "Sector order skipped or repeated a sector");
                const float flown = game.elapsed - sectorStart;
                require(game.screen == Screen::Dialogue && game.sectorTime == 0.0f && !game.withdrawing &&
                        flown >= SectorDuration - Tick && flown < SectorDuration + WithdrawalLimit,
                        "Sector change missed its briefing or occurred at the wrong game time");
                // A bomb on the last frame empties the screen by itself.
                bool bombed = false;
                for (const Event& other : game.events) bombed |= other.kind == EventKind::Bomb;
                require(threats == 0 || bombed, "A conversation opened while hostiles or bullets were still on screen");
                sectorStart = game.elapsed;
            }
            if (event.kind == EventKind::BossPhase) {
                require(game.sector == FinalSector && game.bossPhase == ++phases,
                        "Boss phase order skipped or repeated a phase");
                require(game.phaseBreak > 1.0f && game.bullets.empty(), "Boss phase transition did not clear the field");
                if (phases == 1) {
                    require(std::abs(game.sectorTime - RadioWindow) <= 2 * Tick, "Boss did not arrive after its briefing");
                    checkBossWait(game);
                }
                if (width == FieldWidth) checkBossTell(game);
            }
            if (event.kind == EventKind::Victory) victoryEvent = true;
        }
        if (game.screen == Screen::Dialogue) {
            readBriefing(game);
            for (const Event& event : game.events) victoryEvent |= event.kind == EventKind::Victory;
        }
    }
    require(game.epilogue, "The campaign clear skipped its closing conversation");
    require(withdrew, "Hostiles never had to leave the screen before a conversation");
    require(game.screen == Screen::Victory && victoryEvent && phases == 3 && sectors == 5,
            "Pilot could not clear all five sectors and three boss phases");
    require(gate && crossingFan, "Fourth stage lost its floodgate relay or flanking fan attack");
    require(game.player.score > 10000 && game.player.lives > 0, "Clear did not award score or preserve a surviving player");
    std::array<std::size_t, FinalSector> median{};
    std::cout << "Width " << width << ", median/peak bullets by sector:";
    for (std::size_t i = 0; i < counts.size(); ++i) {
        auto& samples = counts[i];
        require(!samples.empty(), "Campaign contained an empty stage");
        std::sort(samples.begin(), samples.end());
        median[i] = samples[samples.size() / 2];
        std::cout << " " << median[i] << "/" << samples.back();
    }
    require(median[0] < median[1] && median[1] < median[2] && median[0] < median[3] && median[3] < median[4],
            "Campaign lost its introductory difficulty ramp or the escalation from floodgate to boss");
    if (width == FieldWidth)
        require(median.back() >= 65 && counts.back().back() >= 155, "Final combat lost its sustained overlapping volleys");
    std::cout << ". Cleared in " << game.elapsed << " s with " << game.player.lives
              << " lives, " << game.player.grazes << " grazes and " << game.player.score << " points.\n";
    start(game);
    readBriefing(game);
    require(game.sector == 1 && game.bossPhase == 0 && game.elapsed == 0.0f && game.player.score == 0 &&
            game.player.lives == 3 && game.player.bombs == 3 && game.fieldWidth == width,
            "Restarting after victory carried progress into the new campaign");
}

void checkPractice() {
    Game game;
    Input step{};
    step.chooseSector = -1;
    game.update(Tick, step);
    require(game.startSector == 1 && !game.practice(), "Choosing before the first district left the campaign start");
    step.chooseSector = 1;
    for (int n = 0; n < 2; ++n) game.update(Tick, step);
    require(game.startSector == 3 && game.practice() && game.screen == Screen::Title,
            "Stepping the starting district did not reach the third district");
    for (int n = 0; n < 5; ++n) game.update(Tick, step);
    require(game.startSector == FinalSector, "Starting district left the campaign");

    for (int district : {2, 4, FinalSector}) {
        game = Game{};
        game.chooseStartSector(district);
        for (int attempt = 0; attempt < 2; ++attempt) {
            start(game);
            bool sectorChange = false, victoryEvent = false;
            for (const Event& event : game.events) sectorChange |= event.kind == EventKind::SectorChange;
            require(game.sector == district && game.startSector == district && !sectorChange &&
                    game.player.score == 0 && game.player.lives == 3 && game.player.bombs == 3 &&
                    game.elapsed == 0.0f, "Practice did not open on a fresh flight of the chosen district");
            game.chooseStartSector(1);
            require(game.startSector == district, "Starting district changed during a flight");
            readBriefing(game);
            for (int tick = 0; tick < 120 * 60 && game.screen == Screen::Playing; ++tick) {
                game.update(Tick, pilot(game));
                require(game.sector == district, "Practice flew on into another district");
                for (const Event& event : game.events) victoryEvent |= event.kind == EventKind::Victory;
                if (game.screen == Screen::Dialogue) readBriefing(game);
            }
            require(game.screen == Screen::Victory && victoryEvent && game.enemies.empty() && game.bullets.empty(),
                    "Clearing a practice district did not end on its result screen");
            require(game.player.score > 0 && game.recordScore() == 0, "Practice score would be recorded as a best");
            if (district == FinalSector) require(game.bossPhase == 3, "Final practice ended before the Sentinel fell");
        }
    }
}
}  // namespace

int main() {
    try {
        checkControlsAndDamage();
        checkResize();
        checkOpeningPace();
        checkDialogueReveal();
        checkFinale();
        checkPractice();
        checkFullClear(FieldWidth);
        checkFullClear(480.0f);
    } catch (const std::exception& error) {
        std::cerr << "Gameplay test failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
