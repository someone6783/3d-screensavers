#pragma once
// Reef mantas at a cleaning station. They circle a coral pinnacle, follow one
// another in trains, hang over it while cleaner wrasse go to work, and now and
// then roll over backwards to feed. Fusiliers stream round the reef and
// anthias dive for cover as each great shape passes overhead.
#include "coral.hpp"

namespace manta {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.088,.030,.023);
const vec3 HORIZON=vec3(.010,.115,.245), ABOVE=vec3(.045,.30,.52), BELOW=vec3(.006,.055,.125);
const vec3 GLOW_WIDE=vec3(.04,.13,.17), GLOW_NARROW=vec3(.28,.42,.45);
const vec3 AMB_UP=vec3(.26,.54,.72), AMB_SIDE=vec3(.13,.29,.42), AMB_DOWN=vec3(.05,.12,.17);
const vec3 SUN_RGB=vec3(1.,.96,.88)*4.6, WINDOW_RGB=vec3(.5,.85,1.)*1.3;
const vec3 NIGHT_TINT=vec3(.5,.72,1.);
const float NIGHT_LEVEL=.05, DEPTH_DIM=.03;
const float CAUSTIC_SCALE=.19, CAUSTIC_GAIN=1.8;
const float SURFACE_SCALE=.07, SURFACE_CHOP=1.05, MIRROR_GAIN=1.1;
const vec3 SNOW_BOX=vec3(26.,13.,26.), SNOW_DRIFT=vec3(.06,-.01,.02), SNOW_TINT=vec3(1.,.98,.9);
const float SNOW_SIZE=.005;
const float SHAFT_SCALE=.1, SHAFT_RANGE=32.;
const vec3 SHAFT_RGB=vec3(.5,.88,1.)*.26;
)glsl";

// --- The mantas -----------------------------------------------------------

struct RayInstance {
    float px,py,pz,size;   // size: half the span
    float fx,fy,fz,phase;
    float ux,uy,uz,flap;   // stroke of the wings, 0 to 1
    float seed,curl,turn,spare;
};

constexpr auto rayVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aData; // part, underside, along, across
layout(location=4) in vec4 iPos;
layout(location=5) in vec4 iFwd;
layout(location=6) in vec4 iUp;
layout(location=7) in vec4 iMisc;
out vec3 vWorld,vNormal,vLocal;
out vec4 vData;
flat out float vSeed;
// The stroke starts at the shoulder and runs out to the tip and back to the
// trailing edge, so the wing is a travelling wave and not a hinged board.
vec3 bent(vec3 p) {
    float a=abs(p.z), out1=pow(a,1.55), ph=iFwd.w-1.35*a+1.25*p.x;
    float lift=.60*iUp.w*out1*sin(ph)+.10*a*a-.045*iUp.w*sin(iFwd.w);
    // In a turn the inner wing drops a little and the outer one reaches.
    lift+=iMisc.z*p.z*a*.16;
    float draw=1.-.20*lift*lift/max(a*a,.04)*a;
    vec3 q=vec3(p.x-.10*out1*abs(iUp.w*cos(ph)),p.y+lift,p.z*draw);
    if(p.x<-.42) {
        float t=-.42-p.x;
        q.z+=t*(.22*sin(iFwd.w*.5-t*3.)-.5*iMisc.z*t); q.y+=t*.16*sin(iFwd.w-t*4.)*iUp.w;
    }
    return q;
}
void main() {
    vec3 p=aPos;
    int part=int(aData.x+.5);
    if(part==1) {
        // The horns: rolled up when cruising, opened into scoops to feed.
        float t=aData.z;
        p.y-=t*t*.10*iMisc.y; p.x-=t*t*.05*iMisc.y;
    }
    vec3 t1=normalize(cross(aNormal,abs(aNormal.y)<.9?vec3(0,1,0):vec3(1,0,0))), t2=cross(aNormal,t1);
    const float e=.01;
    vec3 q=bent(p), n=normalize(cross(bent(p+t1*e)-q,bent(p+t2*e)-q));
    vec3 fwd=iFwd.xyz, up=iUp.xyz, right=cross(fwd,up);
    vWorld=iPos.xyz+(fwd*q.x+up*q.y+right*q.z)*iPos.w;
    vNormal=fwd*n.x+up*n.y+right*n.z;
    vLocal=aPos; vData=aData; vSeed=iMisc.x;
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(vWorld,1.);
#else
    gl_Position=viewProj*vec4(vWorld,1.);
#endif
}
)glsl";
constexpr auto rayFS=R"glsl(
in vec3 vWorld,vNormal,vLocal;
in vec4 vData;
flat in float vSeed;
#ifdef SHADOW_PASS
void main() {}
#else
out vec4 pixel;
void main() {
    vec3 n=normalize(vNormal), v=normalize(camPos.xyz-vWorld), L=sunDir.xyz, l=vLocal;
    if(dot(n,v)<0.) n=-n;
    float a=abs(l.z), under=vData.y, rough=.42;
    int part=int(vData.x+.5);
    vec4 m=texture(noiseTex,vec3(l.xz*1.7,vSeed*7.)), f=texture(noiseTex,vec3(l.xz*6.,vSeed*3.));
    // Above: charcoal, with a pale hooked patch on either shoulder.
    vec3 back=vec3(.022,.026,.034)*(.7+.7*m.r);
    vec2 s=vec2(l.x-.175+.35*(a-.24)*(a-.24)*4.,a-.25);
    float patch1=smoothstep(.13,.045,length(s*vec2(1.55,.72))+(f.r-.5)*.05);
    float hook=smoothstep(.05,.015,abs(l.x-.27+(a-.18)*.9))*smoothstep(.10,.14,a)*smoothstep(.40,.28,a);
    back=mix(back,vec3(.52,.55,.56)*(.8+.3*m.g),max(patch1*.85,hook*.6)*step(.0,l.x+.2));
    back=mix(back,vec3(.30,.32,.33),smoothstep(.90,1.,a)*.7);
    // Below: white, smudged grey at the edges, each with its own spots.
    vec3 belly=vec3(.80,.82,.81)*(.88+.2*m.g);
    float te=vData.z;
    belly=mix(belly,vec3(.10,.11,.12),smoothstep(.62,.95,te+.22*(m.r-.5))*smoothstep(.12,.45,a)*.85);
    belly=mix(belly,vec3(.16,.17,.18),smoothstep(.80,1.,a)*.8);
    vec3 c=cells(l.xz*15.+vSeed*31.);
    float spots=smoothstep(.34,.24,c.x+(f.g-.5)*.12)*step(.74,c.y)*smoothstep(.30,.10,length(l.xz-vec2(-.13,0.)));
    belly=mix(belly,vec3(.03),spots*.95);
    // Five pairs of gill slits.
    float row=(l.x-.055)/.043+a*1.6, slit=smoothstep(.17,.07,abs(fract(row)-.5))*step(0.,row)*step(row,5.);
    slit*=smoothstep(.045,.06,a)*smoothstep(.155,.135,a);
    belly=mix(belly,vec3(.06,.05,.05),slit*.9);
    vec3 albedo=mix(back,belly,under);
    if(part==0 && l.x>.365 && a<.125) albedo=mix(albedo,vec3(.008,.010,.014),smoothstep(.365,.385,l.x)); // the mouth
    if(part==1) albedo=mix(vec3(.03,.034,.04),vec3(.55),under*.6);
    else if(part==2) {albedo=vec3(.012); rough=.1;}
    else if(part==3) albedo=vec3(.02,.023,.03);
    n=normalize(n+(f.rgb-.5)*.07);
    float ndl=dot(n,L);
    vec3 sun=sunLight(vWorld)*shadowAt(vWorld,.0007+.0015*(1.-abs(ndl)));
    vec3 col=albedo*(sun*max(ndl,0.)+ambientLight(n,vWorld));
    // Thin wing edges let a little light through.
    col+=albedo*sun*max(-ndl,0.)*.35*smoothstep(.35,.9,a);
    vec3 h=normalize(L+v);
    float r2=rough*rough, a2=r2*r2, nh=max(dot(n,h),0.);
    float D=min(a2/(PI*pow(nh*nh*(a2-1.)+1.,2.)),40.), fr=.045+.955*pow(1.-max(dot(n,v),0.),5.);
    col+=sun*D*fr*max(ndl,0.)*.3+envRadiance(reflect(-v,n),vWorld)*fr*.5;
    col+=extraLight(vWorld,n)*albedo;
    pixel=vec4(fog(col,vWorld),1.);
}
#endif
)glsl";

