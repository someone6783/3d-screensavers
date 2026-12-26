#pragma once
// Procedural fish. Each species is lofted from a side profile and a set of
// fin outlines, in a local frame of one body length: +X forward, +Y up and
// +Z to the right. The body coordinate s runs from the snout (0) to the
// tip of the tail (1). Skin pigment is painted per species in GLSL.
#include "engine.hpp"
#include "scans.hpp"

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
    float point=0; // 1 for a swept, pointed fin like a shark's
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
    float waves=.95f,stiffness=2.4f,pivot=.36f,amplitude=1;
    int rings=40,sides=24;
    int detail=1; // 0 for large schools of small fish
    float sway=.18f;      // how far the head swings, against the tail
    float gill=0;         // where the gill covers end; 0 for just ahead of the pectorals
    float breath=.006f;   // how far they lift with each breath
    const unsigned char* scan=nullptr; // a model from photographs, for the finer settings
    ScanLook look{};
};

struct FishVertex {
    V p,n;
    float u,v,mat,flex;
    V ray; // for fins that fold and row: from the root of the ray to here
    static void layout() {
        attrib(3,3,sizeof(FishVertex),offsetof(FishVertex,ray));
        attrib(0,3,sizeof(FishVertex),offsetof(FishVertex,p));
        attrib(1,3,sizeof(FishVertex),offsetof(FishVertex,n));
        attrib(2,4,sizeof(FishVertex),offsetof(FishVertex,u));
    }
};
enum FishPart { Body=0, DorsalFin=1, SoftDorsal=2, AnalFin=3, TailFin=4, Pectoral=5, Pelvic=6,
                Adipose=7, Eye=8, Lure=10, Bulb=11, Tooth=12, Finlet=13 };

