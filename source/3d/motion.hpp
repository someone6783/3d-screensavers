#pragma once
#include "mesh.hpp"

// Coordinates in metres, with the eye at the origin, +Y down and +Z forward.
// A route is an orbit in the horizontal plane, with independent vertical
// excursions. Signed speeds are in metres per second, phases in radians.
struct Route {
    int species,number;
    V centre;
    float rx,rz,speed,phase,size;
};
#ifdef FISH_TANK
#include "../tank/routes.hpp"
#else
static constexpr Route routes[]={
    {4,1,{-.49f,-.002f,2.36f},1.12f,.73f, .142f,-.28f,.480f},
    {1,1,{ .32f, .030f,2.42f},1.46f,.79f,-.156f, .44f,.441f},
    {0,2,{-1.0f, .201f,2.42f}, .61f,.42f,-.108f, .90f,.248f},
    {2,1,{ .79f,-.197f,2.46f},1.28f,.54f,-.151f,-.31f,.336f},
    {3,1,{-.1f,-.278f,2.90f},2.15f,.69f, .184f,-1.15f,.410f},
    {0,2,{1.20f,-.081f,2.50f}, .77f,.47f,-.131f, .65f,.263f},
    {3,1,{ .13f, .235f,2.33f},1.30f,.52f, .096f, .18f,.334f},
    {2,2,{-.56f, .018f,3.25f},1.44f,.69f,-.186f, .09f,.305f},
    {4,1,{ .39f, .188f,3.12f},1.83f,.49f, .210f, .78f,.475f},
    {1,1,{-.01f,-.304f,3.12f},2.28f,.54f,-.216f,-.25f,.422f},
    {2,1,{-1.5f, .108f,2.79f}, .75f,.40f, .140f, .57f,.319f},
    {5,9,{-1.05f,-.387f,3.46f},1.91f,.81f, .207f, .09f,.171f},
    {5,8,{ 1.12f,-.353f,3.71f},1.65f,.81f,-.219f, .52f,.173f},
    {5,5,{ .31f, .078f,3.58f},1.98f,.49f, .184f,-1.13f,.191f},
    {6,26,{ .09f,-.02f,5.57f},3.65f,.93f,-.337f, .48f,.138f},
    {6,21,{-.53f,-.16f,5.98f},3.40f,.96f, .315f,-.56f,.124f},
};

#endif
struct Pose {
    V position; float size;
    V back; float beat;
    float power,bank,bend,kind;
};
struct Swarm {
    static constexpr int maxFish=112;
    struct Body {V p; float size,level;};
    struct Frame {std::array<Body,maxFish> points;};
    std::array<Pose,maxFish> poses;
    int first[8]={};
    float width;
    V sub{};
    explicit Swarm(float aspect): width(std::clamp(aspect/3.5556f,.52f,1.f)) {}

