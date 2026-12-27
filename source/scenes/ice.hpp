#pragma once
// Spring beneath the pack. A lead separates two sheets of sea ice. Only
// light through that opening makes sunbeams, the rest is diffuse skylight.
#include "water.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#include <chrono>
#endif

namespace packice {

constexpr auto palette=R"glsl(
// The high contrast at the lead exposes the repeating 8x8 march under
// the smooth ice. Interleave the samples without a repeating cell.
#define cell(p) ign(p)
const vec3 SIGMA=vec3(.144,.086,.069);
const vec3 HORIZON=vec3(.006,.129,.211), ABOVE=vec3(.062,.59,.59), BELOW=vec3(.004,.035,.081);
const vec3 GLOW_WIDE=vec3(.026,.093,.084), GLOW_NARROW=vec3(.11,.24,.21);
const vec3 AMB_UP=vec3(.72,1.03,1.11), AMB_SIDE=vec3(.58,.66,.68), AMB_DOWN=vec3(.49,.42,.38);
const vec3 SUN_RGB=vec3(2.7,3.16,3.13), WINDOW_RGB=vec3(.82,1.17,1.16);
const vec3 NIGHT_TINT=vec3(.88,.97,1.32);
const float NIGHT_LEVEL=.145, DEPTH_DIM=.115;
const float CAUSTIC_SCALE=.22, CAUSTIC_GAIN=1.2;
const float SURFACE_SCALE=.29, SURFACE_CHOP=.6, MIRROR_GAIN=1.;
const vec3 SNOW_BOX=vec3(22.,5.,19.), SNOW_DRIFT=vec3(.035,-.012,.009), SNOW_TINT=vec3(.66,.91,1.);
const float SNOW_SIZE=.0048;
const float SHAFT_SCALE=.19, SHAFT_RANGE=16.;
#define SHAFT_RGB (vec3(2.2,3.98,4.4)*mix(1.,.47,smoothstep(2.55,4.75,ASPECT)))
)glsl";

// The dark back has scattered, uneven cream and pink spots, never black
// ones. The white blades on the lower fins are edged with charcoal.
constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 p,vec4 d,float seed) {
    float s=d.x,h=d.y;
    if(species==0) {
        vec3 bronze=mix(vec3(.33,.28,.072),vec3(.046,.158,.114),smoothstep(.15,.91,h));
        vec3 flush=mix(vec3(1.28,.055,.012),vec3(1.52,.24,.024),seed);
        k.albedo=mix(flush,bronze,smoothstep(-.55,.29,h));
        k.albedo=mix(k.albedo,vec3(1.12,.67,.42),smoothstep(.74,1.,-h)*.67);
        float silver=1.-smoothstep(.18,.45,seed);
        vec3 winter=mix(vec3(.89,.84,.65),vec3(.063,.19,.134),smoothstep(-.53,.71,h));
        k.albedo=mix(k.albedo,winter,.94*silver);
        float plate=operculum(d,.193);
        k.albedo=mix(k.albedo,vec3(.144,.148,.046)+vec3(.4,.19,.093)*(1.-h),plate*(.67-.42*silver));
        vec2 q=vec2(30.*s,p.y*32.+.52*sin(23.*s+seed*34.))+seed*112.;
        vec2 id=floor(q), a=fract(q)-.5-(hash22(id)-.5)*.50;
        float r=hash12(id+2.);
        float mark=(1.-smoothstep(.112+.10*r,.178+.10*r,length(a)))*smoothstep(.14,.40,r);
        mark*=(1.-.34*silver)*smoothstep(.14,.25,s)*smoothstep(-.48,-.12,h);
        k.albedo=mix(k.albedo,mix(vec3(1.46,.51,.24),vec3(1.25,1.08,.62),smoothstep(-.14,.48,h)),mark);
        k.albedo*=1.-.41*gill(d,.195,.009)-.71*mouthLine(p,d,.136,.003,-.018,.006);
        k.albedo+=vec3(.076,.061,.032)*lateralLine(d,.09,-.11);
        k.silver=.14+.21*silver+.19*smoothstep(-.35,.3,h); k.irid=.33;k.scale=.009;k.rough=.31;
        k.emit=k.albedo*vec3(.25,.095,.024)*level()*(1.+NIGHT*.88);
    } else if(species==1) {
        float m=texture(noiseTex,p*3.+seed).r;
        k.albedo=mix(vec3(.98,1.12,1.14),vec3(.15,.25,.29),smoothstep(-.18,.95,h));
        k.albedo*=1.-.45*smoothstep(.39,.77,m)*smoothstep(.04,.63,h);
        k.albedo+=vec3(.47,.38,.24)*lateralLine(d,.06,.07);
        k.albedo*=1.-.54*gill(d,.214,.012)-.77*mouthLine(p,d,.118,.007,-.014,.007);
        k.emit=k.albedo*.23*level();k.silver=.68;k.irid=.26;k.rough=.26;k.scale=.006;
    } else {
        float fleck=texture(noiseTex,p*3.).g;
        float saddle=smoothstep(.46,.83,.5+.37*cos(34.*s+.9*h)+.35*fleck);
        k.albedo=mix(vec3(.87,.67,.42),mix(vec3(.55,.254,.075),vec3(.086,.075,.048),saddle),
                     smoothstep(-.87,-.22,h))*(.56+.87*fleck);
        k.albedo*=1.-.57*gill(d,.284,.017)-.87*mouthLine(p,d,.18,.012,-.048,.011);
        k.silver=.094;k.rough=.49;
    }
}
void paintFin(inout Skin k,int fin,vec3 p,vec4 d,float seed) {
    float ray=.5+.5*cos(6.283*(fin==4?21.:12.)*d.x);
    vec3 a;
    if(species==0) {
        bool lower=fin==3||fin==5||fin==6;
        a=lower?vec3(.98,.11,.016):mix(vec3(.56,.178,.054),vec3(.14,.14,.059),d.y);
        a=mix(a,mix(vec3(.48,.36,.17),vec3(.16,.22,.15),d.y),1.-smoothstep(.19,.48,seed));
        if(lower) {
            float u=fin==5?1.-d.x:d.x;
            a=mix(vec3(.036,.031,.02),a,smoothstep(.24,.37,u));
            a=mix(vec3(1.96,1.89,1.68),a,smoothstep(.12,.19,u));
        } else if(fin==4) a+=vec3(.44,.01,0.)*(1.-d.x);
    } else if(species==1) a=mix(vec3(.57,.68,.65),vec3(.15,.26,.31),d.y);
    else a=mix(vec3(.123,.087,.058),vec3(.9,.42,.13),smoothstep(.32,.62,sin(18.*d.y+ray)));
    k.albedo=a*(.61+.49*ray);
    k.trans=.38;k.alpha=(1.06-.06*ray)*(1.-smoothstep(.93,1.04,d.y));
    if(species==0&&fin>=3&&fin!=4&&d.x<.19) k.alpha=1.;
    k.emit=k.albedo*.16*level();
}
void eyePaint(inout Skin k,float r) {
    k.emit+=level()*vec3(1.8)*smoothstep(.089,.022,length(vec2(r-.19,vData.y-.33)));
}
)glsl";

