#pragma once
// Igapó. When the river rises, the crowns of the smaller trees become
// feeding grounds. A falling fruit briefly brings the whole shoal together.
#include "water.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#include <chrono>
#endif

namespace amazon {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.176,.218,.264);
const vec3 HORIZON=vec3(.215,.049,.022), ABOVE=vec3(1.53,.65,.138), BELOW=vec3(.075,.016,.009);
const vec3 GLOW_WIDE=vec3(.84,.43,.109), GLOW_NARROW=vec3(1.5,.79,.21);
const vec3 AMB_UP=vec3(.56,.52,.48), AMB_SIDE=vec3(.47,.438,.41), AMB_DOWN=vec3(.32,.225,.173);
const vec3 SUN_RGB=vec3(3.6,2.81,1.61), WINDOW_RGB=vec3(1.,.86,.55);
const float NIGHT_LEVEL=.093, DEPTH_DIM=.121;
const vec3 NIGHT_TINT=vec3(.60,1.06,2.32);
const float CAUSTIC_SCALE=.37, CAUSTIC_GAIN=1.25;
const vec3 SNOW_BOX=vec3(19.,4.,15.), SNOW_DRIFT=vec3(.026,-.006,.012), SNOW_TINT=vec3(1.35,1.,.52);
const float SNOW_SIZE=.0048;
const float SHAFT_SCALE=.176, SHAFT_RANGE=11.;
const vec3 SHAFT_RGB=vec3(.98,.98,.71);
#define SHAFT_STEPS 8
)glsl";

// The first few metres still transmit blue-green light. Beyond the nearest
// trees, dissolved tannins leave only a dark wine colour in the shadows.
constexpr auto light=R"glsl(
vec3 moon() {return mix(vec3(1.),NIGHT_LEVEL*NIGHT_TINT,NIGHT);}
vec3 haze(vec3 d) {
    float up=max(0.,d.y), glow=max(dot(d,sunDir.xyz),0.);
    vec3 base=mix(BELOW,HORIZON,smoothstep(-.46,.08,d.y));
    base=mix(base,vec3(.023,.077,.164)*up+base*.58,NIGHT);
    return (base+mix(ABOVE,vec3(.17,.58,.9),NIGHT)*up*up*.86+GLOW_WIDE*pow(glow,7.)*.41)*moon();
}
vec3 fog(vec3 c,vec3 p) {
    vec3 v=p-camPos.xyz;
    float t=length(v);
    vec3 T=exp(-SIGMA*t*(.19+.81*smoothstep(1.,7.,t)));
    return c*T+haze(v/t)*(1.-T);
}
vec3 ambientLight(vec3 n,vec3 p) {
    return (AMB_SIDE+n.y*(n.y>0.?AMB_UP-AMB_SIDE:AMB_SIDE-AMB_DOWN))*moon();
}
vec3 sunLight(vec3 p) {
    return SUN_RGB*moon()*exp(SIGMA*p.y)*max(.23,.84+causticAt(p,CAUSTIC_SCALE)*1.38);
}
vec3 envRadiance(vec3 d,vec3 p) {
    return (vec3(.084,.067,.062)+vec3(.51,.54,.59)*smoothstep(-.2,.63,d.y)
           +WINDOW_RGB*smoothstep(.61,.82,d.y))*moon();
}
vec3 extraLight(vec3 p,vec3 n) {
    return moon()*vec3(.15,.23,.34)*max(0.,-n.z)*(1.+NIGHT);
}
vec3 extraSpecular(vec3 p,vec3 n,vec3 v,float r) {return vec3(0);}
)glsl";

constexpr auto surfaceFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 d=viewRay(uv*2.-1.), c=haze(d);
    if(d.y>.045) {
        float t=-camPos.y/d.y;
        vec2 p=camPos.xz+d.xz*t;
        vec3 a=texture(causticTex,p*.24+drift.xy*.33).rgb;
        vec3 b=texture(causticTex,p.yx*.66+drift.zw*.4+.12).rgb;
        vec2 slope=(a.xy+b.yx-1.)*.34;
        float r=length(p-user[7].xz), arrival=user[7].w-r*1.18;
        float crest=(1.-smoothstep(.8,3.1,user[7].w))*sin(arrival*17.)*smoothstep(0.,.12,arrival)*(1.-smoothstep(.1,1.16,arrival));
        slope+=crest*(p-user[7].xz)*.18/max(r,.08);
        float caustic=smoothstep(.25,.84,a.z+b.z*.62);
        float edge=smoothstep(.51,.74,d.y-dot(slope,d.xz));
        float window=texture(causticTex,p*.089+slope*.35).z;
        vec3 gold=mix(vec3(1.25,.55,.135),vec3(.37,.69,1.36),NIGHT);
        vec3 through=mix(gold,vec3(5.,3.2,1.),edge);
        vec3 reflected=(through*(.31+window*1.67+caustic*.74)+abs(crest)*gold*3.4)*moon();
        vec2 coord=uv+slope*vec2(.23,.29)/(1.+.22*t);
        vec3 reflection=texture(sceneTex0,coord).rgb;
        c=mix(c,reflection,.81*smoothstep(.055,.24,d.y))+reflected*exp(-SIGMA*t)*(.17+.6*edge);
    }
    pixel=vec4(c,1.);
}
)glsl";

enum {Discus,Angel,Pacu,Arowana,Cardinal};

