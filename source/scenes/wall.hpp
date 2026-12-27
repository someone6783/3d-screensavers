#pragma once
// Coral Wall. The reef runs along Z. Positive X is inland. The entire
// formation, including the overhang above the glassfish, is a vertical mesh.
#include "coral.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#endif

namespace wall {

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.147,.109,.081);
const vec3 HORIZON=vec3(.006,.074,.26), ABOVE=vec3(.032,.48,.78), BELOW=vec3(.003,.006,.049);
const vec3 GLOW_WIDE=vec3(.04,.32,.40), GLOW_NARROW=vec3(.52,1.25,1.43);
const vec3 AMB_UP=vec3(.48,.59,.69), AMB_SIDE=vec3(.46,.455,.53), AMB_DOWN=vec3(.26,.24,.31);
const vec3 SUN_RGB=vec3(4.3,3.42,2.83), WINDOW_RGB=vec3(.75,.95,1.15);
const vec3 NIGHT_TINT=vec3(.69,.87,1.08);
const float NIGHT_LEVEL=.113, DEPTH_DIM=.049;
const float CAUSTIC_SCALE=.21, CAUSTIC_GAIN=1.1;
const float SURFACE_SCALE=.32, SURFACE_CHOP=.74, MIRROR_GAIN=.7;
const vec3 SNOW_BOX=vec3(19.,11.,21.), SNOW_DRIFT=vec3(-.015,-.009,.04), SNOW_TINT=vec3(.85,.94,1.);
const float SNOW_SIZE=.005;
const float SHAFT_SCALE=.16, SHAFT_RANGE=17.;
const vec3 SHAFT_RGB=vec3(.27,.59,.86);
)glsl";

constexpr auto paint=R"glsl(
vec3 ivory=vec3(1.15,.95,.71), wine=vec3(.39,.022,.005), gold=vec3(1.6,.75,.016);
float line(float x,float w) {return 1.-smoothstep(w*.65,w,abs(x));}
void paintBody(inout Skin k,vec3 p,vec4 d,float seed) {
    float s=d.x,v=d.y,y=p.y;
    if(species==0) {
        // Lionfish: narrow bars between broad wine-red saddles. Those
        // across the cheek run forward through the eye and onto the jaw.
        float phase=10.*s+sin(v*3.+s*26.)*.092+v*(.17-.75*smoothstep(.27,.1,s));
        float bar=abs(fract(phase)-.5);
        vec3 red=mix(wine,vec3(.88,.14,.024),.5+.48*sin(phase*19.));
        k.albedo=mix(ivory,red,max(line(bar,.28),line(bar-.414,.044)));
        k.albedo*=1.-.77*mouthLine(p,d,.151,.012,-.051,.008);
        k.scale=.012;
    } else if(species==1) {
        // Napoleon wrasse. Green vermiculations give way to scalloped
        // turquoise scales behind the gill cover. Two black eye streaks.
        vec2 q=vec2(s,y)*vec2(66.,87.);
        float w=sin(q.y+1.6*sin(q.x*.63)+sin(q.y*.72+q.x)*.89+2.*sin(q.x*.32));
        float cheek=smoothstep(.34,.24,s);
        float loop=cos(q.y*1.8+1.9*cos(q.x*1.52+sin(2.*v))+.77*sin(q.y*.52));
        vec3 base=mix(vec3(.045,.34,.23),vec3(.026,.81,.69),smoothstep(-.41,.36,v));
        base=mix(base,vec3(.18,.43,.135),smoothstep(.36,.98,v));
        k.albedo=mix(base,vec3(.008,.18,.29),mix(smoothstep(.4,1.,loop)*.56,line(w,.54),cheek));
        k.albedo=mix(k.albedo,vec3(.016,.041,.047),smoothstep(.127,.15,s)*smoothstep(.32,.235,s)*
                     max(line(y-.055-.23*(s-.14),.009),line(y-.045+.36*(s-.14),.006)));
        k.albedo=mix(k.albedo,vec3(.53,.37,.18),smoothstep(.088,.046,s)*smoothstep(.018,.011,abs(y+.037)-.009));
        k.albedo*=1.-.94*mouthLine(p,d,.098,-.026,-.046,.008);
        k.scale=.033;k.irid=.55;k.rough=.36;
    } else if(species==2) {
        // Emperor angel. The horizontal gold lines sweep up to the tail.
        float stripe=line(fract(20.*y-3.8*s*s+.75*s)-.5,.24);
        vec3 blue=vec3(.007,.062,.61);
        k.albedo=mix(blue,gold,stripe);
        float a=s+.087*v+.042*v*v;
        if(a<.304) {
            k.albedo=mix(ivory,blue,smoothstep(.17,.20,a));
            k.albedo=mix(k.albedo,vec3(.004,.009,.033),max(line(a-.129,.054),line(a-.255,.04)));
            k.albedo+=vec3(.012,.53,1.)*line(a-.295,.012);
        }
        k.irid=.42;k.scale=.011;
    } else if(species==3) {
        // Pyramid butterfly
        k.albedo=mix(vec3(1.21,1.3,1.24),gold,smoothstep(.24,.268,y+.93*abs(s-.425)));
        k.albedo=mix(k.albedo,vec3(.094,.047,.014),smoothstep(.235,.20,s-.076*v));
        k.silver=.09;
    } else if(species==4) {
        // Anthias. Purple males with a saddle, tangerine females.
        float male=step(.72,seed);
        vec3 orange=mix(vec3(2.08,.132,.003),vec3(2.09,.405,.003),seed);
        k.albedo=mix(vec3(1.67,.60,.12),mix(orange,vec3(1.82,.004,.29),male),smoothstep(-1.,-.41,v));
        k.albedo+=vec3(.05,.18,.54)*line(y-.054+.43*(s-.1),.014)*smoothstep(.34,.2,s);
        k.albedo*=1.-.48*male*line(s-.43,.115)*smoothstep(.2,.36,v);
        k.emit=k.albedo*.31*level();
        k.albedo+=vec3(.48,.079,.001)*line(v-.12,.08);
    } else if(species==5) {
        k.albedo=mix(vec3(.84,.91,.88),vec3(.07,.22,.24),smoothstep(.1,.87,v));
        k.albedo*=1.-.21*line(fract(11.*s+.25*v)-.5,.16)*smoothstep(.1,.7,v);
        k.silver=.66;k.rough=.28;
    } else if(species==6) {
        k.albedo=mix(vec3(.22,.45,.49),ivory,line(v,.21));
        k.silver=.78;k.irid=.61;
        k.emit=vec3(.43,.76,.83)*(.32+.21*sin(seed*95.+TIME*2.7)+.56*line(v,.17))*level();
    } else if(species==7) {
        k.albedo=vec3(.018,.021,.047);
        float blink=smoothstep(-.36,-.09,sin(TIME*rate(4.+2.*seed)+seed*75.)+.45*sin(TIME*1.8));
        float gland=length(vec2(s-.136,2.2*(y+.022)));
        k.emit=vec3(.085,4.1,3.3)*NIGHT*blink*smoothstep(.071,.043,gland);
    } else {
        vec2 net=abs(fract(vec2(s+y,s-y)*10.)-.5);
        k.albedo=mix(ivory,vec3(.84,.029,.006),line(min(net.x,net.y),.122));
    }
    k.emit+=NIGHT*k.albedo*.024;
    k.albedo*=1.18-.49*gill(d,species==1?.291:.22,.009);
    k.albedo*=1.-.66*mouthLine(p,d,.074,0.,-.019,.005);
}
void paintFin(inout Skin k,int fin,vec3 p,vec4 d,float seed) {
    float t=d.y, ray=line(fract(d.x*17.)-.5,.14);
    if(species==0) {
        if(fin==5 || fin==1 || fin==7) {
            float z=t*6.7+.22*sin(d.x*16.)+.18*d.x;
            k.albedo=mix(ivory,mix(wine,vec3(.9,.1,.01),t),smoothstep(.16,.24,abs(fract(z)-.5)));
            if(fin==7) k.alpha=.55;
        } else {
            float dotty=length(fract(vec2(13.*d.x,7.*t+sin(4.*d.x)))-.5);
            k.albedo=mix(ivory,wine,line(dotty,.245));k.alpha=.62+.35*ray;
        }
    } else if(species==1) {
        k.albedo=mix(vec3(.047,.44,.34),vec3(.29,.69,.16),smoothstep(.56,.93,t));
        k.albedo+=vec3(.015,.31,.39)*line(fract(7.*t+.14*sin(d.x*14.))-.5,.18);
    } else if(species==2) {
        k.albedo=fin==4?gold:mix(vec3(.012,.085,.64),gold,line(fract(20.*p.y-3.8*(.36-p.x)*(.36-p.x)+.75*(.36-p.x))-.5,.24));
        k.albedo=mix(k.albedo,vec3(.035,.65,1.),smoothstep(.9,.975,t));
    } else if(species==3) k.albedo=fin==4?ivory:gold;
    else if(species==4) {
        k.albedo=seed<.72?vec3(1.86,.18,.003):vec3(1.53,.008,.21);
        k.emit=k.albedo*.24*level();
        k.albedo+=vec3(.6,.23,.014)*line(t-.93,.06);
    }
    else if(species==8) k.albedo=mix(wine,ivory,ray);
    else k.albedo=species==7?vec3(.035,.05,.11):vec3(.32,.48,.49);
    k.emit+=NIGHT*k.albedo*.021;
    k.trans=.62;k.albedo*=.82+ray*.39;
    if(species!=0) k.alpha=(fin==5?.51:.87)+.12*ray;
}
void eyePaint(inout Skin k,float r) {k.emit+=level()*vec3(.39,.41,.43)*line(r-.32,.035);}
)glsl";

