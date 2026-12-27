#pragma once
// Reef mantas at a cleaning station. They circle a coral pinnacle, follow one
// another in trains, hang over it while cleaner wrasse go to work, and now and
// then roll over backwards to feed. Fusiliers stream round the reef and
// anthias dive for cover as each great shape passes overhead.
#include "bommie.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#endif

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
    // Filmed mantas (Fish and others, 2016) push down in 43 parts of a beat out
    // of 100 and lift for the other 57. The outer wing follows the inner and
    // its trailing edge the leading one, so that the tips twist, and between
    // beats they glide with the wings held up.
    float a=abs(p.z), out1=pow(a,1.55), ph=iFwd.w-1.5*a+(1.15+1.1*a)*p.x;
    ph-=.22*sin(ph);
    float lift=.60*iUp.w*out1*sin(ph)+(.09+.17*max(0.,1.-2.2*iUp.w))*a*a-.045*iUp.w*sin(iFwd.w);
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
    float patch1=smoothstep(.135,.035,length(s*vec2(1.55,.72))+(m.b-.5)*.03);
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
    float shut=1.;
    if(part==0 && a<.14 && te<.055) {
        // Lips, and inside them the pale bars of the gills before it goes dark.
        float in1=1.-te/.030, mouth=1.-smoothstep(.115,.138,a);
        vec3 lip=mix(vec3(.10,.11,.12),vec3(.66,.67,.66),under);
        albedo=mix(albedo,lip,mouth*smoothstep(.052,.036,te));
        float bar=smoothstep(.02,.48,abs(fract(a*46.+.25)-.5));
        vec3 throat=mix(vec3(.13,.105,.105),vec3(.30,.255,.25),bar);
        albedo=mix(albedo,throat,mouth*smoothstep(.0,.12,in1));
        shut=mix(1.,exp(-3.4*max(in1,0.)),mouth);
    }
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
    pixel=vec4(fog(col*shut,vWorld),1.);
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
    static constexpr float LIP=.030f; // where along the chord the lips are
    static V surface(float w,float c,float side) {
        static const std::vector<std::array<float,2>> front={{0,.405f},{.13f,.400f},{.20f,.345f},{.32f,.285f},{.5f,.175f},{.7f,.03f},{.87f,-.13f},{1,-.31f}},
            rear={{0,-.42f},{.12f,-.405f},{.28f,-.335f},{.5f,-.235f},{.72f,-.195f},{.88f,-.225f},{1,-.325f}};
        float a=fabsf(w), x0=spline(front,a), x1=spline(rear,a);
        float thick=.098f*expf(-a*a/(.19f*.19f))+.040f*powf(std::max(0.f,1-a),.8f);
        float foil=(.2969f*sqrtf(c)-.126f*c-.3516f*c*c+.2843f*c*c*c-.1015f*c*c*c*c)/.1f*2;
        // The mouth keeps the head broad at the front. Ahead of the lips the
        // skin turns in again and lines a throat that narrows to nothing.
        const float wide=1-ease((a-.065f)/.080f), in=sat(1-c/LIP), lip=ease((c-LIP*.7f)/(LIP*.9f))*(1-ease((c-LIP*1.6f)/(LIP*2.f)));
        float blunt=sat(1-c/.12f)*.31f*sqrtf(sat(1-powf(a/.150f,2.6f)));
        float x=lerpf(x0,x1,c)-wide*.19f*powf(in,.8f)+wide*.012f*lip;
        float gape=in>0?lerpf(sqrtf(sat(c*30)),powf(1-in,.6f),wide):1.f;
        return {x,side*thick*(foil*(in>0?1-wide*in:1.f)+blunt*gape+wide*.05f*lip)*(side<0?.80f:1.f),w};
    }
    void build() {
        const int span=72, chord=22;
        for(float side:{1.f,-1.f}) for(int i=0;i<=span;++i) for(int j=0;j<=chord;++j) {
            float w=2.f*i/span-1, o=fabsf(w); // closest at the mouth
            w=std::copysign(o<.44f?o*(.17f/.44f):.17f+(o-.44f)*(.83f/.56f),w);
            float c;
            if(j<=8) c=LIP*1.5f*j/8; // the throat and the lips
            else {c=(j-8)/float(chord-8); c=LIP*1.5f+(1-LIP*1.5f)*(c*c*(3-2*c)*.35f+c*c*.65f);}
            if(i<span && j<chord) {
                unsigned k=vertices.size(), st=chord+1;
                if(side>0) indices.insert(indices.end(),{k,k+st,k+1,k+1,k+st,k+st+1});
                else indices.insert(indices.end(),{k,k+1,k+st,k+1,k+st+1,k+st});
            }
            const float e=.004f, h=.0012f;
            float cc=std::clamp(c,h,1-h), ww=std::clamp(w,-.985f,.985f);
            V n=cross(surface(ww+e,cc,side)-surface(ww-e,cc,side),surface(ww,cc+h,side)-surface(ww,cc-h,side));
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

// The room that a large animal takes up: balls along its body or its wings.
struct Span {
    static constexpr int n=7;
    V p[n]; float r[n];
    // The way out from another that will have moved by then, longer the nearer
    // they are: 1 when they touch. Flat animals get clear soonest up and down.
    V from(const Span& o,float room,V then={}) const {
        const V d=p[n/2]-o.p[n/2]-then; const float far=length(p[0]-p[n-1])+length(o.p[0]-o.p[n-1])+room;
        if(dot(d,d)>far*far) return {};
        V way{}; float most=0;
        for(int i=0;i<n;++i) for(int j=0;j<n;++j) {
            const V a=p[i]-o.p[j]-then; const float l=length(a), k=(room+r[i]+o.r[j]-l)/room;
            if(k<=0) continue;
            most=std::max(most,k); way=way+(l>.05f?a*(1/l):V{0,1,0})*(k*k);
        }
        return most>0?unit(unit(way)+V{0,d.y<0?-.8f:.8f,0})*std::min(most,1.5f):V{};
    }
};
inline Span along(const Swimmer& s) {
    Span b;
    for(int i=0;i<Span::n;++i) {b.p[i]=s.p+s.fwd*(s.size*(.42f-.135f*i)); b.r[i]=.07f*s.size;}
    return b;
}

struct Manta {
    Explorer e;
    float half=1.8f;                 // half the span
    float phase=0,flap=.5f,curl=0;
    double beat=0; bool stroke=true; // strokes for a while, then glides
    float roll=0,radius=1.6f;        // a backward loop in progress, radians left
    double feed=30;                  // when it may next loop
    int leader=-1;                   // whom it follows, if anyone
    double choose=20;
    Headway watch;
    V nudge{};                       // drifting clear of something
    static constexpr float across[Span::n]={-.97f,-.64f,-.32f,0,.32f,.64f,.97f}, chord[4]={.30f,.27f,.14f,.05f};
    // The wings as rayVS bends them, or as they will be further round a loop.
    Span wings(float ahead=0) const {
        Swimmer s=e.s;
        const V right=cross(s.fwd,s.up);
        if(roll>0 && ahead>0) {
            const V mid=s.p+s.up*radius; const float a=length(s.v)/radius*ahead;
            s.fwd=rotate(s.fwd,right,a); s.up=rotate(s.up,right,a); s.p=mid-s.up*radius;
        }
        Span b;
        for(int i=0;i<Span::n;++i) {
            const int k=abs(i-Span::n/2);
            const float z=across[i], a=fabsf(z), x=k==3?-.27f:-.03f*k, o=powf(a,1.55f), beat=phase-1.5f*a+(1.15f+1.1f*a)*x, ph=beat-.22f*sinf(beat);
            const float lift=.60f*flap*o*sinf(ph)+(.09f+.17f*std::max(0.f,1-2.2f*flap))*a*a-.045f*flap*sinf(phase)+s.turn*z*a*.16f;
            const float draw=1-.20f*lift*lift/std::max(a*a,.04f)*a;
            b.p[i]=s.p+(s.fwd*(x-.10f*o*fabsf(flap*cosf(ph)))+s.up*lift+right*(z*draw))*half;
            b.r[i]=chord[k]*half;
        }
        return b;
    }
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

SCAN(fusilier,"fusilier")
SCAN(anthias,"anthias")
SCAN(stripey,"stripey")
SCAN(remora,"remora")
SCAN(reef_shark,"reef-shark")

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
        s.waves=1.f; s.stiffness=2.6f; s.pivot=.38f; s.rings=16; s.sides=10; s.detail=0;
        s.scan=scan_fusilier; s.look=ScanLook::silvery(); s.look.live(1.5f,1.6f);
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
        s.waves=.95f; s.stiffness=2.3f; s.pivot=.37f; s.rings=16; s.sides=10; s.detail=0;
        s.scan=scan_anthias; s.look.live(1.8f,1.45f,{1.15f,.95f,.9f});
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
        s.waves=.9f; s.stiffness=2.8f; s.pivot=.36f; s.amplitude=.65f;
        s.scan=scan_stripey; s.look.live(1.35f,1.4f);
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
        s.scan=scan_remora;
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
        s.pectoral={.25f,-.030f,.185f,.085f,1.5f,.35f,1.f};
        s.pelvic={.52f,0,.065f,.045f,.6f,.5f,.8f};
        s.eyeS=.065f; s.eyeY=.012f; s.eyeR=.011f; s.iris={.6f,.62f,.5f}; s.pupil=.35f;
        s.waves=.95f; s.stiffness=2.f; s.pivot=.40f; s.amplitude=1.05f; s.sway=.24f; s.breath=.003f; s.rings=44; s.sides=24;
        s.scan=scan_reef_shark; s.look={1.1f,.12f,.4f,.02f,.1f}; s.look.live(1.4f,1.1f);
    }
    return out;
}

constexpr float seabed=-11.f;
inline float ground(float x,float z) {
    float h=seabed+.9f*(valueNoise(x*.07f,z*.07f,5)-.5f)+.25f*(valueNoise(x*.21f,z*.21f,9)-.5f);
    return h+1.8f*ease((z-20)/18)-.5f*ease((-1.5f-z)/4);
}

struct Reef: Bommie {
    std::vector<Head> heads;
    explicit Reef(World& w):Bommie(w,2026,ground) {}
    void garden() {
        const struct {V at; float r,h; int ledges; float cell,amount,scale,taper; bool feature;} plan[]={
            {{1.4f,0,7.6f},2.6f,3.9f,26,.08f,1.f,1.f,.48f,true}, {{-6.2f,0,11.f},2.5f,2.5f,18,.115f,.55f,1.1f,.30f,true}, {{8.2f,0,11.5f},2.5f,3.f,18,.12f,.55f,1.1f,.62f,true},
            {{-3.4f,0,2.4f},1.2f,1.05f,9,.055f,.30f,.62f,.5f,false}, {{4.7f,0,1.6f},1.1f,.85f,8,.05f,.28f,.58f,.35f,false}, {{-12.f,0,19.f},3.2f,3.8f,16,.25f,.26f,1.6f,.55f,true},
            {{14.5f,0,21.f},3.6f,4.4f,16,.27f,.26f,1.6f,.5f,true}, {{1.f,0,24.f},3.f,2.8f,12,.27f,.18f,1.6f,.4f,false}, {{-11.f,0,5.f},1.8f,1.7f,11,.10f,.34f,.9f,.5f,false}, {{11.8f,0,4.6f},1.7f,1.5f,11,.10f,.32f,.9f,.45f,false},
        };
        const std::vector<Crop> crops={
            {Table,8,.50f,1.02f,.10f,1,.42f,1.05f}, {Barrel,1.4f,.50f,.80f,.45f,1,.0f,.5f}, {Mound,10,.24f,.58f,.10f,1,.05f,1}, {Staghorn,8,.36f,.62f,.45f,1,.25f,1.1f},
            {Leaves,8,.30f,.56f,-.25f,.62f,.10f,.9f}, {Leather,8,.17f,.36f,.55f,1,.10f,1}, {Fan,11,.60f,1.10f,-.6f,.75f,.15f,1.05f}, {Clump,24,.10f,.23f,.05f,1,.10f,1.05f},
            {Tubes,8,.28f,.58f,-.2f,.85f,.10f,.95f}, {Whips,4,.45f,.85f,-.3f,.9f,.10f,.9f}, {Feather,13,.13f,.22f,.05f,1,.15f,1.05f}, {Crust,58,.10f,.30f,-.7f,1,.02f,1},
        };
        eye={0,-8.6f,-3.2f}; drift={3.45f,.55f,.95f}; // see Scene::place
        eyes={{-3.4f,-9.1f,-3.4f},{0,-8.1f,-3.4f},{3.4f,-8.4f,-3.4f}};
        for(auto& q:plan) {
            fine=std::clamp(length(q.at+V{0,-8,0}-eye)/9.5f,.75f,2.6f);
            heads.push_back(pile(q.at,q.r,q.h,q.ledges,q.taper));
            const Head& f=heads.back();
            skin(f,q.cell);
            world.shape(f.lo,f.hi,[&](V p){return f.mass(p)-.05f;});
            grow(f,q.at,q.r,q.h,crops,q.amount,q.scale);
            finish(length(q.at-V{0,0,-3.2f})-q.r);
            if(!q.feature) continue;
            const V at={q.at.x,ground(q.at.x,q.at.z),q.at.z};
            world.features.push_back({at+V{0,q.h*.45f,0},q.r*.95f,q.h*.35f});
            world.features.push_back({at+V{0,q.h*1.02f,0},q.r*.45f,q.h*.25f});
        }
        // Low outcrops between the heads, and rubble that has rolled off them.
        for(int k=0,tries=0;k<15 && tries<300;++tries) {
            float x=rnd(-13,13), z=rnd(-.6f,15), r=rnd(.38f,.75f);
            V p={x,ground(x,z),z};
            if(world.at(p+V{0,.3f,0})<r+.15f) continue;
            fine=std::clamp(length(p-eye)/9.5f,.6f,2.f);
            heads.push_back(pile(p,r,r*rnd(.5f,.9f),6));
            const Head& f=heads.back();
            skin(f,std::clamp(.0095f*length(p-eye),.045f,.12f));
            world.shape(f.lo,f.hi,[&](V q){return f.mass(q)-.03f;});
            grow(f,p,r,r*.8f,{{Fan,1.2f,.45f,.85f,-.3f,1,.3f,1.1f},{Table,.35f,.32f,.5f,.4f,1,.4f,1},{Mound,1.2f,.16f,.28f,.1f,1,.1f,1},{Staghorn,.7f,.24f,.38f,.4f,1,.3f,1},{Clump,2.4f,.08f,.15f,.1f,1,.1f,1.1f},
                      {Leather,.8f,.12f,.2f,.55f,1,.2f,1},{Tubes,.6f,.2f,.36f,0,1,.2f,1},{Feather,.8f,.12f,.18f,0,1,.2f,1},{Crust,5,.07f,.16f,-.5f,1,0,1}},1,1);
            finish(length(p-eye)-r);
            ++k;
        }
        for(int k=0;k<120;++k) {
            const auto& q=plan[int(rnd()*10)];
            float a=rnd(0,tau), l=q.r*rnd(.95f,1.75f), x=q.at.x+cosf(a)*l, z=q.at.z+sinf(a)*l, r=.05f+.20f*powf(rnd(),3);
            if(z<-1.5f || world.at(V{x,ground(x,z)+.2f,z})<r*.5f) continue;
            loose({x,ground(x,z)+r*.15f,z},r);
        }
        finish(30);
        assemble();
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
    Shader reefShader,reefShadow,sandShader;
    GLuint reefVAO=0;
    Batch reefPart,sandPart,hiddenPart;
    World world;
    std::vector<Manta> mantas;
    std::vector<Explorer> residents;
    std::vector<Headway> watch; // one for each resident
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
        const double ft=t;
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
    // Moves a manta off whatever it has come too close to, gently at first.
    void drift(Manta& m) const {
        Swimmer& s=m.e.s;
        const Span now=m.wings();
        V push{};
        for(auto& o:mantas) if(&o!=&m) push=push+now.from(o.wings(),.5f)*.8f;
        for(auto& o:residents) if(o.s.size>1) push=push+now.from(along(o.s),.4f)*.7f;
        for(int i=0;i<Span::n;++i) {
            // The body keeps a little more room than World::settle would insist on.
            V n; const float d=world.at(now.p[i],&n)-(i==Span::n/2?.56f*m.half:now.r[i])-.36f;
            if(d<0) push=push+n*std::min(1.f,-d*4);
        }
        const float l=length(push);
        if(l>1.1f) push=push*(1.1f/l);
        m.nudge=m.nudge+(push-m.nudge)*(1-expf(-step*4));
        s.p=s.p+m.nudge*step;
    }
    // Whether a manta can loop from where it is without touching anything.
    bool room(const Manta& m,const Camera& c) const {
        const Swimmer& s=m.e.s;
        const V mid=s.p+s.up*m.radius, right=cross(s.fwd,s.up);
        const float z=dot(mid-c.pos,c.fwd);
        if(mid.y>-m.radius-m.half*.8f-.6f || z<5 || z>15 || !c.sees(mid,-1.f) || world.at(mid)<std::min(2.3f,m.radius+m.half*.3f)) return false;
        for(auto& o:mantas) if(&o!=&m && length(o.e.s.p-mid)<m.radius+o.half+m.half) return false;
        for(int k=0;k<16;++k) for(int i=0;i<Span::n;++i) for(float beat:{-.5f,.5f}) {
            const float a=k*tau/16, w=Manta::across[i];
            const V out=s.fwd*sinf(a)-s.up*cosf(a);
            if(world.at(mid+out*(m.radius+beat*m.half*powf(fabsf(w),1.55f))+right*(w*m.half))<Manta::chord[abs(i-Span::n/2)]*m.half+.12f) return false;
        }
        return true;
    }
    // Strokes for a few beats, then glides. Harder when climbing or speeding
    // up, and with quiet wings where there is little room for them.
    void wings(Manta& m,double t,float want,float free=1) {
        Swimmer& s=m.e.s;
        if(t>m.beat) {
            Random rnd(++dice*37u);
            m.stroke=!m.stroke;
            m.beat=t+(m.stroke?rnd(5,11):rnd(2.5f,6));
        }
        float speed=length(s.v), effort=.15f+1.2f*sat((want-speed)/.4f)+1.3f*sat(s.fwd.y*1.4f)+(m.roll>0?.7f:0.f);
        float drive=std::min(1.f,(m.stroke?.52f:.07f)+effort*.45f)*free;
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
            s.turn*=expf(-step*4); // the wings come level
            m.roll-=turn;
            if(m.roll<=0) {
                Random rnd(++dice*41u);
                // Often more than once.
                if(rnd()<.45f && room(m,c)) m.roll=tau;
                else {
                    m.roll=0; m.feed=t+rnd(35,80); s.spin={}; s.turn=s.trail=0;
                    // Back where it began, but not because it is stuck.
                    m.watch={}; m.watch.from=s.p; m.watch.since=t;
                }
            }
            s.move(step); drift(m);
            wings(m,t,.95f);
            return;
        }
        if(t>m.choose) {
            Random rnd(++dice*29u);
            m.choose=t+rnd(18,40);
            int other=int(rnd()*mantas.size());
            m.leader=rnd()<.5f && other!=int(index) && other<int(mantas.size()) && mantas[other].leader!=int(index)?other:-1;
        }
        if(m.leader>=0 && mantas[m.leader].roll>0) m.leader=-1;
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
        const Span now=m.wings();
        float close=0; // how near a wing is to the reef
        for(auto& o:mantas) if(&o!=&m) {
            const Span theirs=o.wings();
            V off{};
            for(float ahead:{0.f,.7f,1.4f,2.4f}) {
                const V d=(o.roll>0?now.from(o.wings(ahead),1.f,neg(s.v)*ahead):now.from(theirs,1.f,(o.e.s.v-s.v)*ahead))*(1-.25f*ahead);
                if(dot(d,d)>dot(off,off)) off=d;
            }
            want=want+giveWay(s,o.e.s,.85f)+off;
            if(o.roll<=0) continue;
            // One that is looping can't look out for the rest.
            const V d=s.p-o.e.s.p-o.e.s.up*o.radius; const float l=length(d), need=o.radius+o.half+m.half+.4f;
            if(l<need) want=want+unit(d)*((1-l/need)*2.4f);
        }
        if(m.watch.check(world,s,t,false,m.e.speed,want)) {m.leader=-1; m.e.at=-1;}
        if(!m.watch.leaving()) {
            want=world.guide(s,want,step);
            // The guide looks after the body. The wings reach much further.
            for(int i=0;i<Span::n;++i) {
                V n; const float d=world.at(now.p[i],&n)-now.r[i], k=1-d/.6f, in=dot(want,n);
                if(k<=0) continue;
                want=want+n*(std::min(k,1.5f)*.5f-(in<0?in*std::min(k,1.f):0.f)); close=std::max(close,k);
            }
        }
        // Whatever else it wants, the wings stay under the surface.
        const float over=s.p.y+1.15f*m.half+.30f+1.7f*std::max(0.f,s.v.y+m.nudge.y);
        want.y=std::min(want.y,std::max(-1.1f,-over));
        s.steer(want,step); s.move(step);
        drift(m);
        world.settle(s,step);
        // Something this wide takes its time to bank and to level out again.
        const V up=s.up; const float turn=s.turn;
        s.animate(step);
        s.up=mix(up,s.up,.3f); s.up=unit(s.up-s.fwd*dot(s.up,s.fwd));
        s.turn=lerpf(turn,s.turn,.4f);
        wings(m,t,length(want),1-.8f*sat(close));
        // Somewhere clear and in view, with speed in hand: time to feed.
        if(t>m.feed && !m.watch.leaving() && s.fwd.y>-.15f && length(s.v)>.5f) {
            const bool clear=room(m,c);
#ifdef REEF_TEST
            if(clear && getenv("MANTALOG")) fprintf(stderr,"loop: manta %zu at %.1f s\n",index,t);
#endif
            if(clear) {m.roll=tau; m.leader=-1; s.up=unit(s.up-s.fwd*dot(s.up,s.fwd));}
        }
    }
    void live(Explorer& e,Headway& watch,double t,const Camera& c) {
        Swimmer& s=e.s;
        V want;
        const Manta* client=nullptr;
        if(s.species==3) for(auto& m:mantas) if(m.roll<=0 && length(m.e.s.p-station)<4.2f && length(m.e.s.p-s.p)<4) client=&m;
        if(client) {
            // A client to clean: along the belly, the gills and the wing roots.
            const Swimmer& b=client->e.s;
            const double ft=t*.4+s.seed*40;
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
        if(s.size>1) for(auto& o:residents) if(&o!=&e && o.s.size>1) want=want+giveWay(s,o.s,.6f);
        if(watch.check(world,s,t,client || e.doing==Explorer::Rest,e.speed,want)) e.at=-1;
        if(!watch.leaving()) want=world.guide(s,want,step);
        s.steer(want,step); s.move(step);
        if(s.size>1) for(auto& o:residents) if(&o!=&e && o.s.size>1) s.p=s.p+along(s).from(along(o.s),.4f)*(.7f*step);
        world.settle(s,step); s.animate(step);
    }
    void advance(double t) {
        Camera c=cam;
        place(t,c);
        for(size_t i=0;i<mantas.size();++i) live(i,t,c);
        watch.resize(residents.size());
        for(size_t i=0;i<residents.size();++i) live(residents[i],watch[i],t,c);
        for(auto& r:riders) {
            // Remoras ride just under the wing, trimming to stay there.
            const Manta& m=mantas[r.host]; const Swimmer& h=m.e.s;
            V right=cross(h.fwd,h.up);
            const double ft=t+r.s.seed*30;
            r.s.p=h.p+(h.fwd*(r.at.x+.03f*sinf(ft*.7f))+right*(r.at.z+.03f*sinf(ft*.43f))-h.up*(r.at.y+.012f*sinf(ft*1.1f)))*m.half;
            r.s.v=h.v; r.s.fwd=h.fwd; r.s.up=h.up;
            r.s.amp=.35f+.25f*m.flap; r.s.phase=fmodf(r.s.phase+step*tau*1.6f,tau*64);
            r.s.finPhase=fmodf(r.s.finPhase+step*7,tau*64); r.s.spread=.2f; r.s.rest(step);
        }
        const double ft=t;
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
        water.sunAir=unit({.44f,.80f,-.42f});
        water.init(palette,"#define SHAFT_STEPS 6\n#define WINDOW_EDGE 1.7");
        kit.init(species(),water.env.c_str(),paint);
        rays.init(water.env.c_str());
        reefShader.build(water.env.c_str(),"",bommieVS,bommieFS,"reef");
        sandShader.build(water.env.c_str(),"#define SAND",bommieVS,bommieFS,"sand");
        reefShadow.build(water.env.c_str(),"#define SHADOW_PASS",bommieVS,bommieFS,"reef shadow");
        reefShader.use();
        reefShader.set("tiles",10);
        reliefTiles(10);
        cam.aspect=float(w)/h;
        cam.fovy=fitFov(52,cam.aspect);
        cam.far=70;
        world.init({-20,seabed-1.2f,-6},{20,-.4f,28},.25f,2.4f);
        world.floor(ground);
        {
            Reef b(world);
            b.garden();
            int solid=b.indices.size();
            b.floor(b.heads,50,-7,48,150,100);
            const int all=b.indices.size();
            b.indices.insert(b.indices.end(),b.behind.begin(),b.behind.end());
            reefPart={0,solid}; sandPart={solid,all-solid}; hiddenPart={all,int(b.indices.size())-all};
#ifdef REEF_TEST
            fprintf(stderr,"Reef: %zu vertices, %zu triangles, %zu more for shadows only\n",b.vertices.size(),(b.indices.size()-b.behind.size())/3,b.behind.size()/3);
#endif
            reefVAO=b.pack();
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
            s.maxTurn=.55f; s.accel=.35f; s.maxPitch=.6f; s.gait.lean=1.5f; s.limber=0;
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
        Gait picker; picker.coast=.8f; picker.row=1.2f; picker.idle=.25f; picker.supple=1.1f; picker.fly=1.5f;
        Gait dart; dart.coast=.9f; dart.row=1.5f; dart.idle=.4f; dart.stride=.8f; dart.fly=3.2f;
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
        fusiliers.rescue=anthias.rescue=true;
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
        for(auto& m:mantas) m.watch={};
        for(auto& w:watch) w={};
        simulated=0;
#ifdef REEF_TEST
        double clock=0;
        routes("Manta Reef",world,cam,step,[&]{advance(clock); clock+=step;},[&](double) {place(clock,cam);},[&](auto f) {
            // Listed as species 9, since they have no place among the fish.
            for(auto& m:mantas) {Swimmer s=m.e.s; s.species=9; f(s);}
            for(auto& r:residents) f(r.s);
            for(auto* shoal:{&fusiliers,&anthias}) for(auto& s:shoal->fish) f(s);
        });
#endif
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
            int k=std::max(0,atoi(e)), n=mantas.size();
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
                frame.user(1+i,m.e.s.p-m.e.s.fwd*(m.half*.5f)+right*(m.half*.5f*sinf(t*.7f+i)),m.half*.95f);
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
            reefPart.draw(); sandPart.draw(); hiddenPart.draw();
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
        reefShader.use();
        reefPart.draw();
        sandShader.use();
        sandPart.draw();
        GPU_MARK("reef");
        water.drawBackground(pipe);
        GPU_MARK("background");
        water.drawParticles(pipe,4000,night>0?700:0);
        GPU_MARK("particles");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.16f,5.3f,night);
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
