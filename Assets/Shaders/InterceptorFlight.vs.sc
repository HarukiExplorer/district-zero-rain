$input a_position, a_normal, a_texcoord0
$output v_normal, v_texcoord0
#include <bgfx_shader.sh>
uniform vec4 u_user0[9];
void main()
{
    vec4 pose=u_user0[1];
    float x=a_position.x*u_user0[2].x, z=a_position.z;
    float y=(u_user0[2].w+a_position.y+x*pose.w*.65)*u_user0[4].w;
    vec3 world=vec3(pose.x+x*pose.z+z*pose.w,y,pose.y-x*pose.w+z*pose.z);
    vec3 d=world-u_user0[4].xyz;
    float depth=dot(d,u_user0[7].xyz);
    vec2 uv=vec2(dot(d,u_user0[5].xyz)/u_user0[5].w,dot(d,u_user0[6].xyz)/u_user0[6].w);
    vec2 extent=vec2(u_user0[0].z,-u_user0[0].w)*.5;
    vec2 centre=u_user0[0].xy+u_user0[0].zw*.5;
    // Place the pilot's own flight layer above scenery while preserving depth
    // among its surfaces (reverse Z in the Tsukino overlay).
    gl_Position=vec4(centre*depth+uv*extent,.55*depth+2.0,depth);
    v_normal=a_normal;
    v_texcoord0=a_texcoord0;
}
