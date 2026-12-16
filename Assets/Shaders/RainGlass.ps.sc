$input v_texcoord0
#include <bgfx_shader.sh>
#include "YardAtmosphere.sh"

SAMPLER2D(s_albedo, 0);
SAMPLER2D(s_metallicRoughness, 2);
SAMPLER2D(s_emissiveMap, 3);
SAMPLER2D(s_aoMap, 4); // Dedicated rail-bed painting for the Old Quarter approach.
uniform vec4 u_user0[24];

float randomCell(vec2 cell)
{
    return fract(sin(dot(cell, vec2(19.913, 71.753))) * 40715.638);
}

float rainfall(vec2 uv, float t, vec2 grid, float speed)
{
    vec2 rainPos = vec2(uv.x + uv.y*0.075, uv.y) * grid;
    float column = floor(rainPos.x);
    rainPos.y -= t * speed * (0.78 + 0.5*randomCell(vec2(column, 1.0)));
    vec2 cell = floor(rainPos);
    vec2 f = fract(rainPos);
    float seed = randomCell(cell);
    float shaft = 1.0 - smoothstep(0.035, 0.115, abs(f.x - (0.15 + 0.7*seed)));
    float tail = smoothstep(0.14, 0.70, f.y) * (1.0-smoothstep(0.70,0.74,f.y));
    return shaft * tail * smoothstep(0.71,0.96,seed);
}

vec2 cityUv(vec2 p)
{
    // Mirror only the vertical axis so the flight never crosses a hard texture seam.
    float wrappedX=1.0-abs(fract(p.x*0.5)*2.0-1.0);
    return vec2(mix(clamp(p.x, 0.001, 0.999),wrappedX,u_user0[4].w), 1.0 - abs(fract(p.y*0.5)*2.0-1.0));
}

