void Presentation::Impl::railGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices) {
    const int ink=signatureInk(plan.kind);
    const float light=.55f+.42f*ease(charge);
    const auto aim=plan.focus, first=plan.railMark(0), last=plan.railMark(1);
    const auto bracket=[&](Vec2 q) {
        for(int side:{-1,1}) {
            const float x=q.x+side*10.f;
            line(x,q.y-4,x,q.y+4,1.6f,Teal,light);
            line(x,q.y,x+side*4.f,q.y,1.6f,Teal,light);
        }
    };
    if(plan.trackingRailAim() && !beat) {
        const bool shut=charge>=SignaturePlan::RailAimLock;
        const float width=shut ? 10.f : 22.f-11.f*charge/SignaturePlan::RailAimLock;
        for(int s:{-1,1}) {
            line(aim.x+s*width,aim.y-7,aim.x+s*(width-4.f),aim.y,2.f,shut ? Paper : ink,light);
            line(aim.x+s*(width-4.f),aim.y,aim.x+s*width,aim.y+7,2.f,shut ? Paper : ink,light);
        }
        if(shut) bracket(first);
    } else bracket(plan.markedOpeningBeat(beat,charge) ? last : first);

    if(plan.kind==BossSignature::WingDive) {
        if(!InstrumentSet::rayActive(devices,0,0)) return;
        const auto wing=plan.railSource(0);
        for(int i:{0,plan.railCount()/2,plan.railCount()-1}) {
            const auto shot=plan.railPath(0,i);
            const float at=std::hypot(aim.x-wing.x,aim.y-wing.y)/std::max(1.f,std::hypot(shot.velocity.x,shot.velocity.y));
            guideSweep(shot,{0.f,at+.09f},8,plan.width,charge,ink,i==plan.railCount()/2?light:light*.52f,Paper);
        }
        const float spread=charge<SignaturePlan::RailAimLock ? 25.f : 8.f;
        for(int s:{-1,1}) line(wing.x,wing.y,wing.x+s*spread,wing.y-10,2.3f,ink,light);
        return;
    }
    if(plan.kind==BossSignature::TicketPunch) {
        const float rim=charge<SignaturePlan::RailAimLock && !beat ? 21.f : 16.f;
        shape(art::Rim,aim.x,aim.y,rim*2,rim*2,beat ? Teal : ink,light);
        // First the jaws meet vertically. Only the second beat leaves a
        // hole between two perforated strips. Follow each live tooth.
        const int count=plan.railCount();
        const float rowY=beat ? plan.railPath(1,0).origin.y : aim.y;
        for(int i=0;i<count;++i) {
            if(!beat && i/2!=0 && i/2!=count/4 && i/2!=count/2-1) continue;
            if(!InstrumentSet::rayActive(devices,beat,i)) continue;
            const auto shot=plan.railPath(beat,i);
            if(!beat) {
                guideSweep(shot,{0.f,shot.curveTime},4,plan.width,charge,ink,light,Paper);
            } else {
                const float travel=(aim.y-rowY)/shot.velocity.y;
                const auto tooth=shot.pointAt(travel*charge);
                const float side=i%2 ? 1.f : -1.f;
                const float direction=shot.velocity.y<0.f ? -1.f : 1.f;
                line(tooth.x,tooth.y,tooth.x+side*5.f,tooth.y,1.6f,i%4<2 ? ink : Paper,light);
                if(i<2) line(tooth.x,tooth.y,tooth.x,tooth.y+direction*6.f,2.f,ink,light);
            }
        }
        return;
    }
    if(plan.kind==BossSignature::Slackline) {
        const auto post=plan.railSource(beat);
        const float ear=beat ? 1.f-charge : charge;
        for(int edge:{-1,1}) {
            const int ray=edge<0 ? 1 : plan.railCount()-1;
            if(!InstrumentSet::rayActive(devices,beat,ray)) continue;
            const auto path=plan.railPath(beat,ray);
            const float travel=beat ? plan.delay(1)*.82f : plan.delay(1);
            guideSweep(path,{0.f,travel},10,plan.width,charge,ink,light,Paper);
        }
        line(post.x,post.y-39,post.x,post.y+39,2.4f,ink,light);
        for(int s:{-1,1}) line(post.x+s*5.f,post.y-8,post.x+s*(5.f+6.f*ear),post.y,1.7f,Paper,light*ear);
        return;
    }
    const auto crease=plan.railSource(beat);
    const bool wire=plan.kind==BossSignature::Tightrope;
    if(wire) {
        for(float x:{first.x,last.x}) line(x,first.y-66.f,x,first.y+66.f,1.1f,ink,.59f*light);
        line(first.x,first.y,last.x,first.y,1.f,Teal,light);
    }
    const float opening=beat ? (1.f-charge)*25.f+6.f : 6.f;
    for(int side:{-1,1}) {
        if(!InstrumentSet::rayActive(devices,beat,side<0 ? 4 : 5)) continue;
        const float tip=crease.y+side*opening;
        line(crease.x,tip,crease.x,crease.y+side*71.f,1.9f,ink,light);
        if(wire) shape(art::Rim,crease.x,tip,8.f,8.f,Paper,light);
        else {
            const float lean=rail::roomSide(plan)*14.f;
            line(crease.x,tip,crease.x+lean,tip+side*10,1.3f,Paper,light);
            line(crease.x+lean,tip+side*10,crease.x+lean,crease.y+side*80.f,1.2f,ink,light);
        }
    }
}
