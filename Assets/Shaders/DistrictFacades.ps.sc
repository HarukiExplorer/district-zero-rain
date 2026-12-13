$input v_worldPos, v_normal, v_texcoord0
#include <bgfx_shader.sh>
#include "YardAtmosphere.sh"
SAMPLER2D(s_albedo, 0);
SAMPLER2D(s_metallicRoughness, 2);
SAMPLER2D(s_emissiveMap, 3);
SAMPLER2D(s_aoMap, 4);
uniform vec4 u_user0[9];

float strip(float coordinate, float span, float thickness)
{
    float cell=coordinate/span;
    float footprint=fwidth(cell);
    return (1.0-smoothstep(thickness,thickness+max(0.045,footprint*0.75),abs(fract(cell)-0.5))) *
           (1.0-smoothstep(0.20,0.65,footprint));
}

// These finishes belong to individual fixtures. All light stays on the
// model, so a distant rail marker can never drift across the flight lane.
vec3 fixtureLight(float finish, vec3 world, vec3 normal, vec2 p, float time, float cameraMix)
{
    float exposure=mix(0.48,1.0,cameraMix);
    float sky=0.5+0.5*dot(normal,vec3(-0.28,0.78,-0.55));
    if (finish<8.5) {
        // Two lenses on one signal share a single, slowly alternating phase.
        float lens=crossingLens(finish<7.5?-1.0:1.0,time)*(0.52+0.48*max(-normal.z,0.0));
        return vec3(0.10,0.031,0.024)*sky+vec3(0.55,0.095,0.037)*lens*exposure;
    }
    if (finish<9.5) {
        // Lamps are spaced by 46 metres. The two tracks carry opposing waves.
        float runner=railLamp(world.z,sign(world.x),time);
        return vec3(0.045,0.086,0.095)*sky+vec3(0.058,0.29,0.32)*runner*exposure;
    }
    if (finish<10.5) {
        // Petals share a radial rib at p.y=0. Each has a different normal,
        // so the moving sky glances across one facet at a time.
        float sheen=relaySheen(normal,time);
        vec2 span=max(fwidth(p),vec2(0.20,0.20));
        float joint=1.0-smoothstep(0.12,0.32+span.y,p.y);
        float rim=1.0-smoothstep(0.10,0.20+span.x,p.x);
        float detail=1.0-smoothstep(0.70,3.0,max(span.x,span.y));
        vec3 metal=vec3(0.067,0.081,0.114)*(0.28+1.35*sky*sky);
        vec3 cast=mix(vec3(0.49,0.21,0.65),vec3(0.12,0.51,0.56),step(5.5,u_user0[8].x));
        metal+=cast*exposure*(0.07+0.73*sheen*sheen);
        metal=mix(metal,vec3(0.015,0.017,0.026),0.84*detail*joint);
        metal+=vec3(0.21,0.23,0.28)*rim*detail*(0.24+sheen)*sky;
        // Give the seams a lit shoulder, and let a soft band of skylight
        // cross the dish as each real petal turns towards the sky.
        float lip=1.0-smoothstep(.08,.32+span.y,abs(p.y-1.1));
        metal+=cast*detail*(.12*lip+.05*rim);
        // Keep the damp mottling stationary on the instrument, even while
        // flying through the wrap point or seeing it reflected in the street.
        vec2 metalUv=1.0-abs(fract((world.xz+world.y*vec2(.38,-.72))*.0105)*2.0-1.0);
        vec3 skyMap=texture2D(s_emissiveMap,metalUv).rgb;
        float radial=1.0-.39*exp(-.16*p.x);
        float rimLight=strip(p.x,13.0,.018);
        metal=metal*(.53+.34*sky)+skyMap*(.21+.24*sheen);
        return (metal+cast*.11*rimLight)*radial;
    }
    if (finish<11.5) {
        float reflected=gateRipple(world,time);
        return vec3(0.26,0.19,0.088)*sky+vec3(0.092,0.19,0.13)*reflected*exposure;
    }
    vec3 glass=roseGlass(world.xy);
    return glass*(0.30+0.38*sky+0.32*exposure*(0.86+0.14*sin(time*0.85+world.y*0.09)));
}

