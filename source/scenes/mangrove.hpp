#pragma once
// A shallow tidal lagoon. Prop roots frame a bright channel. The snappers
// shelter on the far side of the roots when a barracuda passes through.
#include "water.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#endif

namespace mangrove {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.163,.103,.098);
const vec3 HORIZON=vec3(.024,.211,.219), ABOVE=vec3(.14,.52,.37), BELOW=vec3(.025,.098,.094);
const vec3 GLOW_WIDE=vec3(.24,.32,.17), GLOW_NARROW=vec3(.45,.46,.26);
const vec3 AMB_UP=vec3(.34,.47,.38), AMB_SIDE=vec3(.24,.31,.289), AMB_DOWN=vec3(.236,.193,.123);
const vec3 SUN_RGB=vec3(3.09,2.69,1.92), WINDOW_RGB=vec3(.97,1.,.81);
const vec3 NIGHT_TINT=vec3(.37,.68,1.24);
const float NIGHT_LEVEL=.088, DEPTH_DIM=.08;
const float CAUSTIC_SCALE=.46, CAUSTIC_GAIN=1.72;
const float SURFACE_SCALE=.42, SURFACE_CHOP=.94, MIRROR_GAIN=.84;
const vec3 SNOW_BOX=vec3(26.,4.6,16.), SNOW_DRIFT=vec3(.063,-.008,.025), SNOW_TINT=vec3(1.,.98,.65);
const float SNOW_SIZE=.0043;
const float SHAFT_SCALE=.27, SHAFT_RANGE=13.;
const vec3 SHAFT_RGB=vec3(.58,.60,.39);
)glsl";

