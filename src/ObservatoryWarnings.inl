void Presentation::Impl::binaryStars(const Enemy& enemy,const BossDischarge& fired,float elapsed) {
    const auto live=[](const SignaturePlan& p) {return p.liveAmmunition && p.kind==BossSignature::BinaryStar;};
    const SignaturePlan* plan=nullptr;
    const InstrumentSet* set=nullptr;
    float seconds=0.f,visibility=1.f;
    if(live(enemy.tell.signature)) {
        plan=&enemy.tell.signature;
        seconds=-enemy.shotTimer;
        set=enemy.instrumentSet(enemy.tell.instrumentId);
    } else if(live(enemy.sequence)) {
        plan=&enemy.sequence;
        seconds=enemy.sequenceAge;
        set=&enemy.instruments;
    } else if(live(fired.attack.signature)) {
        plan=&fired.attack.signature;
        seconds=plan->delay(fired.beat)+elapsed-fired.firedAt;
        set=enemy.instrumentSet(fired.attack.instrumentId);
    } else return;
    const float last=plan->delay(plan->beats-1)+observatory::binaryRelease(1,observatory::binaryPulses-1);
    visibility*=1.f-ease((seconds-last-.10f)/.38f);
    if(!set || visibility<=0.f) return;
    for(int star=0;star<2;++star) {
        const auto* receiver=set->instrument(0,star);
        if(!receiver || !receiver->hp || !receiver->visible || receiver->returning) continue;
        const Vec2 at=receiver->pose.nose;
        float charge=0.f,flash=0.f;
        for(int beat=0;beat<plan->beats;++beat) for(int pulse=0;pulse<observatory::binaryPulses;++pulse) {
            const float since=seconds-plan->delay(beat)-observatory::binaryRelease(star,pulse);
            if(since<0.f) charge=std::max(charge,ease(1.f+since/.14f));
            else flash=std::max(flash,1.f-ease(since/.18f));
        }
        const int tint=art::projectileInk(star?BulletKind::Diamond:BulletKind::Orb,BossSignature::BinaryStar);
        const float radius=star?10.5f:13.f;
        weaponDrone(ExtraSector,false,*receiver,charge,flash,visibility);
        if(receiver->travel<1.f) continue;
        // The short, tapering wake traces the source's actual orbit behind
        // it. No line across the playfield predicts an outgoing shot.
        Vec2 previous=at;
        for(int i=1;i<=6;++i) {
            const auto tail=observatory::binaryPosition(*plan,star,seconds-i*.045f);
            const float u=(7.f-i)/6.f;
            line(previous.x,previous.y,tail.x,tail.y,1.4f+3.f*u,tint,.33f*u*visibility);
            previous=tail;
        }
        const float corona=radius*(3.5f+.4f*charge+1.4f*flash);
        shape(art::Halo,at.x,at.y,corona,corona,tint,visibility*(.66f+.3f*flash));
        shape(art::Disc,at.x,at.y,radius*1.70f,radius*1.70f,Ink,.90f*visibility);
        const float spin=seconds*(star?-2.3f:1.8f)+star*Pi*.6f;
        for(int jaw=0;jaw<2;++jaw)
            arc(at.x,at.y,radius,radius,spin+jaw*Pi,2.42f,1.8f,tint,.91f*visibility);
        if(star) {
            for(int tongue=0;tongue<3;++tongue) {
                const float azimuth=spin+tongue*(2.f*Pi/3.f);
                arc(at.x,at.y,radius+3.f,radius+3.f,azimuth,.60f,2.f,tint,.70f*visibility);
            }
        } else {
            // A cold lens seen edge-on has a split equatorial ring. The
            // two source silhouettes stay distinct between firing flashes.
            arc(at.x,at.y,1.45f*radius,.48f*radius,0.f,Pi*.83f,1.55f,Ice,.82f*visibility);
            arc(at.x,at.y,1.45f*radius,.48f*radius,Pi,Pi*.83f,1.55f,Ice,.64f*visibility);
        }
        const float core=radius*(.84f+.20f*charge+.38f*flash);
        shape(star?art::Gem:art::Disc,at.x,at.y,core,core,tint,visibility,star?spin:0.f);
        shape(art::Disc,at.x,at.y,core*.48f,core*.48f,Paper,visibility);
        if(flash>.02f) {
            shape(art::Needle,at.x,at.y,1.8f,2.8f*radius*flash,Paper,visibility*flash,spin);
            shape(art::Needle,at.x,at.y,2.f,4.6f*radius*flash,tint,visibility*.78f*flash,spin+Pi*.5f);
        }
    }
}

