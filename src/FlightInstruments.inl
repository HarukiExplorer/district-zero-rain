// Both castings have a slim inside bezel. On smaller displays borrow that
// die for the outside edge too, before the gear teeth become indistinct.
struct Desk {
    float left, right, width;
};

// Recess the two gear trains behind the cast iron edges of the painted
// column. Work in the atlas's calibrated aperture coordinates so changing
// the aspect ratio changes the window, never the spacing of the shafts.
void regulator(const Game& g,const Image& glass,float left,float w,float opacity) {
    constexpr float sourceTop=109, top=44, scaleY=637.f/1045.f;
    const auto x=[&](float u){return left+(u-40.f)*w/121.f;};
    const auto y=[&](float v){return top+(v-sourceTop)*scaleY;};
    const auto aperture=[&](float l,float t,float r,float b,float axle,int count,float pitch,float start) {
        const FlightRect cut{x(l)*zoom,y(t)*zoom,(x(r)-x(l))*zoom,(y(b)-y(t))*zoom};
        const float gap=pitch*scaleY;
        // The 32-tooth wheel has a pitch radius of 192 on a 421px die.
        // The return gear is half a tooth out of phase with the drive.
        const float size=gap*421.f/384.f;
        const float phase=g.elapsed*(Pi/8.f);
        rect(x(l)-2,y(t)-2,x(r)-x(l)+4,y(b)-y(t)+4,0x150e09);
        for(int i=0;i<count;++i) {
            const float yy=y(start)+i*gap;
            const float xx=x(axle);
            const float a=i%2?(Pi/32.f)-phase:phase;
            fitting(Fitting::Gear,xx,yy+2,size,.82f,a,0x231507);
            fitting(Fitting::Gear,xx,yy,size,1.f,a,0xecd5ad);
            fitting(Fitting::Knob,xx,yy,size*.23f,1.f,a,0xfddca1);
        }
        for(int i=0;i<4;++i) {
            const float inset=i*2.f;
            for(float edge:{x(l)+inset,x(r)-inset})
                line(edge,y(t)-1,edge,y(b)+1,3.3f,0x190c05,.65f/(i+1.f));
        }
        fadeSpritesFrom(0,opacity);
        flush(&cut);
    };
    if(!quads.empty()) flush();
    aperture(78,318,120,604,109,4,70,356);
    aperture(96,646,138,1092,126,5,88,693);
    // Keep the rivets and the two copper saddles above the spokes.
    const auto saddle=[&](TexelRect patch) {
        const float l=x(patch.left),r=x(patch.right),t=y(patch.top),b=y(patch.bottom);
        image({glass.texture,patch},(l+r)*.5f,(t+b)*.5f,r-l,b-t,0xd9dce1,opacity);
    };
    saddle({58,323,89,408});
    saddle({105,558,139,582});
    saddle({84,712,104,738});
    saddle({84,829,104,853});
    saddle({84,955,104,978});
}

// Reflected light behind the grille. The embers climb with the current
// interval and change to the colour of the wing lens once a shot is held.
void boilerGlass(const Game& g,float x,float w) {
    const float vent=x+w*(1115.f-1093.f)/121.f;
    const auto step=g.player.grazeStep();
    const float load=g.player.wingsReady?1.f:float(step.filled)/step.total;
    const float light=g.settings.glow();
    constexpr std::array<float,5> windows{1027,885,718,520,286};
    for(int i=0;i<int(windows.size());++i) {
        const float y=44.f+(windows[i]-109.f)*(637.f/1045.f);
        const float heat=std::clamp(load*windows.size()-i,0.f,1.f);
        const float ember=.07f+.06f*wave(g.elapsed*2.8f-i*.83f);
        const float steam=wingFlare/.18f;
        const float glow=std::max(heat,steam);
        const int tint=g.player.wingsReady || steam>0.f?Teal:Gold;
        shape(art::Halo,vent,y,w*.43f,74,tint,(ember+.23f*glow)*light);
        shape(art::Halo,vent,y,w*.19f,41,tint,glow*.33f*light);
    }
}

