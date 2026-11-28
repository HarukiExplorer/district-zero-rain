#include "Presentation.hpp"
#include "Game.hpp"
#include "SpriteAtlas.hpp"

#include <Tsukino/BuiltIn/BuiltInAssets.hpp>
#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Core/Math/Color.hpp>
#include <Tsukino/Core/Window.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontAsset.hpp>
#include <Tsukino/Engine/Asset/Shader/ShaderAsset.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureAsset.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>
#include <Tsukino/Renderer/Text/DynamicFontAtlas.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace neon {
namespace {
using Tsukino::Renderer::DynamicFontAtlas;
using Tsukino::Renderer::RenderResources;
using Tsukino::Renderer::SpriteQuad;
using Tsukino::Renderer::TexelRect;
using Tsukino::Renderer::TextureHandle;
constexpr float Pi = 3.14159265f;
constexpr int Ink = 0x070e16, Navy = 0x101e29, Paper = 0xf3f1e9, Ice = 0xc3d8dd;
constexpr int Muted = 0x9aafb8, Teal = 0x77eee0, Red = 0xff735e, Gold = 0xffc26d, Pink = 0xff7ac2;
constexpr float BoardX = 388, BoardY = 24, BoardZoom = 1.05f;
constexpr std::array<const char*,4> Districts{"雨の旧市街","高架環状線","天楼通信街","中枢聖堂"};
constexpr std::array<const char*,4> Routes{"OLD QUARTER","THE VIADUCT","SPIRE NETWORK","CENTRAL CORE"};
constexpr std::array<const char*,3> Phases{"反射格子","螺旋回路","終端降雨"};
constexpr std::array<const char*,3> PhaseCodes{"MIRROR LATTICE","HELIX CIRCUIT","TERMINAL RAIN"};

struct Image { TextureHandle texture; TexelRect area; };
enum class Type { Japanese, Display, Mono };

hlslpp::float4 color(int rgb, float alpha) {
    static const auto linear = [] {
        std::array<float,256> table{};
        for (int i = 0; i < 256; ++i) table[i] = Tsukino::Core::Math::Color::SrgbToLinear(i/255.f);
        return table;
    }();
    return {linear[(rgb >> 16) & 255], linear[(rgb >> 8) & 255], linear[rgb & 255], std::clamp(alpha,0.f,1.f)};
}
float wave(float t) { return .5f + .5f*std::sin(t); }
std::string digits(int value, int width = 0) {
    std::string text = std::to_string(std::max(0,value));
    if (static_cast<int>(text.size()) < width) text.insert(0,width-text.size(),'0');
    return text;
}
std::string clockText(float seconds) {
    const int s = std::max(0,static_cast<int>(seconds));
    return digits(s/60,2) + ":" + digits(s%60,2);
}
std::unique_ptr<DynamicFontAtlas> systemFont(RenderResources& resources, const char* name) {
#ifdef _WIN32
    wchar_t* windows = nullptr;
    std::size_t length = 0;
    if (_wdupenv_s(&windows, &length, L"WINDIR") != 0 || !windows) return {};
    std::filesystem::path path(windows);
    std::free(windows);
    std::ifstream input(path / L"Fonts" / name, std::ios::binary);
    if (input) {
        std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(input), {}};
        if (!data.empty()) return std::make_unique<DynamicFontAtlas>(resources,data.data(),data.size(),32.f);
    }
#endif
    return {};
}

struct FlightEffect { EventKind type; Vec2 position; float age, duration; unsigned seed; };
}

struct Presentation::Impl {
    Tsukino::EngineIntegration::EngineContext* context{};
    RenderResources* resources{};
    TextureHandle atlas;
    std::shared_ptr<Tsukino::Renderer::PipelineState> rainPipeline;
    Tsukino::Renderer::BufferHandle rainConstants;
    Tsukino::Renderer::MeshBuffer* rainQuad{};
    Vec2 pulseCenter{240,550};
    std::array<Image,7> artImages{};
    enum Art { Key, City, Bridge, Spire, Ship, Sentinel, Dawn };
    std::unique_ptr<DynamicFontAtlas> japanese, display, mono;
    std::vector<SpriteQuad> quads;
    std::vector<FlightEffect> effects;
    float clock{}, zoom{1}, originX{}, originY{}, alarm{};
    unsigned seed{};
    int layer{};

    ~Impl() {
        if (resources && atlas.IsValid()) resources->DestroyTexture(atlas);
        if (resources && rainConstants.IsValid()) resources->DestroyBuffer(rainConstants);
    }

