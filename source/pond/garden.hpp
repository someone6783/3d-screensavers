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

// Lily pads and blossoms, modelled leaf by leaf and petal by petal around
// anchored stems. Local positions are in units of the plant's radius.
struct Pad {
    V anchor;               // where it floats, and its radius
    V at;                   // z is upwards, unlike in the pond
    V normal;
    float u,v,kind,phase;   // round the leaf or across the petal; out from the centre
    static void layout() {
        attrib(0,3,sizeof(Pad),offsetof(Pad,anchor));
        attrib(1,3,sizeof(Pad),offsetof(Pad,at));
        attrib(2,3,sizeof(Pad),offsetof(Pad,normal));
        attrib(3,4,sizeof(Pad),offsetof(Pad,u));
    }
};

struct Lilies:Mesh<Pad> {
    float aspect;
    std::vector<V> shelters;
    Batch leaves{0,0},flowers{0,0};
    static constexpr float layer=.013f;   // between leaves that overlap
    std::vector<int> levels;
    struct Bloom {V centre; int kind; float turn; unsigned id;};
    std::vector<Bloom> blooms;
    unsigned id=0;
    // Kinds 0 to 2 are leaves, 3 to 5 blossoms, 6 stamens and 7 the shade
    // under a blossom.
    void pad(int kind,float x,float y,float radius,float rotation) {
        ++id;
        float scale=std::clamp(sqrtf(aspect/3.36f),.38f,1.f);
        V centre={(x-.5f)*aspect,y-.5f,radius*scale};
        // Keep a clump together on wide screens, especially its blossom.
        if(x<.2f || x>.8f) centre.x=std::copysign(aspect*.5f-std::min(x,1-x)*std::min(aspect,3.4f),x-.5f);
        if(kind<3) {
            int level=0;
            for(size_t i=0;i<shelters.size();++i) {
                V d=shelters[i]-centre;
                float reach=(shelters[i].z+centre.z)*1.04f;
                if(d.x*d.x+d.y*d.y<reach*reach) level=std::max(level,levels[i]+1);
            }
            shelters.push_back(centre); levels.push_back(level);
            leaf(centre,kind,rotation,level*layer/centre.z);
        } else blooms.push_back({centre,kind,rotation,id});
    }
    void leaf(V centre,int kind,float turn,float base) {
        const float phase=noise(id+611)*tau, notch=.13f+.12f*noise(id+90);
        constexpr int rings=9,sides=64;
        auto shape=[&](float r,float s) {
            // The cut runs from the stem to the rim, where the lobes round off.
            float open=notch*(1-expf(-r*9))*(1+1.3f*powf(r,9));
            float a=open+(tau-2*open)*s;
            float wave=.030f*sinf(3*a+phase)+.018f*sinf(7*a-phase*2)+.008f*sinf(17*a+phase);
            float R=r*(1+.55f*wave*r*r);
            float rim=ease((r-.80f)/.2f);
            float z=base+.05f*r*r+wave*.9f*r*r+rim*(.030f+.05f*sinf(2*a+phase*3))
                   -.012f*cosf(a*17)*r*(1-r*.5f)*ease(r*5);  // the ribs stand proud below, so furrows show above
            return V{R*cosf(a+turn),R*sinf(a+turn),z};
        };
        for(int i=0;i<=rings;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rings,sides);
            float r=powf(float(i)/rings,.8f), s=float(j)/sides, q=std::clamp(r,.03f,1.f);
            float s0=std::max(0.f,s-.004f), s1=std::min(1.f,s+.004f);
            V n=cross(shape(q+.01f,s)-shape(q-.01f,s),shape(q,s1)-shape(q,s0));
            vertices.push_back({centre,shape(r,s),unit(n.z<0?n*(-1):n),s,r,float(kind),phase});
        }
    }
    void petal(V centre,float stand,int kind,float turn,float len,float width,float lift,float curl,float base,float phase) {
        constexpr int rows=9,cols=6;
        V out={cosf(turn),sinf(turn),0}, side={-out.y,out.x,0};
        auto shape=[&](float t,float u) {
            float w=width*powf(sinf(pi*std::min(1.f,.14f+.84f*powf(t,1.12f))),.70f);
            // Stands up from the centre, then opens outwards; cupped across.
            float reach=len*(t*cosf(lift)+.18f*t*t), rise=len*(sinf(lift)*(t-curl*t*t));
            float cup=(.34f*w)*u*u*(1.2f-.5f*t);
            return out*(base+reach-cup*sinf(lift))+side*(u*w)+V{0,0,stand+rise+cup};
        };
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=float(i)/rows,u=2.f*j/cols-1;
            V n=cross(shape(t+.01f,u)-shape(t-.01f,u),shape(t,u+.02f)-shape(t,u-.02f));
            vertices.push_back({centre,shape(t,u),unit(n.z<0?n*(-1):n),u,t,float(kind),phase});
        }
    }
    void bloom(const Bloom& b) {
        const float phase=noise(b.id+611)*tau;
        int top=0; // it stands above the leaves around it
        for(size_t i=0;i<shelters.size();++i) {
            V d=shelters[i]-b.centre;
            float reach=shelters[i].z+b.centre.z;
            if(d.x*d.x+d.y*d.y<reach*reach) top=std::max(top,levels[i]+1);
        }
        const float stand=top*layer/b.centre.z+.06f;
        // Its shade on the leaves and water below.
        for(int i=0;i<=1;++i) for(int j=0;j<=24;++j) {
            cell(i,j,1,24);
            float a=tau*j/24;
            vertices.push_back({b.centre,{cosf(a)*i*1.06f+.10f,sinf(a)*i*1.06f+.13f,stand+.01f},{0,0,1},0,float(i),7,phase});
        }
        // Four whorls, the outer ones wide open.
        struct Whorl {int n; float len,width,lift,curl,base;};
        constexpr Whorl whorls[]={{10,.84f,.250f,.20f,.50f,.10f},{9,.75f,.235f,.50f,.42f,.095f},
                                  {8,.62f,.200f,.80f,.33f,.09f},{7,.45f,.150f,1.02f,.22f,.10f}};
        unsigned s=b.id*97;
        for(int k=0;k<4;++k) for(int i=0;i<whorls[k].n;++i) {
            auto& w=whorls[k];
            float a=b.turn+(i+.5f*(k&1)+.23f*k)*tau/w.n+(noise(++s)-.5f)*.12f;
            petal(b.centre,stand,b.kind,a,w.len*(.93f+.13f*noise(s+400)),w.width,w.lift+(noise(s+800)-.5f)*.12f,w.curl,w.base,phase);
        }
        // The crown at the middle, with the stamens round it.
        for(int i=0;i<=4;++i) for(int j=0;j<=16;++j) {
            cell(i,j,4,16);
            float a=tau*j/16, f=i/4.f, r=.17f*sinf(f*pi*.5f);
            vertices.push_back({b.centre,{cosf(a)*r,sinf(a)*r,stand+.20f*cosf(f*pi*.5f)},
                                unit({cosf(a)*f,sinf(a)*f,1.1f-f}),0,.35f+.4f*(1-f),6,phase});
        }
        for(int i=0;i<58;++i) {
            float a=i*2.4f, r=.05f+.125f*sqrtf((i+.5f)/58), h=.34f+.17f*noise(s+i)-.6f*r;
            V d={cosf(a),sinf(a),0}, side={-d.y,d.x,0};
            V p=d*r+V{0,0,stand}, q=d*(r*1.42f)+V{0,0,stand+h};
            for(int m=0;m<=2;++m) for(int j=0;j<=1;++j) {
                cell(m,j,2,1);
                float t=m*.5f;
                vertices.push_back({b.centre,mix(p,q,t)+side*((j*2-1)*(.012f+.010f*t)),unit(V{0,0,1}+d*.4f+side*(.6f*(j*2-1))),
                                    j*2.f-1,t,6,phase});
            }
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
        if(aspect>3.7f) {
            pad(1,.672,.964,.089,1.8);pad(0,.655,.88,.073,-1.1);
            pad(2,.693,.909,.062,.36);pad(1,.64,.81,.052,2.03);
            pad(3,.668,.921,.058,-1.3);
        }
        pad(3,.054,.169,.086,.32);pad(4,.128,.095,.045,-1.09);
        pad(5,.953,.814,.092,.93);pad(3,.906,.882,.058,1.21);
        pad(4,.296,.953,.055,.94);
        leaves={0,int(indices.size())};
        for(auto& b:blooms) bloom(b);
        flowers={leaves.count,int(indices.size())-leaves.count};
    }
};
