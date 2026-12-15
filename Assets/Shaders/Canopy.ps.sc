$input v_texcoord0
#include <bgfx_shader.sh>

SAMPLER2D(s_albedo, 0);
uniform vec4 u_user0[24]; // Shared with RainGlass.vs.sc

// All features live in the original illustration's coordinate system.
// Resizing the window changes only the framing, never the position of a light.
float paneSeed(float cell)
{
    float p=fract(cell*0.1031);
    p*=p+33.33;
    return fract(p*(p+p));
}

float softSpot(vec2 p)
{
    return 1.0-smoothstep(0.04,1.0,dot(p,p));
}

// A wet streak clings to one channel in the pane. Its head slows as a
// smaller bead catches up and accelerates as the two join.
vec4 bead(vec2 p, float t)
{
    float across=(p.x+0.158*p.y)/49.0;
    float column=floor(across);
    float r=paneSeed(column+24.0);
    float phase=t*(0.58+0.41*r)+r*213.0;
    float shift=phase*92.0-68.0*sin(phase);
    float down=(p.y-shift)/316.0;
    float cell=floor(down);
    float seed=paneSeed(118.4+cell+71.0*column);
    float x=(fract(across)-0.5)*49.0+(seed-0.5)*28.0+1.15*sin(0.034*p.y+column);
    float y=(fract(down)-0.65)*316.0;
    float radius=1.8+1.72*seed;
    vec2 lens=vec2(x,y*0.66)/radius;
    float lensSq=dot(lens,lens);
    float body=1.0-smoothstep(0.58,1.42,lensSq);
    float glint=softSpot((lens-vec2(-0.25,0.56))*vec2(1.35,3.3));
    float taper=smoothstep(-153.0,-18.0,y)*(1.0-smoothstep(-5.0,0.0,y));
    float wake=taper*(1.0-smoothstep(0.0,1.22,abs(x)/(0.48+0.52*taper)));
    float rim=body*smoothstep(0.14,0.78,lensSq);
    vec2 bend=(lens*body+vec2(x*wake*0.32,0.0))*vec2(-5.4,-7.1);
    return vec4(bend,glint*0.72+rim*0.18+wake*0.116,body*0.5+wake*0.22);
}

// The warm window lights cross an existing viaduct. Distance along the
// rail sets perspective spacing, so the cars get shorter toward the tower.
vec3 lastTrain(vec3 paint,vec2 p,float t,float illumination)
{
    float x=p.x-434.0;
    float rail=577.0+0.086*x+0.00051*x*x;
    float distanceAlong=x*(1.0+0.0014*x);
    float depth=1.0+0.0028*x;
    float dy=(rail-p.y)*depth;
    float nose=fract((t+2.0)/10.8)*805.0-65.0;
    float d=nose-distanceAlong;
    float show=smoothstep(1.0,17.0,x)*(1.0-smoothstep(193.0,232.0,x));
    float side=smoothstep(-2.0,0.7,d)*(1.0-smoothstep(191.0,196.0,d));
    float car=fract(d/28.0);
    float shell=side*smoothstep(0.0,0.06,car)*(1.0-smoothstep(0.94,1.0,car));
    float body=1.0-smoothstep(3.1,5.2,abs(dy-5.6));
    float pane=1.0-smoothstep(0.19,0.42,abs(fract(car*6.0)-0.5));
    float lights=pane*(1.0-smoothstep(1.4,2.6,abs(dy-6.0)));
    vec3 trim=mix(vec3(0.143,0.062,0.024),vec3(0.063,0.144,0.155),step(3.0,floor(d/28.0)));
    vec3 carriage=vec3(0.006,0.013,0.019)+trim*(lights+0.18)*illumination;
    vec3 value=mix(paint,carriage,shell*body*show*0.86);
    float head=softSpot(vec2(d*0.095,(dy-5.2)*0.124));
    float tail=softSpot(vec2((d-195.0)*0.128,(dy-5.0)*0.17));
    value+=illumination*show*(vec3(0.45,0.81,0.85)*head*head+vec3(0.7,0.061,0.015)*tail*tail);
    return value;
}

// Rain passes behind the door jambs. Two drifting layers share the
// angle of the painted streaks, but fall at different apparent speeds.
float bayRain(vec2 p,float t,float period)
{
    float column=(p.x+0.143*p.y)/period;
    float seed=paneSeed(floor(column)+period);
    float x=(fract(column)-0.5)*period+(seed-0.5)*(period-2.5);
    float y=fract((p.y-t*(328.0+198.0*seed))/(period*14.0)+seed*13.0);
    float streak=(1.0-smoothstep(0.2,1.15,abs(x)))*smoothstep(0.15,0.29,y);
    return streak*(1.0-smoothstep(0.31,0.33,y))*(0.5+0.5*seed);
}