enum Kind {Lion,Wrasse,Emperor,Pyramid,Anthias,Trevally,Glass,Flash,Hawk};

SCAN(lionfish,"lionfish")
SCAN(parrotfish,"parrotfish")
SCAN(anthias,"anthias")
SCAN(giant_trevally,"giant-trevally")

inline std::vector<Spec> species() {
    std::vector<Spec> out(9);
    auto& l=out[Lion];
    l.body={{0,.035f,-.008f,.022f},{.08f,.095f,-.077f,.063f},{.21f,.152f,-.132f,.114f},
            {.34f,.15f,-.135f,.107f},{.53f,.101f,-.084f,.065f},{.69f,.042f,-.035f,.032f},{.785f,.05f,-.042f,.02f}};
    l.bodyEnd=.785f;l.eyeS=.126f;l.eyeY=.056f;l.eyeR=.041f;l.iris={1,.31f,.048f};
    l.dorsal2={.526f,.705f,.062f,.148f,.05f,.4f,.46f,.94f};
    l.anal={.51f,.709f,.076f,.156f,.043f,.33f,.21f,1.13f};
    l.pelvic={.29f,.01f,.297f,.06f,.49f,1.1f};l.caudal={.284f,.206f,-.165f,1.8f,0};
    l.stiffness=3.1f;l.amplitude=.52f;
    l.scan=scan_lionfish;l.look=ScanLook::matt();l.look.tint={1.5f,.85f,.75f};

    auto& w=out[Wrasse];
    w.body={{0,.003f,-.058f,.067f},{.055f,.023f,-.084f,.07f},{.11f,.09f,-.122f,.083f},
            {.142f,.168f,-.139f,.097f},{.21f,.208f,-.174f,.119f},{.32f,.18f,-.189f,.129f},
            {.49f,.156f,-.164f,.116f},{.68f,.084f,-.071f,.052f},{.78f,.055f,-.051f,.031f},{.846f,.071f,-.057f,.02f}};
    w.eyeS=.154f;w.eyeY=.055f;w.bodyEnd=.846f;w.eyeR=.023f;w.iris={.97f,.54f,.064f};
    w.dorsal={.28f,.74f,.023f,.092f,.045f,.72f,.36f,1.15f};
    w.anal={.53f,.733f,.046f,.092f,.036f,.52f,.44f,1.21f};
    w.pectoral={.296f,-.02f,.185f,.098f,.24f,.52f};w.pelvic={.314f,0,.127f,.051f,.14f,.35f};
    w.caudal={.244f,.145f,-.085f,2,0};w.amplitude=.75f;w.rings=53;
    w.scan=scan_parrotfish;w.look.size=.72f;w.look.live(1.5f,1.6f,{.85f,1.05f,1.1f});

    auto& a=out[Emperor];
    a.body={{0,.01f,-.039f,.018f},{.087f,.106f,-.132f,.045f},{.208f,.191f,-.208f,.075f},
            {.36f,.24f,-.231f,.092f},{.53f,.215f,-.219f,.074f},{.686f,.129f,-.116f,.037f},
            {.765f,.054f,-.055f,.024f},{.822f,.057f,-.053f,.019f}};
    a.bodyEnd=.822f;a.eyeS=.109f;a.eyeY=.047f;a.eyeR=.032f;
    a.dorsal={.235f,.703f,.031f,.129f,.082f,.64f,.28f,1.3f};
    a.anal={.371f,.705f,.041f,.137f,.079f,.6f,.35f,1.23f};
    a.pectoral={.247f,-.024f,.165f,.06f,.49f,.3f};a.pelvic={.25f,0,.12f,.041f,.16f,.64f};
    a.caudal={.248f,.17f,-.064f,1.4f,0};a.amplitude=.49f;a.stiffness=3.5f;
    auto& b=out[Pyramid];b=a;
    b.body={{0,.011f,-.019f,.012f},{.101f,.097f,-.123f,.045f},{.30f,.263f,-.244f,.082f},
            {.45f,.302f,-.287f,.085f},{.57f,.243f,-.246f,.06f},{.754f,.059f,-.055f,.021f},{.822f,.055f,-.052f,.019f}};
    b.dorsal={.304f,.705f,.032f,.124f,.052f,.47f,.41f,1.09f};b.anal=b.dorsal;
    b.detail=0;b.rings=21;b.sides=14;
    auto& s=out[Anthias];
    s.body={{0,.026f,-.02f,.014f},{.124f,.097f,-.078f,.062f},{.31f,.138f,-.122f,.08f},
            {.58f,.088f,-.075f,.054f},{.71f,.031f,-.031f,.02f},{.778f,.04f,-.039f,.019f}};
    s.bodyEnd=.778f;s.eyeR=.036f;s.eyeS=.106f;s.eyeY=.031f;
    s.dorsal={.218f,.658f,.05f,.123f,.032f,.23f,.29f,1.13f,.36f};
    s.anal={.459f,.677f,.054f,.106f,.028f,.38f,.38f,1.f};
    s.pectoral={.19f,-.028f,.144f,.045f,.46f,.39f};s.caudal={.382f,.222f,.51f,.77f,0};
    s.detail=0;s.rings=15;s.sides=10;
    s.scan=scan_anthias; s.look.live(1.9f,1.45f,{1.4f,.9f,.7f});
    auto& t=out[Trevally];
    t.body={{0,.014f,-.014f,.01f},{.13f,.092f,-.072f,.051f},{.32f,.125f,-.123f,.069f},
            {.49f,.101f,-.099f,.056f},{.69f,.025f,-.022f,.019f},{.79f,.019f,-.017f,.014f}};
    t.dorsal={.26f,.368f,.029f,.076f,.021f,.29f,.56f,.85f};
    t.dorsal2={.381f,.675f,.045f,.156f,.013f,.12f,.27f,1.03f,.32f};
    t.anal={.434f,.675f,.05f,.113f,.014f,.12f,.41f,1.08f,.31f};
    t.pectoral={.207f,-.013f,.244f,.041f,.44f,.26f};t.caudal={.344f,.203f,.72f,.87f,0};
    t.detail=0;t.rings=23;t.sides=14;
    t.scan=scan_giant_trevally;t.look=ScanLook::silvery();t.look.live(1.6f,1.2f);
    out[Glass]=s;out[Glass].scan=nullptr;out[Flash]=out[Glass];out[Flash].eyeR=.05f;
    auto& h=out[Hawk];h=out[Glass];h.detail=1;h.rings=34;h.sides=16;
    h.body={{0,.016f,-.013f,.012f},{.17f,.025f,-.044f,.031f},{.24f,.098f,-.079f,.06f},
            {.36f,.119f,-.117f,.086f},{.69f,.038f,-.034f,.026f},{.778f,.032f,-.035f,.019f}};
    h.eyeS=.237f;h.eyeY=.042f;h.caudal={.21f,.205f,-.1f,1,0};
    h.pectoral={.33f,-.05f,.174f,.055f,1.2f,1.f};
    return out;
}

