#pragma once

#include "Game.hpp"
#include <algorithm>
#include <stdexcept>

namespace neon::rain_collection_tests {

inline void check() {
    constexpr float step=1.f/60.f;
    constexpr Input slow{.focus=true},pause{.pause=true};
    const auto expect=[](bool ok,const char* message){if(!ok) throw std::runtime_error(message);};
    const auto count=[](const Game& g,EventKind kind) {
        return std::count_if(g.events.begin(),g.events.end(),[&](const auto& e){return e.kind==kind;});
    };
    for(int tier=1;tier<=4;++tier) {
        Game g;
        g.startPractice(1);
        g.player.grazeChain=std::array{0,3,6,10}[tier-1];
        g.player.chainTime=GrazeWindow;
        constexpr Vec2 near{240.f,490.f},far{240.f,390.f},remote{440.f,60.f};
        for(auto pos:{near,Vec2{240.f,436.f},far,remote})
            g.pickups.push_back({.pos=pos,.age=.25f,.kind=PickupKind::Score});
        for(auto kind:{PickupKind::Power,PickupKind::Bomb}) g.pickups.push_back({.pos=far,.age=.25f,.kind=kind});
        g.update(step,{});
        expect(std::none_of(g.pickups.begin(),g.pickups.end(),[](auto p){return p.attracted;}),
               "Cruising acquired distant score chips");
        g.update(step,slow);
        for(int i=0;i<6;++i)
            expect(g.pickups[i].attracted==(i<tier) && g.pickups[i].scoreMultiplier==(i<tier?tier:1),
                   "The collection field ignored the tier or drew in a supply drop");
        // Once caught, the original multiplier travels with the chip. Do not
        // change it when focus is released or the chain runs out in flight.
        g.player.chainTime=.004f;
        g.pickups.resize(tier);
        int receipts=0;
        for(int i=0;i<84;++i) {
            g.update(step,{});
            receipts+=int(count(g,EventKind::ScoreCollected));
        }
        expect(g.pickups.empty() && receipts==tier && g.player.score==tier*tier*ScorePickupValue,
               "Charged chips were lost, downgraded or counted twice");
    }
    {
        Game g;
        g.startPractice(3);
        g.player.grazeChain=10;
        g.player.chainTime=GrazeWindow;
        g.pickups={{{40,80},0,false,PickupKind::Score},{{40,FieldHeight+5},1,false,PickupKind::Score}};
        g.update(step,slow);
        expect(g.pickups.size()==2 && !g.pickups.front().attracted && !g.pickups.back().attracted,
               "A new or escaped chip was pulled in before it was visible");
        for(int i=0;i<10;++i) g.update(step,slow);
        expect(g.pickups.size()==1 && g.pickups.front().scoreMultiplier==4,
               "The highest tier never reached the far side of the field");
        g.player.score=ExtendScoreInterval-ScorePickupValue*4;
        int lives=0;
        for(int i=0;i<80;++i) {g.update(step,slow); lives+=int(count(g,EventKind::LifeExtended));}
        expect(g.player.lives==4 && lives==1 && g.player.score==ExtendScoreInterval,
               "A boosted pickup bypassed the normal extend threshold");
    }
    const auto ready=[](bool mid,int district) {
        Game g;
        constexpr float dt=1.f/60.f;
        const Input confirm{.start=true};
        g.update(dt,{.menu={.openPractice=true}});
        g.update(dt,{.menu={.practiceStage=district,.practiceStart=mid?PracticeStart::Midboss:PracticeStart::Guardian}});
        if(district!=ExtraSector) { g.update(dt,confirm);g.update(dt,{}); }
        g.update(dt,confirm);
        for(int n=0;n<240 && (g.bossIntro.active() || g.phaseBreak>0);++n) g.update(dt,{});
        g.bullets.clear();
        auto& owner=g.enemies.at(0);
        owner.shotTimer=5.f;
        owner.hp=owner.maxHp/2+1;
        g.player.grazeChain=10;
        g.player.chainTime=GrazeWindow;
        return g;
    };
    for(bool mid:{false,true}) for(int d:{1,3,5,ExtraSector}) {
        auto g=ready(mid,d);
        auto add=[&](float y,bool own=true,float hold=0.f,bool travelled=true) {
            g.bullets.push_back({.pos={240,y},.velocity={0,45},.kind=BulletKind::Orb,.radius=3,
                .travel={0,travelled?.75f:0.f},.holdTime=hold,.guardianRound=own});
        };
        add(610,false);
        add(520,true,.1f);
        add(518,true,0,false);
        add(-6);
        for(int i=0;i<16;++i) add(50.f+i*25.f);
        g.shots.push_back({g.enemies.front().pos,{}});
        auto normal=g;
        normal.update(step,{});
        expect(normal.player.score==0 && !count(normal,EventKind::RainCollected) &&
               normal.bullets.size()==1 && !normal.bullets.front().guardianRound,
               "Ordinary signature entry changed its withdrawal or score");
        auto low=g;
        low.player.grazeChain=3;
        low.update(step,slow);
        expect(low.collection.count==1 && low.player.score==20,
               "An off-screen, sleeping, unlaunched or distant round paid for the first tier");
        g.update(step,slow);
        expect(g.enemies.front().techniqueActive && g.collection.count==RainCollection::Capacity &&
               g.collection.traces.front().pos.y==425.f && g.collection.traces.back().pos.y==150.f &&
               g.player.score==480 && count(g,EventKind::RainCollected)==1 &&
               count(g,EventKind::TechniqueShift)==1 && g.bullets.size()==1 && g.bullets.front().pos==normal.bullets.front().pos,
               "The half-bar sweep changed live fire, overpaid, or missed the nearest rounds");
        const float timer=g.collection.remaining;
        g.update(step,pause);g.update(.15f,{});
        expect(g.collection.remaining==timer,"Pausing consumed the collection flash");
        g.update(step,pause);
        for(int i=0;i<85;++i) g.update(step,slow);
        expect(g.player.score==480 && g.collection.remaining<timer,"A single half bar paid more than once");
        g.startPractice(2);
        expect(g.collection.count==0 && g.collection.remaining==0.f,"A new district inherited the previous sweep");
    }
}

} // namespace neon::rain_collection_tests
