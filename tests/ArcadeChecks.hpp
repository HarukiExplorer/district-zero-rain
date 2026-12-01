#pragma once

#include "Game.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace neon::arcade_tests {
constexpr float tick = 1.f / 60.f;

inline void require(bool condition, const char* why) {
    if (!condition) throw std::runtime_error(why);
}
inline int events(const Game& game, EventKind kind) {
    return static_cast<int>(std::count_if(game.events.begin(), game.events.end(),
                                         [=](const Event& e) { return e.kind == kind; }));
}
inline void putScoutInSights(Game& game) {
    Enemy target{};
    target.pos = target.origin = {32.f, 90.f};
    target.hp = target.maxHp = 1;
    target.radius = 12.f;
    target.shotTimer = 9.f;
    game.enemies.push_back(target);
    game.shots.push_back({target.pos});
}
inline void graze(Game& game) {
    game.bullets.push_back({{game.player.pos.x + 14.f, game.player.pos.y}, {}, BulletKind::Orb, 3.f});
}

inline void checkLink() {
    Game game;
    game.startPractice(1);
    game.player.invulnerable = 0.f;
    for (int count = 1; count <= 11; ++count) {
        const int previous = game.player.score;
        putScoutInSights(game);
        game.update(tick, {});
        require(game.player.link.count == count && game.player.link.best == count &&
                game.player.score - previous == 120 + 25 * std::min(count - 1, 8) &&
                game.player.link.remaining == SignalLink::Window && !game.player.link.bridged &&
                events(game, EventKind::LinkStep) == (count > 1), "Shot kills lost a link or exceeded its score cap");
    }
    for (int i = 0; i < 130; ++i) game.update(tick, {});
    const float before = game.player.link.remaining;
    graze(game);
    graze(game);
    game.update(tick, {});
    require(game.player.link.bridged && events(game, EventKind::LinkBridge) == 1 &&
            std::abs(game.player.link.remaining - (before - tick + SignalLink::Bridge)) < .0001f,
            "A simultaneous double graze extended one link twice");
    for (int i = 0; i < 12; ++i) {
        graze(game);
        game.update(tick, {});
        require(events(game, EventKind::LinkBridge) == 0, "Grazing can bank time without another kill");
    }
    // We are beyond the ordinary deadline. Pausing freezes the only time remaining.
    const float held = game.player.link.remaining;
    Input pause; pause.pause = true;
    game.update(tick, pause);
    game.update(.25f, {});
    game.update(tick, pause);
    require(game.player.link.remaining == held, "Pause consumed signal link time");
    putScoutInSights(game);
    game.update(tick, {});
    require(game.player.link.count == 12 && !game.player.link.bridged, "Next kill didn't reconnect the extended link");
    for (int i = 0; i < 136; ++i) game.update(tick, {});
    require(game.player.link.count == 0 && game.player.link.remaining == 0.f && game.player.link.best == 12,
            "Timeout lost the best link or left the route live");
    graze(game);
    game.update(tick, {});
    require(events(game, EventKind::LinkBridge) == 0, "Standalone graze started a kill link");
    game.startPractice(3);
    require(game.player.link.best == 0, "New flight inherited previous route record");
}

inline void checkBreaks() {
    Game game;
    game.startPractice(1);
    game.player.invulnerable = 0.f;
    putScoutInSights(game);
    game.update(tick, {});
    Game critical = game;
    graze(critical);
    critical.bullets.push_back({critical.player.pos, {}, BulletKind::Orb, 3.f});
    critical.update(tick, {});
    require(critical.player.deathbombTime > 0.f && critical.player.link.count == 0 &&
            critical.player.link.best == 1 && events(critical, EventKind::LinkBridge) == 0,
            "Critical contact showed a graze bridge or retained the link");
    critical.update(.2f, {});
    require(critical.player.lives == 2 && !critical.player.link.count, "Respawn recovered the broken link");
    Input bomb; bomb.bomb = true;
    Game bombed = game;
    bombed.update(tick, bomb);
    require(!bombed.player.link.count && bombed.player.link.best == 1, "Bomb retained the link");
    for (float mark : {MidbossTime, SectorDuration}) {
        auto radio = game;
        radio.sectorTime = mark - tick * .5f;
        radio.update(tick, {});
        require(radio.screen == Screen::Dialogue && !radio.player.link.count && radio.player.link.best == 1,
                "Live kill link leaked into the boss's radio call");
    }
}