SCAN(char,"char")
SCAN(codling,"codling")
SCAN(sculpin,"sculpin")

inline std::vector<Spec> species() {
    std::vector<Spec> out(3);
    Spec& a=out[0];
    a.body={{0,.017f,-.009f,.009f},{.048f,.046f,-.031f,.027f},{.132f,.075f,-.065f,.053f},
            {.225f,.098f,-.084f,.067f},{.383f,.117f,-.093f,.068f},{.51f,.094f,-.078f,.053f},
            {.658f,.05f,-.049f,.029f},{.764f,.031f,-.028f,.016f},{.821f,.043f,-.043f,.014f}};
    a.bodyEnd=.821f;a.eyeS=.103f;a.eyeY=.022f;a.eyeR=.021f;a.iris={1.12f,.76f,.31f};
    a.dorsal={.351f,.50f,.037f,.108f,.027f,.28f,.38f,.94f};
    a.adipose={.682f,.733f,.004f,.035f,.019f,.54f,.4f,1.f};
    a.anal={.564f,.67f,.069f,.093f,.034f,.19f,.43f,.99f};
    a.pectoral={.191f,-.048f,.143f,.037f,.34f,.36f};
    a.pelvic={.429f,0,.109f,.038f,.22f,.61f};
    a.caudal={.24f,.179f,.245f,1.53f,0};
    a.waves=1.f;a.amplitude=.95f;a.rings=30;a.sides=16;
    a.scan=scan_char;a.look={1.1f,.35f,.3f,.12f,.5f};a.look.live(1.9f,1.75f,{1.15f,.95f,.85f});
    Spec& b=out[1];
    b.body={{0,.021f,-.01f,.013f},{.06f,.043f,-.038f,.034f},{.148f,.069f,-.067f,.055f},
            {.284f,.082f,-.077f,.055f},{.498f,.063f,-.054f,.036f},{.674f,.044f,-.034f,.023f},
            {.805f,.02f,-.02f,.012f},{.849f,.027f,-.026f,.013f}};
    b.bodyEnd=.849f;b.eyeS=.107f;b.eyeY=.022f;b.eyeR=.03f;b.iris={.86f,.89f,.67f};
    b.dorsal={.236f,.346f,.019f,.077f,.017f,.30f,.30f,.86f};
    b.dorsal2={.391f,.557f,.025f,.054f,.017f,.37f,.34f,.81f};
    b.adipose={.601f,.763f,.023f,.049f,.013f,.35f,.5f,.83f};
    b.anal={.338f,.532f,.018f,.057f,.012f,.42f,.32f,.75f};
    b.pectoral={.207f,-.019f,.135f,.033f,.38f,.29f};
    b.pelvic={.172f,0,.076f,.026f,.29f,.45f};
    b.caudal={.192f,.151f,.42f,1.18f,0};b.detail=0;b.rings=18;b.sides=10;
    b.waves=1.1f;b.scan=scan_codling;b.look={1.1f,.4f,.3f,.1f,.4f};b.look.live(1.4f,1.2f);
    Spec& c=out[2];
    c.body={{0,.052f,-.026f,.071f},{.09f,.088f,-.092f,.118f},{.16f,.131f,-.095f,.146f},
            {.266f,.097f,-.091f,.126f},{.42f,.079f,-.075f,.078f},{.628f,.039f,-.049f,.03f},
            {.787f,.024f,-.053f,.019f},{.82f,.032f,-.049f,.017f}};
    c.nose=.054f;c.round=2.4f;c.eyeS=.15f;c.eyeY=.078f;c.eyeR=.037f;c.iris={1.1f,.54f,.091f};
    c.dorsal={.263f,.458f,.056f,.117f,.024f,.36f,.26f,.67f};
    c.dorsal2={.463f,.742f,.034f,.079f,.03f,.32f,.28f,.85f};
    c.anal={.465f,.728f,.024f,.052f,.018f,.41f,.4f,.8f};
    c.pectoral={.243f,-.016f,.261f,.13f,1.21f,.43f};
    c.scan=scan_sculpin;c.look=ScanLook::matt();
    c.pelvic={.193f,0,.14f,.071f,.6f,.18f};c.caudal={.184f,.155f,-.14f,1.5f,0};
    return out;
}

// Derive the transmission and the auroral curtains at mesh vertices.
// The fine, crazed pattern of trapped air is sampled at pixel scale.
constexpr auto iceVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 param;
out vec3 p,n,tint,trans,haze;
flat out int mat;
void main() {
    p=aPos;n=aNormal;mat=int(aColor.w+.5);
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
    tint=aColor.rgb;
    vec3 delta=p-camPos.xyz;
    vec3 eye=normalize(-delta);
    float path=length(delta);
    trans=exp(-SIGMA*path);
    haze=waterTint(-eye,camPos.y)*(1.-trans);
    if(mat<=3) {
        float thin=param.x;
        float face=dot(n,vec3(-.33,-.72,-.61));
        float rim=pow(1.-abs(dot(n,eye)),3.);
        vec3 col=mix(vec3(.006,.104,.145),vec3(.30,1.15,1.21),thin);
        col+=vec3(.79,1.14,1.14)*thin*thin*thin;
        col=col*(.35+.79*max(0.,face))+.3*rim*vec3(.3,.7,.82);
        if(mat==2) col=vec3(5.6,8.,8.9);
        if(mat==3) col+=vec3(.64,.92,1.28)*(.08+rim);
        if(NIGHT>0.) {
            float x=p.x+.36*p.z;
            float w=p.z*1.63+2.25*sin(.89*x+TIME*.125)+.61*sin(2.61*x-TIME*.21)-TIME*.14;
            float band=sin(w);
            float streak=.52+.26*sin(x*14.+w*1.7+TIME*.83)+.22*sin(x*27.+w*2.1);
            vec3 aur=vec3(.052,1.56,.73)*smoothstep(-.48,.94,band);
            aur+=vec3(.62,.081,1.24)*smoothstep(.08,1.,-band);
            aur*=.31+.83*streak;
            vec3 glow=col*(vec3(.021,.036,.104)+aur*.126);
            glow+=aur*(mat==2?.47:.014+.072*thin)*max(.2,face);
            col=mix(col,glow,NIGHT);
        }
        tint*=col;
    } else {
        float direct=max(0.,dot(n,sunDir.xyz));
        vec3 diff=ambientLight(n,p)*(.47+.44*max(0.,n.y));
        tint*=diff+sunLight(p)*direct*shadowAt(p,.002)*.67;
    }
#endif
}
)glsl";
constexpr auto iceFS=R"glsl(
in vec3 p,n,tint,trans,haze;
flat in int mat;
out vec4 pixel;
void main() {
    vec2 uv=p.xz+p.y*vec2(.31,.71);
    vec4 tex=textureLod(detailTex,uv*.237,clamp(log2(.46*length(p-camPos.xyz)),0.,4.));
    vec3 c=tint;
    if(mat<=3) {
        c*=.61+.58*tex.x+.36*tex.y;
        if(mat!=2) {
            float film=smoothstep(.72,.91,tex.z+.17*tex.x+.09*sin(2.*p.x+p.z));
            c=mix(c,c*vec3(1.41,.66,.19),film*.9);
            c+=vec3(.35,.91,1.)*tex.w*level()*(mat==3?2.:.46);
        } else c*=.72+.69*texture(causticTex,uv*.36+drift.xy).z;
        if(mat==3) c*=.77+.37*sin(105.*p.x+4.*tex.x+47.*p.z);
    } else {
        c*=.4+tex.x*tex.y+.61*tex.z+.53*tex.w;
        if(mat==5) c*=1.84;
    }
    pixel=vec4(c*trans+haze,1.);
}
)glsl";
constexpr auto iceTile=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec4 coarse=texture(noiseTex,vec3(uv,0.)),
         mid=texture(noiseTex,vec3(uv*4.,.1)),
         fine=texture(noiseTex,vec3(uv*15.,.23));
    float k=mid.b*.6+coarse.r*.3+mid.g*.1;
    float vein=1.-smoothstep(.003,.027,abs(k-.489));
    pixel=vec4(mix(coarse.r,mid.r,.48),mix(fine.g,mid.a,.56),
               coarse.b*.71+mid.r*.21+fine.a*.08,vein*.74+pow(fine.a,12.));
}
)glsl";

