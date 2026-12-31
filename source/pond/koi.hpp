#pragma once
#include "../3d/swim.hpp"

// Local x runs from snout (0) to tail (1), y is across the back, and
// positive z goes down into the pond. Build a separate mesh for each pattern.
struct Scales {
    V point, normal;
    float u,v,part,flex;
    static void layout() {
        attrib(0,3,sizeof(Scales),offsetof(Scales,point));
        attrib(1,3,sizeof(Scales),offsetof(Scales,normal));
        attrib(2,4,sizeof(Scales),offsetof(Scales,u));
    }
};
struct CarpMesh:Mesh<Scales> {
    enum Part {Body, Pectoral, Caudal, Dorsal, Eye, Barbel, Pelvic};
    Batch create(int id) {
        int start=indices.size();
        // Registration points in the dorsal texture atlas.
        constexpr float noses[]={21,786,20,785,19,786};
        constexpr float ends[]={755,1525,756,1525,757,1526};
        constexpr float mid[]={196,195,511,514,837,836};
        float x0=noses[id],span=ends[id]-x0,cy=mid[id];
        auto add=[&](V p,V n,int part,float flex=0.f) {
            float u=x0+span*p.x,v=cy+p.y*span+7.f*(1-ease(p.x*4.15f));
            if(part==Body) {
                u=std::max(u,x0+5);
                v-=p.y*span*.033f;
            }
            vertices.push_back({p,unit(n),u/1536,v/1024,float(part),flex});
        };
        // The belly is rounder than the back. Narrow the caudal peduncle
        // sharply, retaining enough height for the forked tail.
        constexpr float widths[]={.006,.041,.061,.075,.085,.092,.097,.100,.101,.100,
                                  .097,.093,.087,.081,.073,.064,.055,.045,.037,.030,.026,.004};
        bool dense=quality==Ultra;
        int slices=dense?84:63,sides=dense?40:28;
        auto profile=[&](int i) {
            float f=std::clamp(i/(dense?4.f:3.f),0.f,21.f);
            int k=std::min(int(f),20);
            float a=widths[std::max(0,k-1)],b=widths[k],c=widths[k+1],d=widths[std::min(21,k+2)];
            float t=f-k;
            return b+.5f*t*((c-a)+t*((2*a-5*b+4*c-d)+t*(3*(b-c)+d-a)));
        };
        for(int i=0;i<=slices;++i) {
            float x=.833f*i/slices,r=profile(i);
            float slope=(profile(i+1)-profile(i-1))*slices/1.666f;
            float h=r*1.18f+.006f*sinf(x*3.73f);
            for(int j=0;j<=sides;++j) {
                cell(i,j,slices,sides);
                float a=tau*j/sides;
                float c=cosf(a),s=sinf(a);
                V p={x,r*s,-h*c};
                V n={-slope,s,-c*.85f};
                if(i==0 || i==slices) {
                    p.y=0;p.z=0;n={i==0?-1.f:1.f,0,0};
                }
                // The blue net pattern already carries its own bright scale rims.
                add(p,n,Body,dense && id==5?.5f:0.f);
            }
        }
        for(float side:{-1.f,1.f}) {
            // Paired fins rotate about the gill joint. Sample each ray out
            // toward its free end and give it a little camber.
            int paddles=dense?21:15,rays=dense?16:12;
            for(int i=0;i<=paddles;++i)for(int j=0;j<=rays;++j) {
                cell(i,j,paddles,rays);
                float u=float(i)/paddles,t=float(j)/rays;
                float x=.195f+.127f*u+.024f*t;
                float y=(.079f+.140f*t)*side;
                add({x,y,.004f+.025f*sinf(pi*t)-.008f*u},{.09f,.12f*side,-1},Pectoral,t);
            }
            int pelvic=dense?18:14,tips=dense?10:8;
            for(int i=0;i<=pelvic;++i)for(int j=0;j<=tips;++j) {
                cell(i,j,pelvic,tips);
                float u=float(i)/pelvic,t=float(j)/tips;
                float x=.5f+.029f*u+(.076f-.047f*cosf(pi*u)+.019f*sinf(pi*u))*t;
                float y=.046f+(.025f+.017f*cosf(pi*u)+.037f*sinf(pi*u))*t;
                add({x,y*side,.029f+.014f*t},
                    {0,.41f*side,-1},Pelvic,t);
                vertices.back().u=u; // angular coordinate for fine fin rays
            }
            // Eye domes sit just above the widest point on the cheek.
            int lats=dense?12:7,longs=dense?24:12;
            for(int i=0;i<=lats;++i)for(int j=0;j<=longs;++j) {
                cell(i,j,lats,longs);
                float a=i*pi/lats,b=j*tau/longs;
                V n={cosf(a),sinf(a)*cosf(b),sinf(a)*sinf(b)};
                V p=V{.087f,.059f*side,-.025f}+V{n.x*.011f,n.y*.0095f,n.z*.012f};
                add(p,n,Eye);
                if(dense) {
                    vertices.back().u=n.x;
                    vertices.back().v=.74f*n.z+.673f*n.y*side;
                }
            }
            int links=dense?14:7,around=dense?8:4;
            for(int i=0;i<=links;++i)for(int j=0;j<=around;++j) {
                cell(i,j,links,around);
                float t=float(i)/links, a=tau*j/around;
                V n={cosf(a),0,sinf(a)};
                V p=V{.027f-.019f*t+.026f*t*t,(.022f+.045f*t)*side,.002f} + n*(.0021f*(1-.86f*t));
                add(p,n,Barbel,t);
            }
        }
        int tail=dense?26:17,fan=dense?24:16;
        for(int i=0;i<=tail;++i) for(int j=0;j<=fan;++j) {
            cell(i,j,tail,fan);
            float t=float(i)/tail,y=2.f*j/fan-1;
            add({.767f+.233f*t,.099f*y,.011f*t*(1-y*y)},{0,y*.18f,-1},Caudal,t);
        }
        int ridge=dense?34:24,crest=dense?8:4;
        for(int i=0;i<=ridge;++i) for(int j=0;j<=crest;++j) {
            cell(i,j,ridge,crest);
            float t=float(i)/ridge,x=.38f+.35f*t,y=2.f*j/crest-1;
            float h=profile(int(x*slices/.833f))*1.18f;
            add({x,.009f*y,-h-.038f*sinf(pi*t)*(1-y*y)},{.06f,y*.9f,-.27f},Dorsal,t);
        }
        return {start,int(indices.size())-start};
    }
};

