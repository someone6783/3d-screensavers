#pragma once
// The models of the Shipwreck scene: the hull and its spars, guns and anchor,
// the sand round them and what grows there. wreck.hpp lights and animates them.
#include "coral.hpp"

namespace wreck {

constexpr float seabed=-12.5f;
inline float ground(float x,float z) {
    float h=seabed+.7f*(valueNoise(x*.06f,z*.06f,3)-.5f)+.22f*(valueNoise(x*.23f,z*.23f,8)-.5f);
    // Sand banked along the hull, scoured out at the ends.
    float d=hypotf(x*.11f,(z-1.6f)*.30f);
    // A trough scoured beneath the open port side. The ship's list puts
    // the entrance to the hold considerably lower than the starboard rail.
    V q=rotateY({x-.4f,0,z-2.1f},-.30f);
    float across=(q.z+3.5f)*.76f,along=(q.x+3.7f)*.20f;
    h-=1.13f*expf(-across*across-along*along*along*along);
    return h+.35f*expf(-d*d*1.6f)+1.6f*ease((z-16)/16);
}

// The ship in its own axes: x forward along the keel, y up, z to starboard.
struct Hull {
    static constexpr float half=7.6f, height=3.f;
    V origin{.4f,seabed-.35f,2.1f};
    float yaw=.30f,list=.30f;
    V world(V p) const {
        p=rotate(p,{1,0,0},-list);
        return origin+rotateY(p,yaw);
    }
    V turn(V d) const {return rotateY(rotate(d,{1,0,0},-list),yaw);}
    static float rise(float x) {return x>0?height*.95f*powf(sat((x-4.2f)/3.7f),2.2f):height*.55f*powf(sat((-x-4.6f)/3.2f),2.f);}
    static float sheer(float x) {return height+.016f*x*x+.35f*ease((-x-3.75f)/1.5f);}
    static float beam(float x) {
        float u=x/half;
        return 2.35f*powf(std::max(0.f,1-powf(fabsf(u),x>0?2.4f:4.f)),x>0?.75f:.6f)+.03f*ease(x);
    }
    // A point on the side: v runs from keel to rail.
    static V side(float x,float v,float s) {
        return {x,lerpf(rise(x),sheer(x),v),s*beam(x)*powf(v,.46f)};
    }
};

struct Wreck: Garden {
    Hull hull;
    std::vector<V> perches;
    using Garden::Garden;
    enum Detail { EndGrain=7, Shell=8, Weed=9, Rope=10 };
    static constexpr V white{1,1,1}, sky{0,1,0}, hemp{.40f,.285f,.167f};
    static V lateral(V n) {return unit(cross(n,fabsf(n.y)<.90f?sky:V{1,0,0}));}
    static V radial(V u,V v,float a) {return u*cosf(a)+v*sinf(a);}