inline std::vector<Spec> species() {
    std::vector<Spec> all(5);
    Spec& d=all[Discus];
    d.body={{0,.041f,.003f,.013f},{.056f,.082f,-.101f,.044f},{.14f,.201f,-.214f,.072f},
            {.26f,.288f,-.294f,.091f},{.427f,.319f,-.31f,.095f},{.566f,.264f,-.252f,.08f},
            {.706f,.151f,-.149f,.046f},{.775f,.063f,-.058f,.023f},{.824f,.053f,-.047f,.02f}};
    d.bodyEnd=.824f; d.eyeS=.115f; d.eyeY=.063f; d.eyeR=.047f; d.iris={1,.154f,.027f}; d.pupil=.64f;
    d.dorsal={.17f,.761f,.021f,.108f,.088f,.56f,.17f,1.13f};
    d.anal={.26f,.763f,.016f,.104f,.085f,.42f,.22f,1.13f};
    d.caudal={.254f,.106f,-.61f,.43f};
    d.pectoral={.238f,-.042f,.221f,.061f,.32f,.18f};
    d.pelvic={.224f,0,.194f,.025f,.18f,.93f};
    d.keel=.27f; d.amplitude=.62f; d.stiffness=3.6f;
    Spec& a=all[Angel];
    a.body={{0,.018f,-.017f,.016f},{.082f,.069f,-.092f,.042f},{.155f,.163f,-.162f,.059f},
            {.307f,.281f,-.232f,.073f},{.415f,.245f,-.219f,.068f},{.524f,.177f,-.156f,.052f},
            {.685f,.061f,-.068f,.021f},{.761f,.055f,-.053f,.014f}};
    a.bodyEnd=.761f; a.eyeS=.116f; a.eyeY=.034f; a.eyeR=.044f; a.iris={1,.374f,.043f};
    a.keel=.35f; a.stiffness=3.32f; a.amplitude=.71f;
    a.dorsal={.247f,.658f,.026f,.465f,.072f,.335f,.32f,.88f,.39f};
    a.anal={.314f,.677f,.036f,.408f,.074f,.24f,.36f,1.06f,.44f};
    a.caudal={.368f,.229f,.17f,1.37f};
    a.pectoral={.202f,-.03f,.208f,.05f,.39f,.28f};
    a.pelvic={.206f,0,.515f,.012f,.078f,2.24f};
    Spec& p=all[Pacu];
    p.body={{0,.047f,-.021f,.022f},{.06f,.102f,-.097f,.064f},{.18f,.17f,-.188f,.102f},
            {.354f,.205f,-.212f,.117f},{.54f,.166f,-.164f,.092f},{.707f,.065f,-.064f,.037f},
            {.769f,.046f,-.048f,.023f},{.812f,.055f,-.056f,.017f}};
    p.bodyEnd=.812f; p.eyeS=.117f; p.eyeY=.06f; p.eyeR=.033f; p.iris={1,.388f,.042f}; p.pupil=.69f;
    p.dorsal={.354f,.593f,.039f,.12f,.029f,.28f,.41f,.87f,.48f};
    p.adipose={.677f,.737f,.011f,.045f,.01f,.55f,.37f,1.11f};
    p.anal={.473f,.72f,.033f,.105f,.03f,.36f,.49f,.78f};
    p.pectoral={.221f,-.055f,.166f,.045f,.57f,.31f};
    p.pelvic={.362f,0,.084f,.022f,.17f,.53f};
    p.caudal={.349f,.188f,.412f,1.26f};
    Spec& ar=all[Arowana];
    ar.body={{0,.067f,.033f,.015f},{.016f,.061f,.02f,.028f},{.045f,.056f,-.009f,.041f},
             {.106f,.071f,-.047f,.052f},{.172f,.078f,-.067f,.052f},{.307f,.079f,-.075f,.049f},
             {.519f,.067f,-.062f,.038f},{.721f,.043f,-.038f,.026f},{.856f,.026f,-.024f,.014f},
             {.894f,.031f,-.03f,.012f}};
    ar.nose=.016f; ar.keel=.14f; ar.rings=50;
    ar.bodyEnd=.894f; ar.eyeS=.077f; ar.eyeY=.032f; ar.eyeR=.023f; ar.iris={1,.55f,.145f};
    ar.dorsal={.485f,.886f,.011f,.062f,.043f,.71f,.44f,.83f};
    ar.anal={.393f,.883f,.012f,.073f,.042f,.63f,.25f,.86f};
    ar.pectoral={.158f,-.026f,.25f,.03f,.53f,.13f};
    ar.pelvic={.375f,0,.106f,.012f,.24f,.24f};
    ar.caudal={.154f,.083f,-.29f,.42f}; ar.waves=.88f; ar.stiffness=1.51f; ar.amplitude=1.23f;
    Spec& t=all[Cardinal];
    t.body={{0,.025f,.001f,.017f},{.111f,.072f,-.061f,.043f},{.292f,.101f,-.089f,.061f},
            {.47f,.092f,-.077f,.054f},{.714f,.04f,-.031f,.022f},{.793f,.044f,-.039f,.017f}};
    t.bodyEnd=.793f; t.eyeS=.102f; t.eyeY=.023f; t.eyeR=.039f; t.iris={.5f,.92f,1};
    t.dorsal={.37f,.53f,.022f,.107f,.017f,.26f,.36f,.71f};
    t.anal={.462f,.718f,.038f,.084f,.019f,.24f,.35f,.96f};
    t.pectoral={.21f,-.016f,.113f,.024f,.41f,.42f}; t.caudal={.232f,.199f,.49f,1.14f};
    t.detail=0; t.sides=10; t.rings=18;
    return all;
}

