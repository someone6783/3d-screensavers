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

SCAN(sardine,"sardine")
SCAN(yellowfin,"yellowfin")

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
        s.waves=1.05f; s.stiffness=2.6f; s.pivot=.38f;
        s.scan=scan_sardine; s.look={1.f,.75f,.24f,.3f,.35f}; s.look.live(1.4f,1.3f);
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
        s.waves=.85f; s.stiffness=4.2f; s.pivot=.40f; s.amplitude=.9f; s.sway=.08f; s.breath=0;
        s.scan=scan_yellowfin; s.look={1.f,.6f,.28f,.2f,.25f}; s.look.live(1.7f,1.5f);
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
        s.waves=.86f; s.stiffness=3.4f; s.pivot=.40f; s.amplitude=.9f; s.sway=.08f; s.breath=0;
        s.rings=48; s.sides=26;
    }
    return out;
}

struct Hunter {
    Swimmer s;
    // Tuna patrol, dash through the ball and swing out again. Sailfish close
    // in with the sail furled, raise it beside the ball, and slash.
    enum {Patrol,Strike,Slash,Away} doing=Patrol;
    double until=0;
    V aim{};              // where in the ball it strikes, from the centre
    float orbit=8,height=0,dir=1,slash=0;
    bool sail() const {return s.species==2;}
};

