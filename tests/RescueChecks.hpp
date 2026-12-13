#pragma once

#include "Game.hpp"
#include <stdexcept>

namespace neon::rescue_tests {

inline void check() {
    constexpr float step=1.f/60.f;
    constexpr Input trigger{.bomb=true};
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    const auto contact=[](Difficulty level,Pilot pilot,int stock=1) {
        Game game(99);
        game.pilot=pilot;
        game.difficulty=level;
        game.startPractice(1);
        game.player.invulnerable=0.f;
        game.player.bombs=stock;
        game.bullets.push_back({game.player.pos,{},BulletKind::Orb,4.f});
        game.update(step,{});
        return game;
    };
    for(auto level:allDifficulties) for(int p=0;p<static_cast<int>(pilots.size());++p) {
        const int budget=level==Difficulty::Easy?15:7;
        const auto initial=contact(level,Pilot(p));
        require(initial.rescueRemaining()==1.f && initial.review.rescueFrames()==budget,
                "Contact cue did not start at full length");
        auto attempt=initial;
        for(int tick=1;tick<=budget;++tick) {
            require(attempt.player.deathbombTime>0.f && attempt.player.lives==3 &&
                    attempt.player.pos.x==initial.player.pos.x && attempt.elapsed==initial.elapsed,
                    "Contact expired too early or advanced combat");
            Game saved=attempt;
            saved.update(step,trigger);
            require(saved.player.lives==3 && saved.player.bombs==0 && saved.player.invulnerable>1.f &&
                    saved.rescueRemaining()==0.f && saved.review.outcome()==ContactResult::Saved &&
                    saved.review.rescueInput()==tick && saved.review.rescueFrames()==budget,
                    "Saved contact has the wrong input frame");
            const float fraction=attempt.rescueRemaining();
            attempt.update(step,Input{.moveX=-1.f});
            require(attempt.rescueRemaining()<fraction,"Emergency cue stopped shrinking");
        }
        require(attempt.player.lives==2 && attempt.review.outcome()==ContactResult::Miss &&
                !attempt.review.rescueInput() && attempt.review.rescueFrames()==budget,
                "Expired contact failed to take a life exactly once");
        auto empty=contact(level,Pilot(p),0);
        require(empty.review.available() && !empty.review.rescueFrames() && empty.player.bombs>0 &&
                !empty.player.deathbombTime && empty.player.lives==2,"A post-hit refill advertised an impossible rescue");
    }
    for(int p=0;p<static_cast<int>(pilots.size());++p) {
        Game lesson(37);
        lesson.pilot=Pilot(p);
        lesson.startPractice(1);
        lesson.training.enter(Lesson::Bomb);
        lesson.training.gateX=lesson.fieldWidth*.5f;
        lesson.player.bombs=1;
        lesson.player.invulnerable=0.f;
        for(int i=0;i<360 && !lesson.player.deathbombTime;++i) lesson.update(step,{});
        require(lesson.player.deathbombTime>0.f,"Training curtain missed the centre");
        for(int i=0;i<29;++i) lesson.update(step,{});
        require(lesson.player.deathbombTime>0.f && lesson.player.deathbombTime<step,
                "The first rescue lesson should allow 30 input ticks");
        const auto flight=lesson.elapsed;
        lesson.update(step,trigger);
        for(int i=0;i<240 && lesson.screen==Screen::Playing;++i) lesson.update(step,{});
        require(lesson.screen==Screen::PracticeClear && lesson.training.saved && !lesson.review.available() &&
                lesson.elapsed>=flight && lesson.player.lives==3 && !lesson.player.bombs,
                "A last-tick school rescue was not recognised");
    }
}

} // namespace neon::rescue_tests