Desk instrumentDesks(const Game& g,float fieldLeft,float fieldRight,float side,float opacity=1.f) {
    const auto base=quads.size();
    const float gap=std::min(side*.025f,11.f);
    const float bay=std::min(402.f,side-2.f*gap);
    const bool slim=bay<292.f;
    const float inner=std::clamp(bay*.064f,15.f,25.f);
    const float outer=slim?inner:bay*.185f;
    const float pad=std::max(8.f,bay*.030f);
    const float l=fieldLeft-gap-bay,r=fieldRight+gap;
    const auto sheet=artwork(ConsoleColumns);
    const auto sidePanel=[&](float origin,bool pipe) {
        const float edge=pipe?inner:outer;
        const float far=pipe?outer:inner;
        const std::array<float,4> x{origin,origin+edge,origin+bay-far,origin+bay};
        constexpr std::array<float,4> y{5,44,681,715};
        const auto u=pipe?std::array{638,684,1093,1214}:std::array{40,161,570,616};
        constexpr std::array v{0,109,1154,1246};
        for(int i=0;i<3;++i) for(int j=0;j<3;++j) {
            TexelRect patch{u[i],v[j],u[i+1],v[j+1]};
            if(slim && i==0) patch={638,v[j],684,v[j+1]};
            if(slim && i==2) patch={570,v[j],616,v[j+1]};
            image({sheet.texture,patch},(x[i]+x[i+1])*.5f,(y[j]+y[j+1])*.5f,
                  x[i+1]-x[i],y[j+1]-y[j],0xd9dce1);
        }
    };
    sidePanel(l,false);
    sidePanel(r,true);
    if(!slim) boilerGlass(g,r+bay-outer,outer);
    fadeSpritesFrom(base,opacity);
    if(!slim) regulator(g,sheet,l,outer,opacity);
    return {l+outer+pad,r+inner+pad,bay-outer-inner-2.f*pad};
}

void routeGauge(const Game& g,const RouteDial& dial,float left,float y,float width) {
    const float a=left+13.f,b=left+width-13.f;
    const float span=b-a;
    const float mid=a+span*dial.interception;
    const float pos=a+span*dial.progress;
    const bool onWatch=dial.stop==RouteDial::Intercept || dial.stop==RouteDial::Guardian;
    const int lamp=onWatch?Gold:Teal;
    rect(a,y-3,span,6,0x27170e);
    for(int side:{-1,1}) {
        rect(a,y+side*3,span,1,Brass,.83f);
        if(dial.fromRoad) rect(a,y+side*3,pos-a,1,Champagne,.90f);
    }
    const int stops=int(g.roadDuration()/(g.extra?2:1));
    for(int i=1;i<stops;++i) {
        const float x=a+i*span/stops;
        const float cut=i%2?3.f:5.f;
        const bool passed=dial.fromRoad && x<=pos;
        rect(x,y-cut,1,cut*2.f+1,passed?Champagne:Brass,passed?.74f:.47f);
    }
    const bool here=dial.stop==RouteDial::Intercept;
    const bool done=g.midbossCleared() && (dial.fromRoad || here);
    const bool end=dial.stop==RouteDial::Guardian;
    pilotLamp(dial.fromRoad?Fitting::Turquoise:Fitting::Off,a,y,11,g.settings.glow());
    pilotLamp(done?Fitting::Turquoise:here?Fitting::Amber:Fitting::Off,mid,y,17,g.settings.glow());
    pilotLamp(!end?Fitting::Off:g.finale>0 || g.departure>0?Fitting::Turquoise:Fitting::Ruby,b,y,17,g.settings.glow());
    shape(art::Halo,pos,y,41,29,lamp,.32f*g.settings.glow());
    const float k=23.f/interceptorProfile(g.pilot).span;
    fighter(g.pilot,pos+1,y+1.5f,k,1.f,Pi*.5f,1,Ink);
    fighter(g.pilot,pos,y,k,1.f,Pi*.5f);
}

