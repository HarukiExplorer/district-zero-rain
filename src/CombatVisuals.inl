void Presentation::Impl::exhaustWake(Pilot pilot,int nozzle,float gain,float lifetime) {
    for(int side:{-1,1}) {
        auto last=InterceptorWake::point(wakeHistory.last,side,0.f,pilot);
        for(int i=0;i<wakeHistory.count;++i) {
            const auto& sample=wakeHistory.samples[i];
            const float age=wakeHistory.last.time-sample.time;
            if(age>=lifetime) break;
            if(age<.001f) continue;
            const float k=1.f-age/lifetime;
            const Vec2 p=InterceptorWake::point(sample,side,age,pilot);
            line(last.x,last.y,p.x,p.y,1.f+6.f*k,nozzle,.23f*gain*k);
            line(last.x,last.y,p.x,p.y,.6f+1.6f*k,nozzle,.8f*gain*k);
            last=p;
        }
    }
}

// Keep the breakup pose and the live hull on exactly the same sprite and pivot.
Presentation::Impl::FormationArt Presentation::Impl::formationArt(EnemyKind kind,float bank,int sector) {
    if(kind==EnemyKind::Warden) {
        const auto hull=artwork(BlockadeWarden);
        return {hull.texture.IsValid()?hull:tile(art::Lancer),67.f,bank,0,{.153f,-.316f}};
    }
    if(kind!=EnemyKind::Relay) {
        // The tips and tails differ in length. Pivot at the central glass,
        // not halfway between them. The jets share that same moving pivot.
        struct Mount { int x,portY,bellX,bellY; };
        constexpr std::array<Mount,ExtraSector> scouts{{
            {260,284,62,48}, {768,289,59,77}, {1275,291,60,47},
            {259,748,60,548}, {768,746,57,550}, {1275,750,65,552}
        }};
        constexpr std::array<Mount,ExtraSector> lancers{{
            {262,213,30,42}, {768,257,30,42}, {1273,294,29,41},
            {262,719,30,554}, {767,718,29,549}, {1273,738,29,549}
        }};
        const bool scout=kind==EnemyKind::Scout;
        auto cell=artwork(scout?ScoutArt:LancerArt);
        const float span=scout?43.f:53.f;
        if(!cell.texture.IsValid())
            return {tile(scout?art::Scout:art::Lancer),span,bank,0,{.12f,-.37f}};
        const auto [x,port,dx,top]=(scout?scouts:lancers)[sector-1];
        constexpr int r=240;
        const int y=sector<=3?258:770;
        cell.area={x-r,y-r,x+r,y+r};
        constexpr float uv=1.f/(2*r);
        return {cell,span,bank,(y-port)*uv,{dx*uv,(top-port)*uv}};
    }

    auto cell=artwork(RelayArt);
    if(!cell.texture.IsValid()) return {tile(art::Relay),61.f,bank};
    // These pivots are the centres of the six painted shutters. Keeping
    // each crop square makes the silhouette turn about the true emitter.
    struct RelayLens { int x,y,radius; };
    constexpr std::array<RelayLens,ExtraSector> lenses{{
        {272,240,237}, {769,241,230}, {1257,249,243},
        {272,728,234}, {769,727,250}, {1258,726,234}
    }};
    const auto [x,y,r]=lenses[sector-1];
    cell.area={x-r,y-r,x+r,y+r};
    return {cell,61.f,bank};
}

void Presentation::Impl::drawFormation(const FormationArt& craft,float x,float y,int ink,float alpha) {
    const auto& rect=craft.cell.area;
    const int w=rect.right-rect.left,h=rect.bottom-rect.top;
    const float scale=craft.span/std::max(w,h);
    const Vec2 p=craft.centre(x,y);
    image(craft.cell,p.x,p.y,scale*w,scale*h,ink,alpha,craft.bank);
}

