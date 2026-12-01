// Normalized cuts follow each airframe's shoulders, pods and lower armor.
// The four bands reassemble the original sprite, including its transparent edges.
namespace {
struct WreckRig {
    std::array<float,4> seam;
    float portX,portY,spread,lift,spin;
};
constexpr std::array<WreckRig,FinalSector> wreckRigs{{
    {{{.36f,.34f,.345f,.37f}},.30f,.03f,36.f, 32.f,.54f}, // barrier shutters
    {{{.30f,.325f,.285f,.25f}},.33f,.01f,86.f,-38.f,1.16f}, // swept wings
    {{{.39f,.335f,.335f,.38f}},.32f,-.04f,46.f,-20.f,1.40f}, // aerial dishes
    {{{.31f,.345f,.35f,.32f}},.27f,.07f,38.f,18.f,.63f}, // pump housings
    {{{.375f,.348f,.375f,.415f}},.31f,-.065f,73.f,-26.f,.91f} // crown feathers
}};
}

void Presentation::Impl::rupturePlume(int sector,Vec2 p,int side,float t) {
    if(t<=0.f || t>=1.06f) return;
    const int ink=bossFor(sector).accent;
    const float u=ease(t/1.06f), fade=1.f-u;
    const float ignite=ease(t/.04f)*fade;
    const float flare=ignite*(1.f-ease(t/.25f));
    shape(art::Halo,p.x,p.y,29+54*u,25+36*u,ink,ignite*.77f);
    shape(art::Halo,p.x,p.y,24,20,Paper,flare);
    switch(sector) {
    case 1: // An armored barrier fires its pins; hot slivers fall with the shutter.
        for(int k=0;k<9;++k) {
            const float age=std::max(0.f,t-(k%3)*.058f);
            const float dx=side*(20.f+(k%5)*13.f);
            const float x=p.x+dx*age, y=p.y+(k-4)*2.8f-(42.f-k*7.f)*age+99.f*age*age;
            line(x,y,x-side*(4.f+5.f*fade),y+2.f-32.f*age*fade,2.f,Gold,ignite);
            shape(art::Gem,x,y,3.4f,2.2f,Paper,ignite,age*k);
        }
        break;
    case 2: // Slipstreams peel from the feather tips along two swept-back ribbons.
        for(int ribbon=0;ribbon<3;++ribbon) {
            Vec2 prev=p;
            for(int k=1;k<=6;++k) {
                const float a=k/6.f;
                const Vec2 tip{p.x+side*(83.f+21.f*ribbon)*a*(.15f+u),
                               p.y+a*(ribbon*8.f-31.f)-36.f*std::sin(a*2.3f)*u+44.f*a*a*u};
                line(prev.x,prev.y,tip.x,tip.y,(1.f-a)*2.3f+1.f,ribbon==1?Paper:ink,ignite*(1.f-a*.75f));
                prev=tip;
            }
        }
        break;
    case 3: // The broken transducer returns three widening, interrupted echoes.
        for(int k=0;k<3;++k) {
            const float age=t-k*.13f;
            if(age<0.f) continue;
            const float radius=8.f+82.f*age;
            arc(p.x+side*15.f*age,p.y,radius,radius*.72f,(side>0?-.92f:Pi-.92f)+.21f*k,
                1.84f,2.6f-k*.42f,k==1?Paper:ink,ignite*(1.f-ease(age/.9f)));
        }
        break;
    case 4: // Strands leave a ruptured pump under pressure, then fall into rain.
        for(int k=0;k<7;++k) {
            Vec2 prev=p;
            for(int j=1;j<=4;++j) {
                const float a=j*.25f;
                const float travel=a*(.12f+.88f*ease(t/.67f));
                const Vec2 tip{p.x+side*(48.f+k*9.f)*travel,
                               p.y-(58.f-k*5.f)*travel+(73.f+k*2.f)*travel*travel+u*a*19.f};
                line(prev.x,prev.y,tip.x,tip.y,2.8f-a*1.8f,k%3?ink:Paper,ignite*(.95f-a*.39f));
                prev=tip;
            }
            shape(art::Needle,prev.x+side*7.f*t,prev.y+10.f*t,2.5f,7.f,Ice,ignite,-side*.57f);
        }
        break;
    default: // The crown sheds splinters along the ribs of a stained-glass fan.
        for(int k=0;k<8;++k) {
            const float a=-.96f+.225f*k, radius=(27.f+(k%3)*19.f)*(.22f+u*1.7f);
            const float dx=side*std::cos(a),dy=std::sin(a);
            const float x=p.x+radius*dx,y=p.y+radius*dy+8.f*u*u;
            line(x,y,x-dx*18.f*fade,y-dy*18.f*fade,1.6f,ink,ignite);
            shape(art::Gem,x,y,3.f+4.f*fade,9.f+8.f*fade,k%3?ink:Paper,ignite,a*side+u);
        }
        break;
    }
}

