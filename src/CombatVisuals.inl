void Presentation::Impl::exhaustWake(int nozzle,float gain,float lifetime) {
    for(int side:{-1,1}) {
        auto last=InterceptorWake::point(wakeHistory.last,side,0.f);
        for(int i=0;i<wakeHistory.count;++i) {
            const auto& sample=wakeHistory.samples[i];
            const float age=wakeHistory.last.time-sample.time;
            if(age>=lifetime) break;
            if(age<.001f) continue;
            const float k=1.f-age/lifetime;
            const Vec2 p=InterceptorWake::point(sample,side,age);
            line(last.x,last.y,p.x,p.y,1.f+6.f*k,nozzle,.23f*gain*k);
            line(last.x,last.y,p.x,p.y,.6f+1.6f*k,nozzle,.8f*gain*k);
            last=p;
        }
    }
}

// Keep the breakup pose and the live hull on exactly the same sprite and pivot.
Presentation::Impl::FormationArt Presentation::Impl::formationArt(EnemyKind kind,float age,int variant) {
    if(kind==EnemyKind::Warden) return {BlockadeWarden,art::Lancer,67.f,.045f*std::sin(age*1.35f+variant*.7f)};
    if(kind==EnemyKind::Scout) return {ScoutArt,art::Scout,43.f,.135f*std::sin(age*2.7f+variant*.81f)};
    const float bank=.07f*std::sin(age*1.5f+variant*.81f);
    if(kind==EnemyKind::Relay) return {RelayArt,art::Relay,63.f,bank};
    return {LancerArt,art::Lancer,53.f,bank};
}

void Presentation::Impl::formationJets(const Enemy& e,const FormationArt& hull) {
    const auto [sprite,fallback,span,angle]=hull;
    const float x=e.pos.x,y=e.pos.y;
    shape(art::Halo,x+2.f,y+span*.17f,span*1.33f,span*1.15f,Ink,.48f);
    fitArt(sprite,fallback,x+2.f,y+span*.12f,span,span,.45f,angle,1,Ink);
    if(e.kind==EnemyKind::Relay) return; // This craft has a single recessed hub.
    // Anchor the plume to the two painted engine bells in the banked sprite.
    const bool scout=e.kind==EnemyKind::Scout, heavy=e.kind==EnemyKind::Warden;
    const float dx=span*(scout?.136f:heavy?.153f:.056f);
    const float dy=span*(scout?-.418f:heavy?-.316f:-.453f);
    const float cs=std::cos(angle),sn=std::sin(angle);
    const float speed=std::clamp(e.flightVelocity.y/168.f,0.f,1.f);
    const int ink=scout?0x52efee:heavy?Red:0xff985e;
    for(int side:{-1,1}) {
        const float px=x+side*dx*cs-dy*sn,py=y+side*dx*sn+dy*cs;
        const float len=span*(.16f+.17f*speed+.058f*wave(e.age*31.f+e.variant+side*.6f));
        shape(art::Halo,px,py,span*.28f,2.3f*len,ink,.51f,angle);
        shape(art::Jet,px+len*.36f*sn,py-len*.36f*cs,scout?7.f:5.3f,len,ink,.87f,angle+Pi);
        shape(art::Jet,px+len*.13f*sn,py-len*.13f*cs,3.6f,len*.44f,Ice,.96f,angle+Pi);
    }
}

void Presentation::Impl::breakHull(const FlightEffect& e) {
    const auto& loss=*e.hullBreak;
    const auto [sprite,fallback,span,angle]=formationArt(e.target,loss.age,loss.variant);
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
    Image wing=artImages[sprite];
    if(!wing.texture.IsValid()) wing=tile(fallback);
    const auto sheet=wing.area;
    const int w=sheet.right-sheet.left,h=sheet.bottom-sheet.top;
    const float scale=span/std::max(w,h);
    const int panel=w/3;
    for(int side:{-1,1}) {
        wing.area.left=side<0 ? sheet.left : sheet.right-panel;
        wing.area.right=wing.area.left+panel;
        const float reach=side*((w-panel)*.5f*scale+.40f*span*spread);
        const float px=x+reach*std::cos(angle);
        const float py=y+reach*std::sin(angle)+span*spread*(.14f*side-.12f);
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
    // Six pieces of the broken shield peel away in opposed pairs.
    for(int i=0;i<6;++i) {
        const float turn=i%2 ? 1.f : -1.f;
        const float a=i*(Pi/3.f)+turn*.14f*spread;
        const float r=mid*(32.f+(i%2 ? 101.f : 69.f)*spread);
        const float sweep=(1.f-.65f*spread)*.86f;
        arc(x,y,r,r*.73f,a-sweep*.5f,sweep,2.4f,accent,.85f*fade);
        arc(x,y,r+4.f,r*.73f+3.f,a-sweep*.5f,sweep*.60f,1.1f,Paper,.86f*fade);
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
