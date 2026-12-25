#pragma once
// Procedural fish. Each species is lofted from a side profile and a set of
// fin outlines, in a local frame of one body length: +X forward, +Y up and
// +Z to the right. The body coordinate s runs from the snout (0) to the
// tip of the tail (1). Skin pigment is painted per species in GLSL.
#include "engine.hpp"

struct Fin {
    float s0=0,s1=0;          // base, along the body
    float h0=0,peak=0,h1=0;   // ray lengths at the start, highest point and end
    float at=.3f;             // position of the highest ray along the base
    float rake=.5f,rake1=.9f; // backward sweep of the first and last rays
    float curve=1;            // < 1 for sickle-shaped fins that taper quickly
    bool on() const {return s1>s0;}
};
struct Paired {
    float s=0,y=0,length=0,base=.04f,splay=.5f,droop=.25f;
    bool on() const {return length>0;}
};
struct Caudal {
    float span=.25f,length=.2f,fork=.4f,sharp=1.2f,sweep=0;
};
struct Spec {
    std::vector<std::array<float,4>> body; // s, top, bottom, half width (body lengths)
    float bodyEnd=.8f,nose=.035f,round=2.f,keel=0;
    Fin dorsal,dorsal2,anal,adipose;
    Caudal caudal;
    Paired pectoral,pelvic;
    float eyeS=.08f,eyeY=.015f,eyeR=.026f;
    V iris{.75f,.6f,.3f};
    float pupil=.55f;
    int finlets=0;
    float bill=0,lure=0;
    int teeth=0; float toothLength=.04f, mouth=.3f;
    float waves=.85f,stiffness=2.4f,pivot=.36f,amplitude=1;
    int rings=40,sides=24;
    int detail=1; // 0 for large schools of small fish
};

struct FishVertex {
    V p,n;
    float u,v,mat,flex;
    static void layout() {
        attrib(0,3,sizeof(FishVertex),offsetof(FishVertex,p));
        attrib(1,3,sizeof(FishVertex),offsetof(FishVertex,n));
        attrib(2,4,sizeof(FishVertex),offsetof(FishVertex,u));
    }
};
enum FishPart { Body=0, DorsalFin=1, SoftDorsal=2, AnalFin=3, TailFin=4, Pectoral=5, Pelvic=6,
                Adipose=7, Eye=8, Lure=10, Bulb=11, Tooth=12, Finlet=13 };

