#pragma once

#include <Tsukino/GraphicsCommon/Mesh/MeshData.hpp>
#include <Tsukino/GraphicsCommon/Vertex/VertexPNUV.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace neon {

// The illustrated upper skin keeps its gameplay UVs. The canopy, delta wing
// edges, nacelles and two recessed outlets have physical height in flight.
inline Tsukino::GraphicsCommon::MeshData interceptorAirframe() {
    using namespace Tsukino::GraphicsCommon;
    MeshData mesh;
    mesh.format=VertexFormat::PositionNormalUV;
    mesh.vertexStride=sizeof(VertexPNUV);
    std::vector<VertexPNUV> vertices;
    constexpr float span=45.f;
    const auto roof=[](float x,float z) {
        const auto bump=[](float x,float z,float w,float length) {
            const float r=x*x/(w*w)+z*z/(length*length);
            return std::max(0.f,1.f-r);
        };
        const float spine=3.8f*bump(x,z-1.f,3.9f,19.f);
        const float glass=4.3f*bump(x,z-7.7f,2.65f,6.8f);
        const float nacelle=3.4f*bump(std::abs(x)-5.75f,z+4.5f,1.65f,12.5f);
        return .45f+spine+glass+nacelle;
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
    // Silhouette of the right half of the painted interceptor in a 384px frame.
    // Each span has a dark metal trailing edge where the deck turns away.
    constexpr int outline[][2]={{192,22},{211,94},{208,114},{226,148},{228,178},
        {233,169},{238,151},{242,151},{249,175},{250,183},{289,226},
        {301,245},{345,343},{306,307},{258,265},{255,263},{251,290},
        {248,303},{236,303},{232,295},{229,260},{212,259},{197,304},{192,306}};
    for(int side:{-1,1}) {
        for(unsigned i=1;i<sizeof(outline)/sizeof(outline[0]);++i) {
            const auto point=[&](unsigned j) {
                const float x=side*(outline[j][0]-192)*span/384.f;
                const float z=(192-outline[j][1])*span/384.f;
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
                return Float3{side*5.75f+1.55f*rad*std::cos(angle),
                              .12f+1.70f*rad*std::sin(angle),z};
            };
            face(ring(a,1.0f,-11.1f),ring(b,1.0f,-11.1f),ring(b,.95f,-13.35f),ring(a,.95f,-13.35f),
                 {std::cos((a+b)*.5f),std::sin((a+b)*.5f),-.22f},2.f);
            face(ring(a,.95f,-13.35f),ring(b,.95f,-13.35f),ring(b,.62f,-13.30f),ring(a,.62f,-13.30f),
                 {0,.12f,-1},3.f);
            face(ring(a,.62f,-13.30f),ring(b,.62f,-13.30f),ring(b,0,-13.00f),ring(a,0,-13.00f),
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
