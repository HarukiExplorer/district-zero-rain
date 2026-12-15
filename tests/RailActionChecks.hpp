#pragma once

#include "BossSignatureChecks.hpp"
#include "LateBarrageChecks.hpp"

namespace neon::rail_action_tests {
inline void check() {
    using namespace boss_signature_tests;
    using enum BossSignature;
    for(int y=0;y<=int(FieldHeight);++y) {
        AttackTell sign;
        sign.placeName(float(y),FieldWidth*.5f);
        require(sign.nameY()>FieldHeight*.48f && sign.nameY()<FieldHeight-32.f &&
                std::abs(float(y)-sign.nameY())>=118.f,
                "A technique plate was seated over the player or the upper launch rack");
        for(auto kind:{Catalogue,Saros}) for(float x:{100.f,240.f,380.f}) {
            sign.signature.kind=kind;sign.signature.width=FieldWidth;sign.signature.beats=3;
            sign.placeName(float(y),x);
            require(std::abs(float(y)-sign.nameY())>=118.f &&
                    (sign.lowerCaption || (sign.besideRack() && sign.leftCaption==(x>=FieldWidth*.5f))),
                    "The observatory title crossed the first wing");
        }
    }
    for(const auto kind:{TicketPunch,FareFold,Tightrope,Slackline,WingDive}) {
        for(const auto rank:allDifficulties) for(float width:{320.f,795.f}) {
            SignaturePlan p;
            p.kind=kind; p.difficulty=rank; p.width=width; p.height=FieldHeight; p.phase=1;
            p.focus={width-15.f,619.f}; p.beats=p.authoredBeats();
            late_barrage_tests::fly(p);
            const auto a=p.railMark(0),b=p.railMark(1);
            if(kind==TicketPunch) {
                require(near(b,p.focus) && std::abs(a.x-b.x)>30.f,"Ticket had no return to the punched hole");
                const auto jaw=p.railPath(0,0);
                require(jaw.extinguishAtBend && jaw.curveTime<.19f,"Jaws stayed live inside the punched hole");
                for(int i=0;i<p.count(1);++i) {
                    const auto row=p.railPath(1,i);
                    require(std::abs(row.origin.x-b.x)>=16.f && row.velocity.x==0.f,
                            "The ticket tore outside its promised aperture");
                }
            } else if(kind==FareFold || kind==Tightrope) {
                require(kind!=Tightrope || (a.x==p.focus.x && std::abs(a.y-p.focus.y)>25.f && b.y==a.y),
                        "The wire lost the climb to the transfer knot");
                const auto open=p.railPath(0,5),close=p.railPath(1,5);
                require(near(open.pointAt(open.curveTime),close.origin) &&
                        near(close.pointAt(close.curveTime),open.origin) &&
                        std::abs(open.pointAt(.25f).y-a.y)>27.f && std::abs(a.x-b.x)>36.f,
                        "The splice did not actually open and close at the fold");
            } else if(kind==Slackline) {
                for(int ray=0;ray<p.count(0);++ray) {
                    const auto out=p.railPath(0,ray),back=p.railPath(1,ray);
                    require(out.extinguishAtBend && near(out.pointAt(p.delay(1)),back.origin) &&
                            out.velocity.x*back.velocity.x<0.f,"A reflected cable pulse jumped at the support");
                }
            }
            auto old=p; old.authoredActions=false;
            require(!old.railAction() && !near(p.path(0,0).pointAt(.22f),old.path(0,0).pointAt(.22f)),
                    "A saved exercise acquired the new rail flight");
        }
    }
    for(auto kind:{TicketPunch,WingDive}) {
        auto g=encounter(kind==TicketPunch ? 1 : 2,1,Difficulty::Hard,480.f,{215.f,512.f});
        if(kind==TicketPunch) {
            g.midbossPhase=1; g.bossPhase=0; g.enemies.front().kind=EnemyKind::Midboss;
        }
        g.player.invulnerable=12.f;
        auto approach=g;
        approach.player.pos.y=Pickup::Front;
        lock(approach);
        approach.player.pos.y=496.f;
        approach.update(tick,{});
        const auto& opening=approach.enemies.front().tell;
        require(opening.lowerCaption && near(opening.signature.focus,approach.player.pos),
                "The technique title followed the tracking reticle across the pilot");
        auto initial=lock(g);
        require(!g.enemies.front().tell.lowerCaption,"The title covered a pilot near the bottom edge");
        Vec2 fixed{};
        bool locked=false,fired=false;
        for(int i=0;i<200 && !fired;++i) {
            Input input; input.focus=true; input.moveX=locked ? -1.f : 1.f;
            g.update(tick,input);
            const auto& tell=g.enemies.front().tell;
            if(tell.signature.kind==kind) {
                if(!locked) {
                    require(near(tell.signature.focus,g.player.pos),"The open jaw lost the live bait");
                    if(tell.progress>=SignaturePlan::RailAimLock) {locked=true;fixed=tell.signature.focus;}
                } else require(near(tell.signature.focus,fixed),"The folded weapon continued following the ship");
            }
            for(const auto& e:g.events) if(e.signature==kind && e.kind==EventKind::EnemyShot) {
                const auto& shot=g.bossDischarge.attack.signature;
                require(locked && near(shot.focus,fixed) && std::abs(fixed.x-initial.focus.x)>30.f &&
                        std::abs(fixed.x-g.player.pos.x)>40.f,"The live volley did not honor the bait and switch");
                fired=true;
            }
        }
        require(fired,"The target-locked weapon never discharged");
    }
}
} // namespace neon::rail_action_tests
