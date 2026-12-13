#pragma once

#include "FlightLayout.hpp"
#include "DistrictBuildings.hpp"
#include "DistrictStreet.hpp"

#include <Tsukino/Core/Math/Matrix.hpp>
#include <Tsukino/GraphicsCommon/Mesh/MeshData.hpp>
#include <Tsukino/GraphicsCommon/Vertex/VertexPNUV.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

namespace neon {

// The road reaches the district's three-dimensional street before its first
// interception. Both radio calls and the flight between them share this ground.
inline constexpr float YardApproachSeconds = 7.f;
inline float yardCameraTravel(float sectorTime,float interception=MidbossTime) {
    const float t=std::clamp((sectorTime-interception+YardApproachSeconds)/YardApproachSeconds,0.f,1.f);
    return -940.f*(1.f-t)*(1.f-t)*(1.f+2.f*t);
}

// The flight surface lies in XZ. At the overhead end of the move, the focal
// length equals the camera's altitude in world units: one unit projects to
// exactly one gameplay pixel times the normal field scale.
struct FlightCamera {
    FlightRect frame{};
    hlslpp::float3 eye{}, right{}, up{}, forward{};
    hlslpp::float4x4 viewProjection{};
    float focalPixels{}, blend{}, progress{}, width{};

    void frameShot(const Game& game, const FlightLayout& layout, float screenWidth, float screenHeight) {
        const auto& normal = layout.field;
        blend = game.bossIntro.cameraBlend();
        progress = game.bossIntro.shotProgress();
        width = game.fieldWidth;
        const float matte = screenHeight * .065f;
        // The lens keeps seeing the street behind both instrument panels. A
        // shrinking scissor here cuts letters in half as it uncovers the HUD.
        const float centreX = std::lerp(normal.x + normal.width*.5f, screenWidth*.5f, blend);
        frame = blend > 0.f ? FlightRect{centreX-screenWidth*.5f, std::lerp(normal.y, matte, blend),
                         screenWidth, std::lerp(normal.height, screenHeight - 2.f * matte, blend)} : normal;
        // Each radio call settles into a sightline through the district's structures.
        // The same blend brings the lens, aim and boom back to the exact overhead pose.
        struct CameraPose { float yaw, tilt, boom, lateralAim; };
        struct DistrictShot { CameraPose entry, pursuit; };
        static constexpr std::array<DistrictShot,ExtraSector> shots{{
            {{ .19f,1.15f,495.f, 14.f},{ .055f,1.24f,450.f, 24.f}}, // pass a crossing signal
            {{-.19f,1.26f,470.f,-32.f},{-.080f,1.29f,422.f,-18.f}}, // track along the elevated rail
            {{-.16f,1.28f,448.f,-18.f},{ .085f,1.18f,505.f, 16.f}}, // climb past the relay dishes
            {{ .18f,1.12f,520.f, 26.f},{ .045f,1.23f,465.f,  8.f}}, // descend along the lock
            {{ .04f,1.17f,510.f,  6.f},{  0.f,1.29f,430.f,  0.f}}, // push down the centre of the nave
            {{-.17f,1.29f,475.f,-22.f},{ .10f,1.24f,460.f, 12.f}}  // cross the observatory's meridian
        }};
        const auto& shot=shots[std::clamp(game.sector,1,ExtraSector)-1];
        const float settle=std::min(2.f*progress,1.f);
        const float yaw=blend*std::lerp(shot.entry.yaw,shot.pursuit.yaw,settle);
        const float pitch=blend*std::lerp(shot.entry.tilt,shot.pursuit.tilt,settle);
        const float lateralAim=std::lerp(shot.entry.lateralAim,shot.pursuit.lateralAim,settle);
        const float boom=std::lerp(shot.entry.boom,shot.pursuit.boom,settle);
        const hlslpp::float3 heading(std::sin(yaw), 0.f, std::cos(yaw));
        const hlslpp::float3 vertical(0.f, 1.f, 0.f);
        right = hlslpp::float3(std::cos(yaw), 0.f, -std::sin(yaw));
        up = heading * std::cos(pitch) + vertical * std::sin(pitch);
        forward = heading * std::sin(pitch) - vertical * std::cos(pitch);
        const float playerZ = FieldHeight * .5f - game.player.pos.y;
        const hlslpp::float3 target(blend * (.60f * (game.player.pos.x - width * .5f) + lateralAim),
                                   blend * 24.f, blend * (std::clamp(playerZ, -235.f, 30.f) + 115.f));
        eye = target - forward * std::lerp(OverheadAltitude, boom, blend);
        const float boost = game.bossIntro.thrust();
        focalPixels = layout.scale() * std::lerp(OverheadAltitude, 630.f, blend) * (1.f-.065f*boost*blend);
        const float fovy = 2.f * std::atan(frame.height / (2.f * focalPixels));
        using Tsukino::Core::Math::matrix;
        viewProjection = hlslpp::mul(matrix::lookAtLH(eye, target, up),
                                     matrix::perspectiveFovLH(fovy, frame.width / frame.height, 1.f, 5000.f));
    }

