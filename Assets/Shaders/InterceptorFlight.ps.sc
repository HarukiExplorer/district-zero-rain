$input v_normal, v_texcoord0
#include <bgfx_shader.sh>
SAMPLER2D(s_albedo, 0);
uniform vec4 u_user0[9];
void main()
{
    vec3 n=normalize(v_normal);
    float k=u_user0[4].w;
    vec4 paint;
    if(v_texcoord0.x<1.5) {
        paint=texture2D(s_albedo,v_texcoord0);
        if(paint.a<.025) discard;
        // Only the oblique view contributes new light; the top view retains
        // the exact paint of the normal gameplay sprite.
        float side=dot(n,normalize(vec3(-.34,.78,-.52)));
        paint.rgb*=mix(1.0,.82+.27*side,k);
    } else {
        float light=max(0.0,dot(n,normalize(vec3(-.38,.64,-.49))));
        vec3 metal=mix(vec3(.028,.042,.075),vec3(.26,.33,.39),light);
        if(v_texcoord0.x>3.5) metal=mix(u_user0[3].rgb,vec3(.86,1.0,.98),.28+.35*v_texcoord0.y+.25*u_user0[2].y);
        else if(v_texcoord0.x>2.5) metal=mix(metal,u_user0[3].rgb,.25);
        paint=vec4(metal,k);
        if(paint.a<.025) discard;
    }
    gl_FragColor=vec4(paint.rgb,paint.a*u_user0[2].z);
}
