#include "Presentation.hpp"
#include "MessageRows.hpp"
#include "BossHealthBar.hpp"
#include "BarrageLight.hpp"
#include "CampaignDialogue.hpp"
#include "DistrictBosses.hpp"
#include "DistrictMidbosses.hpp"
#include "DroneFlight.hpp"
#include "Game.hpp"
#include "FlightCinematic.hpp"
#include "OldQuarterRail.hpp"
#include "InterceptorFlight.hpp"
#include "InterceptorWake.hpp"
#include "FlightLayout.hpp"
#include "ReentryLayout.hpp"
#include "Menu.hpp"
#include "PilotPreview.hpp"
#include "TechniquePreview.hpp"
#include "SignatureMounts.hpp"
#include "Pilots.hpp"
#include "SpriteAtlas.hpp"
#include "WarningStroke.hpp"

#include <Tsukino/BuiltIn/BuiltInAssets.hpp>
#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Core/Math/Color.hpp>
#include <Tsukino/Core/Utf8.hpp>
#include <Tsukino/Core/Window.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontAsset.hpp>
#include <Tsukino/Engine/Asset/Shader/ShaderAsset.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureAsset.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureLoader.hpp>
#include <Tsukino/Engine/Asset/Util/AssetHandleGenerator.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>
#include <Tsukino/Renderer/Text/DynamicFontAtlas.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <initializer_list>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

namespace neon {
namespace {
using Tsukino::Renderer::DynamicFontAtlas;
using Tsukino::Renderer::RenderResources;
using Tsukino::Renderer::SpriteQuad;
using Tsukino::Renderer::TexelRect;
using Tsukino::Renderer::TextureHandle;
constexpr float Pi = 3.14159265f;
constexpr float RadioFadeEnd = .20f;  // Fraction of the camera return used to clear the portraits.
// Street projection, bomb ignition and strikes, then the wreck's light on the pavement.
constexpr std::size_t StreetConstants = 9 * 4;
constexpr std::size_t RainWreckOffset = StreetConstants + 4 + 8 * std::tuple_size_v<decltype(BombAttack::strikes)>;
constexpr std::size_t RainRailOffset = RainWreckOffset+8;
constexpr std::size_t RainConstants = RainRailOffset+8;
static_assert(RainConstants==96); // RainGlass, Canopy and StationMarkers share the screen quad.
constexpr int Ink = 0x070e16, Navy = 0x101e29, Paper = 0xf3f1e9, Ice = 0xc3d8dd;
constexpr int Muted = 0x9aafb8, Teal = 0x77eee0, Red = 0xff735e, Gold = 0xffc26d, Pink = 0xff7ac2;
constexpr int Brass = 0xd2aa73, Champagne = 0xf3cf91, Ivory = 0xfff1cf;
constexpr int Vermilion = 0xf34c48, ArcBlue = 0x7ee6fa, PowerGreen = 0xaeefa0;

struct DifficultyCaption { Phrase hint; int accent; };
constexpr std::array<DifficultyCaption,allDifficulties.size()> difficultyCaptions{{
    {{"ゆっくりした弾。広い隙間で回避に慣れる","Learn to dodge in wide, slow waves."}, Teal},
    {{"予兆を読み、弾の間に進路を見つける","Read the cues and slip through."}, ArcBlue},
    {{"増援を撃ち、速くなる弾を先読みする","Faster shots and reinforcements."}, Gold},
    {{"増援の側面射撃と、幾重もの弾列を抜ける","Weave through flanking volleys."}, Red},
    {{"封鎖巡機を突破し、交差する弾筋を読む","Break the Warden line under crossfire."}, Pink}
}};

Tsukino::Renderer::ClipRect clipRect(const FlightRect& area) {
    return {static_cast<int>(area.x),static_cast<int>(area.y),
            static_cast<int>(area.x+area.width),static_cast<int>(area.y+area.height)};
}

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
float ease(float t) {
    t = std::clamp(t, 0.f, 1.f);
    return t*t*(3.f-2.f*t);
}
float districtCardY(float width) {
    return FieldHeight*std::lerp(.47f,.34f,ease((width-346.f)/48.f));
}
int bulletInk(BulletKind kind,int sector) {
    return art::districtInk(kind,sector);
}
int signatureInk(BossSignature kind) {
    return kind==BossSignature::None ? Paper : art::projectileInk(BulletKind::Orb,kind);
}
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
    std::ifstream input(path / L"Fonts" / name, std::ios::binary | std::ios::ate);
    const auto bytes=static_cast<std::streamoff>(input.tellg());
    if(bytes>0 && input.seekg(0)) {
        std::vector<std::uint8_t> data(static_cast<std::size_t>(bytes));
        if(input.read(reinterpret_cast<char*>(data.data()),bytes))
            return std::make_unique<DynamicFontAtlas>(resources,data.data(),data.size(),32.f);
    }
#endif
    return {};
}

struct FlightEffect {
    EventKind type;
    Vec2 position;
    float age, duration;
    unsigned seed;
    int value;
    std::uint32_t relayId;
    int bossPhase;
    EnemyKind target;
    std::optional<HullBreak> hullBreak;
    float contactAngle{};
    std::optional<DroneBreak> droneBreak;
    PatrolLamps patrol;
    bool boostedCut{};
    Vec2 echoTarget{};
};

enum class Crew { Nagi, Kai, Mio, Sakaki };
struct Transmission { Crew crew; Phrase words; };
struct DistrictBrief {
    Phrase name;
    Transmission first, reply;
    int accent;
};
constexpr std::array<DistrictBrief, ExtraSector> districts{{
    {{"雨の旧市街","Old Quarter"}, {Crew::Kai,{"旧市街に入るよ。上から前照灯は見えるかい？","Entering Old Quarter. See my headlight?"}},
        {Crew::Nagi,{"見えてる。甲斐さん、そのまま。屋根を追っていくよ。","Got you, Kai. Hold steady. I'll follow the roof."}}, Teal},
    {{"高架環状線","The Viaduct"}, {Crew::Kai,{"高架に入った。澪が沿線電話を直してる。","On the viaduct. Mio's fixing the line."}},
        {Crew::Nagi,{"白い輪の中で速度を落とせば、澪に届くね。","I can reach her if I slow in the white ring."}}, Gold},
    {{"天楼通信街","Spire Network"}, {Crew::Kai,{"分岐で停めた。どのホームでみんなを拾う？","At the fork. Which platform do we take?"}},
        {Crew::Nagi,{"塔から現場を呼んでみる。そこで待ってて。","I'll call from the tower. Wait there."}}, 0xc8aeec},
    {{"潮門変電所","Tideworks"}, {Crew::Kai,{"黄色いクレーン、中央のホームだな。","Yellow crane. Center platform, right?"}},
        {Crew::Nagi,{"地下の受信灯だ。輪の中で減速すれば榊さんを呼べる。","A signal below. Slow in the ring to call Sakaki."}}, 0xeab981},
    {{"中枢聖堂","Central Cathedral"}, {Crew::Kai,{"夜勤班は乗った。水位標の白線が沈んだぞ。","Night crew aboard. Water's past white!"}},
        {Crew::Nagi,{"扉を下ろせるのは赤線まで。榛名機は聖堂へ。","We have until red. Haruna's at the Cathedral."}}, Red},
    {{"暁の観測環","Dawn Observatory"}, {Crew::Mio,{"観測環の外輪に青い灯がひとつ。律花さんの測星儀だよ。","Blue light on the rim. Rikka's astrolabe."}},
        {Crew::Nagi,{"見えた。記録が一周する前に追いつく。","Got it. I'll catch her before the next turn."}}, 0xf4c681}
}};
constexpr std::array<Phrase,4> crewNames{{
    {"凪  /  迎撃機","Nagi  /  Pilot"}, {"甲斐  /  運転士","Kai  /  Driver"}, {"澪  /  通信技師","Mio  /  Comms"}, {"榊  /  変電所長","Sakaki  /  Chief"}
}};
// What the pilot hears as the signal is lost over each district.
constexpr std::array<Phrase,ExtraSector> lostSignal{{
    {"踏切の赤が、雨の向こうにひとつ残った。","One red light lingers at the crossing in the rain."},
    {"橋脚の明かりが遠のく。架線のうなりが消えた。","The bridge lights fade. The wires fall quiet."},
    {"塔から、同じ呼び出しがもう一度返ってくる。","The tower echoes the same call once more."},
    {"黄色いクレーンの下で、合図の灯が雨ににじんだ。","A lamp blurs in the rain under the yellow crane."},
    {"水門はまだ見える。甲斐を呼ぶ声は雨に消えた。","The gate is still in sight. The rain swallows Kai's name."},
    {"霧の上で、観測針が昨日の目盛りに戻った。","Above the fog, the needle slips back a day."}
}};

std::string_view firstCharacters(std::string_view text,int count) {
    std::size_t at=0;
    while (at<text.size() && count>0) {
        at+=firstGlyph(text.substr(at)).size();
        --count;
    }
    return text.substr(0,at);
}
int speakerInk(Speaker speaker) {
    if (const int sector=bossSpeakerSector(speaker)) return bossFor(sector).accent;
    if (const int sector=midbossSpeakerSector(speaker)) return midbossFor(sector).accent;
    if (speaker==Speaker::Kohaku) return pilotInfo(Pilot::Kohaku).accent;
    if (speaker==Speaker::Shion) return pilotInfo(Pilot::Shion).accent;
    return speaker==Speaker::Nagi?Teal:Gold;
}

}

struct Presentation::Impl {
    Tsukino::EngineIntegration::EngineContext* context{};
    RenderResources* resources{};
    TextureHandle atlas;
    bool artworkFailed{};
    std::shared_ptr<Tsukino::Renderer::PipelineState> rainPipeline;
    Tsukino::Renderer::BufferHandle rainConstants;
    Tsukino::Renderer::MeshBuffer* rainQuad{};
    std::shared_ptr<Tsukino::Renderer::PipelineState> canopyPipeline;
    std::shared_ptr<Tsukino::Renderer::PipelineState> stationPipeline;
    Tsukino::Renderer::BufferHandle stationConstants;
    FlightCamera camera;
    BarrageLight streetLight;
    float meterTime{};
    std::shared_ptr<Tsukino::Renderer::PipelineState> airframePipeline;
    Tsukino::Renderer::BufferHandle airframeConstants;
    std::array<Tsukino::Renderer::MeshBuffer,pilots.size()> airframeMeshes{};
    std::shared_ptr<Tsukino::Renderer::PipelineState> facadeDepthPipeline;
    std::shared_ptr<Tsukino::Renderer::PipelineState> facadePipeline;
    Tsukino::Renderer::BufferHandle facadeConstants;
    Tsukino::Renderer::BufferHandle reflectionConstants;
    struct StreetSection {
        Tsukino::Renderer::MeshBuffer mesh;
        YardExtent extent;
    };
    std::array<std::array<StreetSection,YardSections>,ExtraSector> facades{};
    enum Art { Key, RainQuarter, City, Bridge, Spire, Ship, Sentinel, Dawn, ScoutArt, LancerArt, RelayArt,
        Tideworks, RelayFaces, NagiStanding, RitsuStanding, IoriStanding, DistantSkyline, FacadeSheet, RoofSheet,
        KohakuPortrait, ShionPortrait, KohakuStanding, ShionStanding, HoundPilot, RavenPilot, ReverbPilot,
        UndertowPilot, SentinelPilot, DistrictWardens, MidPilot1, MidPilot2, MidPilot3, MidPilot4, MidPilot5,
        MidbossAirframes, BossDroneAirframes, LeveeStation, SeventhCar, EscortTrack, BlockadeWarden,
        RikkaStanding, SaeStanding, ObservatoryAirframes, ObservatoryRoad, ObservatoryHorizon, KiteHull, EchoHull, TapeSleeve, FlightHangar,
        SidingClear, ViaductClear, ReceiverClear, BootsClear, GateClear, ChartClear,
        ConsolePlates, ConsoleInstruments, ConsoleColumns, ConsoleControls, ConsoleWireless, StationBadges, NavigationBezel, FlightLogbook, StationSignals, ConsoleHousing,
        YardPavement,
        CrossingFloor, ViaductFloor, RelayFloor, SluiceFloor, NaveFloor,
        QuarterHorizon, ViaductHorizon, RelayHorizon, SluiceHorizon, CathedralHorizon, ObservatoryFloor, ReceiverCheck, ServiceCaps, SupplyCaps, ArtCount };
    static constexpr std::array<Art,ExtraSector> backgrounds{RainQuarter,Bridge,City,Tideworks,Spire,ObservatoryRoad};
    struct DistrictScenery { Art floor, horizon; };
    static constexpr std::array<DistrictScenery,ExtraSector> scenery{{
        {CrossingFloor,QuarterHorizon},{ViaductFloor,ViaductHorizon},{RelayFloor,RelayHorizon},
        {SluiceFloor,SluiceHorizon},{NaveFloor,CathedralHorizon},{ObservatoryFloor,ObservatoryHorizon}
    }};
    static constexpr std::array<Art,ExtraSector> enemyPilots{HoundPilot,RavenPilot,ReverbPilot,UndertowPilot,SentinelPilot,SaeStanding};
    static constexpr std::array<Art,ExtraSector> midbossPilots{MidPilot1,MidPilot2,MidPilot3,MidPilot4,MidPilot5,RikkaStanding};
    std::array<Image, ArtCount> artImages{};
    std::array<int,ExtraSector> streetsReady{};
    std::array<bool,ArtCount> artRequested{};
    Language language{Language::Japanese};
    std::unique_ptr<DynamicFontAtlas> japanese, display, mono;
    std::vector<SpriteQuad> quads;
    std::vector<FlightEffect> effects;
    // Hostile rounds as the last frame showed them, and those a phase break, technique
    // or hit has since withdrawn. They open in a wave from where the order was given.
    struct SeenRound { Vec2 pos; float radius; int ink; bool guardian; };
    struct WithdrawnRound { Vec2 pos; float radius; int ink; float delay; };
    std::vector<SeenRound> seenRounds;
    std::array<SignatureMounts,2> namedMounts;
    std::vector<WithdrawnRound> withdrawn;
    float seenAt{-1.f}, withdrawnAge{}, withdrawnEnd{};
    static constexpr float WithdrawnPop=.26f;
    static constexpr float WaveSpeed=2100.f;
    PilotPreview pilotPreview;
    float seatAge{};
    TechniquePreview techniquePreview;
    float clock{}, zoom{1}, originX{}, originY{}, alarm{}, cinematicRainTime{};
    Screen renderedScreen{Screen::Title};
    float canopyFocus{},difficultyPressure{};
    float reportAge{}, leverAt{};
    Setting inspection{Setting::Count};
    int inspectionStep{-1};
    float inspectionAge{},glassShownAt{};
    std::array<float,2> pressureReadings{};
    TitleAction lastLever{TitleAction::Campaign};
    float powerFlash{};
    float linkFlash{};
    float extendFlash{},restockFlash{},chipFlash{};
    int chipValue{};
    float lastFlyTime{-1.f}, lastFieldWidth{}, bank{}, gunFlare{}, wingFlare{}, wingOpening{};
    Vec2 lastFlyPosition{}, exhaustDrift{};
    InterceptorWake wakeHistory;
    unsigned seed{};
    int layer{};
    int musicLevel{10}, effectsLevel{10};
    MenuCommand hover{MenuCommand::None},resultSelection{MenuCommand::None};
    int hoverMark{-1};
    PromptDevice device{PromptDevice::Keyboard};
    bool fullscreen{};
    MenuCommand pressedKey{};
    int dialogueScene{}, lastDialogueLine{-1};
    float dialogueOpacity{};
    float lineAge{}, dialogueEnteredAt{}, stationReversedAt{-1.f};
    float shake{}, shakePower{};     // Remaining seconds and peak offset of the field camera shake.
    BossDamageTrace damageTrace{};
    int seenBossPhase{};
    float bossClock{};               // Seconds since the boss entered its current phase.

    void kick(float seconds,float power) {
        if (shake<=0) shakePower=0;
        shake=std::max(shake,seconds);
        shakePower=std::max(shakePower,power);
    }
    void withdrawRounds(Vec2 origin,bool guardianOnly) {
        // Only rounds that were on the glass a moment ago can be seen leaving it.
        if(clock-seenAt>.2f) return;
        constexpr std::size_t Budget=400;
        std::size_t eligible=0;
        for(const auto& round:seenRounds)
            if(!guardianOnly || round.guardian) ++eligible;
        if(!eligible) return;
        withdrawn.clear();
        withdrawnAge=withdrawnEnd=0.f;
        // Past the budget, keep an even sample so the densest fields still read as one wave.
        const std::size_t kept=std::min(eligible,Budget);
        std::size_t index=0;
        for(const auto& round:seenRounds) {
            if(guardianOnly && !round.guardian) continue;
            const bool keep=(index+1)*kept/eligible>index*kept/eligible;
            ++index;
            if(!keep) continue;
            const float delay=std::hypot(round.pos.x-origin.x,round.pos.y-origin.y)/WaveSpeed;
            withdrawn.push_back({round.pos,round.radius,round.ink,delay});
            withdrawnEnd=std::max(withdrawnEnd,delay+WithdrawnPop);
        }
    }

    ~Impl() {
        if (resources && atlas.IsValid()) resources->DestroyTexture(atlas);
        if (resources && rainConstants.IsValid()) resources->DestroyBuffer(rainConstants);
        if (resources && stationConstants.IsValid()) resources->DestroyBuffer(stationConstants);
        if (resources && facadeConstants.IsValid()) resources->DestroyBuffer(facadeConstants);
        if (resources && reflectionConstants.IsValid()) resources->DestroyBuffer(reflectionConstants);
        if (resources && airframeConstants.IsValid()) resources->DestroyBuffer(airframeConstants);
    }

    #include "FlightArtwork.inl"

    void init(Tsukino::ECS::Scene& scene) {
        context = &Tsukino::EngineIntegration::GetEngineContext(scene);
        resources = &context->renderer->GetResources();
        context->renderer->SetClearColor(.002f,.004f,.007f,1.f);
        prefetchEnabled=Tsukino::IO::FileSystem::Exists(Tsukino::IO::FileSystem::GetAssetRootPath()/"Assets/Art/keyart.ktx");
        requestArtwork(Key);
        auto pixels = art::pixels();
        atlas = resources->CreateTexture(art::Width, art::Height,
            Tsukino::GraphicsCommon::TextureFormat::RGBA8_sRGB, pixels.data(), art::Width*4);
        auto font = std::static_pointer_cast<Tsukino::Asset::DynamicFontAsset>(
            context->assetManager->Get(context->builtinAssets->fonts.defaultFont));
        if (font && !font->fontFileData.empty())
            japanese = std::make_unique<DynamicFontAtlas>(*resources,font->fontFileData.data(),font->fontFileData.size(),32.f);
        display = systemFont(*resources,"yumindb.ttf");
        mono = systemFont(*resources,"consola.ttf");
        const auto shader = [&](const char* name) {
            const auto handle = context->assetManager->Load(Tsukino::IO::FileSystem::GetAssetRootPath() / "Assets/Shaders" / name);
            return std::static_pointer_cast<Tsukino::Asset::ShaderAsset>(context->assetManager->Get(handle));
        };
        const auto vs=shader("RainGlass.vs.sc"), ps=shader("RainGlass.ps.sc");
        rainQuad = resources->GetPrimitiveMesh(Tsukino::GraphicsCommon::PrimitiveType::Quad);
        if(vs && ps) {
            rainPipeline = resources->GetPipelineFactory()->Create(*vs,*ps,Tsukino::GraphicsCommon::VertexFormat::Sprite,
                    Tsukino::Renderer::DepthMode::None,Tsukino::Renderer::BlendMode::Opaque,Tsukino::Renderer::CullMode::None);
            rainConstants = resources->CreateUserConstantBuffer(sizeof(float)*RainConstants);
        }
        const auto canopyPS=shader("Canopy.ps.sc");
        if(vs && canopyPS) {
            canopyPipeline=resources->GetPipelineFactory()->Create(*vs,*canopyPS,Tsukino::GraphicsCommon::VertexFormat::Sprite,
                Tsukino::Renderer::DepthMode::None,Tsukino::Renderer::BlendMode::Opaque,Tsukino::Renderer::CullMode::None);
        }
        const auto stationPS=shader("StationMarkers.ps.sc");
        if(vs && stationPS) {
            stationPipeline=resources->GetPipelineFactory()->Create(*vs,*stationPS,Tsukino::GraphicsCommon::VertexFormat::Sprite,
                Tsukino::Renderer::DepthMode::None,Tsukino::Renderer::BlendMode::Alpha,Tsukino::Renderer::CullMode::None);
            if(stationPipeline) stationConstants=resources->CreateUserConstantBuffer(sizeof(float)*RainConstants);
        }
        if(rainPipeline && rainQuad && rainConstants.IsValid())
            Tsukino::Core::Log::Info("RainGlass: city rain and refraction GPU pipeline ready.");
        else
            Tsukino::Core::Log::Warn("RainGlass: city rain pipeline unavailable. Drawing the original district artwork.");
        const auto facadeVS=shader("DistrictFacades.vs.sc"), facadePS=shader("DistrictFacades.ps.sc");
        const auto facadeDepthPS=shader("FacadeDepth.ps.sc");
        if (facadeVS && facadePS && facadeDepthPS) {
            facadeDepthPipeline=resources->GetPipelineFactory()->Create(*facadeVS,*facadeDepthPS,
                Tsukino::GraphicsCommon::VertexFormat::PositionNormalUV,Tsukino::Renderer::DepthMode::ReadWrite,
                Tsukino::Renderer::BlendMode::DepthOnly,Tsukino::Renderer::CullMode::None);
            facadePipeline=resources->GetPipelineFactory()->Create(*facadeVS,*facadePS,
                Tsukino::GraphicsCommon::VertexFormat::PositionNormalUV,Tsukino::Renderer::DepthMode::EqualReadOnly,
                Tsukino::Renderer::BlendMode::Alpha,Tsukino::Renderer::CullMode::None);
            if (facadeDepthPipeline && facadePipeline) {
                facadeConstants=resources->CreateUserConstantBuffer(sizeof(float)*StreetConstants);
                reflectionConstants=resources->CreateUserConstantBuffer(sizeof(float)*StreetConstants);
            }
        }
        const auto airVS=shader("InterceptorFlight.vs.sc"),airPS=shader("InterceptorFlight.ps.sc");
        if(airVS && airPS) {
            airframePipeline=resources->GetPipelineFactory()->Create(*airVS,*airPS,
                Tsukino::GraphicsCommon::VertexFormat::PositionNormalUV,Tsukino::Renderer::DepthMode::ReadWrite,
                Tsukino::Renderer::BlendMode::Alpha,Tsukino::Renderer::CullMode::None);
            if(airframePipeline) {
                airframeConstants=resources->CreateUserConstantBuffer(sizeof(float)*36);
                for(std::size_t i=0;i<airframeMeshes.size();++i)
                    airframeMeshes[i]=resources->CreateMesh(interceptorAirframe(static_cast<Pilot>(i)));
            }
        }
        quads.reserve(4000);
    }

    Image tile(art::Tile id,float diameter=art::Cell) const {
        const auto p=art::patch(id,diameter);
        return {atlas,{p.x,p.y,p.x+p.side,p.y+p.side}};
    }
    void image(Image img,float cx,float cy,float w,float h,int tint=0xffffff,float a=1,float angle=0,bool mirror=false) {
        if (!img.texture.IsValid() || a<=0 || w<=0 || h<=0) return;
        const float sw = static_cast<float>(img.area.right-img.area.left), sh = static_cast<float>(img.area.bottom-img.area.top);
        if (sw<=0 || sh<=0) return;
        auto& q = quads.emplace_back();
        q.texture=img.texture; q.source=img.area;
        q.x=originX+cx*zoom; q.y=originY+cy*zoom;
        q.scaleX=(mirror?-w:w)*zoom/sw; q.scaleY=h*zoom/sh;
        q.originX=sw*.5f; q.originY=sh*.5f; q.rotation=angle;
        const auto c = color(tint,a);
        q.color[0]=c.x; q.color[1]=c.y; q.color[2]=c.z; q.color[3]=c.w;
    }
    static Image coverCrop(Image img,float w,float h,float fx,float fy,float cropZoom) {
        if (!img.texture.IsValid()) return img;
        const float sw=static_cast<float>(img.area.right), sh=static_cast<float>(img.area.bottom);
        const float scale=std::max(w/sw,h/sh)*cropZoom;
        const int rw=std::max(1,static_cast<int>(w/scale)), rh=std::max(1,static_cast<int>(h/scale));
        const int u=static_cast<int>((sw-rw)*std::clamp(fx,0.f,1.f)), v=static_cast<int>((sh-rh)*std::clamp(fy,0.f,1.f));
        img.area={u,v,u+rw,v+rh};
        return img;
    }
    void cover(Art id,float x,float y,float w,float h,float fx=.5f,float fy=.5f,float cropZoom=1,float opacity=1) {
        image(coverCrop(artwork(id),w,h,fx,fy,cropZoom),x+w*.5f,y+h*.5f,w,h,0xffffff,opacity);
    }
    static Art shipFor(Pilot pilot) {
        return pilot==Pilot::Kohaku?KiteHull:pilot==Pilot::Shion?EchoHull:Ship;
    }
    void fighter(Pilot pilot,float x,float y,float scale=1.f,float alpha=1.f,
                 float rotation=0.f,float squeeze=1.f,int tint=0xffffff) {
        const auto skin=artwork(shipFor(pilot));
        const float span=interceptorProfile(pilot).span*scale;
        image(skin.texture.IsValid()?skin:tile(art::Fighter),x,y,span*squeeze,span,tint,alpha,rotation);
    }
    static Art standingFor(Pilot pilot) {
        if (pilot==Pilot::Kohaku) return KohakuStanding;
        if (pilot==Pilot::Shion) return ShionStanding;
        return NagiStanding;
    }
    void pilotPortrait(Pilot pilot,float x,float y,float w,float h,float opacity=1) {
        if(pilot==Pilot::Nagi) {
            cover(Key,x,y,w,h,.85f,.32f,2.15f,opacity);
            return;
        }
        const Art id=pilot==Pilot::Kohaku?KohakuPortrait:ShionPortrait;
        artwork(id);
        cover(id,x,y,w,h,.54f,.24f,1.18f,opacity);
    }
    void shape(art::Tile id,float x,float y,float w,float h,int tint,float alpha=1,float angle=0) {
        image(tile(id,w*zoom),x,y,w,h,tint,alpha,angle);
    }
    void rect(float x,float y,float w,float h,int tint,float alpha=1) {
        shape(art::Solid,x+w*.5f,y+h*.5f,w,h,tint,alpha);
    }
    void line(float x,float y,float xx,float yy,float width,int tint,float alpha=1) {
        const float dx=xx-x,dy=yy-y;
        shape(art::Solid,(x+xx)*.5f,(y+yy)*.5f,std::hypot(dx,dy),width,tint,alpha,std::atan2(dy,dx));
    }
    void stroke(float x,float y,float w,float h,int tint,float a=1) {
        // Keep the four edges present when a narrow viewport scales a key below one pixel.
        const float edge=std::min({w,h,std::max(1.f,1.02f/zoom)});
        rect(x,y,w,edge,tint,a); rect(x,y+h-edge,w,edge,tint,a);
        rect(x,y,edge,h,tint,a); rect(x+w-edge,y,edge,h,tint,a);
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
    bool english() const { return language==Language::English; }
    const char* tr(const char* ja,const char* en) const { return english() ? en : ja; }

    std::string practiceLabel(const TechniqueTake& take) const {
        const std::string title(take.name(language));
        return english() ? "Drill  /  "+title : title+"を練習";
    }
    float typeWidth(std::string_view value,float size,Type face=Type::Japanese) const {
        auto* font=face==Type::Mono && mono ? mono.get() : face==Type::Display && display ? display.get() : japanese.get();
        return font ? float(font->MeasureString(value).x)*size/32.f : 0.f;
    }
    void fitted(std::string_view value,float x,float baseline,float width,float size,int ink=Paper,
                Type face=Type::Japanese,float align=0,float opacity=1) {
        const float measured=typeWidth(value,size,face);
        text(value,x,baseline,measured>width ? size*width/measured : size,ink,face,align,opacity);
    }
    float wrapped(std::string_view value,float x,float baseline,float width,float size,float leading,float alpha=1,
                  int ink=Paper,std::size_t bytes=std::string_view::npos) {
        if(!japanese || value.empty()) return baseline;
        float last=baseline;
        messageRows(value,language,width,
            [&](std::string_view glyph){ return typeWidth(glyph,size); },
            [&](std::size_t start,std::size_t end) {
                if(start<bytes)
                    text(value.substr(start,std::min(bytes,end)-start),x,baseline,size,ink,Type::Japanese,0,alpha);
                last=baseline;
                baseline+=leading;
            });
        return last;
    }
    void flush(const FlightRect* clip=nullptr) {
        Tsukino::Renderer::DrawCommand command{};
        command.pass = Tsukino::Renderer::RenderPass::Overlay;
        command.sortOrder = layer++;
        if(clip) {
            command.hasClipRect=true;
            command.clipRect=clipRect(*clip);
        }
        context->renderer->GetDrawQueue().PushSprites(command, quads);
        quads.clear();
    }
    void fadeSpritesFrom(std::size_t first,float opacity) {
        if (opacity>=1.f) return;
        for (auto i=first;i<quads.size();++i) quads[i].color[3]*=opacity;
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
    #include "ConsoleHardware.inl"
    #include "FlightInstruments.inl"
    #include "HangarInstruments.inl"

    void key(float x,float y,float width,std::string_view label,int tint=Ice) {
        rect(x,y,width,22,Navy,.82f); stroke(x,y,width,22,tint,.45f);
        code(label,x+width*.5f,y+16,12,tint,.5f);
    }
    void drawIllustration(const Image& sheet,Tsukino::Renderer::PipelineState* pipeline,
                          Tsukino::Renderer::BufferHandle constants,const std::array<float,RainConstants>& values) {
        if(!quads.empty()) flush();
        resources->UpdateUserConstantBuffer(constants,values.data(),sizeof(values));
        auto& queue=context->renderer->GetDrawQueue();
        auto& material=queue.AllocMaterial();
        material.SetPipeline(pipeline);
        material.SetTexture(sheet.texture);
        material.SetSampler(Tsukino::GraphicsCommon::SamplerType::LinearClamp);
        Tsukino::Renderer::DrawCommand cmd{};
        cmd.pass=Tsukino::Renderer::RenderPass::Overlay;
        cmd.sortOrder=layer++;
        cmd.transform=Tsukino::Core::Math::matrix::identity();
        cmd.material=&material;
        cmd.mesh=rainQuad;
        cmd.userConstantBuffer=constants;
        queue.Push(cmd);
    }
    void canopy(const Game& game,float left,float top,float span,float height);
    void title(const Game& game,int best,bool muted);
    void listeningRoom(const Game& game,bool muted);
    void trainingHud(const Game& game,const FlightLayout& view);
    void trainingReport(const Game& game);
    void testFlightGuide(const Game& game);
    void relayCourseGuide(const Game& game);
    void curtainGuide(float x,float halfWidth,int rows,float width,int tint,float progress);
    void receiverWindow(const Game& game,bool muted,float left,float top,float w,float h);
    void settingsPanel(const Game& game,bool muted,float dt);
    void inspectionGlass(const Game& game,Setting row,MenuButton box,float dt,bool muted);
    void collisionCore(Vec2 pos,bool urgent=false);
    void grazeLens(Vec2 pos);
    void returnClock(Vec2 position,Vec2 centre,float remaining,int beat,int tone);
    void bindingPanel(const Game& game,bool compact);
    void difficultySelect(const Game& game,int best);
    void pilotSelect(const Game& game,float dt);
    void pilotWing(float x,float y,float scale,bool perfect,float reveal=1.f);
    void pilotBest(const Game& game,float right,float room);
    void firingLane(bool focused,const MenuButton& bounds);
    void playerShot(const PlayerShot& shot,int accent);
    void pilotBomb(const BombAttack& attack);
    void practiceSelect(const Game& game,float dt);
    static int fareTint(int tier);
    void ticket(float x,float y,float scale,int tier,float alpha=1.f);
    void expressGhost(const Game& g);
    void expressRoute(const Game& g);
    void expressTicket(const Game& g);
    void expressPanel(const Game& g,float x,float w);
    void expressResult(const Game& g);
    void studyPilot(const TechniqueTake& take,float x,float y,float w,bool tab=false);
    void opponentTabs(const Game& g,int count);
    void drillCard(const Game& g,float x,float w);
    void drillMarks(float x,float y,float radius,int count,float pulse=0.f);
    void patternSample(const Game& menu,const TechniqueTake& take,const MenuButton& bounds,float dt);
    void studyPattern(const Game& g,bool compact,float dt);
    std::string sealTarget(int count) const {
        return english()?"Goal  "+digits(count)+(count==1?" seal":" seals"):"解読対象 "+digits(count)+"本";
    }
    void practiceEncounter(const Game& game,int preview,bool photograph=false);
    void practiceReel(const Game& game);
    void barRecord(const Game& game,int district,int bar,float right,float y,bool showRank);
    void techniqueButton(const MenuButton& box,std::string_view label);
    void reviewButton(const Game& game);
    void contactChart(const Game& game,const MenuButton& chart);
    void contactStrip(const Game& game,const MenuButton& track);
    void contactReview(const Game& game);
    void practiceResult(const Game& game);
    void practicePortrait(const Game& game,bool cleared);
    void sectorResult(const Game& game);
    void intermissionPanel(const Game& game);
    void pause(const Game& game,bool muted);
    void reentry(const Game& game);
    void dialogue(const Game& game,float dt,float entrance);
    Art speakerArt(Speaker speaker) const;
    void radioPhoto(const Game& game,Speaker who,MenuButton bounds,bool compact);
    void radioTape(const Game& game,const RadioLayout& layout,int cursor,int latest);
    void transmissionLog(const Game& game,const RadioLayout& layout);
    float tapePosition{};
    void radioControls(const Game& game,const RadioLayout& layout,bool finalLine,bool revealed,int tint);
    void dawnBackdrop(float opacity);
    void observatoryBackdrop(float opacity,bool sunrise);
    void prologueBackdrop(float opacity);
    void crewPortrait(Crew crew,float x,float y,float size,float opacity);
    float radio(const Game& game,float x,float top,float width,bool panel);
    void supplyBadge(PickupKind kind,float x,float y,float scale,float flare,bool charged=false);
    void pickupBadge(const Pickup& pickup,const Player& pilot,float width);
    void supplyMarkers(const Game& game);
    void collectionWisps(const Game& game);
    void powerGauge(float x,float y,float width,float height,int level);
    void linkGauge(const Game& game,float x,float baseline,float width,bool compact);
    void sealMark(float x,float y,float radius,bool whole,int ink,float alpha=1.f);
    void projectileWake(const EnemyBullet& b,float age,int ink,float alpha);
    void enemyBullets(const Game& game);
    void rememberRounds(const Game& game);
    void enemyFormation(const Game& g,bool filming,bool returning,float glow);
    void withdrawnRounds();
    void cockpitSurround(const FlightLayout& view,float width,float height,float opacity,bool maskField);
    void flightHud(const Game& game,const FlightLayout& view,int best,float instruments,bool encounter);
    void encounterRail(const Game& game,const FlightLayout& view,const Enemy* boss,float visibility);
    void field(const Game& game,int best,float instruments=1.f);
    void arc(float x,float y,float rx,float ry,float start,float sweep,float thickness,int tint,float opacity);
    void launch(const Game& game);
    void fallbackQuarterTrack(const Game& game,float cameraZ);
    void escortCar(const Game& game,bool rainGlass);
    Image bossArtwork(EnemyKind kind,int sector);
    Image droneArt(int sector,bool midboss);
    void interceptMark(float x,float y,int points,float space,float height,float opacity);
    void breakDrone(const FlightEffect& e,int sector,float glow);
    void droneBody(int sector,bool midboss,Vec2 centre,float angle,float size,float opacity);
    void droneArmour(const DroneFlightPose& pose,float size,float opacity,float deflection=0.f);
    void returningDrone(int sector,bool midboss,const DroneCourse& approach,float progress,float size,bool armoured,float health);
    void repeaterAerials(const RelayFunnel& funnel,const DroneFlightPose& pose,float unfold,float charge);
    void weaponDrone(int sector,bool midboss,const InstrumentCarrier& carrier,float charge,float discharge,float opacity);
    void droneHullWear(const DroneFlightPose& pose,float size,float health,float impact,float opacity);
    void drawDroneCourse(int sector,bool midboss,const DroneCourse& course,float travel,float charge,float flash,
                         float opacity,float size,bool fromBay);
    void deployedDrone(int sector,bool midboss,Vec2 launchHull,Vec2 muzzle,Vec2 bearing,int slot,
                       float travel,float charge,float flash,float opacity,float size=26.f,int launchSide=0);
    void guardianHull(const Enemy& enemy,int sector,float bank,float recoil,int accent,float glow);
    void enemyCraft(const Enemy& enemy,int sector,int phase,float recoil,float glow);
    void guardianGlass(const Enemy& hull,float left,float glow);
    void shotImpact(const FlightEffect& e,int ink,float glow);
    struct FormationArt {
        Image cell;
        float span,bank;
        // Measured in fractions of the drawn span from the firing port.
        float centreY{};
        Vec2 jet{};
        Vec2 centre(float x,float y) const {
            if(centreY==0.f) return {x,y};
            return {x-span*centreY*std::sin(bank),y+span*centreY*std::cos(bank)};
        }
    };
    FormationArt formationArt(EnemyKind kind,float bank,int sector);
    void drawFormation(const FormationArt& craft,float x,float y,int ink=0xffffff,float alpha=1.f);
    void patrolLights(Vec2 mount,const PatrolLamps& banks,std::uint32_t relay,int sector,float charge,float flash);
    void formationJets(const Enemy& enemy,const FormationArt& hull);
    void relayStamp(std::uint32_t id,float x,float y,float scale,float bank,float alpha);
    void relayMeter(const Enemy& enemy,int contacts,float glow);
    void relayArc(const FlightEffect& e,float glow);
    void breakHull(const FlightEffect& e,int sector);
    void phaseBurst(const FlightEffect& e,int accent);
    static int phaseInk(EnemyKind target,int sector) {
        return target==EnemyKind::Midboss ? midbossFor(sector).accent :
               sector==FinalSector ? Pink : bossFor(sector).accent;
    }
    void wardenCraft(const Enemy& enemy,int sector);
    void bossWeapon(const Enemy& enemy,int sector,const AttackTell& attack,float charge,float discharge,int beat=0);
    void signatureGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices=nullptr);
    void signatureHardware(const SignaturePlan& plan,float age,int activeBeat,int revealed,
                           int sector=0,bool midboss=false,const InstrumentSet* instruments=nullptr);
    void counterGuide(const Enemy& enemy,float width);
    void apertureGuide(const Enemy& enemy);
    void openingNotch(Vec2 gap,float alpha,bool numbered=false);
    void signalRail(Vec2 center,float extent,float light);
    void orderCard(const SignaturePlan& plan,int beat,float progress,const InstrumentSet* devices,bool fired=false);
    void beatLights(Vec2 hull,const SignaturePlan& plan,int beat,float charge,bool preview=false);
    void normalGuides(const AttackTell& tell,float width,float charge,int sector);
    void batteryGuide(const DistrictBattery& rack,float age=-1.f);
    void weaponSocket(Vec2 muzzle,Vec2 velocity,int tint,float charge,float flash,float opacity);
    void opticalGuide(const AttackTell& tell,float charge,float age,const InstrumentSet* devices);
    void opticalDrones(const AttackTell& tell,const Enemy& enemy,float age);
    void lateGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices);
    void pressGuide(const CathedralPress& p,Vec2 hull,float charge,float windup,float age=-1.f);
    void sealGuide(const SignaturePlan& plan,int beat,float charge,float age,const InstrumentSet* devices);
    void railGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices);
    void shutterGuide(const SignaturePlan& plan,int beat,float light,bool impact);
    void signalWaterGuide(const SignaturePlan& plan,int beat,float charge,float age,const InstrumentSet* devices);
    void encoreGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices);
    void observatoryGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices);
    void binaryStars(const Enemy& enemy,const BossDischarge& fired,float elapsed);
    void pathLine(const BarragePath& path,float begin,float end,float thickness,int ink,float alpha);
    void guideTrace(const BarragePath& path,float begin,float end,int segments,int ink,float alpha);
    void guideSweep(const BarragePath& path,WarningStroke stroke,int segments,float width,float progress,
                    int ink,float alpha,int arrowInk);
    void landedGuide(const BossDischarge& fired,float elapsed,float width,int sector,const InstrumentSet* devices=nullptr);
    void signatureFlash(const SignaturePlan& plan,int beat,float light,const InstrumentSet* devices=nullptr);
    void openWave(Vec2 origin,float angle,float halfGap,float radius,int tint,float opacity);
    void fieldCurtainGuide(const EncounterCurtain& curtain,float charge,float age=-1.f,bool showCourse=true,
                          BossSignature signature=BossSignature::None);
    void curtainContacts(float gateX,float halfWidth,int rows,float width,int ink,float charge,float alpha);
    template<class Plan> struct GunMounts {
        Plan score{};
        std::vector<BarragePath> paths;
        const auto& read(const Plan& plan) {
            if(score!=plan) {
                score=plan;
                paths.resize(plan.count());
                for(int i=0;i<plan.count();++i) paths[i]=plan.path(i);
            }
            return paths;
        }
    };
    std::array<GunMounts<EncounterCurtain>,2> curtainMounts{};
    std::array<GunMounts<UltimateCrossfire>,2> crossfireMounts{};
    void crossfireGuide(const UltimateCrossfire& volley,float charge,float width,float age=-1.f,bool showCourse=true);
    void warning(const Enemy& enemy,float width,int sector);
    void syncLamp(const Game& game);
    void shieldClock(Vec2 centre,float radius,float remaining,float opacity);
    void rescueCue(const Game& g);
    void rescueRelease(Vec2 pos,float u,float opacity);
    void interceptor(const Game& game);
    void exhaustWake(Pilot pilot,int nozzle,float gain,float lifetime);
    void drawAirframe(const Game& game,float alpha,float squeeze,int nozzle);
    void projectShipEffects(std::size_t first,Vec2 centre,float altitude);
    bool atmosphere(const Game& game, Art background,const FlightRect& bounds);
    void flightSpray(const Game& game);
    void projectActor(std::size_t first,Vec2 centre,float altitude);
    void recordFlare(float x,float y,float width,float glow);
    void modal(const Game& game,int best);
    void districtCard(const Game& game);
    void bossWarning(const Game& game);
    void techniqueWarning(const Game& game,const Enemy& enemy);
    float bossCutIn(const Game& game,float x,float y,float width,bool inField=false);
    void wreck(const Game& game);
    void rupturePlume(int sector,Vec2 port,int side,float age);
    void wreckBurst(int sector,Vec2 core,float age);
    void event(const Event& e);
    void render(const Game& game,float dt,int best,bool muted);
};

void Presentation::Impl::canopy(const Game& g,float left,float top,float span,float height) {
    const float aspect=span/height;
    const float narrow=ease((16.f/9.f-aspect)/.52f);
    const float wide=ease((aspect-16.f/9.f)/.58f);
    const float focus=ease(canopyFocus);
    const float fx=std::lerp(.55f+.15f*focus,.77f,narrow);
    const float fy=std::lerp(.48f,.26f,wide);
    const float scale=1.012f+.008f*wave(clock*.13f)+.029f*focus;
    const auto sheet=artwork(Key);
    if(canopyPipeline && rainConstants.IsValid() && rainQuad && sheet.texture.IsValid()) {
        // A floating crop keeps a slow push-in from stepping in whole texels.
        const float sw=static_cast<float>(sheet.area.right),sh=static_cast<float>(sheet.area.bottom);
        const float coverScale=std::max(span/sw,height/sh)*scale;
        const float rx=span/(sw*coverScale),ry=height/(sh*coverScale);
        const std::array<float,RainConstants> values{
            -1.f,1.f,2.f,-2.f,
            fx*(1.f-rx),fy*(1.f-ry),rx,ry,
            clock,g.settings.glow()
        };
        drawIllustration(sheet,canopyPipeline.get(),rainConstants,values);
    } else {
        rect(left,top,span,height,Ink);
        cover(Key,left,top,span,height,fx,fy,scale);
    }
    if(focus>0.f) rect(left,top,span,height,Ink,focus*(.42f-.30f*posterSpread(span)));
}

void Presentation::Impl::title(const Game& g,int best,bool muted) {
    const int windowWidth=context->window->GetWidth(),windowHeight=context->window->GetHeight();
    const auto view=titleViewport(windowWidth,windowHeight);
    zoom=view.scale; originX=view.x; originY=view.y;
    const float width=std::min(1280.f,windowWidth/zoom);
    const float left=-originX/zoom,top=-originY/zoom;
    const float span=windowWidth/zoom,height=windowHeight/zoom;
    canopy(g,left,top,span,height);
    const float narrow=1.f-ease((width-705.f)/357.f);
    const float veil=710.f-130.f*narrow-left;
    shape(art::FadeX,left+veil*.5f,360,veil,height,Ink,.78f+.12f*narrow);
    // On tall windows, keep the darkest part under the digits and pad
    // legend, then let the cockpit paint show through below the console.
    shape(art::FadeY,width*.5f,650,span,142,Ink,.85f,Pi);
    if(top < -1.f) shape(art::FadeY,width*.5f,811,span,180,Ink,.85f);
    rain(left,top,span,height,44+int(28.f*posterSpread(span)),clock,.16f);
    const float titleScale=std::lerp(.79f,1.f,ease((width-640.f)/400.f));
    const float centre=66.f+188.f*titleScale;
    const float topWing=60.f+55.f*(1.f-titleScale);
    for(int side:{-1,1}) {
        const float offset=side*128.f*titleScale;
        brassRule(centre+offset-54.f*titleScale,centre+offset+54.f*titleScale,topWing, .88f);
    }
    fitting(Fitting::Wing,centre,topWing+2,145*titleScale);
    shape(art::Halo,centre,topWing,53*titleScale,43*titleScale,Vermilion,
          (.24f+.15f*wave(clock*2.2f))*g.settings.glow());
    const auto mark=[&](float dx,float dy,int ink,float strength) {
        text("零番街の",63+dx,327.f-123.f*titleScale+dy,93*titleScale,ink,Type::Display,0,strength);
        text("電子雨",58+dx,327.f+dy,131*titleScale,ink,Type::Display,0,strength);
    };
    mark(2.3f,5.4f,Ink,.91f);
    mark(.8f,2.5f,0x9a5935,.90f);
    mark(0,0,Ivory,1.f);
    text("D I S T R I C T   Z E R O   R A I N",centre,371,19*titleScale,Champagne,Type::Display,.5f);
    using enum TitleAction;
    const std::array names{tr("本編","Story"),tr("ステージ練習","Practice"),"EXTRA",tr("90秒特急","Express 90"),
                           tr("音楽室","Music room"),tr("ENGLISH","日本語"),tr("飛行訓練","Flight school"),tr("設定","Settings")};
    constexpr std::array<KeyLegend,8> keys{{
        ConfirmKey,{"T","Y"},{"E","X"},{"R","L3"},{"Q","BACK"},{"L","R3"},{"H","LB"},{"O","RB"}
    }};
    if(lastLever!=g.titleAction || reportAge==0.f) {
        lastLever=g.titleAction;
        leverAt=clock;
    }
    const float press=std::clamp((clock-leverAt)/.18f,0.f,1.f);
    const float plunge=std::sin(Pi*press)*(1.0f-press*.6f);
    const float pulse=.5f+.5f*wave(clock*2.2f);
    // Four lacquered levers above four enamel service keys. The
    // fixed outer box is also the hit target when a lever travels inward.
    consolePlate(Finish::Case,{37,395,572,282},1,0xffffff,21);
    brassRule(78.f,568.f,550.f,.62f);
    rect(325,558,1,89,Brass,.40f);
    for(const auto& item:titleEntries) {
        const auto [action,command,b]=item;
        const int i=static_cast<int>(action);
        const bool hot=g.titleAction==action;
        const bool trip=i<4;
        const float h=b.y+b.height*.5f+(hot?2.f*plunge:0.f);
        MenuButton face{b.x,h-b.height*.5f,b.width,b.height};
        const float leftEdge=b.x+(trip?43.f:46.f),right=b.x+b.width-19;
        if(trip || hot) consolePlate(hot?Finish::Lacquer:Finish::Blue,face);
        if(trip) {
            pilotLamp(hot?Fitting::Amber:Fitting::Off,b.x+26,h,19.f,(.62f+.32f*pulse)*g.settings.glow());
        } else {
            if(hot) shape(art::Halo,b.x+26,h,60,43,Gold,.53f*g.settings.glow());
            serviceCap(action,b.x+25,h,hot?32.f-1.5f*plunge:30.f,hot?1.f:.93f);
        }
        const float keyWidth=56.f;
        const float stop=right-keyWidth-9.f;
        if(action==Extra) {
            fitted("EXTRA",leftEdge,h+7,53,17,hot?Ivory:Champagne,Type::Display);
            fitted(tr("暁の観測環","Observatory"),leftEdge+58,h+6,stop-leftEdge-58,16,hot?Ivory:Champagne);
        } else if(action==Campaign) {
            const auto& slot=g.intermission.slot;
            const float room=stop-leftEdge;
            if(slot) {
                fitted(tr("本編","Story"),leftEdge,h+7,room*.5f-4,20,Ivory,Type::Display);
                fitted(tr("中断","Saved")+std::string(" ")+digits(slot->nextSector,2),stop,h+5,room*.5f-2,15,
                       hot?Ivory:Teal,Type::Japanese,1);
            } else fitted(names[i],leftEdge,h+9,room,26,Ivory,Type::Display);
        } else {
            fitted(names[i],leftEdge,h+(trip?8.f:6.f),stop-leftEdge,trip?21.f:18.f,hot||trip?Ivory:0xf0e4ce,
                   trip?Type::Display:Type::Japanese);
        }
        // The key on the red lever always throws it. Unlit levers
        // carry their direct shortcuts even before they are selected.
        if(hot || action!=Campaign)
            controlKey(right-keyWidth,h-12.5f,keyWidth,(hot?ConfirmKey:keys[i]).label(device),hot);
    }
    // Resolve the selected mode here, leaving the stored score untouched.
    std::string record="BEST  /  "+std::string(difficultyName(g.difficulty))+"   "+digits(best,8);
    if(g.titleAction==Extra) record="BEST  /  EXTRA   "+digits(g.bests.extraBest,8);
    if(g.titleAction==Express) record="90s  /  "+std::string(pilotInfo(g.pilot).callsign)+"   "+
                                    digits(g.bests.express.best(g.pilot).score(),8);
    if(g.titleAction==Music) record="TRACKS   "+digits(g.listening.records.count(),2)+" / "+digits(music::TrackCount,2);
    const TitleFooter strip(width);
    const float room=strip.display.x-strip.margin-11.f;
    fitted(record,strip.margin+.7f,703.4f,room,14,Ink,Type::Mono);
    fitted(record,strip.margin,702,room,14,Champagne,Type::Mono);
    if(device==PromptDevice::Gamepad) {
        const auto shortcuts=tr("十字キー  選択     A  決定     音声 ","D-pad  Select     A  Confirm     Sound ")+
                             std::string(muted?"OFF":"ON");
        fitted(shortcuts,width-strip.margin,702,width-strip.margin-strip.display.x,14,Paper,Type::Japanese,1);
        return;
    }
    const auto contact=[&](MenuButton key,MenuCommand cmd,std::string_view cap,std::string_view label) {
        const bool hot=hover==cmd;
        if(pressedKey==cmd) key={key.x+1,key.y+1.5f,key.width-2,key.height-1.5f};
        const float tab=cap.size()==1?27.f:37.f;
        consolePlate(hot?Finish::Lacquer:Finish::Glass,key,1.f,0xffffff,4.f);
        ivoryKey(key.x+5,key.y+3,tab,cap,hot);
        const float gap=key.width-tab-17.f;
        fitted(label,key.x+tab+10.f+gap*.5f,key.y+20,gap,14,hot?Ivory:Paper,Type::Japanese,.5f);
    };
    contact(strip.display,MenuCommand::ToggleFullscreen,"F11",
            fullscreen?tr("ウィンドウ","Windowed"):tr("全画面","Fullscreen"));
    contact(strip.sound,MenuCommand::ToggleMute,"M",muted?tr("音声 OFF","Sound OFF"):tr("音声 ON","Sound ON"));
    contact(strip.quit,MenuCommand::QuitTitle,"ESC",tr("終了","Quit"));
}

#include "ListeningRoomView.inl"
#include "SettingsPanel.inl"
#include "ContactReviewView.inl"
#include "FlightReportView.inl"
#include "RescueCue.inl"
#include "IntermissionView.inl"
#include "FlightTrainingHud.inl"

void Presentation::Impl::difficultySelect(const Game& g,int best) {
    const int winW=context->window->GetWidth(),winH=context->window->GetHeight();
    const auto view=titleViewport(winW,winH);
    zoom=view.scale; originX=view.x; originY=view.y;
    const float left=-originX/zoom,top=-originY/zoom;
    const float w=winW/zoom,h=winH/zoom;
    const DifficultyLayout layout(w);
    const auto firstRow=layout.row(allDifficulties.front());
    canopy(g,left,top,w,h);
    const float begin=std::min(left,firstRow.x-firstRow.width*.30f);
    const float end=firstRow.x+firstRow.width*1.26f;
    shape(art::FadeX,(begin+end)*.5f,360,end-begin,h,Ink,.92f);
    rain(left,top,w,h,44+int(28.f*layout.spread),clock,.16f);
    const float rx=firstRow.x, rw=firstRow.width;
    const float dial=rx+rw-57.f;
    fitting(Fitting::Wing,rx+45,57,91);
    std::string mission=tr("本編","Campaign");
    if(g.practice) {
        mission=g.practicePlan.interceptor()?tr("中ボス練習  /  ","Midboss  /  "):g.practicePlan.direct()?tr("ボス練習  /  ","Boss  /  "):tr("ステージ練習  /  ","Practice  /  ");
        mission+=districts[std::clamp(g.practiceSector,1,FinalSector)-1].name.in(language);
        if(g.practicePlan.direct()) mission+="   P"+digits(g.practicePlan.firstBar);
    }
    fitted(mission,rx+104,63,rw-244,20,Champagne);
    text(tr("難易度選択","Difficulty"),rx,131,47.f+7.f*layout.spread,Ivory,Type::Display);
    const float titleEnd=rx+typeWidth(tr("難易度選択","Difficulty"),47.f+7.f*layout.spread,Type::Display);
    brassRule(titleEnd+23,dial-68,110);
    constexpr std::array<std::string_view,5> ranks{"I","II","III","IV","V"};
    pressureDial(dial,87,104,difficultyPressure,0x911806,true);
    text(ranks[difficultyIndex(g.difficulty)],dial,114,15,0x592718,Type::Display,.5f);
    consolePlate(Finish::Case,{rx-24,148,rw+48,405},1.f,0xffffff,16.f);
    for(Difficulty level:allDifficulties) {
        const auto index=difficultyIndex(level);
        const auto row=layout.row(level);
        const auto& caption=difficultyCaptions[index];
        const bool chosen=g.difficulty==level,hot=hover==difficultyCommand(level);
        const auto face=MenuButton{row.x,row.y+1,row.width,row.height-2};
        consolePlate(chosen?Finish::Lacquer:Finish::Blue,face,1.f,chosen || hot?0xffffff:0xb2bab9,9.f);
        pilotLamp(chosen?Fitting::Amber:hot?Fitting::Turquoise:Fitting::Off,row.x+31,row.y+33,24,g.settings.glow());
        fitted(difficultyName(level),row.x+55,row.y+42,126,26.f+3.f*layout.spread,chosen?Ivory:Paper,Type::Display);
        const float slot=row.x+188.f+13.f*layout.spread;
        rect(slot-12,row.y+16,1,33,Brass,.44f);
        fitted(caption.hint.in(language),slot,row.y+39,row.width-(slot-row.x)-55.f,17,chosen?Ivory:Ice);
        text(ranks[index],row.x+row.width-36,row.y+40,20,chosen?Champagne:caption.accent,Type::Display,.5f);
    }
    paperTicket({rx,560,298,36});
    fitted(difficultyName(g.difficulty),rx+16,584,91,17,0x713324,Type::Display);
    code(digits(best,8),rx+224,585,20,0x2c1812,1);
    code("BEST",rx+262,584,14,0x812a1e,.5f);
    if(g.practice && g.practicePlan.direct())
        barRecord(g,g.practiceSector,g.practicePlan.firstBar,firstRow.x+firstRow.width,578,false);
    if(!g.practice) {
        float end=firstRow.x+firstRow.width;
        for(int i=int(pilots.size())-1;i>=0;--i) {
            const auto pilot=static_cast<Pilot>(i);
            const auto& row=g.bests.personal(pilot,g.difficulty,false);
            if(!row.finished(false)) continue;
            consolePlate(Finish::Glass,{end-83,560,83,36},1.f,0xffffff,5.f);
            pilotPortrait(pilot,end-77,564,28,28,1.f);
            pilotWing(end-25,578,.86f,row.complete(false));
            end-=88;
        }
    }
    const auto back=layout.back(),next=layout.next();
    consoleSwitch(back,MenuCommand::ReturnToTitle,tr("戻る","Back"),CancelKey);
    const float centre=(back.x+back.width+next.x)*.5f;
    fitted(tr("↑ ↓  選択","↑ ↓  Select"),centre,next.y+35,next.x-back.x-back.width-14,16,Champagne,Type::Japanese,.5f);
    consoleSwitch(next,MenuCommand::Launch,tr("パイロット選択へ","Choose pilot"),ConfirmKey,true,21);
}

void Presentation::Impl::firingLane(bool focused,const MenuButton& bounds) {
    const auto& demo=pilotPreview.flight(focused);
    const auto& pilot=pilotInfo(demo.pilot,language);
    const auto [x,y,w,h]=bounds;
    const float expand=std::clamp((w-214.f)/138.f,0.f,1.f);
    const float pad=12.f+8.f*expand;
    consolePlate(Finish::Glass,bounds,1.f,0xc0cfdb,8.f);
    rect(x+7,y+42,w-14,h-108,focused?0x0d1b25:0x101b21,.83f);
    brassRule(x+pad,x+w-pad,y+42,.53f);
    text(focused?tr("低速移動時","Focus"):tr("通常移動時","Normal"),x+pad,y+32,19.f+3.f*expand,Ivory,Type::Display);
    if(!focused && pilotPreview.showingWings()) {
        const float tag=63.f+19.f*expand;
        consolePlate(Finish::Blue,{x+w-pad-tag,y+10,tag,27},1.f,0xffffff,4);
        text(tr("追加射撃","Bonus"),x+w-pad-tag*.5f,y+29,14.f+3.f*expand,pilot.accent,Type::Japanese,.5f);
    }

    // Centre the live camera on the actual shooting range. With no
    // targets in the upper 75 units we can show much larger, true arcs.
    constexpr float top=58.f;
    const float scale=std::min((w-2*pad)/PilotPreview::Width,(h-111.f)/(PilotPreview::Height-top));
    const float laneX=x+(w-PilotPreview::Width*scale)*.5f,laneY=y+41-top*scale;
    const float band=(w-2*pad)/(2*scale),cx=PilotPreview::Width*.5f;
    const float oldX=originX,oldY=originY,oldZoom=zoom;
    originX+=laneX*zoom; originY+=laneY*zoom; zoom*=scale;
    // A one-unit rule is less than a pixel once the range is scaled.
    // Blend adjacent physical rows at the moving grid's subpixel phase.
    const float pixel=1.f/zoom;
    for(int i=-2;i<=2;++i)
        line(cx+67.f*i,top+4,cx+67.f*i,PilotPreview::Height-4,pixel,pilot.accent,i==0?.085f:.034f);
    for(int i=0;i<5;++i) {
        const float yy=top+std::fmod(demo.elapsed*27.f+i*50.f,250.f);
        const float k=ease((yy-top)/28.f)*ease((PilotPreview::Height-yy)/40.f);
        const float scan=originY+zoom*yy;
        const float weight=scan-std::floor(scan);
        for(int row=0;row<2;++row) {
            const float y0=yy+pixel*(row-weight);
            const float opacity=k*(row?weight:1.f-weight);
            rect(cx-band,y0,2*band,pixel,pilot.accent,.055f*opacity);
            for(float side:{-1.f,1.f})
                rect(cx+side*(band-5.f)-5.f,y0,10,pixel,pilot.accent,.45f*opacity);
        }
    }
    for (const auto& target:demo.enemies) {
        const float tx=target.pos.x,ty=target.pos.y;
        const float hit=ease(target.flash/.07f);
        shape(art::Halo,tx,ty,63,63,pilot.accent,.10f+.38f*hit);
        auto practiceTarget=formationArt(EnemyKind::Lancer,0.f,demo.sector);
        practiceTarget.span=39.f;
        drawFormation(practiceTarget,tx,ty,0xffffff,.94f);
        shape(art::Ring,tx,ty,46,46,pilot.accent,.25f+.6f*hit);
        for(float side:{-1.f,1.f}) {
            line(tx+side*16,ty,tx+side*28,ty,2,Ice,.58f);
            line(tx,ty+side*16,tx,ty+side*28,2,Ice,.58f);
        }
        if(hit>0) {
            const float size=45+30*(1.f-hit);
            shape(art::Ring,tx,ty,size,size,Paper,.68f*hit);
            shape(art::Disc,tx,ty,10,10,Paper,.85f*hit);
        }
    }
    pilotPreview.forEachTrail(focused,[&](Vec2 pos,float opacity) {
        if (pos.y>top+3 && pos.y<PilotPreview::Height && std::abs(pos.x-cx)<band-3)
            shape(art::Disc,pos.x,pos.y,4.4f,4.4f,pilot.accent,opacity*.74f);
    });
    for (const auto& shot:demo.shots)
        if (shot.pos.y>top+13 && std::abs(shot.pos.x-cx)<band-9)
            playerShot(shot,pilot.accent);
    const auto ship=demo.player.pos;
    shape(art::Halo,ship.x,ship.y,70,52,pilot.accent,.19f);
    fighter(demo.pilot,ship.x,ship.y);
    if (focused) shape(art::Ring,ship.x,ship.y,26,26,pilot.accent,.78f);
    originX=oldX; originY=oldY; zoom=oldZoom;
    brassRule(x+pad,x+w-pad,y+h-66,.53f);
    const float font=15.f+3.f*expand;
    const auto& caption=focused?pilot.focusedFire:pilot.normalFire;
    const float start=x+pad,room=w-2*pad;
    const float advance=typeWidth(caption.lead,font)+(english()?typeWidth(" ",font):0.f);
    if(advance+typeWidth(caption.tail,font)<=room) {
        text(caption.lead,start,y+h-27,font,Ice);
        text(caption.tail,start+advance,y+h-27,font,Ice);
    } else {
        fitted(caption.lead,start,y+h-38,room,font,Ice);
        fitted(caption.tail,start,y+h-38+font+4,room,font,Ice);
    }
}

// A long outline wing is a single-credit clear. Filling its centre
// and adding a third feather marks all seals in a single flight.
void Presentation::Impl::pilotWing(float x,float y,float scale,bool perfect,float reveal) {
    const float s=scale;
    const int ink=perfect?Gold:Ice;
    for(float side:{-1.f,1.f}) {
        const float dx=side*s;
        for(int i=0;i<(perfect?3:2);++i) {
            const float t=ease(reveal*1.55f-.24f*i);
            const float y0=y+(-2.f+3.2f*i)*s;
            const float start=x+dx*(i==1?7:5);
            line(start,y0,start+dx*(15.f-4.f*i)*t,y0-4*s*t,2.1f*s,ink,t);
        }
    }
    sealMark(x,y,5.f*s,true,ink);
    if(perfect) shape(art::Gem,x,y,8*s,10*s,Gold);
}

void Presentation::Impl::pilotBest(const Game& g,float right,float room) {
    const auto& row=g.bests.personal(g.pilot,g.difficulty,g.extra);
    if(!row.score) return;
    const bool cleared=row.finished(g.extra),all=row.complete(g.extra);
    const int tint=all?Gold:cleared?Paper:Ice;
    const float w=std::min(room,286.f),left=right-w;
    consolePlate(Finish::Glass,{left,76,w,48},1.f,0xffffff,5);
    fitted(tr("機体ベスト","Pilot best"),left+12,96,w-129,15,Ice);
    fitted(digits(row.score,8),right-10,96,105,17,Paper,Type::Mono,1);
    if(cleared) {
        pilotWing(left+30,111,.91f,all,ease(seatAge/.29f));
        code("1CC",left+59,116,14,tint);
    } else {
        fitted(tr("突破","Clear"),left+12,116,49,14,Ice);
        code(digits(row.cleared)+"/"+digits(PilotRecord::length(g.extra)),left+86,116,14,Paper,1);
    }
    fitted(tr("解読","Seals"),right-66,116,45,14,tint,Type::Japanese,1);
    code(digits(row.seals,2)+"/"+digits(PilotRecord::total(g.extra)),right-10,116,14,tint,1);
}

void Presentation::Impl::pilotSelect(const Game& g,float dt) {
    const int winW=context->window->GetWidth(), winH=context->window->GetHeight();
    const auto view=titleViewport(winW,winH);
    zoom=view.scale; originX=view.x; originY=view.y;
    const float left=-originX/zoom,top=-originY/zoom;
    const float fillW=winW/zoom,fillH=winH/zoom;
    const HangarLayout layout(fillW);
    const float width=layout.width,margin=layout.margin;
    const auto& pilot=pilotInfo(g.pilot,language);
    if(pilotPreview.flight(false).pilot!=g.pilot || reportAge==0.f) seatAge=0.f;
    seatAge=std::min(.5f,seatAge+dt);
    const float arrive=ease(seatAge/.29f);
    pilotPreview.update(g.pilot,g.bombTrial.open()?0.f:dt);

    // Keep the open doorway behind the standing pilot as the window changes.
    const auto bay=artwork(FlightHangar);
    const float portraitX=layout.fit(103,251),detailX=layout.bomb().x;
    const float push=1.f+.027f*(1.f-ease(reportAge/.56f));
    const float sw=float(bay.area.right),sh=float(bay.area.bottom);
    if(bay.texture.IsValid() && canopyPipeline && rainConstants.IsValid() && rainQuad) {
        const float scale=std::max(fillW/sw,fillH/sh)*push;
        const float rx=fillW/(sw*scale),ry=fillH/(sh*scale);
        const float dx=std::clamp(.203f-(portraitX-left)/(sw*scale),0.f,std::max(0.f,1.f-rx));
        const auto trim=color(pilot.accent,1.f);
        const std::array<float,RainConstants> values{
            -1.f,1.f,2.f,-2.f,dx,.40f*(1.f-ry),rx,ry,
            clock,g.settings.glow(),2.f,0.f,float(trim.x),float(trim.y),float(trim.z)
        };
        drawIllustration(bay,canopyPipeline.get(),rainConstants,values);
    } else cover(bay.texture.IsValid()?FlightHangar:Bridge,left,top,fillW,fillH,.23f,.4f,push);

    rect(left,top,fillW,fillH,Ink,.14f);
    const float edge=detailX-layout.fit(44,96);
    shape(art::FadeX,edge,360,2.f*(detailX-edge),fillH,Ink,.75f,Pi);
    rect(detailX,top,fillW+left-detailX,fillH,Ink,.75f);
    shape(art::FadeY,width*.5f,top+(116-top)*.5f,fillW,116-top,Ink,.93f);
    shape(art::FadeY,width*.5f,626-top*.5f,fillW,188-top,Ink,.90f,Pi);
    brassRule(margin,width-margin,71,.88f);
    text(tr("パイロット選択","Pilot select"),margin,58,layout.fit(30,37),Ivory,Type::Display);
    const auto& district=districts[g.extra?ExtraSector-1:g.practice?std::clamp(g.practiceSector,1,ExtraSector)-1:0];
    std::string mission=g.extra?"EXTRA  /  ":g.practice?(g.practicePlan.interceptor()?tr("中ボス練習  /  ","Midboss  /  "):
                        g.practicePlan.direct()?tr("ボス練習  /  ","Boss  /  "):tr("ステージ練習  /  ","Practice  /  ")):tr("本編  /  ","Campaign  /  ");
    mission+=district.name.in(language);
    const bool career=!g.practice && !g.express.selected() && !g.canLearnReturns();
    if(career && !g.extra) mission+="    /    "+std::string(difficultyName(g.difficulty));
    if(g.practice && g.practicePlan.direct()) mission+="   P"+digits(g.practicePlan.firstBar);
    if(g.training.lesson==Lesson::ChoosePilot) mission=tr("飛行訓練","Flight school");
    if(g.express.selected())
        mission=tr("90秒特急","Express 90")+std::string("    /    BEST  ")+digits(g.bests.express.best(g.pilot).score(),8);
    const float guideX=margin+typeWidth(tr("パイロット選択","Pilot select"),layout.fit(30,37),Type::Display)+layout.fit(20,32);
    const auto arrows=width<790.f?"← →":tr("← →   選択","← →   Select");
    const float start=guideX+typeWidth(arrows,layout.fit(13,16))+layout.fit(15,28);
    const float room=width-margin-start;
    const float sizeOfMission=layout.fit(16,20);
    const float spare=room-typeWidth(mission,sizeOfMission)-20.f;
    if(spare>133.f) panelEmblem(start,47.f,spare);
    fitted(mission,width-margin,55,room,sizeOfMission,Champagne,Type::Japanese,1);

    if(g.canCompareLine() || g.canLearnReturns()) {
        const auto b=layout.option();
        const bool school=g.canLearnReturns();
        const bool enabled=school || g.bests.express.showGhost;
        const bool hot=hover==(school?MenuCommand::RelayCourse:MenuCommand::ToggleGhost);
        const int trim=school?Gold:enabled || hot?Teal:Ice;
        consolePlate(hot?Finish::Lacquer:Finish::Blue,b);
        controlKey(b.x+10,b.y+b.height*.5f-12.5f,52,KeyLegend{"T","Y"}.label(device),hot);
        fitted(school?tr("反撃訓練","Relay drill"):enabled?tr("ゴースト  ON","Ghost  ON"):tr("ゴースト  OFF","Ghost  OFF"),
               b.x+70,b.y+b.height*.5f+6.f,b.width-79,layout.fit(15,17),trim);
    }

    auto figure=artwork(standingFor(g.pilot));
    if (figure.texture.IsValid()) {
        const float artScale=layout.fit(566,771)/figure.area.bottom;
        const float portraitHeight=layout.card(g.pilot).y-86.f;
        figure.area.bottom=std::min(figure.area.bottom,static_cast<int>(portraitHeight/artScale));
        const float h=figure.area.bottom*artScale;
        const float x=portraitX-layout.fit(7,14)*(1.f-arrive);
        const float y=86+h*.5f;
        shape(art::Halo,x,y,h*1.08f,h*1.15f,pilot.accent,.14f+.12f*(1.f-arrive));
        image(figure,x-3,y,figure.area.right*artScale,h,Ink,.61f,0,g.pilot==Pilot::Nagi);
        image(figure,x,y,figure.area.right*artScale,h,0xffffff,.75f+.25f*arrive,0,g.pilot==Pilot::Nagi);
    }
    code(pilot.callsign,detailX,112,layout.fit(14,17),pilot.accent);
    const float nameSize=layout.fit(47,62);
    const float nameWidth=std::min(layout.fit(171,306),typeWidth(pilot.name,nameSize,Type::Display));
    fitted(pilot.name,detailX-2,layout.fit(163,175),nameWidth,nameSize,Paper,Type::Display);
    const float weaponX=detailX+nameWidth+layout.fit(16,20);


    // Match the craft on the roster to both live firing lanes.
    const float cx=width-margin-layout.fit(41,78),cy=layout.fit(125,142);
    const float size=layout.fit(70,123);
    const float edgeOfDial=cx-size*.64f;
    if(career) pilotBest(g,edgeOfDial,edgeOfDial-detailX-layout.fit(113,148));
    fitted(pilot.weapon,weaponX,layout.fit(159,169),cx-size*.63f-weaponX,layout.fit(19,24),pilot.accent);
    const float light=.5f+.5f*wave(clock*2.4f);
    shape(art::Halo,cx,cy,size*1.7f,size*1.48f,pilot.accent,(.14f+.20f*(1.f-arrive))*light);
    // The wheel behind the craft indexes a third of a turn with each seat.
    const float bearing=(static_cast<int>(g.pilot)*2.f-(1.f-arrive)*.57f)*Pi/3.f;
    fitting(Fitting::Gear,cx,cy,size*.99f,.65f,bearing,0xc6b396);
    for(int i=0;i<24;++i) {
        const float a=Pi*i/12.f+bearing;
        const float dx=std::cos(a)*size,dy=std::sin(a)*size;
        const float end=i%6==0?.48f:.455f;
        line(cx+dx*.42f,cy+dy*.42f,cx+dx*end,cy+dy*end,i%6==0?2:1,pilot.accent,.60f);
    }
    for(int side:{-1,1}) {
        const float x=cx+side*size*.52f;
        line(x,cy-size*.24f,x,cy+size*.24f,1.f,pilot.accent,.45f);
        line(x,cy-size*.24f,x-side*6.f,cy-size*.24f,1.f,pilot.accent,.9f);
        line(x,cy+size*.24f,x-side*6.f,cy+size*.24f,1.f,pilot.accent,.9f);
    }
    const float rise=(1.f-arrive)*size*.057f;
    const float bank=(1.f-arrive)*.11f;
    fighter(g.pilot,cx+1,cy+4+rise,size/45.f,.80f,bank,1,Ink);
    fighter(g.pilot,cx,cy+rise,size/45.f,1.f,bank);
    const float gap=layout.fit(8,14), laneW=(width-margin-detailX-gap)*.5f;
    const char* extra=g.pilot==Pilot::Nagi?tr("交差弾が2発","2 cross shots"):
                      g.pilot==Pilot::Kohaku?tr("扇状弾が4発","4 fan shots"):tr("誘導弾が2発","2 seekers");
    const std::string guide=width<891.f?tr("低速で3連グレイズ → 次の通常射撃に","3 focus grazes → next normal volley adds "):
        tr("低速で敵弾を3回続けてかすめると、次の通常射撃に","Graze 3 rounds in focus. Your next normal volley adds ");
    if(g.bombTrial.open()) {
        const auto tip=g.pilot==Pilot::Nagi?tr("正面の弾を消して、大型機を攻め続けよう。","Fire under a large enemy to clear a lane and keep shooting."):
                       g.pilot==Pilot::Kohaku?tr("横一列の編隊には、中央の敵を狙おう。","Aim at the middle of a formation to catch both flanks."):
                       tr("狙いたい一機に近づいて、連鎖を始めよう。","Move close to the enemy you want to hit first.");
        fitted(tip,detailX,layout.fit(189,202),width-margin-detailX,layout.fit(15,17),pilot.accent);
    } else if(g.express.selected()) {
        ticket(detailX+15,layout.fit(184,196),.77f,3);
        fitted(tr("切符は早く取るほど高得点。連続回収で最大4倍。","Grab tickets early. Chain pickups for up to 4x."),
               detailX+41,layout.fit(189,202),width-margin-detailX-41,layout.fit(15,18),Gold);
    } else fitted(guide+extra+tr("加わる。","."),detailX,layout.fit(189,202),width-margin-detailX,layout.fit(15,17),pilotPreview.showingWings()?pilot.accent:Ice);
    const float lanesY=layout.fit(201,215);
    if(g.bombTrial.open()) bombRange(g,{detailX,lanesY,layout.bomb().width,468.f-lanesY});
    else {
        firingLane(false,{detailX,lanesY,laneW,468.f-lanesY});
        firingLane(true,{detailX+laneW+gap,lanesY,laneW,468.f-lanesY});
    }
    bombSwitch(g,layout);

    // All three nameplates change layout together, even when one English
    // callsign is much wider than the other two.
    const float tabSize=layout.fit(21,24);
    const float tabStart=layout.fit(58,81),tabEnd=layout.fit(28,38);
    const float labelRoom=layout.card(g.pilot).width-tabStart-tabEnd-layout.fit(23,31);
    bool showEquipment=true;
    for(std::size_t i=0;i<pilots.size();++i) {
        const auto& member=pilotInfo(static_cast<Pilot>(i),language);
        if(typeWidth(member.name,tabSize)+typeWidth(member.weapon,14.f)+17.f>labelRoom)
            showEquipment=false;
    }
    for (std::size_t i=0;i<pilots.size();++i) {
        const auto choice=static_cast<Pilot>(i);
        const auto& member=pilotInfo(choice,language);
        const auto tab=layout.card(choice);
        const bool selected=g.pilot==choice, hot=hover==pilotCommand(choice);
        consolePlate(selected?Finish::Lacquer:Finish::Blue,tab,1.f,selected || hot?0xffffff:0xbac6c9,8);
        pilotPortrait(choice,tab.x+8,tab.y+6,layout.fit(43,60),tab.height-12,selected?1.f:hot?.9f:.73f);
        const auto& row=g.bests.personal(choice,g.difficulty,g.extra);
        if(career && row.finished(g.extra)) {
            const float x=tab.x+layout.fit(29,38);
            rect(x-21,tab.y+31,42,17,Ink,.86f);
            pilotWing(x,tab.y+39.5f,.87f,row.complete(g.extra));
        }
        const float tx=tab.x+tabStart;
        code(member.callsign,tx,tab.y+18,layout.fit(10,12),selected?Champagne:member.accent);
        const float craft=tab.x+tab.width-tabEnd;
        fitted(member.name,tx,tab.y+43,labelRoom,tabSize,selected?Ivory:Ice);
        const float space=labelRoom-typeWidth(member.name,tabSize)-17.f;
        if(showEquipment)
            fitted(member.weapon,tx+labelRoom,tab.y+34,space,16,selected?member.accent:Ice,Type::Japanese,1);
        fighter(choice,craft,tab.y+tab.height*.5f,layout.fit(.73f,.93f),selected?1.f:hot?.88f:.62f);
    }
    consoleSwitch(layout.back(),MenuCommand::ReturnToTitle,tr("戻る","Back"),CancelKey);
    text(arrows,guideX,55,layout.fit(13,16),Ice);
    consoleSwitch(layout.test(),MenuCommand::OpenTestFlight,tr("試験飛行","Test flight"),{"H","LB"},false,layout.fit(19,21));
    consoleSwitch(layout.launch(),MenuCommand::Launch,
                  g.training.lesson==Lesson::ChoosePilot?tr("基礎訓練","Basics"):tr("出撃する","Launch"),ConfirmKey,true,24);
}

void Presentation::Impl::techniqueButton(const MenuButton& b,std::string_view label) {
    consoleSwitch(b,MenuCommand::OpenTechniques,label,{"T","Y"},false,19);
}

#include "PracticePreview.inl"

#include "TechniquePreview.inl"
#include "ExpressView.inl"

void Presentation::Impl::practiceSelect(const Game& g,float dt) {
    const bool study=g.screen==Screen::TechniqueSelect && g.studyingTechnique && g.techniqueCount()>0;
    const int pixels=context->window->GetWidth(),rows=context->window->GetHeight();
    const auto list=journalLayout(pixels,rows);
    const auto rack=practiceLayout(pixels,rows);
    const auto view=study?studyViewport(pixels,rows):
                    g.screen==Screen::TechniqueSelect?list.view:rack.view;
    zoom=view.scale; originX=view.x; originY=view.y;
    const float left=-originX/zoom,top=-originY/zoom;
    const float w=context->window->GetWidth()/zoom,h=context->window->GetHeight()/zoom;
    const int sector=std::clamp(g.practiceSector,1,ExtraSector);
    const int hovered=practiceStageFor(hover);
    // Keep the portrait and numbered keys on the same ticket while the
    // pointer crosses neighbouring rows on its way to a start position.
    rect(left,top,w,h,Ink);
    const int count=g.techniqueCount(), page=g.techniqueCursor/5;
    const int previewRow=g.techniqueCursor;
    if(g.screen==Screen::TechniqueSelect && count) {
        const auto& take=g.practiceJournal()[g.techniqueAt(previewRow)];
        cover(scenery[take.sector-1].horizon,left,top,w,h,.5f,.50f,1.03f,.75f);
    } else cover(Key,left,top,w,h,.72f,.42f,1.04f,view.compact?.44f:.83f);
    // Start the vignette at the physical edge, including the space
    // beyond the centred console on square and ultrawide windows.
    shape(art::FadeX,(680.f+left)*.5f,top+h*.5f,680.f-left,h,Ink,.96f);
    rain(left,top,w,h,view.compact?24:40,clock,.13f);
    if(study) {
        rect(left,top,w,h,Ink,.54f);
        studyPattern(g,view.compact,dt);
        return;
    }
    if(g.screen==Screen::TechniqueSelect) {
        const bool observatory=g.observatoryPage;
        fitting(Fitting::Wing,112,53,79);
        code(observatory?"EXTRA":"PATTERN LOG",166,34,13,Champagne);
        fitted(tr("弾幕練習","Pattern drills"),164,77,g.hasBothJournals()?196.f:350.f,37,Ivory,Type::Display);
        opponentTabs(g,count);
        if(g.hasBothJournals()) {
            const auto b=JournalVolumeButton;
            consoleSwitch(b,MenuCommand::OpenTechniques,observatory?tr("本編","Story"):"Extra",{"T","Y"},false,18);
        }
        const auto recordingPart=[this](const TechniqueTake& take) {
            std::string part(take.part(language));
            if(!take.legacy && (!take.phrasedBanks || !take.liveAmmunition || !take.fieldControl || !take.mobileCounter || !take.distinctFigures || (take.score().hasActionVariant() && !take.authoredActions) ||
               take.archivedSteps() || !take.fullField || (take.difficulty==Difficulty::Ultimate && !take.crossfireEnabled)))
                part+=part.empty()?tr("旧記録","Archive"):tr("  /  旧記録","  /  Archive");
            return part;
        };
        const int visible=std::clamp(count-page*5,0,5);
        if(visible>0) {
            const auto topRow=journalRow(1),lastRow=journalRow(visible);
            consolePlate(Finish::Case,{topRow.x-15,topRow.y-12,topRow.width+30,
                         lastRow.y+lastRow.height-topRow.y+24},1,0xffffff,11);
        }
        for(int row=0;row<visible;++row) {
            const int ordinal=page*5+row;
            const bool selected=ordinal==g.techniqueCursor,hot=techniqueRowFor(hover)==row;
            const auto& take=g.practiceJournal()[g.techniqueAt(ordinal)];
            const auto& district=districts[take.sector-1];
            const auto b=journalRow(row+1);
            consolePlate(selected?Finish::Lacquer:Finish::Blue,b,1,selected||hot?0xffffff:0xabb5b5,7);
            const auto part=recordingPart(take);
            fitted(take.name(language),b.x+17,b.y+(part.empty()?32.f:25.f),b.width*.405f,22,Paper);
            if(!part.empty()) fitted(part,b.x+18,b.y+43,b.width*.405f,13,Ice);
            drillMarks(b.x+b.width*.51f,b.y+26,4.6f,take.perfectRun);
            fitted(std::string(district.name.in(language))+(take.midboss()?tr("  中ボス P","  Mid P"):"  P")+digits(take.phase),b.x+b.width-14,b.y+21,b.width*.40f,15,Ice,Type::Japanese,1);
            text(std::string(take.rankName())+"  /  "+std::string(pilotInfo(take.pilot,language).name),
                 b.x+b.width-14,b.y+42,14,selected?Ivory:district.accent,Type::Japanese,1);
        }
        if(!view.compact && count>0) {
            const auto& take=g.practiceJournal()[g.techniqueAt(previewRow)];
            patternSample(g,take,list.preview,dt);
        } else {
            techniquePreview.clear();
        }
        const auto pageButton=[&](MenuButton b,MenuCommand command,std::string_view label) {
            consolePlate(hover==command?Finish::Lacquer:Finish::Blue,b);
            text(label,b.x+b.width*.5f,b.y+b.height*.5f+6.f,18,hover==command?Ivory:Paper,Type::Japanese,.5f);
        };
        if(count>5) {
            if(page>0) pageButton(TechniquePreviousButton,MenuCommand::TechniquePrevious,tr("前へ","Prev"));
            if((page+1)*5<count) pageButton(TechniqueNextButton,MenuCommand::TechniqueNext,tr("次へ","Next"));
            consolePlate(Finish::Glass,{218,533,168,41},1,0xffffff,7);
            code(digits(page+1,2)+"  /  "+digits((count+4)/5,2),302,560,18,Champagne,.5f);
        }
        consoleSwitch(PracticeBackButton,MenuCommand::ReturnToTitle,tr("地区選択へ","Districts"),CancelKey,false,18);
        if(count)
            consoleSwitch(StudyButton,MenuCommand::StudyTechnique,tr("半速で観察","Slow preview"),{"H","LB"},false,18);
        consolePlate(Finish::Glass,{74,654,455,60},1,0xffffff,7);
        controlKey(87,661,61,ConfirmKey.label(device));
        text(tr("開始","Start"),157,679,16,Ivory);
        controlKey(221,661,42,KeyLegend{"T","Y"}.label(device));
        fitted(tr("練習中にやり直す","Restart during drill"),271,679,234,16,Paper);
        drillMarks(117,697,5,TechniqueTake::CleanGoal);
        fitted(tr("被弾・ボムなしで3回連続回避","Dodge 3 times in a row without hits or bombs"),157,702,358,14,Ice);
        return;
    }
    originY-=rack.lift*zoom;
    fitting(Fitting::Wing,110,54,81);
    code("TRAINING",166,59,15,Champagne);
    text(tr("ステージ練習","Practice"),72,123,47,Ivory,Type::Display);
    if(g.practicePlan.direct()) barRecord(g,sector,g.practicePlan.firstBar,529,54,true);
    if(rack.lift>0) {
        const auto picture=rack.photograph();
        zoom=picture.scale; originX=picture.x; originY=picture.y;
        practiceEncounter(g,sector,true);
        zoom=view.scale; originX=view.x; originY=view.y;
    }
    consolePlate(Finish::Case,PracticeRack,1,0xffffff,13);
    for(int i=1;i<=ExtraSector;++i) {
        const auto row=practiceRow(i);
        const bool selected=i==sector;
        const auto& entry=districts[i-1];
        const bool quick=hover==practiceShortcut(i),hot=i==hovered || quick;
        consolePlate(selected?Finish::Lacquer:Finish::Blue,row,1,selected||hot?0xffffff:0xb2bbba,6);
        stationBadge(i,row.x+27,row.y+21,selected?33.f:30.f,hot || selected?1.f:.83f);
        code(i==ExtraSector?"EX":digits(i,2),row.x+55,row.y+27,16,selected?Champagne:entry.accent);
        fitted(entry.name.in(language),row.x+91,row.y+28,i==ExtraSector?197.f:263.f,20,selected?Ivory:Paper);
        const float lamp=row.x+row.width-22;
        if(i==ExtraSector) text(tr("難易度固定","Fixed"),lamp-17,row.y+26,14,Gold,Type::Japanese,1);
        pilotLamp(selected?Fitting::Amber:hot?Fitting::Turquoise:Fitting::Off,lamp,row.y+21,15,g.settings.glow());
        const auto shortcut=practiceShortcutButton(i);
        consolePlate(quick?Finish::Lacquer:Finish::Blue,shortcut,1.f,quick || selected?0xffffff:0xb8bbaa,6);
        const int ink=quick?Ivory:selected?Gold:Champagne;
        for(float dx:{15.f,25.f}) {
            const float x=shortcut.x+dx+(quick?2.f:0.f);
            line(x,row.y+14,x+7,row.y+21,2,ink);
            line(x+7,row.y+21,x,row.y+28,2,ink);
        }
    }
    if(!view.compact) practiceEncounter(g,sector);
    const auto startOption=[&](const MenuButton& button,MenuCommand command,PracticeStart point,const char* label) {
        const bool selected=g.practicePlan.start==point;
        const bool hot=hover==command;
        consolePlate(selected?Finish::Lacquer:Finish::Blue,button,1,selected||hot?0xffffff:0xc1c7c6,7);
        pilotLamp(selected?Fitting::Amber:hot?Fitting::Turquoise:Fitting::Off,button.x+19,button.y+22,14,g.settings.glow());
        fitted(label,button.x+button.width*.55f,button.y+29,button.width-48,19,selected?Ivory:Ice,Type::Japanese,.5f);
    };
    startOption(ApproachButton,MenuCommand::PracticeApproach,PracticeStart::Road,tr("道中から","Route"));
    startOption(InterceptButton,MenuCommand::PracticeIntercept,PracticeStart::Midboss,tr("中ボス","Midboss"));
    startOption(GuardianButton,MenuCommand::PracticeGuardian,PracticeStart::Guardian,tr("ボス","Boss"));
    if(g.practicePlan.direct()) {
        const int first=g.practicePlan.firstBar;
        const int total=g.practicePlan.barCount(sector);
        const auto barStep=[&](MenuButton b,MenuCommand action,bool enabled,std::string_view label) {
            const bool hot=hover==action && enabled;
            consolePlate(hot?Finish::Lacquer:Finish::Blue,b,enabled?1.f:.51f,0xffffff,7);
            code(label,b.x+b.width*.5f,b.y+30,15,enabled?Paper:Muted,.5f);
        };
        barStep(barStepButton(total,false),MenuCommand::PreviousBar,first>1,device==PromptDevice::Gamepad?"< LB":"< Q");
        barStep(barStepButton(total,true),MenuCommand::NextBar,first<total,device==PromptDevice::Gamepad?"RB >":"E >");
        for(int i=1;i<=total;++i) {
            const auto cap=practiceKey(i,total);
            const bool on=first==i,hot=hover==practiceBarKey(i);
            const float cx=cap.x+cap.width*.5f;
            consolePlate(on?Finish::Lacquer:Finish::Ceramic,{cap.x+1,cap.y+(on?5.f:1.f),cap.width-2,on?40.f:42.f},
                         1,hot||on?0xffffff:0xd7c5a9,4);
            if(on) pilotLamp(Fitting::Amber,cx,cap.y+11,10,g.settings.glow());
            fitted(digits(i),cx,cap.y+(on?34.f:28.f),cap.width-7,18,on?Ivory:0x28190e,Type::Mono,.5f);
        }
        const auto where=english()?"Start on bar "+digits(first)+" of "+digits(total):
                         "全"+digits(total)+"本のうち "+digits(first)+"本目から";
        fitted(view.compact?where+"    /    "+sealTarget(g.practicePlan.sealGoal(sector)):where,
               301,587,426,17,Champagne,Type::Japanese,.5f);
    } else {
        paperTicket({74,517,455,67});
        fitted(tr("道中から地区ボス撃破まで","From launch to the district boss"),101,547,308,19,Letterpress,Type::Display);
        const auto goal=sealTarget(g.practicePlan.sealGoal(sector));
        const auto parts=tr("中ボス ","Midboss ")+digits(midbossFor(sector).phases)+tr("  ＋  ボス ","  +  Boss ")+digits(bossFor(sector).phases);
        sealMark(107,564,6,true,LacquerInk);
        fitted(goal+"    /    "+parts,121,570,291,15,Sepia);
        code(sector==ExtraSector?"EX":digits(sector,2),476,558,22,0x762b21,.5f);
    }
    consoleSwitch(PracticeBackButton,MenuCommand::ReturnToTitle,tr("タイトルへ","Title"),CancelKey,false,18);
    consoleSwitch(PracticeConfirmButton,MenuCommand::Launch,
                  sector==ExtraSector?tr("パイロットへ","Pilot select"):tr("難易度へ","Difficulty"),ConfirmKey,true,20);
    practiceReel(g);
    text(tr("↑ ↓  地区","↑ ↓  District"),76,674,16,Ice);
    text(tr("← →  開始地点","← →  Start point"),76,699,16,Ice);
}

void Presentation::Impl::practiceResult(const Game& g) {
    const auto view=practiceViewport(context->window->GetWidth(),context->window->GetHeight());
    zoom=view.scale; originX=view.x; originY=view.y;
    const float left=-originX/zoom,top=-originY/zoom;
    const float w=context->window->GetWidth()/zoom,h=context->window->GetHeight()/zoom;
    const int index=std::clamp(g.sector,1,ExtraSector)-1;
    const bool cleared=g.screen==Screen::PracticeClear;
    const int accent=cleared?districts[index].accent:Red;
    rect(left,top,w,h,Ink);
    cover(backgrounds[index],left,top,w,h,.54f,.45f,1.05f,view.compact?.49f:.77f);
    if(!view.compact) practicePortrait(g,cleared);
    shape(art::FadeX,view.compact?300.f:370.f,360,view.compact?600.f:740.f,h,Ink,.99f);
    rain(left,top,w,h,view.compact?24:40,clock,.13f);
    stationBadge(index+1,109,67,75);
    code(g.extra?"STAGE PRACTICE  /  EXTRA":"STAGE PRACTICE  /  "+digits(index+1,2)+"  /  "+
         std::string(difficultyName(g.difficulty)),165,53,15,Champagne);
    std::string route(districts[index].name.in(language));
    if(g.practicePlan.direct()) route+="  /  "+std::string(g.practicePlan.opponent(g.sector).hull(language))+"  P"+digits(g.practicePlan.firstBar);
    fitted(route,164,90,441.f,g.practicePlan.direct()?21.f:27.f,Paper,Type::Display);
    brassRule(75,605,119);
    text(cleared?tr("練習クリア","Cleared"):tr("練習終了","Flight over"),70,196,60,Ivory,Type::Display);
    if(g.phaseSeal.newDecodes>0) {
        const float end=602.f;
        const std::string label=tr("新たに解読  ","Decoded  +")+digits(g.phaseSeal.newDecodes)+tr(" 本","");
        sealMark(end-typeWidth(label,17)-18,184,7,true,accent);
        text(label,end,190,17,accent,Type::Japanese,1);
    }
    const auto page=flightLedger({6,213,627,293});
    const float x=page.x,end=x+page.width,topY=page.y;
    code("SCORE",x,topY+15,15,Sepia);
    fitted(digits(g.player.score,8),x-1,topY+61,292,45,Letterpress,Type::Mono);
    text(tr("弾幕解読","Seals"),end,topY+15,15,Sepia,Type::Japanese,1);
    const int goal=g.practiceSealGoal();
    code(digits(g.phaseSeal.taken)+" / "+digits(goal),end,topY+55,26,g.phaseSeal.taken==goal?JadeInk:LacquerInk,1);
    rect(x,topY+76,page.width,1,Sepia,.51f);
    const auto entry=[&](bool mid,float baseline) {
        const int bars=(mid?midbossFor(g.sector):bossFor(g.sector)).phases;
        text(mid?tr("中ボス","Midboss"):tr("ボス","Guardian"),x,baseline,16,Letterpress);
        if(g.practicePlan.direct() && mid!=g.practicePlan.interceptor()) {
            text(tr("区間外","Not selected"),x+107,baseline,15,Sepia);
            return;
        }
        const float pitch=(page.width-108.f)/10;
        const int start=g.practicePlan.direct()?g.practicePlan.firstBar:1;
        for(int n=1;n<=bars;++n) {
            const float at=x+107.f+pitch*(n-1);
            const bool first=g.practicePlan.direct() && n==start;
            text(digits(n),at,baseline,14,first?LacquerInk:Sepia,Type::Mono,0,n<start?.38f:1.f);
            if(first) rect(at-1,baseline+3,11,1,LacquerInk,.9f);
        }
        printBars(g,g.sector,mid,x+129.f,baseline-6,pitch,6.f,start);
    };
    entry(true,topY+103);
    entry(false,topY+134);
    rect(x,topY+150,page.width,1,Sepia,.51f);
    const auto stat=[&](float at,std::string_view name,int number) {
        code(name,at,topY+178,13,Sepia);
        code(digits(number),at+137,topY+179,19,Letterpress,1);
    };
    stat(x,"GRAZE",g.player.grazes);
    stat(x+168,"MAX CHAIN",g.player.bestGrazeChain);
    stat(end-138,"BEST LINK",g.player.link.best);
    if(const auto stop=g.nextPractice()) {
        const auto part=stop->start==PracticeStart::Guardian?tr("ボス","Guardian"):
                        stop->start==PracticeStart::Midboss?tr("中ボス","Midboss"):tr("道中から","Approach");
        const std::string next=tr("次へ   ","Next   ")+std::string(districts[stop->district-1].name.in(language))+"   /   "+part;
        consoleSwitch(NextPracticeButton,MenuCommand::NextPractice,next,{"R","X"},false,18);
    }
    consoleSwitch(RetryButton,MenuCommand::Launch,
                  g.practicePlan.direct()?tr("同じ地点から","Same start"):tr("この面を再挑戦","Try again"),ConfirmKey,true);
    if(g.canReview()) reviewButton(g);
    if(g.canRevisitHit()) techniqueButton(HitPracticeButton,practiceLabel(g.practiceJournal()[g.hitTechnique]));
    consoleSwitch(ResultReturnButton,MenuCommand::ReturnToTitle,tr("面選択に戻る","Districts"),ReportBackKey,false,16);
}

#include "DistrictReportView.inl"

void Presentation::Impl::dawnBackdrop(float opacity) {
    const auto first=quads.size();
    const float x=-originX/zoom,y=-originY/zoom;
    const float w=context->window->GetWidth()/zoom,h=context->window->GetHeight()/zoom;
    rect(x,y,w,h,Ink);
    const Art dawn=artwork(Dawn).texture.IsValid()?Dawn:Spire;
    cover(dawn,x,y,w,h,.5f,.45f,1.08f,.78f);
    rect(x,y,w,h,Ink,.30f);
    rain(x,y,w,h,35,clock,.12f);
    fadeSpritesFrom(first,opacity);
}

void Presentation::Impl::observatoryBackdrop(float opacity,bool sunrise) {
    const auto first=quads.size();
    const float x=-originX/zoom, y=-originY/zoom;
    const float w=context->window->GetWidth()/zoom,h=context->window->GetHeight()/zoom;
    cover(scenery[ExtraSector-1].horizon,x,y,w,h,.52f,.48f,1.04f);
    rect(x,y,w,h,Ink,sunrise?.20f:.36f);
    fadeSpritesFrom(first,opacity);
}

void Presentation::Impl::prologueBackdrop(float opacity) {
    const float x=-originX/zoom,y=-originY/zoom;
    const float w=context->window->GetWidth()/zoom,h=context->window->GetHeight()/zoom;
    const float age=clock-dialogueEnteredAt;
    const Art backdrop=artwork(LeveeStation).texture.IsValid()?LeveeStation:RainQuarter;
    const auto sheet=artwork(backdrop);
    // Frame the whole carriage and wet rails above the dialogue panel on tall screens.
    // The bottom of the shot falls into shadow behind the text.
    const float portrait=1.f-ease((w/h-.70f)/.55f);
    const float shotHeight=1.f-.17f*portrait;
    const float feather=.12f*portrait;
    const auto crop=coverCrop(sheet,w,h*shotHeight,.57f,.42f,1.f+.04f*ease(age/20.f));
    const float pictureOpacity=.95f*ease(age/.48f)*opacity;
    rect(x,y,w,h,Ink,opacity);
    if(backdrop==LeveeStation && stationPipeline && stationConstants.IsValid() && rainQuad && pictureOpacity>0.f) {
        const float sw=static_cast<float>(sheet.area.right),sh=static_cast<float>(sheet.area.bottom);
        // Follow the second page once, even if another page opens before the lamps have settled.
        const float change=stationReversedAt<0.f?0.f:clock-stationReversedAt;
        const float red=1.f-ease((change-.38f)/.29f);
        const float white=ease((change-.83f)/.45f);
        std::array<float,RainConstants> values{
            -1.f,1.f,2.f,-2.f*shotHeight,
            crop.area.left/sw,crop.area.top/sh,(crop.area.right-crop.area.left)/sw,(crop.area.bottom-crop.area.top)/sh,
            red,white,pictureOpacity,feather
        };
        drawIllustration(sheet,stationPipeline.get(),stationConstants,values);
    } else {
        image(crop,x+w*.5f,y+h*shotHeight*.5f,w,h*shotHeight,0xffffff,pictureOpacity);
        if(feather>0.f) {
            const float depth=h*shotHeight*feather;
            shape(art::FadeY,x+w*.5f,y+h*shotHeight-depth*.5f,w,depth,Ink,opacity,Pi);
        }
    }
    rain(x,y,w,h,32,clock,.11f*opacity);
}

#include "RadioPanel.inl"

void Presentation::Impl::dialogue(const Game& g,float dt,float entrance) {
    const auto lines=dialogueFor(g.scene(),g.story);
    if (lines.empty()) return;
    const int district=std::clamp(g.sector,1,ExtraSector)-1;
    const bool closing=g.epilogue;
    const bool opening=g.screen==Screen::Prologue;
    const int index=std::clamp(static_cast<int>(g.dialogueLine),0,static_cast<int>(lines.size())-1);
    const auto script=pilotDialogueLine(g.scene(),g.story,g.pilot,index,language);
    if (lastDialogueLine!=index) {
        lastDialogueLine=index;
        lineAge=0;
    } else {
        lineAge+=dt;
    }
    const float settled=ease(lineAge/.18f);
    const auto& location=districts[district];
    const auto cast=dialogueCast(g.scene(),g.story,g.pilot,index);
    const auto previous=dialogueCast(g.scene(),g.story,g.pilot,index-1);
    const int colorKey=speakerInk(script.speaker);
    const int badgeInk=closing?Teal:location.accent;
    const float windowWidth=static_cast<float>(context->window->GetWidth());
    const float windowHeight=static_cast<float>(context->window->GetHeight());
    const float previousX=originX, previousY=originY, previousZoom=zoom;
    const auto layout=radioLayout(int(windowWidth),int(windowHeight));
    const bool narrow=layout.view.compact;
    zoom=layout.view.scale; originX=layout.view.x; originY=layout.view.y;
    const float stageWidth=layout.width;
    const float margin=layout.margin;
    const float panelY=narrow?(stageWidth<700?469.f:496.f):516.f;
    const float panelWidth=stageWidth-2*margin;
    const float panelHeight=layout.bottom-panelY;
    const float padding=layout.pad;
    float bodySize=narrow?(stageWidth<430?20.f:stageWidth<700?24.f:26.f):28.f;
    const float x=-originX/zoom, y=-originY/zoom;
    const float w=windowWidth/zoom, h=windowHeight/zoom;
    if(g.extra && (opening || closing)) observatoryBackdrop(1.f,closing);
    else if(closing) dawnBackdrop(1.f);
    else if(opening) {
        if (index>=1 && stationReversedAt<0.f) stationReversedAt=clock;
        prologueBackdrop(1.f);
    }
    const auto firstRadio=quads.size();
    if (!closing && !opening) {
        rect(x,y,w,h,Ink,.28f);
    }
    shape(art::FadeY,stageWidth*.5f,72,stageWidth,144,Ink,.67f);
    const auto standing=[&](Art id,float cx,bool speaking,float opacity,float scale=1.f) {
        if (opacity<=0.f) return;
        const Image im=artwork(id);
        if (!im.texture.IsValid()) return;
        const float base=narrow?std::min(697.f,530.f+.20f*stageWidth):701.f;
        const float height=(base+(speaking?3.f*settled:-9.f))*scale;
        const float width=height*im.area.right/im.area.bottom;
        const float top=narrow?56.f+base-height:725.f-height;
        image(im,cx,top+height*.5f,width,height,speaking?0xffffff:0x8ea3ae,opacity);
    };
    const float left=narrow?stageWidth*.25f:333.f, right=narrow?stageWidth*.75f:955.f;
    if (cast.opponent) standing(speakerArt(*cast.opponent),right,script.speaker==*cast.opponent,1.f);
    // Keep both faces to the left of the flight path; the caller joins over the pilot's inboard shoulder.
    const float join=cast.ally ? (previous.ally || index==0 ? 1.f : settled) : 0.f;
    const float pilotX=left-std::min(95.f,stageWidth*.075f)*join;
    const float allyX=left+std::min(94.f,stageWidth*.115f);
    const bool allySpeaks=cast.ally==script.speaker;
    const auto drawAlly=[&] {
        if (index>0 && previous.ally!=cast.ally && previous.ally && lineAge<.075f) {
            standing(speakerArt(*previous.ally),allyX,false,1.f-ease(lineAge/.075f),.83f);
        } else if (cast.ally) {
            const float opacity=previous.ally && previous.ally!=cast.ally ? ease((lineAge-.075f)/.105f) : join;
            standing(speakerArt(*cast.ally),allyX,allySpeaks,opacity,.83f);
        }
    };
    if (!allySpeaks) drawAlly();
    if (!opening) standing(standingFor(g.pilot),pilotX,script.speaker==cast.protagonist,1.f);
    if (allySpeaks) drawAlly();
    if(g.radio.history) {
        transmissionLog(g,layout);
        fadeSpritesFrom(firstRadio,entrance);
        originX=previousX; originY=previousY; zoom=previousZoom;
        return;
    }
    // Leave the upper corners free for the pilot and their wingmate, even
    // when the longer English plate and the receiver are both visible.
    const float badgeY=narrow?10.f:14.f;
    const bool tiny=stageWidth<440;
    const float badgeW=std::min(english()?361.f:closing?292.f:260.f,stageWidth-2*margin);
    const float badgeX=opening?margin:(stageWidth-badgeW)*.5f;
    consolePlate(Finish::Glass,{badgeX,badgeY,badgeW,45},1,0xffffff,6);
    if(opening || closing) pilotLamp(Fitting::Amber,badgeX+20,badgeY+22,15,g.settings.glow());
    else stationBadge(district+1,badgeX+27,badgeY+22,36);
    const float stationX=badgeX+(opening || closing?117.f:127.f);
    const auto prefix=opening?std::string("PROLOGUE"):closing?std::string("EPILOGUE"):
                      g.extra?std::string("EXTRA"):digits(g.sector,2)+" / "+digits(FinalSector,2);
    code(prefix,badgeX+(opening || closing?35.f:55.f),badgeY+27,13,opening || closing?Champagne:badgeInk);
    const auto name=opening?(g.extra?tr("翌朝・堤防駅","Levee Station at Dawn"):tr("堤防駅","Levee Station")):
        closing?(g.extra?tr("暁の観測環","Dawn Observatory"):tr("夜明けの零番街","Sunrise in District Zero")):
        location.name.in(language);
    fitted(name,stationX,badgeY+29,badgeX+badgeW-stationX-14,20,Ivory,Type::Display);

    receiverPlate(layout,panelY);
    const float from=margin+padding,to=stageWidth-from;
    const int boss=bossSpeakerSector(script.speaker),mid=midbossSpeakerSector(script.speaker);
    const bool inbound=boss || mid;
    // Characters appear at the pace the simulation reveals them, so a press always shows the whole line.
    const int shown=revealedCharacters(script.text,g.dialogueAge,language);
    const bool revealed=shown>=characterCount(script.text);
    fitting(Fitting::Speaker,from+16,panelY+26,32);
    pilotLamp(inbound?Fitting::Amber:Fitting::Turquoise,from+38,panelY+34,11,
              g.settings.glow()*(revealed?.26f:1.f));
    const auto sender=speakerName(script.speaker,language);
    const float senderW=std::min(typeWidth(sender,23,Type::Display),to-from-(tiny?144.f:206.f));
    fitted(sender,from+50,panelY+34,senderW,23,colorKey,Type::Display);
    const std::string_view id=boss?bossFor(boss).callsign:mid?midbossFor(mid).callsign:
                              cast.protagonist==script.speaker?pilotInfo(g.pilot).callsign:"RADIO";
    const float idWidth=std::min(typeWidth(id,14,Type::Mono),tiny?83.f:142.f);
    fitted(id,to,panelY+31,idWidth,14,colorKey,Type::Mono,1);
    brassRule(from+senderW+67,to-idWidth-19,panelY+26,.49f);
    const float bodyWidth=panelWidth-2*padding-(narrow?12.f:34.f);
    // Fit the complete line so a long radio message cannot grow into
    // the controls or change font size halfway through the typewriter reveal.
    while(bodySize>15.f && wrapped(script.text,0,0,bodyWidth,bodySize,bodySize+8,0)>panelHeight-133.f)
        bodySize-=1.f;
    wrapped(script.text,margin+padding,panelY+78,
            bodyWidth,bodySize,bodySize+8,.86f+.14f*settled,Paper,firstCharacters(script.text,shown).size());
    radioControls(g,layout,index+1==static_cast<int>(lines.size()),revealed,colorKey);
    // The closing transmission rises over the same skyline already revealed by the last blast.
    fadeSpritesFrom(firstRadio,entrance);
    originX=previousX; originY=previousY; zoom=previousZoom;
}

void Presentation::Impl::crewPortrait(Crew crew,float x,float y,float size,float opacity) {
    if (crew==Crew::Nagi) {
        cover(Key,x,y,size,size,.85f,.32f,2.15f,opacity);
        return;
    }
    Image face=artwork(RelayFaces);
    if (!face.texture.IsValid()) return;
    const int count=3, card=static_cast<int>(crew)-1;
    const int left=face.area.right*card/count, right=face.area.right*(card+1)/count;
    const int side=std::min(right-left,face.area.bottom);
    const int u=(left+right-side)/2, v=(face.area.bottom-side)/2;
    face.area={u,v,u+side,v+side};
    image(face,x+size*.5f,y+size*.5f,size,size,0xffffff,opacity);
}

float Presentation::Impl::radio(const Game& g,float x,float top,float w,bool panel) {
    const float t=g.sectorTime;
    if(g.practice || t>=RadioWindow || !g.enemies.empty() || !g.bullets.empty() || w<100.f) return 0.f;
    const float outgoing=ease((RadioWindow-t)/.30f);
    const float onAir=t-(g.sector>1 && !g.extra?ArrivalDuration:0.f);
    if(g.arrival>0.f || onAir<=0.f) return outgoing;
    auto brief=districts[std::clamp(g.sector,1,ExtraSector)-1];
    if(g.sector==3 && g.story.carriageVoice)
        brief.first={Crew::Mio,{"沿線電話、よく聞こえる。七両目は分岐で待つよ。","Loud and clear. Seven will wait at the fork."}};
    const int ink=brief.accent;
    const bool slim=panel && w<230.f;
    const float row=panel?115.f:52.f;
    const float h=panel?269.f:137.f;
    // On narrow displays use the empty sky at launch. A pilot flying up
    // through the transmission keeps both the ship and its centre in sight.
    const float room=panel?1.f:std::lerp(.21f,1.f,ease((g.player.pos.y-top-h-9.f)/68.f));
    const float a=ease(onAir/.2f)*ease((outgoing-.28f)/.72f)*room;
    const float y=top+6.f*(1.f-ease(onAir/.28f));
    if(panel) consolePlate(Finish::Glass,{x,y,w,h},a,0xffffff,6);
    else {
        consolePlate(Finish::Glass,{x,y,w,h},a,0xffffff,5);
        rect(x+6,y+9,2.f,h-18.f,ink,.78f*a);
    }
    text("RADIO",x+12,y+19,12,ink,Type::Mono,0,a);
    for(int i=0;i<4;++i) {
        const float level=4.f+2.f*i;
        rect(x+57+4*i,y+19-level,2.f,level,ink,a*(.5f+.43f*wave(onAir*13.f-i*.8f)));
    }
    if(w>=196.f || !english()) fitted(brief.name.in(language),x+w-10,y+20,w-90.f,14.f,Ice,Type::Japanese,1,a);
    rect(x+10,y+26,w-20,1,Ice,.22f*a);
    const auto transmission=[&](const Transmission& line,float lineY,float strength){
        const auto name=line.crew==Crew::Nagi && g.pilot!=Pilot::Nagi
            ? std::string_view{tr("凪  /  後席・航法","Nagi  /  Navigator")} : crewNames[static_cast<int>(line.crew)].in(language);
        const float alpha=strength*a;
        const float face=slim?33.f:panel?45.f:39.f;
        const float tx=x+face+20.f;
        crewPortrait(line.crew,x+11,lineY,face,alpha);
        rect(x+11,lineY+face-1,face,1,ink,alpha*.78f);
        fitted(name,tx,lineY+(slim?21.f:13.f),x+w-10.f-tx,panel?13.f:12.f,ink,Type::Japanese,0,alpha);
        float size=slim?14.f:panel?16.f:15.f;
        const float start=slim ? x+11.f : tx;
        const float right=x+w-10.f;
        const auto words=line.words.in(language);
        const float offset=slim?54.f:panel?37.f:32.f;
        while(size>12.f && wrapped(words,0,0,right-start-size*.55f,size,panel?size+4.f:16.f,0)>row-offset-5.f)
            size-=1.f;
        wrapped(words,start,lineY+offset,right-start-size*.55f,size,panel?size+4.f:16.f,alpha);
    };
    const float upper=y+(panel?40.f:32.f);
    transmission(brief.first,upper,1.f);
    const float reply=ease((onAir-.48f)/.2f);
    if(panel) rect(x+11,upper+row-12,w-22,1,Ice,.16f*reply*a);
    transmission(brief.reply,upper+row+4.f*(1.f-reply),reply);
    return outgoing;
}

#include "CollectionVisuals.inl"

void Presentation::Impl::pickupBadge(const Pickup& pickup,const Player& pilot,float width) {
    const auto [x,y]=pickup.pos;
    const float glow=pickup.attracted?1.f:wave(pickup.age*6.f);
    if(pickup.swept && pickup.age>=Pickup::Ejection) {
        const Vec2 delta{pilot.pos.x-x,pilot.pos.y-y};
        const auto direction=pickup.approach(delta,std::hypot(delta.x,delta.y),width);
        const float dx=-direction.x,dy=-direction.y;
        const float run=std::clamp((pickup.age-Pickup::Ejection)*200.f,0.f,24.f);
        if(run>1.f) for(float side:{-1.f,1.f}) {
            const float a=x+dx*9.f-dy*5.f*side;
            const float b=y+dy*9.f+dx*5.f*side;
            const float tail=run*(side>0?1.f:.68f);
            line(a,b,a+dx*tail,b+dy*tail,1.2f,Teal,.42f);
        }
    }
    const int tier=pickup.scoreMultiplier;
    if(pickup.kind==PickupKind::Score && tier>=2) {
        const int ink=tier==4?Teal:ArcBlue;
        const auto angle=std::atan2(y-pilot.pos.y,x-pilot.pos.x);
        const float c=std::cos(angle),s=std::sin(angle);
        for(int i=1;i<tier;++i) {
            const float along=6.f+i*5.f;
            const float tx=x+c*along,ty=y+s*along;
            for(float side:{-1.f,1.f})
                line(tx,ty,tx+c*4-s*3*side,ty+s*4+c*3*side,1.3f,ink,1.f-i*.19f);
        }
    }
    supplyBadge(pickup.kind,x,y,1.f,glow,tier==4);
}

void Presentation::Impl::powerGauge(float x,float y,float width,float height,int level) {
    const float gap=3.f, cell=(width-gap*(MaxPower-1))/MaxPower;
    for(int i=0;i<MaxPower;++i) {
        const float at=x+i*(cell+gap);
        rect(at,y,cell,height,i<level?PowerGreen:Ice,i<level?.90f:.15f);
        if(i==level-1 && powerFlash>0) rect(at,y,cell,height,Paper,powerFlash/.50f);
    }
}

void Presentation::Impl::linkGauge(const Game& game,float x,float baseline,float width,bool compact) {
    const auto& link=game.player.link;
    // The road timer has no kills to link during a duel. Only borrow the
    // heading for the instant a collection or a drone interception pays out.
    const auto ticket=sealStrip(game);
    const auto& collection=game.collection;
    const int bonus=game.phaseSeal.interception;
    const bool paid=ticket.count && bonus && std::any_of(effects.rbegin(),effects.rend(),[&](const FlightEffect& e){
        return e.droneBreak && e.value==bonus && e.droneBreak->midboss==(game.midbossPhase>0);
    });
    if(ticket.count && !compact) {
        punchRail(game,ticket,x,baseline+7,width);
        baseline-=11.f;
    }
    if(collection.remaining>0.f || paid) {
        const bool rain=collection.remaining>0.f;
        const int tint=rain?ArcBlue:bonus==400?Gold:Teal;
        code(rain?(compact?"GET":"RAIN"):(compact?"DRONE":"INTERCEPT"),x,baseline,compact?12.f:14.f,tint);
        code("+"+digits(rain?collection.points():bonus),x+width,baseline,compact?15.f:21.f,rain?Gold:tint,1);
        return;
    }
    if(ticket.count) {
        const auto mark=ticket.stamp(game.phaseSeal,ticket.bar);
        const bool stamped=mark==PhaseSeal::Mark::Decoded;
        const int ink=ticket.open?Teal:stamped?Gold:0xe5a183;
        if(compact) {
            sealMark(x+7,baseline-4.f,5.f,ticket.open || stamped,ink);
            const std::string readout=stamped?"+"+digits(ticket.potential):ticket.open?digits(ticket.potential):"--";
            code(readout,x+width,baseline,15,ink,1);
        } else {
            const auto label=stamped?tr("解読済","SEALED"):tr("解読点","SEAL");
            const std::string value=ticket.open?digits(ticket.potential):stamped?"+"+digits(ticket.potential):tr("対象外","VOID");
            text(label,x,baseline,16,ink);
            if(ticket.open || stamped) code(value,x+width,baseline,20,ticket.open?Ivory:Gold,1);
            else text(value,x+width,baseline,16,ink,Type::Japanese,1);
        }
        return;
    }
    if(game.drillIndex>=0) {
        const auto& take=game.practiceJournal()[game.drillIndex];
        code("BEST",x,baseline,compact?12.f:14.f,Brass);
        code(digits(take.perfectRun)+"/"+digits(TechniqueTake::CleanGoal),x+width,baseline,compact?14.f:20.f,
             take.perfectRun==TechniqueTake::CleanGoal?Gold:Ivory,1);
        return;
    }
    const int ink=link.bridged?Gold:ArcBlue;
    const auto cut=std::find_if(effects.rbegin(),effects.rend(),[](const FlightEffect& e) {
        return e.type==EventKind::RelayCut;
    });
    const bool receipt=cut!=effects.rend();
    code(compact || (receipt && width<184.f)?"LINK":"SIGNAL LINK",x,baseline,compact?12.f:14.f,link.count?ink:Muted);
    const float countX=compact && receipt?x+44.f:x+width;
    code(digits(link.count,2),countX,baseline,compact?15.f:22.f,link.count?Paper:Muted,1);
    if(receipt) {
        const float opacity=ease((cut->duration-cut->age)/.19f);
        const auto award=digits(RelayWindow::cutScore(cut->value,cut->boostedCut));
        const auto cue=cut->boostedCut ? (compact?"CUT+":"CUT x4  +")+award : "CUT "+digits(cut->value);
        const float room=compact ? width-46.f : width-(width<184.f ? 78.f : 138.f);
        fitted(cue,x+width-(compact?0.f:33.f),baseline,std::max(room,37.f),
               compact?9.f:12.f,cut->boostedCut?Gold:art::relayTrim(cut->relayId),Type::Mono,1.f,opacity);
    }
    const float y=baseline+(compact?4.f:8.f);
    rect(x,y,width,2,Ice,.17f);
    if(link.count==0) return;
    const float fraction=std::clamp(link.remaining/(SignalLink::Window+SignalLink::Bridge),0.f,1.f);
    const float fill=width*fraction;
    rect(x,y,fill,2,ink,.90f);
    rect(x+std::max(0.f,fill-2.f),y-1.f,std::min(fill,2.f),4,Paper);
    // A fresh kill fills the long rail. The remaining notch is the extra time one graze can lend.
    const float mark=width*SignalLink::Window/(SignalLink::Window+SignalLink::Bridge);
    rect(x+mark,y-1,1,4,Ice,.6f);
    if(linkFlash>0.f) rect(x,y,fill,2,Paper,linkFlash/.24f);
}

void Presentation::Impl::sealMark(float x,float y,float radius,bool whole,int ink,float alpha) {
    const float r=radius;
    if(whole) {
        for(int side:{-1,1}) {
            line(x,y-r,x+side*r,y,1.3f,ink,alpha);
            line(x+side*r,y,x,y+r,1.3f,ink,alpha);
        }
        shape(art::Gem,x,y,4,5,Paper,alpha);
    } else {
        line(x-r,y,x-1,y-r+1,1.3f,Muted,alpha);
        line(x+1,y+r-1,x+r,y,1.3f,Muted,alpha);
        line(x-r*.65f,y+r*.65f,x+r*.65f,y-r*.65f,1.2f,Muted,alpha);
    }
}

void Presentation::Impl::cockpitSurround(const FlightLayout& view,float screenW,float screenH,
                                         float opacity,bool maskField) {
    if (opacity<=0.f) return;
    zoom=1; originX=originY=0;
    rect(0,0,screenW,screenH,Ink);
    cover(Key,0,0,screenW,screenH,.54f,.48f,1.03f,view.sidePanels?.19f:.12f);
    if(view.sidePanels) {
        rect(0,0,view.field.x,screenH,Ink,.42f);
        rect(view.right.x,0,view.right.width,screenH,Ink,.72f);
    } else {
        const auto& hud=view.topHud;
        rect(hud.x,hud.y,hud.width,hud.height,Ink,.80f);
    }
    const float strokeWidth=std::max(1.f,view.scale());
    stroke(view.field.x-strokeWidth,view.field.y-strokeWidth,view.field.width+2*strokeWidth,
           view.field.height+2*strokeWidth,Brass,.78f);
    for(const float edge : {view.field.x-2*strokeWidth,view.field.x+view.field.width}) {
        rect(edge,view.field.y-strokeWidth,2*strokeWidth,28*strokeWidth,Champagne);
        rect(edge,view.field.y+view.field.height-27*strokeWidth,2*strokeWidth,28*strokeWidth,Champagne);
    }
    if(!maskField) return;
    // During the shot the city extends behind the cockpit. Reveal the glass
    // at its final position, leaving the central ground and actors untouched.
    fadeSpritesFrom(0,opacity);
    const auto& field=view.field;
    const std::array<FlightRect,4> surround{{
        {0,0,field.x,screenH}, {field.x+field.width,0,screenW-field.x-field.width,screenH},
        {field.x,0,field.width,field.y}, {field.x,field.y+field.height,field.width,screenH-field.y-field.height}
    }};
    for(const auto& band:surround) {
        if(band.width<=0 || band.height<=0) continue;
        Tsukino::Renderer::DrawCommand command{};
        command.pass=Tsukino::Renderer::RenderPass::Overlay;
        command.sortOrder=layer++;
        command.hasClipRect=true;
        command.clipRect=clipRect(band);
        context->renderer->GetDrawQueue().PushSprites(command,quads);
    }
    quads.clear();
}

void Presentation::Impl::flightHud(const Game& g,const FlightLayout& view,int best,float instruments,bool encounter) {
    if(instruments<=0.f) return;
    const float screenH=static_cast<float>(context->window->GetHeight());
    const auto& p=g.player;
    const auto& pilot=pilotInfo(g.pilot,language);
    const bool express=g.express.entered();
    const bool showNextExtend=p.lives<MaxLives && g.drillIndex<0 && !express;
    const int lifeInk=extendFlash>0.f?Teal:Paper;
    const int bombInk=p.deathbombTime>0.f || restockFlash>0.f?Gold:Paper;
    const float charge=ease(restockFlash/.48f);
    const int campaignSector=std::clamp(g.sector,1,FinalSector);
    zoom=1; originX=originY=0;
    if(!view.sidePanels) {
        const auto firstInstrument=quads.size();
        const auto hud=view.compactStatus(encounter);
        const bool thin=encounter && !view.hasRouteShelf();
        const float height=thin?34.f:54.f;
        zoom=std::min(hud.width/FieldWidth,hud.height/height);
        if(zoom<=0) return;
        originX=hud.x+(hud.width-FieldWidth*zoom)*.5f;
        originY=hud.y+(hud.height-height*zoom)*.5f;
        // Reserve the bottom strip during a duel. Keep all four instrument
        // columns in place as the boss arrives or retreats.
        const float first=thin?12.f:18.f,second=thin?28.f:42.f;
        const float face=thin?26.f:38.f;
        consolePlate(Finish::Glass,{0,0,FieldWidth,height},1.f,0xffffff,thin?3.f:5.f);
        // Only split the reserved status strip. No glass or brackets overlap a projectile.
        for(float divider:{175.f,242.f,342.f}) {
            rect(divider,3.f,1.f,height-6.f,Brass,.38f);
            shape(art::Solid,divider,height*.5f,3,3,Champagne,.83f,Pi*.25f);
        }
        const float photoY=(height-face)*.5f;
        consolePlate(Finish::Blue,{44-face,photoY-2,face+4,face+4},1.f,0xffffff,2.5f);
        pilotPortrait(g.pilot,46-face,photoY,face,face,.93f);
        rect(46-face,photoY+face-2,13,2,pilot.accent);
        if(express) code(clockText(std::ceil(g.express.remaining())),55,first,16,g.express.remaining()<=10.f?Red:Gold);
        else if(extendFlash>0.f) code("1UP",55,first,13,Teal);
        else code(g.extra?(g.practice?"TRN EX":"EXTRA"):(g.practice?"TRN ":g.report.restarts?"CNT ":"STG ")+digits(campaignSector,2),55,first,12,Champagne);
        if(chipFlash>0.f)
            fitted("+"+digits(chipValue),166,first,57,13,ArcBlue,Type::Mono,1.f,ease(chipFlash/.22f));
        else if(express) code("x"+digits(std::max(1,g.express.chain)),122,first,15,Teal);
        else if(g.extra) code(g.bossPhase?"ORRERY":g.midbossActive()?"ASTROLABE":"ORBIT",111,first,12,Gold);
        else code(difficultyName(g.difficulty),111,first,13,difficultyCaptions[difficultyIndex(g.difficulty)].accent);
        scoreDrums(54,thin?15.f:23.f,112,thin?14.f:22.f,p.score,thin?16.f:21.f,.75f);
        if(showNextExtend) {
            const float fraction=1.f-static_cast<float>(g.scoreToNextExtend())/ExtendScoreInterval;
            const float y=thin?30.f:47.f,w=112.f;
            rect(55,y,w,1.6f,Muted,.38f);
            rect(55,y,w*fraction,1.6f,Teal);
        }
        const float stock=thin?15.f:17.f;
        if(express) {
            ticket(186,first-4,.48f,3);
            code(digits(g.express.result.collected)+"/15",238,first+1,13,Ice,1);
        } else {
            fighter(g.pilot,193,thin?9.f:16.f,thin?.32f:.42f);
            code(digits(p.lives)+"/"+digits(MaxLives),236,thin?14.f:22.f,stock,lifeInk,1);
        }
        supplyBadge(PickupKind::Bomb,193,second-5,thin?.70f:.85f,charge);
        code(digits(p.bombs)+"/"+digits(MaxBombs),236,second+2,stock,bombInk,1);
        code("POWER",246,first,13,PowerGreen);
        code(digits(p.power)+"/"+digits(MaxPower),332,first,14,Paper,1);
        powerGauge(247,thin?14.f:23.f,84,thin?2.f:3.f,p.power);
        if(express && g.express.lapFlash>0.f && g.express.finished && !g.express.hits[g.express.finished-1])
            code("+"+digits(ExpressRun::CleanBonus),248,second,15,Teal);
        else if(express && g.express.receipt>0) code("+"+digits(g.express.lastFare),248,second,15,Gold);
        else if(express && g.express.record.line.complete()) {
            const int delta=g.express.pace();
            code(std::string(delta>=0?"+":"-")+digits(std::abs(delta)),248,second,14,delta==0?Ice:delta>0?Teal:Red);
        }
        else if(express) expressOffer(g.express,246,second,86,true);
        else linkGauge(g,246,second,86,true);
        code("GRAZE",352,first,12,Champagne);
        const auto grazes=digits(p.grazes);
        const float size=thin?15.f:18.f;
        const float room=473.f-typeWidth(grazes,size,Type::Mono)-394.f;
        if(p.grazeChain || p.wingsReady || wingFlare>0.f)
            wingIndicator(g,390.f+room*.5f,first-4,std::min(thin?28.f:37.f,room));
        code(grazes,473,first+1,size,Paper,1);
        code(p.collectionTier()>=2?"CATCH":"CHAIN",352,second-1,12,p.collectionTier()>=2?ArcBlue:Muted);
        code(digits(p.grazeChain)+" x"+digits(p.grazeMultiplier()),473,second+1,thin?14.f:16.f,p.grazeChain?Gold:Ice,1);
        if(view.hasRouteShelf()) portraitRoute(g,view.routeShelf(encounter));
        fadeSpritesFrom(firstInstrument,instruments);
        return;
    }
    zoom=screenH/720.f;
    const float panelWidth=view.left.width/zoom;
    const auto [left,right,w]=instrumentDesks(g,(view.left.x+view.left.width)/zoom,view.right.x/zoom,panelWidth,instruments);
    const auto firstInstrument=quads.size();
    const float end=right+w,axis=left+w*.5f;
    fitting(Fitting::Wing,axis,75,106);
    fitted("零番街の電子雨",axis,128,w-4,34,Ivory,Type::Display,.5f);
    fitted("D I S T R I C T   Z E R O   R A I N",axis,153,w-10,13,Champagne,Type::Display,.5f);
    brassRule(left+2,left+w-2,174);
    const auto dial=routeDial(g);
    if(express) expressPanel(g,left,w);
    else if(g.drillIndex>=0) drillCard(g,left,w);
    else {
        code(g.practice?"PRACTICE":g.extra?"EXTRA":g.report.restarts?"CONTINUE":"FLIGHT ROUTE",left,206,13,Champagne);
        code(g.extra?(w>=216.f?"DAWN OBSERVATORY":"OBSERVATORY"):digits(campaignSector,2)+" / "+digits(FinalSector,2),
             left+w,206,13,Ice,1);
        constexpr std::array<std::string_view,FinalSector> routeNames{
            "OLD QUARTER","THE VIADUCT","SPIRE NETWORK","TIDEWORKS","CENTRAL CORE"
        };
        constexpr std::array<std::string_view,4> orbitNames{"観測環外周","測星儀","観測環内周","天球儀"};
        constexpr std::array<std::string_view,4> orbitCalls{"OUTER RING","ASTROLABE","INNER RING","ORRERY"};
        const int stops=g.extra?int(orbitNames.size()):FinalSector;
        const int current=g.extra?int(dial.stop):campaignSector-1;
        const bool continuous=!g.practice || (g.extra && dial.fromRoad);
        const float axle=left+17.f;
        const auto station=[&](int index){return 242.f+47.f*index;};
        for(int side:{-1,1}) {
            rect(axle+3*side,station(0),1,47*(stops-1),Brass,.53f);
            if(current && continuous) rect(axle+3*side,station(0),1,47*current,Teal,.38f);
        }
        for(int i=0;i<stops;++i) {
            const float y=station(i);
            const bool here=i==current;
            const bool cleared=i<current && continuous;
            if(here) consolePlate(Finish::Lacquer,{left+20,y-22,w-20,44},1.f,0xffffff,6.f);
            const float badge=here?40.f:32.f;
            shape(art::Disc,axle,y,badge,badge,Ink);
            if(!g.extra) stationBadge(i+1,axle,y,badge,here?1.f:cleared?.81f:.61f);
            else {
                fitting(Fitting::Gear,axle,y,badge,here?1.f:.55f,here?g.elapsed*.31f:0.f);
                shape(art::Disc,axle,y,badge*.67f,badge*.67f,Ink);
                code(digits(i+1),axle,y+5,15,here?Ivory:Champagne,.5f);
            }
            pilotLamp(here?Fitting::Amber:cleared?Fitting::Turquoise:Fitting::Off,
                      axle+12,y+11,here?12.f:9.f,g.settings.glow());
            const bool numbered=!g.extra && w>=198.f;
            if(numbered) code(digits(i+1,2),left+45,y+5,13,here?Champagne:Muted);
            const auto name=g.extra ? (english()?orbitCalls[i]:orbitNames[i]) : districts[i].name.in(language);
            const float indent=numbered?68.f:45.f;
            fitted(name,left+indent,y+(english()?6.f:1.f),w-indent-10,18,here?Ivory:Ice);
            if(!english()) fitted(g.extra?orbitCalls[i]:routeNames[i],left+indent+1,y+15,w-indent-11,10,here?Champagne:Muted,Type::Mono);
        }
    }
    if(!express) {
        code("DIFFICULTY",left,478,12,Brass);
        code(g.extra?"EXTRA":difficultyName(g.difficulty),left+w,478,16,g.extra?Gold:difficultyCaptions[difficultyIndex(g.difficulty)].accent,1);
    }
    mountedPilot(g,left,w);
    if(express || g.drillIndex>=0) brassRule(left+2,left+w-2,629);
    else routeGauge(g,dial,left,628,w);
    code(express?"GOLD":"FLIGHT TIME",left,661,13,Champagne);
    code(express?digits(g.express.result.gold,2):clockText(g.elapsed),left+w,663,23,Ivory,1);

    text("S C O R E",right,67,17,Champagne,Type::Display);
    if(chipFlash>0.f)
        text("+"+digits(chipValue),end,63.f+4.f*ease(chipFlash/.75f),17,ArcBlue,Type::Mono,1.f,ease(chipFlash/.24f));
    scoreCounter(right,77,w,p.score);
    if(!g.practice || express) {
        code("BEST",right,162,13,Brass);
        code(digits(express?g.express.record.score():best,8),end,162,18,Ice,1);
    } else if(g.drillIndex<0) {
        const int goal=g.practiceSealGoal();
        const int ink=g.phaseSeal.taken==goal?Gold:g.phaseSeal.taken?Teal:Ice;
        sealMark(right+7,156,6,true,ink);
        fitted(tr("解読","SEALS"),right+21,162,w-100,15,Champagne,english()?Type::Mono:Type::Japanese);
        code(digits(g.phaseSeal.taken,2)+" / "+digits(goal,2),end,162,18,ink,1);
    } else {
        code("PATTERN",right,162,13,Brass);
        code("P"+digits(g.practiceJournal()[g.drillIndex].phase,2),end,162,18,Ice,1);
    }
    brassRule(right+2,end-2,181);
    const auto stock=[&](float y,bool bomb) {
        const bool hits=express && !bomb;
        const auto label=bomb?tr("ボム","Bombs"):hits?tr("被弾","Hits"):tr("残機","Lives");
        if(!hits && !bomb && extendFlash>0.f) code("1UP",right,y,21,Teal);
        else text(label,right,y,19,Ivory,Type::Japanese);
        if(hits) {
            code(digits(g.express.result.misses,2),end,y,23,g.express.recovery>0?Red:Paper,1);
            return;
        }
        const int count=bomb?p.bombs:p.lives,total=bomb?MaxBombs:MaxLives;
        const float step=std::min(19.f,(w-140.f)/total);
        if(step>=10.f) {
            const float origin=end-64.f-total*step;
            const float loaded=bomb?charge:ease((extendFlash-1.12f)/.48f);
            for(int i=0;i<total;++i) {
                const float strike=i+1==count?loaded:0.f;
                pilotLamp(i>=count?Fitting::Off:bomb?Fitting::Amber:Fitting::Turquoise,
                          origin+(i+.5f)*step,y-7,step-1.f+2.f*strike,(.36f+strike)*g.settings.glow());
            }
        } else {
            if(!bomb) fighter(g.pilot,end-69,y-7,.49f);
            else supplyBadge(PickupKind::Bomb,end-72,y-7,.9f,charge);
        }
        code(digits(count)+"/"+digits(total),end,y,23,bomb?bombInk:lifeInk,1);
    };
    stock(218,false);
    stock(267,true);
    if(p.deathbombTime>0) rect(right,278,w*g.rescueRemaining(),3,Gold);
    brassRule(right+2,end-2,293);
    supplyBadge(PickupKind::Power,right+10,323,.94f,powerFlash/.50f);
    code("POWER",right+29,329,16,PowerGreen);
    code(digits(p.power)+"/"+digits(MaxPower),end,330,23,Ivory,1);
    consolePlate(Finish::Glass,{right,342,w,22},1,0xffffff,5);
    powerGauge(right+9,350,w-18,6,p.power);
    brassRule(right+2,end-2,385);
    // Before the first enemy arrives the lower panel is free for the radio.
    // Keep stock, weapon level and score visible throughout the handover.
    const float onAir=radio(g,right,399.f,w,true);
    if(onAir>=1.f) {
        fadeSpritesFrom(firstInstrument,instruments);
        return;
    }
    const auto lower=quads.size();
    code("GRAZE",right,420,15,Teal);
    const auto grazes=digits(p.grazes,4);
    const float room=w-typeWidth(grazes,24,Type::Mono)-70.f;
    if(room>25.f) wingIndicator(g,right+61.f+room*.5f,414,std::min(72.f,room));
    code(grazes,end,423,24,Paper,1);
    code(p.collectionTier()>=2?"CATCH":"CHAIN",right,450,13,p.collectionTier()>=2?ArcBlue:Muted);
    code(digits(p.grazeChain)+"  x"+digits(p.grazeMultiplier()),end,451,18,p.grazeChain?Gold:Ice,1);
    if(p.chainTime>0) rect(right,460,w*std::clamp(p.chainTime/GrazeWindow,0.f,1.f),2,
                           p.collectionTier()>=2?ArcBlue:Gold,.85f);
    linkGauge(g,right,494,w,false);
    const auto warden=std::find_if(g.enemies.begin(),g.enemies.end(),[](const Enemy& e) {
        return e.kind==EnemyKind::Warden && !e.retreat && e.pos.y>8.f;
    });
    if(express) {
        const auto& r=g.express;
        if(r.lapFlash>0.f && r.finished) {
            const auto split=quads.size();
            const float age=ease(std::min(r.lapFlash,1.9f-r.lapFlash)/.20f);
            const bool clean=!r.hits[r.finished-1];
            code(clean?"CLEAN":"SPLIT",right,636,15,clean?Teal:Ice);
            code(clean?"+"+digits(ExpressRun::CleanBonus):digits(r.result.splits[r.finished-1],8),
                 end,637,21,clean?Teal:Ice,1);
            fadeSpritesFrom(split,age);
        } else if(r.receipt>0) {
            ticket(right+16,630,.84f,r.stamps[r.lastIndex]);
            code("+"+digits(r.lastFare),end,637,22,fareTint(r.stamps[r.lastIndex]),1);
        }
        if(r.record.line.complete()) {
            const int delta=r.pace();
            const bool show=g.bests.express.showGhost;
            if(show) {
                for(int row=0;row<2;++row)
                    for(int side:{-1,1}) line(right+7,661+5*row,right+7+side*7,665+row*5,1.7f,Teal,row?.63f:.94f);
            }
            code("PACE",right+(show?23.f:0.f),672,13,Teal);
            code(std::string(delta>=0?"+":"-")+digits(std::abs(delta)),end,672,19,
                 delta==0?Ice:delta>0?Teal:Red,1);
        } else if(r.finished && r.record.score()) {
            const int diff=r.result.splits[r.finished-1]-r.record.splits[r.finished-1];
            code("VS BEST",right,672,12,Muted);
            code(std::string(diff>=0?"+":"-")+digits(std::abs(diff)),end,672,18,diff>=0?Teal:Red,1);
        }
    }
    if(warden!=g.enemies.end()) {
        code("WARDEN",right,543,13,Red);
        text(tr("封鎖巡機","Blockade"),right,575,23,Paper);
        rect(right,588,w,3,Ice,.25f);
        rect(right,588,w*std::clamp(float(warden->hp)/warden->maxHp,0.f,1.f),3,Red,.88f);
    } else {
        const float signal=bossCutIn(g,right,530,w);
        if(signal<.48f) {
            const auto firstDial=quads.size();
            if(express) expressOffer(g.express,right,562,w,false);
            else flightPressure(g,right,w);
            fadeSpritesFrom(firstDial,ease(1.f-signal/.48f));
        }
    }
    fadeSpritesFrom(lower,ease((.58f-onAir)/.58f));
    fadeSpritesFrom(firstInstrument,instruments);
}

void Presentation::Impl::event(const Event& e) {
    float duration{};
    switch(e.kind) {
    case EventKind::Start:
    case EventKind::PracticeReturn:
    case EventKind::SectorChange:
        if(e.kind!=EventKind::PracticeReturn) {
            seenBossPhase=0;
            bossClock=0.f;
        }
        effects.clear(); powerFlash=linkFlash=extendFlash=0; alarm=0; bank=0; lastFlyTime=-1; gunFlare=wingFlare=wingOpening=0; shake=shakePower=0;
        damageTrace={};
        seenRounds.clear(); withdrawn.clear();
        restockFlash=chipFlash=0; chipValue=0;
        counterFace.clear(); reelStrike.fill(-1.f);
        streetLight={}; meterTime=0.f;
        cinematicRainTime=0; return;
    case EventKind::PlayerShot: gunFlare=.095f; return;
    case EventKind::WingVolley: wingFlare=.18f; return;
    case EventKind::EnemyShot:
        // Bosses carry their own launch flash. The rim contacts light each
        // curtain port, never the transmitter or the centre of a safe lane.
        if(e.value>0 || e.enemyAttack==EnemyAttack::Curtain) return;
        duration=.13f; break;
    case EventKind::ShotImpact: duration=.15f; break;
    case EventKind::ShieldDeflect: duration=.21f; break;
    case EventKind::PlayerHit:
        restockFlash=extendFlash=0.f;
        duration=.82f; alarm=.42f; bank=0; lastFlyTime=-1; kick(.38f,7.f);
        withdrawRounds(e.pos,false);
        break;
    case EventKind::Destroy:
        if(e.droneBreak) duration=e.value ? .92f : .42f;
        else duration=!e.hullBreak ? .41f : e.impactTarget==EnemyKind::Scout ? .42f : .56f;
        break;
    case EventKind::Graze: duration=.28f; break;
    case EventKind::GrazeTier: duration=.32f; break;
    case EventKind::LifeExtended: extendFlash=1.6f; return;
    case EventKind::LinkStep:
        if(e.value==3 || e.value==6 || e.value==9) linkFlash=.24f;
        return;
    case EventKind::LinkBridge: duration=.22f; break;
    case EventKind::RelayCut: duration=1.06f; break;
    case EventKind::RelaySpark: duration=.30f; break;
    case EventKind::RelayReturn: duration=.155f; break;
    case EventKind::PhaseDecoded: duration=1.42f; break;
    case EventKind::TechniqueShift: duration=.64f; withdrawRounds(e.pos,true); break;
    case EventKind::PowerCollected: duration=.37f; powerFlash=.50f; break;
    case EventKind::BombCollected: duration=.39f; restockFlash=.48f; break;
    case EventKind::PowerMaxBonus:
    case EventKind::ScoreCollected:
        // Full supplies and multiplied chips can land on the same tick.
        if(e.kind==EventKind::PowerMaxBonus || e.value>ScorePickupValue) {
            chipValue=(chipFlash>.56f?chipValue:0)+e.value;
            chipFlash=.75f;
        }
        duration=e.kind==EventKind::PowerMaxBonus?.22f:.26f; break;
    case EventKind::Bomb: restockFlash=0.f; kick(.20f,2.8f); return;
    case EventKind::Deathbomb: restockFlash=0.f; duration=.39f; kick(.24f,3.5f); break;
    case EventKind::BossPhase:
        duration=.95f;
        if(e.impactTarget==EnemyKind::Midboss) kick(.17f,2.3f); else kick(.55f,7.f);
        withdrawRounds(e.pos,false);
        break;
    case EventKind::BossDown: gunFlare=wingFlare=0.f; withdrawRounds(e.pos,false); return;
    case EventKind::BossRupture:
    case EventKind::BossCoreBurst: return; // The wreck camera follows the pausable finale clock.
    case EventKind::MidbossDown: duration=.60f; kick(.23f,3.5f); withdrawRounds(e.pos,false); break;
    default: return;
    }
    effects.push_back({e.kind,e.pos,0,duration,++seed,e.value,e.relayId,e.bossPhase,e.impactTarget,e.hullBreak,e.impactAngle,e.droneBreak,e.patrol,e.boostedCut,e.echoTarget});
}

void Presentation::Impl::arc(float x,float y,float rx,float ry,float start,float sweep,float thickness,int tint,float opacity) {
    if (opacity<=0 || rx<=0 || ry<=0) return;
    const float radiusPixels=std::max(rx,ry)*zoom;
    const float maxAngle=2.f*std::acos(std::clamp(1.f-WarningCurveErrorPixels/std::max(1.f,radiusPixels),0.f,.999999f));
    const int steps=std::clamp(int(std::ceil(std::abs(sweep)/maxAngle)),3,192);
    Vec2 previous{x+rx*std::cos(start),y+ry*std::sin(start)};
    for(int i=1;i<=steps;++i) {
        const float angle=start+sweep*static_cast<float>(i)/steps;
        const Vec2 tip{x+rx*std::cos(angle),y+ry*std::sin(angle)};
        line(previous.x,previous.y,tip.x,tip.y,thickness,tint,opacity);
        previous=tip;
    }
}

void Presentation::Impl::syncLamp(const Game& g) {
    const auto& lamp=g.signal;
    if (lamp.kind==SignalKind::None || g.midbossActive()) return;
    const float x=lamp.pos.x, y=lamp.pos.y, r=lamp.radius;
    const bool carriage=lamp.kind==SignalKind::Carriage;
    const bool confirmed=lamp.confirmed>0, expired=lamp.expired>0;
    const int station=expired?Muted:carriage?Gold:Teal;
    const int light=expired?Muted:0xd9fff4;
    const float shown=g.training.active()?ease(g.elapsed/.4f):ease((g.sectorTime-SignalOpen)/.24f);
    const float alpha=shown*(expired?ease(lamp.expired/.65f):confirmed?ease(lamp.confirmed/.40f):1.f);
    if (alpha<=0) return;

    // Ground rails and a cutout emblem identify a trackside receiver, even between volleys.
    shape(art::Halo,x,y,r*2.65f,r*2.65f,0x539a91,.19f*alpha);
    for (int side:{-1,1}) {
        const float rail=x+side*r*.44f;
        for (int end:{-1,1}) {
            const float foot=y+end*r*.91f;
            line(rail,foot,rail,foot+end*9,4.f,Ink,.84f*alpha);
            line(rail,foot,rail,foot+end*8,1.35f,station,.85f*alpha);
        }
    }
    const float glow=(lamp.syncing || confirmed)?1.f:.77f+.09f*wave(g.sectorTime*3.f);
    const float aperture=expired?r*(.82f+.18f*lamp.expired/.65f):r;
    for (int quarter=0;quarter<4;++quarter) {
        const float angle=quarter*.5f*Pi+.045f;
        arc(x,y,aperture,aperture,angle,.5f*Pi-.09f,4.f,Ink,.90f*alpha);
        arc(x,y,aperture,aperture,angle,.5f*Pi-.09f,1.8f,light,glow*alpha);
    }
    const float inner=r-6;
    arc(x,y,inner,inner,-Pi*.5f,2*Pi,1.2f,station,.54f*alpha);
    if (lamp.progress>0 && !expired) {
        arc(x,y,inner,inner,-Pi*.5f,2*Pi*std::clamp(lamp.progress,0.f,1.f),3.5f,Teal,alpha);
    }

    // A plate is fixed to the rail below the pickup, outside the player's hit box.
    const float tabY=y+r+8;
    rect(x-16,tabY-7,32,14,Ink,.91f*alpha);
    if (confirmed) {
        const float age=1.f-std::clamp(lamp.confirmed/1.6f,0.f,1.f);
        arc(x,y,r+16*ease(age),r+16*ease(age),0,2*Pi,2.f,Teal,alpha*(1-age));
        line(x-6,tabY,x-2,tabY+4,2,Teal,alpha);
        line(x-2,tabY+4,x+6,tabY-4,2,Teal,alpha);
        const std::string_view answer=g.practice?tr("受信完了","Signal received"):
            carriage?tr("澪「停電しても一度は七両目を呼べるよ」","Mio   One call to Seven, even in a blackout."):tr("榊「朝、西の職員ホームで待つ」","Sakaki   West staff platform at dawn.");
        const float span=typeWidth(answer,1.f)+1.f;
        const float size=std::min(12.f,g.fieldWidth/span);
        const float plate=span*size;
        const float left=std::clamp(x-plate*.5f,0.f,std::max(0.f,g.fieldWidth-plate));
        rect(left,tabY+8,plate,size+6,Ink,.86f*alpha);
        text(answer,left+plate*.5f,tabY+9+size,size,Paper,Type::Japanese,.5f,alpha);
    } else if (expired) {
        const float shut=1.f-ease(lamp.expired/.65f);
        line(x-12,tabY,x-6+6*shut,tabY,2,Muted,alpha);
        line(x+6-6*shut,tabY,x+12,tabY,2,Muted,alpha);
    } else if (carriage) {
        stroke(x-7,tabY-4,14,7,station,alpha);
        line(x,tabY-3,x,tabY+2,1,station,alpha);
        line(x-5,tabY+4,x-7,tabY+6,1.2f,station,alpha);
        line(x+5,tabY+4,x+7,tabY+6,1.2f,station,alpha);
    } else {
        line(x-8,tabY-4,x+8,tabY-4,1.5f,station,alpha);
        for (int post=-1;post<=1;++post)
            line(x+post*6,tabY-3,x+post*6,tabY+4,1.4f,station,alpha);
    }
}

void Presentation::Impl::fallbackQuarterTrack(const Game& g,float cameraZ) {
    using namespace oldQuarterRail;
    // On the fallback city plate, carry the sleepers along the same turnout and off its western edge.
    const bool tilted=camera.blend>0.f;
    const float arcEnd=StartZ+Radius*TurnAngle;
    const float rear=tilted?1250.f:FieldHeight*.5f+DeckWidth;
    const float exit=arcEnd+(EndX+g.fieldWidth*.5f+(tilted?FieldHeight*2.f:DeckWidth))/std::sin(TurnAngle);
    if(cameraZ-rear>point(exit).y) return;
    const auto distanceAtZ=[&](float z) {
        if(z<=StartZ) return z;
        if(z<EndZ) return StartZ+Radius*std::asin((z-StartZ)/Radius);
        return arcEnd+(z-EndZ)/std::cos(TurnAngle);
    };
    const float near=distanceAtZ(cameraZ-rear);
    const float far=std::min(exit,distanceAtZ(cameraZ+(tilted?2100.f:FieldHeight*.5f+DeckWidth)));
    const Image track=artwork(EscortTrack);
    if(!track.texture.IsValid()) return;
    const auto screenPoint=[&](Vec2 ground,Vec2& result) {
        result={g.fieldWidth*.5f+ground.x,FieldHeight*.5f+cameraZ-ground.y};
        if(camera.blend==0.f) return true;
        Vec2 pixel;
        float scale;
        if(!camera.project(result,0.f,pixel,scale)) return false;
        result={(pixel.x-originX)/zoom,(pixel.y-originY)/zoom};
        return true;
    };
    const int first=static_cast<int>(std::floor((near-TileOriginZ)/TileLength));
    const int last=static_cast<int>(std::ceil((far-TileOriginZ)/TileLength));
    for(int i=first;i<last;++i) {
        const float tileStart=TileOriginZ+TileLength*i;
        const bool containsTurn=tileStart+TileLength>StartZ && tileStart<arcEnd;
        const int slices=(tilted || containsTurn)?16:1;
        const float step=TileLength/slices;
        for(int j=0;j<slices;++j) {
            const float s=tileStart+j*step;
            const Vec2 a=point(s), b=point(s+step);
            const Vec2 mid{(a.x+b.x)*.5f,(a.y+b.y)*.5f};
            Vec2 front,back,centre;
            if(!screenPoint(b,front) || !screenPoint(a,back) || !screenPoint(mid,centre)) continue;
            const float vx=back.x-front.x,vy=back.y-front.y,depth=std::hypot(vx,vy);
            if(depth<.02f) continue;
            float width=DeckWidth;
            if(tilted) {
                const float dx=b.x-a.x,dz=b.y-a.y,length=std::hypot(dx,dz);
                Vec2 edge;
                if(!screenPoint({mid.x+dz/length*DeckWidth*.5f,mid.y-dx/length*DeckWidth*.5f},edge)) continue;
                width=2.f*std::abs(vy*(edge.x-centre.x)-vx*(edge.y-centre.y))/depth;
            }
            const float seam=(s+step>StartZ && s<arcEnd)?width*step/(2.f*Radius):.3f;
            const int texHeight=track.area.bottom-track.area.top;
            Image strip=track;
            strip.area.top=track.area.top+(slices-j-1)*texHeight/slices;
            strip.area.bottom=track.area.top+(slices-j)*texHeight/slices;
            image(strip,centre.x,centre.y,width,depth+seam,0x87999f,1.f,std::atan2(-vx,vy));
        }
    }
}

void Presentation::Impl::escortCar(const Game& g,bool rainGlass) {
    if(g.sector==1 && !rainGlass) fallbackQuarterTrack(g,static_cast<float>(oldQuarterRailCameraZ(g)));
    const bool opening=g.sector==1 && !g.practicePlan.direct() && !g.midbossActive() && !g.midbossCleared();
    const bool express=g.express.entered();
    const bool restored=g.sector==2 && (express || g.finale>0.f || g.departure>0.f);
    if(!opening && !restored) return;
    if(camera.blend>0.f || g.drillIndex>=0 || (g.screen!=Screen::Playing && g.screen!=Screen::Paused)) return;

    const float x=g.fieldWidth*.5f+oldQuarterRail::CentreX;
    if(x+45.f<0.f) return;
    constexpr float span=oldQuarterRail::TileLength;
    if(restored && !(rainGlass && artwork(ViaductFloor).texture.IsValid())) {
        const Image track=artwork(EscortTrack);
        constexpr float deck=oldQuarterRail::DeckWidth;
        rect(x-deck*.5f+4.f,0,deck+3.f,FieldHeight,Ink,.37f);
        for(float top=0.f;top<FieldHeight;top+=span)
            image(track,x,top+span*.5f,deck,span,0xa3b9be);
    }

    // The cab stays in formation through the first wave. As it brakes for the crossing,
    // the pilot overtakes it; its light leaves the bottom edge last.
    float cameraZ=0.f,openingNose=0.f;
    if(opening) {
        cameraZ=static_cast<float>(oldQuarterRailCameraZ(g));
        const float advance=cameraZ-oldQuarterRail::StartCameraZ;
        const float braking=std::max(advance-1200.f,0.f);
        openingNose=districtCardY(g.fieldWidth)+54.f+.255f*advance+.00076f*braking*braking;
        if(openingNose>FieldHeight+116.f) return;
    }
    // On the express the illuminated cab overtakes us at each split.
    // The last train pulls ahead before the player leaves the screen.
    const float timetable=g.sectorTime<42.f?30.f:g.sectorTime<71.f?60.f:86.5f;
    const float offset=g.sectorTime-timetable;
    if(express && std::abs(offset)>6.f) return;
    const Image body=artwork(SeventhCar);
    if(!body.texture.IsValid()) return;
    constexpr float w=58.f;
    const float h=w*(body.area.bottom-body.area.top)/(body.area.right-body.area.left);
    const float t=opening ? g.sectorTime : g.departure>0.f ? BossFinale+DepartureDuration-g.departure : BossFinale-g.finale;
    float y;
    if(express) {
        const float pace=timetable<40.f?106.f:timetable<70.f?137.f:181.f;
        y=FieldHeight*.5f-pace*offset;
    } else if(opening) {
        y=openingNose+h*.5f;
    } else {
        const float climb=std::max(0.f,t-1.70f);
        y=FieldHeight+h*.53f-303.f*(1.f-std::exp(-1.55f*t))-8.f*t-130.f*climb*climb;
    }
    const float nose=y-h*.5f;
    if(restored && (nose>FieldHeight+78.f || nose+h<0.f)) return;
    const float headlights=opening || express ? 1.f : ease((t-ViaductRelightTime+.03f)/.18f);
    for(float side:{-1.f,1.f}) {
        const float lamp=x+side*.25f*w;
        if(opening) {
            shape(art::Headlamp,lamp+side*5.f,nose-52.f,64.f,112.f,0xe1ead4,.54f,side*.09f);
            // Each lacquered sleeper catches the headlights at its painted position under the cab.
            for(float tie : {24.f,66.f,108.f,156.f,198.f,240.f,288.f,330.f}) {
                const float tileOffset=(nose-FieldHeight*.5f-cameraZ+oldQuarterRail::TileOriginZ)/span-tie/352.f;
                const float distance=(tileOffset-std::floor(tileOffset))*span;
                if(distance>=100.f) continue;
                const float strength=1.f-distance/100.f;
                shape(art::Halo,lamp+side*distance*.085f,nose-distance,10.f+distance*.23f,3.5f,
                      0xe1deba,.59f*strength*strength);
            }
        } else shape(art::Halo,lamp+side*2.f,nose-20.f,17.f,73.f,0xb6d6df,.38f*headlights);
    }
    const float shadow=opening?5.f:2.5f;
    image(body,x+shadow,y+3.5f,w,h,Ink,.72f);
    image(body,x,y,w,h,opening?0xffffff:express?0x889ca4:0xdce4e4);
    if(opening) {
        // Grazing light follows the metal brow above the windscreen and the outer roof seam.
        arc(x,nose+h*.054f,w*.475f,h*.051f,Pi*1.13f,Pi*.53f,1.35f,0xa3c6c9,.53f);
        line(x-w*.451f,nose+h*.104f,x-w*.451f,nose+h*.52f,1.4f,0x82a6ad,.34f);
    }
    for(float side:{-1.f,1.f}) {
        const float lamp=x+side*.25f*w, aperture=nose+.014f*h;
        const float glow=opening?15.f:11.f;
        shape(art::Halo,lamp,aperture,glow,glow*.9f,0xbce5f1,.65f*headlights);
        shape(art::Disc,lamp,aperture,opening?3.7f:2.8f,opening?3.2f:2.5f,0xfff7d8,headlights);
    }
    // Restore the eleven actual coach compartments from cab to tail. Each stays on.
    for(int bay=0;bay<11;++bay) {
        const float lit=opening ? .16f : express ? .67f : ease((t-ViaductRelightTime-.085f*bay)/.13f);
        if(lit<=0.f) break;
        const float windowY=nose+h*(.159f+.0775f*bay);
        for(float side:{-1.f,1.f}) {
            const float windowX=x+side*w*.39f;
            shape(art::Halo,windowX+side*2.f,windowY,15.f,h*.09f,0xf9a14f,.37f*lit);
            rect(windowX-w*.0235f,windowY-h*.0305f,w*.047f,h*.061f,0xf4bd79,.91f*lit);
        }
    }
}

void Presentation::Impl::launch(const Game& g) {
    const float u=launchCanopyProgress(g);
    if(u>=1.f) return;
    const float w=g.fieldWidth,h=FieldHeight,travel=ease((u-.03f)/.84f)*w*.53f;
    const float alpha=1.f-ease((u-.18f)/.80f);
    const Image source=artwork(Key);
    if(source.texture.IsValid()) {
        // Split a single, correctly cropped view of the title artwork at the canopy seam.
        const float crop=std::max(w/source.area.right,h/source.area.bottom);
        const int sw=static_cast<int>(w/crop), sh=static_cast<int>(h/crop);
        const int sx=static_cast<int>((source.area.right-sw)*.55f), sy=static_cast<int>((source.area.bottom-sh)*.48f);
        const int seam=sx+sw/2;
        image({source.texture,{sx,sy,seam,sy+sh}},w*.25f-travel,h*.5f,w*.5f,h,0xffffff,alpha);
        image({source.texture,{seam,sy,sx+sw,sy+sh}},w*.75f+travel,h*.5f,w*.5f,h,0xffffff,alpha);
    }
    for(int side:{-1,1}) {
        const float edge=w*.5f+side*travel;
        line(edge,0,edge,h,3.f,Vermilion,alpha*.80f);
        line(edge+3*side,0,edge+3*side,h,1.f,Paper,alpha*.77f);
        const float cy=h*(side>0?.32f:.68f);
        for(int i=0;i<4;++i)
            line(edge+side*(5+i*6),cy+6,edge+side*(12+i*6),cy-6,2,Ice,alpha*.63f);
    }
    const float radius=30+u*u*std::max(w,h)*.75f;
    arc(w*.5f,h*.5f,radius,radius*.72f,-2.79f,1.22f,1.2f,Teal,(1-u)*.50f);
    arc(w*.5f,h*.5f,radius,radius*.72f,.33f,1.22f,1.2f,Vermilion,(1-u)*.64f);
}

Image Presentation::Impl::bossArtwork(EnemyKind kind,int sector) {
    const bool midboss=kind==EnemyKind::Midboss;
    if(sector==ExtraSector) {
        Image hull=artwork(ObservatoryAirframes);
        if(!hull.texture.IsValid()) return tile(midboss?art::Relay:art::Crown);
        const int half=hull.area.right/2;
        hull.area.left=midboss?0:half;
        hull.area.right=hull.area.left+half;
        return hull;
    }
    if (!midboss && sector==FinalSector) {
        const auto hull=artwork(Sentinel);
        return hull.texture.IsValid()?hull:tile(art::Crown);
    }
    const int cell=sector-1;
    Image hull=artwork(midboss?MidbossAirframes:DistrictWardens);
    if (!hull.texture.IsValid()) {
        const auto unit=sector==1 ? EnemyKind::Scout : sector==2 ? EnemyKind::Lancer : EnemyKind::Relay;
        Image spare=sector==4 ? artwork(Sentinel) : formationArt(unit,0,sector).cell;
        return spare.texture.IsValid()?spare:tile(art::Crown);
    }
    const int columns=midboss?3:2;
    const int col=cell%columns,row=cell/columns;
    const int width=hull.area.right,height=hull.area.bottom;
    hull.area={col*width/columns,row*height/2,(col+1)*width/columns,(row+1)*height/2};
    return hull;
}

Image Presentation::Impl::droneArt(int sector,bool midboss) {
    Image cell=artwork(BossDroneAirframes);
    if(cell.texture.IsValid()) {
        const int w=cell.area.right/ExtraSector,h=cell.area.bottom/2;
        cell.area={(sector-1)*w,midboss ? 0 : h,sector*w,midboss ? h : 2*h};
    } else {
        cell=tile(art::Relay);
    }
    return cell;
}

void Presentation::Impl::droneBody(int sector,bool midboss,Vec2 centre,float angle,float size,float opacity) {
    const auto cell=droneArt(sector,midboss);
    image(cell,centre.x+1.2f,centre.y+2.f,size,size,Ink,.65f*opacity,angle);
    image(cell,centre.x,centre.y,size,size,0xffffff,opacity,angle);
}

void Presentation::Impl::droneArmour(const DroneFlightPose& pose,float size,float opacity,float deflection) {
    // Physical cheek plates around a still-visible hull. The cool seams mark
    // the receiver diverted to protection after its wingmate was intercepted.
    const auto centre=pose.bodyCentre(size);
    const float span=droneSpan(size);
    const Vec2 forward{-std::sin(pose.angle),std::cos(pose.angle)};
    const Vec2 wing{forward.y,-forward.x};
    for(float side:{-1.f,1.f}) {
        const auto plate=[&](float lateral,float along) {
            return Vec2{centre.x+span*(wing.x*side*lateral+forward.x*along),
                        centre.y+span*(wing.y*side*lateral+forward.y*along)};
        };
        const auto front=plate(.20f,.28f), joint=plate(.36f,.09f), back=plate(.33f,-.19f);
        line(front.x,front.y,joint.x,joint.y,4.f,Ink,opacity);
        line(joint.x,joint.y,back.x,back.y,4.5f,Ink,opacity);
        line(front.x,front.y,joint.x,joint.y,2.3f,0xa6d3e6,opacity);
        line(joint.x,joint.y,back.x,back.y,2.7f,0x77b8cb,opacity);
        shape(art::Halo,joint.x,joint.y,8.f,8.f,Ice,.8f*opacity);
        if(deflection>0.f) {
            // A blocked burst splits at the cheek plates and travels outwards,
            // leaving the emitter and the hull dark even under sustained fire.
            const float t=1.f-deflection/DroneImpactTime;
            const float alpha=(1.f-t*t)*opacity;
            const auto tip=plate(.33f+.28f*t,.19f-.27f*t);
            const auto tail=plate(.19f+.25f*t,.30f-.24f*t);
            line(front.x,front.y,joint.x,joint.y,3.f,0x47cfff,alpha);
            line(tail.x,tail.y,tip.x,tip.y,3.f,ArcBlue,alpha);
            line(tail.x,tail.y,tip.x,tip.y,1.3f,Paper,alpha);
            shape(art::Halo,tip.x,tip.y,14.f,11.f,Ice,.82f*alpha);
        }
    }
}

void Presentation::Impl::droneHullWear(const DroneFlightPose& pose,float size,float health,float impact,float opacity) {
    const float heat=1.f-std::clamp(health,0.f,1.f);
    if(heat<.01f && impact<=0.f) return;
    const auto centre=pose.bodyCentre(size);
    const float span=droneSpan(size);
    const Vec2 across{std::cos(pose.angle),std::sin(pose.angle)};
    const Vec2 forward{-across.y,across.x};
    const Vec2 vent{centre.x+span*(.16f*across.x-.17f*forward.x),
                    centre.y+span*(.16f*across.y-.17f*forward.y)};
    if(heat>.22f) {
        const float pulse=.72f+.28f*wave(clock*16.f);
        shape(art::Halo,vent.x,vent.y,6.f+13.f*heat,5.f+7.f*heat,Vermilion,heat*pulse*opacity,pose.angle);
        line(vent.x,vent.y,vent.x-forward.x*(2.f+6.f*heat),vent.y-forward.y*(2.f+6.f*heat),
             1.6f,0xffbb76,heat*opacity);
    }
    if(impact>0.f) {
        const float hit=impact/DroneImpactTime;
        shape(art::Halo,centre.x,centre.y,span*.82f,span*.72f,0xff873e,.88f*hit*opacity);
        shape(art::Needle,centre.x,centre.y,span*.47f*hit,3.f,Paper,hit*opacity,pose.angle);
    }
}

void Presentation::Impl::returningDrone(int sector,bool midboss,const DroneCourse& approach,float progress,
                                        float size,bool armoured,float health) {
    const float seated=ease((progress-.84f)/.16f);
    const float visible=1.f-seated;
    drawDroneCourse(sector,midboss,approach,progress,0.f,0.f,visible,size,false);
    const auto pose=approach.sample(progress);
    droneHullWear(pose,size,health,0.f,visible);
    if(armoured) droneArmour(pose,size,visible);
    // A short latch light stays on the moving socket as it takes the hull in.
    if(progress>.75f) {
        const float latch=std::sin(Pi*std::clamp((progress-.75f)/.25f,0.f,1.f));
        shape(art::Halo,approach.muzzle.x,approach.muzzle.y,19.f,14.f,Ice,.54f*latch);
    }
}

void Presentation::Impl::repeaterAerials(const RelayFunnel& funnel,const DroneFlightPose& pose,float unfold,float charge) {
    const auto centre=pose.bodyCentre(31.f);
    const Vec2 forward{-std::sin(pose.angle),std::cos(pose.angle)}, flank{forward.y,-forward.x};
    // The pair unfolds from the hull. The brighter aerial alternates with
    // the firing beat so the same pattern can be read from its source.
    for(int side:{-1,1}) {
        const float reach=side*(11.f+10.f*unfold);
        const Vec2 base{centre.x+side*10.f*flank.x,centre.y+side*10.f*flank.y};
        const Vec2 joint{centre.x+reach*flank.x,centre.y+reach*flank.y};
        const Vec2 tip{joint.x+forward.x*(6.f+5.f*unfold),joint.y+forward.y*(6.f+5.f*unfold)};
        const bool next=side==(funnel.pulses%2 ? 1 : -1);
        line(base.x,base.y,joint.x,joint.y,2.4f,Muted,.92f);
        line(joint.x,joint.y,tip.x,tip.y,2.3f,next ? Ice : 0xcfa6ee,.84f);
        const float power=next ? .35f+.65f*charge : .22f;
        shape(art::Halo,tip.x,tip.y,8.f+8.f*power,8.f+8.f*power,Ice,power);
        shape(art::Disc,tip.x,tip.y,3.1f,3.1f,next ? Paper : Muted,.95f);
    }
}

void Presentation::Impl::weaponDrone(int sector,bool midboss,const InstrumentCarrier& carrier,
                                    float charge,float discharge,float opacity) {
    if(!carrier.hp || !carrier.visible || carrier.returning) return;
    drawDroneCourse(sector,midboss,carrier.course,carrier.travel,charge,discharge,opacity,carrier.size,true);
    droneHullWear(carrier.pose,carrier.size,float(carrier.hp)/carrier.maxHp,carrier.armoured ? 0.f : carrier.flash,opacity);
    if(carrier.armoured) droneArmour(carrier.pose,carrier.size,opacity,carrier.flash);
}

void Presentation::Impl::deployedDrone(int sector,bool midboss,Vec2 launchHull,Vec2 muzzle,Vec2 bearing,int slot,
                                       float travel,float charge,float flash,float opacity,float size,int launchSide) {
    drawDroneCourse(sector,midboss,droneEjection(launchHull,muzzle,bearing,midboss,slot,launchSide),
                    travel,charge,flash,opacity,size,true);
}

void Presentation::Impl::drawDroneCourse(int sector,bool midboss,const DroneCourse& course,float travel,
                                         float charge,float flash,float opacity,float size,bool fromBay) {
    if(opacity<=0.f) return;
    const auto pose=course.sample(travel);
    const int accent=midboss ? midbossFor(sector).accent : bossFor(sector).accent;
    const int plasma=art::mixRgb(0x89f7ff,accent,.30f);
    const float span=droneSpan(size);
    const Vec2 centre=pose.bodyCentre(size);
    if(fromBay && travel<.68f) {
        const float pressure=(1.f-ease(travel/.68f))*opacity;
        const auto axis=droneDirection({course.kick.x-course.socket.x,course.kick.y-course.socket.y});
        const Vec2 normal{-axis.y,axis.x};
        // Two cheeks frame the moving airframe. They slide apart before the
        // exhaust leaves the bay, so the eye has a fixed point on the mother ship.
        for(float hand:{-1.f,1.f}) {
            const float space=hand*(5.f+5.f*ease(travel/.26f));
            const Vec2 jaw{pose.socket.x+normal.x*space,pose.socket.y+normal.y*space};
            line(jaw.x-axis.x*10.f,jaw.y-axis.y*10.f,jaw.x+axis.x*5.f,jaw.y+axis.y*5.f,
                 3.4f,Ink,pressure);
            line(jaw.x-axis.x*8.f,jaw.y-axis.y*8.f,jaw.x+axis.x*4.f,jaw.y+axis.y*4.f,
                 1.65f,accent,pressure);
        }
        shape(art::Halo,pose.socket.x,pose.socket.y,33.f,26.f,plasma,.72f*pressure);
    }
    if(travel>0.f && travel<1.f) {
        // Exhaust hangs on the curve the drone actually flew. It has a soft
        // broken tail and stops behind the engine instead of extending ahead like a tell.
        const auto aft=[&](const DroneFlightPose& p) {
            return Vec2{p.nose.x+std::sin(p.angle)*span*.62f,p.nose.y-std::cos(p.angle)*span*.62f};
        };
        Vec2 front=aft(pose);
        const float burn=(1.f-ease((travel-.84f)/.16f))*opacity;
        float length=0.f;
        for(int k=1;k<=8;++k) {
            const float earlier=std::max(0.f,travel-.033f*k);
            const auto rear=aft(course.sample(earlier));
            length+=std::hypot(front.x-rear.x,front.y-rear.y);
            const float weight=(1.f-(k-.5f)/8.f)*std::max(0.f,1.f-length/121.f);
            if(weight<=0.f) break;
            line(front.x,front.y,rear.x,rear.y,1.4f+7.2f*weight,plasma,.39f*weight*burn);
            if(k<=4) line(front.x,front.y,rear.x,rear.y,1.3f+2.5f*weight,Paper,.77f*weight*burn);
            front=rear;
            if(earlier==0.f) break;
        }
        const Vec2 tail=aft(pose);
        shape(art::Halo,tail.x,tail.y,17.f,12.f,plasma,.75f*burn,pose.angle);
    }
    droneBody(sector,midboss,centre,pose.angle,span,opacity);
    const float ready=ease((travel-.91f)/.09f);
    if(ready>0.f && (charge>0.f || flash>0.f)) {
        const float light=(.25f+.51f*charge+.24f*flash)*ready*opacity;
        const float flare=7.f+charge*4.f+flash*11.f;
        shape(art::Halo,pose.nose.x,pose.nose.y,flare,flare,accent,light);
        shape(art::Disc,pose.nose.x,pose.nose.y,2.f+flash*3.f,2.f+flash*3.f,flash>.1f ? Paper : accent,light);
    }
}

#include "CombatVisuals.inl"
#include "GuardianHullVisuals.inl"

void Presentation::Impl::enemyCraft(const Enemy& e,int sector,int phase,float recoil,float glow) {
    const float x=e.pos.x,y=e.pos.y;
    const bool midboss=e.kind==EnemyKind::Midboss;
    if(midboss || e.kind==EnemyKind::Boss) {
        const bool sentinel=!midboss && sector==FinalSector;
        const int accent=midboss?midbossFor(sector).accent:
                         sentinel?(phase==0?0xfc5786:phase==1?0xef8ccf:Red):bossFor(sector).accent;
        const float engineTime=e.age+cinematicRainTime;
        const float peel=midboss && e.retreat?ease(e.leaving/.55f):0.f;
        const float bank=e.flightBank+.025f*std::sin(engineTime*1.1f)+(sector%2?-.40f:.40f)*peel;
        if (sentinel) {
            const float orbitWidth=87.f+phase*9.f;
            arc(x,y-23,orbitWidth,12,0,2*Pi,2.6f,Vermilion,.24f);
            arc(x,y-23,orbitWidth,12,Pi*.95f,Pi*1.12f,1.1f,0xff9b78,.72f);
        }
        guardianHull(e,sector,bank,recoil,accent,glow);
        for (int slot=0;slot<static_cast<int>(e.funnels.size());++slot) {
            const auto& f=e.funnels[slot];
            const int light=slot==1 ? 0x89e6f0 : 0xe8a0f7;
            if(f.mode==FunnelMode::Docked || f.mode==FunnelMode::Destroyed) continue;
            if(f.mode==FunnelMode::Returning) {
                const auto approach=droneRecovery(f.returnFrom,f.returnBearing,e.pos,false,slot,f.launchSide);
                returningDrone(sector,false,approach,1.f-f.timer/f.duration,31.f,false,float(f.hp)/f.maxHp);
                continue;
            }
            if (f.mode==FunnelMode::Rebuilding) {
                const float charged=1.f-f.timer/f.duration;
                const auto socket=droneFlightPose(e.pos,f.pos,{0.f,1.f},false,slot,0.f).socket;
                shape(art::Disc,socket.x,socket.y,13,13,Ink,.88f);
                arc(socket.x,socket.y,6,6,-Pi*.5f,2.f*Pi*charged,1.7f,light,.86f);
                if (charged>.8f) shape(art::Halo,socket.x,socket.y,18,18,light,.42f+.34f*wave(engineTime*14.f));
                continue;
            }
            if(f.mode==FunnelMode::Launching) {
                const auto course=droneEjection(f.launchHull,f.target,{0.f,1.f},false,slot,f.launchSide);
                const float travel=1.f-f.timer/f.duration;
                drawDroneCourse(sector,false,course,travel,0.f,0.f,1.f,31.f,true);
                droneHullWear(course.sample(travel),31.f,float(f.hp)/f.maxHp,f.hitFlash,1.f);
                if(f.persistent) repeaterAerials(f,course.sample(travel),ease(travel),0.f);
                continue;
            }
            const bool aiming=f.mode==FunnelMode::Charging;
            const float charge=aiming ? 1.f-f.timer/f.duration : 0.f;
            const auto port=f.pos;
            const Vec2 bearing{-std::sin(f.heading),std::cos(f.heading)};
            deployedDrone(sector,false,f.launchHull,port,bearing,slot,1.f,charge,f.flash/.13f,1.f,31.f);
            droneHullWear({{},port,f.heading},31.f,float(f.hp)/f.maxHp,f.hitFlash,1.f);
            if(f.persistent) repeaterAerials(f,{{},port,f.heading},1.f,charge);
            const Vec2 centre=f.bodyCentre();
            arc(centre.x,centre.y,17.f,17.f,-Pi*.40f,Pi*1.8f*f.hp/f.maxHp,1.3f,light,.83f);
            shape(art::Halo,port.x,port.y,15+13*charge,15+13*charge,f.flash>0 ? Paper : light,.48f+.30f*charge);
            if (aiming) {
                for (int ray=0;ray<f.rays;++ray) {
                    const float a=f.rayAngle(ray), dx=std::cos(a), dy=std::sin(a);
                    const float tip=30.f+46.f*charge;
                    line(port.x+dx*19.f,port.y+dy*19.f,port.x+dx*tip,port.y+dy*tip,1.2f,light,.35f+.55f*charge);
                }
            }
        }
        if (!midboss && sector==4) {
            // Shutter leaves retract far enough to expose the actual shot target.
            for (const int bank:{-1,1}) {
                const TideValve& valve=e.tideValve;
                const Vec2 port=TideValve::port(e.pos,bank);
                const bool feeding=valve.side==bank && valve.remaining>0.f;
                const bool open=feeding && valve.open();
                const float pressure=feeding ? ease(1.f-(valve.remaining-TideValve::Window)/2.3f) : 0.f;
                const float door=open ? 10.f : 2.f;
                const int copper=0xffbe69;
                line(x+bank*26.f,y+6.f,port.x,port.y,2.2f,accent,.33f+.53f*pressure);
                shape(art::Disc,port.x,port.y,28.f,28.f,Ink,.94f);
                if (open) {
                    shape(art::Halo,port.x,port.y,46.f,46.f,copper,.62f+.15f*wave(engineTime*11.f));
                    shape(art::Rim,port.x,port.y,26.f,26.f,copper,1.f);
                    shape(art::Gem,port.x,port.y,14.f,14.f,valve.hitFlash>0.f?Paper:copper,.96f);
                }
                for (const int side:{-1,1}) {
                    arc(port.x+door*side,port.y,10.f,10.f,side>0?-Pi*.48f:Pi*.52f,
                        Pi*.96f,2.6f,open?Paper:accent,feeding?.90f:.48f);
                    shape(art::Disc,port.x+12.f*side,port.y-10.f,3.6f,3.6f,
                          open?copper:accent,feeding?.55f+.45f*wave(engineTime*(5.f+7.f*pressure)):.42f);
                }
            }
        }
        return;
    }
    if(e.kind==EnemyKind::Warden) {
        wardenCraft(e,sector);
        return;
    }
    const bool relay=e.kind==EnemyKind::Relay;
    const auto hull=formationArt(e.kind,e.flightBank,sector);
    const float span=hull.span,bank=hull.bank;
    formationJets(e,hull);
    drawFormation(hull,x,y);
    if(relay) {
        const float charge=e.tell.pattern==AttackPattern::None ? 0.f : ease(e.tell.progress);
        shape(art::Halo,x,y,span*.56f,span*.56f,0xff3595,.35f+.37f*charge);
        shape(art::Halo,x,y,span*.26f,span*.23f,Paper,.18f+.63f*charge);
        for(int side:{-1,1}) {
            const float mast=x+side*25.f*std::cos(bank),h=y+side*25.f*std::sin(bank);
            shape(art::Needle,mast,h+1.f,16.f,12.f,Ink,.88f,bank);
            relayStamp(e.relayId,mast,h+1.f,10.f,bank,1.f);
        }
    }
    if(e.flash>0) {
        const float f=std::clamp(e.flash/.07f,0.f,1.f);
        shape(art::Halo,x,y,span*.83f,span*.72f,0xffd7bd,.70f*f);
        shape(art::Needle,x,y,span*.44f,2.3f,Paper,f);
    }
}

void Presentation::Impl::wardenCraft(const Enemy& e,int sector) {
    const float x=e.pos.x,y=e.pos.y;
    const auto hull=formationArt(e.kind,e.flightBank,sector);
    const float bank=hull.bank;
    formationJets(e,hull);
    drawFormation(hull,x,y);
    if(e.tell.pattern!=AttackPattern::None) {
        // The two wing capacitors feed the centre rail. They are not the
        // launch sites, so the glints move inboard and die at the real rail.
        const auto& tell=e.tell;
        const float charge=ease(tell.progress);
        const int hand=tell.echo.count && std::cos(tell.angle)<std::cos(tell.echo.angle)?-1:1;
        for(int side:{-1,1}) {
            const int ink=bulletInk(tell.echo.count && side!=hand? tell.echo.kind:tell.kind,sector);
            const float dx=side*11.5f*std::cos(bank)-21.5f*std::sin(bank);
            const float dy=21.5f*std::cos(bank)+side*11.5f*std::sin(bank);
            const float tip=1.f-charge;
            const float tail=std::min(1.f,tip+.23f);
            line(x,y,x+dx,y+dy,1.1f,ink,.19f+.38f*charge);
            line(x+tip*dx,y+tip*dy,x+tail*dx,y+tail*dy,1.75f,Paper,.73f);
        }
    }
    if(e.flash>0.f) {
        const float hit=std::clamp(e.flash/.07f,0.f,1.f);
        for(int side:{-1,1})
            line(x+side*7,y+7,x+side*22,y-3,2.f,Paper,hit*.90f);
        shape(art::Halo,x,y,26.f,15.f,0xffd8a8,hit*.59f);
    }
}

void Presentation::Impl::bossWeapon(const Enemy& e,int sector,const AttackTell& attack,float charge,float discharge,int beat) {
    const float light=std::max(charge,discharge);
    if (light<=0.f || attack.pattern==AttackPattern::None) return;
    if(attack.optics.active() || attack.press.bar) return; // These emitters sit out in the field.
    if(attack.signature.kind==BossSignature::BinaryStar && attack.signature.liveAmmunition) return;
    const float x=e.pos.x,y=e.pos.y;
    const int ink=bulletInk(attack.kind,sector);
    const int echoInk=bulletInk(attack.echo.kind,sector);
    if(attack.tuningTines) {
        for(bool echo:{false,true}) {
            const auto tip=attack.rayPath(e.pos,echo,0).origin;
            const float frequency=echo?3.f:2.f, side=echo?1.f:-1.f;
            const float tremor=std::sin(charge*2.f*Pi*frequency)*3.5f;
            line(x+side*12.f,y-13.f,tip.x+tremor,tip.y,2.f,echo?echoInk:ink,light);
            shape(art::Rim,tip.x,tip.y,11.f+std::abs(tremor),11.f,Paper,light);
        }
        return;
    }
    const auto feed=[&](float px,float py,int tint,float phase) {
        // A moving contact on the hull connects each capacitor to the central firing core.
        const float travel=discharge>0.f ? discharge : phase;
        line(x+px,y+py,x+px*.23f,y+py*.23f,1.25f,tint,.59f*light);
        const float at=std::lerp(1.f,.23f,travel);
        shape(art::Halo,x+px*at,y+py*at,14,12,tint,.84f*light);
        line(x+px*at-2,y+py*at,x+px*at+2,y+py*at,1.6f,Paper,.94f*light);
    };
    const auto rotor=[&](float radius,float angle,int color,int vanes) {
        for(int i=0;i<vanes;++i)
            arc(x,y,radius,radius,angle+i*(2.f*Pi/vanes),.55f,2.1f,color,.86f*light);
    };
    if (attack.pattern==AttackPattern::Signature) {
        const auto& plan=attack.signature;
        const int tint=signatureInk(plan.kind);
        const float hand=plan.anchor(beat).x<x ? -1.f : 1.f;
        feed(34.f*hand,9.f,tint,charge);
        if(plan.trackingRailAim() && plan.kind==BossSignature::WingDive) {
            const float fold=ease(std::min(1.f,attack.progress/SignaturePlan::RailAimLock));
            for(int side:{-1,1}) {
                const float wing=x+side*std::lerp(48.f,22.f,fold);
                const float sweep=y+std::lerp(-7.f,21.f,fold);
                line(x+side*9.f,y-4.f,wing,sweep,2.2f,tint,light);
                line(wing,sweep,x+side*17.f,y+13.f,1.3f,Paper,light);
            }
        } else if(plan.trackingRailAim() && plan.kind==BossSignature::TicketPunch) {
            const float opening=13.f-8.f*ease(std::min(1.f,attack.progress/SignaturePlan::RailAimLock));
            for(int side:{-1,1}) {
                line(x+side*17.f,y+2.f,x+side*opening,y+13.f,2.3f,tint,light);
                line(x+side*opening,y+13.f,x+side*opening,y+19.f,1.5f,Paper,light);
            }
        } else if(isObservatoryArt(plan.kind)) {
            const auto target=plan.anchor(beat);
            const float bearing=std::atan2(target.y-y,target.x-x);
            const bool surveyor=e.kind==EnemyKind::Midboss;
            const float radius=surveyor ? 18.f : 27.f;
            if(plan.kind==BossSignature::Occultation) {
                const bool enter=observatory::eclipseInside(plan,beat);
                const float shutter=enter?std::lerp(30.f,12.f,charge):std::lerp(12.f,30.f,charge);
                for(int blade=0;blade<4;++blade)
                    arc(x,y,shutter,shutter*.74f,blade*Pi*.5f+.10f,1.2f,2.2f,Paper,light);
                if(!enter) shape(art::Disc,x,y,9.f+10.f*light,7.f+8.f*light,tint,.90f*light);
            }
            const float sweep=(1.f-charge)*.8f*hand;
            for(float side:{-1.f,1.f})
                arc(x,y,radius,radius*.68f,bearing+sweep+side*.50f,.25f,1.5f,Gold,light);
            if(!surveyor) rotor(radius*.63f,bearing-sweep,tint,3);
            const float mark=radius*(1.f+.22f*discharge);
            shape(art::Gem,x+std::cos(bearing)*mark,y+std::sin(bearing)*mark,4,7,Paper,.9f*light);
        } else if(plan.kind>=BossSignature::GateLatch) {
            if(sector==1 || sector==2) {
                feed(-34.f*hand,9.f,tint,charge);
                const float jaw=8.f+6.f*(1.f-light);
                for(int side:{-1,1}) line(x+side*jaw,y+4,x+side*(jaw+11.f),y+12,1.7f,tint,light);
            } else {
                rotor(15.f,hand*charge*.70f,tint,sector==4?2:sector==3?3:4);
            }
        } else if (plan.kind==BossSignature::Interference || plan.kind==BossSignature::Backscatter ||
            plan.kind==BossSignature::Doppler || plan.kind==BossSignature::PhaseKey) {
            feed(-34.f*hand,9.f,tint,charge);
            for (int side:{-1,1})
                shape(art::Gem,x+side*22,y-9,5,12,Paper,.74f*light,side*.35f);
        } else if (plan.kind==BossSignature::ScissorDive) {
            feed(-34.f*hand,9.f,art::projectileInk(BulletKind::Needle,plan.kind),charge);
            for(int wing:{-1,1})
                line(x+wing*40,y+14,x+wing*21,y+3,2.f,wing>0?tint:art::projectileInk(BulletKind::Needle,plan.kind),light);
        } else if (plan.kind==BossSignature::Spillway || plan.kind==BossSignature::Maelstrom ||
                   plan.kind==BossSignature::Siphon || plan.kind==BossSignature::Breakwater || plan.kind==BossSignature::ValveWake) {
            rotor(17.f+2.f*light,hand*charge*Pi*.6f,tint,3);
            line(x-10.f,y+10,x+10.f,y+10,1.5f,tint,.7f*light);
        } else if (plan.kind==BossSignature::RoseWindow || plan.kind==BossSignature::Palimpsest || plan.kind>=BossSignature::Quire) {
            const int spines=plan.kind==BossSignature::RoseWindow?6:4;
            rotor(19.f,charge*.45f,tint,spines);
            shape(art::Gem,x,y,9.f+4.f*light,15.f,Paper,.9f*light);
        } else if (plan.kind==BossSignature::RelayEcho || plan.kind==BossSignature::Seal)
            rotor(17.f+3.f*light,charge*Pi*.5f,tint,plan.kind==BossSignature::Seal?4:3);
        shape(art::Halo,x,y,20.f+20.f*light,13.f+14.f*light,tint,.63f*light);
        return;
    }
    switch(sector) {
    case 1: {
        // The Hound's two shutter blades close on the actual middle needle.
        const float dx=std::cos(attack.angle),dy=std::sin(attack.angle);
        const float jaw=3.f+7.f*(1.f-light)+4.f*discharge;
        for(int side:{-1,1}) {
            const float px=x-dy*side*jaw,py=y+dx*side*jaw;
            line(px+dx*9,py+dy*9,px+dx*24,py+dy*24,2.4f,Gold,.92f*light);
        }
        const float far=37.f+22.f*light;
        line(x+dx*25,y+dy*25,x+dx*far,y+dy*far,1.6f,ink,.78f*light);
        break;
    }
    case 2: {
        // The bright wing charges the faster bank. Roles swap on the next pass.
        const int hand=attack.echo.count ? (std::cos(attack.angle)>std::cos(attack.echo.angle)?1:-1) :
                                           (std::cos(attack.angle)>=0.f?1:-1);
        feed(39.f*hand,22.f,ink,ease(charge*1.40f));
        if (attack.echo.count) feed(-39.f*hand,22.f,echoInk,ease((charge-.17f)/.83f));
        break;
    }
    case 3:
        rotor(23.f,attack.primary().angleAt(0)-.55f*(1.f-light),ink,3);
        if(attack.echo.count) rotor(15.f,attack.echo.angleAt(0)+.55f*(1.f-light),echoInk,3);
        break;
    case 4:
        for (int side:{-1,1}) {
            const float valveX=x+side*38.f,valveY=y+12.f;
            const float turn=(light+.25f*discharge)*1.35f*side;
            for(int blade=0;blade<3;++blade)
                arc(valveX,valveY,8.5f,8.5f,turn+blade*(2.f*Pi/3.f),.82f,1.8f,Teal,.94f*light);
            feed(side*27.f,7.f,ink,charge);
        }
        break;
    case ExtraSector: {
        const bool surveyor=e.kind==EnemyKind::Midboss;
        const float radius=surveyor?15.f:24.f;
        const float turn=attack.angle+(1.f-light)*.85f;
        for(int i=0;i<(surveyor?2:3);++i) {
            const float arm=turn+i*(2.f*Pi/(surveyor?2.f:3.f));
            const float dx=std::cos(arm),dy=std::sin(arm)*.72f;
            line(x+dx*(radius-5.f),y+dy*(radius-5.f),x+dx*radius,y+dy*radius,1.6f,Gold,light);
            shape(art::Halo,x+dx*radius,y+dy*radius,8.f,6.f,ink,.75f*light);
        }
        break;
    }
    case FinalSector:
        if(attack.pattern==AttackPattern::Ring) {
            // Two independently indexed lobes follow the two outgoing helices.
            rotor(28.f,attack.primary().angleAt(0)-.80f*(1.f-light),ink,4);
            rotor(18.f,attack.echo.angleAt(0)+.80f*(1.f-light),echoInk,4);
        } else {
            for(int side:{-1,1}) {
                feed(50.f*side,-12.f,ink,charge);
                const int innerInk=attack.echo.count ? echoInk : bossFor(sector).accent;
                feed(28.f*side,9.f,innerInk,ease((charge-.18f)/.82f));
            }
        }
        break;
    }
    const float aperture=8.f+11.f*charge+17.f*discharge;
    if (attack.mountSector>0 && attack.count>0) {
        // The pen nibs and wing guns charge on the moving airframe. At release
        // they leave a short flash on the very socket from which the shot flew.
        const Vec2 locked=attack.releaseHull.value_or(e.pos);
        std::array<Vec2,10> marked{};
        int used=0;
        for(bool echo:{false,true}) {
            const auto bank=echo ? attack.echo : attack.primary();
            const int ports=std::min(5,bank.count), tint=echo ? echoInk : ink;
            for(int i=0;i<ports;++i) {
                auto at=attack.rayPath(e.pos,echo,(2*i+1)*bank.count/(2*ports)).origin;
                if(discharge<=0.f) { at.x+=x-locked.x; at.y+=y-locked.y; }
                if(std::abs(at.x-x)+std::abs(at.y-y)<7.f) continue;
                if(std::any_of(marked.begin(),marked.begin()+used,[&](Vec2 prior){
                    return std::abs(prior.x-at.x)+std::abs(prior.y-at.y)<5.f;
                })) continue;
                marked[used++]=at;
                line(x+(at.x-x)*.65f,y+(at.y-y)*.65f,at.x,at.y,1.5f,tint,.60f*light);
                shape(art::Gem,at.x,at.y,7.5f,8.5f,Ink,.9f*light);
                shape(art::Halo,at.x,at.y,10.f+10.f*light,9.f+8.f*light,tint,.65f*light);
                shape(art::Disc,at.x,at.y,2.f+2.f*light,2.f+2.f*light,Paper,.9f*light);
            }
        }
    }
    shape(art::Halo,x,y,aperture*2.2f,aperture*1.55f,ink,.74f*light);
    shape(art::Needle,x,y,aperture,2.f+2.f*discharge,Paper,.94f*light);
}

// Draw the fired arc and leave a visible break in the same direction as its missing shots.
void Presentation::Impl::openWave(Vec2 origin,float angle,float halfGap,float radius,int tint,float opacity) {
    const float from=angle+halfGap;
    arc(origin.x,origin.y,radius,radius,from,2.f*(Pi-halfGap),1.8f,tint,opacity);
    for (float edge:{angle-halfGap,angle+halfGap}) {
        const float dx=std::cos(edge),dy=std::sin(edge);
        line(origin.x+dx*radius,origin.y+dy*radius,origin.x+dx*(radius+7),origin.y+dy*(radius+7),
             2.f,Teal,opacity);
    }
}

#include "RailActionWarnings.inl"
#include "SignatureMountVisuals.inl"

void Presentation::Impl::signatureGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices) {
    if(plan.kind==BossSignature::BinaryStar && plan.liveAmmunition) return;
    if(plan.railAction()) {railGuide(plan,beat,charge,devices); return;}
    if(plan.kind>=BossSignature::GateLatch) { lateGuide(plan,beat,charge,devices); return; }
    const int tint=signatureInk(plan.kind);
    const float power=.54f+.46f*ease(charge);
    switch(plan.kind) {
    case BossSignature::Crossing:
        for (int i=beat;i<plan.beats;++i) {
            if(!InstrumentSet::rayActive(devices,i,0)) continue;
            const float x=plan.anchor(i).x,half=plan.trainHalfWidth();
            const bool active=i==beat;
            const float alpha=active?power:.32f;
            // A striped crossing arm marks the width of the occupied track. Its two rails
            // stay parallel downfield so the space beside them remains unmistakable.
            rect(x-half,40,half*2,5,Ink,.79f);
            line(x-half,43,x+half,43,2.f,tint,alpha);
            for (float xx=x-half+3.f;xx<x+half-5.f;xx+=12.f)
                line(xx,46,xx+6.f,40,2.3f,Paper,alpha);
            for (int side:{-1,1}) {
                const float rail=x+half*side;
                const float lamp=active?.45f+.55f*wave(3.f*Pi*charge+side*Pi*.5f):.50f;
                shape(art::Halo,rail,43,15,15,Red,alpha*lamp);
                shape(art::Disc,rail,43,4.8f,4.8f,Paper,alpha*lamp);
                for (float y=54;y<plan.height-8;y+=48.f)
                    line(rail,y,rail,y+(active?17.f:7.f),1.6f,tint,alpha*(active?.64f:.51f));
            }
            if (active) {
                const float y=std::lerp(54.f,plan.height-8.f,charge);
                shape(art::Chev,x,y,13.f,9.f,tint,power);
            }
        }
        break;
    case BossSignature::WingDive: {
        const int rays=plan.count(beat);
        // Only three feathers are traced. The middle quill shows the turn and the
        // two barbs show where the outermost live shots peel away.
        for (int ray:{0,rays/2,rays-1}) {
            if(!InstrumentSet::rayActive(devices,beat,ray)) continue;
            const auto path=plan.path(beat,ray);
            const float horizon=path.curveTime+.95f;
            guideSweep(path,{0.f,horizon},15,plan.width,charge,tint,power*(ray==rays/2?1.f:.60f),Paper);
        }
        for (int i=beat;i<plan.beats;++i) {
            if(!InstrumentSet::rayActive(devices,i,0)) continue;
            const Vec2 port=plan.anchor(i);
            const float side=port.x<plan.width*.5f?1.f:-1.f;
            const float x=std::clamp(port.x,8.f,plan.width-8.f);
            const float a=i==beat?power:.31f;
            for (int k=0;k<3;++k)
                line(x+side*k*5.f,port.y+6.f,x+side*(k*5.f+5.f),port.y-4.f+1.5f*k,2.f,tint,a);
        }
        break;
    }
    case BossSignature::RelayEcho:
        for (int i=beat;i<plan.beats;++i) {
            if(!InstrumentSet::rayActive(devices,i,0)) continue;
            const Vec2 node=plan.anchor(i);
            const bool active=i==beat;
            const float a=active?power:.38f;
            const float r=active?std::lerp(23.f,14.f,ease(charge)):11.f;
            const float heading=plan.openAngle(i);
            openWave(node,heading,plan.openHalfAngle(i),r,tint,a);
            if (active) openWave(node,heading,plan.openHalfAngle(i),r+8.f,tint,a*.52f);
            // A narrow second-phase notch is only a few pixels wide at the tower.
            // Repeat its centre at the pilot's altitude; the next station's twin
            // ticks reveal which way to walk before the return signal arrives.
            if (active || plan.advancedResponse()) {
                const auto quiet=plan.echoTarget(i);
                const float nx=-std::sin(heading),ny=std::cos(heading);
                for (int side:{-1,1})
                    line(quiet.x+side*nx*9.f,quiet.y+side*ny*9.f,
                         quiet.x+side*nx*15.f,quiet.y+side*ny*15.f,1.8f,Teal,a);
            }
            // One, two, three contacts give the stations a firing order without text.
            for (int k=0;k<=i;++k)
                rect(node.x+4.f*(k-i*.5f)-.9f,node.y-3,1.8f,6,Paper,a);
        }
        break;
    case BossSignature::Counterflow:
        for (int i=beat;i<plan.beats;++i) {
            const float bank=plan.anchor(i).x;
            const float hand=bank<plan.width*.5f?1.f:-1.f;
            const float edge=hand>0.f?4.f:plan.width-4.f;
            const float a=i==beat?power:.37f;
            const float middle=plan.gateY(i),gap=plan.gateHalfHeight();
            for (int side:{-1,1}) {
                if(!InstrumentSet::rayActive(devices,i,side<0 ? 0 : plan.upperRows(i))) continue;
                const float y=middle+side*gap;
                line(edge,y,edge+hand*26.f,y,2.5f,Teal,a);
                line(edge+hand*26.f,y,edge+hand*21.f,y-6.f*side,2.f,Teal,a);
                for (int k=1;k<=4;++k) {
                    const float xx=edge+hand*(k*27.f+6.f);
                    line(xx,y,xx+hand*10.f,y,1.3f,Teal,a*(.82f-k*.1f));
                }
                for (int k=1;k<=3;++k) {
                    const float yy=y+side*k*7.f;
                    line(edge,yy,edge+hand*(18.f-k*3.f),yy,2.f,tint,a);
                }
            }
            if (i==beat) {
                // The live bank carries a pressure rail and moving arrowheads. The far
                // bank keeps just its gate marks until its own current is due.
                if(InstrumentSet::rayActive(devices,i,0)) line(edge,0,edge,middle-gap,2.f,tint,.47f*a);
                if(InstrumentSet::rayActive(devices,i,plan.upperRows(i))) line(edge,middle+gap,edge,plan.height,2.f,tint,.47f*a);
                for (int ray=0;ray<plan.count(i);ray+=2) {
                    if(!InstrumentSet::rayActive(devices,i,ray)) continue;
                    const auto path=plan.path(i,ray);
                    if(ray%6==0)
                        guideSweep(path,{.032f,.32f},5,plan.width,charge,tint,a,Paper);
                    else
                        guideTrace(path,.032f,.073f,1,tint,a*.82f);
                }
            }
        }
        break;
    case BossSignature::Seal: {
        const auto mark=plan.focus;
        const bool stamp=beat>=2;
        for (int i=beat;i<2;++i) {
            const int row=plan.rulesMargin() ? plan.ribbonCount()/5 : plan.count(i)/3;
            const auto path=plan.path(i,row/2);
            const Vec2 pen=plan.anchor(i);
            const float a=i==beat?power:.34f;
            // The two edges of the writing nib continue beyond the seal; the entire
            // width between them, including the section behind the signature, will fire.
            for (int ray:{0,row-1}) {
                if(!InstrumentSet::rayActive(devices,i,ray)) continue;
                const auto edge=plan.path(i,ray);
                for (int j=0;j<12;++j) {
                    const float t=j*.12f;
                    pathLine(edge,t,t+.069f,1.5f,tint,a*.77f);
                }
            }
            if(InstrumentSet::rayActive(devices,i,row/2))
                shape(art::Gem,pen.x,pen.y,8,13,Paper,a,std::atan2(path.velocity.y,path.velocity.x)-Pi*.5f);
        }
        if(!stamp && plan.rulesMargin()) {
            const auto sight=plan.sealSight();
            const float light=beat==1 ? power : .62f*power;
            const bool reading=beat==0 && plan.sealStroke!=SealStroke::Paired && charge<SignaturePlan::SealLock;
            if(reading) {
                // A hollow nib is still taking the flight reading; it has
                // no arrow until the direction it will print is committed.
                shape(art::Ring,sight.x,SignaturePlan::SealMuzzleY,10.f,10.f,tint,.7f*light);
            }
            for(int tip=0;!reading && tip<plan.marginTips();++tip) {
                if(!InstrumentSet::rayActive(devices,1,plan.ribbonCount()+tip)) continue;
                const auto rule=plan.path(1,plan.ribbonCount()+tip);
                const bool up=rule.velocity.y<0.f;
                const float edge=up ? 2.f : plan.height-2.f;
                line(sight.x,rule.origin.y,sight.x,edge,1.25f,tint,.43f*light);
                const float crossing=(edge-rule.origin.y)/rule.velocity.y;
                guideSweep(rule,{0.f,crossing},up ? 2 : 10,plan.width,charge,tint,light,Paper);
                if(up) for(int sign:{-1,1})
                    line(sight.x+sign*4.f,rule.origin.y-6.f,sight.x,rule.origin.y-12.f,1.7f,Paper,light);
            }
        }
        const float r=stamp?std::lerp(29.f,15.f,ease(charge)):15.f;
        if (plan.beats>2) {
            const int nextRing=std::max(beat,2);
            if(InstrumentSet::rayActive(devices,nextRing,0))
                openWave(mark,plan.openAngle(nextRing),plan.openHalfAngle(nextRing),r,tint,stamp?power:power*.55f);
        }
        if (plan.beats>3 && beat<3 && InstrumentSet::rayActive(devices,3,0))
            openWave(mark,plan.openAngle(3),plan.openHalfAngle(3),r+7.f,tint,power*.28f);
        const auto sight=stamp ? mark : plan.sealSight();
        for (int side:{-1,1}) {
            line(sight.x+side*(r+7),sight.y-4,sight.x+side*(r+7),sight.y+4,2,tint,power);
            line(sight.x-4,sight.y+side*(r+7),sight.x+4,sight.y+side*(r+7),2,tint,power);
        }
        break;
    }
    case BossSignature::Interference: case BossSignature::Backscatter:
    case BossSignature::Spillway: case BossSignature::Maelstrom:
    case BossSignature::RoseWindow: case BossSignature::Palimpsest:
    case BossSignature::Doppler: case BossSignature::PhaseKey:
    case BossSignature::Siphon: case BossSignature::Breakwater:
    case BossSignature::Quire: case BossSignature::Pendulum:
    case BossSignature::Oculus: case BossSignature::Rubric: case BossSignature::Coda:
    case BossSignature::ScissorDive: case BossSignature::ValveWake:
        lateGuide(plan,beat,charge,devices);
        break;
    default: break;
    }
}

void Presentation::Impl::pathLine(const BarragePath& path,float begin,float end,float thickness,int ink,float alpha) {
    WarningStroke{begin,end}.trace(path,zoom,[&](Vec2 p,Vec2 q){line(p.x,p.y,q.x,q.y,thickness,ink,alpha);});
}

// Keep the original dash timing, and resolve the live trajectory inside each dash.
void Presentation::Impl::guideTrace(const BarragePath& path,float begin,float end,int segments,int ink,float alpha) {
    const float step=(end-begin)/segments;
    for (int j=0;j<segments;++j) {
        pathLine(path,begin+j*step,begin+(j+.63f)*step,1.5f,ink,alpha);
    }
}

void Presentation::Impl::guideSweep(const BarragePath& path,WarningStroke stroke,int segments,float width,float progress,
                                    int ink,float alpha,int arrowInk) {
    stroke=stroke.visible(path,width,FieldHeight,segments);
    if(stroke.end<=stroke.begin) return;
    guideTrace(path,stroke.begin,stroke.end,segments,ink,.68f*alpha);
    const auto end=path.pointAt(stroke.end);
    shape(art::Rim,end.x,end.y,6,6,ink,.74f*alpha);
    const float time=stroke.timeAt(progress);
    const auto p=path.pointAt(time);
    auto tangent=path.velocityAt(time);
    if(std::abs(tangent.x)+std::abs(tangent.y)<.001f) tangent=path.velocityAt(time+.001f);
    shape(art::Chev,p.x,p.y,11,9,arrowInk,alpha,std::atan2(tangent.y,tangent.x)-Pi*.5f);
}

#include "EncoreWarnings.inl"
#include "ObservatoryWarnings.inl"

#include "CathedralPressWarnings.inl"

void Presentation::Impl::shutterGuide(const SignaturePlan& plan,int beat,float light,bool impact) {
    const auto shutter=scoreGeometry::oculusShutter(plan,beat);
    const auto mark=plan.readPoint(beat);
    const auto lamp=shutter.lamp,plate=shutter.plate;
    const float rim=shutter.halfWidth;
    const int amber=signatureInk(plan.kind);
    for(int flank:{-1,1}) {
        const float lip=plate.x+flank*rim;
        const float shadow=mark.x+flank*rim/scoreGeometry::OculusShutter::plateDepth;
        line(lamp.x,lamp.y,lip,plate.y,1.f,amber,.62f*light);
        line(lip,plate.y,shadow,mark.y,1.1f,Teal,.65f*light);
        line(shadow,mark.y-4.f,shadow,mark.y+4.f,1.5f,Teal,light);
        line(lip,plate.y-3.f,lip,plate.y+3.f,2.f,Paper,light);
    }
    line(plate.x-rim,plate.y,plate.x+rim,plate.y,5.f,Ink,light);
    line(plate.x-rim,plate.y,plate.x+rim,plate.y,impact ? 3.f : 2.f,impact ? Paper : amber,light);
    shape(art::Rim,lamp.x,lamp.y,15,15,amber,light);
    shape(art::Halo,lamp.x,lamp.y,impact ? 30.f : 16.f,impact ? 30.f : 16.f,Paper,.60f*light);
}

#include "SignalWaterGuides.inl"

void Presentation::Impl::lateGuide(const SignaturePlan& plan,int beat,float charge,const InstrumentSet* devices) {
    if(sealWorkshop::used(plan)) { sealGuide(plan,beat,charge,-1.f,devices); return; }
    if(signalWater::active(plan)) {
        signalWaterGuide(plan,0,charge,beat ? charge*plan.delay(1) : -1.f,devices);
        return;
    }
    if(isObservatoryArt(plan.kind)) {
        observatoryGuide(plan,beat,charge,devices);
        return;
    }
    const int tint=signatureInk(plan.kind), count=plan.count(beat);
    const auto enabled=[&](int ray){return InstrumentSet::rayActive(devices,beat,ray);};
    const float alpha=.58f+.42f*ease(charge);
    const auto sweep=[&](const BarragePath& p,float begin,float end,int segments,int ink,float light,int arrowInk) {
        guideSweep(p,{begin,end},segments,plan.width,charge,ink,light,arrowInk);
    };
    const auto frontCurve=[&](float from,float to,int intervals,const auto& point,float light,float thickness=1.6f) {
        sampleWarningCurve(from,to,intervals,zoom,point,[&](Vec2 p,Vec2 q){
            line(p.x,p.y,q.x,q.y,thickness,tint,light);
        });
    };
    const Vec2 node=plan.anchor(beat);
    // A short split marker at the pilot's altitude is reserved for the actual
    // opening. Keep it hollow so it can never obscure the ship or a live round.
    const int opening=plan.markedOpeningBeat(beat,charge);
    const auto currentRefuge=plan.refugePoint(opening);
    if(plan.kind==BossSignature::Oculus && plan.distinctFigures) {
        shutterGuide(plan,opening,alpha,false);
        return;
    }
    openingNotch(currentRefuge,alpha);
    if(opening+1<plan.beats) {
        const auto next=plan.refugePoint(opening+1);
        if(std::hypot(next.x-currentRefuge.x,next.y-currentRefuge.y)>=10.f) {
            // A hollow diamond previews the next opening. It is not open yet.
            for(int side:{-1,1}) {
                line(next.x,next.y-6,next.x+side*6,next.y,1.3f,Ice,alpha*.73f);
                line(next.x+side*6,next.y,next.x,next.y+6,1.3f,Ice,alpha*.73f);
            }
        } else {
            // A second pair of ticks means that the next beat keeps this opening.
            for(int side:{-1,1})
                line(currentRefuge.x+side*14,currentRefuge.y-3,currentRefuge.x+side*14,currentRefuge.y+3,1.5f,Ice,alpha*.82f);
        }
    }
    if(isEncore(plan.kind)) {
        encoreGuide(plan,beat,charge,devices);
        return;
    }
    if(plan.kind==BossSignature::GateLatch && plan.distinctFigures) {
        const auto first=districtSignal::blockContact(plan,0), second=districtSignal::blockContact(plan,1);
        line(first.x,first.y,second.x,second.y,2.f,Ice,.60f*alpha);
        for(int signal=0;signal<2;++signal) {
            const auto lamp=districtSignal::blockContact(plan,signal);
            const bool active=signal==beat;
            const float light=alpha*(active ? .95f : .35f);
            const auto sign=[&](float x) {
                if((signal==0)==(plan.side>0))
                    shape(art::Rim,x,lamp.y,10.f,10.f,tint,light);
                else
                    for(int rail:{-1,1}) line(x-4.f,lamp.y+2.5f*rail,x+4.f,lamp.y+2.5f*rail,1.7f,tint,light);
            };
            sign(lamp.x);
            for(float x=42.f;x<plan.width-20.f;x+=57.f) sign(x);
            if(active) for(float x=18.f;x<plan.width-16.f;x+=17.f) {
                const float half=std::min(11.f,std::abs(plan.refugePoint(beat).y-lamp.y)*.20f);
                for(int edge:{-1,1}) line(x,lamp.y+edge*half,x+6,lamp.y+edge*half,1.f,tint,.47f*light);
            }
        }
        const auto runner=districtSignal::blockRunner(plan,beat,charge);
        shape(art::Gem,runner.x,runner.y,8.f,13.f,Paper,alpha);
        return;
    }
    switch (plan.kind) {
    case BossSignature::Interference: {
        // Trace one real carrier on either side of the missing tooth in both
        // combs. The carriers that approach the opening are most informative.
        const auto gap=plan.readPoint(beat);
        for (int comb=0;comb<2;++comb) {
            const int first=comb*count/2, last=(comb+1)*count/2;
            int left=-1,right=-1;
            float nearestLeft=1.e8f,nearestRight=1.e8f;
            for (int i=first;i<last;++i) {
                if(!enabled(i)) continue;
                const auto p=plan.path(beat,i);
                const float arrival=(gap.y-p.origin.y)/p.velocity.y;
                const float dx=p.pointAt(arrival).x-gap.x;
                if (dx<0.f && -dx<nearestLeft) { left=i; nearestLeft=-dx; }
                if (dx>=0.f && dx<nearestRight) { right=i; nearestRight=dx; }
            }
            for (int i:{left,right}) if (i>=0) {
                const auto p=plan.path(beat,i);
                const float arrive=std::max(.10f,(gap.y-p.origin.y)/p.velocity.y);
                sweep(p,.02f,arrive+.10f,11,tint,alpha,tint);
            }
        }
        break;
    }
    case BossSignature::Backscatter:
        // The head goes out and returns along the sonar spoke. Mark its turning point.
        for (int i:{0,count/4,count/2-1}) {
            if(!enabled(i)) continue;
            const auto p=plan.path(beat,i);
            const float turn=p.curveTime/1.6f;
            sweep(p,0.f,turn*2.f,18,tint,alpha,Paper);
            const auto end=p.pointAt(turn);
            shape(art::Rim,end.x,end.y,12,12,tint,.82f*alpha);
        }
        if(enabled(0)) for (int side:{-1,1})
            arc(node.x,node.y,13,13,side*Pi*.5f-.64f,1.28f,1.8f,tint,alpha);
        break;
    case BossSignature::Spillway: {
        const int valves=beat==2?2:1, rays=count/valves;
        for (int valve=0;valve<valves;++valve) {
            if(!enabled(valve*rays+rays/2)) continue;
            const auto centre=plan.path(beat,valve*rays+rays/2);
            const float x=centre.origin.x,y=std::min(centre.origin.y,plan.height-5.f);
            line(x-13,y,x+13,y,3.f,tint,alpha);
            for (int i:{0,rays/2,rays-1}) {
                const auto p=plan.path(beat,valve*rays+i);
                const float top=-p.velocity.y/p.acceleration.y;
                sweep(p,0.f,top*1.73f,12,tint,alpha*(i==rays/2?1.f:.70f),tint);
            }
        }
        break;
    }
    case BossSignature::Maelstrom: {
        const int perArm=5+int(plan.difficulty);
        for (int arm=0;arm<5;++arm) {
            if(!enabled(arm*perArm+perArm/2)) continue;
            const auto p=plan.path(beat,arm*perArm+perArm/2);
            sweep(p,0.f,p.curveTime+.25f,12,tint,alpha,Paper);
            const auto turn=p.pointAt(p.curveTime);
            shape(art::Rim,turn.x,turn.y,6,6,tint,.72f*alpha);
        }
        if(plan.distinctFigures && beat==1) {
            const auto start=plan.readPoint(0), end=plan.readPoint(1);
            const float angle=std::atan2(end.y-start.y,end.x-start.x)-Pi*.5f;
            line(start.x,start.y,end.x,end.y,1.6f,Teal,.71f*alpha);
            for(float along:{.26f,.52f,.78f})
                shape(art::Chev,std::lerp(start.x,end.x,along),std::lerp(start.y,end.y,along),
                      10.f,8.f,Ice,alpha,angle);
            shape(art::Rim,end.x,end.y,19.f,19.f,Teal,alpha);
            for(int jet:{0,1}) {
                if(!enabled(5*perArm+jet)) continue;
                const auto p=plan.path(beat,5*perArm+jet);
                sweep(p,p.hold,p.hold+.25f,5,tint,alpha,Paper);
            }
        }
        break;
    }
    case BossSignature::RoseWindow: {
        if(!enabled(0)) break;
        // The sampled glasswork is an isochrone of the real shot front; leave
        // the leadwork open between the last and first panes at the escape notch.
        const float age=.20f+.12f*charge;
        frontCurve(0.f,float(count-1),8*(plan.scoreLevel()+3),[&](float ray){
            return scoreGeometry::roseWindow(plan,beat,ray).pointAt(age);
        },.84f*alpha);
        for (int i:{0,count-1}) {
            const auto p=plan.path(beat,i);
            sweep(p,.20f,.75f,6,tint,alpha,tint);
        }
        break;
    }
    case BossSignature::Palimpsest: {
        const int stride=std::max(1,count/14);
        for (int i=0;i<count;i+=stride) {
            if(!enabled(i)) continue;
            const auto p=plan.path(beat,i);
            const auto dir=p.velocityAt(0);
            const float rot=std::atan2(dir.y,dir.x)-Pi*.5f;
            shape(art::Needle,p.origin.x,p.origin.y,6,2,Paper,.72f*alpha,rot);
            if((i/stride)%3==0) sweep(p,p.hold+.02f,p.hold+.23f,3,tint,alpha,tint);
            else guideTrace(p,p.hold+.02f,p.hold+.23f,3,tint,alpha*.70f);
        }
        if(plan.revisedSteps && enabled(0)) {
            const auto type=plan.path(beat,0);
            const auto oldMargin=beat==2 ? plan.readPoint(0) : plan.focus;
            const float run=beat==2 ? (oldMargin.y-type.origin.y)/type.velocity.y
                                    : (oldMargin.x-type.origin.x)/type.velocity.x;
            sweep(type,type.hold,type.hold+std::max(.14f,run)+.10f,5,tint,alpha,Paper);
        }
        break;
    }
    case BossSignature::GateLatch: case BossSignature::Perforation: case BossSignature::Tightrope: case BossSignature::Slackline:
    case BossSignature::BeatNote: case BossSignature::Bobline: case BossSignature::Sounding: case BossSignature::WaxDrip:
    case BossSignature::Doppler: case BossSignature::PhaseKey: case BossSignature::Breakwater: case BossSignature::Coda: {
        if(plan.kind==BossSignature::Coda && beat==3) {
            const int perPetal=count/4;
            for(int i=0;i<4;++i) {
                if(!enabled(i*perPetal+perPetal/2)) continue;
                const auto p=plan.path(beat,i*perPetal+perPetal/2);
                sweep(p,0.f,p.curveTime+.13f,9,tint,alpha,Paper);
                if(plan.revisedSteps) {
                    const auto nib=plan.path(beat,i*perPetal);
                    shape(art::Rim,nib.origin.x,nib.origin.y,9,9,tint,alpha);
                    guideTrace(nib,0.f,nib.curveTime,10,tint,.65f*alpha);
                }
            }
            break;
        }
        // Join points on the same live wavefront, keeping each bank separate at the notch.
        // Its silhouette reveals the tower's crests, stair steps or the stepped spillway lip.
        const bool columns=plan.kind==BossSignature::Doppler || plan.overheadChannel() || (plan.kind==BossSignature::Coda && beat==1) ||
            (plan.kind==BossSignature::Perforation && districtSignal::verticalStaff(plan,beat)) ||
            plan.kind==BossSignature::Tightrope || plan.kind==BossSignature::Bobline ||
            plan.kind==BossSignature::Sounding || plan.kind==BossSignature::WaxDrip;
        const Vec2 gap=plan.readPoint(beat);
        const float notch=columns?gap.x:gap.y;
        const bool wave=plan.kind==BossSignature::Doppler || plan.kind==BossSignature::BeatNote ||
                        plan.kind==BossSignature::Bobline || plan.kind==BossSignature::WaxDrip;
        const scoreGeometry::Staff staff(plan,beat,columns);
        const bool waterOrCarrier=plan.revisedSteps &&
            (plan.kind==BossSignature::Doppler || plan.kind==BossSignature::Breakwater);
        const auto timeToLine=[&](const BarragePath& p) {
            return columns ? (gap.y-p.origin.y)/p.velocity.y : (gap.x-p.origin.x)/p.velocity.x;
        };
        const auto crest=[&](const BarragePath& p) {
            const float age=.04f+.09f*charge;
            return p.pointAt(waterOrCarrier ? std::min(age,.48f*timeToLine(p)) : age);
        };
        for(int twin=0;twin<2;++twin) {
            int below=-1,above=-1;
            float borderBefore=-1.e8f,borderAfter=1.e8f;
            Vec2 previous{};
            float previousLane=0.f;
            for(int i=twin;i<count;i+=2) {
                if(!enabled(i)) continue;
                const auto p=plan.path(beat,i);
                const auto front=crest(p);
                const float lane=columns?front.x:front.y;
                if(i>twin && enabled(i-2) && (lane<notch)==(previousLane<notch)) {
                    const float light=alpha*(twin?.48f:.74f);
                    if(!wave) {
                        // Stepped delay lines and alternating teeth are discrete emitters.
                        line(previous.x,previous.y,front.x,front.y,1.25f,tint,light);
                    } else if(staff.at(i/2)-staff.at(i/2-1)<1.5f*staff.pitch) {
                        frontCurve(0.f,1.f,1,[&](float between){
                            const auto flight=plan.kind==BossSignature::Doppler ?
                                scoreGeometry::doppler(plan,beat,i-2,between) : districtSignal::staffNote(plan,beat,i-2,between);
                            return crest(flight);
                        },light,1.25f);
                    }
                }
                if(lane<notch && lane>borderBefore) { below=i; borderBefore=lane; }
                if(lane>=notch && lane<borderAfter) { above=i; borderAfter=lane; }
                previous=front; previousLane=lane;
            }
            for(int i:{below,above}) if(i>=0) {
                const auto p=plan.path(beat,i);
                if(waterOrCarrier) {
                    // These arrows end where the two bordering shots cross
                    // the pilot's row (tower) or column (floodgate).
                    const float contact=timeToLine(p);
                    sweep(p,0.f,contact,8,tint,alpha*(twin?.68f:1.f),tint);
                    if(twin==0) {
                        const auto edge=p.pointAt(contact);
                        shape(art::Rim,edge.x,edge.y,7,7,tint,alpha);
                    }
                    continue;
                }
                const float pace=columns?p.velocity.y:p.velocity.x;
                const float travel=columns?gap.y-p.origin.y:gap.x-p.origin.x;
                const bool reversing=plan.kind==BossSignature::Bobline || plan.kind==BossSignature::GateLatch;
                const float end=reversing ? p.curveTime : std::clamp(travel/pace,.18f,2.4f);
                sweep(p,.035f,end+.06f,11,tint,alpha*(twin?.70f:1.f),tint);
            }
        }
        break;
    }
    case BossSignature::Siphon: case BossSignature::Quire: case BossSignature::Pendulum: {
        // Inner and outer fibres share their bend with the live discharge. Paired curves show
        // the pump throat, the two folding leaves or the mirrored swing of the censer.
        for(int bank=0;bank<2;++bank) {
            for(int i:{bank,(count/4)*2+bank,count-2+bank}) {
                if(!enabled(i)) continue;
                const auto p=plan.path(beat,i);
                sweep(p,0.f,p.curveTime+.18f,12,tint,alpha*(i==bank?1.f:.77f),tint);
                if(i==bank || i==count-2+bank) {
                    const auto tip=p.pointAt(plan.kind==BossSignature::Pendulum?p.curveTime:0.f);
                    shape(art::Rim,tip.x,tip.y,8,8,tint,.82f*alpha);
                }
            }
        }
        break;
    }
    case BossSignature::Oculus: {
        const int perLeaf=count/4;
        for(int leaf=0;leaf<4;++leaf) {
            if(!enabled(leaf*perLeaf+perLeaf/2)) continue;
            frontCurve(0.f,1.f,perLeaf-1,[&](float t){
                return scoreGeometry::oculusLeaf(plan,beat,leaf,t).pointAt(.08f*charge);
            },alpha);
            sweep(plan.path(beat,leaf*perLeaf+perLeaf/2),.04f,.29f,4,tint,alpha,Paper);
        }
        break;
    }
    case BossSignature::Rubric: {
        const int nibs=count/5;
        for(int i:{0,nibs/2,nibs-1}) {
            if(!enabled(i)) continue;
            const auto p=plan.path(beat,i);
            const float pace=std::hypot(p.velocity.x,p.velocity.y);
            const float arrival=std::hypot(plan.focus.x-p.origin.x,plan.focus.y-p.origin.y)/pace;
            sweep(p,0.f,arrival+.17f,15,tint,alpha*(i==nibs/2?.67f:1.f),Paper);
        }
        break;
    }
    case BossSignature::Overtone: case BossSignature::TicketPunch: case BossSignature::Signet: {
        const bool harmonics=plan.kind==BossSignature::Overtone, contracting=plan.kind==BossSignature::Signet;
        const int rings=harmonics?2:1;
        const float age=contracting?.04f+.09f*charge:.15f+.15f*charge;
        for(int band=0;band<rings;++band) {
            const int first=band+(harmonics?2:0);
            const int last=count-rings+band;
            const float light=alpha*(band?.56f:.88f);
            if(contracting) {
                // The seal is a square stamp. Keep its authored facets.
                auto previous=plan.path(beat,first).pointAt(age);
                for(int i=first+1;i<=last;++i) {
                    const auto contact=plan.path(beat,i).pointAt(age);
                    if(enabled(i-1) && enabled(i)) line(previous.x,previous.y,contact.x,contact.y,1.6f,tint,light);
                    previous=contact;
                }
            } else if(enabled(first)) {
                frontCurve(float(first/rings),float(last/rings),(last-first)/rings,[&](float note){
                    const auto p=harmonics ? districtSignal::overtoneRing(plan,beat,band,note) :
                                             districtSignal::punch(plan,beat,note);
                    return p.pointAt(age);
                },light);
            }
            for(int i:{first,last}) {
                if(!enabled(i)) continue;
                const auto p=plan.path(beat,i);
                sweep(p,contracting?.04f:.15f,contracting?.41f:.58f,5,tint,alpha,tint);
            }
            if(harmonics && enabled(band)) guideTrace(plan.path(beat,band),age,age+.42f,6,Paper,.53f*alpha);
        }
        break;
    }
    case BossSignature::RouteSwitch: case BossSignature::Mooring: {
        const bool turnout=plan.revisedSteps && plan.kind==BossSignature::RouteSwitch;
        const Vec2 lockPoint=turnout && beat>0 ? plan.refugePoint(beat-1) : plan.focus;
        for(int bank=0;bank<2;++bank) for(int i:{bank,(count/4)*2+bank,count-2+bank}) {
            if(turnout && beat<2 && bank) continue; // Both rows use the same track.
            if(!enabled(i)) continue;
            const auto p=plan.path(beat,i);
            const float lock=std::hypot(lockPoint.x-p.origin.x,lockPoint.y-p.origin.y)/std::hypot(p.velocity.x,p.velocity.y);
            sweep(p,0.f,lock+.22f,14,tint,alpha*(i==bank?1.f:.77f),tint);
        }
        break;
    }
    case BossSignature::RavenSlip: case BossSignature::FareFold: case BossSignature::ForkProngs:
    case BossSignature::Counterweight: case BossSignature::WickFlame:
    case BossSignature::ScissorDive: case BossSignature::ValveWake: {
        // The two launch banks exchange colours on the return stroke. Trace the outer
        // and central members of each fan through the bend and onto their final course.
        const bool wake=plan.kind==BossSignature::RavenSlip && plan.revisedSteps;
        const float contactY=wake && beat>0 ? plan.refugePoint(0).y : plan.focus.y;
        const bool lockingPin=plan.kind==BossSignature::Counterweight && plan.distinctFigures && beat;
        const int paired=count-int(lockingPin);
        if(lockingPin && enabled(paired)) {
            const auto pin=plan.path(beat,paired);
            sweep(pin,0.f,.53f/scoreGeometry::speedScale(plan),6,tint,alpha,Paper);
        }
        for(int bank=0;bank<2;++bank) {
            for(int i:{bank,(paired/4)*2+bank,paired-2+bank}) {
                if(!enabled(i)) continue;
                const auto p=plan.path(beat,i);
                const int ink=art::projectileInk(p.kind,plan.kind);
                const float end=wake ? (contactY-p.origin.y)/p.velocity.y : p.curveTime+.42f;
                sweep(p,0.f,end,13,ink,alpha,ink);
                const auto exit=p.pointAt(wake ? end : p.curveTime+.24f);
                if(i==bank) shape(art::Rim,exit.x,exit.y,7,7,ink,.76f*alpha);
            }
        }
        break;
    }
    default: break;
    }
}

void Presentation::Impl::signatureFlash(const SignaturePlan& plan,int beat,float light,const InstrumentSet* devices) {
    if(plan.kind==BossSignature::BinaryStar && plan.liveAmmunition) return;
    const auto active=[&](int ray){return InstrumentSet::rayActive(devices,beat,ray);};
    const auto port=plan.anchor(beat);
    const int tint=signatureInk(plan.kind);
    const float r=15.f+19.f*(1.f-light);
    if (plan.kind==BossSignature::RelayEcho || (plan.kind==BossSignature::Seal && beat>=2)) {
        if(!active(0)) return;
        openWave(port,plan.openAngle(beat),plan.openHalfAngle(beat),r,tint,.80f*light);
    } else if (plan.kind==BossSignature::Crossing) {
        if(!active(0)) return;
        const float half=plan.trainHalfWidth();
        line(port.x-half,43,port.x+half,43,1.f+3.f*light,Paper,light);
    } else if (plan.kind==BossSignature::Counterflow) {
        const float x=std::clamp(port.x,3.f,plan.width-3.f);
        const float hand=x<plan.width*.5f?1.f:-1.f;
        for (int side:{-1,1}) {
            if(!active(side<0 ? 0 : plan.upperRows(beat))) continue;
            const float y=port.y+side*plan.gateHalfHeight();
            line(x,y,x+hand*r,y,2.f+2.f*light,Paper,light);
        }
    } else if (plan.kind==BossSignature::Interference || plan.kind==BossSignature::Palimpsest) {
        const int count=plan.count(beat), hop=std::max(1,count/10);
        for (int i=0;i<count;i+=hop) {
            if(!active(i)) continue;
            const auto p=plan.path(beat,i);
            const auto a=p.origin,b=p.pointAt(p.hold+.045f*light);
            line(a.x,a.y,b.x,b.y,1.5f,tint,.72f*light);
        }
    } else if (plan.kind==BossSignature::Backscatter || plan.kind==BossSignature::RoseWindow) {
        const int count=plan.count(beat);
        for (int i=0;i<count;i+=std::max(1,count/12)) {
            if(!active(i)) continue;
            const auto p=plan.path(beat,i);
            const auto a=p.pointAt(.03f),b=p.pointAt(.03f+.07f*light);
            line(a.x,a.y,b.x,b.y,1.8f,tint,.83f*light);
        }
    } else if (plan.kind==BossSignature::Spillway || plan.kind==BossSignature::Maelstrom) {
        const int ports=plan.kind==BossSignature::Spillway && beat==2?2:1;
        for (int i=0;i<ports;++i) {
            if(!active(i*plan.count(beat)/ports)) continue;
            const auto p=plan.kind==BossSignature::Spillway ? plan.path(beat,i*plan.count(beat)/ports).origin : port;
            const float y=std::min(p.y,plan.height-5.f);
            for(int side:{-1,1})
                arc(p.x,y,r,r*.48f,side*Pi*.5f-.74f,1.48f,2.3f,tint,light);
        }
    } else if (plan.kind>=BossSignature::Doppler) {
        const int count=plan.count(beat),samples=std::min(count,14);
        for (int i=0;i<samples;++i) {
            const int ray=i*(count-1)/std::max(1,samples-1);
            if(!active(ray)) continue;
            const auto p=plan.path(beat,ray);
            const auto a=p.origin,b=p.pointAt(.015f+.075f*(1.f-light));
            line(a.x,a.y,b.x,b.y,1.7f,art::projectileInk(p.kind,plan.kind),.78f*light);
        }
    } else if(active(0)) {
        shape(art::Halo,port.x,port.y,2*r,1.4f*r,tint,.68f*light);
    }
}

void Presentation::Impl::fieldCurtainGuide(const EncounterCurtain& curtain,float charge,float age,bool showCourse,
                                          BossSignature signature) {
    if(curtain.count()==0) return;
    const bool released=age>=0.f;
    const float alpha=.38f+.48f*ease(charge);
    if(curtain.gallery!=EncounterCurtain::Gallery::None) {
        // The rail is continuous only on the two occupied banks. The
        // spacing of the teeth and the launch order come from the live
        // rounds. After release each loaded sleeve stays with its own round.
        const int lanes=curtain.count()/curtain.rows;
        const auto& paths=curtainMounts[released].read(curtain);
        const float fade=released ? 1.f-ease((age-paths.back().hold)/.12f) : alpha;
        if(fade<=0.f) return;
        const float lip=paths.front().origin.y;
        for(bool left:{true,false}) {
            const int first=left ? 0 : curtain.beforeGap;
            const int last=left ? curtain.beforeGap : lanes;
            if(first==last) continue;
            const float x=paths[first].origin.x-4.f;
            const float span=paths[last-1].origin.x+4.f-x;
            rect(x,lip-7.f,span,6.f,Ink,.84f*fade);
            rect(x,lip-6.f,span,1.4f,Gold,.68f*fade);
            for(int j=first;j<last;++j) {
                const auto& p=paths[j];
                const int ink=bulletInk(p.kind,curtain.sector);
                if(released) continue;
                const float hot=ease((charge-.34f-p.hold*2.8f)/.47f);
                weaponSocket(p.origin,p.velocity,ink,hot,0.f,fade);
                // A perforated reflection of the leading contour under
                // the rail previews which teeth are ahead on this stroke.
                const auto head=p.pointAt(.137f);
                const float dx=head.x-p.origin.x,dy=head.y-lip;
                shape(art::Jet,p.origin.x+.5f*dx,lip+.5f*dy,4.2f,std::hypot(dx,dy),
                      ink,.26f*hot,std::atan2(-dx,dy));
                line(head.x-1.7f,head.y,head.x+1.7f,head.y,1.3f,ink,(.25f+.54f*hot)*fade);
            }
        }
        if(released) return;
    }
    if(curtain.figure!=OuterFigure::Columns) {
        const int active=curtain.beforeGap+curtain.columns-curtain.throughGap;
        const auto& paths=curtainMounts[released].read(curtain);
        const float extension=released ? 1.f : ease(charge/.42f);
        Vec2 previous{};
        for(int lane=0;lane<active;++lane) {
            const auto& head=paths[lane];
            const float rim=head.velocity.y>0.f ? std::min(44.f,exposedSocket(head,curtain.width,curtain.height).y)
                                                 : curtain.height-3.f;
            const auto deployed=[&](const BarragePath& p) {
                const Vec2 port=exposedSocket(p,curtain.width,curtain.height);
                return Vec2{port.x,std::lerp(rim,port.y,extension)};
            };
            const Vec2 front=deployed(head);
            const float since=age-head.hold;
            const float metal=released && since>0.f ? 1.f-ease(since/.16f) : .43f+.52f*extension;
            // Both sides deploy from their own edge. The links stop at the
            // opening, even when the two sides come from opposite rims.
            if(lane!=0 && lane!=curtain.beforeGap && std::hypot(previous.x-front.x,previous.y-front.y)<34.f)
                line(previous.x,previous.y,front.x,front.y,2.1f,Muted,.66f*metal);
            if((lane%5==0 || lane==curtain.beforeGap) && std::abs(front.y-rim)>8.f)
                line(front.x,rim,front.x,front.y,2.3f,Muted,.55f*metal);
            previous=front;
            const int stride=active+int(curtain.lockX>=0.f);
            if(curtain.rows>1) {
                const Vec2 back=deployed(paths[lane+(curtain.rows-1)*stride]);
                line(front.x,front.y,back.x,back.y,4.5f,Ink,metal);
            }
            for(int row=0;row<curtain.rows;++row) {
                const auto& ray=paths[lane+row*stride];
                const float after=age-ray.hold;
                if(released && (after<0.f || after>=.16f)) continue;
                const float flash=released ? 1.f-ease(after/.16f) : 0.f;
                const int ink=signature==BossSignature::None ? bulletInk(ray.kind,curtain.sector)
                               : art::projectileInk(ray.kind,signature);
                weaponSocket(deployed(ray),ray.velocity,ink,charge,flash,released ? flash : metal);
            }
        }
        if(released || !showCourse) return;
        for(int ray:{curtain.beforeGap-1,curtain.beforeGap}) {
            if(ray<0 || ray>=active) continue;
            const auto tooth=curtain.path(ray);
            shape(art::Rim,tooth.origin.x,tooth.origin.y,7,7,Ice,alpha);
            guideSweep(tooth,{tooth.hold,tooth.hold+.28f},3,curtain.width,charge,Teal,alpha,Ice);
        }
        return;
    }
    if(released || !showCourse) return;
    if(curtain.lockX>=0.f) {
        const float x=curtain.lockX;
        for(float y=62.f;y<FieldHeight-12.f;y+=36.f)
            line(x,y,x,y+8.f,1.1f,Gold,alpha*.52f);
        for(int side:{-1,1})
            line(x+side*6.f,52.f,x,60.f,2.f,Gold,alpha);
        return; // The fast curtain draws the opening's two rails.
    }
    for(int side:{-1,1}) {
        const float edge=side<0 ? curtain.safeLeft : curtain.safeRight;
        if(edge<=0.f || edge>=curtain.width) continue;
        // Only the lip of each incoming bank lights up. The centre stays clear
        // for the guardian's own tell, which can still cross this opening.
        const float reach=std::min(23.f,side<0?edge:curtain.width-edge);
        const float end=edge+side*reach;
        line(end,51.f,edge,51.f,1.7f,Teal,alpha);
        line(edge,51.f,edge,63.f,1.7f,Teal,alpha);
        for(int row=1;row<curtain.rows;++row)
            line(edge,51.f+row*4.f,edge+side*reach*.56f,51.f+row*4.f,1.f,Teal,alpha*.70f);
    }
}

void Presentation::Impl::weaponSocket(Vec2 muzzle,Vec2 velocity,int tint,float charge,float flash,float opacity) {
    const float length=std::max(.01f,std::hypot(velocity.x,velocity.y));
    const float dx=velocity.x/length,dy=velocity.y/length;
    // A flat sleeve and an illuminated transverse lip stay distinct from
    // a round's hot core. The lip shares the bullet's point of departure.
    line(muzzle.x-8.f*dx,muzzle.y-8.f*dy,muzzle.x,muzzle.y,6.5f,Ink,.96f*opacity);
    line(muzzle.x-7.f*dx,muzzle.y-7.f*dy,muzzle.x-2.f*dx,muzzle.y-2.f*dy,3.4f,
         tint,(.41f+.31f*charge)*opacity);
    const float half=2.6f+1.2f*flash;
    line(muzzle.x-half*dy,muzzle.y+half*dx,muzzle.x+half*dy,muzzle.y-half*dx,
         1.5f+flash,flash>.32f ? Paper : tint,(.62f+.36f*charge)*opacity);
}

void Presentation::Impl::crossfireGuide(const UltimateCrossfire& volley,float charge,float width,float age,bool showCourse) {
    if(volley.count()==0) return;
    const bool released=age>=0.f;
    const auto& paths=crossfireMounts[released].read(volley);
    const float light=.40f+.54f*ease(charge);
    for(int bank=0;bank<2;++bank) {
        const auto& path=paths[volley.guideRay(bank)];
        const int ink=art::crossfireInk(path.kind);
        for(int feather=0;feather<2*volley.wing;++feather) {
            const auto& ray=paths[bank*2*volley.wing+feather];
            const float relative=age-ray.hold;
            if(released && relative>=.15f) continue;
            const float flash=released && relative>=0.f ? 1.f-ease(relative/.15f) : 0.f;
            const float opacity=released && relative>=0.f ? flash : .65f+.30f*charge;
            const Vec2 port=exposedSocket(ray,width,volley.height);
            // Each wing has its own drilled rail. Never join the two jaws
            // across their escape lane, or span to a detached pin.
            if(feather%volley.wing!=0) {
                const auto& previous=paths[bank*2*volley.wing+feather-1];
                const auto near=exposedSocket(previous,width,volley.height);
                if(std::hypot(port.x-near.x,port.y-near.y)<34.f && (!released || age<previous.hold+.15f))
                    line(near.x,near.y,port.x,port.y,2.0f,Muted,.68f*opacity);
            }
            // A cocked grain carries its own socket until its delayed pulse,
            // including when the next chief discharge supersedes this one.
            if(!released || relative>=0.f)
                weaponSocket(port,ray.velocity,art::crossfireInk(ray.kind),charge,flash,opacity);
        }
        if(released || !showCourse) continue;
        float lead=path.hold;
        // Side emitters can sit beyond the glass. Show the first visible length
        // of their actual trajectory, including its bend.
        for(int step=0;step<12;++step) {
            const auto p=path.pointAt(lead);
            if(p.x>=6.f && p.x<=width-6.f && p.y>=40.f && p.y<=FieldHeight-5.f) break;
            lead+=.06f;
        }
        const auto entry=path.pointAt(lead);
        shape(art::Rim,entry.x,entry.y,12.f,12.f,ink,light*.88f);
        guideSweep(path,{lead,lead+.38f},6,width,charge,ink,light,ink);
    }
}

void Presentation::Impl::curtainContacts(float gateX,float halfWidth,int rows,float width,int ink,float charge,float alpha) {
    const float light=(.46f+.51f*ease(charge))*alpha;
    // Rows alternate on half-pitch. Their entrance lamps sit below the boss
    // gauge as well as at the rim; a third row uses the first row's outlets.
    for(int row=0;row<std::min(2,rows);++row)
        for(float x=AttackTell::curtainFirstX(row);x<width;x+=AttackTell::CurtainPitch) {
            if(std::abs(x-gateX)<halfWidth) continue;
            const float y=row ? 44.f : 48.f;
            rect(x-2.6f,y-3.5f,5.2f,6.f,Ink,.88f*light);
            line(x-1.9f,y,x,y+2.2f,1.25f,ink,light);
            line(x,y+2.2f,x+1.9f,y,1.25f,ink,light);
            rect(x-1.5f,1.f,3.f,4.f,ink,light);
        }
    for(float x=AttackTell::curtainFirstX(0);x<width;x+=4.f*AttackTell::CurtainPitch) {
        if(std::abs(x-gateX)<halfWidth) continue;
        const BarragePath rail{{x,36.f},{0.f,96.f}};
        guideSweep(rail,{0.f,1.f},6,width,charge,ink,light,ink);
    }
}

#include "BarrageSignals.inl"

#include "ObservatoryNormalWarnings.inl"

void Presentation::Impl::normalGuides(const AttackTell& tell,float width,float charge,int sector) {
    if(tell.press.bar) return; // The mounted press is drawn through its final delayed stroke.
    if(!tell.releaseHull) return;
    if(tell.chasingKnots) {
        const float meet=.30f*tell.speed/(tell.speed-tell.echo.speed);
        for(int i=0;i<tell.echo.count;++i) {
            const auto leader=tell.rayPath(*tell.releaseHull,true,i);
            const auto splice=leader.pointAt(meet);
            shape(art::Rim,splice.x,splice.y,6.f,6.f,Paper,.4f+.4f*charge);
        }
    }
    for(bool echo:{false,true}) {
        const auto bank=echo?tell.echo:tell.primary();
        const int samples=std::min(bank.count,echo?2:4);
        for(int i=0;i<samples;++i) {
            // Sample real rays near the middle of each group, including curved and delayed rounds.
            const int ray=(2*i+1)*bank.count/(2*samples);
            const auto path=tell.rayPath(*tell.releaseHull,echo,ray);
            const float reach=std::min(echo?.58f:.82f,(echo?115.f:158.f)/bank.speed);
            guideSweep(path,{path.hold+.035f,path.hold+reach},6,width,charge,bulletInk(bank.kind,sector),
                       (echo?.46f:.66f)+.22f*charge,echo?bulletInk(bank.kind,sector):Paper);
        }
    }
}

void Presentation::Impl::landedGuide(const BossDischarge& fired,float elapsed,float width,int sector,const InstrumentSet* devices) {
    constexpr float contactTime=.05f;
    const float age=elapsed-fired.firedAt;
    if(age>=0.f && age<.70f) {
        crossfireGuide(fired.attack.crossfire,1.f,width,age);
        fieldCurtainGuide(fired.attack.curtain,1.f,age,false,fired.attack.signature.kind);
    }
    if(fired.attack.optics.active()) {
        if(fired.opticalAge<fired.attack.optics.releaseTail())
            opticalGuide(fired.attack,1.f,fired.opticalAge,devices);
        return;
    }
    if(age<0.f || age>=contactTime || fired.attack.pattern==AttackPattern::None) return;
    // On the firing tick the wind-up has already advanced to the following beat.
    // Show the completed sweep at its endpoint with the newly released rounds.
    const auto first=quads.size();
    if(fired.attack.pattern==AttackPattern::Signature) {
        const auto& plan=fired.attack.signature;
        if(fired.beat<plan.orderedPreviewCount()) orderCard(plan,fired.beat,1.f,devices,true);
        else signatureGuide(plan,fired.beat,fired.attack.progress,devices);
    } else normalGuides(fired.attack,width,1.f,sector);
    fadeSpritesFrom(first,1.f-age/contactTime);
}

void Presentation::Impl::batteryGuide(const DistrictBattery& rack,float age) {
    if(!rack.deployed()) return;
    const bool fired=age>=0.f;
    if(fired && age>=DistrictBattery::recoilTime) return;
    const float flash=fired ? 1.f-ease(age/DistrictBattery::recoilTime) : 0.f;
    const float travel=rack.carrierTravel();
    const float spread=fired ? 1.f : rack.sighted ? ease((travel-.72f)/.28f) : 0.f;
    const int carriers=rack.carriers();

    if(spread>0.f) {
        // Each floating chassis carries a light, articulated comb. Light the
        // actual bores at ignition; a full black-and-yellow panel would hide
        // both the illustrated guns and the holes the player has opened.
        const int ports=rack.portsPerRow();
        for(int row=0;row<rack.rows();++row) {
            Vec2 previous{};
            int priorGroup=-1;
            for(int port=0;port<ports;++port) {
                const int group=rack.groupForPort(port);
                if(!rack.alive(group)) continue;
                const auto path=rack.path(row*rack.lanes()+port);
                const auto head=rack.headPath(group).origin;
                const Vec2 at{std::lerp(head.x,path.origin.x,spread),std::lerp(head.y,path.origin.y,spread)};
                const float connection=std::hypot(at.x-previous.x,at.y-previous.y);
                const float visible=fired ? flash : spread;
                if(group==priorGroup && connection>1.f && connection<55.f)
                    line(previous.x,previous.y,at.x,at.y,1.f,Muted,.38f*visible);
                if(group!=priorGroup && row && std::hypot(at.x-head.x,at.y-head.y)>5.f)
                    line(head.x,head.y,at.x,at.y,1.2f,Muted,.46f*visible);
                const int ink=bulletInk(path.kind,rack.sector);
                if(fired) shape(art::Halo,at.x,at.y,10.f,8.f,ink,.65f*flash);
                shape(art::Disc,at.x,at.y,fired ? 2.6f : 2.f,fired ? 2.6f : 2.f,
                      fired ? Paper : ink,(fired ? .85f : .66f)*visible);
                priorGroup=group;
                previous=at;
            }
        }
    }
    // The discharged rack above only carries flashes. The live formation
    // owns the same airframes while they turn toward their next station.
    if(fired) return;
    for(int slot=0;slot<carriers;++slot) {
        if(!rack.alive(slot)) continue;
        const auto course=rack.carrierCourse(slot);
        const float charge=rack.sighted ? rack.progress() : 0.f;
        drawDroneCourse(rack.sector,rack.midboss,course,travel,charge,0.f,1.f,rack.carrierSize(),
                        !rack.hasFiredFromFormation() && !rack.sighted);
        const auto pose=course.sample(travel);
        const bool armoured=rack.armoured(slot);
        droneHullWear(pose,rack.carrierSize(),float(rack.carrierHp[slot])/rack.maxCarrierHp(),
                      armoured ? 0.f : rack.carrierFlash[slot],1.f);
        if(armoured) droneArmour(pose,rack.carrierSize(),1.f,rack.carrierFlash[slot]);
    }
    if(!rack.sighted || !(rack.guarded || rack.sector==1 || rack.sector==5)) return;
    const int middle=rack.lanes()/2;
    for(int lane:{0,middle-2,middle,middle+2,rack.lanes()-1}) {
        if(!rack.alive(rack.groupForPort(lane%rack.portsPerRow()))) continue;
        const auto ray=rack.path(lane);
        const bool centre=lane==middle;
        guideSweep(ray,{.01f,centre ? rack.passageTime() : rack.passageTime()*.36f},centre ? 6 : 3,
                   rack.width,rack.progress(),bulletInk(ray.kind,rack.sector),spread*(centre ? .85f : .48f),Paper);
    }
}

void Presentation::Impl::counterGuide(const Enemy& e,float width) {
    const auto& s=e.counter;
    if(!s.active()) return;
    const float charge=std::clamp(s.age/s.windup,0.f,1.f);
    const float glow=s.fired ? std::clamp(1.f-(s.age-s.windup)/SignatureCounter::tail,0.f,1.f) : .54f+.46f*charge;
    const int tint=signatureInk(s.kind),teeth=s.teeth();
    for(int bank=0;bank<2;++bank) {
        Vec2 previous{};
        for(int tooth=0;tooth<teeth;++tooth) {
            const auto path=s.path(bank*teeth+tooth);
            const Vec2 at=exposedSocket(path,width,s.height);
            const float after=s.age-s.windup-path.hold;
            if(tooth) {
                const float gap=std::hypot(at.x-previous.x,at.y-previous.y);
                if(gap<2.f) continue;
                if(gap<30.f) line(previous.x,previous.y,at.x,at.y,2.f,Muted,.73f*glow);
            }
            const float flash=after<0.f ? 0.f : 1.f-ease(after/.15f);
            weaponSocket(at,path.velocity,art::projectileInk(path.kind,s.kind),charge,flash,glow);
            previous=at;
        }
    }
    if(e.sequence.orderedPreviewCount()>s.beat) {
        // During recall only the station being cut off flashes. Keep the
        // next heading on the memorised cards until the authored reveal.
        const float size=std::lerp(21.f,9.f,charge);
        shape(art::Rim,s.lock.x,s.lock.y,size,size,tint,glow);
        return;
    }
    for(int bank:{0,1}) {
        for(int tooth:{0,teeth/2,teeth-1}) {
            const auto path=s.path(bank*teeth+tooth);
            if(!s.flowing && !s.fired)
                guideSweep(path,{path.hold,path.hold+path.curveTime},7,width,charge,tint,
                           glow*(tooth==teeth/2?.64f:.33f),Paper);
        }
    }
    if(s.temporary || e.partingScore.kind!=BossSignature::None) {
        // The parting bearings and short hop do not belong to the scored
        // instrument. Point to the reachable exit from the locked station.
        const float bearing=std::atan2(s.exit.y-s.lock.y,s.exit.x-s.lock.x);
        for(float edge:{-.60f,.60f})
            line(s.exit.x-9.f*std::cos(bearing+edge),s.exit.y-9.f*std::sin(bearing+edge),
                 s.exit.x,s.exit.y,2.f,Teal,glow);
        shape(art::Rim,s.exit.x,s.exit.y,18.f,18.f,Teal,.60f*glow);
    }
}

void Presentation::Impl::apertureGuide(const Enemy& e) {
    const auto& field=e.aperture;
    if(!field.active()) return;
    const bool recalling=e.sequence.kind==field.kind && field.beat<e.sequence.orderedPreviewCount();
    for(int edge=0;edge<4;++edge) {
        const int teeth=field.edgeCount(edge);
        if(!teeth) continue;
        if(field.flowing) {
            // The two open gun banks are mounted on the bezel. Every exposed
            // lip follows the real splay as it enters the field.
            Vec2 previous{};
            bool havePrevious=false;
            for(int tooth=0;tooth<teeth;++tooth) {
                const auto path=field.path(edge,tooth);
                const float relative=field.age-field.windup-path.hold;
                const float charge=ease(1.f+relative/.40f);
                if(relative>=.18f) { havePrevious=false; continue; }
                const float flash=relative<0.f ? 0.f : 1.f-relative/.18f;
                const float light=relative<0.f ? .38f+.48f*charge : flash;
                const auto at=exposedSocket(path,field.width,field.height);
                const int ink=art::projectileInk(path.kind,field.kind);
                if(havePrevious) {
                    const float gap=std::hypot(at.x-previous.x,at.y-previous.y);
                    if(gap<2.f) continue;
                    if(gap<25.f) line(previous.x,previous.y,at.x,at.y,2.f,Muted,.70f*light);
                }
                if(!field.fired || relative>=0.f)
                    weaponSocket(at,path.velocity,ink,charge,flash,light);
                previous=at; havePrevious=true;
            }
            continue;
        }
        const bool verticalBank=edge<2;
        const float sign=edge%2 ? -1.f : 1.f;
        const Vec2 inward{verticalBank ? sign : 0.f, verticalBank ? 0.f : sign};
        const Vec2 across{inward.y,-inward.x};
        const float launch=field.windup+field.releaseDelay(edge);
        const float charge=std::clamp(field.age/launch,0.f,1.f);
        const float travel=field.travelTime();
        const float progress=(field.age-launch)/travel;
        if(progress>=1.f) continue;
        const float light=(.44f+.48f*ease(charge))*(1.f-ease((progress-.65f)/.35f));
        const int strokes=verticalBank ? 12 : 10;
        for(int i=0;i<strokes;++i) {
            const int first=(teeth-1)*(4*i+1)/(4*strokes);
            const int last=(teeth-1)*(4*i+3)/(4*strokes);
            const auto ray=field.path(edge,first);
            if(!recalling && first!=last) {
                const float contact=ray.hold+travel;
                const Vec2 a=ray.pointAt(contact), b=field.path(edge,last).pointAt(contact);
                // Mark only the lip reached by the teeth. The primary attack
                // still owns the interior and may cross it.
                line(a.x,a.y,b.x,b.y,1.3f,Ice,.68f*light);
            }
            if(i%3!=1 || progress>=.14f) continue;
            const Vec2 mouth{
                std::clamp(ray.origin.x,4.f,field.width-4.f),
                std::clamp(ray.origin.y,4.f,field.height-4.f)};
            const float reach=5.f+6.f*charge;
            const float x=mouth.x+inward.x*reach,y=mouth.y+inward.y*reach;
            for(float side:{-1.f,1.f})
                line(x-inward.x*5.f+across.x*side*4.f,y-inward.y*5.f+across.y*side*4.f,
                     x,y,1.8f,Paper,light);
        }
    }
}

void Presentation::Impl::curtainGuide(float x,float halfWidth,int rows,float width,int pigment,float u) {
    const float strength=.46f+.51f*ease(u);
    curtainContacts(x,halfWidth,rows,width,pigment,u,1.f);
    if(halfWidth<=0.f) return;
    const float gap=std::max(8.f,halfWidth);
    for (int side:{-1,1}) {
        const float mark=x+side*gap;
        if (mark<=0.f || mark>=width) continue;
        // The two illuminated rails mark the exact opening for every curtain row.
        rect(mark-1,5,2,28,Teal,strength);
        for(int i=0;i<4;++i) {
            const float y=45+i*19.f;
            line(mark,y,mark,y+8,1.45f,Teal,strength*(1.f-i*.17f));
        }
        const float tip=mark-side*11;
        line(mark,40,tip,46,2.1f,Paper,strength);
        line(tip,46,mark,52,2.1f,Paper,strength);
        for (int row=0;row<rows;++row)
            line(mark,8+row*6,mark+side*35,8+row*6,1.8f,pigment,strength);
        for(int i=0;i<3;++i) {
            const float xx=mark+side*(8+i*9);
            line(xx,19,xx+side*5,13,1.5f,pigment,strength*.8f);
        }
    }
}

void Presentation::Impl::warning(const Enemy& e,float width,int sector) {
    apertureGuide(e);
    batteryGuide(e.releasedBattery,e.age-e.batteryFiredAt);
    batteryGuide(e.battery);
    counterGuide(e,width);
    if (e.sequence.kind!=BossSignature::None && e.nextBeat>0 && e.nextBeat<e.sequence.beats) {
        const float progress=e.sequence.beatProgress(e.nextBeat,e.sequenceAge);
        fieldCurtainGuide(e.sequence.fieldCurtain(sector,e.nextBeat),progress,-1.f,
                          e.nextBeat>=e.sequence.orderedPreviewCount(),e.sequence.kind);
        if(e.nextBeat>=e.sequence.orderedPreviewCount()) {
            if(!sealWorkshop::used(e.sequence) || e.sequenceAge-e.sequence.delay(e.nextBeat-1)>=.56f)
                signatureGuide(e.sequence,e.nextBeat,progress,&e.instruments);
        }
        crossfireGuide(signatureCrossfire(e.sequence,sector,e.nextBeat),progress,width,-1.f,
                       e.nextBeat>=e.sequence.orderedPreviewCount());
        beatLights(e.pos,e.sequence,e.nextBeat,progress);
    }
    const auto& tell=e.tell;
    if(tell.pattern==AttackPattern::None) return;
    if(tell.press.bar) { pressGuide(tell.press,e.pos,tell.progress,tell.duration); return; }
    if(tell.optics.active()) {
        opticalGuide(tell,tell.progress,-1.f,e.instrumentSet(tell.instrumentId));
        return;
    }
    if(tell.signature.orderedPreviewCount()) {
        fieldCurtainGuide(tell.curtain,tell.progress,-1.f,false,tell.signature.kind);
        crossfireGuide(tell.crossfire,tell.progress,width,-1.f,false);
        const auto card=orderExposure(tell.progress);
        if(card.beat>=0) orderCard(tell.signature,card.beat,card.progress,e.instrumentSet(tell.instrumentId));
        beatLights(e.pos,tell.signature,card.beat<0 ? tell.signature.beats : card.beat,card.progress,true);
        return;
    }
    fieldCurtainGuide(tell.curtain,tell.progress,-1.f,true,tell.signature.kind);
    crossfireGuide(tell.crossfire,tell.progress,width);
    if(tell.pattern==AttackPattern::Signature) {
        signatureGuide(tell.signature,0,tell.progress,e.instrumentSet(tell.instrumentId));
        beatLights(e.pos,tell.signature,0,tell.progress);
        return;
    }
    const float u=std::clamp(tell.progress,0.f,1.f);
    const float glow=ease(u)*.90f;
    const float x=e.pos.x,y=e.pos.y;
    const bool boss=e.kind==EnemyKind::Boss || e.kind==EnemyKind::Midboss;
    const bool warden=e.kind==EnemyKind::Warden;
    const int pigment=e.relayId?art::relayRoundInk(tell.kind,e.relayId):bulletInk(tell.kind,sector);
    if(tell.pattern==AttackPattern::Curtain) {
        curtainGuide(tell.gateX,tell.gateHalfWidth,tell.curtainRows,width,pigment,u);
    } else {
        const auto rays=[&](const VolleyRays& bank,bool echoBank,float inner) {
            if (bank.count==0) return;
            const float near=inner+3*(1-u);
            const float far=inner+5+(boss?.12f*bank.speed:warden?19.f:9.f)*u;
            const int tint=e.relayId?art::relayRoundInk(bank.kind,e.relayId):bulletInk(bank.kind,sector);
            if(tell.patrol.pairedLance) {
                // Sample both banks at the same flight time. A thin edge
                // shows the actual figure, including the turn. Only the
                // two end rays run all the way back to the emitting ports.
                const float sample=.105f+.092f*ease(u);
                Vec2 previous{};
                for(int i=0;i<bank.count;++i) {
                    const auto path=tell.rayPath(e.pos,echoBank,i);
                    const auto tip=path.pointAt(sample);
                    if(i) {
                        line(previous.x,previous.y,tip.x,tip.y,2.6f,Ink,.72f*glow);
                        line(previous.x,previous.y,tip.x,tip.y,1.15f,tint,.82f*glow);
                    }
                    if(!i || i==bank.count-1) pathLine(path,0.f,sample,1.f,tint,.62f*glow);
                    pathLine(path,sample-.020f,sample,1.55f,tint,glow);
                    previous=tip;
                }
                return;
            }
            for(int ray=0;ray<bank.count;++ray) {
                const auto path=tell.rayPath(e.pos,echoBank,ray);
                const float launch=path.hold;
                // Keep each fan attached to the actual rail, including
                // the two separate banks on the armoured escort.
                if(tell.patrol.district && tell.pattern==AttackPattern::Fan && (!ray || ray==bank.count-1))
                    pathLine(path,launch,launch+near/bank.speed,1.f,tint,.62f*glow);
                pathLine(path,launch+near/bank.speed,launch+far/bank.speed,1.2f,tint,glow);
            }
        };
        rays(tell.primary(),false,tell.mountSector?12.f:boss?43.f:warden?25.f:13.f);
        rays(tell.echo,true,tell.mountSector?12.f:boss?28.f:warden?25.f:20.f);
        if(boss) normalGuides(tell,width,u,sector);
    }
    if(tell.patrol.district) {
        patrolLights(e.pos,tell.patrolLamps(),e.relayId,sector,ease(u),0.f);
    } else if(!boss && !warden && tell.pattern!=AttackPattern::Curtain) {
        shape(art::Halo,x,y,15+20*u,15+20*u,pigment,glow*.76f);
        shape(art::Needle,x,y,6+14*u,1.7f,pigment,glow);
    }
}
void Presentation::Impl::projectShipEffects(std::size_t first,Vec2 centre,float altitude) {
    for(auto i=first;i<quads.size();++i) {
        auto& q=quads[i];
        const Vec2 p{(q.x-originX)/zoom,(q.y-originY)/zoom};
        const float cs=std::cos(q.rotation),sn=std::sin(q.rotation);
        // Use the same rolled deck plane as the airframe, including each
        // nozzle's height. Projecting the long axis keeps a jet attached
        // through a steep chase angle without tilting the whole sprite batch.
        const auto project=[&](Vec2 point,Vec2& result) {
            const float dx=point.x-centre.x,dy=point.y-centre.y;
            const float localX=dx*std::cos(bank)+dy*std::sin(bank);
            float scale{};
            return camera.project(point,altitude+localX*std::sin(bank)*.65f,result,scale);
        };
        Vec2 sc,ex,ey;
        if(!project(p,sc) || !project({p.x+cs,p.y+sn},ex) || !project({p.x-sn,p.y+cs},ey)) {
            q.color[3]=0; continue;
        }
        ex={ex.x-sc.x,ex.y-sc.y}; ey={ey.x-sc.x,ey.y-sc.y};
        float sx=std::hypot(ex.x,ex.y),sy=std::hypot(ey.x,ey.y);
        const float area=std::abs(ex.x*ey.y-ex.y*ey.x);
        if((q.source.right-q.source.left)*q.scaleX >= (q.source.bottom-q.source.top)*q.scaleY) {
            q.rotation=std::atan2(ex.y,ex.x);
            sy=area/std::max(.0001f,sx);
        } else {
            q.rotation=std::atan2(-ey.x,ey.y);
            sx=area/std::max(.0001f,sy);
        }
        q.x=sc.x; q.y=sc.y; q.scaleX*=sx/zoom; q.scaleY*=sy/zoom;
    }
}

void Presentation::Impl::drawAirframe(const Game& game,float alpha,float squeeze,int nozzle) {
    const auto& frame=camera.frame;
    const float w=static_cast<float>(context->window->GetWidth()),h=static_cast<float>(context->window->GetHeight());
    const auto heat=color(nozzle,1);
    std::array<float,36> values{
        frame.x*2/w-1,1-frame.y*2/h,frame.width*2/w,-frame.height*2/h,
        game.player.pos.x-game.fieldWidth*.5f,FieldHeight*.5f-game.player.pos.y,std::cos(bank),std::sin(bank),
        squeeze,game.bossIntro.thrust(),alpha,40.f,
        float(heat.x),float(heat.y),float(heat.z),0
    };
    camera.pack(values.data()+16);
    resources->UpdateUserConstantBuffer(airframeConstants,values.data(),sizeof(values));
    auto& queue=context->renderer->GetDrawQueue();
    auto& metal=queue.AllocMaterial();
    metal.SetPipeline(airframePipeline.get()); metal.SetTexture(artwork(shipFor(game.pilot)).texture);
    metal.SetSampler(Tsukino::GraphicsCommon::SamplerType::LinearClamp);
    Tsukino::Renderer::DrawCommand cmd{};
    cmd.pass=Tsukino::Renderer::RenderPass::Overlay;
    cmd.sortOrder=layer++; cmd.transform=Tsukino::Core::Math::matrix::identity();
    cmd.mesh=&airframeMeshes[static_cast<std::size_t>(game.pilot)]; cmd.material=&metal; cmd.userConstantBuffer=airframeConstants;
    cmd.hasClipRect=true; cmd.clipRect=clipRect(frame); queue.Push(cmd);
}

void Presentation::Impl::shieldClock(Vec2 centre,float radius,float remaining,float opacity) {
    // Two banks of three arcs stay visible on either edge of the field.
    // Each bank empties towards the tail over the last 0.9 seconds.
    if(remaining<=0.f || opacity<=0.f) return;
    const float scale=radius/27.f;
    for(int side:{-1,1}) {
        const float base=side>0 ? 0.f : Pi;
        for(int i=0;i<3;++i) {
            const float fraction=ContactReview::segment(remaining,i);
            const float start=base+side*(1.02f-.72f*i);
            const float span=-side*.60f;
            arc(centre.x,centre.y,radius,radius,start,span,3.1f*scale,Ink,.79f*opacity);
            if(fraction>0.f) {
                const float light=remaining<=.30f ? 1.f : .83f;
                arc(centre.x,centre.y,radius,radius,start,span*fraction,1.82f*scale,ArcBlue,light*opacity);
            }
        }
    }
}

void Presentation::Impl::interceptor(const Game& g) {
    const auto& player=g.player;
    if(player.lives<=0) return;
    const auto pos=player.pos;
    const auto deck=interceptorProfile(g.pilot);
    const bool spatial=camera.blend>0 && airframeMeshes[static_cast<std::size_t>(g.pilot)].gpu &&
                       airframeConstants.IsValid() && artwork(shipFor(g.pilot)).texture.IsValid();
    auto marks=quads.size();
    const float t=g.elapsed+cinematicRainTime, step=t-lastFlyTime;
    const bool reset=lastFlyTime<0 || step<0 || step>InterceptorWake::Lifetime || g.fieldWidth!=lastFieldWidth;
    if(reset) {
        bank=0;
        exhaustDrift={};
    } else if(step>0) {
        const float distance=step*PlayerCruiseSpeed;
        const float dx=std::clamp((pos.x-lastFlyPosition.x)/distance,-1.f,1.f);
        const float dy=std::clamp((pos.y-lastFlyPosition.y)/distance,-1.f,1.f);
        const float response=1.f-std::exp(-step*16.f);
        exhaustDrift.x+=(dx-exhaustDrift.x)*response;
        exhaustDrift.y+=(dy-exhaustDrift.y)*response;
        bank=.31f*exhaustDrift.x;
    }
    lastFlyPosition=pos; lastFlyTime=t; lastFieldWidth=g.fieldWidth;
    const float cs=std::cos(bank),sn=std::sin(bank);
    const auto port=[&](float x,float y){return Vec2{pos.x+x*cs-y*sn,pos.y+x*sn+y*cs};};
    // The fighter starts a protected window as the camera levels. Let its
    // shield and hull pulse reach the same phase before that first live tick.
    const float arming=g.bossIntro.active()
        ? ease((g.bossIntro.progress()-.45f)/.24f)*ease((.60f-camera.blend)/.48f) : 0.f;
    const float shield=std::max(arming,ease(player.invulnerable/.18f));
    const float alpha=std::lerp(1.f,.64f+.36f*wave(t*17),shield);
    const float burn=.68f+.19f*wave(t*40.f)+.13f*wave(t*57.f);
    const float power=player.focused?.64f:1.f;
    const float boost=std::max(g.bossIntro.thrust(),g.transitThrust());
    const int nozzle=g.pilot==Pilot::Nagi?ArcBlue:static_cast<int>(pilotInfo(g.pilot).accent);
    const float thrust=std::min(1.f,std::hypot(exhaustDrift.x,exhaustDrift.y));
    wakeHistory.follow(pos,bank,t,reset);
    const float squeeze=deck.squeeze(bank);
    const float topDown=1.f-ease(camera.blend/.36f);
    if(topDown>0.f) {
        // Keep the silhouette intact against bright roofs and the pilot's
        // own muzzle bloom. This falls behind both the craft and live fire.
        shape(art::Halo,pos.x,pos.y,80.f,78.f,Ink,.85f*topDown);
        const float gain=topDown*alpha*power*(.55f+.36f*thrust+.32f*boost);
        exhaustWake(g.pilot,nozzle,gain,InterceptorWake::Lifetime*power);
    }
    for(int side:{-1,1}) {
        const float spread=deck.spacing*squeeze*side;
        const float plume=(17.f+9.f*burn+11.f*thrust+13.f*boost)*power;
        const auto outlet=port(spread,deck.aft);
        const auto bend=port(spread,deck.aft+2.f+plume*.65f);
        const Vec2 tip{bend.x-24*exhaustDrift.x,bend.y+plume*(.66f-.55f*exhaustDrift.y)};
        line(outlet.x,outlet.y,bend.x,bend.y,2.8f,nozzle,.44f*alpha*thrust*(1.f-topDown));
        line(bend.x,bend.y,tip.x,tip.y,1.3f,nozzle,.33f*alpha*thrust*(1.f-topDown));
        const auto diffusion=port(spread,deck.aft+plume*.37f);
        const auto flame=port(spread,deck.aft-1.f+plume*.40f);
        const auto core=port(spread,deck.aft+1.f);
        shape(art::Halo,diffusion.x,diffusion.y,13.f+3.f*boost,plume*1.55f,g.pilot==Pilot::Nagi?0x188db8:nozzle,(.43f+.12f*boost)*alpha,bank);
        shape(art::Needle,flame.x,flame.y,5.0f,plume,nozzle,.82f*alpha,bank);
        shape(art::Needle,core.x,core.y,2.6f,10.f,0xedfffb,.98f*alpha,bank);
    }
    fighter(g.pilot,pos.x+2,pos.y+4,1.f,.43f*alpha*(spatial?1.f-camera.blend:1.f),bank,squeeze,Ink);
    if(spatial) {
        projectShipEffects(marks,pos,40.f);
        flush(&camera.frame);
        drawAirframe(g,alpha,squeeze,nozzle);
        marks=quads.size();
    } else {
        fighter(g.pilot,pos.x,pos.y,1.f,alpha,bank,squeeze);
    }
    if((player.wingsReady || wingFlare>0.f) && player.deathbombTime<=0.f && !spatial) {
        // Attach the paired rails to the banking wings. The focus ring,
        // collision core and emergency bomb clock stay unobstructed.
        const float ready=player.wingsReady?ease(player.chainTime/.29f):0.f;
        const float flare=wingFlare/.18f;
        const float charge=std::max(ready,flare);
        for(float side:{-1.f,1.f}) {
            const float spread=side*(14.f+3.f*charge)*squeeze;
            const auto socket=port(spread,-3.f),knee=port(spread+side*6.f,4.f);
            const auto end=port(spread+side*7.f,10.f);
            const auto root=port(side*deck.wingX*squeeze,deck.wingY);
            const float pulse=.75f+.25f*wave(t*16.f);
            shape(art::Halo,knee.x,knee.y,19,27,nozzle,(charge*.45f+pulse*.25f*ready)*g.settings.glow(),bank);
            line(root.x,root.y,socket.x,socket.y,3.2f,Ink,charge);
            line(root.x,root.y,socket.x,socket.y,1.6f,nozzle,charge*.85f);
            line(socket.x,socket.y,knee.x,knee.y,3.8f,Ink,charge);
            line(knee.x,knee.y,end.x,end.y,3.8f,Ink,charge);
            line(socket.x,socket.y,knee.x,knee.y,2.f,Paper,pulse*charge);
            line(knee.x,knee.y,end.x,end.y,2.2f,nozzle,charge);
            if(flare>0.f) {
                const auto flash=port(spread,-6.f-8.f*flare);
                shape(art::Jet,flash.x,flash.y,5.f+6.f*flare,31.f*flare,nozzle,flare,bank);
                shape(art::Needle,flash.x,flash.y,3.f,23.f*flare,Paper,flare,bank);
            }
        }
    }
    if (player.firing && gunFlare>0) {
        const float f=gunFlare/.095f;
        for(int side:{-1,1}) {
            const auto cannon=port(side*(player.focused?4.4f:7.6f),-11.f);
            shape(art::Halo,cannon.x,cannon.y,9,13,nozzle,.46f*f,bank);
            shape(art::Needle,cannon.x,cannon.y-2,1.8f,10.f*f,Paper,.85f*f,bank);
        }
    }
    if(g.bossIntro.active()) {
        // Keep the shot's arming transition aligned with the first live frame.
        shieldClock(pos,27.f,1.f,arming);
    } else if(g.finale<=0.f && g.departure<=0.f && g.arrival<=0.f && camera.blend<=0.f) {
        shieldClock(pos,27.f,player.invulnerable,1.f);
    }
    if(!spatial && camera.blend<=0.f && !g.bossIntro.active() && g.finale<=0.f &&
       g.departure<=0.f && g.arrival<=0.f && player.deathbombTime<=0.f) {
        // Cruise lights follow the banking hull. Leave the centre free of
        // indicators until focus (or the always-on core) is requested.
        if(!player.focused) {
            for(float side:{-1.f,1.f}) {
                const Vec2 nose=port(4.7f*side,-14.4f), flank=port(11.5f*side*squeeze,-4.f);
                const Vec2 fin=port(13.5f*side*squeeze,1.4f);
                line(nose.x,nose.y,flank.x,flank.y,4.3f,Ink,.9f);
                line(flank.x,flank.y,fin.x,fin.y,4.3f,Ink,.86f);
                line(nose.x,nose.y,flank.x,flank.y,2.65f,Teal,.98f);
                line(flank.x,flank.y,fin.x,fin.y,2.25f,Paper,.94f);
            }
        } else {
            // The outside of this ring is the graze circle. The white core
            // and enemy rounds are still drawn on top of every instrument.
            grazeLens(pos);
            const auto step=player.grazeStep();
            const float rail=PlayerGrazeRadius+3.2f;
            // Keep both ends inside the playfield at the 11-unit side
            // limits. Cross-fade to the underside near the top, preserving
            // the left-to-right reading order in either position.
            const float turn=.87f*(ease((35.f-pos.x)/24.f)-ease((35.f-g.fieldWidth+pos.x)/24.f));
            const float above=ease((pos.y-24.f)/11.f);
            const auto dial=[&](float direction,float strength) {
                if(strength<=0.f) return;
                const float bearing=(-Pi*.5f+turn)*direction;
                if(player.wingsReady) {
                    // The two bars drain from their outer edges as the chain expires.
                    const float part=std::clamp(player.chainTime/GrazeWindow,0.f,1.f);
                    for(float side:{-1.f,1.f}) {
                        const float start=bearing+side*.083f;
                        arc(pos.x,pos.y,rail,rail,start,side*1.20f,4.2f,Ink,.93f*strength);
                        arc(pos.x,pos.y,rail,rail,start,side*1.20f*part,2.6f,0xabfff4,strength);
                    }
                } else {
                    // One mark per close pass until the next milestone.
                    const float stride=2.12f/step.total;
                    for(int i=0;i<step.total;++i) {
                        const float a=bearing+direction*((i+.5f)*stride-1.06f);
                        const float x=pos.x+rail*std::cos(a), y=pos.y+rail*std::sin(a);
                        const bool lit=i<step.filled;
                        const float w=rail*stride;
                        const auto dash=step.total>4?art::Needle:art::WingMark;
                        shape(dash,x,y,w+2.1f,6.5f,Ink,.93f*strength,a+Pi*.5f);
                        shape(dash,x,y,w-.8f,lit?4.2f:2.6f,lit?Paper:Ice,(lit?1.f:.49f)*strength,a+Pi*.5f);
                    }
                }
            };
            dial(1.f,above);
            dial(-1.f,1.f-above);
        }
    }
    if(spatial) projectShipEffects(marks,pos,40.f);
    else projectActor(marks,pos,40.f);
}

bool Presentation::Impl::atmosphere(const Game& g,Art background,const FlightRect& bounds) {
    const auto img=artwork(background);
    if(!rainPipeline || !rainQuad || !rainConstants.IsValid() || !img.texture.IsValid()) return false;
    const float sw=static_cast<float>(context->window->GetWidth()),sh=static_cast<float>(context->window->GetHeight());
    const float aspect=static_cast<float>(img.area.right)/img.area.bottom, target=g.fieldWidth/FieldHeight;
    const float cropX=std::min(1.f,target/aspect)*.94f,cropY=std::min(1.f,aspect/target)*.94f;
    const auto* bomb=g.bombsInFlight.empty()?nullptr:&g.bombsInFlight.back();
    constexpr std::array<float,ExtraSector> scrollSpeed{.115f,.153f,.13f,.084f,.057f,.174f};
    constexpr std::array<float,ExtraSector> lightPalette{1,2,3,2,4,3};
    const int district=std::clamp(g.sector,1,ExtraSector)-1;
    const auto& location=scenery[district];
    // Fast confirmation and raw-art builds can bypass all warm-up.
    // Finish the remaining sections before submitting the first city.
    while(prepareStreetSection(district)) {}
    const auto floor=artwork(location.floor).texture;
    const auto horizon=artwork(location.horizon).texture;
    const auto sky=horizon.IsValid()?horizon:artwork(DistantSkyline).texture;
    const float transit=(g.sceneryTime()+cinematicRainTime)*scrollSpeed[district]
        +.10f*(1.f-std::exp(-2.f*g.sectorTime));
    std::array<float,RainConstants> values{
        bounds.x*2/sw-1,1-bounds.y*2/sh,bounds.width*2/sw,-bounds.height*2/sh,
        g.elapsed+cinematicRainTime,lightPalette[district],std::clamp(alarm/.42f,0.f,1.f),bomb?1.f:0.f,
        bomb?bomb->origin.x/g.fieldWidth:0.f,bomb?bomb->origin.y/FieldHeight:0.f,g.sector==FinalSector?1.f:0.f,
        transit,
        cropX,cropY,target,std::clamp(g.player.pos.x/g.fieldWidth-.5f,-.5f,.5f)
    };
    if (bomb) {
        const auto ink=color(pilotInfo(bomb->pilot).accent,1);
        const float glow=g.settings.glow();
        values[36]=ink.x*glow; values[37]=ink.y*glow; values[38]=ink.z*glow;
        values[39]=std::max(0.f,1.f-bomb->age/.20f);
        values[47]=BombGuardRadius/FieldHeight; // w of the first strike's width/radius/intensity vector
        for(int i=0;i<bomb->count;++i) {
            const auto& strike=bomb->strikes[i];
            const float age=bomb->age-strike.delay;
            if(age<0.f || age>=BombAfterglow) continue;
            float* mark=&values[40+i*8];
            mark[0]=strike.from.x/FieldHeight; mark[1]=strike.from.y/FieldHeight;
            mark[2]=strike.to.x/FieldHeight; mark[3]=strike.to.y/FieldHeight;
            mark[4]=strike.trailRadius/FieldHeight; mark[5]=strike.radius/FieldHeight;
            mark[6]=1.f-age/BombAfterglow;
        }
    }
    const bool atYard = g.sectorTime >= g.interceptionTime()-YardApproachSeconds;
    Tsukino::Renderer::TextureHandle runningLine{};
    const double travel=g.express.entered()
        ? ExpressRun::travelBeyondApproach(g.sectorTime,g.interceptionTime(),YardApproachSeconds)
        : g.bossIntro.flightDistance();
    const double cameraZ=district==0 ? oldQuarterRailCameraZ(g) : yardCameraTravel(g.sectorTime,g.interceptionTime())+travel;
    // The approach lies in the first yard tile. Once well behind the camera, the turnout must
    // not return with the repeating buildings, even if a radio conversation is left open.
    if (g.training.testing()) {
        float* deck=values.data()+RainRailOffset;
        const auto accent=color(pilotInfo(g.pilot).accent,1.f);
        deck[0]=g.testFlight.centre(g.fieldWidth)/g.fieldWidth;
        deck[1]=g.testFlight.charge();
        deck[2]=-1.f; // Test deck in place of rail steel.
        deck[3]=1.f-ease(g.testFlight.fade(FieldHeight));
        deck[4]=accent.x*g.settings.glow();
        deck[5]=accent.y*g.settings.glow();
        deck[6]=accent.z*g.settings.glow();
        deck[7]=g.player.pos.y/FieldHeight;
    } else if (district==0 && cameraZ<1500.) {
        runningLine=artwork(EscortTrack).texture;
        if (runningLine.IsValid()) {
            float* rail=values.data()+RainRailOffset;
            rail[0]=static_cast<float>(cameraZ); rail[1]=oldQuarterRail::CentreX;
            rail[2]=oldQuarterRail::DeckWidth; rail[3]=oldQuarterRail::TileLength;
            rail[4]=oldQuarterRail::TileOriginZ; rail[5]=oldQuarterRail::StartZ;
            rail[6]=oldQuarterRail::Radius; rail[7]=oldQuarterRail::TurnAngle;
        }
    }
    if(g.finale>0.f) {
        const auto glow=color(bossFor(g.sector).accent,1.f);
        float* light=values.data()+RainWreckOffset;
        light[0]=g.wreck.x/g.fieldWidth; light[1]=g.wreck.y/FieldHeight;
        light[2]=BossFinale-g.finale-BossCoreBurstTime; light[3]=1.f;
        light[4]=glow.x; light[5]=glow.y; light[6]=glow.z;
    } else if(g.phaseBreak>0.f && !g.bossIntro.active()) {
        for(const auto& e:effects) if(e.type==EventKind::BossPhase && e.age<.36f) {
            const auto glow=color(phaseInk(e.target,district+1),1.f);
            float* light=values.data()+RainWreckOffset;
            light[0]=e.position.x/g.fieldWidth; light[1]=e.position.y/FieldHeight;
            light[2]=e.age; light[3]=2.f;
            light[4]=glow.x; light[5]=glow.y; light[6]=glow.z;
            light[7]=WaveSpeed/FieldHeight;
            break;
        }
    }
    if (g.settings.glow()<1.f) {
        // No wide reflected pulse in the low-glare mode. Geometry, telegraphs
        // and collision feedback are drawn in later passes.
        if (g.settings.get(Setting::Glow)==0) values[RainWreckOffset+3]=0.f;
        else for (int i=4;i<=6;++i) values[RainWreckOffset+i]*=g.settings.glow();
    }
    if (atYard) {
        camera.pack(values.data()+16);
        values[32]=static_cast<float>(g.sector);
        values[33]=yardTravelPhase(cameraZ);
        values[18]+=values[33]; // Mesh and pavement share the camera's position within the repeating street.
        values[34]=sky.IsValid()?1.f:0.f;
        values[35]=bounds.width/bounds.height;
        // No bombs are cast during radio calls. Reuse their light slots for
        // the two engine wakes, in the exact frame used by FlightCamera::project.
        if (camera.blend>0.f && !bomb) {
            const auto engineLight=[&](int index,Vec2 position,float height,float beam,int ink,float strength) {
                const auto tint=color(ink,1.f);
                float* light=values.data()+index*4;
                light[0]=position.x-g.fieldWidth*.5f;
                light[1]=FieldHeight*.5f-position.y+values[33];
                light[2]=height*camera.blend; light[3]=beam;
                light[4]=tint.x; light[5]=tint.y; light[6]=tint.z;
                light[7]=strength*g.settings.glow();
            };
            const auto deck=interceptorProfile(g.pilot);
            engineLight(10,{g.player.pos.x-deck.aft*std::sin(bank),g.player.pos.y+deck.aft*std::cos(bank)},
                        40.f,deck.spacing*deck.squeeze(bank)*std::cos(bank),
                        pilotInfo(g.pilot).accent,.52f+.48f*g.bossIntro.thrust());
            for (const auto& enemy:g.enemies) {
                if (enemy.kind!=EnemyKind::Boss && enemy.kind!=EnemyKind::Midboss) continue;
                const bool mid=enemy.kind==EnemyKind::Midboss;
                engineLight(12,enemy.pos,77.f,mid?10.f:23.f,mid?midbossFor(g.sector).accent:bossFor(g.sector).accent,
                            .66f*g.bossIntro.bossVisibility());
                break;
            }
        }
    }
    const float delta=std::clamp(g.elapsed-meterTime,0.f,.1f);
    meterTime=g.elapsed;
    if(g.screen==Screen::Playing || g.screen==Screen::Paused) {
        const auto sources=streetLight.emitters(g.bullets,g.fieldWidth,delta);
        // The two wreck registers are otherwise empty during combat.
        // Negative mode reserves the last four values for the light meter.
        float* meter=values.data()+RainWreckOffset;
        if(meter[3]==0.f && camera.blend<=0.f && g.finale<=0.f && !g.training.testing()) {
            meter[0]=g.player.pos.x/g.fieldWidth;
            meter[1]=g.player.pos.y/FieldHeight;
            meter[3]=-1.f;
            std::copy(streetLight.exposure.begin(),streetLight.exposure.end(),meter+4);
            // Without an active bomb the empty strike slots can hold the
            // two leading gun lights and the last glint of a close pass.
            if(!bomb && g.settings.get(Setting::Glow)>0) {
                int count=0;
                const auto lamp=[&](Vec2 at,int tint,float age,float radius,float strength) {
                    const auto light=color(tint,1.f);
                    float* dst=values.data()+40+8*count++;
                    dst[0]=at.x/g.fieldWidth; dst[1]=at.y/FieldHeight;
                    dst[2]=age; dst[3]=radius/FieldHeight;
                    dst[4]=light.x; dst[5]=light.y; dst[6]=light.z;
                    dst[7]=strength*g.settings.glow();
                };
                for(auto* shot:sources) if(shot) {
                    const auto tile=art::projectileTile(shot->kind,shot->signature,shot->relayId,false,g.sector);
                    lamp(shot->pastPosition(shot->flight),art::projectileTileInk(tile),
                         shot->flight/.21f,shot->guardianRound ? 108.f : 67.f,1.f);
                }
                for(auto e=effects.rbegin();e!=effects.rend();++e) if(e->type==EventKind::Graze) {
                    lamp(e->position,e->relayId?art::relayTrim(e->relayId):Gold,e->age/e->duration,53.f,.72f);
                    break;
                }
                meter[2]=float(count);
            }
        }
    }
    resources->UpdateUserConstantBuffer(rainConstants,values.data(),sizeof(values));
    auto& queue=context->renderer->GetDrawQueue();
    auto& material=queue.AllocMaterial();
    material.SetPipeline(rainPipeline.get());
    material.SetTexture(img.texture);
    if(runningLine.IsValid()) material.SetTexture(Tsukino::Renderer::MaterialTextureSlot::AO,runningLine);
    material.SetTexture(Tsukino::Renderer::MaterialTextureSlot::MetallicRoughness,floor.IsValid()?floor:img.texture);
    material.SetTexture(Tsukino::Renderer::MaterialTextureSlot::Emissive,
                        sky.IsValid()?sky:img.texture);
    material.SetSampler(Tsukino::GraphicsCommon::SamplerType::LinearClamp);
    Tsukino::Renderer::DrawCommand cmd{};
    cmd.pass=Tsukino::Renderer::RenderPass::Overlay;
    cmd.sortOrder=layer++;
    cmd.transform=Tsukino::Core::Math::matrix::identity();
    cmd.material=&material; cmd.mesh=rainQuad;
    cmd.hasClipRect=true;
    cmd.clipRect=clipRect(bounds);
    cmd.userConstantBuffer=rainConstants;
    queue.Push(cmd);
    if (atYard && facadePipeline && facadeDepthPipeline && facadeConstants.IsValid()) {
        std::array<Tsukino::Renderer::MeshBuffer*,YardSections> visible{};
        int count=0;
        for(auto& section:facades[district]) {
            if(section.mesh.gpu && section.extent.visible(values[33],camera.blend))
                visible[count++]=&section.mesh;
        }
        const auto drawSections=[&](auto& finish) {
            cmd.material=&finish;
            for(int i=0;i<count;++i) {
                cmd.sortOrder=layer++;
                cmd.mesh=visible[i];
                queue.Push(cmd);
            }
        };
        const auto accent=color(districts[district].accent,1.f);
        values[9]=YardPeriod;
        values[12]=float(accent.x); values[13]=float(accent.y); values[14]=float(accent.z);
        const auto facadeSheet=artwork(FacadeSheet);
        const bool painted=facadeSheet.texture.IsValid() && facadeSheet.area.bottom>0;
        const auto roofs=artwork(RoofSheet).texture;
        const auto pavement=artwork(YardPavement).texture;
        values[34]=painted?(roofs.IsValid()?2.f:1.f):0.f;
        values[35]=painted?static_cast<float>(facadeSheet.area.right)/facadeSheet.area.bottom:1.f;
        // Use the same lots and the same view for both passes. The reflected
        // city is always behind the pavement, so the real depth pass can
        // overwrite it without clearing the reverse-Z buffer between them.
        const auto drawStreet=[&](Tsukino::Renderer::BufferHandle constants, bool reflection) {
            values[7]=reflection ? -1.f : 0.f;
            resources->UpdateUserConstantBuffer(constants,values.data(),sizeof(float)*StreetConstants);
            auto& silhouette=queue.AllocMaterial();
            silhouette.SetPipeline(facadeDepthPipeline.get());
            cmd.userConstantBuffer=constants;
            drawSections(silhouette);
            auto& surfaces=queue.AllocMaterial();
            surfaces.SetPipeline(facadePipeline.get());
            surfaces.SetTexture(painted?facadeSheet.texture:img.texture);
            // The custom street pipeline reserves its fifth sample for the roof atlas.
            surfaces.SetTexture(Tsukino::Renderer::MaterialTextureSlot::AO,roofs.IsValid()?roofs:img.texture);
            surfaces.SetTexture(Tsukino::Renderer::MaterialTextureSlot::MetallicRoughness,
                                floor.IsValid()?floor:img.texture);
            surfaces.SetTexture(Tsukino::Renderer::MaterialTextureSlot::Emissive,
                                pavement.IsValid()?pavement:img.texture);
            surfaces.SetSampler(Tsukino::GraphicsCommon::SamplerType::LinearClamp);
            drawSections(surfaces);
        };
        if (camera.blend>.16f && reflectionConstants.IsValid()) drawStreet(reflectionConstants,true);
        drawStreet(facadeConstants,false);
    }
    return true;
}

void Presentation::Impl::flightSpray(const Game& game) {
    const float boost=game.bossIntro.thrust();
    const float wake=boost*std::lerp(.30f*ease((boost-.48f)/.45f),1.f,camera.blend);
    if (wake<=0.f) return;
    constexpr float span=1073.f;
    const float travel=static_cast<float>(std::fmod(game.bossIntro.flightDistance(),double(span)));
    const float rainTime=game.elapsed+cinematicRainTime;
    // A short exposure of suspended rain along our direction of travel.
    // The drops are fixed in the same horizontal coordinate system as the
    // piers, so their apparent speed naturally depends on their distance.
    for (int i=0;i<28;++i) {
        const float x=(i%2==0?-1.f:1.f)*(54.f+(i*47)%174);
        const float along=std::fmod(span+float((i*193)%1073)-travel,span);
        const float z=along-410.f;
        const float fall=std::fmod(rainTime*.71f+i*.173f,1.f);
        const float y=12.f+109.f*(1.f-fall);
        const Vec2 ground{game.fieldWidth*.5f+x,FieldHeight*.5f-z};
        Vec2 head,tail;
        float scale;
        if (!camera.project(ground,y,head,scale) ||
            !camera.project({ground.x,ground.y+boost*16.f},y+6.f,tail,scale)) continue;
        const float opacity=wake*ease(std::min(along,span-along)/82.f)*std::min(1.f,6.f*std::min(fall,1.f-fall));
        line((head.x-originX)/zoom,(head.y-originY)/zoom,
             (tail.x-originX)/zoom,(tail.y-originY)/zoom,.95f,Ice,.35f*opacity);
    }
}

void Presentation::Impl::projectActor(std::size_t first,Vec2 centre,float altitude) {
    if (camera.blend<=0) return;
    Vec2 screen{};
    float scale{};
    if (!camera.project(centre,altitude,screen,scale)) {
        quads.resize(first);
        return;
    }
    const float cx=originX+zoom*centre.x,cy=originY+zoom*centre.y;
    const float ratio=scale/zoom;
    for(auto i=first;i<quads.size();++i) {
        auto& q=quads[i];
        q.x=screen.x+(q.x-cx)*ratio;
        q.y=screen.y+(q.y-cy)*ratio;
        q.scaleX*=ratio; q.scaleY*=ratio;
    }
}

void Presentation::Impl::pilotBomb(const BombAttack& attack) {
    const int ink=pilotInfo(attack.pilot).accent;
    const auto origin=attack.origin;
    const auto boundary=[&](Vec2 centre,float radius,float opacity) {
        // Account for the atlas tile's inset and transparent margin.
        const float d=2.f*radius*(art::Cell-2)/(art::Cell*art::RimRadius);
        shape(art::Rim,centre.x,centre.y,d,d,ink,opacity);
    };
    if (attack.age<.20f) {
        const float u=attack.age/.20f, diameter=2.f*BombGuardRadius*ease(u);
        boundary(origin,BombGuardRadius,.52f*(1-u)*(1-u));
        shape(art::Ring,origin.x,origin.y,diameter,diameter,ink,.60f*(1-u));
        shape(art::Halo,origin.x,origin.y,45,45,Paper,.75f*(1-u)*(1-u));
    }
    for (int i=0;i<attack.count;++i) {
        const auto& strike=attack.strikes[i];
        const auto a=strike.from, b=strike.to;
        const float age=attack.age-strike.delay;
        if (age>=BombAfterglow) continue;
        const float dx=b.x-a.x, dy=b.y-a.y;
        const float length=std::max(1.f,std::hypot(dx,dy));
        const Vec2 normal{-dy/length,dx/length};
        const float u=std::clamp(age/BombAfterglow,0.f,1.f), fade=1.f-u;
        if (age>=0.f && age<attack.clearDuration() && strike.radius>0.f) {
            const float active=1.f-age/attack.clearDuration();
            boundary(b,strike.radius,.40f+.38f*active);
            if (length>1.f) line(a.x,a.y,b.x,b.y,2*strike.trailRadius,ink,.08f+.05f*active);
        }
        if (attack.pilot==Pilot::Nagi) {
            // The two hot cores share one bore. Its faint outer wall marks the cleared lane.
            const float bore=2.f*strike.trailRadius;
            line(a.x,a.y,b.x,b.y,bore,ink,.15f*fade);
            for (float side:{-1.f,1.f}) {
                const float sideX=normal.x*side,sideY=normal.y*side;
                const float offset=strike.trailRadius*(.49f+.14f*u);
                const Vec2 start{a.x+offset*sideX,a.y+offset*sideY};
                const Vec2 end{b.x+offset*sideX,b.y+offset*sideY};
                line(start.x,start.y,end.x,end.y,10.f*fade+1.f,ink,.88f*fade);
                line(start.x,start.y,end.x,end.y,3.5f*fade+.6f,Paper,fade);
                for (int rib=1;rib<=6;++rib) {
                    const float t=(rib-.4f+.35f*u)/6.f;
                    const Vec2 base{a.x+dx*t+offset*sideX,a.y+dy*t+offset*sideY};
                    line(base.x,base.y,base.x+sideX*(5+12*u),base.y+sideY*(5+12*u)+5,1.5f,ink,fade*.76f);
                }
            }
        } else if (attack.pilot==Pilot::Kohaku) {
            const float heading=std::atan2(dy,dx);
            if (age<0.f) {
                const float travel=ease(attack.age/strike.delay);
                const Vec2 p{a.x+travel*dx,a.y+travel*dy};
                const float tail=std::max(0.f,travel-.18f);
                line(a.x+dx*tail,a.y+dy*tail,p.x,p.y,3,ink,.73f);
                shape(art::Needle,p.x,p.y,7,13,Paper,.95f,heading-Pi*.5f);
                continue;
            }
            const float r=strike.radius*(.12f+.88f*ease(std::min(1.f,u*2.5f)));
            shape(art::Halo,b.x,b.y,r*2.15f,r*2.15f,ink,.46f*fade);
            shape(art::Ring,b.x,b.y,2*r,2*r,ink,.85f*fade*fade);
            shape(art::Halo,b.x,b.y,40*fade+7,40*fade+7,Paper,.82f*fade*fade);
            for (int petal=0;petal<6;++petal) {
                const float angle=heading+petal*Pi/3.f;
                const float x=std::cos(angle)*r,y=std::sin(angle)*r;
                line(b.x+x*.64f,b.y+y*.64f,b.x+x,b.y+y,3.f*fade+1.f,ink,.9f*fade);
            }
        } else {
            if (age<0.f) {
                // Show only the next receiver, so later locks do not cover hostile fire.
                if (i>0 && attack.age<attack.strikes[i-1].delay) continue;
                const float lock=1.f-std::clamp(-age/.18f,0.f,1.f);
                const float r=14.f+(1.f-lock)*13.f;
                for (int j=0;j<3;++j)
                    arc(b.x,b.y,r,r,j*2.f*Pi/3.f-lock*.45f,1.12f,1.6f,ink,.65f);
                continue;
            }
            if (length>1.f) {
                Vec2 last=a;
                for (int knot=1;knot<=8;++knot) {
                    const float t=knot/8.f;
                    const float offset=knot==8?0.f:std::sin(knot*4.2f+i)*std::min(9.f,length*.09f)*fade;
                    const Vec2 p{a.x+dx*t+normal.x*offset,a.y+dy*t+normal.y*offset};
                    line(last.x,last.y,p.x,p.y,7.f*fade+1.f,ink,.72f*fade);
                    line(last.x,last.y,p.x,p.y,2.f*fade+.5f,Paper,fade);
                    last=p;
                }
            }
            const float d=strike.radius*2.f*(.20f+.80f*ease(std::min(u*2.f,1.f)));
            shape(art::Ring,b.x,b.y,d,d,ink,.74f*fade);
            shape(art::Ring,b.x,b.y,d*.66f,d*.66f,Paper,.42f*fade*fade);
            shape(art::Halo,b.x,b.y,30,30,ink,.80f*fade);
        }
    }
}

void Presentation::Impl::playerShot(const PlayerShot& s,int shotInk) {
    const float a=std::atan2(s.velocity.y,s.velocity.x)+Pi*.5f;
    const Vec2 tail{-std::sin(a),std::cos(a)};
    if(s.fromWing) {
        const auto x=s.pos.x+tail.x*12.f,y=s.pos.y+tail.y*12.f;
        shape(art::Jet,x,y,11,39,shotInk,.77f,a);
        for(float side:{-1.f,1.f})
            shape(art::Needle,x+side*4*tail.y,y-side*4*tail.x,1.8f,21,Paper,.88f,a);
    }
    if(s.kind==ShotKind::Lance) {
        shape(art::Halo,s.pos.x+tail.x*5,s.pos.y+tail.y*5,15,42,shotInk,.42f,a);
        shape(art::Jet,s.pos.x+tail.x*7,s.pos.y+tail.y*7,9,38,shotInk,.92f,a);
        shape(art::Jet,s.pos.x+tail.x*2,s.pos.y+tail.y*2,4.5f,25,0xeaffff,1.f,a);
    } else {
        const bool seeker=s.kind==ShotKind::Seeker;
        const float wake=seeker?12.f:7.f;
        const float tx=s.pos.x+wake*tail.x,ty=s.pos.y+wake*tail.y;
        shape(art::Halo,tx,ty,10.f,wake*3.f,shotInk,.27f,a);
        shape(art::Jet,tx,ty,seeker?5.8f:4.2f,wake*2.55f,shotInk,.93f,a);
        shape(art::Chev,s.pos.x,s.pos.y,seeker?8.f:13.f,seeker?16.f:9.f,shotInk,.92f,a+Pi);
        shape(art::Jet,s.pos.x,s.pos.y,3.5f,seeker?17.f:8.f,Paper,.98f,a);
    }
}

// One strip for a straight round. Only a visibly turning shot needs
// extra joints. Split the same strip, so a joint cannot read as a hit.
void Presentation::Impl::projectileWake(const EnemyBullet& b,float age,int ink,float alpha) {
    const auto end=b.pastPosition(age);
    int parts=1;
    if(b.coast<age) {
        const auto mid=b.pastPosition(age*.5f);
        const float dx=mid.x-.5f*(end.x+b.pos.x),dy=mid.y-.5f*(end.y+b.pos.y);
        const float error=dx*dx+dy*dy;
        parts=error>2.56f ? 4 : error>.16f ? 2 : 1;
    }
    const auto strip=tile(b.kind==BulletKind::Diamond ? art::ForkLight : art::RainLight);
    const auto step=[&](int i) { return strip.area.bottom-(strip.area.bottom-strip.area.top)*i/parts; };
    const float width=b.radius*(b.fieldRound ? 3.1f : 4.3f);
    Vec2 at=b.pos;
    for(int j=1;j<=parts;++j) {
        const Vec2 to=j==parts ? end : b.pastPosition(age*j/parts);
        const float dx=at.x-to.x,dy=at.y-to.y;
        auto segment=strip;
        segment.area.top=step(j);
        segment.area.bottom=step(j-1);
        image(segment,(at.x+to.x)*.5f,(at.y+to.y)*.5f,width,std::hypot(dx,dy),
              ink,alpha,std::atan2(-dx,dy));
        at=to;
    }
}

void Presentation::Impl::enemyBullets(const Game& game) {
    const float glow=game.settings.glow();
    const auto tileFor=[&](const EnemyBullet& b){
        return art::projectileTile(b.kind,b.signature,b.relayId,b.crossfireRound,game.sector);
    };
    // Draw all soft wakes first. A later round's wake must never paint over the
    // sharp shell of a crossing round, particularly when it crosses the cockpit.
    bool hasCurtain=false, hasCrossfire=false, hasSignature=false;
    for(const auto& b:game.bullets) {
        if(b.fieldRound && b.concealUntilRelease && b.flight<.089f) {
            const auto port=b.pastPosition(b.flight);
            const int ink=art::projectileTileInk(tileFor(b));
            if(b.holdTime>0.f) {
                if(b.holdTime<=EncounterCurtain::RankDelay)
                    weaponSocket(port,b.velocity,ink,1.f-ease(b.holdTime/EncounterCurtain::RankDelay),0.f,.92f);
                continue;
            }
            const float flash=1.f-ease(b.flight/.089f);
            shape(art::Halo,port.x,port.y,13,22,ink,.65f*glow*flash);
            shape(art::Needle,port.x,port.y,6,1.8f,Paper,.82f*flash);
        }
        if(b.holdTime>0.f && (b.crossfireRound || (b.fieldRound && !b.extinguishAtBend))) {
            const BarragePath path{b.pos,b.velocity,b.acceleration,b.curveTime,b.kind,b.turnRate};
            const auto at=exposedSocket(path,game.fieldWidth,FieldHeight);
            weaponSocket(at,b.velocity,art::projectileTileInk(tileFor(b)),1.f-ease(b.holdTime/.30f),0.f,.85f);
            continue;
        }
        if(b.concealUntilRelease && b.holdTime>0.f) continue;
        // Only a grazed, on-screen hull can answer. The contacts sit
        // behind every hostile core and contract while the link resets.
        if(b.carriesReturn(game.fieldWidth)) {
            for(const auto& e:game.enemies) {
                if(e.relayId!=b.relayId) continue;
                if(!e.canReceive(game.fieldWidth)) break;
                const float strength=1.f-e.relayWindow.cooldown/RelayWindow::Interval;
                const float size=1.5f+2.f*strength;
                for(float sign:{-1.f,1.f}) {
                    const float dx=b.pos.x+sign*(b.radius*1.66f+size*.5f);
                    shape(art::Solid,dx,b.pos.y,size+1.5f,3.4f,Ink,.90f);
                    shape(art::Solid,dx,b.pos.y,size,1.9f,Gold,1.f);
                }
                break;
            }
        }
        hasCurtain|=b.fieldRound;
        hasCrossfire|=b.crossfireRound;
        hasSignature|=!b.fieldRound && !b.crossfireRound && b.signature!=BossSignature::None && b.holdTime<=0.f;
        const bool orb=b.kind==BulletKind::Orb;
        const int ink=art::projectileTileInk(tileFor(b));
        const float r=b.radius, x=b.pos.x, y=b.pos.y;
        const float px=x-game.player.pos.x, py=y-game.player.pos.y;
        const float room=.46f+.54f*ease((px*px+py*py-400.f)/6000.f);
        if (b.holdTime>0.f) {
            // Unstruck type is a pair of hollow register marks. A short flash
            // inside the marks gives the launch beat without imitating a live core.
            const float ready=1.f-ease(b.holdTime/.19f);
            const float angle=std::atan2(b.velocity.y,b.velocity.x);
            for (int side:{-1,1}) {
                const float dx=std::cos(angle),dy=std::sin(angle);
                const float xx=x-side*dy*(r+1.4f),yy=y+side*dx*(r+1.4f);
                line(xx-dx*r,yy-dy*r,xx+dx*r,yy+dy*r,1.f+ready*.7f,ink,.52f+.42f*ready);
            }
            if (ready>.02f)
                shape(art::Needle,x,y,r*.8f,r*2.3f,Paper,ready*.79f,angle-Pi*.5f);
            continue;
        }
        const bool lead=!b.crossfireRound && !b.fieldRound;
        const bool hook=lead && b.signature==BossSignature::WingDive;
        const float speed=std::hypot(b.velocity.x,b.velocity.y);
        if(speed>.01f) {
            // The outside ranks leave short, quiet pinstripes. Keep the
            // longer highlights on the answering figure and the dive.
            const float shutter=b.fieldRound ? .050f : b.crossfireRound ? .068f : orb ? .086f : .101f;
            const float age=std::min({b.flight,shutter,57.f/speed});
            if(age*speed>r*1.35f) {
                const int light=art::enamel(ink);
                const float power=b.fieldRound ? .32f : lead ? (orb?.69f:.81f) : .58f;
                projectileWake(b,age,light,power*room*(.31f+.69f*glow));
            }
            if(hook && b.flight*speed>r*2.f)
                shape(art::Chev,x-b.velocity.x/speed*r*1.5f,y-b.velocity.y/speed*r*1.5f,
                      r*3.2f,r*2.2f,ink,.76f*room,std::atan2(-b.velocity.x,b.velocity.y));
        }
        if(orb && lead && (b.signature==BossSignature::RelayEcho || b.signature==BossSignature::Backscatter))
            shape(art::Rim,x,y,r*4.05f,r*4.05f,ink,.62f*room);
    }
    const auto shell=[&](const EnemyBullet& b,int tint) {
        const bool orb=b.kind==BulletKind::Orb, gem=b.kind==BulletKind::Diamond;
        const float angle=orb?0.f:std::atan2(b.velocity.y,b.velocity.x)-Pi*.5f;
        const float w=b.radius*(orb?3.35f:gem?3.65f:2.94f);
        const float h=b.radius*(orb?3.35f:gem?4.25f:4.45f);
        shape(tileFor(b),b.pos.x,b.pos.y,w,h,tint,1.f,angle);
    };
    // A new escort shot can cross an older rosette. Its shell belongs behind
    // the rosette even when it was appended to the simulation later.
    if(hasCurtain) for(const auto& b:game.bullets)
        if(b.fieldRound && b.holdTime<=0.f) shell(b,b.concealUntilRelease ? 0xe2e6ee : 0xc9d8e1);
    if(hasCrossfire) for(const auto& b:game.bullets)
        if(b.crossfireRound && b.holdTime<=0.f) shell(b,0xffffff);
    for(const auto& b:game.bullets)
        if(!b.fieldRound && !b.crossfireRound && b.holdTime<=0.f && b.signature==BossSignature::None)
            shell(b,0xffffff);
    if(hasSignature) for(const auto& b:game.bullets)
        if(!b.fieldRound && !b.crossfireRound && b.holdTime<=0.f && b.signature!=BossSignature::None)
            shell(b,0xffffff);
}

// Only the live field can seed a phase-change effect.
void Presentation::Impl::rememberRounds(const Game& game) {
    seenRounds.clear();
    seenAt=clock;
    for(const auto& b:game.bullets) {
        if(b.concealUntilRelease && b.holdTime>0.f) continue;
        int ink=0xc9d8e1; // Field columns leave in the steel of their shells.
        if(!b.fieldRound || b.concealUntilRelease)
            ink=art::projectileTileInk(art::projectileTile(b.kind,b.signature,b.relayId,b.crossfireRound,game.sector));
        seenRounds.push_back({b.pos,b.radius,ink,b.guardianRound});
    }
}

void Presentation::Impl::withdrawnRounds() {
    // A withdrawn round holds its place as a dim core until the wave reaches it, then
    // opens into a ring of its own ink. Nothing here keeps moving like a live shot.
    for(const auto& round:withdrawn) {
        const float t=withdrawnAge-round.delay;
        if(t>=WithdrawnPop) continue;
        const float x=round.pos.x,y=round.pos.y,core=round.radius*2.1f;
        if(t<0.f) {
            shape(art::Disc,x,y,core,core,round.ink,.5f);
            continue;
        }
        const float u=t/WithdrawnPop,fade=1.f-u;
        const float d=round.radius*(2.4f+5.6f*ease(u));
        shape(art::Ring,x,y,d,d,round.ink,.82f*fade);
        shape(art::Disc,x,y,core*fade,core*fade,Paper,.88f*fade);
    }
}

#include "EncounterRail.inl"

// Keep the formation, its deployed hardware and its warnings on the same
// clock in the live field and in the journal's scaled-down flight.
void Presentation::Impl::enemyFormation(const Game& g,bool filming,bool returning,float glow) {
    const int sector=std::clamp(g.sector,1,ExtraSector);
    const float width=g.fieldWidth;
    const auto& guardian=bossFor(sector);
    const int phase=(std::clamp(g.bossPhase,1,guardian.phases)-1)*3/guardian.phases;
    for(const auto& e:g.enemies) {
        const bool counterpart=e.kind==EnemyKind::Boss || e.kind==EnemyKind::Midboss;
        const float arrival=filming && counterpart ? g.bossIntro.bossVisibility() : 1.f;
        if (arrival<=0.f) continue;
        const auto entranceStart=quads.size();
        if (camera.blend>0 && counterpart) {
            const auto ground=quads.size();
            const float shadow=e.kind==EnemyKind::Midboss?96.f:158.f;
            shape(art::Halo,e.pos.x,e.pos.y,shadow,shadow*.28f,Ink,.52f*camera.blend);
            projectActor(ground,e.pos,0);
        }
        const auto aircraft=quads.size();
        const auto& fired=g.bossDischarge;
        const bool armed=counterpart && !e.retreat && e.hp>0 && !filming && g.phaseBreak==0.f;
        const float discharge=armed && fired.attack.pattern!=AttackPattern::None
            ? ease(1.f-(g.elapsed-fired.firedAt)/.23f) : 0.f;
        enemyCraft(e,sector,phase,discharge,glow);
        if(e.relayId && !filming && e.hp>0) relayMeter(e,g.relayContacts(e.relayId),glow);
        if(counterpart && e.hp>0 && !e.retreat && g.phaseBreak>0.f && (!filming || returning)) {
            const auto shield=quads.size();
            guardianGlass(e,g.phaseBreak,glow);
            if(returning) fadeSpritesFrom(shield,ease((g.bossIntro.progress()-.75f)/.22f));
        }
        if(counterpart && e.hp>0 && !filming) for(const auto& drone:e.returningDrones) {
            const bool mid=e.kind==EnemyKind::Midboss;
            const auto approach=droneRecovery(drone.from,drone.bearing,e.pos,mid,drone.slot,drone.launchSide);
            returningDrone(sector,mid,approach,std::clamp(drone.age/drone.duration,0.f,1.f),
                           drone.size,drone.armoured,float(drone.hp)/drone.maxHp);
        }
        if(armed) {
            if(discharge>0.f) bossWeapon(e,sector,fired.attack,0.f,discharge,fired.beat);
            if(e.tell.signature.orderedPreviewCount()) {
                const auto card=orderExposure(e.tell.progress);
                if(card.beat>=0) bossWeapon(e,sector,e.tell,.85f,0.f,card.beat);
            } else if(e.tell.pattern!=AttackPattern::None) bossWeapon(e,sector,e.tell,ease(e.tell.progress),0.f);
            else if(e.sequence.kind==BossSignature::Occultation) {
                const float progress=e.sequence.beatProgress(e.nextBeat,e.sequenceAge);
                if(e.sequence.markedOpeningBeat(e.nextBeat,progress)==e.nextBeat) {
                    AttackTell shutter;
                    shutter.pattern=AttackPattern::Signature;
                    shutter.signature=e.sequence;
                    bossWeapon(e,sector,shutter,ease(progress),0.f,e.nextBeat);
                }
            }
        }
        projectActor(aircraft,e.pos,77.f);
        if(armed) {
            binaryStars(e,fired,g.elapsed);
            const float age=g.elapsed-fired.firedAt;
            if(e.sequence.kind!=BossSignature::None)
                signatureHardware(e.sequence,e.sequenceAge,e.nextBeat,e.sequence.orderedPreviewCount(),
                                  sector,e.kind==EnemyKind::Midboss,&e.instruments);
            else if(fired.attack.pattern==AttackPattern::Signature && e.techniqueActive && age>=0.f) {
                const auto& plan=fired.attack.signature;
                signatureHardware(plan,plan.delay(fired.beat)+age,fired.beat,plan.orderedPreviewCount(),
                                  sector,e.kind==EnemyKind::Midboss,e.instrumentSet(fired.attack.instrumentId));
            }
            if(e.tell.pattern==AttackPattern::Signature) {
                const auto& plan=e.tell.signature;
                const auto card=orderExposure(e.tell.progress);
                const int seen=plan.orderedPreviewCount() ? (card.beat>=0 ? card.beat+1 : plan.orderedPreviewCount()) : 0;
                if(!plan.trackingRailAim() || e.tell.progress>=SignaturePlan::RailAimLock)
                    signatureHardware(plan,-e.shotTimer,0,seen,sector,e.kind==EnemyKind::Midboss,
                                      e.instrumentSet(e.tell.instrumentId));
            }
            const auto& press=fired.attack.press;
            if(press.bar && age>=0.f && age<press.sourceDuration()) pressGuide(press,e.pos,1.f,fired.attack.duration,age);
            if(sealWorkshop::used(fired.attack.signature) && age>=0.f && age<.56f)
                sealGuide(fired.attack.signature,fired.beat,1.f,age,e.instrumentSet(fired.attack.instrumentId));
        }
        if(armed && fired.beat==1 && signalWater::active(fired.attack.signature)) {
            const float age=g.elapsed-fired.firedAt;
            if(age>=0.f && age<.66f) signalWaterGuide(fired.attack.signature,1,1.f,age,e.instrumentSet(fired.attack.instrumentId));
        }
        if(armed && fired.attack.signature.kind==BossSignature::Maelstrom &&
           fired.attack.signature.distinctFigures && fired.beat==1) {
            const float age=g.elapsed-fired.firedAt;
            if(age>=0.f && age<.54f) {
                const auto& plan=fired.attack.signature;
                const auto head=plan.readPoint(0), push=plan.pumpOffset();
                const float progress=plan.pumpStroke(age), inverse=1.f/std::hypot(push.x,push.y);
                const Vec2 along{push.x*inverse,push.y*inverse};
                const Vec2 across{-along.y,along.x};
                const float light=(.27f+.50f*std::sin(Pi*progress))*(1.f-ease((age-.44f)/.10f));
                for(float side:{-1.f,1.f}) {
                    const float x=head.x+push.x*progress+across.x*side*14.f;
                    const float y=head.y+push.y*progress+across.y*side*14.f;
                    line(x-7.f*along.x,y-7.f*along.y,x,y,1.7f,Ice,light);
                }
            }
        }
        if(armed && fired.attack.signature.kind==BossSignature::Oculus && fired.attack.signature.distinctFigures) {
            const float age=g.elapsed-fired.firedAt;
            const auto shutter=scoreGeometry::oculusShutter(fired.attack.signature,fired.beat);
            const float contact=shutter.arrival*scoreGeometry::OculusShutter::plateDepth;
            if(age>=0.f && age<.47f)
                shutterGuide(fired.attack.signature,fired.beat,1.f-ease((age-.34f)/.13f),
                             std::abs(age-contact)<.09f);
        }
        if (discharge>0.f && fired.attack.pattern==AttackPattern::Signature)
            signatureFlash(fired.attack.signature,fired.beat,discharge,e.instrumentSet(fired.attack.instrumentId));
        if(armed) landedGuide(fired,g.elapsed,width,sector,e.instrumentSet(fired.attack.instrumentId));
        const auto& curtain=e.releasedCurtain;
        const float contactAge=g.elapsed-curtain.at;
        if(!filming && g.phaseBreak==0.f && !e.retreat && contactAge>=0.f && contactAge<.24f)
            curtainContacts(curtain.gateX,curtain.halfWidth,curtain.rows,width,e.relayId?art::relayRoundInk(BulletKind::Diamond,e.relayId):bulletInk(BulletKind::Diamond,sector),
                            1.f,1.f-ease(contactAge/.24f));
        // The current instrument stays mounted until its last exposed splice
        // fires. Painting the next mirrored assembly here would falsely move
        // live muzzles across the field. Parallax still records two sights.
        const bool readingNext=e.tell.optics.active() && armed && fired.attack.optics.active() &&
            fired.opticalAge<fired.attack.optics.releaseTail();
        if(!readingNext) warning(e,width,sector);
        else if(e.tell.optics.figure==OpticalNormal::Figure::Parallax) {
            for(bool second:{false,true}) {
                const auto sight=e.tell.optics.field(second ? e.tell.optics.second : e.tell.optics.first);
                shape(art::Rim,sight.x,sight.y,second ? 13.f : 19.f,second ? 13.f : 19.f,
                      second ? Teal : Ice,.83f);
            }
        }
        if(armed && sector==ExtraSector) {
            if(fired.attack.optics.active() && fired.opticalAge<fired.attack.optics.releaseTail())
                opticalDrones(fired.attack,e,fired.opticalAge);
            if(e.tell.optics.active()) opticalDrones(e.tell,e,-1.f);
        }
        fadeSpritesFrom(entranceStart,arrival);
    }
}

void Presentation::Impl::field(const Game& g,int best,float instruments) {
    const float originalX=originX, originalY=originY, originalZoom=zoom;
    const float windowWidth=static_cast<float>(context->window->GetWidth());
    const float windowHeight=static_cast<float>(context->window->GetHeight());
    auto view=flightLayout(context->window->GetWidth(),context->window->GetHeight());
    const auto boss=std::find_if(g.enemies.begin(),g.enemies.end(),[](const Enemy& e){
        return e.hp>0 && (e.kind==EnemyKind::Boss || e.kind==EnemyKind::Midboss);
    });
    const bool encounter=!g.training.active() && (boss!=g.enemies.end() || g.drillIndex>=0 || g.finale>0.f ||
        std::any_of(effects.begin(),effects.end(),[](const FlightEffect& e) {
            return e.type==EventKind::MidbossDown || e.type==EventKind::PhaseDecoded;
        }));
    const bool preview=g.options.open && g.screen==Screen::Paused;
    if(preview) {
        // The settings panel owns the left side. Show the complete frozen
        // field beside it so changing contrast never hides the player's core.
        const float edge=originX+SettingsEdge*zoom;
        const float scale=std::min((windowWidth-edge-54.f*zoom)/FieldWidth,windowHeight*.90f/FieldHeight);
        const float w=FieldWidth*scale, h=FieldHeight*scale;
        view.field={std::floor((edge+windowWidth-w)*.5f),std::floor((windowHeight-h)*.5f),w,h};
        view.sidePanels=true;
    }
    const bool returning=g.bossIntro.active();
    const bool filming=returning || (g.screen==Screen::Dialogue && !g.epilogue);
    camera.blend=0;
    if (filming || g.sectorTime>=g.interceptionTime()-YardApproachSeconds)
        camera.frameShot(g,view,windowWidth,windowHeight);
    const auto& frame=filming?camera.frame:view.field;
    const float glass=ease((.96f-camera.blend)/.96f);
    const float visibility=instruments*(returning ? ease((g.bossIntro.progress()-.42f)/.25f)*ease((glass-.16f)/.83f) : 1.f);
    if (preview) {
        originX=originY=0; zoom=1;
        rect(0,0,windowWidth,windowHeight,Ink);
        stroke(frame.x-2,frame.y-2,frame.width+4,frame.height+4,Teal,.53f);
    } else if (camera.blend>0) {
        originX=originY=0; zoom=1;
        rect(0,0,windowWidth,windowHeight,Ink);
    } else {
        cockpitSurround(view,windowWidth,windowHeight,1.f,false);
        if(g.training.active()) trainingHud(g,view);
        else flightHud(g,view,best,visibility,encounter);
    }
    flush();
    originX=view.field.x; originY=view.field.y; zoom=view.scale();
    const float width=g.fieldWidth, middle=width*.5f;
    const int sector=std::clamp(g.sector,1,ExtraSector);
    // A recorded drill has no street waves or incoming radio call.
    if(g.drillIndex<0) {
        if ((g.difficulty==Difficulty::Ultimate || g.express.entered()) && g.sectorTime>=1.f)
            artwork(BlockadeWarden);
        if(g.express.entered()) {
            if(g.sectorTime>=8.f) artwork(SeventhCar);
        } else {
            if(g.sectorTime>=g.interceptionTime()-2.f) artwork(g.extra?ObservatoryAirframes:MidbossAirframes);
            if(g.sectorTime>=g.interceptionTime()-1.f) artwork(midbossPilots[sector-1]);
        }
    }
    const auto& guardian=bossFor(sector);
    const float t=g.elapsed;
    const Art background=backgrounds[sector-1];
    const float filmLeft=(frame.x-originX)/zoom,filmTop=(frame.y-originY)/zoom;
    const float filmWidth=frame.width/zoom,filmHeight=frame.height/zoom;
    const bool rainGlass=atmosphere(g,background,frame);
    if(!rainGlass) {
        rect(filmLeft,filmTop,filmWidth,filmHeight,0x112732);
        cover(artwork(background).texture.IsValid()?background:City,filmLeft,filmTop,filmWidth,filmHeight,.49f+.16f*std::sin(t*.043f),
              .52f+.46f*std::cos(t*.085f),1.13f);
        rect(filmLeft,filmTop,filmWidth,filmHeight,sector==FinalSector?0x241020:Ink,.39f);
    }
    if(!g.training.testing()) escortCar(g,rainGlass);
    if(g.express.flying()) expressGhost(g);
    if(rainGlass) {
        // Rain is attached to the flight deck. Expanding the sides exposes
        // neighbouring streaks without reseeding those in front of the pilot.
        const float rainTime=(t+cinematicRainTime)*1.65f;
        rain(0,0,width,FieldHeight,30,rainTime,.15f);
        if(camera.blend>0.f && view.sidePanels) {
            const int count=static_cast<int>(std::ceil(-filmLeft/width));
            for(int i=1;i<=count;++i) {
                rain(-width*i,0,width,FieldHeight,30,rainTime+.27f*i,.15f*camera.blend);
                rain( width*i,0,width,FieldHeight,30,rainTime+.53f*i,.15f*camera.blend);
            }
        }
    } else {
        rain(0,0,width,FieldHeight,68,(t+cinematicRainTime)*1.65f,.24f);
        if(g.finale>0.f) {
            const float age=BossFinale-g.finale-BossCoreBurstTime;
            rect(0,0,width,FieldHeight,Ink,.24f*ease((age+.76f)/.62f)*(1.f-ease((age+.06f)/.10f)));
            if(age>=0.f)
                shape(art::Halo,g.wreck.x,g.wreck.y+22.f,540.f+age*440.f,410.f+age*340.f,
                      guardian.accent,.55f*(1.f-ease(age/.68f)));
        }
    }
    shape(art::FadeY,filmLeft+filmWidth*.5f,filmTop+32,filmWidth,64,Ink,.65f-.35f*camera.blend);
    shape(art::FadeY,filmLeft+filmWidth*.5f,filmTop+filmHeight-21,filmWidth,42,Ink,.38f,Pi);
    // Ease the readability layer with the lens instead of darkening the
    // pavement in a single frame when control passes back to the player.
    if(visibility>0.f && g.settings.shade()>0.f)
        rect(filmLeft,filmTop,filmWidth,filmHeight,Ink,g.settings.shade()*visibility);
    // Shake the world, not the instruments: HUD, radio and captions stay still.
    const float tremor=g.screen==Screen::Paused || g.reentryLeft>0.f || filming?0.f:shakePower*std::min(1.f,shake/.3f)*zoom;
    float shakeX=tremor*std::sin(clock*71.f)*std::cos(clock*23.f);
    float shakeY=tremor*std::sin(clock*53.f+1.3f)*.8f;
    if(g.finale>0.f) {
        // The hull first kicks away from the hit, then bucks sideways, then
        // down at the core burst. Each settles before the next beat.
        const float age=BossFinale-g.finale;
        const auto recoil=[](float seconds,float decay) {
            return seconds>0.f ? std::sin(seconds*34.f)*std::exp(-seconds*decay) : 0.f;
        };
        const float side=g.wreckImpact.contact.x<g.wreck.x ? 1.f : -1.f;
        shakeX=zoom*side*(2.4f*recoil(age,14.f)-4.4f*recoil(age-BossRuptureTime,10.f));
        shakeY=zoom*(2.2f*recoil(age,14.f)+(sector==FinalSector?7.6f:5.2f)*recoil(age-BossCoreBurstTime,8.f));
    }
    originX+=shakeX*g.settings.shake(); originY+=shakeY*g.settings.shake();
    launch(g);
    syncLamp(g);
    if (g.training.testing()) testFlightGuide(g);
    if (g.training.returning()) relayCourseGuide(g);
    if (g.training.barrier()) {
        const auto& lesson=g.training;
        const int ink=bulletInk(BulletKind::Diamond,sector);
        if(lesson.warning()) curtainGuide(lesson.gateX,lesson.halfGap(),2,width,ink,lesson.progress());
        else if(lesson.releasedAt>=0.f && lesson.age-lesson.releasedAt<.24f)
            curtainContacts(lesson.gateX,lesson.halfGap(),2,width,ink,1.f,1.f-ease((lesson.age-lesson.releasedAt)/.24f));
    }

    if (!filming && sector==4 && g.bossPhase==0 && g.midbossPhase==0) {
        if (g.tidePrimer.pattern==AttackPattern::Signature) {
            signatureGuide(g.tidePrimer.signature,0,g.tidePrimer.progress);
            signatureHardware(g.tidePrimer.signature,(g.tidePrimer.progress-1.f)*g.tidePrimer.duration,0,0);
        }
        const auto& fired=g.bossDischarge;
        const float burst=ease(1.f-(g.elapsed-fired.firedAt)/.23f);
        if (fired.attack.signature.kind==BossSignature::Spillway && burst>0.f) {
            landedGuide(fired,g.elapsed,width,sector);
            signatureFlash(fired.attack.signature,0,burst);
            signatureHardware(fired.attack.signature,g.elapsed-fired.firedAt,0,0);
        }
    }

    flightSpray(g);
    // Falling hardware belongs below live targets, firing guides and drops.
    if(!filming) for(const auto& effect:effects) {
        if(effect.type==EventKind::RelayReturn) relayArc(effect,g.settings.glow());
        if(effect.hullBreak) breakHull(effect,sector);
        if(effect.droneBreak) breakDrone(effect,sector,g.settings.glow());
    }
    const auto lightStart=quads.size();
    for(const auto& bomb:g.bombsInFlight) pilotBomb(bomb);
    fadeSpritesFrom(lightStart,g.settings.glow());
    const int shotInk=pilotInfo(g.pilot).accent;
    for(const auto& shot:g.shots) playerShot(shot,shotInk);

    // Keep the instruments steady through recoil. Active firing guides, craft,
    // supplies and live rounds always have priority over a title or subtitle.
    const float worldX=originX,worldY=originY;
    originX=view.field.x; originY=view.field.y;
    const auto firstBanner=quads.size();
    if(visibility>0.f && !g.training.active()) {
        if(!view.sidePanels) radio(g,14.f,10.f,std::min(452.f,width-28.f),false);
        if(g.express.entered()) expressRoute(g);
        else districtCard(g);
        if(boss!=g.enemies.end() && boss->tell.pattern==AttackPattern::Signature)
            techniqueWarning(g,*boss);
        else if(g.drillIndex<0 && boss!=g.enemies.end() && boss->kind==EnemyKind::Boss &&
                boss->volley==0 && !boss->techniqueActive) bossWarning(g);
    }
    if(!view.sidePanels && visibility>0.f && g.drillIndex<0) {
        const float w=std::min(430.f,width-28);
        const float y=g.player.pos.y>FieldHeight*.52f?45.f:FieldHeight-(w<340?128.f:90.f);
        // While the boss has its shields up, keep the exchange below
        // its wings. Never lift the panel above active bullets or guides.
        const float slot=g.phaseBreak>0.f && (g.midbossPhase>1 || g.bossPhase>1) ? FieldHeight*.315f : y;
        bossCutIn(g,(width-w)*.5f,std::max(y,slot),w,true);
    }
    fadeSpritesFrom(firstBanner,visibility);
    originX=worldX; originY=worldY;

    enemyFormation(g,filming,returning,g.settings.glow());
    wreck(g);
    const auto burstStart=quads.size();
    if(!filming) for(const auto& e:effects) if(e.type==EventKind::BossPhase)
        phaseBurst(e,phaseInk(e.target,sector));
    fadeSpritesFrom(burstStart,g.settings.glow());
    if (!filming && g.screen!=Screen::Dialogue) {
        supplyMarkers(g);
        for (const auto& item:g.pickups) pickupBadge(item,g.player,g.fieldWidth);
        if(g.express.flying()) expressTicket(g);
    }
    const auto& p=g.player;
    if (camera.blend>0) {
        const auto ground=quads.size();
        shape(art::Halo,p.pos.x,p.pos.y,44.f,15.f,Ink,.52f*camera.blend);
        projectActor(ground,p.pos,0);
        // Trace world-space wake from each aft outlet into the slipstream.
        {
            const float boost=g.bossIntro.thrust();
            const auto deck=interceptorProfile(g.pilot);
            for (int side:{-1,1}) {
                const float dx=side*deck.spacing*deck.squeeze(bank);
                const Vec2 outlet{p.pos.x+dx*std::cos(bank)-deck.aft*std::sin(bank),
                                  p.pos.y+dx*std::sin(bank)+deck.aft*std::cos(bank)};
                Vec2 last; float scale;
                if(!camera.project(outlet,40.12f+dx*std::sin(bank)*.65f,last,scale)) continue;
                for (int i=1;i<=4;++i) {
                    Vec2 next; float nextScale;
                    const float u=i*.25f;
                    const float curl=std::sin(cinematicRainTime*4.8f-u*4.5f+side)*3.7f*u;
                    if (!camera.project({p.pos.x+side*(deck.spacing+1.f+u*8.f)+curl,p.pos.y+deck.aft+3.f+u*(76.f+59.f*boost)},
                                        40.f-24.f*u,next,nextScale)) break;
                    const float a=camera.blend*(1.12f-u)*(.65f+.45f*boost);
                    const float x=(last.x-originX)/zoom,y=(last.y-originY)/zoom;
                    const float xx=(next.x-originX)/zoom,yy=(next.y-originY)/zoom;
                    line(x,y,xx,yy,5.8f*(1.2f-u),shotInk,.17f*a);
                    line(x,y,xx,yy,1.7f*(1.2f-u),i==1?Ice:shotInk,.53f*a);
                    last=next;
                }
            }
        }
    }
    interceptor(g);
    // Keep hostile cores on top of ship art, fire and explosions even in dense patterns.
    for(const auto& e:effects) {
        if (e.hullBreak || e.droneBreak || e.type==EventKind::BossPhase || e.type==EventKind::ShieldDeflect) continue;
        const float u=std::clamp(e.age/e.duration,0.f,1.f), fade=1-u;
        const float x=e.position.x,y=e.position.y;
        if(e.type==EventKind::PhaseDecoded) continue; // Displayed on the visor beside the phase bar.
        if(e.type==EventKind::RelaySpark) {
            // A round collapses into two cold contacts. No flying points resemble a new threat.
            const float distance=2.f+5.f*ease(u);
            const bool twin=art::stamps[art::bandIndex(e.relayId)].count>1;
            const int trim=art::relayTrim(e.relayId);
            for(int side:{-1,1}) {
                const float px=x+side*distance;
                line(px,y-2.f,px+side*3.8f,y+(twin?-4.f:-2.f),1.6f,trim,fade);
                if(twin) line(px,y+1.f,px+side*3.8f,y-1.f,1.45f,trim,fade);
            }
        } else if(e.type==EventKind::RelayCut) {
            // The antenna folds in a fraction of a second. Keep its count on the instrument longer.
            if(e.age>=.42f) continue;
            const float cut=e.age/.42f, opacity=1.f-cut;
            const float d=13.f+14.f*ease(cut);
            if(e.boostedCut) for(int side:{-1,1}) {
                const float start=side>0?0.f:Pi;
                const float radius=47.f-26.f*ease(cut);
                arc(x,y,radius,radius,start-.79f,1.58f,2.3f,Gold,opacity);
            }
            for(int side:{-1,1}) relayStamp(e.relayId,x+side*d,y,8.3f,0,opacity);
        } else if(e.type==EventKind::LinkBridge) {
            const float d=5.f+7.f*ease(u);
            for(int side:{-1,1})
                line(x+side*d,y-2,x+side*(d+2.5f),y-5,1.4f,ArcBlue,fade);
        } else if(e.type==EventKind::Deathbomb) {
            rescueRelease({x,y},u,fade*(.6f+.4f*g.settings.glow()));
        } else if(e.type==EventKind::ShotImpact) {
            shotImpact(e,shotInk,g.settings.glow());
        } else if(e.type==EventKind::EnemyShot) {
            if(e.patrol.primary.count) patrolLights(e.position,e.patrol,e.relayId,sector,0.f,fade);
            else {
                shape(art::Halo,x,y,23+u*9,20+u*8,Red,.60f*fade);
                shape(art::Needle,x,y,22.f*fade,1.7f,Paper,.89f*fade);
            }
        } else if(e.type==EventKind::PowerCollected || e.type==EventKind::PowerMaxBonus ||
                  e.type==EventKind::BombCollected || e.type==EventKind::ScoreCollected) {
            if (filming || g.screen==Screen::Dialogue) continue;
            const bool level=e.type==EventKind::PowerCollected || e.type==EventKind::BombCollected;
            const int ink=e.type==EventKind::BombCollected?Gold:e.type==EventKind::ScoreCollected?ArcBlue:PowerGreen;
            const float span=12+(level?26.f:12.f)*ease(u);
            for(int i=0;i<4;++i) {
                const float angle=Pi*(.25f+i*.5f);
                const float dx=std::cos(angle),dy=std::sin(angle);
                line(x+dx*span,y+dy*span,x+dx*(span+5),y+dy*(span+5),1.7f,ink,fade);
            }
        } else if(e.type==EventKind::GrazeTier) {
            for(int side:{-1,1})
                arc(x,y,15+u*24,15+u*24,side*Pi*.5f-.49f,.98f,1.55f,Gold,fade);
        } else if(e.type==EventKind::Graze) {
            // Split along the tangent at the point of the near miss. Empty
            // space around the collision core stays readable in long chains.
            const float nx=std::cos(e.contactAngle),ny=std::sin(e.contactAngle);
            const float offset=1.f+ease(u)*6.f, run=4.f+ease(u)*12.f;
            const int contactInk=e.relayId?art::relayTrim(e.relayId):Gold;
            for(int side:{-1,1}) {
                const float sx=x+nx*offset-ny*side*run, sy=y+ny*offset+nx*side*run;
                line(sx,sy,sx+ny*side*8*fade-nx*3.f,sy-nx*side*8*fade-ny*3.f,1.5f,contactInk,fade);
            }
        } else if(e.type==EventKind::TechniqueShift) {
            // The two locks open at the hull; the pilot can still see every live projectile below it.
            for (int side:{-1,1}) {
                const float radius=30.f+26.f*ease(u);
                const int accent=e.target==EnemyKind::Midboss?midbossFor(sector).accent:guardian.accent;
                arc(x,y,radius,radius*.63f,side<0 ? .78f*Pi : -.22f*Pi,.44f*Pi,2.0f,accent,fade);
            }
        } else if(e.type==EventKind::MidbossDown) {
            const int signal=midbossFor(sector).accent;
            for (int side:{-1,1})
                arc(x,y,14+74*u,7+34*u,(side>0?.1f:1.1f)*Pi,Pi*.56f,2.f,signal,fade*fade);
            shape(art::Halo,x,y,72.f*fade,37.f*fade,Paper,.75f*fade);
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
    if(!filming) {
        withdrawnRounds();
        collectionWisps(g);
    }
    enemyBullets(g);
    rememberRounds(g);
    if(!filming && p.lives>0 && (p.focused || p.deathbombTime>0 || g.settings.alwaysShowCore() || g.reentryLeft>0.f)) {
        // Keep the true collision core legible even where a bright projectile crosses the ship.
        const bool urgent=p.deathbombTime>0;
        collisionCore(p.pos,urgent);
        if(urgent) rescueCue(g);
    }
    originX=view.field.x; originY=view.field.y;
    const auto firstInstrument=quads.size();
    if(alarm>0) {
        shape(art::FadeX,34,320,68,640,Red,alarm);
        shape(art::FadeX,width-34,320,68,FieldHeight,Red,alarm,Pi);
    }
    if(g.finale>0) {
        const float u=1.f-g.finale/BossFinale;
        if(sector!=FinalSector) {
            // The name arrives with the rupture and holds through the core burst: time enough
            // to read it and the district's clear bonus before the next approach begins.
            const float a=ease((BossFinale-g.finale-BossRuptureTime-.06f)/.20f)*ease((1.f-u)/.09f);
            const float y=FieldHeight*.58f;
            const bool bonus=!g.practice && !g.extra;
            const float band=bonus?70.f:50.f, centre=bonus?y+12.f:y;
            shape(art::FadeX,width*.25f,centre,width*.5f,band,Ink,.68f*a,Pi);
            shape(art::FadeX,width*.75f,centre,width*.5f,band,Ink,.68f*a);
            text(std::string(guardian.hull(language))+tr("　撃破","  down"),middle,y+9,25,guardian.accent,Type::Display,.5f,a);
            if(bonus) text("+"+digits(districtClearBonus(sector)),middle,y+33,14,Paper,Type::Mono,.5f,a);
        }
    }
    fadeSpritesFrom(firstInstrument,visibility);
    if(g.reentryLeft>0.f) reentry(g);
    flush(&frame);
    if(camera.blend>0.f) {
        cockpitSurround(view,windowWidth,windowHeight,glass,true);
        flightHud(g,view,best,visibility,encounter);
        flush();
    }
    if(encounter) {
        encounterRail(g,view,boss==g.enemies.end()?nullptr:&*boss,visibility);
        flush();
    }
    originX=originalX; originY=originalY; zoom=originalZoom;
}

void Presentation::Impl::collisionCore(Vec2 pos,bool urgent) {
    // The inspection glass uses exactly the flight sprite and collision radius.
    const float diameter=PlayerHitRadius*2;
    shape(art::Disc,pos.x,pos.y,diameter+4,diameter+4,Ink);
    shape(art::Disc,pos.x,pos.y,diameter,diameter,urgent?Gold:Paper);
}

void Presentation::Impl::grazeLens(Vec2 pos) {
    constexpr float d=PlayerGrazeRadius*2.f*(art::Cell-2)/(art::Cell*art::GrazeRadius);
    shape(art::GrazeLens,pos.x,pos.y,d,d,0xffffff);
}

void Presentation::Impl::reentry(const Game& g) {
    const auto [x,y]=reentryAnchor(g);
    returnClock(g.player.pos,{x,y},g.reentryLeft/g.settings.reentryDuration(),g.reentryBeat(),
                g.player.deathbombTime>0.f?Gold:Teal);
}

void Presentation::Impl::returnClock(Vec2 position,Vec2 centre,float remaining,int beat,int tone) {
    const float phase=std::clamp(3.f*remaining-beat+1.f,0.f,1.f);
    const float r=23.f+20.f*ease(remaining);
    // Keep the readout on the far half of the field. The moving brackets
    // converge on the real core, leaving the immediate escape paths visible.
    for(int side:{-1,1}) for(int v:{-1,1}) {
        const float x=position.x+side*r,y=position.y+v*r;
        line(x,y,x-side*8,y,3,Ink,.87f);
        line(x,y,x,y-v*8,3,Ink,.87f);
        line(x,y,x-side*8,y,1.7f,tone,.94f);
        line(x,y,x,y-v*8,1.7f,tone,.94f);
    }
    const auto [x,y]=centre;
    fitting(Fitting::Dial,x,y,71,.98f);
    shape(art::Disc,x,y,60,60,Ink,.95f);
    for(int i=0;i<24;++i) {
        const float a=Pi*i/12.f,dx=std::cos(a),dy=std::sin(a);
        const float inner=i%2?24.f:22.f;
        line(x+inner*dx,y+inner*dy,x+26*dx,y+26*dy,1.f,Champagne,.80f);
    }
    for(int i=0;i<3;++i) {
        const float start=-Pi*.5f+2*Pi*i/3.f+.046f,sweep=2*Pi/3.f-.092f;
        if(beat>i) arc(x,y,28,28,start,sweep*(beat>i+1?1.f:phase),2.7f,tone,.96f);
    }
    const float hand=2*Pi*remaining-Pi*.5f;
    shape(art::Solid,x+28*std::cos(hand),y+28*std::sin(hand),5,5,Ivory,1,hand+.25f*Pi);
    code(digits(beat),x,y+11.f,31.f,Ivory,.5f);
}

void Presentation::Impl::pause(const Game& g,bool muted) {
    const int width=context->window->GetWidth(),height=context->window->GetHeight();
    const auto view=pauseViewport(width,height);
    zoom=view.scale; originX=view.x; originY=view.y;
    rect(-originX/zoom,-originY/zoom,width/zoom,height/zoom,Ink,.71f);
    if(g.confirmingExit()) {
        const bool leave=g.exitPrompt==Game::ExitPrompt::Leave;
        consolePlate(Finish::Case,{402,211,476,292},1,0xffffff,19);
        panelEmblem(456,247,368);
        text(tr("飛行を終了しますか？","End this flight?"),640,303,34,Ivory,Type::Display,.5f);
        const auto& district=districts[std::clamp(g.sector,1,ExtraSector)-1];
        fitted(district.name.in(language),446,344,225,20,Paper);
        code(digits(g.player.score,8),832,344,23,Champagne,1);
        fitted(tr("この飛行を中断保存せずにタイトルへ戻ります。","Return to the title without saving this flight."),
               640,380,391,17,Paper,Type::Japanese,.5f);
        const auto choice=[&](MenuButton b,MenuCommand type,bool active,std::string_view caption) {
            consolePlate(active?Finish::Ceramic:hover==type?Finish::Lacquer:Finish::Blue,b);
            if(active) controlKey(b.x+15,b.y+13,65,ConfirmKey.label(device),false);
            fitted(caption,b.x+(b.width+(active?69:0))*.5f,b.y+33,b.width-(active?95:29),
                   19,active?0x311a10:Ivory,Type::Japanese,.5f);
        };
        choice(KeepFlightButton,MenuCommand::KeepFlight,!leave,tr("取り消す","Cancel"));
        choice(LeaveFlightButton,MenuCommand::LeaveFlight,leave,tr("終了する","Quit flight"));
        return;
    }
    const bool drillAction=g.drillIndex>=0 || (g.practice && g.canRevisitHit());
    const float h=drillAction || g.canCompareLine()?588.f:g.canRestart()?532.f:473.f;
    consolePlate(Finish::Case,{401,88,478,h},1,0xffffff,20);
    if(g.pausedByDisconnect) {
        pilotLamp(Fitting::Amber,471,129,21,g.settings.glow());
        text(tr("ゲームパッドの接続が切れました","Controller disconnected"),650,135,17,Gold,Type::Japanese,.5f);
    } else {
        fitting(Fitting::Wing,517,124,80);
        code("F L I G H T   P A U S E D",679,129,13,Champagne,.5f);
    }
    text(tr("一時停止","Paused"),640,176,40,Ivory,Type::Display,.5f);
    if(g.canReview()) reviewButton(g);
    else {
        consolePlate(Finish::Glass,PauseReviewButton,1,0xffffff,6);
        const auto mode=g.express.entered()?tr("90秒特急","Express 90"):g.training.testing()?tr("試験飛行","Test flight"):
                        g.training.active()?tr("飛行訓練","Flight school"):g.practice?tr("ステージ練習","Practice"):g.extra?"Extra":tr("本編","Campaign");
        fitted(mode,549,224,156,17,Champagne,Type::Japanese,.5f);
    }
    consoleSwitch(PauseOptionsButton,MenuCommand::OpenOptions,tr("設定","Setup"),{"O","RB"},false,17);
    consoleSwitch(ResumeButton,MenuCommand::Resume,tr("戦闘に戻る","Resume"),{"ESC","START"},true);
    const auto dest=g.training.testing()?tr("機体選択に戻る","Pilot select"):g.drillIndex>=0?tr("技選択に戻る","Pattern drills"):
        g.practice && !g.training.active() && !g.express.entered()?tr("面選択に戻る","Districts"):tr("タイトルへ","Title");
    consoleSwitch(PauseReturnButton,MenuCommand::ReturnToTitle,dest,{"Q","BACK"},false,19);
    brassRule(457,823,379);
    const auto stepper=[&](std::string_view label,std::string_view shortcut,int value,
                           MenuButton down,MenuButton up,MenuCommand less,MenuCommand more) {
        const float y=down.y+.5f*down.height;
        const auto row=less==MenuCommand::MusicDown?Setting::Music:Setting::Effects;
        const bool held=hover==settingCommand(row);
        code(label,480,y-2,17,Paper,.5f);
        text(shortcut,480,y+16,14,Champagne,Type::Japanese,.5f);
        consolePlate(Finish::Glass,{511,down.y,51,down.height},1,0xffffff,6);
        code(digits(value),536,y+7,21,held?Teal:Ivory,.5f);
        const auto step=[&](MenuButton b,MenuCommand command,bool plus,bool enabled) {
            const bool hot=enabled && hover==command;
            consolePlate(hot?Finish::Ceramic:enabled?Finish::Blue:Finish::Glass,b,enabled?1.f:.65f,0xffffff,6);
            const int tint=hot?Ink:enabled?Ivory:Muted;
            const float cx=b.x+b.width*.5f,cy=b.y+b.height*.5f;
            rect(cx-6,cy-1,12,2,tint);
            if(plus) rect(cx-1,cy-6,2,12,tint);
        };
        step(down,less,false,value>0);
        step(up,more,true,value<10);
        volumeFader(PauseVolumeRail,y,value,held);
    };
    stepper("BGM","← →",musicLevel,MusicDownButton,MusicUpButton,MenuCommand::MusicDown,MenuCommand::MusicUp);
    stepper("SE","↓ ↑",effectsLevel,EffectsDownButton,EffectsUpButton,MenuCommand::EffectsDown,MenuCommand::EffectsUp);
    muteSwitch(PauseMuteButton,muted,g.settings.glow());
    if(g.canRestart()) consoleSwitch(RestartPracticeButton,MenuCommand::RestartPractice,tr("同じ地点から再挑戦","Retry from start"),{"R","X"});
    if(g.canCompareLine()) consoleSwitch(PauseTechniqueButton,MenuCommand::ToggleGhost,
                                  g.bests.express.showGhost?tr("ゴースト ON","Ghost ON"):tr("ゴースト OFF","Ghost OFF"),{"T","Y"});
    else if(drillAction) techniqueButton(PauseTechniqueButton,g.drillIndex>=0 ? tr("技をやり直す","Retry drill") : practiceLabel(g.practiceJournal()[g.hitTechnique]));
}

void Presentation::Impl::districtCard(const Game& g) {
    constexpr float out=2.8f;
    const float t=g.sectorTime;
    if(t>=out || g.bossPhase!=0 || g.finale>0) return;
    const float a=(.70f+.30f*ease(t/.24f))*ease((out-t)/.5f);
    const int sector=std::clamp(g.sector,1,ExtraSector);
    const auto& brief=districts[sector-1];
    const float width=g.fieldWidth, middle=width*.5f;
    const float open=ease(t/.46f);
    const float y=districtCardY(width)-3.f-10.f*(1.f-open);
    const float w=std::min(492.f,width-12.f),h=std::min(85.f,w*.2f);
    const auto sign=stationSign(Board::Destination,middle,y,w,h,a);
    const float badge=h*.735f;
    const float start=middle-w*.5f+sign.inset;
    stationBadge(sector,start+badge*.45f,y,badge,a,(open-1.f)*.27f);
    const float faceX=start+badge+6.f;
    const float faceW=2*(middle-start)-badge-9.f;
    const float title=faceX+faceW*.5f;
    fitted(g.extra?"EXTRA   STAGE":"STAGE   "+digits(sector,2)+"   /   "+digits(FinalSector,2),
           title,y-h*.15f,faceW,13,brief.accent,Type::Mono,.5f,a);
    const float size=std::min(h*.38f,faceW/std::max(.1f,typeWidth(brief.name.in(language),1.f,Type::Display)));
    text(brief.name.in(language),title,y+h*.119f+size*.32f,size,Ivory,Type::Display,.5f,a);
}

void Presentation::Impl::techniqueWarning(const Game& g,const Enemy& enemy) {
    const bool training=g.drillIndex>=0;
    const auto& tell=enemy.tell;
    const bool newMove=isEncore(tell.signature.kind);
    if(!enemy.techniqueActive || (!training && enemy.volley!=0 && !(newMove && enemy.volley==1))) return;
    const float age=tell.progress*tell.duration;
    const float left=tell.duration-age;
    const bool shortTitle=newMove || tell.signature.orderedPreviewCount()>0;
    const float y=tell.nameY();
    // Do not sweep a sign across the fighter as the aim tracks. Reduce
    // its opacity while the player crosses the fixed display band.
    const float clear=ease((std::abs(g.player.pos.y-y)-42.f)/46.f);
    const auto kind=tell.signature.kind;
    const float light=ease(age/.10f)*(shortTitle?ease((AttackTell::ShortTitleTime-age)/.17f):1.f);
    const float alpha=clear*light*ease((left-.17f)/.16f);
    if(alpha<=0.f) return;
    const bool interceptor=enemy.kind==EnemyKind::Midboss;
    const auto& contact=interceptor?midbossFor(g.sector):bossFor(g.sector);
    const auto name=training ? g.practiceJournal()[g.drillIndex].name(language) : newMove ? techniqueName(tell.signature.kind,tell.signature.beats,language) :
                    phaseTitle(g.sector,interceptor?g.midbossPhase:g.bossPhase,interceptor,language);
    if(name.empty()) return;
    const float engraved=typeWidth(name,31,Type::Display);
    float centre=g.fieldWidth*.5f;
    float w=std::min(g.fieldWidth-10.f,std::clamp(engraved+194.f,332.f,470.f));
    if(kind==BossSignature::RouteSwitch && tell.signature.revisedSteps) {
        // The locked vertical track has bores 15 units either side of focus.
        // Affix the enamel plate to the wider platform and leave its rails clear.
        const float rail=tell.signature.focus.x;
        w=std::min(w,std::max(rail,g.fieldWidth-rail)-27.f);
        centre=rail>=g.fieldWidth*.5f?6.f+w*.5f:g.fieldWidth-6.f-w*.5f;
    }
    if(tell.besideRack()) {
        // Allow half a caption's worth of lateral drift plus the outboard wing.
        w=g.fieldWidth*(interceptor?.35f:.304f);
        centre=tell.leftCaption?6.f+w*.5f:g.fieldWidth-6.f-w*.5f;
    }
    const float h=std::clamp(w*.196f,42.f,56.f);
    const auto sign=stationSign(Board::Name,centre,y,w,h,alpha);
    const float usable=w-sign.inset*2.f-10.f;
    const float size=std::min(h*.555f,31.f*usable/std::max(1.f,engraved));
    for(float direction:{-1.f,1.f}) {
        const float lamp=std::min(14.f,sign.inset*.35f);
        const float x=centre+direction*(w*.5f-sign.inset+lamp);
        shape(art::Halo,x,y,3.9f*lamp,22,contact.accent,.52f*alpha*g.settings.glow());
        shape(art::Needle,x,y,1.8f*lamp,2.4f,contact.accent,.94f*alpha);
    }
    text(name,centre,y+size*.34f,size,Ivory,Type::Display,.5f,alpha);
}

void Presentation::Impl::bossWarning(const Game& g) {
    const float span=g.practice && g.practicePlan.direct() ? PracticeApproach+PracticeGuard-.15f :
                     g.sector==FinalSector ? 2.4f : 1.65f;
    // The visual timer can lag a fixed-step catch-up. The shield is the
    // last word on when the playfield must be free for the firing guides.
    if(g.bossPhase!=1 || g.finale>0 || g.phaseBreak<=0.f || bossClock>=span) return;
    const float a=ease(bossClock/.18f)*ease((span-bossClock)/.35f)*ease(g.phaseBreak/.25f);
    if(a<=0) return;
    const float width=g.fieldWidth, middle=width*.5f, y=FieldHeight*.42f;
    const auto& guardian=bossFor(g.sector);
    const float w=std::min(width-18.f,468.f),h=std::min(94.f,w*.228f);
    const auto sign=stationSign(Board::Stop,middle,y,w,h,a);
    const float face=w-2*sign.inset;
    const float swing=std::sin(2.f*Pi*bossClock);
    for(float side:{-1.f,1.f}) {
        const float lens=middle+side*(w*.5f-sign.lens);
        const float light=(.45f+.4f*swing*side)*a*g.settings.glow();
        shape(art::Halo,lens,y,h*1.52f,h*1.52f,0xff380d,.83f*light);
        shape(art::Halo,lens,y,h*.54f,h*.54f,0xffaa44,.93f*light);
        shape(art::Needle,lens,y,h*.86f,3,0xffcd80,.73f*light);
    }
    fitted("W A R N I N G",middle,y-2,face,26,Champagne,Type::Display,.5f,a);
    fitted(std::string(guardian.hull(language))+tr("  接近","  inbound"),middle,y+21,face,16,Ivory,Type::Japanese,.5f,a);
}

float Presentation::Impl::bossCutIn(const Game& g,float x,float y,float w,bool inField) {
    if(g.drillIndex>=0 || (g.screen!=Screen::Playing && g.screen!=Screen::Paused)) return 0.f;
    DialogueLine bark{};
    float elapsed=0.f, duration=3.6f;
    // The driver calls just after the flash. Keep the same transmission up as the ship climbs away.
    constexpr float tailClearTime=BossCoreBurstTime+.18f;
    const bool driverCalling=g.sector==FinalSector && (g.departure>0.f ||
        (g.finale>0.f && BossFinale-g.finale>=tailClearTime));
    if(driverCalling) {
        duration=BossFinale+DepartureDuration-tailClearTime;
        elapsed=g.departure>0.f?duration-g.departure:BossFinale-g.finale-tailClearTime;
    } else if(g.bossPhase==0 && g.midbossCleared()) {
        elapsed=g.sectorTime-g.interceptionTime();
        bark=dialogue::reports[g.sector-1].afterMidboss.in(language);
    } else if(g.midbossActive() || g.sector!=FinalSector) {
        // A new story line may stay on a side panel. In portrait play it
        // must be gone with the shield, before the next fan lights up.
        if(g.practice || g.finale>0.f || g.departure>0.f || (inField && g.phaseBreak<=0.f)) return 0.f;
        const auto cue=watchCall(g.sector,g.midbossActive(),g.midbossActive()?g.midbossPhase:g.bossPhase,
                                 g.story,g.pilot,language);
        if(!cue) return 0.f;
        bark=*cue;
        elapsed=bossClock;
        duration=inField?BossPhaseBreak:3.25f;
    } else {
        if(g.sector!=FinalSector || g.departure>0.f) return 0.f;
        const int total=bossFor(g.sector).phases;
        int index;
        if(g.finale>0) {
            index=3;
            elapsed=BossFinale-g.finale-.15f;
            duration=2.f;
        } else {
            if(g.bossPhase==1) index=0;
            else if(g.bossPhase==(total+1)/2) index=1;
            else if(g.bossPhase==total) index=2;
            else return 0.f;
            elapsed=bossClock-(index==0?2.1f:.25f);
            if(inField && index!=0) {
                if(g.phaseBreak<=0.f) return 0.f;
                duration=BossPhaseBreak-.25f;
            }
        }
        bark=bossLineFor(index,g.story,g.pilot,language);
    }
    if(elapsed<0.f || elapsed>=duration) return 0.f;
    const float a=ease(elapsed/.2f)*ease((duration-elapsed)/.35f);
    const float h=w<230?138.f:w<340?108.f:74.f;
    if(w<132 || a<=0) return 0.f;
    const auto reply=driverCalling?dialogue::reports[FinalSector-1].afterBoss[0].in(language):
        dialogue::RadioReply{speakerName(bark.speaker,language),bark.text};
    const int ink=driverCalling?Teal:speakerInk(bark.speaker);
    if(inField) rect(x,y,w,h,Ink,.88f*a);
    else consolePlate(Finish::Glass,{x,y,w,h},a,0xffffff,6);
    pilotLamp(Fitting::Amber,x+w-16,y+15,12,g.settings.glow(),a);
    text(reply.name,x+12,y+19,12,ink,Type::Japanese,0,a);
    // Reserve reading time even for a long English call in a 1.65s shield break.
    const float reading=revealSeconds(reply.text,language);
    const float rate=std::max(1.f,reading/(duration*.37f));
    const int shown=revealedCharacters(reply.text,elapsed*rate,language);
    float size=16.f;
    while(size>12.f && wrapped(reply.text,0,0,w-(english()?28.f:42.f),size,size+4.f,0)>h-49.f)
        size-=1.f;
    wrapped(reply.text,x+12,y+42,w-(english()?28.f:42.f),size,size+4.f,a,Paper,firstCharacters(reply.text,shown).size());
    return a;
}

#include "GuardianWreckVisuals.inl"

void Presentation::Impl::render(const Game& game,float dt,int best,bool muted) {
    language=game.settings.language;
    if(game.screen!=Screen::TechniqueSelect) techniquePreview.clear();
    if (!context || !context->window) return;
    const float w=static_cast<float>(context->window->GetWidth()),h=static_cast<float>(context->window->GetHeight());
    if(w<=0 || h<=0) return;
    dt=std::clamp(dt,0.f,.1f);
    clock+=dt;
    if(game.onRadio())
        tapePosition=game.radio.history && game.settings.shake()>0.f?
            std::lerp(tapePosition,float(game.radio.cursor),1.f-std::exp(-dt*18.f)):float(game.dialogueLine);
    reportAge=game.screen==renderedScreen?std::min(game.screen==Screen::SectorClear?10.f:1.f,reportAge+dt):0.f;
    if(game.screen==Screen::Title || game.screen==Screen::DifficultySelect) {
        const float target=game.screen==Screen::DifficultySelect?1.f:0.f;
        // A physical needle moves between the five detents. The active lamp
        // is instant, so a rapid selection is never ambiguous.
        const float demand=float(difficultyIndex(game.difficulty))/float(allDifficulties.size()-1);
        difficultyPressure=renderedScreen==Screen::DifficultySelect?
            std::lerp(difficultyPressure,demand,1.f-std::exp(-dt*22.f)):demand;
        if(renderedScreen!=Screen::Title && renderedScreen!=Screen::DifficultySelect) canopyFocus=target;
        else canopyFocus+=std::clamp(target-canopyFocus,-dt/.43f,dt/.43f);
    }
    renderedScreen=game.screen;
    if(game.screen!=Screen::Paused && game.reentryLeft<=0.f) {
        if(game.bossIntro.active() || (game.screen==Screen::Dialogue && !game.epilogue)) cinematicRainTime+=dt;
        for(auto& e:effects) {
            e.age+=dt;
        }
        std::erase_if(effects,[&](const auto& e){
            return e.age>=e.duration || (game.bossIntro.active() && e.type==EventKind::BossPhase);
        });
        withdrawnAge+=dt;
        if(withdrawnAge>=withdrawnEnd) withdrawn.clear();
        alarm=std::max(0.f,alarm-dt);
        gunFlare=std::max(0.f,gunFlare-dt);
        wingFlare=std::max(0.f,wingFlare-dt);
        wingOpening=std::clamp(wingOpening+(game.player.wingsReady?7.5f:-5.5f)*dt,0.f,1.f);
        powerFlash=std::max(0.f,powerFlash-dt);
        linkFlash=std::max(0.f,linkFlash-dt);
        extendFlash=std::max(0.f,extendFlash-dt);
        restockFlash=std::max(0.f,restockFlash-dt);
        chipFlash=std::max(0.f,chipFlash-dt);
        shake=std::max(0.f,shake-dt);
        bossClock+=dt;
    }
    const int phase=game.midbossActive()?-game.midbossPhase:game.bossPhase;
    if(phase!=seenBossPhase) { seenBossPhase=phase; bossClock=0; }
    zoom=std::min(w/1280.f,h/720.f);
    originX=(w-1280*zoom)*.5f; originY=(h-720*zoom)*.5f;
    quads.clear(); layer=0;
    constexpr float takeoffDissolve=.6f;
    const bool leavingStation=((dialogueScene==PrologueScene && game.sector==1) ||
        (dialogueScene==ExtraPrologueScene && game.extra)) && game.elapsed<takeoffDissolve &&
        (game.screen==Screen::Playing || game.screen==Screen::Paused);
    if(!game.options.open || game.options.bindings.visible()) inspection=Setting::Count;
    if(game.intermission.visible()) {
        intermissionPanel(game);
    } else if(game.review.open()) {
        contactReview(game);
    } else if(game.options.open) {
        if(game.screen==Screen::Paused && !game.bossIntro.active() && !practiceViewport(w,h).compact)
            field(game,best,0.f);
        settingsPanel(game,muted,dt);
    } else if(game.screen==Screen::Title) {
        title(game,best,muted);
    } else if(game.screen==Screen::ListeningRoom) {
        listeningRoom(game,muted);
    } else if(game.screen==Screen::DifficultySelect) {
        difficultySelect(game,best);
    } else if(game.screen==Screen::PilotSelect) {
        pilotSelect(game,dt);
    } else if(game.screen==Screen::PracticeSelect || game.screen==Screen::TechniqueSelect) {
        practiceSelect(game,dt);
    } else if(game.screen==Screen::PracticeClear || (game.screen==Screen::GameOver && game.practice)) {
        if(game.express.entered()) expressResult(game);
        else if(game.training.lesson==Lesson::Complete) trainingReport(game);
        else practiceResult(game);
    } else if(game.screen==Screen::Dialogue || game.screen==Screen::Prologue) {
        if(dialogueScene!=game.scene()) {
            dialogueScene=game.scene();
            dialogueEnteredAt=clock;
            if(game.screen==Screen::Prologue) stationReversedAt=-1.f;
            lastDialogueLine=-1;
        }
        const float age=clock-dialogueEnteredAt;
        dialogueOpacity=game.epilogue ? ease(age/1.1f) : ease((age-.16f)/.46f);
        if(!game.epilogue && game.screen==Screen::Dialogue) field(game,best,1.f-ease(age/.22f));
        dialogue(game,dt,dialogueOpacity);
    } else if(game.screen==Screen::SectorClear) {
        if(reportAge<.46f) field(game,best);
        sectorResult(game);
    } else if(game.screen==Screen::Victory || game.screen==Screen::GameOver) {
        modal(game,best);
    } else {
        field(game,best);
        if(leavingStation) {
            const float fade=1.f-ease(game.elapsed/takeoffDissolve);
            if(game.extra) observatoryBackdrop(fade,false);
            else prologueBackdrop(fade);
        }
        if(game.bossIntro.active() && dialogueScene==game.scene()) {
            const float outgoing=dialogueOpacity*(1.f-ease(game.bossIntro.progress()/RadioFadeEnd));
            if(outgoing>0.f) dialogue(game,0.f,outgoing);
        }
        if(game.screen==Screen::Paused) pause(game,muted);
    }
    if(game.screen!=Screen::Dialogue && game.screen!=Screen::Prologue && !game.bossIntro.active() && !leavingStation)
        dialogueScene=0;
    flush();
    if(dt<=.05f) prepareArtwork(game);
}

Presentation::Presentation() = default;
Presentation::~Presentation() = default;
void Presentation::initialize(Tsukino::ECS::Scene& scene) {
    impl_=std::make_unique<Impl>();
    impl_->init(scene);
}
bool Presentation::graphicsReady() const {
    // The normal renderer can fall back to its sprite atlas. A launch check
    // must also cover the real textures requested by the frames just drawn.
    return impl_ && !impl_->artworkFailed && impl_->atlas.IsValid() &&
        impl_->rainPipeline && impl_->rainQuad && impl_->rainConstants.IsValid() &&
        impl_->canopyPipeline && impl_->stationPipeline && impl_->stationConstants.IsValid() &&
        impl_->facadeDepthPipeline && impl_->facadePipeline && impl_->facadeConstants.IsValid() &&
        impl_->airframePipeline && impl_->airframeConstants.IsValid() &&
        std::all_of(impl_->airframeMeshes.begin(),impl_->airframeMeshes.end(),[](const auto& mesh){return bool(mesh.gpu);});
}
void Presentation::onEvent(const Event& event) { if(impl_) impl_->event(event); }
void Presentation::setHover(MenuCommand command,MenuCommand resultSelection,int point) {
    if(!impl_) return;
    impl_->hover=command;
    impl_->hoverMark=command==MenuCommand::None?-1:point;
    impl_->resultSelection=resultSelection;
}
void Presentation::setControls(PromptDevice device,bool fullscreen,MenuCommand pressed) {
    if(!impl_) return;
    impl_->device=device;
    impl_->fullscreen=fullscreen;
    impl_->pressedKey=pressed;
}
void Presentation::setLevels(int music,int effects) {
    if(impl_) {
        impl_->musicLevel=std::clamp(music,0,10);
        impl_->effectsLevel=std::clamp(effects,0,10);
    }
}
void Presentation::draw(const Game& game,float realDeltaSeconds,int bestScore,bool muted) {
    if(impl_) impl_->render(game,realDeltaSeconds,bestScore,muted);
}
} // namespace neon
