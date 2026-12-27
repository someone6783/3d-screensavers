#pragma once
// The up-current edge of a volcanic seamount. A loose procession of
// hammerheads crosses a vortex of jacks above a basalt cleaning station.
#include "water.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#include <chrono>
#endif

namespace seamount {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.099,.062,.043);
const vec3 SUN_RGB=vec3(3.8,4.45,4.9);
const vec3 SNOW_BOX=vec3(29.,15.,27.), SNOW_DRIFT=vec3(.052,.013,.007), SNOW_TINT=vec3(.54,.77,1.);
const float SNOW_SIZE=.005;
const float SHAFT_SCALE=.056, SHAFT_RANGE=29.;
const vec3 SHAFT_RGB=vec3(.13,.34,.56);
#define SHAFT_STEPS 7
vec3 moon() {return mix(vec3(1.),vec3(.066,.095,.154),NIGHT);}
vec3 lightColor() {return SUN_RGB*moon();}
vec3 abyss(vec3 d) {
    float u=max(d.y+.12,0.);
    float a=max(0.,dot(d,sunDir.xyz));
    vec3 c=mix(vec3(.001,.011,.048),vec3(.004,.075,.32),smoothstep(-.46,.065,d.y));
    c+=vec3(.028,.34,.53)*u*u;
    c+=(vec3(.032,.219,.29)*pow(a,6.)+vec3(.71,1.13,1.37)*pow(a,27.))*(1.+.82*NIGHT);
    return c*moon()*mix(1.,.43,NIGHT);
}
vec3 fog(vec3 c,vec3 p) {
    vec3 d=p-camPos.xyz;
    float t=length(d);
    vec3 T=exp(-SIGMA*t*(.36+.85*smoothstep(4.,20.,t)));
    return c*T+abyss(d/t)*(1.-T);
}
vec3 sunLight(vec3 p) {
    float a=causticAt(p,.123);
    return lightColor()*max(.16,.65+.79*a)*exp(.021*p.y);
}
vec3 ambientLight(vec3 n,vec3 p) {
    return (vec3(.35,.468,.59)+n.y*vec3(.195,.24,.3))*moon();
}
vec3 envRadiance(vec3 d,vec3 p) {
    return (vec3(.029,.061,.094)+smoothstep(.08,.74,d.y)*vec3(.54,.78,.97))*moon();
}
vec3 extraLight(vec3 p,vec3 n) {
    return vec3(.16,.194,.223)*max(0.,-n.z)*moon();
}
vec3 extraSpecular(vec3 p,vec3 n,vec3 v,float rough) {
    float rim=pow(1.-clamp(dot(n,v),0.,1.),3.);
    return vec3(.35,.64,.83)*moon()*rim*(.28+.86*NIGHT)*(.61+.39*n.y);
}
)glsl";

constexpr auto blueFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 d=viewRay(uv*2.-1.), c=abyss(d);
    if(d.y>.14) {
        vec2 q=d.xz*(.76/d.y);
        vec3 a=texture(causticTex,q+drift.xy*.37).rgb;
        vec3 b=texture(causticTex,q.yx*2.7+drift.zw*.56+a.xy*.065).rgb;
        c*=1.+smoothstep(.14,.72,d.y)*(.51*a.z+.24*b.z-.19);
    }
    pixel=vec4(c,1.);
}
)glsl";

enum {Hammer,Jack,Creole,Idol};

SCAN(hammerhead,"hammerhead")
SCAN(bigeye_jack,"bigeye-jack")
SCAN(sunrise_perch,"sunrise-perch")

inline std::vector<Spec> species() {
    std::vector<Spec> all(4);
    auto& h=all[Hammer];
    h.body={{0,.017f,-.017f,.048f},{.081f,.026f,-.027f,.047f},{.14f,.042f,-.041f,.051f},
            {.21f,.058f,-.053f,.062f},{.31f,.064f,-.061f,.065f},{.415f,.057f,-.051f,.057f},
            {.549f,.043f,-.036f,.041f},{.677f,.03f,-.023f,.023f},{.752f,.023f,-.014f,.014f},
            {.815f,.031f,-.017f,.013f}};
    h.bodyEnd=.815f; h.rings=44; h.sides=20; h.eyeR=.009f; h.iris={.398f,.436f,.358f}; h.pupil=.78f;
    h.stiffness=2.49f; h.waves=.8f; h.amplitude=1.26f; h.sway=.3f; h.breath=.002f;
    h.scan=scan_hammerhead; h.look={1.15f,.12f,.4f,.02f,.1f}; h.look.live(1.75f,1.1f,{.94f,1.f,1.04f});
    auto& j=all[Jack];
    j.body={{0,.036f,-.012f,.016f},{.066f,.085f,-.05f,.05f},{.167f,.126f,-.108f,.078f},
            {.326f,.142f,-.136f,.084f},{.503f,.105f,-.112f,.064f},{.697f,.032f,-.038f,.019f},
            {.777f,.026f,-.028f,.014f}};
    j.bodyEnd=.777f; j.eyeS=.125f; j.eyeY=.042f; j.eyeR=.049f; j.iris={.91f,.81f,.448f}; j.pupil=.72f;
    j.dorsal={.298f,.42f,.025f,.083f,.01f,.21f,.49f,.87f,.53f};
    j.dorsal2={.427f,.681f,.039f,.118f,.018f,.135f,.76f,1.05f,.26f};
    j.anal={.451f,.68f,.027f,.098f,.019f,.12f,.71f,.92f,.29f};
    j.pectoral={.244f,-.017f,.287f,.038f,.27f,-.24f};
    j.caudal={.327f,.224f,.827f,1.15f,.085f}; j.stiffness=3.1f;
    j.detail=0; j.rings=15; j.sides=9;
    j.scan=scan_bigeye_jack; j.look=ScanLook::silvery(); j.look.live(1.7f,1.2f);
    auto& c=all[Creole];
    c.body={{0,.023f,-.011f,.012f},{.14f,.112f,-.083f,.061f},{.32f,.138f,-.111f,.074f},
            {.61f,.078f,-.074f,.048f},{.758f,.042f,-.038f,.024f}};
    c.bodyEnd=.758f; c.eyeS=.111f; c.eyeY=.04f; c.eyeR=.041f; c.iris={1,.48f,.052f};
    c.dorsal={.222f,.678f,.031f,.094f,.046f,.32f,.4f,.93f};
    c.anal={.5f,.693f,.036f,.101f,.027f,.29f,.6f,.95f};
    c.caudal={.312f,.241f,.675f,.85f}; c.pectoral={.205f,-.026f,.159f,.047f,.33f,.32f};
    c.detail=0; c.sides=10; c.rings=16;
    c.scan=scan_sunrise_perch; c.look.live(1.7f,1.45f);
    auto& f=all[Idol];
    f.body={{0,-.024f,-.061f,.011f},{.108f,-.009f,-.092f,.031f},{.218f,.131f,-.151f,.061f},
            {.368f,.232f,-.222f,.071f},{.547f,.195f,-.198f,.054f},{.742f,.061f,-.057f,.019f},
            {.79f,.048f,-.043f,.016f}};
    f.bodyEnd=.79f; f.keel=.4f; f.eyeS=.242f; f.eyeY=.052f; f.eyeR=.039f; f.iris={1,.94f,.33f};
    f.dorsal={.308f,.414f,.065f,.68f,.176f,.89f,.35f,.92f,.12f};
    f.dorsal2={.402f,.742f,.16f,.198f,.077f,.15f,.86f,1.08f,.7f};
    f.anal={.347f,.742f,.047f,.154f,.072f,.39f,.6f,1.1f};
    f.caudal={.244f,.203f,.1f,1.2f}; f.pectoral={.31f,-.019f,.18f,.043f,.48f,.44f};
    f.sides=16; f.rings=26; f.stiffness=3.42f;
    return all;
}

