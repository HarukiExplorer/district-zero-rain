// Measured along the camera's forward axis in both the mesh and ray passes.
// Keep solid scenery and the ground it stands on in the same bank of mist.
float yardMist(float depth, float cameraMix)
{
    return smoothstep(620.0,1920.0,depth)*cameraMix;
}

vec3 yardMistColor()
{
    return vec3(0.042,0.073,0.085);
}
