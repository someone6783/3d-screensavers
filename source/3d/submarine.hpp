#pragma once
#include "mesh.hpp"

struct Metal {
    V p,n,color;
    float part;
    static void layout() {
        attrib(0,3,sizeof(Metal),offsetof(Metal,p));
        attrib(1,3,sizeof(Metal),offsetof(Metal,n));
        attrib(2,4,sizeof(Metal),offsetof(Metal,color));
    }
};

// Local +X points towards the observation dome. The dive light can pivot
// independently, while the propeller turns around the longitudinal axis.
struct SubMesh:Mesh<Metal> {
    enum Part { Hull, Glass, Window, Bulb, Beacon, Screw };
    const V amber{1,.61f,.045f}, yellow{1,.76f,.054f}, black{.065f,.091f,.122f},
            brass{.88f,.49f,.13f}, grey{.42f,.50f,.51f}, rubber{.025f,.04f,.06f},
            blue{.035f,.26f,.34f},white{1,.99f,.85f};
    void oval(V p,V r,V color,Part part=Hull,int rows=9) {
        for(int i=0;i<=rows;++i) for(int j=0;j<=rows*2;++j) {
            cell(i,j,rows,rows*2);
            float a=pi*i/rows,b=tau*j/(2*rows);
            V d={cosf(a),sinf(a)*sinf(b),sinf(a)*cosf(b)};
            V radial={d.x*r.x,d.y*r.y,d.z*r.z};
            V normal=unit({d.x/r.x,d.y/r.y,d.z/r.z});
            vertices.push_back({p+radial,normal,color,float(part)});
        }
    }
    void pipe(V p,V q,float r,V color,Part part=Hull,int sides=12) {
        V axis=unit(q-p);
        V u=unit(cross(axis,fabsf(axis.z)<.94f?V{0,0,1}:V{1,0,0})),v=cross(axis,u);
        for(int i=0;i<=5;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,5,sides);
            float a=tau*j/sides;
            V d=u*cosf(a)+v*sinf(a);
            V n=i<2?axis*(-1):i>=4?axis:d;
            V point=(i<3?p:q)+d*((!i||i==5)?0:r);
            vertices.push_back({point,n,color,float(part)});
        }
    }
    void build() {
        oval({-.045f,0,0},{.405f,.183f,.172f},amber,Hull,19);
        pipe({-.17f,0,0},{.186f,0,0},.182f,yellow,Hull,40);
        // Reinforced viewport and seals around the pressure hull.
        for(float x:{-.18f,.187f}) {
            pipe({x-.014f,0,0},{x+.014f,0,0},.185f,black,Hull,40);
            pipe({x-.007f,0,0},{x+.007f,0,0},.188f,brass,Hull,40);
        }
        pipe({.197f,0,0},{.218f,0,0},.17f,rubber,Hull,40);
        oval({.215f,0,0},{.165f,.159f,.159f},blue,Glass,18);
        for(float side:{-1.f,1.f}) {
            // Two inset round windows per side, with brass retaining bolts.
            for(float x:{-.078f,.079f}) {
                pipe({x,0,.14f*side},{x,0,.19f*side},.07f,black,Hull,24);
                pipe({x,0,.19f*side},{x,0,.194f*side},.062f,brass,Hull,24);
                pipe({x,0,.194f*side},{x,0,.20f*side},.052f,rubber,Hull,24);
                oval({x,0,.2f*side},{.047f,.047f,.011f},blue,Window);
                for(int j=0;j<8;++j) {
                    V p={x+.058f*cosf(j*pi*.25f),.058f*sinf(j*pi*.25f),.195f*side};
                    oval(p,{.0038f,.0038f,.0038f},white,Hull,3);
                }
            }
            // Landing skids
            float z=.118f*side;
            for(float x:{-.17f,.168f}) pipe({x,.119f,z*.75f},{x,.23f,z},.012f,black);
            pipe({-.245f,.229f,z},{.238f,.229f,z},.015f,black);
            pipe({.238f,.229f,z},{.288f,.202f,z},.015f,black);
            oval({-.348f,0,.134f*side},{.105f,.015f,.077f},amber);
        }
        // Dorsal access hatch, receiver mast, and flashing beacon.
        pipe({-.038f,-.158f,0},{-.038f,-.235f,0},.077f,amber,Hull,24);
        pipe({-.038f,-.231f,0},{-.038f,-.246f,0},.09f,black,Hull,24);
        pipe({-.038f,-.246f,0},{-.038f,-.258f,0},.078f,grey,Hull,24);
        pipe({-.073f,-.25f,0},{-.073f,-.323f,0},.009f,black);
        oval({-.073f,-.324f,0},{.019f,.023f,.019f},{1,.09f,.031f},Beacon);
        pipe({.005f,-.256f,0},{.005f,-.306f,0},.014f,grey);
        pipe({-.008f,-.306f,0},{.048f,-.306f,0},.017f,black);
        // Keel light
        pipe({.211f,.135f,0},{.301f,.178f,0},.048f,black,Hull,20);
        oval({.305f,.182f,0},{.033f,.046f,.046f},white,Bulb);
        // Tail and rotating screw.
        oval({-.36f,-.11f,0},{.065f,.121f,.014f},yellow);
        pipe({-.392f,0,0},{-.49f,0,0},.055f,black);
        pipe({-.47f,0,0},{-.519f,0,0},.029f,brass);
        oval({-.496f,0,0},{.018f,.123f,.031f},grey,Screw,7);
        oval({-.496f,0,0},{.018f,.031f,.123f},grey,Screw,7);
    }
};