void portraitRoute(const Game& g,const FlightRect& shelf) {
    zoom=shelf.width/FieldWidth;
    originX=shelf.x;
    originY=shelf.y;
    const float h=shelf.height/zoom, cy=h*.5f;
    const bool shortRow=h<43.f;
    consolePlate(Finish::Blue,{0,0,FieldWidth,h},1.f,0xffffff,shortRow?4.f:6.f);
    const int d=std::clamp(g.sector,1,ExtraSector);
    if(g.express.entered()) {
        const auto& r=g.express;
        fitted(tr("特急","Express"),14,cy+6,74,17,Champagne,Type::Display);
        for(int n=0;n<15;++n) {
            const float x=102+24.f*n+6*(n/5);
            if(r.stamps[n]>0) ticket(x,cy,.63f,r.stamps[n]);
            else if(r.stamps[n]<0) {
                for(int s:{-1,1}) line(x-5,cy-5*s,x+5,cy+5*s,1.8f,Red);
            } else pilotLamp(n==r.index()?Fitting::Amber:Fitting::Off,x,cy,16,g.settings.glow());
        }
        return;
    }
    stationBadge(d,29,cy,std::min(42.f,h-6.f));
    fitted(districts[d-1].name.in(language),56,cy+6,152,18,Paper,Type::Display);
    if(g.drillIndex>=0) {
        // The rail below already punches the current streak.
        const auto& take=g.practiceJournal()[g.drillIndex];
        shape(art::Solid,218,cy,5,5,Brass,.93f,Pi*.25f);
        fitted(take.name(language),464,cy+6,233,18,Champagne,Type::Display,1.f);
    } else {
        routeGauge(g,routeDial(g),219,cy,g.practice?159.f:246.f);
        if(g.practice) {
            const int goal=g.practiceSealGoal();
            const int ink=g.phaseSeal.taken==goal?Gold:g.phaseSeal.taken?Teal:Ice;
            sealMark(398,cy,6,true,ink);
            code(digits(g.phaseSeal.taken)+"/"+digits(goal),464,cy+6,16,ink,1);
        }
    }
}

void mountedPilot(const Game& g,float left,float w) {
    const auto& pilot=pilotInfo(g.pilot,language);
    constexpr float cardY=493.f,cardH=115.f;
    consolePlate(Finish::Glass,{left,cardY,w,cardH},1,0xffffff,10);
    const float pictureWidth=w*.54f;
    const float pictureX=left+w-pictureWidth-8;
    pilotPortrait(g.pilot,pictureX,cardY+8,pictureWidth,cardH-16);
    shape(art::FadeX,pictureX+pictureWidth*.18f,cardY+cardH*.5f,pictureWidth*.36f,cardH-16,Ink,.98f);
    code("PILOT "+digits(1+static_cast<int>(g.pilot),2),left+14,cardY+30,12,pilot.accent);
    fitted(pilot.name,left+14,cardY+71,w*.50f,29,Ivory,Type::Display);
    fitted(pilot.callsign,left+15,cardY+94,w*.46f,11,Ice,Type::Mono);
}

void pressureDial(float cx,float cy,float size,float amount,int needle,bool live) {
    fitting(Fitting::Dial,cx,cy,size,1,0,live?0xf1eddf:0xbaa792);
    // The first and last etched divisions on the plate are 240 degrees apart.
    const float angle=VolumeDial::angle(amount);
    const Vec2 arm{size*std::cos(angle),size*std::sin(angle)};
    const float tipX=cx+arm.x*.34f,tipY=cy+arm.y*.34f;
    const float pivotX=cx-arm.x*.062f,pivotY=cy-arm.y*.062f;
    line(pivotX,pivotY+1.3f,tipX,tipY+1.3f,2.f,0x472818,.39f);
    line(pivotX,pivotY,tipX,tipY,2.3f,live?needle:0x402b24);
    shape(art::Disc,cx,cy,8,8,0x30201a);
    shape(art::Disc,cx,cy-1,4,4,Brass);
}

// The figure changes on the scoring tick. Only the reels which carried a
// new digit settle back against their stops, never delaying the readout.
std::string counterFace;
std::array<float,10> reelStrike{};
void scoreDrums(float x,float y,float w,float h,int points,float limit,float travel) {
    const auto cells=digits(points,8);
    const float step=w/float(cells.size());
    const float font=std::min(limit,step*1.37f);
    const auto common=std::min(cells.size(),counterFace.size());
    bool lit=false;
    for(std::size_t i=0;i<cells.size();++i) {
        const float start=x+step*i;
        if(i) {
            rect(start-1.f,y,1.f,h,Brass,.23f);
            rect(start,y,1.f,h,Ink,.8f);
        }
        const auto reel=cells.size()-1-i;
        if(reel<common && cells[i]!=counterFace[counterFace.size()-1-reel]) reelStrike[reel]=clock;
        const float kick=ease(1.f-(clock-reelStrike[reel])/.12f);
        if(kick>0.f) rect(start+1,y,step-2,h,Gold,.12f*kick);
        lit=lit || cells[i]!='0' || i+1==cells.size();
        text(std::string_view(cells).substr(i,1),start+step*.5f,y+h*.5f+font*.36f+kick*travel,
             font,lit?Ivory:0xb4956a,Type::Mono,.5f);
    }
    counterFace=cells;
}
void scoreCounter(float x,float y,float w,int points) {
    consolePlate(Finish::Glass,{x,y,w,57.f},1.f,0xffffff,9.f);
    scoreDrums(x+12.5f,y+9.f,w-25.f,38.f,points,41.f,2.25f);
}

