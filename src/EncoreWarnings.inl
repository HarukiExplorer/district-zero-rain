void Presentation::Impl::encoreGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices) {
    const int count=plan.count(beat),half=count/2;
    const int ink=signatureInk(plan.kind);
    const float light=.58f+.42f*ease(charge);
    const auto sweep=[&](int ray,float start,float end,float opacity) {
        if(!InstrumentSet::rayActive(devices,beat,ray)) return;
        guideSweep(plan.path(beat,ray),{start,end},10,plan.width,charge,ink,opacity*light,Paper);
    };
    const auto join=[&](Vec2 a,Vec2 b,float opacity) {
        line(a.x,a.y,b.x,b.y,1.6f,ink,opacity*light);
    };
    switch(plan.kind) {
    case BossSignature::BlockToken:
        for(int bank:{0,half}) {
            // Trace the two outer rails. The headlamp signals which way this train runs.
            for(int edge:{3,4}) {
                const auto rail=plan.path(beat,bank+edge);
                sweep(bank+edge,rail.hold,rail.hold+.55f,.78f);
            }
            if(!InstrumentSet::rayActive(devices,beat,bank)) continue;
            const auto nose=plan.path(beat,bank).pointAt(.090f);
            shape(art::Gem,nose.x,nose.y,6,6,Paper,light);
        }
        break;
    case BossSignature::WakeShadow:
        for(int bank:{0,half}) {
            for(int feather:{0,half/3,half-1})
                sweep(bank+feather,0.f,.45f,feather==0 ? 1.f : .52f);
        }
        break;
    case BossSignature::RelayMute: {
        const int silent=spireTideEncore::silentMast(plan,beat);
        for(int id=0;id<3;++id) {
            const auto mast=spireTideEncore::mast(plan,beat,id);
            if(id==silent) {
                stroke(mast.x-4,mast.y-4,8,8,Teal,light);
                continue;
            }
            if(!InstrumentSet::rayActive(devices,beat,(id-int(id>silent))*half)) continue;
            shape(art::Gem,mast.x,mast.y,7,7,Paper,light);
            const float radius=8.f+5.f*charge;
            for(float side:{0.f,Pi})
                arc(mast.x,mast.y,radius,radius,side-.7f,1.4f,1.7f,ink,light);
        }
        for(int bank:{0,half}) for(int i:{0,half/2,half-1}) {
            const auto carrier=plan.path(beat,bank+i);
            sweep(bank+i,0.f,carrier.curveTime+.11f,i==half/2 ? .95f : .60f);
        }
        break;
    }
    case BossSignature::FloodLock: {
        const Vec2 centre=spireTideEncore::chamber(plan);
        if(beat==0) {
            const float radius=spireTideEncore::shellRadius(plan,0.f);
            for(int quadrant=0;quadrant<4;++quadrant) {
                const int i=quadrant*count/4;
                if(!InstrumentSet::rayActive(devices,beat,i)) continue;
                arc(centre.x,centre.y,radius,radius,quadrant*Pi*.5f+.08f,Pi*.5f-.16f,1.5f,ink,light*.66f);
                sweep(i,0.f,plan.path(beat,i).curveTime*.5f,.94f);
            }
        } else if(InstrumentSet::rayActive(devices,beat,0)) {
            openWave(centre,spireTideEncore::outletAngle(plan),spireTideEncore::outletHalfAngle(plan),40,ink,light);
            for(int i:{0,count-1}) sweep(i,0.f,.36f,.88f);
        }
        break;
    }
    case BossSignature::CarbonCopy: {
        const auto fold=cathedralEncore::crease(plan);
        for(int side:{-1,1})
            line(fold.x,fold.y+side*16.f,fold.x,fold.y+side*29.f,1.3f,Paper,.64f*light);
        for(int plate:{0,half}) {
            if(!InstrumentSet::rayActive(devices,beat,plate)) continue;
            const auto nib=[&](int i) { return plan.path(beat,plate+i).pointAt(.060f); };
            join(nib(0),nib(4),.95f);
            join(nib(0),nib(6),.95f);
            join(nib(2),nib(8),.95f);
            sweep(plate+2,0.f,.19f,.62f);
        }
        break;
    }
    default: break;
    }
}