// Lionfish are first in FishKit's instance stream. Reuse that stream and
// shader so each spine and ribbon follows exactly the same curved backbone.
struct Plumes:FishBuilder {
    GLuint vao=0;
    Batch batch{};
    void init(const Spec& lion) {
        sp=&lion;
        for(int i=0;i<13;++i) {
            float u=i/12.f,s=.196f+.346f*u,h=.119f+.162f*sinf(.52f+pi*u*.84f);
            V a={x(s),slice(s).top*.94f,0}, dir=unit({.224f-1.31f*u,1,.08f*sinf(i*2.f)});
            V b=a+dir*h;
            unsigned start=vertices.size();
            rod(a,mix(a,b,.55f)+V{.019f,0,0},b,.009f,.0008f,DorsalFin,7,6);
            for(size_t k=start;k<vertices.size();++k) {
                auto& v=vertices[k];v.v=v.u;v.u=u;v.ray=v.p-a;
            }
        }
        for(float side:{-1.f,1.f}) {
            // Fleshy cirri on the brow and lower jaw.
            for(int j=0;j<3;++j) {
                V a={x(.12f-.032f*j),j==0?.083f:-.058f,side*(j==0?.058f:.042f)};
                V b=a+V{j==0?-.024f:.054f,j==0?.128f:-.095f+.017f*j,.039f*side};
                rod(a,mix(a,b,.5f)+V{.027f,0,0},b,.011f,.001f,Adipose,7,5);
            }
            // Fourteen cupped rays per wing. The web ends partway along
            // each ray, leaving a striped, tapered pennant with a free tip.
            constexpr int rays=14,rows=11,cols=6;
            for(int i=0;i<rays;++i) for(int j=0;j<=rows;++j) for(int k=0;k<=cols;++k) {
                cell(j,k,rows,cols);
                float t=j/float(rows),w=2.f*k/cols-1;
                float u=(i+.5f+.5f*w*(1-.56f*step01(.29f,.54f,t))*(1-.98f*step01(.82f,1,t)))/rays;
                float a=.68f-2.05f*u;
                float r=(.455f+.112f*sinf(u*pi)+.016f*sinf(i*7.f))*t;
                V root={x(.215f+.061f*u),.026f-.111f*u,side*(.09f-.02f*u)};
                V dir=unit({-.86f*cosf(a)-.15f*t,sinf(a)-.16f*t,side*(.46f+.38f*u+.11f*w*w)});
                V off=dir*r;
                V n=unit({.54f*cosf(a)+.19f*w,-.6f*sinf(a)+.21f*w,side});
                add(root+off,n,u,t,Pectoral,t,off);
            }
        }
        vao=upload();batch={0,int(indices.size())};
        for(int k=4;k<4+FishInstance::slots;++k) {glEnableVertexAttribArray(k);glVertexAttribDivisor(k,1);}
        glBindVertexArray(0);
        vertices.clear();indices.clear();
    }
    void draw(FishKit& kit,bool shadow) {
        if(kit.scanned(Lion)) return;
        kit.use(Lion,shadow);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,kit.inst);
        for(int k=0;k<FishInstance::slots;++k) glVertexAttribPointer(4+k,4,GL_FLOAT,GL_FALSE,sizeof(FishInstance),reinterpret_cast<void*>(k*16));
        if(!shadow) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        batch.draw(2);
        if(!shadow) glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glBindVertexArray(0);
    }
};

constexpr auto reefVS=R"glsl(
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 albedo;
layout(location=3) in vec4 param;
out vec3 p,n,c,sun,scatter,through;
out vec2 uv;
flat out int m;
void main(){
    m=int(albedo.w+.5); p=pos;n=normal;c=albedo.rgb;uv=param.yz;
    if(m==4) p.z+=param.x*(sin(.81*TIME+p.y+param.w)+.35*sin(1.26*TIME+p.x));
    if(m==7) p+=normal*(param.x*NIGHT);
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
    // Light and the water between camera and reef vary slowly compared
    // with the relief. Only the shadow edge needs a per-pixel lookup.
    vec3 d=p-camPos.xyz;
    through=exp(-SIGMA*length(d));
    scatter=waterTint(normalize(d),camPos.y)*(1.-through);
    sun=sunLight(p);
#endif
}
)glsl";
constexpr auto reefFS=R"glsl(
in vec3 p,n,c,sun,scatter,through;
in vec2 uv;
flat in int m;
#ifdef SHADOW_PASS
void main(){}
#else
out vec4 pixel;
void main(){
    vec3 N=normalize(n),base=c,v=normalize(camPos.xyz-p);
    if(dot(N,v)<0.) N=-N;
    // Three projections keep the grain on both the cliff and the
    // almost horizontal undercuts. The packed tile includes the pore rims.
    float lod=max(0.,log2(length(camPos.xyz-p)*1260.*TANFOV/clipInfo.w));
    vec4 grain=textureLod(detailTex,p.xy*.91,lod);
    if(m==1) {
        vec4 rock=textureLod(detailTex,p.yz*.91,lod);
        vec4 shelf=textureLod(detailTex,p.zx*.91,lod);
        vec3 w=N*N; w*=w; w/=dot(w,vec3(1.));
        vec4 g=rock*w.x+shelf*w.y+grain*w.z;
        // Growth comes and goes over a metre or so, and its edges are frayed.
        vec4 wide=texture(noiseTex,p*.33+.17),fray=texture(noiseTex,p*2.9);
        float turf=smoothstep(.55,.70,g.r+.12*N.y+.62*(wide.r-.5)+.30*(fray.g-.5));
        float pink=smoothstep(.52,.63,g.g+.78*(wide.g-.52)+.42*(fray.r-.5));
        vec3 crust=mix(vec3(.41,.045,.15),vec3(.96,.33,.48),g.b);
        crust=mix(crust,mix(vec3(.30,.085,.26),vec3(.62,.36,.60),g.b),smoothstep(.45,.58,wide.b));
        crust=mix(crust,mix(vec3(.46,.12,.035),vec3(.88,.47,.25),g.b),.8*smoothstep(.55,.66,wide.a));
        base=mix(base,vec3(.23,.234,.084)*(.7+.6*fray.b),turf);
        base=mix(base,crust,.9*pink);
        base*=.24+1.61*g.b;
        N=normalize(N+vec3(grain.a-.5,shelf.a-.5,rock.a-.5)*1.52);
    } else if(m==3) {
        float rib=sin(uv.y*100.531+1.3*grain.g+uv.x*2.5);
        base*=.42+grain.b+.135*rib;
        N=normalize(N+(.5-grain.abg)*.54);
    } else {
        base*=.44+.74*grain.b+.38*uv.x;
        N=normalize(N+(.5-grain.abg)*.38);
    }
    float light=dot(N,sunDir.xyz);
    vec3 sc=(lightMat*vec4(p,1.)).xyz*.5+.5;
    float vis=all(lessThan(abs(sc-.5),vec3(.5)))?texture(shadowTex,sc-vec3(0,0,.0013)):1.;
    vec3 sh=sun*vis;
    vec3 fill=vec3(.41,.289,.211)*level()*(.25+.75*max(dot(N,v),0.));
    vec3 col=base*(ambientLight(N,p)+fill+sh*(max(light,0.)+(m==4?.57:.045)*max(-light,0.)));
    if(m==1) col*=1.-.965*uv.y;
    if(m==7) col+=vec3(.39,.105,.002)*NIGHT*uv.x;
    pixel=vec4((col*through+scatter)*(m==1?1.-.55*uv.y:1.),1.);
}
#endif
)glsl";