void expressOffer(const ExpressRun& run,float x,float y,float width,bool compact) {
    const auto offer=run.offer();
    const bool locked=offer.state==ExpressRun::Offer::Recovering;
    const bool waiting=locked || offer.state==ExpressRun::Offer::Waiting;
    const bool open=offer.state==ExpressRun::Offer::Open;
    const float amount=waiting?1.f-offer.seconds/ExpressRun::Interval:offer.seconds/ExpressRun::Travel;
    const int tenths=std::max(1,int(std::ceil(offer.seconds*10.f-.0001f)));
    const auto value=waiting?digits(tenths/10)+"."+digits(tenths%10)+"s":digits(offer.points);
    const int trim=open?fareTint(run.tier()):waiting?Ice:Gold;
    if(compact) {
        if(open) ticket(x+11,y-4,.6f,run.tier());
        else code(locked?"WAIT":waiting?"NEXT":"FARE",x,y,12,Brass);
        code(value,x+width,y,14,trim,1);
        return;
    }
    const float size=std::min(width*.46f,81.f);
    pressureDial(x+size*.5f,y,size,amount,waiting?0x155153:0x931b0d,open || waiting);
    const float centre=x+(width+size)*.5f;
    const auto label=locked?tr("回収再開","Recovery"):waiting?tr("次の切符","Next ticket"):
                     open?tr("切符の点数","Ticket value"):tr("切符合計","Fare total");
    fitted(label,centre,y-7,width-size-8,16,Champagne,Type::Japanese,.5f);
    fitted(value,centre,y+24,width-size-8,24,trim,Type::Mono,.5f);
}

// Match the punches in the district ledger. The brass slide follows the
// visible HP bar, including its last beat on empty. No two slots share colour
// as their only distinction: the die, slash and bare notch read in silhouette.
void punchRail(const Game& g,const SealStrip& ticket,float x,float y,float w) {
    const float pitch=std::min(29.f,(w-8.f)/ticket.count);
    const float r=std::min(5.5f,pitch*.30f);
    const float left=x+w*.5f-ticket.count*pitch*.5f;
    const float right=left+ticket.count*pitch;
    const float gap=std::min(7.f,(left-x)*.45f);
    line(x,y,left-gap,y,1.2f,Brass,.72f);
    line(right+gap,y,x+w,y,1.2f,Brass,.72f);
    for(float end:{x+2.f,x+w-2.f}) shape(art::Solid,end,y,4.f,4.f,Champagne,.78f,Pi*.25f);
    for(int i=1;i<=ticket.count;++i) {
        const float cx=left+(i-.5f)*pitch;
        const auto mark=ticket.stamp(g.phaseSeal,i);
        const bool here=i==ticket.bar;
        const bool hit=mark==PhaseSeal::Mark::Decoded;
        const float half=pitch*.5f-1.f;
        if(here) {
            rect(cx-half,y-8.f,half*2.f,16.f,Champagne);
            rect(cx-half+1.f,y-7.f,half*2.f-2.f,14.f,0x281910);
            rect(cx-half+1.f,y-6.f,half*2.f-2.f,12.f,ticket.open?0x144b51:hit?0x604619:0x562824);
        } else {
            // A skipped bar has an empty socket. Save the dash for an
            // upcoming challenge, just as on the printed result slip.
            const bool skipped=g.practice && i<g.practicePlan.firstBar;
            rect(cx-half,y-7.f,half*2.f,14.f,Brass,skipped?.09f:.20f);
            rect(cx-half+.6f,y-6.f,half*2.f-1.2f,12.f,skipped?Ink:0x191a18);
            if(skipped) continue;
        }
        if(hit) {
            shape(art::Solid,cx,y,r*1.34f,r*1.34f,Gold,1.f,Pi*.25f);
            shape(art::Solid,cx,y,r*.51f,r*.51f,Letterpress,1.f,Pi*.25f);
        } else if(here && ticket.open) {
            for(int side:{-1,1}) {
                line(cx,y-r,cx+side*r,y,1.6f,Teal);
                line(cx+side*r,y,cx,y+r,1.6f,Teal);
            }
        } else if(mark==PhaseSeal::Mark::Broken) {
            line(cx-.72f*r,y+.82f*r,cx+.72f*r,y-.82f*r,2.f,here?Ivory:0xe5a183);
        } else {
            rect(cx-2.8f,y-.75f,5.6f,1.5f,Brass,i<ticket.bar?.34f:.72f);
        }
    }
}

