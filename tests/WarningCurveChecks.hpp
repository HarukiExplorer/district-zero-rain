#pragma once

#include "WarningStroke.hpp"

#include <stdexcept>
#include <vector>

namespace neon::warning_curve_tests {

inline void check() {
    const BarragePath openPort{{12.f,19.f},{0.f,175.f}};
    if(exposedSocket(openPort,480.f,640.f)!=openPort.origin)
        throw std::runtime_error("An uncovered upper muzzle moved away from its real bore");
    const BarragePath underGauge{{240.f,20.f},{58.f,200.f},{32.f,0.f},.4f,BulletKind::Orb,0.f,.18f};
    const auto entry=exposedSocket(underGauge,480.f,640.f);
    const auto expected=underGauge.pointAt(underGauge.hold+(44.f-20.f)/200.f);
    if(entry.y<44.f || std::hypot(entry.x-expected.x,entry.y-expected.y)>.35f)
        throw std::runtime_error("The boss gauge conceals the muzzle or separates it from the outgoing curve");
    using Segment=std::pair<Vec2,Vec2>;
    const auto verify=[](const auto& segments,const auto& point,float begin,float end,float scale) {
        if(segments.empty()) throw std::runtime_error("A curved warning disappeared");
        for(int i=0;i<=800;++i) {
            const auto p=point(std::lerp(begin,end,i/800.f));
            float nearest=1.e8f;
            for(const auto& [a,b]:segments) {
                const float dx=b.x-a.x,dy=b.y-a.y,len=dx*dx+dy*dy;
                const float u=len>0.f ? std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/len,0.f,1.f) : 0.f;
                nearest=std::min(nearest,std::hypot(p.x-a.x-u*dx,p.y-a.y-u*dy));
            }
            if(nearest*scale>.36f) throw std::runtime_error("Visible corner in a smooth warning at gameplay zoom");
        }
    };
    // Projected ellipses, gravity arcs and the straight tangent after a bend.
    for(const auto& path:{BarragePath{{200,90},{-120,90},{},.9f,BulletKind::Orb,-4.6f,.17f,1.8f},
                          BarragePath{{50,550},{135,-440},{0,590},1.1f}}) {
        int lowCount=0;
        for(float zoom:{1.125f,3.375f}) {
            std::vector<Segment> lines;
            WarningStroke{0.f,1.5f}.trace(path,zoom,[&](Vec2 a,Vec2 b){lines.emplace_back(a,b);});
            verify(lines,[&](float t){return path.pointAt(t);},0.f,1.5f,zoom);
            if(int(lines.size())<=lowCount || lines.size()>100)
                throw std::runtime_error("Wrong stroke subdivision at HD or 4K");
            lowCount=int(lines.size());
        }
    }
    const BarragePath returnStroke{{0,0},{50,0},{-100,0},1.f};
    std::vector<Segment> reversal;
    WarningStroke{0.f,1.f}.trace(returnStroke,4.f,[&](Vec2 a,Vec2 b){reversal.emplace_back(a,b);});
    if(reversal.size()!=2 || reversal[0].second.x!=12.5f || reversal[1].second.x!=0.f)
        throw std::runtime_error("A deliberate sonar reversal lost its exact tip");
    int straight=0;
    WarningStroke{0.f,1.f}.trace({{0,0},{120,20}},4.f,[&](Vec2,Vec2){++straight;});
    if(straight!=1) throw std::runtime_error("A straight warning dash produced extra sprites");

    SignaturePlan rose;
    rose.kind=BossSignature::RoseWindow; rose.width=480.f; rose.height=640.f;
    rose.focus={230.f,530.f}; rose.phase=3; rose.difficulty=Difficulty::Ultimate;
    rose.beats=rose.authoredBeats();
    const float last=float(rose.count(0)-1),age=.32f;
    const auto pane=[&](float ray){return scoreGeometry::roseWindow(rose,0,ray).pointAt(age);};
    std::vector<Segment> petals;
    sampleWarningCurve(0.f,last,8*(rose.scoreLevel()+3),3.375f,pane,[&](Vec2 a,Vec2 b){petals.emplace_back(a,b);});
    verify(petals,pane,0.f,last,3.375f);
    if(petals.size()>320 || petals.front().first.x!=rose.path(0,0).pointAt(age).x ||
       petals.back().second.x!=rose.path(0,int(last)).pointAt(age).x)
        throw std::runtime_error("Rose window overran its budget or closed its escape notch");
}

} // namespace neon::warning_curve_tests