    // World-to-screen is evaluated once per illustrated actor. Its individual
    // engine flames and markings remain on the same camera-facing card.
    bool project(Vec2 centre, float altitude, Vec2& screen, float& pixelsPerUnit) const {
        const hlslpp::float4 world(centre.x - width * .5f, altitude * blend, FieldHeight * .5f - centre.y, 1.f);
        const auto clip = hlslpp::mul(world, viewProjection);
        const float depth = float(clip.w);
        if (depth <= 1.f) return false;
        screen = {frame.x + frame.width * (.5f + .5f * float(clip.x) / depth),
                  frame.y + frame.height * (.5f - .5f * float(clip.y) / depth)};
        pixelsPerUnit = focalPixels / depth;
        return true;
    }

    void pack(float* data) const {
        const auto write = [&](int i, const hlslpp::float3& v, float w) {
            data[i] = float(v.x); data[i+1] = float(v.y); data[i+2] = float(v.z); data[i+3] = w;
        };
        write(0, eye, blend);
        write(4, right, frame.width / (2.f * focalPixels));
        write(8, up, frame.height / (2.f * focalPixels));
        write(12, forward, width);
    }
};

// Bake consecutive lots into one section. Each face keeps its original row
// and local coordinates in metres across depth, facade and reflection passes.
inline Tsukino::GraphicsCommon::MeshData districtArchitecture(int sector,int section,YardExtent& extent) {
    using namespace Tsukino::GraphicsCommon;
    MeshData mesh;
    mesh.format = VertexFormat::PositionNormalUV;
    mesh.vertexStride = sizeof(VertexPNUV);
    std::vector<VertexPNUV> vertices;
    int material=0, building=0, lotRow=0;
    const auto face = [&](Float3 a, Float3 b, Float3 c, Float3 d, Float3 n, float span, float height) {
        const auto first = static_cast<Tsukino::u32>(vertices.size());
        // Unused UV tile coordinates select the facade finish and stable
        // building seed. The fractional tile contains real face dimensions.
        const float u=material*512.f,v=(64*lotRow+building)*512.f;
        vertices.insert(vertices.end(), {{a,n,{u,v}}, {b,n,{u+span,v}}, {c,n,{u+span,v+height}}, {d,n,{u,v+height}}});
        mesh.indices.insert(mesh.indices.end(), {first,first+1,first+2, first,first+2,first+3});
    };
    const auto box = [&](int finish,float x,float y,float z,float w,float h,float d) {
        material=finish;
        const float l=x-w*.5f,r=x+w*.5f,f=z-d*.5f,b=z+d*.5f,t=y+h;
        face({l,y,f},{r,y,f},{r,t,f},{l,t,f},{0,0,-1},w,h);
        face({r,y,b},{l,y,b},{l,t,b},{r,t,b},{0,0,1},w,h);
        face({r,y,f},{r,y,b},{r,t,b},{r,t,f},{1,0,0},d,h);
        face({l,y,b},{l,y,f},{l,t,f},{l,t,b},{-1,0,0},d,h);
        // Only broad, flat faces get a complete piece of roof artwork. Keep
        // trim and service boxes at their real material scale. The viaduct
        // repeats the same track section once per support interval.
        const bool track=sector==2 && finish==3 && w==38.f && d==YardRowSpacing;
        const bool facePlate=(w>=32.f && d>=32.f) || (sector==5 && w>=20.f && d>=26.f);
        const bool roof=sector!=2 && facePlate && t>12.f &&
                        (finish<4 || (sector==ExtraSector && finish==5));
        if(track || roof) {
            material=track?TrackSurface:PaintedRoof;
            face({l,t,f},{r,t,f},{r,t,b},{l,t,b},{0,1,0},128.f,128.f);
            material=finish;
        } else face({l,t,f},{r,t,f},{r,t,b},{l,t,b},{0,1,0},w,d);
    };
    constexpr float curbHeight=2.2f;
    const auto foundation = [&](float x,float z,float width,float depth) {
        // An apron at pavement level and a narrow raised curb give the eye
        // a fixed ground contact on all four sides as the camera climbs.
        const float w=width*.5f+15.f,d=depth*.5f+15.f;
        material=6;
        face({x-w,.10f,z-d},{x+w,.10f,z-d},{x+w,.10f,z+d},{x-w,.10f,z+d},
             {0,1,0},100.f,100.f);
        box(5,x,0,z,width+9.f,curbHeight,depth+9.f);
    };
    const auto girder = [&](float x,float y,float z,float yy,float zz,float width) {
        material=2;
        const float length=std::hypot(yy-y,zz-z);
        const float ny=(zz-z)/length,nz=(y-yy)/length;
        const float py=ny*width*.5f,pz=nz*width*.5f,l=x-width*.5f,r=x+width*.5f;
        face({r,y+py,z+pz},{r,yy+py,zz+pz},{r,yy-py,zz-pz},{r,y-py,z-pz},{1,0,0},length,width);
        face({l,y-py,z-pz},{l,yy-py,zz-pz},{l,yy+py,zz+pz},{l,y+py,z+pz},{-1,0,0},length,width);
        face({l,y+py,z+pz},{l,yy+py,zz+pz},{r,yy+py,zz+pz},{r,y+py,z+pz},{0,ny,nz},length,width);
        face({r,y-py,z-pz},{r,yy-py,zz-pz},{l,yy-py,zz-pz},{l,y-py,z-pz},{0,-ny,-nz},length,width);
    };
    using hlslpp::float3;
    const auto packed=[](const float3& p) { return Float3{float(p.x),float(p.y),float(p.z)}; };
    const auto quad=[&](const float3& a,const float3& b,const float3& c,const float3& d,
                        const float3& normal,float w,float h) {
        face(packed(a),packed(b),packed(c),packed(d),packed(normal),w,h);
    };
    const float3 up(0.f,1.f,0.f);
    const auto beam=[&](int finish,const float3& from,const float3& to,float width) {
        material=finish;
        const float3 along=hlslpp::normalize(to-from);
        const float3 guide=std::abs(float(along.y))>.95f ? float3(0.f,0.f,1.f) : up;
        const float3 across=hlslpp::normalize(hlslpp::cross(along,guide));
        const float3 front=hlslpp::cross(along,across);
        const float3 a=across*(width*.5f), b=front*(width*.5f);
        const float length=float(hlslpp::length(to-from));
        quad(from+a-b,to+a-b,to+a+b,from+a+b, across,length,width);
        quad(from-a+b,to-a+b,to-a-b,from-a-b,-across,length,width);
        quad(from+a+b,to+a+b,to-a+b,from-a+b, front,length,width);
        quad(from-a-b,to-a-b,to+a-b,from+a-b,-front,length,width);
        quad(from-a-b,from+a-b,from+a+b,from-a+b,-along,width,width);
        quad(to+a-b,to-a-b,to-a+b,to+a+b,along,width,width);
    };
    constexpr float turn=6.283185307f;
    const auto rim=[&](int finish,const float3& centre,const float3& horizontal,const float3& vertical,
                       float radius,float thickness,int segments) {
        material=finish;
        const float3 normal=hlslpp::cross(horizontal,vertical);
        const float3 depth=normal*(thickness*.4f);
        for (int k=0;k<segments;++k) {
            const float a=turn*k/segments, b=turn*(k+1)/segments;
            const float3 dirA=horizontal*std::cos(a)+vertical*std::sin(a);
            const float3 dirB=horizontal*std::cos(b)+vertical*std::sin(b);
            const float3 outerA=centre+dirA*radius, outerB=centre+dirB*radius;
            const float3 innerA=outerA-dirA*thickness, innerB=outerB-dirB*thickness;
            const float3 outward=hlslpp::normalize(dirA+dirB);
            const float edge=turn*radius/segments;
            quad(innerA+depth,outerA+depth,outerB+depth,innerB+depth,normal,edge,thickness);
            quad(innerB-depth,outerB-depth,outerA-depth,innerA-depth,-normal,edge,thickness);
            quad(outerB+depth,outerA+depth,outerA-depth,outerB-depth,outward,edge,thickness);
            quad(innerA+depth,innerB+depth,innerB-depth,innerA-depth,-outward,edge,thickness);
        }
    };
    const float3 horizontal(1.f,0.f,0.f);
    const auto surface=[&](int finish,const float3& a,const float3& b,const float3& c,const float3& d,
                           const float3& normal,float width,float height) {
        material=finish;
        quad(a,b,c,d,normal,width,height);
    };
    // Each row owns a 138-unit lot. Keep the tower and its signs behind the
    // full footprint of the railway or street frontage, including roof caps.
    const int end=YardRows-section*RowsPerSection;
    for (int row=end-1; row>=end-RowsPerSection; --row) {
        lotRow=row;
        for (int side : {-1,1}) {
            const unsigned key=static_cast<unsigned>(row*73+(side+2)*19+sector*37);
            const unsigned seed=(key*key*731u+key*9863u+743u)^((key*23059u)>>5);
            building=static_cast<int>(seed%63);
            const float z=-330.f+row*YardRowSpacing;
            const float x=side*(148.f+float((seed>>7)%57));
            // Alternate service yards and setbacks instead of putting a
            // block directly in front of a tower on both sides of every row.
            const int lot=(row+sector+(side<0?0:3))%6;
            districtTerrace(sector,side,z,seed,lot,box,beam);
            const bool towerLot=lot==1 || lot==3 || lot==4;
            const float tall=51.f+float((seed>>5)%96)+(lot==3?34.f:0.f);
            const float towerW=51.f+float((seed>>9)%55);
            const float towerD=52.f+float((seed>>4)%46);
            const float frontageEdge=sector==2 ? (side<0?153.f:174.f)+23.f : std::abs(x)+33.f;
            const float towerX=side*std::max(235.f+float((seed>>3)%116),frontageEdge+25.f+towerW*.5f);
            const float towerZ=z+float((seed>>6)%17)-8.f;
            if (towerLot) {
                foundation(towerX,towerZ,towerW,towerD);
                const auto corner=[&](int i,float scale,float y) {
                    const float a=turn*((i%8)+.5f)/8.f;
                    return float3(towerX+towerW*.5f*scale*std::cos(a),y,
                                  towerZ+towerD*.5f*scale*std::sin(a));
                };
                const auto tier=[&](int finish,float base,float lower,float top,float upper) {
                    material=finish;
                    for (int i=0;i<8;++i) {
                        const auto a=corner(i,lower,base),b=corner(i+1,lower,base);
                        const auto c=corner(i+1,upper,top),d=corner(i,upper,top);
                        quad(a,b,c,d,hlslpp::normalize(hlslpp::cross(d-a,b-a)),
                             float(hlslpp::length(b-a)),float(hlslpp::length(d-a)));
                    }
                    // A convex octagon needs just three quads to close its crown.
                    for (int i=1;i<7;i+=2)
                        quad(corner(0,upper,top),corner(i,upper,top),corner(i+1,upper,top),
                             corner(i+2,upper,top),up,towerW*upper,towerD*upper);
                };
                if (sector==1) {
                    const float shop=tall*.37f, upper=tall*.59f;
                    box(0,towerX,curbHeight,towerZ,towerW,shop-curbHeight,towerD);
                    box(3,towerX,shop,towerZ,towerW,3,towerD);
                    box(1,towerX+side*4,shop+3,towerZ,towerW*.74f,upper-shop-3,towerD*.71f);
                    box(3,towerX+side*4,upper,towerZ,towerW*.85f,3,towerD*.82f);
                    box(0,towerX+side*6,upper+3,towerZ+4,towerW*.42f,8,towerD*.45f);
                    box(3,towerX+side*6,upper+11,towerZ+4,towerW*.49f,2.6f,towerD*.51f);
                    box(4,towerX-side*(towerW*.5f-2),shop*.32f,towerZ-9,4,shop*.62f,9);
                } else if (sector==2) {
                    // Four exposed uprights and a suspended lift cabin leave
                    // a clear opening under the rail hoist's transfer shed.
                    const float foot=std::max(10.f,tall*.13f), gantry=tall*.79f;
                    const float dx=towerW*.38f,dz=towerD*.35f;
                    box(5,towerX,curbHeight,towerZ,towerW,foot-curbHeight,towerD);
                    for (int end : {-1,1}) {
                        const float px=towerX+end*dx;
                        for (int flank : {-1,1})
                            box(2,px,foot,towerZ+flank*dz,5,gantry-foot,5);
                        girder(px,foot,towerZ-dz,gantry,towerZ+dz,3.3f);
                        box(2,px,gantry-3,towerZ,6,4,towerD*.78f);
                    }
                    box(3,towerX,gantry,towerZ,towerW*.93f,7,towerD*.88f);
                    box(2,towerX,gantry+7,towerZ,towerW*.23f,5,towerD*.54f);
                    const float floor=foot+(gantry-foot)*(lot==1?.23f:.47f),carH=12.f;
                    for (int cable : {-1,1})
                        box(2,towerX+cable*towerW*.11f,floor+carH,towerZ,1.8f,gantry-floor-carH,2);
                    box(1,towerX,floor,towerZ,towerW*.37f,carH,towerD*.42f);
                } else if (sector==3) {
                    tier(1,curbHeight,.98f,tall*.36f,.86f);
                    tier(2,tall*.36f,.89f,tall*.53f,.56f);
                    tier(1,tall*.53f,.55f,tall*.70f,.44f);
                    tier(Reflector,tall*.70f,.49f,tall*.78f,.26f);
                    tier(2,tall*.78f,.23f,tall+8.f,.035f);
                    for (int arm : {-1,1}) {
                        const float px=towerX+arm*towerW*.27f;
                        beam(2,{towerX,tall*.53f,towerZ},{px,tall*.67f,towerZ},3.f);
                        box(Reflector,px,tall*.64f,towerZ,2.8f,tall*.17f,3.f);
                    }
                } else if (sector==4) {
                    // Low wet concrete halls with paired intake fans, not a
                    // tower: the lock machinery stays taller than the roof.
                    const float eave=std::min(54.f,tall*.42f),roof=eave+5.f;
                    box(1,towerX,curbHeight,towerZ,towerW,eave-curbHeight,towerD);
                    box(3,towerX,eave,towerZ,towerW,5,towerD);
                    for (int intake : {-1,1}) {
                        const float px=towerX+intake*towerW*.23f;
                        const float radius=std::min(towerW*.18f,towerD*.23f);
                        box(2,px,roof,towerZ,radius*2.2f,5,radius*2.2f);
                        const float3 fan(px,roof+6.2f,towerZ);
                        rim(GateBrass,fan,horizontal,{0.f,0.f,1.f},radius,2.1f,10);
                        box(2,px,roof+5,towerZ,radius*1.75f,1.7f,2.3f);
                        box(2,px,roof+5,towerZ,2.3f,1.8f,radius*1.75f);
                    }
                } else if (sector==ExtraSector) {
                    // The tracking cage rides directly on the roof's azimuth bearing.
                    const float deck=tall*.55f;
                    tier(1,curbHeight,1.f,deck,.78f);
                    tier(3,deck,.85f,deck+4.f,.85f);
                    const float r=std::min(towerW,towerD)*.30f;
                    const float3 pivot(towerX,deck+4.f+r,towerZ);
                    const float3 meridian(.55f,0.f,side*.835f);
                    const float3 equator(0.f,.52f,.854f);
                    rim(GateBrass,pivot,meridian,up,r,2.6f,16);
                    rim(3,pivot,horizontal,equator,r*.83f,2.1f,14);
                    beam(2,pivot-up*r,pivot+up*(r*.82f),2.f);
                    box(GuideLamp,towerX,deck+2.f+r,towerZ,5,5,5);
                } else {
                    // The raised drum carries a hollow bell chamber. Its
                    // lancets are openings through the thickness of the wall.
                    const float sill=tall*.43f, impost=tall*.64f, cornice=tall*.78f;
                    tier(5,curbHeight,1.f,sill-3.f,.79f);
                    tier(3,sill-3.f,.85f,sill,.85f);
                    for (int i=0;i<8;++i) {
                        const auto left=corner(i,.72f,sill), right=corner(i+1,.72f,sill);
                        const float3 radial=hlslpp::normalize(hlslpp::cross(up,right-left));
                        const float bay=float(hlslpp::length(right-left));
                        const auto wall=[&](float t,float y,float inset) {
                            return left+(right-left)*t+up*(y-sill)-radial*inset;
                        };
                        const auto fill=[&](float t0,float y0,float t1,float y1) {
                            for (int inside=0;inside<=1;++inside) {
                                const float inset=inside*2.4f;
                                quad(wall(t0,y0,inset),wall(t1,y1,inset),wall(t1,cornice,inset),
                                     wall(t0,cornice,inset),inside?-radial:radial,(t1-t0)*bay,cornice-y0);
                            }
                        };
                        const auto reveal=[&](float t0,float y0,float t1,float y1) {
                            const auto a=wall(t0,y0,0),b=wall(t1,y1,0);
                            quad(a,b,wall(t1,y1,2.4f),wall(t0,y0,2.4f),
                                 hlslpp::normalize(hlslpp::cross(b-a,-radial)),float(hlslpp::length(b-a)),2.4f);
                        };
                        const float crest=cornice-2.8f, shoulder=std::lerp(impost,crest,.67f);
                        constexpr std::array<float,5> bayX{.16f,.27f,.50f,.73f,.84f};
                        const std::array<float,5> bayY{impost,shoulder,crest,shoulder,impost};
                        material=5;
                        fill(0.f,sill,bayX.front(),sill); fill(bayX.back(),sill,1.f,sill);
                        reveal(bayX.front(),sill,bayX.front(),impost);
                        for (int arch=0;arch<4;++arch) {
                            fill(bayX[arch],bayY[arch],bayX[arch+1],bayY[arch+1]);
                            reveal(bayX[arch],bayY[arch],bayX[arch+1],bayY[arch+1]);
                        }
                        reveal(bayX.back(),impost,bayX.back(),sill);
                        if (i%2==0) {
                            material=RoseGlass;
                            quad(wall(.5f,sill,1.f),wall(.61f,impost,1.f),
                                 wall(.5f,shoulder,1.f),wall(.39f,impost,1.f),
                                 radial,bay*.22f,shoulder-sill);
                        }
                    }
                    tier(3,cornice,.79f,cornice+3.f,.78f);
                    tier(3,cornice+3.f,.78f,tall*.92f,.39f);
                    tier(5,tall*.92f,.38f,tall+11.f,.035f);
                }
            }
            if (sector==2 && (lot==0 || lot==5)) {
                districtFrontage(sector,side,side*247.f,z,box,beam,surface);
            } else if (sector==1 && side<0 && row==2) {
                // The covered market occupies the west shoulder before the turnout.
                districtFrontage(sector,side,-204.f,z+22.f,box,beam,surface);
            } else if (sector!=2 && (lot==1 || lot==4) && !(sector==1 && side<0 && row==3)) {
                districtFrontage(sector,side,side*(147.f+float((seed>>8)%16)),z,box,beam,surface);
            }
            if (sector!=2 && towerLot) continue;
            if (sector==2) {
                const float track=side*(side<0?153.f:174.f), deck=side<0?51.f:67.f;
                foundation(track,z,20,22);
                box(1,track,curbHeight,z,16,deck-7-curbHeight,16);
                box(2,track,deck-7,z,46,7,14);
                box(3,track,deck,z,38,6,138);
                box(2,track-side*23,deck-5,z,6,3,138);
                for (int joint=0;joint<3;++joint) {
                    const float front=z-69.f+joint*46.f, edge=track-side*18;
                    girder(edge,deck-4,front,deck-15,front+23,2.8f);
                    girder(edge,deck-15,front+23,deck-4,front+46,2.8f);
                    box(GuideLamp,track-side*25,deck-4,front,1.5f,7,1.5f);
                }
                box(2,track-side*25,deck+3,z,1.2f,1.2f,138);
                box(2,track+side*13,deck+6,z,2,2,138);
                // Each cantilever carries the contact wire on the rail centreline.
                // Messenger heights agree exactly where adjacent lots meet.
                box(2,track+side*15,deck+6,z,2.8f,36,3);
                box(2,track+side*7,deck+39,z,19,2.2f,3);
                beam(2,{track+side*15,deck+27,z},{track,deck+39,z},2.3f);
                box(2,track,deck+32,z,1.7f,7,2);
                box(3,track,deck+30,z,1.6f,1.5f,YardRowSpacing);
                for (int end : {-1,1}) {
                    girder(track,deck+39,z,deck+34,z+end*34.5f,1.5f);
                    girder(track,deck+34,z+end*34.5f,deck+32,z+end*69,1.5f);
                    box(2,track,deck+31,z+end*34.5f,1.f,3.5f,1.f);
                    const float arch=track-side*6;
                    girder(arch,17,z,deck-16,z+end*29,5.4f);
                    girder(arch,deck-16,z+end*29,deck-3,z+end*69,5.4f);
                }
                if (row%3==0) box(4,track-side*2,deck+36,z,4,3,4);
            } else if (sector==3) {
                const float roof=48.f+float(seed%50);
                foundation(x,z,53,52);
                box(1,x,curbHeight,z,53,roof-curbHeight,52);
                if (lot==2) {
                    box(2,x,roof,z,16,25,18);
                    box(2,x,roof+25,z,2.8f,44,3.2f); box(4,x,roof+43,z,26,2.4f,3);
                    girder(x,roof,z-12,roof+25,z,2.6f);
                } else {
                    // A tilted paraboloid with an open rim and a feed suspended
                    // at its focus reads as a dish even in the overhead shot.
                    const float3 axis=hlslpp::normalize(float3(-side*.39f,.59f,-.72f));
                    const float3 right=hlslpp::normalize(hlslpp::cross(axis,up));
                    const float3 radialUp=hlslpp::cross(right,axis);
                    const float3 centre(x,roof+24,z-1);
                    box(2,x,roof,z,16,6,18);
                    beam(2,{x,roof+6,z+6},centre,6);
                    box(3,x,roof+20,z-1,10,6,8);
                    constexpr int petals=12;
                    const auto dishPoint=[&](const float3& dir,float radius) {
                        return centre+dir*radius+axis*(radius*radius*.016f);
                    };
                    for (int k=0;k<petals;++k) {
                        const float a=turn*k/petals,b=turn*(k+1)/petals;
                        const float3 r=right*std::cos(a)+radialUp*std::sin(a);
                        const float3 s=right*std::cos(b)+radialUp*std::sin(b);
                        for (int band=0;band<2;++band) {
                            const float inner=band==0?2.f:11.f, outer=band==0?11.f:21.f;
                            const float3 shade=hlslpp::normalize(axis-hlslpp::normalize(r+s)*(.016f*(inner+outer)));
                            const auto p=dishPoint(r,inner),q=dishPoint(r,outer);
                            const auto u=dishPoint(s,outer),v=dishPoint(s,inner);
                            material=Reflector; quad(p,q,u,v,shade,outer-inner,9.f);
                            material=2; quad(v,u,q,p,-shade,outer-inner,9.f);
                        }
                        if (k%4==0) beam(2,dishPoint(r,20.f),centre+axis*16.f,1.4f);
                    }
                    rim(3,centre+axis*(21.f*21.f*.016f),right,radialUp,21.8f,1.6f,petals);
                    beam(4,centre+axis*15.4f,centre+axis*19.5f,3.f);
                }
            } else if (sector==4) {
                foundation(x,z,51,44);
                box(1,x,curbHeight,z,51,49-curbHeight,44);
                box(3,x,49,z,65,7,62); box(1,x,56,z,44,4,39);
                // The gates sit clear of the pump hall; chains meet a real
                // hoist axle above both guides and the ribbed sluice leaf.
                const float gateZ=z+44, hoist=lot==5?71.f:58.f;
                for (int post : {-1,1}) {
                    const float px=x+post*24;
                    box(5,px,0,gateZ,12,4,15);
                    box(2,px,4,gateZ,7,hoist-4,8);
                    box(3,px,hoist-3,gateZ,12,5,12);
                    box(2,x+post*15,30,gateZ,1.6f,hoist-29,2);
                }
                box(2,x,hoist-1,gateZ,49,5,6);
                box(1,x,7,gateZ,43,24,4);
                for (int rib=0;rib<3;++rib) box(3,x,9+rib*9,gateZ-2.4f,43,2,2.5f);
                const float3 hub(x,hoist+3,gateZ-6);
                box(3,x,hoist,gateZ-3,6,6,7);
                rim(GateBrass,hub,horizontal,up,10.f,2.f,12);
                for(int spoke=0;spoke<3;++spoke) {
                    const float a=turn*spoke/6.f;
                    const float3 arm=(horizontal*std::cos(a)+up*std::sin(a))*9.f;
                    beam(GateBrass,hub-arm,hub+arm,1.7f);
                }
            } else if (sector==ExtraSector) {
                // A tilted interferometer mirror and its receiver share a fork mount.
                const float plinth=18.f+float(seed%17);
                foundation(x,z,38,44);
                box(5,x,curbHeight,z,38,plinth-curbHeight,44);
                const float3 pivot(x,plinth+22.f,z);
                const float3 slope(0.f,.62f,side*.785f);
                const float3 normal(0.f,.785f,-side*.62f);
                for(int arm:{-1,1}) {
                    beam(2,{x+arm*13.f,plinth,z},pivot+horizontal*(arm*15.f),3.8f);
                }
                rim(GateBrass,pivot,horizontal,slope,25.f,1.6f,14);
                for(int rib=0;rib<12;++rib) {
                    const float a=turn*rib/12, b=turn*(rib+1)/12;
                    const float3 da=horizontal*std::cos(a)+slope*std::sin(a);
                    const float3 db=horizontal*std::cos(b)+slope*std::sin(b);
                    const float3 inner=pivot-normal*5.f;
                    // A five-unit sag over a twenty-unit radius. Use the
                    // slope of this petal, not a common flat disk normal.
                    const auto tangent=hlslpp::normalize(da+db);
                    const auto shade=hlslpp::normalize(normal-tangent*(.25f/std::cos(turn/24.f)));
                    surface(Reflector,inner+da*4.f,pivot+da*24.f,pivot+db*24.f,inner+db*4.f,shade,20,9);
                    if(rib%4==0) beam(2,pivot+da*23.f,pivot+normal*14.f,1.2f);
                }
                beam(GuideLamp,pivot+normal*12.f,pivot+normal*16.f,2.f);
            } else if (sector==5) {
                const float rise=59.f+float(seed%32);
                foundation(x,z,35,48);
                box(1,x,curbHeight,z,35,rise-curbHeight,48); box(2,x,rise,z,21,33,29);
                box(4,x,rise+33,z,7,27,9);
                // A pointed portal stands in front of each buttress. Its
                // trefoil is held by the keystone and the two sloping ribs.
                const float front=z-44, spring=22.f, span=22.f;
                const float3 rose(x,spring+20,front);
                for (int hand : {-1,1}) {
                    const float pier=x+hand*span;
                    box(5,pier,0,front,10,4,12);
                    box(2,pier,4,front,5,spring-4,7);
                    box(3,pier,spring-2,front,8,3,9);
                    const auto voussoir=[&](float angle) {
                        return float3(x+hand*span*(2.f*std::cos(angle)-1.f),
                                      spring+2.f*span*std::sin(angle),front);
                    };
                    for (int stone=0;stone<4;++stone)
                        beam(3,voussoir(turn*stone/24.f),voussoir(turn*(stone+1)/24.f),4.3f);
                    beam(2,{pier,spring-2,front},{x+hand*15.f,rise*.67f,z-22},4.f);
                    beam(3,rose+horizontal*(hand*6.5f),voussoir(turn*.105f),2.1f);
                }
                const float crown=spring+1.73205f*span;
                beam(3,rose+up*8.f,{x,crown,front},2.5f);
                rim(3,rose,horizontal,up,9.f,1.8f,12);
                for (int lobe=0;lobe<3;++lobe) {
                    const float a=turn*(lobe/3.f+.25f);
                    const float3 centre=rose+(horizontal*std::cos(a)+up*std::sin(a))*3.65f;
                    rim(RoseGlass,centre,horizontal,up,3.7f,1.25f,8);
                }
            } else {
                const float height=25.f+float(seed%39);
                // Leave the opposite exit of the diagonal crossing clear as far as the kerb.
                if (side<0 || row!=2) {
                    foundation(x,towerZ,52,71);
                    box(1,x,curbHeight,towerZ,52,height-curbHeight,71); box(3,x,height,towerZ,60,3,77);
                    box(1,x+side*8,height+3,towerZ+5,16,10,17);
                    box(4,x-side*28,height*.47f,towerZ-13,3,12,15);
                }
                if (lot!=2) {
                    // A narrow market crossing: the upright gate and signal
                    // gantry live on the kerb and never span the flight lane.
                    const float nearX=side*106.f,farX=side*136.f,front=z-52;
                    for (float post : {nearX,farX}) {
                        box(5,post,0,front,7,3,9);
                        box(2,post,3,front,3,34,4);
                    }
                    box(3,side*121.f,35,front,33,4,5);
                    beam(2,{farX,27.f,front},{side*126.f,36.f,front},2.8f);
                    const float signal=side*117.f;
                    box(2,signal,25,front,13,11,5);
                    for (int lamp : {-1,1})
                        box(lamp<0?CrossingLeft:CrossingRight,signal+lamp*3.f,28.f,front-3,3.8f,3.8f,2);
                    box(3,nearX,3,front-5,6,8,6);
                    const float3 pivot(nearX,9.f,front-6),tip(nearX-side*7.f,28.f,front-6);
                    beam(3,pivot,tip,3.2f);
                    for (int stripe=0;stripe<3;++stripe) {
                        const float t=.15f+.28f*stripe;
                        beam(4,pivot+(tip-pivot)*t,pivot+(tip-pivot)*(t+.085f),3.35f);
                    }
                }
            }
        }
    }
    extent={};
    for(const auto& vertex:vertices) extent.include(vertex.position.y,vertex.position.z);
    mesh.vertexCount=static_cast<Tsukino::u32>(vertices.size());
    mesh.indexCount=static_cast<Tsukino::u32>(mesh.indices.size());
    mesh.vertexData.resize(vertices.size()*sizeof(VertexPNUV));
    std::memcpy(mesh.vertexData.data(),vertices.data(),mesh.vertexData.size());
    return mesh;
}
} // namespace neon
