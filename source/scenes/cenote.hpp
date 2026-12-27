#pragma once
// A submerged limestone chamber. The roof, the roots in its skylight and
// the fish all interrupt the same column of scattered sunlight.
#include "water.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#include <chrono>
#endif

namespace cenote {

constexpr auto light=R"glsl(
const vec3 SIGMA=vec3(.155,.071,.064);
const vec3 SNOW_BOX=vec3(18.,6.,24.), SNOW_DRIFT=vec3(.023,-.017,.008), SNOW_TINT=vec3(.76,1.,.92);
const float SNOW_SIZE=.005;
vec3 tint() {return mix(vec3(1),vec3(.34,.49,.76),NIGHT);}
vec2 aperture(vec3 p) {
    return p.xz-p.y*sunDir.xz/sunDir.y-user[0].xz;
}
float gate(vec2 q) {
    float r=dot(q,q);
    return (1.-smoothstep(2.45,3.65,r))*mix(1.,1.-smoothstep(.27,1.04,r),NIGHT);
}
vec3 sunLight(vec3 p) {
    float direct=gate(aperture(p));
    if(direct==0.) return vec3(0);
    return vec3(4.7,4.6,3.94)*tint()*direct*exp(.73*p.y*SIGMA)
           *max(.25,.86+causticAt(p,.37)*1.44);
}
float bounce(vec3 p) {
    vec2 delta=aperture(p);
    return 1./(1.+.41*dot(delta,delta));
}
vec3 ambientLight(vec3 n,vec3 p) {
    float b=bounce(p);
    return tint()*(vec3(.089,.204,.30)+vec3(.22,.55,.51)*b)*(.81+.32*n.y);
}
vec3 envRadiance(vec3 d,vec3 p) {
    float window=smoothstep(.46,.91,d.y)*(.18+1.56*bounce(p));
    return tint()*(vec3(.032,.13,.23)+vec3(.83,1.,.91)*window);
}
vec3 extraLight(vec3 p,vec3 n) {
    // Warm light returned by the calcite below the silver and gold fish.
    float rim=max(dot(n,normalize(vec3(-p.x,-.12,1.25-p.z))),0.);
    return (vec3(.63,.39,.24)*(.89+.52*n.y)+vec3(.24,.47,.51)*rim)
            *(.58+1.46*bounce(p))*tint();
}
vec3 extraSpecular(vec3 p,vec3 n,vec3 v,float r) {
    float stripe=pow(max(0.,dot(n,normalize(v+vec3(.23,.39,-.83)))),26.);
    return vec3(.34,.46,.50)*tint()*stripe*(.38+bounce(p))*(1.-r);
}
vec3 fog(vec3 c,vec3 p) {
    float t=length(p-camPos.xyz);
    vec3 T=exp(-SIGMA*t);
    vec3 blue=mix(vec3(.007,.073,.171),vec3(.003,.16,.24),bounce(p));
    return c*T+blue*tint()*(1.-T);
}
)glsl";

// Clip the march to the cylinder enclosing the skylight, including for
// portrait and ultrawide cameras. Space the samples along the visible chord.
constexpr auto shaftFS=R"glsl(
uniform sampler2DMS depthTex;
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 d=viewRay(uv*2.-1.);
    float z=texelFetch(depthTex,ivec2(uv*textureSize(depthTex)),0).r;
    float n=clipInfo.x,f=clipInfo.y;
    float dist=n*f/((f+(n-f)*z)*dot(d,camFwd.xyz));
    if(d.y>0.) dist=min(dist,-camPos.y/d.y);
    vec2 o=aperture(camPos.xyz), v=d.xz-d.y*sunDir.xz/sunDir.y;
    float a=max(dot(v,v),.00001), h=dot(o,v), disc=h*h-a*(dot(o,o)-3.66);
    float s=sqrt(max(0.,disc));
    float start=max(0.,(-h-s)/a),end=min(dist,(-h+s)/a);
    float sum=0.;
    if(end>start) {
        float dt=(end-start)/11.;
        vec3 p=camPos.xyz+d*(start+cell(gl_FragCoord.xy)*dt);
        for(int i=0;i<11;++i,p+=d*dt) {
            vec2 q=aperture(p);
            vec3 sc=(lightMat*vec4(p,1.)).xyz*.5+vec3(.5,.5,.499);
            float vis=texture(shadowTex,sc);
            vec3 k=textureLod(causticTex,q*.117+drift.xy*.43,1.6).xyz;
            float ripple=textureLod(causticTex,q.yx*.39+drift.zw*.37+k.xy*.027,1.2).z;
            float strength=.061+1.84*k.z*k.z+2.1*ripple*ripple;
            sum+=dt*vis*gate(q)*strength*exp(.37*p.y);
        }
    }
    float phase=.87+.65*max(dot(d,sunDir.xyz),0.);
    pixel=vec4(sum*phase*mix(vec3(.084,.48,.435),vec3(.129,.391,.614),NIGHT),dist);
}
)glsl";

constexpr auto windowFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 ray=viewRay(uv*2.-1.);
    vec3 p=camPos.xyz-ray*(camPos.y/max(.001,ray.y));
    vec3 a=texture(causticTex,p.xz*.42+drift.xy).xyz;
    vec3 b=texture(causticTex,p.zx*.78+drift.zw+a.xy*.062).xyz;
    vec3 sky=mix(vec3(.074,.78,.65),vec3(4.,5.,4.2),smoothstep(.17,.81,a.z+b.z*.58));
    pixel=vec4(fog(sky*tint(),p),1.);
}
)glsl";