// Retain the loft from the neck back. Each face of the cephalofoil starts
// on exactly the same half-ring as the body. Outside the neck it folds
// forward around the concave trailing edge and back out to the eye capsule.
struct Hammerhead:FishBuilder {
    float neck=0;
    static constexpr float span=.157f;
    V foil(float z,float t,float side) const {
        auto q=slice(neck);
        float r=fabsf(z), w=r/span;
        float u=std::min(r/q.width,1.f), l=sat((r-q.width)/(span-q.width));
        auto bell=[](float x){return expf(-x*x);};
        float front=.002f+.036f*w*w+.011f*bell(w/.073f)+.009f*bell((w-.52f)/.092f)
                    +.006f*bell((w-.855f)/.048f);
        float back=neck-.089f*sqrtf(l)+.042f*l*l;
        float end=sqrtf(sat((1-w)*16));
        float x0=lerpf(.5f*(front+back),front,end),x1=lerpf(.5f*(front+back),back,end);
        float c=(q.top+q.bottom)*.5f;
        float thick=(q.top-q.bottom)*.5f*sqrtf(sat(1-u*u));
        float wing=(.019f-.008f*w+.004f*bell((w-.92f)/.12f))*end;
        float a=t*pi*.5f,k=sinf(a);
        float h=thick*cosf(a)*cosf(a)+wing*sinf(pi*t);
        float centre=c-.007f*k*(1-w)+.006f*w*w*k;
        return {x(lerpf(x1,x0,k*k)),centre+h*side,z};
    }
    void head(int n) {
        auto section=slice(neck);
        int middle=n/4, outer=coarse?6:16, rows=2*(middle+outer),cols=coarse?6:11;
        for(float sign:{1.f,-1.f}) for(int i=0;i<=rows;++i) {
            int k=i-rows/2;
            float z=abs(k)<=middle?section.width*sinf(.5f*pi*k/middle):
                    std::copysign(lerpf(section.width,span,float(abs(k)-middle)/outer),float(k));
            for(int j=0;j<=cols;++j) {
                cell(i,j,rows,cols);
                float t=float(j)/cols, v=std::clamp(t,.001f,.999f);
                float a=std::clamp(z,-span+.0001f,span-.0001f);
                V p=foil(z,t,sign);
                V normal=unit(cross(foil(a+.00008f,v,sign)-foil(a-.00008f,v,sign),
                                    foil(a,v+.0007f,sign)-foil(a,v-.0007f,sign)))*sign;
                if(j==0 && abs(k)<=middle) {
                    float phi=.5f*pi*k/middle;
                    if(sign<0) phi=pi-phi;
                    p=surface(neck,phi);
                    normal=unit(cross(surface(neck+.001f,phi)-surface(neck-.001f,phi),
                                      surface(neck,phi+.01f)-surface(neck,phi-.01f)));
                }
                add(p,normal,sp->pivot-p.x,normal.y,Body,0);
            }
        }
        if(coarse) return;
        for(float side:{-1.f,1.f}) {
            V axis=unit({.53f,.06f,side}), u=unit(cross(axis,{0,1,0})), v=cross(u,axis);
            V centre={x(.058f),.003f,side*.151f};
            for(int i=0;i<=8;++i) for(int j=0;j<=14;++j) {
                cell(i,j,8,14);
                float th=i*pi*.085f,ph=j*tau/14;
                V d=axis*cosf(th)+(u*cosf(ph)+v*sinf(ph))*sinf(th);
                add(centre+d*sp->eyeR,d,th/pi,ph/tau,Eye,0);
            }
        }
    }
    // Cross sections along a fin: distance out, leading and trailing edges,
    // half thickness. The long upper caudal lobe has a subterminal notch.
    using Section=std::array<float,4>;
    void blade(int mat,std::initializer_list<Section> shape,float side=0) {
        int row=0,cols=coarse?4:10;
        for(auto a:shape) {
            for(int j=0;j<=cols;++j) {
                cell(row,j,int(shape.size())-1,cols);
                float angle=j*tau/cols,f=.5f-.5f*cosf(angle),h=sinf(angle);
                float s=lerpf(a[1],a[2],f),z=h*a[3];
                V p={x(s),a[0],z},n=unit({.29f*cosf(angle),0,h});
                if(side) {
                    bool pelvic=mat==Pelvic;
                    p.y=(pelvic?-.033f:-.019f)-a[0]*(pelvic?.32f:.42f)+z;
                    p.z=side*a[0]; n=unit({.27f*cosf(angle),h,side*.42f*h});
                }
                float t=float(row)/(shape.size()-1);
                add(p,n,f,t,float(mat),mat==TailFin?t:0);
            }
            ++row;
        }
    }
    Batch buildShark(const Spec& s,bool simple) {
        sp=&s; coarse=simple;
        int n=coarse?12:s.sides,rows=coarse?13:26;
        int first=int(indices.size());
        neck=.14f;
        for(int i=0;i<=rows;++i) for(int j=0;j<=n;++j) {
            cell(i,j,rows,n);
            float t=lerpf(neck,s.bodyEnd,i/float(rows)),a=tau*j/n;
            V p=surface(t,a);
            V normal=cross(surface(t+.001f,a)-surface(t-.001f,a),surface(t,a+.01f)-surface(t,a-.01f));
            if(i==rows) p.z=0;
            add(p,normal,t,cosf(a),Body,0);
        }
        head(n);
        blade(DorsalFin,{{.043f,.279f,.436f,.011f},{.063f,.302f,.428f,.009f},
              {.085f,.314f,.391f,.007f},{.132f,.34f,.376f,.005f},{.179f,.371f,.394f,.003f},
              {.202f,.394f,.402f,.002f},{.208f,.403f,.403f,0}});
        blade(SoftDorsal,{{.019f,.664f,.743f,.005f},{.036f,.677f,.727f,.004f},
              {.061f,.701f,.716f,.002f},{.067f,.714f,.714f,0}});
        blade(AnalFin,{{-.016f,.629f,.721f,.006f},{-.034f,.654f,.699f,.003f},{-.065f,.69f,.69f,0}});
        blade(TailFin,{{-.111f,.892f,.892f,0},{-.096f,.87f,.89f,.002f},{-.052f,.827f,.872f,.004f},
              {-.013f,.779f,.872f,.007f},{.016f,.756f,.882f,.01f},{.047f,.816f,.906f,.006f},
              {.093f,.869f,.947f,.004f},{.125f,.91f,.981f,.003f},{.129f,.916f,.962f,.0024f},
              {.151f,.947f,.977f,.002f},{.174f,.981f,.994f,.0015f},{.18f,1.f,1.f,0}});
        for(float side:{-1.f,1.f}) {
            blade(Finlet,{{.033f,.222f,.346f,.012f},{.067f,.241f,.329f,.008f},
                  {.121f,.287f,.342f,.006f},{.168f,.339f,.364f,.004f},
                  {.196f,.373f,.383f,.002f},{.202f,.388f,.388f,0}},side);
            blade(Pelvic,{{.008f,.508f,.611f,.007f},{.042f,.549f,.599f,.004f},
                  {.062f,.603f,.603f,0}},side);
        }
        // The mirrored halves wind the other way. Turn each face to agree with
        // its normals, so that back faces can be culled.
        for(size_t i=first;i+2<indices.size();i+=3) {
            auto &a=vertices[indices[i]],&b=vertices[indices[i+1]],&c=vertices[indices[i+2]];
            if(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)<0) std::swap(indices[i+1],indices[i+2]);
        }
        return {first,int(indices.size())-first};
    }
};

