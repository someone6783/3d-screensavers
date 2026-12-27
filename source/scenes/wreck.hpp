#pragma once
// A wooden ship on the sand, long enough ago that only the frames and part of
// the planking stand. Silversides fill the hull and part around whatever swims
// through; snappers stream between the frames, spadefish circle the mast, and
// a goliath grouper and barracuda come and go as they please.
#include "salvage.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#endif

namespace wreck {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.135,.042,.032);
const vec3 HORIZON=vec3(.016,.128,.232), ABOVE=vec3(.06,.33,.46), BELOW=vec3(.008,.06,.105);
const vec3 GLOW_WIDE=vec3(.05,.13,.15), GLOW_NARROW=vec3(.25,.35,.35);
const vec3 AMB_UP=vec3(.34,.60,.72), AMB_SIDE=vec3(.21,.40,.49), AMB_DOWN=vec3(.16,.24,.25);
const vec3 SUN_RGB=vec3(1.,.93,.78)*5.6, WINDOW_RGB=vec3(.5,.85,1.)*1.2;
const vec3 NIGHT_TINT=vec3(.5,.72,1.);
const float NIGHT_LEVEL=.085, DEPTH_DIM=.035;
const float CAUSTIC_SCALE=.2, CAUSTIC_GAIN=1.7;
const float SURFACE_SCALE=.07, SURFACE_CHOP=1., MIRROR_GAIN=1.1;
const vec3 SNOW_BOX=vec3(24.,12.,24.), SNOW_DRIFT=vec3(.05,-.012,.02), SNOW_TINT=vec3(1.,.97,.88);
const float SNOW_SIZE=.005;
const float SHAFT_SCALE=.1, SHAFT_RANGE=30.;
const vec3 SHAFT_RGB=vec3(.55,.9,1.)*.42;
)glsl";

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x, v=d.y;
    float m=fbm3(vec3(lp.xy*6.,seed*5.));
    k.rough=.34;
    if(species==0) {
        // Goliath grouper: tawny grey, mottled and finely spotted.
        vec3 back=vec3(.21,.18,.12), belly=vec3(.52,.47,.36);
        k.albedo=mix(belly,back,smoothstep(-.8,.1,v))*(.65+.7*m);
        float bars=smoothstep(.35,.65,sin(s*23.+v*1.6)*.5+.5+(m-.5)*.9);
        k.albedo*=1.-.35*bars*smoothstep(-.7,-.1,v);
        vec3 c=cells(vec2(s*42.,v*9.)+seed*7.);
        k.albedo=mix(k.albedo,vec3(.03,.025,.02),smoothstep(.26,.14,c.x)*step(.35,c.y)*.75*(1.-.5*smoothstep(.3,.6,s)));
        k.silver=.03; k.scale=.011; k.rough=.5;
        k.albedo*=1.-.7*mouthLine(lp,d,.12,.0,-.035,.006);
        k.albedo*=1.-.35*gill(d,.26,.01);
    } else if(species==1) {
        // Atlantic spadefish: silver with four or five dark bars.
        k.albedo=mix(vec3(.80,.82,.82),vec3(.52,.56,.58),smoothstep(-.2,.9,v))*(.9+.2*m);
        float bar=max(max(smoothstep(.030,.016,abs(s-.095-.012*v)),smoothstep(.036,.02,abs(s-.245+.02*v))),
                      max(smoothstep(.034,.02,abs(s-.42+.02*v)),smoothstep(.03,.016,abs(s-.60))));
        bar=max(bar,smoothstep(.025,.012,abs(s-.725)));
        k.albedo=mix(k.albedo,vec3(.05,.055,.06),bar*(.75+.2*seed));
        k.silver=.5*(1.-.7*bar); k.irid=.2; k.scale=.012;
        k.albedo*=1.-.5*mouthLine(lp,d,.04,.0,-.006,.004);
    } else if(species==2) {
        // Great barracuda: steel back, faint bars, a few black blots low down.
        vec3 back=vec3(.10,.15,.16), flank=vec3(.62,.68,.68), belly=vec3(.92,.93,.92);
        k.albedo=mix(mix(belly,flank,smoothstep(-.7,-.1,v)),back,smoothstep(.25,.75,v))*(.9+.2*m);
        float bars=smoothstep(.2,.45,abs(fract(s*21.+v*.35)-.5))*smoothstep(.0,.4,v)*smoothstep(.2,.3,s);
        k.albedo*=1.-.3*bars;
        vec3 c=cells(vec2(s*22.,v*2.)+seed*9.);
        k.albedo=mix(k.albedo,vec3(.03),smoothstep(.3,.16,c.x)*step(.72,c.y)*smoothstep(.1,-.2,v)*step(.45,s)*.8);
        k.silver=mix(.75,.2,smoothstep(.2,.7,v)); k.irid=.2; k.scale=.006; k.rough=.27;
        k.albedo*=1.-.7*mouthLine(lp,d,.12,-.004,-.018,.004);
    } else if(species==3) {
        // Bluestripe snapper: yellow with blue lines from cheek to tail.
        k.albedo=mix(vec3(.96,.93,.84),vec3(1.,.70,.06),smoothstep(-.75,-.15,v))*(.88+.22*m);
        float q=v*3.1+.5+.10*sin(s*6.), line=smoothstep(.17,.10,abs(fract(q)-.5))*step(-.42,v)*step(v,.86)*smoothstep(.05,.11,s)*(1.-smoothstep(.70,.76,s));
        k.albedo=mix(k.albedo,vec3(.22,.55,.95),line);
        k.silver=.15; k.scale=.013;
        k.albedo*=1.-.45*mouthLine(lp,d,.08,.0,-.02,.004);
    } else if(species==4) {
        // Silverside: a bright band along a nearly clear body.
        vec3 back=vec3(.22,.34,.32), belly=vec3(.82,.88,.88);
        k.albedo=mix(belly,back,smoothstep(.1,.55,v));
        float band=smoothstep(.34,.12,abs(v-.05));
        k.silver=mix(.45,.95,band); k.irid=.35; k.rough=.24; k.trans=.3;
    } else if(species==5) {
        // Blue chromis.
        k.albedo=mix(vec3(.03,.42,1.),vec3(.015,.10,.55),smoothstep(.2,.85,v))*(.85+.3*m);
        k.silver=.12; k.irid=.35; k.scale=.018;
    } else {
        // French angelfish: black, every scale edged in yellow.
        k.albedo=vec3(.035,.04,.05);
        vec2 q=vec2(s*46.,lp.y*46.); q.x+=.5*mod(floor(q.y),2.);
        vec2 f=fract(q)-.5;
        float edge=smoothstep(.30,.46,length(f+vec2(.12,0.)))*smoothstep(.5,.1,f.x*-1.);
        float where=smoothstep(.17,.25,s)*(1.-smoothstep(.66,.75,s));
        k.albedo=mix(k.albedo,vec3(.85,.66,.10),edge*where*.8);
        k.albedo=mix(k.albedo,vec3(.55,.60,.62),smoothstep(.06,.0,s)*.8);
        k.albedo=mix(k.albedo,vec3(.95,.72,.10),smoothstep(.055,.035,length(vec2(s-.105,lp.y-.055)))*.9);
        k.silver=.04; k.rough=.4;
    }
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float u=d.x, r=d.y;
    float n=fin==4?24.:fin==5?12.:16.;
    float ray=smoothstep(.42,.0,abs(fract(u*n)-.5));
    float edge=1.-smoothstep(.82,1.,r-.06*ray);
    k.alpha=(.65+.3*ray)*edge; k.trans=.5; k.rough=.45;
    if(species==0) {
        k.albedo=vec3(.22,.19,.13); k.alpha=(.85+.1*ray)*edge;
        vec3 c=cells(vec2(u*20.,r*7.)); k.albedo=mix(k.albedo,vec3(.04),smoothstep(.3,.16,c.x)*.8);
    } else if(species==1) {k.albedo=vec3(.17,.19,.20); k.alpha=(.8+.15*ray)*edge; if(fin==5) {k.albedo=vec3(.6); k.alpha*=.5;}}
    else if(species==2) {k.albedo=mix(vec3(.13,.15,.15),vec3(.75),fin==4?smoothstep(.85,1.,r)*step(.35,abs(u-.5)):0.);}
    else if(species==3) {k.albedo=vec3(1.,.74,.08);}
    else if(species==4) {k.albedo=vec3(.5,.6,.6); k.alpha*=.4;}
    else if(species==5) {k.albedo=vec3(.02,.12,.55); if(fin==4) k.albedo=mix(k.albedo,vec3(.02),smoothstep(.3,.45,abs(u-.5)));}
    else {k.albedo=mix(vec3(.04,.045,.05),vec3(.8,.62,.1),smoothstep(.5,.9,r)*(fin==1 || fin==2 || fin==3?.75:0.)); k.alpha=(.9+.08*ray)*edge;}
}
void eyePaint(inout Skin k,float r) {}
)glsl";

