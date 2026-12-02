#pragma once

#include "Game.hpp"
#include "DistrictBosses.hpp"
#include "RelayFunnelChecks.hpp"
#include "InstrumentCombatChecks.hpp"
#include "SignatureMountChecks.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace neon::boss_pattern_tests {

inline void checkFramedEngravings() {
    constexpr float dt=1.f/60.f,tau=6.2831853f;
    for(float width:{180.f,320.f,480.f,720.f}) for(bool mid:{false,true}) for(auto rank:allDifficulties) {
        Game game;
        game.startPractice(5);
        game.setFieldWidth(width); game.difficulty=rank;
        if(mid) {
            game.sectorTime=game.interceptionTime()-.5f*dt;
            game.update(dt,{});
            game.midbossPhase=1; game.bossPhase=0;
        } else {
            game.sectorTime=SectorDuration+1.f; game.bossPhase=2;
        }
        game.screen=Screen::Playing; game.bossIntro={}; game.enemies.clear(); game.bullets.clear();
        auto& boss=game.enemies.emplace_back();
        boss.kind=mid ? EnemyKind::Midboss : EnemyKind::Boss;
        boss.radius=mid ? 28.f : 41.f; boss.pos=boss.origin={width*.5f,98.f};
        boss.hp=boss.maxHp=500; boss.shotTimer=.55f;
        // Use positive volley indices too: the second engraving has turned.
        boss.volley=mid ? 3 : 4;
        game.player.pos={width*.5f,586.f}; game.player.invulnerable=20.f;
        while(game.bossDischarge.attack.engravingWidth==0.f && game.elapsed<4.f) game.update(dt,{});
        const auto shot=game.bossDischarge.attack;
        if(!shot.releaseHull || shot.engravingWidth!=width)
            throw std::runtime_error("A live fifth-district spiral failed to present its complete figure");
        for(int frame=1;frame<51;++frame) game.update(dt,{});
        const int faces=mid ? 3 : 5, n=shot.count+shot.echo.count;
        if(int(game.bullets.size())<n) throw std::runtime_error("The engraving disappeared before opening");
        Vec2 hub{};
        for(int i=0;i<n;++i) {
            const auto& live=game.bullets[i]; const auto p=live.pos;
            const bool reply=i>=shot.count;
            const auto ray=shot.rayPath(*shot.releaseHull,reply,reply?i-shot.count:i);
            const auto promised=ray.pointAt(.85f),tail=ray.velocityAt(1.25f);
            if(!live.guardianRound || live.fieldRound || live.crossfireRound || live.batteryRound ||
               std::hypot(p.x-promised.x,p.y-promised.y)>.09f || ray.extinguishAtBend || tail.y<45.f ||
               p.x<6.f || p.x>width-6.f || p.y<12.f || p.y>FieldHeight-90.f)
                throw std::runtime_error("A live crest clipped the plate, stalled or missed the firing guide");
            hub.x+=p.x/n; hub.y+=p.y/n;
        }
        if(hub.y-shot.releaseHull->y<145.f)
            throw std::runtime_error("The crest opened behind the guardian");
        const float pitch=tau/faces,cosine=std::cos(pitch),sine=std::sin(pitch);
        std::vector<float> exits;
        for(bool reply:{false,true}) {
            const int count=reply?shot.echo.count:shot.count,offset=reply?shot.count:0;
            if(!count) continue;
            const int teeth=count/faces;
            if(count%faces!=0 || teeth<3)
                throw std::runtime_error("A live face is missing its tip or opposite flank");
            for(int i=0;i<count;++i) {
                const auto p=game.bullets[offset+i].pos,q=game.bullets[offset+(i+teeth)%count].pos;
                const float x=p.x-hub.x,y=p.y-hub.y;
                if(std::hypot(x*cosine-y*sine+hub.x-q.x,x*sine+y*cosine+hub.y-q.y)>.09f)
                    throw std::runtime_error("A real firing pen missed a rotated copy of its face");
                if(!reply && i%teeth==teeth/2) exits.push_back(std::atan2(y,x)+pitch*.5f);
            }
        }
        // Each seam must actually admit the focused ship between both inks.
        for(const float exit:exits) for(int i=0;i<n;++i) {
            const Vec2 p=game.bullets[i].pos;
            const float x=p.x-hub.x,y=p.y-hub.y,cs=std::cos(exit),sn=std::sin(exit);
            if(x*cs+y*sn>0.f && std::abs(y*cs-x*sn)<=game.bullets[i].radius+3.f)
                throw std::runtime_error("A framed engraving's passage is narrower than the ship");
        }
        auto tiny=shot;
        tiny.refitWidth(1.f/width);
        for(int i:{0,tiny.count/2,tiny.count-1}) {
            const auto p=tiny.rayPath(*tiny.releaseHull,false,i).pointAt(.85f);
            if(!std::isfinite(p.x) || !std::isfinite(p.y) || p.x<0.f || p.x>1.f)
                throw std::runtime_error("An engraving refitted below its rim margin became invalid");
        }
    }
}

