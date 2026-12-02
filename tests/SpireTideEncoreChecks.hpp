#pragma once

#include "Game.hpp"
#include <stdexcept>

namespace neon::spireTideEncoreTests {

inline void check() {
    const auto require=[](bool ok,const char* message) {
        if(!ok) throw std::runtime_error(message);
    };
    const auto comesNear=[](const BarragePath& path,Vec2 place,float radius) {
        for(int tick=0;tick<=180;++tick) {
            const auto point=path.pointAt(tick/180.f);
            if(std::hypot(point.x-place.x,point.y-place.y)<radius) return true;
        }
        return false;
    };
    for(auto rank:allDifficulties) for(float width:{240.f,480.f,1280.f})
    for(int side:{-1,1}) for(int variant=0;variant<=3;++variant) {
        SignaturePlan p;
        p.width=width; p.height=FieldHeight; p.side=side; p.difficulty=rank; p.beats=2;
        p.routeVariant=variant;
        p.focus={width*.5f,481.f};
        p.phase=2; p.kind=BossSignature::RelayMute;
        const int first=spireTideEncore::silentMast(p,0);
        const int second=spireTideEncore::silentMast(p,1);
        require((first==second)==(variant==2),"The marked mast failed to hold or hand off its carrier");
        require((second==spireTideEncore::lockedMast(p))==(variant==3),
                "The return signal failed to release the pilot's original lane");
        for(int beat=0;beat<2;++beat) {
            bool powered[3]{};
            const int silent=spireTideEncore::silentMast(p,beat);
            const auto safe=p.refugePoint(beat);
            for(int ray=0;ray<p.count(beat);++ray) {
                const auto b=p.path(beat,ray);
                require(!comesNear(b,safe,8.f),"A live carrier crossed the dark mast's receiver");
                for(int id=0;id<3;++id) {
                    const auto mast=spireTideEncore::mast(p,beat,id);
                    if(b.origin.x==mast.x && b.origin.y==mast.y && comesNear(b,{mast.x,safe.y},6.f))
                        powered[id]=true;
                }
            }
            for(int id=0;id<3;++id)
                require(powered[id]==(id!=silent),"A mast lamp and its live transmitter disagree");
        }
        p.phase=3; p.kind=BossSignature::FloodLock;
        const auto chamber=p.refugePoint(0), outlet=p.refugePoint(1);
        const float heading=spireTideEncore::outletAngle(p);
        const float dx=outlet.x-chamber.x, dy=outlet.y-chamber.y;
        require(std::abs(dx*std::sin(heading)-dy*std::cos(heading))<.01f &&
                dx*std::cos(heading)+dy*std::sin(heading)>35.f,
                "The valve warning pointed away from the marked exit");
        if(variant==2) require(std::abs(dx+p.side*spireTideEncore::chamberStep(p))<.01f,
                               "The return valve failed to open behind the chamber");
        if(variant==3) require(std::abs(dy)>35.f,"The rising valve failed to open across the intake");
        bool punishedOutside=false,punishedInside=false,punishedEarlyExit=false;
        for(int beat=0;beat<2;++beat) for(int ray=0;ray<p.count(beat);++ray) {
            const auto b=p.path(beat,ray);
            if(beat==0) {
                require(!comesNear(b,chamber,9.f),"Intake crushed the inside of the lock chamber");
                punishedOutside|=comesNear(b,p.focus,6.f);
                punishedEarlyExit|=comesNear(b,outlet,6.f);
            } else {
                require(!comesNear(b,outlet,9.f),"Pressure release filled its announced discharge port");
                punishedInside|=comesNear(b,chamber,6.f);
            }
        }
        require(punishedOutside && punishedInside && punishedEarlyExit,
                "The flood chamber did not distinguish entering, holding, and leaving");
        // Reading the same valve every time must not solve all three draws.
        if(variant>0) for(int other=1;other<=3;++other) if(other!=variant) {
            auto otherPlan=p; otherPlan.routeVariant=other;
            bool wet=false;
            for(int ray=0;ray<p.count(1) && !wet;++ray)
                wet=comesNear(p.path(1,ray),otherPlan.refugePoint(1),7.f);
            require(wet,"A valve from another draw stayed open during the pressure release");
        }
    }
    SignaturePlan narrow;
    narrow.kind=BossSignature::RelayMute; narrow.difficulty=Difficulty::Ultimate;
    narrow.width=240.f; narrow.height=FieldHeight; narrow.phase=2; narrow.beats=2;
    narrow.focus={60.f,33.f}; narrow.side=1;
    const auto escort=signatureCrossfire(narrow,3,0);
    require(escort.count()>0,"The relay lost its Ultimate support bank");
    for(int ray=0;ray<escort.count();++ray)
        require(!comesNear(escort.path(ray),narrow.refugePoint(1),8.f),
                "An escort shot clipped the next silent mast at the narrow top edge");
}

} // namespace neon::spireTideEncoreTests
