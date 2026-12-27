#pragma once
// A shallow boulder shore on Lake Malawi. The gaps under the capstones
// are open to the fish, and the sunlit shoulders are their feeding grounds.
#include "water.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#include <chrono>
#endif

namespace malawi {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.128,.077,.056);
const vec3 HORIZON=vec3(.02,.184,.47), ABOVE=vec3(.31,.92,1.63), BELOW=vec3(.014,.098,.26);
const vec3 GLOW_WIDE=vec3(.18,.34,.38), GLOW_NARROW=vec3(.64,.71,.8);
const vec3 AMB_UP=vec3(.74,.89,1.04), AMB_SIDE=vec3(.54,.57,.61), AMB_DOWN=vec3(.48,.39,.29);
const vec3 SUN_RGB=vec3(3.58,3.12,2.5), WINDOW_RGB=vec3(.96,1.17,1.41);
const vec3 NIGHT_TINT=vec3(.61,.79,1.37);
const float NIGHT_LEVEL=.11, DEPTH_DIM=.082;
const float CAUSTIC_SCALE=.196, CAUSTIC_GAIN=2.05, SURFACE_SCALE=.33, SURFACE_CHOP=.83, MIRROR_GAIN=.78;
const vec3 SNOW_BOX=vec3(18.,5.,20.), SNOW_DRIFT=vec3(.023,-.015,.006), SNOW_TINT=vec3(.91,.94,1.);
const float SNOW_SIZE=.0031;
const float SHAFT_SCALE=.16, SHAFT_RANGE=14.;
const vec3 SHAFT_RGB=vec3(.265,.417,.55);
#define cell(p) ign(p)
)glsl";

// A small tile of granular stone, rusty inclusions, a broken quartz seam
// and sand. Read it at two scales, with independent projections.
constexpr auto mineral=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec4 a=texture(noiseTex,vec3(uv,.48));
    vec4 b=texture(noiseTex,vec3(4.*uv,.13));
    vec4 c=texture(noiseTex,vec3(11.*uv,.09));
    vec4 d=texture(noiseTex,vec3(21.*uv,.71));
    float r=hash12(floor(uv*1024.));
    float h=.52*a.r+.24*b.b+.15*c.b+.09*d.b;
    float vein=1.-smoothstep(.002,.018,abs(h-.54));
    float chips=smoothstep(.64,.84,b.a*.3+c.a*.7);
    pixel=vec4(.42*b.r+.32*c.r+.26*d.g, .6*c.a+.4*r,
               .41*a.g+.33*b.r+.26*c.g, vein*smoothstep(.41,.72,a.b)+chips);
}
)glsl";

constexpr auto shoreVS=R"glsl(
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 pigment;
layout(location=3) in vec4 attr;
out vec3 p,n,stone,trans,haze,sun,amb,sc;
out vec2 light;
flat out int mat;
void main() {
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(pos,1.);
#else
    p=pos;n=normal;mat=int(pigment.w+.5);
    gl_Position=viewProj*vec4(pos,1.);
    vec3 d=p-camPos.xyz;
    float path=length(d);
    trans=exp(-SIGMA*path-vec3(.195,.166,.144)*max(0.,path-5.));
    haze=(1.-trans)*waterTint(normalize(d),camPos.y);
    sc=(lightMat*vec4(p,1.)).xyz*.5+.5;
    sc.z-=.00072+.00092*(1.-max(0.,dot(n,sunDir.xyz)));
    vec3 T=exp(-SIGMA*(SURFACE-p.y)*(.85/sunDir.y));
    sun=lightColor()*T*mix(1.,.75,NIGHT);
    amb=ambientLight(n,p)*(.47+.34*max(0.,n.y))*attr.x;
    stone=pigment.rgb;
    vec3 pat=textureLod(noiseTex,p*.37,0.).rgb;
    stone*=.6+.82*pat.r;
    light=vec2(attr.x,normal.y+.85*(pat.g-.5)+.28*pat.b);
#endif
}
)glsl";
constexpr auto shoreFS=R"glsl(
in vec3 p,n,stone,trans,haze,sun,amb,sc;
in vec2 light;
flat in int mat;
out vec4 pixel;
void main() {
    vec3 N=normalize(n);
    float lod=clamp(log2(.36*distance(camPos.xyz,p)),0.,5.);
    vec4 a=textureLod(detailTex,(p.xz+vec2(.26,-.41)*p.y)*.51,lod);
    vec4 b=textureLod(detailTex,(p.xy+vec2(-.93,.28)*p.z)*1.37,lod+.76);
    vec3 c=stone;
    if(mat==0) {
        float s=32.*p.z+6.*p.x+2.*sin(p.x*4.+sin(p.z*6.))+.73*a.x;
        N=normalize(N+vec3(.014,0.,.084)*cos(s));
        c*=.59+a.y*.72+.21*a.x-.19*b.w;
    } else if(mat==1) {
        float patch=light.y+.82*(a.z-.5)+.49*(b.r-.5);
        float felt=smoothstep(.14,.74,patch);
        vec3 algae=mix(vec3(.119,.126,.026),vec3(.48,.342,.064),smoothstep(.27,.77,b.z+.48*(a.x-.5)));
        c=mix(c*(.72+.49*a.z+.38*a.w),algae,felt);
        c*=.13+.62*b.x+.65*a.y+.61*b.y;
        c+=vec3(.11,.124,.032)*felt*pow(1.-abs(dot(normalize(camPos.xyz-p),N)),3.);
        N=normalize(N+.21*(vec3(a.r,b.g,b.r)-.5));
    }
    float shade=texture(shadowTex,sc);
    float ripple=max(.12,.72+CAUSTIC_GAIN*causticAt(p,CAUSTIC_SCALE));
    vec3 direct=sun*(max(0.,dot(N,sunDir.xyz))*shade*ripple);
    pixel=vec4(c*(amb+direct)*trans+haze,1.);
}
)glsl";

inline float bed(float x,float z) {
    return -1.075f+.041f*sinf(3.3f*x+1.51f*z)+.045f*cosf(2.41f*z-x)
            +.012f*cosf(7*x+4*z)-.063f*std::max(0.f,z-3);
}

// A rounded block with a sloping top and unequal ends. Use the same
// radial profile for its mesh and for the navigation field.
struct Block {
    V centre,r,x,y,z;
    float flat,tilt;
    float norm(V q) const {
        V s=mul(q,q);
        return sqrtf(lerpf(dot(q,q),sqrtf(dot(s,s)),flat));
    }
    float shape(V d) const {
        float k=1+tilt*d.x*d.y+.112f*d.z*(d.x-d.y)+.108f*d.y*d.y*d.x;
        float q=2*d.y*d.y-1,r=2*d.x*d.x-1;
        return k+.043f*(2*q*q-1)*(2*r*r-1)+.059f*d.z*r;
    }
    V point(V d) const {
        V q=mul(r,d)*(shape(d)/norm(d));
        return centre+x*q.x+y*q.y+z*q.z;
    }
    float distance(V p) const {
        V d=p-centre;
        V q={dot(d,x)/r.x,dot(d,y)/r.y,dot(d,z)/r.z};
        float k=norm(q);
        if(k<.01f) return -r.y;
        return (k-shape(unit(q)))*length(d)/k;
    }
};

