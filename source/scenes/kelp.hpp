#pragma once
// A Californian kelp forest. Giant kelp rises from a rocky reef to a
// floating canopy; garibaldi, sheephead, kelp bass, señoritas and a giant
// sea bass live among the stipes, with blacksmith and jack mackerel shoals.
#include "water.hpp"

namespace kelp {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.165,.062,.066);
const vec3 HORIZON=vec3(.008,.052,.066), ABOVE=vec3(.05,.22,.28), BELOW=vec3(.003,.016,.024);
const vec3 GLOW_WIDE=vec3(.05,.12,.11), GLOW_NARROW=vec3(.2,.3,.26);
const vec3 AMB_UP=vec3(.17,.42,.46), AMB_SIDE=vec3(.06,.17,.20), AMB_DOWN=vec3(.018,.048,.058);
const vec3 SUN_RGB=vec3(1.,.95,.82)*3.6, WINDOW_RGB=vec3(.5,.8,.85)*1.2;
const vec3 NIGHT_TINT=vec3(.5,.75,1.);
const float NIGHT_LEVEL=.055, DEPTH_DIM=.05;
const float CAUSTIC_SCALE=.24, CAUSTIC_GAIN=2.1;
const float SURFACE_SCALE=.1, SURFACE_CHOP=1.1, MIRROR_GAIN=1.2;
const vec3 SNOW_BOX=vec3(30.,16.,30.), SNOW_DRIFT=vec3(.08,-.01,.02), SNOW_TINT=vec3(1.,.95,.8);
const float SNOW_SIZE=.006;
const float SHAFT_SCALE=.14, SHAFT_RANGE=34.;
const vec3 SHAFT_RGB=vec3(.7,.95,.85)*.45;
)glsl";

// Kelp, reef and props share one vertex format. Materials:
// 0 terrain, 1 boulder, 2 urchin, 3 sea star, 10 stipe, 11 blade, 12 float, 13 holdfast.
constexpr auto reefVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aPacked;
out vec3 vWorld,vNormal,vColor;
out vec4 vParam;
flat out int vMat;
invariant gl_Position; // the rock is drawn twice, and has to land in the same place
#if !defined(SHADOW_PASS) && !defined(DEPTH_PASS)
#define LIT
out vec3 vSun,vHaze,vGlow,vFade,vShade;
#endif
vec3 surge(vec3 p,float w,float ph) {
    float t=TIME;
    vec2 s=vec2(.62*sin(t*.42+ph*.25+p.x*.03)+.22*sin(t*.97+ph+p.z*.05),
                .30*sin(t*.33+ph*.6+p.x*.04)+.12*cos(t*.81+ph*1.7));
    return vec3(s.x,0.,s.y)*(w*w);
}
void main() {
    vec4 aParam=aPacked*8.; // see ReefVertex
    vec3 p=aPos, n=aNormal;
    int m=int(aColor.w*255.+.5);
    if(m>=10) {
        p+=surge(aPos,aParam.x,aParam.w);
        if(m==11) {
            float u=aParam.y;
            p+=n*(sin(TIME*2.1+aParam.w*5.+u*6.)*.045*u*u);
        }
    }
    vWorld=p;
    vNormal=n;
    vColor=aColor.rgb;
    vParam=aParam;
    vMat=m;
#ifdef LIT
    // The water in the way of the sun and the eye changes little across a
    // triangle, so it is worked out at the corners.
    vec3 d=p-camPos.xyz;
    float t=length(d);
    vHaze=exp(-SIGMA*t);
    vGlow=waterTint(d/t,camPos.y)*(1.-vHaze);
    vSun=lightColor()*exp(-SIGMA*max(0.,SURFACE-p.y)/sunDir.y*.85);
#ifdef DISTANT
    vSun*=max(.12,.72+CAUSTIC_GAIN*causticAt(p,CAUSTIC_SCALE));
#endif
    vFade=exp(DEPTH_DIM*1.15*min(p.y-SURFACE,0.))*nightTint();
    vShade=(lightMat*vec4(p,1.)).xyz*.5+.5;
#endif
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

// Shared by the two below, from what the corners bring.
constexpr auto litFS=R"glsl(
in vec3 vWorld,vNormal,vColor;
in vec4 vParam;
flat in int vMat;
#if !defined(SHADOW_PASS) && !defined(DEPTH_PASS)
in vec3 vSun,vHaze,vGlow,vFade,vShade;
out vec4 fragColor;
vec3 sunHere(float slant) {
    vec3 sun=vSun;
#ifndef DISTANT
    sun*=max(.12,.72+CAUSTIC_GAIN*causticAt(vWorld,CAUSTIC_SCALE));
#endif
    if(any(lessThan(vShade,vec3(0.))) || any(greaterThan(vShade,vec3(1.)))) return sun;
    vec3 s=vShade-vec3(0.,0.,.0007+.0015*(1.-abs(slant)));
    vec3 t=vec3(.6,1.3,0.)/float(textureSize(shadowTex,0).x);
    float lit=texture(shadowTex,s-t)+texture(shadowTex,s+t);
#ifdef DISTANT
    return sun*lit*.5;
#else
    t=vec3(t.y,-t.x,0.);
    return sun*(lit+texture(shadowTex,s+t)+texture(shadowTex,s-t))*.25;
#endif
}
vec3 around(vec3 n) {return (n.y>0.?mix(AMB_SIDE,AMB_UP,n.y):mix(AMB_SIDE,AMB_DOWN,-n.y))*vFade;}
// Sun and surroundings on a shiny surface.
vec3 shine(vec3 n,vec3 v,vec3 sun,float ndl,float rough,float spec) {
    vec3 L=sunDir.xyz, h=normalize(L+v), r=reflect(-v,n);
    float a=rough*rough, a2=a*a, nh=max(dot(n,h),0.), k=nh*nh*(a2-1.)+1.;
    float D=min(a2/(PI*k*k),40.);
    float e=1.-max(dot(n,v),0.), e2=e*e, fr=spec+(1.-spec)*e2*e2*e;
    vec3 seen=r.y>0.?mix(HORIZON,ABOVE,r.y):mix(HORIZON,BELOW,sqrt(-r.y));
    seen+=GLOW_WIDE*pow(max(dot(r,L),0.),6.)+WINDOW_RGB*smoothstep(.62,.72,r.y);
    return sun*(D*fr*max(ndl,0.)*.25)+seen*vFade*(fr*.5*(1.-a));
}
#endif
)glsl";

// Leaves are small and many lie behind each other, so this does little for each
// pixel. DISTANT plants also take the ripples in the sunlight at the corners.
constexpr auto kelpFS=R"glsl(
void main() {
    vec3 n=normalize(vNormal);
    vec3 v=normalize(camPos.xyz-vWorld);
    vec3 L=sunDir.xyz;
    vec3 albedo;
    float rough=.6, trans=0., spec=.04;
    if(dot(n,v)<0.) n=-n;
    if(vMat==11) {
        // Blades: golden olive, lighter and thinner towards the tip, with
        // a corrugated surface running along their length.
        float u=vParam.y, across=vParam.z;
        float corr=sin(across*9.4+u*3.+vParam.w*7.);
        albedo=vec3(.42,.27,.06)*(.75+.25*u)*(.9+.12*corr);
        albedo*=1.-.25*smoothstep(.7,1.,abs(across));
        n=normalize(n+cross(n,vec3(0,1,0))*corr*.12);
        trans=1.; rough=.38; spec=.05;
    } else if(vMat==12) {
        albedo=vec3(.40,.31,.09); rough=.25; spec=.08; trans=.5;
    } else if(vMat==10) {
        albedo=vec3(.28,.18,.05); rough=.4; trans=.2;
    } else albedo=vec3(.20,.16,.08);
    float ndl=dot(n,L);
    vec3 sun=sunHere(ndl);
    vec3 col=albedo*(sun*max(ndl,0.)+around(n));
    // Sunlight passing through the thin blades glows amber.
    float ahead=max(dot(-v,L),0.);
    col+=vec3(2.,.75,.12)*albedo*2.6*sun*(max(-ndl,0.)*(.35+.65*ahead*ahead*ahead)*trans);
    col+=shine(n,v,sun,ndl,rough,spec);
    fragColor=vec4(col*vHaze+vGlow,1.);
}
)glsl";