// Mirror districtArchitecture's 24 lots, including the setback of the
// fixture on each side. Only wet pavement beside the flight lane receives
// the wash. The soft footprint ends before its nearest-lot boundary.
vec3 streetSpill(vec2 ground,float sector,float t,vec3 paint)
{
    // Sample the footprint before any lot-dependent returns. In perspective
    // several pavement ridges may project into a single distant pixel.
    float footprint=fwidth(ground.y);
    float side=sign(ground.x), x=abs(ground.x);
    if (x<68.0 || x>238.0) return vec3(0.0,0.0,0.0);
    float dx=0.0, dz=0.0;
    vec3 lamp=vec3(0.0,0.0,0.0);
    if (sector>1.5 && sector<2.5) {
        // Three lamps per span, 25 units inboard from the track centre.
        float z=floor((ground.y+399.0)/46.0+0.5)*46.0-399.0;
        dx=(x-(side<0.0 ? 128.0 : 149.0))/39.0;
        dz=(ground.y-z)/22.0;
        lamp=vec3(0.026,0.145,0.171)*(0.16+0.84*railLamp(z,side,t));
    } else {
        float shift=sector<1.5 ? -55.0 : sector<3.5 ? -1.0 : sector<4.5 ? 38.0 :
                    sector<5.5 ? -44.0 : side*11.0;
        float index=floor((ground.y+399.0-shift)/138.0);
        float z=-330.0+138.0*index+shift;
        float row=index-24.0*floor(index/24.0);
        float lot=mod(row+sector+(side<0.0?0.0:3.0),6.0);
        // Tall blocks replace these fixtures. The vacant lot at the early
        // turnout must also stay dark before the first crossing is visible.
        if ((index<0.0 && u_user0[8].y< -40.0) || lot==1.0 || lot==3.0 || lot==4.0)
            return vec3(0.0,0.0,0.0);
        dz=(ground.y-z)/60.0;
        if (sector<1.5) {
            if (lot==2.0) return vec3(0.0,0.0,0.0);
            float left=crossingLens(-1.0,t);
            dx=(x-117.0-side*(3.0-6.0*left))/33.0;
            lamp=vec3(0.193,0.046,0.019);
        } else {
            // Same integer lot key as FlightCinematic.hpp. Repeating at 24
            // rows keeps the lamp fixed when the camera wraps at 3312.
            uint key=uint(row*73.0+(side+2.0)*19.0+sector*37.0);
            uint seed=(key*key*731u+key*9863u+743u)^((key*23059u)>>5);
            float anchor=148.0+float((seed>>7)%57u);
            dx=(x-anchor+25.0)/59.0;
            if (sector<3.5) {
                float shine=relaySheen(vec3(-side*0.39,0.59,-0.72),t);
                lamp=lot==2.0 ? vec3(0.051,0.037,0.069) :
                     vec3(0.113,0.065,0.182)*(0.28+0.72*shine);
            } else if (sector<4.5) {
                float hoist=lot==5.0 ? 74.0 : 61.0;
                float wave=gateRipple(vec3(side*anchor,hoist,z-index*138.0+row*138.0),t);
                lamp=mix(vec3(0.087,0.057,0.021),vec3(0.059,0.154,0.124),wave);
            } else if (sector<5.5) {
                vec3 pane=roseGlass(vec2(side*anchor+dx*6.0,42.0+dz*6.0));
                lamp=pane*(0.39+0.047*sin(t*0.85+42.0*0.09));
            } else {
                lamp=mix(vec3(0.129,0.071,0.020),vec3(0.042,0.150,0.180),railLamp(z,side,t));
            }
        }
    }
    float span=max(0.0,1.0-dx*dx-dz*dz);
    float pool=smoothstep(0.021,0.22,dot(paint,vec3(0.24,0.61,0.15)));
    float edge=smoothstep(68.0,89.0,x)*(1.0-smoothstep(210.0,238.0,x));
    // Narrow glints break across the ridges in the wet paving. The sampling
    // phase is local to the lot, so nothing swims as the camera pitches.
    float pitch=(sector>1.5 && sector<2.5) ? 22.0 : 60.0;
    float detail=1.0-smoothstep(1.2,3.0,51.0*footprint/pitch);
    float seam=sin(dz*51.0+4.0*pool+dx*1.4)*detail;
    float shine=(1.0-smoothstep(0.0,0.47,abs(dx+0.09*seam)))*(0.87+0.32*seam);
    return lamp*span*span*(0.37+1.23*pool+shine)*edge;
}

// The elevated decks and the lock have their own continuous banks. On
// the other streets, long expansion joints and their drain covers anchor
// the gaps between lots without duplicating the painted plaza off-axis.
vec3 yardBanks(vec3 road,vec2 ground,float sector,float tilt)
{
    if (tilt<=0.0) return road;
    float x=abs(ground.x);
    float outer=smoothstep(160.0,405.0,x);
    float shade=smoothstep(102.0,154.0,x);
    vec3 ambient=yardMistColor(sector);
    road*=1.0-tilt*(0.26*shade+0.31*outer);
    road=mix(road,ambient*0.38,0.58*outer*tilt);
    float edge=sector<1.5 ? 94.0 : sector<2.5 ? 113.0 : sector<3.5 ? 99.0 :
               sector<4.5 ? 96.0 : sector<5.5 ? 104.0 : 112.0;
    float joint=x-edge;
    float width=max(0.45,fwidth(x));
    float slab=1.0-smoothstep(0.0,width,max(-joint,joint-13.0));
    float rail=1.0-smoothstep(0.65,0.65+width,min(abs(joint-1.5),abs(joint-11.5)));
    float depth=fwidth(ground.y);
    float ribs=0.5+0.5*cos(ground.y*1.36590985);
    float cover=1.0-smoothstep(4.0,4.0+max(1.0,depth),abs(mod(ground.y+399.0,46.0)-23.0));
    float detail=(1.0-smoothstep(0.8,4.0,width))*smoothstep(0.0,0.7,tilt);
    float steel=mix(0.35,0.83,ribs)*(1.0-smoothstep(1.5,5.0,depth));
    vec3 metal=road*(0.23+steel*0.44)+ambient*(0.08+0.18*steel);
    metal+=ambient*rail*0.86+vec3(0.092,0.062,0.029)*rail*cover;
    return mix(road,metal,slab*detail);
}

