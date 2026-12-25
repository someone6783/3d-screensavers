#pragma once
#include "../3d/mesh.hpp"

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
        constexpr int slices=63,sides=28;
        auto profile=[&](int i) {
            float f=std::clamp(i/3.f,0.f,21.f);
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
                add(p,n,Body);
            }
        }
        for(float side:{-1.f,1.f}) {
            // Paired fins rotate about the gill joint. Sample each ray out
            // toward its free end and give it a little camber.
            for(int i=0;i<=15;++i)for(int j=0;j<=12;++j) {
                cell(i,j,15,12);
                float u=i/15.f,t=j/12.f;
                float x=.195f+.127f*u+.024f*t;
                float y=(.079f+.140f*t)*side;
                add({x,y,.004f+.025f*sinf(pi*t)-.008f*u},{.09f,.12f*side,-1},Pectoral,t);
            }
            for(int i=0;i<=14;++i)for(int j=0;j<=8;++j) {
                cell(i,j,14,8);
                float u=i/14.f,t=j/8.f;
                float x=.5f+.029f*u+(.076f-.047f*cosf(pi*u)+.019f*sinf(pi*u))*t;
                float y=.046f+(.025f+.017f*cosf(pi*u)+.037f*sinf(pi*u))*t;
                add({x,y*side,.029f+.014f*t},
                    {0,.41f*side,-1},Pelvic,t);
                vertices.back().u=u; // angular coordinate for fine fin rays
            }
            // Eye domes sit just above the widest point on the cheek.
            for(int i=0;i<=7;++i)for(int j=0;j<=12;++j) {
                cell(i,j,7,12);
                float a=i*pi/7,b=j*tau/12;
                V n={cosf(a),sinf(a)*cosf(b),sinf(a)*sinf(b)};
                V p=V{.087f,.059f*side,-.025f}+V{n.x*.011f,n.y*.0095f,n.z*.012f};
                add(p,n,Eye);
            }
            for(int i=0;i<=7;++i)for(int j=0;j<=4;++j) {
                cell(i,j,7,4);
                float t=i/7.f, a=tau*j/4;
                V n={cosf(a),0,sinf(a)};
                V p=V{.027f-.019f*t+.026f*t*t,(.022f+.045f*t)*side,.002f} + n*(.0021f*(1-.86f*t));
                add(p,n,Barbel,t);
            }
        }
        for(int i=0;i<=17;++i) for(int j=0;j<=16;++j) {
            cell(i,j,17,16);
            float t=i/17.f,y=j/8.f-1;
            add({.767f+.233f*t,.099f*y,.011f*t*(1-y*y)},{0,y*.18f,-1},Caudal,t);
        }
        for(int i=0;i<=24;++i) for(int j=0;j<=4;++j) {
            cell(i,j,24,4);
            float t=i/24.f,x=.38f+.35f*t,y=j*.5f-1;
            float h=profile(int(x*slices/.833f))*1.18f;
            add({x,.009f*y,-h-.038f*sinf(pi*t)*(1-y*y)},{.06f,y*.9f,-.27f},Dorsal,t);
        }
        return {start,int(indices.size())-start};
    }
};

