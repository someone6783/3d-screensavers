#pragma once
// Diagnostic builds only. Runs a scene's fish for a while without drawing and
// reports whether they touched the scenery, jumped, stalled or left the view.
//   ROUTES=600 build/testmangrove      600 simulated seconds
// Include after fishkit.hpp, and call routes() at the end of the constructor.
#include "fishkit.hpp"

struct RouteCheck {
    struct Track {V p{},rest{}; double since=0,still=0; float speed=0; int kind=0; bool on=false;};
    std::vector<Track> tracks;
    size_t next=0;
    double samples=0,nose=0,flank=0,tail=0,jumps=0,frames=0,shown=0,empty=0,close=0;
    float worst=0; double worstAt=0; int worstKind=-1; V worstPlace{};
    float turn=0; int inView=0; float largest=0;
    // Large fish are also checked against each other, along the whole body.
    // LARGE=.1 in the environment takes in the small ones as well.
    const float large=getenv("LARGE")?float(atof(getenv("LARGE"))):.9f;
    struct Body {V a,b; float size; int kind;};
    std::vector<Body> bodies;
    double meetings=0,together=0; float tightest=9; int metA=-1,metB=-1; double metAt=0; bool touching=false;
    static float apart(const Body& p,const Body& q) {
        V u=p.b-p.a,v=q.b-q.a,w=p.a-q.a;
        float a=dot(u,u),b=dot(u,v),c=dot(v,v),d=dot(u,w),e=dot(v,w),k=a*c-b*b;
        float s=k>1e-6f?sat((b*e-c*d)/k):0, t=sat((b*s+e)/c);
        s=sat((b*t-d)/a);
        return length(w+u*s-v*t);
    }
    void begin() {next=0; inView=0; largest=0; bodies.clear();}
    void fish(const World& w,const Camera& c,const Swimmer& s,double t,float dt) {
        if(tracks.size()<=next) tracks.resize(next+1);
        Track& k=tracks[next++];
        // Body coordinates: the snout is .36 of a length ahead of p.
        float a=w.at(s.p+s.fwd*(s.size*.34f)), b=w.at(s.p), e=w.at(s.p-s.fwd*(s.size*.42f));
        if(s.size>=large) bodies.push_back({s.p-s.fwd*(s.size*.40f),s.p+s.fwd*(s.size*.32f),s.size,s.species});
        ++samples; nose+=a<0; flank+=b<.03f*s.size; tail+=e<0;
        float low=std::min({a,b,e});
        if(low<worst) {worst=low; worstAt=t; worstKind=s.species; worstPlace=s.p;}
        if(!k.on) {k.on=true; k.rest=s.p; k.since=t; k.kind=s.species;}
        else {
            // A fish may have braked since the last look, so take the faster speed.
            if(length(s.p-k.p)>.02f+.02f*s.size+4*std::max(k.speed,length(s.v))*dt) {
                if(jumps++<3) fprintf(stderr,"  jump: species %d by %.2f m at %.1f s to %.2f %.2f %.2f\n",s.species,length(s.p-k.p),t,s.p.x,s.p.y,s.p.z);
            }
            if(length(s.p-k.rest)>.25f*s.size) {k.rest=s.p; k.since=t;}
            k.still=std::max(k.still,t-k.since);
        }
        k.p=s.p; k.speed=length(s.v);
        turn=std::max(turn,length(s.spin));
        if(c.sees(s.p,s.size*.2f)) {
            ++inView;
            float z=dot(s.p-c.pos,c.fwd);
            V side=s.fwd-c.fwd*dot(s.fwd,c.fwd);
            if(z>c.near) largest=std::max(largest,s.size*length(side)/(2*c.halfHeight(z)));
        }
    }
    void end(double t) {
        // Closer than a tenth of their length, bodies are inside each other.
        bool now=false;
        for(size_t i=0;i<bodies.size();++i) for(size_t j=0;j<i;++j) {
            float l=apart(bodies[i],bodies[j])/(.5f*(bodies[i].size+bodies[j].size));
            if(l<tightest) {tightest=l; metA=bodies[i].kind; metB=bodies[j].kind; metAt=t;}
            now|=l<.10f;
        }
        if(now && !touching) ++meetings;
        together+=now;
        touching=now;
        ++frames; shown+=inView; empty+=inView==0; close+=largest>.12f;}
    void report(const char* name,double seconds) const {
        auto share=[&](double n) {return 100*n/std::max(1.,samples);};
        fprintf(stderr,"%s routes, %.0f s, %zu fish\n",name,seconds,tracks.size());
        fprintf(stderr,"  inside scenery   nose %.3f%%  middle %.3f%%  tail %.3f%% of samples\n",share(nose),share(flank),share(tail));
        fprintf(stderr,"  deepest          %.0f mm, species %d at %.1f s near %.2f %.2f %.2f\n",
                -1000*worst,worstKind,worstAt,worstPlace.x,worstPlace.y,worstPlace.z);
        fprintf(stderr,"  jumps            %.0f, fastest turn %.1f rad/s\n",jumps,turn);
        if(metA>=0) fprintf(stderr,"  large fish       overlap %.0f times, %.1f%% of the time; closest %.2f of a body length, species %d and %d at %.1f s\n",meetings,100*together/std::max(1.,double(frames)),tightest,metA,metB,metAt);
        double most=0; int kind=-1,many=0;
        for(auto& k:tracks) {many+=k.still>45; if(k.still>most) {most=k.still; kind=k.kind;}}
        fprintf(stderr,"  longest still    %.0f s, species %d; %d fish over 45 s\n",most,kind,many);
        fprintf(stderr,"  in view          %.1f fish on average, none %.1f%% of the time\n",shown/std::max(1.,frames),100*empty/std::max(1.,frames));
        fprintf(stderr,"  a large fish     %.0f%% of the time (longer than 12%% of the picture's height)\n",100*close/std::max(1.,frames));
    }
};

// advance() moves the scene on by one step, view(t) aims the camera, and
// each(f) calls f(swimmer) for every fish, always in the same order.
template<class A,class C,class E> void routes(const char* name,const World& w,const Camera& cam,float step,A advance,C view,E each) {
    const char* e=getenv("ROUTES");
    if(!e) return;
    const double seconds=atof(e);
    RouteCheck check;
    int n=0;
    for(double t=0;t<seconds;t+=step,++n) {
        advance();
        if(n%6) continue;
        view(t);
        check.begin();
        each([&](const Swimmer& s) {check.fish(w,cam,s,t,step*6);});
        check.end(t);
    }
    check.report(name,seconds);
    exit(0);
}
