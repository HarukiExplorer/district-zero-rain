// Physical controls are drawn in logical pixels, separately from their
// type. Keep the four corners round even on the longest radio or key cap.
enum class Finish { Blue, Lacquer, Glass, Ceramic, Case };
enum class Fitting { Wing, Dial, Gear, Knob, Amber, Turquoise, Ruby, Off, Speaker, Spool, Valve, Lever };

void consolePlate(Finish finish,MenuButton b,float alpha=1.f,int tint=0xffffff,float rim=0.f) {
    if(b.width<=0.f || b.height<=0.f || alpha<=0.f) return;
    const bool housing=finish==Finish::Case;
    auto sheet=artwork(housing?ConsoleHousing:ConsolePlates);
    if(!sheet.texture.IsValid()) {
        rect(b.x,b.y,b.width,b.height,finish==Finish::Lacquer?0x641713:finish==Finish::Ceramic?Ivory:Navy,alpha);
        stroke(b.x,b.y,b.width,b.height,Brass,alpha);
        return;
    }
    constexpr std::array<TexelRect,5> cuts{{
        {26,80,1230,325}, {26,367,1230,610}, {26,652,1230,906}, {26,947,1230,1190},
        {22,29,1752,855}
    }};
    const auto src=cuts[int(finish)];
    const float ratio=(src.right-src.left)/float(src.bottom-src.top);
    if(!housing && b.width>=b.height*ratio*.76f && b.width<=b.height*ratio*1.27f && rim==0.f) {
        image({sheet.texture,src},b.x+b.width*.5f,b.y+b.height*.5f,b.width,b.height,tint,alpha);
        return;
    }
    const int corner=housing?269:91;
    const float scale=rim>0.f ? rim/(housing?110.f:52.f)
                            : (housing?std::min(.245f,b.height/1070.f):std::min(.24f,b.height/248.f));
    const float cap=std::min({corner*scale,b.width*.499f,b.height*.499f});
    const std::array<float,4> xs{b.x,b.x+cap,b.x+b.width-cap,b.x+b.width};
    const std::array<float,4> ys{b.y,b.y+cap,b.y+b.height-cap,b.y+b.height};
    const std::array<int,4> u{src.left,src.left+corner,src.right-corner,src.right};
    const std::array<int,4> v{src.top,src.top+corner,src.bottom-corner,src.bottom};
    for(int i=0;i<3;++i) for(int j=0;j<3;++j) {
        const TexelRect patch{u[i],v[j],u[i+1],v[j+1]};
        image({sheet.texture,patch},(xs[i]+xs[i+1])*.5f,(ys[j]+ys[j+1])*.5f,
              xs[i+1]-xs[i],ys[j+1]-ys[j],tint,alpha);
    }
}

void fitting(Fitting id,float x,float y,float width,float alpha=1.f,float rotation=0.f,int tint=0xffffff) {
    constexpr std::array<TexelRect,12> cuts{{
        {19,24,1236,411}, {7,430,414,852}, {415,430,836,852}, {843,430,1247,852},
        {8,895,297,1196}, {323,895,610,1196}, {636,895,925,1196}, {951,895,1241,1196},
        {28,28,596,596}, {648,28,1220,604}, {31,640,585,1212}, {619,764,1226,1129}
    }};
    auto sheet=artwork(id>=Fitting::Speaker?ConsoleControls:ConsoleInstruments);
    sheet.area=cuts[int(id)];
    const float aspect=id==Fitting::Wing?.318f:id==Fitting::Lever?.60f:1.f;
    image(sheet,x,y,width,width*aspect,tint,alpha,rotation);
}

// A single scale serves the mixing shelf and both pause controls.
void volumeFader(VolumeRail rail,float mid,int value,bool lit) {
    rect(rail.zero-1,mid,10*rail.Pitch+2,6,Ink);
    rect(rail.zero,mid+1,value*rail.Pitch,3,Teal,.91f);
    for(int n=0;n<=10;++n) {
        const float height=n%5==0?7.f:4.f;
        rect(rail.at(n)-.75f,mid-5-height,1.5f,height,n<=value?Ivory:Brass,.94f);
    }
    const float head=rail.at(value);
    if(lit) shape(art::Halo,head,mid+3,48,35,Gold,.27f);
    fitting(Fitting::Lever,head,mid+3,29);
}

