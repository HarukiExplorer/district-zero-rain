#pragma once

#include "InterceptorProfile.hpp"
#include <Tsukino/GraphicsCommon/Mesh/MeshData.hpp>
#include <Tsukino/GraphicsCommon/Vertex/VertexPNUV.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <span>
#include <vector>

namespace neon {

// The right-hand boundary of each 1254 x 1254 paint layer follows the
// opaque silhouette from nose to tail. Concave cut-outs need their own
// edges when the camera is behind the fighter. Mirror at the centre seam.
struct HullPixel { int x,y; };
inline std::span<const HullPixel> interceptorOutline(Pilot pilot) {
    static constexpr HullPixel nagi[]{
        {627,68},{644,101},{698,293},{689,377},{725,428},{737,467},{752,539},
        {737,575},{758,590},{773,497},{791,494},{815,569},{818,617},{965,758},
        {1076,977},{1076,995},{1106,1046},{1130,1124},{1016,1025},{977,974},{833,857},
        {806,995},{770,992},{746,839},{692,866},{686,893},{671,902},{647,986},
        {641,998},{627,998}
    };
    static constexpr HullPixel kite[]{
        {627,65},{713,332},{698,407},{725,431},{743,485},{779,518},{797,560},
        {830,587},{848,626},{1130,794},{1226,953},{1208,953},{989,866},{1055,989},
        {908,944},{956,1061},{803,992},{785,1034},{776,1091},{725,1094},{713,1025},
        {698,1007},{662,1040},{644,1103},{638,1115},{627,1115}
    };
    static constexpr HullPixel echo[]{
        {627,29},{674,365},{698,470},{698,530},{704,554},{749,617},{770,698},
        {770,716},{725,770},{740,815},{770,788},{770,731},{803,674},{812,554},
        {779,440},{746,395},{686,269},{731,311},{788,392},{854,539},{872,632},
        {839,722},{833,809},{848,866},{869,887},{875,920},{914,941},{965,941},
        {1013,929},{1070,887},{1094,845},{1091,791},{1055,713},{926,554},{944,557},
        {1025,611},{1037,635},{1160,746},{1214,866},{1142,944},{1073,995},{899,1076},
        {830,1118},{800,1187},{746,1184},{716,1070},{710,1064},{692,1073},{659,1103},
        {641,1223},{627,1229}
    };
    if(pilot==Pilot::Kohaku) return kite;
    if(pilot==Pilot::Shion) return echo;
    return nagi;
}

// The illustrated upper skin keeps its gameplay UVs. The canopy, delta wing
// edges, nacelles and two recessed outlets have physical height in flight.
inline Tsukino::GraphicsCommon::MeshData interceptorAirframe(Pilot pilot) {
    using namespace Tsukino::GraphicsCommon;
    MeshData mesh;
    mesh.format=VertexFormat::PositionNormalUV;
    mesh.vertexStride=sizeof(VertexPNUV);
    std::vector<VertexPNUV> vertices;
    const auto deck=interceptorProfile(pilot);
    const float span=deck.span;
    const auto roof=[=](float x,float z) {
        const auto bump=[](float x,float z,float w,float length) {
            const float r=x*x/(w*w)+z*z/(length*length);
            return std::max(0.f,1.f-r);
        };
        const float spine=3.8f*bump(x,z-1.f,3.9f,19.f);
        const float glass=4.3f*bump(x,z-deck.glassZ,deck.glassRadius,6.8f);
        const float nacelle=3.4f*bump(std::abs(x)-deck.spacing,z+deck.aft-8.7f,deck.nozzleRadius+0.1f,12.5f);
        const float rib=pilot==Pilot::Kohaku?1.7f*bump(std::abs(x)-12.f,z+7.f,6.8f,4.f):
                        pilot==Pilot::Shion?1.4f*bump(std::abs(x)-7.3f,z+1.f,2.f,12.f):0.f;
        return .45f+spine+glass+nacelle+rib;
    };
    constexpr int steps=40;
    for(int j=0;j<=steps;++j) {
        for(int i=0;i<=steps;++i) {
            const float u=float(i)/steps,v=float(j)/steps;
            const float x=(u-.5f)*span,z=(.5f-v)*span;
            const float dx=roof(x+.25f,z)-roof(x-.25f,z),dz=roof(x,z+.25f)-roof(x,z-.25f);
            vertices.push_back({{x,roof(x,z),z},{-dx,.5f,-dz},{u,v}});
            if(i && j) {
                auto d=static_cast<Tsukino::u32>(vertices.size()-1);
                auto a=d-steps-2, b=d-steps-1, c=d-1;
                mesh.indices.insert(mesh.indices.end(),{a,b,c,b,d,c});
            }
        }
    }
    const auto face=[&](Float3 a,Float3 b,Float3 c,Float3 d,Float3 n,float material) {
        const auto first=static_cast<Tsukino::u32>(vertices.size());
        vertices.insert(vertices.end(),{{a,n,{material,0}},{b,n,{material,0}},
                                        {c,n,{material,1}},{d,n,{material,1}}});
        mesh.indices.insert(mesh.indices.end(),{first,first+1,first+2,first,first+2,first+3});
    };
    const auto outline=interceptorOutline(pilot);
    for(int side:{-1,1}) {
        for(std::size_t i=1;i<outline.size();++i) {
            const auto point=[&](std::size_t j) {
                const float x=side*(outline[j].x-627)*span/1254.f;
                const float z=(627-outline[j].y)*span/1254.f;
                return Float3{x,roof(x,z),z};
            };
            const auto a=point(i-1),b=point(i);
            const float dx=b.x-a.x,dz=b.z-a.z,len=std::hypot(dx,dz);
            const auto belly=[](Float3 v) {
                v.y=-.35f-1.7f*std::max(0.f,1.f-std::abs(v.x)/8.f);
                return v;
            };
            face(a,b,belly(b),belly(a),{-side*dz/len,0,side*dx/len},2.f);
        }
        // Bevelled annulus and hot ceramic core face aft, towards the camera.
        constexpr int segments=14;
        for(int i=0;i<segments;++i) {
            const float a=i*6.2831853f/segments,b=(i+1)*6.2831853f/segments;
            const auto ring=[&](float angle,float rad,float z) {
                return Float3{side*deck.spacing+deck.nozzleRadius*rad*std::cos(angle),
                              .12f+(deck.nozzleRadius+.15f)*rad*std::sin(angle),z-deck.aft};
            };
            face(ring(a,1.0f,2.25f),ring(b,1.0f,2.25f),ring(b,.95f,0.f),ring(a,.95f,0.f),
                 {std::cos((a+b)*.5f),std::sin((a+b)*.5f),-.22f},2.f);
            face(ring(a,.95f,0.f),ring(b,.95f,0.f),ring(b,.62f,.05f),ring(a,.62f,.05f),
                 {0,.12f,-1},3.f);
            face(ring(a,.62f,.05f),ring(b,.62f,.05f),ring(b,0,.35f),ring(a,0,.35f),
                 {0,0,-1},4.f);
        }
    }
    mesh.indexCount=static_cast<Tsukino::u32>(mesh.indices.size());
    mesh.vertexCount=static_cast<Tsukino::u32>(vertices.size());
    mesh.vertexData.resize(vertices.size()*sizeof(VertexPNUV));
    std::memcpy(mesh.vertexData.data(),vertices.data(),mesh.vertexData.size());
    return mesh;
}
} // namespace neon
