#pragma once

#include "Game.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace neon::wing_volley_tests {

inline void check() {
    constexpr float tick=1.f/60.f;
    const auto expect=[](bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);};
    const auto count=[](const Game& g,EventKind kind){
        return std::count_if(g.events.begin(),g.events.end(),[&](const auto& e){return e.kind==kind;});
    };
    const auto start=[](Game& g,Pilot pilot=Pilot::Nagi) {
        g.pilot=pilot;
        g.startPractice(1);
        g.player.pos={240.f,508.f};
        g.player.invulnerable=0.f;
    };
    const auto pass=[](Game& g,int rounds,Input in) {
        for(int i=0;i<rounds;++i)
            g.bullets.push_back({{g.player.pos.x+(i%2?-13.f:13.f),g.player.pos.y},{0.f,-1440.f},BulletKind::Orb,3.f});
        g.update(tick,in);
    };
    for(int chain=0;chain<=200;++chain) {
        Player p;
        p.grazeChain=chain;
        const auto step=p.grazeStep();
        expect(step.filled>=0 && step.filled<step.total,"Gauge outside the visible scale");
        const int goal=chain<3?3:chain<6?6:chain<10?10:10*(chain/10+1);
        expect(step.total-step.filled==goal-chain && step.lastPassNext()==(goal==chain+1),
               "Sight disagrees with the next wing charge");
        expect(step.multiplier==(chain<3?1:chain<6?2:chain<10?3:4),"Graze payout changed");
    }
    for(auto pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) for(bool automatic:{false,true}) {
        Game g;
        start(g,pilot);
        g.settings.set(Setting::AutoShot,automatic);
        g.player.power=4;
        const Input slow{.fire=!automatic,.focus=true}, release{.fire=!automatic};
        pass(g,2,slow);
        expect(!g.player.wingsReady && count(g,EventKind::PlayerShot)==1,"Wings armed before the third graze");
        pass(g,1,slow);
        expect(g.player.wingsReady && count(g,EventKind::WingVolley)==0,"Focus did not hold the volley");
        Game reference=g;
        reference.player.wingsReady=false;
        const auto mainCount=g.shots.size();
        g.update(tick,release);
        reference.update(tick,release);
        const int wings=pilot==Pilot::Kohaku?4:2;
        expect(!g.player.wingsReady && count(g,EventKind::WingVolley)==1 && count(g,EventKind::PlayerShot)==0 &&
               g.shots.size()==mainCount+wings,"Changing speed did not fire immediately between primary beats");
        for(int i=0;i<wings;++i) {
            const auto& shot=g.shots[mainCount+i];
            const auto& mirror=g.shots[mainCount+(i+wings/2)%wings];
            expect(shot.fromWing && std::abs(shot.pos.x+mirror.pos.x-480.f)<.001f &&
                   shot.velocity.x==-mirror.velocity.x && shot.velocity.y==mirror.velocity.y,
                   "A side volley lost its mirror symmetry");
            if(pilot==Pilot::Nagi)
                expect(shot.kind==ShotKind::Lance && std::abs(shot.pos.x+shot.velocity.x*(210.f/900.f-tick)-240.f)<.001f,
                       "Nagi lost her forward crossing point");
            if(pilot==Pilot::Kohaku)
                expect(shot.kind==ShotKind::Fan && std::abs(shot.velocity.x)==105.f*(i%2+1),
                       "Kohaku's two outer lanes merged");
            if(pilot==Pilot::Shion)
                expect(shot.kind==ShotKind::Seeker && std::abs(shot.velocity.x)==230.f,
                       "Shion did not launch from the outer rails");
        }
        for(int i=0;i<32;++i) {
            const auto input=i%2?release:slow;
            g.update(tick,input);
            reference.update(tick,input);
            expect(!count(g,EventKind::WingVolley) && count(g,EventKind::PlayerShot)==count(reference,EventKind::PlayerShot) &&
                   std::count_if(g.shots.begin(),g.shots.end(),[](auto& s){return !s.fromWing;})==
                   static_cast<int>(reference.shots.size()),"Speed toggles repeated a salvo or changed a power beat");
        }
    }
    {
        Game g;
        start(g);
        pass(g,3,{.fire=true});
        expect(!g.player.wingsReady && !count(g,EventKind::WingArmed),"Cruising should not signal a charge");
        for(int n=4;n<=20;++n) {
            pass(g,1,{.focus=true});
            expect(g.player.wingsReady==(n==6 || n==10 || n==20),"Charge was lost or farmed between milestones");
            expect(count(g,EventKind::WingArmed)==int(g.player.wingsReady),"Wing charge cue out of sync");
            g.update(tick,{.fire=true});
        }
    }
    {
        Game g;
        start(g);
        pass(g,10,{.focus=true});
        expect(count(g,EventKind::WingArmed)==1,"One salvo sounded more than once");
        pass(g,10,{.focus=true});
        expect(!count(g,EventKind::WingArmed),"A held wing volley sounded again");
        g.update(tick,{});
        expect(g.player.wingsReady,"Moving without firing spent the stored volley");
        Game expired=g,bomb=g,contact=g;
        g.update(tick,{.fire=true});
        expect(count(g,EventKind::WingVolley)==1 && count(g,EventKind::PlayerShot)==1,
               "A simultaneous tier jump should add just one volley");
        expired.player.chainTime=tick;
        expired.update(tick,{.fire=true});
        bomb.update(tick,{.fire=true,.bomb=true});
        contact.bullets.push_back({contact.player.pos,{},BulletKind::Orb,3.f});
        contact.update(tick,{.focus=true});
        for(const auto* sample:{&expired,&bomb,&contact})
            expect(!sample->player.wingsReady && !count(*sample,EventKind::WingVolley),
                   "A broken chain retained or discharged a volley");
    }
}

} // namespace neon::wing_volley_tests