struct Carp {
    V p{},goal{}; // steering point at the shoulders
    float heading=0,size=0,home=0,depth=0;
    int pattern=0;
    float speed=.083f,rate=0,phase=0,effort=.8f,fin=0,brake=0;
    float beat=0,power=.8f,turning=0;
    float visit=0,glide=0,pause=0,rise=0,tilt=0;
    unsigned seed=0;
    std::array<float,5> trail{};
    float random() {return noise(++seed);}
    V direction() const {return {cosf(heading),sinf(heading),0};}
};

struct Pond {
    static constexpr float step=1.f/30;
    float aspect,bank;
    int count;
    std::vector<Carp> fish,last,display;
    std::vector<V> pads;
    double simulated=0,nextFeed=1.3;
    unsigned event=0;
    int resting=-1;
    struct Ripple {V p{};double start=-100.;};
    std::array<Ripple,12> circles{};

    explicit Pond(float aspect):aspect(aspect),bank(.48f*std::min(1.f,sqrtf(aspect/3.f))),
        count(std::clamp(int(3.5f+aspect*2.35f),4,24)),fish(count) {
        for(int i=0;i<count;++i) {
            Carp& f=fish[i];
            f.seed=1733+i*397;
            f.pattern=(i*5+2)%6;
            f.size=(.30f+.22f*f.random())*std::clamp(.408f+aspect*.162f,.39f,1.f);
            f.heading=(i%2?pi:0)+(f.random()-.5f)*1.85f;
            f.trail.fill(f.heading);
            f.home=((i+.5f)/count-.5f)*aspect*.88f;
            f.depth=.14f+.26f*f.random();
            f.p={f.home,(f.random()-.5f)*.62f,f.depth};
            f.beat=f.phase=i*1.87f; f.fin=i*1.44f;
            f.glide=f.random()*4;
            // Make room for the tail at both ends from the first frame.
            for(int j=0;j<5;++j) confine(f);
        }
        last=display=fish;
    }

