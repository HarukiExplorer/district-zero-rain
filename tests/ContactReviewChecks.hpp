#pragma once

#include "Game.hpp"
#include "Menu.hpp"
#include <utility>
#include <cmath>
#include <stdexcept>

namespace neon::contact_review_tests {

inline void check() {
    constexpr float step=1.f/60.f;
    static_assert(ContactReview::segment(1.f,2)==1.f && ContactReview::segment(.6f,2)==0.f &&
                  ContactReview::segment(.3f,0)==1.f && ContactReview::segment(.3f,1)==0.f &&
                  ContactReview::segment(0.f,0)==0.f);
    const auto expect=[](bool ok,const char* what){if(!ok) throw std::runtime_error(what);};
    {
        FrameWinder shuttle;
        expect(shuttle.step(0,1,step)==0 && shuttle.step(1,1,step)==1,"Winder needed more than a tap");
        for(int i=0;i<19;++i) expect(shuttle.step(0,1,step)==0,"Frame tap advanced twice");
        int ticks=0;
        for(int i=0;i<60;++i) ticks+=shuttle.step(0,1,step);
        expect(ticks==15 && shuttle.step(0,0,step)==0 && shuttle.step(0,1,.1f)==0,
               "Winder lost the quarter-speed rate or resumed without a new press");
        for(int rate:{30,60,120,144}) {
            int total=shuttle.step(-1,-1,1.f/rate);
            for(int n=0;n<2*rate;++n) total+=shuttle.step(0,-1,1.f/rate);
            expect(total==-27,"Repeated frame steps depended on refresh rate");
            shuttle.step(0,0,step);
        }
        expect(shuttle.step(-1,-1,step)==-1 && shuttle.step(0,1,.1f)==0 && shuttle.step(0,-1,.1f)==0,
               "Frame rewind changed direction without a press");
    }
    for(const auto [width,height]:std::array{std::pair{540,720},std::pair{1280,720},std::pair{2560,1080}}) {
        const auto layout=reviewLayout(width,height);
        const auto pick=[&](MenuButton b,float u=.5f){
            return reviewAt(int(layout.view.x+layout.view.scale*(b.x+b.width*u)),
                            int(layout.view.y+layout.view.scale*(b.y+b.height*.5f)),width,height,54);
        };
        expect(pick(layout.trace).target==MenuCommand::TraceStart && pick(layout.impact).target==MenuCommand::TraceImpact &&
               pick(layout.close).target==MenuCommand::CloseReview && pick(layout.next).target==MenuCommand::StepForward &&
               pick(layout.previous).target==MenuCommand::StepBack && pick(layout.play).target==MenuCommand::PlayReview,
               "Review controls missed their visible buttons");
        expect(pick(layout.track,.01f).frame==0 && pick(layout.track).frame==27 && pick(layout.track,.99f).frame==54,
               "Timeline seek cannot reach both ends of the clip");
        ReviewShuttle head;
        const int middle=int(layout.view.x+layout.view.scale*(layout.track.x+layout.track.width*.5f));
        expect(head.update(MenuCommand::PlayReview,true,middle,width,height,54)==-1 &&
               head.update(MenuCommand::None,true,middle,width,height,54)==-1 &&
               head.update(MenuCommand::SeekReview,true,middle,width,height,54)==27 &&
               head.update(MenuCommand::None,true,-10,width,height,54)==0 &&
               head.update(MenuCommand::None,true,width+10,width,height,54)==54 &&
               head.update(MenuCommand::None,false,middle,width,height,54)==-1 &&
               head.update(MenuCommand::None,true,middle,width,height,54)==-1 &&
               head.update(MenuCommand::SeekReview,true,middle,width,height,0)==0 &&
               head.update(MenuCommand::None,true,middle,0,height,0)==-1 &&
               head.update(MenuCommand::None,true,middle,width,height,54)==-1,
               "Dragging the replay head leaked across an unrelated click, focus loss or resize");
        for(auto screen:{Screen::Paused,Screen::GameOver,Screen::PracticeClear}) {
            const auto v=screen==Screen::Paused?pauseViewport(width,height):practiceViewport(width,height);
            const auto b=screen==Screen::Paused?PauseReviewButton:ResultReviewButton;
            const int x=int(v.x+v.scale*(b.x+.5f*b.width)),y=int(v.y+v.scale*(b.y+.5f*b.height));
            expect(menuAt(screen,x,y,width,height,true,false,0,false,false,false,false,true)==MenuCommand::OpenReview &&
                   menuAt(screen,x,y,width,height,true)!=MenuCommand::OpenReview,
                   "A visible review button was lost or an invisible one was active");
        }
    }
    {
        ContactReview review;
        std::uint32_t shot{};
        for(int i=0;i<=10;++i) {
            review.begin({469.f-i,628.f},i*step);
            review.plot(shot,{458.f,600.f},4.f,ContactKind::Orb,i==10);
            review.commit();
        }
        review.resolve(ContactResult::Miss);
        review.show(480,640);
        const auto start=review.viewCentre(480,640);
        review.seek(10);
        const auto end=review.viewCentre(480,640);
        expect(start.x<=405 && start.y<=565 && std::abs(start.x-end.x)<=1.f,
               "A small dodge at the corner was obscured by off-field space or camera motion");
    }
    {
        // One bullet passes by, disappears from the chart and returns.
        // The previous visit is visible on the tape but is not the start
        // of the approach that actually hit the pilot.
        Game g;
        auto& reel=g.review;
        std::uint32_t shot{};
        for(int i=0;i<=10;++i) {
            reel.begin({240,480},i*step);
            if(i!=4) reel.plot(shot,{240,i==6?386.f:410.f+float(i*7)},4.f,ContactKind::Orb,i==10);
            reel.commit();
        }
        reel.resolve(ContactResult::Miss);
        reel.show(g.fieldWidth,FieldHeight);
        expect(!reel.clearance(6,PlayerHitRadius) && !reel.clearance(11,PlayerHitRadius) &&
               std::abs(reel.clearance(7,PlayerHitRadius).value_or(-1)-14.f)<.001f &&
               reel.clearance(10,PlayerHitRadius)==0.f, "Recorder drew a line through a missing contact or measured centre distance");
        expect(reel.traceStart()==7 && reel.index()==0 && reel.playing(),"Trace cue included a previous pass or changed playback");
        g.update(step,{.menu={.direction=-1}});
        expect(reel.index()==7 && !reel.playing(),"Approach cue missed the first visible frame");
        g.update(step,{.menu={.direction=1}});
        expect(reel.index()==10 && !reel.playing(),"Contact cue did not stop on impact");
        reel.close();
        reel.begin({10,20},0);
        reel.plot(shot,{10,21},4.f,ContactKind::Orb,true);
        reel.commit();
        reel.resolve(ContactResult::Saved);
        reel.show(g.fieldWidth,FieldHeight);
        expect(reel.clearance(0,PlayerHitRadius)==0.f,"First-frame contact left an old trace");
        expect(reel.traceStart()==0 && !reel.playing(),"First-tick contact tried to seek into a previous recording");
    }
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
        expect(review.clearance(review.lastIndex()-1,PlayerHitRadius)==13.f &&
               review.clearance(review.lastIndex(),PlayerHitRadius).value_or(1.f)<.001f,
               "Chart missed the fractional point of impact");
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
    // In this tick the diamond arrives at 1/4, the scout at 30/59 and
    // the needle at 3/4. A dormant round enters play after all three.
    for(int order:{0,1,2}) {
        Game g;
        setup(g);
        g.enemies.push_back({.kind=EnemyKind::Scout,.pos={240,501},.origin={240,501},.hp=1,.maxHp=1,
                             .radius=15,.shotTimer=2.f});
        g.bullets.push_back({.pos={240,520},.kind=BulletKind::Orb,.radius=4,.holdTime=step*.9f});
        g.bullets.push_back({{225,520},{720,0},BulletKind::Needle,3});
        if(order<2) g.bullets.push_back({{249,520},{-720,0},BulletKind::Diamond,3});
        if(order==1) std::swap(g.bullets.front(),g.bullets.back());
        g.update(step,{});
        expect(g.canReview(),"Simultaneous contact lost the replay");
        const auto& frame=g.review.frame(g.review.lastIndex());
        const auto* source=frame.find(g.review.source());
        expect(frame.marks.size()==(order<2 ? 3 : 2),"A held round appeared before its launch");
        if(order<2) {
            expect(source && source->kind==ContactKind::Diamond && std::abs(source->centre.x-246.f)<.001f,
                   "Container order or a later hull contact displaced the earliest round");
            expect(std::abs(frame.marks.front().centre.y-(501.f+118.f*step*.25f))<.001f,
                   "The scout was shown ahead of the contact time");
        } else {
            expect(source && source->kind==ContactKind::Hull && std::abs(source->centre.y-502.f)<.001f,
                   "The live hull and the contact tape disagreed on the first touch");
        }
    }
    for(float side:{-1.f,1.f}) {
        Game g;
        setup(g);
        g.bullets.push_back({{210,520.f+side*11.f},{3600,0},BulletKind::Orb,3});
        g.update(step,{.moveX=1.f});
        int flashes=0;
        for(const auto& e:g.events) if(e.kind==EventKind::Graze) {
            ++flashes;
            expect(std::abs(e.pos.x-(210.f+60.f*30.f/53.f))<.001f &&
                   std::abs(e.pos.y-(520.f+side*11.f))<.001f &&
                   std::abs(std::sin(e.impactAngle)-side)<.001f,
                   "Near miss spark used the exit point instead of the moving pilot's closest pass");
        }
        expect(flashes==1 && g.player.grazes==1 && !g.canReview(),"One pass should give exactly one graze");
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
        g.player.invulnerable=1.1f;
        g.bullets.push_back({{240,520},{},BulletKind::Orb,4});
        for(int i=0;i<88 && g.screen==Screen::Playing;++i) g.update(step,{});
        expect(g.canReview() && g.review.lastIndex()==ContactReview::Frames-1,
               "A hit at shield expiry lost the approach");
        const auto last=g.review.lastIndex();
        expect(g.review.frame(last-1).shield && !g.review.frame(last).shield &&
               g.review.frame(last-1).find(g.review.source()),"Shield expiry was not visible on the clip");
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
    for(int where:{0,1,2,3}) {
        Game g;
        setup(g);
        g.enemies.push_back({.kind=EnemyKind::Scout,.pos={100,110},.origin={100,110},.hp=1,.maxHp=1,
                             .radius=15,.shotTimer=2.f});
        auto& funnel=g.enemies.back().funnels.emplace_back();
        funnel.mode=where==3 ? FunnelMode::Launching : FunnelMode::Patrolling;
        funnel.hp=funnel.maxHp=8;
        funnel.heading=where==1 ? 1.57079633f : 0.f;
        funnel.pos=g.player.pos;
        const auto offset=funnel.bodyCentre();
        if(where!=2) funnel.pos={2.f*g.player.pos.x-offset.x,2.f*g.player.pos.y-offset.y};
        g.update(step,{});
        if(where>=2) {
            expect(!g.canReview() && g.player.lives==1,
                   "A free muzzle or an unseated relay was treated as a solid hull");
            continue;
        }
        expect(g.canReview(),"Exposed funnel contact has no review");
        const auto* source=g.review.frame(g.review.lastIndex()).find(g.review.source());
        expect(source && source->kind==ContactKind::Funnel && source->radius==RelayFunnel::Radius &&
               std::abs(source->centre.x-240.f)<.001f && std::abs(source->centre.y-520.f)<.001f,
               "Funnel contact moved away from the centre of its hull");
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