constexpr auto reefFS=R"glsl(
#if defined(SHADOW_PASS) || defined(DEPTH_PASS)
void main() {}
#else
// Rough reef rock with coralline algae, turf, sponges and anemones. The noise
// volume holds three octaves in its channels (blue, red, green), so one lookup
// does for an fbm. Turning the lattice off the world's axes hides its grain.
const mat3 ROT=mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
float two(vec3 p) {vec2 t=texture(noiseTex,ROT*p*2.).rg; return t.x*.667+t.y*.333;}
float three(vec3 p) {vec3 t=texture(noiseTex,ROT*p*4.).brg; return dot(t,vec3(.571,.286,.143));}
// The same noises with their slopes, from bakeRelief(): rgb the slope, a the value.
uniform sampler3D broadTex,fineTex;
uniform vec2 slopes;
vec3 rock(vec3 p,inout vec3 n,out float rough) {
    float h=.08;
    // Beyond a few metres the haze hides the relief.
    float relief=1.-smoothstep(9.,14.,length(p-camPos.xyz));
    if(relief>0.) {
        vec4 a=texture(broadTex,ROT*p*.42), b=texture(fineTex,ROT*(p*.8+.2)*4.), c=texture(broadTex,ROT*p*2.9);
        // Ridges where the broad noise passes through a half, then lumps and grain.
        float side=a.a*2.-1., ridge=1.-abs(side);
        vec3 rise=(a.rgb-.5)*(slopes.x*.84);
        side*=min(1./(length(rise)*.014+.001),1./max(abs(side),.001)); // a crest a centimetre or so wide
        vec3 g=rise*(-.24*ridge*side)
              +(b.rgb-.5)*(slopes.y*3.2*.05)+(c.rgb-.5)*(slopes.x*2.9*.01);
        h=mix(h,ridge*ridge*.12+b.a*.05+c.a*.01,relief);
        n=normalize(n-(g-n*dot(g,n))*relief);
    }
    float big=three(p*.11+3.1), mid=two(p*.37+7.7), fine=texture(noiseTex,ROT*p*1.9+.4).b;
    vec3 base=vec3(.23,.21,.18)*(.75+.5*mid);
    // Pink encrusting coralline in broad crusts.
    float coral=smoothstep(.47,.55,big+(mid-.5)*.4);
    base=mix(base,vec3(.62,.32,.38)*(.8+.4*fine),coral*.9);
    // Olive and red turf on the upward faces.
    float turf=smoothstep(.25,.8,n.y);
    if(turf>0.) turf*=smoothstep(.51,.6,three(p*.23+1.3)+(mid-.5)*.3);
    base=mix(base,mix(vec3(.13,.11,.05),vec3(.30,.11,.08),smoothstep(.35,.6,fine)),turf*.8);
    // Orange sponges and colonies of strawberry anemones.
    float sponge=smoothstep(.665,.69,two(p*.19+9.1));
    base=mix(base,vec3(.85,.45,.12)*(.8+.3*fine),sponge);
    float colony=smoothstep(.6,.64,two(p*.15+5.3))*relief, polyp=0.;
    if(colony>0.) polyp=colony*smoothstep(.36,.18,cells(p.xz*26.+p.y*9.).x);
    base=mix(base,vec3(.98,.30,.42),polyp);
    n=normalize(n+vec3(0,polyp*.3,0));
    base*=.35+.65*smoothstep(.02,.09,h);
    rough=.75-.3*coral-.3*polyp;
    return base;
}
vec3 sand(vec3 p,inout vec3 n) {
    float w=texture(noiseTex,p*.3).r;
    float ripple=sin(dot(p.xz,vec2(.8,.6))*8.+w*9.);
    n=normalize(n+vec3(.08*ripple,0.,.06*ripple));
    vec3 c=vec3(.50,.45,.34)*(.75+.35*texture(noiseTex,p*1.7).g)*(.9+.1*ripple);
    // Broken shell, too small to see from further off.
    float near=1.-smoothstep(6.,9.,length(p-camPos.xyz));
    if(near>0.) {
        vec3 cl=cells(p.xz*22.);
        c*=1.-.25*near*smoothstep(.12,.0,cl.x)*step(.7,cl.y);
    }
    return c;
}
void main() {
    vec3 n=normalize(vNormal);
    vec3 v=normalize(camPos.xyz-vWorld);
    vec3 L=sunDir.xyz;
    vec3 albedo;
    float rough=.6, spec=.04;
    int m=vMat;
    if(m==0 || m==1) {
        // Most of the ground is clearly rock or clearly sand, whatever the noise says.
        float r=m==1?1.:vColor.r+(1.-n.y)*1.4;
        if(r>.17 && r<.85) r=smoothstep(.42,.6,r+(fbm3(vWorld*.2)-.5)*.5);
        else r=step(.5,r);
        vec3 nr=n, ns=n, a=vec3(0), b=vec3(0);
        float rr=.8;
        if(r>.001) a=rock(vWorld,nr,rr);
        if(r<.999) b=sand(vWorld,ns);
        albedo=mix(b,a,r);
        n=normalize(mix(ns,nr,r));
        rough=mix(.8,rr,r);
    } else if(m==2) {
        albedo=vec3(.10,.025,.12);
        rough=.3; spec=.1;
    } else {
        albedo=vColor*(.8+.3*texture(noiseTex,vWorld*9.).r);
        vec3 cl=cells(vParam.yz*60.);
        albedo*=1.-.35*smoothstep(.18,.05,cl.x);
        rough=.55;
    }
    float ndl=dot(n,L);
    vec3 sun=sunHere(ndl);
    vec3 col=albedo*(sun*max(ndl,0.)+around(n))+shine(n,v,sun,ndl,rough,spec);
    fragColor=vec4(col*vHaze+vGlow,1.);
}
#endif
)glsl";

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x, v=d.y;
    float m=fbm3(vec3(lp.xy*6.,seed*5.));
    k.rough=.32;
    if(species==0) {
        // Garibaldi: brilliant orange damselfish.
        k.albedo=vec3(1.,.27,.015)*(.82+.3*m);
        k.albedo=mix(k.albedo,vec3(1.,.42,.06),smoothstep(-.3,-.9,v)*.5);
        k.silver=.06; k.scale=.021; k.trans=.08;
        k.albedo*=1.-.25*gill(d,.2,.01);
        k.albedo*=1.-.55*mouthLine(lp,d,.045,.01,-.004,.004);
    } else if(species==1) {
        // California sheephead: males are black, red and black with a white chin.
        bool female=seed<.34;
        vec3 red=vec3(.78,.16,.12)*(.85+.3*m), black=vec3(.03,.025,.03);
        if(female) k.albedo=vec3(.78,.30,.26)*(.85+.3*m);
        else {
            float head=1.-smoothstep(.23,.30,s+.03*v);
            float tail=smoothstep(.60,.67,s-.03*v);
            k.albedo=mix(red,black,max(head,tail));
        }
        float chin=smoothstep(-.15,-.45,v)*(1.-smoothstep(.15,.22,s));
        k.albedo=mix(k.albedo,vec3(.86,.83,.78),chin);
        k.silver=.04; k.scale=.016; k.rough=.36;
        k.albedo*=1.-.6*mouthLine(lp,d,.065,.0,-.012,.004);
    } else if(species==2) {
        // Kelp bass: olive brown with pale blotches.
        vec3 back=vec3(.16,.14,.07), belly=vec3(.62,.58,.42);
        k.albedo=mix(belly,back,smoothstep(-.6,.2,v))*(.75+.45*m);
        vec2 g=vec2(s*14.,v*3.);
        vec2 f=fract(g)-.5;
        float blot=smoothstep(.32,.18,max(abs(f.x),abs(f.y)*1.4))*step(.05,v)*step(.2,s)*step(s,.7)*step(.35,hash12(floor(g)+seed));
        k.albedo=mix(k.albedo,vec3(.58,.55,.40),blot*.7);
        k.silver=.12; k.scale=.014;
        k.albedo*=1.-.6*mouthLine(lp,d,.1,.0,-.025,.005);
        k.albedo*=1.-.3*gill(d,.24,.008);
    } else if(species==3) {
        // Señorita: slender yellow wrasse with a black spot at the tail.
        vec3 back=vec3(.85,.55,.10), belly=vec3(.95,.86,.62);
        k.albedo=mix(belly,back,smoothstep(-.6,.3,v))*(.9+.2*m);
        float spot=smoothstep(.05,.025,length(vec2(s-.765,lp.y*.8)));
        k.albedo=mix(k.albedo,vec3(.02),spot);
        k.silver=.2; k.scale=.012;
        k.albedo*=1.-.5*mouthLine(lp,d,.035,.0,-.004,.003);
    } else if(species==4) {
        // Blacksmith: dusky blue grey with black spots towards the tail.
        vec3 back=vec3(.035,.05,.075), belly=vec3(.20,.24,.28);
        k.albedo=mix(belly,back,smoothstep(-.7,.1,v))*(.85+.3*m);
        vec3 c=cells(vec2(s*30.,v*7.)+seed*3.);
        float spot=smoothstep(.3,.15,c.x)*step(.45,s)*smoothstep(-.1,.3,v);
        k.albedo=mix(k.albedo,vec3(.004),spot);
        k.silver=.15; k.irid=.12; k.scale=.016;
    } else if(species==5) {
        // Giant sea bass: bronze grey with scattered black spots.
        vec3 back=vec3(.09,.09,.085), belly=vec3(.34,.32,.28);
        k.albedo=mix(belly,back,smoothstep(-.7,.0,v))*(.8+.4*m);
        vec3 c=cells(vec2(s*16.,v*4.5)+seed*7.);
        k.albedo=mix(k.albedo,vec3(.01),smoothstep(.28,.15,c.x)*step(.3,c.y)*.85);
        k.silver=.08; k.scale=.011; k.rough=.42;
        k.albedo*=1.-.7*mouthLine(lp,d,.11,.005,-.03,.006);
        k.albedo*=1.-.35*gill(d,.25,.01);
    } else {
        // Jack mackerel.
        vec3 back=vec3(.03,.09,.10)*(.8+.4*m), flank=vec3(.64,.68,.70), belly=vec3(.88,.88,.88);
        k.albedo=mix(mix(belly,flank,smoothstep(-.8,-.2,v)),back,smoothstep(.15,.55,v));
        k.silver=mix(.9,.35,smoothstep(.2,.6,v)); k.irid=.4; k.scale=.01;
        k.albedo*=1.-.25*lateralLine(d,.05,.0);
    }
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float u=d.x, r=d.y;
    float n=fin==4?24.:fin==5?12.:16.;
    float ray=smoothstep(.42,.0,abs(fract(u*n)-.5));
    float edge=1.-smoothstep(.82,1.,r-.06*ray);
    k.alpha=(.65+.3*ray)*edge; k.trans=.5; k.rough=.45;
    if(species==0) {k.albedo=vec3(1.,.30,.025); k.alpha=(.82+.15*ray)*edge;}
    else if(species==1) {
        k.albedo=seed<.34?vec3(.7,.28,.25):vec3(.045,.035,.045);
        if(fin==5) k.albedo=vec3(.6,.14,.11);
    } else if(species==2) {k.albedo=fin==1?vec3(.24,.21,.11):vec3(.45,.40,.18);}
    else if(species==3) {k.albedo=vec3(.9,.72,.28); k.alpha*=.7;}
    else if(species==4) {
        k.albedo=vec3(.05,.07,.10);
        if(fin==1 || fin==2) {vec3 c=cells(vec2(u*30.,r*6.)); k.albedo=mix(k.albedo,vec3(0.),smoothstep(.3,.15,c.x));}
    } else if(species==5) k.albedo=vec3(.08,.08,.075);
    else {k.albedo=vec3(.4,.45,.45); k.alpha*=.6; if(fin==4) k.albedo=vec3(.32,.36,.22);}
}
void eyePaint(inout Skin k,float r) {}
)glsl";

