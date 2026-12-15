// Physical controls are drawn in logical pixels, separately from their
// type. Keep the four corners round even on the longest radio or key cap.
enum class Finish { Blue, Lacquer, Glass, Ceramic, Case };
enum class Fitting { Wing, Dial, Gear, Knob, Amber, Turquoise, Ruby, Off };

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
    constexpr std::array<TexelRect,8> cuts{{
        {19,24,1236,411}, {7,430,414,852}, {415,430,836,852}, {843,430,1247,852},
        {8,895,297,1196}, {323,895,610,1196}, {636,895,925,1196}, {951,895,1241,1196}
    }};
    auto sheet=artwork(ConsoleInstruments);
    sheet.area=cuts[int(id)];
    image(sheet,x,y,width,id==Fitting::Wing?width*.318f:width,tint,alpha,rotation);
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