// Precompute pits, veins, roughness and the very fine calcite crust.
constexpr auto calciteFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec4 a=texture(noiseTex,vec3(uv,.27));
    vec4 b=texture(noiseTex,vec3(uv*3.+a.gb*.084,.71));
    vec4 c=texture(noiseTex,vec3(uv*11.+b.rg*.082,.31));
    float dust=hash12(floor(gl_FragCoord.xy));
    float grain=.41*b.g+.31*c.r+.28*dust;
    float pit=smoothstep(.66,.83,.62*c.g+.38*b.g);
    float lip=smoothstep(.60,.67,.62*c.g+.38*b.g)-pit;
    float vein=abs(.6-b.r*.62-.38*grain);
    pixel=vec4(a.b*.5+.5*b.r,grain,.55*c.b+.45*dust,
        sat(.27+.52*grain+.35*(1.-smoothstep(.0,.037,vein))-.48*pit+.21*lip));
}
)glsl";

constexpr auto stoneVS=R"glsl(
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 color;
layout(location=3) in vec4 param;
out vec3 p,n,albedo;
out vec2 st;
flat out int mat;
void main() {
    mat=int(color.a+.5);
    p=pos; n=normal; albedo=color.rgb; st=param.yz;
    if(mat==3) {
        // Folded, falling leaves turn and precess as they sink.
        float time=user[7].x, seed=param.w, age=fract(time*loops(param.x)+seed);
        float a=age*29.+seed*16., b=sin(a*.76)*.85;
        mat2 spin=mat2(cos(a),sin(a),-sin(a),cos(a)), tilt=mat2(cos(b),sin(b),-sin(b),cos(b));
        p.xy=tilt*p.xy; n.xy=tilt*n.xy;
        p.xz=spin*p.xz; n.xz=spin*n.xz;
        p+=user[0].xyz+vec3(-1.98*age,-4.98*age,-1.47*age);
        p.xz+=vec2(.35*sin(a*.53),.29*cos(a*.68))+vec2(sin(seed*29.),cos(seed*47.))*.63;
    }
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto stoneFS=R"glsl(
#ifdef SHADOW_PASS
void main() {}
#else
in vec3 p,n,albedo;
in vec2 st;
flat in int mat;
out vec4 pixel;
void main() {
    vec3 v=normalize(camPos.xyz-p), N=normalize(n);
    if(dot(v,N)<0.) N=-N;
    // Circumferential coordinates keep the crust sharp on grazing faces.
    vec2 uv=mat==4?st:vec2(p.x+.61*p.y,p.z+.43*p.y)*.71;
    vec4 g=texture(detailTex,uv);
    vec3 base=albedo;
    float grain=.36*g.r+.31*g.g+.33*g.b;
    if(mat==2) {
        float fiber=sin(st.y*81.7+grain*7.+sin(st.x*13.));
        base*=.42+.22*fiber+.88*grain;
    } else if(mat==3) {
        base*=1.+.47*pow(abs(cos(28.*st.y-4.*abs(st.x))),8.);
    } else {
        float bands=sin(p.y*57.+g.r*3.+p.x*1.55);
        if(mat==4) {
            float ribs=sin(75.398*st.x+.7*sin(6.*p.y)+2.3*g.r+.67*g.g);
            float seam=smoothstep(.68,.98,bands);
            base*=(.99+.12*ribs-.21*seam);
            N.xz+=vec2(N.z,-N.x)*(.19*ribs+.12*seam);
        }
        float mineral=.6*g.b+.3*g.g+.10*g.a;
        base*=(.08+1.63*g.a+.12*bands)*(.32+1.31*g.r);
        N=normalize(N+(g.agb-.5)*.91+vec3(0.,bands*.13,0.));
        float algae=smoothstep(.40,.60,mineral+.13*N.y)*smoothstep(.50,.87,bounce(p))*smoothstep(.06,.75,N.y);
        base=mix(base,vec3(.11,.28,.042)*(.38+grain),algae);
    }
    vec3 toLight=normalize(vec3(.0,-1.66,1.25)-p);
    float side=max(0.,dot(toLight,N));
    vec3 amb=ambientLight(N,p)*(.26+1.56*side)*(.23+1.08*grain);
    float ndl=dot(N,sunDir.xyz);
    vec3 sun=vec3(0);
    if(gate(aperture(p))>0.) {
        vec3 sc=(lightMat*vec4(p,1.)).xyz*.5+vec3(.5,.5,.499);
        sun=sunLight(p)*texture(shadowTex,sc);
    }
    vec3 c=base*(amb+sun*max(mat==3?.49:0.,ndl));
    if(mat==3) c+=base*vec3(.72,.49,.22)*tint();
    c+=sun*.094*pow(max(dot(N,normalize(v+sunDir.xyz)),0.),34.);
    c+=vec3(.34,.54,.59)*tint()*bounce(p)*pow(max(dot(N,normalize(v+toLight)),0.),38.);
    pixel=vec4(fog(c,p),1.);
}
#endif
)glsl";

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x,v=d.y, cheek=operculum(d,.24);
    vec3 bone=vec3(.97,.89,.67);
    if(species==0) {
        float gold=step(.38,seed)*(1.-step(.76,seed)), fire=step(.76,seed);
        vec3 scale=mix(vec3(.56,.64,.38),vec3(1.21,.69,.039),gold);
        scale=mix(scale,vec3(.46,.61,.59),fire);
        k.albedo=mix(bone,scale,smoothstep(-.92,-.24,v));
        k.albedo=mix(k.albedo,vec3(.12,.157,.074),smoothstep(.30,1.,v)*.92);
        // Seven broken bars, a crimson throat and a blue-ringed false eye.
        float x=s*(8.7+seed*3.4)+v*.14+.067*sin(v*7.+s*44.);
        float bar=(1.-smoothstep(.092,.28,abs(fract(x+.27)-.5)))
              *smoothstep(-.94,-.25,v+.15*sin(s*25.))*smoothstep(.117,.20,s)*(1.-smoothstep(.66,.71,s));
        k.albedo=mix(k.albedo,vec3(.025,.029,.022),bar*(.99-.68*gold-.35*fire));
        float red=(1.-smoothstep(.25,.48,s))*(1.-smoothstep(-.88,.19,v+s*.28));
        k.albedo=mix(k.albedo,vec3(1.68,.023,.009),red*fire);
        vec2 rows=vec2(s*45.+.42*v,lp.y*50.);
        rows.x+=.5*mod(floor(rows.y),2.);
        float fleck=hash12(floor(rows));
        float pearl=(1.-smoothstep(.07,.26,length(fract(rows)-.5)))*fleck;
        k.albedo=mix(k.albedo,vec3(.32,1.,.91),pearl*(.46+.46*cheek)*smoothstep(.04,.13,s));
        float spot=length(vec2(s-.734,lp.y-.008));
        k.albedo=mix(k.albedo,vec3(.43,1.,.87),1.-smoothstep(.045,.051,spot));
        k.albedo=mix(k.albedo,vec3(.005,.008,.016),1.-smoothstep(.034,.04,spot));
        k.albedo*=1.-.83*mouthLine(lp,d,.095,.002,-.044,.007);
        k.albedo*=1.-.52*gill(d,.24,.009);
        k.albedo+=vec3(.093,.09,.082)*lateralLine(d,.14,.07)*(1.-smoothstep(.65,.695,s));
        k.silver=.11+.069*fleck+.22*(1.-gold);k.irid=.41;k.scale=.022;k.rough=.40;
    } else {
        bool tarpon=species==3;
        k.albedo=mix(vec3(.98,.97,.86),vec3(.49,.67,.66),smoothstep(-.42,.32,v));
        k.albedo=mix(k.albedo,vec3(.039,.131,.14),smoothstep(.18,.93,v));
        k.rough=.24;k.silver=.76;k.irid=.19;k.scale=tarpon?.029:.018;
        if(species==1) {
            float stripe=1.-smoothstep(.08,.35,abs(v-.14));
            k.albedo=mix(k.albedo,vec3(.98,.69,.12),stripe);
            k.albedo*=1.-.83*smoothstep(.58,.71,s)*(1.-smoothstep(.21,.53,abs(v)));
            // Guanine mirrors blink together as they bank under the opening.
            vec3 look=normalize(camPos.xyz-vWorld);
            float blink=pow(abs(dot(normalize(vNormal),normalize(look+vUp*.23))),16.);
            k.emit=vec3(1.,.96,.79)*blink*gate(aperture(vWorld))
                   *(.16+.84*shadowAt(vWorld,.003))*tint()*7.4;
        } else if(species==2) {
            k.albedo*=.69+.31*cos(22.*v+7.*s)*smoothstep(.2,.5,s);
        } else if(tarpon) {
            // Each overlapping plate reflects a different slice of the
            // opening. It flashes when the fish banks into that direction.
            vec2 q=vec2(s*29.,lp.y*45.-s*.6);
            float arc=fract(q.y)-.5;
            q.x+=.5*mod(floor(q.y),2.)+.92*arc*arc;
            vec2 tilt=hash22(floor(q))-.5;
            float plate=smoothstep(.187,.224,s)*(1.-smoothstep(.69,.81,s));
            float edge=smoothstep(.73,.99,fract(q.x));
            float crescent=smoothstep(.32,.78,fract(q.x))*(1.-edge);
            vec3 facet=normalize(vNormal+vFwd*(tilt.x*.46+.13*fract(q.x))+vUp*(.4*tilt.y+arc*.14));
            vec3 eye=normalize(camPos.xyz-vWorld);
            vec3 sky=normalize(user[0].xyz-vWorld);
            float flash=pow(max(dot(facet,normalize(eye+sky)),0.),64.);
            // The bright rubble underneath is a second, broader reflector.
            vec3 white=normalize(eye+vec3(.13,-.55,-.69));
            float gleam=pow(max(dot(facet,white),0.),58.);
            float flank=1.-smoothstep(.32,.94,abs(v));
            k.albedo=mix(vec3(.83,.83,.71),vec3(1.04,1.12,1.09),flank);
            k.albedo=mix(k.albedo,vec3(.022,.104,.105),smoothstep(.08,.78,v));
            k.albedo*=1.+plate*(.58*tilt.y-.43*edge-.36+.23*crescent);
            k.albedo*=1.-.64*lateralLine(d,-.08,.044);
            k.silver=.14+.39*flank*plate;
            k.rough=.29;k.scale=0.;
            k.emit=vec3(1.,.99,.87)*tint()*(.12+plate)*(.31+2.3*bounce(vWorld))
                  *(flash*3.8+gleam*(.33+2.1*crescent));
        } else {
            k.albedo=mix(vec3(1.,.85,.77),vec3(.92,.59,.52),smoothstep(-.3,1.,v));
            k.albedo.g-=.22*cheek;
            k.silver=.11;k.irid=.07;
        }
        k.albedo*=1.-.56*gill(d,tarpon?.195:.215,.008);
        k.albedo*=1.-.81*mouthLine(lp,d,tarpon?.135:.073,tarpon?.041:.0,-.028,tarpon?.009:.006);
    }
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float ray=pow(abs(cos(d.x*(fin==1?67.:42.))),6.);
    vec3 c=species==0?vec3(.88,.227,.028):species==1?vec3(.96,.58,.127):
           species==4?vec3(.91,.64,.59):vec3(.25,.42,.38);
    if(species==3) {
        c=mix(vec3(.029,.095,.105),vec3(.42,.60,.56),ray*.54+.2*(1.-d.y));
        if(fin==2) c=mix(vec3(.092,.16,.15),vec3(.46,.62,.58),d.x);
        k.albedo=c;k.alpha=1.;k.trans=.14;
        return;
    }
    if(species==0) {
        if(seed<.38) c=vec3(.32,.43,.24);
        else if(seed<.76) c=vec3(1.,.46,.016);
        else c=vec3(.55,.11,.059);
    }
    if(species==0 && fin!=5) {
        float spot=length(fract(d.xy*vec2(15.,4.5))-.5);
        c=mix(c,vec3(.33,.96,.91),.72*(1.-smoothstep(.08,.23,spot)));
        c=mix(c,vec3(.047,.065,.068),smoothstep(.68,.89,d.y));
        c=mix(c,seed<.38?vec3(.78,.87,.62):vec3(1.,.26,.033),smoothstep(.89,.94,d.y));
    }
    k.albedo=c*(.74+.51*ray);
    k.trans=.65;k.alpha=(fin==5?.49:.87)+.13*ray;
}
void eyePaint(inout Skin k,float r) {
    if(r<.26) k.silver=.005;
    float glint=length(vec2(vLocal.x-(species==0?.243:.255),vLocal.y-(species==0?.051:.027)));
    if(species==3) glint=length(vLocal.xy-vec2(.259,.031));
    k.emit=vec3(.81,.92,1.)*tint()*(1.-smoothstep(.001,.006,glint));
}
)glsl";