inline void checkGeometricVolleys() {
    const Vec2 hull{240.f,100.f};
    constexpr float tau=6.2831853f;
    AttackTell shot;
    shot.pattern=AttackPattern::Ring; shot.count=120; shot.speed=200.f;
    shot.spacing=tau/shot.count; shot.angle=(shot.count-1)*shot.spacing*.5f;
    shot.echo=shot.primary();
    const auto radius=[&](int i,bool reply=false) {
        const auto round=shot.rayPath(hull,reply,i);
        const auto p=round.pointAt(.85f);
        return std::hypot(p.x-hull.x,p.y-hull.y);
    };
    shot.mountSector=3;
    for(int i=0;i<40;++i) {
        if(std::abs(radius(i)-radius(i+40))>.003f ||
           std::abs((radius(i)+radius(i,true))-(radius(0)+radius(0,true)))>.004f)
            throw std::runtime_error("Carrier crests no longer repeat in thirds and oppose their echoes");
    }
    if(radius(10)-radius(30)<90.f)
        throw std::runtime_error("The three carrier lobes collapsed into a circular ring");
    shot.mountSector=5; shot.interceptionMount=true;
    const auto corner=shot.rayPath(hull,false,20).pointAt(.85f);
    const auto midpoint=shot.rayPath(hull,false,0).pointAt(.85f);
    if(std::abs(midpoint.x-corner.x)>.003f || radius(20)<1.99f*radius(0))
        throw std::runtime_error("The wax signet lost a flat side or its inscribed corner");
    shot.interceptionMount=false;
    for(int i=0;i<96;++i) {
        if(std::abs(radius(i)-radius(i+24))>.003f ||
           std::abs(radius(i)-radius((i+12)%120,true))>.003f)
            throw std::runtime_error("The five real nibs missed their shared rose-window contour");
    }
    if(radius(0)-radius(12)<100.f)
        throw std::runtime_error("The rose window lost the depth between its petals");
    shot.mountSector=2; shot.interceptionMount=true; shot.pattern=AttackPattern::Fan;
    shot.count=17; shot.spacing=.09f; shot.angle=tau*.25f;
    const auto wire=[&](int i){return shot.rayPath(hull,false,i).pointAt(.85f);};
    const auto middle=wire(8),edge=wire(16);
    for(int i=0;i<8;++i) {
        const auto a=wire(i),b=wire(16-i);
        if(std::abs(a.y-b.y)>.003f || std::abs((a.x+b.x)*.5f-middle.x)>.003f)
            throw std::runtime_error("The suspended wire no longer reflects about its lowest point");
    }
    const float sag=middle.y-edge.y,quarter=wire(12).y;
    const float expected=(std::cosh(1.4f)-std::cosh(.7f))/(std::cosh(1.4f)-1.f);
    if(sag<45.f || std::abs((quarter-edge.y)/sag-expected)>.0002f)
        throw std::runtime_error("The flight of the contact wire lost its hanging catenary");
}

