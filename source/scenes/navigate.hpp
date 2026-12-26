#pragma once
// How fish find their way. A scene registers the solid shapes it builds
// (rocks, stems, planks, the sea bed) in a World, which bakes them into a
// grid of distances. Looking ahead then costs the same however much there is
// in the scene. On top of it:
//   World::guide   bends a wish to go somewhere into a way round what's there
//   Explorer       a fish that tours the features of a scene, circling and
//                  pausing at them
//   Shoal          many fish, each following only its nearest neighbours
// Included by fishkit.hpp, after Swimmer.
#include <functional>

class World {
    V lo{},hi{};
    float cell=.25f, reach=1.5f;
    int nx=0,ny=0,nz=0;
    std::vector<int16_t> grid; // millimetres
    template<class F> void bake(V a,V b,F distance) {
        V m={reach,reach,reach};
        a=a-m-lo; b=b+m-lo;
        int x0=std::max(0,int(a.x/cell)), x1=std::min(nx-1,int(b.x/cell)+1);
        int y0=std::max(0,int(a.y/cell)), y1=std::min(ny-1,int(b.y/cell)+1);
        int z0=std::max(0,int(a.z/cell)), z1=std::min(nz-1,int(b.z/cell)+1);
        for(int z=z0;z<=z1;++z) for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
            float d=distance(lo+V{x*cell,y*cell,z*cell});
            auto& g=grid[(size_t(z)*ny+y)*nx+x];
            g=std::min(g,int16_t(std::clamp(d,-reach,reach)*1000));
        }
    }
