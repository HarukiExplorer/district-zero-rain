#pragma once

#include "BossBarrage.hpp"
#include "TechniqueNames.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace neon::art {

// A pair of transmitters can outlive the next formation. Six distinct
// stamps cover the five simultaneous banks in the mirror district. The
// numerical address is still the sole authority for damage and recall.
struct Stripe { float x,y,xx,yy; };
struct Stamp { unsigned shell,trim; Stripe strokes[4]; int count; float radius; };
constexpr Stamp stamps[]{
    {0xd37ae8,0x91eeff,{{-.63f,-.34f,.63f,-.34f}},1,.14f},
    {0xee745b,0xffed9c,{{-.61f,-.31f,0,-.48f},{0,-.48f,.61f,-.31f},
                        {-.61f,.37f,0,.20f},{0,.20f,.61f,.37f}},4,.104f},
    {0x5c94ef,0xffbee8,{{-.49f,.48f,.49f,-.48f}},1,.144f},
    {0xf36a93,0xb2ffcd,{{-.33f,-.58f,-.33f,.58f},{.33f,-.58f,.33f,.58f}},2,.115f},
    {0x42bdba,0xffd492,{{-.56f,-.25f,0,.34f},{0,.34f,.56f,-.25f}},2,.14f},
    {0xf39140,0xe2ceff,{{-.47f,-.46f,.47f,.46f},{-.47f,.46f,.47f,-.46f}},2,.11f}
};
constexpr int RelayBands=static_cast<int>(std::size(stamps));
constexpr int bandIndex(std::uint32_t id) { return id ? (id-1)%RelayBands : 0; }
constexpr unsigned relayTrim(std::uint32_t id) { return stamps[bandIndex(id)].trim; }
constexpr unsigned relayBody(std::uint32_t id) { return stamps[bandIndex(id)].shell; }
inline bool printedBand(float x,float y,const Stamp& mark) {
    for(int i=0;i<mark.count;++i) {
        const auto [a,b,c,d]=mark.strokes[i];
        const float dx=c-a,dy=d-b;
        const float t=std::clamp(((x-a)*dx+(y-b)*dy)/(dx*dx+dy*dy),0.f,1.f);
        const float rx=x-a-t*dx,ry=y-b-t*dy;
        if(rx*rx+ry*ry<mark.radius*mark.radius) return true;
    }
    return false;
}

// One texture keeps the entire bullet field, rain and geometric HUD in a single batch.
constexpr int SignaturePalettes = static_cast<int>(BossSignature::FirstLight) + 1;
constexpr int CrossfirePalette = SignaturePalettes + RelayBands;
constexpr int FirstDistrictPalette = CrossfirePalette + 1;
constexpr int ProjectilePalettes = FirstDistrictPalette + 6;
enum Tile { Solid, Disc, Ring, Halo, FadeX, FadeY, Needle, Gem,
            Scout, Lancer, Relay, Fighter, Crown, Chev, Trail, Rim, Headlamp, GunSocket, Vapour, Jet,
            ShieldGlass, ShieldLip, GrazeLens, WingMark, RainLight, ForkLight,
            Diffraction, Bloom, Pressure, Oscillation, SplitCrest, GlassLeaf,
            FirstProjectile, Count = FirstProjectile + ProjectilePalettes * 3 };
constexpr int Cell = 96;
constexpr int Columns = 8;
// Each round owns five filtered patches in a 96 x 50 strip. One clear texel
// around every patch protects adjacent palettes on rotated sprite samples.
// Fixed-size HUD tiles and long additive trails stay at their original scale.
struct Patch { int x,y,side; };
constexpr Patch lenses[]{{1,1,48},{51,1,24},{77,1,16},{51,27,12},{65,27,8}};
constexpr int Width=Columns*Cell;
constexpr int BaseHeight=Cell*((FirstProjectile+Columns-1)/Columns);
constexpr int StripHeight=50;
constexpr int Height=BaseHeight+StripHeight*((Count-FirstProjectile+Columns-1)/Columns);
constexpr Patch lensArea(Tile id,Patch lens) {
    const int n=id-FirstProjectile;
    return {n%Columns*Cell+lens.x,BaseHeight+n/Columns*StripHeight+lens.y,lens.side};
}
constexpr Patch patch(Tile id,float diameter) {
    if(id<FirstProjectile) return {id%Columns*Cell+1,id/Columns*Cell+1,Cell-2};
    // About 1.5 texels per screen pixel keeps a single-pixel outline
    // between crossing volleys after the sprite sampler's bilinear pass.
    const float target=1.5f*diameter;
    return lensArea(id,lenses[target<9.8f?4:target<13.8f?3:target<19.6f?2:target<34.f?1:0]);
}
constexpr float RimRadius = .94f;
constexpr float ShieldRadius = .884f;
constexpr float GrazeRadius = .75f;
static_assert(Cell==2*lenses[0].side);
struct Point { float x, y; };