// Feed the extra geometry the very same instances and shader as FishKit.
// No relative transforms to drift between the eyes, fins and spine.
struct Sharks {
    GLuint vao=0,buffer=0;
    Batch full{},simple{};
    std::vector<FishInstance> instances;
    int close=0,seen=0; // of the instances, those drawn in full and those in view
    void init(const Spec& h) {
        Hammerhead mesh;
        full=mesh.buildShark(h,false); simple=mesh.buildShark(h,true);
        vao=mesh.upload();
        glGenBuffers(1,&buffer);
        glBindBuffer(GL_ARRAY_BUFFER,buffer);
        for(int i=0;i<FishInstance::slots;++i) {
            attrib(4+i,4,sizeof(FishInstance),16*i);
            glVertexAttribDivisor(4+i,1);
        }
    }
    void upload() {
        glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glBufferData(GL_ARRAY_BUFFER,instances.size()*sizeof(FishInstance),instances.data(),GL_STREAM_DRAW);
    }
    void draw(FishKit& kit,bool shadow) const {
        if(kit.scanned(Hammer)) return;
        kit.use(Hammer,shadow);
        glBindVertexArray(vao);
        if(!shadow) glEnable(GL_CULL_FACE);
        // Every shark casts a shadow; those far off are drawn from the coarse mesh.
        auto some=[&](const Batch& mesh,int first,int count) {
            if(count<=0) return;
            glBindBuffer(GL_ARRAY_BUFFER,buffer);
            for(int k=0;k<FishInstance::slots;++k)
                glVertexAttribPointer(4+k,4,GL_FLOAT,GL_FALSE,sizeof(FishInstance),
                    reinterpret_cast<void*>(first*sizeof(FishInstance)+k*16));
            mesh.draw(count);
        };
        if(shadow) some(simple,0,int(instances.size()));
        else {some(full,0,close); some(simple,close,seen-close);}
        glDisable(GL_CULL_FACE);
    }
};

constexpr auto paint=R"glsl(
float stripe(float x,float w) {return 1.-smoothstep(.45*w,w,abs(x));}
vec3 idol(float s,float y) {
    float b=s-.65*abs(y+.035);
    float mask=max(stripe(s-.221-.34*y,.089),stripe(b-.483,.096));
    vec3 white=vec3(1.25,1.13,.88),yellow=vec3(1.52,.812,.013);
    vec3 c=mix(white,yellow,max(stripe(b-.623,.117),stripe(s-.113,.063)));
    return mix(c,vec3(.006,.007,.015),max(mask,stripe(s-.768,.034)));
}
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x,v=d.y,y=lp.y;
    if(species==0) {
        float z=abs(lp.z);
        float mottling=texture(detailTex,lp.xy*2.8+lp.z*.45).a;
        vec3 grey=mix(vec3(.185,.195,.18),vec3(.322,.284,.207),seed);
        float pale=1.-smoothstep(-.62,-.16,v+.055*sin(s*32.)+.088*cos(z*60.)+.065*mottling);
        vec3 flank=grey*(1.14-.39*v)+vec3(.061,.077,.082)*stripe(v-.056,.24);
        k.albedo=mix(flank,vec3(.89,.902,.82),pale)*(.84+.29*mottling);
        float g=0.;
        for(int i=0;i<5;++i) {
            float a=float(i);
            float x=s-.151-.0134*a+.008*v*v-.006*v;
            g+=stripe(x,.0037)*(1.-smoothstep(.32,.62-.037*a,abs(v+.11)));
        }
        float mouth=stripe(s-.077-.039*pow(min(1.,z/.044),2.),.005)
                   *(1.-smoothstep(.04,.046,z))*step(y,-.012);
        float nostril=stripe(z-.135,.011)*stripe(s-.044,.006)*(1.-smoothstep(-.006,.001,y));
        k.albedo*=1.-.94*max(mouth,max(g,nostril));
        k.albedo*=1.-.23*stripe(v-.064-.055*sin(6.*s),.026)*smoothstep(.21,.34,s);
        k.silver=.087; k.rough=.39;
    } else if(species==1) {
        vec3 silver=mix(vec3(1.25,1.31,1.22),vec3(.066,.153,.17),smoothstep(-.17,.91,v));
        float line=v-.29*(1.-smoothstep(.28,.54,s));
        silver+=vec3(.64,.61,.42)*stripe(line,.082);
        float spot=stripe(length(vec2(s-.22,y-.049)),.029);
        k.albedo=silver*(1.-.91*max(spot,gill(d,.239,.014)));
        k.rough=.27; k.silver=.49; k.irid=.26;
        k.scale=.029;
    } else if(species==2) {
        vec3 c=mix(vec3(1.94,.406,.012),vec3(1.61,.043,.175),seed);
        k.albedo=mix(vec3(1.39,.62,.362),c,smoothstep(-.94,.06,v));
        k.albedo+=vec3(.65,.27,.04)*stripe(v-.17+.09*sin(6.*s),.143);
        k.albedo*=1.-.54*gill(d,.195,.019);
        k.emit=c*moon()*.134;
    } else {
        k.albedo=idol(s,y);
        k.silver=.035;
    }
    if(species!=0) k.albedo*=1.-.84*mouthLine(lp,d,.075,species==3?-.042:.012,-.026,.009);
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float u=d.x,v=d.y,s=.36-lp.x;
    if(species==0) {
        float dark=fin==4?abs(lp.y)*6.:v;
        vec3 c=mix(vec3(.26,.253,.212),vec3(.053,.068,.074),smoothstep(.32,.97,dark));
        if(fin==6 || fin==3 || fin==13) c=mix(vec3(.68,.672,.59),c,smoothstep(.0,.63,v));
        k.albedo=c*(1.-.32*smoothstep(.68,.98,u));
        k.trans=0.; k.rough=.51;
    } else {
        float ray=.5+.5*cos(u*94.);
        if(species==1) k.albedo=mix(vec3(.194,.244,.219),vec3(.391,.358,.16),v);
        if(species==2) k.albedo=mix(vec3(1.6,.17,.039),vec3(1.55,.48,.045),v);
        if(species==3) k.albedo=fin==4?mix(vec3(.008),vec3(1.),smoothstep(.9,.98,v)):idol(s,lp.y);
        k.albedo*=.78+.24*ray;
        k.alpha=fin==5?.54:.99;
        k.trans=.25;
    }
}
void eyePaint(inout Skin k,float r) {
    k.emit=moon()*vec3(1.25,1.45,1.54)*stripe(r-.24,.081)*stripe(vData.y-.31,.08);
}
)glsl";