constexpr auto lagoonVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam;
out vec3 p,n,tint;
out vec4 param;
flat out int mat;
void main() {
    p=aPos; n=aNormal; param=aParam; tint=aColor.rgb;
    mat=int(aColor.w+.5);
    if(mat==4) {
        float t=aParam.y;
        float w=TIME*1.28+aPos.x*3.+aPos.z;
        p.xz+=vec2(.036,.029)*sin(w+1.9*t)*t*t;
        n.x+=.26*t*cos(w);
    }
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";
constexpr auto lagoonFS=R"glsl(
in vec3 p,n,tint;
in vec4 param;
flat in int mat;
#ifdef SHADOW_PASS
void main() {}
#else
out vec4 pixel;
void main() {
    vec3 v=normalize(camPos.xyz-p), N=normalize(n), albedo=tint;
    if(dot(v,N)<0.) N=-N;
    vec4 grain=texture(noiseTex,p*vec3(.62,.43,.62));
    if(mat==0) {
        // Pale sand waves, small concentrations of dark organic sediment.
        float ripple=sin(p.x*7.+p.z*29.+sin(p.x*4.+p.z*2.)+grain.g*1.6);
        vec4 fine=texture(noiseTex,p*3.8);
        albedo*=.69+.49*fine.b+.094*ripple;
        albedo=mix(albedo,vec3(.19,.125,.054),smoothstep(.47,.8,grain.g*.43+grain.r*.57)*.86);
        N=normalize(N+vec3(.05*(grain.g-.5),0.,.13*ripple));
    } else if(mat==1) {
        // Fluted bark with a tide line, algal film and encrusting growth.
        float w=param.z*6.2832;
        vec3 bark=texture(noiseTex,vec3(cos(w)*.42,sin(w)*.42,param.y*.43)).rgb;
        float groove=sin(19.*w+2.*bark.r+.9*sin(param.y*6.+param.w));
        albedo*=.28+.87*bark.g+.43*grain.b+.23*groove;
        float moss=smoothstep(.49,.69,.6*grain.r+.28*bark.r+.12*N.y+.12);
        albedo=mix(albedo,vec3(.28,.38,.087)*(.67+.55*bark.g),moss);
        albedo*=1.-.36*smoothstep(-.34,-.12,p.y);
        N=normalize(N+vec3(cos(w),0.,-sin(w))*(.15*groove+.51*(bark.g-.5)));
    } else if(mat==2) {
        albedo*=.53+.68*grain.g+.21*param.x;
    } else {
        // A single folded leaf blade with a central rib and lateral veins.
        float u=abs(param.x),t=param.y;
        float rib=1.-smoothstep(.015,.064,u);
        float veins=pow(max(cos(77.*t-5.*u),0.),9.);
        albedo*=.74+.18*t+.35*grain.r+rib*.43+veins*.17;
    }
    float diffuse=dot(N,sunDir.xyz);
    float visibility=shadowAt(p,.00067+.0014*(1.-abs(diffuse)));
    vec3 sun=sunLight(p)*visibility;
    vec3 c=albedo*(ambientLight(N,p)+sun*(max(diffuse,0.)+(mat>=3?.47:0.)*max(-diffuse,0.)));
    c+=sun*.042*pow(max(dot(N,normalize(v+sunDir.xyz)),0.),26.);
    pixel=vec4(fog(c,p),1.);
}
#endif
)glsl";

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x,v=d.y;
    vec3 belly=vec3(.93,.88,.69);
    float side=smoothstep(-.71,.18,v);
    if(species==0) {
        // Banded archerfish. Black wedges alternate in length down the flank.
        float i=floor(s*7.7+.18),u=fract(s*7.7+.18)-.5;
        float tip=mix(-.54,.082,mod(i,2.));
        float bar=smoothstep(.19,.125,abs(u+.12*v)-.116*v)*smoothstep(tip,tip+.22,v);
        k.albedo=mix(belly,vec3(.55,.65,.48),side);
        k.albedo=mix(k.albedo,vec3(.22,.255,.09),smoothstep(.44,1.,v));
        k.albedo=mix(k.albedo,vec3(.019,.028,.022),bar);
        k.silver=.48*(1.-bar); k.scale=.015; k.irid=.19;
        k.albedo*=1.-.42*mouthLine(lp,d,.115,.03,-.032,.005);
    } else if(species==1) {
        // Silver moony. Two vertical bars and a honey yellow dorsal edge.
        float line=max(smoothstep(.043,.022,abs(s-.106-.03*v)),
                       smoothstep(.056,.034,abs(s-.281+.018*v)));
        vec3 blue=mix(vec3(.68,.81,.88),vec3(.21,.34,.36),smoothstep(.05,.93,v));
        k.albedo=mix(belly,blue,side);
        k.albedo=mix(k.albedo,vec3(1.,.55,.017),smoothstep(.72,1.,v)*smoothstep(.28,.43,s));
        k.albedo=mix(k.albedo,vec3(.019,.029,.049),line);
        k.silver=.81*(1.-line);k.irid=.47;k.scale=.012;k.rough=.29;
    } else if(species==2) {
        // Juvenile snapper with a golden stripe and black flank spot.
        float y=v-.135*sin(4.*s);
        float band=smoothstep(.27,.13,abs(y));
        k.albedo=mix(belly,vec3(.98,.50,.048),band);
        k.albedo=mix(k.albedo,vec3(.39,.32,.109),smoothstep(.18,.92,y));
        k.albedo=mix(k.albedo,vec3(.018),smoothstep(.049,.031,length(vec2(s-.59,lp.y-.026))));
        k.silver=.57-.42*band;k.irid=.15;k.rough=.34;
    } else {
        float marks=smoothstep(.28,.14,abs(fract(14.*s+.27*v)-.5))*smoothstep(-.21,.41,v);
        k.albedo=mix(vec3(.80,.83,.74),vec3(.105,.29,.24),smoothstep(-.33,.92,v));
        k.albedo*=1.-.48*marks;
        k.albedo+=vec3(.12,.19,.18)*lateralLine(d,-.105,.054);
        k.albedo*=1.-.73*mouthLine(lp,d,.143,.009,-.019,.004);
        k.silver=.83;k.rough=.27;k.irid=.28;k.scale=.005;
    }
    k.albedo*=1.24-.46*gill(d,species==1?.25:.19,.008);
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float ray=smoothstep(.43,.02,abs(fract(d.x*17.)-.5));
    k.albedo=species==1?vec3(1.,.59,.018):species==2?vec3(1.,.49,.054):
             species==3?vec3(.34,.47,.37):vec3(.68,.63,.35);
    if(species==1 && fin==3) k.albedo=mix(k.albedo,vec3(.028,.038,.046),smoothstep(.19,.78,d.y));
    if(species==0 && fin!=5) k.albedo*=1.-.75*smoothstep(.54,.89,d.y);
    k.albedo*=.77+.35*ray;
    k.trans=.56;k.alpha=(.82+.14*ray)*smoothstep(1.,.87,d.y);
    if(fin==5 || fin==6) k.alpha*=.54;
}
void eyePaint(inout Skin k,float r) {}
)glsl";