inline std::vector<Spec> species() {
    std::vector<Spec> out(5);
    auto& c=out[0];
    c.body={{0,.023f,-.017f,.018f},{.073f,.078f,-.071f,.052f},{.177f,.142f,-.131f,.085f},
            {.34f,.18f,-.167f,.091f},{.527f,.142f,-.126f,.066f},{.69f,.066f,-.051f,.035f},
            {.791f,.058f,-.055f,.026f}};
    c.bodyEnd=.791f; c.eyeS=.117f;c.eyeY=.042f;c.eyeR=.033f;c.iris={.99f,.54f,.09f};
    c.dorsal={.209f,.684f,.04f,.115f,.083f,.71f,.36f,1.17f};
    c.anal={.50f,.69f,.054f,.112f,.069f,.56f,.67f,1.15f};
    c.caudal={.264f,.194f,-.11f,1.45f,0};
    c.pectoral={.246f,-.038f,.181f,.062f,.53f,.18f};
    c.pelvic={.281f,-.015f,.178f,.048f,.18f,.55f};c.amplitude=.82f;
    c.rings=32;c.sides=18;
    auto& t=out[1];
    t.body={{0,.014f,-.017f,.011f},{.12f,.082f,-.076f,.042f},{.34f,.124f,-.126f,.063f},
            {.56f,.081f,-.074f,.045f},{.714f,.031f,-.031f,.022f},{.79f,.046f,-.038f,.018f}};
    t.eyeS=.102f;t.eyeY=.018f;t.eyeR=.032f;
    t.dorsal={.351f,.493f,.042f,.095f,.022f,.25f,.46f,.86f};
    t.adipose={.647f,.698f,.012f,.034f,.012f,.47f,.51f,.87f};
    t.anal={.464f,.704f,.044f,.081f,.022f,.17f,.54f,.88f};
    t.pectoral={.206f,-.023f,.123f,.034f,.39f,.35f};
    t.caudal={.308f,.204f,.53f,1.07f,0};t.rings=18;t.sides=10;t.detail=0;
    auto& m=out[2];m=t;
    m.body={{0,.036f,.015f,.014f},{.164f,.071f,-.067f,.04f},{.36f,.075f,-.093f,.049f},
            {.64f,.041f,-.041f,.022f},{.8f,.044f,-.037f,.018f}};
    m.dorsal={.41f,.597f,.058f,.11f,.046f,.37f,.41f,.79f};
    m.anal={.493f,.557f,.025f,.081f,.032f,.35f,.48f,.77f};
    m.adipose={};m.caudal={.203f,.193f,-.023f,1.13f,0};m.eyeR=.023f;
    auto& a=out[3];
    a.body={{0,.055f,.038f,.015f},{.022f,.041f,.006f,.021f},{.049f,.048f,-.025f,.035f},{.139f,.065f,-.066f,.053f},
            {.32f,.096f,-.082f,.064f},{.50f,.083f,-.069f,.052f},{.702f,.036f,-.037f,.023f},
            {.766f,.022f,-.021f,.018f},{.824f,.029f,-.027f,.015f}};
    a.bodyEnd=.824f;a.eyeS=.109f;a.eyeY=.024f;a.eyeR=.024f;
    a.rings=52;a.iris={1.f,.76f,.36f};a.nose=.012f;
    a.dorsal={.44f,.562f,.031f,.087f,.034f,.18f,.56f,.83f,.53f};
    a.dorsal2={.549f,.566f,.258f,.259f,.24f,.16f,1.258f,1.252f};
    a.anal={.551f,.718f,.045f,.073f,.012f,.19f,.7f,1.09f,.41f};
    a.caudal={.333f,.187f,.79f,.58f,.063f};
    a.pectoral={.194f,-.024f,.16f,.033f,.32f,.33f};
    a.pelvic={.413f,-.01f,.084f,.022f,.33f,.41f};
    a.stiffness=2.67f;a.waves=.69f;
    out[4]=t;out[4].eyeR=0;
    return out;
}

