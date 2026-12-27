#pragma once
#include "mesh.hpp"

namespace Swim {
enum Gait { Paddle, Cruise, Dart, Koi };

// Several short kicks can fit inside a single acceleration on the route.
inline void stroke(float dt,float speed,float cruise,float drive,Gait gait,
                   float fin,float& effort,float& phase) {
    float push=sat(drive-speed/cruise);
    bool dart=gait==Dart, koi=gait==Koi;
    // Every phase multiplier must line up after 32 cycles.
    float rhythm=sinf(fin*.375f);
    float group=dart?2.25f:koi?.625f:gait==Paddle?.875f:1.125f;
    float kick=ease((dart?.12f:.5f)+.93f*sinf(group*fin+.83f*rhythm));
    float strength=dart?.21f+.85f*kick:koi?.46f+.30f*kick:
                   gait==Paddle?.44f+.47f*kick:.63f+.36f*kick;
    // A tetra releases the bend between kicks, even in a tight turn.
    float target=strength+push*(dart?.12f+.06f*kick:1.24f-strength);
    if(drive<.2f) target=.28f+.10f*kick;
    else if(drive<.6f) target=.33f+.14f*kick;
    float response=dart && drive>.6f?16.f:target>effort?9.f:3.7f;
    effort+=(target-effort)*dt*response;
    float cadence=koi?.41f+speed*1.32f+.48f*effort:
                  .30f+.32f*effort+speed*(.46f+.95f*effort);
    if(dart && drive>.6f)
        cadence=.52f+speed*.24f+kick*(1.81f+speed*.76f);
    float pulse=1+.115f*rhythm+.082f*cosf(phase*.5f+fin*.09375f);
    phase+=dt*tau*std::min(4.9f,cadence*pulse);
}

struct Bone {float x,y,c,s;};
using Spine=std::array<Bone,34>;

// Differentiate the lateral wave to get the direction of each vertebra.
// Integrating unit tangents keeps the length even in a very tight turn.
template<class Turn>
Spine curve(int pivot,float x,float y,float heading,float size,float phase,float effort,
            float fin,float flex,Turn turn) {
    Spine out{};
    float power=effort*(1+.071f*sinf(fin*.28125f)+.061f*cosf(.5f*phase));
    // Deep fish keep a steady snout but drive the stroke from the trunk.
    float trunk=.176f*sat((1-flex)*11);
    float sway=0;
    for(int j=0;j<34;++j) {
        float t=j/32.f,u=1-t,w=phase-5.84f*t;
        float a=.008f+.016f*u*u*u*u+.126f*t*t*(.72f+.28f*t);
        float slope=-.064f*u*u*u+.126f*t*(1.44f+.84f*t);
        a+=trunk*t*t*u*u;
        slope+=2*trunk*t*u*(u-t);
        float strength=power*(flex+(1-flex)*t*t);
        float d=strength*(slope*sinf(w)-5.84f*a*cosf(w));
        float angle=heading+turn(t)+d*(1+.16f*d*d);
        out[j]={0,0,cosf(angle),sinf(angle)};
        if(j==pivot) sway=size*strength*a*sinf(w);
    }
    out[pivot].x=x-sway*sinf(heading);
    out[pivot].y=y+sway*cosf(heading);
    for(int s:{-1,1}) for(int j=pivot+s;j>=0 && j<34;j+=s) {
        auto &a=out[j-s],&b=out[j];
        float dx=a.c+b.c,dy=a.s+b.s;
        float h=s*size/(32*sqrtf(dx*dx+dy*dy));
        b.x=a.x+h*dx; b.y=a.y+h*dy;
    }
    return out;
}
}