vec3 yardSurface(vec2 ground,float sector,float t,vec2 filmOffset)
{
    // One painted location spans the flight corridor. Three mirror pairs in Z
    // make one full 3312-unit street loop, even through a long radio call.
    vec2 uv=streetTile(ground);
    vec3 paint=texture2D(s_metallicRoughness,uv).rgb;
    float wetness=smoothstep(.04,.34,max(paint.r,max(paint.g,paint.b)));
    // Only the water film refracts the second image. The first exposure,
    // kerbs, footing lights and their meshes stay on surveyed coordinates.
    if (u_user0[1].w>0.0 || (u_user0[20].w>.5 && u_user0[20].z>=0.0)) {
        vec3 reflected=texture2D(s_metallicRoughness,streetTile(ground+filmOffset)).rgb;
        paint+=(reflected-paint)*(.18+.65*wetness);
    }
    vec3 surface=paint*.76+vec3(.006,.008,.010);
    if (sector<1.5) {
        // Warm shopfronts beyond the crossing signals.
        float curb=exp(-abs(abs(ground.x)-149.0)*.030);
        surface+=vec3(.038,.008,.0025)*curb*wetness;
    } else if (sector<2.5) {
        float steel=smoothstep(.008,.060,paint.b-paint.r);
        surface+=vec3(.008,.022,.032)*steel*wetness;
    } else if (sector<3.5) {
        float metal=smoothstep(.025,.15,paint.b-paint.g);
        surface+=vec3(.023,.009,.036)*metal*wetness*(.5+.5*cos(6.28318*uv.y+t*.55));
    } else if (sector<4.5) {
        // Water moves while the painted grating and concrete keep ground contact.
        float water=smoothstep(.014,.072,paint.g-paint.r);
        float wave=sin(uv.y*148.0+sin(uv.x*24.0)+t*1.6)*cos(uv.x*47.0-t*.8);
        surface+=vec3(.006,.032,.030)*water*wave*wetness;
    } else if (sector<5.5) {
        float brass=smoothstep(.016,.095,paint.r-paint.b);
        surface+=vec3(.036,.019,.008)*brass*wetness;
    } else {
        // A grazing dawn reflection travels around the inlaid brass azimuth ring.
        float brass=smoothstep(.014,.088,paint.r-paint.b);
        vec2 radial=(uv-.5)*2.0;
        vec2 direction=vec2(cos(t*.16),sin(t*.16));
        float reflection=pow(max(dot(radial,direction)/max(.04,length(radial)),0.0),12.0);
        surface+=vec3(.13,.066,.019)*brass*wetness*(.18+.82*reflection);
    }
    return yardBanks(surface,ground,sector,u_user0[4].w)+streetSpill(ground,sector,t,paint);
}

// Project the twin outlets across the water plane, then spread their
// highlights along the flight path. A lamp directly below the sprite
// would slip towards the hull as the camera pitches over the pilot.
vec3 engineGlint(vec2 ground,vec4 lamp,vec4 tint,float film,float t)
{
    vec3 eye=u_user0[4].xyz;
    float ratio=eye.y/max(eye.y+lamp.z,0.001);
    vec2 offset=ground-mix(eye.xz,lamp.xy,ratio);
    float size=max(0.6,lamp.w/5.75);
    float lengthwise=offset.y/(36.0+17.0*size);
    float crosswise=(abs(offset.x)-lamp.w*ratio)/(2.5+1.7*size);
    float wash=exp(-lengthwise*lengthwise-crosswise*crosswise*.074);
    float spark=exp(-2.1*lengthwise*lengthwise-crosswise*crosswise);
    float wave=ground.y*1.36590985+ground.x*0.25;
    float capillary=sin(ground.x*0.46-ground.y*0.311123910+t*1.8);
    float ripple=sin(wave+film*8.1+t*2.6+capillary*2.5)*(1.0-smoothstep(0.75,3.7,fwidth(wave)));
    float broken=0.53+0.57*film+0.26*ripple+0.12*capillary;
    vec3 sheen=tint.rgb*0.17*wash+mix(tint.rgb,vec3(0.81,0.92,0.98),0.21)*0.60*spark;
    return sheen*broken*tint.w;
}