    void init(Tsukino::ECS::Scene& scene) {
        context = &Tsukino::EngineIntegration::GetEngineContext(scene);
        resources = &context->renderer->GetResources();
        context->renderer->SetClearColor(.002f,.004f,.007f,1.f);
        auto pixels = art::pixels();
        atlas = resources->CreateTexture(art::Cell*art::Columns, art::Cell*art::Rows,
            Tsukino::GraphicsCommon::TextureFormat::RGBA8_sRGB, pixels.data(), art::Cell*art::Columns*4);
        auto font = std::static_pointer_cast<Tsukino::Asset::DynamicFontAsset>(
            context->assetManager->Get(context->builtinAssets->fonts.defaultFont));
        if (font && !font->fontFileData.empty())
            japanese = std::make_unique<DynamicFontAtlas>(*resources,font->fontFileData.data(),font->fontFileData.size(),32.f);
        display = systemFont(*resources,"yumindb.ttf");
        mono = systemFont(*resources,"consola.ttf");
        constexpr std::array<const char*,7> paths{"keyart","district","viaduct","spire","interceptor","sentinel","finale"};
        for (std::size_t i = 0; i < paths.size(); ++i) {
            const auto path = Tsukino::IO::FileSystem::GetAssetRootPath() / (std::string("Assets/Art/")+paths[i]+".png");
            auto handle = context->assetManager->Load(path);
            if (!handle.IsValid()) continue;
            auto texture = std::static_pointer_cast<Tsukino::Asset::TextureAsset>(context->assetManager->Get(handle));
            if (texture && texture->width && texture->height)
                artImages[i] = {resources->GetTexture(*texture),{0,0,static_cast<int>(texture->width),static_cast<int>(texture->height)}};
        }
        const auto shader = [&](const char* name) {
            const auto handle = context->assetManager->Load(Tsukino::IO::FileSystem::GetAssetRootPath() / "Assets/Shaders" / name);
            return std::static_pointer_cast<Tsukino::Asset::ShaderAsset>(context->assetManager->Get(handle));
        };
        const auto vs=shader("RainGlass.vs.sc"), ps=shader("RainGlass.ps.sc");
        if(vs && ps) {
            rainPipeline = resources->GetPipelineFactory()->Create(*vs,*ps,Tsukino::GraphicsCommon::VertexFormat::Sprite,
                    Tsukino::Renderer::DepthMode::None,Tsukino::Renderer::BlendMode::Opaque,Tsukino::Renderer::CullMode::None);
            rainConstants = resources->CreateUserConstantBuffer(sizeof(float)*16);
            rainQuad = resources->GetPrimitiveMesh(Tsukino::GraphicsCommon::PrimitiveType::Quad);
        }
        if(rainPipeline && rainQuad && rainConstants.IsValid())
            Tsukino::Core::Log::Info("RainGlass: city rain and refraction GPU pipeline ready.");
        else
            Tsukino::Core::Log::Warn("RainGlass: city rain pipeline unavailable. Drawing the original district artwork.");
        quads.reserve(4000);
    }