SCAN(snapper,"snapper")

inline std::vector<Spec> species() {
    std::vector<Spec> out(4);
    Spec& archer=out[0];
    archer.body={{0,.043f,.019f,.011f},{.08f,.089f,-.045f,.051f},{.20f,.126f,-.119f,.079f},
                 {.42f,.134f,-.147f,.077f},{.58f,.11f,-.097f,.054f},{.715f,.045f,-.045f,.026f},
                 {.803f,.051f,-.047f,.023f}};
    archer.eyeS=.092f; archer.eyeY=.041f; archer.eyeR=.028f;
    archer.dorsal={.46f,.695f,.04f,.108f,.038f,.36f,.31f,.84f};
    archer.anal={.515f,.701f,.035f,.105f,.024f,.34f,.4f,.8f};
    archer.pectoral={.185f,-.046f,.134f,.032f,.58f,.27f};
    archer.pelvic={.323f,-.014f,.104f,.023f,.28f,.47f};
    archer.caudal={.31f,.19f,.215f,1.17f,0};
    archer.amplitude=.79f;
    Spec& mono=out[1];
    mono.body={{0,.014f,-.023f,.011f},{.092f,.097f,-.122f,.043f},{.246f,.197f,-.217f,.074f},
               {.384f,.267f,-.25f,.081f},{.50f,.244f,-.206f,.072f},{.704f,.072f,-.064f,.027f},
               {.791f,.045f,-.048f,.022f}};
    mono.eyeS=.104f; mono.eyeY=.02f;mono.eyeR=.034f;mono.iris={.88f,.81f,.50f};
    mono.dorsal={.30f,.67f,.034f,.157f,.035f,.4f,.33f,.96f};
    mono.anal={.321f,.689f,.04f,.16f,.033f,.36f,.38f,1.16f};
    mono.pectoral={.231f,-.037f,.147f,.046f,.54f,.36f};
    mono.caudal={.301f,.203f,.32f,1.33f,0};
    mono.stiffness=3.3f;mono.amplitude=.74f;
    Spec& snap=out[2];
    snap.body={{0,.012f,-.018f,.009f},{.11f,.081f,-.066f,.044f},{.33f,.125f,-.097f,.064f},
               {.56f,.083f,-.063f,.043f},{.707f,.032f,-.031f,.02f},{.797f,.043f,-.04f,.016f}};
    snap.dorsal={.242f,.69f,.039f,.068f,.022f,.32f,.31f,.95f};
    snap.anal={.532f,.695f,.04f,.074f,.029f,.28f,.61f,.97f};
    snap.pectoral={.17f,-.042f,.12f,.033f,.45f,.36f};
    snap.caudal={.28f,.20f,.42f,1.1f,0};snap.detail=0;snap.rings=21;snap.sides=12;
    snap.scan=scan_snapper; snap.look.live(1.4f,1.5f);
    Spec& cuda=out[3];
    cuda.body={{0,.021f,-.004f,.012f},{.071f,.03f,-.022f,.025f},{.15f,.048f,-.05f,.041f},
               {.31f,.062f,-.061f,.049f},{.45f,.058f,-.05f,.042f},{.66f,.035f,-.03f,.022f},
               {.77f,.019f,-.018f,.014f},{.839f,.022f,-.021f,.013f}};
    cuda.bodyEnd=.839f;cuda.eyeS=.113f;cuda.eyeY=.014f;cuda.eyeR=.015f;
    cuda.dorsal={.355f,.441f,.01f,.066f,.012f,.24f,.41f,.84f};
    cuda.dorsal2={.641f,.742f,.023f,.049f,.017f,.32f,.43f,.76f};
    cuda.anal={.644f,.739f,.019f,.063f,.014f,.29f,.31f,.82f};
    cuda.caudal={.205f,.151f,.51f,1.16f,0};
    cuda.pectoral={.181f,-.024f,.086f,.023f,.39f,.30f};
    cuda.pelvic={.414f,0,.056f,.018f,.34f,.41f};
    cuda.waves=1.f;cuda.amplitude=.62f;cuda.pivot=.42f;
    return out;
}