inline void checkRelayCut() {
    Game base;
    base.setFieldWidth(480.f);
    base.startPractice(3);
    for (int i = 0; i < 500; ++i) {
        base.update(tick, {});
        if (base.enemies.size() == 2 && base.enemies[1].volley > 0) break;
    }
    require(base.enemies.size() == 2 && base.enemies[0].relayId && base.enemies[1].relayId &&
            base.enemies[0].relayId != base.enemies[1].relayId, "Authored relay pair did not receive distinct addresses");
    const auto source = base.enemies[0].relayId, other = base.enemies[1].relayId;
    const auto owned = [](const Game& game, std::uint32_t id) {
        return std::count_if(game.bullets.begin(), game.bullets.end(), [=](const auto& b) { return b.relayId == id; });
    };
    require(owned(base, source) > 0 && owned(base, other) > 0, "A live relay emitted anonymous rounds");
    base.setFieldWidth(795.f);
    base.player.invulnerable = 4.f;
    for (auto& enemy : base.enemies) enemy.shotTimer = 10.f;
    // A dense curtain straddles two borders. Only its visible rounds earn credit and sparks.
    base.bullets.clear();
    for (int i = -1; i < 30; ++i) {
        auto& bullet = base.bullets.emplace_back();
        bullet.pos = {100.f + i * 5.f, i == -1 ? -6.f : 255.f};
        bullet.relayId = source;
    }
    base.bullets.push_back({{585.f, 425.f}});
    base.bullets.push_back({{600.f, 430.f}});
    base.bullets.back().relayId = other;
    Game shot = base;
    const auto target = shot.enemies[0].pos;
    shot.enemies[0].hp = 2;
    shot.shots.push_back({target});
    shot.update(tick, {});
    require(owned(shot, source) == 31 && events(shot, EventKind::RelayCut) == 0, "Nonlethal hit cleared a relay");
    shot.shots.push_back({shot.enemies[0].pos});
    shot.shots.push_back({shot.enemies[0].pos});
    shot.update(tick, {});
    require(shot.player.link.count == 1 && shot.player.score == 420 + 120 && owned(shot, source) == 0 &&
            owned(shot, other) == 1 && owned(shot, 0) == 1 && events(shot, EventKind::RelayCut) == 1 &&
            events(shot, EventKind::RelaySpark) == 10, "Cut cancelled an escort, exceeded its budget, or paid twice");
    bool first = false, last = false;
    for (const auto& event : shot.events) {
        if (event.kind == EventKind::RelayCut) require(event.value == 30, "Offscreen rounds earned credit");
        if (event.kind != EventKind::RelaySpark) continue;
        require(event.pos.y == 255.f, "Offscreen bullet left a spark");
        first |= event.pos.x == 100.f;
        last |= event.pos.x == 245.f;
    }
    require(first && last, "Cancellation sparks did not cover both ends of the volley");
    Game intercept = base;
    intercept.player.invulnerable = 0.f;
    intercept.enemies[0].hp = 1;
    intercept.bullets.clear();
    intercept.bullets.push_back({intercept.player.pos, {}, BulletKind::Orb, 3.f});
    intercept.bullets.back().relayId = source;
    intercept.shots.push_back({intercept.enemies[0].pos});
    intercept.update(tick, {});
    require(!intercept.player.deathbombTime && intercept.player.lives == 3 &&
            events(intercept, EventKind::RelayCut) == 1 && intercept.player.score == 430,
            "Cut on the collision frame did not open the promised path");
    Game quiet = base;
    quiet.enemies[0].hp = 1;
    quiet.bullets.clear();
    quiet.bullets.push_back({{50.f,-7.f}, {}, BulletKind::Orb, 3.f});
    quiet.bullets.back().relayId = source;
    quiet.shots.push_back({quiet.enemies[0].pos});
    quiet.update(tick, {});
    require(quiet.bullets.empty() && quiet.player.score == 420 && events(quiet, EventKind::RelayCut) == 0 &&
            events(quiet, EventKind::RelaySpark) == 0, "Unseen bullets awarded a fake cut");
    Game bombed = base;
    bombed.player.pos.x = bombed.enemies.front().pos.x;
    Input bomb; bomb.bomb = true;
    bombed.update(tick, bomb);
    require(bombed.player.link.count == 0 && bombed.player.score == 420 && events(bombed, EventKind::RelayCut) == 0 &&
            events(bombed, EventKind::RelaySpark) == 0 && owned(bombed, source) > 0,
            "Bomb damage harvested remote bullets outside the strike");
}

inline void check() {
    checkLink();
    checkBreaks();
    checkRelayCut();
}
}