struct Shore:PropMesh {
    World& world;
    Random rng{81412};
    float half;
    std::vector<V> mouths;
    Shore(World& w,float width):world(w),half(width) {}
    void rock(V c,V radius,float roll,int rows) {
        V axis=ring(rng(-.67f,.67f)),across=cross(axis,{0,1,0});
        Block b{c,radius,rotate(axis,across,roll),rotate(V{0,1,0},across,roll),across,rng(.49f,.985f),rng(-.18f,.18f)};
        float bound=1.48f*std::max({radius.x,radius.y,radius.z});
        V r={bound,bound,bound};
        world.shape(c-r,c+r,[&](V p){return b.distance(p)-.012f;});
        V colour=mix({.19f,.153f,.118f},{.56f,.465f,.343f},rng())*rng(.68f,1.14f);
        int cols=2*rows;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float a=tau*j/cols,t=pi*(i/float(rows)-.5f);
            V d=ring(a)*cosf(t)+V{0,sinf(t),0};
            V tangent=ring(a+pi*.5f),up=cross(tangent,d);
            V n=cross(b.point(unit(d+up*.01f))-b.point(unit(d-up*.01f)),
                      b.point(unit(d+tangent*.01f))-b.point(unit(d-tangent*.01f)));
            add(b.point(d),n,colour,1,1);
        }
    }
    // Stones that have come to rest on each other, with a dark recess
    // behind and room for a small mbuna to turn in the entrance.
    enum Rest {Table,Lean,Split};
    void pile(Rest rest,float x,float z,float scale,float side) {
        auto stone=[&](V offset,V r,float angle,int rows) {
            offset.x*=side;
            V p=V{x,bed(x,z),z}+offset*scale;
            rock(p,r*scale,side*angle,rows);
        };
        V mouth{0,.295f,-.06f};
        if(rest==Table) {
            // Two supports under one long block.
            stone({-.69f,.22f,-.03f},{.44f,.54f,.55f},-.22f,13);
            stone({.56f,.21f,.01f},{.33f,.42f,.55f},.16f,12);
            stone({.03f,.45f,.79f},{.82f,.88f,.44f},-.07f,12);
            stone({-.14f,.81f,.05f},{.92f,.278f,.61f},-.14f,16);
            if(side>0) stone({-.47f,1.23f,.42f},{.53f,.43f,.56f},.36f,13);
            else stone({-.24f,1.28f,.48f},{.64f,.46f,.58f},-.34f,14);
            stone({-1.22f,.46f,.63f},{.53f,.81f,.69f},.24f,11);
            stone({.83f,.096f,-.19f},{.39f,.24f,.49f},-.25f,11);
        } else if(rest==Lean) {
            // A slab that slid off a boulder and leaves a wedge beneath.
            stone({-.74f,.47f,.20f},{.60f,.83f,.64f},.13f,16);
            stone({.42f,.73f,.20f},{1.13f,.215f,.60f},-.53f,16);
            stone({.22f,.27f,.92f},{.88f,.62f,.40f},.10f,12);
            stone({1.31f,.10f,-.10f},{.41f,.32f,.46f},.18f,12);
            stone({-.33f,1.41f,.66f},{.43f,.32f,.47f},-.22f,12);
            stone({-1.46f,.16f,.34f},{.45f,.39f,.52f},-.31f,11);
            stone({-.42f,.03f,-.44f},{.24f,.17f,.21f},.2f,9);
            mouth={.17f,.27f,-.05f};
        } else {
            // A lintel that broke. One half still lies level, the other
            // has tipped into the gap and rests on a stone further back.
            stone({-.95f,.36f,.08f},{.43f,.69f,.55f},.09f,14);
            stone({.96f,.26f,.03f},{.47f,.57f,.52f},-.12f,14);
            stone({.02f,.23f,.63f},{.30f,.52f,.31f},.07f,12);
            stone({-.55f,1.02f,.12f},{.67f,.235f,.55f},-.27f,16);
            stone({.71f,.95f,.15f},{.71f,.265f,.60f},.08f,16);
            stone({.09f,.62f,1.17f},{1.07f,.98f,.42f},.05f,12);
            stone({1.02f,1.36f,.44f},{.38f,.27f,.41f},.21f,12);
            stone({1.62f,.21f,.47f},{.42f,.53f,.50f},.2f,11);
            mouth={.03f,.30f,-.10f};
        }
        mouths.push_back({x+side*mouth.x*scale,bed(x,z)+mouth.y*scale,z+mouth.z});
    }
    void build() {
        float flank=std::max(1.33f,half*.71f);
        pile(Split,flank,.96f,.98f,-1);
        pile(Lean,-flank,1.22f,.94f,1);
        int next=0;
        for(float side:{-1.f,1.f}) {
            for(float x=1.67f;x<flank-1.4f;x+=2.54f) {
                const Rest order[]={Table,Lean,Split,Table};
                const float z=rng(.9f,1.42f),size=rng(.76f,1.16f);
                pile(order[next%4],side*x,z,size,next%2?-side:side);
                ++next;
            }
            for(int j=0;j<9;++j) {
                float z=rng(-.75f,.86f);
                float x=side*(flank+rng(-.47f,.87f)+.37f*z);
                float r=rng(.16f,.55f);
                if(fabsf(fabsf(x)-flank)<.42f+r) r*=.30f;
                rock({x,bed(x,z)+r*.12f,z},{r*1.13f,r*.79f,r},rng(-.4f,.4f),9);
            }
        }
        rock({.48f,-.92f,1.34f},{.66f,.31f,.53f},-.18f,14);
        rock({-.41f,-1.01f,2.38f},{.52f,.42f,.65f},.14f,12);
        rock({.93f,-.82f,2.24f},{.78f,.58f,.65f},.33f,13);
        // Ridges recede far enough to disappear in the haze, including
        // along the end monitors of a triple-wide desktop.
        for(int i=0;i<6;++i) {
            float z=3.36f+i*(1.07f+i*.34f);
            float width=half+1.47f*z+1;
            for(float x=-width;x<width;) {
                float r=rng(.53f,1.22f)*(1+.19f*i);
                float h=rng(.56f,1.29f)*r*(.68f+.32f*ease(fabsf(x+.49f)*.46f));
                float y=bed(x,z);
                float v=z+rng(-.51f,.68f);
                int detail=i==0?8:i<3?6:4;
                rock({x,y+h*.2f,v},{r,h,r*.87f},rng(-.72f,.61f),detail);
                if(rng()<.54f+.32f*sinf(x*.97f+i*4.5f)) {
                    rock({x+r*.19f,y+h*1.12f,v+.28f*r},{r*.81f,r*.55f,r*.71f},rng(-.54f,.43f),detail);
                }
                x+=rng(1.22f,1.81f)*r;
            }
        }
        for(int j=0;j<48+int(half*11);++j) {
            float x=rng(-1.12f,1.12f)*half,z=rng(-.83f,3.21f);
            for(int k=0;k<5;++k) {
                float u=x+rng(-.22f,.22f),v=z+rng(-.25f,.25f);
                float r=rng(.016f,k?.073f:.186f);
                if(fabsf(u)<.85f && v<1.12f) r*=.46f;
                V p={u,bed(u,v),v};
                V size={r,r*rng(.36f,.73f),r*rng(.54f,1.23f)};
                V colour=mix({.081f,.062f,.037f},{.75f,.59f,.42f},rng());
                boulder(p,size,colour,2,rng,r>.1f?7:4,.54f);
                world.ellipsoid(p,size*1.14f);
            }
        }
        constexpr int rows=76,cols=136;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float u=i/float(rows);
            float z=-2+u*(4.75f+u*u*u*31);
            float x=(2.f*j/cols-1)*(half+1.5f*(z+2));
            V n={bed(x-.03f,z)-bed(x+.03f,z),.06f,bed(x,z-.03f)-bed(x,z+.03f)};
            add({x,bed(x,z),z},n,{.79f,.677f,.485f},0,1);
        }
        // Bake diffuse occlusion in the crevices before putting any
        // artificial swimming limits into the distance field.
        for(auto& v:vertices) if(v.p.z<5.41f&&fabsf(v.p.x)<half+1.55f) {
            float ao=0;
            for(float d:{.095f,.21f,.44f,.76f}) ao+=sat(world.at(v.p+v.n*d)/d);
            v.a0=.12f+.88f*sat(ao*.31f);
        }
    }
};

