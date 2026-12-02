void Presentation::Impl::pressGuide(const CathedralPress& p,Vec2 hull,float charge,float windup,float age) {
    const bool live=age>=0.f;
    const float light=live ? .94f*ease((p.sourceDuration()-age)/CathedralPress::SourceAfterglow) : .61f+.34f*ease(charge);
    // Carriages leave the hull as a compact assembly, then open at the
    // locked coordinates. Once seated, their jaws are fixed world objects.
    const float deployed=live ? 1.f : ease(charge/.40f);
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
    const auto gap=p.margin();
    if(p.bar==3) {
        const float start=p.typeHead(), back=start-p.hand()*24.f;
        rail({back,gap.y-55.f},{back,gap.y+55.f},0xa38e81,2.4f);
        for(float side:{-1.f,1.f}) for(int letter=0;letter<6;++letter) {
            const float y=gap.y+side*(17.f+7.f*letter);
            rail({back,y},{start+p.hand()*2.f,y},Gold,1.5f);
            socket({start,y},Gold,charge);
        }
        rail({back,p.lock.y},{start,p.lock.y},Gold,1.5f);
        socket({start,p.lock.y},Paper,charge);
        const float lead=live ? start+p.hand()*age*272.f : std::lerp(start,p.lock.x,charge);
        for(float edge:{-1.f,1.f}) {
            const float y=gap.y+edge*14.f;
            inkLine({start,y},{p.lock.x+p.hand()*76.f,y},1.f,Teal,.67f);
            for(int i=0;i<5;++i) {
                const float x=lead-p.hand()*i*9.f;
                inkLine({x,y+edge*3.f},{x-p.hand()*5.f,y+edge*3.f},2.f,Paper,.92f-i*.09f);
            }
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
        const bool fixed=live || charge>=CathedralPress::PenLock;
        const float x=p.lock.x, y=p.lock.y, sign=p.hand();
        const float quill=p.penHead(), rear=quill-sign*16.f;
        for(float edge:{-1.f,1.f}) {
            const auto inkY=[&](float col){return y+(col-x)*.17f*sign+8.5f*edge;};
            rail({rear,inkY(rear)},{quill,inkY(quill)},Red,1.6f);
        }
        rail({quill,y+(quill-x)*.17f*sign-9.f},{quill,y+(quill-x)*.17f*sign+9.f},Gold,2.f);
        socket({quill,y+(quill-x)*.17f*sign},Paper,charge);
        const float rackY=y-p.vertical()*104.f, lipY=y-p.vertical()*92.f;
        const int columns=std::min(26,p.count(true));
        float left=x,right=x;
        for(int i=0;i<columns;++i) {
            const float col=p.penColumn(i);
            left=std::min(left,col); right=std::max(right,col);
        }
        rail({left,rackY},{right,rackY},0xb49577,2.f);
        for(int i=0;i<columns;++i) {
            const float col=p.penColumn(i);
            rail({col,rackY},{col,lipY},Gold,1.4f);
            socket({col,lipY},Gold,live ? ease(age/.55f) : charge*.55f);
        }
        // The return stroke is loaded on the back of the same comb. Short
        // bores show every firing direction; five longer traces reveal the
        // extent of the fan without covering the existing ammunition.
        const int teeth=std::min(p.penReturnTeeth(),p.penReturnCount());
        int farLeft=0,farRight=0,nearLeft=-1,nearRight=-1;
        for(int i=1;i<teeth;++i) {
            const float col=p.penReturnMuzzle(i).x;
            if(col<p.penReturnMuzzle(farLeft).x) farLeft=i;
            if(col>p.penReturnMuzzle(farRight).x) farRight=i;
            if(col<gap.x && (nearLeft<0 || col>p.penReturnMuzzle(nearLeft).x)) nearLeft=i;
            if(col>gap.x && (nearRight<0 || col<p.penReturnMuzzle(nearRight).x)) nearRight=i;
        }
        for(int tooth=0;tooth<teeth;++tooth) {
            auto path=p.penReturnPath(tooth);
            float lockToRelease=(1.f-CathedralPress::PenLock)*windup+path.hold;
            if(live && age>path.hold+.065f && tooth+teeth<p.penReturnCount()) {
                const float first=path.hold;
                path=p.penReturnPath(tooth+teeth);
                lockToRelease=path.hold-first;
            }
            const Vec2 muzzle=p.penReturnMuzzle(tooth);
            const auto axis=droneDirection({path.velocity.x/p.aspect,path.velocity.y});
            const Vec2 breech{muzzle.x-axis.x*7.f,muzzle.y-axis.y*7.f};
            rail(breech,muzzle,Red,1.6f);
            const float remaining=live ? path.hold-age : (1.f-charge)*windup+path.hold;
            const float sweep=std::clamp(1.f-remaining/lockToRelease,0.f,1.f);
            socket(muzzle,tooth==0 ? Paper : Red,sweep);
            if(!fixed) continue;
            if(remaining<0.f) {
                const float flash=std::max(0.f,1.f+remaining/.11f);
                if(flash>0.f) shape(art::Halo,path.origin.x,path.origin.y,14.f,14.f,Gold,flash*.82f);
                continue;
            }
            const bool traced=tooth==0 || tooth==farLeft || tooth==farRight || tooth==nearLeft || tooth==nearRight;
            if(traced) {
                const float speed=std::hypot(path.velocity.x,path.velocity.y);
                guideSweep(path,{path.hold,path.hold+FieldHeight*1.3f/speed},12,p.plateWidth,sweep,
                           tooth==0 ? Red : Gold,light*(tooth==0 ? .79f : .57f),Paper);
            } else {
                pathLine(path,path.hold,path.hold+.045f,1.2f,Gold,.64f*light);
            }
        }
        inkLine({x-88.f*sign,y-15.f},{x+79.f*sign,y+13.4f},fixed ? 1.7f : 1.f,Red,.86f);
        const auto head=p.paper(p.lock);
        shape(art::Rim,head.x,head.y,fixed?9.f:16.f,fixed?9.f:16.f,Paper,light);
        if(fixed) for(float side:{-1.f,1.f}) {
            const float lip=gap.x+side*16.f;
            inkLine({lip,gap.y-13.f},{lip,gap.y+13.f},1.4f,Teal,.88f);
            inkLine({lip,gap.y},{lip+side*5.f,gap.y},1.4f,Paper,.94f);
        }
    }
}

void Presentation::Impl::sealGuide(const SignaturePlan& plan,int beat,float charge,float age) {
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
            const bool full=cup==beat;
            const float level=full ? (live ? std::min(1.f,.63f+.37f*age/BrimTime) : .26f+.37f*charge) : .15f;
            const float base=rim.y+7.f;
            line(rim.x-10,rim.y,rim.x-6,base,1.6f,Paper,alpha);
            line(rim.x-6,base,rim.x+6,base,1.7f,Paper,alpha);
            line(rim.x+6,base,rim.x+10,rim.y,1.6f,Paper,alpha);
            rect(rim.x-6,base-7.f*level,12,7.f*level,full ? Gold : Ice,alpha);
            if(full) {
                const auto drop=path(plan,beat,0);
                line(drop.origin.x,drop.origin.y,rim.x,rim.y,1.f,Gold,.58f*alpha);
                const auto drain=path(plan,beat,count(plan)-1);
                pathLine(drain,drain.hold,drain.hold+.34f,1.5f,Gold,.78f*alpha);
            }
        }
    } else {
        const auto stem=fork(plan);
        const float burnt=live ? std::clamp(age/FuseTime,0.f,1.f) : 0.f;
        for(int arm=0;arm<2;++arm) {
            const auto tip=branch(plan,arm);
            const bool hot=arm==beat;
            const float t=hot ? burnt : 0.f;
            const Vec2 head{std::lerp(stem.x,tip.x,t),std::lerp(stem.y,tip.y,t)};
            if(t>0.f) line(stem.x,stem.y,head.x,head.y,1.f,Muted,.58f*alpha);
            line(head.x,head.y,tip.x,tip.y,hot ? 2.f : 1.f,hot ? Gold : Muted,alpha);
            shape(art::Rim,tip.x,tip.y,7,7,hot ? Red : Muted,.76f*alpha);
            if(hot) {
                shape(art::Halo,head.x,head.y,14,14,Gold,alpha);
                for(int i:{3,count(plan)/2,count(plan)-1}) {
                    const auto spark=path(plan,beat,i);
                    pathLine(spark,spark.hold,spark.hold+.22f,1.1f,Red,alpha*.72f);
                }
            }
        }
    }
}