// Bake cooling cracks, vesicles and fine crystal grain only once. Channels
// hold the two relief slopes, brightness and the finer mineral flecks.
constexpr auto basaltFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec4 w=texture(noiseTex,vec3(uv,.48));
    vec4 a=texture(noiseTex,vec3(uv*4.,.31));
    vec4 b=texture(noiseTex,vec3(uv*11.,.7));
    vec2 p=uv+(.022*w.rg+.005*a.rg+.0014*b.rg);
    vec3 plate=cells(p*vec2(8.,11.));
    vec3 grit=cells(p*43.);
    float cut=smoothstep(.0,.052,plate.z-plate.x);
    float pits=1.-smoothstep(.088,.25,grit.x);
    float fine=.42*b.g+.26*a.g+.32*hash12(floor(uv*1024.));
    float h=.28*cut+.23*plate.y+.22*grit.y+.41*a.r+.16*b.g+.11*fine-.27*pits;
    vec2 slope=vec2(dFdx(h),dFdy(h));
    float tone=(.39+.42*a.g+.36*b.g+.29*plate.y)*(.46+.54*cut)*(1.-.74*pits);
    pixel=vec4(.5+slope*2.4,tone*.82,fine);
}
)glsl";

constexpr auto stoneVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam;
out vec3 p,n,col,haze,transmission;
out vec2 st;
flat out int mat;
void main() {
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(aPos,1.);
#else
    p=aPos; n=aNormal; col=aColor.rgb; mat=int(aColor.w+.5);
    st=aParam.xy;
    vec3 d=p-camPos.xyz;
    float t=length(d);
    transmission=exp(-SIGMA*t*(.36+.85*smoothstep(4.,20.,t)));
    haze=abyss(d/t)*(1.-transmission);
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto stoneFS=R"glsl(
#ifdef SHADOW_PASS
void main() {}
#else
in vec3 p,n,col,haze,transmission;
in vec2 st;
flat in int mat;
out vec4 pixel;
void main() {
    vec3 N=normalize(n),c=col;
    if(mat==0) {
        vec4 basalt=texture(detailTex,st);
        vec4 micro=texture(detailTex,st*4.72+.37);
        vec2 d=basalt.xy-.5+.53*(micro.xy-.5);
        vec3 axis=abs(N.y)>.75?vec3(1.,0.,0.):normalize(vec3(N.z,0.,-N.x));
        N=normalize(N+.87*(axis*d.x+cross(N,axis)*d.y));
        float rust=smoothstep(.59,.75,basalt.a*.73+micro.a*.41);
        c=mix(c,vec3(.251,.088,.07),rust*.48);
        c*=basalt.z*(.25+micro.z)*(.38+1.19*micro.a);
    } else if(mat==1) {
        c*=.78+.38*st.y+.17*hash12(floor(st*vec2(15.,34.)));
    }
    float ndl=dot(N,sunDir.xyz);
    vec3 sun=vec3(0.);
    if(ndl>0.) {
        vec3 l=(lightMat*vec4(p,1.)).xyz*.5+.5;
        float vis=texture(shadowTex,l-vec3(0.,0.,.0018));
        vec2 uv=(p.xz+sunDir.xz/sunDir.y*(SURFACE-p.y))*.13;
        sun=SUN_RGB*vis*(.32+textureLod(causticTex,uv+drift.xy,1.).z)*ndl;
    }
    vec3 a=vec3(.187,.28,.37)+.12*N.y;
    if(mat!=0) a+=vec3(.38,.29,.23);
    pixel=vec4(haze+c*(sun+a)*moon()*transmission,1.);
}
#endif
)glsl";