enum Kind { Lab, Zebra, Blotch, Red, Demasoni, Dolphin, Peacock, Utaka, Hunter, Fry, Hen, Kinds };

inline std::vector<Spec> species() {
    Spec m;
    m.body={{0,.017f,-.032f,.023f},{.032f,.042f,-.048f,.046f},{.095f,.082f,-.081f,.067f},
            {.171f,.14f,-.112f,.078f},{.273f,.169f,-.145f,.083f},{.39f,.161f,-.144f,.078f},
            {.55f,.119f,-.102f,.058f},{.679f,.063f,-.056f,.029f},{.739f,.051f,-.046f,.019f},
            {.802f,.061f,-.057f,.018f}};
    m.bodyEnd=.802f;m.nose=.029f;m.eyeS=.143f;m.eyeY=.049f;m.eyeR=.033f;
    m.iris={1.28f,.823f,.224f};m.pupil=.69f;
    m.dorsal={.223f,.716f,.031f,.126f,.071f,.82f,.23f,1.08f};
    m.anal={.497f,.695f,.031f,.121f,.069f,.58f,.37f,1.2f};
    m.pectoral={.252f,-.011f,.184f,.068f,.26f,.27f};
    m.pelvic={.249f,0,.194f,.068f,.18f,.42f};
    m.caudal={.29f,.192f,-.055f,1.9f,0};
    m.rings=31;m.sides=16;m.waves=.78f;m.stiffness=2.72f;m.amplitude=.93f;
    std::vector<Spec> out(Kinds,m);
    for(int j:{Lab,Demasoni}) {
        for(auto& v:out[j].body) {v[1]*=.88f;v[2]*=.91f;}
        out[j].dorsal.peak=.102f;
        out[j].pelvic.length=.154f;
    }
    for(int j:{Zebra,Demasoni,Dolphin,Peacock}) out[j].iris={.68f,.847f,1.46f};
    for(int j:{Red,Blotch}) {
        out[j].dorsal.peak=.102f;
        out[j].anal.peak=.094f;
        out[j].body[2][2]=-.095f;
        out[j].body[3][2]=-.13f;
    }
    auto& d=out[Dolphin];
    d.body={{0,.004f,-.038f,.032f},{.045f,.05f,-.062f,.066f},{.072f,.071f,-.079f,.077f},
            {.109f,.158f,-.103f,.087f},{.168f,.211f,-.127f,.103f},{.225f,.22f,-.15f,.11f},
            {.318f,.19f,-.168f,.11f},{.426f,.171f,-.154f,.092f},{.554f,.133f,-.114f,.068f},
            {.68f,.075f,-.063f,.033f},{.752f,.05f,-.044f,.021f},{.804f,.064f,-.06f,.017f}};
    d.nose=.035f;d.eyeS=.157f;d.eyeY=.041f;d.eyeR=.026f;
    d.dorsal.s0=.298f;d.dorsal.peak=.137f;d.pectoral.s=.295f;
    d.rings=42;d.sides=22;d.caudal.fork=.09f;
    auto& p=out[Peacock];
    p.body[2][1]=.061f;p.body[3][1]=.113f;p.body[4][1]=.176f;
    p.eyeS=.164f;p.dorsal.s0=.253f;p.dorsal.peak=.164f;p.dorsal.h1=.112f;
    p.anal.peak=.14f;p.pelvic.length=.223f;p.caudal.span=.32f;p.caudal.fork=.043f;
    auto& h=out[Hunter];
    h.body[1]={.038f,.054f,-.038f,.042f};h.body[2]={.114f,.078f,-.081f,.071f};
    h.body[3]={.22f,.144f,-.126f,.087f};h.body[4]={.329f,.178f,-.16f,.087f};
    h.body[0]={0,.027f,-.023f,.018f};h.eyeS=.184f;h.eyeR=.027f;h.dorsal.s0=.294f;
    h.pectoral.s=.298f;h.caudal.fork=.12f;
    auto& u=out[Utaka];
    for(auto& v:u.body) {v[1]*=.73f;v[2]*=.71f;v[3]*=.72f;}
    u.eyeS=.114f;u.eyeY=.029f;u.caudal.fork=.32f;u.caudal.span=.243f;
    u.pelvic.length=.127f;u.dorsal.peak=.077f;u.anal.peak=.068f;
    u.rings=20;u.sides=10;u.detail=0;
    auto& f=out[Fry];f=u;f.eyeR=.051f;f.rings=12;f.sides=8;f.caudal.fork=.04f;
    // The hen is built like the peacock, with plainer and shorter fins.
    auto& e=out[Hen];e=p;
    e.dorsal.peak=.118f;e.dorsal.h1=.078f;e.anal.peak=.103f;e.pelvic.length=.158f;
    e.caudal.span=.28f;e.iris={.92f,.78f,.46f};
    return out;
}