constexpr auto paint=R"glsl(
const vec3 ink=vec3(.018,.016,.026), mint=vec3(.017,1.2,1.36);
float bar(float d,float w) {return 1.-smoothstep(w*.56,w,abs(d));}
float angelBars(float s,float y) {
    return max(max(bar(s-.12+.26*y,.044),bar(s-.297+.085*y,.039)),
               max(bar(s-.49-.285*abs(y),.066),bar(s-.695,.037)));
}
vec3 discusPigment(vec2 p,float seed) {
    float s=p.x,y=p.y;
    float u=s+.009*sin(y*18.+seed*8.)+.027*y*y;
    float bands=bar(fract(u*10.6+.31)-.5,.34);
    float eye=bar(s-.114+y*.18,.035);
    float t=step(.33,seed), f=step(.67,seed);
    vec3 c=mix(vec3(.74,.088,.032),vec3(.36,.057,.026),t);
    c=mix(c,vec3(.96,.23,.032),f);
    c*=1.-.21*bands-.52*eye-.28*bar(s-.758,.034);
    float whorl=y*174.+2.9*sin(18.*s+9.*y+seed*5.)+1.15*sin(s*54.-y*21.)+.39*sin(s*111.+seed*19.);
    float line=smoothstep(.38,.9,sin(whorl)+.16*sin(s*133.+y*31.));
    float zone=smoothstep(.08,.27,abs(y))+.61*(1.-smoothstep(.1,.38,s));
    float density=clamp(zone+.19+.32*t-.55*f,0.,1.);
    vec3 glaze=mix(vec3(.058,.52,.48),vec3(.024,.667,.76),t);
    return mix(c,glaze,line*density*(.76-.23*eye));
}
// Map each point into the exposed part of one scale. Stagger the rows and
// follow the arc of each overlapping edge into the next row.
vec2 scaleFacet(vec2 q,out float fleck) {
    float row=floor(q.y), h=fract(q.y)-.5;
    float u=q.x+.5*mod(row,2.)+.45*h*h*4.;
    fleck=hash12(vec2(floor(u),row));
    return vec2(fract(u),h);
}
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x,y=lp.y,v=d.y;
    if(species==0) {
        k.albedo=discusPigment(vec2(s,y),seed);
        k.silver=.064; k.irid=.36; k.scale=.018;
    } else if(species==1) {
        float mask=angelBars(s,y);
        vec3 silver=mix(vec3(.97,.72,.44),vec3(.54,.63,.67),smoothstep(-.64,.25,v));
        silver=mix(silver,vec3(.96,.39,.045),smoothstep(.31,.9,v)*smoothstep(.51,.14,s));
        float speck=hash12(floor(vec2(s,y)*59.));
        float fleck=bar(length(fract(vec2(s,y)*59.)-.5),.45);
        silver*=1.-.43*step(.91,speck)*smoothstep(.24,.5,s)*fleck;
        k.albedo=mix(silver,ink,mask); k.silver=.53*(1.-mask); k.irid=.38; k.scale=.021;
    } else if(species==2) {
        float back=smoothstep(.03,.72,v);
        float belly=(1.-smoothstep(-.58,.08,v-.23*sin(7.5*s)))*(1.-smoothstep(.39,.66,s));
        float flake;
        vec2 q=scaleFacet(vec2(s*49.,(y-.015*sin(s*5.))*55.),flake);
        float scales=smoothstep(.18,.26,s);
        float edge=smoothstep(.76,.99,q.x);
        float shine=(.37+.82*flake+.5*edge)*(.85+.15*cos(6.*q.y));
        float dots=step(.949,flake)*bar(length(q-vec2(.52,0.)),.48);
        vec3 c=mix(vec3(.39,.44,.48),vec3(.034,.055,.037),back);
        c=mix(c,vec3(1.39,.073,.009)*(.71+.29*smoothstep(-1.,-.43,v)),belly);
        k.albedo=c*mix(1.,shine*(1.-.73*dots),scales*(1.-.52*belly));
        k.silver=(.052+.37*(1.-back)*(1.-belly))*mix(1.,shine,scales);
        k.rough=.39; k.scale=.017;
#if QUALITY>2
        crease+=vec2(.10-.32*edge,.38*q.y)*scales;
#endif
    } else if(species==3) {
        float flake;
        vec2 q=scaleFacet(vec2(s*24.,(v+.052*sin(7.*s))*2.72+.5),flake);
        float scales=smoothstep(.152,.19,s)*(1.-smoothstep(.78,.894,s));
        float rim=smoothstep(.73,.97,q.x), valley=1.-smoothstep(.01,.16,q.x);
        float flash=pow(max(0.,1.-abs(q.y+.36*q.x-.2)*2.),3.)*(.38+flake);
        vec3 c=mix(vec3(.94,.56,.31),vec3(.21,.41,.41),smoothstep(-.93,.46,v));
        c=mix(c,vec3(.048,.093,.076),smoothstep(.33,.94,v));
        vec3 plate=c*(.39+.7*flake+.31*q.x)+vec3(.48,.57,.65)*flash;
        plate=mix(plate,vec3(1.43,.565,.226),rim*.92)*(1.-.74*valley);
        k.albedo=mix(c,plate,scales);
        k.albedo+=vec3(.21,.146,.071)*lateralLine(d,.01,.085);
        k.silver=mix(.18,.09+(.32+.25*flake+.29*flash)*(1.-max(valley,rim)),scales)*(1.-.66*smoothstep(.38,.99,v));
        k.irid=.37; k.scale=.037; k.rough=.28;
#if QUALITY>2
        crease+=vec2(.08-.34*rim+.11*valley,.36*q.y)*scales;
        k.scale=0.;
#endif
        if(vMat==12) {k.albedo=vec3(.82,.41,.13); k.silver=.16; return;}
    } else {
        float line=bar(v-.18-.052*sin(s*6.),.442);
        k.albedo=mix(vec3(1.07,.003,.009),vec3(.014,.044,.08),smoothstep(-.18,.16,v));
        k.albedo=mix(k.albedo,vec3(.012,.54,1.),line);
        k.emit=(vec3(.002,1.07,2.42)*line+vec3(.44,.002,.003)*smoothstep(.0,-.4,v))*mix(1.,.27,NIGHT);
        k.silver=.12;
    }
#if QUALITY>2
    // Use the same rows for the relief as for the paint on each scale.
    if(species<2) {
        float fleck;
        vec2 q=scaleFacet(vec2(s,y-.015*sin(s*5.))/k.scale,fleck);
        float flank=smoothstep(.20,.26,s)*(1.-smoothstep(.74,1.,abs(v)))*(1.-smoothstep(.004,.009,fwidth(s)));
        float rim=smoothstep(.73,.99,q.x);
        crease+=vec2(.07-.26*rim,.29*q.y)*flank;
        k.albedo*=1.+(.2*(fleck-.5)-.16*rim)*flank;
    }
    k.scale=0.;
#endif
    float g=species==3?.159:species==4?.18:.211;
    float seam=gill(d,g,.011), cover=operculum(d,g);
    float lip=species==3?mouthLine(lp,d,.097,.055,-.021,.0055):mouthLine(lp,d,.071,.014,-.018,.0075);
    k.albedo*=1.04+.12*cover+.34*gill(d,g-.012,.009);
    k.albedo*=1.-.81*seam;
    k.albedo*=1.-.94*lip;
    k.silver*=(1.-.93*lip)*(1.-.84*seam);
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float u=d.x,v=d.y,s=.36-lp.x;
    float rib=.5+.5*cos(6.283*(u*(fin==4?15.:species==3?37.:21.)+.11*sin(4.*v+7.*u)));
    k.albedo=vec3(.61,.63,.56);
    k.trans=.42; k.alpha=.98;
    if(species==0) {
        k.albedo=discusPigment(vec2(s,lp.y),seed);
        k.albedo=mix(k.albedo,vec3(.126,.021,.034),bar(v-.88,.105)*.63);
        if(fin==4) {
            k.albedo=mix(vec3(.38,.17,.082),vec3(.62,.59,.414),v);
            k.alpha=.45+.29*rib+.11*bar(v-.92,.048);
        }
        if(fin==6) k.albedo=mint;
    } else if(species==1) {
        k.albedo=mix(vec3(.69,.65,.51),ink,angelBars(s,lp.y)*.84);
        if(fin==6) k.albedo=vec3(.87,.91,.94);
        if(fin==4) k.alpha=.6+.1*rib;
    } else if(species==2) {
        k.albedo=mix(vec3(.238,.036,.012),vec3(.03,.03,.026),fin==3?.28:smoothstep(.0,.56,v));
        k.trans=.17;
    } else if(species==3) {
        k.albedo=mix(vec3(.114,.206,.177),vec3(.85,.284,.118),v*v);
        k.albedo*=.68+.61*rib;
    }
    k.albedo*=.88+.23*rib;
    if(fin==5 || species==4) k.alpha=.42+.23*rib;
}
void eyePaint(inout Skin k,float r) {
    k.albedo*=species==0?vec3(2.6,.36,.28):vec3(1.28);
    k.emit=vec3(.74,.86,1.)*bar(r-.165,.063)*bar(vData.y-.28,.051)*mix(1.,.14,NIGHT);
}
)glsl";