    Image tile(art::Tile id) const {
        const int x = id % art::Columns * art::Cell, y = id / art::Columns * art::Cell;
        return {atlas,{x+1,y+1,x+art::Cell-1,y+art::Cell-1}};
    }
    void image(Image img,float cx,float cy,float w,float h,int tint=0xffffff,float a=1,float angle=0) {
        if (!img.texture.IsValid() || a<=0 || w<=0 || h<=0) return;
        const float sw = static_cast<float>(img.area.right-img.area.left), sh = static_cast<float>(img.area.bottom-img.area.top);
        if (sw<=0 || sh<=0) return;
        auto& q = quads.emplace_back();
        q.texture=img.texture; q.source=img.area;
        q.x=originX+cx*zoom; q.y=originY+cy*zoom;
        q.scaleX=w*zoom/sw; q.scaleY=h*zoom/sh;
        q.originX=sw*.5f; q.originY=sh*.5f; q.rotation=angle;
        const auto c = color(tint,a);
        q.color[0]=c.x; q.color[1]=c.y; q.color[2]=c.z; q.color[3]=c.w;
    }
    void cover(Art id,float x,float y,float w,float h,float fx=.5f,float fy=.5f,float cropZoom=1,float opacity=1) {
        Image img=artImages[id];
        if (!img.texture.IsValid()) return;
        const float sw=static_cast<float>(img.area.right), sh=static_cast<float>(img.area.bottom);
        const float scale=std::max(w/sw,h/sh)*cropZoom;
        const int rw=std::max(1,static_cast<int>(w/scale)), rh=std::max(1,static_cast<int>(h/scale));
        const int u=static_cast<int>((sw-rw)*std::clamp(fx,0.f,1.f)), v=static_cast<int>((sh-rh)*std::clamp(fy,0.f,1.f));
        img.area={u,v,u+rw,v+rh};
        image(img,x+w*.5f,y+h*.5f,w,h,0xffffff,opacity);
    }
    void fitArt(Art id,art::Tile fallback,float x,float y,float w,float h,float alpha=1,float rotation=0) {
        const Image img=artImages[id];
        if (!img.texture.IsValid()) { image(tile(fallback),x,y,w,h,0xffffff,alpha,rotation); return; }
        const float scale=std::min(w/img.area.right,h/img.area.bottom);
        image(img,x,y,img.area.right*scale,img.area.bottom*scale,0xffffff,alpha,rotation);
    }
    void shape(art::Tile id,float x,float y,float w,float h,int tint,float alpha=1,float angle=0) {
        image(tile(id),x,y,w,h,tint,alpha,angle);
    }
    void rect(float x,float y,float w,float h,int tint,float alpha=1) {
        shape(art::Solid,x+w*.5f,y+h*.5f,w,h,tint,alpha);
    }
    void line(float x,float y,float xx,float yy,float width,int tint,float alpha=1) {
        const float dx=xx-x,dy=yy-y;
        shape(art::Solid,(x+xx)*.5f,(y+yy)*.5f,std::hypot(dx,dy),width,tint,alpha,std::atan2(dy,dx));
    }
    void stroke(float x,float y,float w,float h,int tint,float a=1) {
        rect(x,y,w,1,tint,a); rect(x,y+h-1,w,1,tint,a); rect(x,y,1,h,tint,a); rect(x+w-1,y,1,h,tint,a);
    }
    void text(std::string_view value,float x,float baseline,float size,int ink=Paper,Type face=Type::Japanese,
              float align=0,float opacity=1) {
        auto* font=face==Type::Mono && mono ? mono.get() : face==Type::Display && display ? display.get() : japanese.get();
        if (!font || value.empty() || opacity<=0) return;
        const float dx=align ? float(font->MeasureString(value).x)*size/32.f*align : 0;
        font->AppendStringSprites(quads,value,{originX+(x-dx)*zoom,originY+baseline*zoom},
            color(ink,opacity),{0,font->GetAscent()},size*zoom/32.f);
    }
    void code(std::string_view s,float x,float baseline,float size,int tint=Muted,float align=0) {
        text(s,x,baseline,size,tint,Type::Mono,align);
    }
    void flush(bool fieldClip=false) {
        Tsukino::Renderer::DrawCommand command{};
        command.pass=Tsukino::Renderer::RenderPass::Overlay;
        command.sortOrder=layer++;
        if (fieldClip) {
            command.hasClipRect=true;
            command.clipRect={static_cast<int>(std::floor(originX+BoardX*zoom)),static_cast<int>(std::floor(originY+BoardY*zoom)),
                static_cast<int>(std::ceil(originX+(BoardX+FieldWidth*BoardZoom)*zoom)),
                static_cast<int>(std::ceil(originY+(BoardY+FieldHeight*BoardZoom)*zoom))};
        }
        context->renderer->GetDrawQueue().PushSprites(command,quads);
        quads.clear();
    }
    void rain(float x,float y,float w,float h,int count,float time,float opacity) {
        for (int i=0;i<count;++i) {
            const float phase = std::fmod(79.f*i + (98.f+float((i*83)%196))*time, h+30.f);
            const float px=x+std::fmod(i*137.f+std::floor(i/3.f)*41.f - phase*.10f + w*2,w);
            const float py=y+phase-14.f;
            const float len=5.f+float(i*37%17);
            line(px,py,px-len*.10f,py+len,.65f+(i%4)*.19f,i%5==0?Teal:Ice,opacity*(.28f+.17f*(i%5)));
        }
    }
    void insignia(float x,float y,float size,int ink) {
        const float s=size/30.f;
        line(x,y+23*s,x+11*s,y+5*s,3*s,ink);
        line(x+7*s,y+23*s,x+18*s,y+5*s,3*s,ink);
        line(x+14*s,y+23*s,x+25*s,y+5*s,3*s,ink);
    }
    void key(float x,float y,float width,std::string_view label,int tint=Ice) {
        rect(x,y,width,22,Navy,.82f); stroke(x,y,width,22,tint,.45f);
        code(label,x+width*.5f,y+16,12,tint,.5f);
    }
    void title(int best,bool muted);
    void rails(const Game& game,int best,bool muted);
    void field(const Game& game);
    bool atmosphere(const Game& game, Art background);
    void modal(const Game& game,int best);
    void event(const Event& e);
    void render(const Game& game,float dt,int best,bool muted);
};