SCAN(grouper,"grouper")
SCAN(pompano,"pompano")
SCAN(snapper,"snapper")
SCAN(herring,"herring")

inline std::vector<Spec> species() {
    std::vector<Spec> out(7);
    {
        Spec& s=out[0]; // Goliath grouper
        s.body={{0,.035f,-.045f,.035f},{.05f,.09f,-.095f,.075f},{.12f,.14f,-.145f,.11f},{.25f,.175f,-.165f,.125f},
                {.40f,.17f,-.16f,.115f},{.55f,.135f,-.13f,.09f},{.67f,.09f,-.085f,.06f},{.75f,.07f,-.068f,.045f},
                {.79f,.068f,-.065f,.042f}};
        s.bodyEnd=.79f; s.nose=.035f; s.keel=.05f;
        s.dorsal={.24f,.48f,.05f,.06f,.05f,.4f,.5f,.9f};
        s.dorsal2={.48f,.68f,.08f,.10f,.05f,.45f,.8f,1.1f};
        s.anal={.54f,.68f,.07f,.10f,.05f,.45f,.8f,1.1f};
        s.caudal={.25f,.17f,-.22f,2.f,0};
        s.pectoral={.26f,-.035f,.15f,.065f,.55f,.25f};
        s.pelvic={.27f,0,.09f,.03f,.3f,.5f};
        s.eyeS=.085f; s.eyeY=.055f; s.eyeR=.014f; s.iris={.55f,.42f,.2f};
        s.waves=.92f; s.stiffness=2.7f; s.pivot=.37f; s.amplitude=.8f; s.breath=.009f; s.rings=48; s.sides=30;
        s.scan=scan_grouper; s.look=ScanLook::matt(); s.look.live(1.2f,1.3f);
    }
    {
        Spec& s=out[1]; // Atlantic spadefish
        s.body={{0,.02f,-.03f,.014f},{.04f,.11f,-.09f,.035f},{.10f,.21f,-.17f,.05f},{.22f,.30f,-.26f,.062f},
                {.36f,.325f,-.30f,.062f},{.50f,.26f,-.25f,.05f},{.62f,.14f,-.135f,.032f},{.71f,.065f,-.065f,.018f},
                {.75f,.055f,-.055f,.015f}};
        s.bodyEnd=.75f; s.nose=.025f; s.keel=.45f; s.round=1.8f;
        s.dorsal={.28f,.42f,.05f,.06f,.03f,.3f,.7f,1.f};
        s.dorsal2={.43f,.69f,.06f,.24f,.03f,.2f,.75f,1.f,.7f};
        s.anal={.46f,.69f,.06f,.22f,.03f,.2f,.8f,1.f,.7f};
        s.caudal={.40f,.22f,.18f,1.6f,0};
        s.pectoral={.25f,-.04f,.12f,.04f,.5f,.25f};
        s.pelvic={.28f,0,.16f,.03f,.25f,.6f};
        s.eyeS=.085f; s.eyeY=.035f; s.eyeR=.026f; s.iris={.55f,.5f,.35f};
        s.waves=.92f; s.stiffness=2.6f; s.pivot=.36f; s.amplitude=.75f; s.rings=30; s.sides=16;
        s.scan=scan_pompano; s.look=ScanLook::silvery(); s.look.live(1.5f,1.3f);
    }
    {
        Spec& s=out[2]; // Great barracuda
        s.body={{0,.010f,-.020f,.010f},{.06f,.026f,-.036f,.022f},{.14f,.043f,-.048f,.034f},{.28f,.058f,-.058f,.043f},
                {.45f,.062f,-.060f,.045f},{.60f,.055f,-.053f,.038f},{.72f,.038f,-.036f,.026f},{.79f,.028f,-.027f,.018f},
                {.82f,.027f,-.026f,.017f}};
        s.bodyEnd=.82f; s.nose=.012f; s.keel=.05f;
        s.dorsal={.40f,.48f,.05f,.06f,.02f,.2f,.6f,1.f};
        s.dorsal2={.63f,.72f,.05f,.075f,.02f,.25f,.6f,1.f,.7f};
        s.anal={.64f,.72f,.05f,.07f,.02f,.25f,.6f,1.f,.7f};
        s.caudal={.24f,.17f,.55f,1.1f,.05f};
        s.pectoral={.27f,-.02f,.08f,.025f,.35f,.4f};
        s.pelvic={.36f,0,.05f,.02f,.3f,.5f};
        s.eyeS=.12f; s.eyeY=.017f; s.eyeR=.016f; s.iris={.85f,.8f,.55f};
        s.teeth=16; s.toothLength=.010f; s.mouth=.1f;
        s.waves=1.f; s.stiffness=2.8f; s.pivot=.40f; s.amplitude=.7f; s.rings=48;
    }
    {
        Spec& s=out[3]; // Bluestripe snapper
        s.body={{0,.018f,-.022f,.015f},{.05f,.08f,-.055f,.04f},{.12f,.135f,-.09f,.056f},{.25f,.16f,-.11f,.066f},
                {.40f,.145f,-.105f,.06f},{.55f,.105f,-.08f,.045f},{.67f,.06f,-.05f,.028f},{.74f,.045f,-.04f,.02f},
                {.77f,.043f,-.038f,.018f}};
        s.bodyEnd=.77f; s.nose=.025f; s.keel=.25f;
        s.dorsal={.22f,.66f,.07f,.09f,.04f,.25f,.6f,1.f};
        s.anal={.52f,.65f,.07f,.075f,.03f,.3f,.7f,1.1f};
        s.caudal={.28f,.19f,.3f,1.5f,0};
        s.pectoral={.23f,-.025f,.14f,.03f,.5f,.3f};
        s.pelvic={.25f,0,.09f,.025f,.3f,.5f};
        s.eyeS=.09f; s.eyeY=.045f; s.eyeR=.028f; s.iris={.9f,.8f,.5f}; s.pupil=.62f;
        s.waves=.98f; s.stiffness=2.5f; s.pivot=.37f; s.rings=24; s.sides=14; s.detail=0;
        s.scan=scan_snapper; s.look.live(1.4f,1.5f);
    }
    {
        Spec& s=out[4]; // Silverside
        s.body={{0,.010f,-.018f,.012f},{.07f,.048f,-.052f,.031f},{.2f,.078f,-.092f,.041f},{.38f,.078f,-.102f,.040f},
                {.58f,.052f,-.066f,.027f},{.73f,.025f,-.028f,.014f},{.79f,.021f,-.022f,.011f}};
        s.bodyEnd=.79f; s.nose=.03f;
        s.dorsal={.46f,.60f,.05f,.085f,.02f,.3f,.6f,1.f};
        s.anal={.52f,.70f,.05f,.075f,.02f,.2f,.7f,1.f};
        s.caudal={.26f,.20f,.60f,1.1f,0};
        s.eyeS=.075f; s.eyeY=.014f; s.eyeR=.034f; s.iris={.85f,.88f,.85f};
        s.waves=1.1f; s.stiffness=2.2f; s.pivot=.38f; s.rings=9; s.sides=7; s.detail=0;
        s.scan=scan_herring; s.look={1.1f,.7f,.25f,.25f,.35f}; s.look.live(1.5f,1.3f);
    }
    {
        Spec& s=out[5]; // Blue chromis
        s.body={{0,.018f,-.018f,.014f},{.05f,.075f,-.06f,.036f},{.12f,.12f,-.10f,.05f},{.26f,.15f,-.125f,.056f},
                {.42f,.135f,-.115f,.05f},{.57f,.09f,-.075f,.036f},{.69f,.045f,-.04f,.02f},{.75f,.038f,-.034f,.016f}};
        s.bodyEnd=.75f; s.nose=.028f; s.keel=.25f;
        s.dorsal={.22f,.62f,.06f,.08f,.04f,.5f,.6f,1.1f};
        s.anal={.48f,.62f,.07f,.08f,.03f,.3f,.8f,1.1f};
        s.caudal={.38f,.25f,.75f,1.1f,.1f};
        s.pectoral={.25f,-.02f,.12f,.035f,.5f,.25f};
        s.pelvic={.26f,0,.09f,.02f,.3f,.5f};
        s.eyeS=.085f; s.eyeY=.03f; s.eyeR=.03f; s.iris={.15f,.3f,.6f};
        s.waves=.9f; s.stiffness=2.3f; s.pivot=.37f; s.rings=18; s.sides=12; s.detail=0;
    }
    {
        Spec& s=out[6]; // French angelfish
        s.body={{0,.022f,-.028f,.016f},{.04f,.10f,-.09f,.036f},{.10f,.20f,-.17f,.055f},{.22f,.29f,-.26f,.068f},
                {.36f,.31f,-.29f,.068f},{.50f,.27f,-.255f,.056f},{.62f,.17f,-.16f,.038f},{.71f,.085f,-.08f,.022f},
                {.75f,.075f,-.07f,.019f}};
        s.bodyEnd=.75f; s.nose=.028f; s.keel=.4f; s.round=1.85f;
        s.dorsal={.26f,.70f,.05f,.30f,.05f,.80f,.6f,1.15f,.6f};
        s.anal={.40f,.70f,.05f,.27f,.05f,.74f,.7f,1.15f,.6f};
        s.caudal={.30f,.17f,-.12f,2.f,0};
        s.pectoral={.25f,-.03f,.15f,.05f,.5f,.2f};
        s.pelvic={.26f,0,.15f,.03f,.3f,.5f};
        s.eyeS=.105f; s.eyeY=.055f; s.eyeR=.023f; s.iris={.95f,.75f,.15f}; s.pupil=.6f;
        s.waves=.9f; s.stiffness=2.8f; s.pivot=.36f; s.amplitude=.6f;
    }
    return out;
}