constexpr auto forestVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam;
out vec3 p,n,albedo,h;
out vec2 st;
out vec3 transmission;
flat out int mat;
void main() {
    p=aPos; n=aNormal; mat=int(aColor.w+.5);
    st=aParam.xy;
    if(mat==3) {
        float w=TIME*1.41+p.x*3.+p.z;
        p.xz+=vec2(.027,.016)*sin(w)*st.y*st.y;
        n.z+=.125*cos(w)*st.y;
    } else if(mat==4) {
        float w=user[8].w*2.6;
        mat2 m=mat2(cos(w),sin(w),-sin(w),cos(w));
        p.xy=m*p.xy; n.xy=m*n.xy;
        p+=user[8].xyz;
    }
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    albedo=aColor.rgb;
    if(mat==1) st=vec2(aParam.z*max(.34,aParam.x)+aParam.w,aParam.y*1.53);
    vec3 v=p-camPos.xyz;
    float t=length(v);
    transmission=exp(-SIGMA*t*(.19+.81*smoothstep(1.,7.,t)));
    h=haze(v/t)*(1.-transmission);
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto forestFS=R"glsl(
#ifdef SHADOW_PASS
void main() {}
#else
in vec3 p,n,albedo,h,transmission;
in vec2 st;
flat in int mat;
out vec4 pixel;
void main() {
    vec3 N=normalize(n);
    if(dot(camPos.xyz-p,N)<0.) N=-N;
    vec3 col=albedo;
    if(mat<=1) {
        vec4 g=texture(detailTex,mat==0?p.xz*.84:st);
        col*=.55+.82*g.g+.37*g.b;
        if(mat==1) {
            float grit=texture(detailTex,st*vec2(3.7,5.1)).g;
            col*=(.22+1.8*g.r)*(.13+1.84*grit);
            N=normalize(N+vec3(N.z,.07,-N.x)*(1.55*(g.a-.5)+.42*(g.g-.5)));
            col=mix(col,vec3(.125,.153,.022)*g.g,smoothstep(.61,.78,g.b+.13*N.y));
        }
    } else {
        float mid=1.-smoothstep(.0,.074,abs(st.x));
        float vein=smoothstep(.71,.97,cos(st.y*63.-abs(st.x)*5.));
        col*=.75+.32*st.y+.23*vein+.6*mid;
    }
    vec3 l=(lightMat*vec4(p,1.)).xyz*.5+.5;
    float nl=dot(sunDir.xyz,N);
    float vis=texture(shadowTex,l-vec3(0.,0.,.0015));
    vec2 q=(p.xz-sunDir.xz/sunDir.y*p.y)*.29;
    float c=texture(causticTex,q+drift.xy).z;
    float diffuse=max(nl,0.)+(mat>=2?.48:0.)*max(-nl,0.);
    vec3 direct=SUN_RGB*(.28+1.48*c)*exp(SIGMA*p.y);
    vec3 shade=(AMB_SIDE+vec3(.12,.16,.18)*N.y)*.44;
    if(mat==1) {
        float rim=pow(1.-max(dot(N,normalize(camPos.xyz-p)),0.),3.);
        shade+=vec3(.18,.157,.13)+vec3(1.,.67,.3)*(rim+.065)*(.3+2.4*c);
    }
    pixel=vec4(col*(shade+direct*diffuse*vis)*moon()*transmission+h,1.);
}
#endif
)glsl";

constexpr auto barkFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec4 g=texture(noiseTex,vec3(uv,.17)), b=texture(noiseTex,vec3(uv*4.,.31));
    float x=uv.x+.039*g.r+.013*b.g;
    vec3 r=texture(noiseTex,vec3(x*6.,uv.y,.55)).rgb;
    float furrow=smoothstep(.25,.71,.69*r.r+.31*r.g);
    float slope=clamp(.5+2.9*dFdx(furrow),0.,1.);
    pixel=vec4(furrow,.55*b.g+.24*b.r+.21*b.a,.56*g.g+.44*b.b,slope);
}
)glsl";

inline float bed(float x,float z) {
    return -2.72f+.11f*sinf(x*1.57f+z)+.066f*cosf(z*2.41f-x*.6f)
           +.032f*sinf(z*5.1f+x*4.1f)+.16f*ease((z-2)*.41f);
}

