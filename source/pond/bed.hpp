#pragma once
#include "../3d/mesh.hpp"

// The pond itself: a silty bottom that climbs into two rocky banks at
// opposite corners, with boulders standing out of the water, moss, sedge and
// weed. x and y are on the surface in screen heights; z is the depth, and
// negative above the water. Built once, with the sunlight and the light in
// crevices worked out for each vertex.
struct Soil {
    V p;
    int16_t nx,ny,nz,sway;
    uint8_t r,g,b,kind,sun,open,u,v;
    static void layout() {
        attrib(0,3,sizeof(Soil),offsetof(Soil,p));
        attrib(1,4,sizeof(Soil),offsetof(Soil,nx),GL_SHORT);
        attrib(2,4,sizeof(Soil),offsetof(Soil,r),GL_UNSIGNED_BYTE);
        attrib(3,4,sizeof(Soil),offsetof(Soil,sun),GL_UNSIGNED_BYTE);
    }
};
struct Bed:Mesh<Soil> {
    enum Kind {Silt,Stone,Moss,Blade,Weed};
    static constexpr V sun={-.134f,-.188f,-.973f}; // towards the sun
#ifdef PONDSIDE
    static constexpr float back=-1.18f, wide=1.36f; // the far shore rises past the water
#else
    static constexpr float back=-.61f, wide=1.22f;
#endif
    float aspect,bank;
    unsigned seed=40417;
    Batch floor{},growth{};
    Bed(float aspect,float bank):aspect(aspect),bank(bank) {build();}
    float rnd(float a=0,float b=1) {return a+noise(++seed)*(b-a);}
    void add(V p,V n,V c,Kind kind,float sway=0,float u=0,float v=0) {
        n=unit(n);
        auto s=[](float f){return int16_t(std::clamp(f,-1.f,1.f)*32767);};
        auto b=[](float f){return uint8_t(sat(f)*255);};
        vertices.push_back({p,s(n.x),s(n.y),s(n.z),s(sway),b(c.x),b(c.y),b(c.z),uint8_t(kind),255,255,b(u),b(v)});
    }
    static float lump(float x,float y) {
        return sinf(x*7.1f+1.7f*sinf(y*5.3f))*cosf(y*8.3f+1.3f*sinf(x*6.1f+2))*.5f
              +sinf(x*17.3f+y*9.1f)*cosf(y*19.7f-x*4.3f)*.25f+sinf(x*41+y*23)*cosf(y*37-x*31)*.12f;
    }
    // How far a point is into a bank: 1 at the corner, 0 at the fish's edge.
    float inland(float x,float y) const {
        float best=-9;
        for(float side:{-1.f,1.f}) {
            float dx=x-.5f*aspect*side, dy=y+.5f*side;
            float a=atan2f(dy,dx);
            float r=sqrtf(dx*dx+dy*dy)*(1+.07f*sinf(a*5+side)+.04f*sinf(a*11));
            best=std::max(best,1-r/bank);
        }
#ifdef PONDSIDE
        best=std::max(best,(shoreline(x)-y)*2.6f);
#endif
        return best;
    }
    // Where the far bank meets the water, just behind the fish.
    static float shoreline(float x) {
        return -.535f-.022f*sinf(x*4.7f+1)-.012f*sinf(x*11.3f);
    }
    float depth(float x,float y) const {
        float t=inland(x,y);
        float deep=.76f+.040f*lump(x,y)+.025f*sinf(x*2.3f+y*1.1f);
        // A shelf of stones under the water's edge, then dry ground.
        float shelf=ease((t+.5f)/.8f), shore=ease((t-.02f)/.42f);
        return deep-.36f*shelf-.48f*shore+.02f*lump(x*2.1f,y*2.3f)*shore;
    }
    V slope(float x,float y) const {
        const float e=.004f;
        return unit({depth(x+e,y)-depth(x-e,y),depth(x,y+e)-depth(x,y-e),-2*e});
    }
    // A water-worn boulder. Broad facets, rounded off, then fine relief.
    template<class F> void stone(V pos,V radius,V color,int rings,F each) {
        const int sides=rings*2;
        const float turn=rnd(0,tau), c=cosf(turn), s=sinf(turn), phi=rnd(0,tau);
        V cut[7]; float at[7];
        for(int i=0;i<7;++i) {
            float a=rnd(0,tau), z=rnd(-1,.5f), h=sqrtf(1-z*z);
            cut[i]={h*cosf(a),h*sinf(a),z}; at[i]=rnd(.70f,.95f);
        }
        auto shape=[&](V n) {
            float r=1;
            for(int i=0;i<7;++i) {
                float d=dot(n,cut[i]);
                if(d>.2f) {float q=at[i]/d; r=-logf(expf(-14*r)+expf(-14*q))/14;}
            }
            r*=1+.035f*sinf(n.x*7+n.z*5+phi)*cosf(n.y*6-phi)+.016f*sinf(n.x*17+n.y*13+phi)*cosf(n.z*19);
            V p={n.x*radius.x*r,n.y*radius.y*r,n.z*radius.z*r};
            return pos+V{p.x*c-p.y*s,p.y*c+p.x*s,p.z};
        };
        auto ball=[](float u,float v) {
            float a=tau*u,b=pi*v;
            return V{cosf(a)*sinf(b),sinf(a)*sinf(b),-cosf(b)};
        };
        const float tone=rnd(.85f,1.12f);
        // The underside is buried. Whatever grows on the stone waits until
        // its grid of vertices is complete.
        std::vector<std::pair<V,V>> skin;
        for(int i=0;i<=rings;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rings,sides);
            float v=.72f*i/rings,u=float(j)/sides, w=std::max(v,.012f);
            V p=shape(ball(u,v));
            V n=cross(shape(ball(u+.004f,w))-shape(ball(u-.004f,w)),shape(ball(u,w+.004f))-shape(ball(u,w-.004f)));
            if(dot(n,p-pos)<0) n=n*(-1);
            n=unit(n);
            add(p,n,color*tone,Stone);
            skin.push_back({p,n});
        }
        for(auto& [p,n]:skin) each(p,n);
    }
    void stone(V pos,V radius,V color,int rings) {stone(pos,radius,color,rings,[](V,V) {});}
    // One curved, tapering leaf: sedge on the bank, moss, or weed under water.
    void leaf(V root,V dir,float len,float width,float lift,V low,V high,Kind kind,int rows) {
        V flat=unit({dir.x,dir.y,0}), side={-flat.y,flat.x,0};
        const float lean=rnd(-.35f,.35f);
        for(int i=0;i<=rows;++i) {
            float t=float(i)/rows;
            // It rises, bends over and hangs.
            V p=root+flat*(len*(t*.55f+.45f*t*t))+side*(len*lean*t*t)+V{0,0,-len*lift*(1.9f*t-1.75f*t*t)};
            float w=width*(rows>2?powf(1-t,.6f)*(1+1.2f*t):1-t);
            V n=unit(V{0,0,-1}-flat*(.7f*t-.3f));
            V c=mix(low,high,t);
            for(int j=0;j<=1;++j) {
                cell(i,j,rows,1);
                add(p+side*(w*(j*2-1)),n+side*(.45f*(j*2-1)),c,kind,t*t*len*(kind==Weed?1.f:.35f),j,t);
            }
        }
    }
    // Moss is a pelt of short leaves, longest on the crown of a stone.
    void moss(V p,V n,float cover) {
        const V dark={.030f,.070f,.010f}, light={.13f,.215f,.026f};
        int tufts=int(cover);
        if(rnd()<cover-tufts) ++tufts;
        for(int k=0;k<tufts;++k) {
            V a={rnd(-1,1),rnd(-1,1),0}, q=p+a*.010f;
            V out=unit(V{n.x,n.y,0}*1.3f+a);
            float len=rnd(.0055f,.0125f), tone=rnd(.55f,1.3f);
            leaf(q+n*.0005f,out,len,len*.13f,.8f,dark*tone,mix(light,{.25f,.31f,.05f},rnd()*.8f)*tone,Moss,2);
        }
    }
    void build() {
        const float reach=wide;
        const int rows=112, cols=std::max(96,int(rows*aspect*.92f));
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float x=(float(j)/cols-.5f)*aspect*reach, y=back+(.61f-back)*i/rows;
            float t=inland(x,y);
            V c=mix({.21f,.195f,.135f},{.11f,.085f,.05f},ease(t*3));
#ifdef PONDSIDE
            c=mix(c,{.022f,.030f,.012f},ease((shoreline(x)-y)*14)); // leaf litter in the shade
#endif
            add({x,y,depth(x,y)},slope(x,y),c,Silt);
        }
        floor={0,int(indices.size())};
        V grey={.20f,.205f,.19f}, brown={.20f,.155f,.11f}, slate={.115f,.135f,.15f};
        auto tint=[&] {return mix(mix(grey,brown,rnd()*.8f),slate,rnd()*.7f);};
        for(float side:{-1.f,1.f}) {
            V corner={.5f*aspect*side,-.5f*side,0};
            // The boulders that hold the bank. Angles run inland from the
            // edge of the screen, distances are parts of the bank's radius.
            struct Big {float a,r,size,up;};
            constexpr Big big[]={{.30f,.40f,.36f,.20f},{1.18f,.47f,.33f,.13f},{.80f,.20f,.38f,.27f},
                                 {.05f,.74f,.23f,.05f},{1.52f,.76f,.21f,.06f},{.74f,.66f,.22f,.045f},{1.0f,-.1f,.34f,.24f}};
            for(auto& b:big) {
                float a=b.a;
                V p=corner+V{-side*cosf(a),side*sinf(a),0}*(b.r*bank);
                float s=b.size*bank;
                p.z=-b.up+s*.62f;
                V r={s*rnd(.95f,1.2f),s*rnd(.8f,1.f),s*rnd(.62f,.8f)};
                float phase=rnd(0,tau);
                stone(p,r,tint(),34,[&](V q,V n) {
                    // Moss likes the tops, in patches, never under water.
                    float patch=.5f+.5f*sinf(q.x*19+phase)*cosf(q.y*17-phase)+.35f*sinf(q.x*47+q.y*39);
                    float cover=ease((-q.z-.006f)*18)*ease((-n.z-.42f)*2.6f)*ease((patch-.30f)*2.6f);
                    if(cover>.02f) moss(q,n,cover*7.5f);
                });
            }
            for(int i=0;i<150;++i) {
                // Cobbles along the shelf, larger near the water's edge.
                float a=rnd(-.08f,1.65f), r=rnd(.55f,1.75f);
                V p=corner+V{-side*cosf(a),side*sinf(a),0}*(r*bank);
                float s=bank*rnd(.03f,.115f)*(1.35f-.45f*r);
                p.z=depth(p.x,p.y)-s*.12f;
                // The water over the fish's side stays open.
                p.z=std::max(p.z,r>.97f?.50f+s*.8f:-.2f);
                stone(p,{s*rnd(.9f,1.5f),s*rnd(.7f,1.1f),s*rnd(.5f,.85f)},tint(),s>.035f?12:7);
            }
            // Sedge arches over the water from behind the stones.
            for(int k=0;k<7;++k) {
                float a=rnd(.02f,1.55f), r=rnd(.08f,.62f);
                V p=corner+V{-side*cosf(a),side*sinf(a),0}*(r*bank);
                p.z=std::min(-.03f,depth(p.x,p.y));
                V tone=mix({.045f,.115f,.022f},{.085f,.15f,.022f},rnd());
                for(int i=0;i<26;++i) {
                    float w=rnd(0,tau);
                    V dir=unit(V{cosf(w),sinf(w),0}+V{-side*.7f,side*.7f,0});
                    leaf(p+V{rnd(-.012f,.012f),rnd(-.012f,.012f),0},dir,bank*rnd(.22f,.52f),.0024f,.55f,
                         tone*.6f,mix(tone*1.9f,{.26f,.25f,.07f},rnd()*.5f),Blade,9);
                }
            }
        }
