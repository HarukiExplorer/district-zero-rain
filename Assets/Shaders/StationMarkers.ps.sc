$input v_texcoord0
#include <bgfx_shader.sh>

SAMPLER2D(s_albedo, 0);
uniform vec4 u_user0[24]; // Shared screen-quad vertex shader.

float footprint(vec2 p, vec2 centre, vec2 radius)
{
    vec2 d = (p - centre) / radius;
    return 1.0 - smoothstep(0.38, 1.0, dot(d, d));
}

// Scattered light falls away smoothly. A hard disk only belongs to glass.
float penumbra(vec2 p, vec2 centre, float spread)
{
    vec2 d=(p-centre)/spread;
    return exp2(-3.9 * dot(d,d));
}

// Each call is tied to a physical lamp or its reflection. Measure in the
// uncropped painting so the same glass lights up on portrait and 21:9.
vec3 districtLights(vec3 paint, vec2 p, vec4 cue)
{
    float sector = cue.x;
    float age = cue.y;
    float gain = cue.z;
    float restored = smoothstep(0.68, 1.12, age);
    float answer = smoothstep(1.38, 1.85, age);
    if (sector < 1.5) {
        // Transfer the signal from stop to proceed, including the wet rail.
        float stop = 1.0 - smoothstep(0.70, 0.91, age);
        float go = smoothstep(1.02, 1.32, age);
        float green = smoothstep(0.009, 0.11, paint.g - paint.r);
        float glass = footprint(p, vec2(1047.0, 353.0), vec2(22.0, 22.0));
        float spill = penumbra(p, vec2(1047.0, 353.0), 62.0);
        float reflection = footprint(p, vec2(1226.0, 694.0), vec2(74.0, 130.0)) * green;
        vec3 dim = vec3(0.013, 0.021, 0.024);
        paint = mix(paint, dim+0.11*paint, (1.0 - go)*max(glass, min(1.0,2.1*spill)*green));
        paint = mix(paint, dim + paint.g * vec3(0.95, 0.057, 0.015)*stop,
                    reflection*(1.0-go)*0.93);
        vec2 pos = vec2(1047.0, 278.0);
        float red = footprint(p, pos, vec2(14.0, 14.0));
        float halo = penumbra(p, pos, 42.0);
        paint += stop * (red*vec3(1.0, 0.06, 0.025) + gain*halo*vec3(0.75, 0.017, 0.008)
                         + penumbra(p, pos, 12.0)*vec3(0.17,0.42,0.20));
        paint += go*(1.0-smoothstep(1.37, 2.03, age))*gain*spill*vec3(0.049, 0.11, 0.063);
    } else if (sector < 2.5) {
        // Current flows down the carriage from front to back.
        float k = clamp((p.x-808.0)/533.0, 0.0, 1.0);
        float band = abs(p.y-(298.0-91.0*k))/(47.0+18.0*k);
        float edge = smoothstep(786.0,816.0,p.x)*(1.0-smoothstep(1302.0,1321.0,p.x));
        float lit = smoothstep(1.12,1.42,age-(1.0-k)*0.34);
        float windows = smoothstep(0.03,0.25,paint.r-paint.b) * edge * (1.0-smoothstep(0.8,1.2,band));
        paint *= 1.0 - (1.0-lit) * windows * 0.94;
        paint += windows*lit*(1.0-answer)*gain*vec3(0.19,0.13,0.06);
        float headlights = max(footprint(p,vec2(1350.0,258.0),vec2(21.0,24.0)),
                               footprint(p,vec2(1431.0,265.0),vec2(21.0,24.0)));
        paint *= 1.0 - (1.0-restored)*headlights*smoothstep(0.08,0.90,paint.r)*0.98;
    } else if (sector < 3.5) {
        // The speaker's call lamp is bright while the line is open.
        vec2 dial = vec2(1080.0, 751.0);
        float amber = footprint(p,dial,vec2(47.0,50.0));
        float glow = penumbra(p,dial,108.0);
        float open = smoothstep(0.35,0.62,age) * (1.0-smoothstep(2.55,3.10,age));
        paint *= 1.0 - amber*(1.0-open)*0.81;
        paint += gain*glow*open*vec3(0.12,0.058,0.012);
        float tip = footprint(p,vec2(905.0,40.0),vec2(24.0,25.0));
        paint += restored*tip*gain*vec3(0.33,0.035,0.02);
    } else if (sector < 4.5) {
        // A last glint on the steps from the closing door lamp.
        float water = footprint(p,vec2(1108.0,818.0),vec2(348.0,78.0));
        float beam = footprint(p,vec2(1288.0-500.0*restored,816.0),vec2(99.0,80.0));
        paint += paint*water*beam*gain*(1.0-answer)*0.64;
        float workshop = footprint(p,vec2(1472.0,462.0),vec2(172.0,65.0));
        paint += paint*workshop*gain*answer*0.16;
    } else if (sector < 5.5) {
        float gate = max(footprint(p,vec2(652.0,478.0),vec2(35.0,34.0)),
                         footprint(p,vec2(986.0,484.0),vec2(35.0,34.0)));
        paint *= 1.0 - gate*(1.0-restored)*smoothstep(0.13,0.92,paint.r-paint.g*0.47)*0.8;
        paint += gate*gate*restored*(1.0-answer)*gain*vec3(0.16,0.016,0.008);
        float ward = footprint(p,vec2(1458.0,162.0),vec2(355.0,125.0));
        paint += paint*ward*answer*gain*vec3(0.24,0.18,0.09);
    } else {
        // The blue ground-feed indicator stays on after the reply.
        vec2 bulb = vec2(1458.0,550.0);
        paint *= 1.0 - (1.0-answer)*footprint(p,bulb,vec2(19.0,19.0))*0.88;
        paint += answer*gain*penumbra(p,bulb,66.0)*vec3(0.03,0.10,0.26);
    }
    return paint;
}