struct FishBuilder: Mesh<FishVertex> {
    const Spec* sp=nullptr;
    // A coarse copy of a fish stands in for it in the distance and in shadows.
    bool coarse=false;
    bool fine() const {return sp->detail && !coarse;}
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
    void add(V p,V n,float u,float v,float mat,float flex,V ray={0,0,0}) {
        vertices.push_back({p,unit(n),u,v,mat,flex,ray});
    }
    void body() {
        int rings=coarse?std::max(6,sp->rings/4):sp->rings, sides=coarse?(sp->detail?10:6):sp->sides;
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
            int rows=fine()?10:4, cols=fine()?18:8;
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
        if(!fine()) {rows=std::max(4,rows/(coarse?6:3)); cols=coarse?1:std::max(1,cols/3);}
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
                add(p,{0,0,1},t,v,float(mat),v,p-V{x(s),y0,0});
            }
        }
    }
    void tail() {
        auto& c=sp->caudal;
        float sb=sp->bodyEnd-.035f;
        auto q=slice(sb);
        float mid=(q.top+q.bottom)*.5f, ph=(q.top-q.bottom)*.5f*.98f;
        int rows=fine()?24:coarse?4:8, cols=fine()?8:coarse?1:3;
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
                add(p,{0,0,1},(th+1)*.5f,v,TailFin,v,{0,p.y-mid,0});
            }
        }
    }
    void paired(const Paired& f,int mat,bool ventral) {
        if(!f.on()) return;
        auto q=slice(f.s);
        float c=(q.top+q.bottom)*.5f, hh=(q.top-q.bottom)*.5f;
        int rows=fine()?10:coarse?2:3, cols=fine()?7:coarse?1:2;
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
                float len=f.length*lerpf(ventral?(1-.45f*t*t):(.62f+.38f*sinf(pi*(.25f+.6f*(1-t)))),1-.86f*powf(t,.55f),f.point);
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
                    add(p,{0,ventral?-.3f:.2f,side},t,v,float(mat),v,p-base);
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
        if(sp->teeth>0 && !coarse) {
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
    Parts build(const Spec& s,bool simple=false) {
        sp=&s;
        coarse=simple;
        int start=indices.size();
        body();
        if(!coarse) eyes();
        int mid=indices.size();
        if(!coarse || sp->bill>0 || sp->lure>0) extras();
        median(s.dorsal,DorsalFin,false);
        median(s.dorsal2,SoftDorsal,false);
        median(s.anal,AnalFin,true);
        median(s.adipose,Adipose,false,10,3);
        tail();
        paired(s.pectoral,Pectoral,false);
        paired(s.pelvic,Pelvic,true);
        if(!coarse) finlets();
        return {{start,mid-start},{mid,int(indices.size())-mid}};
    }
};

struct FishInstance {
    float px,py,pz,size;
    float fx,fy,fz,phase;
    float ux,uy,uz,amp;
    float turn,seed,fin,glow;
    float trail,spread,fold,scull;
};

constexpr auto fishVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aData;
layout(location=3) in vec3 aRay;
layout(location=4) in vec4 iPos;
layout(location=5) in vec4 iFwd;
layout(location=6) in vec4 iUp;
layout(location=7) in vec4 iMisc;
layout(location=8) in vec4 iGait; // bend of the tail, pectorals spread, fins folded, rowing (below 0: flying)
uniform vec4 swim;  // waves per length, stiffness, pivot, amplitude
uniform vec3 style; // sway of the head, end of the gill covers, breath
out vec3 vWorld,vNormal,vLocal;
out vec4 vData;
flat out int vMat;
flat out vec4 vMisc;
flat out vec3 vFwd,vUp;
void main() {
    vec3 p=aPos,n=aNormal;
    int mat=int(aData.z+.5);
    float phase=iFwd.w, amp=iUp.w*swim.w, turn=iMisc.x, flex=aData.w;
    float s=clamp(swim.z-p.x,-.2,1.15), scull=abs(iGait.w), fly=iGait.w<0.?1.:0.;
    if(mat==5) {
        // Pectorals turn about their roots: laid back at speed, spread to
        // brake, and rowing with a feathered stroke when the fish hangs still.
        float side=p.z<0.?-1.:1.;
#ifdef SCAN
        float chord=clamp(.5-aRay.y/(length(aRay)+.02),0.,1.);
#else
        float chord=aData.x;
#endif
        // Slow swimmers row back and forth. Wrasses and their like fly instead:
        // the fins stand out and beat up and down, twisting as they go.
        float beat=iMisc.z-1.3*chord, row=scull*(1.-.75*fly);
        float a=1.05*iGait.y-.22*iGait.z+row*.6*sin(beat+.35*side)+fly*min(scull,1.)*(.75+.22*cos(beat));
#ifdef SCAN
        a*=smoothstep(0.,.3,flex); // the root of the fin is part of the skin
#endif
        vec2 q=vec2(-aRay.x,aRay.z*side);
        float back=atan(q.y,max(q.x,1e-5));
        a=max(a,.10-back);
        float ca=cos(a), sa=sin(a);
        vec2 r=vec2(q.x*ca-q.y*sa,q.x*sa+q.y*ca);
        vec3 ray=vec3(-r.x,aRay.y*(1.-.35*iGait.z)+length(q)*.22*row*cos(beat),r.y*side);
        n=vec3(n.x*ca-n.z*sa*side,n.y,n.z*ca+n.x*sa*side);
        // The tips lag behind the roots. The stroke leans forward by about 20
        // degrees: down and forward, then up and back.
        float lift=fly*scull*1.05*sin(iMisc.z-.8*flex-.5*chord)*smoothstep(0.,.35,flex);
        float cl=cos(lift), sl=sin(lift);
        ray=vec3(ray.x-.34*abs(ray.z)*sl,ray.y*cl+abs(ray.z)*sl,(abs(ray.z)*cl-ray.y*sl)*side);
        n=vec3(n.x,n.y*cl+n.z*side*sl,(n.z*side*cl-n.y*sl)*side);
        p+=ray-aRay;
    } else if(mat==6) {
        p.z+=sign(p.z)*flex*(.012*(1.+sin(iMisc.z*.7))+.05*iGait.y);
        p.y-=aRay.y*(.45*iGait.z-.2*iGait.y);
    } else if((mat>=1 && mat<=4) || mat==7 || mat==13) {
        if(mat!=4 && mat!=13) {
            // The dorsal fin folds back at speed; stiffer ones barely move.
            float f=iGait.z*(mat==1?1.:.3);
            p.y-=aRay.y*.86*f;
            p.x-=abs(aRay.y)*.4*f;
        }
        p.z+=flex*flex*(.016*amp*sin(phase-6.*s-1.3)-.012*clamp(turn,-1.5,1.5));
        // Hanging still, a ripple runs back along the soft fins.
        if(mat!=4) p.z+=flex*flex*.011*scull*(1.-.6*iGait.z)*sin(2.*iMisc.z-22.*s);
    } else if(mat==10 || mat==11) {
        p.x+=flex*.012*sin(TIME*1.7+iMisc.y*6.);
        p.y+=flex*.008*sin(TIME*2.3+iMisc.y*9.);
    } else if(mat==0) {
        // Breathing: the gill covers lift, and shut again as water leaves.
        // Quick swimmers let the water run through instead.
        float g=(s-style.y)*18.;
        g=g>0.?exp(-g*g*6.):exp(-g*g*.7);
        float air=.5+.5*sin(TIME*rate(6.4/(1.+.35*iPos.w)+1.8*fract(iMisc.y*7.3))+iMisc.y*40.);
        p.z+=sign(p.z)*style.z*g*air*air*abs(n.z)*(1.-.7*clamp(iUp.w,0.,1.));
    }
    // Travelling wave plus the arc of a turn, which starts at the head and
    // runs back to the tail as the fish follows it. Each section is rotated
    // to remain perpendicular to the bent spine.
    // Filmed fish of 44 species (Di Santo and others, 2021) swing their tails by
    // a fifth of their length however fast they go, move least about a quarter
    // of the way back, and swing their heads a little to balance the tail.
    float k=6.2831853*swim.x;
    float ss=max(s,0.), ahead=max(1.-s,0.);
    float env=.07+style.x*ahead*ahead*ahead*ahead+.93*pow(ss,swim.y);
    float denv=.93*swim.y*pow(max(ss,1e-3),swim.y-1.)-4.*style.x*ahead*ahead*ahead;
    float A=.095*amp;
    float w=phase-k*s;
    float bend=A*env*sin(w);
    float slope=A*(denv*sin(w)-env*k*cos(w));
    if(mat==4) {
        // The water holds the tail fin back, most of all its middle.
        float edge=clamp(aRay.y*7.,-1.,1.), lag=.03*amp*flex*flex*(1.-.55*edge*edge);
        bend-=lag*cos(w);
    }
    // The arc of a turn. Exact enough for the tight curl of an escape: the
    // spine keeps its length instead of being pulled sideways.
    float r=s-swim.z;
    float k1=iGait.x-turn, k0=turn+k1*swim.z;
    float arc=r*(k0+.5*k1*r);
    bend+=r*r*(.5*k0+k1*r/6.)-r*r*r*r*k0*k0*(k0/24.+k1*r/20.);
    float drawn=r*r*r*k0*(k0/6.+k1*r/8.)+k1*k1*r*r*r*r*r/40.;
    float c=cos(slope+arc), sn=-sin(slope+arc);
    vec3 q=vec3(p.x+drawn-sn*p.z,p.y,bend+c*p.z);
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
uniform vec4 eyeInfo; // colour and pupil; in a scan its place, radius and how vivid the skin is
#ifdef SCAN
uniform sampler2D skinTex;
uniform vec4 scanSkin; // brightness, silver, roughness, light through the fins
uniform vec4 scanTint; // colour, sheen
#endif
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
#if defined(SHADOW_PASS) && defined(SCAN)
void main() {}
#elif defined(SHADOW_PASS)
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
    vec3 v=normalize(camPos.xyz-vWorld);
#ifdef SCAN
    // Where the two faces of a fin meet at its edge, their normals cancel out.
    float whole=length(vNormal);
    vec3 n=whole>.05?vNormal/whole:v;
#else
    vec3 n=normalize(vNormal);
#endif
    int m=vMat;
    float seed=vMisc.y;
    bool membrane=(m>=1 && m<=7) || m==13;
#ifdef SCAN
    {
        vec3 photo=texture(skinTex,vData.xy).rgb;
        k.albedo=pow(photo,vec3(2.2));
        k.albedo=max(mix(vec3(dot(k.albedo,vec3(.3,.55,.15))),k.albedo,eyeInfo.w),0.)*scanSkin.x*scanTint.rgb;
        float most=max(photo.r,max(photo.g,photo.b)), least=min(photo.r,min(photo.g,photo.b));
        float pale=smoothstep(.22,.8,most)*(1.-.75*(most-least)/max(most,.05));
        k.rough=scanSkin.z;
        float eye=length(vLocal.xy-eyeInfo.xy)/max(eyeInfo.z,1e-4);
        if(membrane) {
            k.trans=scanSkin.w*smoothstep(.0,.35,vData.w);
            k.rough=.5;
        } else if(eye<1.) {
            // A wet, rounded cornea over the photographed iris.
            float dome=smoothstep(1.,.75,eye);
            k.rough=mix(k.rough,.06,dome); k.silver=.05;
            vec2 o=(vLocal.xy-eyeInfo.xy)/eyeInfo.z;
            n=normalize(n+(vFwd*o.x+vUp*o.y)*.55*dome);
        } else {
            k.silver=scanSkin.y*pale;
            k.irid=scanTint.w;
        }
        // Scales and folds in the photograph stand out a little from the skin.
        float lum=dot(photo,vec3(.33)), hx=dFdx(lum), hy=dFdy(lum);
        vec3 dx=dFdx(vWorld), dy=dFdy(vWorld);
        float size=length(fwidth(vData.xy))*float(textureSize(skinTex,0).x);
        float relief=eye<1.?0.:(membrane?.35:.8)*smoothstep(3.,.6,size);
        vec3 r1=cross(dy,n), r2=cross(n,dx);
        float det=dot(dx,r1), facing=dot(n,v);
        vec3 grad=sign(det)*(hx*r1+hy*r2)/max(abs(det),1e-12)*length(dx);
        n=normalize(n-clamp(grad,-1.,1.)*relief*.6*smoothstep(.1,.5,facing));
        // Never lit as if seen from behind, which sparkles along the outline.
        facing=dot(n,v);
        if(facing<.08) n=normalize(n+v*(.08-facing));
    }
#else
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
#if QUALITY>1
        // No skin is one even colour: blotches, and grain along the flank.
        float blotch=fbm3(vec3(vLocal.xy*vec2(9.,14.),seed*11.)), grain=fbm3(vec3(vLocal.xy*vec2(38.,70.),seed*5.));
        k.albedo*=(.74+.52*blotch)*(.80+.40*grain);
        k.rough+=.10*(grain-.5);
#endif
    }
#endif
    if(k.scale>0.) {
        vec2 q=vLocal.xy/k.scale;
        float fade=1.-smoothstep(.10,.28,length(fwidth(q)));
        if(fade>0.) {
            vec4 sc=scalePattern(q);
            n=normalize(n+(vFwd*sc.y+vUp*sc.z)*.22*fade);
            k.albedo*=mix(1.,.9+.14*sc.x,fade);
            k.silver*=mix(1.,.86+.26*sc.w,fade);
#if QUALITY>1
            k.albedo*=1.+fade*.34*(sc.w-.5);
#endif
        }
    }
    vec3 L=normalize(sunDir.xyz);
    float ndl=dot(n,L);
    float sh=shadowAt(vWorld,.0006+.0012*(1.-abs(ndl)));
    vec3 sun=sunLight(vWorld)*sh;
    vec3 amb=ambientLight(n,vWorld);
    vec3 xl=extraLight(vWorld,n);
    float nv=clamp(dot(n,v),.001,1.);
    vec3 col=k.albedo*((sun*max(ndl,0.)+amb+xl)*(1.-.55*k.silver));
    col+=k.albedo*k.trans*(sun*max(-ndl,0.)*.9+amb*.2+xl*.4);
    vec3 h=normalize(L+v);
    float nh=max(dot(n,h),0.);
    float a=k.rough*k.rough, a2=a*a;
    float D=min(a2/(PI*pow(nh*nh*(a2-1.)+1.,2.)),60.);
    float F0=mix(.03,.88,k.silver);
#ifdef SCAN
    float fr=F0+max(1.-k.rough-F0,0.)*pow(1.-nv,5.);
#else
    float fr=F0+(1.-F0)*pow(1.-nv,5.);
#endif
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
    std::vector<FishBuilder::Parts> parts,near,simple,tiny; // from close to, a little way off, far away and barely there
    float fine=48; // fish at least this many pixels long are drawn in full detail
    GLuint vao=0,inst=0;
    Shader main,shadow,scanMain,scanShadow;
private:
    // Per species, one list for each of those, then the fish out of view, which
    // still cast shadows.
    static constexpr int hidden=4;
    struct Range {int first=0,count[hidden+1]{},all=0;};
    std::vector<std::array<std::vector<FishInstance>,hidden+1>> lists;
    std::vector<Range> ranges;
    std::vector<FishInstance> packed;
    struct Uniforms {GLint swim=-1,species=-1,eye=-1,style=-1,skin=-1,tint=-1;} uMain,uShadow,uScan,uScanShadow;
    std::vector<GLuint> skins,sides;
    std::vector<std::array<float,3>> eyes;
    std::vector<float> gills;
    Camera view;
    float pixels=1; // per unit of size over distance
    size_t room=0;
    static constexpr int skinUnit=12;
    static Batch append(FishBuilder& b,const ScanFile::Level& l,float pivot,int shown) {
        const unsigned base=unsigned(b.vertices.size());
        const int start=int(b.indices.size());
        const float k=1/16384.f;
        for(uint32_t i=0;i<l.points;++i) {
            auto& v=l.vertices[i];
            FishVertex f;
            f.p={pivot-v.p[0]*k,v.p[1]*k,v.p[2]*k};
            f.n=unit({-v.n[0]/127.f,v.n[1]/127.f,v.n[2]/127.f});
            f.u=v.uv[0]/65535.f; f.v=v.uv[1]/65535.f;
            f.mat=v.part; f.flex=v.flex/255.f;
            f.ray={-v.ray[0]*k,v.ray[1]*k,v.ray[2]*k};
            b.vertices.push_back(f);
        }
        for(int i=0;i+2<shown;i+=3)
            b.indices.insert(b.indices.end(),{base+l.indices[i],base+l.indices[i+2],base+l.indices[i+1]});
        return {start,int(b.indices.size())-start};
    }
public:
    // Whether a species is drawn from photographs rather than by hand.
    bool scanned(int i) const {return skins[i]!=0;}
    void init(const std::vector<Spec>& s,const char* env,const char* paint) {
        specs=s;
        FishBuilder b;
        for(auto& sp:specs) parts.push_back(b.build(sp));
        near=parts;
        for(auto& sp:specs) simple.push_back(b.build(sp,true));
        tiny=simple;
        skins.assign(specs.size(),0);
        sides=skins;
        eyes.resize(specs.size());
        gills.resize(specs.size());
        bool any=false;
        for(size_t i=0;i<specs.size();++i) {
            auto& sp=specs[i];
            gills[i]=sp.gill>0?sp.gill:sp.pectoral.on()?sp.pectoral.s-.015f:.2f;
            if(!sp.scan || !detail().scans) continue;
            any=true;
            ScanFile file(sp.scan);
            std::vector<FishBuilder::Parts>* to[ScanFile::levels]={&parts,&near,&simple,&tiny};
            for(int k=0;k<ScanFile::levels;++k) (*to[k])[i]={append(b,file.level[k],sp.pivot,int(file.level[k].corners)),{0,0}};
            skins[i]=file.texture(skinUnit,file.texels,file.size);
            sides[i]=file.texture(skinUnit,file.side,file.sideSize);
            eyes[i]={sp.pivot-file.eye[0],file.eye[1],file.eye[2]};
            // The gill covers end where the pectorals begin.
            float root=0,n=0;
            for(uint32_t v=0;v<file.level[0].points;++v)
                if(auto& q=file.level[0].vertices[v]; q.part==Pectoral && q.flex<40) {root+=q.p[0]/16384.f; ++n;}
            if(n>0) gills[i]=root/n-.015f;
        }
        fine*=detail().nearer;
        vao=b.upload();
        glGenBuffers(1,&inst);
        glBindBuffer(GL_ARRAY_BUFFER,inst);
        for(int i=0;i<5;++i) {
            glEnableVertexAttribArray(4+i);
            glVertexAttribDivisor(4+i,1);
        }
        glBindVertexArray(0);
        lists.resize(specs.size());
        ranges.resize(specs.size());
        std::string fs=fishFS;
        fs.replace(fs.find("PAINT_CODE"),10,paint);
        auto build=[&](Shader& p,Uniforms& u,const char* defines,const char* label) {
            p.build(env,defines,fishVS,fs.c_str(),label);
            u={p.loc("swim"),p.loc("species"),p.loc("eyeInfo"),p.loc("style"),p.loc("scanSkin"),p.loc("scanTint")};
            if(GLint l=p.loc("skinTex"); l>=0) glUniform1i(l,skinUnit);
        };
        build(main,uMain,"","fish");
        build(shadow,uShadow,"#define SHADOW_PASS","fish shadow");
        if(any) {
            build(scanMain,uScan,"#define SCAN","scanned fish");
            build(scanShadow,uScanShadow,"#define SCAN\n#define SHADOW_PASS","scanned fish shadow");
        }
    }
    // Makes ready to draw one species with its own program. Scenes that add
    // barbels or plumes to a fish draw them after this.
    void use(int i,bool shadowPass) const {
        auto& s=specs[i];
        const bool scan=scanned(i);
        auto& u=scan?(shadowPass?uScanShadow:uScan):(shadowPass?uShadow:uMain);
        (scan?(shadowPass?scanShadow:scanMain):(shadowPass?shadow:main)).use();
        glUniform4f(u.swim,s.waves,s.stiffness,s.pivot,s.amplitude);
        glUniform3f(u.style,s.sway,gills[i],s.breath);
        glUniform1i(u.species,i);
        if(scan) {
            glUniform4f(u.eye,eyes[i][0],eyes[i][1],eyes[i][2],s.look.vivid);
            if(shadowPass) return;
            glUniform4f(u.skin,s.look.gain,s.look.silver,s.look.rough,s.look.clear);
            glUniform4f(u.tint,s.look.tint.x,s.look.tint.y,s.look.tint.z,s.look.irid);
            glActiveTexture(GL_TEXTURE0+skinUnit);
            glBindTexture(GL_TEXTURE_2D,skins[i]);
        } else glUniform4f(u.eye,s.iris.x,s.iris.y,s.iris.z,s.pupil);
    }
    // Start a frame seen by this camera at a height in pixels.
    void begin(const Camera& c,int height) {
        for(auto& l:lists) for(auto& k:l) k.clear();
        view=c;
        pixels=height/(2*tanf(c.fovy*.5f));
    }
    void add(int species,FishInstance f) {
        if(scanned(species)) f.size*=specs[species].look.size;
        V p={f.px,f.py,f.pz};
        float size=f.size*(1+specs[species].bill);
        int k=hidden;
        if(view.sees(p,size*.75f)) {
            float d=std::max(.05f,dot(p-view.pos,view.fwd)), seen=f.size*pixels/d;
            // A scan's triangles are small. Until one covers a few pixels, a
            // simpler model looks the same and is drawn several times faster.
            if(scanned(species)) k=seen<fine*1.2f?3:seen<fine*2.9f?2:seen<fine*8?1:0;
            else k=seen<fine?2:seen<fine*4?1:0;
#ifdef REEF_TEST
            if(const char* e=getenv("LOD")) k=std::max(k,atoi(e)); // never better than this
#endif
        }
        lists[species][k].push_back(f);
    }
    void upload() {
        packed.clear();
        for(size_t i=0;i<lists.size();++i) {
            auto& l=lists[i];
            Range& r=ranges[i];
            r.first=int(packed.size());
            r.all=0;
            for(int k=0;k<=hidden;++k) r.all+=r.count[k]=int(l[k].size());
            for(auto& k:l) packed.insert(packed.end(),k.begin(),k.end());
        }
        glBindBuffer(GL_ARRAY_BUFFER,inst);
        room=std::max(room,packed.size());
        glBufferData(GL_ARRAY_BUFFER,room*sizeof(FishInstance),nullptr,GL_STREAM_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER,0,packed.size()*sizeof(FishInstance),packed.data());
    }
private:
    void some(const FishBuilder::Parts& mesh,int first,int count,bool cull) {
        if(count<=0) return;
        for(int k=0;k<5;++k)
            glVertexAttribPointer(4+k,4,GL_FLOAT,GL_FALSE,sizeof(FishInstance),
                reinterpret_cast<void*>(first*sizeof(FishInstance)+k*16));
        if(cull) glEnable(GL_CULL_FACE);
        mesh.body.draw(count);
        glDisable(GL_CULL_FACE);
        if(mesh.fins.count) mesh.fins.draw(count);
    }
public:
    // The shadow pass draws every fish, coarsely. So does everyone=true, for
    // reflections, which show fish the camera doesn't.
    void draw(bool shadowPass,bool everyone=false) {
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,inst);
        for(size_t i=0;i<specs.size();++i) {
            const Range& r=ranges[i];
            if(!r.all) continue;
            use(int(i),shadowPass);
            // Nothing in a scan is see-through, so what lies behind it can be skipped.
            const bool soft=!shadowPass && !scanned(int(i));
            if(soft) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
            auto fromAfar=[&] {if(scanned(int(i))) glBindTexture(GL_TEXTURE_2D,sides[i]);};
            if(everyone && !shadowPass) fromAfar();
            if(everyone) some(simple[i],r.first,r.all,!shadowPass);
            else if(shadowPass) {
                const int close=r.count[0]+r.count[1];
                some(simple[i],r.first,close,false);
                some(tiny[i],r.first+close,r.all-close,false);
            } else {
                const std::vector<FishBuilder::Parts>* from[hidden]={&parts,&near,&simple,&tiny};
                for(int k=0,at=r.first;k<hidden;at+=r.count[k++]) {
                    if(k==2) fromAfar();
                    some((*from[k])[i],at,r.count[k],true);
                }
            }
            if(soft) glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        }
        glBindVertexArray(0);
    }
};