vec3 launchBay(vec2 p,vec3 paint,float t,float glow,vec3 trim)
{
    if(p.x<592.0 && p.y<670.0) {
        float lintel=max(35.0,p.x*0.463-49.0);
        float west=130.0+max(0.0,p.y-458.0)*0.19;
        float east=580.0-0.42*max(0.0,max(305.0-p.y,p.y-491.0));
        float gate=min(min(p.x-west,east-p.x),min(p.y-lintel,669.0-0.063*p.x-p.y));
        if(gate>0.0) {
            float wind=bayRain(p,t,14.0)*0.23+bayRain(p,t*0.66,8.7)*0.12;
            paint+=vec3(0.58,0.84,0.96)*smoothstep(0.0,12.0,gate)*wind;
        }
    }
    // Light chases along the rows of taxi markers and their reflections.
    // Follow depth in the artwork rather than a screen-space scroll.
    if(p.y>572.0) {
        float z=55.0/max(55.0,p.y-513.0);
        float d=abs(fract(z*1.91-t*0.53)-0.5);
        float front=1.0-smoothstep(0.02,0.19,d);
        float cyan=smoothstep(0.034,0.23,min(paint.b,paint.g)-paint.r);
        float lit=smoothstep(0.15,0.86,paint.g);
        float k=smoothstep(572.0,633.0,p.y)*cyan*(0.38+0.62*front)*glow;
        paint=mix(paint,trim*(0.26+0.94*lit),k*0.83);
        paint+=trim*front*lit*k*0.24;
    }
    vec2 lamp=p.x<370.0?vec2(110.0,232.0):vec2(639.0,369.0);
    paint+=vec3(0.26,0.107,0.027)*softSpot((p-lamp)/vec2(71.0,80.0))*
           glow*(0.55+0.36*sin(t*3.7));
    return paint;
}