// The blue bands continue up between the dorsal spines. Orange blotch is
// a mosaic of melanophores on apricot, with a different map on each fish.
constexpr auto paint=R"glsl(
const vec3 ink=vec3(.004,.006,.014), sky=vec3(.078,.674,1.82);
const vec3 lemon=vec3(1.96,1.28,.006), tangerine=vec3(1.81,.185,.028);
float band(float s,float y,float seed) {
    float f=species==4?65.:78.;
    return cos(f*(s+.011*sin(17.*s+seed*8.)+.028*y+.004*sin(31.*y+21.*s))+.72);
}
vec3 flank(float s,float h,vec3 p,float seed) {
    float top=smoothstep(-.5,.96,h);
    if(species==0) return mix(vec3(1.74,.85,.028),lemon,.94*top+.06*seed);
    if(species==3) return mix(vec3(1.82,.39,.16),vec3(1.69,.108,.026),top+.19*seed);
    if(species==2||species==8) {
        bool hunt=species==8;
        vec3 q=vec3(s,p.y,p.z*.52)*vec3(1.,.88,1.)+vec3(seed,.04,0.);
        vec4 n=texture(noiseTex,q*(hunt?1.12:1.84));
        float m=n.r*.46+n.g*.39+n.a*.15;
        vec3 c=hunt?vec3(1.12,.886,.591):mix(vec3(1.68,.259,.057),vec3(1.83,1.04,.51),n.b);
        float blot=smoothstep(.535,.594,m+.046*top)*smoothstep(.038,.142,s);
        return mix(c,hunt?vec3(.135,.058,.019):vec3(.037,.018,.024),blot);
    }
    if(species==5) {
        vec3 c=mix(vec3(.086,.58,1.87),vec3(.012,.142,.88),top);
        float spot=length(vec2((s-.437)*11.,(p.y-.034)*16.));
        return c*(1.-.37*(1.-smoothstep(.16,1.3,spot))-.14*smoothstep(.38,.91,cos(s*55.)));
    }
    if(species==6) {
        float t=smoothstep(.216,.322,s+.025*sin(29.*p.y));
        float barb=.5+.5*cos(72.*s+1.3*sin(24.*p.y));
        vec3 flame=mix(vec3(2.06,.108,.024),vec3(1.96,.61,.021),smoothstep(.29,.76,s));
        vec3 c=mix(vec3(.008,.174,1.16),flame,t*(.79+.21*barb));
        return mix(c,sky,.71*smoothstep(.66,.98,h));
    }
    if(species==7||species==9) {
        vec3 c=mix(vec3(.96,1.13,1.22),vec3(.079,.258,.33),smoothstep(-.23,.98,h));
        c*=1.-.81*(1.-smoothstep(.006,.027,length(vec2(s-.717,p.y-.005))));
        return c*(species==9?vec3(1.42,.89,.49):vec3(1.));
    }
    if(species==10) {
        // Sandy olive with soft bars, and a little blue about the cheek.
        vec3 c=mix(vec3(.91,.63,.34),vec3(.245,.172,.078),top);
        float bar=smoothstep(.1,.9,.5+.5*cos(49.*s+1.1*sin(19.*p.y)+seed));
        c*=1.-.34*bar*smoothstep(-.8,.1,h)*smoothstep(.2,.29,s);
        return mix(c,vec3(.13,.36,.62),.38*(1.-smoothstep(.12,.24,s))*(1.-top));
    }
    bool dark=species==4;
    float b=smoothstep(dark?-.28:-.36,dark?.23:.44,band(s,p.y,seed));
    vec3 base=dark?vec3(.038,.45,1.45):mix(vec3(.18,.71,1.86),vec3(.013,.169,1.11),top);
    float throat=1.-smoothstep(.16,.235,s);
    float hood=smoothstep(.3,.52,cos(66.*(p.y-.53*s)+.6));
    b=mix(b,hood,throat);
    return mix(base,dark?ink:vec3(.006,.022,.19),b*(dark?1.:.93*smoothstep(-.93,-.22,h)));
}
void paintBody(inout Skin k,vec3 p,vec4 d,float seed) {
    float s=d.x,h=d.y;
    vec3 c=flank(s,h,p,seed);
    float g=species==8||species==5?.272:.235;
    float plate=operculum(d,g);
    float jaw=species==8?.162:species==5?.129:.093;
    float lips=mouthLine(p,d,jaw,species==8?.009:-.008,-.037,.009);
    float glitter=sin(161.*p.y+5.*sin(s*37.));
    vec3 pearl=species==0||species==3||species==2?vec3(1.,.71,.24):vec3(.07,.78,1.46);
    c=mix(c,vec3(1.,.91,.71),.31*smoothstep(.56,1.,-h));
    c+=plate*pearl*(.06+.15*smoothstep(.4,1.,glitter))*(1.-smoothstep(.03,.51,h));
    c+=pearl*(.15*lateralLine(d,.21,.21)+.27*smoothstep(.007,.001,abs(s-.07))*smoothstep(.6,.86,h));
    c*=1.-.67*gill(d,g,.009)-.81*lips;
    c*=1.-.87*(1.-smoothstep(.004,.009,length(vec2(s-.066,p.y-.018))));
    k.albedo=c;
    k.irid=species==0||species==10?.07:.29;k.rough=.32;
    k.silver=species==7?.69:species==5?.22:species==10?.16:.074;
    k.scale=species>=7&&species<10?0.:.019;
    k.emit=c*level()*(vec3(.143,.109,.07)+NIGHT*vec3(.202,.144,.099));
}
void paintFin(inout Skin k,int fin,vec3 p,vec4 d,float seed) {
    float u=d.x,v=d.y,s=.36-p.x;
    bool lab=species==0,blue=species==1||species==4||species==5;
    float rays=fin==1?26.:fin==4?18.:11.;
    float ray=.5+.5*cos(6.283*rays*u+.68*v);
    vec3 c=flank(s,.41,p,seed);
    if(blue) c=mix(c,sky,.31);
    if(fin==1) {
        if(lab) c=mix(c,ink,smoothstep(.37,.51,v)*(1.-smoothstep(.83,.91,v)));
        if(species==6) c=mix(vec3(.046,.24,.84),tangerine,smoothstep(.49,.71,v));
        if(species==10) c=mix(c,vec3(.41,.62,.76),.5*smoothstep(.5,.9,v));
        c=mix(c,lab?lemon:blue||species==6?vec3(.61,1.27,1.78):vec3(1.27,.69,.3),smoothstep(.88,.96,v));
    }
    if(fin==4&&species==6) c=mix(tangerine,sky,smoothstep(.47,.69,sin(v*33.+u*24.+2.3*sin(u*8.))));
    if(fin==6||fin==3) {
        if(lab||species==4) c=mix(c,ink,smoothstep(.15,.3,v));
        if(fin==6) c=mix(blue?sky:lemon,c,smoothstep(.06,.21,u));
        if(fin==3 && species<7) {
            // Ocelli on the anal fin, with a distinct pigmented ring.
            float e=length(vec2((fract(u*4.5+.19)-.5)*1.56,(v-.63-.067*cos(u*11.))*2.42));
            float mask=step(.18,u)*(1.-step(.87,u));
            c=mix(c,ink,mask*(1.-smoothstep(.27,.37,e)));
            c=mix(c,vec3(2.23,1.03,.021),mask*(1.-smoothstep(.19,.26,e)));
        }
    }
    if(fin==5) c=mix(c,vec3(.36,.37,.26),.44);
    k.albedo=c*(.49+.63*ray);
    k.emit=c*.143*level();
    k.alpha=(fin==5?.34+.57*ray:.99)*(1.-smoothstep(.96,1.04,v));
    if(fin==4) k.alpha*=1.-smoothstep(.93,1.,v+.146*pow(abs(u*2.-1.),6.));
    if(fin==5) k.alpha*=1.-smoothstep(.85,1.,v+.16*pow(abs(u*2.-1.),3.));
    k.trans=fin==5?.5:.26;
}
void eyePaint(inout Skin k,float r) {
    k.emit=level()*vec3(2.9)*smoothstep(.113,.022,length(vec2(r-.21,(vData.y-.34)*1.9)));
}
)glsl";