inline float floorY(float x,float z) {
    return -2.05f+.143f*sinf(1.8f*x+.66f*z)+.093f*cosf(2.43f*z-x)+.024f*sinf(7*x+4*z);
}
inline float fissure(float z) {
    return -1.12f+.78f*z+.27f*sinf(2.24f*z)+.13f*sinf(5.12f*z)+.058f*sinf(11.6f*z);
}
inline float opening(float z) {return .66f+.18f*cosf(2.9f*z)+.07f*sinf(8.56f*z);}
inline float roof(float x,float z) {
    return 1.38f+.119f*sinf(2.3f*x+.89f*z)+.128f*cosf(1.4f*z-x)
                 +.061f*cosf(5.2f*x+1.6f*sinf(2*z))*cosf(4*z)+.023f*sinf(9*x+7*z);
}

struct Shelf:PropMesh {
    Random dice{18081};
    World& world;
    float span;
    Swimmer sculpin;
    explicit Shelf(World& w,float half):world(w),span(half) {}
    // Cut, bevelled slabs of old ice driven below the young sheet.
    void slab(V c,V size,float yaw,float pitch,float roll,float light) {
        V x=ring(yaw),z=cross(x,{0,1,0}),y=rotate({0,1,0},x,pitch);
        z=rotate(z,x,pitch);x=rotate(x,z,roll);y=rotate(y,z,roll);
        world.box(c,size,x,y,z);
        float cuts[]={dice(.32f,.9f),dice(.52f,.86f),dice(.24f,.95f),dice(.41f,.9f)};
        V corner[]={{1,0,cuts[0]},{cuts[0],0,1},{-cuts[1],0,1},{-1,0,cuts[1]},
                    {-1,0,-cuts[2]},{-cuts[2],0,-1},{cuts[3],0,-1},{1,0,-cuts[3]}};
        V tint=V{.84f,1,1}*dice(.7f,1.15f);
        for(int i=0;i<8;++i) {
            V a=corner[i],b=corner[(i+1)%8];
            V radial=unit(x*((b.z-a.z)*size.z)+z*((a.x-b.x)*size.x));
            for(int j=0;j<=4;++j) for(int k=0;k<=1;++k) {
                cell(j,k,4,1);
                V q=k?b:a;
                float h[]={-1,-1,-.73f,.87f,1},r[]={0,.86f,1,1,.91f};
                V normal=j<2?neg(y):unit(radial+y*(j==2?-.48f:.11f));
                V p=c+(x*(q.x*size.x)+z*(q.z*size.z))*r[j]+y*(size.y*h[j]);
                add(p,normal,tint,1,light*(.51f+j*.135f));
            }
        }
    }
    void finger(V p,float h,float r) {
        V bend=p+V{dice(-.075f,.075f),-h*.63f,dice(-.046f,.046f)};
        V b=p+V{dice(-.074f,.074f),-h,dice(-.052f,.052f)};
        tube(p,bend,b,[&](float t){return r*(.14f+.76f*(1-t)*(1-t)+.05f*sinf(18*t));},
             15,10,{.96f,1,1},3,.82f,.12f);
        world.capsule(p,b,r+.062f,r*.17f+.038f);
    }
    void ridges() {
        for(float side:{1.f,-1.f}) {
            for(int i=0;i<36;++i) {
                float z=dice(2.52f,6.1f);
                float x=side*(span*.81f+dice(-.49f,1.71f))+.35f*sinf(z*3);
                if(fabsf(fissure(z)-x)<opening(z)+.36f) continue;
                V c={x,roof(x,z)-dice(.03f,.25f),z};
                slab(c,{dice(.22f,.78f),dice(.103f,.33f),dice(.18f,.41f)},
                     dice(-.7f,.8f),dice(-1.27f,1.27f),dice(-1.37f,1.37f),dice(.12f,.72f));
            }
            for(int i=0;i<9;++i) {
                float x=side*(span*.66f+dice(-.36f,.51f)),z=dice(2.35f,3.92f);
                if(fabsf(fissure(z)-x)<opening(z)+.18f) continue;
                V c={x,roof(x,z)+.19f,z};
                finger(c,dice(.78f,1.55f),dice(.093f,.18f));
                for(int j=0;j<3;++j) finger(c+ring(j*2.1f)*.113f,dice(.37f,.94f),dice(.041f,.076f));
            }
        }
        for(int i=0;i<70;++i) {
            float z=dice(5.8f,14),x=dice(-13,13);
            if(fabsf(fissure(z)-x)<opening(z)+.44f) continue;
            slab({x,roof(x,z),z},{dice(.36f,1.21f),dice(.19f,.57f),.53f},
                 dice(0,pi),dice(-1,1),dice(-1,1),dice(.11f,.7f));
        }
        for(int i=0;i<23;++i) {
            V base={dice(-span*1.55f,span*1.55f),0,dice(.3f,7.8f)};
            float angle=dice(-.5f,.5f);
            for(int j=0;j<9;++j) {
                V p=base+ring(angle+1.57f)*(j*.076f);
                if(fabsf(p.x-fissure(p.z))<opening(p.z)+.52f) continue;
                p.y=roof(p.x,p.z)-.017f;
                slab(p,{dice(.115f,.32f),dice(.067f,.21f),.017f},angle,.53f+.02f*j,.19f,dice(.4f,.88f));
            }
        }
    }
    void sheet() {
        constexpr int rows=145,cols=75;
        for(float side:{1.f,-1.f}) {
            for(int i=0;i<=rows;++i) {
                float t=i/float(rows),z=-2.3f+t*(8.52f+22*t*t)-3.9f*std::max(0.f,1-t*4);
                float edge=fissure(z)+side*(opening(z)+dice(-.105f,.105f));
                for(int j=0;j<=cols;++j) {
                    cell(i,j,rows,cols);
                    float u=std::max(j-1,0)/float(cols-1);
                    float x=edge+side*u*(6.3f+u*u*(8.f+1.96f*(z+2)));
                    float h=roof(x,z);
                    float thin=sat(.39f+1.69f*(h-1.34f)+.49f*expf(-u*26)+.14f*sinf(3.9f*z+3*x));
                    V n=unit({roof(x+.02f,z)-roof(x-.02f,z),-.04f,roof(x,z+.02f)-roof(x,z-.02f)});
                    if(j==0) {h=1.94f;n={-side,0,0};thin=1;}
                    if(j==1) {h+=.086f; n=unit(n+V{-side,0,0});}
                    add({x,h,z},n,{1,1,1},0,thin);
                }
            }
        }
    }
    void lead() {
        constexpr int rows=128,cols=32;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float z=-6+i*.236f,x=fissure(z)+(j/float(cols)-.5f)*4.5f;
            add({x,1.87f+.015f*sinf(x*17+z*5),z},{0,-1,0},{1,1,1},2,1);
        }
    }
    // Brittle stars follow the convex surface of their host boulder.
    void star(V c,V r) {
        auto top=[&](V d) {
            return c+V{r.x*d.x,r.y*sqrtf(1-dot(d,d)),r.z*d.z};
        };
        V tint={1,.332f,.047f};
        boulder(top({}),{.061f,.029f,.061f},tint,5,dice,5);
        for(int i=0;i<5;++i) {
            float a=i*tau/5;
            V d{},p=top(d);
            for(int j=0;j<5;++j) {
                V q=d+ring(a+.55f*sinf(1.25f*j+i))*.109f;
                V b=top(q);
                tube(p,mix(p,b,.55f)+V{0,.006f,0},b,[j](float t){return .019f-.0035f*(j+t);},
                     2,5,tint*(j%2?.74f:1),5);
                p=b;d=q;
            }
        }
    }
    void colony(V p,float size,int kind) {
        V up={0,size,0};
        V col=kind?V{.97f,.25f,.109f}:V{1.28f,.72f,.43f};
        V base=p+up*(kind?.17f:.45f);
        tube(p-up*.21f,p+up*.13f,base,[=](float t){return size*(kind?.13f:.21f+.15f*t*t);},5,9,col,5);
        for(int i=0;i<(kind?8:22);++i) {
            float a=2.4f*i;
            V off=ring(a)*size;
            V start=base+off*(kind?.02f:dice(.04f,.31f));
            V tip=start+off*dice(.13f,.39f)+up*dice(.32f,kind?1.f:.64f);
            float r=size*(kind?.083f:.034f);
            tube(start,start+up*.38f+off*.035f,tip,[=](float t){return r*(1-.63f*t*t);},4,5,col,5);
            if(kind) for(int j=0;j<3;++j) {
                V b=tip+ring(a+j*2.1f)*(.12f*size)+up*dice(.08f,.23f);
                tube(tip,mix(tip,b,.4f),b,[r](float t){return r*(.48f-.31f*t);},2,4,{1.3f,.54f,.35f},5);
            }
        }
        world.capsule(p,p+up*1.23f,size*.68f,size*.5f);
    }
    void bed() {
        auto rock=[&](float x,float z,float r,int k) {
            V c={x,floorY(x,z)+r*.13f,z};
            V size={r,r*dice(.66f,1.11f),r*dice(.73f,1.23f)};
            bool host=k>=0;
            V color=mix({.103f,.132f,.158f},{.38f,.312f,.236f},dice());
            boulder(c,size,color,4,dice,host?12:r>.41f?8:4,host?.15f:.78f);
            world.ellipsoid(c,size*(host?1.08f:1.17f));
            if(!host) return;
            V top=c+V{0,size.y,0};
            if(k==3) {
                sculpin.species=2;sculpin.size=.58f;sculpin.seed=.378f;
                sculpin.p=top+V{.04f,.048f,0};sculpin.fwd=unit({.9f,0,-.36f});
                sculpin.v={};sculpin.amp=.08f;sculpin.scull=.14f;sculpin.limber=.4f;
                world.ellipsoid(sculpin.p,{.43f,.12f,.24f});
            } else if(k==2) star(c,size);
            else for(int j=0;j<=k+1;++j) {
                V d=ring(j*2.39f)*(.37f*std::min(r,size.z));
                colony(top+d-V{0,size.y*.125f,0},dice(.21f,.38f),k);
            }
        };
        rock(-span*.79f,.69f,.82f,3);
        rock(span*.66f,.81f,.71f,2);
        for(int i=0;i<245;++i) {
            float z=dice(-1,16), x=dice(-1,1)*(span+z*1.27f);
            float r=dice(.11f,z>4?1.09f:.61f);
            if(z<2&&fabsf(x)<span*.57f) r*=.57f;
            rock(x,z,r,-1);
        }
        for(float side:{1.f,-1.f}) for(int i=0;i<8;++i) {
            float z=.51f+i*.72f;
            float x=side*dice(.3f,.94f)*(span+z*.35f);
            if(i==0) x=side*span*.95f;
            rock(x,z,dice(.49f,.85f),i%3);
        }
        for(int i=0;i<=40;++i) for(int j=0;j<=84;++j) {
            cell(i,j,40,84);
            float z=-3+i*.64f,x=(j/42.f-1)*(12+1.6f*z);
            add({x,floorY(x,z),z},{0,1,0},{.37f,.39f,.32f},4);
        }
    }
};

