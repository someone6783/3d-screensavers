#pragma once
#include "clearance.hpp"
#include "swim.hpp"
#include "submarine.hpp"

// Metres, eye at the origin, +Y down and +Z forward. The school swims at
// 30 Hz. Animation and camera sampling are independent of the display cap.
struct Stock {
    int number;
    float length,cruise,level,pause;
};
#ifdef FISH_TANK
#include "../tank/routes.hpp"
#else
static constexpr Stock stock[]={
    {4,.250f,.67f, .116f,.60f}, // clownfish
    {2,.430f,.62f,-.100f,.14f}, // blue tangs
    {4,.324f,.75f, .012f,.24f}, // yellow tangs
    {2,.369f,.47f,-.136f,.51f}, // butterflyfish
    {2,.460f,.41f, .057f,.43f}, // emperors
    {22,.176f,1.41f,-.180f,.12f}, // anthias
    {46,.132f,2.45f,-.077f,.03f}  // distant shoal
};
#endif
struct Pose {
    V position; float size;
    V back; float beat;
    float power,bank,bend,kind;
    float lag,fin,brake,pad;
};
struct Swarm {
    static constexpr float step=1.f/30;
#ifdef FISH_TANK
    static constexpr float focal=4.4f,front=3.72f,rear=5.18f,ceiling=-.428f,base=.36f;
    static constexpr float spacing=.029f,cell=.39f;
#else
    static constexpr float focal=1.74f,front=1.57f,rear=4.21f,ceiling=-.60f,base=.53f;
    static constexpr float spacing=.051f,cell=.58f;
#endif
    struct Fish {
        V p{},forward{},goal{};
        V anchor{},escape{};
        float waiting=0;
        int kind=0;
        unsigned seed=0;
        float size=0,home=0,cruise=0,speed=0,yaw=0,pitch=0,turn=0;
        float beat=0,power=0,bank=0,bend=0,lag=0,fin=0,brake=0;
        float next=0,pause=0,coast=0,alarm=0,reflex=0;
        float random() {return noise(++seed);}
        float radius() const {
#ifdef FISH_TANK
            if(kind==0) return size*.72f;
#endif
            return size*.615f;
        }
        float height() const {
#ifdef FISH_TANK
            constexpr float h[]={.79f,.55f,.41f,.45f,.62f,.36f};
            return h[kind]*size;
#else
            return .39f*size;
#endif
        }
    };
    std::vector<Fish> fish,previous;
    std::vector<Pose> poses;
    std::vector<Swim::Spine> bones;
    static Swim::Spine spine(const Pose& f) {
#ifdef FISH_TANK
        constexpr float flex[]={.88f,.87f,1.f,1.055f,.91f,1.05f};
#else
        constexpr float flex[]={1.f,.93f,.91f,.90f,.88f,1.05f,1.045f};
#endif
        float give=flex[int(f.kind)];
        // Shoaling fish change heading in short bends. The paired fins
        // steer the slower fish while they are braking.
        float bend=f.kind>=5?.16f+.37f*ease((f.power-.32f)*1.5f):1-.36f*f.brake;
        return Swim::curve(14,.0025f,0,0,1,f.beat,f.power,f.fin,give,[&](float t){
            float delay=ease((t-.24f)*1.48f);
            float curl=f.bend+(f.lag-f.bend)*delay;
            // The tail catches up with a flick when the head changes course.
            return (.435f-t)*2.26f*curl*give*bend+.62f*t*t*t*(f.lag-f.bend);
        });
    }
    std::vector<V> sites;
    Clearance habitat;
    std::vector<int> heads,links;
    int columns=0,first[8]={};
    float aspect,width,span,slope,sideScale,pan;
    double simulated=0;
    explicit Swarm(float a):aspect(a),width(a/3.5556f),span(a*.5f*rear/focal),
        slope(.5f*a/focal),sideScale(1/sqrtf(1+slope*slope)),pan(std::min(1.f,a*.78f)) {}