#ifdef PONDSIDE
        farBank(tint);
#endif
        // Stones scattered over the bottom, and beds of weed.
        const int loose=int(150*aspect);
        for(int i=0;i<loose;++i) {
            V p={rnd(-.6f,.6f)*aspect,rnd(-.6f,.6f),0};
            float s=.008f+.05f*powf(rnd(),4);
            p.z=depth(p.x,p.y)-s*.1f;
            if(p.z<.45f) continue;
            stone(p,{s*rnd(1,1.5f),s*rnd(.7f,1.1f),s*rnd(.45f,.7f)},tint()*.9f,s>.03f?10:5);
        }
        const int beds=std::max(3,int(3.2f*aspect));
        for(int i=0;i<beds;++i) {
            V c={rnd(-.5f,.5f)*aspect,rnd(-.5f,.5f),0};
            V tone=i%3==2?V{.22f,.10f,.045f}:V{.07f,.17f,.05f};
            const int stems=int(rnd(16,42));
            for(int k=0;k<stems;++k) {
                float a=rnd(0,tau), r=.10f*sqrtf(rnd());
                V p=c+V{cosf(a),sinf(a),0}*r;
                p.z=depth(p.x,p.y);
                if(p.z<.5f) continue;
                float w=.6f+a*.2f+rnd(-.6f,.6f);
                leaf(p,{cosf(w),sinf(w),0},rnd(.05f,.13f),rnd(.0035f,.0065f),.8f,tone*.5f,tone*rnd(1.1f,2.f),Weed,6);
            }
        }
        growth={floor.count,int(indices.size())-floor.count};
        illuminate();
    }