SCAN(tuskfin,"tuskfin")
SCAN(rockfish,"rockfish")
SCAN(girella,"girella")
SCAN(giant_bass,"giant-bass")
SCAN(jack_mackerel,"jack-mackerel")

inline std::vector<Spec> species() {
    std::vector<Spec> out(7);
    {
        Spec& s=out[0]; // Garibaldi
        s.body={{0,.02f,-.02f,.015f},{.04f,.10f,-.07f,.04f},{.10f,.17f,-.13f,.06f},{.20f,.22f,-.18f,.072f},
                {.33f,.235f,-.19f,.074f},{.46f,.22f,-.17f,.065f},{.58f,.16f,-.12f,.048f},{.68f,.09f,-.075f,.03f},
                {.74f,.07f,-.065f,.022f},{.76f,.068f,-.062f,.02f}};
        s.bodyEnd=.76f; s.nose=.03f; s.keel=.35f; s.round=1.9f;
        s.dorsal={.18f,.48f,.07f,.08f,.075f,.3f,.6f,.9f};
        s.dorsal2={.47f,.68f,.09f,.13f,.05f,.45f,.9f,1.2f};
        s.anal={.50f,.68f,.07f,.10f,.04f,.4f,.8f,1.15f};
        s.caudal={.38f,.22f,.32f,2.f,.1f};
        s.pectoral={.26f,-.02f,.13f,.05f,.5f,.25f};
        s.pelvic={.27f,0,.10f,.03f,.3f,.5f};
        s.eyeS=.09f; s.eyeY=.06f; s.eyeR=.034f; s.iris={.85f,.45f,.15f}; s.pupil=.62f;
        s.waves=.9f; s.stiffness=2.4f; s.pivot=.36f; s.amplitude=.8f;
    }
    {
        Spec& s=out[1]; // California sheephead
        s.body={{0,.03f,-.03f,.02f},{.04f,.10f,-.06f,.05f},{.10f,.16f,-.11f,.07f},{.20f,.19f,-.14f,.08f},
                {.35f,.19f,-.14f,.075f},{.50f,.16f,-.12f,.065f},{.62f,.11f,-.085f,.045f},{.72f,.07f,-.06f,.03f},
                {.78f,.06f,-.055f,.024f}};
        s.bodyEnd=.78f; s.nose=.035f; s.keel=.2f;
        s.dorsal={.22f,.70f,.06f,.07f,.07f,.5f,.7f,1.f};
        s.anal={.50f,.72f,.06f,.065f,.05f,.4f,.8f,1.1f};
        s.caudal={.26f,.17f,-.15f,2.f,0};
        s.pectoral={.25f,-.01f,.11f,.04f,.55f,.2f};
        s.pelvic={.27f,0,.07f,.02f,.3f,.5f};
        s.eyeS=.09f; s.eyeY=.07f; s.eyeR=.025f; s.iris={.8f,.15f,.1f}; s.pupil=.6f;
        s.waves=.9f; s.stiffness=2.8f; s.pivot=.38f; s.amplitude=.7f;
        s.scan=scan_tuskfin; s.look.live(1.4f,1.5f);
    }
    {
        Spec& s=out[2]; // Kelp bass
        s.body={{0,.02f,-.025f,.015f},{.05f,.07f,-.06f,.04f},{.12f,.12f,-.10f,.06f},{.25f,.15f,-.12f,.07f},
                {.40f,.14f,-.11f,.065f},{.55f,.11f,-.085f,.05f},{.67f,.065f,-.05f,.032f},{.74f,.05f,-.045f,.024f},
                {.77f,.048f,-.043f,.022f}};
        s.bodyEnd=.77f; s.nose=.025f; s.keel=.2f;
        s.dorsal={.20f,.45f,.06f,.11f,.04f,.25f,.4f,.9f};
        s.dorsal2={.45f,.62f,.07f,.08f,.04f,.3f,.8f,1.1f};
        s.anal={.52f,.64f,.07f,.075f,.03f,.3f,.7f,1.1f};
        s.caudal={.28f,.18f,.12f,1.5f,0};
        s.pectoral={.22f,-.015f,.12f,.04f,.5f,.25f};
        s.pelvic={.24f,0,.09f,.025f,.3f,.5f};
        s.eyeS=.085f; s.eyeY=.04f; s.eyeR=.028f; s.iris={.8f,.7f,.3f}; s.pupil=.6f;
        s.waves=.95f; s.stiffness=2.5f; s.pivot=.37f;
        s.scan=scan_rockfish; s.look=ScanLook::matt(); s.look.live(1.4f,1.4f);
    }
    {
        Spec& s=out[3]; // Señorita
        s.body={{0,.012f,-.012f,.01f},{.04f,.04f,-.035f,.03f},{.10f,.07f,-.06f,.045f},{.25f,.085f,-.072f,.05f},
                {.45f,.08f,-.068f,.048f},{.60f,.06f,-.05f,.036f},{.72f,.04f,-.035f,.024f},{.80f,.032f,-.03f,.02f}};
        s.bodyEnd=.80f; s.nose=.02f;
        s.dorsal={.25f,.72f,.035f,.04f,.035f,.5f,.6f,1.f};
        s.anal={.50f,.72f,.03f,.035f,.03f,.5f,.7f,1.f};
        s.caudal={.20f,.18f,.05f,1.5f,0};
        s.pectoral={.20f,-.01f,.08f,.025f,.5f,.2f};
        s.pelvic={.24f,0,.04f,.015f,.3f,.5f};
        s.eyeS=.07f; s.eyeY=.02f; s.eyeR=.024f; s.iris={.75f,.3f,.15f};
        s.waves=1.f; s.stiffness=2.f; s.pivot=.38f;
        s.rings=28; s.sides=16;
    }
    {
        Spec& s=out[4]; // Blacksmith
        s.body={{0,.02f,-.018f,.014f},{.04f,.08f,-.06f,.035f},{.10f,.14f,-.11f,.055f},{.22f,.18f,-.15f,.065f},
                {.36f,.175f,-.145f,.062f},{.50f,.14f,-.115f,.05f},{.62f,.085f,-.07f,.034f},{.72f,.05f,-.045f,.02f},
                {.76f,.045f,-.04f,.018f}};
        s.bodyEnd=.76f; s.nose=.03f; s.keel=.3f;
        s.dorsal={.20f,.66f,.07f,.10f,.05f,.72f,.6f,1.1f};
        s.anal={.50f,.66f,.08f,.09f,.04f,.3f,.8f,1.1f};
        s.caudal={.36f,.24f,.62f,1.2f,.1f};
        s.pectoral={.25f,-.02f,.13f,.04f,.5f,.25f};
        s.pelvic={.26f,0,.09f,.025f,.3f,.5f};
        s.eyeS=.09f; s.eyeY=.045f; s.eyeR=.032f; s.iris={.25f,.28f,.3f};
        s.waves=.95f; s.stiffness=2.4f; s.pivot=.37f;
        s.scan=scan_girella; s.look.live(1.4f,1.3f);
        s.rings=22; s.sides=14; s.detail=0;
    }
    {
        Spec& s=out[5]; // Giant sea bass
        s.body={{0,.03f,-.035f,.025f},{.05f,.09f,-.08f,.06f},{.12f,.15f,-.14f,.10f},{.25f,.18f,-.165f,.115f},
                {.40f,.175f,-.16f,.11f},{.55f,.14f,-.13f,.09f},{.67f,.09f,-.08f,.06f},{.75f,.07f,-.065f,.045f},
                {.78f,.068f,-.062f,.042f}};
        s.bodyEnd=.78f; s.nose=.03f; s.keel=.1f;
        s.dorsal={.22f,.45f,.06f,.08f,.03f,.25f,.5f,.9f};
        s.dorsal2={.46f,.64f,.08f,.10f,.04f,.3f,.8f,1.1f};
        s.anal={.52f,.64f,.08f,.09f,.035f,.3f,.8f,1.1f};
        s.caudal={.30f,.19f,.02f,1.5f,0};
        s.pectoral={.23f,-.02f,.13f,.045f,.5f,.25f};
        s.pelvic={.24f,0,.09f,.03f,.3f,.5f};
        s.eyeS=.08f; s.eyeY=.05f; s.eyeR=.02f; s.iris={.55f,.45f,.3f};
        s.waves=.9f; s.stiffness=2.6f; s.pivot=.37f; s.amplitude=.8f; s.breath=.009f;
        s.scan=scan_giant_bass; s.look=ScanLook::matt(); s.look.live(1.4f,1.3f);
        s.rings=48; s.sides=30;
    }
    {
        Spec& s=out[6]; // Jack mackerel
        s.body={{0,.014f,-.012f,.009f},{.05f,.05f,-.042f,.032f},{.12f,.078f,-.07f,.046f},{.25f,.092f,-.085f,.053f},
                {.40f,.09f,-.08f,.051f},{.55f,.07f,-.062f,.04f},{.68f,.04f,-.035f,.024f},{.76f,.022f,-.02f,.014f},
                {.80f,.02f,-.018f,.012f}};
        s.bodyEnd=.80f; s.nose=.03f; s.keel=.25f;
        s.dorsal={.30f,.42f,.06f,.07f,.02f,.2f,.5f,1.1f};
        s.dorsal2={.45f,.72f,.03f,.035f,.02f,.1f,.8f,1.1f};
        s.anal={.52f,.72f,.03f,.03f,.02f,.1f,.8f,1.1f};
        s.caudal={.32f,.2f,.75f,1.f,.05f};
        s.pectoral={.18f,-.02f,.10f,.02f,.5f,.25f};
        s.eyeS=.07f; s.eyeY=.015f; s.eyeR=.03f; s.iris={.7f,.7f,.65f};
        s.waves=1.f; s.stiffness=2.8f; s.pivot=.38f;
        s.scan=scan_jack_mackerel; s.look=ScanLook::silvery(); s.look.live(1.6f,1.4f);
        s.rings=16; s.sides=10; s.detail=0;
    }
    return out;
}