vec3 runningLine(vec3 ground,vec2 p)
{
    vec4 track=u_user0[22], turn=u_user0[23];
    float radius=turn.z, angle=turn.w;
    vec2 normal=vec2(cos(angle),sin(angle));
    vec2 tangent=vec2(-normal.y,normal.x);
    vec2 centre=vec2(track.y-radius,turn.y);
    vec2 fromCentre=p-centre;
    float onExit=dot(fromCentre-radius*normal,tangent);
    float distance=p.y;
    float offset=p.x-track.y;
    if (p.y>turn.y) {
        if (onExit<0.0) {
            offset=length(fromCentre)-radius;
            distance=turn.y+radius*atan2(fromCentre.y,fromCentre.x);
        } else {
            offset=dot(fromCentre,normal)-radius;
            distance=turn.y+radius*angle+onExit;
        }
    }
    // At the turnout the elevated bed lowers into the road. Its two rails meet the
    // photographed railheads at the same tangent and their measured 44.4-unit gauge.
    float width=mix(track.z,79.2,smoothstep(turn.y,turn.y+radius*angle,distance));
    float u=offset/width+0.5;
    if (u<=0.0 || u>=1.0 || distance>=turn.y+radius*angle+66.0) return ground;
    float v=fract((turn.x-distance)/track.w);
    vec3 paint=texture2D(s_aoMap,vec2(u,v)).rgb;
    float head=1.0-smoothstep(.015,.043,abs(abs(u-.5)-.28));
    float endDistance=distance-turn.y-radius*angle;
    float inRoad=smoothstep(-124.0,14.0,endDistance);
    float merge=1.0-smoothstep(-8.0,62.0,endDistance);
    float edge=smoothstep(0.0,.036,min(u,1.0-u));
    vec3 steel=paint*vec3(.35,.43,.47)+vec3(.004,.007,.009);
    return mix(ground,steel,edge*merge*mix(1.0,head,inRoad));
}