constexpr unsigned relayRoundInk(BulletKind kind,std::uint32_t relayId) {
    // The orbital carrier and its interleaved response retain their hull's
    // register marks. A separate inner colour keeps two crossing contours legible.
    return kind==BulletKind::Diamond ? relayTrim(relayId) : relayBody(relayId);
}

constexpr unsigned crossfireInk(BulletKind kind) {
    return kind==BulletKind::Needle ? 0xae98ff : kind==BulletKind::Diamond ? 0xff9364 : 0xff6e85;
}

constexpr Tile projectileTile(BulletKind kind, BossSignature signature, std::uint32_t relayId, bool crossfire=false,
                              int district=0) {
    int palette=static_cast<int>(signature);
    if(signature==BossSignature::None && district>=1 && district<=6) palette=FirstDistrictPalette+district-1;
    if(relayId) palette=SignaturePalettes+bandIndex(relayId);
    if(crossfire) palette=CrossfirePalette;
    return static_cast<Tile>(FirstProjectile + static_cast<int>(kind)*ProjectilePalettes + palette);
}

// Needle, orb, diamond. Keep the gun's principal colour on the rounds
// forming the body of a figure and use a contrasting ink for the answer.
constexpr unsigned districtInk(BulletKind kind,int district) {
    constexpr unsigned inks[][3]{
        {0xff9678,0xf46d6d,0xffc35e}, // crossing lamps and red enamel
        {0xbdb5ff,0x8eb9f2,0xffbb77}, // blue steel and copper wire
        {0xef86d6,0xb299ff,0x84cfff}, // carrier and echo
        {0x87cbf4,0x77abc9,0xffc088}, // current and brass valves
        {0xff94a2,0xe577a3,0xffc76a}, // sealing wax and gold leaf
        {0xc0a4ff,0x9bdcff,0xffac64}, // starlight, orbital ice and amber
    };
    return inks[std::clamp(district,1,6)-1][static_cast<int>(kind)];
}
constexpr unsigned mixRgb(unsigned from,unsigned to,float fraction);

constexpr unsigned projectileInk(BulletKind kind, BossSignature signature) {
    constexpr std::array<unsigned,SignaturePalettes> signatures{
        0,0xff9257,0xffcb76,0xd0a4ff,0xffb571,0xff79b2,
        0xa9a1ff,0xff93dd,0x8bd2fa,0x9de6bb,0xffa759,0xff827d,
        0xca98ff,0xffa6cf,0x83c7ff,0xffbc78,0xffce99,0xe9a9ff,0xffa8c6,0xff765d,0xffcf75,
        0xffb966,0x9cddff,
        0xffa865,0xff8267,0xffcd75,0xffce78,0xffbc91,0xffa766,
        0xa7dfff,0x9ac9ff,0xffbb88,0xe6adff,0xc0adff,0xfa92d4,
        0xc0e391,0x8ed3fa,0xffcb87,0xffa582,0xfa927f,0xffbf67,
        0xffa653,0xffce83,0xd3a3ff,0x77ceff,0xff9eb9,
        0x8ce0ff,0xb8acff,0x82f3df,0xffa7ca,0xb1dbff,
        0xffc582,0xb2c4ff,0xe9a9ff,0xffb681,0x97eed7,0xffd284,0xaabaff,0xf0aaef,0xa9e6ff,0xffc796
    };
    if(signature==BossSignature::ScissorDive && kind==BulletKind::Needle) return 0xff776c;
    if(signature==BossSignature::ValveWake && kind==BulletKind::Diamond) return 0x91f0cd;
    if(signature==BossSignature::BinaryStar)
        return kind==BulletKind::Diamond ? 0xffac64 : 0x9bdcff;
    if (signature != BossSignature::None) {
        const auto index=static_cast<int>(signature);
        const unsigned primary=signatures[index];
        if(kind==BulletKind::Orb) return primary;
        return mixRgb(primary,districtInk(kind,signatureEntries[index].sector),
                      kind==BulletKind::Diamond ? .77f : .40f);
    }
    return kind == BulletKind::Orb ? 0xff5398 : kind == BulletKind::Diamond ? 0xffa144 : 0xeb89ff;
}

constexpr unsigned mixRgb(unsigned from, unsigned to, float fraction) {
    const auto channel = [=](int shift) {
        const float first = static_cast<float>((from >> shift) & 255);
        const float last = static_cast<float>((to >> shift) & 255);
        return static_cast<unsigned>(std::lerp(first, last, fraction) + .5f) << shift;
    };
    return channel(16) | channel(8) | channel(0);
}

