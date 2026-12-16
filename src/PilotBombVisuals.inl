// The hangar trial and combat share these strokes. Every mark is taken
// from a real strike or from the initial guard circle. The brighter light
// pass is optional. Active clear contours remain visible at low glare.
void Presentation::Impl::pilotBomb(const BombAttack& attack,float glow) {
    const int ink=pilotInfo(attack.pilot).accent;
    const auto origin=attack.origin;
    const auto boundary=[&](Vec2 centre,float radius,float opacity) {
        const float d=2.f*radius*(art::Cell-2)/(art::Cell*art::RimRadius);
        shape(art::Rim,centre.x,centre.y,d,d,ink,opacity);
    };
    const float key=.64f+.36f*glow;
    if(attack.age<.20f) {
        const float u=attack.age/.20f;
        boundary(origin,BombGuardRadius,.54f*key*(1-u)*(1-u));
        const float span=2.f*BombGuardRadius*ease(u)/art::RimRadius;
        shape(art::Pressure,origin.x,origin.y,span,span,ink,.80f*glow*(1-u));
        shape(art::Diffraction,origin.x,origin.y,139,71,Paper,.91f*glow*(1-u)*(1-u));
    }
    for(int i=0;i<attack.count;++i) {
        const auto& strike=attack.strikes[i];
        const auto a=strike.from,b=strike.to;
        const float age=attack.age-strike.delay;
        if(age>=BombAfterglow) continue;
        const float dx=b.x-a.x,dy=b.y-a.y;
        const float length=std::max(1.f,std::hypot(dx,dy));
        const Vec2 normal{-dy/length,dx/length};
        const float heading=std::atan2(dy,dx);
        const auto point=[&](float t,float offset=0.f) {
            return Vec2{a.x+t*dx+offset*normal.x,a.y+t*dy+offset*normal.y};
        };
        const float u=std::clamp(age/BombAfterglow,0.f,1.f),fade=1.f-u;
        const float pulse=1.f-ease(u),hot=glow*pulse*fade;
        const bool clearing=age>=0.f && age<=attack.clearDuration();
        if(clearing && strike.radius>0.f) {
            const float active=1.f-age/attack.clearDuration();
            boundary(b,strike.radius,key*(.48f+.35f*active));
            if(length>1.f) line(a.x,a.y,b.x,b.y,2.f*strike.trailRadius,ink,key*(.085f+.04f*active));
        }
        if(attack.pilot==Pilot::Nagi) {
            // Twin Rails opens the entire corridor on the first tick.
            // The advancing contacts conduct power along an already lit line.
            const float half=strike.trailRadius;
            const auto centre=point(.5f);
            if(clearing) {
                line(a.x,a.y,b.x,b.y,2.f*half,ink,.14f*key*pulse);
                for(int side:{-1,1}) {
                    const auto p=point(0,side*half),q=point(1,side*half);
                    line(p.x,p.y,q.x,q.y,1.3f,ink,key*(.50f+.30f*fade));
                }
            }
            shape(art::Halo,centre.x,centre.y,1.8f*length,108.f,ink,.44f*hot,heading);
            for(int side:{-1,1}) {
                const float offset=side*half*(.43f+.17f*ease(u));
                const auto rail=point(.5f,offset);
                const auto p=point(0,offset),q=point(1,offset);
                shape(art::RainLight,rail.x,rail.y,41.f,length,ink,.83f*glow*pulse,heading+Pi*.5f);
                line(p.x,p.y,q.x,q.y,3.f+8.f*pulse,ink,.87f*glow*pulse);
                line(p.x,p.y,q.x,q.y,1.2f+3.1f*pulse,Paper,key*pulse);
                for(int rib=0;rib<7;++rib) {
                    const float t=(rib+.74f*ease(u))*.145f;
                    const float charge=std::max(0.f,1.f-std::abs(t-1.8f*u)*4.3f);
                    const Vec2 toe=point(t,offset),heel=point(std::max(0.f,t-.022f),side*half*.97f);
                    line(heel.x,heel.y,toe.x,toe.y,1.4f,ink,(.54f*fade+.45f*charge)*key);
                    if(charge>.01f) {
                        shape(art::Diffraction,toe.x,toe.y,61.f,27.f,Paper,glow*charge);
                        shape(art::Halo,toe.x,toe.y,47.f,32.f,ink,.79f*glow*charge);
                    }
                }
            }
            // The blast draws water away from the two rails in paired arcs.
            for(int crest=0;crest<3;++crest) {
                const float t=u*1.75f-.24f*crest;
                if(t<=0.f || t>=1.f) continue;
                const auto p=point(t);
                const float f=std::sin(Pi*t);
                shape(art::Pressure,p.x,p.y,55.f+67.f*f,10.f+18.f*f,ink,.86f*pulse*glow*f,heading+Pi*.5f);
                shape(art::Diffraction,p.x,p.y,185.f,25.f,Paper,.94f*hot*f,heading+Pi*.5f);
            }
        } else if(attack.pilot==Pilot::Kohaku) {
            // Amber Bloom. All five fuses leave the same mount but end
            // in three measured beats. Each wing counter-rotates.
            if(age<0.f) {
                const float t=ease(attack.age/strike.delay);
                const auto head=point(t);
                const float tail=std::min(t,.23f);
                const auto centre=point(t-.5f*tail);
                shape(art::ForkLight,centre.x,centre.y,14.f,tail*length,ink,.95f*key,heading-Pi*.5f);
                shape(art::Halo,head.x,head.y,28,25,0xff741e,.76f*glow);
                shape(art::Needle,head.x,head.y,6,17,Paper,.95f*key,heading-Pi*.5f);
                continue;
            }
            const float spin=(i%2 ? -1.f : 1.f);
            const float petal=heading+spin*(.27f*ease(u)+.055f);
            const float r=strike.radius*(.13f+.87f*ease(std::min(1.f,u*2.15f)));
            const float ring=2.f*r/art::RimRadius;
            shape(art::Halo,b.x,b.y,r*2.76f,r*2.76f,0xff6215,.70f*hot);
            shape(art::Pressure,b.x,b.y,ring,ring,0xffbb5b,.87f*glow*pulse);
            shape(art::Bloom,b.x,b.y,2.f*r,2.f*r,0xffffff,.95f*key*pulse,petal);
            const float inset=r*(1.43f-.30f*ease(u));
            shape(art::Bloom,b.x,b.y,inset,inset,0xffd2a4,.81f*hot,petal+spin*(Pi/6.f-.42f*u));
            for(int j=0;j<6;++j) {
                const auto angle=petal+j*Pi/3.f;
                const float x=std::cos(angle),y=std::sin(angle);
                const float to=r*(.92f+.19f*u),from=to*(.36f+.64f*u);
                const float mid=.5f*(to+from);
                shape(art::RainLight,b.x+mid*x,b.y+mid*y,12.f*fade,to-from,ink,glow*pulse,angle-Pi*.5f);
                line(b.x+x*from,b.y+y*from,b.x+x*to,b.y+y*to,1.f+2.f*fade,0xffedc3,key*pulse);
            }
            shape(art::Halo,b.x,b.y,61.f*fade,61.f*fade,0xffecb0,.90f*hot);
            shape(art::Diffraction,b.x,b.y,146.f*fade,58.f*fade,Paper,.91f*hot,petal);
        } else {
            // Chain Echo previews only the next target. The two sides of
            // the standing wave always meet exactly at the locked contacts.
            if(age<0.f) {
                if(i>0 && attack.age<attack.strikes[i-1].delay) continue;
                const float lock=1.f-std::clamp(-age/.18f,0.f,1.f);
                const float r=14.f+(1.f-lock)*13.f;
                for(int j=0;j<3;++j)
                    arc(b.x,b.y,r,r,j*2.f*Pi/3.f-lock*.45f,1.12f,1.6f,ink,.74f*key);
                continue;
            }
            if(length>1.f) {
                const int nodes=std::clamp(int(std::lround(length/61.f)),1,10);
                const float cell=length/nodes;
                const float height=std::min(2.f*strike.trailRadius,cell*.77f);
                const auto centre=point(.5f);
                shape(art::RainLight,centre.x,centre.y,47.f,length,0xad66ff,.78f*hot,heading-Pi*.5f);
                line(a.x,a.y,b.x,b.y,8.f*pulse+1.f,ink,.84f*glow*pulse);
                line(a.x,a.y,b.x,b.y,1.9f*pulse+.7f,Paper,key*pulse);
                for(int j=0;j<nodes;++j) {
                    const float t=(j+.5f)/nodes;
                    const auto p=point(t);
                    const float beat=.73f+.27f*std::cos(2.f*Pi*(t-2.1f*u));
                    const float h=height*beat*pulse;
                    shape(art::Oscillation,p.x,p.y,cell,h,0xc492ff,.96f*glow*pulse,heading);
                    shape(art::Oscillation,p.x,p.y,cell,h*.48f,0xaff4ff,.80f*glow*pulse,heading);
                    if(j) {
                        const auto node=point(float(j)/nodes);
                        shape(art::Diffraction,node.x,node.y,34.f,40.f*beat,Paper,hot,heading);
                    }
                }
            }
            for(int echo=0;echo<3;++echo) {
                const float t=std::clamp(1.5f*u-.23f*echo,0.f,1.f);
                if(t<=0.f || t>=1.f) continue;
                const float d=2.f*strike.radius*(.12f+.88f*ease(t))/art::RimRadius;
                shape(art::Pressure,b.x,b.y,d,d,echo==1 ? 0x88efff : ink,.95f*glow*(1.f-t));
            }
            shape(art::Halo,b.x,b.y,74,74,0x9845ff,.92f*hot);
            shape(art::Diffraction,b.x,b.y,115,59,Paper,hot,heading);
        }
    }
}