inline float vnoise(float x,float z,unsigned seed) {
    int i=int(floorf(x)), j=int(floorf(z));
    float fx=x-i, fz=z-j;
    auto h=[&](int a,int b) {return noise(unsigned(a)*73856093u^unsigned(b)*19349663u^seed);};
    float u=fx*fx*(3-2*fx), v=fz*fz*(3-2*fz);
    return lerpf(lerpf(h(i,j),h(i+1,j),u),lerpf(h(i,j+1),h(i+1,j+1),u),v);
}
inline float rockiness(float x,float z) {
    return sat((vnoise(x*.11f,z*.11f,99)-.38f)*2.2f+(vnoise(x*.4f,z*.4f,5)-.5f)*.5f);
}
inline float ground(float x,float z) {
    float h=-9.2f+1.6f*(vnoise(x*.07f,z*.07f,1)-.5f)+.8f*(vnoise(x*.19f,z*.19f,7)-.5f);
    float r=rockiness(x,z);
    float q=vnoise(x*.45f+z*.2f,z*.45f-x*.2f,23)*2-1, ridge=1-q*q;
    h+=r*(.7f+.7f*(vnoise(x*.9f,z*.9f,13)-.5f)+.35f*(vnoise(x*2.3f,z*2.3f,17)-.5f)+.7f*ridge*ridge);
    return h;
}

struct Stipe {
    std::array<V,9> path; // static centre line, bottom to top
    V at(float y) const {
        if(y<=path[0].y) return path[0];
        for(int i=1;i<9;++i) if(path[i].y>=y) {
            float t=(y-path[i-1].y)/std::max(1e-3f,path[i].y-path[i-1].y);
            return mix(path[i-1],path[i],t);
        }
        return path[8];
    }
};
struct Rock {V c; float r;};

// One plant, drawn only when it is in view. Its shadow has simpler leaves.
struct Plant {Batch mesh,shade; V c; float r; float away; bool distant;};
// A patch of the ground or a boulder.
struct Piece {Batch mesh; V c; float r;};

// Half the size of a PropVertex, as reading them takes a good part of the time.
struct ReefVertex {
    V p;
    uint32_t n;       // ten bits each
    uint8_t color[4]; // and the material
    int16_t a[4];     // from -8 to 8
    explicit ReefVertex(const PropVertex& v):p(v.p) {
        auto ten=[](float f) {return uint32_t(int(lroundf(std::clamp(f,-1.f,1.f)*511)))&1023u;};
        n=ten(v.n.x)|ten(v.n.y)<<10|ten(v.n.z)<<20;
        const float c[]={v.r*255,v.g*255,v.b*255,v.mat},q[]={v.a0,v.a1,v.a2,v.a3};
        for(int i=0;i<4;++i) {
            color[i]=uint8_t(std::clamp(c[i],0.f,255.f)+.5f);
            a[i]=int16_t(lroundf(std::clamp(q[i]/8,-1.f,1.f)*32767));
        }
    }
    static void layout() {
        attrib(0,3,sizeof(ReefVertex),offsetof(ReefVertex,p));
        attrib(1,4,sizeof(ReefVertex),offsetof(ReefVertex,n),GL_INT_2_10_10_10_REV);
        attrib(2,4,sizeof(ReefVertex),offsetof(ReefVertex,color),GL_UNSIGNED_BYTE);
        attrib(3,4,sizeof(ReefVertex),offsetof(ReefVertex,a),GL_SHORT);
    }
};
static_assert(sizeof(ReefVertex)==28);