// The ship and everything on it. Vertex colour carries the shading worked out
// from how closed in a place is; the texture noise is only a finer grain.
constexpr auto hulkVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam; // sway, along, across, seed
out vec3 vWorld,vNormal,vColor;
out vec4 vParam;
flat out int vMat;
void main() {
    vec3 p=aPos;
    if(aParam.x>0.) {
        float t=TIME, ph=aParam.w*6.;
        p.xz+=vec2(sin(t*.55+p.x*.25+ph*.3)+.35*sin(t*1.3+ph),.6*sin(t*.47+p.z*.3+ph*.5))*aParam.x*aParam.x;
    }
    vWorld=p; vNormal=aNormal; vColor=aColor.rgb; vParam=aParam; vMat=int(aColor.w+.5);
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto hulkFS=R"glsl(
in vec3 vWorld,vNormal,vColor;
in vec4 vParam;
flat in int vMat;
#ifdef SHADOW_PASS
void main() {}
#else
out vec4 fragColor;
// The noise is read askew so that its lattice never lines up with a timber.
const mat3 ROT=mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
// What the sea has laid over wood and iron since. Thin films shade into each
// other: brown turf and silt on top, pink crust on the sides, sponge in the
// shelter underneath. Their edges are broken up by the finest grain.
vec4 growth(vec3 p,vec3 n,vec4 mid,vec4 fine,vec4 big) {
    float up=smoothstep(.15,.85,n.y), under=smoothstep(.1,-.6,n.y);
    float rag=(fine.b-.5)*.44+(fine.r-.5)*.28;
    vec3 turf=mix(vec3(.125,.115,.050),vec3(.315,.225,.118),fine.g*.6+mid.g*.4);
    float a=smoothstep(.30,.72,mid.b*.55+big.b*.45+rag+.26*up-.10*under);
    vec3 c=turf;
    // Coralline crust, dusky pink, paler at its growing rim.
    float pink=mid.r*.6+big.r*.4+rag*.8, k=smoothstep(.50,.62,pink)*(1.-.75*up);
    float rim=k*(1.-smoothstep(.62,.72,pink));
    c=mix(c,mix(vec3(.34,.130,.140),vec3(.56,.290,.275),fine.r)+rim*.10,k);
    a=max(a,k*.92);
    // Sponge: thick, so it shades its own edge.
    float s=big.g*.45+mid.g*.55+rag*.55+.10*under-.10*up, m=.72*smoothstep(.655,.745,s);
    vec3 sponge=mix(vec3(.52,.185,.055),vec3(.44,.260,.095),smoothstep(.40,.60,big.b));
    sponge=mix(sponge,vec3(.40,.13,.26),smoothstep(.55,.70,big.r));
    c=mix(c*(1.-.35*smoothstep(.60,.665,s)*(1.-m)),sponge*(.62+.62*fine.b),m);
    return vec4(c,max(a,m));
}
void main() {
    vec3 n=normalize(vNormal), v=camPos.xyz-vWorld, L=sunDir.xyz, albedo=vColor;
    float away=length(v), rough=.8, trans=0., shade=1., gloss=.04;
    v/=away;
    int m=vMat;
    float near=1.-smoothstep(7.,15.,away);
    vec3 q=ROT*vWorld;
    if(m==0) {
        // Sand, darker and littered with fragments close to the ship.
        float w=texture(noiseTex,vWorld*.21).r;
        vec4 fine=texture(noiseTex,q*4.1);
        float wave=dot(vWorld.xz,vec2(.5,.87))*7.+w*10., ripple=sin(wave+.5*sin(wave));
        float calm=smoothstep(18.,6.,away);
        n=normalize(n+(vec3(.5,0.,.87)*cos(wave)*.16+(vec3(fine.b,.5,w)-.5)*.12)*calm);
        shade=vColor.r;
        albedo=vec3(.70,.63,.49)*(.80+.25*w)*(.93+.07*ripple)*(.84+.30*fine.b);
        float litter=smoothstep(.54,.80,fine.r*.7+w*.3)*calm;
        albedo=mix(albedo,vec3(.21,.165,.11),litter*.55);
    } else if(m==1 || m==5 || m==6 || m==7) {
        vec4 big=texture(noiseTex,q*.37+vParam.w*(m==5?.13:0.)), mid=texture(noiseTex,q*1.27+.3);
        // The finest grain is lost to the water beyond a few metres.
        float close=smoothstep(13.,9.,away);
        vec4 fine=vec4(.5);
        if(close>0.) fine=mix(fine,texture(noiseTex,q*4.3+.13*mid.rgb),close);
        shade=vColor.r;
        float cling=1.;
        if(m==5) {
            // Timber: long grain, darker checks, silvered where it is bare.
            float bow=vParam.z*5.+.06*(big.r+mid.b);
            vec4 grain=texture(noiseTex,vec3(bow,vParam.y*.052,vParam.w));
            vec4 fibre=texture(noiseTex,vec3(bow*3.,vParam.y*.17+mid.b*.05,vParam.w*1.7));
            float line=grain.g*.55+fibre.r*.45, check=smoothstep(.60,.70,fibre.g*.6+grain.r*.4);
            albedo=mix(vec3(.088,.062,.043),vec3(.350,.262,.178),smoothstep(.22,.80,line));
            albedo*=1.-.72*check*near;
            n=normalize(n+(vec3(fibre.r,grain.g,fibre.b)-.5)*.42*near);
            cling=.92-.35*check;
        } else if(m==7) {
            // A break across the grain: pale splinters, dark between them.
            vec4 end=texture(noiseTex,vec3(vParam.y*9.,vParam.z*7.,vParam.w));
            float ring=.5+.5*sin(vParam.y*230.+mid.b*5.);
            albedo=mix(vec3(.050,.036,.026),vec3(.285,.215,.145),end.r*.55+ring*.25+fine.b*.2);
            n=normalize(n+(end.rgb-.5)*.8*near);
            cling=.55;
        } else if(m==6) {
            albedo=mix(vec3(.085,.040,.024),vec3(.33,.145,.052),mid.r*.5+fine.r*.5);
            n=normalize(n+(fine.rgb-.5)*.75*near+(mid.rgb-.5)*.35);
            cling=.8;
        } else {
            albedo=mix(vec3(.155,.140,.115),vec3(.36,.325,.265),mid.b*.5+fine.g*.5);
            n=normalize(n+(mid.rgb-.5)*.75+(fine.rgb-.5)*.55*near);
        }
        vec4 c=growth(vWorld,n,mid,fine,big);
        albedo=mix(albedo,c.rgb*(.72+.56*fine.b),c.a*cling);
        n=normalize(n+(fine.rgb-.5)*.55*c.a*near);
        // Silt settles on whatever faces up.
        albedo=mix(albedo,vec3(.40,.365,.275)*(.8+.4*fine.b),smoothstep(.62,.98,normalize(vNormal).y+(mid.b-.5)*.5)*.50);
    } else if(m==2) {
        // Stony coral: ridged like a brain, or pitted with polyps.
        float f=texture(noiseTex,q*1.6+vParam.w).r, close=1.-smoothstep(4.,9.,away);
        if(vParam.w<.45) albedo*=mix(.82,.5+.7*abs(sin(f*34.+vParam.w*9.)),close);
        else {
            vec4 g=texture(noiseTex,vWorld*13.);
            albedo*=mix(1.,.62+.76*g.b,close);
            n=normalize(n+(g.brg-.5)*.55*close);
        }
        albedo*=.55+.6*smoothstep(-.6,.9,n.y);
    } else if(m==3) {
        // Sponge: pored and velvety, darkest down its throat.
        vec4 g=texture(noiseTex,q*6.3+vParam.w), h=texture(noiseTex,q*2.1);
        float pore=smoothstep(.60,.72,texture(noiseTex,q*11.).g);
        albedo*=(.52+.55*g.b+.35*h.r)*(1.-.55*pore*near);
        n=normalize(n+(g.rbg-.5)*.70+(h.rgb-.5)*.40);
        trans=.16; rough=.9;
    } else if(m==8) {
        // Barnacles and shells: ribbed, limy, stained at the foot.
        vec4 g=texture(noiseTex,q*9.);
        albedo*=(.50+.60*vParam.y)*(.75+.5*g.b);
        n=normalize(n+(g.rgb-.5)*.45);
    } else if(m==9) {
        if(dot(n,v)<0.) n=-n;
        albedo*=(.45+.75*vParam.y)*(.8+.4*texture(noiseTex,vWorld*7.).b);
        trans=.6;
    } else if(m==10) {
        // Laid rope, furred over.
        float lay=sin(vParam.y*190.+vParam.z*12.566);
        vec4 g=texture(noiseTex,q*5.);
        albedo*=(.62+.25*lay)*(.6+.8*g.b);
        n=normalize(n+(g.rgb-.5)*.6);
    } else {
        if(dot(n,v)<0.) n=-n;
        albedo*=.8+.4*texture(noiseTex,vWorld*9.).b;
        trans=.6;
    }
    float ndl=dot(n,L);
    vec3 sun=vec3(0.);
    if(ndl>0. || trans>0.) {
        float bias=.0006+.0016*(1.-abs(ndl));
        vec3 s=(lightMat*vec4(vWorld,1.)).xyz*.5+.5;
        bool inside=s.x>0. && s.y>0. && s.x<1. && s.y<1. && s.z<1.;
        float lit=away<8.?shadowAt(vWorld,bias):inside?texture(shadowTex,s-vec3(0.,0.,bias)):1.;
        if(lit>0.) sun=sunLight(vWorld)*lit;
    }
    vec3 c=albedo*(sun*(max(ndl,0.)+trans*max(-ndl,0.))+ambientLight(n,vWorld)*shade);
    c+=sun*gloss*pow(max(dot(n,normalize(v+L)),0.),20.)*step(0.,ndl);
    fragColor=vec4(fog(c,vWorld),1.);
}
#endif
)glsl";