    // A fastening or colony belongs to a triangle, even on a splayed tip or
    // the curled lip of a strake. Keep a local tangent for spreading along it.
    struct Seat {V p,n,t;};
    Seat seat(unsigned a,unsigned b,unsigned c,float f=.33f,float g=.33f) const {
        V p=vertices[a].p, u=vertices[b].p-p, v=vertices[c].p-p;
        return {p+u*f+v*g,unit(cross(u,v)),unit(u)};
    }
    struct Wood {
        unsigned first;
        int rows,sides;
        Seat end{};
        unsigned at(int i,int j) const {return first+i*(sides+1)+(j+sides)%sides;}
    };
    Seat on(Wood w,int i,int j,float f=.4f,float g=.35f) const {
        if(f+g<=1) return seat(w.at(i,j),w.at(i+1,j),w.at(i,j+1),f,g);
        Seat s=seat(w.at(i+1,j+1),w.at(i,j+1),w.at(i+1,j),1-f,1-g);
        s.t=neg(s.t);
        return s;
    }
    Seat facing(Wood w,int i,V dir) const {
        int best=0;
        for(int j=1;j<w.sides;++j)
            if(dot(vertices[w.at(i,j)].n,dir)>dot(vertices[w.at(i,best)].n,dir)) best=j;
        return on(w,i,best,.43f,.16f);
    }
    std::vector<Seat> patches, cups, tufts, fans, reeds, vases;
    // p is the heart of the timber. u and v reach two adjacent faces.
    // u x v points back down the grain, for the winding used by Mesh::cell.
    struct Section {V p,u,v;};
    static Section section(V p,V d,V across,float width,float depth) {
        V v=unit(cross(across,d));
        return {p,cross(d,v)*(.5f*width),v*(.5f*depth)};
    }
    // Duplicate the cap seam so the end grain can have its own coordinates.
    // Step down into the pith of a broken timber, leaving teeth around it.
    Seat fracture(Wood w,bool top,float damage,V axis,float seed) {
        int i=top?w.rows:0;
        V out=top?axis:neg(axis), center{};
        for(int j=0;j<w.sides;++j) center=center+vertices[w.at(i,j)].p;
        center=center*(1.f/w.sides);
        V pit=center-out*(damage*rnd(.36f,.75f));
        auto grain=[&](V p,float angle) {
            V v=p-center;
            return std::array<float,2>{length(v-axis*dot(v,axis)),angle};
        };
        auto face=[&](V a,V b,V c,float t,float s,float f) {
            if(top) {std::swap(b,c); std::swap(s,f);}
            V n=unit(cross(b-a,c-a));
            unsigned k=vertices.size();
            for(auto v:{std::pair<V,float>{a,t},{b,s},{c,f}}) {
                auto uv=grain(v.first,v.second);
                add(v.first,n,white,EndGrain,0,uv[0],uv[1],seed);
            }
            indices.insert(indices.end(),{k,k+1,k+2});
        };
        auto inner=[&](V p,int j) {
            return mix(center,p,.72f)-out*(damage*(.19f+.42f*noise(j%w.sides+unsigned(seed*1000))));
        };
        unsigned best=0;
        float slope=-2;
        for(int j=0;j<w.sides;++j) {
            V a=vertices[w.at(i,j)].p, b=vertices[w.at(i,j+1)].p;
            float t=float(j)/w.sides,s=float(j+1)/w.sides;
            if(damage>.02f) {
                V c=inner(a,j),d=inner(b,j+1);
                face(c,a,b,t,t,s); face(c,b,d,t,s,s);
                a=c; b=d;
            }
            face(pit,a,b,(t+s)*.5f,t,s);
            unsigned k=vertices.size()-3;
            float score=dot(vertices[k].n,out);
            if(score>slope) {best=k; slope=score;}
        }
        return seat(best,best+1,best+2);
    }
    // Sweep eased, weathered stock or a hewn spar. A small land inside each
    // arris takes the highlight. The long faces bow independently in between.
    Wood timber(const std::vector<Section>& path,float start=0,float finish=0,int round=0) {
        int rows=int(path.size())-1, sides=round?round:16;
        Wood w{unsigned(vertices.size()),rows,sides};
        float seed=rnd(0,9), along=0,phase=rnd(0,tau);
        for(int i=0;i<=rows;++i) {
            auto& q=path[i];
            V d=unit(cross(q.v,q.u));
            float a=length(q.u),b=length(q.v), radius=std::min(a,b)*.37f;
            float cut=i==0?start:i==rows?finish:0;
            if(i) along+=length(q.p-path[i-1].p);
            for(int j=0;j<=sides;++j) {
                int k=j%sides;
                float g=tau*k/sides,x=cosf(g),y=sinf(g);
                if(!round) {
                    // Three samples on each eased corner and one on the flat.
                    float ca=radius/a,cb=radius/b;
                    const float X[]={1,1,1-.293f*ca,1-ca,0},Y[]={0,1-cb,1-.293f*cb,1,1};
                    int f=k/4,h=f%2?4-k%4:k%4;
                    x=(f==1||f==2?-1:1)*X[h]; y=(f>=2?-1:1)*Y[h];
                }
                float wear=.028f*sinf(g*3+seed+along*2.7f)+.021f*cosf(g*5+along*7+phase);
                float split=noise(unsigned(seed*5000)+k*31);
                float chip=cut*(.35f*sinf(g+phase)+.20f*cosf(g*3+seed)+.93f*split*split-.43f);
                float bevel=(i==0||i==rows)?(.024f+std::min(.138f,cut*.85f)*(.5f+.4f*split)):0;
                V off=q.u*(x*(1+wear-bevel))+q.v*(y*(1-wear*.85f-bevel));
                // Keep each tooth in front of the neighbouring ring.
                float reach=length(path[i==0?1:i-1].p-q.p);
                float drift=(i==0?-1:1)*std::max(chip,-.54f*reach);
                cell(i,j,rows,sides);
                add(q.p+d*drift+off,off,white,Timber,0,along+drift,j/float(sides),seed);
            }
        }
        // Equal weight to neighbours on either side of a rounded corner,
        // including where the texture wraps. Don't smooth across the break.
        for(int i=0;i<=rows;++i) for(int j=0;j<sides;++j) {
            V p=vertices[w.at(i,j)].p,d=unit(cross(path[i].v,path[i].u));
            V a=p-vertices[w.at(i,j-1)].p,b=vertices[w.at(i,j+1)].p-p;
            V tangent=unit(a-d*dot(a,d))+unit(b-d*dot(b,d));
            V alongFace=vertices[w.at(std::min(rows,i+1),j)].p-vertices[w.at(std::max(0,i-1),j)].p;
            V n=unit(cross(alongFace,tangent));
            vertices[w.at(i,j)].n=n;
            if(!j) vertices[w.at(i,j)+sides].n=n;
        }
        for(bool top:{false,true}) {
            auto& q=top?path.back():path.front();
            Seat s=fracture(w,top,top?finish:start,unit(cross(q.v,q.u)),seed);
            if(top) w.end=s;
            if(top && finish>.07f) perches.push_back(s.p);
        }
        for(int i=0;i<rows;++i) {
            auto& a=path[i]; auto& b=path[i+1];
            V d=unit(b.p-a.p), v=unit(cross(a.u+b.u,d)),u=cross(d,v);
            float width=.5f*length(a.u+b.u),depth=.5f*length(a.v+b.v);
            if(round || (width<1.6f*depth && depth<1.6f*width)) {
                float m=round?.5f:.56f;
                world.capsule(a.p,b.p,(length(a.u)+length(a.v))*m,(length(b.u)+length(b.v))*m);
            } else world.box(mix(a.p,b.p,.5f),{.5f*length(b.p-a.p),width,depth},d,u,v);
        }
        return w;
    }
    Wood bar(V a,V b,V across,float wide,float deep,float cut=0,int rows=2) {
        V d=unit(b-a);
        std::vector<Section> path;
        for(int i=0;i<=rows;++i) {
            float t=float(i)/rows;
            path.push_back(section(mix(a,b,t),d,across,wide*(1-.07f*t),deep*(1-.11f*t)));
        }
        return timber(path,0,cut);
    }
    // Lathe in Garden turns in the other direction to Mesh::cell. Reverse
    // its triangles here, including the inside of hollow ironwork.
    void turned(V p,V axis,const std::vector<std::array<float,2>>& profile,int n,float mat,float seed) {
        unsigned start=indices.size(), first=vertices.size();
        lathe(p,axis,profile,n,white,mat,.027f,seed);
        for(size_t i=start;i<indices.size();i+=3) std::swap(indices[i+1],indices[i+2]);
        for(size_t i=first;i<vertices.size();++i) {
            int row=int(i-first)/(n+1);
            vertices[i].a1=profile[row][1];
        }
    }
    void peg(Seat s) {
        float r=rnd(.016f,.029f),h=rnd(.012f,.064f);
        turned(s.p,s.n,{{0,-.022f},{r,-.022f},{r*.94f,h*.78f},{r*.80f,h},{0,h*.93f}},7,
               rnd()<.7f?float(Timber):float(Iron),rnd(0,9));
    }
    static float station(int i) {return std::clamp(-7.35f+.60f*i,-Hull::half,Hull::half);}
    V side(float x,float v,float s) const {return hull.world(Hull::side(x,v,s));}
    V outward(float x,float v,float s) const {
        V along=side(x+.035f,v,s)-side(x-.035f,v,s);
        V high=side(x,v+.01f,s)-side(x,std::max(.001f,v-.01f),s);
        return unit(cross(along,high))*s;
    }
    V rib(float x,float v,float s) const {
        return side(x,v,s)-outward(x,v,s)*(.096f-.034f*v);
    }
    // Notches in both sides line up with the passage through the hold.
    void frames(float s) {
        const V fore=hull.turn({1,0,0});
        const float nearTop[]={1.04f,.91f,.92f,.754f,.70f,.80f,.47f,.97f,.72f,1.04f,.62f,
            .85f,.52f,.95f,.81f,.63f,.33f,.27f,.83f,.72f,.95f,.84f,1.02f,.81f,1.03f};
        for(int i=0;i<25;++i) {
            float x=station(i), top=s<0?nearTop[i]:i==8||i==9?.41f:i==10?.85f:rnd(.93f,1.06f);
            float width=rnd(.177f,.245f),depth=rnd(.225f,.265f);
            float crook=rnd(-.056f,.056f);
            int rows=std::max(5,int(top*(s<0?15:11)));
            std::vector<Section> path;
            for(int k=0;k<=rows;++k) {
                float t=float(k)/rows,v=lerpf(.006f,top,t);
                V p=rib(x,v,s)+fore*(crook*t*t*t);
                V d=unit(rib(x,v+.02f,s)-rib(x,std::max(.002f,v-.02f),s));
                path.push_back(section(p,d,fore,width*(1.13f-.31f*t),depth*(1.10f-.34f*t)));
            }
            float breakage=rnd(.055f,.18f)*(top<.9f?1.45f:1);
            Wood w=timber(path,0,breakage);
            int face=12; // Outboard here, inboard on the far side.
            for(int j=rows-2;j>=rows/2;j-=3) {
                Seat q=on(w,j,face-1,.32f,rnd(.12f,.60f));
                if(s<0 || i%3==0) peg(q);
            }
            int j=rows-1;
            Seat q=on(w,j,face,.41f,.25f);
            if(i%3==0 || s<0) patches.push_back(i==15?on(w,j,8):q);
            if(s<0 && top>.45f) {
                Seat low=on(w,rows-3,face+(i%2?1:-2));
                if(i%3==2) cups.push_back(low);
                else patches.push_back(low);
            }
            if((s<0 && (i==4||i==11||i==20||i==23)) || (s>0 && (i==12||i==21))) vases.push_back(i==11||i==20||i==23?w.end:q);
            if((s<0 && (i==2||i==14||i==22)) || (s>0 && i==16)) reeds.push_back(w.end);
            if((s<0 && (i==7||i==21)) || (s>0 && (i==5||i==13))) fans.push_back(w.end);
            // Sister futtocks taper out down by the turn of the bilge.
            if((i==2||i==7||i==13||i==18||i==22) && top>.7f) {
                std::vector<Section> sister;
                for(int k=rows/3;k<rows;++k) {
                    Section a=path[k];
                    float f=ease((k-rows/3)*.47f);
                    a.p=a.p+unit(a.u)*(length(a.u)+.069f*f-.025f);
                    a.u=a.u*(.14f+.61f*f); a.v=a.v*.86f;
                    sister.push_back(a);
                }
                timber(sister,.015f,rnd(.09f,.20f));
            }
        }
    }
    // Neighbouring strakes use the very same seam curve and stations. Their
    // bevels lap by 24 mm. Missing runs end at a frame plus a sprung tongue.
    static float seam(int k,float x) {
        return .012f+k*.090f+.0065f*sinf(.83f*x+k*2.5f)+.004f*cosf(1.9f*x-.7f*k);
    }
    void strake(float s,int k,int first,int last) {
        float thick=(k==3||k==9)?.142f:rnd(.093f,.112f);
        int i=first;
        while(i<last) {
            int stop=i+4+(k+2*i+16)%3;
            if(last-stop<3) stop=last;
            bool tornL=i==first && first!=-1,tornR=stop==last && last!=25;
            std::vector<Section> path;
            float curl=rnd(.055f,.22f);
            auto plank=[&](float x,float spring) {
                float a=seam(k,x),b=seam(k+1,x);
                V n=outward(x,(a+b)*.5f,s);
                V lo=side(x,a,s), hi=side(x,b,s);
                V width=hi-lo;
                path.push_back({mix(lo,hi,.5f)+n*(thick*.40f+curl*spring),
                                width*.5f+unit(width)*.012f,n*(-s*.5f*thick)});
            };
            if(tornL) plank(station(i)-rnd(.26f,.49f),1);
            for(int j=i;j<stop;++j) {
                float x=station(j),next=station(j+1);
                plank(x-(j==i && !tornL && j!=-1?.012f:0),j==i && tornL?.13f:0);
                plank((x+next)*.5f,0);
            }
            plank(station(stop)+(!tornR && stop!=25?.012f:0),tornR?.11f:0);
            if(tornR) plank(station(stop)+rnd(.23f,.48f)*(s<0 && k>=8?.58f:1.f),1);
            Wood w=timber(path,tornL?rnd(.14f,.30f):.004f,tornR?rnd(.11f,.29f):.004f);
            // The face looking at the viewer, inside on the other side.
            if(s<0 && k>2) {
                for(int j=1+tornL;j<w.rows-1;j+=2)
                    peg(on(w,j,4,.91f,.42f));
            }
            if(tornL || tornR) {
                int j=tornL?0:w.rows-1;
                Seat q=on(w,j,5);
                if(k%3==0) cups.push_back(q);
                else if(k%3==1) patches.push_back(q);
                if(k>3 && k%2==0) tufts.push_back(on(w,j,8));
            } else if(k>4 && i%2==0) patches.push_back(on(w,w.rows/2,4));
            i=stop;
        }
    }
    void shellPlanking() {
        // A broad opening to starboard, another splintered out towards the bow.
        for(int k=0;k<11;++k) {
            if(k<5) strake(1,k,-1,25);
            else {
                strake(1,k,-1,k==6||k==9?6:7);
                int start=k==10?12:11;
                if(k>=6 && k<=8) {
                    strake(1,k,start,k==7?15:16);
                    strake(1,k,k==6?19:20,25);
                } else strake(1,k,start,25);
            }
        }
        // On the camera side the diagonally torn shell exposes the hold.
        const int left[]={25,25,25,15,12,9,5,4,2,1,1};
        const int right[]={25,25,25,18,19,18,19,20,22,22,24};
        for(int k=0;k<11;++k) {
            if(k==4) {
                strake(-1,k,-1,6); strake(-1,k,9,left[k]);
            } else if(k==5) {
                strake(-1,k,-1,4); strake(-1,k,7,left[k]);
            } else strake(-1,k,-1,left[k]);
            if(right[k]<25) strake(-1,k,right[k],25);
        }
    }
    // Clamp running along the inboard faces, with lodging knees below the
    // surviving deck beams. Camber is shared with the boards above.
    static float deck(float x) {return lerpf(Hull::rise(x),Hull::sheer(x),.754f);}
    void deckWork() {
        V fore=hull.turn({1,0,0}),up=hull.turn({0,1,0}),right=hull.turn({0,0,1});
        auto shelf=[&](int first,int last,float s,float v,float inset) {
            std::vector<Section> path;
            for(int i=first;i<=last;++i) {
                float x=station(i);
                V p=side(x,v,s)-right*(s*inset);
                V d=unit(side(x+.1f,v,s)-side(x-.1f,v,s));
                path.push_back(section(p,d,up,.155f,.16f));
            }
            return timber(path,.067f,.105f);
        };
        for(float s:{1.f,-1.f}) {
            shelf(1,s>0?7:5,s,.71f,.21f);
            shelf(18,24,s,.71f,.20f);
        }
        shelf(10,18,1,.71f,.20f);
        // Remains of the heavy port rail under the fallen mast.
        Wood rail=shelf(18,21,-1,.766f,.065f);
        patches.push_back(on(rail,1,14));
        auto crown=[](float t) {return .083f*(1-t*t);};
        for(int i:{1,3,5,7,11,14,18,20,22,24}) {
            float x=station(i),span=fabsf(Hull::side(x,.754f,1).z)-.105f;
            bool whole=i<=5||i>=18;
            float stop=whole?-1.f:i==11?.33f:.06f;
            std::vector<Section> path;
            int count=whole?8:5;
            for(int j=0;j<=count;++j) {
                float f=float(j)/count,t=lerpf(1,stop,f);
                V p=hull.world({x,deck(x)+crown(t)-(whole?0:.31f*f*f),span*t});
                path.push_back(section(p,neg(right),fore,.21f,.19f));
            }
            Wood beam=timber(path,0,whole?.014f:.23f);
            if(!whole) {
                tufts.push_back(on(beam,count-1,12));
                patches.push_back(on(beam,count-1,14));
            }
            for(float s:{-1.f,1.f}) {
                if(!whole && s<0) continue;
                V p=path.front().p+right*((s-1)*span);
                V in=right*(-s);
                // A grown knee curves from the frame into the beam soffit.
                std::vector<Section> knee;
                for(int j=0;j<=4;++j) {
                    float t=j*.25f;
                    // Shorter arms at the narrowing ends leave the hatch clear.
                    float reach=std::min(1.f,span*.56f);
                    V q=p+in*(.118f+.44f*t*t*reach)-up*(.108f+.48f*(1-t)*(1-t)*reach);
                    knee.push_back(section(q,unit(in*t+up*(1-t)),fore,.16f,.15f+.13f*sinf(pi*t)));
                }
                Wood brace=timber(knee);
                peg(on(brace,2,i%2?0:8));
            }
        }
        for(int k=-3;k<=3;++k) {
            if(k==-1) continue;
            float z=k*.30f;
            std::vector<Section> board;
            for(int i=0;i<=9;++i) {
                float x=station(1)-.25f+i*.30f;
                float t=z/(fabsf(Hull::side(x,.754f,1).z)-.105f);
                V p=hull.world({x,deck(x)+crown(t)+.126f,z});
                if(i==9) p=p+fore*rnd(.08f,.53f)+up*rnd(-.16f,.11f);
                // The boards meet: sun through open seams would lie across the
                // frames below as rows of bright dashes.
                p.y+=k%2?.007f:0.f;
                board.push_back(section(p,fore,right,.312f,.078f));
            }
            timber(board,.05f,.17f);
        }
    }
    void skeleton() {
        V right=hull.turn({0,0,1});
        frames(-1); frames(1);
        shellPlanking();
        std::vector<Section> keel;
        for(int i=0;i<=28;++i) {
            float x=-7.6f+15.2f*i/28;
            V d=unit(hull.turn({.1f,Hull::rise(x+.05f)-Hull::rise(x-.05f),0}));
            keel.push_back(section(hull.world({x,Hull::rise(x)-.05f,0}),d,right,.31f,.37f));
        }
        timber(keel);
        for(float s:{-1.f,1.f}) {
            float x=Hull::half*s;
            V bottom=hull.world({x,Hull::rise(x)-.13f,0}),top=hull.world({x+s*.09f,Hull::sheer(x)+.19f,0});
            bar(bottom,top,right,.36f,.395f,.13f,8);
        }
        deckWork();
    }
    // A closed hoop, for bindings, iron eyes and the links of the cable.
    void hoop(V p,V axis,V u,float a,float b,float wire,float mat,int steps=18) {
        V v=unit(cross(axis,u)); u=cross(v,axis);
        float seed=rnd(),along=0;
        V prev=u*a;
        for(int i=0;i<=steps;++i) {
            float g=tau*(i%steps)/steps;
            V o=radial(u*a,v*b,g), out=unit(radial(u*b,v*a,g));
            along+=length(o-prev); prev=o;
            for(int j=0;j<=6;++j) {
                cell(i,j,steps,6);
                V n=radial(out,axis,tau*(j%6)/6);
                add(p+o+n*wire,n,mat==Rope?hemp:white,mat,0,along,j/6.f,seed);
            }
        }
    }
    static V sag(V a,V b,float drop,float t) {
        return mix(a,b,t)-sky*(4*drop*t*(1-t));
    }
    void line(V a,V b,float drop,float radius) {
        int rows=std::max(6,int(length(b-a)*5));
        V u=lateral(unit(b-a));
        float seed=rnd(),along=0;
        unsigned first=vertices.size();
        V last=a;
        for(int i=0;i<=rows;++i) {
            float t=float(i)/rows;
            V p=sag(a,b,drop,t),d=unit(b-a-sky*(4*drop*(1-2*t))), v=unit(cross(u,d));
            along+=length(p-last);
            for(int j=0;j<=7;++j) {
                cell(i,j,rows,7);
                V n=radial(cross(d,v),v,tau*(j%7)/7);
                add(p+n*radius,n,hemp,Rope,0,along,j/7.f,seed);
            }
            if(i && (i%3==0 || i==rows))
                world.capsule(sag(a,b,drop,float((i-1)/3*3)/rows),p,radius,radius);
            last=p;
        }
        for(bool end:{false,true}) {
            unsigned k=vertices.size(),ringStart=first+(end?rows*8:0);
            V normal=unit((end?b-a:a-b)+sky*(4*drop));
            add(end?b:a,normal,hemp,Rope,0,end?along:0,.5f,seed);
            for(unsigned j=ringStart;j<ringStart+7;++j)
                indices.insert(indices.end(),{k,j+end,j+!end});
        }
    }
    void band(V p,V d,float r,float width) {
        float h=width*.5f;
        turned(p,d,{{r*.84f,-h},{r+.008f,-h},{r+.017f,-h*.82f},{r+.017f,h*.80f},
                    {r+.009f,h},{r*.84f,h},{r*.84f,-h}},18,Iron,rnd());
    }
    void deadeye(V p,V up,V front) {
        V side=unit(cross(up,front)); up=cross(front,side);
        // Bore the three lights right through the block. In each third of
        // the disc, loft from the perimeter to a bevel and down the bore.
        float seed=rnd(0,9);
        constexpr int arc=8;
        for(int k=0;k<3;++k) {
            V u=radial(up,side,tau*k/3), v=cross(front,u), hole=p+u*.078f;
            for(int j=0;j<=arc+2;++j) {
                float a=pi/3*(2.f*(j-1)/arc-1);
                V edge=(j==0 || j==arc+2)?p:p+radial(u,v,a)*.148f;
                V n=unit(edge-hole);
                // The boundary runs counter-clockwise seen from the front.
                // Pair the ends of the three sectors along their radial cuts.
                for(int i=0;i<=5;++i) {
                    float offset[]={-.059f,-.057f,-.041f,.041f,.057f,.059f};
                    V q=(i==0||i==5)?edge:hole+n*((i==1||i==4)?.034f:.026f);
                    V norm=i==0?neg(front):i==5?front:unit(neg(n)+front*(i==4?.70f:i==1?-.70f:0));
                    // j follows the circle, i moves inward on the back.
                    if(j<arc+2 && i<5) {
                        unsigned b=vertices.size();
                        indices.insert(indices.end(),{b,b+1,b+6,b+6,b+1,b+7});
                    }
                    add(q+front*offset[i],norm,white,Timber,0,dot(q-p,side),.50f+dot(q-p,up),seed);
                }
            }
        }
        for(int i=0;i<=1;++i) for(int j=0;j<=arc*3;++j) {
            V n=radial(up,side,tau*(j%(arc*3))/(arc*3));
            cell(i,j,1,arc*3);
            add(p+n*.148f+front*(i?.059f:-.059f),n,white,Timber,0,i*.118f,j/(arc*3.f),seed);
        }
        hoop(p,front,side,.154f,.154f,.018f,Iron);
        world.ball(p,.164f);
    }
    Wood spar(V a,V b,float r0,float r1,float split,int n) {
        V d=unit(b-a),across=lateral(d);
        std::vector<Section> path;
        for(int i=0;i<=n;++i) {
            float f=float(i)/n,r=lerpf(r0,r1,f);
            path.push_back(section(mix(a,b,f),d,across,r*2,r*1.94f));
        }
        return timber(path,split,.055f,r0>.18f?18:12);
    }
    void spars() {
        V fore=hull.turn({1,0,0}),right=hull.turn({0,0,1}),up=hull.turn({0,1,0});
        // The broken lower mast has wrenched its step over towards the bilge.
        V foot=hull.world({1.03f,.42f,-.90f}), stump=hull.world({.64f,4.7f,-.15f});
        bar(foot-right*.14f,foot+right*1.16f-up*.19f,fore,.59f,.32f,.065f,4);
        V pole=unit(stump-foot);
        Wood lower=spar(stump,foot,.206f,.247f,.36f,17);
        band(stump-pole*.38f,pole,.218f,.086f);
        band(stump-pole*.82f,pole,.22f,.115f);
        band(stump-pole*2.12f,pole,.238f,.089f);
        cups.push_back(facing(lower,2,neg(right)));
        patches.push_back(facing(lower,5,neg(right)));
        vases.push_back(facing(lower,7,fore-right));

        // Settle the fallen spar on two bearings: the heavy rail at frame
        // nineteen and a partially buried head. The heel projects inboard.
        V contact=side(station(19),.766f,-1)+right*.065f+up*.072f+sky*.161f;
        V head={5.58f,ground(5.58f,-3.24f)+.037f,-3.24f};
        V d=unit(head-contact),heel=contact-d*3.43f;
        Wood mast=spar(heel,head,.222f,.141f,.33f,25);
        float len=length(head-heel);
        V y=unit(cross(d,V{0,0,-1})), z=cross(y,d);
        for(float f:{.067f,.135f,.43f,.74f,.885f,.953f})
            band(mix(heel,head,f),d,lerpf(.222f,.141f,f)+.003f,f<.10f?.116f:.078f);
        // Trestle-tree cheeks, the cap and a pair of rope wooldings.
        for(float s:{-1.f,1.f}) {
            V p=head-d*.86f+y*(s*.15f);
            bar(p-d*.41f,p+d*.31f,z,.225f,.131f,.042f,4);
        }
        bar(head-d*.52f-y*.28f,head-d*.52f+y*.28f,z,.355f,.169f,.035f);
        for(int j=0;j<4;++j)
            hoop(heel+d*(.98f+j*.042f),d,y,.208f,.209f,.023f,Rope);
        // The yard is lashed to the seaward face, offset by both radii.
        V crossing=contact+d*.91f, knot=crossing+z*.256f;
        V a=knot-y*1.82f,b=knot+y*1.73f;
        Wood yard=spar(b,a,.101f,.082f,.164f,15);
        for(float f:{.10f,.36f,.64f,.91f}) band(mix(a,b,f),y,lerpf(.082f,.101f,f),.068f);
        for(int i=-1;i<=1;++i) {
            V axis=unit(y+d);
            hoop(crossing+z*.08f+axis*(i*.035f),axis,z,.256f,.275f,.021f,Rope,24);
        }
        // The stays have gone slack. One still bears a deadeye underneath
        // the yard, with a line reeved back to the head.
        V collar=stump-pole*.45f, block=b-y*.18f-sky*.65f;
        line(collar,heel+d*(.135f*len),.44f,.023f);
        line(collar,b-y*.26f,.82f,.021f);
        line(b-y*.18f,block+sky*.14f,.025f,.021f);
        deadeye(block,sky,z);
        line(block-sky*.12f,head-d*.66f,.48f,.022f);
        line(heel+d*(.43f*len),rib(station(13),.89f,-1),.55f,.018f);
        for(int i:{2,5,8,9,12,13,17,20,21,23}) {
            cups.push_back(facing(mast,i,z+y*(i%3-.94f)));
            patches.push_back(facing(mast,i,z+y*(i%5-1.7f)));
        }
        for(int i:{2,6,10,15,20}) tufts.push_back(facing(mast,i,neg(sky)));
        vases.push_back(facing(mast,11,sky+z*.55f));
        for(int i:{3,6,9,11}) cups.push_back(facing(yard,i,z));

        // Bowsprit, stepped inboard and gammoned to the stem.
        V base=hull.world({6.94f,3.66f,0}),tip=hull.world({10.6f,5.2f,0});
        V axis=unit(tip-base);
        Wood sprit=spar(tip,base,.08f,.163f,.134f,12);
        for(float t:{.18f,.29f,.82f,.95f}) band(mix(base,tip,t),axis,lerpf(.163f,.08f,t),.073f);
        for(int i=0;i<4;++i)
            hoop(mix(base,tip,.22f+i*.012f),axis,right,.154f,.157f,.025f,Rope);
        line(mix(base,tip,.94f),hull.world({7.6f,2.82f,0}),.48f,.028f);
        line(mix(base,tip,.82f),rib(station(22),.96f,-1),.75f,.021f);
        tufts.push_back(on(sprit,4,3)); patches.push_back(on(sprit,8,7));
    }
    // Soft growth uses closed rings with the same winding as the timbers.
    // Derive normals from the deformed wall, also on the inside of a cup.
    void smooth(unsigned first,int rows,int sides) {
        auto point=[&](int i,int j) {return vertices[first+i*(sides+1)+(j+sides)%sides].p;};
        for(int i=1;i<rows;++i) for(int j=0;j<=sides;++j) {
            V p=point(i,j);
            V slope=unit(point(i+1,j)-p)+unit(p-point(i-1,j));
            V n=cross(slope,point(i,j+1)-point(i,j-1));
            if(length(n)>1.e-6f) vertices[first+i*(sides+1)+j].n=unit(n);
        }
    }
    // A flattened, lobed pad that grips the substrate, also used for the
    // common foot of a cluster. The long axis follows the grain.
    void pad(Seat s,float lengthwise,float wide,float thick,V color,float mat,int sides=9) {
        V u=unit(s.t-s.n*dot(s.t,s.n)),v=cross(u,s.n);
        unsigned first=vertices.size();
        float seed=rnd(),ph=tau*seed;
        for(int i=0;i<=5;++i) for(int j=0;j<=sides;++j) {
            float a=tau*(j%sides)/sides,t=pi*i/5;
            float lobe=1+.096f*sinf(3*a+ph)+.062f*sinf(5*a-ph+t*1.5f);
            float r=(i==0||i==5)?0:sinf(t)*lobe;
            V out=radial(u*lengthwise,v*wide,a);
            V p=s.p+out*r-s.n*(thick*cosf(t)*(.92f+.35f*r*cosf(a*4+ph)));
            cell(i,j,5,sides);
            add(p,s.n*(i?1.f:-1.f),color*(.69f+i*.067f),mat,0,i*.2f,float(j)/sides,seed);
        }
        smooth(first,5,sides);
    }
    // Rims are not level. A thicker lip turns back down into a shaded
    // cavity, whose floor sits well below the narrowest part of the throat.
    void cup(V root,V axis,V color,float h,float r,bool shell) {
        int sides=shell?7:14, outer=shell?2:9,rows=outer+5;
        float seed=rnd(),phase=seed*tau,flare=rnd(.70f,1.24f);
        V u=lateral(axis),v=cross(u,axis),bend=radial(u,v,phase)*r*(shell?.08f:.51f);
        unsigned first=vertices.size();
        for(int i=0;i<=rows;++i) {
            float t=float(i)/outer, width=0,brightness=1;
            if(i==0) {t=-.07f; brightness=.48f;}
            else if(i<outer) {
                width=shell?1.14f:.64f+.40f*ease(t*1.75f)+.085f*sinf(10*t+phase);
                brightness=.50f+.48f*t;
                if(shell) t=.04f;
            } else {
                const float level[]={.89f,.982f,1,.94f,.56f,.40f};
                const float radii[]={1,.98f,.74f,.615f,.46f,0};
                const float light[]={.97f,1.15f,1.06f,.58f,.18f,.055f};
                t=level[i-outer]; width=radii[i-outer]*(shell?.68f:flare); brightness=light[i-outer];
            }
            for(int j=0;j<=sides;++j) {
                float a=tau*(j%sides)/sides;
                float lip=.075f*sinf(2*a+phase)+.045f*cosf(3*a-phase)+.03f*sinf(a*5+phase);
                float knobs=.067f*sinf(a*4+phase+t*9)+.05f*cosf(a*6-t*13+phase)+.084f*cosf(3*a+t*3);
                V d=radial(u,v,a);
                V p=root+axis*(h*t+r*lip*ease((t-.55f)*3))+bend*(t*t)+d*(r*width*(1+knobs));
                cell(i,j,rows,sides);
                add(p,axis*(i?1.f:-1.f),color*brightness,shell?float(Shell):float(Sponge),
                    0,sat(t),j/float(sides),seed);
            }
        }
        smooth(first,rows,sides);
        if(!shell) world.capsule(root,root+axis*(h*.94f)+bend,r*.82f,r*flare);
    }
    void colony(Seat s,float h,V tint) {
        V u=s.t,v=cross(u,s.n);
        pad(s,h*.35f,h*.28f,h*.158f,tint,Sponge,13);
        int count=3+int(rnd()*3);
        float ph=rnd(0,tau);
        for(int k=0;k<count;++k) {
            float angle=ph+tau*k/count;
            V ray=radial(u,v,angle);
            V axis=unit(s.n+sky*.82f+ray*rnd(.24f,.43f));
            float size=k==0?h:h*rnd(.48f,.93f);
            V root=s.p+ray*(h*.126f)+s.n*(h*.025f);
            cup(root,axis,tint*rnd(.86f,1.09f),size,h*rnd(.105f,.176f),false);
        }
        world.ball(s.p,h*.23f);
    }
    void shells(Seat s) {
        V u=s.t,v=cross(u,s.n);
        V pink={.51f,.235f,.195f};
        pad(s,.116f,.088f,.043f,pink,StonyCoral);
        // A crowded patch of acorn barnacles with a few dark, paired valves.
        for(int j=0;j<8;++j) {
            float a=j*2.40f,t=sqrtf(j/8.f);
            V ray=radial(u,v,a),p=s.p+(u*(.089f*cosf(a))+v*(.062f*sinf(a)))*t+s.n*(.024f-.012f*t);
            float r=rnd(.020f,.037f);
            if(j==4 || j==7) {
                V dir=unit(ray+s.n*.47f);
                for(float k:{-1.f,1.f}) {
                    V n=unit(s.n+cross(s.n,dir)*(.33f*k));
                    pad({p+cross(s.n,dir)*(.008f*k)+s.n*.013f,n,dir},.048f,.015f,.021f,
                        {.21f,.135f,.13f},Shell,7);
                }
            } else {
                V color=mix({.49f,.35f,.25f},{.90f,.78f,.57f},rnd());
                cup(p,unit(s.n+ray*(.36f*t)),color,r*rnd(.94f,1.63f),r,true);
            }
        }
        world.ball(s.p,.088f);
    }
    void crust(Seat s,float scale) {
        const V colors[]={{.62f,.23f,.29f},{.68f,.31f,.11f},{.41f,.115f,.17f},
                          {.47f,.36f,.19f},{.50f,.25f,.33f},{.36f,.36f,.13f}};
        V c=colors[int(rnd()*6)];
        float r=scale*rnd(.061f,.132f);
        pad(s,r*1.26f,r*.90f,r*.36f,c,StonyCoral);
        // Lobes curl over the arris. Each one intersects the central mat.
        for(int i=0;i<5;++i) {
            V v=radial(s.t,cross(s.t,s.n),i*2.40f);
            V p=s.p+v*(r*rnd(.40f,.84f))+s.n*(r*.17f);
            float w=r*rnd(.35f,.72f);
            pad({p,unit(s.n+v*.72f),v},w,w*.85f,w*rnd(.39f,.72f),c*rnd(.77f,1.10f),Sponge,s.p.z<0?9:7);
        }
        world.ball(s.p,r*.84f);
    }
    // Rows of bifurcating veins with lateral anastomoses. Points of the
    // neighbouring rows are shared by position and have identical sway.
    void seaFan(Seat s,float size,V color) {
        V rise=unit(sky+s.n*.40f);
        V side=unit(cross(rise,V{rnd(-.43f,.43f),.1f,-1})),normal=cross(side,rise);
        V root=s.p+s.n*(size*.085f)+rise*(size*.13f);
        float seed=rnd(),phase=seed*tau;
        pad(s,.115f,.083f,.062f,color*.72f,SeaFan);
        tube(s.p-s.n*.015f,s.p+s.n*(size*.10f),root,[&](float t){return size*(.033f-.013f*t);},
             5,7,color,SeaFan,0,0,seed);
        auto branch=[&](V a,V b,float r) {
            V w=unit(cross(normal,b-a))*r;
            for(int i=0;i<=1;++i) for(int j=0;j<=2;++j) {
                V p=i?b:a;
                float h=sat(dot(p-root,rise)/size);
                cell(i,j,1,2);
                V offset=w*((j-1)*(i?.87f:1.08f));
                add(p+offset-normal*(j==1?0:.27f*r),unit(normal+offset*(.6f/r)),color*(.70f+.45f*h+.12f*rnd()),
                    SeaFan,h*h*size*.072f,h,j*.5f,seed);
            }
        };
        std::vector<V> last{root};
        int layers=s.p.z<1?23:19;
        for(int i=1;i<=layers;++i) {
            float f=float(i)/layers;
            int count=2+int(f*layers*1.95f);
            std::vector<V> row;
            for(int j=0;j<count;++j) {
                float u=(j+rnd(-.32f,.32f))/(count-1);
                float a=(u-.5f)*2.54f+.076f*sinf(4*f+phase);
                float t=f+rnd(-.28f,.28f)/layers;
                float r=size*t*(.81f+.072f*sinf(a*7+phase)+.043f*sinf(a*13-phase));
                float x=r*.87f*sinf(a),z=size*(.15f*t*t+.08f*t*sinf(4*a+phase));
                V p=root+rise*(r*cosf(a))+side*x+normal*z;
                row.push_back(p);
                int k=std::clamp(int((last.size()-1)*u+.50f),0,int(last.size())-1);
                float thick=std::max(.0063f,size*(.014f-.010f*f))*(j%4?.79f:1.17f);
                branch(last[k],p,thick);
                if(j && i>=3 && rnd()<.80f) branch(row[j-1],p,thick*.69f);
                if(i==layers && rnd()<.7f) branch(p,p+(p-last[k])*rnd(.38f,1.f),.0055f);
            }
            last=std::move(row);
        }
        world.ball(root,size*.10f);
    }
    void plumes(Seat s,float h) {
        V c={.76f,.47f,.17f},u=unit(cross(sky,V{.31f,0,-1}));
        pad(s,.090f,.079f,.047f,c*.67f,SeaFan);
        float seed=rnd();
        for(int i=-3;i<=3;++i) {
            float f=i/3.f,len=h*(1-.24f*f*f)*rnd(.78f,1.03f);
            V p=s.p+u*(.023f*f),bend=s.n*(h*.16f);
            V a=p+sky*(len*.40f)+bend+u*(h*f*.10f);
            V b=p+sky*len+bend+u*(h*(f*.34f+.18f));
            tube(p,a,b,[](float t){return .014f-.008f*t;},9,5,c*rnd(.74f,1.11f),SeaFan,0,.058f*len,seed);
        }
        world.ball(s.p,.085f);
    }
    void weed(Seat s,float h,bool hanging) {
        V color=hanging?V{.48f,.28f,.13f}:V{.27f,.39f,.094f};
        for(int k=0;k<10;++k) {
            V ray=radial(s.t,cross(s.t,s.n),k*2.40f);
            V d=unit(s.n*.77f+ray*rnd(.30f,1.16f)+sky*(hanging?-1.f:.72f));
            V u=lateral(d),drift=V{.35f,hanging?-.48f:.19f,.06f};
            float seed=rnd(),lengthwise=h*rnd(.44f,1.08f),width=rnd(.009f,.022f);
            for(int i=0;i<=6;++i) {
                float t=i/6.f,phase=t*7+seed*tau;
                V p=s.p-s.n*.009f+(d*t+drift*(t*t)+u*(.087f*t*sinf(phase)))*lengthwise;
                V along=d+drift*(2*t)+u*(.087f*sinf(phase)+.61f*t*cosf(phase));
                V across=rotate(u,d,t*1.2f+seed*5);
                V n=unit(cross(along,across));
                for(int j=-1;j<=1;++j) {
                    cell(i,j+1,6,2);
                    float w=width*(.15f+sinf(pi*t))*(1+.16f*cosf(phase*3));
                    add(p+across*(w*j)+n*(j?0:w*.26f),n,color*(.49f+.65f*t),Weed,
                        lengthwise*.13f*t*t,t,(j+1)*.5f,seed);
                }
            }
        }
    }
    void dress() {
        int k=0;
        for(auto& s:vases) {
            const V colors[]={{.79f,.32f,.10f},{.64f,.22f,.24f},{.85f,.52f,.135f},{.47f,.14f,.28f}};
            colony(s,rnd(.28f,.49f),colors[k++%4]);
        }
        k=0;
        for(auto& s:fans) {
            const V c[]={{.76f,.31f,.10f},{.59f,.17f,.24f},{.78f,.49f,.18f},{.62f,.23f,.31f}};
            seaFan(s,rnd(.76f,1.07f),c[k++%4]);
        }
        for(auto& s:reeds) plumes(s,rnd(.54f,.97f));
        for(auto& s:tufts) weed(s,rnd(.15f,.34f),true);
        for(auto& s:cups) shells(s);
        for(auto& s:patches) {
            crust(s,s.p.z<1?1.08f:.83f);
            if(s.p.z<1 && rnd()<.35f) weed(s,rnd(.14f,.30f),false);
        }
    }
    void gun(V p,float yaw) {
        // Set the cascabel into the sand and rest the forward reinforce
        // across a partly buried carriage cheek.
        V along={cosf(yaw),0,sinf(yaw)},side=unit(cross(along,sky));
        V q=p+along*1.34f;
        p.y=ground(p.x,p.z)+.128f; q.y=ground(q.x,q.z)+.206f;
        V d=unit(q-p);
        bar(q-side*.44f-sky*.175f,q+side*.39f-sky*.175f,d,.187f,.192f,.086f,4);
        turned(p,d,{{0,-.218f},{.052f,-.206f},{.076f,-.171f},{.073f,-.128f},{.046f,-.084f},
                    {.119f,-.047f},{.19f,.018f},{.199f,.047f},{.204f,.077f},{.18f,.104f},
                    {.170f,.64f},{.186f,.66f},{.186f,.70f},{.163f,.73f},{.146f,1.05f},
                    {.158f,1.06f},{.154f,1.10f},{.131f,1.13f},{.108f,1.59f},{.134f,1.70f},
                    {.149f,1.72f},{.148f,1.78f},{.126f,1.81f},{.075f,1.81f},{.068f,1.78f},
                    {.065f,1.22f},{0,1.21f}},22,Iron,rnd());
        V trunnion=p+d*.777f;
        turned(trunnion,side,{{0,-.265f},{.065f,-.265f},{.071f,-.25f},{.071f,.25f},
                              {.065f,.265f},{0,.265f}},12,Iron,rnd());
        world.capsule(p-d*.035f,p+d*1.78f,.195f,.14f);
        world.capsule(trunnion-side*.26f,trunnion+side*.26f,.067f,.067f);
        V n=unit(cross(side,d));
        perches.push_back(trunnion+n*.15f);
        patches.push_back({p+d*.40f+n*.17f,n,d});
        cups.push_back({p+d*1.07f+n*.148f,n,d});
    }
    void anchor(V crown,float yaw) {
        crown.y=ground(crown.x,crown.z)-.058f;
        V across={cosf(yaw),0,sinf(yaw)},face=cross(sky,across);
        V d=unit(sky+across*.45f-face*.36f),side=unit(cross(face,d)),axis=cross(d,side);
        V top=crown+d*2.14f;
        turned(crown,d,{{0,-.06f},{.114f,0},{.093f,.27f},{.064f,1.87f},{.086f,1.91f},
                       {.087f,2.14f},{.052f,2.18f},{0,2.18f}},10,Iron,rnd());
        world.capsule(crown,top,.09f,.072f);
        for(float s:{-1.f,1.f}) {
            V tip=crown+side*(s*.87f)+d*.63f,ctrl=crown+side*(s*.65f)-d*.10f;
            unsigned arm=vertices.size();
            tube(crown,ctrl,tip,[](float t){return .108f-.057f*t;},10,9,white,Iron);
            for(bool end:{false,true}) {
                unsigned k=vertices.size(),start=arm+(end?100:0);
                add(end?tip:crown,end?tip-ctrl:crown-ctrl,white,Iron);
                for(unsigned j=start;j<start+9;++j) indices.insert(indices.end(),{k,j+end,j+!end});
            }
            V mid=mix(mix(crown,tip,.5f),ctrl,.5f);
            world.capsule(crown,mid,.108f,.08f);
            world.capsule(mid,tip,.08f,.055f);
            // Broad pointed palms, forged flat in the plane of the arms.
            V edge=unit(d+side*(s*.51f)),u=cross(edge,axis);
            const float width[]={0,.081f,.198f,.18f,0},height[]={-.21f,-.12f,-.035f,.035f,.33f};
            unsigned first=vertices.size();
            for(int i=0;i<5;++i) for(int j=0;j<=8;++j) {
                float a=tau*(j%8)/8;
                V p=tip+edge*height[i]+u*(width[i]*cosf(a))+axis*(width[i]*.27f*sinf(a));
                cell(i,j,4,8);
                add(p,i?edge:neg(edge),white,Iron);
            }
            smooth(first,4,8);
            world.capsule(tip-edge*.04f,tip+edge*.28f,.15f,.035f);
        }
        V stock=top-d*.195f;
        bar(stock-axis*.79f,stock+axis*.76f,d,.137f,.16f,.037f,5);
        for(float t:{-.63f,-.15f,.14f,.61f}) band(stock+axis*t,axis,.082f,.08f);
        hoop(top+d*.17f,side,d,.17f,.156f,.032f,Iron);
        world.ball(top+d*.15f,.174f);
        // The anchor cable falls away from the stock and into the sand.
        V first=top+d*.285f,last=first+axis*1.12f-side*.70f;
        last.y=ground(last.x,last.z)-.08f;
        // Distribute centres by arc length. Adjacent oval links lie in
        // perpendicular planes and catch at their inner ends.
        float arc[65]={};
        for(int i=1;i<=64;++i)
            arc[i]=arc[i-1]+length(sag(first,last,.39f,i/64.f)-sag(first,last,.39f,(i-1)/64.f));
        int links=int(arc[64]/.137f+.5f);
        float pitch=arc[64]/links;
        V prev=first;
        for(int i=0,k=1;i<=links;++i) {
            while(k<64 && arc[k]<pitch*i) ++k;
            float t=(k-1+(pitch*i-arc[k-1])/(arc[k]-arc[k-1]))/64.f;
            V p=sag(first,last,.39f,t);
            V e=unit(last-first-sky*(1.56f*(1-2*t)));
            V a=unit(cross(e,axis));
            hoop(p,i%2?a:cross(e,a),e,.5f*pitch+.0133f,.051f,.014f,Iron,12);
            if(i && (i%2==0 || i==links)) {world.capsule(prev,p,.055f,.055f); prev=p;}
        }
        perches.push_back(top);
        patches.push_back({stock+axis*.44f+d*.06f,d,axis});
        cups.push_back({crown+d*1.08f+axis*.071f,axis,d});
    }
    // Return a seat *on a facet* for the next stone or crust. Distant rocks
    // have a much cheaper silhouette than the ballast in the mouth of the hold.
    Seat stone(V p,V scale,int rows) {
        unsigned first=vertices.size();
        boulder(p,scale,white,ReefRock,rnd,rows,.73f,5);
        for(size_t i=first;i<vertices.size();++i) vertices[i].a0=0;
        world.ellipsoid(p,scale*1.08f);
        int stride=rows*2+1;
        unsigned a=first+stride*(rows-2)+int(rnd()*(stride-1));
        return seat(a,a+stride,a+1,.67f,.19f);
    }
    void ballast() {
        for(int i=0;i<83;++i) {
            float a=i*2.4f,r=sqrtf(rnd());
            V p=hull.world({(i%2?-4.16f:4.22f)+r*cosf(a)*1.56f,0,.15f+r*sinf(a)*1.0f});
            float l=rnd(.12f,.31f);
            p.y=ground(p.x,p.z)+l*.084f;
            Seat s=stone(p,{l*1.18f,l*.73f,l},5);
            if(r<.55f) stone(s.p+sky*(l*.19f),{l*.8f,l*.59f,l*.69f},5);
        }
    }
    void reef() {
        for(int k=0,n=0;k<500 && n<45;++k) {
            float x=rnd(-22,22),z=rnd(-4.5f,24);
            V q=rotateY(V{x,0,z}-V{hull.origin.x,0,hull.origin.z},-hull.yaw);
            if(fabsf(q.x)<9 && fabsf(q.z)<5.7f) continue;
            if(z<-2.2f && fabsf(x)<8) continue;
            float r=rnd(.35f,1.f);
            r=r*r*(z>9?1.91f:1.18f)+.24f;
            V p={x,ground(x,z)-r*.22f,z};
            Seat s=stone(p,{r*rnd(.9f,1.25f),r*rnd(.59f,.84f),r},r>.96f?9:6);
            if(r>.64f && z<17) world.features.push_back({p+sky*(r*.33f),r,r*.56f});
            if(z<11 && n%3==0) plumes(s,rnd(.37f,.69f));
            else if(r>.53f) {
                pad(s,r*.37f,r*.31f,r*.28f,coralColor(),StonyCoral,11);
                world.ball(s.p,r*.34f);
            }
            ++n;
        }
        for(int k=0;k<44;++k) {
            float x=rnd(-11,11),z=rnd(-3.5f,8);
            if(z<-2.2f && fabsf(x)<5) continue;
            V q=rotateY(V{x,0,z}-V{hull.origin.x,0,hull.origin.z},-hull.yaw);
            if(q.x<1.6f && q.x>-8 && fabsf(q.z+3.43f)<.90f) continue;
            V p={x,ground(x,z)-.013f,z};
            if(world.at(p+sky*.32f)<.21f) continue;
            float r=rnd(.08f,.23f);
            Seat s=stone(p,{r*1.3f,r*.78f,r},4);
            if(k%4==0) weed(s,rnd(.16f,.35f),false);
        }
    }
    void ship() {
        vertices.reserve(224000); indices.reserve(810000);
        skeleton(); spars();
        gun({-3.93f,0,-1.26f},-.65f);
        gun({1.68f,0,-2.18f},-2.53f);
        anchor({-5.74f,0,-1.84f},.45f);
        ballast();
    }
    void scatter() {
        dress(); reef();
        // Poles of the ring grids collapse to a single vertex. Discard the
        // empty half-cells. On deeply split arrises retain the winding of
        // the closed surface and give a folded facet its own flat normal.
        size_t count=0;
        for(size_t i=0;i<indices.size();i+=3) {
            auto a=indices[i],b=indices[i+1],c=indices[i+2];
            V n=cross(vertices[b].p-vertices[a].p,vertices[c].p-vertices[a].p);
            if(dot(n,n)<1.e-16f) continue;
            if(dot(n,vertices[a].n+vertices[b].n+vertices[c].n)<0) {
                for(auto j:{a,b,c}) {
                    PropVertex v=vertices[j]; v.n=unit(n);
                    indices[count++]=vertices.size(); vertices.push_back(v);
                }
            } else {
                indices[count++]=a; indices[count++]=b; indices[count++]=c;
            }
        }
        indices.resize(count);
    }
};

} // namespace wreck