inline float bottom(float x,float z) {
    return -2.36f+.073f*sinf(x*1.37f-z*.8f)+.097f*cosf(z*1.7f+x*.37f)
                 +.026f*sinf(z*5+x*4)+.18f*ease((z-5)*.21f);
}

struct Lagoon:PropMesh {
    World& world;
    Random rng{73532};
    explicit Lagoon(World& w):world(w) {}
    void blade(V base,V dir,float width,V tint,bool erect) {
        V across=unit(cross(dir,{0,1,0}));
        const int rows=erect?6:5;
        for(int i=0;i<=rows;++i) for(int j=0;j<3;++j) {
            cell(i,j,rows,2);
            float u=j-1.f,t=float(i)/rows,h=sinf(pi*t);
            float d=width*h;
            V p=base+dir*t+across*(d*u);
            p.y+=d*(.44f*u*u+.21f);
            V n=unit(cross(across,dir)+across*(.39f*u));
            add(p,n,tint,erect?4:3,u,t);
        }
    }
    // Tube rings and collision capsules use the same quadratic curve.
    void root(V start,V bend,V end,float radius,float tip,bool near) {
        V wood=mix({.33f,.107f,.044f},{.46f,.193f,.075f},rng());
        auto thickness=[=](float t) {
            return lerpf(radius,tip,t)+radius*(.26f*ease((t-.82f)/.18f)-.13f*sinf(t*pi));
        };
        auto at=[=](float t){return mix(mix(start,bend,t),mix(bend,end,t),t);};
        const size_t first=vertices.size();
        tube(start,bend,end,thickness,near?14:8,near?13:7,wood,1,0,0,rng(0,tau));
        // Cut off level with the water, where the reflection takes over: what
        // stands above slides down its own line to the surface.
        const size_t across=(near?13:7)+1;
        for(size_t j=0;j<across;++j) {
            size_t k=first+j;
            while(k+across<vertices.size() && vertices[k+across].p.y>0) k+=across;
            const V a=vertices[k].p,b=vertices[k+across].p;
            if(a.y<=0 || b.y>0) continue;
            const V edge=mix(a,b,a.y/(a.y-b.y));
            for(size_t i=first+j;i<=k;i+=across) vertices[i].p=edge;
        }
        if(!near) return;
        V a=start;
        for(int i=1;i<=6;++i) {
            V b=at(i/6.f);
            world.capsule(a,b,thickness((i-1)/6.f)+.019f,thickness(i/6.f)+.019f);
            a=b;
        }
        // Fine hanging rootlets branch from the underside of the arch.
        // Their tips trail into the narrow spaces between larger roots.
        if(radius>.104f) {
            Random filaments(unsigned(fabsf(start.x*13591+start.z*5791)));
            float t=filaments(.085f,.36f);
            V origin=at(t);
            for(int i=0;i<4;++i) {
                V along=ring(filaments(0,tau));
                V toe=origin+along*filaments(.05f,.18f)-V{0,filaments(.21f,.61f),0};
                V elbow=mix(origin,toe,.48f)+along*filaments(.03f,.12f);
                float r=filaments(.004f,.014f);
                tube(origin,elbow,toe,[r](float f){return r*(1-.87f*f);},6,5,wood*.68f,1);
                world.capsule(origin,toe,.06f,.023f);
            }
        }
        // Clusters of pale oyster shells along the lower shaded side.
        if(radius>.089f) {
            float h=rng(.46f,.82f),yaw=rng(0,tau);
            for(int k=0;k<17;++k) {
                float t=h+rng(-.091f,.094f);
                V p=at(t)+ring(yaw+rng(-1.2f,1.2f))*thickness(t);
                float r=rng(.014f,.038f);
                boulder(p,{r,r*1.27f,r*.81f},V{.54f,.43f,.31f}*rng(.57f,1.23f),2,rng,4);
            }
        }
    }
    void tree(V trunk,float spread,int roots,bool near) {
        float yaw=rng(0,tau);
        if(near) world.features.push_back({trunk-V{0,1.15f,0},spread*.61f,1.f});
        for(int i=0;i<roots;++i) {
            V dir=ring(yaw+tau*i/roots+rng(-.32f,.32f));
            V base=trunk+dir*(spread*rng(.65f,1.42f));
            base.y=bottom(base.x,base.z)-.13f;
            V start=trunk+dir*rng(.031f,.26f);
            V knee=mix(trunk,base,rng(.83f,1.25f))+ring(yaw+i)*.20f;
            knee.y=-rng(.12f,1.17f);
            float radius=rng(.072f,.171f);
            start.y=.20f+1.5f*radius;
            root(start,knee,base,radius,radius*rng(.32f,.68f),near);
            if(near && i%2==0) {
                world.features.push_back({{base.x,-1.2f,base.z},radius+.07f,.94f});
                V joint=mix(mix(start,knee,.45f),mix(knee,base,.45f),.45f);
                V toe=base+ring(yaw+i)*rng(.51f,1.32f);
                toe.y=bottom(toe.x,toe.z)-.09f;
                root(joint,mix(joint,toe,.63f)+V{0,.36f,0},toe,radius*.6f,radius*.231f,true);
            }
            if(near) for(int k=0;k<9;++k) {
                V p=base+ring(rng(0,tau))*rng(.05f,.31f);
                p.y=bottom(p.x,p.z)-.019f;
                blade(p,ring(rng(0,tau))*.14f+V{0,rng(.105f,.37f),0},rng(.009f,.021f),
                      mix({.12f,.23f,.028f},{.47f,.56f,.061f},rng()),true);
            }
        }
    }
    void build(float half) {
        constexpr int rows=88,cols=177;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float z=-7.f+25.f*i/rows;
            float x=(2.f*j/cols-1)*(13.f+1.59f*std::max(0.f,z));
            V normal=unit({bottom(x-.02f,z)-bottom(x+.02f,z),.04f,bottom(x,z-.02f)-bottom(x,z+.02f)});
            add({x,bottom(x,z),z},normal,{.67f,.53f,.316f},0);
        }
        int scatter=220+int(half*76);
        for(int i=0;i<scatter;++i) {
            float x=rng(-half*1.6f,half*1.6f),z=rng(-2.f,6.f);
            V p={x,bottom(x,z),z};
            if(i%3==0) {
                p.y+=.024f;
                blade(p,ring(rng(0,tau))*rng(.09f,.283f),rng(.023f,.061f),
                    mix({.47f,.082f,.012f},{.97f,.647f,.075f},rng()),false);
            } else {
                float r=rng(.012f,.081f);
                boulder(p,{r,r*.68f,r*.91f},mix({.104f,.068f,.051f},{.69f,.56f,.41f},rng()),2,rng,4);
            }
        }
        float reach=std::max(1.56f,half);
        for(float side:{-1.f,1.f}) {
            tree({side*reach*1.106f,0,side*.29f},std::min(1.53f,reach*.47f),4,true);
            tree({side*(reach*.827f+.21f)+.34f,0,3.26f+side*.58f},std::min(1.86f,reach*.57f),5,true);
            if(half>4.2f) tree({side*half*.34f,0,1.39f+side*.35f},1.27f,4,true);
        }
        for(int i=-6;i<=6;++i) if(abs(i)>1)
            tree({i*2.32f+rng(-.47f,.47f),0,rng(6.38f,10.7f)},rng(.9f,1.8f),5,false);
        for(int i=-11;i<=11;++i)
            tree({i*2.85f,0,rng(12.7f,16.8f)},1.89f,3,false);
    }
};

