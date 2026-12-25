#pragma once
#include "../3d/mesh.hpp"

// Small tile of tumbled river gravel. Compute the nearest two irregular
// pebbles once on startup, leaving a single mipmapped lookup per fragment.
static void gravelTexture() {
    constexpr int n=512, pitch=16,m=n/pitch;
    std::vector<unsigned char> tex(n*n*4);
    for(int i=0;i<n*n;++i) {
        float x=(i%n)/float(pitch),y=(i/n)/float(pitch);
        float a=99,b=99,nx=0,ny=0;
        unsigned stone=0;
        for(int j=int(y)-1;j<=int(y)+1;++j) for(int k=int(x)-1;k<=int(x)+1;++k) {
            unsigned id=(k&(m-1))+m*(j&(m-1));
            float u=x-(k+.12f+.76f*noise(id+9)),v=y-(j+.12f+.76f*noise(id+2016));
            float dist=(u*u+v*v)*(.79f+.44f*noise(id+1402));
            if(dist<a) {b=a;a=dist;stone=id;nx=u;ny=v;}
            else b=std::min(b,dist);
        }
        float d=ease((b-a)*6.5f);
        float w=noise(stone+8018);
        V hue=w<.16f?V{.46f,.35f,.27f}:w<.26f?V{.46f,.46f,.40f}:w<.6f?V{.86f,.71f,.52f}:V{.97f,.88f,.72f};
        V c=hue*((.63f+.45f*noise(stone+721))*(.63f+.37f*d)*(.99f-.27f*ny-.145f*nx-.146f*a)*(.93f+.12f*noise(i)));
        tex[4*i]=sat(c.x)*255; tex[4*i+1]=sat(c.y)*255; tex[4*i+2]=sat(c.z)*255;tex[4*i+3]=255;
    }
    texture(6,n,n,tex.data(),true);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
}