// For a reflected facade the eye ray crosses the wet apron at y=0.
// Sample the same patch of road as RainGlass, even during a banking turn.
// Ripples modulate the water film, never the projected building footprint.
vec4 streetLayer(vec3 light, float reach, float fog, vec3 projected)
{
    float sector=u_user0[8].x;
    float tilt=u_user0[4].w;
    vec4 result=vec4(mix(light,yardMistColor(sector),fog),reach);
    if (u_user0[1].w<0.0) {
        vec3 eye=u_user0[4].xyz;
        vec3 ray=projected-eye;
        vec2 ground=eye.xz+ray.xz*(eye.y/max(-ray.y,0.01));
        vec3 paving=texture2D(s_metallicRoughness,streetTile(ground)).rgb;
        float film=smoothstep(0.018,0.27,dot(paving,vec3(0.24,0.61,0.15)));
        float run=ground.y*1.1382582+ground.x*0.14;
        float ripple=sin(run+film*5.1+u_user0[1].x*2.1);
        float broken=1.0-smoothstep(0.8,3.0,fwidth(run));
        float pool=0.60+0.35*film+0.22*broken*ripple;
        float contact=exp(projected.y*0.024);
        float wet=(0.59+0.27*contact)*pool*smoothstep(0.16,0.88,tilt);
        vec3 glint=light*vec3(0.71,0.81,0.92)*(0.64+0.28*film+0.20*broken*ripple);
        glint+=max(light-vec3(0.08,0.08,0.08),vec3(0.0,0.0,0.0))*(0.43+0.47*film);
        result=vec4(glint,wet*(1.0-fog)*reach);
    }
    return result;
}

// The three-by-two atlas is mapped once per broad roof, in the mesh's own
// UVs. Each rail deck spans three supports. A mirrored repeat keeps the
// derivatives continuous in magnitude across the joints, including in the
// reflected pass. Inset the UVs before sampling the baked mip chain.
vec3 roofPaint(vec2 local,float lot,float panel,vec3 reflection,vec3 palette,vec3 undercoat,vec3 normal)
{
    float district=clamp(u_user0[8].x-1.0,0.0,5.0);
    vec2 cell=vec2(mod(district,3.0),floor(district/3.0));
    vec2 uv=local/128.0;
    vec2 span=fwidth(uv);
    float pitch=max(span.x,span.y);
    float clarity=1.0-smoothstep(.045,.15,pitch);
    vec2 edge=min(uv,1.0-uv);
    float rim=min(edge.x,edge.y);
    float trim=1.0-smoothstep(.004,.016+pitch*.6,rim);
    if(panel>14.5) {
        // Pitched nave glazing runs along the long axis. Relay monitor
        // roofs only expose a narrow strip of the cable trunking.
        if(district>3.5) uv=vec2(uv.y,uv.x);
        else if(district>1.5) uv.y=.22-.2*uv.y;
        else uv.y=.92-.53*uv.y;
    } else if(panel>13.5) {
        uv.y=abs(fract(uv.y*1.5)*2.0-1.0);
    } else {
        uv.x=mix(uv.x,1.0-uv.x,mod(lot,2.0));
        uv.y=1.0-uv.y;
    }
    vec2 coord=(cell+mix(vec2(.021,.021),vec2(.979,.979),uv))/vec2(3.0,2.0);
    vec3 paint=texture2D(s_aoMap,coord).rgb;
    float bright=dot(paint,vec3(.22,.64,.14));
    float film=smoothstep(.024,.16,bright);
    vec3 wet=paint*(1.14+.55*film)+reflection*(.035+.12*film)+vec3(.004,.008,.012);
    if(panel>14.5) {
        float key=dot(normal,vec3(-.63,.82,.56));
        wet*=.53+.88*max(0.0,key);
        if(district>3.5) wet+=vec3(.38,.058,.019)*max(0.0,paint.r-paint.g);
    }
    wet+=mix(vec3(.18,.31,.36),palette,.33)*(.062*trim+.03*film);
    return mix(undercoat,wet,clarity*.91);
}