// Separate the model from the GL passes so it can advance from a fixed
// snapshot at any display rate.
struct Nursery {
    World world;
    std::vector<Explorer> residents;
    Shoal school;
    Camera cam;
    float distance=3,half=3;
    double simulated=0;
    std::vector<V> before;
    struct Bearing {
        V direction{},safe{},escape{};
        float hold=0,blocked=0,retreat=0;
    };
    std::vector<Bearing> bearings;
    std::vector<Headway> watch;    // one for each resident
    static constexpr float step=1.f/60;
    void layout(float aspect) {
        cam.aspect=aspect; cam.fovy=fitFov(48,aspect); cam.far=32;
        distance=std::max(2.89f,1.08f/tanf(.5f*cam.fovy));
        half=cam.halfWidth(distance+.30f);
        float width=half*1.18f+.8f;
        float cone=1.f/sqrtf(1.f+cam.halfWidth(1)*cam.halfWidth(1));
        world.init({-width,-2.75f,-1.84f},{width,.23f,5.43f},.072f,1.12f);
        world.floor(bottom);
        // Keep a body length away from the lens, and stay just under
        // the waterline. Recesses under the arches are open to fish.
        world.shape({-width,-2.75f,-1.84f},{width,.23f,5.43f},[&](V p){
            return std::min({-p.y-.024f,p.z+1.15f,4.72f-p.z,
                             std::min(half*1.05f-.10f-fabsf(p.x),(cam.halfWidth(distance+p.z)-.10f-fabsf(p.x))*cone)});
        });
    }
    void view(double t) {
        float x=std::min(half*.119f,.42f);
        V eye={x*float(sin(.071*t)),float(-1.19+.06*sin(.093*t)),float(-distance+.153*sin(.047*t))};
        cam.look(eye,{.045f*eye.x,float(-1.083+.059*sin(.067*t)),.44f});
    }
    void populate() {
        Random rnd(15432);
        float scale=std::clamp(half*.14f+.66f,.79f,1.07f);
        int bars=std::max(2,int(1.54f*half)),monos=std::max(4,int(2.9f*half));
        for(int i=0;i<bars+monos+1;++i) {
            Explorer e;
            auto& s=e.s;
            int k=s.species=i<bars?0:i<bars+monos?1:3;
            s.size=scale*rnd(.84f,1.14f)*(k==0?.58f:k==1?.483f:.85f);
            s.seed=rnd(); s.phase=rnd(0,tau);
            s.girth=k==0?.43f:k==1?.46f:.49f;
            s.gait.coast=k==3?.63f:.82f;
            s.gait.lean=k==1?.26f:.38f;
            s.maxPitch=k==1?.46f:.27f;
            s.maxTurn=k==3?1.53f:2.18f;
            e.pause=k==3?.08f:k==0?.68f:.37f;
            e.until=25;
            e.speed=rnd(.88f,1.12f)*(k==0?.247f:k==1?.214f:.493f);
            e.low=k==0?.76f:k==1?.133f:.25f;
            e.high=k==0?.95f:k==1?.72f:.75f;
            e.gap=k==3?1.11f:.89f;
            float lane=k==3?0:(2.f*(k==0?i+.5f:i-bars+.5f)/(k==0?bars:monos)-1);
            s.goalTime=rnd(8.f,16.f);
            float best=-1.e6f;
            for(int j=0;j<140;++j) {
                V p={j<90?half*lane+rnd(-.55f,.55f):rnd(-half,half),k==0?rnd(-.58f,-.25f):rnd(-1.91f,-.78f),rnd(-.86f,1.99f)};
                float score=std::min(.18f,world.at(p)-s.size*.715f);
                for(auto& a:residents) score-=.16f*std::max(0.f,.47f-length(a.s.p-p));
                if(score>best) {best=score;s.p=p;}
            }
            s.fwd=ring((i%2?pi:0)+rnd(-.29f,.29f));s.v=s.fwd*e.speed;
            s.goal={lane*half,0,0};
            residents.push_back(e);
        }
        bearings.resize(residents.size()); watch.resize(residents.size());
        for(size_t i=0;i<residents.size();++i) bearings[i].safe=residents[i].s.p;
        school.speed=.276f; school.space=1.34f; school.part=2.3f; school.body=.2f; school.rescue=true;
        int count=std::clamp(int(12+9*half),23,78);
        before.resize(count);
        for(int i=0;i<count;++i) {
            Swimmer s;
            s.species=2;s.size=rnd(.174f,.234f)*scale;s.seed=rnd();
            s.maxTurn=3.23f;s.accel=1.29f;s.phase=rnd(0,tau);
            s.gait.coast=.76f;s.girth=.365f;
            float x=half*(i%2?.56f:-.56f);
            for(int j=0;j<100;++j) {
                s.p={x+rnd(-.77f,.77f),rnd(-1.82f,-1.17f),rnd(-.5f,1.75f)};
                if(world.at(s.p)>s.size*.75f+.02f) break;
            }
            s.fwd=ring((i%2?pi:0)+rnd(-.22f,.22f));
            s.v=s.fwd*school.speed;
            school.fish.push_back(s);
        }
    }
    // In a tight turn keep room for the tip of the swept caudal fin.
    // Slide the last step onto the tangent, falling back to the previous
    // position in a crevice where several roots meet.
    void pass(Swimmer& s,V old,bool leaving) const {
        if(leaving) {world.settle(s,step); return;}
        float room=.69f*s.size+.014f;
        V n;
        float gap=world.at(s.p,&n)-room;
        if(gap<0) {
            s.p=s.p+n*std::min(-gap,.012f);
            const float now=world.at(s.p);
            if(now<room-.003f && now<=world.at(old)+1e-4f) s.p=old;
        }
    }
    // A full-grown visitor needs a wider turning circle than the juveniles.
    // Check the escape routes from a pocket before committing the tail.
    V turnAway(Swimmer& s,V wish,Bearing& course) const {
        float room=.69f*s.size+.014f;
        float space=world.at(s.p)-room;
        float look=.075f+.29f*s.size;
        if(space>look*.44f) course.safe=s.p;
        if(course.retreat>0) {
            course.retreat-=step;
            return course.escape*(s.size*.53f);
        }
        if(space>=look) {course.hold=0; return wish;}
        course.hold-=step;
        if(course.hold<=0) {
            course.hold=.159f;
            float top=-1.e6f;
            V aim=unit(wish);
            for(int i=0;i<12;++i) for(float pitch:{-.27f,0.f,.27f}) {
                V d=unit(ring(i*tau/12)+V{0,pitch,0});
                float gap=world.at(s.p+d*look)-room;
                float free=world.at(s.p+d*(look*.46f))-room;
                float score=.59f*dot(aim,d)+.37f*dot(s.fwd,d)+.33f*dot(d,course.direction)
                           +2.8f*std::min(1.f,std::min(gap,free*2.18f)/look);
                if(score>top) {course.direction=d;top=score;}
            }
        }
        float speed=std::max(length(wish),s.size*.42f);
        return mix(wish,course.direction*speed,ease(1.39f-space/look));
    }
    void advance() {
        for(size_t i=0;i<residents.size();++i) {
            auto& e=residents[i];
            auto& s=e.s;
            auto& course=bearings[i];
            if(simulated>s.goalTime) {
                e.at=-1;
                e.until=simulated+18;
                s.goalTime=simulated+9+9*noise(e.visits+3733);
            }
            V wish=e.wish(world,simulated,[&](const World::Feature& f) {
                float x=f.c.x-s.goal.x;
                return s.species==3?1.f:1.f/(1.f+x*x);
            });
            for(auto& other:residents) if(&other!=&e) wish=wish+giveWay(s,other.s,.435f);
            if(s.species==0) wish.y+=(-.454f-s.p.y)*.66f;
            V old=s.p;
            // One that has got nowhere for a while is led out of its pocket.
            if(watch[i].check(world,s,simulated,e.doing==Explorer::Rest,e.speed,wish)) s.goalTime=simulated;
            const bool leaving=watch[i].leaving();
            s.steer(leaving?wish:turnAway(s,world.guide(s,wish,step),course),step);
            s.move(step); s.animate(step);
            pass(s,old,leaving);
            // If two roots wedge the turning circle, retrace the approach
            // into open water before picking another destination.
            if(length(s.p-old)<step*length(s.v)*.19f) course.blocked+=step;
            else course.blocked=0;
            if(course.blocked>.29f && course.retreat<=0) {
                course.blocked=0;
                course.retreat=2.6f;
                course.escape=unit(course.safe-s.p-s.fwd*.074f);
                s.goalTime=simulated;
            }
        }
        auto& hunter=residents.back().s;
        for(size_t i=0;i<before.size();++i) before[i]=school.fish[i].p;
        school.step(world,step,[&](Swimmer& s,size_t i) {
            V d=s.p-hunter.p;
            float dist=length(d);
            if(dist<.93f && dot(hunter.fwd,d)>0) s.startle(ease(1.42f-dist*1.34f));
            float x=(i%2?.42f:-.42f)*half;
            V drift={.063f*sinf(.31f*simulated+s.seed*4),0,.036f*cosf(.21f*simulated+s.seed*3)};
            V centre={x,-1.34f,.97f};
            V pull=mul(centre-s.p,{.25f,.65f,.38f});
            return drift+pull+unit(d)*(s.fear*1.45f);
        });
        for(size_t i=0;i<before.size();++i) pass(school.fish[i],before[i],school.leaving(i));
        simulated+=step;
    }
};

