$input v_texcoord0
#include <bgfx_shader.sh>

SAMPLER2D(s_albedo, 0);
uniform vec4 u_user0[22]; // Shared screen-quad vertex shader.

float footprint(vec2 p, vec2 centre, vec2 radius)
{
    vec2 d = (p - centre) / radius;
    return 1.0 - smoothstep(0.38, 1.0, dot(d, d));
}

void main()
{
    vec2 uv = u_user0[1].xy + v_texcoord0 * u_user0[1].zw;
    vec3 paint = texture2D(s_albedo, uv).rgb;
    float feather = u_user0[2].w;
    float opacity = u_user0[2].z * clamp((1.0 - v_texcoord0.y) / max(0.00001, feather), 0.0, 1.0);
    // Positions are on the original plate, including when a different resolution is cooked.
    vec2 p = uv * vec2(1672.0, 941.0);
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