inline void check() {
    checkSignatureMounts();
    checkRelayFunnels();
    checkInterruptibleInstruments();
    checkGeometricVolleys();
    checkFramedEngravings();
    constexpr float tick = 1.f / 60.f;
    const auto require = [](bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
    };
    const auto encounter = [](int sector, int phase, int volley, float x, float width) {
        Game game;
        game.screen = Screen::Playing;
        game.setFieldWidth(width);
        game.sector = sector;
        game.bossPhase = phase;
        game.player.pos = {x, 550.f};
        auto& boss = game.enemies.emplace_back();
        boss.kind = EnemyKind::Boss;
        boss.pos = boss.origin = {width * .5f, 98.f};
        boss.hp = boss.maxHp = bossFor(sector).phaseHp(phase);
        boss.radius = 41.f;
        boss.volley = volley;
        boss.shotTimer = .8f;
        return game;
    };
    for(int volley:{0,2,4,6}) {
        auto game=encounter(5,8,volley,240.f,480.f);
        game.difficulty=Difficulty::Ultimate;
        for(int frame=0;frame<70 && game.enemies.front().tell.pattern==AttackPattern::None;++frame) game.update(tick,{});
        const auto& tell=game.enemies.front().tell;
        if(volley%4==0)
            require(tell.pattern==AttackPattern::Curtain && (volley==0 ? tell.gateX>240.f : tell.gateX<240.f),
                    "The two final shutters no longer alternate across the pilot");
        else require(tell.pattern==AttackPattern::Fan && tell.echo.count && tell.crossfire.count() &&
                     tell.kind!=tell.echo.kind && tell.speed>tell.echo.speed,
                     "The fast nib and slower countersignature were replaced by another shutter");
    }
    struct Example { int sector, phase, volley, primaryGroup, echoGroup; };
    for (const Example example : {Example{1,1,2,3,1}, {2,1,2,2,1}, {2,2,2,2,2}, {3,1,2,3,1}, {3,2,2,3,3},
                                   {4,1,3,3,1}, {4,2,3,3,1}, {5,1,3,3,2}, {5,2,2,4,3},
                                   {5,4,3,4,4}, {5,6,3,4,4}, {5,8,3,4,4}}) {
        Game game = encounter(example.sector, example.phase, example.volley, 240.f, 480.f);
        AttackTell tell;
        Vec2 firstHull{};
        for (int frame=0; frame<70 && game.bullets.empty(); ++frame) {
            game.update(tick, {});
            const auto& next = game.enemies.front().tell;
            if (next.pattern != AttackPattern::None && tell.pattern==AttackPattern::None) {
                tell=next;
                firstHull=game.enemies.front().pos;
            }
        }
        require(tell.group.size == example.primaryGroup && tell.echo.group.size == example.echoGroup,
                "Boss lost its district's grouped barrage");
        const auto hull=game.enemies.front().pos;
        require(tell.releaseHull && std::abs(hull.x-firstHull.x)>1.f &&
                std::hypot(tell.releaseHull->x-hull.x,tell.releaseHull->y-hull.y)<2.f,
                "A drifting guardian did not reach the firing position announced at the start of the warning");
        const auto first=tell.rayPath(hull,false,0);
        const auto last=tell.rayPath(hull,false,tell.count-1);
        switch(example.sector) {
        case 1: require(first.acceleration.y*last.acceleration.y<0.f && first.origin.x!=hull.x,
                        "Gate cannon no longer lays a staircase from its shoulder"); break;
        case 2: require(std::abs(first.turnRate*first.curveTime)>.45f && first.origin.x<hull.x,
                        "Raven wingtip feather no longer hooks across its pass"); break;
        case 3: require(first.curveTime==0.f && std::abs(first.origin.x-hull.x)>12.f &&
                        !game.enemies.front().funnels.empty(),"Dish and repeaters lost their separated emitters"); break;
        case 4: require(first.acceleration.y>100.f && last.origin.x<first.origin.x,
                        "Hydraulic manifold no longer ejects falling drops"); break;
        case 5: {
            std::vector<Vec2> nibs;
            for (int ray=0;ray<tell.count;++ray) {
                const Vec2 p=tell.rayPath(hull,false,ray).origin;
                if (std::none_of(nibs.begin(),nibs.end(),[&](Vec2 n){return n.x==p.x && n.y==p.y;})) nibs.push_back(p);
            }
            require(nibs.size()==5,"Cathedral lost its five independent nib origins");
            break;
        }
        }
        require(game.bullets.size() == static_cast<std::size_t>(tell.count + tell.echo.count + tell.curtain.count()+tell.crossfire.count()),
                "The grouped attack produced a different number of shots than its tell");
        std::size_t index = 0;
        for (const bool echo : {false, true}) {
            const auto bank=echo ? tell.echo : tell.primary();
            if (!bank.count) continue;
            require(bank.count % bank.group.size == 0, "Truncated projectile group at one end of a bank");
            if (bank.group.size > 1) {
                const float alley = bank.angleAt(bank.group.size) - bank.angleAt(bank.group.size - 1);
                require(alley > 2.f * bank.group.spacing && 2.f * 150.f * std::sin(alley * .5f) > 30.f,
                        "Grouped fire no longer opens a readable passage between spokes");
            }
            if (example.sector == 5 && example.phase >= 3)
                require(bank.angleAt(bank.count / 2) - bank.angleAt(bank.count / 2 - 1) > .6f,
                        "The final counterpoint fan covered its central approach between fast gates");
            for (int ray=0; ray<bank.count; ++ray) {
                const auto& b = game.bullets.at(index++);
                const auto path=tell.rayPath(firstHull,echo,ray);
                const auto v=path.velocityAt(tick), p=path.pointAt(tick);
                require(std::hypot(b.velocity.x-v.x,b.velocity.y-v.y)<.025f &&
                        std::hypot(b.pos.x-p.x,b.pos.y-p.y)<.025f,
                        "Grouped shot left a different mount or trajectory from its tell");
            }
        }
    }
    // Undertow's pressure burst gains a slower bank on every bar. The needles stay inside the
    // alleys between the fast triplets at every rank, and only the last bar pulls them aside.
    for (const Difficulty difficulty : allDifficulties) {
        for (int phase = 1; phase <= bossFor(4).phases; ++phase) {
            float firstPull = 0.f;
            for (int volley : {1, 3}) {
                Game game = encounter(4, phase, volley, 240.f, 480.f);
                game.difficulty = difficulty;
                AttackTell tell;
                for (int frame=0; frame<90 && game.bullets.empty(); ++frame) {
                    game.update(tick, {});
                    const auto& next = game.enemies.front().tell;
                    if (next.pattern != AttackPattern::None) tell = next;
                }
                const auto burst = tell.primary();
                const auto& undertow = tell.echo;
                const int strands = std::min(3, phase - 1);
                require(tell.pattern == AttackPattern::Fan && burst.group.size == 3 && burst.count % 3 == 0 && burst.count >= 6,
                        "The sluice lost the triplets of its pressure burst");
                const int alleys = burst.count / 3 - 1;
                require(undertow.count == alleys * strands &&
                        game.bullets.size() == static_cast<std::size_t>(burst.count + undertow.count + tell.curtain.count() + tell.crossfire.count()),
                        "The undertow did not gain one strand per bar or fired differently from its tell");
                if (!strands) continue;
                require(undertow.group.size == strands && undertow.kind != burst.kind && undertow.speed < burst.speed * .62f,
                        "The undertow can no longer be told apart from the burst it follows");
                float pull = 0.f;
                for (int alley = 0; alley < alleys; ++alley) {
                    const float left = burst.angleAt(alley*3 + 2), right = burst.angleAt(alley*3 + 3);
                    const float first = undertow.angleAt(alley*strands), last = undertow.angleAt(alley*strands + strands - 1);
                    require(first > left + .004f && last < right - .004f && last >= first,
                            "The undertow drifted out of the alley between two triplets");
                    pull = (first + last - left - right) * .5f;
                    require(phase >= 5 ? std::abs(pull) > (right - left) * .2f : std::abs(pull) < .0005f,
                            "The undertow pulled aside before the last bar or stayed centred on it");
                }
                if (volley == 1) firstPull = pull;
                else require(phase < 5 || pull * firstPull < 0.f, "The last bar's undertow kept pulling to the same side");
            }
        }
    }
    for (float width : {360.f, 795.f, 1680.f}) {
        for (const auto pilot : {Pilot::Nagi, Pilot::Kohaku, Pilot::Shion}) {
            for (const auto stage : {Example{4,1,2,0,0}, {4,2,4,0,0}, {5,4,2,0,0}}) {
                for (float startX : {11.f, width * .5f, width - 11.f}) {
                    Game game = encounter(stage.sector, stage.phase, stage.volley, startX, width);
                    game.pilot = pilot;
                    AttackTell tell;
                    int warnedFrames=0;
                    // Begin moving a quarter-second after seeing the gate, then hold the opening
                    // at the very top of the playfield, where the fast rows arrive first.
                    game.player.pos.y=22.f;
                    for (int frame=0; frame<65; ++frame) {
                        Input move;
                        if (warnedFrames >= 15) {
                            const float delta = tell.gateX - game.player.pos.x;
                            move.moveX = std::clamp(delta / (tick * PlayerCruiseSpeed), -1.f, 1.f);
                        }
                        game.update(tick, move);
                        const auto& next = game.enemies.front().tell;
                        if (next.pattern == AttackPattern::Curtain) { tell = next; ++warnedFrames; }
                    }
                    require(warnedFrames >= 39 && tell.speed >= 325.f && tell.gateHalfWidth >= 64.f &&
                            std::abs(game.player.pos.x - tell.gateX) < 1.f,
                            "Pilot could not reach the locked fast gate after reaction time");
                    require(!game.bullets.empty() && game.player.deathbombTime == 0.f && game.player.lives == 3,
                            "Fast gate damaged a pilot in the announced opening");
                }
            }
        }
    }
    // Two pilots start in the same closed column. Both react after 250 ms and stay
    // focused; one reads the warning and the other waits for the first row to launch.
    Game early = encounter(5, 4, 2, 243.f, 480.f);
    Game late = early;
    AttackTell finalGate;
    int warningFrames=0, flightFrames=0, frontArrival=0, rearArrival=0;
    bool lateHit=false;
    for (int frame=0; frame<82; ++frame) {
        const auto steer = [&](const Game& g, int seenFrames) {
            Input input;
            input.focus = true;
            if (seenFrames >= 15) input.moveX = std::clamp((finalGate.gateX - g.player.pos.x) / (tick * PlayerFocusSpeed), -1.f, 1.f);
            return input;
        };
        early.update(tick, steer(early, warningFrames));
        late.update(tick, steer(late, flightFrames));
        lateHit |= late.player.deathbombTime > 0.f;
        const auto& tell = early.enemies.front().tell;
        if (tell.pattern == AttackPattern::Curtain) {
            if (warningFrames) require(tell.gateX == finalGate.gateX, "Fast gate followed the evading pilot");
            finalGate = tell;
            ++warningFrames;
        }
        if (!flightFrames && early.bullets.empty()) continue;
        ++flightFrames;
        for (const auto& b : early.bullets) {
            if (b.pos.y < early.player.pos.y) continue;
            int& arrival = b.velocity.y == finalGate.speed ? frontArrival : rearArrival;
            if (!arrival) arrival=flightFrames;
        }
    }
    require(frontArrival >= 14 && frontArrival <= 18 && rearArrival > frontArrival && rearArrival <= 18 &&
            early.player.lives == 3 && early.player.deathbombTime == 0.f && lateHit,
            "The final double gate no longer rewards moving during the tell before the quarter-second strike");
    for (float dx : {0.f, 19.f, 24.f}) {
        Game game;
        game.screen = Screen::Playing;
        game.bossPhase = 1;
        game.player.pos = {240.f,625.f};
        game.bullets.push_back({{240.f+dx,623.f}, {0.f,2280.f}, BulletKind::Diamond, 4.f});
        game.update(tick, {});
        require(game.bullets.empty() && (game.player.deathbombTime > 0.f) == (dx < 7.f) &&
                game.player.grazes == (dx == 19.f ? 1 : 0),
                "Fast row left the field before its bottom-edge hit or graze was resolved");
    }
    for (float miss : {6.6f, 21.6f, 22.3f}) {
        Game game;
        game.screen = Screen::Playing;
        game.bossPhase = 1;
        game.player.pos = {240.f,550.f};
        game.bullets.push_back({{246.8f,550.f + miss}, {-400.f,0.f}, BulletKind::Diamond, 4.f});
        Input move;
        move.moveX = 1.f;
        game.update(tick, move);
        require((game.player.deathbombTime > 0.f) == (miss < 7.f) &&
                game.player.grazes == (miss > 7.f && miss < 22.f ? 1 : 0),
                "Fast relative motion lost contact, rounded a graze into a hit, or enlarged the hitbox");
    }
}

} // namespace neon::boss_pattern_tests