// Service and supply sheets have even crop edges on a 1254-pixel
// canvas, so a half-resolution KTX shares exact UVs with the PNG.
static Image enamelCell(Image sheet,TexelRect cut) {
    if(sheet.area.right==627) cut={cut.left/2,cut.top/2,cut.right/2,cut.bottom/2};
    sheet.area=cut;
    return sheet;
}

// The service key and its destination share the same enamel insert.
void serviceCap(TitleAction key,float x,float y,float size,float light=1.f) {
    TexelRect face{};
    switch(key) {
    case TitleAction::Music:    face={8,8,612,612}; break;
    case TitleAction::Language: face={636,8,1240,612}; break;
    case TitleAction::Training: face={8,636,612,1240}; break;
    case TitleAction::Settings: face={636,636,1240,1240}; break;
    default: return;
    }
    const auto cap=enamelCell(artwork(ServiceCaps),face);
    image(cap,x,y+1.4f,size+1.f,size+1.f,Ink,.84f);
    image(cap,x,y,size,size,0xffffff,light);
}

void serviceWings(TitleAction key,float x,float y,float span) {
    fitting(Fitting::Wing,x,y,span);
    serviceCap(key,x,y,span*.435f);
}

// Each die sits slightly off the centre of its atlas cell.
void stationBadge(int sector,float cx,float cy,float diameter,float alpha=1.f,float roll=0.f) {
    static constexpr std::array<TexelRect,6> faces{{
        {20,8,500,488},{526,8,1006,488},{1032,8,1512,488},
        {19,516,499,996},{523,516,1003,996},{1029,516,1509,996}
    }};
    static_assert(faces.size()==ExtraSector);
    if(sector<1 || sector>ExtraSector || alpha<=0.f) return;
    auto sheet=artwork(StationBadges);
    if(!sheet.texture.IsValid()) {
        fitting(Fitting::Gear,cx,cy,diameter,alpha,roll);
        return;
    }
    sheet.area=faces[sector-1];
    image(sheet,cx,cy+diameter*.027f,diameter,diameter,Ink,alpha*.64f,roll);
    image(sheet,cx,cy,diameter,diameter,0xffffff,alpha,roll);
}

// The register keeps the four leather corners, binding and lines outside
// the live rectangle returned to the typesetter.
static constexpr int Letterpress=0x39241b,Sepia=0x704229,LacquerInk=0x922612,JadeInk=0x065549;

MenuButton flightLedger(MenuButton cover) {
    auto sheet=artwork(FlightLogbook);
    if(!sheet.texture.IsValid()) {
        rect(cover.x,cover.y,cover.width,cover.height,Ivory);
    } else {
        sheet.area={1,90,1769,796};
        image(sheet,cover.x+cover.width*.5f,cover.y+cover.height*.5f,cover.width,cover.height);
    }
    return {cover.x+cover.width*.145f,cover.y+cover.height*.15f,cover.width*.785f,cover.height*.70f};
}

// A red diamond is a clean bar, a slash is an attempt, and a small notch
// reserves space for a bar the player never reached. No saved grades here.
void printBars(const Game& g,int district,bool mid,float x,float y,float pitch,float radius,int first=1) {
    const auto count=(mid?midbossFor(district):bossFor(district)).phases;
    for(int n=first;n<=count;++n) {
        const auto mark=g.phaseSeal.mark(g.stationBar(district,mid,n));
        const float cx=x+pitch*(n-1);
        if(mark==PhaseSeal::Mark::Decoded) {
            const float t=ease((reportAge-.025f*n)/.25f);
            const float r=radius*(1.f+.22f*(1.f-t));
            shape(art::Solid,cx,y,1.48f*r,1.48f*r,LacquerInk,1,.25f*Pi);
            if(r>4.f) shape(art::Solid,cx,y,r*.48f,r*.48f,Ivory,1,.25f*Pi);
        } else if(mark==PhaseSeal::Mark::Broken) {
            line(cx-radius*.58f,y+radius*.74f,cx+radius*.58f,y-radius*.74f,1.85f,Letterpress,.88f);
        } else rect(cx-radius*.5f,y-.8f,radius,1.6f,Sepia,.47f);
    }
}

// A punched paper ticket. Keep its detachable stub near the right edge.
void paperTicket(const MenuButton& b,float alpha=1.f,int tint=0xffffff) {
    auto sheet=artwork(ConsoleWireless);
    if(!sheet.texture.IsValid()) {
        rect(b.x,b.y,b.width,b.height,Ivory,alpha);
        return;
    }
    sheet.area={31,397,2141,696};
    image(sheet,b.x+b.width*.5f,b.y+b.height*.5f,b.width,b.height,tint,alpha);
}