void Presentation::Impl::title(int best,bool muted) {
    rect(0,0,1280,720,Ink);
    cover(Key,0,0,1280,720,.55f,.48f,1.012f+.008f*wave(clock*.13f));
    shape(art::FadeX,345,360,710,720,Ink,.78f);
    shape(art::FadeY,640,650,1280,142,Ink,.85f,Pi);
    rain(0,0,1280,720,72,clock,.16f);
    insignia(66,42,32,Red);
    code("DISTRICT ZERO  /  FLIGHT DIVISION",109,65,15,Paper);
    rect(68,98,40,2,Red);
    code("NEON DANMAKU",120,103,12,Ice);
    text("零番街の",63,266,93,Paper,Type::Display);
    text("電子雨",58,389,131,Paper,Type::Display);
    rect(70,415,4,24,Red);
    code("D I S T R I C T   Z E R O   R A I N",86,435,18,Paper);
    text("雨に沈む街を抜け、中枢の番人を撃破せよ。",70,488,18,Ice);
    const float pulse=.5f+.5f*wave(clock*2.2f);
    rect(69,540,310,57,Ink,.90f);
    stroke(69,540,310,57,Red,.63f);
    rect(69,540,4,57,Red);
    key(88,557,60,"ENTER",Paper);
    text("出撃する",167,577,23,Paper);
    line(350,560,358,568,2,Red,pulse);
    line(358,568,350,576,2,Red,pulse);
    code("PAD  /  A  OR  START",70,626,13,Muted);
    rect(68,662,1144,1,Ice,.27f);
    code("BEST  "+digits(best,8),69,693,14,Ice);
    text("F11  全画面     M  音声 "+std::string(muted?"OFF":"ON")+"     ESC  終了",1210,693,14,Paper,Type::Japanese,1);
}

void Presentation::Impl::rails(const Game& g,int best,bool muted) {
    const int sector=std::clamp(g.sector,1,4)-1;
    rect(0,0,1280,720,Ink);
    cover(Key,0,0,1280,720,.5f,.5f,1.02f,.10f);
    rect(0,0,381,720,Ink,.63f);
    rect(899,0,381,720,Ink,.83f);
    // The left rail is the route; the right rail carries the player's live telemetry.
    const float lx=49, rx=931, rw=300;
    insignia(lx,39,27,Red);
    code("D I S T R I C T   Z E R O",lx+38,59,13,Ice);
    text("零番街の電子雨",lx-1,123,40,Paper,Type::Display);
    code("D I S T R I C T   Z E R O   R A I N",lx,153,12,Muted);
    rect(lx,179,293,1,Ice,.30f);
    code("FLIGHT ROUTE",lx,214,14,Teal);
    code("0"+digits(sector+1)+" / 04",342,214,13,Ice,1);
    for (int i=0;i<4;++i) {
        const float y=250.f+i*51.f;
        if (i<3) rect(lx+5,y+6,1,42,Ice,.24f);
        shape(i==sector?art::Gem:art::Disc,lx+5,y, i==sector?14.f:6.f,i==sector?14.f:6.f,
              i<sector?Teal:i==sector?Red:Muted,i>sector?.48f:1.f);
        if(i==sector) shape(art::Disc,lx+5,y,3,3,Paper);
        code("0"+digits(i+1),lx+24,y+5,13,i==sector?Red:Muted);
        text(Districts[i],lx+56,y+5,17,i==sector?Paper:Muted);
        code(Routes[i],lx+57,y+21,10,i==sector?Ice:Muted);
    }
    const float previewY=471.f;
    cover(Key,lx,previewY,292,122,.88f,.35f,1.28f);
    shape(art::FadeX,lx+128,previewY+61,256,122,Ink,.91f);
    stroke(lx,previewY,292,122,Ice,.35f);
    code("PILOT / 01",lx+14,previewY+31,13,Teal);
    text("迎撃機",lx+14,previewY+76,25,Paper,Type::Display);
    code("INTERCEPTOR",lx+14,previewY+99,12,Ice);
    rect(lx,636,292,1,Ice,.25f);
    code("FLIGHT TIME",lx,663,12,Muted);
    code(clockText(g.elapsed),341,669,24,Paper,1);

    code("S C O R E",rx,57,16,Teal);
    code(digits(g.player.score,8),rx-2,111,49,Paper);
    code("BEST",rx,144,14,Muted);
    code(digits(std::max(best,g.player.score),8),rx+rw,146,20,Ice,1);
    rect(rx,173,rw,1,Ice,.29f);
    text("残機",rx,214,20,Paper);
    code("HULL",rx+53,213,12,Muted);
    for(int i=0;i<3;++i) {
        const bool live=i<g.player.lives;
        const float ax=rx+rw-85+i*31.f;
        shape(art::Fighter,ax,207,24,27,live?0xf2fffa:0x63707e,live?1.f:.46f);
    }
    text("ボム",rx,264,20,Paper);
    code("PULSE",rx+53,263,12,Muted);
    for(int i=0;i<3;++i) {
        const float ax=rx+rw-85+i*31.f;
        shape(art::Gem,ax,257,17,22,i<g.player.bombs?Gold:0x52616b);
        shape(art::Gem,ax,257,8,11,i<g.player.bombs?Paper:Navy);
    }
    rect(rx,292,rw,1,Ice,.29f);
    code("GRAZE",rx,327,15,Teal);
    code(digits(g.player.grazes,4),rx+rw,333,32,Paper,1);
    text("敵弾のそばをかすめて加点",rx,359,15,Muted);
    rect(rx,389,rw,1,Ice,.26f);
    code("FLIGHT CONTROLS",rx,425,14,Teal);
    const auto binding=[&](float y,std::string_view button,std::string_view action,std::string_view pad) {
        key(rx,y,72,button); text(action,rx+83,y+16,15,Ice); code(pad,rx+rw,y+16,12,Muted,1);
    };
    binding(446,"WASD","移動・矢印キー","STICK / D-PAD");
    binding(480,"Z / SPC","ショット","PAD A");
    binding(514,"SHIFT","低速・判定表示","PAD LB");
    binding(548,"X","ボム","PAD B");
    binding(582,"ESC / P","ポーズ","PAD START");
    rect(rx,636,rw,1,Ice,.25f);
    code(muted?"M  SOUND OFF":"M  SOUND ON",rx,663,12,Muted);
    code("F11  FULLSCREEN",rx+rw,663,12,Muted,1);
    // Bracket the field without obscuring bullet trajectories near the edge.
    stroke(BoardX-2,BoardY-2,FieldWidth*BoardZoom+4,FieldHeight*BoardZoom+4,Ice,.56f);
    for(float x:{BoardX-3,BoardX+FieldWidth*BoardZoom+1}) {
        rect(x,BoardY-3,2,37,Teal); rect(x,BoardY+FieldHeight*BoardZoom-34,2,37,Teal);
    }
}

