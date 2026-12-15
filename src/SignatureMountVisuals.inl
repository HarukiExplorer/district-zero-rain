// Negative age is time until the first live beat. Holds remain part of
// the same clock when the score moves on to its next exposure.
void Presentation::Impl::signatureHardware(const SignaturePlan& plan,float age,int activeBeat,int revealed,
                                           int sector,bool midboss,const InstrumentSet* instruments) {
    if(plan.kind==BossSignature::None || (plan.kind==BossSignature::BinaryStar && plan.liveAmmunition)) return;
    if(age<-SignatureMounts::DeployLead && revealed==0) return;
    const auto* layout=instruments && !instruments->charts.empty() ? &instruments->charts.front() : &namedMounts.front();
    if(!(layout->score==plan)) {
        if(namedMounts.back().score==plan) layout=&namedMounts.back();
        else {
            namedMounts.back()=std::move(namedMounts.front());
            namedMounts.front()=SignatureMounts(plan);
            layout=&namedMounts.front();
        }
    }
    const int recall=plan.orderedPreviewCount();
    const int ink=signatureInk(plan.kind), alloy=art::mixRgb(0x8b9fa7,ink,.36f);
    const int last=std::min(plan.beats-1,std::max(activeBeat,revealed-1));
    for(int beat=0;beat<=last;++beat) {
        if(!layout->mounted(beat,age,activeBeat,revealed)) continue;
        const auto& bank=layout->banks[beat];
        const float t=age-bank.starts;
        const bool stored=beat<recall;
        const float fitted=stored ? 1.f : ease((t+SignatureMounts::DeployLead)/.18f);
        if(fitted==0.f) continue;
        const bool sparse=bank.mounts.size()<=4;
        for(size_t index=0;index<bank.mounts.size();++index) {
            const auto& gun=bank.mounts[index];
            const Vec2 at=gun.point,d=gun.direction;
            const auto* carrier=instruments ? instruments->instrument(beat,gun.rackSlot) : nullptr;
            // Its returning body is rendered from the bay's tracked flight.
            // Other receivers may still own live chords on this same beat.
            if(carrier && (!carrier->visible || !carrier->hp || carrier->returning)) continue;
            if(sector && gun.rackSlot>=0 && !instruments) continue;
            const float unfold=carrier ? SignatureMounts::unfolding(carrier->travel) : 1.f;
            float charge=0.f,flash=0.f;
            for(float strike:gun.strikes) {
                const float timing=t-strike;
                if(timing<0.f && (!stored || (gun.echoStation && age>=-.24f)))
                    charge=std::max(charge,ease(1.f+timing/.24f));
                if(timing>=0.f) flash=std::max(flash,1.f-ease(timing/.14f));
            }
            const float last=carrier && gun.droneSlot>=0 ? carrier->lastStrike : gun.strikes.back();
            // A revealed strip stays physically legible during recall. Give
            // every exposed strip the same finish, with no hint of which
            // one is next. Retire the rail only after its last delayed port.
            const bool strip=stored && gun.onRack;
            const float end=strip ? bank.lastStrike : last;
            const float alpha=fitted*(stored ? (strip?.83f:.55f) : 1.f)*
                (1.f-ease((t-end)/SignatureMounts::Afterglow));
            if(alpha<=0.f) continue;
            if(gun.neighbour>=0 && unfold>0.f) {
                const auto& prior=bank.mounts[gun.neighbour].point;
                const Vec2 arm{std::lerp(prior.x,at.x,unfold),std::lerp(prior.y,at.y,unfold)};
                if(strip) line(prior.x,prior.y,arm.x,arm.y,2.8f,Ink,.47f*alpha*unfold);
                line(prior.x,prior.y,arm.x,arm.y,strip?1.4f:1.65f,alloy,(strip?.68f:.45f)*alpha*unfold);
            }
            const float angle=std::atan2(d.y,d.x);
            // Mount the two tips on the actual release plane. A distributed
            // array has a breech at the head of each connected strip.
            if(carrier && gun.droneSlot>=0) {
                const float visibility=stored ? .83f : 1.f-ease((t-last)/SignatureMounts::Afterglow);
                weaponDrone(sector,midboss,*carrier,charge,flash,visibility);
                if(gun.echoStation && unfold>.9f && (charge>.01f || flash>.01f))
                    shape(art::Rim,at.x,at.y,13.f+9.f*(1.f-charge),13.f+9.f*(1.f-charge),
                          flash>.12f ? Paper : ink,.48f*std::max(charge,flash));
                if(gun.echoStation && unfold>.9f && charge>.08f) {
                    // Two travelling dashes reveal each wing of the upcoming
                    // chord. The darts follow its real quadratic flight.
                    const int voices=plan.relayVoices();
                    for(int ray:{0,beat==2 ? voices/2 : voices-1}) {
                        const auto path=plan.relayReply(beat,ray);
                        for(int n=0;n<2;++n) {
                            const float phase=.016f+charge*.09f+n*.065f;
                            const Vec2 a=path.pointAt(path.hold+phase),b=path.pointAt(path.hold+phase+.026f);
                            line(a.x,a.y,b.x,b.y,1.6f,ink,.55f*charge);
                        }
                    }
                }
            } else if(sparse || gun.neighbour<0) {
                const float length=sparse?21.f:12.5f;
                const float offset=length*.42f;
                shape(art::GunSocket,at.x-d.x*offset,at.y-d.y*offset,length*.86f,length,
                      0xffffff,alpha*unfold,angle-Pi*.5f);
            }
            if(unfold<=0.f) continue;
            if(strip) {
                shape(art::Solid,at.x,at.y,4.f,6.f,Ink,.86f*alpha*unfold,angle);
                shape(art::Solid,at.x,at.y,2.f,4.f,flash>.12f?Paper:Brass,alpha*unfold,angle);
            } else {
                shape(art::Solid,at.x,at.y,1.2f+flash,gun.onRack?3.8f:5.5f,flash>.12f?Paper:ink,
                      (.36f+.35f*charge+.29f*flash)*alpha*unfold,angle);
            }
        }
    }
}