struct FishBuilder: Mesh<FishVertex> {
    const Spec* sp=nullptr;
    struct Slice {float top,bottom,width;};
    Slice slice(float s) const {
        auto& b=sp->body;
        int n=int(b.size()), j=1;
        while(j<n-1 && b[j][0]<s) ++j;
        auto &a=b[std::max(0,j-2)], &p=b[j-1], &q=b[j], &d=b[std::min(n-1,j+1)];
        float h=q[0]-p[0], u=std::clamp((s-p[0])/h,0.f,1.f);
        auto cubic=[&](int k) {
            float r=h*(q[k]-a[k])/std::max(1e-4f,q[0]-a[0]), t=h*(d[k]-p[k])/std::max(1e-4f,d[0]-p[0]);
            if(j==1) r=q[k]-p[k];
            if(j==n-1) t=q[k]-p[k];
            return p[k]+u*(r+u*(3*(q[k]-p[k])-2*r-t+u*(2*(p[k]-q[k])+r+t)));
        };
        float round=sqrtf(sat(s/sp->nose));
        float top=cubic(1),bottom=cubic(2),c=(top+bottom)*.5f;
        float tail=1-.55f*step01(sp->bodyEnd-.02f,sp->bodyEnd,s);
        return {c+(top-c)*round*tail,c+(bottom-c)*round*tail,std::max(0.f,cubic(3))*round*tail};
    }
    float x(float s) const {return sp->pivot-s;}
    V surface(float s,float a) const {
        auto q=slice(s);
        float c=(q.top+q.bottom)*.5f, hh=(q.top-q.bottom)*.5f;
        float e=2/sp->round, ca=cosf(a), sa=sinf(a);
        float Y=std::copysign(powf(fabsf(ca),e),ca), Z=std::copysign(powf(fabsf(sa),e),sa);
        Z*=1-sp->keel*Y*Y;
        return {x(s),c+hh*Y,q.width*Z};
    }
    void add(V p,V n,float u,float v,float mat,float flex) {
        vertices.push_back({p,unit(n),u,v,mat,flex});
    }
    void body() {
        int rings=sp->rings, sides=sp->sides;
        for(int i=0;i<=rings;++i) {
            float t=i/float(rings), s;
            // Concentrate rings around the rounded snout.
            const float t0=.12f, s0=.07f;
            if(t<t0) s=sp->bodyEnd*s0*powf(t/t0,1.7f);
            else s=sp->bodyEnd*(s0+(1-s0)*(t-t0)/(1-t0));
            for(int j=0;j<=sides;++j) {
                cell(i,j,rings,sides);
                float a=tau*j/sides;
                V p=surface(s,a);
                float ds=std::max(.0015f,s*.02f);
                V n=cross(surface(std::min(sp->bodyEnd,s+ds),a)-surface(std::max(0.f,s-ds),a),
                          surface(s,a+.01f)-surface(s,a-.01f));
                if(i==0) n={1,0,0};
                if(i==rings) {n={-1,0,0}; auto q=slice(s); p={x(s),(q.top+q.bottom)*.5f,0};}
                auto q=slice(s);
                float hh=std::max(1e-4f,(q.top-q.bottom)*.5f);
                add(p,n,s,(p.y-(q.top+q.bottom)*.5f)/hh,Body,0);
            }
        }
    }
    void eyes() {
        auto q=slice(sp->eyeS);
        float c=(q.top+q.bottom)*.5f, hh=(q.top-q.bottom)*.5f;
        float h=std::clamp((sp->eyeY-c)/hh,-.95f,.95f);
        float z=q.width*sqrtf(1-h*h)*(1-sp->keel*h*h);
        float r=sp->eyeR;
        for(float side:{1.f,-1.f}) {
            V axis=unit({.32f,.12f*h,side});
            V u=unit(cross(axis,{0,1,0})), w=cross(u,axis);
            V centre={x(sp->eyeS),sp->eyeY,side*(z-r*.5f)};
            int rows=sp->detail?10:4, cols=sp->detail?18:8;
            for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
                // The sphere is parameterised inside out; reverse the winding.
                if(i<rows && j<cols) {
                    unsigned k=vertices.size(), st=cols+1;
                    indices.insert(indices.end(),{k,k+1,k+st,k+1,k+st+1,k+st});
                }
                float th=i*(pi*.62f/rows), ph=j*tau/cols;
                V d=axis*cosf(th)+(u*cosf(ph)+w*sinf(ph))*sinf(th);
                V e=axis*(cosf(th)*.8f)+(u*cosf(ph)+w*sinf(ph))*sinf(th);
                add(centre+e*r,d,th/pi,ph/tau,Eye,0);
            }
        }
    }
    float finHeight(const Fin& f,float t) const {
        if(t<f.at) return lerpf(f.h0,f.peak,ease(t/f.at)*.6f+.4f*sqrtf(t/f.at));
        float u=(t-f.at)/(1-f.at);
        return lerpf(f.peak,f.h1,f.curve==1?ease(u):powf(u,f.curve));
    }
    // Median fins on the back or belly. The rays rake backwards.
    void median(const Fin& f,int mat,bool below,int rows=28,int cols=6) {
        if(!f.on()) return;
        if(!sp->detail) {rows=std::max(4,rows/3); cols=std::max(1,cols/3);}
        for(int i=0;i<=rows;++i) {
            float t=i/float(rows), s=lerpf(f.s0,f.s1,t);
            auto q=slice(s);
            float y0=below?q.bottom:q.top, c=(q.top+q.bottom)*.5f;
            y0=c+(y0-c)*.9f;
            float rake=lerpf(f.rake,f.rake1,t), h=finHeight(f,t);
            V dir={-sinf(rake),below?-cosf(rake):cosf(rake),0};
            for(int j=0;j<=cols;++j) {
                cell(i,j,rows,cols);
                float v=j/float(cols);
                V p=V{x(s),y0,0}+dir*(h*v);
                p.x-=h*.06f*v*v; // slight curvature of the rays
                add(p,{0,0,1},t,v,float(mat),v);
            }
        }
    }
    void tail() {
        auto& c=sp->caudal;
        float sb=sp->bodyEnd-.035f;
        auto q=slice(sb);
        float mid=(q.top+q.bottom)*.5f, ph=(q.top-q.bottom)*.5f*.98f;
        int rows=sp->detail?24:8, cols=sp->detail?8:3;
        for(int i=0;i<=rows;++i) {
            float th=i*2.f/rows-1;
            float e=1-c.fork*powf(1-fabsf(th),c.sharp);
            V base={x(sb),mid+th*ph,0};
            float reach=sp->bodyEnd-sb+c.length*e;
            V tip={x(sb)-reach,mid+th*c.span*.5f+c.sweep*fabsf(th)*th*c.length,0};
            for(int j=0;j<=cols;++j) {
                cell(i,j,rows,cols);
                float v=j/float(cols);
                V p=mix(base,tip,v);
                p.y+=(tip.y-base.y)*.12f*v*(1-v)*2;
                add(p,{0,0,1},(th+1)*.5f,v,TailFin,v);
            }
        }
    }
    void paired(const Paired& f,int mat,bool ventral) {
        if(!f.on()) return;
        auto q=slice(f.s);
        float c=(q.top+q.bottom)*.5f, hh=(q.top-q.bottom)*.5f;
        int rows=sp->detail?10:3, cols=sp->detail?7:2;
        for(float side:{1.f,-1.f}) {
            for(int i=0;i<=rows;++i) {
                float t=i/float(rows);
                V base;
                if(ventral) base={x(f.s)-f.base*t,q.bottom*.92f+c*.08f,side*q.width*.33f};
                else {
                    float y=f.y+f.base*(.5f-t);
                    float h=std::clamp((y-c)/hh,-.95f,.95f);
                    base={x(f.s)-f.base*.35f*t,y,side*(q.width*sqrtf(1-h*h)*(1-sp->keel*h*h)-.003f)};
                }
                float len=f.length*(ventral?(1-.45f*t*t):(.62f+.38f*sinf(pi*(.25f+.6f*(1-t)))));
                V dir=unit({-1.f,ventral?-f.droop:-f.droop*(.4f+t),side*f.splay});
                for(int j=0;j<=cols;++j) {
                    if(side>0) cell(i,j,rows,cols);
                    else if(i<rows && j<cols) {
                        unsigned k=vertices.size(), st=cols+1;
                        indices.insert(indices.end(),{k,k+1,k+st,k+1,k+st+1,k+st});
                    }
                    float v=j/float(cols);
                    V p=base+dir*(len*v);
                    p.z+=side*len*.12f*v*v;
                    add(p,{0,ventral?-.3f:.2f,side},t,v,float(mat),v);
                }
            }
        }
    }
    void finlets() {
        for(int k=0;k<sp->finlets;++k) {
            float s=lerpf(.6f,sp->bodyEnd-.05f,k/float(std::max(1,sp->finlets-1)));
            auto q=slice(s);
            for(int below=0;below<2;++below) {
                float y=below?q.bottom*.95f:q.top*.95f, dy=below?-1.f:1.f, h=.014f;
                unsigned b=vertices.size();
                add({x(s)+.004f,y,0},{0,0,1},0,0,Finlet,0);
                add({x(s)-.009f,y,0},{0,0,1},1,0,Finlet,0);
                add({x(s)-.017f,y+dy*h,0},{0,0,1},.8f,1,Finlet,1);
                add({x(s)-.007f,y+dy*h*.8f,0},{0,0,1},.2f,1,Finlet,1);
                indices.insert(indices.end(),{b,b+1,b+2,b,b+2,b+3});
            }
        }
    }
    // A slim tube, e.g. a lure stalk or sailfish bill.
    void rod(V a,V ctrl,V b,float r0,float r1,int mat,int rows=12,int sides=8) {
        for(int i=0;i<=rows;++i) {
            float t=i/float(rows);
            V p=a*((1-t)*(1-t))+ctrl*(2*t*(1-t))+b*(t*t);
            V d=unit((ctrl-a)*(2*(1-t))+(b-ctrl)*(2*t));
            V u=unit(cross(d,fabsf(d.z)<.9f?V{0,0,1}:V{0,1,0})), w=cross(u,d);
            float r=lerpf(r0,r1,t);
            for(int j=0;j<=sides;++j) {
                cell(i,j,rows,sides);
                float a2=tau*j/sides;
                V n=u*cosf(a2)+w*sinf(a2);
                add(p+n*r,n,mat==Body?-(lerpf(0,1,t)):t,j/float(sides),float(mat),t);
            }
        }
    }
    void bulb(V centre,float r,int mat) {
        int rows=10, cols=16;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float th=pi*i/rows, ph=tau*j/cols;
            V d={sinf(th)*cosf(ph),cosf(th),sinf(th)*sinf(ph)};
            add(centre+d*r,d,th/pi,ph/tau,float(mat),1);
        }
    }
    void extras() {
        auto q0=slice(.004f);
        float mouthY=(q0.top+q0.bottom)*.5f;
        if(sp->bill>0) {
            // The rostrum extends the upper jaw.
            rod({x(.0f)+.004f,mouthY+.004f,0},{x(0)+sp->bill*.5f,mouthY+.003f,0},
                {x(0)+sp->bill,mouthY,0},.011f,.0015f,Body,14,10);
        }
        if(sp->lure>0) {
            auto q=slice(.07f);
            V a={x(.07f),q.top*.96f,0};
            V b={x(0)+sp->lure*.55f,q.top+sp->lure*.62f,0};
            rod(a,{x(.07f)-.02f,q.top+sp->lure*.95f,0},b,.006f,.003f,Lure,18,7);
            bulb(b,.022f,Bulb);
        }
        if(sp->teeth>0) {
            // Needle teeth around the gape of the mouth.
            for(int k=0;k<sp->teeth;++k) {
                float f=(k+.5f)/sp->teeth;
                for(int jaw=0;jaw<2;++jaw) {
                    float a=(f-.5f)*2.3f;
                    float s=.012f+.045f*fabsf(f-.5f)*2;
                    auto q=slice(s);
                    float c=(q.top+q.bottom)*.5f, hh=(q.top-q.bottom)*.5f;
                    float y=c+(jaw?-1:1)*hh*sp->mouth;
                    float len=sp->toothLength*(.55f+.45f*noise(k*7+jaw*131))*(jaw?1.3f:1.f);
                    V root={x(s)+.004f,y,sinf(a)*q.width*.8f};
                    V tip=root+V{.25f*len,(jaw?1:-1)*len,sinf(a)*.25f*len};
                    rod(root,mix(root,tip,.5f)+V{.18f*len,0,0},tip,std::max(.0035f,sp->toothLength*.08f),.0004f,Tooth,4,5);
                }
            }
        }
    }
    struct Parts {Batch body,fins;};
    Parts build(const Spec& s) {
        sp=&s;
        int start=indices.size();
        body();
        eyes();
        int mid=indices.size();
        extras();
        median(s.dorsal,DorsalFin,false);
        median(s.dorsal2,SoftDorsal,false);
        median(s.anal,AnalFin,true);
        median(s.adipose,Adipose,false,10,3);
        tail();
        paired(s.pectoral,Pectoral,false);
        paired(s.pelvic,Pelvic,true);
        finlets();
        return {{start,mid-start},{mid,int(indices.size())-mid}};
    }
};