    // The sides follow the frustum, including room for the lens drift and
    // the swept tail. Test the bed, glass and surface independently so a
    // corner can supply more than one steering cue.
    Clearance::Sample sides(const Fish& f,V p) const {
        float sign=std::copysign(1.f,p.x);
#ifdef FISH_TANK
        float inset=.026f+.031f*pan;
#else
        float inset=.097f*pan+.064f*slope;
#endif
        return {(p.z*slope-inset-fabsf(p.x))*sideScale-f.radius(),V{-sign,0,slope}*sideScale};
    }
    static Clearance::Sample ends(const Fish& f,V p) {
        bool far=f.kind==6;
        float nearZ=far?4.54f:front,farZ=far?6.39f:rear;
        if(p.z<(nearZ+farZ)*.5f) return {p.z-nearZ-f.radius(),{0,0,1}};
        return {farZ-p.z-f.radius(),{0,0,-1}};
    }
    static Clearance::Sample levels(const Fish& f,V p) {
        float top=std::max(ceiling,-p.z*.426f/focal)+f.height();
        float bottom=std::min(base,p.z*.422f/focal)-f.height();
        if(p.y<(top+bottom)*.5f) return {p.y-top,{0,1,0}};
        return {bottom-p.y,{0,-1,0}};
    }
    Clearance::Sample ground(const Fish& f,V p) const {
        auto q=habitat.at(p);
        q.gap-=f.radius();
        return q;
    }
    static Clearance::Sample hull(V p,const Voyage& boat) {
        V d=p-boat.axes[0],axis=boat.axes[1];
        float scale=length(axis);
        d=d-axis*std::clamp(dot(d,axis)/(scale*scale),-.21f,.135f);
        return {length(d)-.207f*scale,unit(d)};
    }
    float clearance(const Fish& f,V p) const {
        return std::min({ground(f,p).gap,sides(f,p).gap,ends(f,p).gap,levels(f,p).gap});
    }
    // Visit a coral head or plant, approach from varying sides, then make
    // another crossing. The distant shoal follows the outer shelf line.
    void destination(Fish& f) const {
        float best=-1.e6f;
        float level=stock[f.kind].level;
        for(int i=0;i<12;++i) {
            V site=sites[int(f.random()*sites.size())];
            V q=site+ring(f.random()*tau)*((1.2f+f.random()*2)*f.size+.12f);
            if(f.kind==6) {
                q.z=4.94f+f.random()*1.18f;
                q.x*=1.65f;
            }
            q.z=std::clamp(q.z,(f.kind==6?4.54f:front)+f.radius()+.04f,
                               (f.kind==6?6.39f:rear)-f.radius()-.04f);
            q.y=level*.65f+site.y*.23f+(f.random()-.68f)*.36f;
            float room=q.z*slope-f.radius()/sideScale-.10f*pan;
            q.x=std::clamp(q.x,-std::max(0.f,room),std::max(0.f,room));
            q.y=std::clamp(q.y,ceiling+f.height()+.04f,base-f.height()-.04f);
            float gap=clearance(f,q);
            float score=std::min(gap,.065f)*6.f-.69f*fabsf(q.x-f.home)
                        +.52f*std::min(length(q-f.p),1.4f)+f.random()*.55f;
            if(score>best) {best=score; f.goal=q;}
        }
        f.next=5+f.random()*8;
    }
    template<class Habitat> void populate(const Habitat& mesh) {
        sites=mesh.sites;
        // Include the water beyond the reef where the distant shoal swims.
        float deep=stock[6].number?6.45f:rear+.54f;
        float extent=std::max(span+.48f,stock[6].number?deep*slope:0.f);
        habitat.build(mesh,{-extent,ceiling-.13f,front-.36f},{extent,.76f,deep},spacing);
        float density=std::clamp(powf(aspect/2.15f,.69f),.36f,2.45f);
        float sizeScale=std::clamp(.40f+.28f*sqrtf(aspect),.46f,1.f);
        for(int k=0;k<7;++k) {
            first[k]=int(fish.size());
            const Stock& s=stock[k];
            int n=int(std::round(s.number*density));
            for(int j=0;j<n;++j) {
                Fish f;
                f.seed=(k*10393+j*679+557)*101u;
                f.kind=k;
                float adult=s.length*sizeScale;
#ifdef FISH_TANK
                // Leave turning room between wood and glass in portrait.
                adult=std::min(adult,std::max(.058f,.20f*aspect));
#endif
                f.size=adult*(.86f+f.random()*.26f);
                f.cruise=s.cruise*f.size*(.88f+.25f*f.random());
                f.speed=f.cruise;
                int groups=k<5?n:1+(n-1)/(k==5?10:22);
                float lane=(j%groups+noise(4751+k*57+j%groups)*.66f+.17f)/groups*2-1;
                f.home=lane*(k==6?5.45f:(front+rear)*.50f)*slope*.89f;
                f.yaw=((j%groups+k)%2?pi:0)+(f.random()-.5f)*.79f;
                f.forward=ring(f.yaw);
                f.beat=tau*f.random(); f.fin=tau*f.random(); f.power=.75f;
                f.coast=2.7f*f.random();
                float best=-1.e6f;
                for(int trial=0;trial<90;++trial) {
                    float z=k==6?4.86f+1.19f*f.random():front+(rear-front)*(.16f+.64f*f.random());
                    V p={f.home+(f.random()-.5f)*std::min(span,1.44f),
                         s.level+(f.random()-.5f)*.41f,z};
                    float d=clearance(f,p);
                    float score=std::min(d,.055f)*8;
                    if(d>0) for(const auto &b:fish) {
                        float sep=length(b.p-p)/(.5f*(f.size+b.size));
                        score-=std::max(0.f,1.05f-sep);
                        if(k<5 && b.kind<5) {
                            V dif=p*(focal/p.z)-b.p*(focal/b.p.z);
                            score-=std::max(0.f,.83f-length(dif)/(f.size*focal/p.z));
                        }
                    }
                    if(d>=.006f) score+=2.f;
                    if(score>best) {best=score; f.p=p;}
                    if(score>2.43f) break;
                }
                destination(f);
                fish.push_back(f);
            }
        }
        first[7]=int(fish.size());
        previous=fish;
        poses.resize(fish.size());
        bones.resize(fish.size());
        links.resize(fish.size());
        columns=int(2*6.5f*slope/cell)+6;
        heads.resize(columns*(int(6.5f/cell)+4));
    }
    int bucket(V p) const {
        return (int(p.z/cell)+1)*columns+columns/2+int(floorf(p.x/cell));
    }