void Presentation::Impl::event(const Event& e) {
    float duration{};
    switch(e.kind) {
    case EventKind::Start: effects.clear(); alarm=0; return;
    case EventKind::PlayerHit: duration=.82f; alarm=.42f; break;
    case EventKind::Destroy: duration=.41f; break;
    case EventKind::Graze: duration=.28f; break;
    case EventKind::Bomb: duration=.75f; pulseCenter=e.pos; break;
    default: return;
    }
    effects.push_back({e.kind,e.pos,0,duration,++seed});
}

bool Presentation::Impl::atmosphere(const Game& g,Art background) {
    const auto& img=artImages[background];
    if(!rainPipeline || !rainQuad || !rainConstants.IsValid() || !img.texture.IsValid()) return false;
    const float sw=static_cast<float>(context->window->GetWidth()),sh=static_cast<float>(context->window->GetHeight());
    const float cw=FieldWidth*zoom,ch=FieldHeight*zoom;
    const float aspect=static_cast<float>(img.area.right)/img.area.bottom, target=FieldWidth/FieldHeight;
    const float cropX=std::min(1.f,target/aspect)*.94f,cropY=std::min(1.f,aspect/target)*.94f;
    const float bomb=std::clamp(g.bombFlash/.65f,0.f,1.f);
    const std::array<float,16> values{
        originX*2/sw-1,1-originY*2/sh,cw*2/sw,-ch*2/sh,
        g.elapsed,static_cast<float>(g.sector),std::clamp(alarm/.42f,0.f,1.f),bomb,
        pulseCenter.x/FieldWidth,pulseCenter.y/FieldHeight,g.sector==4?1.f:0.f,
        g.sectorTime*(g.sector==2?.065f:g.sector==4?.018f:.043f),
        cropX,cropY,0,0
    };
    resources->UpdateUserConstantBuffer(rainConstants,values.data(),sizeof(values));
    auto& queue=context->renderer->GetDrawQueue();
    auto& material=queue.AllocMaterial();
    material.SetPipeline(rainPipeline.get());
    material.SetTexture(img.texture);
    material.SetSampler(Tsukino::GraphicsCommon::SamplerType::LinearClamp);
    Tsukino::Renderer::DrawCommand cmd{};
    cmd.pass=Tsukino::Renderer::RenderPass::Overlay;
    cmd.sortOrder=layer++;
    cmd.transform=Tsukino::Core::Math::matrix::identity();
    cmd.material=&material; cmd.mesh=rainQuad;
    cmd.userConstantBuffer=rainConstants;
    queue.Push(cmd);
    return true;
}

