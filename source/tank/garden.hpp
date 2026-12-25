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
    filterSlopes();
}

// Half the size of plain floats. Two passes read all of these every frame.
struct GardenVertex {
    V p;
    int8_t nx,ny,nz,pad=0;
    uint8_t r,g,b,type;
    int16_t s,t;
    GardenVertex(V p,V n,V c,float type,float u,float v):p(p),
        nx(int8_t(n.x*127)),ny(int8_t(n.y*127)),nz(int8_t(n.z*127)),
        r(uint8_t(sat(c.x)*255)),g(uint8_t(sat(c.y)*255)),b(uint8_t(sat(c.z)*255)),type(uint8_t(type)),
        s(int16_t(std::clamp(u,-1.f,1.f)*32767)),t(int16_t(std::clamp(v,-1.f,1.f)*32767)) {}
    static void layout() {
        attrib(0,3,sizeof(GardenVertex),offsetof(GardenVertex,p));
        attrib(1,3,sizeof(GardenVertex),offsetof(GardenVertex,nx),GL_BYTE);
        attrib(2,4,sizeof(GardenVertex),offsetof(GardenVertex,r),GL_UNSIGNED_BYTE);
        attrib(3,2,sizeof(GardenVertex),offsetof(GardenVertex,s),GL_SHORT);
    }
};
struct Habitat : Mesh<GardenVertex> {
    std::vector<V> sites;
    static float sway(const GardenVertex& v) {
        return v.type==6?.045f*v.s/32767.f:v.type==2 || v.type==3?.066f*std::min(.9f,.5f-v.p.y):0;
    }
    float spread=1;
    unsigned seed=913;
    float rand(float a=0,float b=1) {return a+noise(++seed)*(b-a);}
    static float floorY(float x,float z) {
        // Banked up towards the back glass, as an aquascape usually is.
        float bank=.105f*ease((z-4.62f)/1.05f)+.010f*sinf(x*5.3f+1)*ease((z-4.8f)*2);
        return .403f+.006f*sinf(x*13+z*4)+.004f*sinf(x*21-z*15)-.023f*ease((fabsf(x)-.65f)*1.7f)-bank;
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
        int rows=grass?9:14,cols=grass?2:6;
        float phase=rand(0,tau),twist=rand(-.78f,.78f);
        for(int i=0;i<=rows;++i) {
            float t=float(i)/rows;
            // Broad leaves stand on a stalk and nod over at the tip.
            float nod=grass?0:.16f*t*t*t;
            V centre=root+V{0,-len*(t-nod),0}+axis*((t*t*bend+nod)*len*spread)+ring(phase)*(.032f*len*sinf(pi*t));
            V up=unit(V{0,-1+3*nod,0}+axis*(2*t*bend+3*nod));
            V across=unit(cross(up,grass?ring(phase+t*twist):axis+ring(phase)*.35f));
            V normal=unit(cross(across,up));
            float blade=sat((t-.24f)/.76f);
            float w=width*(grass?(.85f+.20f*sinf(pi*t))*(1-powf(t,4.f)):
                           .085f*(1-blade)+powf(fabsf(sinf(pi*powf(blade,.80f))),.86f));
            for(int j=0;j<=cols;++j) {
                cell(i,j,rows,cols);
                float u=j*2.f/cols-1;
                V p=centre+across*(u*w)+normal*(w*u*u*(.35f+(grass?.08f:.17f)*sinf(t*22+phase+u*1.4f)));
                V n=unit(normal-across*(u*.63f));
                vertices.push_back({p,n,col,grass?3.f:2.f,u,t});
            }
        }
    }
    void tuft(V p,float len,float w,V tint,int blades,bool grass=false) {
        if(len>.115f) sites.push_back(p-V{0,len*.76f,0});
        for(int k=0;k<blades;++k) {
            V axis=ring(2.4f*k);
            V start=p+axis*(rand(.001f,len*.155f)*spread);
            leaf(start,axis,len*rand(.47f,1.08f),w*rand(.68f,1.13f),rand(.1f,.86f),tint*rand(.60f,1.22f),grass);
        }
    }
    // One leaf of a small plant: folded along its midrib and arched over
    // towards the tip. "reach" is the height of its node above the roots,
    // which sets how far the current can carry it.
    void leaflet(V p,V out,V up,float len,float w,V tint,float reach,float open,bool fine=false) {
        V side=unit(cross(out,up)),lift=unit(cross(side,out));
        unsigned start=vertices.size();
        auto add=[&](V q,V n,float shade) {vertices.push_back({q,unit(n),tint*shade,6,reach,open});};
        add(p,lift,.72f);
        int rows=fine?1:2;
        for(int i=1;i<=rows;++i) {
            float t=fine?.46f:i*.36f-.02f, half=w*(i==1?1.f:.84f);
            V mid=p+out*(len*t)+lift*(len*(.24f*t-.42f*t*t));
            V fold=lift*(half*.34f);
            add(mid-side*half+fold,lift+side*.42f-out*(.3f*t),.93f);
            add(mid,lift-out*(.3f*t),1.08f);
            add(mid+side*half+fold,lift-side*.42f-out*(.3f*t),.93f);
        }
        add(p+out*len-lift*(len*.20f),lift-out*.45f,1.f);
        auto face=[&](unsigned a,unsigned b,unsigned c) {indices.insert(indices.end(),{start+a,start+b,start+c});};
        face(0,1,2); face(0,2,3);
        if(!fine) {
            face(1,4,2); face(4,5,2); face(2,5,3); face(5,6,3);
            face(4,7,5); face(5,7,6);
        } else {face(1,4,2); face(2,4,3);}
    }
    // A stem with whorls of leaves turned a little at each node. Growth is
    // dense and pale where it meets the light, sparse and dark at the foot.
    void stem(V p,V lean,float height,float leafLen,float leafWidth,V low,V high,int whorl,int nodes,bool fine=false) {
        float turn=rand(0,tau),phase=rand(0,tau);
        auto spine=[&](float t) {
            return p+V{0,-height*t,0}+lean*(height*t*t)+ring(phase+t*3)*(height*.030f*sinf(t*5));
        };
        // Triangular stalk, thin enough to need no more sides.
        if(!fine) for(int i=0;i<=5;++i) for(int j=0;j<=3;++j) {
            cell(i,j,5,3);
            float t=i/5.f;
            V n=ring(j*tau/3);
            vertices.push_back({spine(t)+n*(leafWidth*.17f*(1.1f-.5f*t)),n,mix(low,high,t)*.62f,6,height*t,.25f+.75f*t});
        }
        for(int k=0;k<nodes;++k) {
            float t=powf((k+.8f)/nodes,.86f);
            V at=spine(t),up=unit(spine(t+.05f)-at);
            float crown=ease((t-.72f)*3.6f);
            float len=leafLen*(.64f+.46f*sinf(pi*std::min(1.f,t*.86f+.1f)))*(1-.50f*crown)*rand(.84f,1.14f);
            V tint=mix(low,high,ease(t*1.15f))*rand(.80f,1.16f);
            for(int j=0;j<whorl;++j) {
                float a=turn+j*tau/whorl+k*(whorl==2?1.57f:.7f)+rand(-.2f,.2f);
                V out=unit(ring(a)+up*(.22f+1.15f*crown+rand(-.2f,.16f)));
                leaflet(at,out,up,len,leafWidth*rand(.82f,1.12f)*(1-.4f*crown),tint,height*t,.16f+.84f*t,fine);
            }
        }
    }
    // Java moss holds on wherever the wood faces the light.
    void moss(V p,V n,float size,V tint,int strands) {
        for(int i=0;i<strands;++i) {
            V d=unit(n*rand(.3f,1.f)+ring(rand(0,tau))*rand(.2f,1.1f)+V{0,rand(-.3f,.35f),0});
            V at=p,step=d*(size*rand(.10f,.19f));
            V c=tint*rand(.62f,1.18f);
            for(int k=0;k<6;++k) {
                float t=(k+1)/6.f;
                V out=unit(cross(d,ring(k*2.4f+i))+d*.8f);
                leaflet(at,out,n,size*.30f*(1.1f-.6f*t),size*.036f,c,size*t*.6f,.22f+.78f*t,true);
                at=at+step; step=step+V{0,size*.020f,0};
            }
        }
    }
    void wood(V a,V end,V bow,float radius,int depth,float mossy=0) {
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
        if(mossy>0) for(int i=1;i<15;++i) {
            float t=i/16.f, r=radius*powf(1-t,.74f);
            if(rand()>mossy || r<.004f) continue;
            V across=unit(cross(branch(t+.02f)-branch(t),{0,-1,0}));
            for(int j=-1;j<=1;++j) {
                V n=unit(V{0,-1,0}+across*(j*.62f+rand(-.2f,.2f)));
                moss(branch(t)+n*(r*.88f),n,rand(.030f,.052f),{.33f,.56f,.085f},13);
            }
        }
        if(depth>0) sites.push_back(branch(.8f));
        if(depth>0) for(int i=1;i<=3;++i) {
            V p=branch(i*.21f);
            V q=p+((end-a)+side*rand(-.34f,.34f)+front*rand(-.15f,.15f))*.54f;
            wood(p,q,bow*rand(-.7f,.7f),radius*rand(.29f,.57f),depth-1,mossy*.55f);
        }
    }
    void build(float width) {
        spread=std::clamp(width*.95f,.20f,1.f);
        vertices.reserve(430000);indices.reserve(1300000);
        constexpr int rows=26;
        int cols=std::max(64,int(118*width));
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float z=3.22f+2.56f*i/rows,x=(j*2.f/cols-1)*2.55f*width;
            vertices.push_back({{x,floorY(x,z),z},{0,-1,0},{1,1,1},0,0,0});
        }
        V light={.54f,.76f,.11f}, green={.155f,.535f,.15f}, ruby={.71f,.214f,.073f};
        for(float side:{-1.f,1.f}) {
            float x=side*width;
            // Break up long spans with an inner island and a passage behind it.
            if(width>1.15f) {
                V base={x*.63f,.403f,4.54f};
                stone(base,{.24f,.22f,.19f},{.33f,.29f,.24f},10);
                wood(base,base+V{-.51f*side,-.34f,.18f},{.07f,-.12f,.05f},.06f,2);
                tuft(base,.36f,.025f,green,14);
                tuft(base+V{-.2f*side,0,-.08f},.2f,.035f,ruby,11);
            }
            wood({1.52f*x,.421f,4.55f},{.71f*x,.227f,4.69f},{-.073f*x,-.105f,.033f},.071f,2);
            wood({1.27f*x,.40f,4.39f},{1.68f*x,.036f,4.50f},{.065f*x,-.08f,.03f},.041f,1);
            for(int k=0;k<14;++k) {
                float t=k/13.f;
                V p={x*(.62f+1.18f*t),.407f,rand(4.09f,4.36f)};
                // Keep a channel between the banks on tall displays.
                float r=(.049f+.129f*t)*rand(.72f,1.28f)*std::clamp(width*2.4f,.66f,1.f);
                stone(p,{r*1.36f,r*rand(.92f,1.5f),r},mix({.224f,.21f,.185f},{.39f,.37f,.316f},rand()),8);
            }
            for(int i=0;i<5;++i) {
                tuft({x*(1.56f+i*.087f),.406f,4.40f},rand(.43f,.84f),.012f,i%2?light:green,14,true);
            }
            tuft({x*1.615f,.389f,4.22f},.45f,.040f,green,24);
            tuft({x*1.44f,.395f,4.15f},.33f,.029f,ruby,21);
            tuft({x*1.188f,.405f,4.04f},.25f,.026f,light,24);
            tuft({x*.78f,.414f,4.22f},.165f,.021f,green,22);
            for(int i=0;i<22;++i) {
                V p={x*rand(.534f,1.62f),.409f,rand(3.86f,4.04f)};
                p.y=floorY(p.x,p.z)+.012f;
                tuft(p,rand(.044f,.123f),.005f,rand()>.55f?light:green,10,true);
            }
            V air={x*.956f,.388f,4.46f};
            stone(air,{.048f,.022f,.048f},{.23f,.29f,.28f},9,true);
        }
        for(int i=0;i<int(1100*std::max(.36f,width));++i) {
            float x=rand(-1.84f,1.84f)*width,z=rand(3.61f,4.93f);
            float r=.0045f+.019f*powf(rand(),3.2f);
            stone({x,floorY(x,z),z},{r*1.34f,r*.69f,r},mix({.19f,.16f,.13f},{.77f,.69f,.51f},rand()),4);
        }
        background(width);
    }

    // Everything behind the swimmers is planted, not painted: a carpet over
    // the bank, thickets in the corners and old mossy wood in between.
    void background(float width) {
        V lime={.50f,.74f,.10f},grass={.17f,.50f,.10f},deep={.045f,.20f,.07f};
        V rust={.78f,.20f,.085f},wine={.30f,.07f,.07f};
        constexpr float slope=.5f*3.5556f/4.4f;
        auto edge=[&](float z) {return width*slope*z;};
        // Carpet, tallest along the back glass and thin where it meets sand.
        int count=int(3300*std::max(.36f,width));
        for(int i=0;i<count;++i) {
            float depth=powf(rand(),.80f), z=4.97f+.70f*depth;
            float x=rand(-1.05f,1.05f)*edge(z);
            float patch=.5f+.5f*sinf(x*4.1f+2.f)*cosf(x*1.7f-z*3);
            if(rand()>.10f+depth*1.7f+.45f*patch) continue;
            float h=(.020f+.058f*depth)*(.62f+.85f*patch)*rand(.7f,1.35f);
            V tip=mix(lime,{.29f,.62f,.10f},rand());
            stem({x,floorY(x,z)+.004f,z},ring(rand(0,tau))*rand(0,.5f),h,.022f*rand(.8f,1.3f),.0062f,
                 deep*1.5f,tip,2,4+int(h*50),true);
        }
        for(float side:{-1.f,1.f}) {
            auto corner=[&](float inset,float z) {return side*(edge(z)-inset);};
            auto thicket=[&](float from,float to,float z0,float z1,float h0,float h1,float len,float w,V low,V high,
                             int whorl,int nodes,int stems) {
                for(int i=0;i<stems;++i) {
                    float t=(i+rand(.1f,.9f))/stems, z=rand(z0,z1);
                    float x=corner(from+(to-from)*t,z);
                    stem({x,floorY(x,z)+.01f,z},{-side*rand(-.02f,.16f),0,rand(-.06f,.04f)},
                         (h0+(h1-h0)*t)*rand(.82f,1.12f),len*rand(.85f,1.15f),w,low,high,whorl,nodes);
                }
            };
            float fit=std::clamp(width*1.5f,.42f,1.f);
            bool left=side<0;
            thicket(-.05f,.30f*fit,5.36f,5.66f,left?.68f:.50f,left?.42f:.34f,.066f,.0125f,deep*1.4f,lime,2,15,int(16*fit));
            thicket(.16f*fit,.46f*fit,5.30f,5.56f,left?.36f:.31f,.17f,.045f,.0088f,wine,rust,4,13,int(15*fit));
            thicket(.34f*fit,.76f*fit,5.34f,5.66f,.25f,.11f,.040f,.0070f,deep*1.3f,grass*1.5f,3,12,int(24*fit));
            for(int i=0;i<4;++i) {
                float z=rand(5.45f,5.64f),x=corner(.02f+fit*(.10f*i),z);
                tuft({x,floorY(x,z)+.004f,z},rand(.55f,.80f),.0085f,i%2?grass:grass*1.35f,8,true);
            }
            // The largest root enters from one corner and arches over the
            // carpet; a smaller one answers it from the other side.
            float z=5.42f;
            V root={side*(edge(z)+.07f),left?.13f:.26f,z};
            float reach=(left?.92f:.52f)*std::clamp(width*1.35f,.40f,1.35f);
            wood(root,{root.x-side*reach,left?-.11f:.05f,5.33f},{0,left?-.135f:-.05f,.02f},left?.066f:.042f,2,.85f);
            wood({corner(.10f*fit,5.5f),.34f,5.5f},{corner(.66f*fit,5.4f),left?.12f:.17f,5.36f},{0,-.07f,0},.042f,2,.6f);
            for(int i=0;i<3;++i) {
                float r=rand(.055f,.10f),q=rand(5.12f,5.34f),x=corner(fit*(.30f+.24f*i)+.05f,q);
                V p={x,floorY(x,q)+r*.12f,q};
                stone(p,{r*1.3f,r*.82f,r},mix({.21f,.215f,.18f},{.37f,.36f,.30f},rand()),9);
                for(int k=0;k<7;++k) {
                    V n=unit(ring(rand(0,tau))*rand(.1f,.8f)+V{0,-1,0});
                    moss(p+V{n.x*r*1.2f,n.y*r*.76f,n.z*r*.9f},n,rand(.022f,.036f),{.27f,.49f,.075f},5);
                }
            }
        }
        // Behind the wood, uneven stands of fine stems rise out of the
        // carpet. Leave a saddle of open water between the two crowns.
        for(float side:{-1.f,1.f}) {
            float fit=std::clamp(width*2.f,.4f,1.f);
            for(int i=0;i<int(32*fit);++i) {
                float z=rand(5.42f,5.63f), u=rand(.21f,.89f);
                float x=side*edge(z)*u;
                float crest=ease(1-fabsf(u-(side<0?.64f:.52f))/.36f);
                float h=(.085f+(side<0?.34f:.25f)*crest)*rand(.7f,1.21f);
                bool red=side>0 && u>.43f && u<.60f;
                stem({x,floorY(x,z)+.008f,z},{-side*rand(-.14f,.18f),0,0},h,.057f,.009f,
                     red?wine:deep,red?rust:mix(lime,grass,rand(.18f,.83f)),3,14);
            }
        }
        // Long spans get further groves so the middle is never bare.
        int groves=std::max(0,int(width*1.5f)-1);
        for(int g=0;g<groves;++g) {
            float centre=(2*(g+.5f)/groves-1)*edge(5.4f)*.62f+rand(-.16f,.16f);
            for(int i=0;i<16;++i) {
                float x=centre+rand(-.34f,.34f),z=rand(5.36f,5.66f),f=1-fabsf(x-centre)/.5f;
                bool red=g%2 && i%3==0;
                stem({x,floorY(x,z)+.01f,z},{rand(-.09f,.09f),0,0},.34f*f*rand(.8f,1.25f),.048f,.0092f,
                     red?wine:deep*1.4f,red?rust:mix(grass*1.6f,lime,rand()),red?4:2,13);
            }
        }
    }
};
