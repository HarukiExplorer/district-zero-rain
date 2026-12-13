#pragma once

#include <Tsukino/Core/Math/Matrix.hpp>
#include <cmath>

namespace neon {

// The face finish is packed in the mesh UVs for DistrictFacades.ps.sc.
enum FixtureFinish { CrossingLeft=7, CrossingRight, GuideLamp, Reflector, GateBrass, RoseGlass, PaintedRoof, TrackSurface, PitchedRoof, TankCrown };

// The rear bank starts beyond the widest tower and its service apron.
// Break the silhouette into connected bays. No geometry crosses a row
// boundary, so a complete bay can wrap while it is behind the camera.
template<class Box,class Beam>
void districtTerrace(int district,int side,float z,unsigned seed,int lot,const Box& box,const Beam& beam) {
    using hlslpp::float3;
    const float x=side*(481.f+float((seed>>12)%43));
    const float lip=x-side*50.f;
    const float high=76.f+float((seed>>13)%69);
    const float recess=side*11.f;
    const float base=27.f+float((seed>>1)%9);
    // The quay carries both the small outbuildings and the landmarks.
    box(1,side*503.f,0,z,150,base,137.5f);
    box(3,side*503.f,base,z,152,3,137.5f);
    const float deck=base+3.f;
    switch(district) {
    case 1: { // Stepped apartment blocks behind the shuttered shops.
        const float ledge=lot%2 ? high : high*.72f;
        box(0,x,deck,z,98,ledge-deck,115);
        box(3,x,ledge,z,100,3,117);
        box(0,x+recess,ledge+3,z+16,67,high*.29f,66);
        box(1,x+recess,ledge+3+high*.29f,z+16,26,8,31);
        box(4,lip,deck+6,z-40,4,ledge-deck-10,9);
        break;
    }
    case 2: { // The second track runs through an open-sided girder gallery.
        constexpr float rail=86.f;
        for(int hand : {-1,1}) {
            const float p=x+hand*29;
            box(2,p,deck,z,9,rail-deck,20);
            beam(2,{p,deck,z},{p,rail,z+58},5);
            beam(2,{p,deck,z},{p,rail,z-58},5);
        }
        box(3,x,rail,z,79,8,138);
        box(GuideLamp,x-side*40,rail+2,z,2,2,104);
        if(lot%3==0) box(1,x+recess,rail+8,z,45,26,72);
        break;
    }
    case 3: { // The relay spires are tall enough to catch the high cloud.
        const float mast=lot%3==1 ? high+64 : high;
        box(1,x,deck,z,74,high-deck-23,94);
        box(3,x,high-23,z,81,5,98);
        box(0,x,high-18,z,38,mast-high+18,58);
        box(2,x,mast,z,5,34,7);
        for(int tier : {0,1}) box(Reflector,x,mast+5+tier*14,z,tier?19:37,3,27);
        break;
    }
    case 4: { // Ribbed sluice bank and the travelling crane behind it.
        const float top=lot%3==2 ? high*.87f : 61.f;
        box(1,x,deck,z,94,top-deck,122);
        for(int hand : {-1,1}) {
            const float p=z+hand*39;
            box(2,lip,deck,p,11,top-deck+17,12);
            box(GateBrass,lip-side*6,deck+1,p,3,top-deck+10,5);
        }
        box(3,lip,top+16,z,19,5,104);
        box(2,lip,top+21,z+float(lot-3)*9.f,14,9,20);
        break;
    }
    case 5: { // Flying buttresses brace a row of glowing lancet windows.
        const float spring=high*.68f;
        box(2,x+recess,deck,z,75,high-deck,96);
        box(3,x+recess,high,z,81,6,101);
        box(1,x+recess,high+6,z,31,lot%2 ? 22 : 51,37);
        for(int bay : {-1,0,1}) {
            const float p=z+bay*34;
            beam(3,{lip,deck,p},{x-side*25,spring,p},7);
            box(RoseGlass,x-side*27,spring+1,p,2,high-spring-5,7);
        }
        break;
    }
    default: { // Pairs of inclined heliostats on a stepped survey terrace.
        const float level=high*.62f;
        box(1,x,deck,z,96,level-deck,108);
        box(3,x,level,z,101,4,112);
        for(int hand : {-1,1}) {
            const float p=z+hand*30;
            box(2,x,level+4,p,5,23,8);
            const float3 centre(x,level+27,p);
            const float3 slope(21.f,side*15.f,0.f);
            beam(Reflector,centre-slope,centre+slope,12);
        }
        break;
    }
    }
}

// Low buildings occupy frontage left open between the tall lots. The rail
// platform uses a rear lot instead, to leave the through tracks unobstructed.
template<class Box,class Beam,class Surface>
void districtFrontage(int district,int side,float x,float z,const Box& box,const Beam& beam,const Surface& surface) {
    using hlslpp::float3;
    const float3 up(0.f,1.f,0.f);
    const auto tier=[&](int finish,float cx,float y,float cz,float width,float depth,float topWidth,
                        float topDepth,float height,int sides) {
        const auto point=[&](int k,float w,float d,float py) {
            // Start each four-sided footprint at its corner for straight eaves.
            const float angle=(k+.5f)*6.283185307f/sides;
            const float correction=1.f/std::cos(3.14159265f/sides);
            return float3(cx+.5f*w*correction*std::cos(angle),py,cz+.5f*d*correction*std::sin(angle));
        };
        for (int k=0;k<sides;++k) {
            const auto a=point(k,width,depth,y), b=point(k+1,width,depth,y);
            const auto c=point(k+1,topWidth,topDepth,y+height), d=point(k,topWidth,topDepth,y+height);
            const auto n=hlslpp::normalize(hlslpp::cross(d-a,b-a));
            // Cover the long sloping panels, not the little vertical ends.
            const bool pitched=sides==4 && (district==5?k%2==1:k%2==0);
            const bool tank=district==4 && finish==3 && topWidth<width*.5f;
            if(pitched || tank) surface(pitched?PitchedRoof:TankCrown,a,b,c,d,n,128.f,128.f);
            else surface(finish,a,b,c,d,n,float(hlslpp::length(b-a)),float(hlslpp::length(d-a)));
            if (k%2==0) {
                const auto e=point(k+2,topWidth,topDepth,y+height);
                surface(finish,float3(cx,y+height,cz),d,c,e,up,topWidth*.5f,topDepth*.5f);
            }
        }
    };
    switch(district) {
    case 1: { // Covered market. A row of shopfronts ends in a freestanding awning.
        box(5,x,0,z,54,3,90);
        for (int stall=-1;stall<=1;++stall) {
            const float cz=z+stall*28.f, shop=x+side*7.f;
            box(0,shop,3,cz,34,19,26);
            tier(3,shop,22,cz,38,27,9,23,8,4);
            const float eave=x-side*18.f;
            for (int end:{-1,1}) box(2,eave,3,cz+end*12,2,14,2);
            beam(2,{eave,17,cz},{shop-side*16.f,21,cz},2.f);
            tier(3,eave+side*5.f,17,cz,16,27,9,25,3,4);
            box(4,shop-side*17.4f,13,cz,1.5f,4,13);
        }
        break;
    }
    case 2: { // Elevated station. Both ends of the butterfly canopy stay open.
        for (int end:{-1,1}) {
            box(5,x,0,z+end*31.f,25,5,23);
            box(2,x,5,z+end*31.f,13,46,13);
        }
        box(3,x,51,z,62,5,92);
        box(1,x+side*15,56,z,19,17,38);
        for (int end:{-1,0,1}) {
            const float cz=z+end*36.f;
            box(2,x,56,cz,3,20,3);
            for (int wing:{-1,1}) beam(2,{x,73,cz},{x+wing*26,83,cz},2.f);
        }
        for (int wing:{-1,1}) {
            const float in=x+wing, out=x+wing*29.f;
            const float3 a(in,76,z-45),b(out,85,z-45),c(out,85,z+45),d(in,76,z+45);
            const auto n=hlslpp::normalize(float3(-wing*9.f,28.f,0.f));
            surface(3,a,b,c,d,n,30,90);
            surface(2,d,c,b,a,-n,30,90);
        }
        break;
    }
    case 3: { // A low relay exchange with three sawtooth roof monitors and a Yagi.
        box(5,x,0,z,55,3,76);
        box(1,x,3,z,51,26,72);
        for (int bay=-1;bay<=1;++bay) {
            const float cz=z+bay*23.f;
            tier(2,x,29,cz,52,22,44,6,9,4);
            box(3,x,38,cz,44,1.5f,6);
        }
        const float mast=x-side*12;
        box(2,mast,39.5f,z,3,24,3);
        beam(2,{mast-15,64,z},{mast+15,64,z},2.f);
        for(int element=0;element<5;++element) {
            const float px=mast-13+6.f*element, span=12.f-1.6f*element;
            beam(3,{px,64,z-span},{px,64,z+span},1.5f);
        }
        break;
    }
    case 4: { // Paired storage tanks. The outlet pipe turns down into the pump apron.
        for (int end:{-1,1}) {
            const float cz=z+end*24.f, h=end<0?40.f:30.f;
            tier(5,x,0,cz,47,44,47,44,3,12);
            tier(2,x,3,cz,42,39,42,39,h,12);
            tier(3,x,3+h,cz,43,40,13,12,6,12);
            for (int ring=1;ring<=2;++ring)
                tier(3,x,3+h*ring/3.f,cz,42.8f,39.8f,42.8f,39.8f,1.2f,12);
            const float pipe=x-side*28.f;
            beam(GateBrass,{x-side*19.f,11,cz},{pipe,11,cz},3.5f);
            beam(GateBrass,{pipe,11,cz},{pipe,0,cz},3.5f);
        }
        break;
    }
    case 6: { // Low transit telescope with its slit along the local meridian.
        box(5,x,0,z,42,3,66);
        tier(1,x,3,z,39,59,34,53,18,8);
        tier(3,x,21,z,35,54,19,32,12,8);
        const float3 axis(x,33,z);
        for(int hand:{-1,1})
            beam(2,{x+hand*7.f,26,z},axis+float3(hand*6.f,8,0),2.5f);
        const float3 front=axis+float3(-side*12.f,17,-14);
        beam(GateBrass,axis+float3(side*6.f,4,6),front,5.f);
        box(Reflector,float(front.x),float(front.y),float(front.z),8,2,9);
        break;
    }
    default: { // Side chapel. A long pitched nave leads into an octagonal apse.
        box(5,x,0,z,42,3,71);
        box(2,x,3,z,38,25,65);
        tier(3,x,28,z,45,69,4,65,21,4);
        const float end=z+38.f;
        tier(2,x,0,end,30,25,30,25,26,8);
        tier(3,x,26,end,34,28,4,4,15,8);
        for(int bay=-1;bay<=1;++bay) {
            const float cz=z+bay*21.f;
            for(int hand:{-1,1}) {
                beam(2,{x+hand*25.f,1,cz},{x+hand*18.f,28,cz},4.f);
                box(RoseGlass,x+hand*19.1f,10,cz+5,1.1f,12,2.8f);
            }
        }
        break;
    }
    }
}
} // namespace neon
