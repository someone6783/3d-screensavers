#pragma once
#include "mesh.hpp"
#include "../species.hpp"

struct Skin {
    V p,n;
    float u,v;
    float material,weight;
    float root,offset; // gill and lip on the body, tail base and exposed span on fins
    static void layout() {
        attrib(0,3,sizeof(Skin),offsetof(Skin,p));
        attrib(1,3,sizeof(Skin),offsetof(Skin,n));
        attrib(2,4,sizeof(Skin),offsetof(Skin,u));
        attrib(3,2,sizeof(Skin),offsetof(Skin,root));
    }
};
struct FishMesh: Mesh<Skin> {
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

    Batch build(int id,bool small=false,bool close=false) {
        auto &s=species[id];
        auto &b=s.body;
        auto &fin=s.pectoral;
        int start=indices.size();
        float x0=b.front().x, len=s.end-x0, mid=(b.back().top+b.back().bottom)*.5f;
#ifdef FISH_TANK
        constexpr float atlasW=1024,atlasH=1536;
        constexpr V eyes[]={{88,249,16},{584,286,18},{68,792,15},{561,777,12},{67,1212,16},{554,1245,17}};
#else
        constexpr float atlasW=1536,atlasH=1024;
        constexpr V eyes[]={{132,149,19},{905,134,17},{181,493,17},{952,516,17},{132,825,18},{864,836,16}};
#endif
        // The atlas supplies the pigments on both flanks. All points, joints
        // and eye sockets are defined in one local, unit-length coordinate system.
        auto add=[&](V p,V n,float u,float v,float material,float weight=0.f) {
            vertices.push_back({(p-V{x0,mid,0})*(1/len),unit(n),u/atlasW,v/atlasH,material,weight,
                (fin.front().x-x0)/len,(p.y-.5f*(b.front().top+b.front().bottom))/len});
        };
        // Keep the two shoals inexpensive. Their eyes span only a few pixels.
        bool dense=quality==Ultra && !small && (id<5 || close);
        bool shoal=quality==Ultra && id==5 && !dense;
        const int sides=small?8:dense?36:shoal?22:28,sections=small?1:dense?5:shoal?3:4;
        int nx=(b.size()-1)*sections;
        const float fat=id==0?1.25f:id==5?1.2f:1.15f;
        for(int i=0;i<=nx;++i) {
            int k=std::min(i/sections,int(b.size())-2);
            float x=b[k].x+(b[k+1].x-b[k].x)*(i-k*sections)/sections;
            auto q=section(b,x),l=section(b,x-1),r=section(b,x+1);
            for(int j=0;j<=sides;++j) {
                cell(i,j,nx,sides);
                float a=tau*j/sides-pi*.5f, c=cosf(a), t=sinf(a);
                auto height=[&](Section h) {return .5f*(h.bottom+h.top+(h.bottom-h.top)*t);};
                float ny=2*fat*q.radius*t/(q.bottom-q.top);
                float nz=c;
                float dx=-.5f*((height(r)-height(l))*ny+fat*(r.radius-l.radius)*c*c);
                float y=height(q),z=fat*q.radius*c;
                V normal={dx,ny,nz};
                // Close the snout and peduncle. Clamp the extreme UVs inside
                // the photographed silhouette so head-on views remain solid.
                if(i==0 || i==nx) {
                    z=0; y=(q.top+q.bottom)*.5f;
                    normal={i==0?-1.f:1.f,0,0};
                }
                float u=std::max(x,x0+9);
                float v=y+(.5f*(q.top+q.bottom)-y)*.058f*t*t*t*t*(1-ease((x-x0)/(len*.35f)));
                add({x,y,z},normal,u,v,0,(i>0 && i<nx)?fabsf(c):1.f);
            }
        }
        // Eye domes with species-specific centres and iris sizes.
        if(!small || quality==Ultra) {
            auto e=eyes[id];
            auto q=section(b,e.x);
            float h=(2*e.y-q.top-q.bottom)/(q.bottom-q.top);
            float z=fat*q.radius*sqrtf(1-h*h);
            float slope=(section(b,e.x+1).radius-section(b,e.x-1).radius)*fat*.5f;
            int rings=small?3:dense?11:shoal?6:8,rays=small?8:dense?26:shoal?16:20;
            for(float side:{-1.f,1.f}) {
                V axis=unit({-slope-.17f,h*.35f,side});
                V right=unit(cross({0,1,0},axis)), down=cross(axis,right);
                V eye=V{e.x,e.y,z*side}-axis*(e.z*.18f);
                for(int i=0;i<=rings;++i) for(int j=0;j<=rays;++j) {
                    cell(i,j,rings,rays);
                    float phi=i*(pi*.58f/rings), a=j*tau/rays;
                    V local={sinf(phi)*cosf(a),sinf(phi)*sinf(a),cosf(phi)};
                    V radial=right*local.x+down*local.y;
                    V p=eye+(radial+axis*(.72f*local.z))*e.z;
                    add(p,radial*.72f+axis*local.z,local.x*atlasW,local.y*atlasH,3);
                }
            }
        }
        // Two-sided dorsal, pelvic and tail membranes. The root of each
        // membrane follows the spine while the free edge lags the stroke.
        int rows=small?12:dense?52:shoal?33:42,cols=small?4:dense?20:shoal?12:15;
        for(int i=0;i<=rows;++i) {
            float x=x0+len*(.085f+.915f*i/rows);
            auto q=section(b,x);
            float top=s.upper, bottom=s.lower;
#ifndef FISH_TANK
            if(id==0 && x>340) bottom=dense?310:322;
            if(id==2 && x<339) top=341;
            if(dense && id==2 && x>430) bottom=666;
            if(id==4 && x<354) top=675;
#endif
            for(int j=0;j<=cols;++j) {
                cell(i,j,rows,cols);
                float y=top+(bottom-top)*j/cols;
                float free=sat(std::max(q.top-y,y-q.bottom)/len*8);
                add({x,y,0},{0,(y-mid)/len*1.8f,1},x,y,1,free);
                if(quality==Ultra) {
                    // The membrane continues under the belly. Start the rays
                    // beyond its outline and fan the tail from its own root.
                    float exposed=std::max(q.top-y,y-q.bottom)/len;
                    float front=1-ease(((x-x0)/len-.09f)/.105f);
                    vertices.back().p.y+=(std::clamp(y,q.top,q.bottom)-y)*front/len;
                    vertices.back().offset=exposed;
                    vertices.back().root=(b.back().x-x0)/len;
                }
            }
        }
        // Paired pectoral fins pivot independently of the body and tail.
        int chords=dense?18:12,rays=dense?10:6;
        if(!small) for(float side:{-1.f,1.f}) {
            for(int i=0;i<=chords;++i) {
                float t=float(i)/chords, x=fin.front().x+(fin.back().x-fin.front().x)*t;
                auto f=section(fin,x),q=section(b,x);
                for(int j=0;j<=rays;++j) {
                    cell(i,j,chords,rays);
                    float y=f.top+(f.bottom-f.top)*j/rays;
                    float a=(2*y-q.top-q.bottom)/(q.bottom-q.top);
                    float z=fat*q.radius*sqrtf(std::max(0.f,1-a*a))+2;
                    add({x,y,side*z},{-.21f,a*.54f,side},x,y,2,t);
                }
            }
        }
        return {start,int(indices.size())-start};
    }
};