struct Sound {
    World world;
    Camera cam;
    float span=3,distance=3,dir=1,velocity=.71f;
    std::vector<Swimmer> charfish;
    Shoal cod;
    struct Refuge {V open{},exit{};float reverse=0;};
    std::vector<Refuge> refuge;
    Swimmer sculpin;
    Random rnd{77369};
    double time=0,pass=24;
    static constexpr float step=1.f/60;
    std::vector<Headway> watch;    // one for each char
    V seal(double t) const {
        float d=float(t-pass);
        return {dir*velocity*d,.17f+.13f*sinf(.94f*d),1.02f+.18f*sinf(.68f*d+.3f)};
    }
    void layout(float aspect) {
        cam.aspect=aspect;cam.fovy=fitFov(49,aspect);cam.far=36;
        distance=std::max(3.25f,1.43f/tanf(.5f*cam.fovy));
        span=cam.halfWidth(distance+.35f);
        float w=span*1.24f+1.78f;
        V a={-w,-2.5f,-1.76f},b={w,2.3f,5.45f};
        world.init(a,b,.083f,.86f);
        world.floor(floorY);
        world.shape(a,b,[&](V p) {
            float ceiling=p.y>.03f?.78f*(roof(p.x,p.z)-p.y)-.05f:.99f;
            return std::min({ceiling,p.z+1.38f,5.f-p.z,w-.52f-fabsf(p.x)});
        });
    }
    void view(double t) {
        V eye={float(.23*sin(.086*t)),float(-.07+.055*sin(.107*t)),float(-distance+.12*sin(.071*t))};
        cam.look(eye,{0,float(.044+.035*sin(.141*t)),.54f});
#ifdef REEF_TEST
        if(auto e=getenv("FISHCAM")) {
            int k=std::max(0,atoi(e));
            auto& s=k<int(charfish.size())?charfish[k]:k==int(charfish.size())?sculpin:cod.fish[0];
            cam.look(s.p-unit(cross(s.fwd,{0,1,0}))*(s.size*1.43f)+V{0,.055f*s.size,0},s.p);
        }
#endif
    }
    void stock() {
        int n=std::max(6,int(4+span*2.55f));
        float scale=std::clamp(span*.142f+.63f,.83f,1.23f);
        for(int i=0;i<n;++i) {
            Swimmer s;
            s.seed=(i%3+rnd())/3;s.phase=rnd(0,tau);s.size=rnd(.49f,.94f)*scale;
            s.cruise=rnd(.223f,.41f)*scale;s.girth=.28f;s.gait.coast=.91f;s.gait.idle=.32f;
            s.maxTurn=1.61f;s.maxPitch=.42f;s.gait.supple=.53f;
            float score=-100;
            for(int k=0;k<96;++k) {
                V p={rnd(-.88f,.88f)*span,rnd(-.98f,.68f),rnd(-.83f,i%4?1.35f:2.63f)};
                float m=world.at(p);
                for(auto& other:charfish) {
                    V d=p-other.p*((p.z+distance)/(other.p.z+distance));
                    m=std::min(m,length(V{d.x,1.85f*d.y,0}));
                }
                if(m>score) {score=m;s.p=p;}
            }
            s.fwd=ring((i%2?0:pi)+rnd(-.35f,.35f));s.v=s.fwd*s.cruise;
            s.goal=s.p+s.fwd*1.79f;s.goalTime=rnd(3,7);
            charfish.push_back(s);
        }
        cod.space=1.16f;cod.align=1.28f;cod.cohere=.66f;cod.speed=.262f;cod.part=1.88f;cod.body=.2f;
        int count=std::clamp(int(18+9*span),26,61);
        for(int i=0;i<count;++i) {
            Swimmer s;
            s.species=1;s.size=rnd(.218f,.36f)*scale;s.seed=rnd();s.phase=rnd(0,tau);
            s.girth=.29f;s.maxTurn=3.62f;s.maxPitch=.82f;s.accel=1.26f;s.gait.coast=.61f;
            float best=-1;
            for(int j=0;j<27;++j) {
                V p={span*((i%2?.55f:-.47f)+rnd(-.38f,.38f)),rnd(.1f,.94f),rnd(.15f,2.54f)};
                float m=world.at(p);
                for(auto& other:cod.fish) m=std::min(m,length(other.p-p));
                if(m>best) {s.p=p;best=m;}
            }
            s.fwd=ring((i%2?pi:0)+rnd(-.24f,.24f));s.v=s.fwd*cod.speed;
            cod.fish.push_back(s);refuge.push_back({s.p,{},0});
        }
    }
    // The way out of the seal's body and flippers, longer than nothing when
    // the fish is within reach of them.
    V clearOf(const Swimmer& s,float reach) const {
        const V body=seal(time);
        V d=s.p-body;
        d.x-=std::clamp(d.x,-.72f,.72f);
        const float gap=length(d)-.27f-.16f*s.size;
        return gap<reach?unit(d)*(reach-gap):V{};
    }
    void keep(Swimmer& s,V old) const {
        const V out=clearOf(s,0);
        s.p=s.p+out*std::min(1.f,.025f/std::max(length(out),.001f));
        float room=.66f*s.size+.013f;
        V n;
        float gap=world.at(s.p,&n)-room;
        if(gap>=0) return;
        s.p=s.p+n*std::min(-gap,.019f);
        if(world.at(s.p)<room-.004f&&world.at(s.p)<world.at(old)) s.p=old;
    }
    void advance() {
        sculpin.rest(step);
        if(time-pass>(span+5)/velocity) {
            pass=time+rnd(31,84);dir=rnd()<.5f?-1:1;velocity=rnd(.54f,.83f);
        }
        V visitor=seal(time);
        for(size_t i=0;i<charfish.size();++i) {
            auto& s=charfish[i];
            if(time>s.goalTime||length(s.goal-s.p)<.29f) {
                float x=(s.p.x>0?-1:1)*rnd(.25f,1.11f)*span;
                s.goal={x,rnd(-.99f,.73f),rnd(-.88f,i%4?1.41f:2.86f)};
                s.goalTime=time+rnd(8,19);
            }
            V delta=s.goal-s.p;
            float speed=s.cruise*(.84f+.23f*sinf(.84f*time+9*s.seed));
            V wish=unit(delta)*speed;
            // Let crossing fish pass above and below one another even if
            // there is room for them to pass side by side in depth.
            for(auto& o:charfish) if(&o!=&s) {
                wish=wish+giveWay(s,o,.55f);
                V d=s.p-o.p;
                float r=.56f*(s.size+o.size);
                float side=ease(1-fabsf(d.x)/r)*ease(1-fabsf(d.y)/(.47f*r));
                wish.y+=copysignf(.21f*side,d.y);
            }
            V d=s.p-visitor;
            float eta=d.x*dir;
            float dive=ease((3.4f-eta)*.69f)*ease((eta+2.24f)*.82f)*ease((s.p.y+.8f)*1.51f);
            if(dive>0) {
                s.startle(dive*.91f);
                wish=wish+unit(V{.14f*d.x,-.76f,d.z*.48f})*(.75f*dive);
            }
            wish=wish+clearOf(s,.6f)*2.6f;
            watch.resize(charfish.size());
            if(watch[i].check(world,s,time,false,s.cruise,wish)) s.goalTime=time;
            const bool leaving=watch[i].leaving();
            if(!leaving) wish=world.guide(s,wish,step);
            V old=s.p,n;
            float gap=world.at(s.p,&n)-.67f*s.size;
            if(gap<.17f && !leaving) wish=wish+n*(.46f*ease(1-gap/.17f));
            s.steer(wish,step);s.move(step);s.animate(step);
            if(leaving) world.settle(s,step); else keep(s,old);
        }
        // Check the bodies as well as the centres when a fish turns
        // across a neighbour. The narrow tail needs less room.
        for(size_t i=0;i<charfish.size();++i) for(size_t j=0;j<i;++j) {
            auto& a=charfish[i];auto& b=charfish[j];
            if(length(a.p-b.p)>.65f*(a.size+b.size)) continue;
            V push{};
            float overlap=0;
            for(float u:{-.49f,-.29f,-.09f,.11f,.27f}) for(float v:{-.49f,-.29f,-.09f,.11f,.27f}) {
                V d=(a.p+a.fwd*(u*a.size))-(b.p+b.fwd*(v*b.size));
                float gap=a.size*(u<-.25f?.099f:.15f)+b.size*(v<-.25f?.099f:.15f)-length(d);
                if(gap>overlap) {overlap=gap;push=unit(d);}
            }
            if(overlap>0) {
                push=push*std::min(.007f,.5f*overlap);
                if(world.at(a.p+push)>.66f*a.size) a.p=a.p+push;
                if(world.at(b.p-push)>.66f*b.size) b.p=b.p-push;
            }
        }
        std::array<V,66> before;
        cod.step(world,step,[&](Swimmer& s,size_t i) {
            before[i]=s.p;
            auto& path=refuge[i];
            V normal;
            float gap=world.at(s.p,&normal)-s.size*.66f-.013f;
            if(gap>.14f) path.open=s.p;
            // A brinicle and a slab can form a V. Look for the open end,
            // then commit to that bearing until the entire tail is free.
            if(gap<.058f && path.reverse<=0) {
                float best=-1.e6f;
                for(int j=0;j<14;++j) for(float h:{-.89f,-.36f,0.f,.36f,.89f}) {
                    V d=unit(ring(tau*j/14)+V{0,h,0});
                    float score=world.at(s.p+d*.045f)*3+world.at(s.p+d*.128f)*2
                               +world.at(s.p+d*.25f)+.089f*dot(d,unit(path.open-s.p));
                    if(score>best) {best=score;path.exit=d;}
                }
                path.reverse=1.35f;
            }
            if(path.reverse>0) {
                path.reverse-=step;
                s.way=path.exit;
                s.detour=1;s.look=.03f;
                return s.way*.47f-s.v;
            }
            float side=i%2?1.f:-1.f;
            float eta=(s.p.x-visitor.x)*dir;
            float run=ease((3.39f-eta)*.53f)*ease((eta+3.75f)*.54f);
            if(run>.37f) s.startle(run*.79f);
            const double t=time*.248+side;
            V school={side*span*(.46f+.35f*sinf(t)),.41f+.21f*sinf(t*1.71f),1+.72f*cosf(t*.83f)};
            V crevice={side*span*.73f,.89f,3.32f+s.seed*.81f};
            V pull=mul(mix(school,crevice,run)-s.p,{.26f,.56f,.38f})*(1.f+run);
            for(auto& o:charfish) pull=pull+giveWay(s,o,.41f);
            return pull+normal*(.51f*ease(1-gap/.155f))+unit(s.p-visitor)*(.63f*ease(1.61f-length(s.p-visitor)))
                    +clearOf(s,.6f)*3.2f;
        });
        for(auto& s:cod.fish) for(auto& big:charfish) {
            // The small ones slip round the body of a char.
            if(length(big.p-s.p)>.7f*(s.size+big.size)) continue;
            const V d=bodyGap(s,big); const float l=length(d),need=.15f*big.size+.09f*s.size;
            if(l<need) s.p=s.p-(l>.01f?d*(1/l):V{0,1,0})*std::min(.007f,.15f*(need-l));
        }
        for(size_t i=0;i<cod.fish.size();++i) keep(cod.fish[i],before[i]);
        time+=step;
    }
};