    // Use a snapshot so the wave of an alarm travels through the shoal at
    // the same speed whichever end is encountered first in the draw order.
    V neighbours(Fish& f) const {
        int b=bucket(f.p);
        struct Neighbour {float dist; const Fish* fish;};
        Neighbour close[6]{};
        int count=0;
        V avoid{};
        float alarm=0;
        for(int z=-1;z<=1;++z) for(int x=-1;x<=1;++x)
        for(int j=heads[b+z*columns+x];j>=0;j=links[j]) {
            const Fish& g=previous[j];
            V delta=g.p-f.p;
            float d2=dot(delta,delta);
            if(d2<1.e-9f || d2>cell*cell) continue;
            float d=sqrtf(d2),len=.5f*(f.size+g.size),ahead=dot(delta,f.forward)/d;
            float near=ease(1.32f-d/len+.22f*ahead);
            avoid=avoid-delta*(near*2.4f/d);
            if(f.kind<5 || ahead<-.72f) continue;
            if(g.kind!=f.kind) {
                if(g.size>1.6f*f.size && d<1.14f*len && dot(g.forward,delta)<0) alarm=1;
                continue;
            }
            int n=count;
            while(n>0 && close[n-1].dist>d) {
                if(n<6) close[n]=close[n-1];
                --n;
            }
            if(n<6) {close[n]={d,&g};count=std::min(6,count+1);}
        }
        if(count) {
            V align{},centre{};
            for(int i=0;i<count;++i) {
                const Fish& g=*close[i].fish;
                align=align+g.forward;
                centre=centre+g.p;
                if(g.alarm>.55f && g.alarm<.89f) alarm=std::max(alarm,.98f);
            }
            avoid=avoid+align*(1.24f/count)+(centre*(1.f/count)-f.p)*(1.8f/cell);
        }
        if(f.reflex<=0 && alarm>0) {f.alarm=alarm;f.reflex=4+f.random()*3;}
        return avoid;
    }