// The cave and two projecting shelves are part of the same continuous rock.
inline float face(float y,float z) {
    float h=y+5.42f, q=z-.71f;
    // Broken edges, where slabs have dropped out of the roof.
    h+=.36f*(valueNoise(z*2.3f,y*1.1f,771)-.5f)+.13f*(valueNoise(z*6.1f,y*3,78)-.5f);
    q+=.62f*(valueNoise(y*2.6f,z*.9f,519)-.5f);
    float recess=1.37f*ease(1.37f-2.1f*h*h-.65f*q*q);
    float ledge=.56f*ease(1.34f-5.1f*(fabsf(h)-.92f)*(fabsf(h)-.92f)-.23f*q*q);
    return 2.94f+.195f*h-.115f*z+.38f*sinf(z*1.42f+.39f*y)
         +.68f*(valueNoise(y*1.29f,z*.82f,3412)-.5f)+.26f*(valueNoise(y*4,z*3,425)-.5f)+recess-ledge;
}

struct Cliff:Garden {
    V perch{};
    float edge; // how far to the side the picture reaches, per metre of depth
    Cliff(World& w,float side):Garden(w,94601),edge(side) {}
    // Bifurcating, largely planar polyps with slight twists between
    // neighbouring branches. Bound the whole swaying colony on each axis.
    void fork(V a,V axis,V tangent,float len,float r,int depth,V color,float bend,float seed,bool bush) {
        V b=a+axis*len;
        float f=bend+len*.039f;
        tube(a,mix(a,b,.5f)+tangent*rnd(-.12f,.12f)*len,b,[&](float t){return r*(1-.4f*t);},
             depth>1?2:1,depth>2?5:3,color,SeaFan,bend,f,seed);
        if(!depth) return;
        int count=depth>=5?3:2;
        for(int i=0;i<count;++i) {
            float angle=(i-(count-1)*.5f)*(count==3?.65f:.86f)+rnd(-.22f,.22f);
            V d=unit(axis*cosf(angle)+tangent*sinf(angle)+V{-.078f,.104f,rnd(-.08f,.08f)});
            V side=unit(tangent-d*dot(tangent,d));
            if(bush) side=rotate(side,d,rnd(-1.6f,1.6f));
            fork(b,d,side,len*rnd(.74f,.94f),r*.744f,depth-1,color*1.062f,f,seed,bush);
        }
    }
    void colony(V a,float size,int depth,V c,float yaw,bool bush=false) {
        size_t start=vertices.size();
        V flat=ring(pi+yaw);
        V dir=unit(flat+V{0,rnd(.28f,.93f),0});
        fork(a,dir,unit(cross(cross(dir,{0,1,0}),dir)),size*.224f,size*.021f,depth,c,0,rnd(0,tau),bush);
        enclose(start,.062f*size);
    }
    void enclose(size_t start,float margin) {
        V lo=vertices[start].p,hi=lo;
        for(size_t k=start;k<vertices.size();++k) {
            V p=vertices[k].p;
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        }
        world.box((lo+hi)*.5f,(hi-lo)*.5f+V{margin,margin,margin},{1,0,0},{0,1,0},{0,0,1});
    }
    void tubes(V a,float h,bool barrel) {
        size_t start=vertices.size();
        bool near=a.z<2.5f && fabsf(a.y+5.35f)<2.25f;
        int count=barrel?1:near?5:3;
        V c=barrel?V{.76f,.133f,.044f}:V{1.65f,.69f,.009f};
        for(int k=0;k<count;++k) {
            // A shared holdfast and diverging necks. Turn the mouths
            // towards open water and roll a pale lip into the central bore.
            float angle=1.47f*k+.22f;
            float y=k?sinf(angle):0, z=k?cosf(angle):0;
            float l=h*(k?rnd(.57f,.9f):1.04f),r=h*(barrel?.39f:rnd(.102f,.127f));
            V axis=unit({-1,.62f+.41f*y,-.67f+.45f*z});
            V foot=a+V{-.06f,.075f*y,.096f*z}*h;
            size_t rim=vertices.size();
            int n=near?24:10;
            V tint=c*rnd(.86f,1.18f);
            lathe(foot,axis,{{r*.66f,-.4f*l},{r*.91f,.24f*l},{1.09f*r,.53f*l},{r,.78f*l},
                  {.93f*r,l-.17f*r},{.91f*r,l-.05f*r},{.84f*r,l},{.71f*r,l-.02f*r},
                  {.67f*r,l-.09f*r},{.66f*r,l-.26f*r},{.51f*r,l-.86f*r},{0,l-1.33f*r}},n,tint,Sponge,.082f);
            for(size_t j=rim;j<vertices.size();++j) {
                int row=int(j-rim)/(n+1);
                auto& v=vertices[j];
                float g=tau*v.a2;
                float rib=sinf(g*(near?12:4)+.53f)*.043f;
                if(row<6) v.p=v.p+v.n*(r*rib);
                if(row>=4) v.p=v.p+axis*(r*.085f*sinf(g*3+k));
                float lit[]={.24f,.48f,.76f,.88f,1,1.12f,1.32f,1.24f,.61f,.22f,.012f,.008f};
                float shade=lit[row]*(1+rib*4);
                v.r*=shade;v.g*=shade;v.b*=shade;
                if(row==6 || row==7) {v.g+=.16f;v.b+=.1f;}
            }
        }
        enclose(start,.018f);
    }
    // Nephtheid soft coral: a succulent trunk, bent secondary branches,
    // sprays of branchlets and feathery eight-lobed polyps at their tips.
    void tree(V a,float h,V color,bool near) {
        size_t start=vertices.size();
        float phase=rnd(0,tau);
        V axis=unit({-1,rnd(.4f,.97f),rnd(-.69f,.12f)});
        V u=unit(cross(axis,{0,1,0})),v=cross(axis,u);
        V root=a+axis*(h*.37f);
        tube(a,mix(a,root,.5f)-V{0,.082f*h,0},root,[&](float t){return (.108f-.039f*t)*h;},
             near?4:2,near?9:5,color*.63f,SeaFan,0,.006f,phase);
        for(int j=0;j<(near?7:5);++j) {
            float ang=j*2.39996f;
            V radial=u*cosf(ang)+v*sinf(ang);
            V dir=unit(axis+radial*(j?rnd(.62f,1.42f):0)+V{0,.41f,0});
            V elbow=root+dir*h*rnd(.185f,.34f);
            tube(root,mix(root,elbow,.5f)+radial*h*.064f,elbow,[&](float t){return h*(.061f-.024f*t);},
                 near?3:1,near?6:4,color*.89f,SeaFan,.006f,.015f,phase);
            for(int i=0;i<(near?5:3);++i) {
                float g=i*2.4f+ang;
                V e=unit(dir+(u*cosf(g)+v*sinf(g))*.77f);
                V tip=elbow+e*(h*rnd(.115f,.212f));
                V pink=mix(color,{1.54f,.63f,.88f},rnd(.05f,.36f));
                tube(elbow,mix(elbow,tip,.59f)+e*h*.024f,tip,[&](float t){return h*(.025f+.015f*t);},
                     1,near?5:4,pink,SeaFan,.015f,.023f,phase);
                V x=unit(cross(e,fabsf(e.x)>.85f?V{0,1,0}:V{1,0,0})),y=cross(e,x);
                // Stagger the petals on a hemisphere. Their shared centre
                // is below the rim, so the crown has depth from the side.
                for(int b=0;b<(near?9:1);++b) {
                    float f=b*2.4f;
                    V d=unit(e+(x*cosf(f)+y*sinf(f))*(b*.29f));
                    V side=unit(cross(d,x)),across=cross(d,side);
                    V p=tip+d*(b?.043f*h:.035f*h);
                    V c=pink*rnd(.74f,1.23f);
                    int n=near?8:6;
                    unsigned base=vertices.size();
                    add(tip,d,c*.57f,SeaFan,.023f,.63f,0,phase);
                    for(int k=0;k<2*n;++k) {
                        float q=pi*k/n;
                        V ray=side*cosf(q)+across*sinf(q);
                        V end=p+ray*h*(k%2?.019f:.044f)+d*h*(k%2?0:rnd(.007f,.042f));
                        add(end,d+ray,c*(k%2?.94f:1.46f),SeaFan,.023f,1,0,phase);
                        indices.insert(indices.end(),{base,base+1u+unsigned(k),base+1u+unsigned((k+1)%(2*n))});
                    }
                }
            }
        }
        enclose(start,.033f);
    }
    void cups(V a) {
        size_t start=vertices.size();
        for(int j=0;j<9;++j) {
            float g=j*2.4f;
            V dir=unit({-1,.78f*cosf(g),.81f*sinf(g)}),p=a+dir*rnd(.038f,.125f);
            lathe(p,dir,{{.027f,-.117f},{.046f,.043f},{.039f,.048f},{0,.013f}},7,{1.29f,.16f,.009f},Sponge);
            V u=unit(cross(dir,{0,1,0})),v=cross(dir,u);
            for(int k=0;k<8;++k) {
                V d=u*cosf(k*tau/8)+v*sinf(k*tau/8);
                V b=p+dir*.038f+d*.032f;
                size_t tip=vertices.size();
                tube(b,b+dir*.006f,b+d*.009f+dir*.012f,[](float t){return .008f*(1-.68f*t);},1,3,{1.7f,.55f,.025f},7,0,.054f);
                for(size_t i=tip;i<vertices.size();++i) vertices[i].n=unit(dir+d*.97f);
            }
        }
        enclose(start,.06f);
    }
    void build() {
        // Detail concentrates near the cave. Bake the same face into the
        // grid, allowing for unresolved ridges between mesh and grid samples.
        world.shape({-1,-11,-4},{6,0,18},[](V p){
            float gap=face(p.y,p.z)-p.x-.108f;
            // The arch is steep near its lip. Include the edges of the
            // adjacent shelves in the clearance sampled by a turning fish.
            if(p.z>-.94f && p.z<2.38f && fabsf(p.y+5.42f)<1.18f && p.x>1.26f) {
                for(float sign:{-1.f,1.f}) {
                    gap=std::min(gap,face(p.y+sign*.182f,p.z)-p.x);
                    gap=std::min(gap,face(p.y,p.z+sign*.153f)-p.x);
                }
            }
            return .62f*gap;
        });
        auto foot=[](float y,float z){return V{face(y,z)+.064f,y,z};};
        V vermilion={1.38f,.054f,.012f}, orange={1.28f,.245f,.017f};
        V a=foot(-6.39f,.08f);
        size_t first=vertices.size();
        colony(a,1.07f,7,vermilion,-.13f);
        float best=1.e6f;
        for(size_t k=first;k<vertices.size();++k) {
            V p=vertices[k].p;
            float q=length(p-a-V{-.73f,.37f,-.21f});
            if(q<best) {best=q;perch=p+V{-.027f,.028f,-.042f};}
        }
        colony(foot(-4.09f,1.47f),1.21f,7,orange,.32f);
        colony(foot(-5.91f,3.7f),1.74f,6,vermilion,-.54f);
        colony(foot(-4.75f,5.57f),1.7f,6,orange,.31f);
        cups(foot(-4.69f,.67f));cups(foot(-6.29f,1.12f));
        tubes(foot(-4.36f,-.27f),.69f,false);tubes(foot(-6.59f,1.75f),.81f,true);
        for(int i=0;i<156;++i) {
            float z=rnd(-1.91f,14.6f),y=rnd(-9.8f,-.73f);
            if(z<2.36f && z>-.85f && fabsf(y+5.4f)<1.08f) continue;
            V p=foot(y,z);
            float r=rnd(.23f,.77f)*(z>6?1.72f:1);
            if(i%9==0) colony(p,1.31f*r,5,i%2?orange:vermilion,rnd(-.93f,.9f));
            else if(i%6==0) colony(p,r,4,{.051f,.023f,.074f},0,true);
            else if(i%4==0) tubes(p,r,i%8==0);
            else if(i%5==0 && z<6) cups(p);
            else if(i%3==0) {
                V radius={.63f*r,r*.68f,r};
                boulder(p,radius,{.26f,.135f,.141f},ReefRock,rnd,6,1.4f,4);
                world.ellipsoid(p,radius*1.46f);
            } else {
                V color=mix({.35f,.06f,.58f},{1.01f,.195f,.42f},rnd());
                tree(p,r,color,false);
            }
        }
        // Foreground colonies frame the entrance without covering the
        // retreat route into the cave.
        colony(foot(-5.92f,-1.09f),.77f,6,{.85f,.098f,.31f},.72f);
        tree(foot(-4.13f,-.89f),.51f,{.57f,.051f,.82f},true);
        tree(foot(-4.49f,.54f),.38f,{1.14f,.071f,.32f},true);
        tree(foot(-6.21f,-.58f),.45f,{.52f,.037f,.76f},true);
        tree(foot(-6.1f,1.43f),.54f,{.94f,.089f,.48f},true);
        tree(foot(-3.94f,2.8f),.67f,{.74f,.074f,.65f},true);
        cups(foot(-4.55f,-.68f));cups(foot(-6.13f,.92f));
        // Wide desktops look along the wall beside the camera as well.
        const float nearest=std::max(-2.8f,-3.9f+2.9f/tanf(std::min(1.5f,atanf(edge)+.2f)));
        std::vector<V> taken;
        for(int i=0,k=0;i<900 && nearest<-1.4f;++i) {
            float z=rnd(nearest,-.86f),y=-5.10f+rnd(-1.f,1.f)*(.40f+.43f*(z+2.8f));
            V p=foot(y,z);
            bool room=true;
            for(V q:taken) room=room && length(p-q)>.31f;
            if(!room) continue;
            taken.push_back(p);
            const float r=rnd(.24f,.46f)*(z<-1.9f?.8f:1.f);
            switch(k++%8) {
                case 0: tubes(p,1.1f*r,false); break;
                case 1: tree(p,1.05f*r,mix({.52f,.045f,.77f},{1.08f,.09f,.36f},rnd()),true); break;
                case 2: colony(p,1.7f*r,6,k%3?orange:vermilion,rnd(-.6f,.7f)); break;
                case 3: cups(p); break;
                case 4: tree(p,.9f*r,{.95f,.16f,.45f},true); break;
                case 5: colony(p,1.15f*r,4,{.76f,.52f,.12f},rnd(-.4f,.4f),true); break;
                case 6: tubes(p,.9f*r,true); break;
                default: cups(p); tree(foot(y+.14f,z+.11f),.7f*r,{.58f,.06f,.83f},true);
            }
        }
        // Knobs of encrusting coral following the local slope.
        const int near=nearest<-1.4f?90:0;
        for(int j=0;j<109+near;++j) {
            float y=rnd(-7.26f,-3.19f),z=rnd(-1.41f,3.86f);
            if(j>=109) {z=rnd(nearest,-1.f); y=-5.1f+rnd(-1.f,1.f)*(.45f+.45f*(z+2.8f));}
            if(fabsf(y+5.4f)<.63f && z>-.67f && z<2.16f) continue;
            V c=mix({.98f,.26f,.23f},{.59f,.082f,.53f},rnd());
            size_t from=vertices.size();
            for(int k=0;k<5;++k) {
                float g=2.4f*k,r=rnd(.021f,.062f);
                V p=foot(y+.041f*k*sinf(g),z+.049f*k*cosf(g))-V{.073f,0,0};
                lathe(p,unit({-1,rnd(-.55f,.65f),rnd(-.34f,.74f)}),
                      {{.79f*r,-r},{r,.12f*r},{.75f*r,.61f*r},{0,.84f*r}},6,c*rnd(.67f,1.24f),StonyCoral,.19f);
            }
            enclose(from,.009f);
        }
        const int rows=167,cols=114;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float z=-3.8f+.073f*i+.0039f*std::max(0,i-82)*std::max(0,i-82);
            float y=-.12f-.079f*j-.019f*std::max(0,j-91)*std::max(0,j-91);
            float x=face(y,z);
            V n={-.13f,face(y+.065f,z)-face(y-.065f,z),face(y,z+.065f)-face(y,z-.065f)};
            float shade=.71f+.63f*valueNoise(y*2.1f,z*1.7f,852);
            // The light fails gradually with the distance into the cave.
            float h=y+5.42f,q=z-.71f;
            float cave=ease(2.1f-1.9f*h*h-.58f*q*q)*step01(2.86f,4.06f,x);
            shade*=1-.52f*ease(x-3.f);
            add({x,y,z},n,mix({.22f,.092f,.1f},{.44f,.29f,.28f},rnd())*shade,ReefRock,0,0,cave);
        }
    }
};

