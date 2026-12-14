#pragma once
#include "ReentryChecks.hpp"

#include "Game.hpp"
#include "DistrictBosses.hpp"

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
    reentry_tests::finishCountdown(game);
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

inline void checkRelayWindow() {
    Game base;
    base.startPractice(3);
    for(int f=0;f<450 && (base.enemies.size()!=2 || base.enemies[1].volley<1);++f) base.update(tick,{});
    require(base.enemies.size()==2,"Expected the first pair of relays");
    base.player.pos={240.f,540.f};
    base.player.invulnerable=0.f;
    base.bullets.clear();
    base.pickups.clear();
    base.shots.clear();
    const auto id=base.enemies.front().relayId,other=base.enemies[1].relayId;
    for(auto& e:base.enemies) {
        e.hp=1;
        e.tell={};
        e.shotTimer=10.f;
    }
    const auto add=[](Game& game,std::uint32_t address,Vec2 p) {
        auto& bullet=game.bullets.emplace_back();
        bullet.relayId=address;bullet.pos=p;bullet.radius=3.f;
    };
    for(int n=0;n<14;++n) add(base,id,{float(67+12*n),222.f});
    add(base,other,{36,329});
    add(base,id,{32,-6});
    add(base,id,{254.f,540.f});
    base.update(tick,{});
    require(base.relayContacts(id)==15 && base.relayContacts(other)==1 && base.relayContacts(0)==0,
            "Relay meter counted hidden, unaddressed or foreign contacts");
    require(base.enemies[0].relayWindow.lit() && !base.enemies[1].relayWindow.lit() &&
            base.player.grazes==1,"A near pass must identify only the right relay");
    const auto fire=[](Game& game,int i){
        game.shots.push_back({game.enemies[i].pos});
        const int old=game.player.score;
        game.update(tick,{});
        return game.player.score-old;
    };
    Game hit=base;
    hit.pickups.push_back({{93,272}});
    require(fire(hit,0)==420+480 && hit.relayContacts(id)==0 && hit.relayContacts(other)==1 &&
            hit.pickups.size()==2 && !hit.pickups.front().attracted && hit.pickups.back().swept &&
            hit.pickups.back().attracted,"Tuned cut should boost at most twelve and recall only its own drop");
    require(std::count_if(hit.events.begin(),hit.events.end(),[=](const auto& e){
        return e.kind==EventKind::RelayCut && e.relayId==id && e.value==15 && e.boostedCut;
    })==1,"Cut receipt must carry the true count and its boost");
    for(int f=0;f<60 && hit.player.power==1;++f) hit.update(tick,{});
    require(hit.player.power==2,"Tuned drop never reached the pilot");
    Game foreign=base;
    require(fire(foreign,1)==430 && !foreign.pickups.back().attracted,
            "A close pass paid the bonus on a neighbouring transmitter");
    Game reset=base;
    reset.update(tick,{.bomb=true});
    for(const auto& e:reset.enemies) require(!e.relayWindow.lit(),"A bomb retained a tuned relay");
    Game contact=base;
    add(contact,other,contact.player.pos);
    contact.update(tick,{});
    require(contact.player.deathbombTime>0.f && !contact.enemies[0].relayWindow.lit(),
            "The bonus survived contact");
    Game paused=base;
    paused.update(tick,{.pause=true});
    for(int f=0;f<120;++f) paused.update(tick,{});
    require(paused.enemies[0].relayWindow.left==base.enemies[0].relayWindow.left,
            "Pause consumed a relay opportunity");
    for(int f=0;f<115;++f) base.update(tick,{});
    require(base.enemies[0].relayWindow.lit(),"The marked relay vanished early");
    Game nearEnd=base;
    add(nearEnd,id,{226,540});nearEnd.update(tick,{});
    require(nearEnd.enemies[0].relayWindow.left==GrazeWindow,"Fresh relay pass did not renew the window");
    for(int f=0;f<5;++f) base.update(tick,{});
    require(!base.enemies[0].relayWindow.lit() && fire(base,0)==420+120 && !base.pickups.back().attracted,
            "An expired pass or a previously grazed round retained the bonus");
}

