#pragma once

#include "FlightLayout.hpp"

#include <Tsukino/Core/Math/Matrix.hpp>
#include <Tsukino/GraphicsCommon/Mesh/MeshData.hpp>
#include <Tsukino/GraphicsCommon/Vertex/VertexPNUV.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

namespace neon {

// World-space approach to the boss yard. The nose crosses the district
// threshold before the radio conversation. The same ground stays beneath the
// craft while the camera circles and after the player regains control.
inline constexpr float YardApproachSeconds = 7.f;
inline constexpr int YardRows = 24;
inline constexpr float YardRowSpacing = 138.f;
inline constexpr float YardPeriod = YardRows * YardRowSpacing;
inline float yardTravelPhase(double totalDistance) {
    return static_cast<float>(std::fmod(totalDistance, static_cast<double>(YardPeriod)));
}
inline float yardCameraTravel(float sectorTime) {
    const float t=std::clamp((sectorTime-SectorDuration+YardApproachSeconds)/YardApproachSeconds,0.f,1.f);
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
        const float handedness = game.sector % 2 ? 1.f : -1.f;
        const float yaw = handedness * blend * (.18f - .26f * progress);
        const float pitch = blend * 1.21f;
        const hlslpp::float3 heading(std::sin(yaw), 0.f, std::cos(yaw));
        const hlslpp::float3 vertical(0.f, 1.f, 0.f);
        right = hlslpp::float3(std::cos(yaw), 0.f, -std::sin(yaw));
        up = heading * std::cos(pitch) + vertical * std::sin(pitch);
        forward = heading * std::sin(pitch) - vertical * std::cos(pitch);
        const float playerZ = FieldHeight * .5f - game.player.pos.y;
        const hlslpp::float3 target(blend * (.60f * (game.player.pos.x - width * .5f) + handedness * 30.f),
                                   blend * 24.f, blend * (std::clamp(playerZ, -235.f, 30.f) + 115.f));
        eye = target - forward * std::lerp(730.f, 465.f, blend);
        const float boost = game.bossIntro.thrust();
        focalPixels = layout.scale() * std::lerp(730.f, 630.f, blend) * (1.f-.065f*boost*blend);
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

// Drawn in one mesh submission per district. Each face has local coordinates
// measured in metres so strips, mullions and warning lights keep their scale.
inline Tsukino::GraphicsCommon::MeshData districtArchitecture(int sector) {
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
        face({l,t,f},{r,t,f},{r,t,b},{l,t,b},{0,1,0},w,d);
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
    // Each row owns a 138-unit lot. Keep the tower and its signs behind the
    // full footprint of the railway or street frontage, including roof caps.
    for (int row=YardRows-1; row>=0; --row) {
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
            const bool towerLot=lot==1 || lot==3 || lot==4;
            const float tall=51.f+float((seed>>5)%96)+(lot==3?34.f:0.f);
            const float towerW=51.f+float((seed>>9)%55);
            const float towerD=52.f+float((seed>>4)%46);
            const float frontageEdge=sector==2 ? (side<0?153.f:174.f)+23.f : std::abs(x)+33.f;
            const float towerX=side*std::max(235.f+float((seed>>3)%116),frontageEdge+25.f+towerW*.5f);
            const float towerZ=z+float((seed>>6)%17)-8.f;
            if (towerLot) {
                const int finish=seed%3==1?1:0;
                const float setback=lot==1?.83f:.62f;
                foundation(towerX,towerZ,towerW,towerD);
                box(finish,towerX,curbHeight,towerZ,towerW,tall*setback-curbHeight,towerD);
                box(finish,towerX+side*6,tall*setback,towerZ+3,towerW*.73f,tall*(1.f-setback),towerD*.78f);
                box(3,towerX+side*6,tall,towerZ+3,towerW*.76f,2.8f,towerD*.81f);
                box(1,towerX+side*10,tall+2.8f,towerZ+8,towerW*.31f,7,towerD*.29f);
                if (lot==3) box(2,towerX-side*7,tall+2.8f,towerZ-7,2,24,2);
                if (seed%3==0) box(4,towerX-side*(towerW*.5f+1.5f),tall*.16f,towerZ-17,3,tall*.35f,12);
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
                    box(2,track-side*25,deck-4,front,1.5f,7,1.5f);
                }
                box(2,track-side*25,deck+3,z,1.2f,1.2f,138);
                box(2,track+side*13,deck+6,z,2,2,138);
                if (row%3==0) {
                    box(2,track+side*15,deck+6,z,2.6f,30,3);
                    box(2,track+side*7,deck+36,z,19,2.2f,3);
                    box(4,track,deck+33,z,4,2.8f,6);
                }
            } else if (sector==3) {
                const float roof=48.f+float(seed%50);
                foundation(x,z,53,52);
                box(1,x,curbHeight,z,53,roof-curbHeight,52); box(2,x,roof,z,16,25,18);
                box(2,x,roof+25,z,2.8f,44,3.2f); box(4,x,roof+43,z,26,2.4f,3);
                girder(x,roof,z-12,roof+25,z,2.6f);
            } else if (sector==4) {
                foundation(x,z,51,44);
                box(1,x,curbHeight,z,51,49-curbHeight,44);
                box(3,x,49,z,65,7,62); box(1,x,56,z,44,4,39);
                box(2,x+side*25,0,z+37,5,93,6); box(2,x,87,z+37,53,4,5);
                for(int pipe=0;pipe<3;++pipe) box(2,x-side*(23-pipe*4),7,z+30,2.5f,35,3);
            } else if (sector==5) {
                const float rise=59.f+float(seed%32);
                foundation(x,z,35,48);
                box(1,x,curbHeight,z,35,rise-curbHeight,48); box(2,x,rise,z,21,33,29);
                box(4,x,rise+33,z,7,27,9);
            } else {
                const float height=25.f+float(seed%39);
                foundation(x,towerZ,52,71);
                box(1,x,curbHeight,towerZ,52,height-curbHeight,71); box(3,x,height,towerZ,60,3,77);
                box(1,x+side*8,height+3,towerZ+5,16,10,17);
                box(4,x-side*28,height*.47f,towerZ-13,3,12,15);
            }
        }
    }
    mesh.vertexCount=static_cast<Tsukino::u32>(vertices.size());
    mesh.indexCount=static_cast<Tsukino::u32>(mesh.indices.size());
    mesh.vertexData.resize(vertices.size()*sizeof(VertexPNUV));
    std::memcpy(mesh.vertexData.data(),vertices.data(),mesh.vertexData.size());
    return mesh;
}
} // namespace neon