struct Drop {
    Camera cam;
    World world;
    Random dice{682197};
    std::vector<Swimmer> fish;
    Swimmer hawk;
    struct Track {V from{},escape{};float age=0,retreat=0;};
    std::vector<Track> tracks;
    float wide=1,hunt=0;
    double clock=0,meeting=22;
    static constexpr float step=1.f/50;
    int leaders=0;
    void view(double t) {
        V eye={float(.15*sin(.095*t)),float(-5.14+.156*sin(.071*t)),float(-3.68+.48*sin(.061*t))};
        cam.look(eye,{.75f+float(.19*sin(.056*t)),float(-5.01+.112*sin(.086*t)),.32f});
    }
    void layout(float aspect) {
        cam.aspect=aspect;cam.fovy=fitFov(47,aspect);cam.far=54;
        wide=std::clamp(cam.halfWidth(1)/.78f,.67f,1.72f);
        world.init({-7.8f,-10,-3.3f},{5.1f,-.2f,16.8f},.115f,1.21f);
    }
    void stock(V perch) {
        auto add=[&](int species,V p,float size,float speed,float angle) {
            Swimmer s;
            s.p=p;s.size=size;s.species=species;s.seed=dice();s.phase=dice(0,tau);
            s.fwd=ring(angle);s.v=s.fwd*speed;s.cruise=speed;
            s.gait.coast=species==Lion?0:.56f;
            s.gait.supple=species==Lion?.19f:.6f;
            s.gait.fly=species==Wrasse?2.f:species==Emperor || species==Pyramid?1.4f:0;
            s.gait.lean=.18f;s.girth=species==Lion?.58f:.37f;
            s.maxPitch=species<=Pyramid?.39f:.68f;
            s.maxTurn=species==Lion?.87f:species==Wrasse?.79f:species<=Pyramid?1.64f:3.09f;
            s.accel=species<=Pyramid?.37f:1.78f;
            if(species!=Trevally && species!=Hawk) {
                float best=-1e6f;
                for(int j=0;j<68;++j) {
                    V a=j?p+dice.onSphere()*(.06f*j):p;
                    float merit=std::min(.11f,world.at(a)-.775f*size-.061f)-length(a-p)*.265f;
                    for(auto& r:fish) merit-=std::max(0.f,.57f*(r.size+size)-length(a-r.p));
                    if(merit>best) {s.p=a;best=merit;}
                    if(merit>.105f) break;
                }
            }
            fish.push_back(s);
        };
        add(Lion,{.67f,-5.51f,-.65f},.82f,.148f,pi+.19f);
        add(Lion,{1.01f,-5.28f,1.36f},.74f,.137f,pi-.54f);
        add(Wrasse,{-.91f*wide,-4.91f,.62f},1.52f,.31f,.19f);
        add(Emperor,{-.17f,-4.23f,-.09f},.69f,.19f,pi+.29f);
        add(Emperor,{-.68f,-5.85f,.63f},.59f,.17f,pi-.28f);
        add(Emperor,{1.17f,-5.86f,2.96f},.56f,.22f,pi+.25f);
        for(int i=0;i<6+int(6*wide);++i)
            add(Pyramid,{-dice(.36f,2.87f)*wide,dice(-6.48f,-3.66f),dice(.96f,5.77f)},dice(.34f,.54f),dice(.13f,.248f),i%3?.19f:3.1f);
        leaders=int(fish.size());
        for(int i=0;i<74+int(41*wide);++i) {
            bool near=i%5==0;
            V p={dice(-1.94f*wide,1.12f),dice(-6.33f,-3.47f),near?dice(-1.05f,.48f):dice(.08f,5.3f)};
            add(Anthias,p,near?dice(.219f,.325f):dice(.163f,.257f),dice(.198f,.34f),pi+dice(-.62f,.62f));
        }
        for(int i=0;i<27;++i) add(Glass,dice.inBox({2.11f,-5.62f,.05f},{2.88f,-5.2f,1.04f}),dice(.111f,.164f),.19f,pi);
        for(int i=0;i<12;++i) add(Flash,dice.inBox({2.28f,-5.84f,.12f},{3.29f,-5.04f,1.26f}),dice(.158f,.206f),.146f,pi);
        for(int i=0;i<12;++i) add(Trevally,{},dice(.87f,1.23f),1.15f,pi);
        add(Hawk,perch,.294f,0,pi+.15f);hawk=fish.back();fish.pop_back();
        tracks.resize(fish.size());
        for(size_t i=0;i<fish.size();++i) tracks[i].from=fish[i].p;
        patrol(0);
    }
    // A long staggered file arcs in from deep water. Varying current
    // changes the interval between passes and the depth of the turn.
    float patrol(float t) {
        float a=.094f*t-1.26f+.27f*sinf(t*.037f);
        float speed=.094f+.00999f*cosf(t*.037f);
        for(int i=0;i<12;++i) {
            auto& s=fish[fish.size()-1-i];
            float k=a-.098f*i;
            // Two lanes, so that they stay clear of each other in the turns.
            const float lane=(i%2?-.42f:.42f)+.22f*s.seed;
            s.p={-10.3f+(6.97f+lane)*cosf(k),-4.51f+.39f*sinf(3*k)+.38f*(i%3),4.41f-(13+lane)*sinf(k)};
            s.v=V{-6.97f*sinf(k),1.17f*cosf(3*k),-13*cosf(k)}*speed;
            if(!t) s.fwd=unit(s.v);
            s.animate(step);
        }
        return a-tau*floorf(a/tau+.5f);
    }
    V destination(Swimmer& s,int i,float t,float phase) {
        float u=s.seed*31.6f;
        if(s.species==Lion) {
            float side=i?1.f:-1.f;
            V p={.18f+.6f*cosf(t*.27f+side*.61f),-5.21f+side*.11f+.19f*sinf(.19f*t+u),
                 .45f+side*1.39f+.19f*sinf(t*.19f+side)};
            // Flank the red fan, coming up on opposite sides to corner
            // the shoal. Stay outside the sweep of its outermost twigs.
            V post=i?V{1.47f,-5.01f,1.1f}:V{1.67f,-5.25f,-.81f};
            return mix(p,post,hunt)-s.p;
        }
        if(s.species==Glass || s.species==Flash) {
            float flee=step01(.72f,.99f,hunt);
            V home={s.species==Glass?2.32f+1.14f*flee:3.29f,-5.41f,s.species==Glass?.48f:.82f};
            home=home+V{.39f*sinf(.73f*t+u),.223f*sinf(t+u*2),.39f*cosf(.75f*t+u)};
            return (home-s.p)*1.37f;
        }
        if(s.species==Anthias) {
            // Each fish has a feeding station on one of three terraces.
            // Small forays away from it carry the cloud into open water.
            bool near=(i-leaders)%5==0;
            float z=near?-.97f+1.15f*noise(i*131u):.32f+5.26f*noise(i*131u);
            float lag=phase+.047f*z+.047f*s.seed;
            float alarm=step01(-.19f,-.12f,lag)*(1-step01(.33f,.79f,lag));
            if(alarm>.5f) s.startle(.87f);
            float reach=(near?2.39f:3.17f+.21f*z)*wide;
            float x=1.17f-reach*noise(i*181u)-.54f*sinf(.46f*t+z)-.51f*sinf(.38f*t+u);
            float y=(noise(i*311u)-.5f)*(near?2.12f:3.23f+.13f*z);
            V dest={lerpf(x,1.35f+.42f*cosf(u),alarm),-5.09f+y+.26f*sinf(t*.67f+u),z+.46f*sinf(t*.47f+u)};
            return (dest-s.p)*(.93f+alarm);
        }
        if(clock>=s.goalTime || length(s.goal-s.p)<.25f) {
            float sign=s.p.x<-.21f?1.f:-1.f;
            if(s.species==Wrasse) s.goal={sign>0?.76f:-2.34f*wide,dice(-5.17f,-4.24f),dice(.58f,2.01f)};
            else if(i==3) s.goal={s.p.x>.75f?.15f:1.67f,dice(-5.41f,-4.12f),dice(-1.38f,-.76f)};
            else if(s.species==Emperor) s.goal={sign*dice(.57f,1.42f)*wide,dice(-6.12f,-3.89f),dice(-.63f,2.55f)};
            else s.goal={-dice(.21f,4.39f)*wide,dice(-7.24f,-2.89f),dice(1.43f,6.9f)};
            s.goalTime=clock+dice(7,14);
        }
        return s.goal-s.p;
    }
    void advance() {
        float t=float(clock);
        float phase=patrol(t);
        if(clock>meeting+18) meeting=clock+dice(27,61);
        hunt=step01(-9,1,t-meeting)*(1-step01(9,16,t-meeting));
        for(int i=0;i<int(fish.size())-12;++i) {
            auto& s=fish[i];
            V to=destination(s,i,t,phase);
            float speed=s.cruise*(1+3.9f*s.fear+(s.species==Lion?.82f*hunt:0));
            V wish=unit(to)*std::min(speed,length(to));

            for(int j=0;j<int(fish.size());++j) {
                if(j==i || (i<leaders && j>=leaders && fish[j].species!=Trevally)) continue;
                auto& b=fish[j];V d=s.p-b.p;
                float r=(b.size+s.size)*((s.species==Lion || b.species==Lion)?.53f:.46f);
                if(j<leaders || b.species==Trevally) wish=wish+giveWay(s,b,r/(s.size+b.size));
                else if(dot(d,d)<r*r) wish=wish+unit(d)*(.44f*(1-length(d)/r));
            }
            if(s.species==Lion) wish=mix(wish,unit(to)*std::min(speed,length(to)),.94f*hunt);
            auto& route=tracks[i];
            route.age+=step;
            if(length(s.p-route.from)>.26f*s.size) {route.age=0;route.from=s.p;}
            // A dead end can be wider than the flank but too tight to
            // turn in. Keep an outbound bearing until clear of the lip.
            if(route.age>6.f && (s.species!=Lion || hunt<.32f)) {
                route.age=0;route.retreat=4.9f;
                route.escape=unit(V{-1,.16f*sinf(t+17*s.seed),s.p.z<.68f?.49f:-.49f});
                s.goalTime=clock;
            }
            if(route.retreat>0) {wish=route.escape*speed;route.retreat-=step;}
            float lim=speed*1.37f;
            if(length(wish)>lim) wish=unit(wish)*lim;
            float room=s.size*(s.species==Lion?.758f:.68f)+.032f;
            if(s.species>=Anthias) room+=.062f;
            // Anthias seek the open edge of a fan. Leave narrow passages
            // within the branches to the cave residents.
            if(s.species==Anthias) {
                float edge=(s.p.z<0?1.21f:.86f)+.21f*sinf(s.p.y*3+s.p.z*.76f);
                if(s.p.x>edge) wish.x-=speed*1.34f*ease((s.p.x-edge)*2.37f);
            }
            V n;
            float gap=world.at(s.p,&n)-room;
            if(gap<.31f && gap+room<1.205f) {
                float buffer=s.species==Lion?.17f:.31f;
                float avoid=ease(1-gap/buffer);
                wish=wish+n*(avoid*(speed*.75f-std::min(0.f,dot(n,wish))));
            }
            float nearZ=i==3?-1.35f:s.species==Anthias?-1.19f:-.76f;
            if(s.species==Lion && !i) nearZ=-1.04f;
            if(s.p.z<nearZ) wish.z+=(nearZ-s.p.z)*2;
            if(s.species==Wrasse) wish.y+=(-4.73f-s.p.y)*.31f;
            V old=s.p;
            float before=length(s.v);
            s.steer(wish,step);
            // The pair scull sideways to line up on the cave, keeping
            // their striped pectorals facing the glassfish as they close.
            if(s.species==Lion) {
                V row=unit(wish)*std::min(speed*1.25f,length(wish));
                s.v=mix(s.v,row,step*2.7f);
            }
            s.move(step);
            V course=s.v;
            if(s.species==Lion) {
                V prey={3.09f,-5.41f,.72f};
                s.v=unit(mix(unit(course),unit(prey-s.p),hunt))*length(course);
            }
            s.animate(step);
            s.v=course;
            // Limit braking as the alarm dies away, and slide in the
            // tangent plane. Never let a grid correction teleport a fish.
            float low=before*expf(-5*step);
            if(length(s.v)<low) s.v=unit(s.v)*low;
            if(world.at(s.p)<room) {
                // Sample a short fan of alternative steps. At a join the
                // interpolated gradient can point into a second branch.
                float len=length(s.v)*step;
                V best=old;
                float high=-1.e6f;
                for(int k=-1;k<24;++k) {
                    V d=k<0?n:unit(ring(k*tau/8)+V{0,k<8?s.fwd.y:k<16?.75f:-.75f,0});
                    V q=old+d*len;
                    float clearance=world.at(q);
                    // An animal wedged at a local maximum of the distance
                    // field can tuck its fins and back out through the entry.
                    float tucked=route.retreat>0?.58f*s.size+.021f:room;
                    if(clearance<std::min(tucked,room+gap)-.00001f) continue;
                    float score=dot(s.fwd,d)+.87f*dot(d,n)+.82f*(clearance-room)/std::max(.001f,len);
                    if(route.retreat>0) score+=4.8f*dot(route.escape,d);
                    if(score>high) {best=q;high=score;}
                }
                s.p=best;
            }
        }
        hawk.fwd=unit({-1,.089f+.073f*sinf(t*1.46f),-.21f+.17f*sinf(t*.7f)});
        hawk.up=unit(cross(cross(hawk.fwd,{0,1,0}),hawk.fwd));
        hawk.phase=t*2.7f;hawk.finPhase=t*6;hawk.amp=.17f;
        hawk.limber=.4f;hawk.rest(step); // it props itself on its fins
#ifdef REEF_TEST
        if(getenv("WALL_TRACE") && floor(clock+step)!=floor(clock)) {
            fprintf(stderr,"%.0f ",clock);
            for(auto i:{0,1,2,3}) {
                V p=fish[i].p;
                fprintf(stderr,"(%.2f %.2f %.2f) %.2f ",p.x,p.y,p.z,world.at(p));
            }
            fprintf(stderr,"\n");
        }
#endif
        clock+=step;
    }
};

