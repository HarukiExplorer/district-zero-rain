$input v_texcoord0
#include <bgfx_shader.sh>
#include "YardAtmosphere.sh"

SAMPLER2D(s_albedo, 0);
SAMPLER2D(s_metallicRoughness, 2);
SAMPLER2D(s_emissiveMap, 3);
uniform vec4 u_user0[22];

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

float pavementStripe(float distance, float halfWidth)
{
    return 1.0-smoothstep(halfWidth,halfWidth+max(fwidth(distance),0.35),abs(distance));
}

vec3 yardSurface(vec2 ground,float sector,float t)
{
    // The material, paint, drainage and pools of light share the buildings'
    // XZ coordinates. Rain changes reflected light, never the position of
    // a hatch, painted edge or concrete seam.
    float rowPhase=fract(ground.y/138.0);
    vec2 tile=ground/vec2(156.0,138.0)+vec2(sector*.37,.19);
    vec2 mirrored=1.0-abs(fract(tile*.5)*2.0-1.0);
    vec3 asphalt=texture2D(s_metallicRoughness,mirrored).rgb;
    vec3 amber=vec3(.58,.19,.058);
    vec3 lamp=sector<1.5 ? vec3(.09,.50,.47) : sector<2.5 ? amber :
              sector<3.5 ? vec3(.34,.19,.55) : sector<4.5 ? vec3(.08,.43,.42) : vec3(.55,.10,.22);
    float axis=abs(ground.x);
    float curb=sector<1.5?103.0:sector<2.5?117.0:sector<3.5?92.0:sector<4.5?110.0:85.0;
    float bay=fract((ground.y+330.0)/138.0+.5)-.5;
    float wash=exp(-abs(axis-curb)*.034 - abs(bay)*3.8);
    float wear=smoothstep(.005,.085,asphalt.b);
    float dashes=1.0-smoothstep(.22,.27,abs(fract(ground.y/46.0)-.5));
    float lane=pavementStripe(axis-curb,1.2);
    float service=pavementStripe(axis-(curb-10.0),.8)*dashes;
    float grate=pavementStripe(axis-(curb+7.0),1.8);
    float slots=.55+.45*cos(rowPhase*(25.0*6.2831853))/(1.0+fwidth(ground.y));
    float hatch=pavementStripe(abs(bay)*138.0-47.0,.9)*smoothstep(curb-33.0,curb-30.0,axis)
               *(1.0-smoothstep(curb-12.0,curb-10.0,axis));
    float reflection=0.82+.18*sin(rowPhase*(5.0*6.2831853)+ground.x*.09+t*2.1);
    vec3 surface=asphalt*(.93+.18*wear)+vec3(.004,.008,.014);
    surface+=lamp*wash*(.055+.155*wear)*reflection;
    surface=mix(surface,vec3(.16,.17,.15)+lamp*.12,(lane*.54+service*.48+hatch*.45)*(.48+.42*wear));
    surface*=1.0-grate*slots*.58;
    // A continuous service walk runs beneath the footings on each side.
    // Expansion joints cross the pedestrian strip and end at its raised lip.
    float walkEdge=curb+15.0;
    float walk=smoothstep(walkEdge-.7,walkEdge+.7,axis);
    float joint=pavementStripe((fract(ground.y/23.0+.5)-.5)*23.0,.36);
    float slab=pavementStripe((fract((axis-walkEdge)/31.0+.5)-.5)*31.0,.44);
    vec3 concrete=(asphalt*.81+vec3(.018,.024,.026))*(1.0-.42*max(joint,slab));
    concrete+=lamp*wash*.08*reflection;
    return mix(surface,concrete,walk)+vec3(.033,.041,.043)*pavementStripe(axis-walkEdge,1.15);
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
        skyCoverage=cameraMix*smoothstep(1960.0,3300.0,planeDepth)*smoothstep(-.105,.055,direction.y);
        skylineUv=clamp(vec2(0.5+atan2(direction.x,direction.z)*0.43,
                             0.57-direction.y*1.8),vec2(0.004,0.004),vec2(0.996,0.996));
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
        vec2 surfacePos = uv*scale;
        vec2 delta = (uv-pulseCenter)*scale;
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
                float path = 1.0-smoothstep(0.0,max(mark.x,0.003),length(across));
                float pool = 1.0-smoothstep(0.0,max(mark.y,0.003),length(surfacePos-lineEnds.zw));
                float light = max(path*0.76,pool)*mark.z*mark.z;
                discharge = max(discharge,light);
                warp += across/max(length(across),0.006)*light*0.003;
            }
        }
        warp /= scale;
    }

    vec2 world = (uv - 0.5) * u_user0[3].xy + 0.5;
    world.y -= transit;
    world.x += steering*0.043 + sin(t*0.23+world.y*3.3) * 0.006;
    float canal = 1.0-smoothstep(0.08,0.46,abs(uv.x-0.50+0.022*sin(world.y*13.0)));
    float ripples = sin(world.y*152.0+t*4.4) + sin(world.y*79.0-t*2.8+uv.x*21.0);
    world.x += ripples * canal * 0.0017;
    world += warp;
    float glitch = damage * sin(uv.y*26.0+t*33.0)*0.008;
    float sweep = 1.0-smoothstep(0.0,0.052,abs(uv.y-fract(t*0.19)));
    world.x += sweep * boss * (sin(uv.y*229.0+t*7.0)*0.0017);

    vec3 city = texture2D(s_albedo,cityUv(world)).rgb;
    city.r = texture2D(s_albedo,cityUv(world + vec2(glitch,0.0))).r;
    city.b = texture2D(s_albedo,cityUv(world - vec2(glitch,0.0))).b;
    vec3 reflection = texture2D(s_albedo,cityUv(world + vec2(0.04+ripples*0.004,0.025))).rgb;
    vec3 cyan = vec3(0.10,0.62,0.76);
    vec3 sodium = vec3(0.92,0.29,0.095);
    vec3 violet = vec3(0.52,0.20,0.85);
    vec3 neon = zone<1.5 ? cyan : (zone<2.5 ? sodium : violet);

    float shimmer = 0.54 + 0.46*sin(world.y*137.0+t*2.2+sin(world.x*13.0));
    vec3 wet = city * (0.67 + 0.15*(1.0-canal)) + reflection*canal*(0.12+0.19*shimmer);
    float lamps = smoothstep(0.055,0.36,max(city.r,max(city.g,city.b)));
    wet += neon*(lamps*(0.026+0.023*shimmer) + canal*shimmer*0.004);
    // Warm reflected sky and cold window glass share the cockpit artwork's palette.
    float outer = smoothstep(0.16,0.49,abs(uv.x-0.5));
    float redSky = 0.5+0.5*sin(world.y*8.0+world.x*4.0);
    wet += outer*lamps*(vec3(0.13,0.013,0.007)*redSky + vec3(0.002,0.031,0.041)*(1.0-redSky));
    if (atYard) {
        // This strip enters through the far edge of the overhead playfield
        // before the first foundation. The yard stays in view after combat resumes.
        float yard=max(smoothstep(-580.0,-442.0,groundXZ.y),smoothstep(-140.0,-40.0,u_user0[8].y));
        wet=mix(wet,yardSurface(groundXZ,u_user0[8].x,t),yard);
    }
    // Keep rain in lens space. The flight field and the full-width cinematic
    // share their optical centre even while instruments develop at the edges.
    float frameAspect=cameraMix>0.0?u_user0[8].w:aspect;
    vec2 rainUv = vec2((screenUv.x-0.5)*frameAspect+0.5*aspect, screenUv.y);
    float rain = rainfall(rainUv,t,vec2(70.0,16.0),4.8)
               + rainfall(rainUv+vec2(steering*0.16,0.31),t,vec2(64.0,8.0),7.4)*(0.18+0.68*outer);
    wet += mix(vec3(0.27,0.49,0.57),neon,0.28) * rain * 0.17;
    wet += u_user0[9].rgb*discharge*(0.13+0.13*shimmer) + vec3(0.30,0.035,0.12)*boss*sweep*0.09;
    if (u_user0[20].w>0.5) {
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
    wet=mix(wet,yardMistColor(),distanceFog);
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