struct Reef: PropMesh {
    Random rnd{9001};
    std::vector<Plant> plants;
    std::vector<Piece> patches,stones;
    std::vector<unsigned> shade; // simpler triangles for the shadows of the kelp
    int far=0; // 0 to 2: how simply a distant plant is modelled
    std::vector<Rock> rocks;
    std::vector<Stipe> stipes;
    // The triangles of a grid just added, in strips narrow enough for the card to
    // remember the row before, facing the way their normals do.
    Piece grid(unsigned base,int cols,int r0,int r1,int c0,int c1) {
        const int from=indices.size(), wide=12;
        const unsigned row=cols+1;
        V lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
        for(int c=c0;c<c1;c+=wide) for(int i=r0;i<r1;++i) for(int j=c;j<std::min(c+wide,c1);++j) {
            const unsigned k=base+i*row+j;
            for(auto t:{std::array<unsigned,3>{k,k+row,k+1},{k+1,k+row,k+row+1}}) {
                const auto &a=vertices[t[0]],&b=vertices[t[1]],&d=vertices[t[2]];
                if(dot(cross(b.p-a.p,d.p-a.p),a.n+b.n+d.n)<0) std::swap(t[1],t[2]);
                indices.insert(indices.end(),t.begin(),t.end());
                for(V p:{a.p,b.p,d.p}) {
                    lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
                    hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
                }
            }
        }
        return {{from,int(indices.size())-from},(lo+hi)*.5f,length(hi-lo)*.5f};
    }
    static bool cameraZone(float x,float z,float margin) {
        return fabsf(x)<5.8f+margin && z>-3.f-margin && z<2.4f+margin;
    }
    void terrain() {
        const int rows=190, cols=260;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            float t=i/float(rows);
            float z=-7+50*powf(t,1.35f), x=-46+92.f*j/cols;
            float y=ground(x,z), e=.05f;
            V n=unit({ground(x-e,z)-ground(x+e,z),2*e,ground(x,z-e)-ground(x,z+e)});
            add({x,y,z},n,{rockiness(x,z),0,0},0);
        }
        // Patches, each row of them together from one side to the other.
        for(int i=0;i<rows;i+=38) for(int j=0;j<cols;j+=20) patches.push_back(grid(0,cols,i,i+38,j,j+20));
    }
    void boulders() {
        for(int k=0;k<220 && rocks.size()<70;++k) {
            float x=rnd(-34,34), z=rnd(-2,36);
            if(cameraZone(x,z,1.5f)) continue;
            if(rnd()>.25f+rockiness(x,z)) continue;
            float r=rnd(.35f,1.f); r=r*r*2.1f+.3f;
            V c={x,ground(x,z)-r*.3f,z};
            const unsigned base=vertices.size(), from=indices.size();
            const int rings=r>1?22:15;
            boulder(c,{r*rnd(.85f,1.2f),r*rnd(.6f,.85f),r*rnd(.8f,1.1f)},{1,1,1},1,rnd,rings,.8f,7+int(rnd()*4));
            indices.resize(from);
            stones.push_back(grid(base,rings*2,0,rings,0,rings*2));
            rocks.push_back({c,r});
        }
    }
    float top(float x,float z) const {
        float y=ground(x,z);
        for(auto& b:rocks) {
            float dx=x-b.c.x, dz=z-b.c.z, d2=dx*dx+dz*dz;
            if(d2<b.r*b.r*.8f) y=std::max(y,b.c.y+b.r*.62f*sqrtf(1-d2/(b.r*b.r)));
        }
        return y;
    }
    void urchin(V p) {
        // A dark test with a fan of spines.
        for(int i=0;i<=4;++i) for(int j=0;j<=8;++j) {
            cell(i,j,4,8);
            float th=pi*i/4, ph=tau*j/8;
            V d={sinf(th)*cosf(ph),cosf(th),sinf(th)*sinf(ph)};
            add(p+V{d.x*.045f,d.y*.03f,d.z*.045f},d,{0,0,0},2);
        }
        for(int k=0;k<26;++k) {
            V d=rnd.onSphere(); if(d.y<-.2f) d.y=-d.y;
            V side=unit(cross(d,fabsf(d.y)<.9f?V{0,1,0}:V{1,0,0}));
            V base=p+mul(d,V{.04f,.026f,.04f});
            unsigned i0=vertices.size();
            float len=rnd(.05f,.075f);
            add(base+side*.004f,d,{0,0,0},2); add(base-side*.004f,d,{0,0,0},2); add(base+d*len,d,{0,0,0},2);
            indices.insert(indices.end(),{i0,i0+1,i0+2});
        }
    }
    void star(V p,V color) {
        float rot=rnd(0,tau), R=rnd(.09f,.15f);
        unsigned c0=vertices.size();
        add(p+V{0,.025f,0},{0,1,0},color,3,0,0,0);
        const int seg=40;
        for(int j=0;j<=seg;++j) {
            float a=rot+tau*j/seg;
            float arm=powf(fabsf(cosf(2.5f*(a-rot))),1.6f);
            float r=R*(.32f+.68f*arm);
            V q=p+V{cosf(a)*r,.008f,sinf(a)*r};
            add(q,unit({cosf(a)*.5f,1,sinf(a)*.5f}),color,3,0,cosf(a)*r*4,sinf(a)*r*4);
        }
        for(int j=0;j<seg;++j) indices.insert(indices.end(),{c0,c0+1+j+1,c0+1+j});
    }
    void critters() {
        const V colors[]={{.85f,.33f,.06f},{.72f,.10f,.07f},{.45f,.14f,.34f},{.9f,.55f,.12f}};
        for(int k=0;k<400;++k) {
            float x=rnd(-22,22), z=rnd(-1,24);
            if(cameraZone(x,z,.5f)) continue;
            float y=top(x,z);
            if(rockiness(x,z)<.3f && y<=ground(x,z)+.01f) continue;
            if(k%5==0) star({x,y,z},colors[k%4]);
            else urchin({x,y+.02f,z});
        }
    }
    // A single blade with its gas float, attached to the stipe at p.
    void blade(V p,V dir,V out,float len,float width,float weight,float phase,bool canopy) {
        V side=cross(dir,out);
        if(length(side)<.2f) side=cross(dir,V{0,1,0});
        side=unit(side);
        V nrm=cross(side,dir);
        // On distant blades the central fold is finer than a pixel. Keep
        // both moving edges and let the shader supply the corrugations.
        int rows=far==0?8:far==1?4:3, cols=far?1:2;
        const unsigned base=vertices.size();
        // Its shadow makes do with the outline, and the float is too small to show.
        const int outline[]={0,1,3,5,7,8}, steps=far?rows:5;
        for(int i=0;i<steps;++i) {
            const unsigned a=base+(far?i:outline[i])*(cols+1), b=base+(far?i+1:outline[i+1])*(cols+1), w=cols;
            shade.insert(shade.end(),{a,b,a+w,a+w,b,b+w});
        }
        for(int i=0;i<=rows;++i) {
            float u=i/float(rows);
            V c=p+dir*(len*u)+out*(len*(canopy?.0f:.1f)*u*u)+current*(len*(canopy?.1f:.3f)*u*u);
            if(canopy) c.y-=len*.12f*u*u;
            float w=width*ease(u*6.f+.15f)*(1-.85f*ease((u-.55f)/.45f));
            for(int j=0;j<=cols;++j) {
                cell(i,j,rows,cols);
                float a=2.f*j/cols-1;
                V q=c+side*(w*a)+nrm*(.014f*sinf(u*22+phase)*a*a);
                add(q,nrm,{0,0,0},11,weight,u,a,phase);
            }
        }
        if(far) return;
        // The pneumatocyst at the base of the blade.
        for(int i=0;i<=3;++i) for(int j=0;j<=5;++j) {
            cell(i,j,3,5);
            float th=pi*i/3, ph=tau*j/5;
            V d=dir*cosf(th)+(side*cosf(ph)+nrm*sinf(ph))*sinf(th);
            add(p+dir*(-.01f)+mul(d,V{1,1,1})*.016f+dir*(.012f*cosf(th)),d,{0,0,0},12,weight,0,0,phase);
        }
    }
    V current=unit(V{1,0,.35f});
    void plant(V base,int stems) {
        // Holdfast: a tangle of short haptera.
        for(int k=0;k<10;++k) {
            float a=k*2.4f+rnd(0,.5f), r=rnd(.12f,.28f);
            V end=base+V{cosf(a)*r,-.05f,sinf(a)*r};
            tube(base+V{0,.18f,0},base+V{cosf(a)*r*.6f,.12f,sinf(a)*r*.6f},end,
                 [](float t){return .025f*(1-.6f*t);},5,5,{0,0,0},13,0,0,rnd(0,tau));
        }
        float lean=atan2f(current.z,current.x)+rnd(-1.2f,1.2f);
        for(int s=0;s<stems;++s) {
            V b=base+V{rnd(-.12f,.12f),.15f,rnd(-.12f,.12f)};
            float height=-.22f-b.y;
            V drift=V{cosf(lean),0,sinf(lean)}*rnd(.6f,2.4f)+V{rnd(-.4f,.4f),0,rnd(-.4f,.4f)};
            float phase=rnd(0,tau), wig=rnd(0,tau);
            float r0=rnd(.011f,.016f);
            float canopy=rnd(1.5f,4.f);
            V cdir=unit(V{drift.x,0,drift.z}+V{rnd(-.5f,.5f),0,rnd(-.5f,.5f)});
            auto path=[&](float t) {
                // t in [0,1] rises to the surface, then [1,1+c] lies on it.
                if(t<=1) {
                    float e=powf(t,1.6f);
                    return b+drift*e+V{0,height*t,0}+V{sinf(t*7+wig)*.12f,0,cosf(t*5+wig)*.12f}*sinf(pi*t);
                }
                V top=b+drift+V{0,height,0};
                float u=(t-1)*canopy;
                return top+cdir*u+V{sinf(u*2+wig)*.15f,-.04f*sinf(u*3.f),0};
            };
            Stipe st;
            for(int i=0;i<9;++i) st.path[i]=path(i/8.f);
            stipes.push_back(st);
            float total=1+1.f;
            int rows=(int(height*3.2f)+12)/(1+far), sides=far?3:5;
            const unsigned foot=vertices.size(), around=sides+1;
            for(int i=0;i<rows;i+=2) for(int j=0;j<sides;++j) {
                const unsigned a=foot+i*around+j, b=foot+std::min(i+2,rows)*around+j;
                shade.insert(shade.end(),{a,b,a+1,a+1,b,b+1});
            }
            for(int i=0;i<=rows;++i) {
                float t=total*i/rows;
                V p=path(t), d=unit(path(t+.01f)-p);
                V u=unit(cross(d,fabsf(d.y)<.9f?V{0,1,0}:V{1,0,0})), w=cross(u,d);
                float weight=std::min(1.f,t);
                for(int j=0;j<=sides;++j) {
                    cell(i,j,rows,sides);
                    float a=tau*j/sides;
                    V rad=u*cosf(a)+w*sinf(a);
                    add(p+rad*r0,rad,{0,0,0},10,weight,t,0,phase);
                }
            }
            int n=int(height/(far==2?.42f:.26f));
            const float broad=far==2?1.45f:1;
            for(int k=1;k<n;++k) {
                float t=(k+rnd(-.2f,.2f))/n;
                V p=path(t), d=unit(path(t+.01f)-p);
                float a=k*2.39996f+phase;
                V out=unit(V{cosf(a),0,sinf(a)});
                V dir=unit(d*.75f+out*.45f+current*.55f);
                blade(p+out*r0,dir,out,rnd(.75f,1.3f)*(.6f+.4f*t),rnd(.07f,.12f)*broad,t,rnd(0,tau),false);
            }
            int m=int(canopy/(far==2?.42f:.28f));
            for(int k=0;k<m;++k) {
                float t=1+(k+.5f)/m;
                V p=path(t), d=unit(path(t+.01f)-p);
                V out=unit(cross(d,{0,1,0}))*(k%2?1.f:-1.f);
                V dir=unit(d*.5f+out*.8f+V{0,-.15f,0});
                blade(p,dir,out,rnd(.55f,.9f),rnd(.08f,.13f)*broad,1,rnd(0,tau),true);
            }
        }
    }
    void forest(float width) {
        shade.clear();
        std::vector<V> placed;
        for(int k=0;k<4000 && placed.size()<76;++k) {
            float x=std::clamp(rnd(-24,24)*width,-40.f,40.f), z=rnd(-3,34);
            if(cameraZone(x,z,1.4f)) continue;
            // Keep a loose clearing in the middle of the view.
            if(z>2 && z<16 && fabsf(x)<2+.35f*z && rnd()<.7f) continue;
            if(rnd()>.35f+rockiness(x,z)) continue;
            bool ok=true;
            for(auto& p:placed) {float dx=p.x-x,dz=p.z-z; if(dx*dx+dz*dz<4.8f) ok=false;}
            if(!ok) continue;
            V base={x,top(x,z)-.05f,z};
            placed.push_back(base);
            // The camera stays near the origin, so distance settles the detail.
            float away=sqrtf(x*x*.6f+z*z);
            far=away<10?0:away<19?1:2;
            int from=indices.size(), dark=shade.size();
            plant(base,4+int(rnd()*5.f));
            plants.push_back({{from,int(indices.size())-from},{dark,int(shade.size())-dark},
                              base+V{0,-base.y*.5f,0},-base.y*.5f+2.5f,away,far>0});
            far=0;
        }
    }
    void understory() {
        for(int k=0;k<90;++k) {
            float x=rnd(-20,20), z=rnd(0,22);
            if(cameraZone(x,z,.5f) || rockiness(x,z)<.35f) continue;
            V p={x,top(x,z),z};
            float ph=rnd(0,tau);
            int blades=5+int(rnd()*5);
            for(int b=0;b<blades;++b) {
                float a=b*2.4f+ph;
                V out={cosf(a),0,sinf(a)};
                blade(p,unit(V{0,1,0}+out*rnd(.4f,.9f)),out,rnd(.25f,.5f),rnd(.05f,.09f),.18f,rnd(0,tau),false);
            }
        }
    }
    // Everything nearest first, so what is behind needn't be shaded, and
    // neighbours in the list side by side, to go to the card together.
    GLuint finish() {
        std::sort(stones.begin(),stones.end(),[](const Piece& a,const Piece& b) {return length(a.c-V{0,-6,0})<length(b.c-V{0,-6,0});});
        std::sort(plants.begin(),plants.end(),[](const Plant& a,const Plant& b) {return a.away<b.away;});
        Mesh<ReefVertex> out;
        out.vertices.reserve(vertices.size());
        for(auto& v:vertices) out.vertices.emplace_back(v);
        auto& to=out.indices;
        auto move=[&](Batch& b,const std::vector<unsigned>& from) {
            const int start=to.size();
            to.insert(to.end(),from.begin()+b.start,from.begin()+b.start+b.count);
            b.start=start;
        };
        for(auto& p:patches) move(p.mesh,indices);
        for(auto& p:stones) move(p.mesh,indices);
        move(small,indices); move(leaves,indices);
        for(auto& p:plants) move(p.mesh,indices);
        for(auto& p:plants) move(p.shade,shade);
        return out.upload();
    }
    Batch small{0,0},leaves{0,0}; // urchins and stars, and the low kelp
};