    void positions(double time,Frame& out) const {
        int count=0;
        for(unsigned i=0;i<std::size(routes);++i) {
            auto &r=routes[i];
            double seed=7.981*i;
            double omega=r.speed/(.73*r.rx+.27*r.rz);
            double phase=r.phase+omega*(time+.72*sin(time*.47+seed)+1.09*sin(time*.19+seed*2));
            for(int j=0;j<r.number;++j) {
                unsigned id=41*i+j;
                float random=noise(381+id), ratio=1;
                double q=phase;
                float height=0,depth=0;
                if(r.number==2 && j) {
                    q-=.93*r.size*std::copysign(1.,omega)/r.rx;
                    height=-.084f; depth=.095f; ratio=.735f;
                } else if(r.number>2) {
                    // The school follows its leader's track, fanning out across
                    // both the vertical and lateral axes on bends.
                    float lane=j%2?1.f:-1.f;
                    float cluster=r.species==6?1.59f:.79f;
                    q-=(float(j)/r.number-.45f)*std::copysign(cluster,omega)/r.rx;
                    q+=(noise(id+675)-.5)*.054;
                    height=lane*(.028f+.12f*noise(id+103))*(r.species==6?1.45f:.71f);
                    depth=(noise(id+234)-.5f)*.53f;
                    ratio=.67f+.49f*noise(id+269);
                }
                float size=r.size*ratio*(.58f+.42f*width);
                float x=r.centre.x+r.rx*sin(q)+.05*sin(.29*time+q*2+seed);
#ifdef FISH_TANK
                if(r.species==5) x+=.138f*cosf(j*2.41f)*sinf(q)*sinf(q);
#endif
                float z=r.centre.z-(r.rz+depth)*cos(q)+.053*sin(.27*time+seed+.5*j);
                float y=r.centre.y+height+.067*sin(q*2+seed)+.038*sin(time*.46+random*tau)
                       +.021*cos(time*.81+seed+j*.4);
#ifdef FISH_TANK
                y=r.centre.y+height*.77f+.042f*sin(q*2+seed)+.022f*sin(time*.46+random*tau)+.011f*cos(time*.71+seed+j*.4);
#endif
                V approach={x*width-sub.x,y-sub.y,z-sub.z};
                // Give the sub space without disturbing fish in front or behind.
                float wake=ease(1.15f-approach.x*approach.x*1.5f-approach.z*approach.z*3.8f);
                y+=wake*std::max(0.f,.16f+size*.3f-approach.y);
                out.points[count++]={{x*width,y,z},size,r.centre.y+height};
            }
        }
        // Separate the large fish where their paths meet. A smooth response
        // prevents abrupt changes of direction at the boundary of a school.
        for(int pass=0;pass<2;++pass) for(int i=1;i<first[5];++i) for(int j=0;j<i;++j) {
            auto &a=out.points[i], &b=out.points[j];
            float span=.5f*(a.size+b.size);
            V d=(a.p-b.p)*(1/span);
#ifdef FISH_TANK
            float near=ease(1.38f-.74f*d.x*d.x-.51f*d.z*d.z);
#else
            float near=ease(1.22f-.75f*d.x*d.x-2.4f*d.z*d.z);
#endif
            float sign=(a.level<b.level)?-1.f:1.f;
            float clearance=.61f;
#ifdef FISH_TANK
            clearance=(i==2 || j==2 || j==0 || i==1 || j==1)?.875f:.59f;
#endif
            float dy=.43f*near*span*sign*std::max(.0f,clearance-sign*d.y);
            a.p.y=std::clamp(a.p.y+dy,-.44f,.34f);
            b.p.y=std::clamp(b.p.y-dy,-.44f,.34f);
        }
        // Rise over the two shelves and the foreground outcrops as the fish
        // approach them, then drop back into the open sandy channel.
        for(int i=0;i<count;++i) {
            Body &b=out.points[i];
            float x=fabsf(b.p.x)/width;
#ifdef FISH_TANK
            float guard=b.size*(i==0 || i==2?.62f:.46f);
            float edge=ease((x-1.11f)*2.35f);
            b.p.y=std::clamp(b.p.y,-.389f+guard,.326f-.092f*edge-guard);
#else
            float near=ease((x-.63f)*1.57f)*ease((2.48f-b.p.z)*2.8f);
            float mid=ease((x-.94f)*1.65f)*ease((b.p.z-2.06f)*2.3f)*ease((3.84f-b.p.z)*2.45f);
            float far=ease((b.p.z-3.15f)*2.f)*ease((x-.23f)*1.35f);
            float shelf=std::max({near,mid,far});
            float lift=b.p.y+.20f*b.size-.014f;
            b.p.y-=shelf*.405f*(lift+sqrtf(lift*lift+.0169f));
#endif
        }
    }
    void update(double t,V submarine) {
        sub=submarine;
        int count=0;
        for(int id=0;id<7;++id) {
            first[id]=count;
            for(auto& r:routes) if(r.species==id) count+=r.number;
        }
        first[7]=count;
        Frame now,earlier,later;
        positions(t,now); positions(t-.34,earlier); positions(t+.34,later);
        int k=0;
    
        std::array<int,7> cursor{};
        for(unsigned i=0;i<std::size(routes);++i) {
            auto &r=routes[i]; int id=r.species;
            for(int j=0;j<r.number;++j,++k) {
                auto b=now.points[k];
                V v0=b.p-earlier.points[k].p, v1=later.points[k].p-b.p;
                V velocity=(v0+v1)*(1/.68f);
                float speed=length(velocity);
                float limit=.31f*sqrtf(velocity.x*velocity.x+velocity.z*velocity.z);
                velocity.y=std::clamp(velocity.y,-limit,limit);
                V forward=unit(velocity);
                float turn=std::clamp(cross(unit(v0),unit(v1)).y,-.50f,.50f);
                float phase=fmod(t*(3.95+.64/r.size+.87*noise(k+54))+
                                  .72*sin(t*.47+7.981*i)+tau*noise(k+379),4*pi);
                float strength=std::clamp(.54f+.46f*speed/b.size+fabsf(turn),.50f,1.23f);
                poses[first[id]+cursor[id]++]={b.p,b.size,forward*(-1),phase,
                    strength,-turn*.39f+.031f*sinf(phase),turn,float(id)};
            }
        }
    }
};