constexpr unsigned paletteInk(BulletKind kind,int palette) {
    if(palette>=FirstDistrictPalette) return districtInk(kind,palette-FirstDistrictPalette+1);
    if(palette==CrossfirePalette) return crossfireInk(kind);
    if(palette>=SignaturePalettes) return relayRoundInk(kind,palette-SignaturePalettes+1);
    return projectileInk(kind,static_cast<BossSignature>(palette));
}
inline constexpr auto projectileInks=[] {
    std::array<unsigned,ProjectilePalettes*3> inks{};
    for(int i=0;i<static_cast<int>(inks.size());++i)
        inks[i]=paletteInk(static_cast<BulletKind>(i/ProjectilePalettes),i%ProjectilePalettes);
    return inks;
}();
constexpr unsigned projectileTileInk(Tile tile) { return projectileInks[tile-FirstProjectile]; }

// Lift dark district colours and concentrate the pigment at the edge.
// The luminous centre carries the value contrast independently of hue.
constexpr unsigned enamel(unsigned ink) {
    const auto peak=std::max({ink>>16,(ink>>8)&255,ink&255});
    const auto channel=[&](int shift){
        const int delta=int(peak)-int((ink>>shift)&255);
        return unsigned(std::max(0,255-(255-int(peak))/4-17*delta/12))<<shift;
    };
    return channel(16)|channel(8)|channel(0);
}
inline constexpr auto enamels=[] {
    auto result=projectileInks;
    for(auto& pigment:result) pigment=enamel(pigment);
    return result;
}();

