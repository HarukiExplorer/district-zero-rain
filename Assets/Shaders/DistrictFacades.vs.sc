$input a_position, a_normal, a_texcoord0
$output v_worldPos, v_normal, v_texcoord0
#include <bgfx_shader.sh>
uniform vec4 u_user0[9];

void main()
{
    vec3 world = a_position;
    world.x *= clamp(u_user0[7].w / 480.0, 0.78, 1.45);
    world.z -= u_user0[8].y * 95.0;
    vec3 d = world-u_user0[4].xyz;
    float depth = dot(d,u_user0[7].xyz);
    vec2 projected = vec2(dot(d,u_user0[5].xyz)/u_user0[5].w,
                          dot(d,u_user0[6].xyz)/u_user0[6].w);
    vec2 extent = vec2(u_user0[0].z, -u_user0[0].w)*0.5;
    vec2 centre = u_user0[0].xy + u_user0[0].zw*0.5;
    // Tsukino clears depth to zero and uses reverse Z. Near surfaces have
    // the largest value after the perspective divide (near / view depth).
    gl_Position = vec4(centre*depth + projected*extent, 4.0, depth);
    v_worldPos=world;
    v_normal=a_normal;
    v_texcoord0=a_texcoord0;
}