// Triangles that face either way, sorted so that near ones are drawn first
// and hide what is behind them before it is shaded.
struct Drawn {Batch solid,thin;};
inline Drawn nearFirst(PropMesh& m,V eye) {
    constexpr int bins=56;
    std::vector<unsigned> out[bins+1];
    for(size_t i=0;i+2<m.indices.size();i+=3) {
        auto &a=m.vertices[m.indices[i]],&b=m.vertices[m.indices[i+1]],&c=m.vertices[m.indices[i+2]];
        if(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)<0) std::swap(m.indices[i+1],m.indices[i+2]);
        const int mat=int(a.mat+.5f);
        const float d=length((a.p+b.p+c.p)*(1.f/3)-eye);
        const int k=mat==SeaFan || mat==9?bins:std::clamp(int((d-1)*2.f),0,bins-1);
        out[k].insert(out[k].end(),{m.indices[i],m.indices[i+1],m.indices[i+2]});
    }
    m.indices.clear();
    for(auto& b:out) m.indices.insert(m.indices.end(),b.begin(),b.end());
    const int thin=out[bins].size();
    return {{0,int(m.indices.size())-thin},{int(m.indices.size())-thin,thin}};
}
// Darkens what lies deep between timbers, where little skylight reaches.
inline void occlude(PropMesh& m,const World& w) {
    for(auto& v:m.vertices) {
        float open=.45f*sat((w.at(v.p+v.n*.22f)+.03f)/.22f)+.55f*sat(w.at(v.p+v.n*.62f+V{0,.1f,0})/.58f);
        const float k=.30f+.70f*open;
        v.r*=k; v.g*=k; v.b*=k;
    }
}