public:
    struct Feature {V c; float r,h;}; // somewhere worth a visit: centre, radius, height above and below
    std::vector<Feature> features;
    void init(V from,V to,float cellSize,float band=1.5f) {
        lo=from; hi=to; cell=cellSize; reach=band;
        nx=int((hi.x-lo.x)/cell)+2; ny=int((hi.y-lo.y)/cell)+2; nz=int((hi.z-lo.z)/cell)+2;
        grid.assign(size_t(nx)*ny*nz,int16_t(reach*1000));
    }
    template<class F> void floor(F height) {
        for(int z=0;z<nz;++z) for(int x=0;x<nx;++x) {
            float X=lo.x+x*cell, Z=lo.z+z*cell, h=height(X,Z);
            for(int y=0;y<ny;++y) {
                auto& g=grid[(size_t(z)*ny+y)*nx+x];
                g=std::min(g,int16_t(std::clamp((lo.y+y*cell-h)*.93f,-reach,reach)*1000));
            }
        }
    }
    void ellipsoid(V c,V r) {
        bake(c-r,c+r,[&](V p) {
            V q=p-c;
            float a=length(V{q.x/r.x,q.y/r.y,q.z/r.z});
            float b=length(V{q.x/(r.x*r.x),q.y/(r.y*r.y),q.z/(r.z*r.z)});
            return b>1e-6f?a*(a-1)/b:-std::min({r.x,r.y,r.z});
        });
    }
    void ball(V c,float r) {ellipsoid(c,{r,r,r});}
    // A rod between two points, for stems, roots, masts and ribs.
    void capsule(V a,V b,float ra,float rb) {
        float m=std::max(ra,rb);
        V from={std::min(a.x,b.x)-m,std::min(a.y,b.y)-m,std::min(a.z,b.z)-m};
        V to={std::max(a.x,b.x)+m,std::max(a.y,b.y)+m,std::max(a.z,b.z)+m};
        V ab=b-a; float n=std::max(1e-6f,dot(ab,ab));
        bake(from,to,[&](V p) {
            float t=sat(dot(p-a,ab)/n);
            return length(p-a-ab*t)-lerpf(ra,rb,t);
        });
    }
    // A slab with half sizes along three axes at right angles.
    void box(V c,V half,V ax,V ay,V az) {
        V e={fabsf(ax.x)*half.x+fabsf(ay.x)*half.y+fabsf(az.x)*half.z,
             fabsf(ax.y)*half.x+fabsf(ay.y)*half.y+fabsf(az.y)*half.z,
             fabsf(ax.z)*half.x+fabsf(ay.z)*half.y+fabsf(az.z)*half.z};
        bake(c-e,c+e,[&](V p) {
            V d=p-c;
            V q={fabsf(dot(d,ax))-half.x,fabsf(dot(d,ay))-half.y,fabsf(dot(d,az))-half.z};
            return length(V{std::max(q.x,0.f),std::max(q.y,0.f),std::max(q.z,0.f)})+std::min(0.f,std::max({q.x,q.y,q.z}));
        });
    }
    // Any other shape within a box, given its distance function.
    template<class F> void shape(V from,V to,F distance) {bake(from,to,distance);}

    // Distance to the nearest surface, no more than the band, and its gradient.
    float at(V p,V* slope=nullptr) const {
        if(grid.empty()) {if(slope) *slope={0,1,0}; return 1e3f;}
        float x=std::clamp((p.x-lo.x)/cell,0.f,nx-1.001f), y=std::clamp((p.y-lo.y)/cell,0.f,ny-1.001f);
        float z=std::clamp((p.z-lo.z)/cell,0.f,nz-1.001f);
        int i=int(x), j=int(y), k=int(z);
        x-=i; y-=j; z-=k;
        const int16_t* g=&grid[(size_t(k)*ny+j)*nx+i];
        const size_t Y=nx, Z=size_t(nx)*ny;
        float a=g[0],b=g[1],c=g[Y],d=g[Y+1],e=g[Z],f=g[Z+1],h=g[Z+Y],l=g[Z+Y+1];
        float ab=a+(b-a)*x, cd=c+(d-c)*x, ef=e+(f-e)*x, hl=h+(l-h)*x;
        float near=ab+(cd-ab)*y, far=ef+(hl-ef)*y;
        if(slope) {
            float gx=lerpf(lerpf(b-a,d-c,y),lerpf(f-e,l-h,y),z), gy=lerpf(cd-ab,hl-ef,z), gz=far-near;
            V s={gx,gy,gz}; float n=length(s);
            *slope=n>1e-3f?s*(1/n):V{0,1,0};
        }
        return (near+(far-near)*z)*.001f;
    }
    // How far a body of radius r can go from p before it touches something.
    float clear(V p,V dir,float r,float far) const {
        float t=0;
        for(int i=0;i<14 && t<far;++i) {
            float d=at(p+dir*t)-r;
            if(d<.01f) return t;
            t+=std::max(d,.04f+r*.4f);
        }
        return std::min(t,far);
    }
    // Turns the wanted velocity into one that goes round what is in the way. The
    // fish looks ahead about ten times a second, further when it swims faster,
    // and keeps to the side it has chosen until the way is clear again.
    V guide(Swimmer& s,V desired,float dt) const {
        float want=length(desired);
        const float r=.02f+s.size*s.girth;
        if(want>1e-4f) {
            V dir=desired*(1/want);
            s.look-=dt;
            if(s.look<=0) {
                s.look=.075f+.05f*s.seed;
                float far=s.size*1.4f+.15f+length(s.v)*1.7f;
                V nose=s.p+s.fwd*(s.size*.2f);
                float ahead=clear(nose,dir,r,far);
                if(ahead>=far*.97f) s.detour=0;
                else {
                    static constexpr float turns[][2]={{.45f,0},{-.45f,0},{.95f,0},{-.95f,0},{1.5f,0},{-1.5f,0},{2.3f,0},{-2.3f,0},
                                                       {0,.5f},{0,-.5f},{.6f,.5f},{-.6f,.5f}};
                    V flat=unit(V{dir.x,0,dir.z}+s.fwd*1e-3f), side=unit(cross(flat,{0,1,0}));
                    float best=ahead/far*1.5f+.9f+.35f*dot(dir,s.fwd);
                    V way=dir; float open=ahead;
                    for(auto& a:turns) {
                        V c=rotate(rotate(dir,{0,1,0},a[0]),side,a[1]);
                        float f=clear(nose,c,r,far);
                        float score=f/far*1.5f+.9f*dot(c,dir)+.35f*dot(c,s.fwd)+(s.detour>0?.55f*dot(c,s.way):0.f);
                        if(score>best) {best=score; way=c; open=f;}
                    }
                    s.way=way;
                    s.detour=std::clamp(open/far,.3f,1.f);
                }
            }
            if(s.detour>0) desired=s.way*(want*s.detour);
        }
        // Keep the nose and tail off surfaces alongside, sliding along them.
        for(float along:{.39f,-.38f}) {
            V n; float d=at(s.p+s.fwd*(s.size*along),&n)-r, m=.05f+s.size*.13f;
            if(d>=m) continue;
            float k=1-std::max(d,-m)/m, in=dot(desired,n);
            if(in<0) desired=desired-n*(in*std::min(k,1.f));
            desired=desired+n*(k*(.05f+.35f*std::max(want,s.size*.4f)));
        }
        return desired;
    }
    // A last resort after moving: eases a body out of anything it touches.
    void settle(Swimmer& s,float dt) const {
        V n;
        float gap=at(s.p,&n);
        if(gap>.55f*s.size+.025f) return;
        // Turning sweeps the nose across a ledge even with the centre clear.
        // Slide it out first, then guard the flank on the opposite side.
        V out;
        float nose=at(s.p+s.fwd*(s.size*.42f),&out)-(.012f+.03f*s.size);
        float limit=(.15f+length(s.v)+length(s.spin)*s.size*.45f)*dt;
        if(nose<0) {
            s.p=s.p+out*std::min(-nose,limit);
            gap=at(s.p,&n);
        }
        float d=gap-(.01f+s.size*s.girth*.8f);
        if(d<0) s.p=s.p+n*std::min(-d,limit);
    }
};

