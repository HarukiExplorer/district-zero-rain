#pragma once
#include "Game.hpp"
#include <stdexcept>

namespace neon::boss_pattern_tests {
inline Game instrumentEncounter(BossSignature kind,int sector,int phase) {
    Game g;
    g.screen=Screen::Playing; g.sector=sector; g.extra=sector==ExtraSector;
    g.difficulty=Difficulty::Ultimate; g.bossPhase=phase;
    g.player.pos={220.f,550.f}; g.player.invulnerable=80.f;
    auto& e=g.enemies.emplace_back(); e.kind=EnemyKind::Boss;
    e.pos=e.origin={240.f,98.f}; e.radius=41.f;
    e.hp=e.maxHp=1000; e.techniqueActive=true; e.age=2.f; e.shotTimer=.70f;
    auto& tell=e.tell; tell.pattern=AttackPattern::Signature; tell.duration=1.f; tell.interval=2.f;
    tell.signature={kind,3,phase,1,480.f,640.f,{205.f,465.f},Difficulty::Ultimate};
    tell.signature.beats=tell.signature.authoredBeats();
    return g;
}

inline void shootDrone(Game& g,Vec2 centre,int shots) {
    for(int i=0;i<shots;++i) g.shots.push_back({centre,{0.f,0.f}});
    g.update(.001f,{});
}

inline void checkInterruptibleInstruments() {
    const auto insist=[](bool ok,const char* why) {if(!ok) throw std::runtime_error(why);};
    constexpr float tick=1.f/60.f;
    auto binary=instrumentEncounter(BossSignature::BinaryStar,6,2);
    auto& boss=binary.enemies.front();
    for(int i=0;i<140 && !std::any_of(binary.bullets.begin(),binary.bullets.end(),[](const auto& b){return b.instrumentTag && b.holdTime<=0;});++i)
        binary.update(tick,{});
    auto& wing=boss.instruments;
    const auto tagged=[&](int slot,bool held) {
        return std::count_if(binary.bullets.begin(),binary.bullets.end(),[&](const auto& b){return b.instrumentTag==wing.tag(0,slot) && (b.holdTime>0.f)==held;});
    };
    insist(wing.kind==InstrumentSet::Stellar && wing.instrument(0,0),"Missing physical binary star");
    auto& first=wing.banks.front()[0]; auto& surviving=wing.banks.front()[1];
    insist(first.visible && first.travel==1.f && tagged(0,false) && tagged(0,true),"A persistent shooter needs both live and pending rays");
    const int released=tagged(0,false);
    shootDrone(binary,first.centre,1);
    insist(first.hp==first.maxHp-1 && first.flash>0.f,"A normal shot must damage the carrier body");
    shootDrone(binary,surviving.centre,1);
    insist(surviving.flash>0.f && !surviving.armoured,"Expected hull feedback before protection activates");
    shootDrone(binary,first.centre,first.hp);
    insist(binary.phaseSeal.interception==200 && binary.player.score==200,
           "A seated optical instrument did not award one direct interception");
    insist(!first.hp && surviving.armoured && tagged(0,false)==released && !tagged(0,true),"Disabling a docked star must preserve its live pulse and cancel only pending pulses");
    insist(surviving.flash==0.f,"Armour activation replayed a hull strike as a deflection");
    const int protectedHp=surviving.hp;
    shootDrone(binary,surviving.centre,protectedHp+1);
    insist(binary.player.score==200,"A blocked hit paid another interception bonus");
    insist(std::count_if(binary.events.begin(),binary.events.end(),[](const auto& e) {
        return e.kind==EventKind::ShieldDeflect;
    })==1,"A simultaneous shot packet must produce one deflection");
    insist(surviving.hp==protectedHp && surviving.flash>0.f && tagged(1,true),"Protected paired star must keep emitting after a whole shot packet");
    for(int i=0;i<85;++i) binary.update(tick,{});
    insist(!tagged(0,true) && tagged(1,false),"Later stellar beats ignored interrupted/guarded slots");
    for(int i=0;i<350 && boss.returningDrones.empty();++i) binary.update(tick,{});
    insist(boss.returningDrones.size()==1 && boss.returningDrones.front().slot==1 && surviving.returning &&
           !surviving.visible && first.hp==0,"Only the surviving star must recover to its carrier");
    const auto departure=boss.returningDrones.front();
    insist(departure.from==surviving.pose.nose && departure.launchSide==surviving.launch.side &&
           departure.armoured && departure.age==0.f && !tagged(1,true),"Star left before its own last muzzle flash");
    binary.update(tick,{});
    insist(boss.returningDrones.size()==1 && boss.returningDrones.front().age>0.f,"Star vanished during recovery");
    for(int i=0;i<60 && !boss.returningDrones.empty();++i) binary.update(tick,{});
    insist(boss.returningDrones.empty(),"Star remained in flight after docking");

    auto relay=instrumentEncounter(BossSignature::RelayEcho,3,1);
    auto& chief=relay.enemies.front();
    for(int i=0;i<80;++i) {
        relay.update(tick,{});
        if(chief.instruments.banks.size()>=3 && chief.instruments.banks[2][0].visible) break;
    }
    auto& choir=chief.instruments;
    insist(choir.banks.size()==3 && choir.banks[0][0].visible && choir.banks[1][0].visible && choir.banks[2][0].visible,"Expected three distinct relay stations");
    for(int beat:{0,1}) {
        auto& c=choir.banks[beat][0];
        shootDrone(relay,c.centre,c.maxHp);
        insist(!c.hp,"Removing an individual relay station did not cut the formation");
    }
    auto& last=choir.banks[2][0];
    insist(last.armoured && last.hp>0,"The third marked relay must deploy armour before another attack can hit it");
    for(int beat=0;beat<3;++beat) {
        const auto& bank=choir.charts.front().banks[beat];
        int muted=0;
        for(int ray=0;ray<int(bank.rayMount.size());++ray) {
            const bool cancelled=beat<2 && choir.raySlot(beat,ray)==0;
            if(cancelled) ++muted;
            insist(InstrumentSet::rayActive(&choir,beat,ray)==!cancelled,
                   "A relay's projected trajectory disagreed with its surviving rack");
        }
        insist(beat==2 || muted>0,"The relay interruption test did not exercise a cancelled ray");
    }
    shootDrone(relay,last.centre,last.hp+1);
    for(int i=0;i<230 && choir.lastBeat<2;++i) relay.update(tick,{});
    insist(choir.lastBeat>=2 && std::any_of(relay.bullets.begin(),relay.bullets.end(),[&](const auto& b){return b.instrumentTag==choir.tag(2,0);}),"Surviving memory station must fire an actual response");
    insist(std::none_of(relay.bullets.begin(),relay.bullets.end(),[&](const auto& b){return b.instrumentTag==choir.tag(0,0)||b.instrumentTag==choir.tag(1,0);}),"Destroyed relay replies escaped into the encounter");
}
} // namespace neon::boss_pattern_tests