struct Forest:PropMesh {
    World& world;
    Random rnd{89127};
    explicit Forest(World& w):world(w) {}
    const V wood{.156f,.064f,.023f};
    void leaf(V base,V dir,V color,bool live) {
        V axis=unit(cross(dir,{0,1,0}));
        if(live) axis=rotate(axis,unit(dir),rnd(-1.15f,1.15f));
        V normal=unit(cross(axis,dir));
        float width=length(dir)*rnd(.152f,.276f);
        const int rows=live?6:4;
        for(int i=0;i<=rows;++i) for(int j=-1;j<=1;++j) {
            cell(i,j+1,rows,2);
            float t=float(i)/rows, h=width*sinf(pi*t)*(.96f+.28f*cosf(pi*t));
            V p=base+dir*t+axis*(j*h)+normal*(h*(.42f*j*j+.44f));
            if(!live) p.y=bed(p.x,p.z)+.014f+h*(.31f*j*j+.34f);
            add(p,normal-axis*(.6f*j),color,live?3:2,float(j),t);
        }
    }
    // Small branches, trailing vines and their sprays of leaves. Enclose a
    // whole spray with its stem, including the arc swept by the leaf tips.
    void bough(V a,V c,V b,float r,float tip,int foliage=0) {
        float len=length(b-a), seed=rnd();
        V color=wood*rnd(.51f,1.29f);
        int count=r>.08f?11:6;
        tube(a,c,b,[&](float t){return lerpf(r,tip,t);},count,r>.08f?12:6,color,1,
             r*4,tip*4,seed);
        auto point=[&](float t){return mix(mix(a,c,t),mix(c,b,t),t);};
        V last=a;
        for(int i=1;i<=3;++i) {
            float t=i/3.f;
            float pad=.043f+length(a+b-c*2)*.032f;
            world.capsule(last,point(t),lerpf(r,tip,t-1/3.f)+pad,lerpf(r,tip,t)+pad);
            last=point(t);
        }
        if(!foliage) return;
        float yaw=rnd(0,tau);
        float size=std::min(.251f,len*.32f);
        for(int i=0;i<foliage;++i) {
            float t=.15f+.83f*(i+.5f)/foliage;
            V dir=ring(yaw+2.58f*i)+V{0,rnd(-.68f,.46f),0};
            V col=mix({.059f,.158f,.017f},{.493f,.588f,.069f},rnd());
            leaf(point(t),dir*(size*rnd(.52f,1.16f)),col,true);
        }
        world.capsule(point(.18f),point(.93f),size*1.42f+.09f,size*1.42f+.09f);
    }
    void vine(V p,float drop) {
        float phase=rnd(0,tau);
        int n=4+int(drop*2);
        V last=p;
        for(int i=1;i<=n;++i) {
            float t=i/float(n);
            V d=ring(phase+t*6.91f);
            V q=p+d*(t*.185f)-V{0,t*drop,0};
            float r=.017f-.01f*t;
            bough(last,mix(last,q,.5f)+d*.025f,q,r,r-.002f,i==n?3:0);
            if(i==n-1) bough(last,last+d*.18f,q+d*.22f,.009f,.003f,5);
            last=q;
        }
    }
    // Flared roots are thin folded walls. The crest curves out of the trunk
    // and levels off just before it reaches the litter.
    void buttress(V foot,V axis,float r,float span,float height,bool close) {
        V side=cross(axis,{0,1,0});
        float bend=rnd(-.21f,.21f), width=.46f*r, hue=rnd(.69f,1.17f);
        auto along=[&](float t){return foot+axis*(r*.5f+t*span)+side*(bend*sinf(t*4));};
        auto top=[&](float t){return height*(1-t)*(1-t)+.18f*sinf(t*pi);};
        int rows=close?14:6,cols=close?8:4;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=i/float(rows), u=2.f*j/cols-1, v=1-fabsf(u);
            V p=along(t)+side*(width*(1-.89f*t)*(u*.45f+.55f*sinf(pi*.5f*u)));
            p.y=bed(p.x,p.z)-.083f+(top(t)+.104f)*sqrtf(v);
            V n=side*u+V{0,.22f*v*v,0}+axis*(v*.21f);
            add(p,n,wood*(hue*(.35f+.65f*v)),1,r*3,p.y*.28f,t,hue);
        }
        V end=along(1);
        float w=width+fabsf(bend)+.051f;
        V lo={std::min(foot.x,end.x)-w,-3.1f,std::min(foot.z,end.z)-w};
        V hi={std::max(foot.x,end.x)+w,-2.31f+height,std::max(foot.z,end.z)+w};
        world.shape(lo,hi,[&](V p){
            float x=dot(p-foot,axis)-r*.5f,t=sat(x/span);
            V d=p-along(t);
            return std::max(length({d.x,0,d.z})-width*(1-.87f*t)-.044f,p.y+2.45f-top(t));
        });
    }
    void tree(V foot,float r,bool close) {
        float yaw=rnd(0,tau);
        V lean=ring(yaw)*rnd(.085f,.43f);
        int rows=close?17:6, cols=close?48:13;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=i/float(rows), u=j/float(cols), a=tau*u;
            float flute=cosf(8*a+t*2+yaw)+.65f*sinf(13*a-t*3);
            float w=r*(1+.38f*(1-t)*(1-t)+.077f*flute);
            V p=foot+lean*t+ring(a)*w; p.y=-3.12f+3.12f*t;
            V n=ring(a+.19f*sinf(8*a+t*2+yaw))+V{0,.15f*(1-t),0};
            add(p,n,wood*((.46f+.62f*t)*(1+.24f*flute)),1,ceilf(4*r),t*.83f,u,yaw);
        }
        world.capsule(foot-V{0,3.12f,0},foot+lean,r*1.53f+.04f,r*1.13f+.04f);
        int roots=close?8:5;
        for(int j=0;j<roots;++j) {
            V d=ring(yaw+j*tau/roots+rnd(-.14f,.14f));
            buttress(foot,d,r,rnd(2.03f,3.84f)*r,rnd(2.57f,4.84f)*r,close);
            if(!close || j%2) continue;
            V a=foot+d*r,b=a+d*(r*2.7f);
            a.y=bed(a.x,a.z)+.32f; b.y=bed(b.x,b.z);
            bough(a,mix(a,b,.7f)+ring(yaw)*.26f,b,r*.25f,.014f);
            bough(b,b+V{0,.37f,0},b+d*.35f+V{0,.55f,0},.027f,.004f,9);
        }
        if(!close) return;
        for(int j=0;j<4;++j) {
            V d=ring(yaw+1.56f*j);
            V a=foot+lean+d*(r*.77f)-V{0,rnd(.26f,.81f),0};
            V b=a+d*rnd(.48f,1.12f)+V{0,rnd(-.33f,.41f),0};
            bough(a,mix(a,b,.54f)-V{0,.17f,0},b,.076f,.011f,9);
            bough(b,b+d*.35f,b+d*.46f-V{0,.32f,0},.022f,.005f,9);
            vine(foot+lean+d*(r+.28f),rnd(.61f,1.82f));
        }
    }
    void build(float half) {
        // Leave room between the root fans for a full turn on narrow screens.
        float rim=std::max(2.22f,half);
        // Foreground sprigs and a fallen limb across the channel.
        for(float sign:{-1.f,1.f}) {
            float x=sign*(half*1.06f+.13f);
            V p={x,bed(x,-.52f),-.52f};
            for(int j=0;j<5;++j) {
                V q=p+V{-sign*rnd(.27f,1.02f),rnd(.51f,1.31f),rnd(-.23f,.44f)};
                V knee=mix(p,q,.43f)+V{0,.24f,.02f};
                bough(p,knee,q,.033f,.006f,13);
                bough(mix(p,q,.5f)+V{0,.115f,0},knee,q+ring(j)*.41f,.015f,.004f,7);
            }
        }
        tree({-rim,0,.48f},.49f,true);
        tree({rim*1.14f,0,1.21f},.57f,true);
        if(half>3.52f) {
            tree({-half*.52f,0,2.83f},.45f,true);
            tree({half*.59f,0,2.56f},.46f,true);
        }
        V trunk={rim*1.12f,-2.41f,1.46f}, end={-1.44f,-1.82f,3.51f};
        bough(trunk,{.37f,-2.12f,2.05f},end,.233f,.084f);
        bough(end,{-1.83f,-1.45f,3.56f},{-2.41f,-1.13f,3.86f},.102f,.011f,8);
        for(int j=0;j<6;++j) {
            float t=j/7.f;
            V a=mix(mix(trunk,{.37f,-2.12f,2.05f},t),mix({.37f,-2.12f,2.05f},end,t),t);
            V b=a+ring(j)*.61f+V{0,rnd(.31f,.88f),0};
            bough(a,mix(a,b,.51f)+V{.15f,.18f,.03f},b,.06f,.007f,j%2?9:0);
        }
        for(float sign:{-1.f,1.f}) {
            V a={sign*rim*1.15f,-.3f,4.76f};
            V b={sign*.31f,-.11f,3.86f};
            bough(a,{sign*1.86f,-1.51f,4.7f},b,.214f,.041f,12);
            for(int i=0;i<13;++i) {
                V p={sign*rnd(.72f,rim*1.39f),0,rnd(3.48f,5.02f)};
                vine(p,rnd(.55f,2.02f));
            }
        }
        for(int i=0;i<8;++i) {
            float x=(i%2?1.f:-1.f)*rim*rnd(.39f,1.18f);
            vine({x,.019f,rnd(.92f,3.26f)},rnd(.58f,1.39f));
        }
        // Sinuous aerial roots, following the lit side of each framing tree.
        for(float side:{-1.f,1.f}) {
            V p=side<0?V{-rim,0,.48f}:V{rim*1.14f,0,1.21f};
            for(int j=0;j<3;++j) {
                V a=p+V{-side*(.38f+.074f*j),.06f,-.43f+j*.09f};
                V b=a+V{-side*(.13f+.12f*j),-1.26f-.22f*j,-.11f};
                V c=b+V{-side*(.33f+.18f*j),-1.52f+.22f*j,.03f};
                bough(a,mix(a,b,.5f)+V{-.34f*side,.02f,-.19f},b,.046f,.027f);
                bough(b,b+V{side*.19f,-.81f,-.13f},c,.027f,.014f);
                if(j==0) vine(a+V{0,0,-.13f},1.36f);
            }
        }
        // Litter strokes follow the contour under each vertex. The raised
        // floor in the distance grid includes the curls of the dry blades.
        for(int i=0;i<int(730+half*202);++i) {
            float x=rnd(-half*1.44f,half*1.44f),z=rnd(-1.73f,4.39f);
            V p={x,bed(x,z),z};
            V color=mix({.122f,.026f,.009f},{.82f,.333f,.036f},rnd());
            leaf(p,ring(rnd(0,tau))*rnd(.114f,.425f),color*rnd(.54f,1.19f),false);
        }
        for(int i=-6;i<=6;++i) {
            float x=i*2.31f+rnd(-.54f,.54f)+1.23f;
            tree({x,0,rnd(4.21f,6.76f)},rnd(.224f,.61f),false);
        }
        for(int i=-14;i<=14;++i)
            tree({i*1.94f+rnd(-.63f,.63f),0,rnd(7.28f,14.62f)},rnd(.17f,.64f),false);
        const int rows=67,cols=133;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float z=-8+33.f*i/rows;
            float x=(2.f*j/cols-1)*(half+6+1.53f*std::max(0.f,z));
            V n={bed(x-.02f,z)-bed(x+.02f,z),.04f,bed(x,z-.02f)-bed(x,z+.02f)};
            add({x,bed(x,z),z},n,V{.109f,.053f,.026f}*rnd(.58f,1.25f),0);
        }
    }
};