struct RayBuilder: Mesh<FishVertex> {
    static float spline(const std::vector<std::array<float,2>>& k,float a) {
        int n=k.size(), j=1;
        while(j<n-1 && k[j][0]<a) ++j;
        auto &p0=k[std::max(0,j-2)], &p1=k[j-1], &p2=k[j], &p3=k[std::min(n-1,j+1)];
        float h=p2[0]-p1[0], u=std::clamp((a-p1[0])/h,0.f,1.f);
        float m1=j>1?h*(p2[1]-p0[1])/(p2[0]-p0[0]):p2[1]-p1[1], m2=j<n-1?h*(p3[1]-p1[1])/(p3[0]-p1[0]):p2[1]-p1[1];
        return p1[1]+u*(m1+u*(3*(p2[1]-p1[1])-2*m1-m2+u*(2*(p1[1]-p2[1])+m1+m2)));
    }
    void add(V p,V n,float part,float under,float along,float across) {
        vertices.push_back({p,unit(n),part,under,along,across,{0,0,0}});
    }
    static V surface(float w,float c,float side) {
        static const std::vector<std::array<float,2>> front={{0,.405f},{.13f,.400f},{.20f,.345f},{.32f,.285f},{.5f,.175f},{.7f,.03f},{.87f,-.13f},{1,-.31f}},
            rear={{0,-.42f},{.12f,-.405f},{.28f,-.335f},{.5f,-.235f},{.72f,-.195f},{.88f,-.225f},{1,-.325f}};
        float a=fabsf(w), x0=spline(front,a), x1=spline(rear,a);
        float thick=.098f*expf(-a*a/(.19f*.19f))+.040f*powf(std::max(0.f,1-a),.8f);
        float foil=(.2969f*sqrtf(c)-.126f*c-.3516f*c*c+.2843f*c*c*c-.1015f*c*c*c*c)/.1f*2;
        // The mouth keeps the head broad at the front.
        float blunt=sat(1-a/.16f)*sat(1-c/.12f)*.5f;
        return {lerpf(x0,x1,c),side*thick*(foil+blunt*sqrtf(sat(c*30)))*(side<0?.72f:1.f),w};
    }
    void build() {
        const int span=64, chord=16;
        for(float side:{1.f,-1.f}) for(int i=0;i<=span;++i) for(int j=0;j<=chord;++j) {
            float w=2.f*i/span-1; w=std::copysign(powf(fabsf(w),1.15f),w);
            float c=j/float(chord); c=c*c*(3-2*c)*.35f+c*c*.65f;
            if(i<span && j<chord) {
                unsigned k=vertices.size(), st=chord+1;
                if(side>0) indices.insert(indices.end(),{k,k+st,k+1,k+1,k+st,k+st+1});
                else indices.insert(indices.end(),{k,k+1,k+st,k+1,k+st+1,k+st});
            }
            const float e=.004f;
            float cc=std::clamp(c,e,1-e), ww=std::clamp(w,-.985f,.985f);
            V n=cross(surface(ww+e,cc,side)-surface(ww-e,cc,side),surface(ww,cc+e,side)-surface(ww,cc-e,side));
            if(n.y*side<0) n=neg(n);
            add(surface(w,c,side),n,0,side<0,c,w);
        }
        for(float s:{1.f,-1.f}) {
            // A horn: a flattened paddle, turned on edge.
            V a={.33f,-.012f,s*.150f}, mid={.47f,-.018f,s*.158f}, b={.575f,-.05f,s*.118f};
            const int rows=12, sides=12;
            for(int i=0;i<=rows;++i) for(int j=0;j<=sides;++j) {
                cell(i,j,rows,sides);
                float t=i/float(rows), g=tau*j/sides;
                V p=a*((1-t)*(1-t))+mid*(2*t*(1-t))+b*(t*t), d=unit((mid-a)*(2*(1-t))+(b-mid)*(2*t));
                V u=unit(cross(d,{0,1,0})), w=cross(u,d);
                float tall=.052f*sqrtf(std::max(0.f,1-powf(t,3.f)))*(1-.35f*t), wide=.015f*sqrtf(std::max(0.f,1-t*t*t));
                add(p+w*(tall*cosf(g))+u*(wide*sinf(g)),w*(cosf(g)*wide)+u*(sinf(g)*tall)+d*(t*.01f),1,sinf(g)*s>0?.0f:1.f,t,0);
            }
            V eye={.315f,.012f,s*.182f};
            for(int i=0;i<=6;++i) for(int j=0;j<=10;++j) {
                cell(i,j,6,10);
                float th=pi*i/6, ph=tau*j/10;
                V d={sinf(th)*cosf(ph),cosf(th),sinf(th)*sinf(ph)};
                add(eye+d*.019f,d,2,0,0,0);
            }
        }
        // The tail, and the small fin at its root.
        for(int i=0;i<=22;++i) for(int j=0;j<=6;++j) {
            cell(i,j,22,6);
            float t=i/22.f, g=tau*j/6, r=.019f*(1-t)*(1-.5f*t)+.0022f;
            V d={0,cosf(g),sinf(g)};
            add(V{-.385f-.78f*t,.004f,0}+d*r,d,3,0,t,0);
        }
        for(int i=0;i<=5;++i) for(int j=0;j<=3;++j) {
            cell(i,j,5,3);
            float t=i/5.f, k=j/3.f;
            add({-.33f-.085f*t-.05f*k,.012f+.055f*k*sqrtf(sinf(pi*std::min(.97f,.22f+.75f*t))),0},{0,0,1},3,0,k,0);
        }
    }
};