#ifdef PONDSIDE
    // Boulders at the water's edge, then ferns, sedge and tall flag leaves.
    template<class Tint> void farBank(Tint tint) {
        const float half=.68f*aspect;
        for(float x=-half;x<half;) {
            float s=rnd(.045f,.125f), y=shoreline(x)-s*rnd(.25f,.7f);
            const float phase=rnd(0,tau);
            stone({x,y,s*rnd(.05f,.35f)},{s*rnd(1.f,1.35f),s*rnd(.75f,1.f),s*rnd(.65f,.95f)},tint(),24,[&](V q,V n) {
                float patch=.5f+.5f*sinf(q.x*19+phase)*cosf(q.y*17-phase)+.35f*sinf(q.x*47+q.y*39);
                float cover=ease((-q.z-.010f)*18)*ease((-n.z-.30f)*2.6f)*ease((patch-.30f)*2.6f);
                if(cover>.02f) moss(q,n,cover*4.5f);
            });
            x+=s*rnd(1.15f,1.9f);
        }
        for(int i=0;i<int(95*aspect);++i) {
            float x=rnd(-half,half), y=shoreline(x)+rnd(-.05f,.10f), s=rnd(.010f,.034f);
            stone({x,y,depth(x,y)-s*.15f},{s*rnd(.9f,1.5f),s*rnd(.7f,1.1f),s*rnd(.5f,.85f)},tint(),7);
        }
        // Low growth hides the soil between the taller clumps.
        for(int i=0;i<int(1150*aspect);++i) {
            float x=rnd(-half,half), y=shoreline(x)-.05f-.57f*powf(rnd(),1.4f), w=rnd(0,tau);
            V p={x,y,std::min(-.015f,depth(x,y))}, tone=mix({.016f,.044f,.012f},{.050f,.088f,.018f},rnd());
            for(int k=0;k<6;++k) leaf(p,{cosf(w+k*1.05f),sinf(w+k*1.05f),0},rnd(.035f,.085f),rnd(.0035f,.0075f),.75f,tone*.45f,tone*1.5f,Blade,4);
        }
        for(int k=0;k<int(20*aspect);++k) {
            float x=rnd(-half,half), y=shoreline(x)-rnd(.05f,.52f);
            V p={x,y,std::min(-.02f,depth(x,y))};
            const int kind=k%3;
            V tone=mix({.022f,.060f,.015f},{.060f,.100f,.020f},rnd());
            for(int i=0;i<(kind==1?15:28);++i) {
                float w=rnd(0,tau);
                V dir=unit(V{cosf(w),sinf(w)+.45f,0}), q=p+V{rnd(-.02f,.02f),rnd(-.02f,.02f),0};
                if(kind==1) leaf(q,dir,rnd(.13f,.25f),.0058f,1.55f,tone*.55f,tone*1.7f,Blade,9);
                else leaf(q,dir,rnd(.12f,.24f),.0026f,.85f,tone*.6f,mix(tone*1.9f,{.17f,.15f,.05f},rnd()*.5f),Blade,8);
            }
        }
    }
