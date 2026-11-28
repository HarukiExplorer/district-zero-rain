$input v_texcoord0
#include <bgfx_shader.sh>

SAMPLER2D(s_albedo, 0);
uniform vec4 u_user0[4];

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
    return vec2(clamp(p.x, 0.001, 0.999), 1.0 - abs(fract(p.y*0.5)*2.0-1.0));
}

void main()
{
    vec2 uv = v_texcoord0;
    float t = u_user0[1].x;
    float zone = u_user0[1].y;
    float damage = u_user0[1].z;
    float bomb = u_user0[1].w;
    float boss = u_user0[2].z;
    vec2 pulseCenter = u_user0[2].xy;
    float transit = u_user0[2].w;
    float steering = u_user0[3].w;

    float aspect = u_user0[3].z;
    vec2 delta = (uv - pulseCenter) * vec2(aspect,1.0);
    float distanceToPulse = length(delta);
    float radius = (1.0-bomb)*1.20;
    float ring = exp(-abs(distanceToPulse-radius)*31.0) * sqrt(bomb);
    vec2 warp = delta / max(distanceToPulse, 0.02) * ring * 0.020 / vec2(aspect,1.0);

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
    vec2 rainUv = vec2(uv.x*aspect, uv.y);
    float rain = rainfall(rainUv,t,vec2(70.0,16.0),4.8)
               + rainfall(rainUv+vec2(steering*0.16,0.31),t,vec2(64.0,8.0),7.4)*(0.18+0.68*outer);
    wet += mix(vec3(0.27,0.49,0.57),neon,0.28) * rain * 0.17;
    wet += (vec3(0.12,0.72,0.63)*ring*0.28 + vec3(0.30,0.035,0.12)*boss*sweep*0.09);
    float vignette = 1.0-0.32*smoothstep(0.25,0.77,length((uv-0.5)*vec2(1.0,0.76)));
    gl_FragColor = vec4(wet*vignette,1.0);
}