void Presentation::Impl::formationJets(const Enemy& e,const FormationArt& hull) {
    const float span=hull.span,angle=hull.bank;
    const float x=e.pos.x,y=e.pos.y;
    shape(art::Halo,x+2.f,y+span*.17f,span*1.33f,span*1.15f,Ink,.48f);
    drawFormation(hull,x+2.f,y+span*.12f,Ink,.45f);
    if(e.kind==EnemyKind::Relay) return; // This craft has a single recessed hub.
    // Anchor the plume to the two painted engine bells in the banked sprite.
    const bool scout=e.kind==EnemyKind::Scout, heavy=e.kind==EnemyKind::Warden;
    const float dx=span*hull.jet.x,dy=span*hull.jet.y;
    const float cs=std::cos(angle),sn=std::sin(angle);
    const float speed=std::clamp(e.flightVelocity.y/168.f,0.f,1.f);
    const int ink=scout?0x52efee:heavy?Red:0xff985e;
    for(int side:{-1,1}) {
        const float px=x+side*dx*cs-dy*sn,py=y+side*dx*sn+dy*cs;
        const float steer=std::clamp(angle*.76f*side,-.19f,.19f);
        const float len=span*(.16f+.17f*speed+.058f*wave(e.age*31.f+e.variant+side*.6f))*(1.f+steer);
        shape(art::Halo,px,py,span*.28f,2.3f*len,ink,.51f,angle);
        shape(art::Jet,px+len*.36f*sn,py-len*.36f*cs,scout?7.f:5.3f,len,ink,.87f,angle+Pi);
        shape(art::Jet,px+len*.13f*sn,py-len*.13f*cs,3.6f,len*.44f,Ice,.96f,angle+Pi);
    }
}

// Print the same dies at full size on both wings and on the panels
// that peel away when the bank is cut. All marks turn with the hull.
void Presentation::Impl::relayStamp(std::uint32_t id,float x,float y,float scale,float bank,float alpha) {
    const auto& mark=art::stamps[art::bandIndex(id)];
    const float a=scale*std::cos(bank),b=scale*std::sin(bank);
    for(int i=0;i<mark.count;++i) {
        const auto [u,v,s,t]=mark.strokes[i];
        line(x+a*u-b*v,y+b*u+a*v,x+a*s-b*t,y+b*s+a*t,2*scale*mark.radius,mark.trim,alpha);
    }
}

// The three lower contacts each represent four cancellable rounds.
// A separate pair of shutters counts down the graze, even if the last
// addressed round has left the screen and only the supply is at stake.
void Presentation::Impl::relayMeter(const Enemy& e,int contacts,float glow) {
    const auto& pass=e.relayWindow;
    if(!contacts && !pass.lit()) return;
    const auto [x,y]=e.pos;
    const int support=art::relayTrim(e.relayId);
    const int ink=pass.lit()?Gold:support;
    constexpr float span=1.32f;
    constexpr int steps=3;
    for(int i=0;i<steps;++i) {
        const float start=Pi*.5f+(.5f*span)-span*i/steps;
        const float amount=std::clamp(contacts*(float(steps)/RelayWindow::MaxContacts)-i,0.f,1.f);
        arc(x,y,32,32,start,.054f-span/steps,4.1f,Ink,.89f);
        arc(x,y,32,32,start,.054f-span/steps,1.85f,Ice,.36f);
        if(amount>0.f) arc(x,y,32,32,start,(.054f-span/steps)*amount,2.4f,ink,1.f);
    }
    if(!pass.lit()) return;
    const float t=pass.left/GrazeWindow,charge=1.f-ease((1.f-t)*6.f);
    const float rim=32.f+7.f*charge;
    for(int side:{-1,1}) {
        const float start=side<0?Pi:0.f;
        arc(x,y,rim,rim,start-side*.36f,-side*1.10f,4.6f,Ink,.92f);
        arc(x,y,rim,rim,start-side*.36f,-side*1.10f*t,2.6f,Gold,1.f);
        const float px=x+side*(rim+3.f);
        for(int j:{-1,1}) {
            line(px,y,px+side*5.f,y+5.f*j,3.6f,Ink,.8f);
            line(px,y,px+side*5.f,y+5.f*j,1.8f,Gold,1.f);
        }
    }
    shape(art::Halo,x,y,rim*1.95f,rim*1.8f,Gold,.5f*charge*glow);
    shape(art::Ring,x,y,20,20,Gold,.94f);
}