// Broken columns with chipped shoulders and oblique transverse joints.
// The cap and the sides share their boundary points but not their normals.
struct Ridge:PropMesh {
    World& world;
    Random rnd{57131};
    explicit Ridge(World& w):world(w) {}
    void face(V a,V b,V c,V color,float shade) {
        V n=unit(cross(b-a,c-a));
        if(n.y<-.82f) n=neg(n);
        V x=fabsf(n.y)>.75f?V{1,0,0}:unit({n.z,0,-n.x}),y=cross(n,x);
        for(auto p:{a,b,c}) {
            indices.push_back(unsigned(vertices.size()));
            add(p,n,color*shade,0,dot(p,x)*.38f,dot(p,y)*.38f);
        }
    }
    // Ivory acorn barnacles with fluted plates and a dark aperture.
    void shell(V o,float r) {
        V c=V{.81f,.666f,.47f}*rnd(.51f,1.18f);
        float yaw=rnd(0,tau);
        for(int i=0;i<3;++i) for(int j=0;j<=7;++j) {
            cell(i,j,2,7);
            V d=ring(yaw+tau*j/7);
            V p=o+d*(r*(i==0?1.f:i==1?.55f:.32f));
            p.y+=r*(i==0?-.52f:i==1?1.27f:.89f);
            add(p,i==2?V{0,1,0}:d+V{0,.45f,0},c*(i==2?.034f:j%2?.61f:1.f),2);
        }
    }
    // One plane of an open sea fan. Each fork bends back toward upright, and
    // the twigs shorten and thin until they end in fine tips.
    float wide=1,bare=.1f; // this colony's habit: how far it forks, how often a twig is lost
    void branch(V a,V d,V side,float len,float r,int depth,V c) {
        V b=a+d*len;
        tube(a,mix(a,b,.5f)+side*(len*rnd(-.13f,.13f)),b,[&](float t){return r*(1-(depth?.24f:.6f)*t);},depth>3?3:2,depth>2?5:4,c,1);
        if(!depth) return;
        float open=rnd(.30f,.56f)*wide;
        const float first=rnd()<.5f?-1.f:1.f;
        for(float s:{first,-first}) {
            if(s!=first && depth<5 && rnd()<bare) continue;
            V out=unit(d+side*(s*open)+V{0,.16f,0}+rnd.onSphere()*.10f);
            branch(b,out,side,len*rnd(.70f,.92f),r*.74f,depth-1,mix(c,c*1.3f+V{.05f,.03f,.02f},.3f));
            open=rnd(.30f,.66f)*wide;
        }
        // A short twig part of the way up fills the gaps.
        if(depth>1) branch(mix(a,b,.55f),unit(d+side*(rnd()<.5f?-.8f:.8f)),side,len*.55f,r*.5f,std::max(0,depth-3),c);
    }
    // Draw what is near first: the rest is then mostly hidden before it is shaded.
    void nearFirst(V eye) {
        constexpr int bins=64;
        std::vector<unsigned> out[bins];
        for(size_t i=0;i+2<indices.size();i+=3) {
            V c=(vertices[indices[i]].p+vertices[indices[i+1]].p+vertices[indices[i+2]].p)*(1.f/3);
            int b=std::clamp(int(length(c-eye)*1.5f),0,bins-1);
            out[b].insert(out[b].end(),{indices[i],indices[i+1],indices[i+2]});
        }
        indices.clear();
        for(auto& b:out) indices.insert(indices.end(),b.begin(),b.end());
    }
    // seat(p) is the point of the rock under p.
    template<class S> void garden(V top,float r,float cap,S seat) {
        int colonies=1+int(r*5);
        float growth=0;
        for(int i=0;i<colonies;++i) {
            const V p=seat(top+ring(rnd(0,tau))*rnd(.06f,.57f)*r);
            if(i%3==1 || r<.32f) {
                for(int j=0;j<10;++j) {
                    const float size=rnd(.013f,.034f);
                    shell(seat(p+ring(j*2.4f)*(.031f*sqrtf(float(j))))+V{0,size*.34f,0},size);
                }
                growth=std::max(growth,.11f);
            } else {
                float h=rnd(.13f,.22f)*std::min(1.f,r*1.72f);
                V c=i%4==2?V{1.35f,.364f,.023f}:i%4==0?V{1.33f,.069f,.022f}:V{.87f,.075f,.236f};
                V side=ring(rnd(-.65f,.65f));
                wide=rnd(.72f,1.45f); bare=rnd(.04f,.24f);
                const V lean=side*rnd(-.34f,.34f)+ring(rnd(0,tau))*rnd(0,.16f);
                const int stems=2+int(rnd()*2.4f);
                const V foot=p-V{0,.014f+h*.05f,0};
                for(int j=0;j<stems;++j) {
                    const float k=stems==1?0:(2.f*j/(stems-1)-1)+rnd(-.22f,.22f);
                    branch(foot,unit(V{0,1,0}+lean+side*(k*.60f*wide)),side,h*rnd(.70f,1.04f),h*.105f,5,c*rnd(.62f,.96f));
                }
                // It holds on by a spread, uneven foot.
                const float turn=rnd(0,tau);
                for(int i=0;i<3;++i) for(int j=0;j<=7;++j) {
                    cell(i,j,2,7);
                    const V d=ring(turn+tau*j/7);
                    const float spread=h*(i==0?.40f+.13f*sinf(j%7*2.3f+turn):i==1?.20f:.07f);
                    V o=seat(p+d*spread); o.y+=i==0?-.012f:i==1?h*.055f:h*.17f;
                    add(o,d*(i==2?1.f:.6f)+V{0,i==2?.3f:1.f,0},c*(.34f+.10f*i),1);
                }
                growth=std::max(growth,h*3.5f);
            }
        }
        world.capsule(top,top+V{0,growth+cap,0},r+.09f,.76f*r+.14f);
    }
    void column(V top,float radius,float bottom,bool close,bool life=false) {
        int n=5+int(rnd()*3);
        float yaw=rnd(0,tau),tilt=rnd(-.31f,.31f);
        V lean=ring(rnd(0,tau))*rnd(.025f,.22f);
        V basalt=mix({.032f,.033f,.044f},{.111f,.115f,.119f},rnd())*rnd(.61f,1.06f);
        V radial[8],rim[8],base[8];
        float cap=0;
        for(int i=0;i<n;++i) {
            radial[i]=ring(yaw+tau*(i+rnd(-.18f,.18f))/n)*rnd(.81f,1.16f);
            rim[i]=top+radial[i]*(radius*rnd(.61f,.92f));
            rim[i].y+=radius*(tilt*radial[i].x+rnd(-.15f,.093f));
            cap=std::max(cap,rim[i].y-top.y);
        }
        V brim[8];
        std::copy(rim,rim+n,brim);
        for(int i=0;i<n;++i) face(top,rim[(i+1)%n],rim[i],basalt,rnd(.88f,1.24f));
        float down=radius*.24f;
        for(int layer=0;layer<12;++layer) {
            bool end=top.y-down<=bottom || layer==11;
            float scale=(layer%3==2?.89f:1.f)+.13f*down/radius;
            for(int i=0;i<n;++i) {
                base[i]=top+lean*down+radial[i]*(radius*scale*rnd(.9f,1.09f));
                base[i].y-=down+radius*rnd(-.11f,.13f);
            }
            float light=layer%3==2?.51f:layer%3==0?1.13f:.83f;
            for(int i=0;i<n;++i) {
                int k=(i+1)%n;
                face(rim[i],rim[k],base[i],basalt,light*rnd(.65f,1.28f));
                face(base[i],rim[k],base[k],basalt,light*rnd(.65f,1.28f));
            }
            std::copy(base,base+n,rim);
            if(end) break;
            down+=close && layer<8?radius*(layer%3==0?rnd(.42f,1.51f):rnd(.15f,.27f)):top.y-bottom;
        }
        // Bound the flared root of the column too, including the lean.
        float pad=radius*1.32f+.09f;
        float extent=pad+std::max(0.f,top.y+7)*.39f;
        world.shape({top.x-extent,bottom,top.z-extent},{top.x+extent,top.y+cap,top.z+extent},[&](V p) {
            float d=std::max(0.f,top.y-p.y);
            V q=p-top-lean*d;
            return std::max(p.y-top.y-cap-.067f,length({q.x,0,q.z})-pad-.156f*d);
        });
        if(life) garden(top,radius,cap,[&](V p) {
            // The cap is a fan of triangles round top; find the one under p.
            V d={p.x-top.x,0,p.z-top.z};
            for(int tries=0;tries<8;++tries,d=d*.8f) for(int i=0;i<n;++i) {
                const V a=brim[i]-top,b=brim[(i+1)%n]-top;
                const float k=a.x*b.z-a.z*b.x;
                if(fabsf(k)<1e-6f) continue;
                const float u=(d.x*b.z-d.z*b.x)/k, v=(a.x*d.z-a.z*d.x)/k;
                if(u>=0 && v>=0 && u+v<=1) return top+a*u+b*v;
            }
            return top;
        });
    }
    void summit(V p,float radius,int count,bool close) {
        column(p,radius*.47f,-15,close,close);
        for(int j=0;j<count;++j) {
            float a=j*2.4f+rnd(-.3f,.3f),r=radius*sqrtf((j+1.f)/count);
            V q=p+ring(a)*r;
            q.y-=r*rnd(.29f,1.84f);
            column(q,radius*rnd(.184f,.45f),-15,close,close && j%4==0);
        }
    }
    void build(float half,V station) {
        // A ledge projects from the left face into a deep saddle. A gap
        // between the near pinnacles opens onto progressively bluer ridges.
        summit(station,1.41f,11,true);
        summit({half*.77f,-1.32f,-.28f},1.68f,13,true);
        summit({-half*.86f,-1.16f,.43f},1.66f,13,true);
        for(float side:{1.f,-1.f}) {
            for(int k=0;k<4;++k) {
                float x=side*half*(.35f+.17f*k);
                V p={x,rnd(-2.05f,-1.47f)+.174f*k,-1.44f+rnd(-.31f,.43f)};
                column(p,rnd(.41f,.82f),-12,true,k%2==1);
            }
            for(int k=0;k<7;++k)
                column({side*rnd(.57f,.97f)*half,rnd(-1.96f,-1.33f),rnd(-2.65f,-1.75f)},
                        rnd(.22f,.69f),-12,true,k%2==1);
            summit({side*half*1.07f,-1.24f,3.91f},2.08f,10,false);
            for(int i=0;i<5;++i) {
                float z=rnd(7.f,19.f);
                float x=side*(half*(1.1f+.32f*i)+.23f*z);
                summit({x,rnd(-4.f,2.3f),z},rnd(1.9f,3.7f),8,false);
            }
        }
        for(int i=-7;i<=7;++i) {
            float z=rnd(21,34), x=i*5.2f;
            summit({x,rnd(-7.f,.7f)+2*std::min(1.f,fabsf(x)/12),z},rnd(3.4f,5.7f),8,false);
        }
    }
};