class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Camera cam;
    Water water;
    Shader hulk,cast;
    GLuint vao=0;
    Drawn ship{};
    Batch sand{};
    World world;
    Hull hull;
    std::vector<Explorer> residents;
    std::vector<V> trail; // a loop through the hull for the snappers
    Shoal silver,snappers,spades;
    struct Hunter {double next=0,until=0; bool strike=false;};
    std::vector<Hunter> hunters; // the barracuda, residents 1 to 3
    std::vector<Headway> watch; // one for each resident
    std::vector<const Swimmer*> order;
    double simulated=0,previous=0;
    float along=0;
    float night=0,target=0;
    static constexpr float step=1.f/60;
    void place(double t,Camera& c) const {
        const double ft=t;
        V eye={4.2f*sinf(ft*.021f)+.8f*sinf(ft*.047f+1),-10.35f+.65f*sinf(ft*.017f+2),-6.6f+1.1f*sinf(ft*.013f+.6f)};
        V look={eye.x*.42f+.5f*sinf(ft*.011f),-10.75f+.25f*sinf(ft*.023f),2.f};
        c.look(eye,look);
    }
    V polite(const Swimmer& s,const Camera& c) const {
        V f{};
        V d=s.p-c.pos; float l=length(d), r=1.1f+s.size*1.1f;
        if(l<r) f=f+d*((r-l)*1.6f/std::max(l,.05f));
        if(s.p.y>-2) f.y-=(s.p.y+2)*2;
        return f;
    }
    V onTrail(float u) const {
        const int n=trail.size();
        u-=n*floorf(u/n);
        int i=int(u); float f=u-i;
        V a=trail[(i+n-1)%n],b=trail[i%n],c=trail[(i+1)%n],d=trail[(i+2)%n];
        return (b*2+(c-a)*f+(a*2-b*5+c*4-d)*(f*f)+(b*3-a-c*3+d)*(f*f*f))*.5f;
    }
    V cloud(double t) const {
        // Where the silversides gather: mostly in and just above the hull.
        const double ft=t;
        return hull.world({3.6f*sinf(ft*.031f+.5f),2.5f+.9f*sinf(ft*.043f+1),-.5f+.7f*sinf(ft*.037f)});
    }
    void live(size_t index,double t,const Camera& c) {
        Explorer& e=residents[index];
        Swimmer& s=e.s;
        V want;
        Hunter* h=index>=1 && index<=hunters.size()?&hunters[index-1]:nullptr;
        if(h && !h->strike && t>h->next) {h->strike=true; h->until=t+2.6;}
        if(h && h->strike) {
            // A strike: from standing to full speed through the silversides.
            V to=cloud(t)+V{sinf(s.seed*50),.4f,cosf(s.seed*50)}*.8f-s.p;
            float d=length(to);
            want=unit(to)*(d>4.5f?1.4f:4.6f);
            if(d>4.5f) h->until=t+1.6f;
            s.maxTurn=1.8f; s.accel=9;
            if(d<.9f || t>h->until) {h->strike=false; h->next=t+14+20*Random(unsigned(t*60)+unsigned(index))(); s.maxTurn=1.1f; s.accel=1.f;}
        }
        auto weigh=[&](const World::Feature& f) {
            V d=f.c-c.pos;
            float z=dot(d,c.fwd), x=fabsf(dot(d,c.right));
            if(z<1.8f || z>19) return 0.f;
            if(!index) {
                // The grouper is too stout to go in among the frames.
                V l=rotate(rotateY(f.c-hull.world({0,0,0}),-hull.yaw),{1,0,0},hull.list);
                if(l.z>-1.8f && fabsf(l.x)<8.5f) return 0.f;
            }
            float in=1-sat((x-c.halfWidth(z)*.8f)/2);
            // Prefer places it can see a way to.
            V to=f.c-s.p; float far=length(to)-f.r;
            float open=far>.5f && world.clear(s.p,unit(to),s.size*s.girth+.05f,far)<far*.9f?.25f:1.f;
            return (.03f+in)*open*(s.size>1?1.f:1.4f-z/16);
        };
        if(!h || !h->strike) want=e.wish(world,t,weigh);
        if(watch.size()<=index) watch.resize(index+1);
        const bool strike=h && h->strike;
        if(watch[index].check(world,s,t,!strike && e.doing==Explorer::Rest,e.speed,want)) {
            e.choose(world,weigh);
            if(strike) h->until=t;
        }
        want=want+polite(s,c);
        for(auto& o:residents) if(&o!=&e && o.s.size>.3f) {
            want=want+giveWay(s,o.s);
            if(std::min(s.size,o.s.size)<.9f) continue;
            // Long fish on crossing courses pass over and under each other.
            Swimmer x=s,y=o.s; V d=bodyGap(x,y);
            for(float ahead:{.8f,1.6f}) {
                x.p=s.p+s.v*ahead; y.p=o.s.p+o.s.v*ahead;
                const V f=bodyGap(x,y); if(length(f)<length(d)) d=f;
            }
            const float l=length(d),look=.28f*(s.size+o.s.size);
            if(l<look) want=want-unit(d*(1/std::max(l,.02f))+V{0,&o<&e?-.7f:.7f,0})*(.7f*(1-l/look));
        }
        if(!watch[index].leaving()) want=world.guide(s,want,step);
        s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
    }
    void advance(double t) {
        Camera c=cam;
        place(t,c);
        for(size_t i=0;i<residents.size();++i) live(i,t,c);
        for(size_t i=0;i<residents.size();++i) for(size_t j=0;j<i;++j) {
            Swimmer &a=residents[i].s,&b=residents[j].s;
            if(std::min(a.size,b.size)<.9f) continue;
            const V d=bodyGap(a,b); const float l=length(d),need=.10f*(a.size+b.size);
            if(l>=need) continue;
            const V n=(l>.02f?d*(1/l):V{0,1,0})*std::min(.007f,.06f*(need-l));
            a.p=a.p-n; b.p=b.p+n;
        }
        const double ft=t;
        auto wary=[&](Swimmer& s,V& go,float bold) {
            for(size_t i=0;i<1+hunters.size() && i<residents.size();++i) {
                const Swimmer& big=residents[i].s;
                V d=s.p-(big.p+big.fwd*(big.size*.15f)); float l=length(d), fast=length(big.v);
                float m=big.size*(i?.55f:.7f)+(.35f+fast*.28f)*bold;
                if(l>=m) continue;
                // Part to either side rather than run ahead of it.
                V aside=d-big.fwd*(dot(d,big.fwd)*.7f);
                go=go+unit(aside)*((1-l/m)*(1.f+fast*1.1f));
                if(fast>1.6f) s.startle(1-.5f*l/m);
            }
        };
        V mid=cloud(t);
        silver.step(world,step,[&](Swimmer& s,size_t) {
            V rel=rotate(rotateY(s.p-mid,-hull.yaw),{1,0,0},hull.list);
            float out=length(V{rel.x/2.7f,rel.y/1.05f,rel.z/1.1f});
            // Slow circulation, with patches drifting against each other.
            V go=unit(cross({0,1,0},s.p-mid))*(silver.speed*.10f);
            go=go+V{sinf(s.p.x*1.1f+ft*.31f),.4f*sinf(s.p.z*1.3f+ft*.27f),cosf(s.p.x*.9f-ft*.23f)}*(silver.speed*.30f);
            if(out>1) go=go+unit(mid-s.p)*(std::min(1.4f,(out-1)*1.5f)*silver.speed);
            wary(s,go,1);
            return go+polite(s,c);
        });
        along=fmodf(along+step*.34f/2.1f,float(trail.size()));
        snappers.step(world,step,[&](Swimmer& s,size_t i) {
            // Strung out along the trail, each a little behind the next.
            float u=along-1.15f*float(i)/snappers.fish.size();
            V to=onTrail(u)-s.p; float d=length(to);
            V go=to*(snappers.speed*std::min(1.8f,std::max(0.f,d-.18f)*1.8f)/std::max(d,.05f));
            wary(s,go,.5f);
            return go+polite(s,c);
        });
        V mast=hull.world({.8f,4.6f+.5f*sinf(ft*.05f),0});
        spades.step(world,step,[&](Swimmer& s,size_t) {
            V rel=s.p-mast; float flat=hypotf(rel.x,rel.z), r=2.3f+1.1f*sinf(ft*.029f+1);
            V round=unit(cross({0,1,0},rel))*(spades.speed*.55f);
            V go=round-V{rel.x,0,rel.z}*((flat-r)*.5f*spades.speed/std::max(flat,.1f));
            go.y-=rel.y*.35f*spades.speed;
            wary(s,go,.3f);
            return go+polite(s,c);
        });
        simulated+=step;
    }
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(1536);
        water.sunAir=unit({-.55f,.62f,-.62f});
        water.init(palette,"#define SHAFT_STEPS 6");
        kit.init(species(),water.env.c_str(),paint);
        kit.fine=78;
        hulk.build(water.env.c_str(),"",hulkVS,hulkFS,"wreck");
        cast.build(water.env.c_str(),"#define SHADOW_PASS",hulkVS,hulkFS,"wreck shadow");
        cam.aspect=float(w)/h;
        cam.fovy=fitFov(48,cam.aspect);
        cam.far=60;
        world.init({-16,seabed-1.2f,-6},{16,-3,18},.16f,.8f);
        world.floor(ground);
        {
            Wreck b(world,4242);
            b.ship();
            b.scatter();
            Camera c=cam;
            place(0,c);
            ship=nearFirst(b,c.pos);
            const int first=b.indices.size();
            b.terrain(ground,-46,46,-9,42,150,130);
            sand={first,int(b.indices.size())-first};
            occlude(b,world);
            vao=b.upload();
            hull=b.hull;
#ifdef REEF_TEST
            fprintf(stderr,"Wreck: %zu vertices, %zu triangles\n",b.vertices.size(),b.indices.size()/3);
#endif
        }
        auto feature=[&](V local,float r,float h) {world.features.push_back({hull.world(local),r,h});};
        for(float x:{-5.f,-2.6f,0.f,2.6f,5.f}) feature({x,1.5f,-.2f},.35f,.5f);   // inside
        feature({.8f,3.9f,0},.35f,.9f); feature({6.9f,3.f,0},.8f,.8f); feature({-7.f,3.f,0},1.f,.8f);
        feature({-2.f,2.8f,-2.4f},.4f,.5f); feature({3.5f,2.6f,-2.6f},.5f,.6f); feature({-1.9f,2.2f,2.2f},.4f,.4f);
        feature({-5.f,.9f,-3.7f},.3f,.4f); feature({-.4f,.9f,-3.9f},.3f,.4f); feature({4.6f,.9f,-3.7f},.3f,.4f); // outside
        // Along the near side, in through the frames, the length of the hold,
        // out by the hole in the planking and back over the rail.
        for(V p:{V{-6.6f,1.2f,-3.1f},V{-4.2f,1.f,-3.3f},V{-1.6f,1.2f,-3.2f},V{.8f,1.6f,-2.9f},V{2.6f,1.8f,-1.6f},V{2.2f,1.5f,-.2f},V{.2f,1.3f,.2f},
                 V{-2.2f,1.6f,.6f},V{-2.f,2.2f,2.2f},V{-2.4f,3.3f,3.2f},V{-3.6f,4.1f,1.6f},V{-3.4f,3.9f,-.6f},V{-5.4f,3.7f,-2.f},V{-7.6f,2.4f,-2.7f}})
            trail.push_back(hull.world(p));
        Random rnd(31);
        place(0,cam);
        const float crowd=std::clamp(cam.halfWidth(8)/6.3f,.6f,1.8f);
        auto some=[&](int n) {return std::max(1,int(n*crowd+.5f));};
        auto resident=[&](int sp,float size,float speed,float turn,Gait gait,V at) {
            Explorer e;
            Swimmer& s=e.s;
            s.species=sp; s.size=size*rnd(.9f,1.1f); s.seed=rnd(); s.phase=rnd(0,tau);
            s.gait=gait; e.speed=speed*rnd(.9f,1.1f); s.maxTurn=turn; s.accel=speed*2; s.maxPitch=.55f;
            s.p=at; s.v={speed*.6f,0,0}; s.fwd={1,0,0};
            residents.push_back(e);
            return residents.size()-1;
        };
        Gait giant; giant.coast=.6f; giant.lean=.4f; giant.idle=.25f; giant.row=.8f; giant.stride=.6f;
        Gait lance; lance.coast=.8f; lance.idle=.25f; lance.row=.5f; lance.stride=.75f; lance.fold=.9f; lance.furl=.55f;
        Gait picker; picker.coast=.75f; picker.row=1.2f; picker.idle=.25f; picker.supple=1.2f; picker.fly=1.6f;
        Gait disc; disc.coast=.5f; disc.row=1.3f; disc.idle=.25f; disc.supple=.7f; disc.lean=.5f;
        Gait grazer=disc; grazer.fly=1.4f;
        {
            auto& e=residents[resident(0,1.8f,.42f,.6f,giant,hull.world({-3,1.2f,-3.4f}))];
            e.s.girth=.15f; e.pause=.3f; e.gap=.25f; e.low=.35f; e.high=.9f; e.loop=.8f;
        }
        for(int i=0;i<3;++i) {
            auto& e=residents[resident(2,1.25f,.32f,1.1f,lance,hull.world({-3.f+3*i,5.2f,-1.f+i}))];
            e.s.girth=.07f; e.pause=.5f; e.gap=.7f; e.low=1.6f; e.high=3.4f; e.loop=1.5f;
            hunters.push_back({6.+11*i,0,false});
        }
        for(int i=0;i<4;++i) {
            auto& e=residents[resident(6,.40f,.26f,1.6f,grazer,hull.world({4.f-i*.4f,2.f,-3.2f}))];
            e.s.girth=.12f; e.pause=.5f; e.gap=.4f; e.low=.4f; e.high=1.2f; e.graze=.35f;
        }
        for(int i=0;i<some(46);++i) {
            auto& e=residents[resident(5,.13f,.24f,3.f,picker,hull.world({rnd(-6,6),rnd(2.4f,4.6f),rnd(-3,2)}))];
            e.s.girth=.09f; e.pause=.6f; e.gap=1.6f; e.low=.6f; e.high=1.9f;
        }
        auto fill=[&](Shoal& shoal,int sp,int n,float a,float b,float girth,Gait gait,auto where) {
            for(int i=0;i<n;++i) {
                Swimmer s;
                s.species=sp; s.size=rnd(a,b); s.seed=rnd(); s.phase=rnd(0,tau); s.girth=girth; s.gait=gait;
                for(int k=0;k<20;++k) {s.p=where(i); if(world.at(s.p)>s.size*girth+.05f) break;}
                s.v=V{1,0,rnd(-.3f,.3f)}*(shoal.speed*.8f); s.fwd=unit(s.v);
                s.maxTurn=3.f; s.accel=shoal.speed*3.5f;
                shoal.fish.push_back(s);
            }
        };
        silver.speed=.30f; silver.space=1.35f; silver.sight=5; silver.align=.9f; silver.cohere=.25f;
        fill(silver,4,some(620),.135f,.175f,.08f,[]{Gait g; g.coast=.5f; g.idle=1.2f; return g;}(),
             [&](int) {V d=rnd.onSphere()*rnd(.2f,1); return cloud(0)+V{d.x*2.5f,d.y*1.f,d.z*1.2f};});
        snappers.speed=.42f; snappers.space=.95f; snappers.sight=4; snappers.align=.9f; snappers.cohere=.3f;
        fill(snappers,3,some(54),.24f,.30f,.09f,[]{Gait g; g.coast=.55f; g.lean=.3f; return g;}(),
             [&](int i) {return onTrail(-1.15f*i/54.f)+V{rnd(-.3f,.3f),rnd(-.3f,.3f),rnd(-.3f,.3f)};});
        spades.speed=.38f; spades.space=1.15f; spades.sight=5; spades.align=.8f; spades.cohere=.35f;
        fill(spades,1,some(15),.42f,.52f,.16f,disc,
             [&](int) {return hull.world({.8f+rnd(-2.6f,2.6f),4.6f+rnd(-.5f,.5f),rnd(-2.4f,2.4f)});});
        while(simulated<8) advance(simulated); // settle in before the first frame
        for(auto& h:hunters) h.next-=simulated;
        for(auto& r:residents) r.until-=simulated;
        simulated=0;
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
#ifdef __GLIBC__
        malloc_trim(0);