// Two bodies on course to pass too close each give way, mostly up and down as
// fish do, before they meet.
inline V giveWay(const Swimmer& a,const Swimmer& b,float room=.55f) {
    V rel=b.p-a.p, rv=b.v-a.v;
    float m=(a.size+b.size)*room;
    if(dot(rel,rel)>(m+1.6f)*(m+1.6f)) return {};
    float t=std::clamp(-dot(rel,rv)/std::max(dot(rv,rv),1e-4f),0.f,1.8f);
    V at=rel+rv*t; at.y*=1.5f;
    float l=length(at);
    if(l>=m) return {};
    if(l<1e-3f) at={0,a.seed<b.seed?-1.f:1.f,0};
    V push=unit(at)*(-(m-l)/m*(.25f+.6f*length(a.v)));
    push.y*=1.6f;
    return push;
}

// A fish that knows its neighbourhood. It swims to a feature, follows its
// outline part or all of the way round, and may stop there to look or feed.
struct Explorer {
    Swimmer s;
    float speed=.3f;     // ordinary swimming speed
    float pause=.3f;     // chance of stopping at a feature
    float gap=.6f;       // distance kept from it, in body lengths
    float low=0,high=1;  // the part of the feature's height it prefers
    float graze=0;       // how steeply it tilts down to feed
    float loop=1;        // > 1 to circle for longer
    enum {Travel,Circle,Rest} doing=Travel;
    int at=-1;
    float angle=0,sweep=0,dir=1,level=.5f;
    double until=0;
    unsigned visits=0;
    Random dice() {return Random(unsigned(s.seed*4e6f)+7919u*visits++);}
    V spot(const World::Feature& f,float a) const {
        float r=f.r+s.size*gap;
        return f.c+V{cosf(a)*r,(level*2-1)*f.h,sinf(a)*r};
    }
    // weigh(feature) says how attractive a feature is to this fish now; 0 rules it out.
    template<class W> void choose(const World& w,W weigh) {
        Random rnd=dice();
        float total=0; int next=-1;
        for(int i=0;i<int(w.features.size());++i) if(i!=at) {
            auto& f=w.features[i];
            float k=std::max(0.f,float(weigh(f)))/(1.5f+length(f.c-s.p));
            total+=k;
            if(k>0 && rnd()*total<k) next=i;
        }
        if(next<0) {doing=Rest; return;}
        at=next;
        auto& f=w.features[at];
        level=lerpf(low,high,rnd());
        // Arrive on the near side and go round whichever way is less of a turn.
        V d=s.p-f.c;
        angle=atan2f(d.z,d.x);
        V tangent={-sinf(angle),0,cosf(angle)};
        dir=dot(tangent,s.fwd)>=0?1.f:-1.f;
        if(rnd()<.2f) dir=-dir;
        sweep=rnd(1.6f,5.f)*loop;
        doing=Travel;
    }
    // Returns the velocity the fish would like.
    template<class W> V wish(const World& w,double t,W weigh) {
        if(at<0 || at>=int(w.features.size())) {
            choose(w,weigh);
            if(at<0) return s.fwd*(speed*.2f);
        }
        auto& f=w.features[at];
        V d=s.p-f.c;
        float r=f.r+s.size*gap, flat=sqrtf(d.x*d.x+d.z*d.z);
        if(doing==Rest) {
            // Hang in place facing the feature, nose down when feeding.
            if(t>until) choose(w,weigh);
            V in=unit(V{-d.x,0,-d.z}), hold=spot(f,angle)-s.p;
            V look=unit(in+V{0,-graze,0});
            return look*(s.size*.06f)+hold*std::min(.5f,.12f/std::max(length(hold),.01f));
        }
        float now=atan2f(d.z,d.x);
        if(doing==Travel && flat<r+s.size*1.5f+.4f) {doing=Circle; angle=now;}
        float lead=std::clamp((s.size*1.3f+.25f)/r,.25f,1.1f);
        if(doing==Circle) {
            float moved=(now-angle)*dir;
            moved-=tau*floorf((moved+pi)/tau);
            if(moved>0) {sweep-=moved; angle=now;}
            if(sweep<=0 || t>until) {
                Random rnd=dice();
                if(sweep<=0 && rnd()<pause) {doing=Rest; until=t+rnd(3,9); angle=now;}
                else choose(w,weigh);
                return s.fwd*speed;
            }
        } else until=t+25;
        V to=spot(f,(doing==Circle?now:angle)+dir*lead)-s.p;
        return unit(to)*speed;
    }
};

