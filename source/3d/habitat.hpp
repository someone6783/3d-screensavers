#pragma once
#include "mesh.hpp"

// The reef is generated once, then kept in a static vertex buffer. Small
// branches and soft tissue move in the vertex shader with the water current.
struct Stone {
    V p;
    int16_t nx,ny,nz;
    uint8_t r,g,b,material;
    uint16_t growth;
    static void layout() {
        attrib(0,3,sizeof(Stone),offsetof(Stone,p));
        attrib(1,3,sizeof(Stone),offsetof(Stone,nx),GL_SHORT);
        attrib(2,4,sizeof(Stone),offsetof(Stone,r),GL_UNSIGNED_BYTE);
        attrib(3,1,sizeof(Stone),offsetof(Stone,growth),GL_UNSIGNED_SHORT);
    }
};
struct Habitat : Mesh<Stone> {
    enum Type { Sand, Limestone, Staghorn, Sponge, Anemone, Plate, Colony };
    std::vector<V> sites;
    static float sway(const Stone& v) {return v.material==Anemone?.027f:0.f;}
    unsigned seed=163855;
    float rnd() {return noise(++seed);}
    float between(float a,float b) {return a+rnd()*(b-a);}
    void add(V p,V n,V c,Type material,float grow=0) {
        n=unit(n);
        vertices.push_back({p,int16_t(n.x*32767),int16_t(n.y*32767),int16_t(n.z*32767),
            uint8_t(sat(c.x)*255),uint8_t(sat(c.y)*255),uint8_t(sat(c.z)*255),
            uint8_t(material),uint16_t(sat(grow)*65535)});
    }
    void seabed(float width) {
        auto floor=[](float x,float z) {
            return .605f+.029f*sinf(3*x+2*z)+.018f*sinf(9*z-2*x)+.012f*cosf(x*8+z*4);
        };
        float slope=std::max(.48f,1.04f*width+.17f);
        // Rows spread out with distance until the sand is lost in blue.
        int cols=std::max(48,int(80*slope));
        constexpr int rows=72;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float z=1.95f*powf(8.2f,i/float(rows)),x=(2.f*j/cols-1)*slope*z;
            float dx=floor(x-.01f,z)-floor(x+.01f,z);
            float dz=floor(x,z-.01f)-floor(x,z+.01f);
            add({x,floor(x,z),z},{-dx,-.02f,-dz},{.84f,.79f,.65f},Sand);
        }
    }
    // Clusters of encrusting coral. Each polyp is a small raised cup with a
    // darker centre. They grow along the outward normal of the reef.
    void colony(V centre,V axis,float size,V color) {
        V u=unit(cross(axis,V{1,0,0})),v=cross(axis,u);
        float turn=rnd()*tau;
        for(int k=0;k<17;++k) {
            float d=sqrtf(k/17.f);
            float angle=turn+2.4f*k;
            V radial=u*cosf(angle)+v*sinf(angle);
            V base=centre+radial*size*d;
            V n=unit(axis+radial*(.38f*d));
            float r=size*between(.128f,.237f);
            float h=r*between(1.08f,2.04f);
            V c=color*between(.75f,1.15f);
            for(int i=0;i<=3;++i) for(int j=0;j<=6;++j) {
                cell(i,j,3,6);
                float a=tau*j/6;
                V tangent=u*cosf(a)+v*sinf(a);
                V p=base+tangent*r*(i==3?0.f:i==2?.77f:1.f)+n*h*(i==0?-1.35f:i==2?1.f:.67f);
                V tint=i==0?c*.19f:i==3?c*.35f:i==2?mix(c,{1,.84f,.62f},.39f):c;
                add(p,i<2?tangent:n,tint,Colony);
            }
        }
    }
    void rock(V pos,V radius,V color,int rings=10) {
        int sides=rings*2;
        float phi=rnd()*tau;
        auto surface=[&](float u,float v) {
            float a=tau*u,b=pi*v;
            V n={cosf(a)*sinf(b),-cosf(b),sinf(a)*sinf(b)};
            float h=1+.084f*sinf(n.x*5+n.z*3+phi)*cosf(n.y*7+2*n.x)
                     +.041f*cosf(n.z*11+5*n.y+phi)*sinf(8*n.x-4*n.y)+.021f*sinf(17*n.x+14*n.z);
            return pos+V{radius.x*n.x,radius.y*n.y,radius.z*n.z}*h;
        };
        for(int i=0;i<=rings;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rings,sides);
            float v=i/float(rings),u=j/float(sides);
            V p=surface(u,v);
            float s=std::clamp(v,.001f,.999f);
            V n=cross(surface(u,s+.002f)-surface(u,s-.002f),surface(u+.002f,s)-surface(u-.002f,s));
            if(dot(n,p-pos)<0)n=n*(-1);
            float ao=between(.86f,1.12f)*(1.12f-.6f*v);
            add(p,n,color*ao,Limestone);
        }
        if(pos.z<3.4f && radius.x>.09f && pos.y<.58f) {
            constexpr V colors[]={{.87f,.44f,.16f},{.28f,.72f,.47f},{.55f,.28f,.54f},
                {.71f,.23f,.24f},{.41f,.63f,.23f},{.9f,.62f,.27f}};
            for(int i=0;i<(rings>10?6:2);++i) {
                V p=surface(between(.48f,1.04f),between(.02f,.50f));
                if(p.y>p.z*.32f || fabsf(p.x)>p.z*1.08f) continue;
                V n=unit(p-pos);
                colony(p-n*.006f,n,std::min(.049f,radius.x*.27f),colors[seed%6]);
            }
        }
    }
    // A bending tapered tube along a quadratic centreline. A second set of
    // inward rings makes the top of the sponges hollow.
    void tube(V root,V end,V curve,float base,float tip,V shade,V highlight,Type type,float offset=0) {
        bool sponge=type==Sponge, soft=type==Anemone;
        int sides=sponge?18:soft?7:5, rows=sponge?8:soft?7:3;
        V axis=unit(end-root);
        V x=unit(cross(axis,fabsf(axis.x)<.94f?V{1,0,0}:V{0,0,1})), z=cross(axis,x);
        for(int i=0;i<=rows;++i) {
            float t=std::min(1.f,i/float(rows-(sponge?4:1)));
            float r=base*(1-t)+tip*t, ofs=0;
            float glow=t*t;
            if(sponge) {
                r*=1+.14f*sinf(t*5.4f);
                if(i==5){r*=.88f;ofs=.09f*tip;}
                if(i==6){r*=.70f;ofs=-.10f*tip;}
                if(i==7){r*=.53f;ofs=-1.47f*tip;}
                if(i==8){r=0;ofs=-2.f*tip;}
            } else {
                if(i==rows) {r=0;ofs=tip*.54f;}
                if(soft) r*=.87f+.25f*cosf(t*6.283f);
            }
            V centre=mix(root,end,t)+curve*(t*(1-t)*4)+axis*ofs;
            V ax=unit(end-root+curve*(4-8*t));
            V u=unit(cross(z,ax)),v=cross(ax,u);
            for(int j=0;j<=sides;++j) {
                cell(i,j,rows,sides);
                float a=tau*j/sides;
                V radial=u*cosf(a)+v*sinf(a);
                float w=sponge?sinf(a*3+offset)*.09f+cosf(a*5+offset)*.052f:0;
                V p=centre+radial*(r*(1+w))+axis*(w*t*tip);
                V normal=radial+ax*.094f;
                if(sponge) {
                    if(i==5) normal=ax;
                    if(i>5) normal=radial*(-1)+ax*.1f;
                } else if(i==rows) normal=ax;
                V tint=mix(shade,highlight,glow);
                if(sponge && i>5) tint=tint*(i==6?.52f:.085f);
                add(p,normal,tint,type,soft?t:0);
            }
        }
    }

    void branch(V p,V dir,float len,float r,int depth,V tint) {
        V end=p+dir*len;
        V tip=depth>0?tint:mix(tint,{1,.94f,.77f},.81f);
        tube(p,end,ring(rnd()*tau)*(len*.045f),r,r*(depth?.74f:.63f),tint*.62f,tip,Staghorn);
        if(depth==0)return;
        float a=rnd()*tau;
        int children=depth==3?4:depth==2?3:2;
        for(int i=0;i<children;++i) {
            V d=unit(dir*.74f+ring(a+i*tau/children)*between(.39f,1.26f)+V{0,-.64f,0});
            branch(mix(p,end,between(.43f,.96f)),d,len*between(.58f,.93f),r*.706f,depth-1,tint*between(.97f,1.18f));
        }
    }

    void tree(V p,float scale,V color,int stems=4) {
        sites.push_back(p-V{0,scale,0});
        // Continue the central stalk into the irregular rock below it.
        tube(p+V{0,.19f,0},p-V{0,scale*.06f,0},V{0,0,0},scale*.129f,scale*.066f,
             color*.22f,color*.65f,Staghorn);
        for(int i=0;i<stems;++i) {
            V dir=unit(ring(i*tau/stems)*.9f+V{0,-1,0});
            branch(p,dir,scale*between(.36f,.59f),scale*.050f,3,color*between(.82f,1.f));
        }
    }
    void sponges(V p,float scale,V c) {
        sites.push_back(p-V{0,scale,0});
        for(int i=0;i<9;++i) {
            V d=ring(tau*.38196f*i)*(.13f*sqrtf(i));
            float r=scale*between(.075f,.148f);
            V start=p+d*scale+V{0,.048f,0};
            V end=start+(d*.65f+V{0,-between(.40f,1.14f),0})*scale;
            tube(start+V{0,.14f,0},end-V{0,.063f,0},d*(-.12f*scale),r*1.05f,r,c*.66f,mix(c,{1,.73f,.34f},.44f),Sponge,i);
        }
    }
    void polyps(V p,float scale,V c,V tip) {
        for(int k=0;k<106;++k) {
            float radius=sqrtf(k/106.f);
            V d=ring(tau*.38196f*k)*radius;
            V start=p+d*(scale*.68f);
            V end=start+(d*.43f+V{0,-between(.86f,1.18f)+radius*.37f,0})*scale;
            tube(start+V{0,.036f,0},end,ring(rnd()*tau)*scale*.165f,scale*.045f,scale*.031f,c*between(.49f,.95f),tip,Anemone);
        }
    }

    void plates(V base,float size,V c,int around=48) {
        sites.push_back(base-V{0,size*.71f,0});
        rock(base+V{0,.07f,0},{size*.59f,size*.76f,size*.53f},c*.74f,10);
        for(int k=0;k<6;++k) {
            V p=base+V{0,-.142f*k*size,0}+ring(k*2.4f)*size*.39f;
            float r=between(.64f,1.f)*size*(1-.047f*k);
            tube(base+V{0,.13f,0},p+V{0,.052f,0},ring(k)*.025f,size*.22f,size*.16f,c*.4f,c*.7f,Staghorn);
            for(int i=0;i<=8;++i) for(int j=0;j<=around;++j) {
                cell(i,j,8,around);
                float a=tau*j/around, f=i<=5?i*.2f:(8-i)/3.f;
                V d=ring(a);
                float w=.046f*sinf(5*a+k)+.025f*sinf(9*a-k)+.012f*cosf(17*a);
                V q=p+d*(r*f*(1+w));
                q.y+=r*(.29f*(1-f*f)+f*w+(i>5?.048f:.0f));
                V n=V{0,-1,0}-d*(.55f*f+.1f*sinf(5*a+k));
                if(i==5)n=d;
                if(i>5)n={0,1,0};
                V tint=i==5?mix(c,{1,.87f,.52f},.96f):c*(.51f+.63f*f);
                add(q,n,tint,Plate,f);
            }
        }
    }

    void mound(V p,float scale) {
        rock(p,{scale,scale*.61f,scale*.67f},{.45f,.34f,.34f},14);
        for(int k=0;k<17;++k) {
            float r=scale*between(.14f,.47f);
            V d=ring(k*2.41f)*between(.49f,1.27f);
            V q=p+V{d.x,.115f-.47f*std::max(.0f,1.4f-dot(d,d)),d.z*.70f}*scale;
            rock(q,{r,r*between(.64f,1.29f),r*.78f},mix({.49f,.26f,.30f},{.33f,.49f,.36f},rnd()),7);
        }
    }
    void build(float width) {
        vertices.reserve(180000); indices.reserve(786432);
        seabed(width);
        // Reef shelves frame a sandy channel. Some sit in front of the
        // swimmers, others extend behind the schools in the middle distance.
        for(int i=0;i<81;++i) {
            float r=.006f+.028f*powf(rnd(),3);
            V p={between(-2.65f,2.65f),.603f,between(2.18f,3.68f)};
            p.y+=.029f*sinf(3*p.x+2*p.z)+.018f*sinf(9*p.z-2*p.x)+.012f*cosf(p.x*8+p.z*4);
            rock(p,{1.3f*r,.55f*r,r},{.76f,.67f,.51f},4);
        }
        V pink={1,.17f,.22f}, peach={1,.48f,.22f}, mauve={.57f,.31f,.91f}, gold={1,.57f,.075f};
        for(float side:{-1.f,1.f}) {
            for(int i=0;i<4;++i) {
                float z=3.91f+i*.55f;
                float x=side*(1.10f+.84f*i)*width;
                V p={x,.63f,z};
                mound(p,.54f);
                if(i%2) plates(p+V{0,-.33f,0},.33f,peach);
                else tree(p+V{0,-.26f,0},.31f,side<0?mauve:gold,2);
            }
        }
        if(width>1.18f) for(float side:{-1.f,1.f}) {
            V p={.91f*width*side,.58f,2.39f+.22f*side};
            mound(p,.42f);
            tree(p-V{0,.29f,0},.25f,side<0?gold:mauve,3);
            sponges(p+V{.21f*side,-.21f,-.13f},.2f,peach);
        }
        auto at=[&](float x,float y,float z) {return V{x*width,y,z};};
        mound(at(-1.74f,.63f,2.80f),.50f);
        plates(at(-1.91f,.25f,2.75f),.27f,{.73f,.55f,.23f});
        tree(at(-1.57f,.34f,2.62f),.28f,peach,3);
        mound(at(1.78f,.62f,2.84f),.49f);
        tree(at(1.91f,.28f,2.83f),.29f,mauve);
        sponges(at(1.55f,.39f,2.51f),.24f,peach);

        mound(at(-1.55f,.56f,1.70f),.53f);
        mound(at(-1.02f,.57f,1.84f),.27f);
        tree(at(-1.50f,.27f,1.58f),.286f,pink,6);
        sponges(at(-1.27f,.34f,1.66f),.231f,{.88f,.28f,.06f});
        tree(at(-1.03f,.44f,1.75f),.177f,mauve);
        polyps(at(-1.32f,.38f,1.48f),.131f,{.34f,.23f,.74f},{1,.47f,.6f});
        polyps(at(-.83f,.485f,1.87f),.135f,{.19f,.66f,.44f},{.79f,1,.32f});

        mound(at(1.58f,.56f,1.82f),.60f);
        plates(at(1.58f,.17f,1.85f),.254f,{.66f,.42f,.15f});
        tree(at(1.30f,.33f,1.77f),.205f,gold,6);
        sponges(at(1.06f,.465f,1.93f),.208f,{.74f,.11f,.32f});
        polyps(at(1.40f,.334f,1.52f),.118f,{.37f,.66f,.39f},{.71f,1,.47f});
        tree(at(1.64f,.31f,1.57f),.198f,peach,3);

        mound(at(.29f,.64f,1.98f),.284f);
        tree(at(.33f,.47f,1.97f),.157f,{.98f,.31f,.29f},3);
        polyps(at(.16f,.529f,1.96f),.102f,{.31f,.29f,.72f},{.97f,.71f,1.f});
    }
    // The reef carries on past the swimmers. These heads stand beyond the
    // outermost shoal, so they only need enough detail for an outline.
    void distance(float width) {
        constexpr V tones[]={{.62f,.42f,.24f},{.40f,.52f,.28f},{.58f,.30f,.34f},{.36f,.38f,.62f}};
        int count=std::max(7,int(22*width));
        for(int i=0;i<count;++i) {
            // Low-discrepancy spacing over depth, with a channel left open.
            float u=fmodf(i*.61803f+.31f,1.f)*2-1, z=6.95f+6.4f*fmodf(i*.7549f+.17f,1.f);
            float s=between(.55f,.95f)*(.78f+.055f*z), tall=between(.62f,1.12f)*(.6f+.6f*fabsf(u));
            z=std::max(z,6.48f+1.1f*s); // clear of the distant shoal's water
            float half=(1.02f*width+.10f)*z;
            float x=std::copysign(.17f+.83f*fabsf(u),u)*half;
            V p={x,.66f,z},c=tones[i%4];
            rock(p,{s,s*tall,s*.72f},c*.8f,12);
            for(int k=0;k<6;++k) {
                float r=s*between(.26f,.52f);
                V d=ring(k*2.4f+u)*between(.5f,1.1f);
                rock(p+V{d.x*s,-.55f*s*tall*std::max(0.f,1.25f-dot(d,d)),d.z*s*.6f},{r,r*between(.7f,1.4f),r*.8f},c*.75f,6);
            }
            float top=p.y-s*tall*.86f;
            if(i%3==0) plates({x+.1f*s,top,z-.12f},s*.46f,tones[(i+1)%4],26);
            else if(i%3==1) tree({x-.1f*s,top+.02f,z-.1f},s*.42f,tones[(i+2)%4],3);
            else for(int k=0;k<5;++k) {
                V foot={x+s*(k-2)*.17f,top+.10f*s,z-.1f+.06f*(k%2)};
                tube(foot,foot-V{s*.05f*(2-k),s*between(.24f,.5f),0},{0,0,0},s*.055f,s*.062f,c*.5f,c*1.1f,Sponge,k);
            }
        }
    }
};