struct Carp {
    V p; // steering point at the shoulders
    float heading, size;
    int pattern;
    float speed=.083f, rate=0, phase=0, effort=.8f;
    std::array<float,5> trail{};
    V direction() const {return {cosf(heading),sinf(heading),0};}
};
struct Pond {
    // Initial positions in fractions of the combined viewport. Distinct
    // preferred depths let the fish thread past one another without piling up.
    std::array<Carp,11> fish={{
        {{.231f,.412f,.194f},-.62f,.529f,0},
        {{.198f,.68f,.371f}, .62f,.345f,1},
        {{.306f,.721f,.259f},-.29f,.450f,2},
        {{.393f,.28f,.151f},2.76f,.329f,3},
        {{.467f,.574f,.437f}, .44f,.364f,5},
        {{.575f,.209f,.279f}, .23f,.390f,4},
        {{.590f,.663f,.158f},2.75f,.496f,1},
        {{.791f,.683f,.31f},-2.83f,.475f,0},
        {{.744f,.305f,.128f},-.46f,.50f,2},
        {{.886f,.548f,.39f},2.60f,.303f,3},
        {{.073f,.327f,.295f},1.16f,.296f,4}
    }};
    float aspect;
    double simulated=0;
    int count;
    static constexpr float step=1.f/60;
    Pond(float aspect):aspect(aspect),count(aspect>2.3f?11:7) {
        for(int i=0;i<count;++i) {
            auto& f=fish[i];
            if(count<11) f.p.x=.208f+i*.096f;
            f.p.x=(f.p.x-.5f)*aspect;
            f.p.y-=.5f;
            f.size*=std::clamp(aspect/3.20f,.69f,1.f);
            f.phase=i*1.87f;
            f.trail.fill(f.heading);
        }
    }
    void advance() {
        float t=float(simulated);
        float turn[11]={};
        V separation[11]={};
        for(int i=0;i<count;++i) {
            Carp &f=fish[i];
            V d=f.direction(),side={-d.y,d.x,0};
            V head=f.p+d*(f.size*.292f);
            // Keep the body inside the pond while turning. A probe alone
            // can be clear of the bank when the tail is still swinging out.
            V probe=head+d*(f.speed*1.32f);
            auto boundary=[&](V pos,float margin) {
                float x=std::abs(pos.x),y=std::abs(pos.y);
                float sx=std::copysign(1.f,pos.x);
                float wx=ease((x-aspect*.5f+margin+.04f)/margin);
                float wy=ease((y-.5f+margin)/margin);
                // Elliptical stone banks at the two opposing corners.
                float dx=std::max(0.f,(aspect*.45f-x)/(.13f*aspect));
                float dy=std::max(0.f,(.5f+sx*pos.y)/.48f);
                float bank=ease((1.0f-sqrtf(dx*dx+dy*dy))*.48f/margin+1.f);
                V inward={-sx, .34f*sx,0};
                V away={-sx*wx,-std::copysign(wy,pos.y),0};
                V normal=unit({-sx*dx,sx*dy,0});
                // At the ends, prefer swimming back into the open water
                // to squeezing through the narrow gap behind a lily pad.
                float end=ease((x/aspect-.29f)*7.f);
                return away+mix(normal,inward,end*.89f)*bank;
            };
            V away=boundary(probe,.162f)+boundary(f.p,.168f+.23f*f.size)*1.45f;
            // Estimate the tail's sweep using the four main joints. Let
            // the fish push off gently as a fin gets close to the shore.
            V tail=f.p;
            for(int k=1;k<=4;++k) {
                float a=(f.trail[k-1]+f.trail[k])*.5f;
                tail=tail-V{cosf(a),sinf(a),0}*(f.size*.18f);
            }
            separation[i]=boundary(tail,.128f)*.11f+boundary(head,.105f)*.083f;
            float urgency=std::min(1.f,length(away));
            float wander=.151f*sinf(.54f*t+i*2.18f)+.072f*sinf(.975f*t+3.48f*i);
            // A shallow bias down the long axis favours leisurely crossings.
            float rate=wander-.073f*d.x*d.y;
            // Encourage some of the group to return to each end so both
            // displays stay lively, without a visible barrier at the join.
            if(count==11) {
                constexpr float home[]={0,-1,-1,-1,0,1,0,1,1,1,-1};
                if(home[i]) {
                    float pull=ease(.54f-3.1f*f.p.x*home[i]/aspect);
                    V aim={home[i],.32f*sinf(t*.205f+i*4.8f)-f.p.y,0};
                    rate+=std::clamp(atan2f(dot(side,aim),dot(d,aim)),-.96f,.96f)*pull*(1-urgency);
                }
            }
            if(urgency>.005f) {
                float theta=atan2f(dot(side,away),dot(d,away));
                rate+=std::clamp(theta*1.65f,-1.39f,1.39f)*urgency;
            }
            float slow=0;
            for(int j=0;j<count;++j) if(i!=j) {
                const auto &g=fish[j];
                V diff=g.p-head-g.direction()*(g.size*.068f);
                float axial=dot(d,diff), offset=dot(side,diff);
                float dist=.54f*(f.size+g.size);
                float level=.36f+.64f*ease(1.f-std::abs(diff.z)*4.9f);
                float near=level*ease((dist*.81f-std::abs(offset))*4.1f)*
                           ease((dist-axial)*4.f)*ease((axial+.11f)*7.f);
                rate-=near*1.02f*std::tanh(offset*28.f)*(1-urgency);
                slow=std::max(slow,near);
                V delta=f.p-g.p;
                float gap=length(delta);
                float repel=ease(1.f-gap/(.63f*dist));
                separation[i]=separation[i]+unit(delta)*(.127f*repel);
                delta.z=0;
                separation[i]=separation[i]+unit(delta)*(.062f*ease(1.f-length(delta)/(.62f*dist)));
            }
            turn[i]=std::clamp(rate,-1.31f,1.31f);
            float target=(.082f+.017f*sinf(.47f*t+i*1.67f)+.012f*sinf(t*1.03f+i))*
                         (.83f+.29f*noise(i+49))*(1-.47f*slow);
            f.speed+=step*1.73f*(target-f.speed);
        }
        for(int i=0;i<count;++i) {
            auto& f=fish[i];
            f.rate+=step*3.85f*(turn[i]-f.rate);
            f.heading+=step*f.rate;
            // Propagate changes of heading down the spine over time. A
            // turn starts at the head and the tail follows the same arc.
            f.trail[0]=f.heading;
            for(int k=1;k<5;++k)
                f.trail[k]+=step*(.69f+f.speed*3.5f/f.size)*(f.trail[k-1]-f.trail[k]);
            f.p=f.p+(f.direction()*f.speed+separation[i])*step;
            float mean=.245f+.127f*cosf(i*2.736f+.12f*t);
            f.p.z+=step*(mean-f.p.z)*.46f;
            f.effort=.34f+f.speed*4.f+.12f*sinf(.75f*t+i*4)+fabsf(f.rate)*.15f;
            f.phase=fmodf(f.phase+step*(1.90f+f.speed*4.3f/f.size+f.effort*.79f),tau*2);
        }
        simulated+=step;
    }
    void update(double time) {
        // Deterministic fixed timestep, independent of frame cap. Avoid
        // replaying a whole sleep interval on resume.
        if(time-simulated>300.) simulated=time-step;
        while(simulated+.5*step<time) advance();
    }
    // Track the centreline in 33 constant-length spans. A travelling wave
    // rotates each cross-section, with greater excursion near the tail.
    // Backward integration starts at the shoulder joint, so the head leads.
    struct Bone {float x,y,c,s;};
    std::array<Bone,34> spine(int i) const {
        const auto& f=fish[i];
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