constexpr V opening={.81f,0,2.37f};
inline float bottom(float x,float z) {
    float k=(x+.93f)*(x+.93f)+(z-.81f)*(z-.81f);
    return -4.49f+.78f*expf(-.29f*k)+.094f*sinf(3*x+z)*sinf(z*2.4f)+.12f*cosf(x-z*1.4f)
           +.32f*ease((fabsf(x)-2.75f)*.54f);
}
inline float roof(float x,float z) {
    return -.31f+.14f*cosf(x*2.6f+z)*sinf(z*3.1f)+.10f*sinf(x*1.58f-z*1.65f);
}

struct Chamber: PropMesh {
    Random rnd{33981};
    World& w;
    explicit Chamber(World& world):w(world) {}
    // The same profile makes hanging icicles, rising stumps and the
    // pleated columns where the two have grown together.
    void flutes(float x,float z,float r,float height,bool hanging,bool joined=false) {
        float y=hanging?roof(x,z)+.26f:bottom(x,z)-.25f;
        float h=(hanging?-1:1)*(joined?5.22f:height+.25f);
        int rows=joined?24:r>.17f?12:6, sides=joined?29:r>.17f?13:7;
        // Keep placement independent of how densely we sample each flute.
        int samples=(rows+1)*(sides+1);
        if(z>5 || fabsf(x)>5.5f) {
            rows=joined?13:6;
            sides=joined?16:8;
        }
        float seed=rnd(0,tau);
        V ca=V{.40f,.372f,.29f}*rnd(.54f,1.41f), prev{};
        Random crust=rnd; rnd.state+=samples;
        float last=0;
        for(int i=0;i<=rows;++i) {
            float t=float(i)/rows;
            float radius=r*(joined?.78f+.65f*powf(2*t-1,4.f)
                                  :powf(1-t,hanging?1.22f:.54f)*(1.f-.32f*ease(t*3.5f)));
            radius*=1+.102f*sinf(15*t+seed)+.062f*cosf(33*t+seed);
            V centre=V{x,y+h*t,z}+ring(seed+t*3.f)*(r*.15f*sinf(4*t+seed));
            if(i) w.capsule(prev,centre,1.23f*last+.03f,1.23f*radius+.03f);
            prev=centre;last=radius;
            for(int j=0;j<=sides;++j) {
                cell(i,j,rows,sides);
                float u=tau*j/sides, fold=7*u+seed+.51f*sinf(8*t+seed);
                float d=1+.136f*cosf(fold)+.094f*sinf(3*u+7*t)+.064f*cosf(13*u+2*t);
                V normal=ring(u+.49f*sinf(fold))+V{0,joined?.23f*cosf(t*14):r/h,0};
                V p=centre+ring(u)*(radius*d);
                add(p,normal,ca*(.84f+.23f*cosf(fold)+crust(-.11f,.12f)),4,0,
                    seed+float(j)/sides*std::max(1.f,roundf(r*4)),p.y*.77f);
            }
        }
    }
    void rock(V p,V r,int rows) {
        V color=mix({.18f,.136f,.088f},{.65f,.616f,.481f},rnd());
        boulder(p,r,color,1,rnd,rows,1.43f,7);
        w.ellipsoid(p,r*1.57f+V{.04f,.04f,.04f});
    }
    void wood(V a,V b,float r,int forks) {
        V d=b-a, bend=mix(a,b,.5f)+rnd.onSphere()*(length(d)*.15f);
        tube(a,bend,b,[&](float t){return r*(1-.87f*t);},8,7,{.243f,.101f,.041f},2);
        V prev=a;
        for(int j=1;j<=4;++j) {
            float t=.25f*j;
            V next=mix(mix(a,bend,t),mix(bend,b,t),t);
            w.capsule(prev,next,r*(1.23f-.87f*t)+.05f,r*(1-.87f*t)+.05f);
            if(forks>0 && (j==1 || j==3)) {
                V tip=next+d*rnd(.26f,.51f)+rnd.onSphere()*(.22f*length(d));
                if(a.y>-2) tip.y=std::max(tip.y,-1.75f);
                wood(next,tip,r*.48f,forks-1);
            }
            prev=next;
        }
    }
    void build(float half) {
        float side=std::max(3.78f,.90f*half);
        for(float s:{-1.f,1.f}) {
            float x=side*s;
            flutes(x,-.43f+s*.37f,.82f,0,false,true);
            for(int i=0;i<17;++i) {
                float u=x+rnd(-.95f,.95f),z=rnd(-1.11f,.49f);
                flutes(u,z,rnd(.105f,.39f),rnd(.37f,2.2f),i%2);
            }
            for(int i=0;i<10;++i) {
                float u=s*rnd(.42f,.98f)*side,z=rnd(-1.42f,.24f);
                float r=rnd(.2f,.63f);
                rock({u,bottom(u,z),z},{r*1.36f,r,r*.97f},6);
            }
        }
        wood({1.52f,-4.43f,-.68f},{.42f,-3.25f,1.16f},.117f,2);
        wood({-2.89f,-4.36f,.49f},{-.78f,-3.21f,.18f},.099f,2);
        for(int i=0;i<159;++i) {
            V p=V{-.96f,0,.91f}+ring(rnd(0,tau))*rnd(.08f,2.46f);
            float r=.034f+.253f*powf(rnd(),2);
            p.y=bottom(p.x,p.z)+r*.17f;
            rock(p,{r*1.35f,r*.83f,r},r>.168f?5:3);
        }
        // Root curtains cling to the broken rim. Tangled secondary roots
        // cast much finer streaks of shadow than the edge of the opening.
        for(int i=0;i<13;++i) {
            float a=(i%2?pi:0)+rnd(-.94f,.43f);
            V p=opening+ring(a)*rnd(.94f,1.35f);
            p.y=.10f;
            wood(p,p+V{rnd(-.42f,.31f),-rnd(.81f,1.72f),rnd(-.23f,.29f)},rnd(.026f,.061f),2);
        }
        for(int i=0;i<93;++i) {
            V p=opening+ring(rnd(0,tau))*rnd(1.49f,6.86f);
            if(p.z<-.74f && fabsf(p.x)<1.15f) continue;
            flutes(p.x,p.z,rnd(.08f,.335f),rnd(.16f,1.02f),true);
        }
        for(int i=0;i<34;++i) {
            float x=rnd(-9.5f,9.5f), z=rnd(5.9f,11.3f);
            flutes(x,z,rnd(.33f,1.15f),0,false,true);
            for(int j=0;j<5;++j)
                flutes(x+rnd(-.91f,.91f),z+rnd(-.86f,.61f),rnd(.1f,.32f),rnd(.37f,2.65f),j%2);
        }
        for(float s:{-1.f,1.f}) for(int i=0;i<10;++i)
            flutes(s*rnd(side+1.32f,side+3.44f),rnd(-1.f,6.f),rnd(.3f,1.38f),0,false,true);
        for(float s:{-1.f,1.f}) {
            for(int i=0;i<26;++i) {
                float x=s*rnd(3.61f,5.25f),z=rnd(.91f,4.36f);
                flutes(x,z,rnd(.09f,.32f),rnd(.43f,2.03f),i%3==0);
                float r=rnd(.18f,.46f);
                rock({x,bottom(x,z),z},{r,r,r},4);
            }
        }
        wood({.12f,.05f,1.15f},{.58f,-1.32f,1.33f},.042f,2);
        wood({.31f,.05f,1.08f},{.18f,-1.05f,1.28f},.027f,2);
        // Leave a little water between a shoal and the fringe of hair roots.
        // Sweeping the whole tuft keeps a turning fish out of narrow forks.
        w.capsule({.15f,-.32f,1.17f},{.48f,-1.48f,1.31f},.52f,.39f);
        for(float s:{-1.f,1.f}) {
            V p=opening+V{s*1.14f,0,-.24f};
            w.capsule(p,p-V{0,1.32f,0},.95f,.61f);
        }
        // A continuous annulus of ceiling, folding down to a wall well
        // beyond the last columns. The inner radius varies along the rim.
        const int rows=44,sides=156;
        for(int i=0;i<=rows;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rows,sides);
            float a=tau*j/sides;
            float start=1.38f+.17f*sinf(5*a)+.085f*sinf(13*a)+.038f*cosf(32*a);
            float r=start+16*powf(sat((i-1)/36.f),1.5f);
            V p=opening+ring(a)*r;
            p.y=roof(p.x,p.z)-.82f*(std::max(0,i-37));
            if(i==0) {p.y=.11f; p=p+ring(a)*.14f;}
            V n=i<=1||i>=37?neg(ring(a)):V{.25f*cosf(p.x*4),-1,.39f*sinf(5*p.z)};
            add(p,n,V{.35f,.305f,.26f}*rnd(.58f,1.2f),0);
        }
        for(int i=0;i<=104;++i) for(int j=0;j<=128;++j) {
            cell(i,j,104,128);
            float x=(j-64)*.31f,z=-10+i*.30f;
            V n={bottom(x-.09f,z)-bottom(x+.09f,z),.18f,bottom(x,z-.09f)-bottom(x,z+.09f)};
            add({x,bottom(x,z),z},n,V{.52f,.495f,.385f}*rnd(.65f,1.04f),1);
        }
    }
    void leaves() {
        for(int k=0;k<9;++k) {
            float seed=rnd(),rate=1.f/rnd(27,53);
            V c=mix({.37f,.073f,.012f},{.98f,.56f,.051f},rnd());
            for(int i=0;i<=8;++i) for(int j=0;j<=2;++j) {
                cell(i,j,8,2);
                float t=i/8.f,u=j-1.f,b=.042f*sinf(t*pi);
                add({(t-.5f)*.192f,b*(u*u*.46f+.25f),b*u},{0,1,-.6f*u},c,3,rate,u,t,seed);
            }
        }
    }
};