struct Lake {
    World world;
    Camera cam;
    float span=0,distance=0;
    double time=0;
    static constexpr float step=1.f/60;
    struct Resident {
        Swimmer s;
        V home{},safe{};
        V spot{},rock{0,0,1};      // where it is going, and the way to the stone there
        enum {Roam,Graze,Hide} doing=Roam;
        double until=0;
        int rival=-1;              // the fish it is seeing off
        double chase=0;
        V last{}; double moved=0;  // when and where it last got anywhere
        Headway watch;             // for those that are always on the move
    };
    std::vector<Resident> fish;
    Shoal school;
    Random rnd{73921};
    std::vector<V> caves;
    static constexpr int male=0,mate=1,mother=2,predator=3,dolphin=4;
    // The brood lives in its mother's mouth and comes out when all is quiet.
    struct Young {Swimmer s; bool out=false; float full=.08f;};
    std::vector<Young> brood;
    bool abroad=false;             // the brood has been let out
    double release=6,opened=0,recall=0,home=0;
    double pass=27; float from=-1; // the hunter's next pass, and the side it starts on
    bool hunting=false;
    double dance=13;               // the peacock's next courtship
    static constexpr float dancing=15;
    double quarrel=9;
    void place(int type,float size,V p,float dir) {
        Swimmer s;
        s.p=p;s.size=size;s.species=type;s.girth=.226f;s.seed=rnd();
        s.phase=rnd(0,tau);s.finPhase=rnd(0,tau);
        s.maxPitch=.73f;s.maxTurn=size>.71f?2.25f:3.91f;s.accel=1.34f;
        s.cruise=rnd(.179f,.312f);
        s.fwd=unit({dir,rnd(-.08f,.045f),rnd(-.27f,.24f)});s.v=s.fwd*s.cruise;
        s.gait.supple=.41f;s.gait.lean=.18f;s.gait.row=.83f;s.gait.coast=.69f;
        s.gait.furl=.09f;s.gait.stride=.58f;s.gait.idle=.57f;
        s.goal=s.p+s.fwd*.62f;s.goalTime=rnd(1.2f,3.4f);
        Resident r;
        r.s=s; r.home=r.safe=r.spot=p; r.until=rnd(.5f,4.f);
        fish.push_back(r);
    }
    void populate(const std::vector<V>& mouths) {
        caves=mouths;
        float w=span+1.39f;
        V a={-w,-1.48f,-1.66f},b={w,2.24f,5.61f};
        world.shape(a,b,[&](V p){return std::min({w-.26f-fabsf(p.x),1.86f-p.y,p.z+1.38f,5.31f-p.z});});
        float width=std::min(1.f,span/2.46f);
        place(Peacock,.695f,{-.66f*width,-.49f,-.51f},1);
        place(Hen,.531f,{.16f*width,-.66f,-.257f},-1);
        place(Blotch,.571f,{.792f*width,-.164f,-.28f},-1);
        place(Hunter,.782f,{-span-.31f,.33f,.34f},1);
        place(Dolphin,.923f,{.38f*width,.43f,.156f},1);
        place(Lab,.532f,{-.49f*width,.018f,-.61f},-1);
        place(Zebra,.584f,{1.49f*width,.217f,-.086f},-1);
        place(Demasoni,.428f,{-1.49f*width,.34f,-.26f},1);
        // The brood needs open water in front of its mother.
        for(int i=0;i<60;++i) {
            V n; if(world.at(fish[mother].home,&n)>.52f) break;
            fish[mother].home=fish[mother].home+n*.03f;
        }
        fish[mother].s.p=fish[mother].safe=fish[mother].spot=fish[mother].home;
        int count=std::clamp(int(9+7*span),17,57);
        for(int i=8;i<count;++i) {
            float size=rnd(.33f,.555f);
            V best{};
            float score=-100;
            for(int j=0;j<116;++j) {
                V p={rnd(-.98f,.98f)*span,rnd(-.71f,.84f),rnd(-.67f,i%3?1.51f:2.82f)};
                float gap=world.at(p);
                if(gap<.65f*size+.036f) continue;
                float m=2;
                for(auto& f:fish) {
                    auto& o=f.s;
                    V d=p-o.p;
                    V screen=p-o.p*((p.z+distance)/(o.p.z+distance));
                    float apart=length(V{screen.x,2.08f*screen.y,0});
                    m=std::min({m,length(d)-.43f*o.size,apart-.34f*o.size});
                }
                m-=.24f*gap;
                if(m>score) {score=m;best=p;}
            }
            int kinds[]={Lab,Zebra,Red,Demasoni,Blotch,Lab,Peacock,Zebra,Red};
            place(kinds[(i-8)%9],size,best,i%2?1:-1);
        }
        for(int i=0;i<18;++i) {
            Young y;
            y.s.species=Fry; y.s.size=rnd(.072f,.098f); y.s.seed=rnd(); y.s.phase=rnd(0,tau);
            y.s.maxTurn=7; y.s.maxPitch=.9f; y.s.accel=3; y.s.p=fish[mother].s.p;
            y.full=y.s.size;
            brood.push_back(y);
        }
        school.speed=.297f;school.space=1.11f;school.align=1.14f;school.part=1.84f;school.cohere=.63f;
        int number=std::min(67,int(18+span*8.3f));
        for(int i=0;i<number;++i) {
            Swimmer s;
            s.species=Utaka;s.size=rnd(.222f,.346f);s.seed=rnd();s.phase=rnd(0,tau);
            s.girth=.231f;s.maxTurn=3.57f;s.maxPitch=.69f;s.accel=1.24f;
            s.gait.lean=.19f;s.gait.coast=.49f;s.gait.supple=.48f;
            float high=-100;
            for(int j=0;j<48;++j) {
                V p={rnd(-.84f,.64f)*span,rnd(.63f,1.34f),rnd(1.11f,3.67f)};
                float gap=world.at(p);
                for(auto& o:school.fish) gap=std::min(gap,length(o.p-p));
                for(auto& f:fish) gap=std::min(gap,length(f.s.p-p)-f.s.size*.41f);
                if(gap>high) {high=gap;s.p=p;}
            }
            s.fwd=ring(rnd(-.19f,.27f));s.v=s.fwd*school.speed;school.fish.push_back(s);
        }
    }
    template<class F> void each(F f) {
        for(auto& a:fish) f(a.s);
        for(auto& s:school.fish) f(s);
    }
    void layout(float aspect) {
        cam.aspect=aspect;cam.fovy=fitFov(45,aspect);cam.far=44;
        distance=std::max(3.05f,1.21f/tanf(.5f*cam.fovy));
        span=cam.halfWidth(distance+.32f);
        world.init({-span-2,-1.75f,-1.87f},{span+2,2.66f,5.87f},.068f,.81f);
        world.floor(bed);
    }
    void view(double t) {
        V eye={float(.18*sin(.125*t)),float(.22+.068*cos(.093*t)),float(.117*sin(.074*t))-distance};
        cam.look(eye,{float(.085*sin(.117*t)),float(-.07+.047*sin(.093*t)),.48f});
#ifdef REEF_TEST
        if(auto key=getenv("FISHCAM")) {
            int k=std::max(0,atoi(key));
            auto& s=k<int(fish.size())?fish[k].s:school.fish[0];
            V side=unit(cross(s.fwd,{0,1,0}));
            if(side.z>0) side=neg(side);
            cam.look(s.p+(side*1.49f+V{0,.082f,0})*s.size,s.p-s.fwd*(.125f*s.size));
        }
#endif
    }
    static float ramp(float a,float b,float x) {return ease(sat((x-a)/(b-a)));}
    // Steer toward a wanted velocity, round the stones and past the others.
    void swim(Swimmer& s,V want,float room=.40f,Headway* watch=nullptr) {
        for(auto& o:fish) if(&o.s!=&s) want=want+giveWay(s,o.s,room);
        if(watch) watch->check(world,s,time,false,.3f,want);
        if(!watch || !watch->leaving()) want=world.guide(s,want,step);
        s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
        // Backing out of a crevice, the tail finds the stone first.
        V n; float gap=world.at(s.p-s.fwd*(.43f*s.size),&n)-.03f*s.size-.01f;
        if(gap<0) s.p=s.p+n*std::min(-gap,.35f*step);
    }
    V toward(const Swimmer& s,V to,float speed) const {
        V d=to-s.p; float l=length(d);
        return d*(speed*std::min(1.f,l*2.6f/(s.size+.1f))/std::max(l,.02f));
    }
    // Somewhere close to a stone, near home and open to swim to.
    bool look(Resident& a,bool cover) {
        const Swimmer& s=a.s;
        const Swimmer& h=fish[predator].s;
        const float body=.44f*s.size+.035f;
        V best{},way{}; float top=-9;
        auto weigh=[&](V p,float bonus) {
            V n; float gap=world.at(p,&n);
            if(gap<body || (!bonus && gap>body+.17f)) return;
            V d=p-s.p; float far=length(d);
            if(far<.25f || world.clear(s.p,d*(1/far),.10f*s.size+.02f,far)<far*.96f) return;
            float score=bonus-.25f*far-.5f*length(p-a.home)+rnd(0,.9f);
            if(cover) score+=1.3f*std::min(1.4f,length(p-h.p))-.9f*(p.y+1)-1.2f*far;
            else score-=1.1f*std::max(0.f,fabsf(p.x)-span*.93f);
            if(score>top) {top=score; best=p; way=neg(n);}
        };
        for(int k=0;k<26;++k) {
            V p=(cover?s.p:a.home)+V{rnd(-1.05f,1.05f),rnd(-.55f,.6f),rnd(-.6f,.75f)};
            weigh({p.x,std::min(p.y,.95f),std::max(p.z,-1.05f)},0);
        }
        if(cover && s.size<.50f) for(V c:caves) if(length(c-s.p)<1.7f) for(float z:{.05f,.17f,.28f}) weigh(c+V{0,0,z},1.6f);
        if(top<-8) return false;
        a.spot=best; a.rock=way;
        return true;
    }
    // Rock-dwellers pick at the algae, visit the next stone, squabble with
    // their neighbours, and bolt for the crevices when a hunter is about.
    void forage(size_t i) {
        auto& a=fish[i];
        Swimmer& s=a.s;
        const Swimmer& h=fish[predator].s;
        const float danger=length(h.p-s.p);
        if(length(s.p-a.last)>.25f*s.size) {a.last=s.p; a.moved=time;}
        else if(time-a.moved>16) {
            // Boxed in, or lost in thought: make for open water.
            a.doing=Resident::Graze; a.until=time+4; a.moved=time-9; a.rival=-1;
            a.spot={s.p.x+rnd(-.3f,.3f),std::min(.9f,s.p.y+.35f),std::max(-1.f,s.p.z-.7f)};
            V n; world.at(s.p,&n);
            s.v=unit(n+V{0,.2f,-.5f})*.12f;
        }
        if(a.doing!=Resident::Hide && danger<1.05f+.5f*s.size && hunting) {
            a.doing=Resident::Hide;
            a.until=time+rnd(3.2f,6.f);
            a.rival=-1;
            s.startle(.95f);
            if(!look(a,true)) a.spot=s.p+unit(s.p-h.p)*.6f;
        }
        V want;
        if(a.rival>=0) {
            const Swimmer& o=fish[a.rival].s;
            want=toward(s,o.p-o.fwd*(.5f*o.size),1.15f);
            if(time>a.chase) {a.rival=-1; a.doing=Resident::Roam; a.until=0;}
            swim(s,want,.22f);
            return;
        }
        if(a.doing==Resident::Roam && time>a.until) {
            if(look(a,false)) a.until=time+9;
            else {a.spot=a.home; a.until=time+3;}
            a.doing=Resident::Graze;
        }
        V to=a.spot-s.p; float d=length(to);
        if(a.doing==Resident::Hide) {
            want=toward(s,a.spot,s.fear>.15f?1.5f:.45f);
            if(d<.12f) want=want+V{0,.1f,-.6f}*(s.size*.07f); // watch from the entrance
            if(time>a.until && (danger>1.6f || !hunting)) {a.doing=Resident::Roam; a.until=0;}
        } else if(a.doing==Resident::Graze && d<.30f*s.size+.07f) {
            // Nose to the stone: a nip, back off a little, then another.
            if(a.until>time+8.f*s.seed+2.5f) a.until=time+2.5f+6.5f*s.seed;
            float nip=sinf(time*(4.1f+2*s.seed)+40*s.seed);
            V in=unit(a.rock+V{0,-.25f,0});
            want=in*(s.size*(.10f+.13f*nip))+to*.55f;
            if(time>a.until) {a.doing=Resident::Roam; a.until=time+rnd(.2f,2.6f); a.spot=s.p+unit(V{s.fwd.x,.25f,s.fwd.z})*.4f;}
        } else {
            want=toward(s,a.spot,s.cruise*(a.doing==Resident::Graze?1.25f:.8f));
            if(a.doing==Resident::Graze && time>a.until) {a.doing=Resident::Roam; a.until=0;}
        }
        swim(s,want);
    }
    // The hunter crosses the shore, then prowls out of sight until next time.
    // The nearest place to p that has some water round it.
    V open(V p,float room) const {
        for(int i=0;i<8;++i) {
            V n; const float gap=world.at(p,&n);
            if(gap>=room) break;
            p=p+(n+V{0,.25f,0})*(room-gap+.02f);
        }
        return p;
    }
    void prowl() {
        Swimmer& s=fish[predator].s;
        const float edge=span+.72f;
        if(!hunting && time>pass) {hunting=true; from=s.p.x<0?-1.f:1.f;}
        V to;
        float speed=.30f;
        if(hunting) {
            float x=s.p.x;
            to={x-from*.8f,.42f+.20f*sinf(x*1.3f+float(pass)),.47f+.32f*cosf(x*1.1f+float(pass)*.7f)};
            to.y+=.30f*sat(1-fabsf(fabsf(x)-std::max(1.33f,span*.71f))/.9f); // over the capstones
            speed=.50f;
            if(-from*x>edge-.1f) {hunting=false; from=-from; pass=time+rnd(31,58);}
        } else {
            const double a=time*.55; const float side=s.p.x<0?-1.f:1.f;
            to=V{side*(edge+.16f),.45f,.9f}+V{.13f*cosf(a),.10f*sinf(a*.7f),.62f*sinf(a)};
        }
        swim(s,toward(s,open(to,.62f*s.size+.05f),speed),.34f,&fish[predator].watch);
    }
    void cruise() {
        // The big blue dolphin keeps to the open water over the gap.
        auto& a=fish[dolphin];
        const double t=time*.115;
        V to={std::min(span*.62f,1.75f)*sinf(t+.35f),.47f+.24f*sinf(t*2.3f+1),.42f+.62f*sinf(t*2+.7f)};
        swim(a.s,toward(a.s,open(to+a.s.fwd*.35f,.6f*a.s.size),.31f),.46f,&a.watch);
    }
    // Face to face over the sand, he circles her, stops side on and quivers.
    void court() {
        Swimmer &m=fish[male].s,&f=fish[mate].s;
        float t=float(time-dance);
        if(t<0 || t>dancing) {
            if(t>dancing) dance=time+rnd(38,76);
            forage(male); forage(mate);
            return;
        }
        if(hunting && length(fish[predator].s.p-m.p)<1.2f) {dance=time+rnd(16,30); return;}
        const V stage={.05f,-.66f,-.62f};
        // He goes round for a while, stops to quiver, and carries on from there.
        const float turn=fmodf(t,5.2f);
        const bool shake=turn>3.4f;
        const float angle=float(fmod(dance*2.1,tau))+.82f*(floorf(t/5.2f)*3.4f+std::min(turn,3.4f));
        auto part=[&](Swimmer& s,float a,float radius,float speed) {
            V at=stage+V{cosf(a)*radius*1.25f,.05f*sinf(a*2+s.seed),sinf(a)*radius*.62f};
            V along=unit(V{-sinf(a)*1.25f,0,cosf(a)*.62f});
            V want=shake?along*(.05f*s.size)+(at-s.p)*.8f:along*(radius*.82f)+(at-s.p)*1.5f;
            float l=length(want);
            if(l>speed) want=want*(speed/l);
            want=world.guide(s,want,step);
            s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
        };
        part(m,angle,.47f,.62f);
        part(f,angle+pi*.93f,.40f,.56f);
        if(shake) {
            m.amp+=(.34f-m.amp)*.2f; m.phase=fmodf(m.phase+step*tau*4.6f,tau*64);
            m.fold=0; m.spread=std::max(m.spread,.8f);
        }
    }
    void rear() {
        auto& a=fish[mother];
        Swimmer& s=a.s;
        const float danger=length(fish[predator].s.p-s.p);
        const V mouth=s.p+s.fwd*(s.size*.345f)-s.up*(s.size*.012f);
        const V nest=a.home+V{.12f*sinf(time*.31f),.06f*sinf(time*.47f),.05f*sinf(time*.23f)};
        const bool due=!abroad && time>release && !(hunting && danger<3.f);
        // She is back at her own spot before she lets them go.
        if(due && length(nest-s.p)<.14f) {abroad=true; opened=time; recall=time+rnd(15,25);}
        if(abroad && (time>recall || (hunting && danger<2.1f))) {
            abroad=false; home=time;
            release=time+rnd(19,35);
        }
        bool any=false;
        for(auto& y:brood) any|=y.out;
        if(!abroad && !any && !due) forage(mother);
        else {
            // She hangs still, watching over them, until the last is back.
            V to=nest-s.p;
            swim(s,to*std::min(.9f,.32f/std::max(.05f,length(to)))+V{a.home.x>0?-1.f:1.f,-.05f,-.35f}*(s.size*.07f));
        }
        const V side=unit(cross(s.fwd,s.up));
        const float haste=hunting?.07f:.24f;
        for(size_t i=0;i<brood.size();++i) {
            auto& y=brood[i];
            Swimmer& f=y.s;
            if(!y.out) {
                if(!abroad || time<opened+i*.16f || time>opened+9) {f.p=mouth; continue;}
                y.out=true;
                f.p=mouth; f.fwd=s.fwd; f.v=s.fwd*.22f; f.fear=0;
            }
            // Each keeps a place of its own in a loose cloud before her face.
            const float up=1-2*(i+.5f)/brood.size(),out=sqrtf(1-up*up),a=i*2.39996f;
            const double w=time*(.35f+.3f*f.seed)+i*1.7f;
            V at={out*cosf(a)*.27f+.045f*sinf(w),up*.155f+.03f*sinf(w*1.31),
                  .29f+.17f*out*sinf(a)+.05f*cosf(w*.83)};
            const bool back=!abroad && time>home+haste*((i*7)%brood.size());
            V to=(back?mouth:mouth+side*at.x+s.up*at.y+s.fwd*at.z)-f.p;
            const float l=length(to);
            V go=to*(std::min(back?hunting?.95f:.52f:.31f,l*(back?7.f:1.7f)+.02f)/std::max(l,.01f));
            if(l>.1f || !back) {
                for(auto& o:brood) if(o.out && &o!=&y) {
                    V d=f.p-o.s.p; const float near=length(d);
                    if(near<.10f) go=go+d*((.10f-near)*2.6f/std::max(near,.01f));
                }
                // Round her head rather than through it.
                V d=f.p-s.p;
                const float along=std::clamp(dot(d,s.fwd),-.42f*s.size,.33f*s.size);
                d=d-s.fwd*along; const float near=length(d),clear=.21f*s.size;
                if(near<clear) go=go+d*((clear-near)*5/std::max(near,.01f));
            }
            f.steer(go,step); f.move(step);
            if(!back) world.settle(f,step);
            f.animate(step);
            // It goes from sight between her lips, not in the open.
            f.size=y.full*(.3f+.7f*sat(length(mouth-f.p)*25));
            if(back && l<.02f) y.out=false;
        }
    }
    void advance() {
        for(size_t i=0;i<fish.size();++i) if(i>dolphin) forage(i);
        prowl(); cruise(); court(); rear();
        if(time>quarrel) {
            // A holder of a patch of stone runs off whoever is closest.
            quarrel=time+rnd(5,13);
            int a=dolphin+1+int(rnd()*(fish.size()-dolphin-1)), b=-1; float near=1.35f;
            for(int j=dolphin+1;j<int(fish.size());++j) if(j!=a) {
                float d=length(fish[j].s.p-fish[a].s.p);
                if(d<near && fish[j].s.size<fish[a].s.size*1.15f) {near=d; b=j;}
            }
            if(b>=0 && !hunting && fish[a].doing!=Resident::Hide && fish[b].doing!=Resident::Hide) {
                fish[a].rival=b; fish[a].chase=time+rnd(1.f,1.9f);
                fish[b].s.startle(.8f);
                fish[b].doing=Resident::Hide; fish[b].until=time+2.2;
                V away=fish[b].s.p-fish[a].s.p;
                fish[b].spot=fish[b].s.p+unit(V{away.x,away.y*.4f+.1f,away.z*.5f})*1.1f;
            }
        }
        const double ft=time;
        V centre={.42f*span*sinf(ft*.071f+.6f),.98f+.17f*sinf(ft*.13f),2.35f+.72f*cosf(ft*.093f)};
        const Swimmer& h=fish[predator].s;
        school.step(world,step,[&](Swimmer& s,size_t i) {
            // Plankton pickers: a loose cloud that drifts, dips and re-forms.
            V to=centre+mul(rotateY({.5f+.5f*sinf(i*1.7f),.35f*sinf(i*2.9f),.8f*cosf(i*2.1f)},i*.9f),{.62f*span,.8f,1.f})-s.p;
            float d=length(to);
            V go=to*(school.speed*std::min(1.35f,d*1.1f)/std::max(d,.05f));
            V off=s.p-h.p; float l=length(off);
            if(l<1.25f) {go=go+unit(off)*((1.25f-l)*2.2f); if(l<.85f) s.startle(.75f);}
            off=s.p-fish[dolphin].s.p; l=length(off);
            if(l<.85f) go=go+unit(off)*((.85f-l)*1.7f);
            return go;
        });
        time+=step;
    }
};