class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Camera cam;
    Water water;
    World open;            // nothing to swim round but one another
    Shoal school;
    std::vector<Hunter> hunters;
    V ball{0,-9,0},radii{2.6f,1.9f,2.6f},axis{0,1,0};
    float roam=2.2f;
    double simulated=0, previous=0;
    float night=0,target=0;
    unsigned strikes=0;
    static constexpr float step=1.f/60;
    V ballAt(double t) const {
        return {roam*sinf(t*.037f)+.36f*roam*sinf(t*.083f),-9.f+1.1f*sinf(t*.029f),
                1.6f*sinf(t*.031f+1.3f)};
    }
    // A slow drift beside and a little below the ball, gazing up toward the light.
    void place(double t,V& eye,V& look) const {
        const double ft=t;
        V b=ballAt(t);
        float yaw=.30f*sinf(ft*.021f)+.12f*sinf(ft*.047f);
        V centre={b.x*.5f,b.y,b.z*.5f};
        eye=centre+V{sinf(yaw)*-8.6f,-2.2f+.4f*sinf(ft*.05f),-cosf(yaw)*8.6f};
        look=centre+V{0,.75f+.4f*sinf(ft*.037f),0};
    }
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(2048,false);
        water.sunAir=unit({.22f,.86f,.46f});
        water.init(palette,"#define SHAFT_STEPS 10");
        kit.init(species(),water.env.c_str(),paint);
        cam.aspect=float(w)/h;
        cam.fovy=fitFov(40,cam.aspect);
        cam.far=90;
        Random rnd(4711);
        // On a wide screen the ball is longer, holds more fish and roams further.
        float wide=std::clamp(cam.halfWidth(9)/5.8f,.75f,2.f);
        radii={2.5f*powf(wide,.8f),1.85f,2.5f};
        roam=std::max(.5f,cam.halfWidth(9)*.38f);
        ball=ballAt(0);
        school.speed=1.05f; school.space=1.15f; school.sight=2.6f;
        school.align=1.2f; school.cohere=.35f; school.part=1.3f;
        int n=int(3200*std::clamp(wide,.8f,1.6f));
        for(int i=0;i<n;++i) {
            Swimmer f;
            V o;
            do o=rnd.inBox({-1,-1,-1},{1,1,1}); while(dot(o,o)>1);
            o=mul(o,radii);
            f.p=ball+o;
            f.v=unit(cross({0,1,0},o)+V{rnd(-.2f,.2f),0,rnd(-.2f,.2f)})*1.1f;
            f.fwd=unit(f.v);
            f.size=rnd(.17f,.22f);
            f.seed=rnd();
            f.phase=rnd(0,tau);
            f.species=0;
            f.maxTurn=3.2f; f.accel=2.6f; f.maxPitch=.8f;
            f.gait.coast=.5f; f.gait.stride=.7f; f.gait.lean=.16f;
            school.fish.push_back(f);
        }
        for(int i=0;i<6;++i) {
            Hunter h;
            bool sail=i>=4;
            Swimmer& s=h.s;
            s.species=sail?2:1;
            s.size=sail?rnd(2.3f,2.6f):rnd(1.25f,1.55f);
            s.cruise=sail?1.2f:1.7f;
            s.maxTurn=sail?.75f:.95f;
            s.maxPitch=.45f;
            s.accel=sail?2.2f:3.f;
            s.gait.coast=sail?.7f:.35f;
            s.gait.stride=.72f; s.gait.idle=.5f; s.gait.lean=.55f; s.gait.row=.2f; s.gait.supple=.7f;
            s.gait.furl=sail?.96f:.55f;
            s.seed=rnd();
            h.orbit=rnd(1.3f,2.2f);
            h.height=rnd(-1.8f,1.6f);
            h.dir=i<4?1.f:-1.f;   // the tuna hunt as a pack
            float a=i<4?-.6f-i*.45f:rnd(0,tau);
            s.p=ball+V{cosf(a)*(radii.x+2.5f),h.height,sinf(a)*(radii.z+2.5f)};
            s.v=V{-sinf(a),0,cosf(a)}*(s.cruise*h.dir);
            s.fwd=unit(s.v);
            h.until=5+(i<4?i*1.7f:9+i*5.f);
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
    void setScale(float s) {pipe.setScale(s);}
private:
    void hunt(Hunter& h,double t,V eye) {
        const float dt=step;
        Swimmer& s=h.s;
        V rel=s.p-ball, desired;
        float edge=length(V{rel.x/radii.x,rel.y/radii.y,rel.z/radii.z}); // 1 at the edge of the ball
        float quick=s.maxTurn;
        switch(h.doing) {
        case Hunter::Patrol: {
            // Circle well outside, closing in as the time to strike comes.
            V flat={rel.x/(radii.x+3),0,rel.z/(radii.z+3)};
            float r=length(flat), close=float(ease(1-(h.until-t)/4));
            V in=flat*(1/std::max(r,.1f)), around=unit(cross({0,h.dir,0},in));
            float wanted=lerpf(h.orbit,.95f,close);
            desired=around*s.cruise+in*((wanted-r)*1.6f)+V{0,(ball.y+h.height-s.p.y)*.35f,0};
            if(t>h.until) {
                Random rnd(7717u*++strikes);
                h.aim=mul(rnd.inBox({-.45f,-.45f,-.45f},{.45f,.45f,.45f}),radii);
                h.doing=Hunter::Strike;
                h.until=t+7;
            }
            break;
        }
        case Hunter::Strike: {
            V to=ball+h.aim-s.p; float d=length(to);
            if(h.sail()) {
                // Creep up, sail rising, until the bill is among the fish.
                float near=ease((3.2f-(d-1.4f))/2.4f);
                s.gait.furl=lerpf(.96f,.0f,near);
                desired=to*(lerpf(2.4f,.9f,near)/std::max(d,.1f));
                if(edge<1.05f) {h.doing=Hunter::Slash; h.until=t+1.5; h.slash=0;}
            } else {
                desired=to*(5.6f/std::max(d,.1f));
                quick*=1.7f;
                if(d<.9f) {h.doing=Hunter::Away; h.until=t+2.2;}
            }
            if(t>h.until) {h.doing=Hunter::Away; h.until=t+2;}
            break;
        }
        case Hunter::Slash:
            // Whip the bill from side to side.
            h.slash+=dt*tau*1.9f;
            desired=unit(s.v+cross(s.fwd,{0,1,0})*(1.1f*cosf(h.slash)))*1.6f;
            quick*=5;
            if(t>h.until) {h.doing=Hunter::Away; h.until=t+3;}
            break;
        case Hunter::Away: {
            // Carry on through and peel off, up or down, clear of the ball.
            if(h.sail()) s.gait.furl=std::min(.96f,s.gait.furl+dt*.8f);
            V out=unit(V{rel.x,h.height*.5f,rel.z});
            desired=unit(unit(s.v)+out*.35f)*(s.cruise*(h.sail()?1.4f:2.2f));
            if(t>h.until && edge>1.3f) {
                Random rnd(3331u*++strikes);
                h.doing=Hunter::Patrol;
                h.until=t+rnd(h.sail()?14:7,h.sail()?30:17);
                h.height=rnd(-1.8f,1.6f);
                h.orbit=rnd(1.3f,2.2f);
            }
            break;
        }}
        // Keep clear of the camera, the surface and the other hunters.
        V c=s.p-eye; float cd=length(c);
        if(cd<4.5f) desired=desired+c*((4.5f-cd)*.9f/cd);
        for(auto& o:hunters) if(&o!=&h) desired=desired+giveWay(s,o.s,.8f)*1.5f;
        if(s.p.y>-2.5f) desired.y-=(s.p.y+2.5f)*2;
        std::swap(quick,s.maxTurn);
        s.steer(desired,dt);
        std::swap(quick,s.maxTurn);
        s.move(dt);
        s.animate(dt);
    }
    void advance(double t) {
        ball=ballAt(t);
        V eye,look;
        place(t,eye,look);
        for(auto& h:hunters) hunt(h,t,eye);
        // The ball mills about an axis that slowly tips over.
        const double ft=t;
        axis=unit(V{.45f*sinf(ft*.053f),1,.45f*sinf(ft*.041f+2)});
        school.step(open,step,[&](Swimmer& f,size_t) {
            V rel=f.p-ball;
            V r=rel-axis*dot(rel,axis);
            float rr=length(r);
            V n=r*(1/std::max(rr,.05f));
            float out=length(V{rel.x/radii.x,rel.y/radii.y,rel.z/radii.z});
            V go=cross(axis,n)*(.75f+.25f*f.seed)*(1-f.fear);
            if(out>.9f) go=go-rel*((out-.9f)*1.5f/out);
            if(rr<.55f) go=go+n*((.55f-rr)*1.6f);     // an open core
            go=go+V{0,.12f*sinf(ft*.5f+f.seed*30),0};
            for(auto& h:hunters) {
                // Part before a hunter and close up again behind it.
                V d=f.p-(h.s.p+h.s.v*.12f);
                float reach=1.1f+h.s.size*.75f+.22f*length(h.s.v), l2=dot(d,d);
                if(l2>reach*reach) continue;
                float l=sqrtf(l2)+.01f, near=1-l/reach;
                V hv=unit(h.s.v), aside=d-hv*dot(d,hv);
                go=go+unit(aside)*(6.5f*near)+d*(3*near*near/l);
                if(near>.25f && length(h.s.v)>1.4f) f.startle(std::min(1.f,.35f+near));
            }
            return go;
        });
        simulated+=step;
    }
public:
    void render(double t) {
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        // Fast-forward from a cold start or a long pause.
        if(t-simulated>30) simulated=t-30;
        while(simulated+step<=t) advance(simulated);
        const float ahead=float(t-simulated);

        V eye,look;
        place(t,eye,look);
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e);
            const Swimmer& s=k<6?hunters[k].s:school.fish[k];
            V side=unit(cross(s.fwd,{0,1,0}));
            float d=s.size*(k<6?1.5f:1.8f);
            eye=s.p-side*d+V{0,s.size*.15f,0}+s.fwd*(s.size*.1f);
            look=s.p;
        }
#endif
        cam.look(eye,look);

        V sun=water.sunWater();
        shadow.aim(sun,ball,std::max(9.f,radii.x+5),9,30);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        for(int i=0;i<6;++i) {
            const Swimmer& s=hunters[i].s;
            frame.user(1+i,s.p-s.fwd*(s.size*.45f),.5f+s.size*.8f);
        }
        water.drift(frame,t);
        frame.upload();

        kit.begin(cam,pipe.H);
        for(auto& f:school.fish) kit.add(0,f.instance(ahead));
        for(auto& h:hunters) kit.add(h.s.species,h.s.instance(ahead));
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        shadow.beginDynamic();
        kit.draw(true);
        GPU_MARK("shadow");

        pipe.beginScene();
        kit.draw(false);
        GPU_MARK("fish");
        water.drawBackground(pipe);
        GPU_MARK("background");
        water.drawParticles(pipe,5000,night>0?900:0);
        GPU_MARK("particles");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.05f,5.f,night);
        g.bloom=lerpf(.05f,.09f,night);
        g.vignette=.32f;
        g.saturation=lerpf(1.08f,.8f,night);
        g.contrast=1.04f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace ocean
using ocean::Scene;