// Both ends light on contact. The two fine traces braid towards the
// receiver and collapse into its aperture over the following few frames.
// These never replace the hostile core at the contact point.
void Presentation::Impl::relayArc(const FlightEffect& e,float glow) {
    const auto [x,y]=e.position;
    const float dx=e.echoTarget.x-x,dy=e.echoTarget.y-y;
    const float length=std::max(1.f,std::hypot(dx,dy));
    const float u=e.age/e.duration;
    const float fall=1.f-ease(u);
    const float wavefront=1.f-(1.f-u)*(1.f-u);
    const int ink=art::relayTrim(e.relayId);
    const float scale=std::min(.056f,10.f/length)*fall;
    const int steps=std::clamp(int(length/12.f),9,54);
    Vec2 previous[2]={{x,y},{x,y}};
    for(int i=1;i<=steps;++i) {
        const float t=float(i)/steps;
        const float spark=1.f-ease(std::abs(t-wavefront)*5.f);
        const float curve=scale*std::sin(Pi*t)*std::sin(2.f*Pi*(t-u*.38f));
        const float strength=(.54f+.46f*spark)*fall;
        for(int j=0;j<2;++j) {
            const float offset=(j ? -1.f : 1.f)*curve;
            const float tx=x+t*dx+dy*offset,ty=y+t*dy-dx*offset;
            const auto p=previous[j];
            line(p.x,p.y,tx,ty,1.1f+1.3f*spark,j?ink:Paper,strength);
            previous[j]={tx,ty};
        }
    }
    const float r=11.f+15.f*u;
    for(int s:{-1,1}) arc(x,y,r,r,s*Pi*.5f-.63f,1.26f,1.7f,ink,fall);
    shape(art::Halo,e.echoTarget.x,e.echoTarget.y,68,40,Gold,fall*.78f*glow);
    shape(art::Needle,e.echoTarget.x,e.echoTarget.y,43,2.6f,Paper,fall);
}

// A pair of small indicators closes on the painted hull. Only the real
// ports light up on the last beat. All of this stays below the live rounds.
void Presentation::Impl::patrolLights(Vec2 mount,const PatrolLamps& banks,std::uint32_t relay,
                                       int sector,float charge,float flash) {
    const auto ink=[&](const auto& bank) {
        return relay ? art::relayRoundInk(bank.kind,relay) : bulletInk(bank.kind,sector);
    };
    const float gain=std::max(charge,flash);
    if(gain<=.01f || !banks.primary.count) return;
    const bool paired=banks.echo.count>0;
    const auto [x,y]=mount;
    const float span=std::max(std::abs(banks.primary.halfSpan),std::abs(banks.echo.halfSpan));
    if(span>0.f) line(x-span-1,y,x+span+1,y,4.6f,Ink,gain*.74f);
    const auto row=[&](const PatrolLamps::Bank& bank,int side) {
        const float half=std::abs(bank.halfSpan);
        const int hue=ink(bank);
        const float axis=paired?float(side):0.f;
        if(half>0.f) {
            line(x-half,y+axis,x+half,y+axis,1.6f,hue,gain*.77f);
            // The slots stay horizontal as the airframe banks: this is
            // the exact horizontal chord used by the outgoing rays.
            const float ready=.32f+.68f*gain;
            for(int i=0;i<bank.lamps();++i) {
                const float px=x+bank.offset(i);
                const float reach=side*(1.5f+2.4f*gain);
                line(px,y,px,y+reach,1.f,hue,ready);
            }
        }
        if(charge>0.f) {
            const float radius=half+4.f+7.f*(1.f-charge);
            for(int s:{-1,1}) {
                const float tip=x+radius*s;
                line(tip+s*2.7f,y+4.3f*side,tip,y,1.6f,Ink,.87f);
                line(tip+s*2.7f,y+4.3f*side,tip,y,1.f,hue,.48f+.52f*charge);
            }
        }
        shape(art::Halo,x,y+axis,half*2.f+13.f+13.f*gain,13.f+10.f*gain,hue,.56f*gain);
        shape(art::Needle,x,y+axis,half*2.f+4.f+10.f*gain,2.1f,hue,.96f*gain);
    };
    row(banks.primary,1);
    if(paired) row(banks.echo,-1);
    if(flash>0.f) {
        shape(art::Needle,x,y,2.f*span+18.f*flash,1.8f,Paper,flash);
    }
}