void Presentation::Impl::field(const Game& g) {
    const float originalX=originX, originalY=originY, originalZoom=zoom;
    originX+=BoardX*zoom; originY+=BoardY*zoom; zoom*=BoardZoom;
    const int sector=std::clamp(g.sector,1,4);
    const int phase=std::clamp(g.bossPhase,1,3)-1;
    const float t=g.elapsed;
    const Art background=sector==1?City:sector==2?Bridge:Spire;
    if(atmosphere(g,background)) {
        rain(0,0,480,640,21,t,.17f);
    } else {
        rect(0,0,480,640,0x112732);
        cover(artImages[background].texture.IsValid()?background:City,0,0,480,640,.49f+.16f*std::sin(t*.043f),
              .52f+.46f*std::cos(t*.085f),1.13f);
        rect(0,0,480,640,sector==4?0x241020:Ink,sector==4?.40f:.39f);
        rain(0,0,480,640,68,t,.28f);
    }
    shape(art::FadeY,240,34,480,70,Ink,.70f);
    shape(art::FadeY,240,611,480,60,Ink,.65f,Pi);

    for(const auto& s:g.shots) {
        const float a=std::atan2(s.velocity.y,s.velocity.x)+Pi*.5f;
        shape(art::Needle,s.pos.x,s.pos.y+5,7,32,Teal,.56f,a);
        shape(art::Needle,s.pos.x,s.pos.y,3.3f,20,0xdefff8,.98f,a);
    }
    for(const auto& e:g.enemies) {
        const float x=e.pos.x,y=e.pos.y;
        if(e.kind==EnemyKind::Boss) {
            const int accent=phase==0?Pink:phase==1?0xcaa0ff:Red;
            shape(art::Halo,x,y,180,116,accent,.38f);
            for(int i:{-1,1}) {
                shape(art::Halo,x+i*49,y-2,30,44,accent,.47f);
                shape(art::Ring,x+i*47,y+1,17,17,accent,.66f);
            }
            fitArt(Sentinel,art::Crown,x,y,163,115);
            shape(art::Halo,x,y,30,30,accent,.50f+.33f*wave(t*7));
            if(e.flash>0) shape(art::Disc,x,y,13,13,Paper,e.flash*8.f);
        } else {
            const art::Tile drone=e.kind==EnemyKind::Scout?art::Scout:e.kind==EnemyKind::Relay?art::Relay:art::Lancer;
            const float span=e.radius*2.9f;
            const int accent=e.kind==EnemyKind::Scout?Pink:e.kind==EnemyKind::Relay?Red:0xcf9df3;
            shape(art::Halo,x,y,span*1.3f,span,accent,.21f);
            const float bank=.075f*std::sin(e.age*2.5f+e.variant);
            shape(drone,x,y,span,span,0xffffff,1,bank);
            if(e.flash>0) shape(art::Halo,x,y,span*.82f,span*.82f,Paper,std::min(1.f,e.flash*11.f));
        }
    }
    const auto& p=g.player;
    if(p.lives>0) {
        const float x=p.pos.x,y=p.pos.y;
        const float thrust=(p.firing?1.f:.67f)*(.82f+.22f*wave(t*39));
        for(int side:{-1,1}) {
            shape(art::Needle,x+side*6.f,y+14,6,25*thrust,Teal,.56f);
            shape(art::Needle,x+side*6.f,y+12,2.5f,18*thrust,0xdeffff,.88f);
        }
        const float alpha=p.invulnerable>0?.52f+.48f*wave(t*17):1;
        fitArt(Ship,art::Fighter,x,y,36,42,alpha);
        if(p.invulnerable>0) {
            shape(art::Ring,x,y,43,43,Teal,.26f+.19f*wave(t*13));
        }
        if(p.focused) {
            shape(art::Ring,x,y,39,39,Teal,.70f);
            for(int i=0;i<4;++i) {
                const float a=t*.85f+i*Pi*.5f;
                line(x+18*std::cos(a),y+18*std::sin(a),x+24*std::cos(a),y+24*std::sin(a),1.2f,Ice);
            }
        }
    }
    // Keep hostile cores on top of ship art, fire and explosions even in dense patterns.
    for(const auto& e:effects) {
        const float u=std::clamp(e.age/e.duration,0.f,1.f), fade=1-u;
        const float x=e.position.x,y=e.position.y;
        if(e.type==EventKind::Bomb) {
            const float d=30+u*1550;
            shape(art::Ring,x,y,d,d,Teal,.48f*fade);
            shape(art::Ring,x,y,d*.88f,d*.88f,Paper,.22f*fade);
        } else if(e.type==EventKind::Graze) {
            shape(art::Ring,x,y,7+u*26,7+u*26,Gold,.85f*fade);
            for(int i=0;i<3;++i) {
                const float a=e.seed*1.3f+i*2.1f;
                line(x+5*std::cos(a),y+5*std::sin(a),x+(7+12*u)*std::cos(a),y+(7+12*u)*std::sin(a),1,Gold,fade);
            }
        } else {
            const bool playerHit=e.type==EventKind::PlayerHit;
            const float span=playerHit?92.f:48.f;
            shape(art::Halo,x,y,span*(.4f+u),span*(.4f+u),playerHit?Teal:Gold,fade*.75f);
            shape(art::Ring,x,y,span*(u+.05f),span*(u+.05f),playerHit?Teal:Red,fade*.66f);
            for(int i=0;i<(playerHit?17:10);++i) {
                const float a=i*2.4f+e.seed*.87f, r=span*(.10f+.76f*u)*(.48f+.11f*(i%5));
                const float xx=x+std::cos(a)*r, yy=y+std::sin(a)*r+u*u*8;
                line(xx,yy,xx+std::cos(a)*(4+8*fade),yy+std::sin(a)*(4+8*fade),1.4f,playerHit?Teal:(i%2?Gold:Red),fade);
            }
        }
    }
    for(const auto& b:g.bullets) {
        const float x=b.pos.x,y=b.pos.y,r=b.radius;
        const float angle=std::atan2(b.velocity.y,b.velocity.x);
        const float dx=std::cos(angle),dy=std::sin(angle);
        const bool orb=b.kind==BulletKind::Orb, gem=b.kind==BulletKind::Diamond;
        const int pigment=orb?0xff5398:gem?0xffa144:0xeb89ff;
        const float halo=(orb?5.9f:5.2f)*r;
        shape(art::Halo,x,y,halo,halo,pigment,.52f);
        if(!orb) {
            const float tail=gem?11.f:15.f;
            shape(art::Needle,x-dx*tail*.44f,y-dy*tail*.44f,r*1.55f,tail+4,pigment,.51f,angle-Pi*.5f);
        }
        const auto form=orb?art::Disc:gem?art::Gem:art::Needle;
        const float a=gem?angle+.32f:angle-Pi*.5f;
        const float w=r*(orb?2.95f:2.6f),h=r*(orb?2.95f:gem?3.48f:3.9f);
        shape(form,x,y,w,h,pigment,.99f,a);
        shape(form,x,y,w*.52f,h*.57f,orb?0xffecf6:0xffefd1,1,a);
    }
    if(p.lives>0 && p.focused) {
        shape(art::Disc,p.pos.x,p.pos.y,8.5f,8.5f,0x141c28);
        shape(art::Disc,p.pos.x,p.pos.y,PlayerHitRadius*2,PlayerHitRadius*2,Paper);
    }
    if(g.bombFlash>0) {
        rect(0,0,480,640,Teal,.085f*g.bombFlash/.65f);
    }
    if(alarm>0) {
        shape(art::FadeX,34,320,68,640,Red,alarm);
        shape(art::FadeX,446,320,68,640,Red,alarm,Pi);
    }
    const auto boss=std::find_if(g.enemies.begin(),g.enemies.end(),[](const Enemy& e){return e.kind==EnemyKind::Boss;});
    if(boss!=g.enemies.end()) {
        rect(12,10,456,32,Ink,.85f);
        code("SENTINEL  /  "+std::string(PhaseCodes[phase]),20,28,12,Paper);
        code("P0"+digits(phase+1),458,28,12,Red,1);
        rect(18,35,444,3,0x34424c);
        rect(18,35,444.f*std::max(0,boss->hp)/boss->maxHp,3,Pink);
        for(int i=1;i<3;++i) rect(17+i*148.f,33,2,7,Ink);
    }
    const float banner=sector==4?g.phaseBreak:std::max(0.f,2.25f-g.sectorTime);
    if(banner>0 && g.screen==Screen::Playing) {
        const float a=std::clamp(banner*2.4f,0.f,1.f);
        const float by=190;
        rect(60,by,360,79,Ink,.82f*a);
        rect(60,by,3,79,sector==4?Pink:Red,a);
        code(sector==4?"SENTINEL  /  PHASE 0"+digits(phase+1):"A P P R O A C H   /   0"+digits(sector),240,by+23,12,sector==4?Pink:Teal,.5f);
        text(sector==4?Phases[phase]:Districts[sector-1],240,by+61,30,Paper,Type::Display,.5f,a);
    }
    originX=originalX; originY=originalY; zoom=originalZoom;
    flush(true);
}