#endif
#ifdef REEF_TEST
        routes("Shipwreck",world,cam,step,[&]{advance(simulated);},[&](double) {place(simulated,cam);},[&](auto f) {
            for(auto& r:residents) f(r.s);
            for(auto* shoal:{&silver,&snappers,&spades}) for(auto& s:shoal->fish) f(s);
        });
#endif
    }
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void setScale(float s) {pipe.setScale(s);}
    void render(double t) {
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        if(t-simulated>30) simulated=t-30;
        while(simulated+step<=t) advance(simulated);
        const float ahead=float(t-simulated);
        place(t,cam);
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e), n=residents.size();
            const Swimmer& s=k<n?residents[k].s:k==n?spades.fish[0]:k==n+1?snappers.fish[0]:silver.fish[0];
            V side=unit(cross(s.fwd,{0,1,0}));
            cam.look(s.p-side*(s.size*1.7f)+V{0,s.size*.15f,0},s.p);
        }
        if(const char* e=getenv("SHIPCAM")) { // "x y z" of the eye, then of what it looks at
            V a,b;
            if(sscanf(e,"%f %f %f %f %f %f",&a.x,&a.y,&a.z,&b.x,&b.y,&b.z)==6) cam.look(a,b);
        }
#endif
        V sun=water.sunWater();
        shadow.aim(sun,{0,seabed+1.5f,4},15,11,22);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        // The larger fish stir up glowing plankton at night.
        for(int i=0;i<6;++i) {
            const Swimmer& s=i<4?residents[i].s:snappers.fish[(i-4)*20%snappers.fish.size()];
            frame.user(1+i,s.p-s.fwd*(s.size*.45f),.3f+s.size*.9f);
        }
        water.drift(frame,t);
        frame.upload();

        kit.begin(cam,pipe.H);
        // Nearest first, so that fish behind others cost next to nothing.
        order.clear();
        for(auto& r:residents) order.push_back(&r.s);
        for(auto* shoal:{&silver,&snappers,&spades}) for(auto& s:shoal->fish) order.push_back(&s);
        std::sort(order.begin(),order.end(),[&](auto* a,auto* b) {return dot(a->p-b->p,cam.fwd)<0;});
        for(auto* s:order) kit.add(s->species,s->instance(ahead));
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            cast.use();
            glBindVertexArray(vao);
            ship.solid.draw(); ship.thin.draw(); sand.draw();
        }
        shadow.beginDynamic();
        kit.draw(true);
        GPU_MARK("shadow");

        pipe.beginScene();
        kit.draw(false);
        GPU_MARK("fish");
        glBindVertexArray(vao);
        hulk.use();
        glEnable(GL_CULL_FACE);
        ship.solid.draw();
        glDisable(GL_CULL_FACE);
        ship.thin.draw();
        GPU_MARK("wreck");
        sand.draw();
        GPU_MARK("sand");
        water.drawBackground(pipe);
        GPU_MARK("background");
        water.drawParticles(pipe,4000,night>0?500:0);
        GPU_MARK("particles");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.08f,6.2f,night);
        g.bloom=lerpf(.05f,.08f,night);
        g.vignette=.24f;
        g.saturation=lerpf(1.06f,.82f,night);
        g.tint=V{1.08f,.99f,.95f};
        g.contrast=1.08f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace wreck
using wreck::Scene;
