#pragma once
#include "../3d/mesh.hpp"

// An overhanging tree's canopy is visible as a soft reflection. Build a
// single low-resolution sky mask at startup and refract it on the GPU.
struct Canopy {
    static constexpr int w=768,h=256;
    std::vector<unsigned char> data;
    unsigned sequence=6194;
    float rnd() {return noise(sequence++);}
    void mark(V p,float r,float f) {
        for(int j=std::max(0,int(p.y-r));j<=std::min(h-1,int(p.y+r));++j)
        for(int i=std::max(0,int(p.x-r));i<=std::min(w-1,int(p.x+r));++i) {
            float dx=i-p.x,dy=j-p.y;
            if(dx*dx+dy*dy<=r*r) data[j*w+i]=std::min(data[j*w+i],(unsigned char)(f*255));
        }
    }
    void twig(V p,float a,float len,int n) {
        V dir={cosf(a),sinf(a),0},q=p+dir*len;
        for(int j=0;j<int(len*1.5f);++j) mark(p+dir*(j*.66f),n*.68f,.015f);
        if(n<=2) {
            for(int j=0;j<32;++j) {
                float v=rnd()*tau,r=rnd()*17;
                V leaf=q+V{cosf(v),sinf(v),0}*r;
                mark(leaf,1.1f+3.7f*rnd(),rnd()*.18f);
            }
        }
        if(n>0) {
            twig(q,a-.13f-.67f*rnd(),len*.73f,n-1);
            twig(q,a+.18f+.63f*rnd(),len*.72f,n-1);
            twig(q,a-.18f+.36f*rnd(),len*.63f,n-1);
        }
    }
    Canopy():data(w*h) {
        for(int i=0;i<w*h;++i) {
            float x=float(i%w)/w, y=float(i/w)/h;
            float s=.23f+.30f*cosf(10*x-y*3.1f)+.073f*cosf(17*y+x*4)+.19f*sinf(x*14+y*6.6f);
            data[i]=sat(s+.57f*powf(fabsf(y*2-1),2))*255;
        }
        twig({48,-32,0},.61f,72,4);
        twig({364,-49,0},2.45f,58,4);
        twig({737,-24,0},2.31f,71,4);
        twig({784,238,0},3.21f,63,4);
        twig({306,289,0},4.62f,50,3);
        for(int k=0;k<3;++k) {
            auto prev=data;
            for(int y=1;y<h-1;++y) for(int x=1;x<w-1;++x) {
                int i=y*w+x;
                data[i]=(4*prev[i]+prev[i-1]+prev[i+1]+prev[i-w]+prev[i+w])/8;
            }
        }
        GLuint texture;
        glActiveTexture(GL_TEXTURE4);
        glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_2D,texture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8,w,h,0,GL_RED,GL_UNSIGNED_BYTE,data.data());
    }
};

struct Pad {
    V anchor;
    float x,y,u,v;
    float angle,phase,kind,level;
    static void layout() {
        attrib(0,3,sizeof(Pad),offsetof(Pad,anchor));
        attrib(1,4,sizeof(Pad),offsetof(Pad,x));
        attrib(2,4,sizeof(Pad),offsetof(Pad,angle));
    }
};

struct Lilies:Mesh<Pad> {
    float aspect;
    unsigned id=0;
    void pad(int kind,float x,float y,float radius,float rotation) {
        ++id;
        float scale=std::clamp(aspect/3.36f,.57f,1.f);
        V centre={(x-.5f)*aspect,y-.5f,radius*scale};
        float phase=noise(id+611)*tau;
        // Padded UVs prevent colour bleeding between neighbouring flowers.
        constexpr float rect[][4]={
            {9,7,509,479},{517,7,1008,479},{1013,7,1524,479},
            {3,484,507,1002},{509,482,1017,1002},{1018,496,1533,1003}
        };
        auto r=rect[kind];
        for(int i=0;i<=10;++i)for(int j=0;j<=10;++j) {
            cell(i,j,10,10);
            float u=i*.1f, v=j*.1f;
            vertices.push_back({centre,u*2-1,v*2-1,(r[0]+u*(r[2]-r[0]))/1536,
                (r[1]+v*(r[3]-r[1]))/1024,rotation,phase,float(kind),.002f*id});
        }
    }
    explicit Lilies(float w):aspect(w) {
        // Banks of lily pads at opposite corners leave room for fish on
        // both displays. The small groups are anchored near the far edge.
        pad(0,.003,.179,.121,2.73); pad(2,.056,.067,.104,-.72);
        pad(1,.084,.184,.091,-2); pad(0,.111,.042,.128,2.16);
        pad(1,.037,.271,.067,.79); pad(2,.136,.132,.061,1.7);
        pad(0,.152,.047,.049,4.65);pad(0,.01,.325,.050,2.15);
        pad(1,.063,.321,.038,.38);pad(2,.189,.037,.030,.67);
        pad(2,.967,.841,.140,1.34);pad(0,.936,.754,.109,5.06);
        pad(1,.888,.919,.107,1.15);pad(0,.982,.668,.122,4.63);
        pad(0,.933,.967,.089,3.92);pad(2,.905,.785,.057,1.63);
        pad(1,.975,.544,.057,2.41);pad(1,.998,.876,.067,2.45);
        pad(0,.852,.984,.068,1.63);pad(2,.885,.772,.045,3.12);
        pad(0,.552,.006,.082,2.5);pad(2,.517,.028,.053,-1.7);
        pad(1,.569,.081,.044,.59);pad(0,.578,.012,.026,-.38);
        pad(0,.323,.971,.090,1.12);pad(2,.281,.955,.072,2.01);
        pad(1,.308,.914,.049,3.12);pad(0,.345,.938,.038,3.9);
        pad(3,.054,.169,.086,.32);pad(4,.128,.095,.045,-1.09);
        pad(5,.953,.814,.092,.93);pad(3,.906,.882,.058,1.21);
        pad(4,.296,.953,.055,.94);
    }
};