// Hazard strokes sample live projectile paths. Thin pale strokes connect an
// optical assembly (e.g. two telescopes), and never mark a damaging collider.
void Presentation::Impl::observatoryGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices) {
    using enum BossSignature;
    const int n=observatory::bankSize(plan), tint=signatureInk(plan.kind);
    const float alpha=.55f+.45f*ease(charge);
    const auto refuge=plan.refugePoint(beat);
    const auto enabled=[&](int ray){return InstrumentSet::rayActive(devices,beat,ray);};
    const auto sweep=[&](int ray,float until,float strength) {
        if(!enabled(ray)) return;
        guideSweep(plan.path(beat,ray),{0.f,until},8,plan.width,charge,tint,alpha*strength,Paper);
    };
    const auto outline=[&](int first,int last,int stride,float age,float weight) {
        Vec2 previous=plan.path(beat,first).pointAt(age);
        for(int i=first+stride;i<=last;i+=stride) {
            const Vec2 next=plan.path(beat,i).pointAt(age);
            if(enabled(i-stride) && enabled(i))
                line(previous.x,previous.y,next.x,next.y,1.3f,tint,alpha*weight);
            previous=next;
        }
    };
    const auto star=[&](int ray,float aperture,float r) {
        if(!enabled(ray)) return;
        const Vec2 source=plan.path(beat,ray).origin;
        const float bearing=std::atan2(refuge.y-source.y,refuge.x-source.x);
        openWave(source,bearing,aperture,r,tint,alpha);
    };
    const auto bracket=[&](Vec2 p) {
        for(float side:{-1.f,1.f}) {
            line(p.x+side*10,p.y-5,p.x+side*10,p.y+5,1.65f,Teal,alpha);
            line(p.x+side*10,p.y,p.x+side*15,p.y,1.65f,Teal,alpha);
        }
    };
    const bool recall=plan.kind==Catalogue || plan.kind==Saros;
    const int opening=recall?beat:plan.markedOpeningBeat(beat,charge);
    if(plan.kind==Occultation) {
        const Vec2 center=observatory::eclipseCentre(plan);
        // Read the next polarity only after the previous exposure has closed.
        // Telling the pilot to move out over a still-live annulus is misleading.
        if(opening!=beat) return;
        const bool enter=observatory::eclipseInside(plan,beat);
        const float rim=enter?18.f:34.f;
        arc(center.x,center.y,rim,rim,0,2.f*Pi,2.f,tint,alpha);
        if(enter) {
            arc(center.x,center.y,80,80,0,2.f*Pi,1.4f,tint,.75f*alpha);
            bracket(center);
        } else {
            // The core is hot; an open chevron on every side means any exit works.
            shape(art::Halo,center.x,center.y,58,58,tint,.38f*alpha);
        }
        for(int cardinal=0;cardinal<4;++cardinal) {
            const auto axis=observatory::unit(cardinal*Pi*.5f);
            const auto across=observatory::normal(axis);
            const float arrow=enter?std::lerp(61.f,30.f,charge):std::lerp(20.f,44.f,charge);
            const auto point=observatory::offset(center,axis,arrow);
            const auto back=observatory::offset(point,axis,enter?9.f:-9.f);
            for(float sign:{-1.f,1.f}) {
                const auto wing=observatory::offset(back,across,sign*4.5f);
                line(wing.x,wing.y,point.x,point.y,1.9f,Paper,alpha);
            }
        }
        return;
    }
    bracket(plan.refugePoint(opening));
    if(!recall && opening<beat) {
        // A hollow dot is the destination after the preceding exposure fades.
        arc(refuge.x,refuge.y,5,5,0,2.f*Pi,1.1f,Ice,alpha*.8f);
    }
    switch(plan.kind) {
    case SightWire:
    case Meridian:
    case Catalogue: {
        for(int bank=0;bank<4;++bank) {
            const int lead=bank*n;
            sweep(lead,.32f,1.f);
            const int lines=plan.kind==SightWire?2:3;
            for(int j=1;j<lines;++j) sweep(lead+j*n/(lines+1),.30f,.49f);
            if(plan.kind==Catalogue) {
                // Show the perforated edge of the exposed card in its real orientation.
                for(int i=0;i+2<n;i+=4) outline(lead+i,lead+i+2,1,0.f,.90f);
            }
        }
        break;
    }
    case ParallaxFix:
    case BinaryStar:
    case Syzygy: {
        const bool parallax=plan.kind==ParallaxFix, three=plan.kind==Syzygy;
        const int far=parallax?n:2*n;
        // The broken baseline identifies a two-station fix, an eclipsing
        // pair, or three aligned stars; keep the refuge itself unobscured.
        for(int ray:{0,far}) {
            if(!enabled(ray)) continue;
            const auto source=plan.path(beat,ray).origin;
            const Vec2 a{std::lerp(source.x,refuge.x,.18f),std::lerp(source.y,refuge.y,.18f)};
            const Vec2 b{std::lerp(source.x,refuge.x,.73f),std::lerp(source.y,refuge.y,.73f)};
            line(a.x,a.y,b.x,b.y,1.1f,Ice,alpha*.54f);
        }
        if(parallax) {
            star(0,.16f,17.f);star(n,.16f,17.f);
            for(int bank=0;bank<2;++bank) { sweep(bank*n,.30f,.95f);sweep((bank+1)*n-1,.30f,.95f); }
        } else if(three) {
            star(0,std::asin(19.f/137.f),15.f);star(2*n,std::asin(19.f/65.f),12.f);star(3*n,std::asin(19.f/141.f),19.f);
            for(int ray:{0,2*n-1,2*n,3*n-1,3*n,4*n-1}) sweep(ray,.27f,.90f);
        } else {
            star(0,.25f,22.f);star(2*n,.25f,28.f);
            for(int ray:{0,2*n-1,2*n,4*n-1}) sweep(ray,.31f,1.f);
        }
        break;
    }
    case TransitClock:
    case Libration: {
        for(int bank=0;bank<4;++bank) {
            outline(bank*n,(bank+1)*n-1,1,0.f,.75f);
            const int ray=bank*n+n/2;
            sweep(ray,plan.kind==TransitClock?.27f:.30f,1.f);
            if(plan.kind==Libration && enabled(ray)) {
                const auto turn=plan.path(beat,ray).pointAt(.15f);
                arc(turn.x,turn.y,5,5,0,2.f*Pi,1.7f,tint,alpha);
            }
        }
        break;
    }
    case SplitPrism:
    case SolarWind: {
        for(int bank=0;bank<4;++bank) {
            const int ray=bank*n;
            for(int i:{0,n/2,n-1}) sweep(ray+i,.33f,i==n/2?.60f:1.f);
            if(plan.kind==SplitPrism) {
                if(!enabled(ray)) continue;
                const Vec2 v=plan.path(beat,ray).origin;
                line(v.x-7,v.y+4,v.x,v.y-6,1.6f,Paper,alpha);
                line(v.x,v.y-6,v.x+7,v.y+4,1.6f,Paper,alpha);
                line(v.x+7,v.y+4,v.x-7,v.y+4,1.6f,Paper,alpha);
            } else outline(ray,ray+n-1,2,0.f,.8f);
        }
        break;
    }
    case Apsis:
    case Precession:
    case Saros: {
        for(int bank=0;bank<4;++bank) {
            const int ray=bank*n;
            if(plan.kind==Precession) {
                for(int vane=0;vane<3;++vane) outline(ray+vane,ray+n-1,3,0.f,.83f);
            } else {
                outline(ray,ray+n-1,1,0.f,bank%2?.52f:.89f);
            }
            sweep(ray+(bank*n/4),.35f,.96f);
        }
        break;
    }
    case FirstLight: {
        for(int mirror=0;mirror<10;++mirror) {
            if(!enabled(mirror)) continue;
            const Vec2 source=plan.path(beat,mirror).origin;
            const float bearing=std::atan2(refuge.y-source.y,refuge.x-source.x);
            const Vec2 arm{-7.f*std::sin(bearing),7.f*std::cos(bearing)};
            line(source.x-arm.x,source.y-arm.y,source.x+arm.x,source.y+arm.y,2.3f,Paper,alpha);
            const int last=mirror+10*((4*n-1-mirror)/10);
            sweep(mirror,.24f,.88f);sweep(last,.24f,.88f);
        }
        break;
    }
    default: break;
    }
    sweep(4*n,.15f,.73f);
}
