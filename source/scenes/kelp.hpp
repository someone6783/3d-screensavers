#pragma once
// A Californian kelp forest. Giant kelp rises from a rocky reef to a
// floating canopy; garibaldi, sheephead, kelp bass, señoritas and a giant
// sea bass live among the stipes, with blacksmith and jack mackerel shoals.
#include "water.hpp"

namespace kelp {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.30,.068,.070);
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
layout(location=3) in vec4 aParam;
out vec3 vWorld,vNormal,vColor;
out vec4 vParam;
flat out int vMat;
vec3 surge(vec3 p,float w,float ph) {
    float t=TIME;
    vec2 s=vec2(.62*sin(t*.42+ph*.25+p.x*.03)+.22*sin(t*.97+ph+p.z*.05),
                .30*sin(t*.33+ph*.6+p.x*.04)+.12*cos(t*.81+ph*1.7));
    return vec3(s.x,0.,s.y)*(w*w);
}
void main() {
    vec3 p=aPos, n=aNormal;
    int m=int(aColor.w+.5);
    if(m>=10) {
        p+=surge(aPos,aParam.x,aParam.w);
        if(m==11) {
            float u=aParam.y;
            p+=n*(sin(TIME*2.1+aParam.w*5.+u*6.)*.045*u*u);
            p.y-=.0;
        }
    }
    vWorld=p;
    vNormal=n;
    vColor=aColor.rgb;
    vParam=aParam;
    vMat=m;
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto reefFS=R"glsl(
in vec3 vWorld,vNormal,vColor;
in vec4 vParam;
flat in int vMat;
#ifdef SHADOW_PASS
void main() {}
#else
out vec4 fragColor;
// Rough reef rock with coralline algae, turf, sponges and anemones. Value
// noise is summed over rotated octaves so that no lattice grain shows.
const mat3 ROT=mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
float rfbm(vec3 p,int oct) {
    float f=0.,a=.5,w=0.;
    for(int i=0;i<oct;++i) {f+=a*texture(noiseTex,p).g; w+=a; p=ROT*p*2.07+.13; a*=.5;}
    return f/w;
}
float rockHeight(vec3 p) {
    float ridge=1.-abs(rfbm(p*.21,2)*2.-1.);
    return ridge*ridge*.12+rfbm(p*.8,3)*.05+texture(noiseTex,ROT*p*2.9).r*.01;
}
vec3 rock(vec3 p,inout vec3 n,out float rough) {
    const float e=.012;
    const vec3 k1=vec3(1,-1,-1),k2=vec3(-1,-1,1),k3=vec3(-1,1,-1),k4=vec3(1,1,1);
    float h1=rockHeight(p+k1*e),h2=rockHeight(p+k2*e),h3=rockHeight(p+k3*e),h4=rockHeight(p+k4*e);
    vec3 g=(k1*h1+k2*h2+k3*h3+k4*h4)/(4.*e);
    float h=(h1+h2+h3+h4)*.25;
    n=normalize(n-(g-n*dot(g,n)));
    float big=rfbm(p*.11+3.1,3), mid=rfbm(p*.37+7.7,2), fine=texture(noiseTex,ROT*p*1.9+.4).b;
    vec3 base=vec3(.23,.21,.18)*(.75+.5*mid);
    // Pink encrusting coralline in broad crusts.
    float coral=smoothstep(.47,.55,big+(mid-.5)*.4);
    base=mix(base,vec3(.62,.32,.38)*(.8+.4*fine),coral*.9);
    // Olive and red turf on the upward faces.
    float turf=smoothstep(.25,.8,n.y)*smoothstep(.51,.6,rfbm(p*.23+1.3,3)+(mid-.5)*.3);
    base=mix(base,mix(vec3(.13,.11,.05),vec3(.30,.11,.08),smoothstep(.35,.6,fine)),turf*.8);
    // Orange sponges and colonies of strawberry anemones.
    float sponge=smoothstep(.665,.69,rfbm(p*.19+9.1,2));
    base=mix(base,vec3(.85,.45,.12)*(.8+.3*fine),sponge);
    float colony=smoothstep(.6,.64,rfbm(p*.15+5.3,2));
    vec3 cl=cells(p.xz*26.+p.y*9.);
    float polyp=colony*smoothstep(.36,.18,cl.x);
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
    vec3 cl=cells(p.xz*22.);
    c*=1.-.25*smoothstep(.12,.0,cl.x)*step(.7,cl.y);
    return c;
}
void main() {
    vec3 n=normalize(vNormal);
    vec3 v=normalize(camPos.xyz-vWorld);
    vec3 L=sunDir.xyz;
    vec3 albedo;
    float rough=.6, trans=0., spec=.04;
    int m=vMat;
    if(m==0 || m==1) {
        float r=m==1?1.:smoothstep(.42,.6,vColor.r+(fbm3(vWorld*.2)-.5)*.5+(1.-n.y)*1.4);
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
    } else if(m==3) {
        albedo=vColor*(.8+.3*texture(noiseTex,vWorld*9.).r);
        vec3 cl=cells(vParam.yz*60.);
        albedo*=1.-.35*smoothstep(.18,.05,cl.x);
        rough=.55;
    } else {
        if(dot(n,v)<0.) n=-n;
        float u=vParam.y, across=vParam.z;
        if(m==11) {
            // Blades: golden olive, lighter and thinner towards the tip, with
            // a corrugated surface running along their length.
            float corr=sin(across*9.4+u*3.+vParam.w*7.);
            albedo=vec3(.42,.27,.06)*(.75+.25*u)*(.9+.12*corr);
            albedo*=1.-.25*smoothstep(.7,1.,abs(across));
            n=normalize(n+cross(n,vec3(0,1,0))*corr*.12);
            trans=1.; rough=.38; spec=.05;
        } else if(m==12) {
            albedo=vec3(.40,.31,.09); rough=.25; spec=.08; trans=.5;
        } else if(m==10) {
            albedo=vec3(.28,.18,.05); rough=.4; trans=.2;
        } else {
            albedo=vec3(.20,.16,.08); rough=.6;
        }
    }
    float ndl=dot(n,L);
    float sh=shadowAt(vWorld,.0007+.0015*(1.-abs(ndl)));
    vec3 sun=sunLight(vWorld)*sh;
    vec3 col=albedo*(sun*max(ndl,0.)+ambientLight(n,vWorld));
    if(trans>0.) {
        // Sunlight passing through the thin blades glows amber.
        float through=max(-ndl,0.)*(.35+.65*pow(max(dot(-v,L),0.),3.));
        col+=vec3(2.,.75,.12)*albedo*2.6*sun*through*trans;
    }
    vec3 h=normalize(L+v);
    float a=rough*rough, a2=a*a, nh=max(dot(n,h),0.);
    float D=min(a2/(PI*pow(nh*nh*(a2-1.)+1.,2.)),40.);
    float fr=spec+(1.-spec)*pow(1.-max(dot(n,v),0.),5.);
    col+=sun*D*fr*max(ndl,0.)*.25;
    col+=envRadiance(reflect(-v,n),vWorld)*fr*.5*(1.-a);
    col=fog(col,vWorld);
    fragColor=vec4(col,1.);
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
        s.waves=.8f; s.stiffness=2.4f; s.pivot=.36f; s.amplitude=.8f;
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
        s.waves=.75f; s.stiffness=2.8f; s.pivot=.38f; s.amplitude=.55f;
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
        s.waves=.85f; s.stiffness=2.5f; s.pivot=.37f;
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
        s.waves=.9f; s.stiffness=2.4f; s.pivot=.37f;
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
        s.waves=.8f; s.stiffness=2.6f; s.pivot=.37f; s.amplitude=.7f;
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
        s.waves=.9f; s.stiffness=2.8f; s.pivot=.38f;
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

struct Reef: PropMesh {
    Random rnd{9001};
    std::vector<Rock> rocks;
    std::vector<Stipe> stipes;
    int kelpStart=0;
    static bool cameraZone(float x,float z,float margin) {
        return fabsf(x)<5.8f+margin && z>-3.f-margin && z<2.4f+margin;
    }
    void terrain() {
        const int rows=190, cols=260;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=i/float(rows);
            float z=-7+50*powf(t,1.35f), x=-46+92.f*j/cols;
            float y=ground(x,z), e=.05f;
            V n=unit({ground(x-e,z)-ground(x+e,z),2*e,ground(x,z-e)-ground(x,z+e)});
            add({x,y,z},n,{rockiness(x,z),0,0},0);
        }
    }
    void boulders() {
        for(int k=0;k<220 && rocks.size()<70;++k) {
            float x=rnd(-34,34), z=rnd(-2,36);
            if(cameraZone(x,z,1.5f)) continue;
            if(rnd()>.25f+rockiness(x,z)) continue;
            float r=rnd(.35f,1.f); r=r*r*2.1f+.3f;
            V c={x,ground(x,z)-r*.3f,z};
            boulder(c,{r*rnd(.85f,1.2f),r*rnd(.6f,.85f),r*rnd(.8f,1.1f)},{1,1,1},1,rnd,r>1?22:15,.8f,7+int(rnd()*4));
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
        unsigned b=vertices.size();
        // A dark test with a fan of spines.
        for(int i=0;i<=4;++i) for(int j=0;j<=8;++j) {
            cell(i,j,4,8);
            float th=pi*i/4, ph=tau*j/8;
            V d={sinf(th)*cosf(ph),cosf(th),sinf(th)*sinf(ph)};
            add(p+V{d.x*.045f,d.y*.03f,d.z*.045f},d,{0,0,0},2);
        }
        (void)b;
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
        int rows=8;
        for(int i=0;i<=rows;++i) {
            float u=i/float(rows);
            V c=p+dir*(len*u)+out*(len*(canopy?.0f:.1f)*u*u)+current*(len*(canopy?.1f:.3f)*u*u);
            if(canopy) c.y-=len*.12f*u*u;
            float w=width*ease(u*6.f+.15f)*(1-.85f*ease((u-.55f)/.45f));
            for(int j=-1;j<=1;++j) {
                if(i<rows && j<1) quad(vertices.size(),3);
                float a=float(j);
                V q=c+side*(w*a)+nrm*(.014f*sinf(u*22+phase)*a*a);
                add(q,nrm,{0,0,0},11,weight,u,a,phase);
            }
        }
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
            int rows=int(height*3.2f)+12, sides=5;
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
            int n=int(height/.26f);
            for(int k=1;k<n;++k) {
                float t=(k+rnd(-.2f,.2f))/n;
                V p=path(t), d=unit(path(t+.01f)-p);
                float a=k*2.39996f+phase;
                V out=unit(V{cosf(a),0,sinf(a)});
                V dir=unit(d*.75f+out*.45f+current*.55f);
                blade(p+out*r0,dir,out,rnd(.75f,1.3f)*(.6f+.4f*t),rnd(.07f,.12f),t,rnd(0,tau),false);
            }
            int m=int(canopy/.28f);
            for(int k=0;k<m;++k) {
                float t=1+(k+.5f)/m;
                V p=path(t), d=unit(path(t+.01f)-p);
                V out=unit(cross(d,{0,1,0}))*(k%2?1.f:-1.f);
                V dir=unit(d*.5f+out*.8f+V{0,-.15f,0});
                blade(p,dir,out,rnd(.55f,.9f),rnd(.08f,.13f),1,rnd(0,tau),true);
            }
        }
    }
    void forest(float width) {
        kelpStart=indices.size();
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
            plant(base,4+int(rnd()*5.f));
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
};

struct Resident {
    Swimmer s;
    V home, range;
    float speed=.3f, pause=.2f;
    double next=0;
    bool hover=false;
};

class Scene {
    int W,H;
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Camera cam;
    Water water;
    Shader reefShader,reefShadow;
    GLuint reefVAO=0;
    Batch staticPart,kelpPart;
    std::vector<Rock> rocks;
    std::vector<Stipe> stipes;
    std::vector<Resident> residents;
    std::vector<Swimmer> smiths,jacks;
    double simulated=0,previous=0;
    float night=0,target=0;
    V camPos{0,-6,0};
    static constexpr float step=1.f/60;
    V avoid(const Swimmer& s,float clearance=.6f) const {
        V f{};
        float g=ground(s.p.x,s.p.z);
        float c=s.p.y-g-s.size*.5f;
        if(c<clearance) f.y+=(clearance-c)*2.5f;
        if(s.p.y>-1.6f) f.y-=(s.p.y+1.6f)*2;
        for(auto& b:rocks) {
            V d=s.p-b.c; float l=length(d), m=b.r*1.05f+s.size*.6f+.25f;
            if(l<m) f=f+d*((m-l)*2.5f/std::max(l,.01f));
        }
        float m=.22f+s.size*.55f;
        for(auto& st:stipes) {
            if(fabsf(st.path[4].x-s.p.x)>3.5f || fabsf(st.path[4].z-s.p.z)>3.5f) continue;
            V q=st.at(s.p.y);
            float dx=s.p.x-q.x, dz=s.p.z-q.z, l2=dx*dx+dz*dz;
            if(l2<m*m) {
                float l=sqrtf(l2)+1e-3f;
                f.x+=dx/l*(m-l)*4; f.z+=dz/l*(m-l)*4;
            }
        }
        V c2=s.p-camPos; float l=length(c2), r=1.6f+s.size;
        if(l<r) f=f+c2*((r-l)*2/std::max(l,.01f));
        return f;
    }
    void wander(Resident& r,double t,float dt) {
        Swimmer& s=r.s;
        if(t>r.next || length(s.goal-s.p)<s.size*1.2f) {
            Random rnd(unsigned(t*1000)+unsigned(s.seed*1e6f));
            s.goal=r.home+V{rnd(-1,1)*r.range.x,rnd(-1,1)*r.range.y,rnd(-1,1)*r.range.z};
            r.hover=rnd()<r.pause;
            r.next=t+rnd(4,11);
        }
        V to=s.goal-s.p;
        float d=length(to);
        float sp=r.hover?r.speed*.12f:r.speed*std::min(1.f,d/1.2f+.35f);
        V desired=to*(sp/std::max(d,.01f))+avoid(s);
        for(auto& o:residents) if(&o!=&r) {
            V e=s.p-o.s.p; float l=length(e), m=(s.size+o.s.size)*.7f;
            if(l<m) desired=desired+e*((m-l)*2/std::max(l,.01f));
        }
        s.steer(desired,dt); s.move(dt); s.animate(dt);
    }
    void shoal(std::vector<Swimmer>& f,V centre,V radius,float speed,float dt,double t) {
        for(size_t i=0;i<f.size();++i) {
            Swimmer& s=f[i];
            V sep{},ali{},coh{}; int n=0;
            for(size_t j=0;j<f.size();++j) if(j!=i) {
                V d=s.p-f[j].p; float d2=dot(d,d);
                if(d2>1.4f) continue;
                ++n; ali=ali+f[j].v; coh=coh+f[j].p;
                float m=s.size*1.4f;
                if(d2<m*m) sep=sep+d*((m*m-d2)/(d2+.01f));
            }
            V desired=s.v;
            if(n) desired=desired+(ali*(1.f/n)-s.v)*.6f+(coh*(1.f/n)-s.p)*.35f;
            desired=desired+sep*.8f;
            V rel=s.p-centre;
            V e={rel.x/radius.x,rel.y/radius.y,rel.z/radius.z};
            float out=length(e);
            if(out>1) desired=desired-rel*((out-1)*.9f/out);
            V swirl=unit(cross({0,1,0},rel))*(speed*.6f);
            desired=desired+swirl*.25f+V{sinf(float(t)*.3f+s.seed*6),0,cosf(float(t)*.23f+s.seed*5)}*.08f;
            desired=desired+avoid(s,.8f);
            float l=length(desired);
            if(l>speed*1.6f) desired=desired*(speed*1.6f/l);
            if(l<speed*.5f) desired=desired*(speed*.5f/std::max(l,.01f));
            s.steer(desired,dt); s.move(dt); s.animate(dt);
        }
    }
    void advance(double t) {
        float dt=step;
        for(auto& r:residents) wander(r,t,dt);
        float ft=float(t);
        shoal(smiths,{1.5f+2.5f*sinf(ft*.021f),-4.0f+.6f*sinf(ft*.03f),10+2*sinf(ft*.017f)},{3.6f,1.5f,2.6f},.45f,dt,t);
        shoal(jacks,{12*sinf(ft*.012f),-3.4f+.8f*sinf(ft*.025f),27+3*sinf(ft*.009f)},{6.f,1.8f,3.5f},1.1f,dt,t);
        simulated+=dt;
    }
public:
    Scene(int w,int h):W(w),H(h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(4096);
        water.sunAir=unit({-.12f,.80f,.58f});
        water.init(palette);
        kit.init(species(),water.env.c_str(),paint);
        reefShader.build(water.env.c_str(),"",reefVS,reefFS,"reef");
        reefShadow.build(water.env.c_str(),"#define SHADOW_PASS",reefVS,reefFS,"reef shadow");
        cam.aspect=float(w)/h;
        cam.fovy=46*pi/180;
        cam.far=70;
        float width=std::clamp(cam.aspect/1.78f,1.f,1.7f);
        {
            Reef reef;
            reef.terrain();
            reef.boulders();
            reef.critters();
            reef.understory();
            int split=reef.indices.size();
            reef.forest(width);
            reefVAO=reef.upload();
            staticPart={0,split};
            kelpPart={split,int(reef.indices.size())-split};
            rocks=reef.rocks;
            stipes=reef.stipes;
#ifdef REEF_TEST
            fprintf(stderr,"Reef: %zu vertices, %zu triangles, %zu stipes\n",
                    reef.vertices.size(),reef.indices.size()/3,stipes.size());
#endif
        }
        Random rnd(77);
        auto resident=[&](int sp,int count,V home,V range,float size,float speed,float pause) {
            for(int i=0;i<count;++i) {
                Resident r;
                r.s.species=sp;
                r.s.size=size*rnd(.85f,1.15f);
                r.s.seed=rnd();
                r.s.phase=rnd(0,tau);
                r.home=home+V{rnd(-1,1)*range.x*.5f,rnd(-1,1)*range.y*.3f,rnd(-1,1)*range.z*.5f};
                r.range=range;
                r.speed=speed; r.pause=pause;
                r.s.cruise=speed;
                r.s.maxTurn=sp==5?.45f:1.6f;
                r.s.p=r.home;
                float g=ground(r.home.x,r.home.z)+.8f+size;
                if(r.s.p.y<g) r.s.p.y=g;
                r.s.v=V{rnd(-1,1),0,rnd(-1,1)}*.1f;
                r.s.goal=r.s.p;
                residents.push_back(r);
            }
        };
        resident(0,9,{-.5f,-7.1f,6.5f},{6,.8f,3.5f},.30f,.25f,.45f);
        resident(1,3,{1,-6.9f,13},{8,1.2f,6},.62f,.32f,.2f);
        resident(2,4,{0,-4.6f,11},{9,2.5f,6},.48f,.3f,.35f);
        resident(3,10,{-1,-4.2f,9},{8,3,5},.20f,.45f,.1f);
        resident(5,1,{0,-5.2f,12},{9,1.5f,6},2.f,.45f,.05f);
        for(int i=0;i<110;++i) {
            Swimmer s;
            s.species=4; s.size=rnd(.2f,.27f); s.seed=rnd(); s.phase=rnd(0,tau);
            s.p={1.5f+rnd(-3,3),-4.0f+rnd(-1,1),10+rnd(-2,2)};
            s.v={rnd(-.3f,.3f),0,rnd(-.3f,.3f)};
            s.maxTurn=2.5f; s.accel=1.f;
            smiths.push_back(s);
        }
        for(int i=0;i<170;++i) {
            Swimmer s;
            s.species=6; s.size=rnd(.30f,.38f); s.seed=rnd(); s.phase=rnd(0,tau);
            s.p={rnd(-6,6),-3.4f+rnd(-1.5f,1.5f),27+rnd(-3,3)};
            s.v={1,0,0};
            s.maxTurn=2.f; s.accel=1.5f;
            jacks.push_back(s);
        }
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
    void drawReef(bool shadowPass,bool kelpOnly) {
        (shadowPass?reefShadow:reefShader).use();
        glBindVertexArray(reefVAO);
        if(!kelpOnly) staticPart.draw();
        kelpPart.draw();
    }
    void render(double t) {
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        float ft=float(t);
        // Glide slowly through a clearing among the stipes.
        camPos={3.6f*sinf(ft*.013f)+1.3f*sinf(ft*.031f+1),-6.3f+.4f*sinf(ft*.017f),-.4f+1.6f*sinf(ft*.009f+2)};
        if(t-simulated>30) simulated=t-30;
        while(simulated+step*.5<t) advance(simulated);

        float yaw=.16f*sinf(ft*.011f+.5f)+.22f*sinf(ft*.0047f);
        float pitch=.09f+.04f*sinf(ft*.019f);
        V dir={sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)};
        V eye=camPos, look=camPos+dir;
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e);
            const Swimmer& s=k<int(residents.size())?residents[k].s:smiths[0];
            V side=unit(cross(s.fwd,{0,1,0}));
            eye=s.p-side*(s.size*1.7f)+V{0,s.size*.15f,0};
            look=s.p;
        }
#endif
        cam.look(eye,look);

        V sun=water.sunWater();
        shadow.aim(sun,camPos+V{0,-3,14},26,26,40);
        frame.camera(cam,W,H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        // The larger fish stir up glowing plankton at night.
        const int glowers[6]={26,9,10,11,12,13};
        for(int i=0;i<6;++i) {
            const Swimmer& s=residents[glowers[i]].s;
            frame.user(1+i,s.p-s.fwd*(s.size*.45f),.25f+s.size*.9f);
        }
        water.drift(frame,t);
        frame.upload();

        kit.clear();
        for(auto& r:residents) kit.lists[r.s.species].push_back(r.s.instance());
        for(auto& s:smiths) kit.lists[4].push_back(s.instance());
        for(auto& s:jacks) kit.lists[6].push_back(s.instance());
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            reefShadow.use();
            glBindVertexArray(reefVAO);
            staticPart.draw();
        }
        shadow.beginDynamic();
        drawReef(true,true);
        kit.draw(true);

        pipe.beginScene();
        water.drawBackground(pipe);
        drawReef(false,false);
        kit.draw(false);
        water.drawParticles(pipe,6000,night>0?500:0);
        pipe.resolve();
        pipe.volume(water.volume);
        Grade g;
        g.exposure=lerpf(1.15f,4.6f,night);
        g.bloom=lerpf(.05f,.08f,night);
        g.vignette=.34f;
        g.saturation=lerpf(1.1f,.8f,night);
        g.tint=V{1.1f,.98f,.95f};
        g.contrast=1.05f;
        pipe.present(g,t);
    }
};

} // namespace kelp
using kelp::Scene;
