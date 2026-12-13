// Normalized cuts follow each airframe's shoulders, pods and lower armor.
// The four bands reassemble the original sprite, including its transparent edges.
namespace {
struct WreckRig {
    std::array<float,4> seam;
    float portX,portY,spread,lift,spin;
};
constexpr std::array<WreckRig,ExtraSector> wreckRigs{{
    {{{.36f,.34f,.345f,.37f}},.30f,.03f,36.f, 32.f,.54f}, // barrier shutters
    {{{.30f,.325f,.285f,.25f}},.33f,.01f,86.f,-38.f,1.16f}, // swept wings
    {{{.39f,.335f,.335f,.38f}},.32f,-.04f,46.f,-20.f,1.40f}, // aerial dishes
    {{{.31f,.345f,.35f,.32f}},.27f,.07f,38.f,18.f,.63f}, // pump housings
    {{{.375f,.348f,.375f,.415f}},.31f,-.065f,73.f,-26.f,.91f}, // crown feathers
    {{{.37f,.305f,.295f,.43f}},.255f,-.07f,82.f,-18.f,1.24f} // separated armillary mounts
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
    case ExtraSector: // Two brass arcs peel away from their broken gimbal.
        for(int ring=0;ring<2;++ring) {
            const float radius=8.f+ring*6.f+u*(39.f+9.f*ring);
            arc(p.x+side*u*12.f,p.y-u*(10.f+6.f*ring),radius,radius*(.43f+.16f*ring),
                side*.7f+side*(t*2.8f+ring*Pi),1.8f,2.1f,ring?Gold:Ice,ignite);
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
    // The broken pipes determine where pressure can leave the hull.
    // A jet has a hot, narrow root and a softer edge which travels farther.
    const auto jet=[&](Vec2 base,float angle,float length,float width,int tint,float light) {
        const float dx=std::cos(angle),dy=std::sin(angle);
        shape(art::Halo,base.x+dx*length*.46f,base.y+dy*length*.46f,length*1.32f,width,tint,.88f*light,angle);
        shape(art::Needle,base.x+dx*length*.31f,base.y+dy*length*.31f,length*.65f,width*.37f,Paper,light*.79f,angle);
    };
    switch(sector) {
    case 1: // The two shutter guides blow out sideways, then shed bolts along their rails.
        for(int s:{-1,1}) {
            const Vec2 port{p.x+s*11.f,p.y+5.f};
            jet(port,s>0?.09f:Pi-.09f,54.f+80.f*expansion,32.f-15.f*u,Gold,fade);
            for(int j=0;j<5;++j) {
                const float travel=(40.f+(j*23)%65)*expansion;
                const float x=port.x+s*travel,y=port.y+(j-2)*4.f+45.f*u*u;
                line(x-s*(5.f+10.f*fade),y-2.f,x,y,1.6f+(j%2),j%2?ember:Paper,fade);
            }
        }
        break;
    case 2: // Opposing feather shears leave an asymmetric pair of inclined blades.
        for(int s:{-1,1}) for(int j=0;j<3;++j) {
            const float rake=.36f+j*.20f+u*.25f;
            const float a=s>0?-rake:Pi+rake;
            const Vec2 port{p.x+s*9.f,p.y+5.f*j};
            jet(port,a,(96.f-20.f*j)*(0.56f+expansion),22.f-3.f*j,j==1?Ice:ink,fade);
        }
        break;
    case 3: // Two broadcasting dishes throw opposing echo fronts; an offset second
        // pulse chases the first while the carrier flashes through the receiver.
        for(int s:{-1,1}) for(int j=0;j<2;++j) {
            const float age=t-j*.11f;
            if(age<0.f) continue;
            const float r=18.f+103.f*ease(std::min(1.f,age/.65f));
            arc(p.x+s*(9.f+17.f*expansion),p.y-5.f*j,r,r*(.89f-.12f*j),
                (s>0?-.98f:Pi-.98f),1.96f,j?1.5f:3.f,j?ArcBlue:ink,fade*(j?.73f:.96f));
        }
        jet(p,-Pi*.47f,31.f+29.f*expansion,25.f,ink,fade);
        break;
    case 4: { // A buckled pump throws a vertical column and two low fans of runoff.
        const float column=39.f+80.f*expansion;
        for(int j=-2;j<=2;++j) {
            const float tilt=-Pi*.5f+j*.13f;
            jet({p.x+j*4.f,p.y+8.f},tilt,column*(1.f-.13f*std::abs(j)),34.f-5.f*std::abs(j),
                j%2?ArcBlue:ink,fade);
        }
        for(int s:{-1,1}) {
            const Vec2 foot{p.x+s*4.f,p.y+11.f};
            jet(foot,s>0?.10f:Pi-.10f,40.f+79.f*expansion,22.f,ink,fade);
            const float r=13.f+101.f*expansion;
            arc(foot.x,foot.y+11.f,r,r*.23f,s>0?-.55f:Pi-.55f,1.16f,2.f,Ice,fade*.78f);
        }
        break;
    }
    case ExtraSector:
        for(int ring=0;ring<3;++ring) {
            const float radius=18.f+expansion*(88.f+ring*22.f);
            const float start=t*(ring==1?-2.1f:1.6f)+ring*2.1f;
            arc(p.x,p.y-15.f*expansion,radius,radius*(.29f+.12f*ring),start,1.85f,2.3f,ring==1?Ice:Gold,fade);
        }
        jet(p,-Pi*.5f,72.f+88.f*expansion,25.f,Paper,fade);
        break;
    default: // The hot core fires up through the torn crown. The two banks
        // refract its light in rose and amber as the last halo breaks in flight.
        jet(p,-Pi*.5f,64.f+87.f*expansion,35.f,Paper,fade);
        for(int s:{-1,1}) {
            const float a=s>0?-.64f:Pi+.64f;
            const int glass=s>0?Pink:Gold;
            const Vec2 base{p.x+s*7.f,p.y+4.f};
            jet(base,a,73.f+61.f*expansion,28.f,glass,fade);
            jet(base,a-s*.31f,48.f+54.f*expansion,15.f,glass,fade*.85f);
            const float span=38.f+65.f*expansion;
            arc(p.x+s*(10.f+15.f*expansion),p.y-14.f-11.f*u,span,span*.29f,
                s>0?-1.2f:Pi-1.2f,1.72f,2.1f,glass,fade*.83f);
        }
        break;
    }
    // Unequal packets roll from the torn chamber in a rising trail. Their
    // trailing sides cool first; the recently emitted gas still glows below.
    for(int k=0;k<5;++k) {
        const float age=std::max(0.f,t-.029f*k), lift=age*(28.f+9.f*k);
        const float x=p.x+std::sin(k*3.1f+.8f*sector)*(6.f+19.f*age)+(k-2)*3.8f;
        const float y=p.y+6.f-lift-2.4f*k;
        const float size=(21.f+((k*17)%19))*(1.f+age*.66f);
        const float cooling=ease(age/.56f);
        const int vapor=art::mixRgb(sector==4?Ice:ember,sector==4?0x67818b:0x4a474a,cooling);
        shape(art::Halo,x,y,size*(1.f+.16f*k),size*.79f,vapor,fade*(.61f+.30f*hot),k*.63f);
        shape(art::Halo,x+3.f,y+size*.13f,size*.53f,size*.42f,0xffe0b0,hot*.71f);
    }
    shape(art::Halo,p.x,p.y,31.f+23.f*hot,23.f+18.f*hot,Paper,hot);
    // Slag leaves hot, pitches edge-on, and only then silhouettes against the fire.
    const int count=sector==FinalSector?29:22;
    for(int k=0;k<count;++k) {
        const float a=k*2.39996f+sector*.62f;
        const float dx=std::cos(a),dy=std::sin(a);
        const float distance=(29.f+(k*41%99))*expansion;
        const float x=p.x+dx*distance,y=p.y+dy*distance*.80f+31.f*u*u;
        const float trail=(5.f+(k%4)*4.f)*fade;
        line(x-dx*trail,y-dy*trail*.8f,x,y,1.1f+(k%3)*.5f,k%3?ember:Paper,fade);
        if(k%5==0) {
            const float pitch=a+u*(k%2?4.1f:-5.f);
            const float edge=1.f+2.8f*std::abs(std::sin(pitch));
            const int steel=art::mixRgb(ember,0x4e4c52,ease((t-.09f)/.33f));
            shape(art::Solid,x,y,edge,4.f+(k%7),steel,fade,pitch);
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
    const float bank=hit.bank+.025f*std::sin((hit.hullAge+cinematicRainTime)*1.1f)-struck*(.09f*recoilAge+.075f*ease(fall));
    const float live=1.f-ease((t-.035f)/.25f);
    if(live>0.f) {
        Enemy pose{};
        pose.kind=EnemyKind::Boss; pose.pos=centre; pose.age=hit.hullAge; pose.tideValve=hit.valve; pose.flightBank=hit.bank;
        const auto first=quads.size();
        enemyCraft(pose,g.sector,(guardian.phases-1)*3/guardian.phases,recoil,g.settings.glow());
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
    if(t>.07f && t<BossRuptureTime+.12f) {
        const float front=3.f*ease((t-.07f)/(BossRuptureTime-.07f));
        const std::array<Vec2,4> conduit{{hit.contact,{core.x+struck*.09f*w,core.y+.11f*h},
            {core.x+struck*.21f*w,core.y-.07f*h},{centre.x+struck*rig.portX*w,centre.y+rig.portY*h}}};
        for(int j=0;j<3;++j) {
            const float head=std::clamp(front-j,0.f,1.f),tail=std::clamp(front-j-.92f,0.f,1.f);
            if(head<=tail) continue;
            const auto a=conduit[j],b=conduit[j+1];
            const float x=std::lerp(a.x,b.x,head),y=std::lerp(a.y,b.y,head);
            const float light=1.f-ease((t-BossRuptureTime)/.12f);
            line(std::lerp(a.x,b.x,tail),std::lerp(a.y,b.y,tail),x,y,1.6f,ink,.9f*light);
            shape(art::Halo,x,y,13.f,10.f,Paper,.76f*light);
        }
    }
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
    const auto start=quads.size();
    wreckBurst(g.sector,core,burst);
    fadeSpritesFrom(start,g.settings.glow());
}