struct Current {
    Camera cam;
    World world;
    Random rnd{39561};
    std::vector<Swimmer> sharks,jacks,reef;
    struct Track {float angle,speed,high,near,far,radius;};
    std::vector<Track> tracks;
    struct Orbit {float angle,h,r;};
    std::vector<Orbit> eddies;
    V station{},core{};
    float half=0,distance=0,run=0;
    static constexpr float step=1.f/40;
    static constexpr int cleaners=4;
    double now=0,visit=12,pulse=27;
    int client=-1;
    void layout(float aspect) {
        cam.aspect=aspect; cam.fovy=fitFov(49,aspect); cam.far=85;
        distance=std::max(6.35f,2.84f/tanf(cam.fovy*.5f));
        half=cam.halfWidth(distance);
        run=std::max(6.7f,half*1.21f+.8f);
        station={std::min(2.3f,half*.305f),-1.39f,.24f};
        core={-std::min(3.7f,half*.51f),.82f,4.96f};
        world.init({-run-5,-6,-5},{run+5,8,20},.184f,2.55f);
        world.ball({0,0,-distance},1.91f);
    }
    void view(double t) {
        V p={float(.33*sin(.074*t)),float(.08*sin(.138*t)),float(-distance+.142*sin(.109*t))};
        cam.look(p,{float(.15*cos(.063*t)),float(.59+.115*sin(.084*t)),1.08f});
#ifdef REEF_TEST
        if(const char* k=sharks.empty()?nullptr:getenv("FISHCAM")) {
            int i=std::max(0,atoi(k));
            const auto& s=i<int(sharks.size())?sharks[i]:i==100?jacks[0]:reef[i==101?0:cleaners];
            V side=unit(cross(s.fwd,{0,1,0}));
            if(side.z<0) side=neg(side);
            cam.look(s.p-side*s.size*.97f+V{0,s.size*.43f,0}+s.fwd*(.53f*s.size),s.p);
        }
#endif
    }
    V route(size_t i,float a) const {
        auto& q=tracks[i];
        float u=sinf(a),v=cosf(a),phase=sharks[i].seed*tau;
        float z=lerpf(q.near,q.far,.5f-.5f*v);
        float wave=sinf(.219f*now+phase+2.1f*u);
        float h=q.high+.36f*wave+.21f*sinf(.297f*now+phase)+1.66f*u*u;
        return {q.radius*u,h,z+.67f*sinf(2*a+.128f*now+phase)};
    }
    // A place this far from any rock, moved up and out when it is too near.
    V clear(V p,float room) const {
        for(int k=0;k<5;++k) {
            V n; float d=world.at(p,&n);
            if(d>=room) break;
            p=p+unit(n+V{0,.6f,0})*(room-d);
        }
        return p;
    }
    float pinch() const {
        float t=float(now-pulse);
        return step01(-6,-2,t)*step01(6,1,t);
    }
    V vortex(size_t i) const {
        auto& o=eddies[i];
        float u=o.h+.045f*sinf(o.angle*2+now*.21);
        float radius=(.54f+1.38f*u+o.r)*(.94f+.116f*sinf(.29f*now+u*5)-.31f*pinch());
        V centre=core+V{.57f*sinf(.241f*now+u*4),-2.83f+5.83f*u,.41f*cosf(.19f*now+u*3)};
        return clear(centre+ring(o.angle)*radius,.60f);
    }
    void populate() {
        for(int row=0;row<3;++row) {
            int n=(row==2?5:6)+int(std::max(0.f,run-7)*.61f);
            for(int j=0;j<n;++j) {
                Swimmer s;
                s.species=Hammer; s.seed=rnd(); s.phase=rnd(0,tau);
                s.size=rnd(3.17f,3.98f); s.girth=.148f;
                s.gait={.53f,0,.38f,0,0,0,.47f,1.09f};
                s.maxTurn=.92f; s.maxPitch=.33f; s.accel=1.18f;
                s.cruise=rnd(.89f,1.11f)*(row==0?1.14f:row==1?1.29f:1.04f);
                float a=(j+(row==0?-.18f:row==1?.39f:-.45f))*tau/n;
                float y=(row==0?.827f:row==1?2.24f:.48f)+rnd(-.21f,.21f);
                float z=(row==0?.08f:row==1?2.39f:5.24f)+rnd(-.35f,.35f);
                tracks.push_back({a,s.cruise,y,z,8.55f+3.05f*row,run+rnd(-.34f,.34f)});
                size_t i=sharks.size();
                sharks.push_back(s);
                auto& fish=sharks.back();
                fish.p=route(i,a);
                fish.fwd=unit(route(i,a+.01f)-fish.p); fish.v=fish.fwd*s.cruise;
            }
        }
        for(int i=0;i<158;++i) {
            Swimmer s;
            s.species=Jack; s.size=rnd(.377f,.521f); s.seed=rnd(); s.phase=rnd(0,tau);
            s.gait={.79f,.12f,.59f,.37f,.3f,0,.22f,.67f};
            s.maxTurn=4.4f; s.maxPitch=.95f; s.accel=4.75f;
            float a=i*2.39996f+rnd(-.12f,.12f);
            eddies.push_back({a,(i+.5f)/158,rnd(-.24f,.35f)});
            s.p=vortex(i); s.fwd=ring(a+pi*.5f); s.v=s.fwd*1.17f;
            jacks.push_back(s);
        }
        int count=cleaners+int(39+half*4.3f);
        for(int i=0;i<count;++i) {
            bool clean=i<cleaners;
            Swimmer s;
            s.species=clean?Idol:Creole; s.size=clean?.303f:rnd(.186f,.309f);
            s.gait={.74f,.38f,.77f,1,.34f,0,.23f,.66f,clean?1.4f:0};
            s.maxTurn=clean?3.9f:5.18f; s.maxPitch=.96f; s.accel=2.73f; s.seed=rnd(); s.phase=rnd(0,tau);
            s.goal=clean?station+V{.23f*(i-1),1.12f,-.22f}:
                V{(i%2?1.f:-1.f)*half*rnd(.34f,.86f),rnd(-1.06f,-.41f),rnd(-1.74f,1.13f)};
            for(int j=0;j<20 && world.at(s.goal)<.43f;++j) s.goal.y+=.086f;
            s.p=s.goal; s.fwd=ring(rnd(0,tau)); s.v=s.fwd*.25f;
            reef.push_back(s);
        }
    }
    // Keep a capsule around the fish. Check the hammer and caudal lobe
    // separately as they sweep a much wider arc than the centre.
    void clear(Swimmer& s) const {
        for(float a:{.29f,0.f,-.26f,-.533f}) {
            V n;
            float r=(a>0?.181f:a==0?.169f:a<-.4f?.157f:.092f)*s.size;
            float d=world.at(s.p+s.fwd*(a*s.size),&n)-r;
            if(d<.10f) s.p=s.p+n*std::min(.014f,.10f-d);
        }
    }
    // Distance from a small fish to the nearest point of a shark's spine.
    V avoid(V p,const Swimmer& s,float margin) const {
        V rel=p-s.p-s.v*.24f;
        float u=std::clamp(dot(rel,s.fwd)/s.size,-.54f,.33f);
        V d=rel-s.fwd*(s.size*u);
        float reach=margin+s.size*(u>-.09f?.188f:.129f);
        return unit(d)*std::max(0.f,reach-length(d));
    }
    std::vector<V> berth;
    // Sharks on crossing courses pass over and under each other. moved=true
    // eases apart bodies that are too close already.
    void part(bool moved) {
        berth.assign(sharks.size(),{});
        for(size_t i=0;i<sharks.size();++i) for(size_t j=0;j<i;++j) {
            Swimmer &a=sharks[i],&b=sharks[j];
            const float need=.135f*(a.size+b.size), look=need*2.3f;
            const V far=b.p-a.p; const float most=look+.5f*(a.size+b.size)+4;
            if(dot(far,far)>most*most) continue;
            V d=bodyGap(a,b);
            if(!moved) {
                // Where they will be in a moment matters more than where they are.
                Swimmer x=a,y=b; float least=length(d);
                for(float ahead:{.7f,1.4f,2.1f,2.8f}) {
                    x.p=a.p+a.v*ahead; y.p=b.p+b.v*ahead;
                    const V e=bodyGap(x,y); const float l=length(e)*(1+.12f*ahead);
                    if(l<least) {least=l; d=e;}
                }
            }
            const float l=length(d);
            if(l>=(moved?need:look)) continue;
            V n=l>.02f?d*(1/l):V{0,1,0};
            n=unit(n+V{0,(fabsf(n.y)>.1f?n.y>0:tracks[j].high>=tracks[i].high)?.8f:-.8f,0});
            const float ka=int(i)==client?.25f:1.f, kb=int(j)==client?.25f:1.f;
            if(moved) {
                const float k=std::min(.020f,(need-l)*.09f);
                a.p=a.p-n*(k*ka); b.p=b.p+n*(k*kb);
            } else {
                const float k=1.9f*(1-l/look);
                berth[i]=berth[i]-n*(k*ka); berth[j]=berth[j]+n*(k*kb);
            }
        }
    }
    void procession() {
        part(false);
        if(now>=visit && client<0) {
            // Wait for an approaching member of the low file to turn in.
            for(size_t i=0;i<sharks.size();++i) {
                auto& s=sharks[i];
                if(tracks[i].near<1 && s.p.z<1.72f && s.fwd.x>.67f &&
                   s.p.x<station.x-2.1f && s.p.x>station.x-4.41f) {
                    client=int(i); visit=now; break;
                }
            }
        }
        float t=float(now-visit);
        if(client>=0 && t>15) {client=-1; visit=now+rnd(29,61);}
        for(size_t i=0;i<sharks.size();++i) {
            auto& s=sharks[i];
            auto& q=tracks[i];
            bool cleaning=int(i)==client;
            float slow=cleaning?step01(1.2f,4.1f,t)*step01(14.54f,11,t):0;
            float speed=q.speed*(1+.095f*sinf(.185f*now+s.seed*7));
            float a=q.angle;
            float radius=length({q.radius*cosf(a),0,.5f*(q.far-q.near)*sinf(a)});
            q.angle=fmodf(q.angle+(1-.966f*slow)*speed*step/radius,tau);
            V target=route(i,q.angle);
            V tangent=unit(route(i,q.angle+.026f)-target);
            // Steer for a point a little ahead that clears the pinnacles.
            target=clear(target+tangent*(.5f*s.size),.31f*s.size+.36f)-tangent*(.5f*s.size);
            V wish=tangent*speed+(target-s.p)*.78f;
            if(cleaning) {
                V perch=station+V{-.35f+.044f*t,1.58f+.027f*t,-.33f};
                V to=perch-s.p;
                V approach=to*std::min(1.07f,1.22f/std::max(.1f,length(to)));
                V drift={.064f,.017f,.006f};
                wish=mix(wish,mix(approach,drift,step01(4.32f,5.88f,t)),step01(0,.85f,t)*step01(14.7f,11.8f,t));
            }
            wish=wish+berth[i];
            if(length(wish)>1.62f) wish=unit(wish)*1.62f;
            // Tagged hammerheads spend most of their time leaning over to one side,
            // with the tall dorsal fin helping to hold them up, and change sides
            // every few minutes (Payne and others, 2016; Royer and others, 2020).
            const float lean=(1-slow)*(.22f+.40f*s.seed)*std::clamp(2.4f*sinf(float(loopTime(now))*.061f+s.seed*39),-1.f,1.f);
            s.list+=(lean-s.list)*step*.5f;
            s.steer(wish,step); s.move(step); s.animate(step);
            if(cleaning) {
                // Present the gill cover to the cleaners, then level off.
                float roll=.48f*step01(3,6,t)*step01(13,10,t);
                V level=unit(cross(cross(s.fwd,{0,1,0}),s.fwd));
                s.up=rotate(level,s.fwd,roll);
            }
        }
        part(true);
        for(auto& s:sharks) clear(s);
    }
    void swirl() {
        if(now>pulse+8) pulse=now+rnd(23,49);
        for(size_t i=0;i<jacks.size();++i) {
            auto& s=jacks[i];
            auto& o=eddies[i];
            float rate=(1.34f-.69f*o.h+.062f*cosf(.29f*now+5*s.seed))*(1+.25f*pinch());
            o.angle=fmodf(o.angle+step*rate,tau);
            V target=vortex(i);
            V flow=ring(o.angle+pi*.5f)*rate*(.57f+1.32f*o.h+o.r);
            V repel{};
            for(auto& h:sharks) {
                V d=s.p-h.p;
                if(dot(d,d)<22) repel=repel+avoid(s.p,h,.83f);
            }
            // Nearby turns of the spiral trade places as the column narrows.
            for(int j=std::max(0,int(i)-13);j<=std::min(int(jacks.size())-1,int(i)+13);++j) {
                V d=s.p-jacks[j].p;
                float r2=dot(d,d);
                if(r2<.159f && r2>.000001f) repel=repel+d*(.4f/sqrtf(r2)-1)*1.37f;
            }
            V wish=flow+(target-s.p)*2.5f+repel*4.13f;
            if(length(wish)>2.17f) wish=unit(wish)*2.17f;
            if(world.at(s.p)<1.3f) wish=world.guide(s,wish,step);
            s.steer(wish,step); s.move(step); world.settle(s,step); s.animate(step);
        }
    }
    void tend() {
        for(size_t i=0;i<reef.size();++i) {
            auto& s=reef[i];
            const double a=now*(.62f+.37f*s.seed)+tau*s.seed;
            bool clean=i<cleaners && client>=0 && now>visit+2.27 && now<visit+12.4;
            V goal=s.goal+V{.53f*cosf(a),.23f*sinf(a*1.91f),.36f*sinf(a)};
            if(clean) {
                auto& h=sharks[client];
                V side=unit(cross(h.fwd,h.up));
                float peck=.036f+.063f*(1+cosf(5*a));
                goal=h.p+h.fwd*((.19f-.11f*i)*h.size)+side*((i==3?1.f:-1.f)*(.064f*h.size+peck));
                goal=goal+h.up*(.084f*sinf(3*a));
            }
            V wish=(goal-s.p)*(clean?3.61f:1.67f);
            for(size_t j=0;j<sharks.size();++j) if(!clean || int(j)!=client)
                wish=wish+avoid(s.p,sharks[j],.32f)*3.7f;
            for(auto& other:reef) if(&s!=&other) {
                V d=s.p-other.p;
                if(dot(d,d)<.174f) wish=wish+giveWay(s,other,.64f);
            }
            V n;
            float gap=world.at(s.p,&n);
            wish=wish+n*(2.8f*std::max(0.f,.39f-gap));
            float cap=clean?.97f:.65f;
            if(length(wish)>cap) wish=unit(wish)*cap;
            if(world.at(s.p)<1.3f) wish=world.guide(s,wish,step);
            s.steer(wish,step); s.move(step); world.settle(s,step); s.animate(step);
        }
    }
    void advance() {
        now+=step;
        procession(); swirl(); tend();
    }
    template<class F> void each(F f) const {
        for(auto& s:sharks) f(s);
        for(auto& s:jacks) f(s);
        for(auto& s:reef) f(s);
    }
};