// Notices a fish that is getting nowhere, usually wedged between two things,
// and takes it out towards where there is more room.
struct Headway {
    V from{},way{};
    double since=0,until=0;
    int tries=0;
    // Call every step with the velocity the fish wants. Returns true once it is
    // out and should choose somewhere new to go. While it is leaving, don't put
    // the result through World::guide: between two walls every way looks shut to
    // it. World::settle still keeps the body out of what is there.
    bool leaving() const {return until>0;}
    bool check(const World& w,Swimmer& s,double t,bool resting,float speed,V& want) {
        if(t<until) {want=way*speed; s.detour=0; return false;}
        if(until>0) {until=0; from=s.p; since=t; return true;}
        if(resting || length(s.p-from)>.4f*s.size) {
            if(!resting && t-since<4) tries=0;
            from=s.p; since=t;
        }
        if(t-since<8) return false;
        const V last=way;
        const float need=.03f+s.size*s.girth, here=std::min(w.at(s.p),need), pace=.05f+.05f*s.size, far=3+s.size;
        float best=-1e9f,go=0;
        for(int i=0;i<36;++i) {
            float a=i*tau/12+s.seed*tau+tries*.21f, b=i<12?.05f:i<24?.65f:-.55f;
            V d={cosf(a)*cosf(b),sinf(b),sinf(a)*cosf(b)};
            // Along this way, how soon is there room, and how far does it go on?
            float out=0,open=0;
            for(int k=1;k<=24;++k) {
                out=k*pace;
                float room=w.at(s.p+d*out);
                if(room>=need) {open=1+w.clear(s.p+d*out,d,need-.01f,far); break;}
                if(room<here-.02f-.1f*need) break;
            }
            float score=open-(open>0?.8f*out:0.f)+.3f*dot(d,s.fwd);
            if(tries) score-=1.5f*std::max(0.f,dot(d,last));
            if(score>best) {best=score; way=d; go=out+std::max(0.f,open-1);}
        }
        tries=std::min(tries+1,4);
        until=t+pi/std::max(s.maxTurn,.3f)*.6f+std::min(go,2+s.size)/std::max(speed,.05f);
        return false;
    }
};

// From the nearest point along the body of one fish to that of another.
inline V bodyGap(const Swimmer& s,const Swimmer& o) {
    const V a=s.p-s.fwd*(s.size*.42f),b=o.p-o.fwd*(o.size*.42f),u=s.fwd*(s.size*.76f),v=o.fwd*(o.size*.76f),w=a-b;
    const float uu=dot(u,u),uv=dot(u,v),vv=dot(v,v),uw=dot(u,w),vw=dot(v,w),k=uu*vv-uv*uv;
    float p=k>1e-5f?sat((uv*vw-vv*uw)/k):0;
    const float q=sat((uv*p+vw)/vv);
    p=sat((uv*q-uw)/uu);
    return b+v*q-a-u*p;
}