    // Distances to the two rock banks, measured in screen heights, match
    // the corner artwork in floorFS. The other two corners are open water.
    struct Edge {float gap; V normal;};
    Edge shore(V p) const {
        float x=.5f*aspect-fabsf(p.x),y=.5f-fabsf(p.y);
        Edge e=x<y?Edge{x,{-std::copysign(1.f,p.x),0,0}}:Edge{y,{0,-std::copysign(1.f,p.y),0}};
        for(float side:{-1.f,1.f}) {
            V d={p.x-.5f*aspect*side,p.y+.5f*side,0};
            float r=length(d);
            if(r-bank<e.gap) e={r-bank,unit(d)};
        }
        return e;
    }
    // Steering keeps to a plain, regular wave. Check the pose as drawn too,
    // without feeding its sway back into the route.
    static float corridor(int j) {
        return j<2?.081f:j<5?.112f:j<=14?.241f:j<=22?.143f:.124f;
    }
    void confine(Carp& f,bool swimming=false) const {
        if(shore(f.p).gap>f.size+.018f) return;
        auto points=spine(f,swimming);
        V axis={cosf(f.trail[0]),sinf(f.trail[0]),0},pivot={points[9].x,points[9].y,0};
        V move{};
        for(int j=0;j<=32;++j) {
            float radius=(j<2?.061f:j<5?.093f:j<=13?.25f:.119f)*f.size;
            V p={points[j].x,points[j].y,0};
            if(swimming) {
                // Raising the nose rotates the fish about the shoulders.
                p=p+axis*((cosf(f.tilt)-1)*dot(p-pivot,axis));
                radius=(corridor(j)+.06f*sinf(f.tilt))*f.size;
            }
            Edge e=shore(p+move);
            if(e.gap<radius+.012f) move=move+e.normal*(radius+.012f-e.gap);
        }
        f.p=f.p+move;
    }
    bool covered(V p) const {
        for(V pad:pads) {
            float dx=pad.x-p.x,dy=pad.y-p.y;
            if(dx*dx+dy*dy<pad.z*pad.z) return true;
        }
        return false;
    }
    bool approachingPad(V head,V dir,float reach) const {
        for(V pad:pads) {
            V d=pad-head;
            d.z=0;
            d=d-dir*std::clamp(dot(d,dir),0.f,reach);
            if(dot(d,d)<pad.z*pad.z) return true;
        }
        return false;
    }
    void destination(Carp& f) const {
        // Inspect the underside of a nearby pad, then return to the pool.
        bool shelter=!pads.empty() && f.random()<.45f;
        if(shelter) {
            float best=1.e6f;
            for(int j=0;j<9;++j) {
                V p=pads[int(f.random()*pads.size())];
                float cost=fabsf(p.x-f.home)+f.random()*.77f+std::max(0.f,.045f-shore(p).gap)*5;
                if(cost<best) {best=cost; f.goal=p;}
            }
        } else {
            float range=std::min(.42f*aspect,1.75f);
            f.goal={std::clamp(f.home+(f.random()*2-1)*range,-.39f*aspect,.39f*aspect),
                    (f.random()-.5f)*.68f,0};
        }
        f.goal.z=0;
        f.depth=shelter?.29f+.085f*f.random():.13f+.28f*f.random();
        f.visit=7+f.random()*10;
    }

    bool roomToRest(int i) const {
        const Carp& f=last[i];
        V centre=f.p-f.direction()*(.2f*f.size);
        if(shore(centre).gap<.56f*f.size) return false;
        // Leave the next couple of seconds of each neighbour's path clear.
        for(int j=0;j<count;++j) if(j!=i) {
            const Carp& g=last[j];
            V d=centre-g.p,dir=g.direction();
            d.z=0;
            float along=std::clamp(dot(d,dir),-.4f*g.size,.28f*g.size+2*g.speed);
            if(length(d-dir*along)<.42f*(f.size+g.size)) return false;
        }
        return true;
    }