struct FishInstance {
    float px,py,pz,size;
    float fx,fy,fz,phase;
    float ux,uy,uz,amp;
    float turn,seed,fin,glow;
};

constexpr auto fishVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aData;
layout(location=4) in vec4 iPos;
layout(location=5) in vec4 iFwd;
layout(location=6) in vec4 iUp;
layout(location=7) in vec4 iMisc;
uniform vec4 swim; // waves per length, stiffness, pivot, amplitude
out vec3 vWorld,vNormal,vLocal;
out vec4 vData;
flat out int vMat;
flat out vec4 vMisc;
flat out vec3 vFwd,vUp;
void main() {
    vec3 p=aPos,n=aNormal;
    int mat=int(aData.z+.5);
    float phase=iFwd.w, amp=iUp.w*swim.w, turn=iMisc.x, flex=aData.w;
    float s=clamp(swim.z-p.x,-.2,1.15);
    if(mat==5) {
        float beat=sin(iMisc.z), side=sign(p.z);
        p.z+=side*flex*.045*(.35+.65*(.5+.5*beat));
        p.x+=flex*.018*beat;
        p.y+=flex*.012*cos(iMisc.z);
        n.x-=.4*beat*side*n.z;
    } else if(mat==6) {
        p.z+=sign(p.z)*flex*.012*(1.+sin(iMisc.z*.7));
    } else if((mat>=1 && mat<=4) || mat==7 || mat==13) {
        p.z+=flex*flex*.016*amp*sin(phase-6.*s-1.3);
    } else if(mat==10 || mat==11) {
        p.x+=flex*.012*sin(TIME*1.7+iMisc.y*6.);
        p.y+=flex*.008*sin(TIME*2.3+iMisc.y*9.);
    }
    // Travelling wave plus the arc of a turn. Each cross-section is rotated
    // to remain perpendicular to the bent spine.
    float k=6.2831853*swim.x;
    float ss=max(s,0.);
    float env=.03+.97*pow(ss,swim.y);
    float denv=.97*swim.y*pow(max(ss,1e-3),swim.y-1.);
    float A=.085*amp;
    float w=phase-k*s;
    float bend=A*env*sin(w);
    float slope=A*(denv*sin(w)-env*k*cos(w));
    float r=s-swim.z;
    bend+=.5*turn*r*r;
    slope+=turn*r;
    float fx=-slope;
    float c=inversesqrt(1.+fx*fx), sn=fx*c;
    vec3 q=vec3(p.x-sn*p.z,p.y,bend+c*p.z);
    vec3 m=vec3(c*n.x-sn*n.z,n.y,sn*n.x+c*n.z);
    vec3 fwd=iFwd.xyz, up=iUp.xyz, right=cross(fwd,up);
    vWorld=iPos.xyz+(fwd*q.x+up*q.y+right*q.z)*iPos.w;
    vNormal=fwd*m.x+up*m.y+right*m.z;
    vLocal=aPos;
    vData=aData;
    vMat=mat;
    vMisc=vec4(iMisc.x,iMisc.y,iMisc.z,iMisc.w);
    vFwd=fwd; vUp=up;
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(vWorld,1.);
#else
    gl_Position=viewProj*vec4(vWorld,1.);
#endif
}
)glsl";