void main()
{
    if (dot(v_normal,u_user0[4].xyz-v_worldPos) <= 0.0) discard;
    vec2 tile=floor((v_texcoord0+0.001)/512.0);
    vec2 p=v_texcoord0-tile*512.0;
    float finish=tile.x, id=tile.y;
    vec3 world=v_worldPos;
    float depth=dot(world-u_user0[4].xyz,u_user0[7].xyz);
    float fog=yardMist(depth,u_user0[4].w);
    float reach=1.0-smoothstep(1580.0,1920.0,depth);
    vec3 normal=v_normal;
    if (u_user0[1].w<0.0) {
        world.y=-world.y;
        normal.y=-normal.y;
    }
    // Keep murals fixed to their lot when the circular street crosses zero.
    // The material seam lies at the boundary between two plots of land.
    world.z=mod(world.z+399.0,u_user0[2].y)-399.0;
    float roofType=finish;
    bool paintedRoof=roofType>12.5 && roofType<15.5;
    if (roofType>12.5) finish=2.0;
    if (finish>6.5) {
        vec3 fixture=fixtureLight(finish,world,normal,p,u_user0[1].x,u_user0[4].w);
        gl_FragColor=streetLayer(fixture,reach,fog,v_worldPos);
        return;
    }
    if (finish>5.5) {
        vec2 border=min(p,vec2(100.0,100.0)-p);
        float contact=smoothstep(0.0,20.0,min(border.x,border.y));
        gl_FragColor=vec4(0.004,0.007,0.012,0.72*contact*(1.0-fog)*reach);
        return;
    }
    bool roof=normal.y>0.5;
    vec3 palette=u_user0[3].xyz;
    vec3 cold=vec3(0.14,0.53,0.58);
    vec2 wallUv=vec2(dot(world.xz,vec2(-normal.z,normal.x))*.007,-world.y*.006);
    vec2 rawUv=(roof?world.xz*.005:wallUv)+vec2(id*.071,id*.093);
    vec2 reflectionUv=1.0-abs(fract(rawUv*0.5)*2.0-1.0);
    vec3 reflection=texture2D(s_emissiveMap,reflectionUv).rgb;
    float facing = dot(normal,vec3(-0.27,0.66,-0.52));
    vec3 base = vec3(0.014,0.022,0.032)*(0.9+facing*0.50);
    base += reflection*(roof?0.40:0.36);
    float bay = 9.0 + mod(id,5.0);
    float seams=strip(p.y,19.0,0.023);
    float ribs=strip(p.x,23.0,0.027);
    vec2 footprint=fwidth(p);
    float row=floor(p.y/12.0), column=floor(p.x/bay);
    float seed=fract(sin(dot(vec2(column,row),vec2(28.7,47.3))+id*3.7)*1593.7);
    float lights=strip(p.x,bay,0.26)*strip(p.y,12.0,0.17);
    float bolt=strip(p.x,17.0,0.032)*strip(p.y,19.0,0.034);
    float streak=0.84+0.16*sin(19.7*reflectionUv.x+sin(37.0*reflectionUv.x));
    if (finish>4.5) {
        vec3 concrete=vec3(0.057,0.064,0.076)+reflection*0.26;
        base=concrete*(roof?1.08:0.68)*(0.9+0.15*facing);
        if (roof) base+=vec3(0.045,0.047,0.052)*strip(world.x+world.z,21.0,0.025);
    } else if (roof) {
        base = base*(1.0-ribs*0.41-seams*0.23) + vec3(0.025,0.037,0.049)*bolt;
        // The lit edges of each coping start at the two local UV origins.
        // Fade the bevel before it falls below a pixel on the distant roofs.
        float pitch=max(footprint.x,footprint.y);
        float edge=min(p.x,p.y);
        float detail=1.0-smoothstep(1.4,4.6,pitch);
        float lip=1.0-smoothstep(0.36,1.56+pitch*0.65,edge);
        float recess=1.0-smoothstep(0.35,1.52+pitch*0.60,abs(edge-2.65));
        // The same reflected city image supplies the roughness mask. Water
        // collects between raised panels, leaving fittings and seams dry.
        float wet=smoothstep(0.045,0.33,dot(reflection,vec3(0.24,0.61,0.15)));
        float film=wet*(1.0-0.65*max(ribs,seams))*smoothstep(2.0,5.0,edge);
        vec3 sky=mix(vec3(0.33,0.56,0.65),palette,0.36);
        base*=1.0-0.47*recess*detail;
        base+=sky*lip*detail*(0.11+0.14*wet);
        base+=(sky*0.085+reflection*0.18)*film*(0.52+0.48*detail);
        if(roofType>15.5) {
            // Folded zinc plates surround a recessed central inspection cap.
            vec2 uv=p/128.0;
            float band=1.0-smoothstep(.02,.08,abs(uv.y-.17));
            float seam=1.0-smoothstep(.01,.14,uv.x);
            vec3 glaze=vec3(.031,.083,.092)*(.26+.69*max(0.0,facing));
            vec3 zinc=(glaze+reflection*.14+vec3(.062,.043,.019)*band)*(.95-.48*seam);
            base=mix(base,zinc,.70);
            base*=1.0-.41*smoothstep(.73,.99,uv.y);
        } else if(paintedRoof && u_user0[8].z>1.5)
            base=roofPaint(p,id,roofType,reflection,palette,base,normal);
        else if (finish>2.5 && finish<3.5)
            base+=vec3(0.12,0.088,0.048)*strip(p.x+6.0,38.0,0.022)*step(0.34,fract(p.y/32.0));
    } else if (finish<0.5) {
        float nightWindow=smoothstep(0.66,0.90,seed);
        float wave=0.84+0.16*sin(u_user0[1].x*1.5+row*0.9+world.z*0.013);
        base = base*streak*(0.67+0.61*lights)*(1.0-0.43*ribs-0.33*seams);
        base += mix(cold,palette,step(0.54,fract(id*.176+row*.174))) * lights*nightWindow*wave*0.52;
    } else if (finish<1.5) {
        float vent=strip(p.x,17.0,0.28)*strip(p.y,25.0,0.22)*strip(p.y,2.8,0.15);
        base=base*streak*(1.0-0.43*vent-0.34*seams-0.12*ribs) + reflection*0.11;
        base+=vec3(0.097,0.055,0.037)*smoothstep(0.33,0.88,reflection.r)*streak + cold*bolt*.086;
    } else if (finish<3.5) {
        float wear=sin(p.y*.78)*.5+.5;
        base=base*(0.90+wear*0.14) + reflection*(0.16+0.14*facing);
        base+=vec3(0.098,0.075,0.056)*bolt;
    } else {
        float diode=strip(p.y,6.0,0.22)*strip(p.x,5.0,0.28);
        base+=mix(palette,vec3(.90,.16,.09),step(.63,fract(id*.39)))*(.12+.47*diode);
    }
    if (!roof && finish<1.5 && u_user0[8].z>0.5) {
        // These are orthographic elevations, perpendicular to the mesh face.
        // Give each mural a world-space size instead of stretching it to fit a
        // tower. Cropping a setback therefore preserves the size of a window.
        float panel=clamp(u_user0[8].x-1.0,0.0,3.0);
        if (finish<0.5 && mod(id,3.0)<1.0) panel=0.0;
        float muralHeight=finish<0.5?91.0:84.0;
        float horizontal=dot(world.xz,vec2(-normal.z,normal.x));
        vec2 local=fract(vec2(horizontal/(muralHeight*u_user0[8].w), -world.y/muralHeight) +
                         vec2(id*.097,id*.061));
        vec2 quadrant=vec2(mod(panel,2.0),floor(panel*.5));
        vec2 atlasUv=(quadrant+mix(vec2(.009,.009),vec2(.991,.991),local))*.5;
        vec3 painted=texture2D(s_albedo,atlasUv).rgb;
        vec3 wetPaint=painted*(1.07+facing*.29)*vec3(.96,1.0,1.04) +
                      reflection*.045+vec3(.003,.005,.009);
        float glass=smoothstep(0.070,0.32,max(painted.r,max(painted.g,painted.b)));
        float glow=0.78+0.20*sin(1.7*id);
        vec3 window=mix(cold,palette,step(0.54,fract(id*.176+row*.174)));
        wetPaint*=mix(0.68,1.18,glass);
        wetPaint+=window*lights*glass*glow*(0.23+0.19*u_user0[4].w);
        base=mix(base,wetPaint,.95);
    }
    if (!roof) base*=mix(0.62,1.0,smoothstep(0.0,22.0,world.y));
    gl_FragColor=streetLayer(base,reach,fog,v_worldPos);
}
