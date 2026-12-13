#pragma once

#include "Game.hpp"
#include "InterceptorProfile.hpp"
#include <cmath>

namespace neon {

// Sample the actual turns in field coordinates. Keep the exhaust in the
// slipstream when the pilot reverses direction or stops moving.
struct InterceptorWake {
    static constexpr float Interval=1.f/60.f;
    static constexpr float Lifetime=.18f;
    struct Sample { Vec2 centre{}; float bank{}, time{}; };
    std::array<Sample,12> samples{};
    int count{};
    Sample last{};

    void follow(Vec2 centre,float bank,float time,bool reset) {
        const float dt=time-last.time;
        if(reset || !count || dt<0.f || dt>Lifetime) {
            samples[0]=last={centre,bank,time};
            count=1;
            return;
        }
        if(dt==0.f) return;
        // A dropped frame must not shorten the wake or join the exhaust
        // straight to the previous frame's wing tip.
        const int steps=std::clamp(int((time-samples[0].time)/Interval),0,int(samples.size()));
        for(int n=0;n<steps;++n) {
            const float at=samples[0].time+Interval;
            if(at<=samples[0].time || at>time) break;
            const float f=std::clamp((at-last.time)/dt,0.f,1.f);
            count=std::min(count+1,int(samples.size()));
            for(int i=count-1;i>0;--i) samples[i]=samples[i-1];
            samples[0]={{std::lerp(last.centre.x,centre.x,f),std::lerp(last.centre.y,centre.y,f)},
                        std::lerp(last.bank,bank,f),at};
        }
        last={centre,bank,time};
    }

    static Vec2 point(const Sample& sample,int side,float age,Pilot pilot=Pilot::Nagi) {
        const float u=age/Lifetime;
        const auto deck=interceptorProfile(pilot);
        const float wing=side*(deck.spacing*deck.squeeze(sample.bank)+u*u*5.2f);
        const float ca=std::cos(sample.bank),sa=std::sin(sample.bank);
        return {sample.centre.x+wing*ca-deck.aft*sa,
                sample.centre.y+wing*sa+deck.aft*ca+age*(PlayerCruiseSpeed+67.f)};
    }
};

} // namespace neon
