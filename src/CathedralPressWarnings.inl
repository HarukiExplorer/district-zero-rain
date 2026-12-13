void Presentation::Impl::pressGuide(const CathedralPress& p,Vec2 hull,float charge,float windup,float age) {
    const bool live=age>=0.f;
    float light=live ? .94f*ease((p.sourceDuration()-age)/CathedralPress::SourceAfterglow) : .61f+.34f*ease(charge);
    // Carriages leave the hull as a compact assembly, then open at the
    // locked coordinates. Once seated, their jaws are fixed world objects.
    constexpr float penDeployment=.24f;
    const float deployTime=p.bar==3 ? CathedralPress::TypeDeploy : (p.bar==7 ? penDeployment : .40f);
    const float deployProgress=(charge-p.aimLock())/deployTime;
    const float deployed=live ? 1.f : ease(std::clamp(deployProgress,0.f,1.f));
    const auto place=[&](Vec2 local) {
        const auto target=p.paper(local);
        return Vec2{std::lerp(hull.x,target.x,deployed),std::lerp(hull.y,target.y,deployed)-18.f*std::sin(Pi*deployed)};
    };
    const auto rail=[&](Vec2 a,Vec2 b,int ink,float weight) {
        a=place(a); b=place(b);
        line(a.x,a.y,b.x,b.y,weight+2.8f,Ink,light*.95f);
        line(a.x,a.y,b.x,b.y,weight,ink,light*.78f);
    };
    const auto socket=[&](Vec2 local,int ink,float ready) {
        const auto at=place(local);
        shape(art::Gem,at.x,at.y,7.f,7.f,Ink,light);
        shape(art::Disc,at.x,at.y,2.5f+ready,2.5f+ready,ink,light*(.65f+.35f*ready));
    };
    const auto inkLine=[&](Vec2 a,Vec2 b,float w,int ink,float alpha) {
        a=p.paper(a); b=p.paper(b); line(a.x,a.y,b.x,b.y,w,ink,alpha*light);
    };
    if(p.bar==3) {
        if(!live && charge<CathedralPress::TypeLock) {
            const auto sight=p.paper(p.lock);
            const float radius=std::lerp(17.f,9.f,charge/CathedralPress::TypeLock);
            shape(art::Rim,sight.x,sight.y,radius,radius,Gold,light);
            shape(art::Rim,hull.x,hull.y,11.f,11.f,Gold,light);
            return;
        }
        const float dir=p.typeDirection(), head=p.typeHead(), back=head-dir*18.f;
        const float blank=p.typeBlank();
        // The empty row stays marked at the pilot's crossing plane until the
        // last, slower row arrives. The type itself goes dark after release.
        for(float side:{-1.f,1.f}) {
            const float edge=blank+side*12.f, mark=p.typeDepth();
            inkLine(p.typePoint(edge,mark-6.f),p.typePoint(edge,mark+6.f),1.6f,Teal,.92f);
            inkLine(p.typePoint(edge,mark),p.typePoint(edge+side*5.f,mark),1.4f,Paper,.82f);
        }
        if(live) light*=ease((p.typeTail()+CathedralPress::SourceAfterglow-age)/CathedralPress::SourceAfterglow);
        if(light<=0.f) return;
        rail(p.typePoint(blank-54.f,back),p.typePoint(blank+54.f,back),0xa38e81,2.4f);
        std::array<float,CathedralPress::TypePorts> flashes{};
        if(live) for(bool second:{false,true}) {
            const int rounds=p.count(second);
            for(int i=0;i<rounds;++i) {
                const float since=age-p.typeRelease(second,i);
                if(since<0.f) break;
                auto& flash=flashes[p.typePort(second,i)];
                flash=std::max(flash,1.f-since/.075f);
            }
        }
        for(int port=0;port<CathedralPress::TypePorts;++port) {
            const auto muzzle=p.typeMuzzle(port);
            rail(p.typePoint(p.typeLane(port),back),muzzle,port ? Gold : Red,1.5f);
            socket(muzzle,port ? Gold : Paper,charge);
            if(flashes[port]>0.f) {
                const auto at=p.paper(muzzle);
                shape(art::Halo,at.x,at.y,11.f,11.f,Gold,.86f*flashes[port]);
            }
        }
        if(deployed<.99f) return;
        constexpr float seated=CathedralPress::TypeLock+CathedralPress::TypeDeploy;
        const float progress=std::clamp((charge-seated)/(1.f-seated),0.f,1.f);
        const float lead=live ? head+dir*age*p.typeSpeed(false) : std::lerp(head,p.typeDepth(),progress);
        const float end=std::clamp(p.typeDepth()+dir*60.f,4.f,p.typeVertical() ? 636.f : 476.f);
        for(float edge:{-1.f,1.f}) {
            const float guide=blank+edge*13.f;
            inkLine(p.typePoint(guide,head),p.typePoint(guide,end),1.f,Teal,.70f);
            inkLine(p.typePoint(guide-edge*3.f,lead-dir*5.f),p.typePoint(guide,lead),1.6f,Paper,.95f);
        }
        if(!live) {
            inkLine(p.typeMuzzle(0),p.lock,1.f,Gold,.46f);
            const auto tip=p.paper(p.typePoint(p.typeAcross(),lead));
            shape(art::Gem,tip.x,tip.y,4.5f,4.5f,Gold,.88f);
        }
    } else if(p.bar==5) {
        const float sign=p.hand(), duration=p.swingTime();
        const float position=live ? (age<=duration ? age/duration : 1.f-std::clamp((age-duration-p.Rest)/duration,0.f,1.f))
                                  : 0.f;
        const float angle=sign*p.arc()*(2.f*position-1.f);
        const auto pin=p.pivot(), bob=p.weight(p.arm(),angle), end=p.weight(p.arm(),p.hand()*p.arc());
        for(int i=0;i<24;++i) {
            const float a=p.arc()*(i/12.f-1.f), b=a+p.arc()/12.f;
            inkLine(p.weight(p.arm(),a),p.weight(p.arm(),b),1.1f,Gold,.66f);
        }
        // Both stops are visible before release. Late links emerge from
        // the parked rack even while the first links are already swinging.
        for(float stop:{-sign*p.arc(),sign*p.arc()}) {
            rail(p.weight(14.f,stop),p.weight(p.arm()+8.f,stop),0xaa877b,1.35f);
            socket(p.weight(p.arm()+8.f,stop),Gold,charge);
        }
        rail(pin,bob,Gold,2.f);
        socket(pin,Paper,charge);
        const auto weight=place(bob);
        shape(art::Rim,weight.x,weight.y,11,11,Gold,light);
        inkLine({end.x-5,end.y-2},{end.x+5,end.y+2},2.f,Paper,1.f);
    } else {
        const bool locked=live || charge>=CathedralPress::PenLock;
        const Vec2 sight=p.paper(p.lock);
        if(!live) shape(art::Rim,sight.x,sight.y,locked ? 9.f : 17.f,locked ? 9.f : 17.f,Paper,light);
        if(!locked) {
            // The press stays on the hull while the reticle acquires the pilot.
            line(hull.x-5.f,hull.y,hull.x+5.f,hull.y,2.f,Gold,light);
            shape(art::Rim,hull.x,hull.y,11.f,11.f,Gold,light);
            return;
        }
        const int teeth=p.penTeeth();
        const float firstTail=p.penTail(false);
        const float retune=firstTail+.055f;
        const bool overprint=p.penOverprint();
        const bool secondTrace=overprint && live && age>=retune;
        const float markLight=light;
        if(secondTrace) {
            const float last=p.penTail(true);
            light*=ease((last+CathedralPress::SourceAfterglow-age)/CathedralPress::SourceAfterglow);
        }
        int outerLow=0,outerHigh=0,innerLow=-1,innerHigh=-1;
        const auto across=[&](Vec2 at){return p.penWall() ? at.y : at.x;};
        const float seam=across(p.penGate(1.f,secondTrace));
        float low=p.penExtent()+1.f,high=-1.f,below=-1.f,above=low;
        for(int i=0;light>0.f && i<teeth;++i) {
            const float col=across(p.penLanding(i,secondTrace));
            if(col<low) { low=col; outerLow=i; }
            if(col>high) { high=col; outerHigh=i; }
            if(col<seam && col>below) { below=col; innerLow=i; }
            if(col>seam && col<above) { above=col; innerHigh=i; }
        }
        rail(p.penMuzzle(outerLow),p.penMuzzle(outerHigh),0xaf977b,2.2f);
        for(int i=0;light>0.f && i<teeth;++i) {
            const float firstHold=p.penRelease(false,i);
            const bool late=overprint ? secondTrace : live && age>firstHold+.10f;
            const auto shot=p.path(late,i);
            const auto port=p.penMuzzle(i);
            const auto axis=droneDirection({shot.velocity.x/p.aspect,shot.velocity.y});
            const Vec2 base{port.x-7.f*axis.x,port.y-7.f*axis.y};
            rail(base,port,i==0 ? Red : Gold,1.55f);
            const float remaining=live ? shot.hold-age : (1.f-charge)*windup+shot.hold;
            const float sweepTime=late ? std::max(.01f,shot.hold-(overprint ? retune : firstHold+.10f))
                                       : (1.f-CathedralPress::PenLock-penDeployment)*windup+shot.hold;
            const float progress=std::clamp(1.f-remaining/sweepTime,0.f,1.f);
            socket(port,i==0 ? Paper : Gold,progress);
            if(deployed<.99f) continue;
            if(live) {
                float lastFired=-1.f;
                for(bool second:{false,true}) {
                    const int count=p.count(second);
                    for(int row=i;row<count;row+=teeth) {
                        const float release=p.penRelease(second,row);
                        if(release>age) break;
                        lastFired=std::max(lastFired,release);
                    }
                }
                if(lastFired>=0.f && age-lastFired<.065f)
                    shape(art::Halo,shot.origin.x,shot.origin.y,12.f,12.f,Gold,
                          .76f*(1.f-(age-lastFired)/.065f));
            }
            if(remaining<0.f) continue;
            if(i==0 || i==outerLow || i==outerHigh || i==innerLow || i==innerHigh) {
                // Trace only as far as the plane that the pilot saw at lock.
                const float travel=p.penFlight(late);
                guideSweep(shot,{shot.hold,shot.hold+travel},9,p.plateWidth,progress,
                           i==0 ? Red : Gold,light*(i==0 ? .86f : .59f),Paper);
            }
        }
        light=markLight;
        const auto markFold=[&](bool second,int color,float alpha) {
            const auto passage=p.penGate(1.f,second);
            for(float side:{-1.f,1.f}) {
                const Vec2 inner=p.penWall() ? Vec2{passage.x,passage.y+side*12.f}
                                             : Vec2{passage.x+side*12.f,passage.y};
                const Vec2 rim=p.penWall() ? Vec2{inner.x,inner.y+side*5.f} : Vec2{inner.x+side*5.f,inner.y};
                const Vec2 span=p.penWall() ? Vec2{9.f,0.f} : Vec2{0.f,9.f};
                inkLine({inner.x-span.x,inner.y-span.y},{inner.x+span.x,inner.y+span.y},1.5f,color,.90f*alpha);
                inkLine(inner,rim,1.4f,Paper,.88f*alpha);
            }
        };
        if(!secondTrace) markFold(false,Teal,1.f);
        else {
            // Turning the nibs previews the new fold. The bright prompt to
            // move waits for the last old row to pass the pilot's plane.
            if(age<p.penTransfer()) {
                markFold(false,Teal,1.f);
                markFold(true,Ice,.34f);
                return;
            }
            const auto from=p.penGate(1.f),to=p.penGate(1.f,true);
            const Vec2 middle{std::midpoint(from.x,to.x),std::midpoint(from.y,to.y)};
            const auto mid=p.paper(middle);
            shape(art::Chev,mid.x,mid.y,8.f,6.f,Paper,.92f*light,
                  std::atan2(to.y-from.y,to.x-from.x)-Pi*.5f);
            markFold(true,Ice,1.f);
        }
    }
}