// The glass is transparent enough for the track lights to travel behind
// the receiver. Use the narrow casting when the side coils cannot fit.
void receiverPlate(const RadioLayout& layout,float top) {
    const float x=std::min(layout.margin*.42f,15.f);
    const float end=layout.width-x;
    const float side=layout.margin+layout.pad-x-8.f;
    const float y=top-21.f,bottom=layout.bottom+14.f;
    auto sheet=artwork(ConsoleWireless);
    if(side<34.f || !sheet.texture.IsValid()) {
        consolePlate(Finish::Case,{x,top-11,end-x,layout.bottom-top+21},.97f,0xffffff,
                     std::min(11.f,layout.pad*.63f));
        return;
    }
    const std::array<float,4> xs{x,x+side,end-side,end};
    const std::array<float,4> ys{y,y+35,bottom-35,bottom};
    constexpr std::array<int,4> u{26,254,1917,2145},v{37,126,268,355};
    for(int i=0;i<3;++i) for(int j=0;j<3;++j) {
        sheet.area={u[i],v[j],u[i+1],v[j+1]};
        image(sheet,(xs[i]+xs[i+1])*.5f,(ys[j]+ys[j+1])*.5f,
              xs[i+1]-xs[i],ys[j+1]-ys[j],0xffffff,i==1 && j==1?.92f:1.f);
    }
}

// The regulator, stop signal and nameplate share one mipmapped sheet.
// Slice only the unlettered enamel so the round Fresnel lenses stay round.
enum class Board { Destination, Stop, Name };
struct EnamelFace {
    float inset{}, lens{};
};
EnamelFace stationSign(Board sign,float cx,float cy,float width,float height,float alpha) {
    constexpr std::array<TexelRect,3> boards{{
        {7,7,2164,265}, {12,277,2160,532}, {5,544,2167,722}
    }};
    const auto b=boards[int(sign)];
    const int edge=sign==Board::Name?266:338;
    const float edgeShare=sign==Board::Name && width<224.f?.14f:.237f;
    const float unit=std::min(height/(b.bottom-b.top),edgeShare*width/edge);
    const float cap=edge*unit;
    const float x=cx-width*.5f;
    auto sheet=artwork(StationSignals);
    if(!sheet.texture.IsValid()) {
        consolePlate(sign==Board::Stop?Finish::Lacquer:Finish::Blue,{x,cy-height*.5f,width,height},alpha);
    } else {
        const std::array<float,4> dest{x,x+cap,x+width-cap,x+width};
        const std::array<int,4> cut{b.left,b.left+edge,b.right-edge,b.right};
        for(int i=0;i<3;++i) {
            const TexelRect slice{cut[i],b.top,cut[i+1],b.bottom};
            image({sheet.texture,slice},(dest[i]+dest[i+1])*.5f,cy,dest[i+1]-dest[i],height,0xffffff,alpha);
        }
    }
    return {cap,171.f*unit};
}

void pilotLamp(Fitting lamp,float x,float y,float size,float strength,float alpha=1.f) {
    fitting(lamp,x,y,size,alpha);
    if(lamp==Fitting::Off || strength<=0.f) return;
    const int tint=lamp==Fitting::Amber?Gold:lamp==Fitting::Ruby?Vermilion:Teal;
    shape(art::Halo,x,y,size*2.7f,size*2.7f,tint,.36f*alpha*strength);
    shape(art::Halo,x,y,size*.8f,size*.8f,Ivory,.46f*alpha*strength);
}

void brassRule(float x,float end,float y,float alpha=.7f) {
    if(end<=x) return;
    rect(x,y,end-x,1.6f,0x392415,alpha);
    rect(x,y-1,end-x,1.f,Brass,alpha);
    for(float tip:{x,end}) shape(art::Solid,tip,y,4.3f,4.3f,Champagne,alpha,.25f*Pi);
}

void ivoryKey(float x,float y,float w,std::string_view label,bool lit=true) {
    consolePlate(lit?Finish::Ceramic:Finish::Glass,{x,y,w,25.f},1.f,0xffffff,4.f);
    fitted(label,x+w*.5f,y+17,w-10,13,lit?0x2d1b15:Champagne,Type::Mono,.5f);
}