struct Channel {
    Camera cam;
    World world;
    std::vector<Swimmer> fish;
    Shoal shoal;
    std::vector<V> before;
    std::vector<float> home;
    struct Course {
        std::array<V,64> trail{};
        int first=0,count=0;
        V anchor{};
        float time=0,escape=0;
        V last() const {return trail[(first+63)%64];}
        void remember(V p) {
            trail[first]=p;
            first=(first+1)%64;
            count=std::min(count+1,64);
        }
    };
    std::vector<Course> course;
    Random rnd{38073};
    float half=0,distance=0;
    static constexpr float step=1.f/50;
    double now=0,fall=15,surface=34;
    V origin{-.46f,0,1.22f},fruit{};
    float age=-15;
    bool eaten=false;
    void layout(float aspect) {
        cam.aspect=aspect; cam.fovy=fitFov(46.f,aspect); cam.far=42;
        distance=std::max(3.31f,1.41f/tanf(cam.fovy*.5f));
        half=cam.halfWidth(distance+.08f);
        float w=half+1.71f;
        V lo={-w,-3.1f,-1.82f},hi={w,.28f,4.18f};
        world.init(lo,hi,.081f,.93f);
        world.floor([](float x,float z){return bed(x,z)+.106f;});
        // Surface clearance depends on the fish's height and pitch. Handle
        // it separately so the arowana can skim the underside of the film.
        world.shape(lo,hi,[&](V p){
            return std::min({p.z+1.31f,3.52f-p.z,half+.74f-fabsf(p.x)});
        });
    }
    void view(double t) {
        V eye={float(.27*sin(.083*t)),float(-1.451+.042*sin(.12*t)),float(-distance+.112*sin(.079*t))};
        cam.look(eye,{float(.081*cos(.06*t)),float(-1.31+.057*cos(.094*t)),.29f});
#ifdef REEF_TEST
        if(const char* k=getenv("FISHCAM")) {
            int i=std::max(0,atoi(k));
            const Swimmer& s=i<int(fish.size())?fish[i]:shoal.fish[0];
            V side=unit(cross(s.fwd,{0,1,0}));
            if(side.z<0) side=neg(side);
            cam.look(s.p-side*(s.size*(s.species==Angel?1.78f:1.31f))+V{0,.08f*s.size,0},s.p);
        }
#endif
    }
    float room(const Swimmer& s) const {
        return s.size*(s.species==Arowana?.439f:s.species==Angel?.678f:.562f)+.029f;
    }
    float limit(const Swimmer& s) const {
        return s.size*(s.species==Angel?.707f:s.species==Discus?.396f:s.species==Pacu?.293f:
                       s.species==Arowana?.092f:.19f)+.011f;
    }
    void populate() {
        int count=std::clamp(int(4+half*2.04f),6,19);
        for(int i=0;i<count+3;++i) {
            Swimmer s;
            int k=s.species=i==0?Arowana:i<=2?Pacu:i%3==2?Angel:Discus;
            float u=i<3?0:((i-2.5f)/count*2-1);
            float x=u*half*.85f;
            home.push_back(x);
            s.size=std::clamp(.66f+.18f*half,.84f,1.f)*(k==Discus?.691f:k==Angel?.551f:k==Pacu?.813f:1.44f)*rnd(.88f,1.11f);
            s.seed=rnd();
            if(k==Discus) s.seed=(i/2%3+s.seed)/3;
            s.phase=rnd(0,tau); s.finPhase=rnd(0,tau);
            s.gait={.72f,.47f,.43f,.91f,.16f,0,.168f,.59f};
            s.girth=k==Arowana?.154f:k==Angel?.51f:.36f;
            s.cruise=rnd(.88f,1.12f)*(k==Arowana?.509f:k==Pacu?.305f:.199f);
            s.maxTurn=k==Arowana?1.32f:k==Pacu?1.78f:1.53f;
            s.maxPitch=k==Arowana?.243f:k==Pacu?.53f:.345f;
            s.accel=k==Pacu?1.24f:.58f;
            float y=k==Arowana?-.42f:k==Pacu?-1.87f:i%2?-1.14f:-1.66f;
            V key={k==Arowana?1.3f:k==Pacu?(i==1?-1.29f:1.23f):x,y,
                   k==Arowana?.49f:k==Pacu?.66f:i%4<2?-.46f:1.49f};
            float best=-1.e6f;
            for(int j=0;j<225;++j) {
                V p=key+rnd.inBox({-1,-.51f,-1},{1,.51f,1})*(j<96?.58f:1.8f);
                if(half<1.9f && j>110) p=rnd.inBox({-.82f,-1.77f,-.76f},{.82f,-.49f,1.46f});
                p.y=std::min(p.y,-limit(s)-.09f);
                float gap=world.at(p)-room(s);
                for(auto& a:fish) gap=std::min(gap,length(a.p-p)-(s.size+a.size)*.496f);
                float score=std::min(.125f,gap)-.075f*length(key-p)+std::min(0.f,gap)*6
                            +25*std::min(0.f,world.at(p)-room(s)-.115f);
                if(score>best) {best=score;s.p=p;}
            }
            s.fwd=ring((s.p.x>0?pi:0)+rnd(-.21f,.21f));
            s.v=s.fwd*s.cruise; s.goalTime=-1;
            fish.push_back(s);
        }
        shoal.speed=.349f; shoal.space=1.21f; shoal.part=2.1f; shoal.align=1.45f;
        int n=std::min(86,int(30+half*6));
        for(int i=0;i<n;++i) {
            Swimmer s;
            s.species=Cardinal; s.size=rnd(.147f,.207f); s.seed=rnd();
            s.girth=.32f; s.maxTurn=3.97f; s.accel=1.96f; s.maxPitch=.75f;
            s.gait.coast=.58f; s.phase=rnd(0,tau);
            for(int j=0;j<150;++j) {
                s.p=rnd.inBox({-half*.65f,-1.54f,.06f},{half*.21f,-.73f,1.28f});
                float gap=world.at(s.p)-room(s);
                for(auto& a:fish) gap=std::min(gap,length(s.p-a.p)-a.size*.61f);
                for(auto& a:shoal.fish) gap=std::min(gap,length(s.p-a.p)-.184f);
                if(gap>0) break;
            }
            s.fwd=ring(rnd(-.24f,.24f)); s.v=s.fwd*shoal.speed;
            shoal.fish.push_back(s);
        }
        before.resize(n);
        course.resize(fish.size()+n);
    }
    void crossing(Swimmer& s,float x) {
        float sign=s.p.x>x?-1.f:1.f;
        float reach=std::min(half*.64f,s.species==Pacu?2.42f:1.28f);
        float best=-1.e6f;
        for(int j=0;j<28;++j) {
            V p={x+sign*reach*rnd(.23f,1.16f),rnd(-2.f,-.74f),rnd(-.58f,2.36f)};
            p.x=std::clamp(p.x,-half*.89f,half*.89f);
            if(s.species==Arowana) p={sign*rnd(.51f,.82f)*std::min(half,3.6f),rnd(-.71f,-.45f),rnd(.27f,1.07f)};
            float gap=world.at(p)-room(s), dist=length(p-s.p);
            float score=std::min(.12f,gap)+.093f*dist-.134f*fabsf(p.z-s.p.z)+rnd(0,.21f);
            if(s.species!=Arowana) for(auto& a:fish) if(&a!=&s) {
                V d=p-a.goal;
                score-=.42f*std::max(0.f,1.f-length({d.x,d.y,.4f*d.z}));
            }
            if(score>best) {s.goal=p;best=score;}
        }
        s.goalTime=now+rnd(9,19);
    }
    // Remember the way into a root fork. If there isn't room to turn,
    // back out the way we came in, sculling until the head comes round.
    V guide(Swimmer& s,V wish,size_t i) {
        auto& c=course[i];
        if(length(s.p-c.anchor)>s.size*.31f) {c.anchor=s.p; c.time=0;}
        c.time+=step;
        if(c.time>3.8f && c.count && c.escape<=0) {
            c.escape=s.size*1.22f; c.time=0;
            if(s.species!=Cardinal) s.goalTime=now;
        }
        if(c.escape>0 && c.count) return unit(c.last()-s.p)*(.21f+.37f*s.size);
        return wish;
    }
    void pass(Swimmer& s,V was,size_t i) {
        auto& c=course[i];
        if(c.escape>0 && c.count) {
            V d=c.last()-was;
            float delta=std::min(length(d),step*(.21f+.37f*s.size));
            s.p=was+unit(d)*delta;
            c.escape-=delta;
            if(length(d)<=delta+.0001f) {
                c.first=(c.first+63)%64;
                if(!--c.count) c.escape=0;
            }
            return;
        }
        if(!c.count || length(was-c.last())>.078f*s.size) c.remember(was);
        s.p.y=std::min(s.p.y,-limit(s)-s.size*fabsf(s.fwd.y)*.41f);
        V n;
        float gap=world.at(s.p,&n)-room(s);
        if(gap<0) {
            s.p=s.p-n*gap;
            if(world.at(s.p)<room(s)-.002f) s.p=was;
        }
    }
    void advance() {
        now+=step;
        if(now>fall+13.2) {
            fall=now+rnd(24,57); eaten=false;
            origin={rnd(-.84f,.84f),0,rnd(.61f,1.41f)};
        }
        age=float(now-fall);
        float f=std::max(age,0.f);
        fruit=origin+V{.119f*sinf(f*1.9f),-.245f*f-.156f*(1-expf(-6*f)),.096f*sinf(f)};
        bool rush=age>.19f && age<9.24f && !eaten;
        if(now>surface+2.6) surface=now+rnd(28,59);
        for(size_t i=0;i<fish.size();++i) {
            auto& s=fish[i];
            bool silver=s.species==Arowana,feed=rush && s.species==Pacu;
            if(now>=s.goalTime || length(s.p-s.goal)<s.size*.36f) crossing(s,home[i]);
            V to=s.goal-s.p;
            float cruise=s.cruise*(.81f+.19f*cosf(.75f*now+tau*s.seed));
            V wish=unit(to)*cruise;
            if(feed) {
                V target=fruit-V{0,.13f,0};
                float d=length(target-s.p);
                wish=unit(target-s.p)*std::clamp(d*1.31f,.27f,.90f);
                if(length(fruit-s.p-s.fwd*(.356f*s.size))<.144f) eaten=true;
            }
            for(auto& other:fish) if(&other!=&s) {
                wish=wish+giveWay(s,other,.61f);
                // Separate silhouettes too, but let fish cross in different layers.
                V d=s.p-other.p;
                if(!feed && !silver) {
                    d.z*=.26f;
                    float w=.67f*(s.size+other.size);
                    wish=wish+unit(d)*(.24f*sat(1-length(d)/w));
                }
            }
            if(silver) {
                float when=float(now-surface);
                float rise=step01(-5.61f,-1.73f,when)*step01(2.18f,.39f,when);
                wish.z+=(.66f-s.p.z)*(.29f+.56f*rise);
                wish.y=(lerpf(s.goal.y,-.126f,rise)-s.p.y)*1.74f;
                if(rise>.1f) wish.x+=std::copysign(.18f*rise,s.goal.x-s.p.x);
            } else {
                float ceiling=-limit(s)-.13f;
                wish.y+=std::min(0.f,ceiling-s.p.y)*2.14f;
            }
            float top=feed?.94f:s.cruise*1.31f;
            if(length(wish)>top) wish=unit(wish)*top;
            V was=s.p;
            s.steer(guide(s,world.guide(s,wish,step),i),step); s.move(step); s.animate(step);
            pass(s,was,i);
        }
        for(size_t i=0;i<before.size();++i) before[i]=shoal.fish[i].p;
        shoal.step(world,step,[&](Swimmer& s,size_t i) {
            float x=half*.44f*sinf(.182f*now)+.65f*cosf(.383f*now);
            float h=-1.39f+.51f*sinf(.302f*now+.71f);
            V centre={x,h,.73f+.72f*cosf(.282f*now)};
            if(half>3.9f) centre.x+=half*(i%2?.39f:-.39f);
            V wish=mul(centre-s.p,{.27f,.64f,.44f});
            if(rush) {
                V d=fruit-s.p;
                if(length(d)>.71f) s.startle(.42f);
                wish=d*std::min(1.58f,1.15f/std::max(.1f,length(d)));
            }
            for(auto& a:fish) wish=wish+giveWay(s,a,.664f)*1.86f;
            wish.x+=std::clamp(s.p.x,-half*.64f,half*.64f)*1.16f-s.p.x*1.16f;
            wish.y-=std::max(0.f,s.p.y+.21f)*4;
            return guide(s,wish,i+fish.size());
        });
        for(size_t i=0;i<before.size();++i) pass(shoal.fish[i],before[i],i+fish.size());
    }
    template<class F> void each(F f) const {
        for(auto& s:fish) f(s);
        for(auto& s:shoal.fish) f(s);
    }
};

