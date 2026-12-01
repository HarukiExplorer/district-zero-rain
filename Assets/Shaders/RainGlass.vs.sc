$input a_position, a_texcoord0
$output v_texcoord0
#include <bgfx_shader.sh>

uniform vec4 u_user0[24];

void main()
{
    // position.xy is the screen-space rectangle's top-left clip coordinate.
    // Its signed extent maps Tsukino's up-facing local quad to a top-left image.
    vec2 local = vec2(a_position.x + 0.5, 0.5 - a_position.y);
    gl_Position = vec4(u_user0[0].xy + local * u_user0[0].zw, 0.0, 1.0);
    v_texcoord0 = a_texcoord0;
}
