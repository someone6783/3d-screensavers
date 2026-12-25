#pragma once
#include "mesh.hpp"

// Voxelise the generated habitat once, while the mesh is still on the CPU.
// Mark all corners of every cell touched by a triangle's bounds. This keeps
// even thin twigs and overhanging plates in the field, with open water on
// either side. Extra padding accounts for the vertex shader's displacement.
struct Clearance {
    struct Sample {float gap; V normal;};
    V origin{};
    int nx=0,ny=0,nz=0;
    float pitch=1;
    std::vector<float> field;

    // Squared Euclidean distance transform along one grid line. Each input
    // contributes a parabola. Keep the lower envelope in order of crossover.
    struct Line {
        std::vector<int> index;
        std::vector<float> start,value;
        explicit Line(int n):index(n),start(n),value(n) {}
        void transform(float *line,int stride,int n) {
            int k=-1;
            for(int i=0;i<n;++i) {
                float d=line[i*stride];
                if(d>=1.e8f) continue;
                float cut=0;
                while(k>=0) {
                    int j=index[k];
                    cut=.5f*(i+j+(d-value[k])/(i-j));
                    if(cut>start[k]) break;
                    --k;
                }
                ++k;
                index[k]=i; value[k]=d; start[k]=k?cut:-1.e8f;
            }
            if(k<0) return;
            int j=0;
            for(int i=0;i<n;++i) {
                while(j<k && start[j+1]<i) ++j;
                float dx=i-index[j];
                line[i*stride]=value[j]+dx*dx;
            }
        }
    };
    template<class Habitat> void build(const Habitat &mesh,V lo,V hi,float spacing) {
        origin=lo; pitch=spacing;
        V span=(hi-lo)*(1/pitch);
        nx=2+int(span.x); ny=2+int(span.y); nz=2+int(span.z);
        field.assign(nx*ny*nz,1.e8f);
        for(size_t i=0;i<mesh.indices.size();i+=3) {
            auto vertex=[&](int j)->const auto& {return mesh.vertices[mesh.indices[i+j]];};
            V a=vertex(0).p,b=vertex(1).p,c=vertex(2).p;
            float pad=mesh.sway(vertex(0));
            V margin={pad,0,pad};
            V p=(V{std::min({a.x,b.x,c.x}),std::min({a.y,b.y,c.y}),std::min({a.z,b.z,c.z})}-margin-lo)*(1/pitch);
            V q=(V{std::max({a.x,b.x,c.x}),std::max({a.y,b.y,c.y}),std::max({a.z,b.z,c.z})}+margin-lo)*(1/pitch);
            int x0=std::max(0,int(p.x)),x1=std::min(nx-1,int(q.x)+1);
            if(x1<x0) continue;
            for(int z=std::max(0,int(p.z));z<=std::min(nz-1,int(q.z)+1);++z)
            for(int y=std::max(0,int(p.y));y<=std::min(ny-1,int(q.y)+1);++y) {
                auto row=field.data()+(z*ny+y)*nx;
                std::fill(row+x0,row+x1+1,0.f);
            }
        }
        Line line(std::max({nx,ny,nz}));
        for(int z=0;z<nz;++z) {
            auto slice=field.data()+z*ny*nx;
            for(int y=0;y<ny;++y) line.transform(slice+y*nx,1,nx);
            for(int x=0;x<nx;++x) line.transform(slice+x,nx,ny);
        }
        for(int i=0;i<nx*ny;++i) line.transform(field.data()+i,nx*ny,nz);
        for(float &d:field) d=sqrtf(d)*pitch;
    }

    Sample at(V p) const {
        V a=(p-origin)*(1/pitch);
        int x=std::clamp(int(a.x),0,nx-2),y=std::clamp(int(a.y),0,ny-2),z=std::clamp(int(a.z),0,nz-2);
        auto row=field.data()+(z*ny+y)*nx+x;
        float u=sat(a.x-x),v=sat(a.y-y),w=sat(a.z-z);
        auto plane=[&](const float *s) {
            float dx=s[1]-s[0],dx1=s[nx+1]-s[nx];
            float b=s[0]+u*dx,dy=s[nx]+u*dx1-b;
            return V{b+v*dy,dx+v*(dx1-dx),dy};
        };
        V front=plane(row),back=plane(row+nx*ny),q=mix(front,back,w);
        return {q.x,unit({q.y,q.z,back.x-front.x})};
    }
};