    void advance() {
        if(simulated>=nextFeed) {
            // One fish brakes and pitches nose-up. The rings start when
            // the mouth reaches the surface, including on skipped frames.
            int choice=-1;
            float best=1.e6f;
            for(int i=0;i<count;++i) {
                Carp& f=fish[i];
                V nose=f.p+f.direction()*(.28f*f.size+.10f);
                float cost=f.p.z+.29f*f.random();
                if(!covered(nose) && shore(nose).gap>.05f && cost<best) {best=cost;choice=i;}
            }
            if(choice>=0) fish[choice].rise=3.7f;
            nextFeed=simulated+4.6+noise(event+835)*3.9;
        }
        last=fish;
        for(int i=0;i<count;++i) {
            Carp& f=fish[i];
            V dir=f.direction(),side={-dir.y,dir.x,0};
            V head=f.p+dir*(.28f*f.size);
            f.pause-=step;
            if(resting==i && (f.pause<=0 || f.rise>0)) {
                resting=-1;
                f.pause=f.visit=0;
            }
            if(resting!=i) f.visit-=step;
            V to=f.goal-head; to.z=0;
            if(resting!=i && (f.visit<0 || length(to)<.095f)) {
                if(f.visit>0 && f.random()<.64f) {
                    f.pause=.95f+2*f.random();
                    if(resting<0 && f.rise<=0 && noise(f.seed+731)<.05f && roomToRest(i)) {
                        resting=i;
                        f.pause=12+23*f.random();
                    }
                }
                if(resting!=i) destination(f);
                to=f.goal-head; to.z=0;
            }
            V desired=unit(to)+dir*.61f;
            float slow=0,targetDepth=f.depth,split=0;
            bool approached=false;
            for(int j=0;j<count;++j) if(i!=j) {
                const Carp& g=last[j];
                V other=g.direction();
                V d=g.p-other*(g.size*.14f)-head;
                float vertical=d.z;d.z=0;
                float span=.5f*(f.size+g.size);
                float near=ease(1.44f-length(d)/span);
                // Start diving before a fast crossing reaches the snout.
                V closing=dir*f.speed-other*g.speed;
                V centres=d+dir*(.42f*f.size);
                float ahead=ease(1.38f-length(centres-closing*.65f)/span);
                float close=ease(1.32f-length(centres)/span);
                // Split vertically on converging paths. Once there is
                // enough vertical water between the fish they can cross.
                float sign=std::copysign(1.f,vertical);
                targetDepth-=sign*std::max(near,ahead)*span*.45f;
                // Keep depth separation through the crossing, even at the floor.
                split-=sign*close*ease(1.65f-fabsf(vertical)/(.24f*span));
                float threat=near*ease(1.38f-fabsf(vertical)/(.47f*span));
                desired=desired-unit(d)*(1.94f*threat);
                slow=std::max(slow,threat);
                // A resting fish can be approached from behind too.
                if(resting==i && fabsf(vertical)<.35f*span) {
                    V nose=g.p+other*(.28f*g.size);
                    V gap=nose-f.p+dir*(.2f*f.size);
                    gap.z=0;
                    if(length(gap)<.78f*span) approached=true;
                }
            }
            Edge wall=shore(head+dir*(f.speed*1.6f+.08f*f.size));
            float urgency=ease(1.15f-wall.gap/(.48f*f.size));
            desired=desired+wall.normal*(3.45f*urgency);
            float angle=atan2f(dot(side,desired),dot(dir,desired));
            // At a corner the nearest bank can alternate. Finish turning away.
            float reverse=urgency>.85f?1.55f:2.48f;
            if(fabsf(angle)>reverse && fabsf(f.rate)>.1f) angle=std::copysign(fabsf(angle),f.rate);
            if(resting==i && (approached || slow>.32f || urgency>.54f)) {
                resting=-1;
                f.pause=f.visit=0;
            }
            // Slow fish scull in place unless they need to dodge.
            float danger=ease(1.6f*(std::max(urgency,slow)-.1f));
            float authority=std::max(ease((f.speed/f.size-.08f)/.16f),danger);
            float limitTurn=.22f+.94f*authority;
            float turn=std::clamp(angle*1.32f,-limitTurn,limitTurn);
            if(resting==i) turn=.055f*sinf(f.fin*.0625f);
            f.rate+=step*3.85f*(turn-f.rate);
            f.heading+=step*f.rate;
            f.turning+=.23f*(fabsf(f.rate)-f.turning);
            f.glide-=step;
            if(f.glide<0) f.glide=3.25f+f.random()*3.15f;
            bool coast=f.glide<2.19f;
            float drive=coast?.47f:1.32f;
            if(f.pause>0 || f.rise>1.22f) drive=.12f;
            if(resting==i) drive=.04f;
            float cruise=.32f+.12f*noise(i+33);
            float target=f.size*cruise*drive*(1-.61f*slow)*(1-.52f*urgency);
            f.speed+=step*(target>f.speed?1.81f:coast?.87f:1.56f)*(target-f.speed);
            f.p=f.p+f.direction()*(f.speed*step);

            float up=ease((3.7f-f.rise)/1.75f)*ease(f.rise/1.26f);
            f.tilt=.47f*up;
            // Allow time to dive before the nose slips under a lily.
            if(approachingPad(head,dir,1.35f*f.speed))
                targetDepth=std::max(targetDepth,.28f);
            targetDepth=std::clamp(targetDepth,.11f,.46f);
            float surface=.20f*f.size+.004f;
            targetDepth=std::clamp(targetDepth+split*f.size,.11f,.46f);
            targetDepth+=(surface-targetDepth)*up;
            float limit=.44f*f.size*step;
            f.p.z+=std::clamp((targetDepth-f.p.z)*step*(1.3f+up*3),-limit,limit);
            f.trail[0]=f.heading;
            float rate=f.speed/f.size;
            for(int j=1;j<5;++j)
                f.trail[j]+=step*(1.94f+rate*4.6f)*(f.trail[j-1]-f.trail[j]);
            float effort=coast?.09f:.41f+rate*.87f;
            if(drive<.2f) effort=.05f;
            f.effort+=.12f*(effort+.16f*fabsf(f.rate)-f.effort);
            f.phase+=step*tau*rate/.66f;
            Swim::stroke(step,rate,cruise,drive,Swim::Koi,f.fin,f.power,f.beat);
            if(f.beat>32*tau) {last[i].beat-=32*tau;f.beat-=32*tau;}
            f.brake+=.14f*(sat(1-drive+urgency+slow)-f.brake);
            f.fin+=step*(3.1f+f.brake*4.2f);
            if(f.phase>32*tau) {last[i].phase-=32*tau;f.phase-=32*tau;}
            if(f.fin>32*tau) {last[i].fin-=32*tau;f.fin-=32*tau;}
            confine(f);
            if(f.rise>1.55f && f.rise-step<=1.55f) {
                V mouth=f.p+f.direction()*(.28f*f.size);
                if(!covered(mouth)) {
                    circles[event++%circles.size()]={mouth,simulated+step};
                    circles[event++%circles.size()]={mouth,simulated+step+.32};
                }
            }
            f.rise=std::max(0.f,f.rise-step);
        }
        simulated+=step;
    }
    void update(double time) {
        if(time-simulated>300.) simulated=time-step;
        while(simulated<time) advance();
        float u=sat(1-float(simulated-time)/step);
        auto interp=[u](float a,float b){return a+(b-a)*u;};
        for(int i=0;i<count;++i) {
            auto& a=last[i];auto& b=fish[i];auto& f=display[i];
            f=b;
            f.p=mix(a.p,b.p,u);
            f.fin=interp(a.fin,b.fin);
            f.tilt=interp(a.tilt,b.tilt);
            f.brake=interp(a.brake,b.brake);
            for(int k=0;k<5;++k) f.trail[k]=interp(a.trail[k],b.trail[k]);
            f.speed=interp(a.speed,b.speed);
            f.turning=interp(a.turning,b.turning);
            f.rate=interp(a.rate,b.rate);
            f.phase=interp(a.beat,b.beat);
            f.effort=interp(a.power,b.power);
            confine(f,true);
        }
    }
    // Track the centreline in 33 constant-length spans. A travelling wave
    // rotates each cross-section, with greater excursion near the tail.
    // Backward integration starts at the shoulder joint, so the head leads.
    using Bone=Swim::Bone;
    std::array<Bone,34> spine(int i) const {return spine(display[i]);}
    static std::array<Bone,34> spine(const Carp& f,bool swimming=true) {
        if(swimming) {
            // Let the tail beat freely on straight runs and ease off in a turn.
            float flex=.16f+.94f*ease((f.speed/f.size-.05f)/.17f);
            float turn=f.turning;
            flex*=.2f+.8f*turn;
            float stroke=f.effort*(1-.8f*ease(1.4f*turn));
            return Swim::curve(9,f.p.x,f.p.y,f.trail[0]+pi,f.size,f.phase,stroke,f.fin,1.055f,[&](float t) {
                float u=std::clamp((t*32-9)/6,0.f,4.f);
                int k=std::min(int(u),3);
                float trail=f.trail[k]+(u-k)*(f.trail[k+1]-f.trail[k])-f.trail[0];
                float lead=std::min(0.f,.28125f-t)*f.rate;
                float kick=(f.trail[0]-f.trail[1]-.30f*f.rate)*t*t*t;
                // Keep the shoulders straight and soften tight turns at the tail.
                float bend=(.55f*trail+lead+kick)*flex;
                return bend/sqrtf(1+1.25f*bend*bend);
            });
        }
        std::array<Bone,34> out{};
        for(int j=0;j<34;++j) {
            float t=j/32.f;
            float u=std::clamp((j-9)/6.f,0.f,4.f);
            int k=std::min(int(u),3);
            float bend=f.trail[k]+(u-k)*(f.trail[k+1]-f.trail[k]);
            float a=bend+pi+(.064f+.98f*t*t*t)*f.effort*sinf(f.phase-5.93f*t);
            out[j]={0,0,cosf(a),sinf(a)};
        }
        out[9].x=f.p.x;out[9].y=f.p.y;
        for(int s:{-1,1}) for(int j=9+s;j>=0 && j<34;j+=s) {
            auto prev=out[j-s];
            out[j].x=prev.x+s*(prev.c+out[j].c)*f.size/64;
            out[j].y=prev.y+s*(prev.s+out[j].s)*f.size/64;
        }
        return out;
    }
};