struct Pool {
    World w;
    Camera cam;
    Swimmer tarpon;
    std::vector<Swimmer> locals;
    Shoal school;
    std::vector<V> old;
    Random rnd{11384};
    float distance=5,half=4;
    double time=0, angle=-1.74;
    static constexpr float step=1.f/50;

    void layout(float aspect) {
        cam.aspect=aspect;cam.fovy=fitFov(49,aspect);cam.far=42;
        distance=std::max(4.76f,2.18f/tanf(cam.fovy*.5f)-.19f);
        half=cam.halfWidth(distance);
        float width=std::max(4.12f,half+.3f);
        V lo={-width,-4.7f,-distance*.65f},hi={width,.2f,5.42f};
        w.init(lo,hi,.104f,1.17f);
        w.floor(bottom);
        w.shape(lo,hi,[&](V p){
            return std::min({p.z+.59f*distance,5.22f-p.z,width-.19f-fabsf(p.x),roof(p.x,p.z)-p.y-.13f});
        });
    }
    void view(double t) {
        V eye={float(.29*sin(.073*t)),float(-2.23+.07*sin(.091*t)),float(-distance+.109*cos(.04*t))};
        cam.look(eye,{.06f*eye.x,-2.095f,1.25f});
    }
    V path(double a) const {
        return {float(2.12*sin(a)-.04),float(-2.29+.103*sin(a*2.36)),
                float(2.31-2.08*cos(a)+.16*sin(.67*a))};
    }
    void stock() {
        tarpon.species=3;tarpon.size=2.47f;tarpon.seed=.47f;
        tarpon.p=path(angle);tarpon.v=(path(angle+.01)-tarpon.p)*29;
        tarpon.fwd=unit(tarpon.v);tarpon.gait.idle=.37f;tarpon.gait.lean=.65f;
        int bars=std::clamp(int(4+1.14f*half),6,19);
        for(int i=0;i<bars+16;++i) {
            Swimmer s;
            int k=s.species=i<bars?0:i<bars+10?2:4;
            s.size=k==0?rnd(.44f,.85f):rnd(.84f,1.14f)*(k==2?.238f:.34f);
            s.seed=k==0?((i*3)%8+rnd())*.125f:rnd();s.phase=rnd(0,tau);
            s.girth=k==0?.36f:.53f;s.gait.coast=.78f;s.maxPitch=.38f;s.maxTurn=k==0?1.79f:2.34f;
            s.cruise=rnd(.87f,1.23f)*(k==0?.27f:.20f);s.accel=.83f;
            float lane=(i+.5f)/bars*2-1;
            for(int j=0;j<100;++j) {
                if(k==0) s.p={lane*half*.67f+rnd(-.48f,.48f),rnd(-3.12f,-1.36f),rnd(-distance*.48f,-.15f)};
                else if(k==2) s.p=rnd.inBox({-.91f,-1.48f,-.15f},{1.91f,-.85f,.75f});
                else s.p={(i%2?1:-1)*rnd(2.f,3.24f),rnd(-3.31f,-1.51f),rnd(.68f,3.86f)};
                bool free=w.at(s.p)>.71f*s.size+.025f;
                for(auto& b:locals) if(length(s.p-b.p)<.54f*(s.size+b.size)) free=false;
                if(free) break;
            }
            s.fwd=ring((i%2?pi:0)+rnd(-.34f,.34f));s.v=s.fwd*s.cruise;

            locals.push_back(s);
        }
        school.speed=.41f;school.space=1.23f;school.cohere=.36f;
        for(int i=0;i<42;++i) {
            Swimmer s;
            s.species=1;s.size=rnd(.205f,.29f);s.seed=rnd();s.phase=rnd(0,tau);
            s.maxTurn=3.26f;s.maxPitch=.62f;s.gait.coast=.43f;s.accel=1.7f;s.girth=.5f;
            do {s.p=rnd.inBox({.39f,-2.62f,.41f},{2.44f,-1.52f,1.91f});} while(w.at(s.p)<.31f);
            s.fwd=ring(pi+rnd(-.35f,.35f));s.v=s.fwd*school.speed;
            school.fish.push_back(s);
        }
        old.resize(school.fish.size());
    }
    void slide(Swimmer& s,V start) {
        V n;
        float room=s.size*.67f+.019f, gap=w.at(s.p,&n)-room;
        if(gap<0) {
            s.p=s.p-n*gap;
            if(w.at(s.p)<room-.002f) s.p=start;
        }
    }
    void advance() {
        // Accelerate out of the deep gallery. A slower, variable return
        // keeps successive crossings out of phase with the current.
        float rate=.158f+.129f*cosf(angle)+.054f*sinf(.185f*time)+.038f*sinf(.057f*time);
        rate=std::max(.083f,rate);
        angle=fmod(angle+step*rate,100*tau); // a hundred turns hold whole numbers of every wave in path()
        tarpon.v=(path(angle)-tarpon.p)*(1/step);
        tarpon.move(step);tarpon.animate(step);
        for(auto& s:locals) {
            int k=s.species;
            V p=s.p;
            if(time>=s.goalTime || length(p-s.goal)<.28f) {
                float side=p.x<0?-1.f:1.f;
                for(int j=0;j<20;++j) {
                    if(k==0) {
                        float lane=half*std::min(.68f,2.74f/half+.36f);
                        float offset=(s.seed>.5f?1:-1)*lane*rnd(.21f,1.f);
                        s.goal={rnd()<.34f?-offset:offset,rnd(-3.13f,-1.31f),rnd(-distance*.50f,.21f)};
                        if(half>6) {
                            float zone=(float(&s-locals.data())+.5f)*2/(locals.size()-16)-1;
                            s.goal.x=zone*half*.62f+rnd(-2.33f,2.33f);
                        }
                    } else if(k==2) s.goal=rnd.inBox({-1.13f,-1.51f,-.47f},{2.23f,-.88f,.85f});
                    else s.goal={side*rnd(2.02f,3.25f),rnd(-3.37f,-1.44f),rnd(.31f,4.21f)};
                    if(w.at(s.goal)>.78f*s.size && length(p-s.goal)>.79f) break;
                }
                s.goalTime=time+rnd(4.5f,10.8f);
            }
            V wish=unit(s.goal-p)*s.cruise*(.89f+.28f*sinf(time*1.43f+s.seed*18));
            for(auto& b:locals) if(&b!=&s) wish=wish+giveWay(s,b,.56f);
            wish=wish+giveWay(s,tarpon,.53f)*1.74f;
            if(k==0) {
                float open=ease((2.41f-fabsf(p.x))*.98f)*ease((cosf(angle)-.14f)*1.87f);
                wish.y+=open*(p.y>-2.22f?.52f:-.52f);
            }
            s.steer(w.guide(s,wish,step),step);s.move(step);s.animate(step);
            slide(s,p);
        }
        // The school feeds across the skylight. When the tarpon approaches
        // its leading ranks turn up or down, then close in behind the tail.
        float sync=ease((cosf(angle)-.20f)*1.84f);
        V centre=mix({2.23f*sinf(.32f*time),-1.96f+.49f*sinf(time*.48f),1.04f+.48f*cosf(.34f*time)},
                     {-.28f-1.95f*sinf(angle+.33f),tarpon.p.y,.54f},sync);
        for(size_t i=0;i<old.size();++i) old[i]=school.fish[i].p;
        school.step(w,step,[&](Swimmer& s,size_t i) {
            V d=s.p-tarpon.p;
            float along=dot(d,tarpon.fwd);
            V radial=d-tarpon.fwd*along;
            float flee=ease((2.35f-fabsf(along-.17f))*.94f)*ease((1.24f-length(radial))*1.42f);
            if(flee>.21f) s.startle(.74f*flee);
            radial.y+=(radial.y>0?.54f:-.54f);
            if(s.goalTime>time && flee<.15f) return s.goal;
            V home=centre+V{(s.seed-.5f)*1.54f,.19f*sinf(float(i)*8.7f),.26f*cosf(i*2.46f)};
            V wish=mul(home-s.p,{.61f,.86f,.79f})*(1-.85f*flee)+unit(radial)*(flee*2.32f);
            for(auto& b:locals) wish=wish+giveWay(s,b,.44f);
            return wish;
        });
        for(size_t i=0;i<old.size();++i) {
            Swimmer& s=school.fish[i];
            slide(s,old[i]);
            if(length(old[i]-s.p)<step*.035f && s.goalTime<time) {
                V n;
                w.at(s.p,&n);
                s.goal=unit(n+unit(V{0,-2.21f,1.32f}-s.p))*.94f;
                s.goalTime=time+1.17;
            }
        }
        time+=step;
    }
    template<class F> void each(F f) {
        for(auto& s:locals) f(s);
        for(auto& s:school.fish) f(s);
        f(tarpon);
    }
};

