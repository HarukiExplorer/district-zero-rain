#pragma once

#include "Game.hpp"
#include <cmath>
#include <stdexcept>

namespace neon::contact_review_tests {

inline void check() {
    constexpr float step=1.f/60.f;
    const auto expect=[](bool ok,const char* what){if(!ok) throw std::runtime_error(what);};
    const auto open=[](Game& g) {g.update(step,{.menu={.review=true}});};
    const auto setup=[](Game& g) {
        g.startPractice(1);
        g.player.invulnerable=0.f;
        g.player.bombs=0;
        g.player.lives=1;
        g.player.pos={240,520};
    };
    {
        Game g;
        setup(g);
        for(int i=0;i<70;++i)g.update(step,{});
        g.bullets.push_back({{240,470},{0,1800},BulletKind::Diamond,4});
        g.bullets.push_back({.pos={242,520},.kind=BulletKind::Orb,.radius=9,.holdTime=3.f});
        g.update(step,{});
        const auto token=g.bullets.front().trace;
        g.update(step,{});
        expect(g.screen==Screen::GameOver && g.canReview() && g.bullets.empty(),
               "Game over did not retain the last collision independently of the round list");
        auto& review=g.review;
        expect(review.lastIndex()==ContactReview::Frames-1 && review.source()==token && token!=0,
               "The rolling tape lost the source across a wrap or an erase");
        const auto& contact=review.frame(review.lastIndex());
        const auto* shot=contact.find(token);
        expect(shot && shot->kind==ContactKind::Diamond && contact.marks.size()==1 &&
               std::abs(shot->centre.y-513.f)<.001f && review.outcome()==ContactResult::Miss,
               "The display included a dormant round or missed the swept point of first contact");
        open(g);
        const auto clock=g.elapsed;
        expect(review.open() && review.playing() && review.index()==0 && review.timeLeft()>.88f &&
               review.timeLeft()<=.901f,"Review did not start at the oldest retained frame");
        for(int i=0;i<60;++i)g.update(step,{});
        expect(review.index()==15 && g.elapsed==clock && g.screen==Screen::GameOver,
               "Quarter-speed playback changed the live state");
        g.update(step,{.menu={.horizontal=-1}});
        expect(review.index()==14 && !review.playing(),"Stepping back did not freeze the reel");
        g.update(step,{.menu={.reviewFrame=1000}});
        expect(review.index()==review.lastIndex(),"Pointer seek crossed the end");
        g.update(step,{.menu={.toggleReview=true}});
        expect(review.playing() && review.index()==0,"Play at contact should restart the clip");
        for(int i=0;i<225;++i)g.update(step,{});
        expect(!review.playing() && review.timeLeft()==0.f,"The last contact must remain on screen");
        g.update(step,{.menu={.back=true}});
        expect(!review.open() && g.screen==Screen::GameOver,"Closing playback retried the stage");
        g.update(step,{.start=true});
        expect(!g.review.available() && g.screen==Screen::Playing,"A retry inherited an old clip");
    }
    {
        Game g;
        setup(g);
        // A held needle launches halfway through the tick. The core moves
        // right by 7 while the needle travels 18 after its release.
        g.bullets.push_back({.pos={226,520},.velocity={2160,0},.kind=BulletKind::Needle,
                             .radius=4,.holdTime=step*.5f});
        g.update(step,{.moveX=1});
        expect(g.canReview(),"Held shot was not captured at the end of the active segment");
        const auto& frame=g.review.frame(g.review.lastIndex());
        const auto* shot=frame.find(g.review.source());
        const float entry=.5f+10.5f/29.f;
        expect(shot && std::abs(frame.player.x-(240.f+7.f*entry))<.001f &&
               std::abs(shot->centre.x-frame.player.x+7.f)<.001f,
               "Player motion was not evaluated over the actual release interval");
    }
    {
        Game g;
        setup(g);
        g.player.bombs=1;
        g.bullets.push_back({{240,520},{},BulletKind::Orb,5});
        g.update(step,{});
        expect(!g.review.available() && g.player.deathbombTime>0,"A pending hit was reported as a loss");
        g.update(step,{.bomb=true});
        g.update(step,{.pause=true});
        expect(g.canReview() && g.review.outcome()==ContactResult::Saved && g.player.lives==1,
               "A saved contact was labelled as a miss");
        open(g);
        const auto protectedTime=g.player.invulnerable;
        g.update(step,{.pause=true});
        expect(!g.review.open() && g.screen==Screen::Paused && g.player.invulnerable==protectedTime,
               "Leaving review also unpaused combat");
    }
    {
        Game g;
        setup(g);
        g.enemies.push_back({.kind=EnemyKind::Scout,.pos={240,520},.origin={240,520},.hp=1,.maxHp=1,
                             .radius=15,.shotTimer=2.f});
        g.update(step,{});
        expect(g.canReview(),"Hull contact has no review");
        const auto* hull=g.review.frame(g.review.lastIndex()).find(g.review.source());
        expect(hull && hull->kind==ContactKind::Hull && hull->radius==15,"Hull contact was shown as a shot");
    }
    {
        Game g;
        setup(g);
        g.enemies.push_back({.kind=EnemyKind::Scout,.pos={100,110},.origin={100,110},.hp=1,.maxHp=1,
                             .radius=15,.shotTimer=2.f});
        auto& funnel=g.enemies.back().funnels.emplace_back();
        funnel.mode=FunnelMode::Patrolling;
        funnel.pos=g.player.pos;
        g.update(step,{});
        expect(g.canReview(),"Exposed funnel contact has no review");
        const auto* source=g.review.frame(g.review.lastIndex()).find(g.review.source());
        expect(source && source->kind==ContactKind::Funnel && source->radius==RelayFunnel::Radius,
               "Funnel collision lost the true source");
    }
    {
        Game g;
        setup(g);
        for(int i=0;i<ContactReview::Limit+7;++i)
            g.bullets.push_back({{240,478},{},BulletKind::Orb,3});
        g.bullets.push_back({{240,520},{},BulletKind::Orb,3});
        g.update(step,{});
        expect(g.canReview(),"Crowded screen lost the review");
        const auto& frame=g.review.frame(g.review.lastIndex());
        expect(frame.marks.size()==ContactReview::Limit+1 && frame.find(g.review.source()),
               "A dense curtain squeezed the touching shot out of the frame");
    }
}

} // namespace neon::contact_review_tests
