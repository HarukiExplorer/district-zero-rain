// Measured along the camera's forward axis in both the mesh and ray passes.
// Keep solid scenery and the ground it stands on in the same bank of mist.
float yardMist(float depth, float cameraMix)
{
    return smoothstep(620.0,1920.0,depth)*cameraMix;
}

vec3 yardMistColor(float sector)
{
    if (sector<1.5) return vec3(0.062,0.050,0.048);
    if (sector<2.5) return vec3(0.038,0.069,0.081);
    if (sector<3.5) return vec3(0.065,0.048,0.092);
    if (sector<4.5) return vec3(0.032,0.070,0.063);
    if (sector<5.5) return vec3(0.078,0.031,0.044);
    return vec3(0.096,0.119,0.170);
}

vec2 streetTile(vec2 ground)
{
    vec2 tile=vec2(.5+ground.x/552.0,.5-ground.y/552.0);
    return 1.0-abs(fract(tile*.5)*2.0-1.0);
}

// A fixture, its wet housing and the spill on the street share a clock.
// X and Z are in the district mesh's coordinates, never screen space.
float crossingLens(float hand,float time)
{
    return smoothstep(-0.68,0.68,-hand*sin(time*3.4));
}

float railLamp(float z,float side,float time)
{
    return smoothstep(-0.65,0.85,cos(z*(6.2831853/276.0)-side*time*1.9));
}

float relaySheen(vec3 normal,float time)
{
    vec3 sweep=vec3(sin(time*0.43)*0.72,0.66,cos(time*0.43)*0.72);
    return smoothstep(0.49,0.98,dot(normal,sweep));
}

float gateRipple(vec3 p,float time)
{
    float ripple=sin(p.x*0.20+p.y*0.27+time*1.35)
                +sin(p.y*0.16-p.z*0.12-time*0.85);
    return smoothstep(0.34,1.74,ripple);
}

vec3 roseGlass(vec2 panel)
{
    float amber=smoothstep(-0.72,0.74,sin(panel.x*0.42+panel.y*0.31));
    return mix(vec3(0.35,0.050,0.075),vec3(0.50,0.25,0.08),amber);
}