class Scene {
    Current current;
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Sharks school;
    Water water;
    Shader stone,cast,blue;
    GLuint vao=0;
    Batch basalt{};
    std::vector<const Swimmer*> order;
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
        shadow.init(2048);
        water.sunAir=unit({-.42f,.80f,-.30f});
        // The palette lights open water its own way, in place of water.hpp's.
        water.env=palette;
        water.snow.build(palette,"",waterSnowVS,waterSnowFS,"particles");
        water.volume.build(palette,"",fullscreenVS,waterVolumeFS,"light shafts");
        kit.init(species(),palette,paint);
        school.init(kit.specs[Hammer]);
        stone.build(palette,"",stoneVS,stoneFS,"basalt");
        cast.build(palette,"#define SHADOW_PASS",stoneVS,stoneFS,"basalt shadow");
        blue.build(palette,"",fullscreenVS,blueFS,"open water");
        Shader rock;
        rock.build("","",fullscreenVS,basaltFS,"basalt grain");
        bakeTexture(10,1024,rock,pipe.quadVAO);
        glDeleteProgram(rock.id);
        current.layout(float(w)/h);
        {
            Ridge ridge(current.world);
            ridge.build(current.half,current.station);
            ridge.nearFirst({0,0,-current.distance});
            basalt={0,int(ridge.indices.size())};
            vao=ridge.upload();
#ifdef REEF_TEST
            fprintf(stderr,"Seamount: %zu vertices, %zu triangles\n",ridge.vertices.size(),ridge.indices.size()/3);
#endif
        }
        current.view(0);
        current.populate();
        while(current.now<4) current.advance();
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
#ifdef __GLIBC__
        malloc_trim(0);
#endif
#ifdef REEF_TEST
        fprintf(stderr,"Seamount: ready in %.0f ms\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        routes("Seamount",current.world,current.cam,Current::step,[&]{current.advance();},
               [&](double){current.view(current.now);},[&](auto f){current.each(f);});
#endif
    }
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void setScale(float s) {pipe.setScale(s);}
    void render(double t) {
        GPU_FRAME();
        t+=4; // the time already lived through
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
#ifdef REEF_TEST
        const double most=1e9; // captures ask for any moment
#else
        const double most=30;
#endif
        if(t-current.now>most) current.now=t-most;
        while(current.now+Current::step<=t) current.advance();
        const float ahead=float(t-current.now);
        current.view(t);
        Camera& cam=current.cam;
        V sun=water.sunWater();
        shadow.aim(sun,{0,.4f,3.f},std::clamp(current.run*1.15f,8.f,24.f),9.f,18);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(sun,18.f,shadow.mat);
        frame.user(0,water.sunAir,0);
        for(int i=0;i<6;++i) {
            const Swimmer& s=i<4?current.sharks[i]:current.jacks[(i-3)*50];
            frame.user(1+i,s.p-s.fwd*(s.size*.35f),.3f+s.size*.4f);
        }
        water.drift(frame,t,.8f);
        frame.upload();
        kit.begin(cam,pipe.H);
        school.instances.clear();
        // Nearest first, so that fish behind others cost next to nothing.
        order.clear();
        current.each([&](const Swimmer& s) {order.push_back(&s);});
        std::sort(order.begin(),order.end(),[&](auto* a,auto* b) {return dot(a->p-b->p,cam.fwd)<0;});
        school.close=school.seen=0;
        for(auto* s:order) {
            if(s->species!=Hammer || kit.scanned(Hammer)) {kit.add(s->species,s->instance(ahead)); continue;}
            if(!cam.sees(s->p,s->size*.7f)) continue;
            school.instances.push_back(s->instance(ahead));
            ++school.seen;
            if(dot(s->p-cam.pos,cam.fwd)<13) school.close=school.seen;
        }
        if(!kit.scanned(Hammer)) for(auto& s:current.sharks) if(!cam.sees(s.p,s.size*.7f)) school.instances.push_back(s.instance(ahead));
        kit.upload();
        school.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            cast.use();
            glBindVertexArray(vao);
            basalt.draw();
        }
        shadow.beginDynamic();
        kit.draw(true);
        school.draw(kit,true);
        GPU_MARK("shadow");
        pipe.beginScene();
        school.draw(kit,false);
        kit.draw(false);
        GPU_MARK("fish");
        stone.use();
        glBindVertexArray(vao);
        basalt.draw();
        GPU_MARK("rock");
        pipe.behind(blue);
        GPU_MARK("open water");
        water.drawParticles(pipe,2600,night>0?200:0);
        GPU_MARK("particles");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.f,3.6f,night);
        g.bloom=lerpf(.06f,.10f,night);
        g.vignette=.26f;
        g.saturation=lerpf(1.10f,.90f,night);
        g.contrast=1.06f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace seamount
using seamount::Scene;