constexpr auto fishFS=R"glsl(
in vec3 vWorld,vNormal,vLocal;
in vec4 vData;
flat in int vMat;
flat in vec4 vMisc;
flat in vec3 vFwd,vUp;
uniform int species;
uniform vec4 eyeInfo;
struct Skin {
    vec3 albedo;
    float silver; // mirror-like guanine reflectance
    float rough;
    float irid;   // thin-film interference
    vec3 emit;
    float scale;  // scale size in body lengths, 0 for none
    float alpha;
    float trans;  // translucency
};
// Edge of the gill cover at body coordinate g, curving forward at top and bottom.
float gill(vec4 d,float g,float w) {
    float x=d.x-g+.045*d.y*d.y;
    return smoothstep(w,0.,abs(x))*smoothstep(.92,.5,abs(d.y));
}
// The gill cover itself, for a slight change of colour.
float operculum(vec4 d,float g) {
    return smoothstep(.01,-.01,d.x-g+.045*d.y*d.y)*smoothstep(.95,.6,abs(d.y))*smoothstep(.02,.06,d.x);
}
// The gape: a line from the snout back to the corner of the mouth.
float mouthLine(vec3 lp,vec4 d,float len,float y0,float y1,float w) {
    vec2 a=vec2(0.,y0), b=vec2(len,y1), p=vec2(d.x,lp.y);
    vec2 ab=b-a;
    float h=clamp(dot(p-a,ab)/dot(ab,ab),0.,1.);
    return smoothstep(w,0.,length(p-a-ab*h))*smoothstep(.0,.004,d.x);
}
float lateralLine(vec4 d,float v0,float bend) {
    float v=v0+bend*sin(d.x*3.1);
    return smoothstep(.035,.0,abs(d.y-v))*smoothstep(.12,.2,d.x)*(1.-smoothstep(.7,.8,d.x));
}
PAINT_CODE
// Overlapping scales in staggered rows. Anterior scales cover posterior
// ones, so only the free hind edge of each scale is exposed.
vec4 scalePattern(vec2 q) {
    float best=-1e9;
    vec4 r=vec4(1.,0.,0.,.5);
    float row0=floor(q.y);
    for(int j=-1;j<=1;++j) {
        float row=row0+float(j);
        float o=.5*mod(row,2.);
        float col0=floor(q.x-o);
        for(int i=-1;i<=1;++i) {
            float col=col0+float(i);
            vec2 id=vec2(col,row);
            vec2 c=vec2(col+o+.5,row+.5)+(hash22(id)-.5)*.12;
            vec2 d=(q-c)*vec2(1.,1.25);
            float l=length(d);
            if(l<.78 && c.x>best) {
                best=c.x;
                float t=l/.78;
                float rim=smoothstep(.84,.98,t)*smoothstep(.3,-.1,d.x);
                r=vec4(1.-.28*rim+.08*clamp(-d.x,0.,.8),d*.55,hash12(id+3.1));
            }
        }
    }
    return r;
}
#ifdef SHADOW_PASS
void main() {
    bool membrane=(vMat>=1 && vMat<=7) || vMat==13;
    if(membrane) {
        Skin k=Skin(vec3(.5),0.,.4,0.,vec3(0),0.,1.,0.);
        paintFin(k,vMat,vLocal,vData,vMisc.y);
        if(k.alpha<.45) discard;
    }
}
#else
out vec4 fragColor;
void main() {
    Skin k=Skin(vec3(.5),0.,.42,0.,vec3(0),0.,1.,0.);
    vec3 n=normalize(vNormal);
    vec3 v=normalize(camPos.xyz-vWorld);
    int m=vMat;
    float seed=vMisc.y;
    bool membrane=(m>=1 && m<=7) || m==13;
    if(m==8) {
        // Eye: dark pupil, coloured iris and a glossy cornea.
        float r=vData.x/.62;
        float pupil=eyeInfo.w*.5;
        vec3 iris=eyeInfo.rgb*(.55+.45*smoothstep(pupil,pupil+.2,r))*(.85+.3*hash12(floor(vec2(vData.y*60.,r*8.))));
        k.albedo=mix(vec3(.006),iris,smoothstep(pupil-.03,pupil+.02,r));
        k.albedo=mix(k.albedo,eyeInfo.rgb*.45,smoothstep(.62,.8,r));
        k.rough=.07;
        k.silver=.05;
        eyePaint(k,r);
    } else if(membrane) {
        k.trans=.55;
        k.rough=.5;
        paintFin(k,m,vLocal,vData,seed);
        if(k.alpha<.02) discard;
        if(dot(n,v)<0.) n=-n;
    } else {
        paintBody(k,vLocal,vData,seed);
    }
    if(k.scale>0.) {
        vec2 q=vLocal.xy/k.scale;
        float fade=1.-smoothstep(.10,.28,length(fwidth(q)));
        if(fade>0.) {
            vec4 sc=scalePattern(q);
            n=normalize(n+(vFwd*sc.y+vUp*sc.z)*.22*fade);
            k.albedo*=mix(1.,.9+.14*sc.x,fade);
            k.silver*=mix(1.,.86+.26*sc.w,fade);
        }
    }
    vec3 L=normalize(sunDir.xyz);
    float ndl=dot(n,L);
    float sh=shadowAt(vWorld,.0006+.0012*(1.-abs(ndl)));
    vec3 sun=sunLight(vWorld)*sh;
    vec3 amb=ambientLight(n,vWorld);
    vec3 xl=extraLight(vWorld,n);
    float nv=max(dot(n,v),.001);
    vec3 col=k.albedo*((sun*max(ndl,0.)+amb+xl)*(1.-.55*k.silver));
    col+=k.albedo*k.trans*(sun*max(-ndl,0.)*.9+amb*.2+xl*.4);
    vec3 h=normalize(L+v);
    float nh=max(dot(n,h),0.);
    float a=k.rough*k.rough, a2=a*a;
    float D=min(a2/(PI*pow(nh*nh*(a2-1.)+1.,2.)),60.);
    float F0=mix(.03,.88,k.silver);
    float fr=F0+(1.-F0)*pow(1.-nv,5.);
    vec3 film=mix(vec3(1.),thinFilm(nv*.8+seed*.3+vLocal.y*1.5),k.irid);
    vec3 metal=mix(vec3(1.),.35+.65*k.albedo/max(.05,max(k.albedo.r,max(k.albedo.g,k.albedo.b))),.35*k.silver);
    col+=sun*D*fr*max(ndl,0.)*.3*film;
    vec3 rv=reflect(-v,n);
    vec3 env=envRadiance(rv,vWorld);
    env=mix(env,ambientLight(normalize(rv+vec3(0.,.9,0.)),vWorld)*.42,.45*k.silver);
    col+=env*fr*film*metal*(1.-.6*a);
    col+=extraSpecular(vWorld,n,v,k.rough)*fr*4.*film;
    col+=k.emit;
    col=fog(col,vWorld);
    fragColor=vec4(col,k.alpha);
}
#endif
)glsl";