struct RayKit {
    GLuint vao=0,inst=0;
    int count=0;
    Batch mesh;
    Shader main,shadow;
    void init(const char* env) {
        RayBuilder b;
        b.build();
        mesh={0,int(b.indices.size())};
        vao=b.upload();
        glGenBuffers(1,&inst);
        glBindBuffer(GL_ARRAY_BUFFER,inst);
        for(int i=0;i<4;++i) {
            glEnableVertexAttribArray(4+i);
            glVertexAttribDivisor(4+i,1);
            glVertexAttribPointer(4+i,4,GL_FLOAT,GL_FALSE,sizeof(RayInstance),reinterpret_cast<void*>(size_t(i)*16));
        }
        glBindVertexArray(0);
        main.build(env,"",rayVS,rayFS,"manta");
        shadow.build(env,"#define SHADOW_PASS",rayVS,rayFS,"manta shadow");
    }
    void upload(const std::vector<RayInstance>& list) {
        count=list.size();
        glBindBuffer(GL_ARRAY_BUFFER,inst);
        glBufferData(GL_ARRAY_BUFFER,count*sizeof(RayInstance),list.data(),GL_STREAM_DRAW);
    }
    void draw(bool shadowPass) const {
        (shadowPass?shadow:main).use();
        glBindVertexArray(vao);
        mesh.draw(count);
        glBindVertexArray(0);
    }
};

struct Manta {
    Explorer e;
    float half=1.8f;                 // half the span
    float phase=0,flap=.5f,curl=0;
    double beat=0; bool stroke=true; // strokes for a while, then glides
    float roll=0,radius=1.6f;        // a backward loop in progress, radians left
    double feed=30;                  // when it may next loop
    int leader=-1;                   // whom it follows, if anyone
    double choose=20;
    RayInstance instance(float ahead) const {
        const Swimmer& s=e.s;
        V p=s.p+s.v*ahead, f=s.fwd, u=s.up;
        if(roll>0) {
            V r=cross(f,u); float a=length(s.v)/radius*ahead;
            f=rotate(f,r,a); u=rotate(u,r,a);
        }
        return {p.x,p.y,p.z,half,f.x,f.y,f.z,phase,u.x,u.y,u.z,flap,s.seed,curl,s.turn,0};
    }
};

// --- The fish -------------------------------------------------------------

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x, v=d.y;
    float m=fbm3(vec3(lp.xy*6.,seed*5.));
    k.rough=.33;
    if(species==0) {
        // Yellow and blueback fusilier.
        vec3 blue=vec3(.05,.36,.85), belly=vec3(.86,.88,.92);
        k.albedo=mix(belly,blue,smoothstep(-.55,-.05,v))*(.9+.2*m);
        float gold=smoothstep(-.08,.08,v-(.95-1.75*s));
        k.albedo=mix(k.albedo,vec3(1.,.72,.05),gold);
        k.silver=.35*(1.-gold); k.irid=.3; k.scale=.013;
    } else if(species==1) {
        // Anthias: orange females, a few magenta males.
        bool male=seed<.16;
        vec3 top=male?vec3(.80,.14,.42):vec3(1.,.36,.06), low=male?vec3(.95,.45,.55):vec3(1.,.62,.36);
        k.albedo=mix(low,top,smoothstep(-.6,.2,v))*(.88+.24*m);
        float cheek=smoothstep(.03,.01,abs(lp.y+.02+(s-.09)*.55))*smoothstep(.05,.08,s)*(1.-smoothstep(.20,.24,s));
        k.albedo=mix(k.albedo,vec3(.75,.35,.85),cheek*.8);
        k.silver=.08; k.irid=.15; k.scale=.018;
    } else if(species==2) {
        // Raccoon butterflyfish: gold, dusky above, a black mask.
        k.albedo=mix(vec3(1.,.66,.05),vec3(.62,.33,.05),smoothstep(-.1,.9,v))*(.88+.24*m);
        float lines=smoothstep(.22,.05,abs(fract(dot(vec2(s,lp.y),vec2(17.,-21.)))-.5))*smoothstep(.2,.3,s);
        k.albedo*=1.-.25*lines;
        float mask=smoothstep(.05,.03,abs(s-.095+.02*v))*smoothstep(-.5,-.3,v);
        float white=smoothstep(.024,.012,abs(s-.165+.03*v));
        k.albedo=mix(k.albedo,vec3(.93),white);
        k.albedo=mix(k.albedo,vec3(.02),mask);
        float shoulder=smoothstep(.055,.03,abs(s-.235+.13*(1.-v)))*smoothstep(.15,.4,v);
        k.albedo=mix(k.albedo,vec3(.03),shoulder);
        k.silver=.08; k.scale=.016;
    } else if(species==3) {
        // Cleaner wrasse: a black stripe that widens along an electric blue body.
        k.albedo=mix(vec3(.88,.93,1.),vec3(.06,.42,1.),smoothstep(.15,.65,s));
        float band=smoothstep(.05,-.05,abs(v-.05)-(.10+.75*s*s));
        k.albedo=mix(k.albedo,vec3(.01,.012,.02),band);
        k.silver=.15; k.irid=.3;
    } else if(species==4) {
        // Remora: slate grey with a dark stripe edged in white.
        k.albedo=mix(vec3(.42,.45,.46),vec3(.13,.15,.17),smoothstep(-.6,.5,v))*(.8+.35*m);
        float band=smoothstep(.36,.22,abs(v));
        k.albedo=mix(k.albedo,vec3(.55),smoothstep(.55,.4,abs(v))*(1.-band)*.6);
        k.albedo=mix(k.albedo,vec3(.05,.055,.06),band);
        k.silver=.08; k.rough=.45;
    } else {
        // Whitetip reef shark.
        vec3 back=vec3(.17,.175,.17), belly=vec3(.70,.71,.68);
        k.albedo=mix(belly,back,smoothstep(-.5,-.05,v+(m-.5)*.3))*(.8+.35*m);
        float slits=smoothstep(.25,.1,abs(fract((s-.175)*62.)-.5))*step(.175,s)*step(s,.255)*smoothstep(.55,.35,abs(v-.02));
        k.albedo*=1.-.6*slits;
        k.albedo*=1.-.5*mouthLine(lp,d,.07,-.022,-.034,.004);
        k.silver=.04; k.rough=.5;
    }
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float u=d.x, r=d.y;
    float n=fin==4?24.:fin==5?12.:16.;
    float ray=smoothstep(.42,.0,abs(fract(u*n)-.5));
    float edge=1.-smoothstep(.82,1.,r-.06*ray);
    k.alpha=(.65+.3*ray)*edge; k.trans=.5; k.rough=.45;
    if(species==0) {k.albedo=fin==4?vec3(1.,.76,.06):vec3(.65,.72,.85); if(fin!=4) k.alpha*=.6;}
    else if(species==1) k.albedo=seed<.16?vec3(.85,.20,.50):mix(vec3(1.,.50,.12),vec3(.9,.45,.8),smoothstep(.6,.95,r));
    else if(species==2) {k.albedo=vec3(1.,.62,.05); k.alpha=(.85+.1*ray)*edge;}
    else if(species==3) {k.albedo=mix(vec3(.05,.3,.95),vec3(.01),fin==4?smoothstep(.42,.3,abs(u-.5)):.3); k.alpha*=.9;}
    else if(species==4) k.albedo=vec3(.10,.11,.12);
    else {
        // A shark's fins are solid; the dorsal and upper tail are white tipped.
        k.albedo=vec3(.17,.175,.17); k.trans=.05; k.rough=.55; k.alpha=1.-smoothstep(.97,1.,r);
        if(fin==1 || (fin==4 && u>.5)) k.albedo=mix(k.albedo,vec3(.88),smoothstep(.70,.78,r+(fin==4?u-1.:0.)));
    }
}
void eyePaint(inout Skin k,float r) {}
)glsl";