// Painted once at startup. A dark shell separates adjacent rounds and keeps
// the illuminated charge visible over lamps, player fire and white explosions.
inline unsigned projectilePixel(Tile tile, float x, float y) {
    const int index = tile - FirstProjectile;
    const auto kind = static_cast<BulletKind>(index / ProjectilePalettes);
    const int palette = index % ProjectilePalettes;
    const bool crossfire=palette==CrossfirePalette;
    const int district=palette>=FirstDistrictPalette ? palette-FirstDistrictPalette+1 : 0;
    const int relay=palette>=SignaturePalettes && palette<CrossfirePalette ? palette-SignaturePalettes+1 : 0;
    const auto signature=palette<SignaturePalettes?static_cast<BossSignature>(palette):BossSignature::None;
    const unsigned ink=projectileTileInk(tile);
    const bool orb = kind == BulletKind::Orb, facet = kind == BulletKind::Diamond;
    const float ax = std::abs(x), ay = std::abs(y);
    // The orb is a round lens, the diamond has flat cut faces, and the dart
    // tapers toward its nose (positive local Y follows its flight direction).
    float edge = orb ? std::sqrt(x*x + y*y) :
                       facet ? (ax + ay)*.94f : std::sqrt(x*x*(1.f+.65f*y) + y*y);
    // Glass beads end in six flat faces. Type slugs carry legible squared
    // shoulders even at the sprite's small on-screen size.
    if(signature==BossSignature::BlockToken && facet)
        edge=std::max({ax,-y,.86f*ax+y});
    else if ((district==5 && facet) || signature == BossSignature::RoseWindow || signature == BossSignature::Oculus || signature==BossSignature::Signet)
        edge = std::max(ay, .87f*ax + .50f*ay);
    else if (signature == BossSignature::Palimpsest || signature == BossSignature::PhaseKey ||
             signature == BossSignature::CarbonCopy || signature == BossSignature::BlockToken ||
             signature == BossSignature::Quire || signature == BossSignature::Rubric || signature == BossSignature::Coda ||
             (signature>=BossSignature::TicketPunch && signature<=BossSignature::FareFold) ||
             signature==BossSignature::Catalogue || signature==BossSignature::Meridian)
        edge = std::max({ax,ay,.73f*(ax+ay)});
    else if(signature==BossSignature::SplitPrism || signature==BossSignature::FirstLight)
        edge = std::max(ay,.87f*ax+.50f*ay);
    else if(!orb && !facet)
        edge=std::max(edge,y+.75f*ax);
    const float alpha = std::clamp((.94f-edge)*Cell*.5f+.5f,0.f,1.f);
    if (alpha == 0.f) return 0;
    const unsigned shell=mixRgb(0x040a1c,ink,.09f);
    unsigned paint=shell;
    if (edge < .73f) {
        // Keep the plate in the gun's colour. Round glass catches a cool
        // rim, diamonds carry four cuts and needles light up at the nose.
        const float dx=x+(orb?.045f:0.f),dy=y+(orb?.05f:facet?0.f:-.13f);
        const float core=facet?std::max(.74f*ax,ay)+.42f*std::min(ax,ay):
                         std::sqrt(dx*dx*(orb?1.f:1.55f)+dy*dy);
        const float bevel=orb ? std::clamp(.65f+1.15f*(x+y),0.f,1.f) :
                          facet ? (x<0.f ? (y<0.f?.35f:1.f) : (y<0.f?.04f:.68f)) :
                                  std::clamp(.53f-.82f*x+y*.62f,0.f,1.f);
        paint=mixRgb(enamels[index],0xffffff,.09f*bevel);
        if(edge>.55f)
            paint=mixRgb(paint,shell,std::clamp((edge-.55f)*3.0f*(1.f-bevel),0.f,1.f));
        const float hot=std::clamp(((facet?.425f:.48f)-core)*5.1f,0.f,1.f);
        paint=mixRgb(paint,0xfffef6,hot);
        // A small isolated upper reflection reads even when the centre
        // is crossed by a relay's registration marks.
        if(orb && x<-.1f && y<-.1f && edge>.47f && edge<.62f) paint=mixRgb(ink,0xffffff,.66f);
        if (crossfire && std::abs(y+.35f-.46f*ax)<.13f)
            paint=shell;
        else if (district==2 && !orb && std::abs(y+.25f-.70f*ax)<.095f)
            paint=mixRgb(ink,0xfff9ec,.76f);
        else if (district==3 && orb && std::abs(edge-.58f)<.075f)
            paint=mixRgb(shell,ink,.88f);
        else if (district==5 && facet && std::abs(x+.23f)<.07f && ay<.42f)
            paint=mixRgb(ink,0xffefd2,.75f);
        else if (signature == BossSignature::RoseWindow && core>.42f && x>.19f)
            paint = mixRgb(paint,0xe74968,.56f);
        else if (signature==BossSignature::BlockToken) {
            // A brass cab points down local +Y. Twin marker lamps stay
            // either side of a bright rivet, never across the live centre.
            if(facet) {
                if(y+.86f*ax>.40f) paint=0xffed93;
                if(y<-.37f && ax<.55f) paint=0xf7933e;
            } else if(ax>.44f && ay<.15f) paint=0xffefb4;
        }
        else if (signature==BossSignature::WakeShadow && std::abs(y-.40f+.8f*ax)<.11f)
            paint=0xfff4cf;
        else if (signature==BossSignature::RelayMute && std::abs(core-.45f)<.09f)
            paint=shell;
        else if (signature==BossSignature::FloodLock && std::abs(ay-.32f)<.08f)
            paint=0xc9f8ff;
        else if (signature==BossSignature::CarbonCopy && (std::abs(x+.32f)<.08f || std::abs(y-.32f)<.08f))
            paint=shell;
        else if (signature==BossSignature::Catalogue && std::abs(ay-.39f)<.09f && ax<.46f)
            paint=shell;
        else if ((signature==BossSignature::BinaryStar || signature==BossSignature::Syzygy) &&
                 std::abs(ax-.28f)<.12f && ay<.12f)
            paint=0xfff8ed;
        else if ((signature==BossSignature::Saros || signature==BossSignature::Occultation) &&
                 std::abs((x-.20f)*(x-.20f)+y*y-.22f)<.085f && x<.24f)
            paint=shell;
        else if ((signature==BossSignature::SolarWind || signature==BossSignature::FirstLight) &&
                 std::abs(y+.30f-.65f*ax)<.12f)
            paint=0xfff6d9;
        else if(isObservatoryArt(signature) && (orb ? std::abs(edge-.49f)<.075f : ax+ay*.5f<.115f))
            paint=orb ? shell : 0xffffef;
        else if (signature == BossSignature::Palimpsest && y > .42f)
            paint = mixRgb(paint,0x571f41,.58f);
        else if ((signature == BossSignature::Doppler || signature == BossSignature::PhaseKey) && std::abs(y+.39f)<.09f)
            paint = 0xf9deff;
        else if ((signature == BossSignature::Siphon || signature == BossSignature::Breakwater || signature == BossSignature::ValveWake) && std::abs(y-.43f+.44f*ax)<.11f)
            paint = 0xf1fdff;
        else if ((signature == BossSignature::Quire || signature == BossSignature::Rubric || signature == BossSignature::Coda) &&
                 std::abs(y+.52f-.42f*x)<.12f)
            paint = 0x80374d;
        else if ((signature == BossSignature::Pendulum || signature == BossSignature::Oculus) && std::abs(edge-.62f)<.075f)
            paint = 0xffe9bb;
        else if(signature>=BossSignature::TicketPunch && signature<=BossSignature::FareFold && x>.43f && std::abs(y)<.19f)
            paint = shell;
        else if(signature>=BossSignature::ForkProngs && signature<=BossSignature::Overtone && std::abs(ay-.43f)<.08f)
            paint = 0xffedff;
        else if(signature>=BossSignature::Bobline && signature<=BossSignature::Mooring && std::abs(y-.39f)<.12f)
            paint = 0xfff1d3;
        else if (relay && printedBand(x,y,stamps[relay-1]))
            paint=relayTrim(relay);
    }
    return (paint << 8) | static_cast<unsigned>(alpha*255.f+.5f);
}