class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    Water water;
    ShadowMap shadow;
    Shader props,depth;
    Lake lake;
    FishKit kit;
    GLuint vao=0;
    Batch shore{};
    std::vector<const Swimmer*> order;
    float night=0,target=0;
    double previous=0;
    void draw(const Shader& s) {
        s.use();glBindVertexArray(vao);shore.draw();
    }
public:
    Scene(int w,int h) {
#ifdef REEF_TEST
        auto start=std::chrono::steady_clock::now();
#endif
        pipe.init(w,h);frame.init();commonTextures();
        shadow.init(1280);
        water.sunAir=unit({-.48f,.77f,-.45f});
        water.init(palette,"#define SHAFT_STEPS 6");
        auto env=water.env.c_str();
        Shader tile;
        tile.build(env,"",fullscreenVS,mineral,"granite");
        bakeTexture(10,1024,tile,pipe.quadVAO);
        glDeleteProgram(tile.id);
        props.build(env,"",shoreVS,shoreFS,"boulder shore");
        depth.build(env,"#define SHADOW_PASS",shoreVS,"void main(){}","stone shadows");
        kit.init(species(),env,paint);
        lake.layout(float(w)/h);
        Shore mesh(lake.world,lake.span);
        mesh.build();lake.populate(mesh.mouths);
        vao=mesh.upload();shore={0,int(mesh.indices.size())};
        shadow.aim(water.sunWater(),{0,0,3},lake.span+3.2f,6.5f,14);
#ifdef REEF_TEST
        size_t total=shore.count/3;
        lake.each([&](const Swimmer& s){
            auto& m=kit.parts[s.species];total+=(m.body.count+m.fins.count)/3;
        });
        fprintf(stderr,"Cichlid Lake: %d scenery, %zu triangles including all fish, %.1f ms startup\n",shore.count/3,total,
                std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        routes("Cichlid Lake",lake.world,lake.cam,lake.step,[&]{lake.advance();},
               [&](double t){lake.view(t);},[&](auto f){lake.each(f);});
#endif
    }
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void setScale(float scale) {pipe.setScale(scale);}
    void render(double t) {
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-dt*.52f,dt*.52f);
#ifdef REEF_TEST
        const double most=1e9; // captures ask for any moment
#else
        const double most=30;
#endif
        if(t-lake.time>most) lake.time=t-most;
        while(lake.time+lake.step<=t) lake.advance();
        lake.view(t);
        auto& cam=lake.cam;
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(water.sunWater(),2.72f,shadow.mat);
        frame.user(0,water.sunAir,0);
        water.drift(frame,t,.83f);
        frame.upload();
        float ahead=float(t-lake.time);
        kit.begin(cam,pipe.H);
        // Nearest first, so that fish behind others cost next to nothing.
        order.clear();
        lake.each([&](const Swimmer& s){order.push_back(&s);});
        for(auto& y:lake.brood) if(y.out) order.push_back(&y.s);
        std::sort(order.begin(),order.end(),[&](auto* a,auto* b){return dot(a->p-b->p,cam.fwd)<0;});
        for(auto* s:order) kit.add(s->species,s->instance(ahead));
        kit.upload();
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) draw(depth);
        shadow.beginDynamic();kit.draw(true);
        GPU_MARK("shadow");
        pipe.beginScene();kit.draw(false);
        GPU_MARK("fish");
        glEnable(GL_CULL_FACE);draw(props);glDisable(GL_CULL_FACE);
        GPU_MARK("shore");
        water.drawBackground(pipe);
        water.drawParticles(pipe,2390);
        GPU_MARK("water");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.17f,3.67f,night);g.bloom=lerpf(.049f,.092f,night);
        g.saturation=lerpf(1.16f,.99f,night);g.contrast=1.047f;
        pipe.present(g,t);
        GPU_MARK("grade");
    }
};
} // namespace malawi
using malawi::Scene;