void Presentation::Impl::modal(const Game& g,int best) {
    const bool victory=g.screen==Screen::Victory;
    if(g.screen==Screen::Paused) {
        rect(0,0,1280,720,Ink,.71f);
        const float x=399,y=218,w=482,h=280;
        rect(x,y,w,h,Navy,.98f); stroke(x,y,w,h,Ice,.45f);
        rect(x,y,63,3,Teal);
        code("F L I G H T   P A U S E D",640,266,13,Teal,.5f);
        text("一時停止",640,332,48,Paper,Type::Display,.5f);
        rect(463,361,354,1,Ice,.31f);
        key(508,388,78,"ESC / P"); text("戦闘に戻る",603,406,19,Paper);
        key(508,432,78,"Q"); text("タイトルへ",603,450,18,Muted);
        return;
    }
    if(victory) {
        rect(0,0,1280,720,Ink);
        cover(artImages[Dawn].texture.IsValid()?Dawn:Key,0,0,1280,720,.5f,.5f);
        shape(art::FadeX,360,360,720,720,Ink,.94f);
        shape(art::FadeY,640,658,1280,124,Ink,.82f,Pi);
    } else {
        rect(0,0,1280,720,Ink);
        cover(Key,514,0,766,720,.86f,.40f,1.08f,.70f);
        shape(art::FadeX,675,360,324,720,Ink);
    }
    const int accent=victory?Teal:Red;
    insignia(69,44,31,accent);
    code(victory?"DISTRICT ZERO  /  SIGNAL RESTORED":"DISTRICT ZERO  /  SIGNAL LOST",109,66,15,Ice);
    code(victory?"M I S S I O N   C L E A R":"F L I G H T   R E P O R T",73,176,16,accent);
    text(victory?"夜明けの帰還":"通信途絶",68,267,victory?69.f:78.f,Paper,Type::Display);
    text(victory?"雨が上がり、零番街に朝が戻った。":"機体の信号を喪失。再出撃が可能です。",74,315,19,Ice);
    rect(74,353,491,1,Ice,.37f);
    code("FINAL SCORE",74,388,14,accent);
    code(digits(g.player.score,8),70,450,61,Paper);
    code("BEST       "+digits(std::max(g.player.score,best),8),75,492,17,Ice);
    code("GRAZE      "+digits(g.player.grazes,4),75,520,16,Ice);
    code("TIME       "+clockText(g.elapsed),75,547,16,Ice);
    rect(74,587,262,51,Navy,.9f); stroke(74,587,262,51,accent,.67f); rect(74,587,3,51,accent);
    key(91,602,61,"ENTER"); text("再出撃",172,621,21,Paper);
    text("ESC  タイトルへ",74,684,15,Ice);
}

