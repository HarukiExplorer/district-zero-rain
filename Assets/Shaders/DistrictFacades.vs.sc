$input a_position, a_normal, a_texcoord0
$output v_worldPos, v_normal, v_texcoord0
#include <bgfx_shader.sh>
uniform vec4 u_user0[9];

void main()
{
    vec3 world = a_position;
    float row=floor(a_texcoord0.y/32768.0);
    float period=u_user0[2].y;
    float rowCentre=-330.0+138.0*row;
    // Move a whole lot (including its footing and rails) on the same tick.
    // The join is behind the eye on one end and beyond the fog on the other.
    float offset=period*ceil((u_user0[8].y-990.0-rowCentre)/period);
    world.z+=offset;
    float vertical=u_user0[1].w<0.0 ? -1.0 : 1.0;
    world.y*=vertical;
    vec3 d = world-u_user0[4].xyz;
    float depth = dot(d,u_user0[7].xyz);
    vec2 projected = vec2(dot(d,u_user0[5].xyz)/u_user0[5].w,
                          dot(d,u_user0[6].xyz)/u_user0[6].w);
    vec2 extent = vec2(u_user0[0].z, -u_user0[0].w)*0.5;
    vec2 centre = u_user0[0].xy + u_user0[0].zw*0.5;
    // Tsukino clears depth to zero and uses reverse Z. Near surfaces have
    // the largest value after the perspective divide (near / view depth).
    gl_Position = vec4(centre*depth + projected*extent, 4.0, depth);
    if (rowCentre+offset < -331.0 && u_user0[8].y < -40.0)
        gl_Position=vec4(0.0,0.0,-1.0,1.0);
    v_worldPos=world;
    v_normal=a_normal*vec3(1.0,vertical,1.0);
    v_texcoord0=vec2(a_texcoord0.x,a_texcoord0.y-row*32768.0);
}