// Use the same animated spine and skin as the rest of the school for
// the second anal fin and the little sensory filament under the chin.
struct CodDetails {
    GLuint vao=0,buffer=0;
    Batch extra{};
    std::vector<FishInstance> fish;
    void init(const Spec& sp) {
        FishBuilder b;
        b.sp=&sp;
        b.median({.567f,.749f,.019f,.047f,.013f,.33f,.35f,.78f},AnalFin,true);
        b.rod({b.x(.039f),-.019f,0},{b.x(.043f),-.049f,0},{b.x(.068f),-.069f,0},
              .0052f,.0009f,AnalFin,5,5);
        vao=b.upload();extra={0,int(b.indices.size())};
        glGenBuffers(1,&buffer);glBindBuffer(GL_ARRAY_BUFFER,buffer);
        for(int i=0;i<FishInstance::slots;++i) {
            attrib(4+i,4,sizeof(FishInstance),16*i);
            glVertexAttribDivisor(4+i,1);
        }
    }
    void draw(FishKit& kit) {
        if(fish.empty() || kit.scanned(1)) return;
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glBufferData(GL_ARRAY_BUFFER,fish.size()*sizeof(FishInstance),fish.data(),GL_STREAM_DRAW);
        kit.use(1,false);
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        extra.draw(int(fish.size()));
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    }
};


