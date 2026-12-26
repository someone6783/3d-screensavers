#pragma once
// Parts of a tropical sea bed that several scenes share: the bed itself, small
// corals, sponges, sea fans and whips. Everything solid is also entered in a
// World, so fish go round it. Each scene has its own shaders for them.
#include "water.hpp"

// Materials
enum Ground { Sand=0, ReefRock=1, StonyCoral=2, Sponge=3, SeaFan=4, Timber=5, Iron=6 };

inline float valueNoise(float x,float z,unsigned seed) {
    int i=int(floorf(x)), j=int(floorf(z));
    float fx=x-i, fz=z-j;
    auto h=[&](int a,int b) {return noise(unsigned(a)*73856093u^unsigned(b)*19349663u^seed);};
    float u=fx*fx*(3-2*fx), v=fz*fz*(3-2*fz);
    return lerpf(lerpf(h(i,j),h(i+1,j),u),lerpf(h(i,j+1),h(i+1,j+1),u),v);
}

struct Garden: PropMesh {
    Random rnd;
    World& world;
    explicit Garden(World& w,unsigned seed):rnd(seed),world(w) {}

    template<class F> void terrain(F height,float x0,float x1,float z0,float z1,int cols,int rows) {
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            // Closer rows near the camera, which looks along +z.
            float t=i/float(rows), z=z0+(z1-z0)*powf(t,1.4f), x=x0+(x1-x0)*j/cols, e=.06f;
            V n=unit({height(x-e,z)-height(x+e,z),2*e,height(x,z-e)-height(x,z+e)});
            add({x,height(x,z),z},n,{1,1,1},Sand);
        }
    }
    // A solid of revolution about an axis, from a profile of radius and height.
    void lathe(V at,V axis,const std::vector<std::array<float,2>>& profile,int sides,V color,float mat,
               float wobble=0,float seed=0,float sway=0) {
        V u=unit(cross(axis,fabsf(axis.y)<.9f?V{0,1,0}:V{1,0,0})), w=cross(axis,u);
        const int rows=int(profile.size())-1;
        float ph=rnd(0,tau), ph2=rnd(0,tau), total=0, along=0;
        for(int i=0;i<rows;++i) total+=hypotf(profile[i+1][0]-profile[i][0],profile[i+1][1]-profile[i][1]);
        for(int i=0;i<=rows;++i) {
            auto &p=profile[i], &a=profile[std::max(0,i-1)], &b=profile[std::min(rows,i+1)];
            if(i) along+=hypotf(p[0]-a[0],p[1]-a[1]);
            float dr=b[0]-a[0], dy=b[1]-a[1];
            for(int j=0;j<=sides;++j) {
                cell(i,j,rows,sides);
                float g=tau*j/sides, k=1+wobble*(sinf(g*3+ph)*.5f+sinf(g*5+ph2)*.3f+sinf(g*2+ph2)*.4f);
                V radial=u*cosf(g)+w*sinf(g);
                add(at+radial*(p[0]*k)+axis*p[1],radial*dy-axis*dr,color,mat,sway*std::max(0.f,p[1]),
                    std::min(.74f,along/total),j/float(sides),seed);
            }
        }
    }
    V coralColor() {
        const V colors[]={{.62f,.45f,.20f},{.36f,.50f,.22f},{.45f,.27f,.55f},{.85f,.42f,.42f},{.78f,.66f,.46f},{.42f,.44f,.34f}};
        return colors[std::min(5,int(rnd()*6))]*rnd(.8f,1.15f);
    }
    // out: which way the surface it grows on faces.
    void lump(V p,float r,V out={0,1,0}) {
        int first=vertices.size();
        p=p+out*(r*.22f);
        boulder(p,{r,r*rnd(.6f,.85f),r*rnd(.85f,1.1f)},coralColor(),StonyCoral,rnd,r>.3f?14:9,.45f);
        float seed=rnd();
        for(size_t i=first;i<vertices.size();++i) {vertices[i].a0=0; vertices[i].a1=0; vertices[i].a2=0; vertices[i].a3=seed;}
        if(r>.14f) world.ball(p,r*.9f);
    }
    void sponge(V p,float h) {
        const V colors[]={{.85f,.30f,.06f},{.55f,.22f,.62f},{.90f,.68f,.12f},{.75f,.16f,.20f}};
        V c=colors[std::min(3,int(rnd()*4))];
        int n=2+int(rnd()*4);
        for(int k=0;k<n;++k) {
            float a=rnd(0,tau), l=h*rnd(.55f,1.f), r=l*rnd(.13f,.19f);
            V axis=unit(V{cosf(a)*.28f,1,sinf(a)*.28f}), foot=p+V{cosf(a)*r*1.2f,-.03f,sinf(a)*r*1.2f};
            lathe(foot,axis,{{r*.7f,0},{r*.95f,l*.4f},{r*1.05f,l*.85f},{r*1.02f,l},{r*.8f,l*1.01f},{r*.66f,l*.9f},{r*.5f,l*.5f}},12,c,Sponge,.05f,rnd());
            if(l>.3f) world.capsule(foot,foot+axis*l,r,r);
        }
    }
private:
    void twig(V p,V dir,V side,float len,float r,float base,float size,int depth,V color,float seed) {
        V e=p+dir*len;
        auto sway=[&](V q) {return std::max(0.f,q.y-base)/size*.28f*sqrtf(size);};
        tube(p,mix(p,e,.5f)+side*(len*rnd(-.12f,.12f)),e,[&](float t){return r*(1-.3f*t);},2,3,color,SeaFan,sway(p),sway(e),seed);
        if(!depth) return;
        int n=depth>3?3:2;
        for(int k=0;k<n;++k) {
            float a=(n==3?(k-1)*.62f:(k?.42f:-.42f))+rnd(-.16f,.16f);
            V d=unit(dir*cosf(a)+side*sinf(a)+V{0,.12f,0});
            twig(e,d,unit(cross(cross(d,side),d)),len*rnd(.72f,.9f),r*.72f,base,size,depth-1,color,seed);
        }
    }
public:
    // A sea fan spreads in one plane, across the current.
    void fan(V p,float size,V side) {
        const V colors[]={{.60f,.18f,.50f},{.85f,.30f,.12f},{.85f,.62f,.16f},{.70f,.10f,.18f}};
        V c=colors[std::min(3,int(rnd()*4))];
        twig(p-V{0,.04f,0},unit(V{side.x*.1f,1,side.z*.1f}),side,size*.24f,size*.022f,p.y,size,5,c,rnd());
    }
    void whips(V p,float h) {
        V c=rnd()<.5f?V{.80f,.34f,.10f}:V{.70f,.62f,.30f};
        int n=4+int(rnd()*6);
        float seed=rnd();
        for(int k=0;k<n;++k) {
            V d={rnd(-.35f,.35f),1,rnd(-.35f,.35f)};
            float l=h*rnd(.6f,1.f);
            tube(p,p+d*(l*.5f)+V{rnd(-.1f,.1f),0,rnd(-.1f,.1f)},p+d*l+V{rnd(-.2f,.2f),0,rnd(-.2f,.2f)},
                 [](float t){return .013f*(1-.5f*t);},7,4,c,SeaFan,0,l*.35f,seed);
        }
    }
};