class Scene {
    Nursery lagoon;
    Pipeline pipe;
    FrameUniforms frame;
    Water water;
    Mirror mirror;
    ShadowMap shadow;
    Shader props,silhouettes;
    FishKit kit;
    GLuint vao=0;
    Batch forest{};
    float night=0,target=0;
    double previous=0;
    void draw(const Shader& shader) {
        shader.use();
        glBindVertexArray(vao);
        forest.draw();
    }
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(2048);
        mirror.init(pipe.W/2,pipe.H/2);
        water.sunAir=unit({-.31f,.84f,.53f});
        water.init(palette,"#define SKY_TREES\n#define MIRROR_TEX");
        props.build(water.env.c_str(),"",lagoonVS,lagoonFS,"lagoon");
        silhouettes.build(water.env.c_str(),"#define SHADOW_PASS",lagoonVS,lagoonFS,"root shadow");
        kit.init(species(),water.env.c_str(),paint);
        lagoon.layout(float(w)/h);
        Lagoon mesh(lagoon.world);
        mesh.build(lagoon.half);
        lagoon.populate();
        vao=mesh.upload();
        forest={0,int(mesh.indices.size())};
        shadow.aim(water.sunWater(),{0,-1.2f,1.9f},lagoon.half*1.19f+1.6f,7,12);
#ifdef REEF_TEST
        fprintf(stderr,"Mangrove: %zu triangles, %zu residents, %zu snappers\n",
                mesh.indices.size()/3,lagoon.residents.size(),lagoon.school.fish.size());
        routes("Mangrove",lagoon.world,lagoon.cam,lagoon.step,[&]{lagoon.advance();},[&](double t) {lagoon.view(t);},[&](auto f) {
            for(auto& e:lagoon.residents) f(e.s);
            for(auto& s:lagoon.school.fish) f(s);
        });
#endif
    }
    void setScale(float s) {
        pipe.setScale(s);
        mirror.init(std::max(1,pipe.W/2),std::max(1,pipe.H/2));
    }
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void render(double t) {
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-dt*.51f,dt*.51f);
        lagoon.view(t);
        auto& cam=lagoon.cam;
        if(t-lagoon.simulated>300) lagoon.simulated=t-lagoon.step;
        while(lagoon.simulated+lagoon.step<=t) lagoon.advance();
        float ahead=float(t-lagoon.simulated);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(water.sunWater(),0,shadow.mat);
        frame.user(0,water.sunAir,0);
        water.drift(frame,t,.75f);
        frame.upload();
        kit.begin(cam,pipe.H);
        for(auto& f:lagoon.residents) kit.add(f.s.species,f.s.instance(ahead));
        for(auto& f:lagoon.school.fish) kit.add(2,f.instance(ahead));
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) draw(silhouettes);
        shadow.beginDynamic();
        kit.draw(true);

        mirror.begin(frame,cam,0,V{.024f,.211f,.219f}*lerpf(1,.088f,night));
        draw(props);
        kit.draw(false,true);
        mirror.end(frame,cam);
        pipe.beginScene();
        draw(props);
        kit.draw(false);
        water.drawBackground(pipe);
        water.drawParticles(pipe,2800);
        water.drawShafts(pipe,shadow);
        Grade g;
        g.exposure=exposure(1.17f,4.28f,night);
        g.bloom=lerpf(.065f,.108f,night);
        g.saturation=lerpf(1.12f,.89f,night);
        g.tint={1.036f,1.f,.97f}; g.contrast=1.053f;
        pipe.present(g,t);
    }
};

} // namespace mangrove
using mangrove::Scene;