void Presentation::Impl::sealGuide(const SignaturePlan& plan,int beat,float charge,float age,const InstrumentSet* devices) {
    using namespace sealWorkshop;
    const bool live=age>=0.f;
    const float alpha=.65f+.32f*charge;
    int opening=plan.markedOpeningBeat(beat,charge);
    if(live) {
        const int next=std::min(beat+1,plan.beats-1);
        opening=next==beat ? beat : plan.markedOpeningBeat(next,plan.beatProgress(next,plan.delay(beat)+age));
    }
    const auto exit=refuge(plan,opening);
    for(float side:{-1.f,1.f}) {
        const float edge=exit.x+side*10.f;
        line(edge,exit.y-4.f,edge,exit.y+4.f,1.5f,Teal,alpha);
        line(edge,exit.y,edge+side*4.f,exit.y,1.5f,Teal,alpha);
    }
    if(plan.kind==BossSignature::WaxDrip) {
        for(int cup=0;cup<2;++cup) {
            const auto rim=basin(plan,cup);
            const bool full=cup==beat && InstrumentSet::rayActive(devices,beat,count(plan)-1);
            const float level=full ? (live ? std::min(1.f,.63f+.37f*age/BrimTime) : .26f+.37f*charge) : .15f;
            const float base=rim.y+7.f;
            line(rim.x-10,rim.y,rim.x-6,base,1.6f,Paper,alpha);
            line(rim.x-6,base,rim.x+6,base,1.7f,Paper,alpha);
            line(rim.x+6,base,rim.x+10,rim.y,1.6f,Paper,alpha);
            rect(rim.x-6,base-7.f*level,12,7.f*level,full ? Gold : Ice,alpha);
            // The nozzle and the lip can be shot down independently.
            if(cup==beat && InstrumentSet::rayActive(devices,beat,0)) {
                const auto drop=path(plan,beat,0);
                const auto end=drop.pointAt(drop.curveTime);
                line(drop.origin.x,drop.origin.y,end.x,end.y,1.f,Gold,.58f*alpha);
            }
            if(full) {
                const auto drain=path(plan,beat,count(plan)-1);
                pathLine(drain,drain.hold,drain.hold+.34f,1.5f,Gold,.78f*alpha);
            }
        }
    } else {
        const auto stem=fork(plan);
        const float burnt=live ? std::clamp(age/FuseTime,0.f,1.f) : 0.f;
        for(int arm=0;arm<2;++arm) {
            const auto tip=branch(plan,arm);
            const bool lit=arm==beat && InstrumentSet::rayActive(devices,beat,0);
            const bool hot=arm==beat && InstrumentSet::rayActive(devices,beat,3);
            const float t=lit ? burnt : 0.f;
            const Vec2 head{std::lerp(stem.x,tip.x,t),std::lerp(stem.y,tip.y,t)};
            if(t>0.f) line(stem.x,stem.y,head.x,head.y,1.f,Muted,.58f*alpha);
            line(head.x,head.y,tip.x,tip.y,lit ? 2.f : 1.f,lit ? Gold : Muted,alpha);
            shape(art::Rim,tip.x,tip.y,7,7,hot ? Red : Muted,.76f*alpha);
            if(lit) shape(art::Halo,head.x,head.y,14,14,Gold,alpha);
            if(hot) {
                for(int i:{3,count(plan)/2,count(plan)-1}) {
                    if(!InstrumentSet::rayActive(devices,beat,i)) continue;
                    const auto spark=path(plan,beat,i);
                    pathLine(spark,spark.hold,spark.hold+.22f,1.1f,Red,alpha*.72f);
                }
            }
        }
    }
}