void Presentation::Impl::interceptMark(float x,float y,int points,float space,float height,float opacity) {
    const bool early=points==400;
    const int accent=early ? Gold : Teal;
    for(float side:{-1.f,1.f}) for(int i=0;i<(early?2:1);++i) {
        const float outer=x+side*(space+i*height*1.25f);
        const float inner=outer-side*height*.74f;
        for(float half:{-1.f,1.f}) {
            line(inner,y+half*height,outer,y,3.2f,Ink,.75f*opacity);
            line(inner,y+half*height,outer,y,1.6f,accent,opacity);
        }
    }
}

void Presentation::Impl::breakDrone(const FlightEffect& e,int sector,float glow) {
    constexpr float bodyTime=.42f;
    if(e.age>=bodyTime) return;
    const auto& craft=*e.droneBreak;
    const int trim=e.value==400 ? Gold : e.value==200 ? Teal :
                   (craft.midboss ? midbossFor(sector).accent : bossFor(sector).accent);
    const float u=e.age/bodyTime;
    const float fade=1.f-ease((u-.23f)/.77f);
    const float shock=1.f-ease(u/.39f);
    const float heat=1.f-ease(u/.76f);
    const float cast=1.f-std::exp(-4.1f*u);
    const float span=craft.span;
    // The drifting metal follows the old bearing. The hot seam and score
    // wings stay at the intercept so they never look like another sortie.
    const float x=e.position.x,y=e.position.y;
    const float speed=std::hypot(craft.velocity.x,craft.velocity.y);
    const float drag=-std::expm1(-13.f*e.age)/13.f*std::min(1.f,320.f/std::max(speed,1.f));
    const float cx=x+craft.velocity.x*drag,cy=y+craft.velocity.y*drag+span*.41f*u*u;
    const float a=craft.heading;
    const float dx=std::cos(a),dy=std::sin(a);
    shape(art::Vapour,cx,cy,span*(.44f+cast),span*.85f,Ink,.68f*fade,a);
    Image piece=droneArt(sector,craft.midboss);
    const auto sheet=piece.area;
    const int width=sheet.right-sheet.left,half=width/2;
    for(float side:{-1.f,1.f}) {
        // At zero separation both halves reconstruct the intact atlas cell.
        piece.area.left=side<0.f ? sheet.left : sheet.left+half;
        piece.area.right=side<0.f ? sheet.left+half : sheet.right;
        const float s=side*span*(.25f+.32f*cast);
        const float px=cx+dx*s,py=cy+dy*s+.09f*span*cast*side;
        const float roll=a+side*(cast*.77f+u*2.4f);
        const float pitch=.18f+.82f*std::abs(std::cos(u*(5.8f+.64f*side)));
        const float scale=span*(1.f-.70f*ease(u));
        image(piece,px,py,scale*.5f*pitch,scale,art::mixRgb(0xffffff,0x39445a,ease(2.f*u)),fade,roll);
        shape(art::Vapour,px-side*dx*5.f,py-side*dy*5.f,span*.38f,span*.25f,trim,.84f*heat,roll);
        // A pair of fading shear lines replaces the radial burst in the shot layer.
        const float reach=span*(.09f+.46f*cast)*side;
        line(x+dy*reach*.30f,y-dx*reach*.30f,x+dy*reach,y-dx*reach,2.f,trim,heat);
    }
    shape(art::Halo,x,y,span*1.38f,span*.94f,trim,.82f*heat*glow,a);
    shape(art::Halo,x,y,span*.92f,span*.29f,Paper,shock*glow,a);
    shape(art::Needle,x,y,span*.94f*shock,3.f,Paper,shock,a);
    if(e.value>0) interceptMark(x,y,e.value,span*(.33f+.39f*cast),5.5f,ease(u/.16f)*fade);
}