struct GardenVertex {
    V p,n,color; float type,u,v;
    static void layout() {
        attrib(0,3,sizeof(GardenVertex),offsetof(GardenVertex,p));
        attrib(1,3,sizeof(GardenVertex),offsetof(GardenVertex,n));
        attrib(2,4,sizeof(GardenVertex),offsetof(GardenVertex,color));
        attrib(3,2,sizeof(GardenVertex),offsetof(GardenVertex,u));
    }
};
struct Habitat : Mesh<GardenVertex> {
    unsigned seed=913;
    float rand(float a=0,float b=1) {return a+noise(++seed)*(b-a);}
    static float floorY(float x,float z) {
        return .403f+.006f*sinf(x*13+z*4)+.004f*sinf(x*21-z*15)-.023f*ease((fabsf(x)-.65f)*1.7f);
    }
    void stone(V p,V radii,V c,int m,bool stoneAir=false) {
        float angle=rand(0,tau), ct=cosf(angle),st=sinf(angle);
        for(int j=0;j<=m;++j)for(int i=0;i<=2*m;++i) {
            cell(j,i,m,m*2);
            float a=pi*i/m,b=pi*j/m;
            V n={cosf(a)*sinf(b),-cosf(b),sinf(a)*sinf(b)};
            float f=stoneAir?1:1+.099f*sinf(n.x*6+angle)*cosf(n.y*4+n.z*3);
            V d={n.x*radii.x,n.y*radii.y,n.z*radii.z};
            V q={d.x*ct-d.z*st,d.y,d.z*ct+d.x*st};
            V h={n.x/radii.x,n.y/radii.y,n.z/radii.z};
            V normal=unit({h.x*ct-h.z*st,h.y,h.z*ct+h.x*st});
            vertices.push_back({p+q*f,normal,c,stoneAir?4.f:1.f,0,0});
        }
    }
    void leaf(V root,V axis,float len,float width,float bend,V col,bool grass) {
        int rows=grass?7:12,cols=grass?2:6;
        float phase=rand(0,tau),twist=rand(-.78f,.78f);
        for(int i=0;i<=rows;++i) {
            float t=float(i)/rows;
            V centre=root+V{0,-len*t,0}+axis*(t*t*bend*len)+ring(phase)*(.032f*len*sinf(pi*t));
            V up=unit(V{0,-1,0}+axis*(2*t*bend));
            V across=unit(cross(up,ring(phase+t*twist)));
            V normal=unit(cross(across,up));
            float w=width*(grass?(.85f+.20f*sinf(pi*t))*(1-powf(t,4.f)):powf(fabsf(sinf(pi*t)),.71f));
            for(int j=0;j<=cols;++j) {
                cell(i,j,rows,cols);
                float u=j*2.f/cols-1;
                V p=centre+across*(u*w)+normal*(w*u*u*(.35f+.08f*sinf(t*22+phase)));
                V n=unit(normal-across*(u*.63f));
                vertices.push_back({p,n,col,grass?3.f:2.f,u,t});
            }
        }
    }
    void tuft(V p,float len,float w,V tint,int blades,bool grass=false) {
        for(int k=0;k<blades;++k) {
            V axis=ring(2.4f*k);
            V start=p+axis*rand(.001f,len*.155f);
            leaf(start,axis,len*rand(.47f,1.08f),w*rand(.68f,1.13f),rand(.1f,.86f),tint*rand(.60f,1.22f),grass);
        }
    }
    void wood(V a,V end,V bow,float radius,int depth) {
        V dir=unit(end-a),side=unit(cross(dir,{0,0,1})),front=cross(dir,side);
        auto branch=[&](float t) {
            return mix(a,end,t)+bow*(4*t*(1-t))+side*(.26f*radius*sinf(t*14));
        };
        for(int i=0;i<=16;++i) for(int j=0;j<=10;++j) {
            cell(i,j,16,10);
            float t=i/16.f,b=tau*j/10;
            V n=side*sinf(b)+front*cosf(b);
            float r=radius*powf(1-t,.74f)*(1+.16f*sinf(3*b+t*8)+.18f*cosf(5*b-t*5));
            vertices.push_back({branch(t)+n*r,n,{.41f,.237f,.132f},5,j/10.f,t});
        }
        if(depth>0) for(int i=1;i<=3;++i) {
            V p=branch(i*.21f);
            V q=p+((end-a)+side*rand(-.34f,.34f)+front*rand(-.15f,.15f))*.54f;
            wood(p,q,bow*rand(-.7f,.7f),radius*rand(.29f,.57f),depth-1);
        }
    }
    void build(float width) {
        vertices.reserve(98000);indices.reserve(500000);
        constexpr int rows=19,cols=118;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float z=3.22f+2.05f*i/rows,x=(j*2.f/cols-1)*2.25f*width;
            vertices.push_back({{x,floorY(x,z),z},{0,-1,0},{1,1,1},0,0,0});
        }
        V light={.54f,.76f,.11f}, green={.155f,.535f,.15f}, ruby={.71f,.214f,.073f};
        for(float side:{-1.f,1.f}) {
            float x=side*width;
            wood({1.52f*x,.421f,4.55f},{.71f*x,.227f,4.69f},{-.073f*x,-.105f,.033f},.071f,2);
            wood({1.27f*x,.40f,4.39f},{1.68f*x,.036f,4.50f},{.065f*x,-.08f,.03f},.041f,1);
            for(int k=0;k<14;++k) {
                float t=k/13.f;
                V p={x*(.62f+1.18f*t),.407f,rand(4.09f,4.36f)};
                float r=(.049f+.129f*t)*rand(.72f,1.28f);
                stone(p,{r*1.36f,r*rand(.92f,1.5f),r},mix({.224f,.21f,.185f},{.39f,.37f,.316f},rand()),8);
            }
            for(int i=0;i<5;++i) {
                tuft({x*(1.5f+i*.087f),.406f,4.40f},rand(.43f,.84f),.012f,i%2?light:green,14,true);
            }
            tuft({x*1.504f,.389f,4.22f},.431f,.052f,green,17);
            tuft({x*1.357f,.395f,4.15f},.31f,.038f,ruby,12);
            tuft({x*1.188f,.405f,4.04f},.23f,.036f,light,15);
            tuft({x*.78f,.414f,4.22f},.151f,.028f,green,16);
            for(int i=0;i<22;++i) {
                V p={x*rand(.534f,1.62f),.409f,rand(3.86f,4.04f)};
                p.y=floorY(p.x,p.z)+.012f;
                tuft(p,rand(.044f,.123f),.005f,rand()>.55f?light:green,10,true);
            }
            V air={x*.956f,.388f,4.46f};
            stone(air,{.048f,.022f,.048f},{.23f,.29f,.28f},9,true);
        }
        for(int i=0;i<174;++i) {
            float x=rand(-1.84f,1.84f)*width,z=rand(3.61f,5.11f);
            float r=rand(.006f,.023f);
            stone({x,floorY(x,z),z},{r*1.34f,r*.69f,r},mix({.19f,.16f,.13f},{.77f,.69f,.51f},rand()),4);
        }
    }
};