struct Voyage {
    static constexpr double interval=180, duration=38;
#ifdef FISH_TANK
    double start=interval;
#else
    double start=10;
#endif
    bool visible=false;
    std::array<V,4> axes{};
    V lamp{},aim{};
    void call(double t) {
        if(!visible) start=t-4.;
    }
    void move(double t,float aspect) {
        if(t<start) {visible=false; return;}
        double cycle=(t-start)/interval;
        float progress=float((cycle-floor(cycle))*interval/duration);
        visible=cycle>=0 && progress<=1;
        if(!visible) return;
        float sign=int(floor(cycle))%2?-1.f:1.f;
        float a=tau*progress;
        float span=aspect*1.10f+.64f;
        axes[0]={sign*span*(progress*2-1),-.37f+.072f*sinf(a*1.63f),3.34f+.39f*cosf(a)};
        axes[1]=unit({sign*span*2,.74f*cosf(a*1.63f),-2.45f*sinf(a)});
#ifdef FISH_TANK
        span=aspect*.55f+.28f;
        axes[0]={sign*span*(progress*2-1),-.255f+.043f*sinf(a*1.63f),4.63f+.12f*cosf(a)};
        axes[1]=unit({sign*span*2,.44f*cosf(a*1.63f),-.754f*sinf(a)});
#endif
        axes[3]=unit(cross(axes[1],{0,1,0}));
        axes[2]=cross(axes[3],axes[1]);
        aim=unit(axes[1]+axes[2]*(.76f+.27f*sinf(a*2.65f))+V{0,0,-.32f});
#ifdef FISH_TANK
        // A miniature in the tank. Use the same scale for the hull,
        // spotlight, propeller trail and light billboards.
        for(int j=1;j<=3;++j) axes[j]=axes[j]*.47f;
#endif
        lamp=axes[0]+(axes[1]*.328f+axes[2]*.19f)*.584f;
    }
};