inline bool inside(float x, float y, std::initializer_list<Point> vertices) {
    bool result = false;
    auto previous = *(vertices.end() - 1);
    for (const auto current : vertices) {
        if ((previous.y > y) != (current.y > y) &&
            x < (current.x - previous.x) * (y - previous.y) / (current.y - previous.y) + previous.x) {
            result = !result;
        }
        previous = current;
    }
    return result;
}

inline std::uint32_t craft(Tile tile, float x, float y) {
    // Half-hulls mirrored about their keel, painted from silhouette to navigation lights.
    x = std::abs(x);
    unsigned color = 0;
    const auto panel = [&](unsigned ink, std::initializer_list<Point> points) {
        if (inside(x, y, points)) color = (ink << 8) | 255;
    };
    if (tile == GunSocket) {
        // Portable induction yoke: an armoured breech, copper winding and
        // two open steel guides. Their tips are at +.84 in the firing axis.
        panel(0x101923, {{0,-.86f},{.51f,-.86f},{.84f,-.57f},{.84f,-.16f},{.60f,.13f},
                         {.53f,.84f},{.23f,.84f},{.19f,.17f},{0,.08f}});
        panel(0x5a6b78, {{0,-.72f},{.46f,-.72f},{.66f,-.51f},{.62f,-.28f},{.35f,-.16f},{0,-.25f}});
        panel(0xacb5b4, {{.06f,-.64f},{.45f,-.64f},{.60f,-.49f},{.33f,-.43f},{.06f,-.48f}});
        panel(0xa47c59, {{.10f,-.29f},{.40f,-.20f},{.39f,.05f},{.10f,-.03f}});
        panel(0x85939b, {{.39f,-.04f},{.62f,-.12f},{.49f,.78f},{.28f,.78f}});
        panel(0xd0cfbf, {{.32f,.60f},{.49f,.60f},{.47f,.76f},{.29f,.76f}});
    } else if (tile == Scout) {
        panel(0x142733, {{0,-.69f},{.32f,-.55f},{.72f,-.86f},{.95f,-.42f},{.75f,.26f},{.38f,.38f},{0,.92f}});
        panel(0x6e92a1, {{.17f,-.20f},{.72f,-.80f},{.86f,-.43f},{.61f,.13f},{.30f,.25f}});
        panel(0xbde2e3, {{.28f,-.16f},{.72f,-.72f},{.73f,-.55f},{.47f,-.12f}});
        panel(0x32404f, {{0,-.66f},{.27f,-.37f},{.28f,.24f},{0,.80f}});
        panel(0xff778b, {{0,-.32f},{.16f,-.20f},{.11f,.23f},{0,.41f}});
        panel(0xffcdb2, {{.63f,.03f},{.76f,-.17f},{.71f,.06f},{.51f,.25f}});
    } else if (tile == Lancer) {
        panel(0x1c263d, {{0,-.83f},{.13f,-.73f},{.31f,-.15f},{.75f,-.61f},{.92f,-.55f},{.62f,.32f},{.20f,.43f},{0,.95f}});
        panel(0x9fa4c9, {{.17f,.09f},{.76f,-.54f},{.79f,-.38f},{.53f,.22f},{.25f,.39f}});
        panel(0x515d85, {{0,-.74f},{.16f,-.42f},{.19f,.30f},{0,.80f}});
        panel(0xe89aef, {{0,-.39f},{.10f,-.18f},{.09f,.24f},{0,.47f}});
        panel(0xffe1ae, {{.51f,.02f},{.72f,-.31f},{.60f,.03f},{.42f,.23f}});
    } else if (tile == Relay || tile == Crown) {
        panel(0x233340, {{0,-.76f},{.34f,-.64f},{.53f,-.60f},{.84f,-.34f},{.94f,.36f},{.73f,.57f},{.46f,.22f},{.24f,.62f},{0,.79f}});
        panel(0x768c97, {{.28f,-.43f},{.56f,-.52f},{.78f,-.29f},{.81f,.15f},{.63f,.30f},{.44f,.06f}});
        panel(0xc8b8ac, {{.47f,-.39f},{.62f,-.40f},{.72f,-.22f},{.54f,-.21f}});
        panel(0xdb735a, {{.55f,-.12f},{.76f,-.02f},{.77f,.13f},{.58f,.02f}});
        panel(0x455a6c, {{0,-.68f},{.29f,-.42f},{.35f,.15f},{.14f,.52f},{0,.68f}});
        panel(0xfd805b, {{0,-.30f},{.18f,-.14f},{.15f,.19f},{0,.38f}});
        panel(0xffefd5, {{0,-.18f},{.09f,-.03f},{0,.14f}});
    } else {
        panel(0x386f84, {{0,-.97f},{.19f,-.44f},{.30f,-.14f},{.88f,.47f},{.92f,.70f},{.38f,.52f},{.18f,.85f},{0,.65f}});
        panel(0xb3e5e2, {{0,-.91f},{.13f,-.40f},{.15f,.44f},{0,.58f}});
        panel(0x8fb5ca, {{.23f,-.12f},{.80f,.47f},{.81f,.56f},{.32f,.34f}});
        panel(0x06d9db, {{0,-.39f},{.08f,-.20f},{.07f,.16f},{0,.25f}});
        panel(0xff715c, {{.45f,.18f},{.66f,.38f},{.51f,.36f}});
    }
    return color;
}

