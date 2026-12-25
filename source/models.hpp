#pragma once
#include "species.hpp"

struct Vertex {
    float x,y,z, u,v, nx,ny,nz, fin, hinge, weight;
};
struct Model { int first, count; };
struct Geometry {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;

    // Cubic interpolation keeps the cross-sections round even close to the snout.
    static Section section(const std::vector<Section>& b, float x) {
        int n=int(b.size()), j=1;
        while(j<n-1 && b[j].x<x) ++j;
        auto a=b[std::max(0,j-2)], p=b[j-1], q=b[j], d=b[std::min(n-1,j+1)];
        float h=q.x-p.x, u=std::clamp((x-p.x)/h,0.f,1.f);
        auto cubic=[&](float A,float P,float Q,float D) {
            float r=h*(Q-A)/(q.x-a.x), s=h*(D-P)/(d.x-p.x);
            return P+u*(r+u*(3*(Q-P)-2*r-s+u*(2*(P-Q)+r+s)));
        };
        return {x, cubic(a.top,p.top,q.top,d.top), cubic(a.bottom,p.bottom,q.bottom,d.bottom),
                cubic(a.radius,p.radius,q.radius,d.radius)};
    }

    // Triangle winding is clockwise when projected to the screen (positive y down).
    void quad(unsigned k, unsigned step, bool reverse=false) {
        unsigned a=k,b=k+step,c=b+1,d=k+1;
        if(reverse) std::swap(b,d);
        indices.insert(indices.end(),{a,b,c,c,d,a});
    }

    Model create(int id, bool far=false) {
        const Species& s=species[id];
        const auto &b=s.body, &pect=s.pectoral;
        int start=int(indices.size());
        float nose=b.front().x, len=s.end-nose;
        float center=(b.back().top+b.back().bottom)/2;
        auto add=[&](float x,float y,float z,float nx,float ny,float nz,float fin,float hinge,float weight=1) {
            vertices.push_back({(x-nose)/len,(y-center)/len,z/len,x/1536,y/1024,nx,ny,nz,fin,hinge,weight});
        };
        // Median fins pass through the body at the sagittal plane. Their free edges
        // have more lateral movement than their attachment to the dorsal ridge.
        int nx=far?12:40, ny=far?3:12;
        float startX=nose+.084f*len;
        for(int i=0;i<=nx;++i) {
            float x=startX+(s.end-startX)*i/nx;
            auto sec=section(b,x);
            float hi=s.upper, lo=s.lower;
            // Two tips nearly touch the next specimen in the atlas.
            if(id==0 && x>340) lo=322;
            if(id==2 && x<339) hi=341;
            if(id==4 && x<354) hi=675;
            for(int j=0;j<=ny;++j) {
                float y=hi+(lo-hi)*j/ny;
                float tip=std::clamp(std::max(sec.top-y,y-sec.bottom)/len*7,0.f,1.f);
                if(i<nx && j<ny) {
                    quad(vertices.size(),ny+1);
                    quad(vertices.size(),ny+1,true);
                }
                add(x,y,0,0,(y-center)/len*1.8f,1,1,tip);
            }
        }
        // Closed elliptical cross-sections with longitudinal normals.
        int sides=far?6:20, slices=far?1:3;
        for(int i=0;i<=int(b.size()-1)*slices;++i) {
            int k=std::min(i/slices,int(b.size())-2);
            float x=b[k].x+(b[k+1].x-b[k].x)*(i-k*slices)/slices;
            auto s0=section(b,x),sa=section(b,x-1),sb=section(b,x+1);
            for(int j=0;j<=sides;++j) {
                float a=6.2831853f*j/sides-1.5707963f, c=cosf(a), t=sinf(a);
                auto height=[&](Section h) { return .5f*(h.bottom+h.top+(h.bottom-h.top)*t); };
                float vy=t*2*s0.radius/(s0.bottom-s0.top);
                float vx=-.5f*((height(sb)-height(sa))*vy+(sb.radius-sa.radius)*c*c);
                if(i<int(b.size()-1)*slices && j<sides) quad(vertices.size(),sides+1);
                add(x,height(s0),s0.radius*c,vx,vy,c,0,0,x>startX+len*.06f?std::min(1.f,fabsf(c)*3):1.f);
            }
        }
        // A separate jointed fin on each flank, feathering back into the body.
        if(!far) for(int sign: {-1,1}) {
            for(int i=0;i<=12;++i) {
                float t=i/12.f, x=pect.front().x+(pect.back().x-pect.front().x)*t;
                auto root=section(b,x),f=section(pect,x);
                for(int j=0;j<=5;++j) {
                    float y=f.top+(f.bottom-f.top)*j/5;
                    float a=(2*y-root.top-root.bottom)/(root.bottom-root.top);
                    float z=root.radius*sqrtf(std::max(0.f,1-a*a))+1;
                    if(i<12 && j<5) quad(vertices.size(),6,sign<0);
                    float edge=(j==0 || j==5 || i==0 || i==12) ? .0f : .94f;
                    add(x,y,sign*z,-.15f,a*.4f,sign,2,t,edge);
                }
            }
        }
        return {start,int(indices.size())-start};
    }
};
