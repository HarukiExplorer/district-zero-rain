#pragma once

#include "Game.hpp"
#include "DistrictBosses.hpp"
#include "DistrictMidbosses.hpp"
#include "GuardianScore.hpp"
#include "TechniqueNames.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>
#include <set>

namespace neon::half_bar_tests {

inline void check() {
    constexpr float tick = 1.f/60.f;
    // A move may have a second movement, but no movement or title can be
    // borrowed by another bar. Save-file IDs must retain that ownership.
    std::set<std::string_view> names;
    std::set<BossSignature> owners;
    for (int district=1; district<=FinalSector; ++district) {
        for (bool midboss:{false,true}) {
            const auto& opponent=midboss ? midbossFor(district) : bossFor(district);
            for (int phase=1; phase<=opponent.phases; ++phase) {
                const auto title=phaseTitle(district,phase,midboss);
                if (title.empty() || !names.insert(title).second)
                    throw std::runtime_error("Two bars share a technique name");
                std::set<BossSignature> movements;
                for (int volley=0; volley<12; ++volley)
                    movements.insert(encounterTechnique(district,phase,volley,midboss));
                for (const auto movement:movements)
                    if (movement==BossSignature::None || !owners.insert(movement).second)
                        throw std::runtime_error("Two bars share a signature movement");
            }
        }
    }
    if (names.size()!=38)
        throw std::runtime_error("The guardian or interception score lost a named bar");
    TechniqueTake whirl{};
    whirl.kind=BossSignature::Maelstrom;
    whirl.difficulty=Difficulty::Normal;
    whirl.phase=2; whirl.beats=3; whirl.side=1; whirl.focusX=.5f; whirl.focusY=510.f;
    whirl.legacy=true;
    const auto oldSpoke=whirl.plan(480.f,FieldHeight).path(0,0);
    whirl.legacy=false;
    whirl.phase=3;
    const auto newSpoke=whirl.plan(480.f,FieldHeight).path(0,0);
    if (std::abs(oldSpoke.turnRate-2.52f)>.001f || newSpoke.turnRate<=oldSpoke.turnRate)
        throw std::runtime_error("An older recorded whirlpool lost its original tangent speed");
    struct Field { float width; Difficulty rank; };
    constexpr float wideField = FieldHeight * 16.f / 9.f;
    for (const auto [width,rank] : {Field{320.f,Difficulty::Hard},Field{360.f,Difficulty::Hard},
                                   Field{FieldWidth,Difficulty::Normal},Field{wideField,Difficulty::Normal},
                                   Field{wideField,Difficulty::Ultimate}}) {
        for (int sector=1; sector<=FinalSector; ++sector) {
            const auto& guardian = bossFor(sector);
            double previousRate = 0;
            for (int phase=1; phase<=guardian.phases; ++phase) {
                Game game;
                game.startPractice(sector);
                game.setFieldWidth(width);
                game.difficulty=rank;
                game.bossPhase = phase;
                game.player.invulnerable = 60.f;
                Enemy boss;
                boss.kind = EnemyKind::Boss;
                boss.pos = {width*.5f,98.f};
                boss.radius = 41.f;
                boss.hp = boss.maxHp = guardian.phaseHp(phase);
                game.enemies.push_back(boss);
                auto& enemy = game.enemies.front();
                const auto require = [&](bool ok, const char* reason) {
                    if (!ok) throw std::runtime_error("District "+std::to_string(sector)+" bar "+
                                                      std::to_string(phase)+": "+reason);
                };

                int rounds = 0;
                float firstShot = 0.f;
                while (enemy.volley<9 && game.elapsed<30.f) {
                    game.update(tick,{});
                    require(!enemy.techniqueActive && enemy.tell.pattern!=AttackPattern::Signature,
                            "a full bar started a technique");
                    for (const auto& event : game.events) {
                        if (event.kind!=EventKind::EnemyShot) continue;
                        require(event.enemyAttack!=EnemyAttack::Signature,"a full bar fired a technique");
                        if (enemy.volley==1) { firstShot=game.elapsed; continue; }
                        const auto& attack = game.bossDischarge.attack;
                        if (attack.pattern==AttackPattern::Curtain) {
                            for (int row=0; row<attack.curtainRows; ++row)
                                for (float x=AttackTell::curtainFirstX(row); x<width; x+=AttackTell::CurtainPitch)
                                    rounds+=attack.curtainFiresAt(x);
                        } else rounds+=attack.count+attack.echo.count;
                    }
                }
                require(enemy.volley==9 && firstShot>0.f,"ordinary fire stalled");
                const double rate=rounds/(game.elapsed-firstShot);
                require(rate>previousRate,"ordinary rounds per second did not rise after a bar break");
                previousRate=rate;
                require(game.journal.empty(),"ordinary fire entered the technique journal");

                if (phase==1 && width==480.f) {
                    // A bomb may jump over the mark in a single damage call. An odd HP
                    // capacity must enter on the first whole HP below the midpoint.
                    Game bombing=game;
                    auto& hull=bombing.enemies.front();
                    hull.maxHp=guardian.phaseHp(phase)+1;
                    hull.hp=hull.maxHp/2+2;
                    bombing.player.pos.x=hull.pos.x;
                    const int before=hull.hp;
                    Input pulse;
                    pulse.bomb=true;
                    bombing.update(tick,pulse);
                    require(hull.techniqueActive && hull.hp==before-34 && !bombing.phaseSeal.eligible,
                            "a bomb lost damage or skipped the technique at half health");
                }

                const auto hit = [&] {
                    game.shots.push_back({enemy.pos,{}});
                    game.update(tick,{});
                };
                enemy.hp = enemy.maxHp/2+2;
                hit();
                require(!enemy.techniqueActive && enemy.hp==enemy.maxHp/2+1,"changed one hit too early");
                // A road bullet and a boss bullet can share the playfield. Only the
                // outgoing normal pattern should dissolve as the warning opens.
                game.bullets.push_back({{30.f,200.f},{},BulletKind::Orb,4.f});
                enemy.shotTimer = 0.f; // Fire a regular volley on the exact tick the player crosses half.
                hit();
                const auto first = guardianTechnique(sector,phase,0);
                require(enemy.hp==enemy.maxHp/2 && enemy.techniqueActive && enemy.volley==0,
                        "did not switch on the hit that reached half");
                require(std::count_if(game.events.begin(),game.events.end(),[&](const Event& ev){
                    return ev.kind==EventKind::TechniqueShift && ev.signature==first && ev.bossPhase==phase;
                })==1,"missing or duplicate technique change");
                require(game.bullets.size()==1 && !game.bullets.front().guardianRound &&
                        game.bossDischarge.attack.pattern==AttackPattern::None,
                        "the outgoing fire survived or unrelated bullets disappeared");
                require(std::none_of(game.events.begin(),game.events.end(),[](const Event& ev){
                    return ev.kind==EventKind::EnemyShot || ev.kind==EventKind::CurtainWarning;
                }),"a cancelled regular volley still sounded");
                hit();
                require(std::none_of(game.events.begin(),game.events.end(),[](const Event& ev){
                    return ev.kind==EventKind::TechniqueShift;
                }),"another hit restarted the technique");
                float warnedAt = 0.f, lead = 0.f;
                auto old=game.bullets.front();
                old.guardianRound=old.crossfireRound=true;
                old.relayId=901;
                game.bullets.push_back(old);
                for (int frame=0; frame<240 && enemy.volley==0; ++frame) {
                    game.update(tick,{});
                    for (const auto& ev : game.events) {
                        if (ev.kind==EventKind::SignatureWarning) {
                            require(ev.signature==first,"wrong opening technique");
                            warnedAt=game.elapsed;
                            lead=enemy.tell.duration;
                        } else if (ev.kind==EventKind::EnemyShot) {
                            require(ev.signature==first && warnedAt>0.f && game.elapsed-warnedAt+tick>=lead-.001f,
                                    "first technique fired before its announced lead");
                        }
                    }
                }
                require(enemy.volley==1 && game.journal.size()==1 && game.journal.front().kind==first,
                        "the opening technique never fired or was lost from practice");
                require(std::any_of(game.bullets.begin(),game.bullets.end(),[](const auto& b){return b.relayId==901;}),
                        "The first signature beat erased old normal fire");
            }
        }
    }
}

} // namespace neon::half_bar_tests
