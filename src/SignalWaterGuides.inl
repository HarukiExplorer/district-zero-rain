void Presentation::Impl::signalWaterGuide(const SignaturePlan& p,int beat,float charge,float age,const InstrumentSet* devices) {
    using namespace signalWater;
    const bool live=age>=0.f;
    const float elapsed=std::max(0.f,age), alpha=beat ? .78f*(1.f-ease((age-.42f)/.24f)) : .82f;
    const float h=hand(p),v=depth(p);
    const auto from=mark(p,0),to=mark(p,1);
    const int tint=signatureInk(p.kind);
    const auto strip=[&](Vec2 a,Vec2 b,float w,int color,float light) {
        line(a.x,a.y,b.x,b.y,w,color,alpha*light);
    };
    const auto halo=[&](Vec2 pt,float size,int color,float light) {
        shape(art::Rim,pt.x,pt.y,size,size,color,alpha*light);
    };
    const auto refuge=[&](Vec2 pt,bool open) {
        if(!open) {
            for(int side:{-1,1}) {
                strip({pt.x,pt.y-6.f},{pt.x+side*5.f,pt.y},1.3f,Ice,.65f);
                strip({pt.x+side*5.f,pt.y},{pt.x,pt.y+6.f},1.3f,Ice,.65f);
            }
        } else for(int side:{-1,1}) {
            strip({pt.x+side*10.f,pt.y-5.f},{pt.x+side*10.f,pt.y+5.f},1.6f,Teal,1.f);
            strip({pt.x+side*10.f,pt.y},{pt.x+side*14.f,pt.y},1.6f,Teal,1.f);
        }
    };
    const bool crossing=beat || (live && p.markedOpeningBeat(1,elapsed/p.delay(1))==1);
    if(!crossing) refuge(from,true);
    refuge(to,crossing);
    switch(p.kind) {
    case BossSignature::ForkProngs: {
        const float phase=live?age:charge*.45f;
        for(int branch=0;branch<2;++branch) {
            if(!InstrumentSet::rayActive(devices,beat,branch)) continue;
            const bool muted=branch && live && (beat || age>=p.path(0,1).curveTime);
            const float x=from.x+h*(branch?24.f:-25.f);
            Vec2 previous{x,from.y-60.f};
            for(int i=1;i<=18;++i) {
                const float t=i/18.f;
                const Vec2 knot{x+(muted?0.f:2.3f*std::sin(t*4.f*Pi+phase*28.f)),from.y-60.f+120.f*t};
                if(!muted || i<5 || i>14) strip(previous,knot,muted?1.f:1.7f,muted?Muted:tint,muted?.45f:.82f);
                previous=knot;
            }
            halo({x,from.y-v*60.f},muted?6.f:11.f,muted?Muted:Paper,.88f);
        }
        break;
    }
    case BossSignature::Overtone: {
        const auto hub=ringHub(p);
        for(int shell=0;shell<2;++shell) {
            if(!InstrumentSet::rayActive(devices,shell,1)) continue;
            const auto hole=ringGate(p,shell);
            const float angle=std::atan2(hole.y-hub.y,hole.x-hub.x);
            const float radius=shell?81.f:60.f;
            const float sim=shell==beat && live?age:0.f;
            const auto edge=p.path(shell,1);
            const auto tip=edge.pointAt(sim);
            const float r=std::hypot(tip.x-hub.x,tip.y-hub.y);
            if(live && shell<beat) continue;
            if(sim>edge.curveTime) continue;
            const float notch=std::asin(21.f/radius);
            arc(hub.x,hub.y,r,r,angle+notch,2.f*(Pi-notch),1.2f,shell?Ice:tint,alpha*.58f);
            for(float sign:{-1.f,1.f}) {
                const auto dir=scoreGeometry::radial(angle+sign*notch);
                strip(shifted(hub,dir,r-3.f),shifted(hub,dir,r+4.f),1.8f,Paper,.83f);
            }
        }
        break;
    }
    case BossSignature::Interference: {
        const auto gate=nullPoint(p);
        const float contact=p.path(beat,0).curveTime;
        for(int bank=0;bank<2;++bank) {
            if(!InstrumentSet::rayActive(devices,beat,bank)) continue;
            const auto front=p.path(beat,bank);
            const auto dir=direction(front.origin,gate); const Vec2 cross{-dir.y,dir.x};
            Vec2 prev=front.origin;
            for(int i=1;i<=14;++i) {
                const float t=i/14.f;
                auto at=shifted(between(front.origin,gate,t),cross,(bank?1.f:-1.f)*4.f*std::sin(Pi*2.f*t));
                if(!live || elapsed<contact) strip(prev,at,1.5f,bank?Ice:tint,.85f);
                prev=at;
            }
            if(!live || elapsed<contact)
                halo(front.pointAt(live?elapsed:charge*contact),7.f,Paper,.9f);
        }
        if(live && elapsed>=contact && elapsed<contact+.16f &&
           InstrumentSet::rayActive(devices,beat,0) && InstrumentSet::rayActive(devices,beat,1))
            halo(gate,10.f+80.f*(elapsed-contact),Teal,1.f-(elapsed-contact)/.16f);
        break;
    }
    case BossSignature::Bobline: {
        const auto gate=buoyGate(p);
        for(int group=-3;group<=3;++group) {
            if(!InstrumentSet::rayActive(devices,beat,(group+3)*5+2)) continue;
            const Vec2 buoy{gate.x,gate.y+v*group*35.f};
            const bool selected=group==0 || group==-1;
            const auto fall=p.path(0,(group+3)*5+2);
            const float rise=selected?p.path(0,35+(group+1)*5).hold:0.f;
            const bool under=!beat && live && selected && elapsed>=fall.curveTime && elapsed<rise;
            const float sinking=live ? 1.f-ease(elapsed/fall.curveTime) : selected?1.f-.52f*ease(charge):1.f;
            if(!under) {
                shape(art::Rim,buoy.x,buoy.y,10.f,10.f,tint,alpha);
                const float r=10.f+6.f*sinking;
                arc(buoy.x,buoy.y+3.f,r,r*.32f,0.f,Pi*2.f,1.3f,Ice,.66f*alpha);
            } else {
                const float bubbles=ease((elapsed-rise+.30f)/.30f);
                for(int i=0;i<3;++i)
                    halo({buoy.x+(i-1)*4.f,buoy.y-5.f-i*4.f*bubbles},3.f+3.f*bubbles,Teal,.3f+.6f*bubbles);
            }
        }
        break;
    }
    case BossSignature::Mooring: {
        const float t=beat?1.22f:elapsed;
        const auto buoy=mooringVertex(p,2,t);
        const bool loose=!beat && live && elapsed>=p.path(0,p.count(0)/3+p.count(0)/6).curveTime;
        for(int i=0;i<3;++i) {
            if(!InstrumentSet::rayActive(devices,beat,i*(p.count(beat)/3))) continue;
            const auto a=mooringVertex(p,i,t),b=mooringVertex(p,(i+1)%3,t);
            if(i!=1 || !loose) strip(a,b,i==1?1.8f:1.2f,tint,.75f);
            else {
                // Only the attached ends still carry knots; the slack centre
                // falls out of the fighter's plane. Leave the opening clear.
                for(int end:{0,1}) {
                    Vec2 previous=end?b:a;
                    for(int j=1;j<=5;++j) {
                        const float u=.04f*j;
                        Vec2 point=between(end?b:a,end?a:b,u);
                        point.x-=h*std::sin(Pi*u)*9.f;
                        strip(previous,point,1.4f,Ice,.60f); previous=point;
                    }
                }
            }
            if(i<2) {
                halo(a,9.f,Paper,.92f);
                strip({a.x-4.f,a.y+5.f},{a.x+4.f,a.y+5.f},1.5f,tint,.8f);
            }
        }
        halo(buoy,13.f,loose?Teal:tint,1.f);
        if(!live) strip(buoy,mooringVertex(p,2,1.22f),1.2f,Ice,.60f);
        break;
    }
    default: break;
    }
}