class Scene {
    Drop reef;
    Pipeline pipe;
    FrameUniforms frame;
    Water water;
    ShadowMap shadow;
    Shader props,shade;
    FishKit kit;
    Plumes plumes;
    GLuint vao=0;
    Batch rock{};
    float night=0,target=0;
    double previous=0;
#ifdef REEF_TEST
    bool reported=false;
    double updateMs=0;
    unsigned frames=0;
#endif
    void draw(const Shader& s) {s.use();glBindVertexArray(vao);rock.draw();}
public:
    Scene(int w,int h) {
#ifdef REEF_TEST
        auto start=std::chrono::steady_clock::now();
#endif
        pipe.init(w,h);frame.init();commonTextures();shadow.init(1280);
        water.sunAir=unit({-.49f,.27f,.85f});
        water.init(palette,"#define SHAFT_STEPS 6");
        Shader grit;
        grit.build(water.env.c_str(),"",fullscreenVS,R"glsl(
            in vec2 uv;out vec4 tile;
            // Fissures, coralline algae and the cupped pits left by old
            // polyps. Wrap the Voronoi lattice too so it tiles seamlessly.
            void main() {
                vec3 p=vec3(uv,0.);
                vec3 n=texture(noiseTex,p).brg;
                vec4 f=texture(noiseTex,p*6.);
                vec3 grit=texture(noiseTex,p*15.).rag;
                vec2 q=uv*49.+.21*(f.rg-.5),grid=floor(q),d=fract(q);
                float r=3.,id=0.;
                for(int i=-1;i<=1;++i) for(int j=-1;j<=1;++j) {
                    vec2 a=vec2(i,j),key=mod(grid+a,49.);
                    float l=length(d-a-hash22(key)*.83);
                    if(l<r) {r=l;id=hash12(key);}
                }
                float pit=(smoothstep(.135,.26,r)-1.)*.34+.23*smoothstep(.1,.0,abs(r-.256));
                float pores=pit*smoothstep(.29,.75,id);
                float ridges=abs(sin(n.g*10.+f.b*2.));
                float relief=.11+.28*f.r+.29*grit.r+.14*grit.g+.19*ridges+pores;
                tile=vec4(n.x*.73+f.r*.27,n.z*.6+f.b*.3+.1*grit.r,relief,grit.b*.66+f.g*.34);
            })glsl","coralline grain");
        bakeTexture(10,768,grit,pipe.quadVAO);
        props.build(water.env.c_str(),"",reefVS,reefFS,"cliff");
        shade.build(water.env.c_str(),"#define SHADOW_PASS",reefVS,reefFS,"cliff shadow");
        kit.init(species(),water.env.c_str(),paint);plumes.init(kit.specs[Lion]);
        reef.layout(float(w)/h);
        Cliff mesh(reef.world,reef.cam.halfWidth(1));mesh.build();reef.stock(mesh.perch);
        vao=mesh.upload();rock={0,int(mesh.indices.size())};
        shadow.aim(water.sunWater(),{1,-5,2},6,7,16);
#ifdef REEF_TEST
        fprintf(stderr,"Coral Wall: %d static triangles, %d plumes per pair, %zu swimmers, %.1f ms startup\n",
                rock.count/3,2*plumes.batch.count/3,reef.fish.size(),
                std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        routes("Coral Wall",reef.world,reef.cam,reef.step,[&]{reef.advance();},
               [&](double t){reef.view(t);},[&](auto f){for(auto& s:reef.fish) f(s);});
#endif
    }
    void setScale(float s) {pipe.setScale(s);}
    void setNight(bool dark,bool instant=false) {target=dark?1.f:0.f;if(instant) night=target;}
    void render(double t) {
        GPU_FRAME();
#ifdef REEF_TEST
        auto cpu=std::chrono::steady_clock::now();
#endif
        float dt=std::clamp(float(t-previous),0.f,.1f);previous=t;
        night+=std::clamp(target-night,-.51f*dt,.51f*dt);
#ifndef REEF_TEST
        if(t-reef.clock>.5) reef.clock=t-.5;
#endif
        while(reef.clock+reef.step<=t) reef.advance();
        float ahead=float(t-reef.clock);
        reef.view(t);auto& cam=reef.cam;
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e);
            auto& s=k>=0 && k<int(reef.fish.size())?reef.fish[k]:reef.hawk;
            V side=unit(cross(s.fwd,{0,1,0}));if(side.x>0) side=neg(side);
            cam.look(s.p+(side+V{0,.17f,0})*(s.size*1.17f),s.p-s.fwd*(s.size*.113f));
        }
#endif
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(water.sunWater(),0,shadow.mat);frame.user(0,water.sunAir,0);
        water.drift(frame,t,.74f);frame.upload();
        kit.begin(cam,pipe.H);
        for(auto& s:reef.fish) {
            auto f=s.instance(ahead);
            if(s.species==Lion) {f.spread=.125f+.39f*reef.hunt;f.scull=.18f;}
            kit.add(s.species,f);
        }
        kit.add(Hawk,reef.hawk.instance());kit.upload();
#ifdef REEF_TEST
        updateMs+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-cpu).count();
        if(++frames==150) fprintf(stderr,"Simulation and frame setup: %.3f ms/frame\n",updateMs/frames);
        if(!reported) {
            int triangles=(rock.count+2*plumes.batch.count+kit.parts[Hawk].body.count+kit.parts[Hawk].fins.count)/3;
            for(auto& s:reef.fish) if(cam.sees(s.p,.75f*s.size)) {
                bool small=s.size*pipe.H<96*cam.halfHeight(dot(s.p-cam.pos,cam.fwd));
                auto& part=(small?kit.simple:kit.parts)[s.species];
                triangles+=(part.body.count+part.fins.count)/3;
            }
            fprintf(stderr,"%d triangles in first colour pass\n",triangles);
            reported=true;
        }
#endif
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) draw(shade);
        shadow.beginDynamic();kit.draw(true);plumes.draw(kit,true);
        GPU_MARK("shadows");
        pipe.beginScene();kit.draw(false);plumes.draw(kit,false);
        GPU_MARK("fish");
        draw(props);GPU_MARK("cliff");
        water.drawBackground(pipe);water.drawParticles(pipe,4100);GPU_MARK("water");
        water.drawShafts(pipe,shadow);GPU_MARK("rays");
        Grade g;
        g.exposure=exposure(1.24f,4.52f,night);g.bloom=lerpf(.065f,.146f,night);
        g.saturation=lerpf(1.13f,1.01f,night);g.contrast=1.062f;
        pipe.present(g,t);GPU_MARK("grade");
    }
};

} // namespace wall
using wall::Scene;
