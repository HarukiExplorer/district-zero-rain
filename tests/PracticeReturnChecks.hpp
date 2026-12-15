#pragma once

#include "Game.hpp"
#include "Menu.hpp"
#include <cmath>
#include <stdexcept>

namespace neon::practice_return_tests {
inline constexpr float step=1.f/60.f;
inline constexpr Input study{.menu={.review=true}},again{.menu={.restartPractice=true}},pause{.pause=true};

inline void check() {
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    for(const auto [w,h]:std::array{std::pair{1280,720},std::pair{540,720},std::pair{2560,1080}}) {
        const auto layout=reviewLayout(w,h);
        const auto b=reviewReturnButton(layout.view.compact);
        const int x=int(layout.view.x+layout.view.scale*(b.x+b.width*.5f));
        const int y=int(layout.view.y+layout.view.scale*(b.y+b.height*.5f));
        require(b.y>layout.play.y+layout.play.height && b.y+b.height<=720 &&
                reviewAt(x,y,w,h,54,true).target==MenuCommand::RetryContact &&
                reviewAt(x,y,w,h,54).target==MenuCommand::None,
                "Practice rewind hit target overlapped controls or leaked into a live replay");
    }
    // The shot is already in flight when the checkpoint is taken. Nothing
    // is respawned when we step back into the same encounter.
    for(const bool lethal:{false,true}) {
        Game g(12345);
        g.startPractice(1);
        g.player.invulnerable=0.f;
        g.player.bombs=lethal?0:1;
        g.player.lives=lethal?1:3;
        g.phaseSeal.eligible=true;
        g.bullets.push_back({{240,115},{0,150},BulletKind::Diamond,4});
        for(int i=0;i<220 && g.player.lives && !g.player.deathbombTime;++i) g.update(step,{});
        const float contact=g.elapsed;
        if(!lethal) {
            g.update(step,Input{.bomb=true});
            require(g.review.available() && g.review.outcome()==ContactResult::Saved,"The rescue was not recorded");
            // A much later pause must return to the moment of contact, not the pause.
            for(int i=0;i<175;++i) g.update(step,{});
            g.update(step,pause);
        }
        require(g.canRetryContact() && g.screen==(lethal?Screen::GameOver:Screen::Paused) &&
                g.contactLead()>1.24f && g.contactLead()<=2.51f,"Missing the correct pinned practice moment");
        const float lead=g.contactLead();
        g.settings.set(Setting::Reentry,lethal?0:2);
        g.settings.set(Setting::Music,4);
        g.intermission.slot=SuspendedFlight{.nextSector=3};
        g.encounters.mark(1,Difficulty::Normal,false,1,true,true);
        const auto log=g.encounters;
        g.update(step,study);
        require(g.review.open(),"The contact review failed to open");
        g.update(step,again);
        require(g.screen==Screen::Playing && !g.review.open() && g.player.lives==(lethal?1:3) &&
                g.player.bombs==(lethal?0:1) && !g.player.deathbombTime && !g.phaseSeal.eligible &&
                g.bullets.size()==1 && g.bullets.front().velocity.y==150.f &&
                g.intermission.slot && g.intermission.slot->nextSector==3 &&
                g.encounters==log && g.settings.music()==4 && g.reentryLeft==(lethal?0.f:2.4f) &&
                g.events.size()==2 && g.events[0].kind==EventKind::PracticeReturn,
                "Practice return restored unrelated settings, lost progress or advanced combat");
        const auto moment=g.elapsed;
        const auto y=g.bullets.front().pos.y;
        require(std::abs(contact-moment-lead)<step+.0001f,"Wrong rewind time shown on the button");
        for(int i=0;i<170 && g.reentryLeft>0.f;++i)g.update(step,{.moveX=-1.f,.bomb=true});
        require(!g.reentryLeft && g.elapsed==moment && g.player.pos.x==240.f && g.bullets.front().pos.y==y,
                "Reentry countdown moved the restored combatants");
        Game dodge=g;
        for(int i=0;i<180 && g.elapsed<contact && g.screen==Screen::Playing;++i) {
            g.update(step,{});
            dodge.update(step,{.moveX=i<24?1.f:0.f,.focus=true});
        }
        require(g.elapsed==contact && (lethal?g.screen==Screen::GameOver:g.player.deathbombTime>0.f) &&
                dodge.screen==Screen::Playing && !dodge.player.deathbombTime &&
                dodge.player.lives==(lethal?1:3),"Same input did not repeat contact or a different route could not dodge");
        dodge.update(step,pause);
        dodge.update(step,study);
        dodge.update(step,again);
        require(dodge.elapsed==moment && dodge.bullets.front().pos.y==y,"Second rehearsal mutated the shared starting point");
        dodge.startPractice(2);
        require(!dodge.canRetryContact() && !dodge.review.available(),"A new stage inherited an earlier rewind");
    }
    // Replaying the same inputs must bring back the very same point of
    // contact even in a moving guardian formation with a late bar selected.
    for(int district:{FinalSector,ExtraSector}) {
        Game g(99711);
        g.pilot=Pilot::Kohaku;
        g.difficulty=Difficulty::Ultimate;
        g.practice=true;
        g.practicePlan={PracticeStart::Guardian,bossFor(district).phases};
        g.practiceSector=district;
        g.screen=Screen::PilotSelect;
        g.update(step,{.start=true});
        const auto path=[](int tick) {
            const int beat=tick%186;
            return Input{.moveX=beat<45?1.f:beat>=93 && beat<138?-1.f:0.f,.focus=tick%349<251};
        };
        int end=0;
        for(;end<1200 && !g.player.deathbombTime;++end) g.update(step,path(end));
        require(g.player.deathbombTime>0.f,"Practice fixture did not reach its first contact");
        const auto at=g.elapsed;
        const auto count=g.bullets.size();
        const auto hit=g.review.frame(g.review.lastIndex()).find(g.review.source())->centre;
        g.update(step,{.bomb=true});
        g.update(step,pause);
        g.update(step,study);
        g.update(step,again);
        for(int i=0;i<170 && g.reentryLeft>0.f;++i) g.update(step,{});
        const int first=end-int(std::lround((at-g.elapsed)/step));
        require(first>=0 && first<end && !g.review.open(),"No playable lead-in to a guardian contact");
        for(int i=first;i<end;++i)g.update(step,path(i));
        require(g.elapsed==at && g.player.deathbombTime>0.f && g.bullets.size()==count,
                "A live guardian volley drifted after a rewind");
        const auto repeated=g.review.frame(g.review.lastIndex()).find(g.review.source());
        require(repeated && repeated->centre.x==hit.x && repeated->centre.y==hit.y,
                "Rewinding changed which round hit the player");
    }
    for(const bool extra:{false,true}) {
        Game live(99);
        live.screen=Screen::Playing;
        live.extra=extra;
        live.sector=extra?ExtraSector:1;
        live.player.bombs=0;
        live.player.lives=1;
        live.player.score=8000;
        live.intermission.slot=SuspendedFlight{.nextSector=4};
        live.pilot=Pilot::Kohaku;
        if(extra) live.difficulty=Difficulty::Ultimate;
        live.bullets.push_back({{240,115},{0,150},BulletKind::Diamond,4});
        for(int i=0;i<220 && live.player.lives;++i) live.update(step,{});
        live.update(step,study);
        live.update(step,again);
        require(live.review.open() && live.screen==Screen::GameOver && !live.canRetryContact() &&
                !live.player.lives,"Story or Extra allowed a practice rewind");
        const Input enter{.menu={.openPractice=true}};
        const auto when=live.elapsed;
        const int earned=live.player.score;
        require(live.canStudyDefeat() && live.contactLead()>1.2f && live.recordScore()==earned,
                "Final contact did not offer a separate rehearsal");
        if(!extra) {
            Game continued=live;
            continued.report.restarts=1;
            continued.bests.credit(continued.difficulty,false,3500);
            continued.update(step,enter);
            require(continued.practice && continued.bests.bestFor(continued.difficulty)==3500 &&
                    !continued.bests.personal(continued.pilot,continued.difficulty,false).score,
                    "Practising a continued loss promoted its unranked points to a high score");
        }
        // A last volley can be recorded after the snapshot we rewind to.
        auto& archive=extra?live.observatoryJournal:live.journal;
        archive.emplace_back();
        const auto lastPage=archive.size();
        live.listening.records.mask|=1u<<5;
        live.update(step,enter);
        require((extra?live.observatoryJournal:live.journal).size()==lastPage &&
                (live.listening.records.mask&(1u<<5)),
                "Last-contact review erased newly heard music or a recorded move");
        require(live.bests.personal(live.pilot,live.difficulty,extra).score==earned,
                "Last-contact practice lost the pilot's ranked score");
        require(live.practice && live.practiceSector==live.sector && !live.practicePlan.direct() &&
                !live.canStudyDefeat() && !live.review.open() && live.screen==Screen::Playing &&
                live.reentryLeft>0.f && live.elapsed<when && live.recordScore()==0 &&
                live.extra==extra && live.player.lives==1 && live.player.bombs==0 &&
                live.bests.bestFor(live.difficulty,extra)==earned && live.pilot==Pilot::Kohaku &&
                !live.phaseSeal.eligible && live.intermission.slot && live.intermission.slot->nextSector==4,
                "Defeat practice leaked into the score, lost the chosen pilot or altered the suspended flight");
        const auto start=live.elapsed;
        live.update(step,pause);
        require(!live.canStudyDefeat() && live.canRetryContact(),"Defeat transfer kept ranked controls");
        live.update(step,study);
        live.update(step,again);
        require(live.practice && live.elapsed==start && live.recordScore()==0,
                "A second attempt restored the original ranked snapshot");
        for(int i=0;i<370 && live.screen==Screen::Playing;++i) live.update(step,{});
        require(live.screen==Screen::GameOver && live.elapsed==when && live.recordScore()==0 &&
                !live.canStudyDefeat() && live.canRetryContact(),"The missed shot no longer reached the same point");
        live.update(step,{.menu={.back=true}});
        require(live.screen==Screen::PracticeSelect && live.practiceSector==(extra?ExtraSector:1) &&
                live.intermission.slot && live.intermission.slot->nextSector==4,"Practice exit lost its district or save slot");
    }
}

} // namespace neon::practice_return_tests
