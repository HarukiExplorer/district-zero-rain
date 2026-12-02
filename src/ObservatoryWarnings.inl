void Presentation::Impl::observatoryGuide(const SignaturePlan& plan,int beat,float charge) {
    const auto tool=observatory::measure(plan,beat).instrument;
    const int size=observatory::bankSize(plan),tint=signatureInk(plan.kind);
    const float alpha=.57f+.43f*ease(charge);
    const Vec2 gap=plan.refugePoint(beat);
    const auto sweep=[&](int ray,float to,float strength) {
        guideSweep(plan.path(beat,ray),{0.f,to},12,plan.width,charge,tint,alpha*strength,Paper);
    };
    if(tool==observatory::Twin) {
        for(int star:{0,2}) {
            const auto source=plan.path(beat,star*size).origin;
            const float aim=std::atan2(gap.y-source.y,gap.x-source.x);
            openWave(source,aim,.31f,26.f,tint,alpha);
            for(int wing:{0,1}) sweep((star+wing)*size,.24f,.98f);
        }
    } else if(tool==observatory::Iris || tool==observatory::Gear) {
        const bool iris=tool==observatory::Iris;
        for(int bank=0;bank<4;++bank) {
            const int ray=bank*size+bank*size/4;
            const auto path=plan.path(beat,ray);
            sweep(ray,iris ? path.curveTime*.5f : path.curveTime+.10f,1.f);
            const float start=std::atan2(path.origin.y-gap.y,path.origin.x-gap.x);
            const float r=std::hypot(path.origin.x-gap.x,path.origin.y-gap.y);
            arc(gap.x,gap.y,r,r,start-.37f,.74f,1.4f,tint,.78f*alpha);
        }
    } else {
        for(int bank=0;bank<4;++bank) {
            sweep(bank*size,.29f,1.f);
            sweep(bank*size+size/3,.28f,.48f);
        }
    }
    // The pinned former position is visible as its own short cross stroke.
    sweep(4*size,.16f,.85f);
}
