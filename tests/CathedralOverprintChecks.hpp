#pragma once
#include "Game.hpp"
#include <stdexcept>

namespace neon::cathedralPressTests {
struct PilotBeat { float time; Vec2 pos; };

// Minimum separation over the complete swept segments, including the frame
// in which each cartridge begins moving. Times are relative to the first shot.
template <size_t N>
float penClearance(const CathedralPress& press,bool echo,const std::array<PilotBeat,N>& route) {
    float nearest=1000.f;
    for(int i=0;i<press.count(echo);++i) {
        const auto ray=press.path(echo,i);
        for(size_t n=1;n<N;++n) {
            const auto& a=route[n-1]; const auto& b=route[n];
            const float from=std::max(a.time,ray.hold);
            if(from>=b.time) continue;
            const float portion=(from-a.time)/(b.time-a.time);
            const auto head=ray.pointAt(from),tail=ray.pointAt(b.time);
            const Vec2 start{head.x-std::lerp(a.pos.x,b.pos.x,portion),head.y-std::lerp(a.pos.y,b.pos.y,portion)};
            const Vec2 delta{tail.x-b.pos.x-start.x,tail.y-b.pos.y-start.y};
            const float length2=delta.x*delta.x+delta.y*delta.y;
            const float t=length2 ? std::clamp(-(start.x*delta.x+start.y*delta.y)/length2,0.f,1.f) : 0.f;
            nearest=std::min(nearest,std::hypot(start.x+t*delta.x,start.y+t*delta.y));
        }
    }
    return nearest;
}

inline void checkOverprint() {
    for(auto difficulty:allDifficulties) for(int volley:{0,1}) {
        const float duration=1.55f*difficultyTuning(difficulty).warningTime*(difficulty==Difficulty::Easy ? 1.12f : 1.f);
        const float lead=(1.f-CathedralPress::PenLock)*duration;
        for(float x:{11.f,240.f,469.f}) for(float y:{14.f,250.f,465.f,625.f}) {
            CathedralPress press{7,volley,int(difficulty),1.f,{x,y},duration+1.22f,480.f,lead*PlayerCruiseSpeed};
            const auto first=press.penGate(1.f),next=press.penGate(1.f,true);
            const auto travel=[](Vec2 a,Vec2 b,float speed){return std::hypot(a.x-b.x,a.y-b.y)/speed;};
            if(!press.penOverprint()) {
                if(first!=next || press.penLanding(0,true)!=press.lock)
                    throw std::runtime_error("The introductory pen lost its repeated opening");
                continue;
            }
            const float firstPassed=press.penTransfer();
            if(firstPassed<=press.path(false,press.count(false)-1).hold+press.penFlight(false))
                throw std::runtime_error("The transfer arrow appeared before the last row crossed the first fold");
            constexpr float collision=PlayerHitRadius+3.5f;
            if(first==next || press.penLanding(0,true)!=first)
                throw std::runtime_error("The second impression missed the first fold");
            for(float reaction:{0.f,.12f}) {
                const float depart=firstPassed+reaction, arrive=depart+travel(first,next,PlayerFocusSpeed);
                const std::array focused{PilotBeat{-lead,press.lock},PilotBeat{-lead+travel(press.lock,first,PlayerFocusSpeed),first},
                    PilotBeat{depart,first},PilotBeat{arrive,next},PilotBeat{3.f,next}};
                if(penClearance(press,false,focused)<collision+1.f || penClearance(press,true,focused)<collision+1.f)
                    throw std::runtime_error("Focused flight could not respond to the arrow between folds");
            }
            const std::array stay{PilotBeat{0.f,first},PilotBeat{3.f,first}};
            if(penClearance(press,true,stay)>collision)
                throw std::runtime_error("The overprint left the first fold safe for both banks");
            for(float rim:{press.penWall() ? 14.f : 11.f,press.penWall() ? 625.f : 469.f}) {
                const auto edge=press.penPoint(rim,press.penWall() ? x : y);
                const float arrival=-lead+travel(press.lock,edge,PlayerCruiseSpeed);
                const std::array escape{PilotBeat{-lead,press.lock},PilotBeat{arrival,edge},PilotBeat{3.f,edge}};
                if(penClearance(press,true,escape)>collision)
                    throw std::runtime_error("Cruising to the rim bypassed both wings of the overprint");
            }
        }
    }
}
} // namespace neon::cathedralPressTests