constexpr auto subVS=R"glsl(
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 paint;
uniform vec3 craft[4];
out vec3 world,N,tint;
flat out int part;
void main() {
    part=int(paint.w+.5);
    mat3 axes=mat3(craft[1],craft[2],craft[3]);
    vec3 p=position,n=normal;
    if(part==5) {
        float angle=clockData.x*13.;
        mat2 rot=mat2(cos(angle),sin(angle),-sin(angle),cos(angle));
        p.yz=rot*p.yz;
        n.yz=rot*n.yz;
    }
    N=axes*n;
    tint=paint.rgb;
    world=craft[0]+axes*p*.584;
    gl_Position=project(world);
}
)glsl";
constexpr auto subFS=R"glsl(
in vec3 world,N,tint;
flat in int part;
void main() {
    vec3 n=normalize(N),v=normalize(eye.xyz-world);
    vec3 r=reflect(-v,n);
    float edge=1.-abs(dot(n,v));
    float h=max(dot(normalize(sun+v),n),0.);
    vec3 c=tint*(.68+.43*dot(sun,n)+.135*caustic(world));
    c+=vec3(.52,.75,.8)*(.53*pow(h,38.)+.12*edge*edge);
    c=haze(c,world,.48)*mix(vec3(1),vec3(.53,.48,.64),night);
    if(part==1 || part==2) {
        c=mix(vec3(.008,.058,.103),vec3(.09,.72,.84),smoothstep(.0,1.,-r.y));
        c+=vec3(.67,.88,1.)*(.81*pow(h,58.)+.21*edge);
        c+=vec3(.16,.19,.15)*smoothstep(.5,.79,-r.y);
        if(part==2) c+=vec3(.99,.58,.16)*(.6+.23*night)*(.77+.23*n.y);
    }
    if(part==3)c=vec3(.95,1.,1.);
    if(part==4)c=vec3(1.,.125,.03)*(.43+1.5*pow(.5+.5*sin(clockData.x*5.1),8.));
    pixel=vec4(c,1);
}
)glsl";

// The visible cone is integrated in sections parallel to its axis. This
// approximates scattering without a fullscreen ray march or extra target.
constexpr auto beamVS=R"glsl(
uniform vec3 craft[4];
out vec3 uv;
flat out int effect;
void main() {
    int id=gl_InstanceID;
    float scale=length(craft[1]);
    vec2 quad=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    vec3 p;
    if(id<7) {
        effect=0;
        float dist=quad.x*.5+.5, slice=(float(id)-3.)/3.5;
        vec3 side=normalize(cross(aim,eye.xyz-lamp.xyz));
        vec3 front=cross(side,aim);
        p=lamp.xyz+scale*(aim*1.96*dist+(.022+.455*dist)*(quad.y*side+slice*front));
        uv=vec3(vec2(quad.y,slice)*(.022+.455*dist),dist);
    } else {
        uv=vec3(quad,1.);
        mat3 axes=mat3(craft[1],craft[2],craft[3]);
        float r=.112;
        if(id==7) {
            p=lamp.xyz; effect=1;
        } else if(id==8) {
            p=craft[0]+axes*vec3(-.073,-.324,0.)*.584;
            effect=2; r=.078;
        } else if(id<11) {
            float side=sign(dot(craft[3],eye.xyz-craft[0]));
            p=craft[0]+axes*vec3(id==9?-.078:.079,0.,side*.212)*.584;
            effect=3; r=.066;
        } else {
            effect=4;
            float seed=fract(float(id)*.633907);
            float f=fract(clockData.x*.52+seed);
            float z=.07*sin(seed*61.+f*17.);
            p=craft[0]+axes*vec3(-.294-f*.54,-f*f*.236+z*.46,z);
            uv.z=(1.-f)*smoothstep(0.,.13,f);
            r=.0022+.006*fract(seed*7.);
        }
        if(effect<4) p+=normalize(eye.xyz-p)*.036*scale;
        p.xy+=quad*r*scale;
    }
    gl_Position=project(p);
}
)glsl";
constexpr auto beamFS=R"glsl(
in vec3 uv;
flat in int effect;
out vec4 pixel;
void main() {
    float r=length(uv.xy);
    vec3 c;
    if(effect==0) {
        r/= .022+.455*uv.z;
        float d=(1.-uv.z)*(1.-.41*uv.z);
        float f=exp(-2.38*r*r)*(1.-smoothstep(.75,1.,r));
        c=vec3(.62,.92,1.)*(.031+.086*night)*f*d;
    } else {
        float glow=max(0.,exp(-5.4*r*r)-.005);
        if(effect==1) c=vec3(.56,.84,1.)*glow*(.52+night*.39);
        if(effect==2) c=vec3(1.,.085,.012)*glow*(.12+.88*pow(.5+.5*sin(clockData.x*5.1),8.));
        if(effect==3) c=vec3(.97,.48,.11)*glow*(.16+.46*night);
        if(effect==4) {
            float shell=smoothstep(.34,.81,r)*(1.-smoothstep(.71,.98,r));
            c=vec3(.52,.82,1.)*uv.z*shell*(.28-.18*uv.y);
        }
    }
    pixel=vec4(c,0);
}
)glsl";