// Phoca hispida. The neck narrows behind the skull, the paired hind
// flippers sweep sideways together and the foreflippers steer independently.
struct Visitor:PropMesh {
    Batch seal{},comb{},krill{},breath{};
    Random rnd{2754};
    void flipper(float side,bool rear) {
        V root=rear?V{-.52f,0,side*.023f}:V{.241f,-.071f,side*.142f};
        V axis=unit(rear?V{-.98f,.17f*side,.23f*side}:V{-.69f,-.46f,.6f*side});
        V breadth=unit(rear?V{0,.98f,0}:V{-.63f,0,-.71f*side});
        V normal=unit(cross(axis,breadth));
        for(int i=0;i<=15;++i) for(int j=0;j<=14;++j) {
            cell(i,j,15,14);
            float u=i/15.f,a=tau*j/14;
            float h=sinf(a),radius=sqrtf(sat((1-u)*9));
            float len=(rear?.321f:.328f)+.027f*h*h+.006f*cosf(13*h);
            float w=(rear?.027f+.057f*u:.037f+.033f*sinf(pi*u));
            V n=normal*cosf(a)+breadth*(.27f*h);
            V p=root+axis*(len*u)+breadth*(h*w*radius)+normal*(.025f*cosf(a)*radius*(1-.74f*u));
            add(p,n,V{.129f,.139f,.146f}*(1-.47f*u),rear?2:3,u,side);
        }
    }
    void build() {
        Spec profile;
        profile.body={{0,.112f,.055f,.04f},{.058f,.144f,.015f,.079f},{.131f,.207f,-.005f,.126f},
                      {.215f,.202f,-.04f,.128f},{.338f,.145f,-.086f,.122f},{.506f,.167f,-.168f,.173f},
                      {.726f,.196f,-.201f,.217f},{.944f,.146f,-.163f,.162f},{1.128f,.09f,-.114f,.102f},
                      {1.259f,.047f,-.052f,.055f},{1.31f,.016f,-.021f,.021f}};
        profile.bodyEnd=1.31f;profile.pivot=.713f;profile.nose=.047f;
        FishBuilder loft;loft.sp=&profile;loft.body();
        indices=std::move(loft.indices);
        for(auto& v:loft.vertices) add(v.p,v.n,{1,1,1},0,v.u,v.v);
        for(float side:{-1.f,1.f}) {
            flipper(side,false);flipper(side,true);
            V eye={.595f,.125f,.104f*side};
            boulder(eye,{.028f,.028f,.023f},{.006f,.009f,.014f},1,rnd,8,.01f);
            boulder(eye+V{.009f,.011f,.019f*side},{.005f,.005f,.005f},{2,2,2},1,rnd,4,.02f);
            boulder({.67f,.065f,.036f*side},{.056f,.043f,.047f},{.67f,.637f,.55f},1,rnd,9,.046f);
            boulder({.714f,.091f,.014f*side},{.013f,.012f,.018f},{.036f,.033f,.031f},1,rnd,6,.04f);
            for(int i=0;i<12;++i) {
                V root={rnd(.662f,.715f),rnd(.04f,.079f),side*.057f};
                V tip=root+V{rnd(-.114f,.065f),rnd(-.085f,.029f),side*rnd(.074f,.148f)};
                tube(root,mix(root,tip,.36f)+V{.031f,.014f,0},tip,[](float t){return .00146f-.0012f*t;},
                     5,4,{.89f,.86f,.79f},1);
            }
            tube({.71f,.038f,0},{.687f,.022f,side*.072f},{.633f,.038f,.091f*side},
                 [](float){return .0037f;},8,5,{.08f,.066f,.06f},1);
        }
        seal={0,int(indices.size())};
        int split=indices.size();
        for(int i=0;i<=14;++i) for(int j=0;j<=24;++j) {
            cell(i,j,14,24);
            float t=i/14.f,a=tau*j/24;
            V n=ring(a)*sinf(pi*t)+V{0,cosf(pi*t),0};
            V p=mul(n,{.69f,1,.69f})*(1-.16f*t);
            add(p,n,{.17f,.53f,.79f},4,t,a);
        }
        for(float side:{-1.f,1.f}) tube({.21f*side,-.43f,0},{side,-1,.11f},{.66f*side,-2.6f,.12f},
               [](float t){return .023f-.019f*t;},10,4,{.47f,.89f,.97f},5);
        comb={split,int(indices.size())-split};split=indices.size();
        for(int i=0;i<7;++i) {
            float a=.47f*i;
            V p={-.55f*cosf(a),.58f*sinf(a),0};
            boulder(p,{.226f-i*.011f,.25f-i*.018f,.153f},{.88f,.473f,.182f},6,rnd,3);
            if(i==0) boulder(p+V{-.11f,.057f,-.115f},{.089f,.093f,.069f},{.013f,.014f,.01f},6,rnd,3);
            for(float side:{-1.f,1.f}) {
                V end=i==0?V{-1.56f,.07f,.4f*side}:p+V{.13f,-.49f,side*.23f};
                tube(p,mix(p,end,.68f)+V{-.17f,.19f,0},end,[](float t){return .036f-.026f*t;},
                     3,3,{1,.72f,.37f},6);
            }
        }
        krill={split,int(indices.size())-split};split=indices.size();
        boulder({},{1,1,1},{.72f,.89f,1},7,rnd,5,.08f);
        breath={split,int(indices.size())-split};
    }
};