void main()
{
    vec2 uv = u_user0[1].xy + v_texcoord0 * u_user0[1].zw;
    vec3 paint = texture2D(s_albedo, uv).rgb;
    float feather = u_user0[2].w;
    float opacity = u_user0[2].z * clamp((1.0 - v_texcoord0.y) / max(0.00001, feather), 0.0, 1.0);
    // Positions are on the original plate, including when a different resolution is cooked.
    vec2 p = uv * vec2(1672.0, 941.0);
    vec4 scene = u_user0[3];
    if (scene.x > 0.5) {
        paint = districtLights(paint, p, scene);
        // Feather the outside edge of a still on wide displays. On a phone
        // only shade the part of the sky directly behind the district title.
        vec2 canvas = u_user0[4].xy + v_texcoord0 * u_user0[4].zw;
        if (scene.w > 0.5) {
            float sky = (1.0 - smoothstep(70.0, 153.0, canvas.y))
                      * (1.0 - smoothstep(310.0, 600.0, canvas.x));
            paint = mix(paint, vec3(0.012, 0.031, 0.046), sky * 0.62);
        } else {
            opacity *= smoothstep(0.0, 0.078, v_texcoord0.x);
        }
        gl_FragColor = vec4(paint, opacity);
        return;
    }
    if (p.x < 820.0 || p.x > 1130.0 || p.y < 385.0 || p.y > 775.0) {
        gl_FragColor = vec4(paint, opacity);
        return;
    }
    float red = u_user0[2].x;
    float white = u_user0[2].y;
    vec2 left = vec2(868.0, 440.5);
    vec2 right = vec2(1064.5, 435.0);
    float lenses = max(footprint(p, left, vec2(21.0, 23.0)), footprint(p, right, vec2(20.0, 22.0)));
    float spill = max(footprint(p, left, vec2(43.0, 51.0)), footprint(p, right, vec2(40.0, 47.0)));
    float water = max(footprint(p, vec2(892.0, 675.0), vec2(48.0, 87.0)),
                      footprint(p, vec2(1076.0, 680.0), vec2(52.0, 93.0)));

    // Pick up the wet sleepers and the lamp glass already painted into the station.
    // Between glints the dark ballast and the carriage's worn red livery stay visible.
    float warm = smoothstep(0.012, 0.12, paint.r - paint.b);
    float glint = warm * smoothstep(0.016, 0.18, paint.g);
    float strength = max(lenses, max(spill * glint * 0.84, water * glint * 0.85));
    float light = max(paint.r, paint.g);
    vec3 glass = paint * 0.022 + vec3(0.009, 0.013, 0.015);
    vec3 tail = light * vec3(0.86, 0.016, 0.009) + light*light*vec3(0.12, 0.042, 0.018);
    vec3 head = light * vec3(1.0, 0.97, 0.91);
    gl_FragColor = vec4(mix(paint, glass + tail*red + head*white, strength), opacity);
}
