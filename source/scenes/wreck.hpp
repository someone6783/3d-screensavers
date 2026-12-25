#pragma once
// A wooden ship on the sand, long enough ago that only the frames and part of
// the planking stand. Silversides fill the hull and part around whatever swims
// through; snappers stream between the frames, spadefish circle the mast, and
// a goliath grouper and barracuda come and go as they please.
#include "coral.hpp"

namespace wreck {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.135,.042,.032);
const vec3 HORIZON=vec3(.018,.135,.215), ABOVE=vec3(.06,.33,.46), BELOW=vec3(.008,.06,.105);
const vec3 GLOW_WIDE=vec3(.05,.13,.15), GLOW_NARROW=vec3(.25,.35,.35);
const vec3 AMB_UP=vec3(.24,.52,.62), AMB_SIDE=vec3(.09,.25,.33), AMB_DOWN=vec3(.05,.12,.15);
const vec3 SUN_RGB=vec3(1.,.96,.86)*4.4, WINDOW_RGB=vec3(.5,.85,1.)*1.2;
const vec3 NIGHT_TINT=vec3(.5,.72,1.);
const float NIGHT_LEVEL=.05, DEPTH_DIM=.035;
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
        s.waves=.75f; s.stiffness=2.7f; s.pivot=.37f; s.amplitude=.7f; s.rings=48; s.sides=30;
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
        s.waves=.8f; s.stiffness=2.6f; s.pivot=.36f; s.amplitude=.65f;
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
        s.waves=.88f; s.stiffness=2.5f; s.pivot=.37f; s.rings=28; s.sides=16;
    }
    {
        Spec& s=out[4]; // Silverside
        s.body={{0,.015f,-.015f,.012f},{.06f,.045f,-.04f,.03f},{.2f,.062f,-.062f,.036f},{.4f,.06f,-.062f,.034f},
                {.6f,.042f,-.045f,.024f},{.73f,.024f,-.024f,.014f},{.79f,.02f,-.02f,.012f}};
        s.bodyEnd=.79f; s.nose=.03f;
        s.dorsal={.52f,.60f,.05f,.06f,.02f,.3f,.6f,1.f};
        s.caudal={.22f,.17f,.55f,1.1f,0};
        s.eyeS=.07f; s.eyeY=.01f; s.eyeR=.028f; s.iris={.85f,.88f,.85f};
        s.waves=1.f; s.stiffness=2.2f; s.pivot=.38f; s.rings=9; s.sides=7; s.detail=0;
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
        s.waves=.7f; s.stiffness=2.8f; s.pivot=.36f; s.amplitude=.5f;
    }
    return out;
}

constexpr float seabed=-12.5f;
inline float ground(float x,float z) {
    float h=seabed+.7f*(valueNoise(x*.06f,z*.06f,3)-.5f)+.22f*(valueNoise(x*.23f,z*.23f,8)-.5f);
    // Sand banked along the hull, scoured out at the ends.
    float d=hypotf(x*.11f,(z-1.6f)*.30f);
    return h+.35f*expf(-d*d*1.6f)+1.6f*ease((z-16)/16);
}

// The ship in its own axes: x forward along the keel, y up, z to starboard.
struct Hull {
    static constexpr float half=7.6f, height=3.f;
    V origin{.4f,seabed-.35f,2.1f};
    float yaw=.30f,list=.30f;
    V world(V p) const {
        p=rotate(p,{1,0,0},-list);
        return origin+rotateY(p,yaw);
    }
    V turn(V d) const {return rotateY(rotate(d,{1,0,0},-list),yaw);}
    static float rise(float x) {return x>0?height*.95f*powf(sat((x-4.2f)/3.7f),2.2f):height*.55f*powf(sat((-x-4.6f)/3.2f),2.f);}
    static float sheer(float x) {return height+.016f*x*x+(x<-4?.35f:0);}
    static float beam(float x) {
        float u=x/half;
        return 2.35f*powf(std::max(0.f,1-powf(fabsf(u),x>0?2.4f:4.f)),x>0?.75f:.6f)+(x<0?.0f:.03f);
    }
    // A point on the side: v runs from keel to rail.
    static V side(float x,float v,float s) {
        return {x,lerpf(rise(x),sheer(x),v),s*beam(x)*powf(v,.46f)};
    }
};