// Draws those the test picks, joining any that follow on from each other.
template<class T,class F> void drawPicked(const std::vector<T>& list,Batch T::*mesh,F pick) {
    Batch run{0,0};
    for(auto& p:list) if(pick(p)) {
        const Batch& b=p.*mesh;
        if(run.count && run.start+run.count==b.start) {run.count+=b.count; continue;}
        if(run.count) run.draw();
        run=b;
    }
    if(run.count) run.draw();
}

// The relief of the rock is made of two noises. This keeps each in a texture
// of its own together with its slope, which otherwise takes four looks at the
// noise volume for every one of these. Returns the scale of the slopes.
inline std::array<float,2> bakeRelief(int unit) {
    constexpr int n=64;
    std::vector<uint8_t> volume(n*n*n*4),out(n*n*n*4);
    glActiveTexture(GL_TEXTURE2);
    glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,volume.data());
    // Which octaves, how far apart the looks are in texels, as in reefFS.
    const struct {float r,g,b,apart;} kinds[]={{.667f,.333f,0,1},{.286f,.143f,.571f,.0384f*n}};
    std::array<float,2> scale{};
    std::vector<float> value(n*n*n);
    std::vector<V> slope(n*n*n);
    for(int k=0;k<2;++k) {
        auto& kind=kinds[k];
        for(size_t i=0;i<value.size();++i) value[i]=(volume[i*4]*kind.r+volume[i*4+1]*kind.g+volume[i*4+2]*kind.b)/255;
        auto look=[&](V q) {
            const float x=floorf(q.x),y=floorf(q.y),z=floorf(q.z);
            const int i=int(x)+n,j=int(y)+n,l=int(z)+n;
            auto at=[&](int a,int b,int c) {return value[(((l+c)%n)*n+(j+b)%n)*n+(i+a)%n];};
            auto plane=[&](int c) {return lerpf(lerpf(at(0,0,c),at(1,0,c),q.x-x),lerpf(at(0,1,c),at(1,1,c),q.x-x),q.y-y);};
            return lerpf(plane(0),plane(1),q.z-z);
        };
        const V ways[]={{1,-1,-1},{-1,-1,1},{-1,1,-1},{1,1,1}};
        V steps[4];
        // The columns of ROT in the shader.
        for(int w=0;w<4;++w) steps[w]=(V{0,.80f,.60f}*ways[w].x+V{-.80f,.36f,-.48f}*ways[w].y+V{-.60f,-.48f,.64f}*ways[w].z)*kind.apart;
        float most=0;
        for(int z=0,i=0;z<n;++z) for(int y=0;y<n;++y) for(int x=0;x<n;++x,++i) {
            V g{};
            for(int w=0;w<4;++w) g=g+ways[w]*look(V{float(x),float(y),float(z)}+steps[w]);
            slope[i]=g*(n/(4*kind.apart));
            most=std::max({most,fabsf(slope[i].x),fabsf(slope[i].y),fabsf(slope[i].z)});
        }
        scale[k]=2*most;
        for(size_t i=0;i<value.size();++i) {
            const float c[]={.5f+slope[i].x/scale[k],.5f+slope[i].y/scale[k],.5f+slope[i].z/scale[k],value[i]};
            for(int j=0;j<4;++j) out[i*4+j]=uint8_t(std::clamp(c[j],0.f,1.f)*255+.5f);
        }
        GLuint t;
        glGenTextures(1,&t);
        glActiveTexture(GL_TEXTURE0+unit+k);
        glBindTexture(GL_TEXTURE_3D,t);
        glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,n,n,n,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        for(GLenum w:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T,GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_3D,w,GL_REPEAT);
        glGenerateMipmap(GL_TEXTURE_3D);
    }
    return scale;
}