// Fish that swim together by watching the few nearest to them. A fright spreads
// from fish to fish as each reacts to its neighbours.
struct Shoal {
    std::vector<Swimmer> fish;
    float space=1.2f;    // distance kept, body lengths
    float sight=5;       // how far a fish follows others, body lengths
    float speed=.5f;
    float align=1.1f,cohere=.55f,part=1.5f;
    std::function<V(V)> flow; // moving water: fish swim through it and drift with it
    bool rescue=false;   // lead out any that get caught among narrow scenery
    float body=0;        // how near bodies may come before they are eased apart, body lengths
    static constexpr int most=7;
private:
    std::vector<V> p0,v0;
    std::vector<float> fear0;
    std::vector<std::array<int,most>> mates;
    std::vector<int> head,next;
    std::vector<Headway> watch;
    double clock=0;
    unsigned turn=0;
    static constexpr int mask=2047;
    static unsigned key(int x,int y,int z) {
        return (unsigned(x)*73856093u^unsigned(y)*19349663u^unsigned(z)*83492791u)&mask;
    }
    void meet(size_t i,float range) {
        auto& m=mates[i];
        m.fill(-1);
        float dist[most];
        std::fill(dist,dist+most,range*range);
        int X=int(floorf(p0[i].x/range)), Y=int(floorf(p0[i].y/range)), Z=int(floorf(p0[i].z/range));
        for(int dz=-1;dz<=1;++dz) for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx)
            for(int j=head[key(X+dx,Y+dy,Z+dz)];j>=0;j=next[j]) {
                if(size_t(j)==i) continue;
                V d=p0[j]-p0[i];
                float d2=dot(d,d);
                if(d2>=dist[most-1]) continue;
                // Fish can't see straight behind.
                float along=dot(d,fish[i].fwd);
                if(along<0 && along*along>.72f*d2 && d2>sq(fish[i].size*space)) continue;
                int k=most-1;
                bool twice=false;
                for(int q=0;q<most;++q) twice|=m[q]==j;
                if(twice) continue;
                while(k>0 && dist[k-1]>d2) {dist[k]=dist[k-1]; m[k]=m[k-1]; --k;}
                dist[k]=d2; m[k]=j;
            }
    }
    static float sq(float x) {return x*x;}
public:
    bool leaving(size_t i) const {return i<watch.size() && watch[i].leaving();}
    // extra(fish, index) adds what the scene wants: somewhere to go, things to flee.
    // The result is guided round the world's obstacles.
    template<class F> void step(const World& w,float dt,F extra) {
        const size_t n=fish.size();
        if(!n) return;
        p0.resize(n); v0.resize(n); fear0.resize(n);
        float range=0;
        for(size_t i=0;i<n;++i) {p0[i]=fish[i].p; v0[i]=fish[i].v; fear0[i]=fish[i].fear; range=std::max(range,fish[i].size);}
        range*=sight;
        const bool first=mates.size()!=n;
        if(first) mates.resize(n);
        head.assign(mask+1,-1); next.assign(n,-1);
        for(size_t i=0;i<n;++i) {
            unsigned k=key(int(floorf(p0[i].x/range)),int(floorf(p0[i].y/range)),int(floorf(p0[i].z/range)));
            next[i]=head[k]; head[k]=int(i);
        }
        ++turn; clock+=dt;
        if(rescue) watch.resize(n);
        for(size_t i=0;i<n;++i) {
            // Neighbours are looked up in turn, each fish's six times a second.
            if(first || (i+turn)%10==0) meet(i,range);
            Swimmer& s=fish[i];
            V ali{},mid{},off{}; int seen=0; float alarm=0;
            for(int j:mates[i]) {
                if(j<0) break;
                V d=p0[j]-s.p; float l=length(d);
                ++seen; ali=ali+v0[j]; mid=mid+d;
                alarm=std::max(alarm,fear0[j]);
                float m=s.size*space;
                if(l<m) off=off-d*((m-l)/(m*std::max(l,s.size*.1f)));
            }
            V desired=unit(s.v)*speed;
            if(seen) desired=desired+(ali*(1.f/seen)-s.v)*align+mid*(cohere*speed/(s.size*space*seen));
            desired=desired+off*(part*speed);
            desired=desired+extra(s,i);
            // Alarm arrives a moment later and a little weaker from each neighbour.
            if(alarm>.25f && s.fear<alarm*.86f && s.calm<=0) s.fear+=(alarm*.86f-s.fear)*(1-expf(-dt*14));
            float top=speed*(1.5f+3.2f*s.fear), low=speed*.45f, l=length(desired);
            if(l>top) desired=desired*(top/l);
            else if(l<low) desired=(l>1e-4f?desired*(low/l):s.fwd*low);
            V drift=flow?flow(s.p):V{};
            if(rescue) watch[i].check(w,s,clock,false,speed,desired);
            if(!rescue || !watch[i].leaving()) desired=w.guide(s,desired+drift,dt)-drift;
            s.steer(desired,dt); s.move(dt); s.p=s.p+drift*dt;
            if(body>0) for(int j:mates[i]) {
                if(j<0) break;
                const Swimmer& o=fish[j]; const V to=o.p-s.p;
                const float need=body*.5f*(s.size+o.size);
                if(dot(to,to)>sq(.9f*std::max(s.size,o.size))) continue;
                const V d=bodyGap(s,o); const float l=length(d);
                if(l<need) s.p=s.p-(l>.1f*need?d*(1/l):V{0,i<size_t(j)?-1.f:1.f,0})*std::min(.6f*speed*dt,.12f*(need-l));
            }
            w.settle(s,dt); s.animate(dt);
        }
    }
};
