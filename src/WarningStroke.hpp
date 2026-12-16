#pragma once

#include "BossBarrage.hpp"

namespace neon {

inline float gaugeHalfWidth(float width) {
    return std::max(std::min(410.f,width-32.f),std::min(396.f,width-24.f))*.5f+2.f;
}

// Expose the sleeve where the live grain first emerges from the bezel or
// the boss gauge. A bore already on uncovered glass stays at its exact origin.
inline Vec2 exposedSocket(const BarragePath& path,float width,float height) {
    const auto origin=path.origin;
    const float half=gaugeHalfWidth(width);
    const auto visible=[&](Vec2 p) {
        if(p.x<0.f || p.x>width || p.y<0.f || p.y>height) return false;
        if(std::abs(p.x-width*.5f)>half || p.y>=44.f) return true;
        // Below an entering top-edge gun there is only a sliver before the
        // gauge. Its visible flight begins underneath that gauge instead.
        return p.y<=5.f && origin.y>=0.f;
    };
    if(visible(origin)) return origin;
    float lo=path.hold;
    for(int i=1;i<=16;++i) {
        float hi=path.hold+i*.04f;
        if(visible(path.pointAt(hi))) {
            for(int n=0;n<5;++n) {
                const float mid=std::midpoint(lo,hi);
                if(visible(path.pointAt(mid))) hi=mid; else lo=mid;
            }
            return path.pointAt(hi);
        }
        lo=hi;
    }
    const float inset=std::min(3.f,width*.25f);
    return {std::clamp(origin.x,inset,width-inset),std::clamp(origin.y,44.f,height-3.f)};
}

// The surface banks start beyond one edge and always travel monotonically
// along that axis. A sleeve fits inside the narrowest uncovered strip beside
// the gauge (10 units). The light fires when the round reaches the lip.
struct GunPort {
    Vec2 at{},direction{};
    float travel{};
    static constexpr float Sleeve=8.f, Flash=.15f, Search=.64f;
};
// Travel to a point on the accelerated segment, or beyond it at
// the terminal speed. Use the stable positive root even at zero thrust.
inline float barrelTime(float d,float v,float a,float duration) {
    const float atBend=duration*(v+.5f*a*duration);
    if(d>atBend) return duration+(d-atBend)/(v+a*duration);
    return 2.f*d/(v+std::sqrt(v*v+2.f*a*d));
}

// Counter volleys approach at any bearing. Thrust is parallel to the
// barrel, so clip the line in world distance before solving its clock.
// A grazing shot can emerge on the other side of a gauge corner.
inline GunPort counterPort(const BarragePath& path,float width,float height) {
    const auto p=path.origin;
    const float speed=std::hypot(path.velocity.x,path.velocity.y);
    const Vec2 dir{path.velocity.x/speed,path.velocity.y/speed};
    struct Interval { float first,last; };
    const auto slab=[](float from,float axis,float lo,float hi)->Interval {
        if(std::abs(axis)<1.e-7f)
            return from<lo || from>hi ? Interval{1.e8f,-1.e8f} : Interval{-1.e8f,1.e8f};
        const float a=(lo-from)/axis,b=(hi-from)/axis;
        return {std::min(a,b),std::max(a,b)};
    };
    const auto clip=[](Interval a,Interval b)->Interval {
        return {std::max(a.first,b.first),std::min(a.last,b.last)};
    };
    auto run=clip(slab(p.x,dir.x,0.f,width),slab(p.y,dir.y,0.f,height));
    const float half=gaugeHalfWidth(width);
    const auto gauge=clip(slab(p.x,dir.x,width*.5f-half,width*.5f+half),slab(p.y,dir.y,0.f,44.f));
    if(gauge.last>run.first && gauge.last>gauge.first) {
        if(gauge.first<run.first+GunPort::Sleeve) run.first=gauge.last;
        else run.last=std::min(run.last,gauge.first);
    }
    const float lip=std::min(run.last,run.first+GunPort::Sleeve);
    const float t=barrelTime(lip,speed,std::hypot(path.acceleration.x,path.acceleration.y),path.curveTime);
    return {{p.x+dir.x*lip,p.y+dir.y*lip},path.velocityAt(path.hold+t),t};
}
inline GunPort streamPort(const BarragePath& path,float width,float height) {
    const auto p=path.origin;
    const bool vertical=p.y<0.f || p.y>height;
    const float v=std::abs(vertical?path.velocity.y:path.velocity.x);
    const float a=std::abs(vertical?path.acceleration.y:path.acceleration.x);
    const float toEdge=vertical ? std::max(-p.y,p.y-height) : std::max(-p.x,p.x-width);
    const auto arrival=[&](float inset) { return barrelTime(toEdge+inset,v,a,path.curveTime); };
    float travel=arrival(GunPort::Sleeve);
    if(p.y<0.f) {
        const auto lip=path.pointAt(path.hold+travel);
        if(std::abs(lip.x-width*.5f)<=gaugeHalfWidth(width)) travel=arrival(44.f+GunPort::Sleeve);
    }
    return {path.pointAt(path.hold+travel),path.velocityAt(path.hold+travel),travel};
}

// Subpixel chord error in the final field viewport. Each seeded interval is
// bounded independently, so rare extreme window sizes cannot flood the sprite queue.
inline constexpr float WarningCurveErrorPixels=.28f;
template<class Evaluate,class Emit>
void sampleWarningCurve(float from,float to,int seeds,float scale,const Evaluate& point,const Emit& emit) {
    const float error=WarningCurveErrorPixels/std::max(.01f,scale);
    const auto split=[&](auto&& self,float lo,float hi,Vec2 a,Vec2 b,int depth)->void {
        const float mid=std::midpoint(lo,hi);
        const auto m=point(mid);
        const float dx=m.x-std::midpoint(a.x,b.x),dy=m.y-std::midpoint(a.y,b.y);
        if(depth>0 && dx*dx+dy*dy>error*error) {
            self(self,lo,mid,a,m,depth-1);
            self(self,mid,hi,m,b,depth-1);
        } else emit(a,b);
    };
    float lo=from;
    auto a=point(lo);
    for(int i=1;i<=seeds;++i) {
        const float hi=std::lerp(from,to,float(i)/seeds);
        const auto b=point(hi);
        split(split,lo,hi,a,b,6);
        lo=hi; a=b;
    }
}

// The dashed rail and its moving head share one interval of the live bullet's path.
struct WarningStroke {
    float begin{}, end{};