inline void checkRelayReturn() {
    Game base;
    base.startPractice(2);
    base.enemies.clear();
    base.shots.clear();
    base.bullets.clear();
    auto& tx=base.enemies.emplace_back();
    tx.kind=EnemyKind::Relay;
    tx.hp=tx.maxHp=21;
    tx.relayId=9;
    tx.radius=21;
    tx.age=2;
    tx.origin={68,-30};
    tx.pos={98,105};
    tx.shotTimer=5;
    tx.relayWindow.left=GrazeWindow;
    auto& wire=base.bullets.emplace_back();
    wire.pos={260,322};wire.radius=4;wire.relayId=9;
    constexpr Input low{.focus=true};
    const auto beam=[](Game& game){
        game.shots.push_back({{260,331},{0,-1320}});
    };
    beam(base);
    for(int blocked=0;blocked<6;++blocked) {
        Game before=base;
        if(blocked==0) before.enemies[0].relayWindow={};
        if(blocked==1) before.bullets[0].relayId=6;
        if(blocked==2) before.bullets[0].holdTime=.10f;
        if(blocked==3) before.shots[0].fromWing=true;
        if(blocked==4) before.bullets[0].pos.x=270;
        before.update(tick,blocked==5 ? Input{} : low);
        require(before.enemies[0].hp==21 && !events(before,EventKind::RelayReturn),
                "An unmarked, off-axis, sleeping, cruise or wing shot became a return");
    }
    Game cross=base;
    cross.bullets[0].pos.x=250.f;
    cross.bullets[0].velocity.x=1200.f;
    cross.update(tick,low);
    require(cross.enemies[0].hp==21-RelayWindow::PulseDamage && events(cross,EventKind::RelayReturn)==1 &&
            cross.shots.empty() && cross.bullets.size()==1 && cross.bullets[0].pos.x==270.f,
            "Missed a swept crossing or made a hostile round safe on contact");
    Game block=base;
    auto& obstacle=block.enemies.emplace_back();
    obstacle.pos={260,330};
    obstacle.origin={260,330};
    obstacle.hp=obstacle.maxHp=4;obstacle.radius=8;
    block.update(tick,low);
    require(block.enemies[0].hp==21 && block.enemies[1].hp==3 && !events(block,EventKind::RelayReturn),
            "An intervening patrol must intercept the shot before the return");
    Game pace=base;
    beam(pace);
    pace.update(tick,low);
    require(events(pace,EventKind::RelayReturn)==1 && pace.shots.size()==1,"Twin shots bypassed the per-receiver cadence");
    const auto it=std::find_if(pace.events.begin(),pace.events.end(),[](const auto& e){return e.kind==EventKind::RelayReturn;});
    require(it->relayId==9 && it->pos.x==260.f && it->echoTarget.x==pace.enemies[0].pos.x,
            "Return trace lost its actual hit or destination");
    for(int f=1;f<=12;++f) {
        beam(pace);pace.update(tick,low);
        require(events(pace,EventKind::RelayReturn)==(f==12?1:0),"Return cadence differs from the advertised fifth-second");
    }
    Game finish=base;
    finish.enemies[0].hp=RelayWindow::PulseDamage;
    finish.update(tick,low);
    require(finish.enemies.empty() && finish.bullets.empty() && events(finish,EventKind::RelayCut)==1 &&
            finish.player.score==460 && finish.pickups.size()==1 && finish.pickups[0].attracted,
            "The last pulse must cut the rest of the salvo exactly once and recall its supply");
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
        if (event.kind == EventKind::RelayCut)
            require(event.value == 30 && event.relayId == source, "Cut lost its source or credited offscreen rounds");
        if (event.kind != EventKind::RelaySpark) continue;
        require(event.pos.y == 255.f && event.relayId == source, "Spark did not match the visible transmitter");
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

inline void checkInterruptedWarnings() {
    // Two transmitters have announced a gate this tick. Shooting one down must
    // not mute the other, even if their openings happen to share an x coordinate.
    Game road;
    road.setFieldWidth(480.f);
    road.startPractice(4);
    for (int i = 0; i < 2; ++i) {
        auto& relay = road.enemies.emplace_back();
        relay.kind = EnemyKind::Relay;
        relay.pos = relay.origin = {100.f + i * 240.f, 96.f};
        relay.relayId = 25 + i;
        relay.hp = relay.maxHp = 1;
        relay.radius = 21.f;
        relay.shotTimer = .6f;
    }
    auto both = road;
    both.update(tick, {});
    require(events(both, EventKind::CurtainWarning) == 2, "A live relay warning was dropped");
    road.shots.push_back({road.enemies[0].pos});
    road.update(tick, {});
    const auto surviving = std::find_if(road.events.begin(), road.events.end(),
        [](const Event& e) { return e.kind == EventKind::CurtainWarning; });
    require(road.enemies.size() == 1 && events(road, EventKind::CurtainWarning) == 1 &&
            surviving->relayId == road.enemies[0].relayId,
            "Destroying one of two relays announced the cancelled gate or muted its neighbor");

    for (int phase : {1, bossFor(4).phases}) {
        for (bool technique : {false, true}) {
            Game fight;
            fight.setFieldWidth(480.f);
            fight.startPractice(4);
            fight.bossPhase = phase;
            fight.phaseSeal.begin();
            auto& boss = fight.enemies.emplace_back();
            boss.kind = EnemyKind::Boss;
            boss.pos = boss.origin = {240.f,98.f};
            boss.hp = boss.maxHp = 1;
            boss.radius = 41.f;
            boss.maxHp = technique ? 2 : 1;
            boss.techniqueActive = technique;
            boss.shotTimer = 1.7f;
            auto intact = fight;
            const auto cue = technique ? EventKind::SignatureWarning : EventKind::CurtainWarning;
            // Use the last quiet frame so the lethal hit cancels a warning on its first frame.
            for (int i=0;i<120;++i) {
                fight=intact;
                intact.update(tick, {});
                if(events(intact,cue)) break;
            }
            require(events(intact, cue) == 1, "Intact guardian failed to announce its attack");
            fight.shots.push_back({fight.enemies.front().pos});
            fight.update(tick, {});
            require(events(fight, cue) == 0 && events(fight, EventKind::PhaseDecoded) == 1 &&
                    events(fight, phase == 1 ? EventKind::BossPhase : EventKind::BossDown) == 1,
                    "A cancelled warning competed with the completed guardian phase");
        }
    }
}

inline void check() {
    checkLink();
    checkBreaks();
    checkRelayCut();
    checkRelayWindow();
    checkRelayReturn();
    checkInterruptedWarnings();
}
}