// Pad buttons use the lamp's real brass bezel with a separate enamel
// centre. Keep the letter shape as well as the colour cue.
void controlKey(float x,float y,float w,std::string_view label,bool lit=true) {
    if(label.empty()) return;
    const float cx=x+w*.5f,cy=y+12.5f;
    if(device==PromptDevice::Keyboard) {
        const float cap=std::min(w,std::max(28.f,typeWidth(label,13,Type::Mono)+18.f));
        ivoryKey(cx-cap*.5f,y,cap,label,lit);
    } else if(label.size()==1) {
        const int ink=label=="A"?0x155140:label=="B"?0x852615:label=="X"?0x224e72:0x855208;
        fitting(Fitting::Off,cx,cy,29.f);
        shape(art::Disc,cx,cy,20.f,20.f,lit?ink:Ink);
        text(label,cx,cy+5.25f,15.f,lit?Ivory:Champagne,Type::Mono,.5f);
    } else {
        const float cap=std::min(w,std::max(36.f,typeWidth(label,13,Type::Mono)+20.f));
        consolePlate(lit?Finish::Blue:Finish::Glass,{cx-cap*.5f,y,cap,25},1,0xffffff,5);
        fitted(label,cx,cy+4.5f,cap-10,13,lit?Ivory:Champagne,Type::Mono,.5f);
    }
}

void muteSwitch(MenuButton b,bool muted,float glow) {
    const bool hot=hover==MenuCommand::ToggleMute;
    const float cy=b.y+b.height*.5f;
    consolePlate(hot?Finish::Blue:Finish::Glass,b,1,0xffffff,6);
    pilotLamp(muted?Fitting::Amber:Fitting::Turquoise,b.x+19,cy,15,glow);
    fitted(muted?tr("音声 OFF","Sound OFF"):tr("音声 ON","Sound ON"),b.x+30+(b.width-83)*.5f,cy+5.5f,b.width-83,16,
           muted?Gold:hot?Ivory:Paper,Type::Japanese,.5f);
    controlKey(b.x+b.width-49,cy-12.5f,40,KeyLegend{"M","L3"}.label(device),hot);
}

// The key and the legend share the same hit rectangle, including on the narrow poster.
void consoleSwitch(const MenuButton& b,MenuCommand cmd,std::string_view label,
                   KeyLegend legend,bool primary=false,float size=20.f) {
    // The lit red switch is exactly what Enter/A will do. Moving
    // the lever transfers the key cap as well as the illuminated lamp.
    if(resultSelection!=MenuCommand::None) {
        primary=cmd==resultSelection;
        if(primary) legend=ConfirmKey;
        else if(cmd==MenuCommand::Launch) legend={};
    }
    const auto binding=legend.label(device);
    const bool hot=hover==cmd;
    const float pad=std::min(b.width*.105f,b.height>45.f?21.f:17.f);
    const float cy=b.y+b.height*.5f;
    consolePlate(primary?Finish::Lacquer:Finish::Blue,b,1.f,hot || primary?0xffffff:0xc7c5c3);
    // Reserve the wider of the two labels even if a different device
    // becomes active while the cursor remains over the switch.
    const float reserve=binding.empty()?0.f:std::max(typeWidth(legend.keyboard,13,Type::Mono),typeWidth(legend.gamepad,13,Type::Mono));
    const float keyW=binding.empty()?0.f:std::min(std::max(30.f,reserve+20.f),b.width*.43f);
    const float keyX=b.x+b.width-pad-keyW;
    const bool lamp=primary && b.width>=212;
    const float nameX=b.x+pad+(lamp?25.f:0.f);
    if(lamp) pilotLamp(Fitting::Amber,b.x+pad+8,cy,18.f,hot?.91f:.52f);
    fitted(label,nameX,cy+size*.34f,keyX-nameX-7.f,size,primary||hot?Ivory:Paper,Type::Japanese);
    if(binding.empty()) return;
    controlKey(keyX,cy-12.5f,keyW,binding,primary || hot);
}

void panelEmblem(float x,float y,float w,float alpha=1.f) {
    const float crest=std::min(91.f,w*.38f);
    const float mid=x+w*.5f;
    brassRule(x,mid-crest*.5f-4.f,y,alpha);
    fitting(Fitting::Wing,mid,y+1.f,crest,alpha);
    brassRule(mid+crest*.5f+4.f,x+w,y,alpha);
}