constexpr auto visitorVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 param;
out vec3 p,n,tint,local;
out vec2 uv;
flat out int mat;
void main() {
    p=aPos;n=aNormal;mat=int(aColor.w+.5);tint=aColor.rgb;uv=param.xy;local=p;
    float i=float(gl_InstanceID);
    vec4 centre=user[7];float t=user[8].x,dir=centre.w;
    if(mat<=3) {
        float wag=2.68*t+3.56*p.x;
        float trail=max(.21-p.x,0.);
        if(mat==3) p.y+=param.x*.081*sin(t*2.4+param.y);
        p.z+=.146*trail*trail*sin(wag);
        p.y+=.043*p.x+.015*sin(wag*.63);
        p.xz*=dir;n.xz*=dir;
        p+=centre.xyz;
    } else if(mat==7) {
        float a=hash11(i*4.31),b=hash11(i+31.54),age=t+2.41-a*1.57;
        float r=(.009+.023*b)*smoothstep(.0,.11,age)*(1.-smoothstep(3.3,6.7,age));
        vec3 o=vec3(dir*(.72+(t-age)*user[8].y),.27+.13*sin(.94*(t-age)),1.02+.18*sin(.68*(t-age)+.3));
        o.xz+=vec2(.087*sin(i+5.*age),.058*cos(i+4.*age))*min(age,1.4);
        float cap=1.32+.119*sin(2.3*o.x+.89*o.z)+.128*cos(1.4*o.z-o.x);
        float y=o.y+age*(.59+.35*b);
        float hit=smoothstep(cap-.05,cap+.06,y);
        p*=r*mix(vec3(1.),vec3(2.65,.29,2.65),hit);
        p+=vec3(o.x,min(y,cap),o.z);
    } else {
        bool jelly=mat<6;
        float a=hash11(i+11.3),b=hash11(i*5.1+3.);
        float wave=TIME*rate(.27+.08*b)+31.*a;
        float span=user[8].z;
        vec3 o=vec3((fract(i*.61803+.123)*1.77-.885)*span+.31*sin(wave),
                    .59*sin(17.*i+.7*wave)-.17,b*1.01-.83+.145*cos(wave));
        if(jelly) {
            p.x+=max(-p.y,0.)*.18*sin(3.*wave+2.*p.y);
            p.y*=1.+.056*sin(wave*7.);
            p*=.043+.044*a;
        } else {
            o.y+=.041*cos(wave*7.);
            p*=.019+.013*a;
        }
        p+=o;
    }
    gl_Position=viewProj*vec4(p,1.);
}
)glsl";
constexpr auto visitorFS=R"glsl(
in vec3 p,n,tint,local;
in vec2 uv;
flat in int mat;
out vec4 pixel;
void main() {
    vec3 N=normalize(n),v=normalize(camPos.xyz-p);
    float rim=pow(1.-abs(dot(N,v)),2.);
    if(mat==4||mat==5||mat==7) {
        vec3 glow=tint*rim;
        if(mat==4) {
            float comb=pow(max(cos(uv.y*8.),0.),8.);
            float run=uv.x*3.1-TIME*.82;
            glow+=comb*(.46+.54*cos(uv.x*93.))*thinFilm(.34*run+uv.y)*2.8;
        } else if(mat==7) glow+=vec3(1.31)*smoothstep(.63,.91,N.y);
        else glow+=tint*.34;
        pixel=vec4(glow*exp(-SIGMA*length(camPos.xyz-p))*mix(.72,.29,NIGHT),0.);
        return;
    }
    vec3 albedo=tint;
    if(mat==0) {
        float fur=texture(noiseTex,local*vec3(2.,4.,3.)).g;
        vec3 q=cells(local.xy*10.+local.z*3.+.28*fur);
        float brand=1.-smoothstep(.039,.097,abs(q.x-.27));
        float back=smoothstep(-.84,.48,uv.y);
        albedo=mix(vec3(.86,.806,.73),vec3(.195,.205,.212),back);
        float adult=smoothstep(.25,.43,uv.x)*back;
        albedo*=1.-.65*adult*(1.-smoothstep(.22,.31,q.x));
        albedo+=vec3(.51,.48,.43)*brand*adult;
        albedo*=.84+.32*fur;
    }
    vec3 c=albedo*(ambientLight(N,p)*1.4+.37*sunLight(p)*max(0.,dot(N,sunDir.xyz)));
    c+=vec3(.38,.59,.68)*rim*.4*level();
    pixel=vec4(fog(c,p),1.);
}
)glsl";