struct FishKit {
    std::vector<Spec> specs;
    std::vector<FishBuilder::Parts> parts;
    std::vector<std::vector<FishInstance>> lists;
    std::vector<int> first;
    GLuint vao=0,inst=0;
    Shader main,shadow;
    void init(const std::vector<Spec>& s,const char* env,const char* paint) {
        specs=s;
        FishBuilder b;
        for(auto& sp:specs) parts.push_back(b.build(sp));
        vao=b.upload();
        glGenBuffers(1,&inst);
        glBindBuffer(GL_ARRAY_BUFFER,inst);
        for(int i=0;i<4;++i) {
            glEnableVertexAttribArray(4+i);
            glVertexAttribDivisor(4+i,1);
        }
        glBindVertexArray(0);
        lists.resize(specs.size());
        first.resize(specs.size());
        std::string fs=fishFS;
        fs.replace(fs.find("PAINT_CODE"),10,paint);
        main.build(env,"",fishVS,fs.c_str(),"fish");
        shadow.build(env,"#define SHADOW_PASS",fishVS,fs.c_str(),"fish shadow");
    }
    void clear() {for(auto& l:lists) l.clear();}
    void upload() {
        std::vector<FishInstance> all;
        for(size_t i=0;i<lists.size();++i) {
            first[i]=all.size();
            all.insert(all.end(),lists[i].begin(),lists[i].end());
        }
        glBindBuffer(GL_ARRAY_BUFFER,inst);
        glBufferData(GL_ARRAY_BUFFER,all.size()*sizeof(FishInstance),nullptr,GL_STREAM_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER,0,all.size()*sizeof(FishInstance),all.data());
    }
    void draw(bool shadowPass) {
        auto& program=shadowPass?shadow:main;
        program.use();
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,inst);
        if(!shadowPass) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        for(size_t i=0;i<specs.size();++i) {
            int n=lists[i].size();
            if(!n) continue;
            for(int k=0;k<4;++k)
                glVertexAttribPointer(4+k,4,GL_FLOAT,GL_FALSE,sizeof(FishInstance),
                    reinterpret_cast<void*>(first[i]*sizeof(FishInstance)+k*16));
            auto& s=specs[i];
            glUniform4f(program.loc("swim"),s.waves,s.stiffness,s.pivot,s.amplitude);
            glUniform1i(program.loc("species"),int(i));
            glUniform4f(program.loc("eyeInfo"),s.iris.x,s.iris.y,s.iris.z,s.pupil);
            if(!shadowPass) glEnable(GL_CULL_FACE);
            parts[i].body.draw(n);
            glDisable(GL_CULL_FACE);
            parts[i].fins.draw(n);
        }
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glBindVertexArray(0);
    }
};