    void advance(const Voyage& schedule) {
        previous=fish;
        std::fill(heads.begin(),heads.end(),-1);
        for(int i=0;i<first[7];++i) {
            int b=bucket(fish[i].p);
            links[i]=heads[b]; heads[b]=i;
        }
        Voyage boat=schedule,later=schedule;
        // A manual call can arrive between two already interpolated ticks.
        // Start reacting on the first whole tick after the call.
        if(simulated<schedule.start) boat.visible=false;
        else boat.move(simulated+step,aspect);
        later.move(simulated+step+2.8,aspect);
        V path=boat.visible && later.visible?later.axes[0]-boat.axes[0]:V{};
        for(Fish& f:fish) {
            const Stock& s=stock[f.kind];
            f.next-=step; f.pause-=step; f.reflex-=step;
            f.alarm=std::max(0.f,f.alarm-1.31f*step);
            if(length(f.goal-f.p)<1.13f*f.size || f.next<0) {
                if(f.next>0 && f.random()<s.pause) f.pause=.7f+f.random()*2.7f;
                destination(f);
            }
            V desired=neighbours(f)+unit(f.goal-f.p)*(f.kind>=5?.48f:1.f)+f.forward*.49f;
            desired.y+=(s.level-f.p.y)*1.3f;
            desired.x+=std::clamp(f.home-f.p.x,-.7f,.7f)*.35f;
            float look=.46f*f.size+.84f*f.speed;
            V probe=f.p+f.forward*look;
            float easeOff=0;
            auto steer=[&](Clearance::Sample now,Clearance::Sample ahead) {
                float margin=.024f+.34f*f.size;
                if(now.gap>margin && ahead.gap>margin) return;
                // At a head-on approach there are two possible tangents.
                // Continue the established turn until the nose is clear.
                V n=ahead.gap<now.gap && dot(ahead.normal,f.forward)<0?ahead.normal:now.normal;
                float threat=ease(1-ahead.gap/margin);
                float contact=ease(1-now.gap/margin);
                float into=std::max(0.f,-dot(n,f.forward));
                V tangent={-n.z,0,n.x};
                float side=dot(tangent,f.forward)-f.turn*.22f;
                float sign=std::copysign(1.f,fabsf(side)>.025f?side:dot(tangent,desired));
                desired=desired+now.normal*(3.7f*contact)+n*(1.8f*threat)+tangent*(1.9f*sign*into*threat);
                easeOff=std::max(easeOff,into*(.42f*threat+.53f*contact));
            };
            steer(sides(f,f.p),sides(f,probe));
            steer(ends(f,f.p),ends(f,probe));
            steer(levels(f,f.p),levels(f,probe));
            auto here=ground(f,f.p);
            if(here.gap<look+.45f*f.size+.06f) steer(here,ground(f,probe));
            // In a narrow fork the nearest branch can change sides every
            // step. If we stay boxed in, pick one clear way out and hold it
            // long enough to turn round, even if the goal lies beyond the fork.
            if(f.waiting>=0) {
                if(here.gap>.025f || length(f.p-f.anchor)>.35f*f.size) {
                    f.anchor=f.p;
                    f.waiting=0;
                } else if((f.waiting+=step)>5.f) {
                    float best=-1.e6f;
                    for(int i=0;i<12;++i) for(float y:{-.34f,0.f,.34f}) {
                        V d=unit(ring(i*tau/12)+V{0,y,0});
                        float near=clearance(f,f.p+d*(.32f*f.size));
                        float far=clearance(f,f.p+d*(.78f*f.size));
                        float score=std::min(near*2,far)+.01f*dot(d,f.forward);
                        if(score>best) {best=score; f.escape=d;}
                    }
                    f.waiting=-4;
                    f.pause=0;
                }
            }
            if(f.waiting<0) {
                f.waiting+=step;
                desired=f.escape;
                easeOff*=.5f;
            }
            float flight=0;
            if(boat.visible) {
                Voyage predicted=boat;
                float u=sat(dot(f.p-boat.axes[0],path)/std::max(dot(path,path),.0001f));
                predicted.axes[0]=boat.axes[0]+path*u;
                auto hazard=hull(f.p,predicted);
                flight=ease(1-(hazard.gap-f.radius())/(.26f+f.size));
                V away=hazard.normal;
                if(f.p.y<-.16f) away.y=std::max(.43f,away.y);
                desired=desired+away*(flight*6);
                if(flight>.44f && f.reflex<=0) {f.alarm=1; f.reflex=4;}
            }
            // A finite yaw rate and angular acceleration keep a feeding
            // fish from flipping when its target passes behind its head.
            V side={-sinf(f.yaw),0,cosf(f.yaw)};
            float yaw=atan2f(dot(side,desired),side.z*desired.x-side.x*desired.z);
            if(fabsf(yaw)>2.37f && fabsf(f.turn)>.15f) yaw=std::copysign(fabsf(yaw),f.turn);
            float turnLimit=(f.kind>=5?2.53f:1.37f)+f.alarm*.78f;
            f.turn+=.21f*(std::clamp(yaw*2.23f,-turnLimit,turnLimit)-f.turn);
            f.yaw+=step*f.turn;
            float pitch=std::clamp(desired.y/std::max(.54f,length(desired)),-.34f,.34f);
            f.pitch+=std::clamp(.16f*(pitch-f.pitch),-.035f,.035f);
            f.forward=ring(f.yaw)*sqrtf(1-f.pitch*f.pitch)+V{0,f.pitch,0};

            // Each burst is followed by a low-drag glide. Distance through
            // the water sets stroke frequency, effort sets wave amplitude.
            f.coast-=step;
            if(f.coast<0) f.coast=(1.92f+f.random()*2.49f)/(f.kind>=5?1.54f:1.f);
            bool glide=f.coast<(f.kind>=5?.64f:1.28f);
            float drive=f.pause>0?.057f:glide?.48f:1.22f;
            drive=std::max(drive,2.32f*std::max(f.alarm,flight));
            float target=f.cruise*drive*(1-easeOff);
            f.speed+=(target-f.speed)*step*(target>f.speed?2.9f:easeOff>.24f?5.f:1.37f);
            V next=f.p+f.forward*(f.speed*step);
            // Remove only the inward component of the last few millimetres
            // of travel. A glancing approach can still slide along a wall.
            auto slide=[&](Clearance::Sample q) {
                if(q.gap<.004f) next=next+q.normal*(.004f-q.gap);
            };
            slide(ends(f,next)); slide(sides(f,next)); slide(levels(f,next));
            if(here.gap<.04f) slide(ground(f,next));
            // Two nearby barriers can give conflicting normals. A step
            // into a cul-de-sac must slow to a stop, never snap across it.
            if((here.gap<.04f || sides(f,next).gap<.02f) && clearance(f,next)<.001f)
                next=f.p;
            if(boat.visible && flight>.1f) {
                for(int n=0;n<5;++n) {
                    auto q=hull(next,boat);
                    q.gap-=f.radius();
                    if(q.gap>.003f) break;
                    slide(q);
                    slide(ends(f,next)); slide(sides(f,next)); slide(levels(f,next));
                    slide(ground(f,next));
                }
            }
            f.p=next;
            float rate=f.speed/f.size;
#ifdef FISH_TANK
            bool paddle=f.kind<=1 || f.kind==4;
#else
            bool paddle=f.kind>=1 && f.kind<=4;
#endif
            auto gait=f.kind>=5?Swim::Dart:paddle?Swim::Paddle:Swim::Cruise;
            Swim::stroke(step,rate,f.cruise/f.size,drive,gait,f.fin,f.power,f.beat);
            f.brake+=.16f*(sat(.47f*(1-drive)+easeOff+(.73f-rate)*.35f)-f.brake);
            // While holding station, alternate a pull with a slower fan.
            float scull=1+.22f*sinf(.6875f*f.fin+.125f*f.beat);
            f.fin+=step*(3.9f+f.brake*3.3f)*scull;
            f.bank+=.15f*(std::clamp(-f.turn*.21f,-.37f,.37f)-f.bank);
            f.bend+=.37f*(std::clamp(f.turn/(.85f+rate),-.83f,.83f)-f.bend);
            f.lag+=.12f*(f.bend-f.lag);
        }
        // Wrap both endpoints together, even during a long catch-up.
        for(int i=0;i<first[7];++i) {
            auto& a=previous[i];auto& b=fish[i];
            if(b.beat>64*tau) {a.beat-=64*tau;b.beat-=64*tau;}
            if(b.fin>64*tau) {a.fin-=64*tau;b.fin-=64*tau;}
        }
        simulated+=step;
    }
    void update(double t,const Voyage& schedule) {
        if(t-simulated>300.) simulated=t-step;
        while(simulated<t) advance(schedule);
        float u=sat(1-float(simulated-t)/step);
        for(int i=0;i<first[7];++i) {
            auto& a=previous[i];auto& b=fish[i];
            auto lerp=[u](float x,float y){return x+u*(y-x);};
            poses[i]={mix(a.p,b.p,u),b.size,unit(mix(a.forward,b.forward,u))*(-1),
                      lerp(a.beat,b.beat),lerp(a.power,b.power),lerp(a.bank,b.bank),
                      lerp(a.bend,b.bend),float(b.kind),lerp(a.lag,b.lag),
                      lerp(a.fin,b.fin),lerp(a.brake,b.brake),0};
            bones[i]=spine(poses[i]);
        }
    }
};