class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    Water water;
    FishKit kit;
    CodDetails extras;
    Shader props,depth,guest;
    Visitor visitor;
    GLuint arrivals=0;
    int jellies=0,pods=0;
    GLuint vao=0;
    Batch solid{},floe{};
    Sound sound;
    float night=0,target=0;
    double previous=0;
public:
    Scene(int w,int h) {
#ifdef REEF_TEST
        auto start=std::chrono::steady_clock::now();
#endif
        pipe.init(w,h);frame.init();commonTextures();
        shadow.init(1280);
        water.sunAir=unit({.44f,.51f,.71f});
        water.init(palette,"#define SHAFT_STEPS 12");
        auto env=water.env.c_str();
        Shader tile;
        tile.build(env,"",fullscreenVS,iceTile,"air in ice");
        bakeTexture(10,1024,tile,pipe.quadVAO);
        glDeleteProgram(tile.id);
        props.build(env,"",iceVS,iceFS,"ice");
        depth.build(env,"#define SHADOW_PASS",iceVS,"void main(){}","ice shadow");
        guest.build(env,"",visitorVS,visitorFS,"ringed seal");
        visitor.build();arrivals=visitor.upload();
        kit.init(species(),env,paint);
        extras.init(kit.specs[1]);
        sound.layout(float(w)/h);
        Shelf shelf(sound.world,sound.span);
        shelf.ridges();shelf.bed();shelf.sheet();
        solid={0,int(shelf.indices.size())};
        shelf.lead();floe={0,int(shelf.indices.size())};
        vao=shelf.upload();sound.sculpin=shelf.sculpin;
        sound.stock();
        jellies=std::clamp(int(sound.span*2.3f),4,11);pods=2*jellies;
        shadow.aim(water.sunWater(),{0,0,3},sound.span+7,13,23);
#ifdef REEF_TEST
        auto tris=[&](int k){return (kit.parts[k].body.count+kit.parts[k].fins.count)/3;};
        size_t total=floe.count/3+tris(0)*sound.charfish.size()+tris(2)+(tris(1)+extras.extra.count/3)*sound.cod.fish.size();
        total+=(visitor.seal.count+visitor.comb.count*jellies+visitor.krill.count*pods+visitor.breath.count*30)/3;
        fprintf(stderr,"UnderIce: %d scenery, %zu triangles including all fish, %.1f ms startup\n",floe.count/3,total,
                std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        if(getenv("SEALGAP")) {
            float nearest=9; double when=0;
            for(int i=0;i<36000;++i) {
                sound.advance();
                auto look=[&](const Swimmer& s) {
                    const float gap=.6f-length(sound.clearOf(s,.6f));
                    if(gap<nearest) {nearest=gap; when=sound.time;}
                };
                for(auto& s:sound.charfish) look(s);
                for(auto& s:sound.cod.fish) look(s);
            }
            fprintf(stderr,"Under the Ice: seal             nearest fish %.0f mm off, at %.1f s\n",nearest*1000,when);
        }
        routes("UnderIce",sound.world,sound.cam,sound.step,[&]{sound.advance();},[&](double t){sound.view(t);},[&](auto f){
            for(auto& s:sound.charfish) f(s);
            for(auto& s:sound.cod.fish) f(s);
        });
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
        night+=std::clamp(target-night,-dt*.5f,dt*.5f);
        if(t-sound.time>300) sound.time=t-sound.step;
        while(sound.time+sound.step<=t) sound.advance();
        float ahead=float(t-sound.time);
        sound.view(t);
        auto& cam=sound.cam;
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(water.sunWater(),1.87f,shadow.mat);
        frame.user(0,water.sunAir,0);
        water.drift(frame,t,.53f);
        V centre=sound.seal(t);
        frame.user(7,centre,sound.dir);
        frame.user(8,{float(t-sound.pass),sound.velocity,sound.span},0);
        frame.upload();
        kit.begin(cam,pipe.H);
        extras.fish.clear();
        for(auto& s:sound.charfish) kit.add(0,s.instance(ahead));
        for(auto& s:sound.cod.fish) {
            auto f=s.instance(ahead);
            kit.add(1,f);
            if(cam.sees(s.p,s.size)) extras.fish.push_back(f);
        }
        sound.sculpin.finPhase=float(fmod(t*2.4,64*tau));sound.sculpin.phase=float(fmod(t*1.8,64*tau));
        kit.add(2,sound.sculpin.instance());
        kit.upload();
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {depth.use();glBindVertexArray(vao);solid.draw();}
        shadow.beginDynamic();kit.draw(true);
        GPU_MARK("shadow");
        pipe.beginScene();
        kit.draw(false);extras.draw(kit);
        guest.use();glBindVertexArray(arrivals);
        bool passing=cam.sees(centre,1.f);
        if(passing) visitor.seal.draw();
        visitor.krill.draw(pods);
        GPU_MARK("fish");
        props.use();glBindVertexArray(vao);floe.draw();
        GPU_MARK("ice");
        water.drawBackground(pipe);
        water.drawParticles(pipe,3050);
        glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);
        guest.use();glBindVertexArray(arrivals);
        visitor.comb.draw(jellies);
        if(t-sound.pass>-2.41 && t-sound.pass<6.7) visitor.breath.draw(30);
        glDisable(GL_BLEND);glDepthMask(GL_TRUE);
        GPU_MARK("water");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.32f,4.21f,night);g.bloom=lerpf(.068f,.122f,night);
        g.contrast=1.051f;g.saturation=1.13f;
        pipe.present(g,t);
        GPU_MARK("grade");
    }
};

} // namespace packice
using packice::Scene;