#endif
    // Leave out what never shows: whatever lies outside the screen for any
    // drift of the viewer, the buried parts of stones, and empty triangles at
    // the tips of leaves.
    void trim() {
        // A shared stone vertex needs its expensive depth test only once.
        std::vector<uint8_t> mask;
        mask.reserve(vertices.size());
        for(auto& v:vertices) {
            V p=v.p;
            float room=1+.15f*p.z, slack=.036f*fabsf(p.z)+.022f;
            float x=.5f*aspect*room+slack, y=.5f*room+slack;
#ifdef PONDSIDE
            // The same view as project() in shaders.hpp, with room to drift.
            float dy=p.y-1.34f, dz=std::min(p.z,p.z*.70f)+1;
            float far=-.8090f*dy+.5878f*dz, up=-.5878f*dy-.8090f*dz;
            x=far*.2494f*aspect+.09f;
            float rise=far*.2494f+.045f;
            mask.push_back((p.x<-x?1:p.x>x?2:0) | (up<-rise?4:up>rise?8:0) |
                           (v.kind==Stone && p.z>depth(p.x,p.y)+.012f?16:0));
            continue;
#endif
            mask.push_back((p.x<-x?1:p.x>x?2:0) | (p.y<-y?4:p.y>y?8:0) |
                           (v.kind==Stone && p.z>depth(p.x,p.y)+.012f?16:0));
        }
        size_t kept=0;
        int bottom=0;
        std::vector<unsigned> remap(vertices.size());
        for(size_t i=0;i<indices.size();i+=3) {
            unsigned a=indices[i],b=indices[i+1],c=indices[i+2];
            if(mask[a]&mask[b]&mask[c]) continue;
            V n=cross(vertices[b].p-vertices[a].p,vertices[c].p-vertices[a].p);
            if(dot(n,n)<1.e-18f) continue;
            for(unsigned k:{a,b,c}) {indices[kept++]=k; remap[k]=1;}
            if(int(i)<floor.count) bottom=int(kept);
        }
        indices.resize(kept);
        unsigned count=0;
        for(size_t i=0;i<vertices.size();++i) if(remap[i]) {
            vertices[count]=vertices[i];
            remap[i]=count++;
        }
        vertices.resize(count);
        for(auto& i:indices) i=remap[i];
        floor={0,bottom};
        growth={bottom,int(kept)-bottom};
    }
    // Sunlight and open sky for each vertex, from a map of the highest solid
    // thing over each spot.
    void illuminate() {
        const float pitch=.0055f, reach=wide+.02f;
        const int w=int(aspect*reach/pitch)+2, h=int((reach*.5f-back+.01f)/pitch)+2;
        std::vector<float> top(w*h,1.2f);
        auto X=[&](float x) {return (x+aspect*reach*.5f)/pitch;};
        auto Y=[&](float y) {return (y-back+.01f)/pitch;};
        for(size_t i=0;i<indices.size();i+=3) {
            const Soil &a=vertices[indices[i]],&b=vertices[indices[i+1]],&c=vertices[indices[i+2]];
            if(a.kind>Stone) continue;
            int x0=std::max(0,int(X(std::min({a.p.x,b.p.x,c.p.x})))), x1=std::min(w-1,int(X(std::max({a.p.x,b.p.x,c.p.x})))+1);
            int y0=std::max(0,int(Y(std::min({a.p.y,b.p.y,c.p.y})))), y1=std::min(h-1,int(Y(std::max({a.p.y,b.p.y,c.p.y})))+1);
            float z=(a.p.z+b.p.z+c.p.z)/3;
            for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) top[y*w+x]=std::min(top[y*w+x],z);
        }
        auto height=[&](float x,float y) {
            int i=std::clamp(int(X(x)+.5f),0,w-1), j=std::clamp(int(Y(y)+.5f),0,h-1);
            return top[j*w+i];
        };
        // Even offscreen stones cast shadows. Once the height map is done,
        // only the vertices that can be seen need the lighting calculation.
        trim();
        V taps[16];
        for(int k=0;k<16;++k) {
            float a=k*2.4f, r=.010f+.0042f*k;
            taps[k]={cosf(a)*r,sinf(a)*r,r};
        }
        for(Soil& v:vertices) {
            V n=V{float(v.nx),float(v.ny),float(v.nz)}*(1/32767.f);
            V from=v.p+n*.009f;
            float lit=1;
            for(int k=1;k<46 && lit>0;++k) {
                float d=.004f*k+.0002f*k*k;
                V p=from+sun*d;
                if(p.z<-.34f) break;
                float over=p.z-height(p.x,p.y); // > 0 inside something
                lit=std::min(lit,1-sat((over+.006f)/(.006f+d*.10f)));
            }
            float closed=0;
            for(V tap:taps) {
                float over=from.z-height(from.x+tap.x,from.y+tap.y);
                closed+=sat(over/tap.z*.8f)/16;
            }
            v.sun=uint8_t(255*sat(lit));
            v.open=uint8_t(255*sat(1-closed*1.15f));
        }
    }
};