// Kinematics shared by all scenes. A swimmer is steered by turning its
// velocity at a limited rate, which gives natural arcs.
struct Swimmer {
    V p{},v{1,0,0};
    V fwd{1,0,0},up{0,1,0};
    float size=.3f,phase=0,amp=1,turn=0,seed=0,finPhase=0,glow=0;
    float cruise=.3f,maxTurn=1.4f,maxPitch=.5f,accel=.6f;
    float beatScale=1;
    int species=0;
    V goal{};
    double goalTime=-1;
    void steer(V desired,float dt) {
        float want=length(desired);
        float speed=length(v);
        V cur=speed>1e-5f?v*(1/speed):fwd;
        if(want>1e-5f) {
            V d=desired*(1/want);
            float c=std::clamp(dot(cur,d),-1.f,1.f);
            float angle=acosf(c);
            if(angle>1e-4f) {
                V axis=cross(cur,d);
                if(length(axis)<1e-5f) axis=up;
                axis=unit(axis);
                cur=rotate(cur,axis,std::min(angle,maxTurn*dt));
            }
        }
        float lim=sinf(maxPitch);
        if(fabsf(cur.y)>lim) {
            float h=sqrtf(cur.x*cur.x+cur.z*cur.z);
            float k=sqrtf(1-lim*lim)/std::max(h,1e-4f);
            cur={cur.x*k,std::copysign(lim,cur.y),cur.z*k};
        }
        speed+=std::clamp(want-speed,-accel*dt*1.5f,accel*dt);
        v=cur*std::max(speed,.01f);
    }
    void move(float dt) {p=p+v*dt;}
    // Update the body frame and swimming rhythm from the velocity history.
    void animate(float dt) {
        float speed=length(v);
        V f=speed>1e-4f?v*(1/speed):fwd;
        V prev=fwd;
        fwd=unit(mix(fwd,f,1-expf(-dt*10)));
        V right=cross(fwd,{0,1,0});
        float rl=length(right);
        right=rl>1e-4f?right*(1/rl):cross(fwd,up);
        float yaw=-dot(cross(prev,fwd),{0,1,0})/std::max(dt,1e-4f);
        float curvature=std::clamp(yaw/std::max(speed,.06f)*size,-2.2f,2.2f);
        turn+=(curvature-turn)*(1-expf(-dt*6));
        float bank=std::clamp(-yaw*.35f,-.5f,.5f);
        V level=unit(cross(right,fwd));
        V target=rotate(level,fwd,bank);
        up=unit(mix(up,target,1-expf(-dt*4)));
        up=unit(up-fwd*dot(up,fwd));
        float rate=speed/size;
        float hz=std::min(5.5f,(.9f+1.25f*rate)*beatScale);
        phase=fmodf(phase+dt*tau*hz,tau*64);
        float effort=std::clamp(.5f+.32f*rate+fabsf(turn)*.35f,.45f,1.35f);
        amp+=(effort-amp)*(1-expf(-dt*3));
        finPhase=fmodf(finPhase+dt*(2.2f+4.f*std::max(0.f,.6f-rate)),tau*64);
    }
    FishInstance instance() const {
        return {p.x,p.y,p.z,size,fwd.x,fwd.y,fwd.z,phase,up.x,up.y,up.z,amp,turn,seed,finPhase,glow};
    }
};

// Uniform grid for neighbour queries in large schools.
struct Grid {
    float cellSize=1;
    std::vector<int> head,next;
    int mask=4095;
    unsigned key(int x,int y,int z) const {
        return (unsigned(x)*73856093u^unsigned(y)*19349663u^unsigned(z)*83492791u)&mask;
    }
    void build(const std::vector<Swimmer>& f,float cs) {
        cellSize=cs;
        head.assign(mask+1,-1);
        next.assign(f.size(),-1);
        for(size_t i=0;i<f.size();++i) {
            auto& p=f[i].p;
            unsigned k=key(int(floorf(p.x/cs)),int(floorf(p.y/cs)),int(floorf(p.z/cs)));
            next[i]=head[k]; head[k]=int(i);
        }
    }
    template<class F> void near(V p,F fn) const {
        int x=int(floorf(p.x/cellSize)),y=int(floorf(p.y/cellSize)),z=int(floorf(p.z/cellSize));
        for(int dz=-1;dz<=1;++dz) for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
            for(int i=head[key(x+dx,y+dy,z+dz)];i>=0;i=next[i]) fn(i);
    }
};