void main()
{
    vec2 uv=u_user0[1].xy+v_texcoord0*u_user0[1].zw;
    vec2 sheet=vec2(1672.0,941.0);
    vec2 p=uv*sheet;
    float t=u_user0[2].x;
    float glow=u_user0[2].y;

    // The pilot is listening at the setup desk. Both panes terminate
    // behind metal and hair. Keep refraction off the glove and the face.
    if(u_user0[2].z>2.5) {
        float edge=931.0-p.y*0.393;
        float pane=1.0-smoothstep(edge-31.0,edge,p.x);
        float hair=1043.0-p.y*0.10-166.0*smoothstep(384.0,655.0,p.y);
        pane+=smoothstep(edge+95.0,edge+122.0,p.x)*(1.0-smoothstep(hair-35.0,hair,p.x));
        pane*=1.0-smoothstep(883.0,910.0,p.y+p.x*0.21);
        vec4 water=vec4(0.0,0.0,0.0,0.0);
        if(pane>0.0) water=pane*bead(p,t*0.84);
        vec3 paint=texture2D(s_albedo,(p+water.xy)/sheet).rgb;
        paint=paint*(1.0-water.w)+vec3(0.51,0.78,0.86)*water.z*(0.54+0.46*glow);

        // Filter the illustration's own cyan highlight. Muting extinguishes
        // the earpiece, never the bay lamp. Turning a dial wakes it briefly.
        float level=u_user0[2].w;
        float contact=u_user0[3].x;
        vec2 ear=p-vec2(1425.0,236.0);
        float enamel=softSpot(ear/vec2(42.0,34.0));
        float enamelBlue=smoothstep(0.035,0.22,paint.b-paint.r);
        paint*=1.0-enamel*enamelBlue*(1.0-level)*0.77;
        float halo=softSpot(ear/vec2(71.0,61.0));
        float power=glow*(0.16+0.84*level)*(0.53+0.47*contact);
        paint+=vec3(0.02,0.30,0.36)*(enamel*0.44+halo*0.37)*power*level;
        vec2 bulb=p-vec2(1632.0,81.0);
        float lamp=0.72+0.07*sin(1.7*t)+0.21*contact;
        paint+=vec3(0.23,0.091,0.02)*softSpot(bulb/vec2(99.0,110.0))*lamp*glow;
        gl_FragColor=vec4(paint,1.0);
        return;
    }

    if(u_user0[2].z>1.5) {
        vec3 paint=texture2D(s_albedo,uv).rgb;
        gl_FragColor=vec4(launchBay(p,paint,t,glow,u_user0[3].xyz),1.0);
        return;
    }

    // The carriage window ends behind the glove. A pair of station lamps
    // reflects in the wet pane, briefly catching the raised cassette.
    if(u_user0[2].z>0.5) {
        float edge=956.0-0.093*p.y-168.0*smoothstep(274.0,451.0,p.y);
        float window=(1.0-smoothstep(edge-33.0,edge,p.x))*
            (1.0-smoothstep(772.0,799.0,p.y+p.x*0.17));
        vec4 beadLight=vec4(0.0,0.0,0.0,0.0);
        if(window>0.0) beadLight=bead(p*0.96,t*0.79)*window;
        vec2 film=p+beadLight.xy;
        vec3 ink=texture2D(s_albedo,film/sheet).rgb;
        float ray=film.x+film.y*0.139-(fract(t/8.8)*2100.0-350.0);
        float bar=1.0-smoothstep(0.0,132.0,abs(ray));
        float bar2=1.0-smoothstep(0.0,32.0,abs(ray+202.0));
        float shine=(bar+bar2*0.45)*glow;
        vec3 spill=vec3(0.47,0.73,0.82);
        ink=ink*(1.0-beadLight.w)+spill*beadLight.z*(0.48+0.52*glow);
        ink+=spill*window*shine*(0.046+0.24*ink.g);
        vec2 tape=film-vec2(933.0,380.0);
        float shell=softSpot(vec2((tape.x-0.29*tape.y)/130.0,(tape.y+0.29*tape.x)/83.0));
        ink+=vec3(0.34,0.24,0.12)*shell*shine*smoothstep(0.19,0.84,ink.r);
        gl_FragColor=vec4(ink,1.0);
        return;
    }

    // Keep glass on the city side of the diagonal cockpit brace. The
    // reflected glove is slightly farther left than the painted metalwork.
    float rim=min(907.0+0.50*p.y,1020.0-0.282*p.y);
    rim-=41.0*smoothstep(527.0,645.0,p.y);
    float glass=(1.0-smoothstep(rim-29.0,rim-5.0,p.x))*smoothstep(127.0,597.0,p.x);
    glass*=1.0-smoothstep(818.0,890.0,p.y);
    vec4 water=vec4(0.0,0.0,0.0,0.0);
    if(glass>0.0) water=glass*bead(p,t);
    vec2 pixel=p+water.xy;
    vec3 paint=texture2D(s_albedo,pixel/sheet).rgb;

    // One scan travels around the red ellipse in the painting. Use the
    // painted red as an occlusion mask so it passes behind the skyline.
    if(pixel.x>315.0 && pixel.x<960.0 && pixel.y>302.0 && pixel.y<518.0) {
        vec2 ring=(pixel-vec2(660.0,415.0))/vec2(pixel.x<660.0?290.0:320.0,50.0);
        float angle=-0.53-(t*0.96);
        vec2 dir=vec2(cos(angle),sin(angle));
        vec2 offset=ring-dir;
        float red=smoothstep(0.045,0.29,paint.r-max(paint.g,paint.b));
        float head=1.0-smoothstep(0.0001,0.009,dot(offset,offset));
        float glowBand=1.0-smoothstep(0.02,0.13,abs(dot(ring,ring)-1.0));
        float echo=glowBand*smoothstep(0.68,1.0,dot(ring,dir));
        paint+=red*glow*(head*vec3(0.36,0.21,0.105)+echo*vec3(0.19,0.034,0.012));
    }
    if(pixel.x>426.0 && pixel.x<675.0 && pixel.y>555.0 && pixel.y<649.0)
        paint=lastTrain(paint,pixel,t,0.68+0.32*glow);
    // A quiet double pulse inside the existing earpiece, below the eye.
    vec2 receiver=p-vec2(1522.0,268.0);
    float beat=fract(t/5.6);
    float link=softSpot(vec2(beat*19.0-2.0,0.0))+0.56*softSpot(vec2(beat*23.0-5.0,0.0));
    paint+=vec3(0.04,0.25,0.32)*glow*link*softSpot(receiver/vec2(21.0,15.0));

    float warm=smoothstep(0.01,0.29,paint.r-paint.b);
    vec3 light=mix(vec3(0.31,0.61,0.72),vec3(0.95,0.40,0.20),warm);
    paint=paint*(1.0-water.w)+light*water.z*(0.49+0.51*glow);
    gl_FragColor=vec4(paint,1.0);
}
