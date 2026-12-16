// The powered terminals lift from the carrier. The intermediate scales
// and mirror facets are the existing optical warning, not extra enemies.
void Presentation::Impl::opticalDrones(const AttackTell& tell,const Enemy& enemy,float age) {
    const auto* set=enemy.instrumentSet(tell.instrumentId);
    if(!set) return;
    const auto& optical=tell.optics;
    const bool fired=age>=0.f;
    const float visibility=fired ? 1.f-ease((age-optical.releaseTail()+.16f)/.16f) : 1.f;
    for(int slot=0;slot<(optical.twoSources() ? 2 : 1);++slot) {
        const auto* receiver=set->instrument(0,slot);
        if(!receiver) continue;
        const float since=age-(slot ? optical.echoDelay() : 0.f);
        const float flash=fired && since>=0.f ? 1.f-ease(since/.17f) : 0.f;
        weaponDrone(ExtraSector,optical.surveyor(),*receiver,fired ? 1.f : tell.progress,flash,visibility);
    }
}

void Presentation::Impl::opticalGuide(const AttackTell& tell,float charge,float age,const InstrumentSet* devices) {
    using enum OpticalNormal::Figure;
    const auto& opt=tell.optics;
    const bool live=age>=0.f;
    const int tint=opt.surveyor() ? Ice : Gold;
    const float relayLight=live ? 1.f-ease((age-opt.releaseTail()+.18f)/.18f) : .63f+.33f*charge;
    const float opacity=live ? relayLight*(.64f+.36f*(1.f-ease((age-opt.echoDelay())/.18f))) : relayLight;
    const int count=opt.nodes();
    const auto intact=[&](int node) {
        const int slot=node==opt.emitter(false) ? 0 : opt.twoSources() && node==opt.emitter(true) ? 1 : -1;
        const auto* carrier=devices ? devices->instrument(0,slot) : nullptr;
        return !carrier || carrier->hp>0;
    };
    const auto at=[&](int i){return opt.field(opt.node(i,charge));};
    std::array<float,6> lamps{};
    // A single bead carries the light to its receiver. A spent relay goes
    // dark; the terminal mirror stays lit for the final reading interval.
    const auto lightPath=[&](int from,int to,float progress) {
        const auto a=at(from), b=at(to);
        const float t=std::clamp(progress,0.f,1.f);
        const bool carrying=progress>=0.f && progress<=1.f;
        line(a.x,a.y,b.x,b.y,3.8f,Ink,opacity*(carrying?.78f:.38f));
        line(a.x,a.y,b.x,b.y,carrying?1.9f:1.25f,tint,opacity*(carrying?.86f:progress<0.f?.34f:.46f));
        if(progress>=0.f && progress<=1.f) {
            const auto x=std::lerp(a.x,b.x,t),y=std::lerp(a.y,b.y,t);
            shape(art::Halo,x,y,20,14,tint,.85f*opacity);
            shape(art::Gem,x,y,7,5,Paper,opacity);
            lamps[from]=std::max(lamps[from],1.f-t);
            lamps[to]=std::max(lamps[to],t);
        }
    };
    const auto sight=[&](Vec2 pos,float strength) {
        const Vec2 a=opt.field(pos);
        shape(art::Rim,a.x,a.y,16,16,Ice,strength*opacity);
        line(a.x-11,a.y,a.x-5,a.y,1.2f,Paper,strength*opacity);
        line(a.x+5,a.y,a.x+11,a.y,1.2f,Paper,strength*opacity);
    };
    const int nozzle=opt.emitter(false);
    if(opt.rulers()) {
        for(int i=0;i<2;++i) {
            const Vec2 a=at(i);
            const float x=a.x, sign=i ? -1.f : 1.f;
            const float top=std::max(8.f,opt.first.y-85.f),bottom=std::min(632.f,opt.first.y+85.f);
            line(x,top,x,bottom,4.f,Ink,.76f*opacity);
            line(x,top,x,bottom,1.9f,Ice,.85f*opacity);
            for(float y=top;y<=bottom;y+=12.f)
                line(x,y,x+sign*6.f,y,1.35f,Ice,.73f*opacity);
            line(x,a.y,x+sign*13.f,a.y,2.5f,Paper,opacity);
        }
        const auto a=at(0),b=at(1);
        line(a.x,a.y,b.x,b.y,3.f,Ink,.58f*opacity);
        line(a.x,a.y,b.x,b.y,1.45f,Ice,opacity*(.38f+.32f*charge));
    } else if(opt.figure==Sextant) {
        const auto axle=at(1);
        const float centre=opt.first.y<320.f ? -Pi*.5f : Pi*.5f;
        const float reach=OpticalNormal::armLength,half=OpticalNormal::sectorAngle;
        const float scale=opt.width/480.f;
        arc(axle.x,axle.y,reach*scale,reach,centre-half,2.f*half,1.15f,Gold,.5f*opacity);
        for(int j=-6;j<=6;++j) {
            const float a=centre+half*j/6.f,dx=std::cos(a)*scale,dy=std::sin(a);
            const float r=reach+(j%3 ? 4.f : 9.f);
            line(axle.x+reach*dx,axle.y+reach*dy,axle.x+r*dx,axle.y+r*dy,1.25f,Gold,.7f*opacity);
        }
        if(intact(0)) lightPath(1,0,charge/.72f);
        if(intact(2)) lightPath(1,2,(charge-.16f)/.72f);
        // First and second readings are offset by half a division.
        // Notches on opposite sides of the row belong to opposite arms.
        for(bool echo:{false,true}) {
            if(!intact(opt.emitter(echo)) || (live && (!echo || age>=opt.echoDelay()))) continue;
            const int color=bulletInk(echo ? tell.echo.kind : tell.kind,ExtraSector);
            const float alpha=ease((charge-.38f)/.20f)*opacity;
            for(int j=-3;j<=3;++j) {
                const auto mark=opt.field(opt.reading(echo,float(j)));
                const float y=mark.y+(echo ? 5.f : -5.f);
                line(mark.x-3.5f,mark.y,mark.x,y,1.5f,color,alpha);
                line(mark.x+3.5f,mark.y,mark.x,y,1.5f,color,alpha);
            }
        }
    } else if(opt.figure==Hourglass) {
        const float fall=std::clamp((charge-.15f)/.67f,0.f,1.f)*2.f;
        lightPath(0,1,fall); lightPath(4,3,fall);
        lightPath(1,2,fall-1.f); lightPath(3,2,fall-1.f);
        const auto neck=at(2);
        for(int i:{0,4}) {
            const auto p=at(i);
            line(p.x,p.y,neck.x,neck.y,1.2f,Gold,.49f*opacity);
        }
        if(!live && intact(2)) sight(opt.first,ease((charge-.38f)/.22f));
    } else if(opt.figure==Parallax) {
        for(int i=0;i<2;++i) {
            const auto a=at(i),target=i?opt.second:opt.first,b=opt.field(target);
            const float light=i==0 || charge>=OpticalNormal::capture ? .80f : .38f;
            line(a.x,a.y,b.x,b.y,3.4f,Ink,.78f*light*opacity);
            line(a.x,a.y,b.x,b.y,1.6f,i ? Teal : Ice,.80f*light*opacity);
            if(!live || age<opt.echoDelay()+.12f) sight(target,light);
            lamps[i]=light;
        }
    } else if(opt.figure==Transit) {
        const auto hub=at(0), arm=at(1),end=opt.field(opt.node(1));
        const float scale=opt.width/480.f;
        arc(hub.x,hub.y,56.f*scale,56.f,0.f,2.f*Pi,1.f,Ice,.35f*opacity);
        line(hub.x,hub.y,arm.x,arm.y,2.f,Paper,opacity);
        line(end.x-7,end.y,end.x+7,end.y,1.4f,Ice,opacity);
    } else if(opt.figure==Distance) {
        const float offset=opt.echoDelay();
        const auto origin=opt.node(0),nearNode=opt.node(1);
        const float nearTravel=std::hypot(nearNode.x-origin.x,nearNode.y-origin.y)/360.f;
        const float elapsed=nearTravel+(live ? age : (charge-1.f)*tell.duration);
        lightPath(0,1,elapsed/nearTravel);
        lightPath(0,2,elapsed/(nearTravel+offset));
        if(elapsed<0) lamps[0]=.9f;
    } else if(opt.figure==Balance || opt.figure==Rotor) {
        const auto a=at(1),b=at(2);
        if(opt.figure==Balance) line(a.x,a.y,b.x,b.y,2.f,Muted,opacity);
        else {
            for(int i=0;i<3;++i) {
                const auto s=at(i),t=at((i+1)%3);
                line(s.x,s.y,t.x,t.y,1.f,Muted,.41f*opacity);
            }
        }
        lightPath(opt.figure==Balance ? 0 : (nozzle+2)%3,nozzle,charge/.82f);
    } else {
        const float progress=opt.figure==Occulted ? std::clamp((charge-.27f)/.56f,0.f,1.f) :
                             opt.figure==Alignment ? std::min(charge/.90f,1.f) : std::min(charge/.79f,1.f);
        const float travel=progress*(count-1);
        for(int i=1;i<count;++i) lightPath(i-1,i,travel-(i-1));
    }
    if(charge>=.83f && opt.figure!=Distance) lamps[nozzle]=1.f;
    if(live) {
        lamps[nozzle]=std::max(0.f,1.f-age/.16f);
        if(opt.twoSources() && age>=opt.echoDelay())
            lamps[opt.emitter(true)]=std::max(0.f,1.f-(age-opt.echoDelay())/.16f);
    }
    for(int i=0;i<count;++i) {
        const Vec2 p=at(i);
        if(!intact(i)) continue;
        const float lit=lamps[i], edge=opacity*(.45f+.55f*lit);
        if(opt.surveyor()) {
            shape(art::Rim,p.x,p.y,14.f,14.f,tint,edge);
            if(opt.figure==Prism && i==1) {
                line(p.x,p.y-11,p.x-9,p.y+8,1.5f,Teal,opacity);
                line(p.x-9,p.y+8,p.x+9,p.y+8,1.5f,Ice,opacity);
                line(p.x+9,p.y+8,p.x,p.y-11,1.5f,Paper,opacity);
            }
        } else {
            const float tilt=opt.facetAngle(i,charge),dx=10.f*std::cos(tilt),dy=10.f*std::sin(tilt);
            shape(art::Gem,p.x,p.y,26.f,13.f,Ink,.95f*opacity,tilt);
            shape(art::Gem,p.x,p.y,20.f,8.f,tint,edge,tilt);
            line(p.x-dx,p.y-dy,p.x+dx,p.y+dy,2.25f,Paper,edge);
        }
        if(lit>0.f) shape(art::Halo,p.x,p.y,11.f+17.f*lit,11.f+17.f*lit,tint,lit*opacity);
    }
    // Mark every live splice independently of the glint travelling along
    // the feed. Give the player one set of future vectors at a time.
    for(int socket=1;socket<opt.portCount();socket+=2) {
        const auto at=opt.field(opt.port(socket,charge));
        shape(art::Gem,at.x,at.y,10.f,10.f,Ink,.88f*opacity);
        shape(art::Rim,at.x,at.y,8.f,8.f,tint,.75f*opacity);
    }
    for(int beat=0;beat<opt.relayBeats();++beat) {
        const float delay=opt.relayDelay(beat);
        // Keep the arrow on a single clock across the primary flash.
        // The first relay already started its sweep during the warning.
        const float start=beat ? opt.relayDelay(beat-1) : -.33f*tell.duration;
        const float clock=live ? age : (charge-1.f)*tell.duration;
        const bool preview=clock>=start && clock<delay;
        const bool flash=clock>=delay && clock<delay+.13f;
        if(!preview && !flash) continue;
        const float cue=flash ? 1.f-(clock-delay)/.13f : std::clamp((clock-start)/(delay-start),0.f,1.f);
        for(int socket=0;socket<opt.relayPorts(beat);++socket) {
            const int port=opt.relayPort(beat,socket);
            if(port%2==0 && !intact(port/2)) continue;
            const auto p=opt.field(opt.port(port));
            const int rays=opt.raysPerPort(beat,tell.count);
            shape(art::Rim,p.x,p.y,18.f+8.f*cue,18.f+8.f*cue,flash ? Paper : tint,.84f*relayLight);
            if(flash) {
                shape(art::Halo,p.x,p.y,24.f*cue,24.f*cue,Paper,relayLight*cue);
                continue;
            }
            const int wing=opt.reflectedWing(socket,rays);
            if(wing) {
                // The long traces delimit the returned packet. Their tips
                // show the turn, not a new source of projectiles at the rim.
                const int violet=bulletInk(BulletKind::Needle,ExtraSector);
                for(int i=0;i<2*wing;++i) {
                    const auto path=opt.reflectedRay(beat,opt.port(port),i,2*wing,tell.speed);
                    const float bend=delay+path.curveTime;
                    const auto a=path.pointAt(bend),b=path.pointAt(bend+.041f);
                    // Short double strokes mark the two occupied rails of
                    // each pair. The space between pairs remains unpainted.
                    line(a.x,a.y,b.x,b.y,3.6f,Ink,.72f*relayLight);
                    line(a.x,a.y,b.x,b.y,1.8f,violet,.94f*relayLight);
                    if(i!=0 && i!=2*wing-1) continue;
                    guideSweep(path,{delay,delay+path.curveTime+.31f},14,opt.width,cue,
                               violet,.94f*relayLight,Paper);
                }
            }
            for(int i:{wing,rays/2,rays-1-wing}) {
                const auto ray=opt.relayRay(beat,socket,i,rays,tell.speed);
                if(opt.skimsRim(socket)) {
                    // Show the actual bend and the direction of travel along
                    // the exposed edge, including to a pilot already there.
                    if(i!=rays/2) guideSweep(ray,{delay+.02f,delay+ray.curveTime+.38f},12,opt.width,cue,
                                             tint,.60f*relayLight,Paper);
                } else guideSweep(ray,{delay+.01f,delay+.32f},4,opt.width,cue,i==rays/2 ? Ice : tint,
                                  (i==rays/2 ? .78f : .49f)*relayLight,Paper);
            }
        }
    }
    // Mark the actual outgoing vectors. Keep the connecting optical feed
    // pale and reserve travelling arrowheads for the dangerous rays.
    const float clock=live ? age : (charge-1.f)*tell.duration;
    for(bool echo:{false,true}) {
        const auto bank=echo ? tell.echo : tell.primary();
        if(!bank.count || !intact(opt.emitter(echo))) continue;
        const float last=opt.graduated() ? OpticalNormal::tickLag*(OpticalNormal::ticks-1) :
                         echo ? opt.echoDelay() : 0.f;
        if(live && clock<last) {
            const auto p=opt.field(opt.node(opt.emitter(echo)));
            const float left=1.f-clock/last;
            arc(p.x,p.y,17.f,17.f,-.5f*Pi,2.f*Pi*left,2.f,Teal,relayLight);
        }
        for(int ray:{0,bank.count/2,bank.count-1}) {
            const auto path=tell.rayPath({},echo,ray);
            if(clock>=path.hold) continue;
            const float reading=opt.guideProgress(echo,tell.duration,clock,path.hold);
            if(reading<=0.f) continue;
            if(opt.figure==Sextant || opt.figure==Hourglass) {
                const float reach=opt.figure==Hourglass ? path.curveTime+.20f :
                                  (opt.first.y-path.origin.y)/path.velocity.y;
                guideSweep(path,{path.hold,path.hold+reach},13,opt.width,reading,
                           bulletInk(path.kind,ExtraSector),opacity*(ray==bank.count/2?.82f:.60f),Paper);
                continue;
            }
            const float reach=opt.rulers() ? .62f : .38f;
            guideSweep(path,{path.hold,path.hold+reach},5,opt.width,reading,
                       echo ? Teal : tint,opacity*(ray==bank.count/2?.85f:.55f),Paper);
        }
    }
}
