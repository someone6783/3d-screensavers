#pragma once
// Open ocean: a sardine bait ball seen from below, hunted by yellowfin tuna
// and sailfish. The surface overhead shows Snell's window.
#include "water.hpp"

namespace ocean {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.32,.075,.040);
const vec3 HORIZON=vec3(.003,.034,.105), ABOVE=vec3(.018,.17,.38), BELOW=vec3(.0,.004,.02);
const vec3 GLOW_WIDE=vec3(.025,.12,.20), GLOW_NARROW=vec3(.20,.32,.38);
const vec3 AMB_UP=vec3(.05,.34,.66), AMB_SIDE=vec3(.01,.08,.21), AMB_DOWN=vec3(.0,.01,.035);
const vec3 SUN_RGB=vec3(1.,.96,.88)*3.4, WINDOW_RGB=vec3(.45,.75,.95)*1.4;
const vec3 NIGHT_TINT=vec3(.55,.68,1.);
const float NIGHT_LEVEL=.06, DEPTH_DIM=.035;
const float CAUSTIC_SCALE=.21, CAUSTIC_GAIN=1.9;
const float SURFACE_SCALE=.085, SURFACE_CHOP=1., MIRROR_GAIN=1.1;
const vec3 SNOW_BOX=vec3(40.,26.,40.), SNOW_DRIFT=vec3(.05,-.018,.03), SNOW_TINT=vec3(1.);
const float SNOW_SIZE=.0048;
const float SHAFT_SCALE=.11, SHAFT_RANGE=48.;
const vec3 SHAFT_RGB=vec3(.6,.85,1.)*.42;
)glsl";

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x, v=d.y;
    float m=fbm3(vec3(lp.xy*5.,seed*7.));
    if(species==0) {
        // Pacific sardine: blue-green back, mirror flanks, a row of dark spots.
        vec3 back=vec3(.010,.075,.115)*(.75+.5*m), flank=vec3(.66,.71,.74), belly=vec3(.90,.91,.92);
        k.albedo=mix(mix(belly,flank,smoothstep(-.85,-.25,v)),back,smoothstep(.22,.62,v));
        k.silver=mix(.92,.35,smoothstep(.25,.62,v));
        k.irid=.65*smoothstep(.10,.34,v)*(1.-smoothstep(.40,.66,v));
        k.rough=.2;
        vec2 g=vec2(s*34.,(v-.30)*4.6);
        vec2 c=vec2(floor(g.x)+.5,0.);
        float spot=smoothstep(.42,.22,length((g-c)*vec2(1.,1.6)))*step(.2,s)*step(s,.6)*step(.4,hash11(c.x+seed*13.));
        k.albedo=mix(k.albedo,vec3(.015,.03,.05),spot*.8);
        k.silver*=1.-spot*.7;
        k.albedo=mix(k.albedo,vec3(.80,.74,.55),operculum(d,.205)*.3);
        k.albedo*=1.-.35*gill(d,.205,.007);
        k.albedo*=1.-.75*mouthLine(lp,d,.058,.001,-.013,.0025);
        k.scale=.0105;
    } else if(species==1) {
        // Yellowfin tuna: metallic navy back, golden lateral band, silver belly.
        vec3 back=vec3(.006,.022,.075)*(.8+.4*m), flank=vec3(.52,.57,.62), belly=vec3(.86,.87,.89);
        k.albedo=mix(mix(belly,flank,smoothstep(-.8,-.1,v)),back,smoothstep(.14,.48,v));
        k.silver=mix(.85,.5,smoothstep(.1,.5,v));
        k.irid=.55*smoothstep(.2,.7,v);
        k.rough=.22;
        float band=smoothstep(.09,.0,abs(v-.17-.05*sin(s*7.)))*smoothstep(.08,.16,s)*(1.-smoothstep(.42,.6,s));
        k.albedo=mix(k.albedo,vec3(.82,.62,.10),band*.8);
        k.silver*=1.-band*.5;
        vec3 c=cells(vec2(s*40.,v*6.5));
        float spot=smoothstep(.30,.16,c.x)*step(.36,s)*step(s,.72)*smoothstep(-.1,-.35,v)*step(-.85,v);
        k.albedo=mix(k.albedo,vec3(.95,.96,.98),spot*.45);
        k.albedo=mix(k.albedo,k.albedo*vec3(.8,.85,.95),operculum(d,.225)*.5);
        k.albedo*=1.-.3*gill(d,.225,.006);
        k.albedo*=1.-.8*mouthLine(lp,d,.075,.001,-.014,.003);
        k.scale=.0045;
    } else {
        // Sailfish: dark blue back, bronze flanks crossed by rows of pale blue spots.
        vec3 back=vec3(.006,.024,.08)*(.8+.4*m), flank=vec3(.42,.40,.38), belly=vec3(.86,.87,.88);
        k.albedo=mix(mix(belly,flank,smoothstep(-.75,-.15,v)),back,smoothstep(.02,.38,v));
        k.silver=mix(.78,.38,smoothstep(0.,.45,v));
        k.irid=.45;
        k.rough=.25;
        float bar=fract(s*26.);
        vec3 c=cells(vec2(s*52.,v*10.));
        float spots=smoothstep(.30,.12,c.x)*smoothstep(.30,.08,abs(bar-.5))*step(.17,s)*step(s,.72)*smoothstep(.6,.05,abs(v));
        k.albedo=mix(k.albedo,vec3(.35,.72,1.)*.9,spots);
        k.emit+=vec3(.02,.08,.18)*spots*level();
        k.albedo=mix(k.albedo,k.albedo*vec3(.85,.9,1.),operculum(d,.17)*.4);
        k.albedo*=1.-.35*gill(d,.17,.006);
        k.albedo*=1.-.8*mouthLine(lp,d,.06,.003,-.010,.0025);
        if(s<0.) {k.albedo=vec3(.025,.035,.05); k.silver=.15;}
        k.scale=.005;
    }
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float u=d.x, r=d.y;
    float n=fin==4?32.:fin==5?14.:fin==1?(species==2?42.:14.):16.;
    float ray=smoothstep(.42,.0,abs(fract(u*n)-.5));
    float edge=1.-smoothstep(.80,1.,r-(fin==4?.015:.08)*ray);
    float root=smoothstep(.0,.15,r);
    if(species==0) {
        k.albedo=vec3(.55,.62,.66);
        k.alpha=(.18+.3*ray)*edge;
        if(fin==4) {k.albedo=mix(vec3(.35,.42,.48),vec3(.06,.09,.13),smoothstep(.55,1.,r)); k.alpha=(.45+.3*ray)*edge;}
        if(fin==1) {k.albedo=vec3(.12,.18,.24); k.alpha=(.4+.3*ray)*edge;}
        if(fin==5) k.alpha*=.35;
        k.silver=.25;
    } else if(species==1) {
        k.albedo=vec3(.035,.055,.11);
        k.alpha=(.8+.15*ray)*edge;
        if(fin==2 || fin==3) {k.albedo=mix(vec3(.5,.42,.2),vec3(.98,.66,.10),root); k.alpha=.92*edge;}
        if(fin==13) {k.albedo=mix(vec3(.85,.68,.14),vec3(.04),smoothstep(.55,.9,r)); k.alpha=.95;}
        if(fin==4) k.albedo=mix(vec3(.05,.08,.14),vec3(.10,.11,.12),r);
        if(fin==6) {k.albedo=vec3(.62,.64,.66); k.alpha=.7*edge;}
        k.trans=.2;
        k.silver=.12;
        k.rough=.35;
    } else {
        k.albedo=vec3(.02,.045,.13);
        k.alpha=(.82+.15*ray)*edge;
        if(fin==1) {
            // The sail: cobalt membrane with black spots and darker rays.
            vec3 c=cells(vec2(u*46.,r*10.));
            float spot=smoothstep(.36,.2,c.x)*step(.08,r);
            k.albedo=mix(vec3(.05,.15,.50),vec3(.015,.02,.045),spot);
            k.albedo*=.7+.45*ray;
            k.alpha=(.75+.2*ray)*(1.-smoothstep(.9,1.,r-.1*ray));
            k.trans=.7;
            k.emit+=vec3(.0,.04,.16)*(1.-spot)*.3*level();
        }
        if(fin==6) {k.albedo=vec3(.04,.07,.18); k.alpha=.9*edge;}
        k.silver=.1;
        k.rough=.4;
    }
}
void eyePaint(inout Skin k,float r) {
    if(species==0) k.silver=mix(.8,.05,step(r,.32));
}
)glsl";

