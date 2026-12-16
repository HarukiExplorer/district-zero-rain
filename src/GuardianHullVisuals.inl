// Normalised mount coordinates in each uncropped atlas cell. The exhaust,
// running lights and reactor all undergo the same bank and recoil as the paint.
void Presentation::Impl::guardianHull(const Enemy& e,int sector,float bank,float recoil,int accent,float glow) {
    struct Trim {
        float bellX,bellY,bore,cant; // Mirrored sockets, width in field units, outward angle.
        float lensY;
        int plume;
    };
    constexpr std::array<Trim,ExtraSector> interceptors{{
        {.060f,-.397f, 6.f, .025f,-.033f,0xffbc60},
        {.181f,-.435f, 6.f, .06f,  .110f,0x76cdff},
        {.142f,-.309f, 5.f, .02f, -.116f,0xd18bff},
        {.213f,-.251f, 8.f, .045f,-.038f,0x62ffe7},
        {0,0,0,0,-.034f,0xffac59},
        {.108f,-.451f, 8.f, .06f, -.197f,0xffb951},
    }};
    constexpr std::array<Trim,ExtraSector> guardians{{
        {.258f,-.207f,10.f,.02f,  .004f,0xff9942},
        {.104f,-.350f, 9.f,.10f, -.060f,0x76c8ff},
        {0,0,0,0,-.017f,0xc78bff},
        {.200f,-.348f,12.f,.028f,-.015f,0x74fbea},
        {0,0,0,0,-.071f,0xff416e},
        {0,0,0,0,-.103f,0x97b7ff},
    }};
    const bool mid=e.kind==EnemyKind::Midboss;
    const bool sentinel=!mid && sector==FinalSector;
    const Trim trim=(mid?interceptors:guardians)[sector-1];
    const auto hull=bossArtwork(e.kind,sector);
    const int sw=hull.area.right-hull.area.left,sh=hull.area.bottom-hull.area.top;
    const float span=mid?110.f:sentinel?163.f:143.f+sector*5.f;
    const float scale=std::min(span/sw,(sentinel?115.f:span)/sh);
    const float cs=std::cos(bank),sn=std::sin(bank);
    const bool leaving=mid && e.retreat;
    const float roll=leaving ? sn*sn*ease(e.leaving/.06f) : 0.f;
    const float thrust=leaving ? ease((e.leaving-.14f)/.15f)*ease((e.pos.y+63.f)/52.f) : 0.f;
    const float w=sw*scale*(1.f-.34f*roll),h=sh*scale*(1.f-.026f*recoil);
    const float x=e.pos.x,y=e.pos.y-3.8f*recoil;
    const auto mount=[&](float u,float v) {
        return Vec2{x+w*u*cs-h*v*sn,y+w*u*sn+h*v*cs};
    };
    const float time=e.age+cinematicRainTime;
    const float hit=std::min(1.f,e.flash/.07f);
    const float load=e.tell.pattern==AttackPattern::None?0.f:ease(e.tell.progress);
    const float luminance=(.38f+.26f*wave(time*4.6f)+.32f*load)*glow;
    shape(art::Halo,x,y,w*1.12f,h*.74f,accent,.27f*glow,bank);
    image(hull,x+2+3.f*roll,e.pos.y+6+7.f*roll,w,h,Ink,.43f-.18f*roll,bank);
    // Ignite only after banking past the horizontal. Keep each plume
    // welded to its own bell as the projected wingspan changes.
    const auto afterburner=[&](Vec2 at,float heading,float bore) {
        const float reach=(46.f+2.2f*bore+6.f*wave(time*34.f))*thrust;
        const float dx=std::sin(heading),dy=-std::cos(heading);
        const float flame=thrust*(.46f+.54f*glow);
        shape(art::RainLight,at.x+dx*reach*.5f,at.y+dy*reach*.5f,
              bore*4.1f,reach,trim.plume,.94f*flame,heading);
        shape(art::Jet,at.x+dx*reach*.37f,at.y+dy*reach*.37f,
              bore*2.05f,reach,trim.plume,flame,Pi+heading);
        shape(art::Jet,at.x+dx*reach*.21f,at.y+dy*reach*.21f,
              bore,reach*.53f,Paper,flame,Pi+heading);
        shape(art::Diffraction,at.x,at.y,bore*6.f,19,Ice,thrust*glow,heading);
    };
    if(trim.bore>0.f) for(float side:{-1.f,1.f}) {
        const Vec2 jet=mount(side*trim.bellX,trim.bellY);
        const float heading=bank+trim.cant*side;
        if(thrust>0.f) afterburner(jet,heading,trim.bore);
        const float push=std::clamp(e.flightVelocity.y/164.f,0.f,1.f);
        const float length=(10.f+trim.bore)*(1.f+.56f*push+.21f*wave(time*19.f+side*.46f)
                                             +.15f*recoil+side*e.flightBank*1.4f);
        const auto tail=[&](float distance,float bore,float reach,int ink,float strength) {
            shape(art::Jet,jet.x+distance*std::sin(heading),jet.y-distance*std::cos(heading),
                  bore,reach,ink,strength,Pi+heading);
        };
        shape(art::Halo,jet.x,jet.y,trim.bore*3.f,length*2.f,trim.plume,.57f*glow,heading);
        tail(length*.35f,trim.bore,length,trim.plume,.54f+.35f*glow);
        tail(length*.13f,trim.bore*.44f,length*.54f,Ice,.47f+.45f*glow);
    }
    // The fifth interceptor drives the wheel through its two outer seals.
    if(thrust>0.f && sector==FinalSector)
        for(float side:{-1.f,1.f}) afterburner(mount(.333f*side,-.08f),bank+side*.04f,9.f);
    image(hull,x,y,w,h,0xffffff,1,bank);
    if(roll>.01f) {
        const auto wing=mount(sector%2 ? .30f : -.30f,-.075f);
        shape(art::Halo,wing.x,wing.y,w*.84f,h*.78f,trim.plume,.68f*glow*roll,bank);
        shape(art::Diffraction,wing.x,wing.y,w,23.f,Paper,.83f*glow*roll,bank);
    }
    const auto seam=[&](float u,float v,float uu,float vv,float light) {
        const Vec2 a=mount(u,v),b=mount(uu,vv);
        line(a.x,a.y,b.x,b.y,3.f,trim.plume,light*.37f);
        line(a.x,a.y,b.x,b.y,1.15f,Paper,light);
    };
    for(float side:{-1.f,1.f}) {
        if(mid && sector==3) {
            seam(side*.211f,.10f,side*.211f,.217f,luminance);
        } else if(!mid && sector==1) {
            // The two hazard-striped shutters have a thin horizontal indicator.
            seam(side*.168f,.026f,side*.315f,.026f,luminance);
        } else if(!mid && sector==2) {
            seam(side*.356f,-.139f,side*.419f,-.296f,luminance);
        } else if(!mid && sector==3) {
            // Follow the two segmented resonators, leaving the central slot open.
            for(int i=0;i<5;++i) {
                const float a=-.96f+i*.335f;
                const float b=a+.265f;
                const float pulse=.5f+.43f*wave(time*5.5f+i*1.23f)+.07f*load;
                seam(side*.378f*std::cos(a),.376f*std::sin(a)-.03f,
                     side*.378f*std::cos(b),.376f*std::sin(b)-.03f,pulse*glow);
            }
        } else if(sentinel) {
            seam(side*.145f,-.157f,side*.320f,-.273f,luminance);
            seam(side*.219f,-.046f,side*.310f,-.088f,luminance*.88f);
            seam(side*.149f,.006f,side*.204f,.096f,luminance*.77f);
            const auto feather=mount(side*.354f,-.257f);
            shape(art::Halo,feather.x,feather.y,32,18,trim.plume,luminance*.76f,bank-side*.4f);
        } else if(!mid && sector==ExtraSector) {
            const auto axle=mount(side*.268f,-.085f);
            shape(art::Halo,axle.x,axle.y,22,22,trim.plume,luminance);
            seam(side*.322f,-.107f,side*.425f,-.107f,luminance);
        }
    }
    if(mid && sector==FinalSector) {
        // Five engraved seals pass the light around the rim, in physical order.
        constexpr std::array<Vec2,5> seals{{{0,-.395f},{.333f,-.08f},{.157f,.192f},{-.157f,.192f},{-.333f,-.08f}}};
        for(int i=0;i<5;++i) {
            const auto p=mount(seals[i].x,seals[i].y);
            const float light=wave(time*4.f-i*(2.f*Pi/5.f));
            shape(art::Halo,p.x,p.y,22,22,trim.plume,glow*(.21f+.7f*light*light));
        }
    }
    const auto lens=mount(0,trim.lensY);
    if(!mid && sector==ExtraSector) {
        // A clock hand within the brass armillary sphere. It never leaves the rim.
        const float a=time*1.14f;
        seam(0,trim.lensY,.09f*std::cos(a),trim.lensY+.18f*std::sin(a),glow*.87f);
    }
    const float size=(mid?15.f:23.f)*(1.f+.37f*hit);
    shape(art::Halo,lens.x,lens.y,size,size,accent,luminance+.14f);
    if(hit>0.f) {
        shape(art::Needle,lens.x,lens.y,mid?27.f:38.f,2.f,Paper,.82f*hit,bank);
        shape(art::Halo,lens.x,lens.y,size,size,Paper,.67f*hit*glow);
    }
}