void Presentation::Impl::breakHull(const FlightEffect& e,int sector) {
    const auto& loss=*e.hullBreak;
    const auto craft=formationArt(e.target,loss.bank,sector);
    const float span=craft.span,angle=craft.bank;
    const float u=e.age/e.duration;
    const float fade=1.f-ease((u-.24f)/.76f);
    const float drag=-std::expm1(-5.f*e.age)/5.f;
    const float x=e.position.x+loss.velocity.x*drag;
    const float y=e.position.y+loss.velocity.y*drag+span*.50f*u*u;
    const float spread=1.f-std::exp(-4.7f*u);
    const float heat=1.f-ease(u/.60f);
    const float flash=1.f-ease(u/.31f);
    const float twist=float(e.seed%11)*.57f;
    const float haze=span*(.56f+.98f*spread);
    shape(art::Vapour,x,y+3.f,haze,haze*.83f,0x101624,.67f*fade,twist+.6f*u);

    // The two outboard sections retain the hull's momentum. Each tumbles
    // about its own centre, rapidly recedes and darkens before it disappears.
    const Vec2 centre=craft.centre(x,y);
    Image wing=craft.cell;
    const auto sheet=wing.area;
    const int w=sheet.right-sheet.left,h=sheet.bottom-sheet.top;
    const float scale=span/std::max(w,h);
    const int panel=w/3;
    for(int side:{-1,1}) {
        wing.area.left=side<0 ? sheet.left : sheet.right-panel;
        wing.area.right=wing.area.left+panel;
        const float reach=side*((w-panel)*.5f*scale+.40f*span*spread);
        const float px=centre.x+reach*std::cos(angle);
        const float py=centre.y+reach*std::sin(angle)+span*spread*(.14f*side-.12f);
        const float roll=angle+side*spread*(side<0 ? 1.24f : 1.75f)+side*u*1.5f;
        const float fall=scale*(1.f-.58f*ease(u));
        const float pitch=.14f+.86f*std::abs(std::cos(u*(4.9f+.54f*side)));
        image(wing,px,py,panel*fall*pitch,h*fall,art::mixRgb(0xffffff,0x485565,ease(u*1.7f)),fade,roll);
        shape(art::Vapour,px-side*5.f,py,span*.49f,span*.33f,0xf26e32,.71f*heat,roll);
    }
    // Light rolls out from a white fracture into copper and smoke. Sparks
    // are thin, decelerating streaks, never bright detached round cores.
    const float size=span*(.22f+.69f*spread);
    shape(art::Halo,x,y,span*1.75f,span*1.37f,0xfa5428,.68f*heat);
    shape(art::Vapour,x,y,size,size*.95f,0xfd752e,heat,twist-u);
    shape(art::Vapour,x,y,size*.68f,size*.55f,0xffdfa0,heat,twist+u);
    shape(art::Halo,x,y,span,span*.8f,Paper,flash);
    shape(art::Halo,x,y,span*(1.6f+spread),6.f,0xffeaca,flash,angle);
    for(int i=0;i<8 && u<.65f;++i) {
        const float theta=angle+twist+i*(Pi*.25f);
        const float radius=span*(.09f+spread*(i%2 ? .68f : .48f));
        const float dx=std::cos(theta),dy=std::sin(theta);
        const float tip=radius+span*.22f*heat;
        line(x+dx*radius,y+dy*radius,x+dx*tip,y+dy*tip,1.25f,i%2 ? Gold : Paper,heat);
    }
}