// How a species moves.
struct Gait {
    float stride=.65f;  // body lengths covered by one beat of the tail
    float coast=0;      // 0 beats steadily, 1 swims in bursts and glides between them
    float idle=.4f;     // tail beats per second when hanging still
    float row=1;        // how much it rows with its pectorals when slow
    float fold=.5f;     // how far the dorsal fin folds at speed
    float furl=0;       // how far it stays folded at any speed
    float lean=.35f;    // how much it banks into a turn
    float supple=1;     // how much the body bends in a turn
    float fly=0;        // body lengths a second it reaches by flying with its pectorals, tail still
};

// Kinematics shared by all scenes. A swimmer is steered by turning its
// velocity at a limited rate, which gives natural arcs. The turn itself builds
// up and dies away, and the tail, fins and body follow from what the fish is
// doing: beating, gliding, braking, rowing in place.
struct Swimmer {
    V p{},v{1,0,0};
    V fwd{1,0,0},up{0,1,0};
    float size=.3f,phase=0,amp=.6f,turn=0,seed=0,finPhase=0,glow=0;
    float cruise=.3f,maxTurn=1.4f,maxPitch=.5f,accel=.6f;
    float beatScale=1;
    int species=0;
    V goal{};
    double goalTime=-1;
    Gait gait;
    float girth=.13f;            // half its thickness, in body lengths
    V spin{};                    // angular velocity
    float trail=0,spread=0,fold=0,scull=0,brake=0,push=0;
    float list=0;                // leans over to one side as it swims, as some sharks do
    bool gliding=false;
    float fear=0,calm=0;         // alarm, and a pause before it can be alarmed again
    float bolt=-1,side=1;        // seconds into an escape, and which way it curls
    V way{1,0,0};                // World::guide: the detour it has chosen
    float detour=0,look=0;
    void steer(V desired,float dt) {
        float want=length(desired);
        float speed=length(v);
        V cur=speed>1e-5f?v*(1/speed):fwd;
        V wish{};
        // An escape starts with the body curled into a C, which swings the head
        // round at ten times the usual rate before the tail drives it away.
        const bool curling=bolt>=0 && bolt<curlTime();
        const float quick=curling?std::max(11.f,maxTurn*3.5f):maxTurn*(1+2.5f*fear);
        if(want>1e-5f) {
            V d=desired*(1/want);
            float angle=acosf(std::clamp(dot(cur,d),-1.f,1.f));
            V axis=cross(cur,d);
            if(length(axis)<1e-4f) axis=up;
            if(angle>1e-4f) wish=unit(axis)*std::min(angle*(curling?13.f:4.5f),quick);
            if(bolt==0) side=fabsf(axis.y)>.05f?-std::copysign(1.f,axis.y):seed>.5f?1.f:-1.f;
        }
        spin=mix(spin,wish,1-expf(-dt*(5+2.2f*quick)));
        float rate=length(spin);
        if(rate>1e-5f) cur=rotate(cur,spin*(1/rate),rate*dt);
        float lim=sinf(maxPitch);
        if(fabsf(cur.y)>lim) {
            float h=sqrtf(cur.x*cur.x+cur.z*cur.z);
            float k=sqrtf(1-lim*lim)/std::max(h,1e-4f);
            cur={cur.x*k,std::copysign(lim,cur.y),cur.z*k};
        }
        const float was=speed, surge=curling?accel*.5f:accel*(1+7*fear);
        // Beat until a little too fast, then hold still and glide on.
        if(gait.coast>0 && want>size*.35f && fear<.2f) {
            if(gliding) gliding=speed>want*(1-.32f*gait.coast) && rate<maxTurn*.6f;
            else gliding=speed>want*(1+.16f*gait.coast);
        } else gliding=false;
        if(gliding) speed-=speed*speed*.22f/size*dt;
        else {
            float aim=want*(1+(gait.coast>0?.24f*gait.coast:0.f));
            speed+=std::clamp(aim-speed,-surge*dt*1.5f,surge*dt);
        }
        speed=std::max(speed,.01f);
        float slow=!gliding && want<speed*.8f?sat((1-want/speed)*1.6f)*sat(speed/size*1.5f):0;
        brake+=(slow-brake)*(1-expf(-dt*6));
        push+=((speed-was)/(dt*size)-push)*(1-expf(-dt*8));
        v=cur*speed;
        fear=std::max(0.f,fear-dt*.8f);
        if(fear>.5f) calm=-1;             // busy fleeing
        else if(calm<0 && fear<.1f) calm=2.5f; // then hard to startle for a while
        else if(calm>0) calm=std::max(0.f,calm-dt);
    }
    void startle(float how) {
        if(calm>0) return;
        if(how>.45f && fear<.2f) bolt=0;
        fear=std::max(fear,how);
    }
    // Large fish take longer to curl. Slower than life, where it lasts a few
    // hundredths of a second: too short for the eye and for some screens.
    float curlTime() const {return .07f+.09f*std::min(size,1.2f);}
    void move(float dt) {p=p+v*dt;}
    // Update the body frame and swimming rhythm from the velocity history.
    void animate(float dt) {
        float speed=length(v);
        V f=speed>1e-4f?v*(1/speed):fwd;
        V prev=fwd;
        fwd=unit(mix(fwd,f,1-expf(-dt*14)));
        V right=cross(fwd,{0,1,0});
        float rl=length(right);
        right=rl>1e-4f?right*(1/rl):cross(fwd,up);
        float yaw=-dot(cross(prev,fwd),{0,1,0})/std::max(dt,1e-4f);
        float rate=speed/size;
        // Slow fish pivot on their fins; the body only curls so far.
        float curl=std::clamp(yaw/std::max(speed,size*.45f)*size*gait.supple,-1.9f,1.9f);
        turn+=(curl-turn)*(1-expf(-dt*9));
        trail+=(turn-trail)*(1-expf(-dt/std::clamp(.45f/std::max(rate,.05f),.10f,.55f)));
        if(bolt>=0) {
            // Head and tail meet on one side, then the tail sweeps back across.
            const float c=curlTime();
            const bool first=bolt<c;
            const float k=1-expf(-dt*3.6f/c), bend=std::min(1.f,.45f+.8f*fear)*side;
            turn+=((first?2.4f:-.5f)*bend-turn)*k;
            trail+=((first?3.1f:-2.1f)*bend-trail)*k;
            bolt+=dt;
            if(bolt>2.1f*c) bolt=-1;
        }
        float bank=std::clamp(-yaw*gait.lean,-.7f,.7f)+list;
        V level=unit(cross(right,fwd));
        V target=rotate(level,fwd,bank);
        up=unit(mix(up,target,1-expf(-dt*5)));
        up=unit(up-fwd*dot(up,fwd));
        // Tail beats follow the speed, one stride of water per beat.
        const float still=1-step01(.12f,.65f,rate), drive=sat(push*.6f);
        // The beat sets the speed; how far the tail swings hardly changes.
        float hz=std::min(7.f,std::max(gait.idle,rate/gait.stride)*beatScale*(1+.25f*drive));
        float effort=gliding?.06f:.14f+.66f*step01(.04f,.55f,rate)+.15f*step01(1,4,rate)+.3f*drive;
        // Wrasses and their like keep the tail for hurrying.
        const float wing=gait.fly>0?1-step01(gait.fly*.8f,gait.fly*1.25f,rate)*(1-.4f*brake):0;
        effort*=1-.85f*wing*(1-sat(fear*2));
        effort=std::min(1.25f,effort*(1-.6f*brake)+.16f*fabsf(turn));
        amp+=(effort-amp)*(1-expf(-dt*(gliding?4.5f:6.f)));
        phase=fmodf(phase+dt*tau*hz*(gliding?.35f:1.f),tau*64);
        spread+=(std::min(1.f,brake+.45f*still+.25f*sat(fabsf(yaw)-.5f))-spread)*(1-expf(-dt*7));
        float stroke=gait.row*(still*(1-.6f*brake)+.12f);
        if(gait.fly>0) stroke=-std::max(.05f,wing*(.55f+.45f*sat(rate/gait.fly))*(gliding?.35f:1.f));
        scull+=(stroke-scull)*(1-expf(-dt*4));
        fold+=(std::max(gait.furl,gait.fold*step01(.5f,2.4f,rate)*(1-brake)*(1-.5f*sat(fabsf(turn))))-fold)*(1-expf(-dt*4));
        const float flap=gait.fly>0?1.4f+1.1f*std::min(rate,3.f):1.1f+.9f*still;
        finPhase=fmodf(finPhase+dt*tau*flap/(1+size*.8f),tau*64);
    }
    // The fish as drawn, carried on by the time since the last step.
    FishInstance instance(float ahead=0) const {
        V q=p+v*ahead;
        return {q.x,q.y,q.z,size,fwd.x,fwd.y,fwd.z,phase,up.x,up.y,up.z,amp,turn,seed,finPhase,glow,
                trail,spread,fold,scull};
    }
};

#include "navigate.hpp"
