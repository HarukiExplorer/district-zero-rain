// Negative age is time until the first live beat. Holds remain part of
// the same clock when the score moves on to its next exposure.
void Presentation::Impl::signatureHardware(const SignaturePlan& plan,float age,int activeBeat,int revealed,Vec2 hull,
                                           int sector,bool midboss,float cardProgress,float firstLead) {
    if(plan.kind==BossSignature::None || (plan.kind==BossSignature::BinaryStar && plan.liveAmmunition)) return;
    if(age<-SignatureMounts::DeployLead && revealed==0) return;
    auto* layout=&namedMounts.front();
    if(!(layout->score==plan)) {
        if(namedMounts.back().score==plan) layout=&namedMounts.back();
        else {
            namedMounts.back()=std::move(*layout);
            *layout=SignatureMounts(plan);
        }
    }
    const int recall=plan.orderedPreviewCount();
    const int ink=signatureInk(plan.kind), alloy=art::mixRgb(0x8b9fa7,ink,.36f);
    const int last=std::min(plan.beats-1,std::max(activeBeat,revealed-1));
    for(int beat=0;beat<=last;++beat) {
        if(!layout->mounted(beat,age,activeBeat,revealed)) continue;
        auto& bank=layout->banks[beat];
        const float t=age-bank.starts;
        const bool stored=beat<recall;
        const float travel=layout->deployment(beat,age,revealed,cardProgress,firstLead);
        const float fitted=stored ? 1.f : ease((t+SignatureMounts::DeployLead)/.18f);
        if(fitted==0.f) continue;
        const bool sparse=bank.mounts.size()<=4;
        for(size_t index=0;index<bank.mounts.size();++index) {
            const auto& gun=bank.mounts[index];
            const Vec2 at=gun.point,d=gun.direction;
            float charge=0.f,flash=0.f;
            for(float strike:gun.strikes) {
                const float timing=t-strike;
                if(timing<0.f && !stored) charge=std::max(charge,ease(1.f+timing/.24f));
                if(timing>=0.f) flash=std::max(flash,1.f-ease(timing/.14f));
            }
            const float alpha=fitted*(stored ? .55f : 1.f-ease((t-gun.strikes.back())/SignatureMounts::Afterglow));
            if(alpha<=0.f) continue;
            if(gun.neighbour>=0) {
                const auto& prior=bank.mounts[gun.neighbour].point;
                line(at.x,at.y,prior.x,prior.y,3.6f,Ink,.76f*alpha);
                line(at.x,at.y,prior.x,prior.y,1.2f,alloy,.66f*alpha);
            }
            const float angle=std::atan2(d.y,d.x);
            // Mount the two tips on the actual release plane. A distributed
            // array has a breech at the head of each connected strip.
            if(sector && gun.droneSlot>=0) {
                const float visibility=stored ? .83f : 1.f-ease((t-gun.strikes.back())/SignatureMounts::Afterglow);
                auto& launch=bank.launches[gun.droneSlot];
                launch.observe(hull,at,gun.droneSlot,travel);
                deployedDrone(sector,midboss,launch.hull,at,d,gun.droneSlot,travel,charge,flash,visibility,
                              sparse ? 30.f : 25.f,launch.side);
            } else if(sparse || gun.neighbour<0) {
                const float length=sparse?21.f:12.5f;
                const float offset=length*.42f;
                shape(art::GunSocket,at.x-d.x*offset,at.y-d.y*offset,length*.86f,length,
                      0xffffff,alpha,angle-Pi*.5f);
            }
            shape(art::Solid,at.x,at.y,2.5f+1.4f*flash,gun.onRack?5.f:7.3f,Ink,alpha,angle);
            shape(art::Solid,at.x,at.y,1.2f+flash,gun.onRack?3.8f:5.5f,flash>.12f?Paper:ink,
                  (.53f+.32f*charge+.15f*flash)*alpha,angle);
        }
    }
}