// A technique opens the two locks at the sides of the reactor. A
// yielding pilot leaves a flattened pressure wake. Both sit behind
// the hull so a live gun or a warning remains legible above them.
void Presentation::Impl::releaseLock(const FlightEffect& e,int sector,float glow) {
    const bool yielding=e.type==EventKind::MidbossDown;
    const float x=e.position.x,y=e.position.y;
    const float t=e.age,u=t/e.duration,fade=1.f-ease(u);
    const bool mid=yielding || e.target==EnemyKind::Midboss;
    const int accent=mid ? midbossFor(sector).accent : bossFor(sector).accent;
    if(yielding) {
        const float span=40.f+121.f*ease(t/.47f);
        shape(art::Pressure,x,y,span,span*.58f,accent,.86f*glow*fade);
        shape(art::Diffraction,x,y,span*1.45f,28.f,Ice,glow*(1.f-ease(t/.21f)));
        return;
    }
    const float peel=1.f-std::exp(-8.f*t);
    const float radius=(mid?31.f:44.f)*(1.f+.69f*peel);
    const float tilt=.27f*ease(u);
    for(int side:{-1,1}) {
        const float ang=(side<0 ? Pi : 0.f)+tilt;
        const float px=x+radius*std::cos(ang),py=y+radius*std::sin(ang);
        shape(art::GlassLeaf,px,py,13.f+11.f*peel,radius,accent,.95f*fade,ang);
        const float shine=glow*fade*std::sin(Pi*peel);
        shape(art::Diffraction,px,py,105.f,47.f,Paper,shine,ang+.5f*Pi);
        arc(x,y,radius+7.f,radius+7.f,ang-.41f,.82f,1.6f,Ice,fade*(.53f+.40f*glow));
    }
    shape(art::Halo,x,y,radius*3.3f,radius*2.3f,accent,.78f*glow*fade);
}

void Presentation::Impl::phaseBurst(const FlightEffect& e,int accent) {
    const float x=e.position.x,y=e.position.y,t=e.age;
    // The first pressure front reaches each cancelled bullet on the exact
    // frame the bullet starts dissolving. No opaque disk over the hull.
    const float radius=t*WaveSpeed;
    const float pressure=1.f-ease(t/.36f);
    if(pressure>0.f) {
        const float diameter=radius*2.f/art::RimRadius;
        shape(art::Ring,x,y,diameter,diameter,accent,.13f*pressure);
        shape(art::Rim,x,y,diameter,diameter,Ice,.67f*pressure);
    }
    const float mid=e.target==EnemyKind::Midboss ? .78f : 1.f;
    const float spread=1.f-std::exp(-5.4f*t);
    const float light=1.f-ease(t/.37f);
    const float fade=1.f-ease((t-.16f)/.74f);
    const float width=mid*(75.f+248.f*spread);
    shape(art::Halo,x,y,width,width*.55f,accent,.59f*light);
    shape(art::Halo,x,y,width*1.7f,18.f,accent,.8f*light);
    shape(art::Halo,x,y,width*1.25f,5.f,Paper,light);
    shape(art::Halo,x,y,68.f*mid,78.f*mid,Paper,.85f*(1.f-ease(t/.18f)));
    // The six leaves start on the real seams, in three opposed pairs.
    // Successive pairs clear at slightly different radii. As a plate
    // turns, its broad side narrows to a single specular edge.
    const float seat=e.target==EnemyKind::Midboss ? 31.f : 44.f;
    for(int i=0;i<6;++i) {
        const int pair=i%3;
        const float sign=pair==1 ? -1.f : 1.f;
        const float drift=spread*sign*(.22f+.045f*pair);
        const float a=i*(Pi/3.f)+drift;
        const float r=seat+mid*(61.f+pair*19.f)*spread;
        const float face=std::abs(std::cos(spread*(3.24f+.39f*pair)));
        const float w=(5.f+13.f*face)*mid;
        const float h=seat*(1.12f-.32f*spread);
        const float px=x+r*std::cos(a),py=y+r*std::sin(a)*(1.f-.26f*spread);
        const float tilt=a+sign*(.08f*spread+1.24f*ease((t-.1f)/.72f));
        shape(art::GlassLeaf,px,py,w,h,accent,.95f*fade,tilt);
        shape(art::Diffraction,px,py,h*1.6f,21.f,Ice,fade*(1.f-face),tilt+Pi*.5f);
        const float sweep=(1.f-.80f*spread)*.90f;
        arc(x,y,r+5.f,(r+5.f)*(1.f-.26f*spread),a-sweep*.5f,sweep,1.5f,Paper,.80f*fade);
    }
}

