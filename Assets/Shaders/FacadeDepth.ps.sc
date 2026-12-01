$input v_worldPos, v_normal, v_texcoord0
#include <bgfx_shader.sh>
uniform vec4 u_user0[9];

void main()
{
    if (dot(v_normal,u_user0[4].xyz-v_worldPos) <= 0.0) discard;
    gl_FragColor=vec4(0.0,0.0,0.0,0.0);
}