class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Camera cam;
    Water water;
    Shader reefShader,reefShadow,reefDepth,kelpNear,kelpFar;
    GLuint reefVAO=0,softTex=0,softFBO=0;
    std::vector<Piece> terrain,rocks;
    Batch small,leaves;
    std::vector<Plant> plants;
    World world;
    std::vector<Explorer> residents;
    Shoal smiths,jacks;
    double simulated=0,previous=0;
    float night=0,target=0;
    static constexpr float step=1.f/60;
    // Glides slowly through a clearing among the stipes.
    void place(double t,Camera& c) const {
        const double ft=t;
        V eye={3.6f*sinf(ft*.013f)+1.3f*sinf(ft*.031f+1),-6.3f+.4f*sinf(ft*.017f),-.4f+1.6f*sinf(ft*.009f+2)};
        float yaw=.16f*sinf(ft*.011f+.5f)+.22f*sinf(ft*.0047f);
        float pitch=.07f+.04f*sinf(ft*.019f);
        c.look(eye,eye+V{sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)});
    }
    // The swell that sways the kelp carries the fish with it.
    static V surge(V p,double t) {
        const float w=sat((p.y+9)/9); const double x=t;
        return V{.62f*sinf(x*.42f+.8f+p.x*.03f)+.18f*sinf(x*.97f+3+p.z*.05f),0,
                 .30f*sinf(x*.33f+1.9f+p.x*.04f)+.10f*cosf(x*.81f+5)}*(w*w);
    }
    // Leave room for the camera and stay below the surface.
    V polite(const Swimmer& s,const Camera& c) const {
        V f{};
        V d=s.p-c.pos; float l=length(d), r=1.1f+s.size*1.1f;
        if(l<r) f=f+d*((r-l)*1.6f/std::max(l,.05f));
        if(s.p.y>-1.3f) f.y-=(s.p.y+1.3f)*2;
        return f;
    }
    void live(Explorer& e,double t,const Camera& c) {
        Swimmer& s=e.s;
        V want=e.wish(world,t,[&](const World::Feature& f) {
            // Prefer places in view, at a distance where the fish shows well.
            V d=f.c-c.pos;
            float z=dot(d,c.fwd), x=fabsf(dot(d,c.right));
            if(z<1.6f || z>22) return .0f;
            float in=1-sat((x-c.halfWidth(z)*.8f)/2), near=s.size>1?1-fabsf(z-7)/12:1-sat((z-2.5f-s.size*8)/5);
            float size=s.size>1?sat(f.r):f.r>.45f?1:.45f;
            return (.02f+in)*(.05f+std::max(0.f,near))*size;
        });
        want=want+polite(s,c);
        for(auto& o:residents) if(&o!=&e) want=want+giveWay(s,o.s);
        want=world.guide(s,want,step);
        s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
    }
    void advance(double t) {
        Camera c=cam;
        place(t,c);
        for(auto& r:residents) live(r,t,c);
        const double ft=t;
        auto herd=[&](Shoal& shoal,V centre,V radius,float mill) {
            shoal.step(world,step,[&](Swimmer& s,size_t) {
                V rel=s.p-centre;
                float out=length(V{rel.x/radius.x,rel.y/radius.y,rel.z/radius.z});
                V go=unit(cross({0,1,0},rel))*(shoal.speed*mill);
                if(out>1) go=go-rel*(std::min(1.2f,out-1)*shoal.speed*1.6f/std::max(length(rel),.1f));
                go=go+V{sinf(ft*.3f+s.seed*40),.35f*sinf(ft*.37f+s.seed*70),cosf(ft*.23f+s.seed*50)}*(shoal.speed*.16f);
                // The large fish part the shoals.
                for(auto& r:residents) if(r.s.size>.9f) {
                    V d=s.p-r.s.p; float l=length(d), m=r.s.size*.9f+.5f;
                    if(l<m) {go=go+d*((m-l)*2.4f/std::max(l,.05f)); s.startle(.55f*(1-l/m)+.2f);}
                }
                return go+polite(s,c);
            });
        };
        // Blacksmith hang in the clearing picking plankton. The jacks tour the
        // forest: through the clearing, off among the far plants, and back.
        V see=c.pos+c.fwd*8.f;
        float half=c.halfWidth(8);
        herd(smiths,{see.x+half*.45f*sinf(ft*.021f+1),-4.7f+.6f*sinf(ft*.03f),see.z+1.6f*sinf(ft*.017f)},{2.2f,1.1f,1.7f},.12f);
        float a=ft*.075f;
        herd(jacks,{c.pos.x+(half+3.5f)*sinf(a),-4.6f+.9f*sinf(ft*.041f),10.5f-5.f*cosf(a*2+.6f)},{2.3f,.9f,1.5f},.02f);
        simulated+=step;
    }
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(2048);
        // The light shafts look all over the shadow map. They are too soft to
        // tell it from a small copy, which the card can keep at hand.
        ShadowMap::depthTarget(shadow.size/4,softTex,softFBO,true);
        glBindTexture(GL_TEXTURE_2D,shadow.tex);
        water.sunAir=unit({-.12f,.80f,.58f});
        water.init(palette,"#define SHAFT_STEPS 10");
        kit.init(species(),water.env.c_str(),paint);
        const std::string rock=std::string(litFS)+reefFS, leaf=std::string(litFS)+kelpFS;
        reefShader.build(water.env.c_str(),"",reefVS,rock.c_str(),"reef");
        reefDepth.build(water.env.c_str(),"#define DEPTH_PASS",reefVS,rock.c_str(),"reef depth");
        reefShadow.build(water.env.c_str(),"#define SHADOW_PASS",reefVS,rock.c_str(),"reef shadow");
        kelpNear.build(water.env.c_str(),"",reefVS,leaf.c_str(),"kelp");
        kelpFar.build(water.env.c_str(),"#define DISTANT",reefVS,leaf.c_str(),"distant kelp");
        const auto slopes=bakeRelief(14);
        reefShader.use();
        reefShader.set("broadTex",14); reefShader.set("fineTex",15);
        reefShader.set("slopes",slopes[0],slopes[1]);
        cam.aspect=float(w)/h;
        cam.fovy=fitFov(46,cam.aspect);
        cam.far=70;
        float width=std::clamp(cam.halfWidth(20)/15.f,1.f,1.7f);
        {
            Reef reef;
            reef.terrain();
            reef.boulders();
            auto part=[&](Batch& b,auto make) {b.start=reef.indices.size(); make(); b.count=int(reef.indices.size())-b.start;};
            part(reef.small,[&] {reef.critters();});
            part(reef.leaves,[&] {reef.understory();});
            reef.forest(width);
            plants=reef.plants;
            std::sort(plants.begin(),plants.end(),[](const Plant& p,const Plant& q) {return p.c.z<q.c.z;});
            // The fish see the ground, every rock and every stem.
            world.init({-40,-11,-5},{40,0,36},.25f,1.f);
            world.floor(ground);
            for(auto& r:reef.rocks) {
                world.ellipsoid(r.c,{r.r*1.08f,r.r*.76f,r.r});
                if(r.r>.4f && r.c.z<24) world.features.push_back({r.c+V{0,r.r*.3f,0},r.r,r.r*.55f});
            }
            for(auto& st:reef.stipes) for(int i=0;i<8;++i) world.capsule(st.path[i],st.path[i+1],.09f,.09f);
            for(auto& p:plants) if(p.c.z<24) world.features.push_back({V{p.c.x,-6.2f,p.c.z},.45f,1.6f});
            reefVAO=reef.finish();
            plants=reef.plants; terrain=reef.patches; rocks=reef.stones;
            small=reef.small; leaves=reef.leaves;
#ifdef REEF_TEST
            fprintf(stderr,"Reef: %zu vertices, %zu triangles, %zu stipes\n",
                    reef.vertices.size(),reef.indices.size()/3,reef.stipes.size());
#endif
        }
        Random rnd(77);
        place(0,cam);
        const float wide=cam.halfWidth(8);
        auto resident=[&](int sp,int count,float size,float speed,float pause,Gait gait,float gap,float low,float high) {
            for(int i=0;i<count;++i) {
                Explorer e;
                Swimmer& s=e.s;
                s.species=sp;
                s.size=size*rnd(.85f,1.15f);
                s.seed=rnd();
                s.phase=rnd(0,tau);
                s.gait=gait;
                s.cruise=e.speed=speed*rnd(.85f,1.2f);
                s.maxTurn=sp==5?.55f:sp==3?2.6f:1.8f;
                s.accel=speed*2.2f;
                s.maxPitch=.6f;
                s.girth=sp==0?.12f:sp==5?.15f:.10f;
                e.pause=pause; e.gap=gap; e.low=low; e.high=high;
                e.graze=sp==1?.5f:sp==0?.25f:0;
                e.loop=sp==0?1.6f:1;
                for(int k=0;k<30;++k) {
                    float z=rnd(3.f,12.f);
                    s.p=cam.pos+V{rnd(-1,1)*wide*z/8,rnd(-1.8f,1.6f),z};
                    if(world.at(s.p)>s.size*.6f) break;
                }
                s.v=unit(V{rnd(-1,1),0,rnd(-1,1)})*(speed*.6f);
                s.fwd=unit(s.v);
                residents.push_back(e);
            }
        };
        const float crowd=std::clamp(wide/6.f,.6f,2.f);
        auto some=[&](int n) {return std::max(1,int(n*crowd+.5f));};
        Gait picker; picker.coast=.75f; picker.row=1.2f; picker.idle=.25f; picker.supple=1.2f; picker.fly=1.6f;
        Gait cruiser; cruiser.coast=.5f; cruiser.lean=.4f;
        Gait wrasse; wrasse.coast=.9f; wrasse.row=1.5f; wrasse.idle=.15f; wrasse.stride=.8f; wrasse.fly=2.4f;
        Gait giant; giant.coast=.6f; giant.lean=.5f; giant.idle=.22f; giant.row=.6f; giant.stride=.6f;
        resident(5,1,2.f,.55f,.12f,giant,.45f,.55f,1.1f);
        resident(1,some(4),.6f,.42f,.55f,wrasse,.35f,.55f,1.f);
        resident(0,some(9),.31f,.32f,.45f,picker,.45f,.5f,1.15f);
        resident(2,some(5),.48f,.36f,.35f,cruiser,.5f,.7f,1.25f);
        resident(3,some(16),.2f,.42f,.2f,wrasse,.9f,.45f,1.3f);
        auto fill=[&](Shoal& shoal,int species,int n,V at,V spread,float a,float b) {
            for(int i=0;i<n;++i) {
                Swimmer s;
                s.species=species; s.size=rnd(a,b); s.seed=rnd(); s.phase=rnd(0,tau);
                s.p=at+V{rnd(-1,1)*spread.x,rnd(-1,1)*spread.y,rnd(-1,1)*spread.z};
                s.v=V{1,0,rnd(-.2f,.2f)}*(shoal.speed*.8f);
                s.fwd=unit(s.v);
                s.maxTurn=2.8f; s.accel=shoal.speed*3; s.girth=species==4?.10f:.07f;
                s.gait.coast=species==4?.85f:.45f; s.gait.lean=.25f; s.gait.fly=species==4?1.5f:0;
                shoal.fish.push_back(s);
            }
        };
        smiths.speed=.34f; smiths.space=1.7f; smiths.sight=5; smiths.align=.5f; smiths.cohere=.25f;
        jacks.speed=1.05f; jacks.space=1.0f; jacks.sight=4.5f; jacks.align=1.5f; jacks.cohere=.5f;
        fill(smiths,4,some(80),{1.5f,-4.7f,8},{2,1,1.6f},.17f,.24f);
        fill(jacks,6,some(130),{-7,-4.6f,9},{3,.8f,1.4f},.28f,.35f);
        while(simulated<8) advance(simulated);  // settle in before the first frame
        simulated=0;
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
#ifdef __GLIBC__
        malloc_trim(0);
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
        auto drawn=[&](const Swimmer& s) {
            FishInstance f=s.instance(ahead);
            V d=surge(s.p,t);
            f.px+=d.x; f.pz+=d.z;
            return f;
        };
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e);
            const Swimmer& s=k<int(residents.size())?residents[k].s:smiths.fish[0];
            V side=unit(cross(s.fwd,{0,1,0})), at=s.p+surge(s.p,t);
            cam.look(at-side*(s.size*1.7f)+V{0,s.size*.15f,0},at);
        }