inline std::vector<Spec> species() {
    std::vector<Spec> out(6);
    {
        Spec& s=out[0]; // Fusilier
        s.body={{0,.014f,-.014f,.010f},{.05f,.052f,-.046f,.032f},{.12f,.082f,-.074f,.046f},{.25f,.10f,-.092f,.053f},
                {.40f,.098f,-.09f,.05f},{.55f,.074f,-.068f,.038f},{.68f,.042f,-.04f,.023f},{.76f,.028f,-.027f,.015f},{.79f,.026f,-.025f,.013f}};
        s.bodyEnd=.79f; s.nose=.028f; s.keel=.2f;
        s.dorsal={.28f,.70f,.05f,.055f,.02f,.2f,.7f,1.1f};
        s.anal={.54f,.70f,.045f,.05f,.02f,.2f,.8f,1.1f};
        s.caudal={.34f,.23f,.75f,1.05f,.05f};
        s.pectoral={.20f,-.02f,.12f,.025f,.5f,.25f};
        s.eyeS=.07f; s.eyeY=.015f; s.eyeR=.026f; s.iris={.75f,.78f,.8f};
        s.waves=.92f; s.stiffness=2.6f; s.pivot=.38f; s.rings=16; s.sides=10; s.detail=0;
    }
    {
        Spec& s=out[1]; // Anthias
        s.body={{0,.018f,-.02f,.014f},{.05f,.075f,-.065f,.036f},{.12f,.12f,-.105f,.05f},{.26f,.15f,-.13f,.056f},
                {.42f,.135f,-.12f,.05f},{.57f,.095f,-.085f,.036f},{.68f,.055f,-.05f,.022f},{.74f,.045f,-.042f,.017f}};
        s.bodyEnd=.74f; s.nose=.028f; s.keel=.25f;
        s.dorsal={.20f,.64f,.09f,.10f,.06f,.12f,.4f,1.1f};
        s.anal={.48f,.62f,.08f,.10f,.03f,.35f,.8f,1.15f};
        s.caudal={.42f,.27f,.80f,.95f,.12f};
        s.pectoral={.25f,-.02f,.13f,.035f,.5f,.25f};
        s.pelvic={.26f,0,.14f,.02f,.3f,.5f};
        s.eyeS=.085f; s.eyeY=.03f; s.eyeR=.030f; s.iris={.65f,.45f,.75f};
        s.waves=.9f; s.stiffness=2.3f; s.pivot=.37f; s.rings=16; s.sides=10; s.detail=0;
    }
    {
        Spec& s=out[2]; // Butterflyfish
        s.body={{0,.010f,-.014f,.009f},{.04f,.045f,-.045f,.022f},{.09f,.13f,-.11f,.040f},{.20f,.27f,-.22f,.056f},
                {.35f,.31f,-.28f,.060f},{.50f,.27f,-.26f,.050f},{.62f,.17f,-.17f,.034f},{.71f,.07f,-.07f,.018f},{.75f,.06f,-.06f,.015f}};
        s.bodyEnd=.75f; s.nose=.018f; s.keel=.45f; s.round=1.8f;
        s.dorsal={.22f,.71f,.08f,.12f,.05f,.72f,.4f,1.2f};
        s.anal={.44f,.71f,.08f,.13f,.05f,.6f,.7f,1.2f};
        s.caudal={.26f,.15f,-.05f,2.f,0};
        s.pectoral={.27f,-.03f,.14f,.04f,.5f,.25f};
        s.pelvic={.28f,0,.13f,.03f,.3f,.5f};
        s.eyeS=.095f; s.eyeY=.035f; s.eyeR=.026f; s.iris={.4f,.25f,.1f};
        s.waves=.7f; s.stiffness=2.8f; s.pivot=.36f; s.amplitude=.55f;
    }
    {
        Spec& s=out[3]; // Cleaner wrasse
        s.body={{0,.010f,-.010f,.008f},{.05f,.040f,-.036f,.028f},{.15f,.066f,-.06f,.042f},{.35f,.075f,-.068f,.046f},
                {.55f,.066f,-.06f,.038f},{.70f,.048f,-.045f,.026f},{.80f,.04f,-.038f,.02f}};
        s.bodyEnd=.80f; s.nose=.02f;
        s.dorsal={.25f,.76f,.03f,.045f,.03f,.6f,.6f,1.f};
        s.anal={.50f,.76f,.03f,.04f,.03f,.5f,.7f,1.f};
        s.caudal={.17f,.15f,-.02f,1.6f,0};
        s.pectoral={.22f,-.01f,.09f,.03f,.5f,.25f};
        s.eyeS=.07f; s.eyeY=.018f; s.eyeR=.022f; s.iris={.6f,.35f,.2f};
        s.waves=1.f; s.stiffness=2.f; s.pivot=.38f; s.rings=16; s.sides=10; s.detail=0;
    }
    {
        Spec& s=out[4]; // Remora
        s.body={{0,.010f,-.020f,.030f},{.04f,.028f,-.035f,.045f},{.14f,.042f,-.046f,.056f},{.30f,.048f,-.052f,.054f},
                {.50f,.042f,-.044f,.042f},{.68f,.028f,-.028f,.026f},{.78f,.020f,-.020f,.016f},{.82f,.019f,-.019f,.014f}};
        s.bodyEnd=.82f; s.nose=.03f;
        s.dorsal={.50f,.76f,.05f,.065f,.02f,.15f,.6f,1.f};
        s.anal={.50f,.76f,.05f,.065f,.02f,.15f,.6f,1.f};
        s.caudal={.16f,.15f,.18f,1.4f,0};
        s.pectoral={.20f,.0f,.10f,.03f,.5f,.1f};
        s.pelvic={.21f,0,.08f,.02f,.3f,.5f};
        s.eyeS=.075f; s.eyeY=.0f; s.eyeR=.016f; s.iris={.5f,.5f,.4f};
        s.waves=1.f; s.stiffness=2.2f; s.pivot=.4f; s.rings=24; s.sides=14;
    }
    {
        Spec& s=out[5]; // Whitetip reef shark
        s.body={{0,.010f,-.016f,.028f},{.04f,.028f,-.030f,.050f},{.10f,.046f,-.042f,.062f},{.22f,.064f,-.056f,.066f},
                {.36f,.064f,-.058f,.062f},{.52f,.048f,-.044f,.046f},{.66f,.030f,-.028f,.028f},{.74f,.021f,-.020f,.018f},{.77f,.020f,-.019f,.016f}};
        s.bodyEnd=.77f; s.nose=.02f; s.keel=.1f;
        s.dorsal={.36f,.48f,.015f,.115f,.012f,.62f,.5f,.35f,.8f};
        s.dorsal2={.63f,.70f,.010f,.060f,.010f,.6f,.5f,.4f,.8f};
        s.anal={.64f,.71f,.010f,.055f,.010f,.6f,.6f,.5f,.8f};
        s.caudal={.26f,.21f,.62f,.9f,.28f};
        s.pectoral={.25f,-.030f,.165f,.075f,1.5f,.35f};
        s.pelvic={.52f,0,.06f,.04f,.6f,.5f};
        s.eyeS=.065f; s.eyeY=.012f; s.eyeR=.011f; s.iris={.6f,.62f,.5f}; s.pupil=.35f;
        s.waves=.9f; s.stiffness=2.f; s.pivot=.40f; s.amplitude=1.05f; s.rings=44; s.sides=24;
    }
    return out;
}