// The two chin filaments extend beyond the nose of the standard loft.
// Draw them with the same vertex shader, phase and bend as their parent.
struct Barbels {
    GLuint vao=0,buffer=0;
    Batch mesh{};
    void init() {
        FishBuilder b;
        for(float side:{-1.f,1.f})
            b.rod({.343f,.033f,side*.014f},{.387f,.043f,side*.021f},
                  {.426f,.071f,side*.034f},.0047f,.00086f,Tooth,10,6);
        mesh={0,int(b.indices.size())};
        vao=b.upload();
        glGenBuffers(1,&buffer);
        glBindBuffer(GL_ARRAY_BUFFER,buffer);
        for(int i=0;i<FishInstance::slots;++i) {
            attrib(4+i,4,sizeof(FishInstance),i*16);
            glVertexAttribDivisor(4+i,1);
        }
    }
    void draw(FishKit& kit,FishInstance fish) const {
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glBufferData(GL_ARRAY_BUFFER,sizeof fish,&fish,GL_STREAM_DRAW);
        kit.use(Arowana,false);
        mesh.draw();
    }
};

class Scene {
    Channel river;
    Pipeline pipe;
    FrameUniforms frame;
    Water water;
    Mirror mirror;
    ShadowMap shadow;
    Shader props,silhouette;
    FishKit kit;
    Barbels barbels;
    GLuint vao=0;
    Batch forest{},seed{};
    float night=0,target=0;
    double previous=0;
public:
    Scene(int w,int h) {
#ifdef REEF_TEST
        auto start=std::chrono::steady_clock::now();
#endif
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(1024);
        mirror.init(pipe.W/2,pipe.H/2);
        water.sunAir=unit({-.42f,.57f,.78f});
        river.layout(float(w)/h);
        // Wide screens are viewed from further back. Clear the water to match,
        // or the forest would be lost in the haze.
        std::string blackwater(palette);
        const std::string sigma="SIGMA=vec3(.176,.218,.264)";
        size_t at=blackwater.find(sigma);
        if(at!=std::string::npos) blackwater.insert(at+sigma.size(),"*"+std::to_string(std::min(1.f,3.32f/river.distance)));
        water.env=blackwater+waterEnv;
        water.volume.build(water.env.c_str(),"",fullscreenVS,waterVolumeFS,"forest shafts");
        water.snow.build(water.env.c_str(),"",waterSnowVS,waterSnowFS,"pollen");
        std::string env=blackwater+light;
        water.background.build(env.c_str(),"",fullscreenVS,surfaceFS,"blackwater");
        props.build(env.c_str(),"",forestVS,forestFS,"igapo");
        silhouette.build(env.c_str(),"#define SHADOW_PASS",forestVS,forestFS,"canopy shadows");
        Shader bark;
        bark.build("","",fullscreenVS,barkFS,"bark");
        bakeTexture(10,512,bark,pipe.quadVAO);
        kit.init(species(),env.c_str(),paint);
        barbels.init();
        Forest mesh(river.world);
        mesh.build(river.half);
        river.populate();
        forest={0,int(mesh.indices.size())};
        mesh.boulder({0,0,0},{.081f,.094f,.083f},{1.68f,.059f,.005f},4,mesh.rnd,9,.33f);
        mesh.boulder({0,.078f,0},{.047f,.023f,.042f},{.51f,.64f,.04f},4,mesh.rnd,5);
        seed={forest.count,int(mesh.indices.size())-forest.count};
        vao=mesh.upload();
        shadow.aim(water.sunWater(),{0,-1.23f,1.81f},river.half+2.71f,6.2f,15);
#ifdef REEF_TEST
        int tris=barbels.mesh.count/3;
        river.each([&](const Swimmer& s){
            auto& b=kit.parts[s.species];
            tris+=(b.body.count+b.fins.count)/3;
        });
        fprintf(stderr,"Flooded Forest: %d forest and seed, <=%d fish triangles, %.1f ms startup\n",
                int(mesh.indices.size()/3),tris,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        routes("Flooded Forest",river.world,river.cam,river.step,[&]{river.advance();},
               [&](double t){river.view(t);},[&](auto f){river.each(f);});
#endif
    }
    void setScale(float s) {pipe.setScale(s); mirror.init(pipe.W/2,pipe.H/2);}
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void render(double t) {
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-dt*.51f,dt*.51f);
#ifndef REEF_TEST
        if(t-river.now>.6) river.now=t-.6;
#endif
        while(river.now+river.step<=t) river.advance();
        float ahead=float(t-river.now);
        river.view(t);
        auto& cam=river.cam;
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(water.sunWater(),0,shadow.mat);
        frame.user(0,water.sunAir,0);
        frame.user(7,river.origin,river.age);
        frame.user(8,river.fruit,river.age);
        water.drift(frame,t,.54f);
        frame.upload();
        kit.begin(cam,pipe.H);
        river.each([&](const Swimmer& s){kit.add(s.species,s.instance(ahead));});
        kit.upload();
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            silhouette.use(); glBindVertexArray(vao); forest.draw();
        }
        shadow.beginDynamic();
        kit.draw(true);
        GPU_MARK("shadow");
        mirror.begin(frame,cam,0,mix({.31f,.125f,.033f},{.017f,.026f,.047f},night));
        props.use(); glBindVertexArray(vao);
        forest.draw();
        kit.draw(false,true);
        mirror.end(frame,cam);
        GPU_MARK("reflection");
        pipe.beginScene();
        kit.draw(false);
        barbels.draw(kit,river.fish.front().instance(ahead));
        GPU_MARK("fish");
        props.use(); glBindVertexArray(vao);
        if(river.age>0 && river.age<10.8f && !river.eaten) seed.draw();
        forest.draw();
        GPU_MARK("forest");
        water.drawBackground(pipe);
        water.drawParticles(pipe,3420);
        GPU_MARK("surface");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.16f,6.4f,night);
        g.saturation=lerpf(1.14f,.98f,night);
        g.bloom=lerpf(.089f,.125f,night);
        g.contrast=1.067f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace amazon
using amazon::Scene;