void Presentation::Impl::wreckBurst(int sector,Vec2 p,float t) {
    constexpr float life=BossFinale-BossCoreBurstTime;
    if(t<0.f || t>=life) return;
    const int ink=bossFor(sector).accent;
    const int ember=art::mixRgb(ink,0xff9639,.47f);
    const float u=t/life, fade=1.f-ease(u);
    const float expansion=1.f-(1.f-u)*(1.f-u);
    const float hot=1.f-ease(t/.34f);
    const float reach=sector==FinalSector?145.f:111.f;
    const float radius=7.f+reach*expansion;
    // Several displaced lobes describe hot gas with a lit rim and a cooler interior.
    // They darken into the rain while the faster leading front is still moving.
    for(int k=0;k<7;++k) {
        const float a=k*2.39996f+sector*.83f;
        const float puff=22.f+(.15f+.85f*expansion)*(30.f+8.f*(k%3));
        const float dx=std::cos(a),dy=std::sin(a);
        const float x=p.x+dx*(7.f+.29f*radius),y=p.y+dy*(6.f+.22f*radius)-u*u*9.f;
        shape(art::Halo,x,y,puff*1.27f,puff,ember,(.62f+.35f*hot)*fade);
        shape(art::Halo,x-dx*3,y-dy*2,puff*.64f,puff*.58f,0xffe4b0,hot*.92f);
        shape(art::Halo,x+dx*3,y-4,puff*.83f,puff*.70f,0x283442,ease(t/.39f)*fade*.78f);
    }
    shape(art::Halo,p.x,p.y,71.f+51.f*expansion,60.f+39.f*expansion,Paper,hot);
    shape(art::Needle,p.x,p.y,33.f+150.f*expansion,3.f+5.f*hot,Paper,hot);
    // Only the pressure front is continuous; its separated reflections have their own speed.
    const float flatten=sector==4?.48f:sector==1?.65f:.79f;
    shape(art::Rim,p.x,p.y,2.f*radius,2.f*radius*flatten,ink,fade*.72f);
    for(int i=0;i<3;++i) {
        const float a=sector*.67f+i*2.0944f;
        arc(p.x,p.y,radius*1.12f,radius*flatten*1.12f,a,.98f,1.1f+fade,Paper,fade*.68f);
    }
    // Incandescent chips leave narrow streaks; the larger tumbling fragments
    // keep travelling after their hot edges cool.
    const int count=sector==FinalSector?29:22;
    for(int k=0;k<count;++k) {
        const float a=k*2.39996f+sector*.62f;
        const float dx=std::cos(a),dy=std::sin(a);
        const float distance=(29.f+(k*41%99))*expansion;
        const float x=p.x+dx*distance,y=p.y+dy*distance*.80f+31.f*u*u;
        const float trail=(5.f+(k%4)*4.f)*fade;
        line(x-dx*trail,y-dy*trail*.8f,x,y,1.1f+(k%3)*.5f,k%3?ember:Paper,fade);
        if(k%3==0) {
            shape(art::Gem,x,y,3.f+4.f*fade,7.f+4.f*fade,Navy,fade,a+u*3);
            shape(art::Needle,x+1,y-1,2.f,5.f,ink,fade,a+u*3);
        }
    }
}