void main()
{
    vec2 uv = v_texcoord0;
    vec2 screenUv = uv;
    float cameraMix = u_user0[4].w;
    bool atYard=u_user0[8].x>0.0;
    vec2 groundXZ=vec2(0.0,0.0);
    float distanceFog = 0.0;
    float skyCoverage = 0.0;
    vec2 skylineUv = vec2(0.5, 0.5);
    if (atYard)
    {
        vec3 eye = u_user0[4].xyz;
        vec3 ray = u_user0[7].xyz + (2.0*uv.x-1.0)*u_user0[5].xyz*u_user0[5].w
                                  + (1.0-2.0*uv.y)*u_user0[6].xyz*u_user0[6].w;
        float planeDepth = eye.y / max(-ray.y,0.0001);
        float travel = min(3500.0, planeDepth);
        vec3 ground = eye + travel*ray;
        groundXZ=ground.xz;
        uv = vec2(0.5+ground.x/u_user0[7].w,0.5-(ground.z-u_user0[8].y)/640.0);
        distanceFog = yardMist(travel,cameraMix);
        vec3 direction=normalize(ray);
        // Sky is behind the horizon, never a replacement for the street at
        // the feet of a visible tower. The lowest skyline meets distant haze.
        skyCoverage=cameraMix*smoothstep(1280.0,2880.0,planeDepth)*smoothstep(-.175,.018,direction.y);
        // At full tilt only a narrow strip is above the street. Frame the
        // painted roofline and its taller landmarks together in that strip.
        skylineUv=clamp(vec2(0.5+atan2(direction.x,direction.z)*0.43,
                             0.57-direction.y*2.25),vec2(0.004,0.004),vec2(0.996,0.996));
    }
    float t = u_user0[1].x;
    float zone = u_user0[1].y;
    float damage = u_user0[1].z;
    float bomb = u_user0[1].w;
    float boss = u_user0[2].z;
    vec2 pulseCenter = u_user0[2].xy;
    float transit = u_user0[2].w;
    float steering = u_user0[3].w;

    float aspect = u_user0[3].z;
    float discharge = 0.0;
    vec2 warp = vec2(0.0,0.0);
    if (bomb>0.0) {
        vec2 scale = vec2(aspect,1.0);
        // Strike coordinates belong to the playfield, independent of the
        // projected yard. Apply the displacement to the wet surface only.
        vec2 surfacePos = screenUv*scale;
        vec2 delta = (screenUv-pulseCenter)*scale;
        float guard = u_user0[9].w;
        float guardRadius = smoothstep(0.0,1.0,1.0-guard)*u_user0[11].w;
        float ignition = (1.0-smoothstep(0.0,0.022,abs(length(delta)-guardRadius)))*guard;
        warp = delta/max(length(delta),0.01)*ignition*0.004;
        discharge = ignition;
        for (int i=0;i<5;++i) {
            vec4 lineEnds = u_user0[10+i*2];
            vec4 mark = u_user0[11+i*2];
            if (mark.z>0.0) {
                vec2 along = lineEnds.zw-lineEnds.xy;
                float nearest = clamp(dot(surfacePos-lineEnds.xy,along)/max(dot(along,along),0.000001),0.0,1.0);
                vec2 across = surfacePos-(lineEnds.xy+nearest*along);
                float lane=length(across);
                vec2 radial=surfacePos-lineEnds.zw;
                float radius=length(radial);
                float fill=1.0-smoothstep(0.0,max(mark.x,0.003),lane);
                float pool=1.0-smoothstep(0.0,max(mark.y,0.003),radius);
                float light=max(fill*.68,pool)*mark.z*mark.z;
                float phase=1.0-mark.z;
                if(mark.y>0.0) {
                    // A fast compression rim followed by a reflected trough.
                    // Both originate at the live impact, even for a chain
                    // cast without a target where the two endpoints coincide.
                    float front=radius-mark.y*(.1+1.08*smoothstep(0.0,.72,phase));
                    float crest=1.0-smoothstep(.0,.013,abs(front));
                    float trough=1.0-smoothstep(.0,.019,abs(front+.026));
                    light=max(light,crest*.85*mark.z);
                    warp+=radial/max(radius,.008)*(.006*crest-.0035*trough)*mark.z;
                } else {
                    // The two rails leave parallel furrows. The travelling
                    // contact runs the same length in the same time as the art.
                    float contact=1.0-smoothstep(.0,.19,abs(nearest-phase*1.75));
                    float lip=1.0-smoothstep(.0,.009,abs(lane-.87*mark.x));
                    light=max(light,lip*(.42+.58*contact)*mark.z);
                }
                discharge=max(discharge,light);
                warp+=across/max(lane,.006)*light*.003;
            }
        }
        // Limit overlapping waves from simultaneous fuses. The low-glare
        // setting also reduces refraction, not just its reflected colour.
        warp*=bomb*.009/max(.009,length(warp));
        warp/=scale;
    }

    vec2 world = (uv - 0.5) * u_user0[3].xy + 0.5;
    world.y -= transit;
    world.x += steering*0.043 + sin(t*0.23+world.y*3.3) * 0.006;
    float canal = 1.0-smoothstep(0.08,0.46,abs(uv.x-0.50+0.022*sin(world.y*13.0)));
    float ripples = sin(world.y*152.0+t*4.4) + sin(world.y*79.0-t*2.8+uv.x*21.0);
    world.x += ripples * canal * 0.0017;
    world += warp;
    float sweep = 1.0-smoothstep(0.0,0.052,abs(uv.y-fract(t*0.19)));
    world.x += sweep * boss * (sin(uv.y*229.0+t*7.0)*0.0017);

    vec3 cyan = vec3(0.10,0.62,0.76);
    vec3 sodium = vec3(0.92,0.29,0.095);
    vec3 violet = vec3(0.52,0.20,0.85);
    vec3 neon = zone<1.5 ? cyan : (zone<2.5 ? sodium : violet);

    float shimmer = 0.54 + 0.46*sin(world.y*137.0+t*2.2+sin(world.x*13.0));
    // The complete yard hides the canal, including during the low camera
    // shot. Only the approach ever samples both paintings. Branch on a
    // frame uniform so texture gradients agree within every 2x2 quad.
    float outer = smoothstep(0.16,0.49,abs(uv.x-0.5));
    vec3 wet = vec3(0.0,0.0,0.0);
    if (!atYard || u_user0[8].y < -40.0) {
        vec3 city = texture2D(s_albedo,cityUv(world)).rgb;
        if (damage>0.0) {
            float glitch = damage * sin(uv.y*26.0+t*33.0)*0.008;
            city.r = texture2D(s_albedo,cityUv(world + vec2(glitch,0.0))).r;
            city.b = texture2D(s_albedo,cityUv(world - vec2(glitch,0.0))).b;
        }
        vec3 reflection = texture2D(s_albedo,cityUv(world + vec2(0.04+ripples*0.004,0.025))).rgb;
        wet = city * (0.67 + 0.15*(1.0-canal)) + reflection*canal*(0.12+0.19*shimmer);
        float lamps = smoothstep(0.055,0.36,max(city.r,max(city.g,city.b)));
        wet += neon*(lamps*(0.026+0.023*shimmer) + canal*shimmer*0.004);
        // Warm reflected sky and cold window glass share the cockpit artwork's palette.
        float redSky = 0.5+0.5*sin(world.y*8.0+world.x*4.0);
        wet += outer*lamps*(vec3(0.13,0.013,0.007)*redSky + vec3(0.002,0.031,0.041)*(1.0-redSky));
    }
    if (atYard) {
        // This strip enters through the far edge of the overhead playfield
        // before the first foundation. The yard stays in view after combat resumes.
        float yard=max(smoothstep(-580.0,-442.0,groundXZ.y),smoothstep(-140.0,-40.0,u_user0[8].y));
        // A pressure trough follows the crest in the same clock as the
        // reflected light below. At full tilt no offset may reach the skyline.
        vec2 film=warp*vec2(aspect,1.0);
        if (u_user0[20].w>.5 && u_user0[20].z>=0.0) {
            bool breaking=u_user0[20].w>1.5;
            vec2 delta=(screenUv-u_user0[20].xy)*vec2(aspect,1.0);
            float radius=length(delta);
            float age=u_user0[20].z;
            float front=radius-age*(breaking ? u_user0[21].w : 1.34);
            float crest=1.0-smoothstep(.0,.034,abs(front));
            float trough=1.0-smoothstep(.0,.046,abs(front+.046));
            vec3 lamp=u_user0[21].rgb;
            float amplitude=max(lamp.r,max(lamp.g,lamp.b))*(breaking ? .0042 : .0075);
            float decay=breaking ? 1.0-smoothstep(.16,.36,age) : 1.0-smoothstep(.22,.80,age);
            film+=delta/max(.025,radius)*(crest-.54*trough)*amplitude*decay;
        }
        film*=.009/max(.009,length(film));
        vec2 offset=film*vec2(640.0,-640.0)*(1.0-cameraMix);
        wet=mix(wet,yardSurface(groundXZ,u_user0[8].x,t,offset),yard);
    }
    if (u_user0[22].z>0.0) {
        vec2 railGround=atYard ? groundXZ : vec2((screenUv.x-.5)*aspect*640.0,
                                                 (.5-screenUv.y)*640.0+u_user0[22].x);
        wet=runningLine(wet,railGround);
    }
    if (u_user0[22].z<0.0) {
        // The test deck uses the railway constants instead of running a
        // second full-screen pass. Its three lanes follow the actual targets.
        vec4 deck = u_user0[22];
        vec2 metres = screenUv*vec2(aspect*640.0,640.0);
        vec2 cell = abs(fract(vec2(screenUv.x*4.0,(metres.y-t*56.0)/96.0)+.5)-.5);
        float tie = 1.0-smoothstep(.002,.015,cell.y);
        float rib = 1.0-smoothstep(.002,.014,cell.x);
        float lampsAtEdge = 1.0-smoothstep(.0,.06,cell.x);
        float lightBar = 1.0-smoothstep(.0,.17,cell.y);
        float surface = dot(wet,vec3(.23,.66,.11));
        // Lift the flooded pavement into a cool, subdued training projection.
        // Leave the moving graze aperture and the live rounds in full colour.
        wet = mix(wet,vec3(.04,.32,.41)*surface,.68)+vec3(.001,.004,.008);
        wet += vec3(.026,.070,.088)*(.09*tie+.14*rib+.60*lightBar*lampsAtEdge);
        float lane = abs(screenUv.x-deck.x)*aspect*640.0;
        float reach = smoothstep(.0,.24,deck.y-screenUv.y*.72);
        float strip = 1.0-smoothstep(12.0,48.0,lane);
        wet += vec3(.001,.013,.016)*reach*strip*deck.w;
        vec2 glowDelta = (screenUv-vec2(.5+steering,u_user0[23].w))*vec2(aspect,1.0);
        glowDelta.y -= .045;
        vec2 falloff = glowDelta*vec2(22.0,10.0);
        float glow = exp(-dot(falloff,falloff));
        wet += u_user0[23].rgb*glow*(.014+.12*surface)*(.65+.35*shimmer);
    }
    if (cameraMix>0.0 && bomb<=0.0) {
        float film=smoothstep(0.018,0.29,dot(wet,vec3(0.24,0.61,0.15)));
        vec3 chase=engineGlint(groundXZ,u_user0[10],u_user0[11],film,t);
        chase+=engineGlint(groundXZ,u_user0[12],u_user0[13],film,t);
        wet+=chase*smoothstep(0.22,0.90,cameraMix);
    }
    // Keep rain in lens space. The flight field and the full-width cinematic
    // share their optical centre even while instruments develop at the edges.
    float frameAspect=cameraMix>0.0?u_user0[8].w:aspect;
    vec2 rainUv = vec2((screenUv.x-0.5)*frameAspect+0.5*aspect, screenUv.y);
    float rain = rainfall(rainUv,t,vec2(70.0,16.0),4.8)
               + rainfall(rainUv+vec2(steering*0.16,0.31),t,vec2(64.0,8.0),7.4)*(0.18+0.68*outer);
    wet += mix(vec3(0.27,0.49,0.57),neon,0.28) * rain * 0.17;
    bool pressure = u_user0[20].w>1.5;
    if (u_user0[20].w<-.5 || pressure) {
        // Each light cell follows the live traffic above its own pavement.
        // Suppress chrome highlights before the reflected shot, not after
        // the enemy cores or their warnings have been composited.
        // The pressure front occupies 20 and 21. Four spare strike
        // channels retain the iris even when a bomb broke the bar.
        vec4 iris=pressure ? vec4(u_user0[13].w,u_user0[15].w,u_user0[17].w,u_user0[19].w) : u_user0[21];
        vec2 grid=smoothstep(vec2(.11,.10),vec2(.89,.90),screenUv);
        float crowd=mix(mix(iris.x,iris.y,grid.x),mix(iris.z,iris.w,grid.x),grid.y);
        vec2 pilot=pressure ? vec2(.5+steering,u_user0[20].w-2.0) : u_user0[20].xy;
        vec2 cockpit=(screenUv-pilot)*vec2(aspect,1.0);
        float local=1.0-smoothstep(.002,.073,dot(cockpit,cockpit));
        float pavement=dot(wet,vec3(.24,.63,.13));
        float metal=smoothstep(.033,.22,pavement);
        float irisStop=crowd*(.34+.29*metal+.17*local);
        vec3 shadow=vec3(.002,.004,.009)+pavement*vec3(.10,.16,.26);
        wet=mix(wet,min(wet,shadow),irisStop);
        // A reflected muzzle and a grazing spark run down wet glass.
        // Keep the ripples elliptical, broken by the moving water film.
        for(int i=0;i<3;++i) {
            if(!pressure && float(i)<u_user0[20].z) {
                vec4 bulb=u_user0[10+i*2];
                vec4 tint=u_user0[11+i*2];
                vec2 p=(screenUv-bulb.xy)*vec2(aspect,1.0)/max(bulb.w,.001);
                p.y-=.11; // Pool the reflection slightly downstage of its source.
                float age=bulb.z;
                float alive=1.0-smoothstep(.04,1.0,age);
                vec2 ribbon=vec2(p.x+.021*ripples,p.y*.58);
                float d=length(p*vec2(.92,1.34))+.022*ripples;
                float ripple=1.0-smoothstep(.012,.084,abs(d-(.16+.73*age)));
                float pool=max(0.0,1.0-dot(ribbon,ribbon*vec2(7.5,1.7)));
                float broken=pool*pool*(.36+.64*shimmer);
                wet+=tint.rgb*tint.w*alive*(.074+.16*metal)*(broken+.40*ripple);
            }
        }
    }
    wet += u_user0[9].rgb*discharge*(0.13+0.13*shimmer) + vec3(0.30,0.035,0.12)*boss*sweep*0.09;
    if (pressure) {
        // A break has no charge-up. Only the wet surface catches the
        // travelling light, under the HUD, airframes and collapsing rounds.
        vec2 delta=(screenUv-u_user0[20].xy)*vec2(aspect,1.0);
        float radius=length(delta);
        float age=u_user0[20].z;
        float front=radius-age*u_user0[21].w;
        float crest=smoothstep(-0.121,-0.015,front)*(1.0-smoothstep(-0.015,0.032,front));
        float shine=smoothstep(0.031,0.32,dot(wet,vec3(.24,.62,.14)));
        float flash=(1.0-smoothstep(0.0,0.32,age))*(1.0-smoothstep(0.0,0.34,radius));
        float spill=crest*(1.0-smoothstep(.16,.36,age))+flash*.78;
        wet+=u_user0[21].rgb*(.055+.38*shine)*spill;
    } else if (u_user0[20].w>0.5) {
        // Reflected light belongs to the street. The travelling crest catches bright
        // roof edges and streaks of standing water without bleaching ships or instruments.
        vec2 delta=(screenUv-u_user0[20].xy)*vec2(aspect,1.0);
        float age=u_user0[20].z;
        float radius=length(delta);
        float surface=smoothstep(0.025,0.37,dot(wet,vec3(.24,.62,.14)));
        float charge=smoothstep(-.76,-.14,age)*(1.0-smoothstep(-.06,.04,age));
        wet*=1.0-charge*.26;
        if(age>=0.0) {
            float front=abs(radius-age*1.34);
            float crest=(1.0-smoothstep(.008,.062,front))*(1.0-smoothstep(.22,.8,age));
            float pool=exp(-dot(delta*vec2(3.6,2.3),delta*vec2(3.6,2.3))-age*5.8);
            vec3 light=mix(u_user0[21].rgb,vec3(1.0,.94,.85),.36);
            wet+=light*(crest*(.09+.56*surface)+pool*(.08+.52*surface));
        }
    }
    wet=mix(wet,yardMistColor(u_user0[8].x),distanceFog);
    if (skyCoverage>0.0)
    {
        vec3 sky = texture2D(s_emissiveMap,skylineUv).rgb;
        vec3 skyline = sky*mix(0.44,0.79,u_user0[8].z) + vec3(0.018,0.022,0.032) + neon*0.012;
        wet = mix(wet,skyline,skyCoverage);
    }
    float aperture=frameAspect/mix(aspect,frameAspect,cameraMix);
    float vignette = 1.0-0.32*smoothstep(0.25,0.77,length((screenUv-0.5)*vec2(aperture,0.76)));
    gl_FragColor = vec4(wet*vignette,1.0);
}