class Scene {
    Pool pool;
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    Shader stone,depth,prepass;
    Water water;
    FishKit kit;
    GLuint vao=0;
    Batch chamber{},leaves{};
    float night=0,target=0;
    double previous=0;
public:
    Scene(int w,int h) {
#ifdef REEF_TEST
        auto start=std::chrono::steady_clock::now();
#endif
        pipe.init(w,h); frame.init(); commonTextures(); shadow.init(1280);
        water.background.build(light,"",fullscreenVS,windowFS,"skylight");
        water.snow.build(light,"",waterSnowVS,waterSnowFS,"silt");
        water.volume.build(light,"",fullscreenVS,shaftFS,"sunbeam");
        Shader calcite; calcite.build("","",fullscreenVS,calciteFS,"calcite");
        bakeTexture(10,512,calcite,pipe.quadVAO);
        stone.build(light,"",stoneVS,stoneFS,"limestone");
        prepass.build("","",R"glsl(
            layout(location=0) in vec3 pos;
            void main() {gl_Position=viewProj*vec4(pos,1.);}
        )glsl","void main() {}","limestone depth");
        depth.build(light,"#define SHADOW_PASS",stoneVS,stoneFS,"limestone shadows");
        kit.init(species(),light,paint);
        pool.layout(float(w)/h);
        Chamber mesh(pool.w); mesh.build(pool.half);
        chamber={0,int(mesh.indices.size())};mesh.leaves();
        leaves={chamber.count,int(mesh.indices.size())-chamber.count};
        vao=mesh.upload();pool.stock();
        shadow.aim({.44f,1,.38f},{-.07f,-2,1.61f},3.4f,3.4f,9);
#ifdef REEF_TEST
        int tris=int(mesh.indices.size()/3);
        pool.each([&](Swimmer& s){ auto& m=kit.parts[s.species];tris+=(m.body.count+m.fins.count)/3; });
        fprintf(stderr,"Cenote: %d triangles at full detail, %.1f ms startup\n",tris,
                std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        routes("Cenote",pool.w,pool.cam,pool.step,[&]{pool.advance();},
               [&](double t){pool.view(t);},[&](auto f){pool.each(f);});
#endif
    }
    void setScale(float s) {pipe.setScale(s);}
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void render(double t) {
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
#ifndef REEF_TEST
        if(t-pool.time>1) pool.time=t-pool.step;
#endif
        while(pool.time+pool.step<=t) pool.advance();
        float ahead=float(t-pool.time);
        pool.view(t);
        auto& cam=pool.cam;
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e);
            pool.each([&](Swimmer& s){
                if(k--==0) cam.look(s.p-unit(cross(s.fwd,{0,1,0}))*(s.size*1.36f)+V{0,.09f*s.size,0},s.p);
            });
        }
#endif
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light({.44f,1,.38f},0,shadow.mat);
        frame.user(0,opening,0);
        frame.user(7,{loopTime(t),0,0},0);
        water.drift(frame,t,.66f);frame.upload();
        kit.begin(cam,pipe.H);
        pool.each([&](Swimmer& s){kit.add(s.species,s.instance(ahead));});
        kit.upload();
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
        glBindVertexArray(vao);depth.use();
        if(shadow.beginStatic()) chamber.draw();
        shadow.beginDynamic();leaves.draw();kit.draw(true);
        GPU_MARK("shadows");
        pipe.beginScene();
        glBindVertexArray(vao);
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        prepass.use();chamber.draw();
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        GPU_MARK("depth");
        kit.draw(false);
        GPU_MARK("fish");
        glDepthFunc(GL_EQUAL);
        glBindVertexArray(vao);stone.use();chamber.draw();
        glDepthFunc(GL_LESS);leaves.draw();
        GPU_MARK("stone");
        water.drawBackground(pipe);water.drawParticles(pipe,4300);
        GPU_MARK("water");
        water.drawShafts(pipe,shadow);
        GPU_MARK("light");
        Grade g;
        g.exposure=exposure(1.21f,1.23f,night);g.bloom=.115f;
        g.contrast=1.015f;g.saturation=lerpf(1.16f,1.f,night);
        pipe.present(g,t);
        GPU_MARK("present");
    }
};
} // namespace cenote
using cenote::Scene;