void Presentation::Impl::wreck(const Game& g) {
    if(g.finale<=0.f) return;
    const float t=BossFinale-g.finale, burst=t-BossCoreBurstTime;
    const auto& hit=g.wreckImpact;
    const auto& rig=wreckRigs[g.sector-1];
    const auto& guardian=bossFor(g.sector);
    const int ink=guardian.accent;
    const float struck=hit.contact.x<g.wreck.x?-1.f:1.f;
    const float recoil=ease(1.f-(hit.dischargeAge+t)/.23f);
    const float recoilAge=ease(t/.21f)*(1.f-ease((t-.21f)/.37f));
    const float fall=std::max(0.f,t-.30f);
    const Vec2 centre{g.wreck.x-struck*(3.8f*recoilAge+1.8f*fall),g.wreck.y-3.2f*recoilAge+4.5f*fall*fall};
    const Vec2 core{centre.x,centre.y-3.8f*recoil};
    const bool sentinel=g.sector==FinalSector;
    const Image hull=bossArtwork(EnemyKind::Boss,g.sector);
    const int sw=hull.area.right-hull.area.left,sh=hull.area.bottom-hull.area.top;
    const float hullW=sentinel?163.f:143.f+g.sector*5.f;
    const float scale=std::min(hullW/sw,(sentinel?115.f:hullW)/sh);
    const float w=sw*scale,h=sh*scale;
    const float bank=.025f*std::sin((hit.hullAge+cinematicRainTime)*1.1f)-struck*(.09f*recoilAge+.075f*ease(fall));
    const float live=1.f-ease((t-.035f)/.25f);
    if(live>0.f) {
        Enemy pose{};
        pose.kind=EnemyKind::Boss; pose.pos=centre; pose.age=hit.hullAge; pose.tideValve=hit.valve;
        const auto first=quads.size();
        enemyCraft(pose,g.sector,(guardian.phases-1)*3/guardian.phases,recoil);
        fadeSpritesFrom(first,live);
    }
    if(sentinel && live<1.f && t<1.72f) {
        // The orbital crown from the live sprite loses one quadrant at each
        // short circuit. Its illuminated rail keeps orbiting the failed mount.
        for(int k=0;k<4;++k) {
            const float age=std::max(0.f,t-.29f-k*.16f);
            const float side=k%3==0?1.f:-1.f;
            const float alpha=(1.f-live)*(1.f-ease(age/.92f));
            const float start=k*Pi*.5f+.014f+side*age*.64f;
            arc(centre.x+side*13.f*age,centre.y-23.f+age*age*32.f,
                105.f+age*10.f,12.f+age*6.f,start,Pi*.49f,2.1f,k>1?0xff9b78:Vermilion,alpha*(k>1?.64f:.32f));
        }
    }
    if(t<BossRuptureTime) {
        // Keep the original hull fully registered as the exhaust and live fittings go dark.
        image(hull,core.x,core.y,w,h*(1.f-.026f*recoil),0xdce2e9,1.f-live,bank);
    } else {
        // At each joint the upper module shears first and the lower plate hangs
        // for another instant. Rotate all texture bands belonging to a module
        // around one mounting point so no cracks appear inside a moving piece.
        constexpr std::array<float,5> rows{0.f,.34f,.52f,.68f,1.f};
        for(int i=-1;i<=1;++i) for(int section=0;section<(i==0?1:2);++section) {
            const float age=std::max(0.f,i==0?burst:
                t-BossRuptureTime-(i==struck?0.f:.44f)-section*.18f);
            const float tilt=bank+i*age*rig.spin*(section?-.63f:1.f);
            const Vec2 pivot{i*.31f*w,(section?.17f:-.13f)*h};
            const float dx=i*rig.spread*age*(section?.75f:1.f);
            const float dy=age*(rig.lift+(section?12.f:0.f)+age*32.f);
            const float alpha=1.f-ease(i==0?age/.17f:(age-.62f)/1.05f);
            if(alpha<=0.f) continue;
            const float cb=std::cos(bank),sb=std::sin(bank),ct=std::cos(tilt),st=std::sin(tilt);
            const Vec2 hinge{core.x+pivot.x*cb-pivot.y*sb+dx,core.y+pivot.x*sb+pivot.y*cb+dy};
            for(int row=0;row<4;++row) {
                if(i!=0 && (row>=2)!=bool(section)) continue;
                const int cut=static_cast<int>(sw*rig.seam[row]);
                const int left=i<0?0:i==0?cut:sw-cut, right=i<0?cut:i==0?sw-cut:sw;
                const int top=static_cast<int>(rows[row]*sh), bottom=static_cast<int>(rows[row+1]*sh);
                Image part=hull;
                part.area={hull.area.left+left,hull.area.top+top,hull.area.left+right,hull.area.top+bottom};
                const float x=(left+right-sw)*scale*.5f-pivot.x,y=(top+bottom-sh)*scale*.5f-pivot.y;
                image(part,hinge.x+x*ct-y*st,hinge.y+x*st+y*ct,(right-left)*scale,(bottom-top)*scale,
                      art::mixRgb(0xdce2e9,0x797c85,ease(age)),alpha,tilt);
            }
        }
    }
    const float trip=1.f-ease(t/.18f);
    shape(art::Halo,hit.contact.x,hit.contact.y,48.f,33.f,ink,trip*.83f);
    shape(art::Needle,hit.contact.x,hit.contact.y,38.f,2.8f,Paper,trip);
    for(int side:{-1,1}) {
        const Vec2 port{centre.x+side*rig.portX*w,centre.y+rig.portY*h};
        const float age=t-BossRuptureTime-(side==struck?0.f:.44f);
        rupturePlume(g.sector,port,side,age);
    }
    const float charge=ease((t-1.28f)/(BossCoreBurstTime-1.28f))*(1.f-ease(burst/.07f));
    if(charge>0.f) {
        // Light drains into the core along separate paths before its pressure breaks out.
        for(int k=0;k<7;++k) {
            const float a=k*2.39996f+g.sector*.42f, dx=std::cos(a),dy=std::sin(a);
            const float outer=10.f+(46.f+5.f*(k%3))*(1.f-charge);
            line(core.x+dx*outer,core.y+dy*outer*.72f,core.x+dx*outer*.57f,core.y+dy*outer*.41f,
                 1.1f,ink,charge*.87f);
        }
        shape(art::Halo,core.x,core.y,19.f+50.f*charge,16.f+38.f*charge,ink,charge*.90f);
        shape(art::Disc,core.x,core.y,4.f+7.f*charge,3.f+6.f*charge,Paper,charge);
    }
    wreckBurst(g.sector,core,burst);
}