constexpr float seabed=-11.f;
inline float ground(float x,float z) {
    float h=seabed+.9f*(valueNoise(x*.07f,z*.07f,5)-.5f)+.25f*(valueNoise(x*.21f,z*.21f,9)-.5f);
    return h+1.8f*ease((z-20)/18)-.5f*ease((-1.5f-z)/4);
}

struct Reef: Garden {
    using Garden::Garden;
    V current=unit(V{1,0,.25f});
    // Heads of rock piled on one another, widest at the foot.
    void bommie(V at,float r,float h,int rocks,bool feature) {
        at.y=ground(at.x,at.z);
        // A core, so there are no gaps to see through.
        for(int k=0;k<3;++k) rock(at+V{0,h*(.1f+.27f*k),0},{r*(.62f-.14f*k),h*.24f,r*(.62f-.14f*k)});
        for(int k=0;k<rocks;++k) {
            float t=(k+.5f)/rocks, y=h*t*.86f, a=k*2.39996f+at.x, wide=r*(1-.62f*t);
            float s=r*rnd(.26f,.44f)*(1-.25f*t);
            V c=at+V{cosf(a)*wide*.72f,y,sinf(a)*wide*.72f};
            rock(c,{s*rnd(.95f,1.2f),s*rnd(.75f,1.f),s*rnd(.9f,1.1f)});
        }
        if(!feature) return;
        world.features.push_back({at+V{0,h*.45f,0},r*.95f,h*.35f});
        world.features.push_back({at+V{0,h*1.02f,0},r*.45f,h*.25f});
    }
    // Growth, placed by feeling for the surface from outside.
    void grow(V at,float r,float h,int n,float size) {
        at.y=ground(at.x,at.z);
        for(int k=0;k<n;++k) {
            float a=rnd(0,tau), t=powf(rnd(),.8f);
            if(rnd()<.6f) a=-pi*.5f+rnd(-1.4f,1.4f); // more on the side in view
            V d=unit(V{cosf(a),rnd(-.05f,.9f),sinf(a)}), from=at+V{0,h*t*.8f,0}+d*(r*2.2f);
            float far=world.clear(from,neg(d),.02f,r*2.2f);
            if(far>r*2.1f) continue;
            V p=from-d*far, up; world.at(p,&up);
            if(p.y<ground(p.x,p.z)+.1f) continue;
            V side=unit(cross({0,1,0},current)+V{rnd(-.35f,.35f),0,rnd(-.35f,.35f)});
            float s=size*rnd(.55f,1.15f), c=rnd();
            p=p-up*.05f;
            if(up.y>.55f) {
                if(c<.30f) staghorn(p,s*.62f); else if(c<.50f) table(p,s*.85f,s*.42f); else if(c<.74f) lump(p,s*.42f,up);
                else if(c<.88f) sponge(p,s*.7f); else fan(p,s,side);
            } else {
                if(c<.40f) fan(p,s*1.15f,side); else if(c<.62f) lump(p,s*.36f,up); else if(c<.84f) sponge(p,s*.75f); else whips(p,s);
            }
        }
    }
    void garden() {
        const struct {V at; float r,h; int rocks,corals; bool feature;} heads[]={
            {{1.4f,0,7.6f},2.6f,3.9f,26,120,true}, {{-6.2f,0,11.f},2.3f,2.5f,17,46,true}, {{8.2f,0,11.5f},2.5f,3.f,18,46,true},
            {{-3.4f,0,2.4f},1.2f,1.1f,8,26,false}, {{4.7f,0,1.6f},1.1f,.9f,8,24,false}, {{-12.f,0,19.f},3.2f,3.8f,16,18,true},
            {{14.5f,0,21.f},3.6f,4.4f,16,16,true}, {{1.f,0,24.f},3.f,2.8f,10,10,false}, {{-11.f,0,5.f},1.8f,1.7f,9,18,false}, {{11.8f,0,4.6f},1.7f,1.5f,9,16,false},
        };
        for(auto& b:heads) bommie(b.at,b.r,b.h,b.rocks,b.feature);
        for(auto& b:heads) grow(b.at,b.r,b.h,b.corals,b.at.z>18?1.2f:b.r>2?1.02f:.74f);
        for(int k=0;k<70;++k) {
            float x=rnd(-14,14), z=rnd(-.8f,16);
            V p={x,ground(x,z),z};
            if(world.at(p+V{0,.35f,0})<.25f) continue;
            float s=rnd(.25f,.6f);
            if(rnd()<.45f) rock(p+V{0,s*.1f,0},{s,s*.6f,s*.85f});
            else settle(p,s*1.2f,unit(cross({0,1,0},current)));
        }
    }
};