struct Wreck: Garden {
    Hull hull;
    std::vector<V> perches;
    using Garden::Garden;
    // A squared timber along a path. wide is measured along `across`.
    void timber(const std::vector<V>& path,V across,float wide,float deep,bool solid=true) {
        const int n=path.size();
        float seed=rnd(), along=0;
        for(int f=0;f<4;++f) {
            along=0;
            for(int i=0;i<n;++i) {
                V d=unit(path[std::min(n-1,i+1)]-path[std::max(0,i-1)]);
                V a=unit(across-d*dot(across,d)), b=cross(d,a);
                V out=f==0?a:f==1?b:f==2?neg(a):neg(b), lie=f==0?b:f==1?neg(a):f==2?neg(b):a;
                float o=(f%2?deep:wide)*.5f, l=(f%2?wide:deep)*.5f;
                if(i) along+=length(path[i]-path[i-1]);
                float worn=1-.18f*noise(unsigned(i*37+f*11)+unsigned(seed*9999));
                for(int j=0;j<2;++j) {
                    cell(i,j,n-1,1);
                    add(path[i]+out*(o*worn)+lie*(l*worn*(j?1:-1)),out,{1,1,1},Timber,0,along,(f+j)*.21f,seed*7);
                }
            }
        }
        for(int end=0;end<2;++end) {
            V d=unit(end?path[n-1]-path[n-2]:path[0]-path[1]), p=end?path[n-1]:path[0];
            V a=unit(across-d*dot(across,d)), b=cross(d,a);
            unsigned k=vertices.size();
            for(int j=0;j<4;++j) add(p+a*(wide*.42f*(j&1?1:-1))+b*(deep*.42f*(j&2?1:-1)),d,{1,1,1},Timber,0,0,j*.2f,seed*7);
            if((dot(cross(a,b),d)>0)) indices.insert(indices.end(),{k,k+1,k+2,k+2,k+1,k+3});
            else indices.insert(indices.end(),{k,k+2,k+1,k+2,k+3,k+1});
        }
        if(!solid) return;
        if(wide<deep*2.5f && deep<wide*2.5f) {
            for(int i=1;i<n;++i) world.capsule(path[i-1],path[i],(wide+deep)*.28f,(wide+deep)*.28f);
        } else for(int i=1;i<n;++i) {
            V d=unit(path[i]-path[i-1]), a=unit(across-d*dot(across,d)), b=cross(d,a);
            world.box(mix(path[i-1],path[i],.5f),{length(path[i]-path[i-1])*.5f,wide*.5f,deep*.5f},d,a,b);
        }
    }
    void ship() {
        auto at=[&](float x,float v,float s) {return hull.world(Hull::side(x,v,s));};
        const V fore=hull.turn({1,0,0}), up=hull.turn({0,1,0}), right=hull.turn({0,0,1});
        // Frames. Those on the near side have lost most of their planking and
        // some have broken off.
        for(int i=0;i<25;++i) {
            float x=-7.35f+i*.6f;
            for(float s:{-1.f,1.f}) {
                float top=s<0?(i%7==3?.42f:i%5==1?.72f:1.f):(i%9==4?.8f:1.f);
                top*=rnd(.94f,1.05f);
                std::vector<V> p;
                for(int k=0;k<=9;++k) p.push_back(at(x,.012f+(top-.012f)*k/9.f,s)-right*(s*.07f));
                timber(p,fore,.15f,.17f);
                if(k_%3==0) perches.push_back(p.back());
                ++k_;
            }
        }
        // Planking: all of it on the far side but for a hole, a few strakes on
        // the near side.
        const int strakes=11;
        for(float s:{-1.f,1.f}) for(int k=0;k<strakes;++k) {
            float v=.05f+.93f*k/float(strakes-1), x=-7.5f;
            while(x<7.3f) {
                float len=std::min(rnd(2.2f,3.9f),7.45f-x), mid=x+len*.5f;
                bool keep;
                if(s<0) keep=k<3?rnd()<.9f:k<5?rnd()<.55f && mid>1:(mid>4.4f && rnd()<.7f) || (mid<-5.6f && rnd()<.55f);
                else keep=!(k>4 && k<9 && mid>-3.4f && mid<-.6f) && rnd()<.95f;
                if(keep) {
                    std::vector<V> p;
                    int n=std::max(2,int(len/.6f));
                    for(int i=0;i<=n;++i) p.push_back(at(x+.02f+(len-.04f)*i/n,v,s)+right*(s*.05f));
                    V a=at(mid,std::min(1.f,v+.05f),s)-at(mid,std::max(.0f,v-.05f),s);
                    timber(p,unit(a),length(at(mid,std::min(1.f,v+.045f),s)-at(mid,std::max(0.f,v-.045f),s))*.98f+.03f,.05f);
                }
                x+=len;
            }
        }
        // Keel, stem and sternpost.
        std::vector<V> keel;
        for(int i=0;i<=24;++i) {float x=-7.6f+15.35f*i/24; keel.push_back(hull.world({x,Hull::rise(x)-.05f,0}));}
        keel.push_back(hull.world({8.05f,3.75f,0})); keel.push_back(hull.world({8.25f,4.4f,0}));
        timber(keel,right,.26f,.34f);
        timber({hull.world({-7.55f,1.5f,0}),hull.world({-7.75f,2.8f,0}),hull.world({-7.95f,3.9f,0})},right,.24f,.3f);
        // Deck beams that still span the hull, and what is left of the deck.
        for(float x:{-6.6f,-5.4f,-4.2f,-1.8f,.6f,3.f,4.8f,6.f}) {
            V a=at(x,.80f,-1),b=at(x,.80f,1);
            bool whole=x<-4 || x>2;
            timber(whole?std::vector<V>{a,mix(a,b,.5f)+up*.08f,b}:std::vector<V>{mix(a,b,.62f)-up*.25f,mix(a,b,.8f)-up*.05f,b},fore,.17f,.17f);
        }
        for(int k=0;k<7;++k) {
            float z=-1.05f+k*.36f;
            if(k==2) continue;
            timber({hull.world({-6.9f,2.74f,z}),hull.world({-5.5f,2.72f,z}),hull.world({-4.1f-.5f*(k%3),2.66f-.1f*(k%2),z})},right,.31f,.05f);
        }
        // The stump of the mainmast, and the mast itself fallen over the side.
        V foot=hull.world({.9f,.1f,0}), stump=hull.world({.75f,4.7f,.05f});
        lathe(foot,unit(stump-foot),{{.24f,0},{.225f,length(stump-foot)*.5f},{.20f,length(stump-foot)*.96f},{.12f,length(stump-foot)},{0,length(stump-foot)*.93f}},12,{1,1,1},Timber,.05f,3.1f);
        world.capsule(foot,stump,.24f,.21f);
        perches.push_back(stump);
        V heel=hull.world({1.7f,3.35f,-.7f}), head={5.5f,0,-3.1f};
        head.y=ground(head.x,head.z)+.12f;
        V run=unit(head-heel); float l=length(head-heel)+.9f;
        lathe(heel-run*1.4f,run,{{0,0},{.19f,.02f},{.2f,l*.4f},{.14f,l+1.2f},{0,l+1.4f}},12,{1,1,1},Timber,.04f,5.3f);
        world.capsule(heel-run*1.4f,heel+run*l,.2f,.15f);
        V mid=mix(heel,head,.62f), yard=unit(V{.75f,.42f,.55f});
        lathe(mid-yard*1.6f,yard,{{0,0},{.08f,.02f},{.10f,1.5f},{.07f,3.f},{0,3.1f}},9,{1,1,1},Timber,.04f,8.2f);
        world.capsule(mid-yard*1.6f,mid+yard*1.5f,.1f,.08f);
        perches.push_back(mid+yard*1.3f); perches.push_back(mid);
        V sprit=hull.world({7.6f,3.9f,0}), tip=hull.world({10.6f,5.2f,0});
        lathe(sprit,unit(tip-sprit),{{.15f,0},{.13f,1.5f},{.07f,3.1f},{0,3.2f}},10,{1,1,1},Timber,.04f,2.2f);
        world.capsule(sprit,tip,.15f,.08f);
        // Ballast, guns and an anchor.
        for(int k=0;k<46;++k) {
            float x=rnd(-4.5f,3.8f), z=rnd(-1,1);
            V p=hull.world({x,.28f+.35f*z*z+rnd(0,.12f),z});
            float r=rnd(.09f,.2f);
            boulderAt(p,r);
        }
        gun({-3.4f,0,-2.9f},.5f,.10f); gun({2.4f,0,-3.9f},2.5f,.06f);
        anchor({-5.6f,0,-2.5f},.5f);
    }
    void boulderAt(V p,float r) {
        int first=vertices.size();
        boulder(p,{r*1.2f,r*.8f,r},{1,1,1},ReefRock,rnd,7,.5f);
        for(size_t i=first;i<vertices.size();++i) vertices[i].a0=0;
    }
    void gun(V p,float yaw,float dip) {
        p.y=ground(p.x,p.z)+.13f;
        V d=unit(V{cosf(yaw),dip,sinf(yaw)});
        lathe(p,d,{{0,-.12f},{.06f,-.1f},{.05f,-.03f},{.2f,0},{.2f,.1f},{.185f,.12f},{.17f,.8f},{.18f,.83f},{.14f,.86f},{.115f,1.75f},{.15f,1.82f},{.15f,1.92f},{.07f,1.92f},{.065f,1.5f}},16,{1,1,1},Iron,.02f,1.f);
        world.capsule(p,p+d*1.9f,.2f,.14f);
        perches.push_back(p+d);
    }
    void anchor(V p,float yaw) {
        p.y=ground(p.x,p.z)-.1f;
        V s={cosf(yaw),0,sinf(yaw)}, up=unit(V{.25f*s.z,1,-.25f*s.x}+s*.45f);
        V top=p+up*2.2f;
        auto bar=[&](V a,V c,V b,float r0,float r1) {
            tube(a,c,b,[&](float t){return lerpf(r0,r1,t);},10,8,{1,1,1},Iron,0,0,1.f);
            world.capsule(a,mix(a,b,.5f)+(c-mix(a,b,.5f))*.5f,r0,r0); world.capsule(mix(a,b,.5f)+(c-mix(a,b,.5f))*.5f,b,r0,r1);
        };
        bar(p,p+up*1.1f,top,.075f,.055f);
        V side=unit(cross(up,cross(s,up)));
        for(float k:{-1.f,1.f}) {
            V tip=p+side*(k*.85f)+up*.62f;
            bar(p,p+side*(k*.6f)-up*.02f,tip,.08f,.05f);
            lathe(tip-up*.12f-side*(k*.05f),unit(up*.8f+side*(k*.5f)),{{0,-.12f},{.15f,0},{.11f,.14f},{0,.3f}},6,{1,1,1},Iron,.03f,1.f);
        }
        V cross_=unit(cross(up,side));
        bar(top-up*.2f-cross_*.8f,top-up*.2f,top-up*.2f+cross_*.8f,.05f,.05f);
        // The ring.
        for(int i=0;i<=16;++i) for(int j=0;j<=6;++j) {
            cell(i,j,16,6);
            float a=tau*i/16,b=tau*j/6;
            V o=up*sinf(a)+cross_*cosf(a);
            V n=o*cosf(b)+cross(o,cross(up,cross_))*0.f+unit(cross(up,cross_))*sinf(b);
            add(top+up*.17f+o*.16f+n*.028f,n,{1,1,1},Iron);
        }
        perches.push_back(top);
    }
    void scatter() {
        // Growth on the timbers.
        V current=unit(V{.35f,0,1});
        for(auto& p:perches) {
            if(rnd()<.35f) continue;
            V side=unit(cross({0,1,0},current)+V{rnd(-.3f,.3f),0,rnd(-.3f,.3f)});
            settle(p-V{0,.04f,0},rnd(.35f,.75f),side);
        }
        for(int k=0;k<34;++k) {
            float x=rnd(-7,7), s=k%3?-1.f:1.f, v=rnd(.3f,1);
            V p=hull.world(Hull::side(x,v,s));
            float a=rnd();
            if(a<.5f) sponge(p,rnd(.2f,.5f)); else if(a<.8f) lump(p,rnd(.08f,.2f)); else whips(p,rnd(.4f,.8f));
        }
        // Low reef around the ship.
        for(int k=0,n=0;k<900 && n<44;++k) {
            float x=rnd(-22,22), z=rnd(-4.5f,24);
            if(z<-2.2f && fabsf(x)<7) continue;
            V l=rotateY(V{x,0,z}-V{hull.origin.x,0,hull.origin.z},-hull.yaw);
            if(fabsf(l.x)<9 && fabsf(l.z)<(l.z<0?4.2f:3.4f)) continue;
            float r=rnd(.35f,1.f); r=r*r*(z>9?1.9f:1.1f)+.25f;
            V c={x,ground(x,z)-r*.25f,z};
            rock(c,{r*rnd(.9f,1.3f),r*rnd(.55f,.85f),r},r>.7f && z<16);
            ++n;
            int grow=2+int(rnd()*4*r);
            for(int g=0;g<grow;++g) {
                float a=rnd(0,tau), o=rnd(.0f,.75f)*r;
                V p={x+cosf(a)*o,c.y+r*.62f*sqrtf(std::max(0.f,1-o*o/(r*r))),z+sinf(a)*o};
                settle(p,rnd(.35f,.8f)*(.7f+.3f*r),unit(cross({0,1,0},current)+V{rnd(-.4f,.4f),0,rnd(-.4f,.4f)}));
            }
        }
        for(int k=0;k<26;++k) {
            float x=rnd(-11,11), z=rnd(-3.6f,8);
            V p={x,ground(x,z),z};
            if(world.at(p+V{0,.4f,0})<.3f || (z<-2.4f && fabsf(x)<5)) continue;
            settle(p,rnd(.25f,.55f),unit(cross({0,1,0},current)));
        }
    }
private:
    int k_=0;
};