// Supersample the same inset as a full cell. Filter in premultiplied,
// approximately linear light, then put straight RGBA back for SpriteBatch.
// Empty texels cannot darken a partially covered luminous edge.
inline void paintLenses(std::vector<std::uint8_t>& pixels,Tile tile) {
    const auto offset=[](Patch p,int x,int y){return ((p.y+y)*Width+p.x+x)*4;};
    const auto write=[&](Patch p,int scale,auto sample) {
        for(int y=0;y<p.side;++y) for(int x=0;x<p.side;++x) {
            unsigned red=0,green=0,blue=0,coverage=0;
            for(int sy=y*scale;sy<(y+1)*scale;++sy) for(int sx=x*scale;sx<(x+1)*scale;++sx) {
                const auto rgba=sample(sx,sy);
                const unsigned a=rgba&255u, r=rgba>>24, g=(rgba>>16)&255u, b=(rgba>>8)&255u;
                red+=r*r*a; green+=g*g*a; blue+=b*b*a; coverage+=a;
            }
            if(!coverage) continue;
            const int i=offset(p,x,y);
            const auto channel=[&](unsigned sum){return std::uint8_t(std::sqrt(float(sum)/coverage)+.5f);};
            pixels[i]=channel(red);
            pixels[i+1]=channel(green);
            pixels[i+2]=channel(blue);
            pixels[i+3]=std::uint8_t((coverage+scale*scale/2)/(scale*scale));
        }
    };
    const Patch source=lensArea(tile,lenses[0]);
    write(source,2,[&](int x,int y){
        constexpr auto position=[](int v){return ((v+.5f)*2/Cell-1.f)*((Cell-2.f)/Cell);};
        return projectilePixel(tile,position(x),position(y));
    });
    for(const auto lens:lenses) if(lens.side!=source.side) {
        write(lensArea(tile,lens),source.side/lens.side,[&](int x,int y) {
            const int i=offset(source,x,y);
            return (unsigned(pixels[i])<<24) | (pixels[i+1]<<16) | (pixels[i+2]<<8) | pixels[i+3];
        });
    }
}