class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    RayKit rays;
    Camera cam;
    Water water;
    Shader reefShader,reefShadow,reefDepth;
    GLuint reefVAO=0;
    Batch reefPart,sandPart;
    World world;
    std::vector<Manta> mantas;
    std::vector<Explorer> residents;
    struct Rider {int host; V at; Swimmer s;};
    std::vector<Rider> riders;
    Shoal fusiliers,anthias;
    std::vector<V> homes; // where each anthias hovers
    const V station{1.4f,seabed+4.8f,7.6f};
    double simulated=0,previous=0;
    unsigned dice=0;
    float night=0,target=0;
    static constexpr float step=1.f/60;
    void place(double t,Camera& c) const {
        float ft=float(t);
        V eye={2.6f*sinf(ft*.019f)+.8f*sinf(ft*.043f+1),-8.6f+.5f*sinf(ft*.016f+2),-3.2f+.9f*sinf(ft*.012f)};
        V look={eye.x*.35f+.6f+.6f*sinf(ft*.011f+1),-6.95f+.35f*sinf(ft*.021f),8.5f};
        c.look(eye,look);
    }
    V polite(const Swimmer& s,const Camera& c,float room) const {
        V f{};
        V d=s.p-c.pos; float l=length(d);
        if(l<room) f=f+d*((room-l)*1.2f/std::max(l,.05f));
        float roof=-1.1f-room*.25f;
        if(s.p.y>roof) f.y-=(s.p.y-roof)*1.5f;
        return f;
    }
    // Strokes for a few beats, then glides. Harder when climbing or speeding up.
    void wings(Manta& m,double t,float want) {
        Swimmer& s=m.e.s;
        if(t>m.beat) {
            Random rnd(++dice*37u);
            m.stroke=!m.stroke;
            m.beat=t+(m.stroke?rnd(5,11):rnd(2.5f,6));
        }
        float speed=length(s.v), effort=.15f+1.2f*sat((want-speed)/.4f)+1.3f*sat(s.fwd.y*1.4f)+(m.roll>0?.7f:0.f);
        float drive=std::min(1.f,(m.stroke?.52f:.07f)+effort*.45f);
        m.flap+=(drive-m.flap)*(1-expf(-step*1.6f));
        m.phase=fmodf(m.phase+step*tau*(.20f+.20f*m.flap)*(2.f/m.half),tau*64);
        m.curl+=((m.roll>0?1.f:.12f)-m.curl)*(1-expf(-step*1.5f));
    }
    void live(size_t index,double t,const Camera& c) {
        Manta& m=mantas[index];
        Swimmer& s=m.e.s;
        if(m.roll>0) {
            // Over backwards in a tight circle, mouth open, belly to the light.
            float speed=length(s.v), turn=speed/m.radius*step;
            V right=unit(cross(s.fwd,s.up));
            s.fwd=unit(rotate(s.fwd,right,turn));
            s.up=unit(rotate(s.up,right,turn));
            s.v=s.fwd*(speed+(.95f-speed)*step*.8f);
            m.roll-=turn;
            if(m.roll<=0) {
                Random rnd(++dice*41u);
                // Often more than once.
                if(rnd()<.45f && world.at(s.p+s.up*m.radius)>m.radius+m.half*.4f) m.roll=tau;
                else {m.roll=0; m.feed=t+rnd(35,80); s.spin={}; s.turn=s.trail=0;}
            }
            s.move(step);
            wings(m,t,.95f);
            return;
        }
        if(t>m.choose) {
            Random rnd(++dice*29u);
            m.choose=t+rnd(18,40);
            int other=int(rnd()*mantas.size());
            m.leader=rnd()<.5f && other!=int(index) && other<int(mantas.size()) && mantas[other].leader!=int(index)?other:-1;
        }
        V want;
        if(m.leader>=0) {
            // In train: close behind and a little below the one ahead.
            const Swimmer& a=mantas[m.leader].e.s;
            V to=a.p-a.fwd*(mantas[m.leader].half*1.5f+m.half*1.3f)-a.up*.5f-s.p;
            float d=length(to);
            want=unit(to)*std::min(1.3f,.25f+d*.45f)+a.v*(.6f*sat(1-d/4));
            float l=length(want); if(l>1.35f) want=want*(1.35f/l);
        } else want=m.e.wish(world,t,[&](const World::Feature& f) {
            V d=f.c-c.pos;
            float z=dot(d,c.fwd), x=fabsf(dot(d,c.right));
            if(z<3 || z>27) return 0.f;
            return (.05f+1-sat((x-c.halfWidth(z)*.7f)/3))*(1.4f-z/27)*(length(f.c-station)<2.5f?3.f:1.f);
        });
        // Never quite still: they need water over their gills.
        float l=length(want);
        if(l<.38f) want=(l>.02f?want*(1/l):s.fwd)*.38f;
        want=want+polite(s,c,m.half*1.25f+1.f);
        for(auto& o:mantas) if(&o!=&m) want=want+giveWay(s,o.e.s,.85f);
        want=world.guide(s,want,step);
        s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
        wings(m,t,length(want));
        // Somewhere clear and in view, with speed in hand: time to feed.
        if(t>m.feed && s.fwd.y>-.15f && length(s.v)>.5f) {
            V mid=s.p+s.up*m.radius, d=mid-c.pos;
            float z=dot(d,c.fwd);
            bool room=mid.y<-m.radius-m.half*.8f-.6f && world.at(mid)>std::min(2.3f,m.radius+m.half*.3f) && z>5 && z<15 && c.sees(mid,-1.f);
            for(auto& o:mantas) if(&o!=&m && length(o.e.s.p-mid)<m.radius+o.half+m.half) room=false;
            #ifdef REEF_TEST
            if(room && getenv("MANTALOG")) fprintf(stderr,"loop: manta %zu at %.1f s\n",index,t);
#endif
            if(room) {m.roll=tau; m.leader=-1; s.up=unit(s.up-s.fwd*dot(s.up,s.fwd));}
        }
    }
    void live(Explorer& e,double t,const Camera& c) {
        Swimmer& s=e.s;
        V want;
        const Manta* client=nullptr;
        if(s.species==3) for(auto& m:mantas) if(m.roll<=0 && length(m.e.s.p-station)<4.2f && length(m.e.s.p-s.p)<4) client=&m;
        if(client) {
            // A client to clean: along the belly, the gills and the wing roots.
            const Swimmer& b=client->e.s;
            float ft=float(t)*.4f+s.seed*40;
            V right=cross(b.fwd,b.up), at=b.p+b.fwd*(client->half*(.1f+.22f*sinf(ft)))+right*(client->half*.38f*sinf(ft*.63f+2))-b.up*(client->half*.16f);
            want=(at-s.p)*2.2f+b.v;
            float l=length(want); if(l>1.5f) want=want*(1.5f/l);
        } else want=e.wish(world,t,[&](const World::Feature& f) {
            V d=f.c-c.pos;
            float z=dot(d,c.fwd), x=fabsf(dot(d,c.right));
            if(z<2 || z>(s.size>1?30:16)) return 0.f;
            if(s.species==3) return length(f.c-station)<4?1.f:.02f;
            return (.05f+1-sat((x-c.halfWidth(z)*.8f)/2))*(s.size>1?.3f+z/20:1.4f-z/16);
        });
        want=want+polite(s,c,1.f+s.size);
        if(!client) for(auto& m:mantas) want=want+giveWay(s,m.e.s,.6f);
        want=world.guide(s,want,step);
        s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
    }
    void advance(double t) {
        Camera c=cam;
        place(t,c);
        for(size_t i=0;i<mantas.size();++i) live(i,t,c);
        for(auto& r:residents) live(r,t,c);
        for(auto& r:riders) {
            // Remoras ride just under the wing, trimming to stay there.
            const Manta& m=mantas[r.host]; const Swimmer& h=m.e.s;
            V right=cross(h.fwd,h.up);
            float ft=float(t)+r.s.seed*30;
            r.s.p=h.p+(h.fwd*(r.at.x+.03f*sinf(ft*.7f))+right*(r.at.z+.03f*sinf(ft*.43f))-h.up*(r.at.y+.012f*sinf(ft*1.1f)))*m.half;
            r.s.v=h.v; r.s.fwd=h.fwd; r.s.up=h.up;
            r.s.amp=.35f+.25f*m.flap; r.s.phase=fmodf(r.s.phase+step*tau*1.6f,tau*64);
            r.s.finPhase=fmodf(r.s.finPhase+step*7,tau*64); r.s.spread=.2f;
        }
        float ft=float(t);
        auto wary=[&](Swimmer& s,V& go,float bold,V cover) {
            for(auto& m:mantas) {
                const Swimmer& b=m.e.s;
                V d=s.p-b.p; float l=length(d), r=m.half*.8f+.5f+bold;
                if(l>=r) continue;
                go=go+(unit(d)+cover)*((1-l/r)*1.5f);
                if(l<r*.6f) s.startle(.7f);
            }
            for(auto& o:residents) if(o.s.size>1) {
                V d=s.p-o.s.p; float l=length(d), r=o.s.size*.8f+.4f;
                if(l<r) {go=go+unit(d)*((1-l/r)*1.6f); if(l<r*.5f) s.startle(.8f);}
            }
        };
        // The fusiliers pour round the pinnacle and away past the others.
        float a=ft*.055f;
        V lead={station.x+(5.2f+2.8f*sinf(ft*.021f))*cosf(a),-7.1f+1.2f*sinf(ft*.037f),station.z+1.f+4.6f*sinf(a)};
        fusiliers.step(world,step,[&](Swimmer& s,size_t) {
            V to=lead-s.p; to.y*=1.5f; float d=length(to);
            V go=to*(fusiliers.speed*.8f*std::min(1.f,std::max(0.f,d-1.3f)*.5f)/std::max(d,.1f));
            wary(s,go,.2f,{});
            return go+polite(s,c,1.3f);
        });
        anthias.step(world,step,[&](Swimmer& s,size_t i) {
            // Each keeps to its patch of the reef, facing the drifting plankton.
            V home=homes[i]+V{.25f*sinf(ft*.4f+s.seed*40),.2f*sinf(ft*.53f+s.seed*70),.25f*cosf(ft*.37f+s.seed*50)}, to=home-s.p;
            float d=length(to);
            V go=to*(anthias.speed*1.5f*std::min(1.f,d*1.4f)/std::max(d,.05f))-unit(s.v)*(anthias.speed*.7f)-V{.05f,0,.012f};
            wary(s,go,.6f,unit(V{station.x,-9.f,station.z}-s.p));
            return go+polite(s,c,1.2f);
        });
        simulated+=step;
    }
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(2048);
        water.sunAir=unit({.40f,.84f,-.20f});
        water.init(palette,"#define SHAFT_STEPS 10");
        kit.init(species(),water.env.c_str(),paint);
        rays.init(water.env.c_str());
        reefShader.build(water.env.c_str(),"",coralVS,coralFS,"reef");
        reefDepth.build(water.env.c_str(),"#define DEPTH_PASS",coralVS,coralFS,"reef depth");
        reefShadow.build(water.env.c_str(),"#define SHADOW_PASS",coralVS,coralFS,"reef shadow");
        cam.aspect=float(w)/h;
        cam.fovy=fitFov(52,cam.aspect);
        cam.far=70;
        world.init({-20,seabed-1.2f,-6},{20,-.4f,28},.25f,2.4f);
        world.floor(ground);
        {
            Reef b(world,2026);
            b.garden();
            int solid=b.indices.size();
            b.terrain(ground,-50,50,-7,48,140,120);
            reefVAO=b.upload();
            reefPart={0,solid}; sandPart={solid,int(b.indices.size())-solid};
#ifdef REEF_TEST
            fprintf(stderr,"Reef: %zu vertices, %zu triangles\n",b.vertices.size(),b.indices.size()/3);
#endif
        }
        Random rnd(12);
        place(0,cam);
        const float crowd=std::clamp(cam.halfWidth(9)/7.8f,.6f,1.7f);
        auto some=[&](int n) {return std::max(1,int(n*crowd+.5f));};
        const int herd=std::clamp(some(5),3,6);
        for(int i=0;i<herd;++i) {
            Manta m;
            m.half=i==0?2.15f:rnd(1.45f,1.9f);
            m.radius=m.half*.85f;
            Swimmer& s=m.e.s;
            s.seed=rnd(); s.size=m.half*1.35f; s.girth=.50f;
            s.maxTurn=.55f; s.accel=.35f; s.maxPitch=.6f; s.gait.lean=1.5f;
            m.e.speed=rnd(.70f,.95f); m.e.pause=.45f; m.e.gap=.62f; m.e.low=.6f; m.e.high=1.9f; m.e.loop=1.5f;
            float a=i*tau/herd+.6f;
            s.p={station.x+5.2f*cosf(a),-5.4f+rnd(-.8f,.8f),station.z+4.6f*sinf(a)};
            s.v=V{-sinf(a),0,cosf(a)}*.8f; s.fwd=unit(s.v);
            m.phase=rnd(0,tau); m.beat=rnd(2,8); m.feed=8+i*17; m.choose=rnd(12,30); m.stroke=i%2;
            mantas.push_back(m);
        }
        auto resident=[&](int sp,int n,float size,float speed,float turn,Gait gait,float girth) {
            size_t first=residents.size();
            for(int i=0;i<n;++i) {
                Explorer e;
                Swimmer& s=e.s;
                s.species=sp; s.size=size*rnd(.88f,1.12f); s.seed=rnd(); s.phase=rnd(0,tau);
                s.gait=gait; s.girth=girth; e.speed=speed*rnd(.88f,1.12f); s.maxTurn=turn; s.accel=speed*2; s.maxPitch=.6f;
                s.p=sp==5?V{rnd(-9,9),-9.4f,rnd(13,18)}:station+V{rnd(-2.5f,2.5f),rnd(-1.5f,.8f),rnd(-3,-1.8f)};
                s.v=unit(V{rnd(-1,1),0,rnd(-1,1)})*(speed*.6f); s.fwd=unit(s.v);
                residents.push_back(e);
            }
            return first;
        };
        Gait shark; shark.stride=.62f; shark.idle=.5f; shark.row=0; shark.lean=.35f; shark.fold=0; shark.supple=1.2f;
        Gait picker; picker.coast=.8f; picker.row=1.2f; picker.idle=.25f; picker.supple=1.1f;
        Gait dart; dart.coast=.9f; dart.row=1.5f; dart.idle=.4f; dart.stride=.8f;
        // The sharks cruise low and rarely stop.
        for(size_t i=resident(5,2,1.55f,.62f,.8f,shark,.09f);i<residents.size();++i) {
            auto& e=residents[i];
            e.pause=0; e.gap=.75f; e.low=-.6f; e.high=.4f; e.loop=.6f;
        }
        for(size_t i=resident(2,some(6),.24f,.26f,2.f,picker,.11f);i<residents.size();++i) {residents[i].pause=.6f; residents[i].gap=.6f; residents[i].graze=.4f; residents[i].high=1.1f;}
        for(size_t i=resident(3,some(7),.12f,.34f,3.4f,dart,.08f);i<residents.size();++i) {residents[i].pause=.5f; residents[i].gap=1.2f; residents[i].low=.8f; residents[i].high=1.5f;}
        for(int i=0;i<3;++i) {
            Rider r;
            r.host=i%2; r.at={i==2?-.12f:.02f,.10f,i==0?.16f:i==1?-.20f:-.13f};
            r.s.species=4; r.s.size=rnd(.38f,.52f); r.s.seed=rnd(); r.s.phase=rnd(0,tau);
            riders.push_back(r);
        }
        fusiliers.speed=.85f; fusiliers.space=1.05f; fusiliers.sight=4.5f; fusiliers.align=1.3f; fusiliers.cohere=.45f;
        for(int i=0;i<some(250);++i) {
            Swimmer s;
            s.species=0; s.size=rnd(.22f,.27f); s.seed=rnd(); s.phase=rnd(0,tau); s.girth=.08f; s.gait.coast=.4f; s.gait.lean=.25f;
            s.p={station.x+6.f+rnd(-1.6f,1.6f),-7.1f+rnd(-.8f,.8f),station.z+rnd(-2.4f,1.4f)};
            s.v=V{0,0,.8f}; s.fwd=unit(s.v); s.maxTurn=2.6f; s.accel=2.4f;
            fusiliers.fish.push_back(s);
        }
        anthias.speed=.22f; anthias.space=1.9f; anthias.sight=5; anthias.align=.15f; anthias.cohere=.05f;
        for(int i=0;i<some(170);++i) {
            Swimmer s;
            s.species=1; s.size=rnd(.13f,.19f); s.seed=rnd(); s.phase=rnd(0,tau); s.girth=.10f; s.gait.coast=.8f; s.gait.row=1.3f; s.gait.idle=.7f;
            V home;
            for(int k=0;k<40;++k) {
                // Close over the reef, thinning out above it.
                float g=rnd(0,tau), o=rnd(.9f,3.5f);
                home=V{station.x+cosf(g)*o,rnd(-9.3f,-5.6f),station.z+sinf(g)*o-.6f};
                float d=world.at(home);
                if(d>.15f && d<.3f+1.1f*rnd()*rnd()) break;
            }
            homes.push_back(home);
            s.p=home; s.v={-.2f,0,-.05f}; s.fwd=unit(s.v); s.maxTurn=4; s.accel=1.4f;
            anthias.fish.push_back(s);
        }
        while(simulated<8) advance(simulated); // settle in before the first frame
        for(auto& m:mantas) {m.e.until-=simulated; m.beat-=simulated; m.feed-=simulated; m.choose-=simulated;}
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
            int k=atoi(e), n=mantas.size();
            const Swimmer& s=k<n?mantas[k].e.s:k-n<int(residents.size())?residents[k-n].s:anthias.fish[0];
            V side=unit(cross(s.fwd,{0,1,0}));
            cam.look(s.p-side*(s.size*1.7f)+V{0,s.size*(k<n?.9f:.15f),0},s.p);
        }