class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Camera cam;
    Water water;
    Shader reefShader,reefShadow,reefDepth;
    GLuint reefVAO=0;
    Batch wreckPart,sandPart;
    World world;
    Hull hull;
    std::vector<Explorer> residents;
    std::vector<V> trail; // a loop through the hull for the snappers
    Shoal silver,snappers,spades;
    struct Hunter {double next=0,until=0; bool strike=false;};
    std::vector<Hunter> hunters; // the barracuda, residents 1 to 3
    double simulated=0,previous=0;
    float along=0;
    float night=0,target=0;
    static constexpr float step=1.f/60;
    void place(double t,Camera& c) const {
        float ft=float(t);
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
        float ft=float(t);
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
        } else want=e.wish(world,t,[&](const World::Feature& f) {
            V d=f.c-c.pos;
            float z=dot(d,c.fwd), x=fabsf(dot(d,c.right));
            if(z<1.8f || z>19) return 0.f;
            float in=1-sat((x-c.halfWidth(z)*.8f)/2);
            // Prefer places it can see a way to.
            V to=f.c-s.p; float far=length(to)-f.r;
            float open=far>.5f && world.clear(s.p,unit(to),s.size*s.girth+.05f,far)<far*.9f?.25f:1.f;
            return (.03f+in)*open*(s.size>1?1.f:1.4f-z/16);
        });
        want=want+polite(s,c);
        for(auto& o:residents) if(&o!=&e && o.s.size>.3f) want=want+giveWay(s,o.s);
        want=world.guide(s,want,step);
        s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
    }
    void advance(double t) {
        Camera c=cam;
        place(t,c);
        for(size_t i=0;i<residents.size();++i) live(i,t,c);
        float ft=float(t);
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
        along+=step*.34f/2.1f;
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
        shadow.init(2048);
        water.sunAir=unit({-.42f,.80f,-.30f});
        water.init(palette,"#define SHAFT_STEPS 10");
        kit.init(species(),water.env.c_str(),paint);
        reefShader.build(water.env.c_str(),"",coralVS,coralFS,"wreck");
        reefDepth.build(water.env.c_str(),"#define DEPTH_PASS",coralVS,coralFS,"wreck depth");
        reefShadow.build(water.env.c_str(),"#define SHADOW_PASS",coralVS,coralFS,"wreck shadow");
        cam.aspect=float(w)/h;
        cam.fovy=fitFov(48,cam.aspect);
        cam.far=60;
        world.init({-16,seabed-1.2f,-6},{16,-3,18},.16f,.8f);
        world.floor(ground);
        {
            Wreck b(world,4242);
            b.ship();
            b.scatter();
            int solid=b.indices.size();
            b.terrain(ground,-46,46,-9,42,150,130);
            reefVAO=b.upload();
            wreckPart={0,solid}; sandPart={solid,int(b.indices.size())-solid};
            hull=b.hull;
#ifdef REEF_TEST
            fprintf(stderr,"Wreck: %zu vertices, %zu triangles\n",b.vertices.size(),b.indices.size()/3);
#endif
        }
        auto feature=[&](V local,float r,float h) {world.features.push_back({hull.world(local),r,h});};
        for(float x:{-5.f,-2.6f,0.f,2.6f,5.f}) feature({x,1.5f,-.2f},.35f,.5f);   // inside
        feature({.8f,3.9f,0},.35f,.9f); feature({6.9f,3.f,0},.8f,.8f); feature({-7.f,3.f,0},1.f,.8f);
        feature({-2.f,2.8f,-2.4f},.4f,.5f); feature({3.5f,2.6f,-2.6f},.5f,.6f); feature({-1.9f,2.2f,2.2f},.4f,.4f);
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
        Gait picker; picker.coast=.75f; picker.row=1.2f; picker.idle=.25f; picker.supple=1.2f;
        Gait disc; disc.coast=.5f; disc.row=1.3f; disc.idle=.25f; disc.supple=.7f; disc.lean=.5f;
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
            auto& e=residents[resident(6,.40f,.26f,1.6f,disc,hull.world({4.f-i*.4f,2.f,-3.2f}))];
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
        fill(silver,4,some(1100),.09f,.115f,.07f,[]{Gait g; g.coast=.5f; g.idle=1.2f; return g;}(),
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
        for(auto& r:residents) kit.add(r.s.species,r.s.instance(ahead));
        for(auto* shoal:{&silver,&snappers,&spades}) for(auto& s:shoal->fish) kit.add(s.species,s.instance(ahead));
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            reefShadow.use();
            glBindVertexArray(reefVAO);
            wreckPart.draw(); sandPart.draw();
        }
        shadow.beginDynamic();
        kit.draw(true);
        GPU_MARK("shadow");

        pipe.beginScene();
        kit.draw(false);
        GPU_MARK("fish");
        // Timbers cross in front of each other, so settle first what is hidden.
        glBindVertexArray(reefVAO);
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        reefDepth.use();
        wreckPart.draw();
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        GPU_MARK("depth");
        glDepthFunc(GL_LEQUAL);
        reefShader.use();
        wreckPart.draw();
        glDepthFunc(GL_LESS);
        GPU_MARK("wreck");
        sandPart.draw();
        GPU_MARK("sand");
        water.drawBackground(pipe);
        GPU_MARK("background");
        water.drawParticles(pipe,4000,night>0?500:0);
        GPU_MARK("particles");
        pipe.volume(water.volume);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=lerpf(1.05f,4.6f,night);
        g.bloom=lerpf(.05f,.08f,night);
        g.vignette=.32f;
        g.saturation=lerpf(1.06f,.82f,night);
        g.tint=V{1.08f,.99f,.95f};
        g.contrast=1.05f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace wreck
using wreck::Scene;