// One detent for every graze in the current interval. The brass leaves
// pivot on the jewel. A full turquoise lens is a banked volley, even as
// the next scoring interval begins or the pilot comes out of focus.
void wingIndicator(const Game& g,float x,float y,float span) {
    if(span<23.f) return;
    const auto& pilot=g.player;
    const auto step=pilot.grazeStep();
    const float gap=std::min(1.7f,span*.19f/step.total);
    const float release=ease(wingFlare/.18f);
    const bool ready=pilot.wingsReady && pilot.deathbombTime<=0.f;
    const bool finalPass=!ready && step.lastPassNext() && pilot.deathbombTime<=0.f;
    const float open=ease(wingOpening);
    const float light=g.settings.glow();
    const float pitch=span/step.total;
    const float centre=y+span*.15f;
    const float lens=std::min(25.f,span*.30f);
    const float h=std::max(1.f/zoom,span*.047f);
    const auto sheet=artwork(ConsoleInstruments);
    const float tilt=.23f*(1.f-open)-.09f*open;
    const float cy=y-span*.069f;
    for(float side:{-1.f,1.f}) {
        const float arm=span*.313f;
        const float xx=x+side*arm*std::cos(tilt);
        const float yy=cy+arm*std::sin(tilt);
        const TexelRect leaf=side<0?TexelRect{19,24,453,270}:TexelRect{800,24,1235,270};
        image({sheet.texture,leaf},xx,yy,span*.36f,span*.205f,ready?0xffffff:0xd4b794,
              ready?1.f:finalPass?.95f:.65f,side*tilt);
        if(release>0.f) {
            const float d=span*(.33f+.17f*(1.f-release));
            shape(art::Halo,x+side*d,cy,span*.45f,lens*1.7f,Teal,.75f*release*light);
        }
    }
    pilotLamp(ready || release>0.f?Fitting::Turquoise:finalPass?Fitting::Amber:Fitting::Off,
              x,cy,lens,light*(ready?.66f:.42f));
    if(ready) {
        const float arm=span*.5f*std::clamp(pilot.chainTime/GrazeWindow,0.f,1.f);
        for(int sign:{-1,1}) line(x,centre,x+sign*arm,centre,h,Teal,.9f);
    } else {
        for(int i=0;i<step.total;++i) {
            const float left=x-span*.5f+i*pitch;
            const bool lit=i<step.filled;
            rect(left+gap*.5f,centre-h*.5f,pitch-gap,h,lit?Champagne:Brass,lit?.92f:.33f);
        }
    }
}

void flightPressure(const Game& g,float left,float width) {
    const float size=std::min(94.f,width*.425f);
    const float span=width*.5f;
    const float mid=590.f;
    const float a=left+span*.5f,b=a+span;
    const bool drill=g.drillIndex>=0;
    const bool full=g.player.lives>=MaxLives;
    const float amount=drill?float(g.drillStreak)/TechniqueTake::CleanGoal:full?1.f:1.f-float(g.scoreToNextExtend())/ExtendScoreInterval;
    const float chain=g.player.chainTime/GrazeWindow;
    pressureDial(a,mid,size,amount,0x931b0d,true);
    pressureDial(b,mid,size,chain,0x175957,chain>0.f);
    code(drill?"CLEAN":"NEXT 1UP",a,mid-size*.5f-7,12,Champagne,.5f);
    code("CHAIN",b,mid-size*.5f-7,12,Champagne,.5f);
    const auto reading=drill?digits(g.drillStreak)+" / "+digits(TechniqueTake::CleanGoal):
                       full?"MAX":"+"+digits(g.scoreToNextExtend());
    code(reading,a,mid+size*.5f+21,15,amount>=1?Gold:Ivory,.5f);
    // Round the visible remainder up: a live chain should never read 0.0.
    const int tenths=static_cast<int>(std::ceil(g.player.chainTime*10.f));
    code(digits(tenths/10)+"."+digits(tenths%10)+" s",b,mid+size*.5f+21,15,chain>0?Teal:Muted,.5f);
}