#endif
        V sun=water.sunWater();
        shadow.aim(sun,{1,seabed+2.f,9},15,12,24);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        // Wing beats light up the plankton at night.
        for(int i=0;i<6;++i) {
            if(i<int(mantas.size())) {
                const Manta& m=mantas[i];
                V right=cross(m.e.s.fwd,m.e.s.up);
                frame.user(1+i,m.e.s.p-m.e.s.fwd*(m.half*.5f)+right*(m.half*.5f*sinf(float(t)*.7f+i)),m.half*.95f);
            } else frame.user(1+i,{0,0,0},0);
        }
        water.drift(frame,t);
        frame.upload();

        kit.begin(cam,pipe.H);
        for(auto& r:residents) kit.add(r.s.species,r.s.instance(ahead));
        for(auto& r:riders) kit.add(4,r.s.instance(ahead));
        for(auto& s:fusiliers.fish) kit.add(0,s.instance(ahead));
        for(auto& s:anthias.fish) kit.add(1,s.instance(ahead));
        kit.upload();
        std::vector<RayInstance> drawn;
        for(auto& m:mantas) drawn.push_back(m.instance(ahead));
        rays.upload(drawn);

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            reefShadow.use();
            glBindVertexArray(reefVAO);
            reefPart.draw(); sandPart.draw();
        }
        shadow.beginDynamic();
        rays.draw(true);
        kit.draw(true);
        GPU_MARK("shadow");

        pipe.beginScene();
        rays.draw(false);
        kit.draw(false);
        GPU_MARK("fish");
        glBindVertexArray(reefVAO);
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        reefDepth.use();
        reefPart.draw();
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        reefShader.use();
        reefPart.draw();
        glDepthFunc(GL_LESS);
        sandPart.draw();
        GPU_MARK("reef");
        water.drawBackground(pipe);
        GPU_MARK("background");
        water.drawParticles(pipe,4000,night>0?700:0);
        GPU_MARK("particles");
        pipe.volume(water.volume);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=lerpf(1.05f,4.6f,night);
        g.bloom=lerpf(.055f,.08f,night);
        g.vignette=.32f;
        g.saturation=lerpf(1.06f,.82f,night);
        g.tint=V{1.10f,.99f,.94f};
        g.contrast=1.05f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace manta
using manta::Scene;