inline std::vector<Spec> species() {
    std::vector<Spec> out(3);
    {
        Spec& s=out[0]; // Pacific sardine
        s.body={{0,.014f,-.012f,.008f},{.05f,.046f,-.040f,.030f},{.12f,.070f,-.066f,.044f},{.25f,.084f,-.082f,.051f},
                {.40f,.084f,-.079f,.049f},{.55f,.069f,-.060f,.040f},{.68f,.044f,-.037f,.025f},{.76f,.027f,-.023f,.014f},
                {.80f,.024f,-.021f,.011f}};
        s.bodyEnd=.80f; s.nose=.03f; s.keel=.3f;
        s.dorsal={.38f,.50f,.065f,.07f,.018f,.25f,.45f,1.1f};
        s.anal={.62f,.73f,.028f,.03f,.012f,.2f,.7f,1.1f};
        s.caudal={.30f,.2f,.75f,1.f,.05f};
        s.pectoral={.17f,-.035f,.07f,.02f,.7f,.35f};
        s.pelvic={.46f,0,.05f,.02f,.35f,.4f};
        s.eyeS=.072f; s.eyeY=.012f; s.eyeR=.025f; s.iris={.75f,.72f,.62f}; s.pupil=.6f;
        s.waves=.95f; s.stiffness=2.6f; s.pivot=.38f;
        s.rings=16; s.sides=10; s.detail=0;
    }
    {
        Spec& s=out[1]; // Yellowfin tuna
        s.body={{0,.012f,-.012f,.009f},{.03f,.046f,-.040f,.036f},{.08f,.086f,-.076f,.066f},{.16f,.120f,-.110f,.089f},{.30f,.136f,-.126f,.096f},
                {.45f,.121f,-.115f,.086f},{.60f,.075f,-.071f,.056f},{.72f,.035f,-.033f,.032f},{.79f,.018f,-.017f,.024f},
                {.82f,.016f,-.015f,.022f}};
        s.bodyEnd=.82f; s.nose=.018f; s.keel=.1f;
        s.dorsal={.27f,.39f,.07f,.085f,.012f,.12f,.5f,1.25f};
        s.dorsal2={.44f,.51f,.16f,.17f,.008f,.06f,.8f,1.3f,.32f};
        s.anal={.50f,.57f,.16f,.165f,.008f,.06f,.8f,1.3f,.32f};
        s.caudal={.44f,.15f,.92f,1.7f,.35f};
        s.pectoral={.20f,-.015f,.21f,.035f,.6f,.1f};
        s.pelvic={.27f,0,.065f,.02f,.3f,.4f};
        s.finlets=8;
        s.eyeS=.075f; s.eyeY=.032f; s.eyeR=.022f; s.iris={.2f,.22f,.25f}; s.pupil=.62f;
        s.waves=.62f; s.stiffness=5.f; s.pivot=.40f; s.amplitude=.85f;
        s.rings=44; s.sides=28;
    }
    {
        Spec& s=out[2]; // Sailfish
        s.body={{0,.026f,-.024f,.016f},{.05f,.056f,-.046f,.030f},{.12f,.080f,-.070f,.045f},{.25f,.090f,-.080f,.050f},
                {.45f,.080f,-.070f,.045f},{.62f,.050f,-.045f,.030f},{.74f,.025f,-.022f,.018f},{.80f,.016f,-.015f,.015f}};
        s.bodyEnd=.80f; s.nose=.02f; s.keel=.25f;
        s.dorsal={.10f,.63f,.10f,.30f,.045f,.30f,.30f,.62f};
        s.dorsal2={.70f,.735f,.03f,.032f,.01f,.3f,.6f,1.f};
        s.anal={.52f,.61f,.075f,.08f,.02f,.15f,.6f,1.1f};
        s.caudal={.42f,.20f,.86f,1.4f,.25f};
        s.pectoral={.16f,-.02f,.13f,.025f,.35f,.2f};
        s.pelvic={.19f,0,.20f,.012f,.12f,.9f};
        s.eyeS=.055f; s.eyeY=.02f; s.eyeR=.018f; s.iris={.25f,.26f,.30f}; s.pupil=.62f;
        s.bill=.24f;
        s.waves=.72f; s.stiffness=3.4f; s.pivot=.40f; s.amplitude=.9f;
        s.rings=48; s.sides=26;
    }
    return out;
}