#endif
        // The light covers a fixed part of the forest, so shadows of the still
        // things need drawing only once.
        V sun=water.sunWater();
        shadow.aim(sun,{0,-9,13},26,26,40);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        // The larger fish stir up glowing plankton at night.
        for(int i=0;i<6;++i) {
            const Swimmer& s=residents[i].s;
            V at=s.p+surge(s.p,t);
            frame.user(1+i,at-s.fwd*(s.size*.45f),.25f+s.size*.9f);
        }
        water.drift(frame,t);
        frame.upload();

        kit.begin(cam,pipe.H);
        for(auto& r:residents) kit.add(r.s.species,drawn(r.s));
        for(auto& s:smiths.fish) kit.add(4,drawn(s));
        for(auto& s:jacks.fish) kit.add(6,drawn(s));
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        const auto all=[](const Piece&) {return true;};
        if(shadow.beginStatic()) {
            reefShadow.use();
            glBindVertexArray(reefVAO);
            drawPicked(terrain,&Piece::mesh,all); drawPicked(rocks,&Piece::mesh,all);
            small.draw(); leaves.draw();
        }
        shadow.beginDynamic();
        reefShadow.use();
        glBindVertexArray(reefVAO);
        // Sunlight comes from ahead: plants well behind the view shade nothing in it.
        drawPicked(plants,&Plant::shade,[&](const Plant& p) {return cam.sees(p.c,p.r+4);});
        kit.draw(true);
        GPU_MARK("shadow");

        pipe.beginScene();
        kit.draw(false);
        GPU_MARK("fish");
        glBindVertexArray(reefVAO);
        const auto seen=[&](const Piece& p) {return cam.sees(p.c,p.r);};
        // The rock is costly to shade, so settle first what is hidden.
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        glEnable(GL_CULL_FACE);
        reefDepth.use();
        drawPicked(rocks,&Piece::mesh,seen); drawPicked(terrain,&Piece::mesh,seen);
        glDisable(GL_CULL_FACE);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        GPU_MARK("prepass");
        kelpNear.use();
        leaves.draw();
        drawPicked(plants,&Plant::mesh,[&](const Plant& p) {return !p.distant && cam.sees(p.c,p.r);});
        kelpFar.use();
        drawPicked(plants,&Plant::mesh,[&](const Plant& p) {return p.distant && cam.sees(p.c,p.r);});
        GPU_MARK("kelp");
        reefShader.use();
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_CULL_FACE);
        drawPicked(rocks,&Piece::mesh,seen); drawPicked(terrain,&Piece::mesh,seen);
        glDisable(GL_CULL_FACE);
        small.draw();
        glDepthFunc(GL_LESS);
        GPU_MARK("reef");
        water.drawBackground(pipe);
        GPU_MARK("background");
        water.drawParticles(pipe,6000,night>0?500:0);
        GPU_MARK("particles");
        const int size=shadow.size, soft=size/4;
        glBindFramebuffer(GL_READ_FRAMEBUFFER,shadow.fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,softFBO);
        glBlitFramebuffer(0,0,size,size,0,0,soft,soft,GL_DEPTH_BUFFER_BIT,GL_NEAREST);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D,softTex);
        // The finest ripples are lost in the shafts too.
        glActiveTexture(GL_TEXTURE0);
        glTexParameterf(GL_TEXTURE_2D,GL_TEXTURE_MIN_LOD,1);
        pipe.volume(water.volume);
        glActiveTexture(GL_TEXTURE0);
        glTexParameterf(GL_TEXTURE_2D,GL_TEXTURE_MIN_LOD,-1000);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D,shadow.tex);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.15f,4.6f,night);
        g.bloom=lerpf(.05f,.08f,night);
        g.vignette=.34f;
        g.saturation=lerpf(1.1f,.8f,night);
        g.tint=V{1.1f,.98f,.95f};
        g.contrast=1.05f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace kelp
using kelp::Scene;