    float timeAt(float progress) const {
        return std::lerp(begin,end,std::clamp(progress,0.f,1.f));
    }

    template<class Emit>
    void trace(const BarragePath& path,float scale,const Emit& emit) const {
        const float start=std::max(begin,path.hold);
        if(end<=start) return;
        const auto point=[&](float t){return path.pointAt(t);};
        const float bendEnd=std::clamp(path.hold+path.curveTime,start,end);
        if(start<bendEnd) {
            const auto v=path.velocity,a=path.acceleration;
            if(path.turnRate==0.f && std::abs(v.x*a.y-v.y*a.x)<.0001f) {
                // An on-axis return doubles back on its spoke. Keep the exact tip.
                const float acc2=a.x*a.x+a.y*a.y;
                const float tip=acc2>0.f ? path.hold-(v.x*a.x+v.y*a.y)/acc2 : start;
                if(tip>start && tip<bendEnd) {
                    emit(point(start),point(tip));
                    emit(point(tip),point(bendEnd));
                } else emit(point(start),point(bendEnd));
            } else {
                // Seed rotations at least once per quadrant so a whole turn
                // never aliases to a straight line at the midpoint.
                const int seeds=std::clamp(int(std::ceil(std::abs(path.turnRate)*(bendEnd-start)/1.5707963f)),1,8);
                sampleWarningCurve(start,bendEnd,seeds,scale,point,emit);
            }
        }
        if(bendEnd<end) emit(point(bendEnd),point(end));
    }

    WarningStroke visible(const BarragePath& path,float width,float height,int segments) const {
        const auto inside=[&](float t) {
            const auto p=path.pointAt(t);
            return p.x>=6.f && p.x<=width-6.f && p.y>=6.f && p.y<=height-6.f;
        };
        const auto trim=[&](float outside,float toward) {
            if(inside(outside)) return outside;
            float previous=outside;
            for(int i=1;i<=segments;++i) {
                float sample=std::lerp(outside,toward,float(i)/segments);
                if(inside(sample)) {
                    for(int j=0;j<8;++j) {
                        const float mid=std::midpoint(previous,sample);
                        if(inside(mid)) sample=mid;
                        else previous=mid;
                    }
                    return sample;
                }
                previous=sample;
            }
            return toward;
        };
        return {trim(begin,end),trim(end,begin)};
    }
};

} // namespace neon