struct Hunter {
    Swimmer s;
    int state=0; // 0 patrol, 1 attack, 2 recover
    double until=0;
    V target{};
    float orbit=8, height=0, dir=1;
};

class Scene {
    int W,H;
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Camera cam;
    Water water;
    std::vector<Swimmer> school;
    std::vector<V> slot;  // preferred offset in the ball
    std::vector<V> axis;  // individual milling axis
    std::vector<Hunter> hunters;
    Grid grid;
    V ball{0,-9,0};
    double simulated=0, previous=0;
    float night=0,target=0;
    static constexpr float step=1.f/60;
    V ballAt(double t) const {
        return {2.2f*sinf(float(t)*.037f)+.8f*sinf(float(t)*.083f),-9.f+1.1f*sinf(float(t)*.029f),
                1.6f*sinf(float(t)*.031f+1.3f)};
    }
public:
    Scene(int w,int h):W(w),H(h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(4096);
        water.sunAir=unit({.22f,.86f,.46f});
        water.init(palette);
        kit.init(species(),water.env.c_str(),paint);
        cam.aspect=float(w)/h;
        cam.fovy=40*pi/180;
        cam.far=90;
        Random rnd(4711);
        float wide=std::clamp(cam.aspect/1.78f,1.f,1.6f);
        int n=int(2800*wide);
        for(int i=0;i<n;++i) {
            Swimmer f;
            V o;
            do o=rnd.inBox({-1,-1,-1},{1,1,1}); while(dot(o,o)>1);
            o=mul(o,V{2.5f,1.9f,2.5f}*sqrtf(wide));
            slot.push_back(o);
            V a=unit(V{rnd(-.35f,.35f),1,rnd(-.35f,.35f)});
            axis.push_back(a);
            f.p=ball+o;
            f.v=unit(cross(a,o))*1.2f;
            f.fwd=unit(f.v);
            f.size=rnd(.17f,.22f);
            f.seed=rnd();
            f.phase=rnd(0,tau);
            f.species=0;
            f.beatScale=1.15f;
            school.push_back(f);
        }
        for(int i=0;i<6;++i) {
            Hunter h;
            bool sail=i>=4;
            h.s.species=sail?2:1;
            h.s.size=sail?rnd(2.3f,2.6f):rnd(1.25f,1.55f);
            h.s.cruise=sail?1.3f:1.6f;
            h.s.maxTurn=sail?.7f:.8f;
            h.s.maxPitch=.35f;
            h.s.accel=sail?1.4f:1.8f;
            h.s.seed=rnd();
            h.orbit=rnd(7.f,10.5f)*wide;
            h.height=rnd(-2.5f,3.f);
            h.dir=i%2?1.f:-1.f;
            float a=rnd(0,tau);
            h.s.p=ball+V{cosf(a)*h.orbit,h.height,sinf(a)*h.orbit};
            h.s.v=V{-sinf(a),0,cosf(a)}*(h.s.cruise*h.dir);
            h.s.fwd=unit(h.s.v);
            h.until=6+i*4.5+rnd(0,4);
            hunters.push_back(h);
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
private:
    void advance(double t) {
        ball=ballAt(t);
        float dt=step;
        grid.build(school,.55f);
        for(auto& h:hunters) {
            auto& s=h.s;
            V rel=s.p-ball;
            V desired;
            if(h.state==0) {
                V flat={rel.x,0,rel.z};
                float r=length(flat);
                V around=unit(cross({0,h.dir,0},flat));
                V in=flat*(1/std::max(r,.1f));
                desired=around*s.cruise+in*((h.orbit-r)*.35f)+V{0,(ball.y+h.height-s.p.y)*.3f,0};
                if(t>h.until) {
                    h.state=1;
                    Random rnd(unsigned(t*1000)+unsigned(s.seed*1e6f));
                    h.target=ball+rnd.inBox({-1.5f,-1,-1.5f},{1.5f,1,1.5f});
                    h.until=t+9;
                }
            } else if(h.state==1) {
                V to=h.target-s.p;
                float d=length(to);
                desired=to*((s.species==2?4.2f:5.2f)/std::max(d,.1f));
                if(d<1.2f || dot(to,s.v)<0 || t>h.until) {h.state=2; h.until=t+2.5;}
            } else {
                desired=unit(s.v)*(s.cruise*1.6f);
                if(t>h.until) {
                    h.state=0;
                    Random rnd(unsigned(t*977));
                    h.until=t+rnd(9,20);
                    h.height=rnd(-2.5f,3.f);
                }
            }
            // Keep clear of the camera and the other hunters.
            V c=s.p-cam.pos;
            float cd=length(c);
            if(cd<6) desired=desired+c*((6-cd)*.8f/cd);
            for(auto& o:hunters) if(&o!=&h) {
                V d=s.p-o.s.p; float l=length(d);
                if(l<3 && l>1e-3f) desired=desired+d*((3-l)*.6f/l);
            }
            if(s.p.y>-2.5f) desired.y-=(s.p.y+2.5f)*2;
            float turn=s.maxTurn*(h.state==1?1.6f:1.f);
            std::swap(turn,s.maxTurn);
            s.steer(desired,dt);
            std::swap(turn,s.maxTurn);
            s.move(dt);
            s.animate(dt);
        }
        for(size_t i=0;i<school.size();++i) {
            Swimmer& f=school[i];
            V sep{},ali{};
            int n=0;
            grid.near(f.p,[&](int j) {
                if(size_t(j)==i || n>=14) return;
                V d=f.p-school[j].p;
                float d2=dot(d,d);
                if(d2>.30f) return;
                ++n;
                ali=ali+school[j].v;
                if(d2<.045f) sep=sep+d*((.045f-d2)/(d2+.003f));
            });
            V rel=f.p-ball;
            V a=axis[i];
            V goal=slot[i];
            V radial=rel-a*dot(rel,a);
            float rr=length(radial);
            V want=radial*(1/std::max(rr,.05f));
            V gr=goal-a*dot(goal,a);
            float targetR=std::max(.25f,length(gr));
            V desired=unit(cross(a,want))*(1.05f+.2f*sinf(float(t)*.4f+f.seed*9))
                     +want*((targetR-rr)*.9f)+a*((dot(goal,a)-dot(rel,a))*.7f);
            if(n) desired=desired+(ali*(1.f/n)-f.v)*.55f;
            desired=desired+sep*.9f;
            float alarm=0;
            for(auto& h:hunters) {
                V d=f.p-h.s.p;
                float l=length(d), range=2.2f+h.s.size;
                if(l<range) {
                    V hv=unit(h.s.v);
                    V perp=d-hv*dot(d,hv);
                    float w=1-l/range; w*=w;
                    desired=desired+unit(perp)*(7*w)+d*(2.5f*w/std::max(l,.1f));
                    alarm=std::max(alarm,w);
                }
            }
            V dv=desired-f.v;
            float lim=(4.f+10*alarm)*dt, l=length(dv);
            if(l>lim) dv=dv*(lim/l);
            f.v=f.v+dv;
            float sp=length(f.v), top=1.9f+2.6f*alarm;
            if(sp>top) f.v=f.v*(top/sp);
            if(sp<.45f) f.v=f.v*(.45f/std::max(sp,1e-3f));
            f.move(dt);
            f.animate(dt);
        }
        simulated+=dt;
    }
public:
    void render(double t) {
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        if(t-simulated>30) {
            // Fast-forward from a cold start or a long pause in coarse steps.
            simulated=t-30;
        }
        while(simulated+step*.5<t) advance(simulated);

        // A slow drift beside and a little below the ball, gazing up toward the light.
        float ft=float(t);
        float yaw=.30f*sinf(ft*.021f)+.12f*sinf(ft*.047f);
        V centre={ball.x*.5f,ball.y,ball.z*.5f};
        V eye=centre+V{sinf(yaw)*-9.f,-2.4f+.4f*sinf(ft*.05f),-cosf(yaw)*9.f};
        V look=centre+V{0,1.2f+.4f*sinf(ft*.037f),0};
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e);
            const Swimmer& s=k<6?hunters[k].s:school[k];
            V side=unit(cross(s.fwd,{0,1,0}));
            float d=s.size*(k<6?1.5f:1.8f);
            eye=s.p-side*d+V{0,s.size*.15f,0}+s.fwd*(s.size*.1f);
            look=s.p;
        }
#endif
        cam.look(eye,look);

        V sun=water.sunWater();
        shadow.aim(sun,ball,15,15,30);
        frame.camera(cam,W,H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        for(int i=0;i<6;++i) {
            const Swimmer& s=hunters[i].s;
            frame.user(1+i,s.p-s.fwd*(s.size*.45f),.5f+s.size*.8f);
        }
        water.drift(frame,t);
        frame.upload();

        kit.clear();
        for(auto& f:school) kit.lists[0].push_back(f.instance());
        for(auto& h:hunters) kit.lists[h.s.species].push_back(h.s.instance());
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        shadow.beginStatic();
        shadow.beginDynamic();
        glClear(GL_DEPTH_BUFFER_BIT);
        kit.draw(true);

        pipe.beginScene();
        water.drawBackground(pipe);
        kit.draw(false);
        water.drawParticles(pipe,5000,night>0?900:0);
        pipe.resolve();
        pipe.volume(water.volume);
        Grade g;
        g.exposure=lerpf(1.05f,5.f,night);
        g.bloom=lerpf(.05f,.09f,night);
        g.vignette=.32f;
        g.saturation=lerpf(1.08f,.8f,night);
        g.contrast=1.04f;
        pipe.present(g,t);
    }
};

} // namespace ocean
using ocean::Scene;