void Presentation::Impl::render(const Game& game,float dt,int best,bool muted) {
    if (!context || !context->window) return;
    const float w=static_cast<float>(context->window->GetWidth()),h=static_cast<float>(context->window->GetHeight());
    if(w<=0 || h<=0) return;
    dt=std::clamp(dt,0.f,.1f);
    clock+=dt;
    if(game.screen!=Screen::Paused) {
        for(auto& e:effects) e.age+=dt;
        std::erase_if(effects,[](const auto& e){return e.age>=e.duration;});
        alarm=std::max(0.f,alarm-dt);
    }
    zoom=std::min(w/1280.f,h/720.f);
    originX=(w-1280*zoom)*.5f; originY=(h-720*zoom)*.5f;
    quads.clear(); layer=0;
    if(game.screen==Screen::Title) {
        title(best,muted);
    } else if(game.screen==Screen::Victory || game.screen==Screen::GameOver) {
        modal(game,best);
    } else {
        rails(game,best,muted); flush();
        field(game);
        if(game.screen!=Screen::Playing) modal(game,best);
    }
    flush();
}

Presentation::Presentation() = default;
Presentation::~Presentation() = default;
void Presentation::initialize(Tsukino::ECS::Scene& scene) {
    impl_=std::make_unique<Impl>();
    impl_->init(scene);
}
void Presentation::onEvent(const Event& event) { if(impl_) impl_->event(event); }
void Presentation::draw(const Game& game,float realDeltaSeconds,int bestScore,bool muted) {
    if(impl_) impl_->render(game,realDeltaSeconds,bestScore,muted);
}
} // namespace neon