inline std::vector<std::uint8_t> pixels() {
    std::vector<std::uint8_t> out(Width * Height * 4, 0);
    for (int tileId = 0; tileId < FirstProjectile; ++tileId) {
        const auto tile = static_cast<Tile>(tileId);
        for (int py = 0; py < Cell; ++py) for (int px = 0; px < Cell; ++px) {
            const float x = (px + .5f) * 2 / Cell - 1, y = (py + .5f) * 2 / Cell - 1;
            const float r = std::sqrt(x*x + y*y);
            const auto edge = [](float distance) { return std::clamp(distance * (Cell*.5f) + .5f, 0.f, 1.f); };
            float alpha = 1.f;
            unsigned rgb = 0xffffff;
            switch (tile) {
            case Diffraction: {
                // Two fine streaks with an exposed centre, feathering to
                // transparent tips. The sprite may be stretched anamorphically.
                const float ax=std::abs(x),ay=std::abs(y);
                const float u=std::max(0.f,1.f-std::max(ax,ay));
                const float rays=.068f+.14f*u*u;
                const float spine=std::max(0.f,1.f-std::min(ax,ay)/rays);
                const float core=std::max(0.f,1.f-r*3.7f);
                alpha=std::min(1.f,core*core+spine*spine*u*1.85f);
                break;
            }
            case Bloom: {
                // An enamel edge on each of six nested amber petals.
                const float phase=std::atan2(y,x)*6.f;
                const float rim=.67f+.25f*std::cos(phase);
                const float lip=edge(.023f-std::abs(r-rim));
                const float inner=edge(.013f-std::abs(r-.74f*rim));
                const float flame=std::clamp(1.f-(rim-r)*2.1f,0.f,1.f);
                const float glow=flame*flame*edge(rim-r);
                alpha=std::max({lip*.94f,inner*.68f,glow*.62f});
                rgb=mixRgb(0xf04c15,0xffefb0,lip*.78f+inner*.22f);
                break;
            }
            case Pressure: {
                // A narrow wave front followed by a fainter inward reflection.
                const float d=RimRadius-r;
                const float lip=edge(.017f-std::abs(d));
                const float wake=std::max(0.f,1.f-std::abs(d-.065f)*5.6f);
                const float echo=edge(.012f-std::abs(d-.205f));
                alpha=std::max({lip,.49f*wake*wake,.35f*echo})*edge(d+.021f);
                break;
            }
            case Oscillation: {
                // One half cycle, pinned at both ends. Fitting an integral
                // number of cells to the chord puts nodes at both contacts.
                const float s=std::max(0.f,std::cos(1.57079633f*x*Cell/(Cell-2)));
                const float dist=std::abs(std::abs(y)-.78f*s);
                const float veil=std::max(0.f,1.f-5.4f*dist);
                alpha=std::max(edge(.038f-dist),.65f*veil*veil);
                break;
            }
            case SplitCrest: {
                // Two thin, folded facets of a water drop. They separate
                // along the wave tangent. No round centre survives.
                const float s=(std::abs(x)-.13f)/.80f;
                if(s<=0.f || s>=1.f) { alpha=0.f; break; }
                const float mid=.12f-.36f*s+.54f*s*s;
                const float spread=.68f*std::min(3.7f*s,1.29f*(1.f-s));
                const float d=std::abs(y-mid);
                const float keel=edge(.092f-std::abs(y-mid-.34f*spread));
                const float lip=edge(.056f-std::abs(d-spread*.83f));
                alpha=edge(spread-d)*std::max({keel,.80f*lip,.40f-.26f*s});
                break;
            }
            case GlassLeaf: {
                // One loose 60 degree plate. Local +X points away from
                // the reactor. The milled edges catch more light than
                // the bevel and the transparent, curved body of the glass.
                const float v=std::abs(y);
                const float outside=.87f-.89f*v*v;
                const float inside=std::max(-.53f-1.13f*v*v,5.1f*v-4.04f);
                const float d=std::min(outside-x,x-inside);
                const float rail=edge(.042f-std::abs(d-.055f));
                const float chamfer=edge(.04f-std::abs(outside-x-.30f));
                const float flash=std::clamp(1.f-3.f*std::abs(y-.41f-.14f*x),0.f,1.f);
                const float body=.13f+.21f*flash+.23f*flash*flash;
                alpha=edge(d)*std::max({rail,chamfer*.74f,body});
                break;
            }
            case GrazeLens: {
                // About one field unit of feathering. Keep the centre
                // open so players see their craft as well as the hit dot.
                const float distance=r-GrazeRadius;
                const float rim=std::clamp(1.f-std::abs(distance+.042f)*10.f,0.f,1.f);
                const float light=std::clamp(.5f-y*.58f,0.f,1.f);
                const auto sea=mixRgb(0x17cccb,0xa7ffeb,light);
                rgb=mixRgb(0x041425,sea,std::clamp((rim-.33f)*2.7f,0.f,1.f));
                alpha=std::clamp((.134f-std::abs(distance+.042f))*19.f,0.f,.95f);
                break;
            }
            case WingMark: {
                // The tips curl around the outer edge of the focus ring.
                const float dx=std::abs(x);
                alpha=std::min(std::clamp((1.f-dx)*6.f,0.f,1.f),
                               std::clamp((.72f-std::abs(y+.20f-.48f*x*x))*3.f,0.f,1.f));
                break;
            }
            case ShieldGlass:
            case ShieldLip: {
                // The annulus is sampled once at startup. Keep the hub and
                // the six seams clear so that neither the pilot's aim nor
                // the moving hull is hidden by a solid disk.
                const float rim=r-ShieldRadius;
                if(r<.45f || rim>.059f) { alpha=0.f; break; }
                const float sector=std::abs(std::cos(3.f*std::atan2(y,x)));
                const float plate=edge((sector-.10f)*r/3.f);
                if(tile==ShieldLip) {
                    // The sector on the right is repeated in opposing pairs.
                    alpha=x>.86f*r ? plate*edge(.016f-std::abs(rim)) : 0.f;
                    break;
                }
                const float band=edge(.042f-std::abs(rim));
                const float depth=std::clamp((r-.45f)/.40f,0.f,1.f);
                const float glass=rim<0.f ? depth*depth*depth : 0.f;
                const float glint=edge(.016f-std::abs(rim));
                const float bevel=edge(.011f-std::abs(rim+.065f));
                const float edgeLight=std::clamp(.82f*glint+.52f*bevel,0.f,1.f);
                rgb=mixRgb(mixRgb(0x42ccf2,0x06192e,band),0xc4ffff,edgeLight);
                alpha=plate*std::max({.28f*glass*(1.f-band),.87f*band,.42f*bevel});
                break;
            }
            case Disc: alpha = edge(.94f - r); break;
            case Ring: alpha = edge(.94f - r) * edge(r - .80f); break;
            case Rim: alpha = edge(.013f - std::abs(r-RimRadius)); break;
            case Halo: alpha = std::pow(std::max(0.f, 1.f - r*r), 3.4f); break;
            case RainLight: case ForkLight: {
                // A glass filament inside a softer refracted cone. Faceted
                // rounds split the light into two grazing reflections.
                const float u=(1.f+y)*.5f;
                const float t=std::abs(x)/(.16f+.84f*u);
                const float mist=std::max(0.f,1.f-t*t);
                const float across=t-(tile==ForkLight ? .27f : 0.f);
                const float filament=std::max(0.f,1.f-across*across*18.f);
                alpha=(.40f*mist*mist+.60f*filament)*u*(1.27f-.27f*u);
                break;
            }
            case Jet: {
                // The tip sits a tenth of a cell in from the top. Bright
                // shoulders taper to a soft tail along the local +Y axis.
                const float t=std::clamp((y+.8f)/1.8f,0.f,1.f);
                const float width=.12f+.79f*(1.f-t);
                const float d=x/width;
                const float cap=std::min(0.f,(y+.79f)*5.4f);
                const float light=std::max(0.f,1.f-d*d-cap*cap);
                alpha=light*light*(1.f-t*t);
                break;
            }
            case Vapour: {
                // Bake a soft, folded edge once. Several rotated impressions
                // give a short-lived cloud without running noise per frame.
                const float curl=std::sin(6.f*x-3.f*y+1.3f*std::sin(6.f*y));
                const float ridge=std::cos(9.f*y+2.f*curl)*std::sin(10.f*x-3.f*y);
                const float grain=std::sin(32.f*x+7.f*ridge)*std::cos(29.f*y-5.f*curl);
                const float fold=.095f*curl+.084f*ridge+.034f*grain;
                const float density=std::clamp((.73f+fold-r)*3.5f,0.f,1.f);
                alpha=density*density*(3.f-2.f*density)*(.77f+.14f*ridge+.08f*grain);
                break;
            }
            case Headlamp: {
                // The lower edge is the lens on the cab. Its footprint widens in front of it.
                const float ahead=(1.f-y)*.5f;
                const float across=x/(.09f+.91f*ahead);
                const float soft=std::max(0.f,1.f-across*across);
                alpha=soft*soft*(1.f-ahead)*(1.f-ahead);
                break;
            }
            case FadeX: alpha = (1.f - x)*.5f; break;
            case FadeY: alpha = (1.f - y)*.5f; break;
            case Needle: alpha = edge(1.f - std::sqrt(x*x + y*y)); break;
            case Gem: alpha = edge(.97f - std::abs(x) - std::abs(y)); break;
            case Trail: alpha = edge(1.f - std::abs(x) - std::max(0.f, -y)*.7f) * (.5f + y*.5f); break;
            case Chev: alpha = inside(x,y,{{-.9f,-.65f},{0,-.08f},{.9f,-.65f},{.9f,-.16f},{0,.55f},{-.9f,-.16f}}) ? 1.f : 0.f; break;
            case Scout: case Lancer: case Relay: case Fighter: case Crown: case GunSocket: {
                const unsigned rgba = craft(tile,x,y);
                rgb = rgba >> 8; alpha = (rgba & 255)/255.f; break;
            }
            default: break;
            }
            const int i = ((py + tileId/Columns*Cell)*Width + px + tileId%Columns*Cell)*4;
            out[i] = static_cast<std::uint8_t>(rgb >> 16);
            out[i+1] = static_cast<std::uint8_t>(rgb >> 8);
            out[i+2] = static_cast<std::uint8_t>(rgb);
            out[i+3] = static_cast<std::uint8_t>(alpha * 255.f + .5f);
        }
    }
    for(int id=FirstProjectile;id<Count;++id) paintLenses(out,static_cast<Tile>(id));
    return out;
}
} // namespace neon::art