// Six plates match the six pieces that peel away on a broken bar. The
// inner glass stays at the real contact radius. The outer rim drains in
// opposed pairs over the last second and disappears on the first live tick.
void Presentation::Impl::guardianGlass(const Enemy& hull,float left,float glow) {
    const float x=hull.pos.x,y=hull.pos.y,r=hull.radius+3.f;
    const float status=std::min(1.f,left);
    const float light=.33f+.67f*glow;
    const auto diameter=[](float radius) {
        return 2.f*radius*(art::Cell-2.f)/(art::Cell*art::ShieldRadius);
    };
    shape(art::ShieldGlass,x,y,diameter(r),diameter(r),0xffffff);
    for(int i=0;i<6;++i) {
        const float open=std::clamp(status*3.f-float(i%3),0.f,1.f);
        if(open<=0.f) continue;
        const float size=diameter(r+3.2f+1.2f*open);
        shape(art::ShieldLip,x,y,size,size,Paper,.89f*open,i*(Pi/3.f));
    }
    for(const auto& e:effects) {
        if(e.type!=EventKind::ShieldDeflect || e.target!=hull.kind) continue;
        const float t=ease(e.age/e.duration),fade=1.f-t;
        const float angle=e.contactAngle;
        // The split follows a moving hull. It never becomes a free-flying
        // spark that could be mistaken for a hostile shot.
        const float cx=x+r*std::cos(angle),cy=y+r*std::sin(angle);
        shape(art::Halo,cx,cy,36.f,18.f,ArcBlue,fade*.86f*glow,angle+.5f*Pi);
        for(int side:{-1,1}) {
            const float head=angle+side*(.12f+.86f*t);
            const float tail=-side*(.10f+.21f*std::sin(Pi*t));
            arc(x,y,r,r,head,tail,6.f,ArcBlue,.54f*fade*light);
            arc(x,y,r,r,head,tail,2.8f,Paper,fade);
            arc(x,y,r+5.f,r+5.f,head,tail*.66f,1.8f,Paper,.86f*fade);
        }
    }
}

void Presentation::Impl::shotImpact(const FlightEffect& e,int ink,float glow) {
    const float x=e.position.x,y=e.position.y;
    const float u=std::clamp(e.age/e.duration,0.f,1.f),fade=1.f-u;
    const bool plated=e.target==EnemyKind::Boss || e.target==EnemyKind::Midboss;
    const float a=e.contactAngle,dx=std::cos(a),dy=std::sin(a);
    const float span=plated?1.f:.73f;
    shape(art::Halo,x,y,span*(29.f*fade+7.f),span*(20.f*fade+7.f),ink,.67f*glow*fade,a+Pi*.5f);
    shape(art::Needle,x,y,span*(18.f*fade+3.f),2.6f,Paper,fade,a+Pi*.5f);
    // A short cut travels into the struck hull. The two filings turn away
    // from its surface, including when a seeker arrives from the side.
    const float offset=span*(1.f+u*9.f);
    const float end=offset+span*fade*12.f;
    line(x-dx*offset,y-dy*offset,x-dx*end,y-dy*end,1.9f,Paper,fade);
    for(int side:{-1,1}) {
        const float theta=a+side*(1.28f+.22f*u);
        const float tx=std::cos(theta),ty=std::sin(theta);
        const float tip=span*(3.f+17.f*(1.f-fade*fade));
        const float tail=tip-span*(1.6f+6.f*fade);
        line(x+tx*tail,y+ty*tail,x+tx*tip,y+ty*tip,1.6f,ink,fade);
        if(plated)
            line(x+tx*tail-dx*2.f,y+ty*tail-dy*2.f,x+tx*tip-dx*4.f,y+ty*tip-dy*4.f,
                 1.1f,Paper,.81f*fade);
    }
}
