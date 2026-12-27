#pragma once
// A colony on the edge of a sand flat. The burrows are fixed, the water
// moves the eels and a blue-spotted ray sends a ripple through the colony.
#include "water.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#include <chrono>
#endif

namespace eels {

constexpr auto palette=R"glsl(
#define SHAFT_STEPS 6
#define CAUSTIC_FADE .054
#define GLOW_SLOTS 3
#define GLOW_SLOT(i) (1+2*(i))
const vec3 SIGMA=vec3(.150,.066,.056);
const vec3 HORIZON=vec3(.022,.42,.64), ABOVE=vec3(.24,.80,.96), BELOW=vec3(.070,.40,.50);
const vec3 GLOW_WIDE=vec3(.26,.36,.30), GLOW_NARROW=vec3(.34,.49,.45);
const vec3 AMB_UP=vec3(.41,.61,.65), AMB_SIDE=vec3(.46,.50,.49), AMB_DOWN=vec3(.49,.42,.31);
const vec3 SUN_RGB=vec3(3.30,2.82,2.12), WINDOW_RGB=vec3(.95,1.,.94);
const vec3 NIGHT_TINT=vec3(.44,.76,1.34);
const float NIGHT_LEVEL=.136, DEPTH_DIM=.049;
const float CAUSTIC_SCALE=.49, CAUSTIC_GAIN=1.88;
const float SURFACE_SCALE=.38, SURFACE_CHOP=.72, MIRROR_GAIN=.72;
const vec3 SNOW_BOX=vec3(13.,4.9,14.), SNOW_DRIFT=vec3(-.087,-.014,.031), SNOW_TINT=vec3(1.,.99,.79);
const float SNOW_SIZE=.0026;
const float SHAFT_SCALE=.27, SHAFT_RANGE=10.;
const vec3 SHAFT_RGB=vec3(.21,.29,.31);
)glsl";

// Each instance carries a position, length, phase, pattern, thickness and
// yaw. The longitudinal coordinate is distance from the nose. As the eel
// withdraws the markings follow it down through the hole in the sand.
constexpr auto eelVS=R"glsl(
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 color;
layout(location=3) in vec4 param;
layout(location=4) in vec4 root;
layout(location=5) in vec4 traits;
out vec3 p,n;
out vec4 st;
flat out float kind;
flat out int part;
void main() {
    float seed=traits.x, L=root.w;
    float tick=user[8].w, phase=seed*37.;
    float tide=sin(tick*1.23+root.x*1.67+root.z*.78);
    float flutter=sin(tick*1.92+phase);
    float bite=max(0.,1.-abs(fract(tick*loops(.139+.175*seed)+seed*15.)-.17)*20.);
    // The ray's bow wave reaches the front ranks first. Recovery takes
    // much longer, and a shy individual can outwait both its neighbours.
    float along=(user[7].x-root.x)*user[7].w;
    float across=abs(root.z-user[7].z);
    float lag=along+1.39-.22*across-.22*seed;
    float fright=smoothstep(0.,.48,lag)*(1.-smoothstep(2.7+2.3*seed,5.2+4.*seed,lag));
    fright*=1.-smoothstep(2.43,5.4,across);
    // Foraging goatfish close by cause a smaller, local dip.
    for(int i=1;i<=5;i+=2) {
        vec3 d=root.xyz-user[i].xyz;
        fright=max(fright,.78*(1.-smoothstep(.17,.61,dot(d,d))));
    }
    float emerge=(.94+.045*flutter+.023*tide)*mix(1.,.48+.13*seed,NIGHT);
    emerge=mix(emerge,-.117,fright);
    float u=emerge-pos.y;
    float b=max(0.,u)/max(.22,emerge);
    float sway=.099*tide+.087*flutter-.25;
    float hook=.353+.049*flutter+.079*bite;
    float bend=hook*b*b*b*b+sway*b;
    float yaw=traits.w+.23*sin(tick*.73+phase);
    vec3 dir=vec3(cos(yaw),0,sin(yaw)), side=vec3(-dir.z,0,dir.x);
    vec3 axis=normalize(vec3(0,1.-.55*b*b*b,0)+dir*(5.*hook*b*b*b*b+2.*sway*b));
    vec3 front=cross(axis,side);
    vec3 centre=root.xyz+L*(dir*(max(0.,u)*bend)+vec3(0,u*(1.-.1375*b*b*b),0));
    float radius=traits.z;
    p=centre+(front*pos.x+side*pos.z)*radius;
    n=front*normal.x+side*normal.z+axis*normal.y;
    part=int(color.w+.5);kind=traits.y;
    st=vec4(pos.y,param.y,param.z,seed);
    if(part==1) st.xy=param.xy;
    if(part==0 && pos.y<.039 && pos.x>0.) p+=front*(bite*.22*radius);
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto eelFS=R"glsl(
#ifdef SHADOW_PASS
void main() {}
#else
in vec3 p,n;
in vec4 st;
flat in float kind;
flat in int part;
out vec4 pixel;
void main() {
    vec3 N=normalize(n),v=normalize(camPos.xyz-p);
    float s=st.x,seed=st.w;
    vec3 flesh=vec3(.96,.86,.59);
    if(part==1) {
        float r=st.x;
        flesh=mix(vec3(.007,.008,.011),vec3(.99,.74,.189),smoothstep(.16,.23,r));
        flesh=mix(flesh,vec3(.091,.061,.026),smoothstep(.36,.43,r));
    } else {
        float angle=st.y;
        if(kind>.5) {
            // Splendid garden eel. Orange saddles have thin burnt edges.
            float band=abs(fract(7.4*s+.033*sin(12.56*angle+seed*13.)+.013*sin(s*70.)+.31)-.5);
            flesh=mix(vec3(1.,.92,.76),vec3(.81,.093,.008),1.-smoothstep(.236,.264,band));
            flesh=mix(flesh,vec3(1.,.265,.009),1.-smoothstep(.178,.234,band));
        } else {
            vec2 q=vec2(angle*10.,s*41.+seed*9.);
            q.x+=.5*mod(floor(q.y),2.);
            vec2 f=fract(q)-.5;
            float dotty=length(f+(hash22(floor(q))-.5)*.35);
            float spot=1.-smoothstep(.11,.28,dotty);
            float saddle=min(abs(s-.156),min(abs(s-.394),abs(s-.681)));
            float dark=1.-smoothstep(.8,1.,length(vec2(saddle*29.,(abs(angle-.5)-.245)*6.6)));
            flesh=mix(vec3(.914,.857,.62),vec3(.025,.032,.026),max(dark,spot*.84));
        }
        float mouth=abs(s-.020-.012*cos(angle*6.283));
        flesh*=1.-.83*(1.-smoothstep(.002,.006,mouth))*smoothstep(-.26,.41,cos(angle*6.283));
    }
    vec3 sc=(lightMat*vec4(p,1.)).xyz*.5+vec3(.5,.5,.498);
    vec3 sun=sunLight(p)*texture(shadowTex,sc);
    float nl=dot(N,sunDir.xyz);
    vec3 col=flesh*(ambientLight(N,p)*1.07+sun*(.099+.84*max(0.,nl)));
    vec3 h=normalize(sunDir.xyz+v);
    col+=sun*(part==1?1.74:.135)*pow(max(0.,dot(N,h)),part==1?33.:24.);
    col+=nightTint()*vec3(.12,.16,.18)*pow(1.-sat(dot(N,v)),4.);
    pixel=vec4(fog(col,p),1.);
}
#endif
)glsl";

struct Colony {
    struct Burrow {V p;float height,seed,kind,radius,yaw;};
    struct Group {
        GLuint vao=0;
        int count=0,triangles=0;
        Batch mesh{};
    } lod[3];
    std::vector<Burrow> holes[3];
    Shader body,depth;
    int total=0,triangles=0;
    void build(const char* env) {
        body.build(env,"",eelVS,eelFS,"garden eels");
        depth.build(env,"#define SHADOW_PASS",eelVS,eelFS,"eel shadows");
        for(int level=0;level<3;++level) {
            PropMesh m;
            int rows=level==0?44:level==1?22:11,sides=level==0?20:level==1?10:5;
            for(int i=0;i<=rows;++i) {
                float t=i<=4?i*.019f:.076f+1.044f*(i-4)/(rows-4);
                float r=(1.f-.21f*t+.25f*expf(-700*(t-.051f)*(t-.051f)))*sqrtf(sat(t/.029f));
                for(int j=0;j<=sides;++j) {
                    m.cell(i,j,rows,sides);
                    V d=ring(tau*j/sides);
                    m.add({d.x*r,t,d.z*r},{d.x,i<2?1.f-.7f*i:0.f,d.z},{},0,0,j/float(sides));
                }
            }
            if(level<2) for(float side:{-1.f,1.f}) {
                int nr=level?3:7,nc=level?7:16;
                for(int i=0;i<=nr;++i) for(int j=0;j<=nc;++j) {
                    m.cell(i,j,nr,nc);
                    float t=i/float(nr),a=t*pi*.65f,b=tau*j/nc;
                    V d={sinf(a)*cosf(b),sinf(a)*sinf(b),cosf(a)*side};
                    m.add({.02f+.51f*d.x,.049f-.019f*d.y,side*1.02f+.47f*d.z},d,{},1,t,j/float(nc));
                }
            }
            auto& g=lod[level];
            g.vao=m.upload();g.mesh={0,int(m.indices.size())};
            g.count=holes[level].size();g.triangles=g.mesh.count/3*g.count;
            total+=g.count;triangles+=g.triangles;
            GLuint instances=0;
            glGenBuffers(1,&instances);
            glBindBuffer(GL_ARRAY_BUFFER,instances);
            glBufferData(GL_ARRAY_BUFFER,g.count*sizeof(Burrow),holes[level].data(),GL_STATIC_DRAW);
            for(int k=0;k<2;++k) {
                attrib(4+k,4,sizeof(Burrow),k*16);
                glVertexAttribDivisor(4+k,1);
            }
        }
    }
    void draw(bool shadows) const {
        (shadows?depth:body).use();
        for(auto& g:lod) if(g.count) {
            glBindVertexArray(g.vao);
            g.mesh.draw(g.count);
        }
    }
};

constexpr auto sandVS=R"glsl(
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 color;
layout(location=3) in vec4 param;
out vec3 p,n,base,local;
out vec4 st;
flat out int mat;
// The same ripples as sand() below.
float bed(vec2 q) {
    float phase=18.*q.y+4.*q.x+1.25*sin(3.2*q.x+q.y)+.86*cos(5.3*q.y-q.x);
    return -.047*q.y+.031*sin(2.7*q.x+1.6*q.y)+.014*sin(phase+.21*sin(phase));
}
void main() {
    mat=int(color.w+.5);base=color.rgb;local=pos;
    p=pos;n=normal;st=param;
    if(mat==3) {
        float phase=TIME*1.57+pos.x*5.+pos.z*4.+param.w;
        p.xz+=vec2(-.047+.038*sin(phase),.037*cos(phase*.8))*param.y*param.y;
    }
    if(mat>=4 && mat<=9) {
        bool ray=mat<=6;
        vec4 pivot=ray?user[7]:user[8];
        float a=ray?user[9].x:user[9].y;
        vec3 f=vec3(cos(a),0,sin(a)),side=vec3(-f.z,0,f.x);
        if(ray) {
            // An undulation travels along the pectoral disk from nose to tail.
            float b=abs(p.z)*1.89,phi=TIME*3.65+p.x*7.-b*1.65;
            float lift=.145*b*b*sin(phi);
            p.y+=lift;
            n.x-=normal.y*.98*b*b*cos(phi);
            n.z-=normal.y*.45*sign(p.z)*b*(sin(phi)-.83*b*cos(phi));
            float tail=max(-p.x-.24,0.);
            p.z+=tail*.11*sin(TIME*2.44-5.*tail);
            p.y+=.058*tail*sin(TIME*3.2-tail*4.);
            p*=1.28;
        } else {
            p.y+=.009*sin(10.*p.x+TIME*6.)*smoothstep(.075,.155,abs(p.z));
            p.z+=max(0.,-p.x-.093)*.262*sin(TIME*4.1+8.*p.x);
        }
        p=pivot.xyz+p.x*f+p.z*side+vec3(0,p.y,0);
        n=normal.y*vec3(0,1,0)+n.x*f+n.z*side;
        // A flounder drapes itself over the ripples.
        if(!ray) p.y+=bed(p.xz)-bed(pivot.xz);
    }
    if(mat==10) {
        int i=int(param.w);
        vec4 origin=user[2*i+1];
        vec3 f=user[2*i+2].xyz;
        vec3 side=normalize(cross(f,vec3(0,1,0))),up=cross(side,f);
        vec3 q=pos;
        q.z+=.035*param.y*param.y*sin(11.*TIME+1.3*sign(q.z));
        p=origin.xyz+(side*q.z+up*q.y+f*q.x)*origin.w;
        n=side*normal.z+up*normal.y+f*normal.x;
    }
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto sandFS=R"glsl(
#ifdef SHADOW_PASS
void main() {}
#else
in vec3 p,n,base,local;
in vec4 st;
flat in int mat;
out vec4 pixel;
// Distance from the middle of a spot in units of its radius, and its own
// random number. A spot never reaches the edge of its tile, so none is cut.
vec2 spots(vec2 q,float least,float most,float share) {
    q=mat2(.819,.574,-.574,.819)*q;
    q.x+=.5*mod(floor(q.y),2.);
    vec2 cell=floor(q),h=hash22(cell),g=hash22(cell+17.3);
    float r=mix(least,most,g.x);
    float d=length(q-cell-.5-(h-.5)*2.*(.47-r))/r;
    return vec2(g.y<share?d:9.,h.x);
}
// An eye standing out of the back, seen through a slit from the side.
vec3 stalkEye(vec3 d,vec3 skin,vec3 iris,vec3 look) {
    d=normalize(d);
    float a=dot(d,normalize(look));
    vec3 side=normalize(cross(normalize(look),vec3(0,1,0)));
    float pupil=length(vec2(dot(d,side)*.62,dot(d,cross(side,normalize(look)))-.04));
    vec3 c=mix(skin,skin*.32,smoothstep(.60,.70,a)*(1.-smoothstep(.78,.80,a)));
    c=mix(c,iris*(.55+.45*smoothstep(.16,.4,pupil)),smoothstep(.77,.80,a));
    return mix(c,vec3(.004,.005,.007),smoothstep(.77,.80,a)*(1.-smoothstep(.19,.23,pupil)));
}
void main() {
    vec3 N=normalize(n),v=normalize(camPos.xyz-p);
    if(dot(v,N)<0.) N=-N;
    vec3 c=base;
    if(mat<=1) {
        vec3 sand=texture(detailTex,p.xz*.59).rgb;
        c*=.63+.49*sand.r+.27*sand.b;
        N=normalize(N+vec3(sand.g-.5,0.,sand.b-.5)*.18);
    } else if(mat==2) {
        // Bare stone, with coralline crust in the shade and turf on top.
        vec4 pores=texture(noiseTex,p*1.37),fine=texture(noiseTex,p*5.1+pores.xyz*.13);
        c*=.24+.62*fine.g+.55*pores.a;
        float crust=smoothstep(.47,.56,.42*pores.b+.40*fine.r+.18*fine.a-.05*N.y);
        c=mix(c,vec3(.46,.205,.225)*(.45+1.1*fine.a),.82*crust);
        float turf=smoothstep(.49,.62,.45*pores.r+.38*fine.b+.17*fine.g+.10*(N.y-.5));
        c=mix(c,mix(vec3(.105,.115,.038),vec3(.33,.31,.12),fine.g),.86*turf);
        c*=.55+.45*smoothstep(-.35,.55,N.y);
        N=normalize(N+.38*(pores.rgb-.5)+.62*(fine.rgb-.5));
    } else if(mat==3) {
        // Tentacles stand in each other's shade and are palest at the tip.
        c*=.22+.78*smoothstep(.02,.62,st.y);
        c=mix(c,vec3(.80,.63,.37),.72*smoothstep(.42,.9,st.y));
        c=mix(c,vec3(.80,.52,.74),smoothstep(.83,.95,st.y));
    } else if(mat==11) {
        c*=(.62+.38*sin(st.y*150.8))*(.42+.58*smoothstep(0.,.5,st.x));
    } else if(mat==4 || mat==5) {
        // Blue ocelli and a pair of brilliant lateral lines on the tail.
        float ring=spots(local.xz*11.3,.13,.31,.80).x;
        c=mix(vec3(.49,.285,.086),vec3(.32,.17,.059),smoothstep(.15,.52,abs(local.z)));
        c=mix(c,vec3(.012,.041,.09),1.-smoothstep(.96,1.14,ring));
        c=mix(c,vec3(.006,.36,1.),1.-smoothstep(.68,.94,ring));
        if(mat==5) c=mix(vec3(.03,.05,.048),vec3(.068,.57,.98),smoothstep(.001,.013,abs(local.z)));
        else {
            // The breathing holes behind the eyes.
            float hole=length(vec2(local.x-.168,abs(local.z)-.079)/vec2(.030,.017));
            c=mix(c,vec3(.018,.012,.008),1.-smoothstep(.72,1.,hole));
            c=mix(c,vec3(.89,.83,.62),smoothstep(-.04,.1,-N.y));
        }
    } else if(mat==7 || mat==8) {
        vec3 sand=texture(detailTex,p.xz*.59).rgb;
        float fleck=texture(noiseTex,local*5.).r;
        vec2 mark=spots(local.xz*17.,.24,.42,.72);
        c=mix(vec3(.19,.114,.052),vec3(.93,.81,.57),sand.r*.61+fleck*.33);
        c=mix(c,vec3(.113,.076,.028),smoothstep(.56,.72,fleck)*.72);
        // Rings of blue, broken here and there like the petals of a flower.
        float ring=abs(mark.x-.82)+.16*smoothstep(.45,.62,texture(noiseTex,local*23.).g);
        c=mix(c,vec3(.036,.27,.46),.9*(1.-smoothstep(.10,.23,ring)));
        if(mat==8) c*=.66+.28*sin(st.x*175.);
    } else if(mat==6 || mat==9) {
        float s=sign(local.z);
        if(mat==6) c=stalkEye((local-vec3(.238,.074,.072*s))/vec3(.042,.034,.025),
                              vec3(.40,.225,.069),vec3(.74,.50,.13),vec3(.35,.18,s));
        else c=stalkEye((local-vec3(.156+.018*s,.039,.031*s))/vec3(.021,.023,.019),
                        vec3(.50,.40,.24),vec3(.72,.60,.27),vec3(.55,.42,s));
    }
    float nl=dot(N,sunDir.xyz);
    vec3 sc=(lightMat*vec4(p,1.)).xyz*.5+vec3(.5,.5,.499);
    float sh=texture(shadowTex,sc);
    if(any(greaterThan(abs(sc.xy-.5),vec2(.499)))) sh=1.;
    vec3 sun=sunLight(p)*sh;
    vec3 col=c*(ambientLight(N,p)+sun*max(mat==3?.16:0.,nl));
    if(mat>=3 && mat<11) col+=sun*.095*pow(max(0.,dot(N,normalize(v+sunDir.xyz))),33.);
    pixel=vec4(fog(col,p),1.);
}
#endif
)glsl";

constexpr auto grainFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec4 a=texture(noiseTex,vec3(uv*2.,.31));
    vec4 b=texture(noiseTex,vec3(uv*6.+a.xy*.12,.143));
    vec2 grain=hash22(floor(uv*512.));
    float k=.45*a.r+.27*b.g+.28*grain.x;
    pixel=vec4(k,grain.x,grain.y,1.);
}
)glsl";

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x,y=d.y;
    vec3 white=vec3(.96,.933,.82);
    if(species==0) {
        // Yellow goatfish. A school turns gold while combing the sand.
        float band=1.-smoothstep(.14,.28,abs(y-.09));
        k.albedo=mix(white,vec3(.98,.56,.014),smoothstep(-.64,.34,y)*.87+band*.12);
        k.albedo=mix(k.albedo,vec3(.91,.34,.008),band*.53);
        k.albedo=mix(k.albedo,vec3(.67,.39,.032),smoothstep(.26,.95,y));
        k.albedo+=vec3(.07,.136,.146)*lateralLine(d,-.16,.061);
        k.albedo*=1.-.75*mouthLine(lp,d,.077,-.021,-.049,.006);
        k.scale=.018;k.silver=.154;k.irid=.17;
    } else if(species==1) {
        // A dark-edged, irregular white saddle on the head, flank and tail.
        float crown=abs(s-.17+.017*y)-.044;
        float middle=abs(s-.419-.037*y+.049*exp(-8.*y*y))-.056;
        float tail=abs(s-.707+.017*y)-.031;
        float band=min(crown,min(middle,tail));
        k.albedo=mix(white,vec3(.016,.013,.012),smoothstep(-.006,.005,band));
        k.albedo=mix(k.albedo,vec3(1.,.142,.008),smoothstep(.013,.024,band));
        k.albedo*=1.-.67*mouthLine(lp,d,.071,.005,-.026,.006);
        k.scale=.013;k.rough=.39;
    } else if(species==3) {
        // Pennant coralfish: two broad slanting bands, a dark mask, gold behind.
        float slant=s+.115*y;
        k.albedo=mix(white*1.06,vec3(1.,.70,.05),smoothstep(.70,.76,s+.05*y));
        float band=smoothstep(.108,.098,abs(slant-.285))+smoothstep(.078,.068,abs(s-.10*y-.585));
        k.albedo=mix(k.albedo,vec3(.012,.012,.016),min(1.,band));
        k.albedo=mix(k.albedo,vec3(.03,.03,.035),smoothstep(.030,.018,abs(s-.093-.02*y))*step(-.1,y));
        k.albedo*=1.-.6*mouthLine(lp,d,.045,-.012,-.022,.005);
        k.scale=.013;k.silver=.10;k.rough=.36;
    } else {
        float line=y-.17*sin(s*3.64);
        float stripe=1.-smoothstep(.13,.28,abs(line));
        k.albedo=mix(white,vec3(.188,.42,.46),smoothstep(.14,.97,y));
        k.albedo=mix(k.albedo,vec3(1.,.63,.012),stripe);
        k.albedo*=.96+.074*sin(42.*lp.y+4.*s);
        k.albedo*=1.-.71*mouthLine(lp,d,.105,.008,-.021,.005);
        k.albedo*=1.-.74*(1.-smoothstep(.022,.032,length(vec2(s-.628,lp.y-.041))));
        k.scale=.019;k.silver=.46;k.irid=.24;k.rough=.32;
    }
    k.albedo*=1.-.44*gill(d,.216,.008);
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float shaft=pow(abs(cos(d.x*(fin==4?45.:33.))),5.);
    k.albedo=species==1?vec3(1.,.17,.006):vec3(1.,.59,.015);
    if(species==1) {
        k.albedo=mix(k.albedo,vec3(.012),smoothstep(.66,.79,d.y));
        k.albedo=mix(k.albedo,vec3(1.,.93,.61),smoothstep(.938,.98,d.y));
    }
    if(species==3) {
        k.albedo=fin==1?vec3(1.,.97,.86):fin==6?vec3(.02):vec3(1.,.72,.05);
        // The bands run on into the fins.
        float s=.36-lp.x;
        if(fin==1) k.albedo=mix(k.albedo,vec3(.012),smoothstep(.02,.0,s-.335)*smoothstep(.62,.40,d.y));
        if(fin==3) k.albedo=mix(k.albedo,vec3(.012),smoothstep(.66,.62,s));
    }
    k.albedo*=.76+.44*shaft;
    k.trans=.55;k.alpha=(fin==5?.53:.89)+.11*shaft;
}
void eyePaint(inout Skin k,float r) {
    if(r<.29) k.silver=.013;
}
)glsl";

SCAN(goatfish,"goatfish")

inline std::vector<Spec> species() {
    std::vector<Spec> list(4);
    auto& goat=list[0];
    goat.body={{0,-.008f,-.041f,.016f},{.08f,.05f,-.078f,.049f},{.21f,.119f,-.096f,.079f},
               {.421f,.103f,-.081f,.064f},{.68f,.038f,-.034f,.029f},{.793f,.041f,-.037f,.018f}};
    goat.eyeS=.147f;goat.eyeY=.041f;goat.eyeR=.025f;goat.iris={.98f,.65f,.108f};
    goat.dorsal={.259f,.392f,.044f,.11f,.036f,.21f,.42f,.85f,.61f};
    goat.dorsal2={.497f,.661f,.056f,.078f,.025f,.33f,.42f,.72f};
    goat.anal={.53f,.661f,.043f,.067f,.028f,.31f,.49f,.91f};
    goat.caudal={.29f,.203f,.51f,1.11f,0};
    goat.pectoral={.21f,-.026f,.158f,.041f,.59f,.41f};
    goat.pelvic={.307f,-.01f,.107f,.034f,.38f,.39f};goat.amplitude=.86f;
    goat.scan=scan_goatfish; goat.look.live(1.3f,1.05f);
    auto& clown=list[1];
    clown.body={{0,.022f,-.014f,.018f},{.078f,.092f,-.09f,.05f},{.217f,.164f,-.147f,.079f},
                {.403f,.179f,-.146f,.081f},{.579f,.133f,-.097f,.061f},{.727f,.055f,-.05f,.023f},
                {.809f,.064f,-.056f,.022f}};
    clown.eyeS=.09f;clown.eyeY=.038f;clown.eyeR=.037f;
    clown.dorsal={.199f,.69f,.043f,.094f,.036f,.57f,.34f,.85f};
    clown.anal={.48f,.70f,.046f,.084f,.034f,.57f,.43f,.89f};
    clown.caudal={.241f,.168f,-.18f,1.65f,0};
    clown.pectoral={.241f,-.018f,.151f,.069f,.83f,.24f};
    clown.pelvic={.27f,-.014f,.148f,.04f,.47f,.51f};
    clown.stiffness=1.97f;clown.waves=1.031f;
    auto& snap=list[2];
    snap.body={{0,.018f,-.011f,.014f},{.103f,.074f,-.063f,.044f},{.289f,.139f,-.099f,.067f},
               {.533f,.098f,-.078f,.048f},{.71f,.031f,-.026f,.023f},{.798f,.044f,-.04f,.017f}};
    snap.dorsal={.24f,.707f,.043f,.077f,.02f,.27f,.48f,.97f};
    snap.anal={.521f,.698f,.036f,.084f,.019f,.39f,.51f,.97f};
    snap.caudal={.304f,.20f,.42f,1.17f,0};
    snap.pectoral={.21f,-.031f,.149f,.032f,.45f,.43f};
    snap.pelvic={.289f,-.018f,.082f,.022f,.31f,.37f};
    snap.eyeS=.111f;snap.eyeY=.019f;snap.eyeR=.029f;
    snap.rings=26;snap.sides=14;snap.detail=0;
    auto& flag=list[3];
    flag.body={{0,-.018f,-.050f,.012f},{.09f,.030f,-.092f,.036f},{.19f,.175f,-.185f,.062f},{.34f,.285f,-.262f,.074f},
               {.50f,.285f,-.250f,.062f},{.66f,.180f,-.165f,.036f},{.75f,.066f,-.066f,.020f},{.80f,.054f,-.054f,.015f}};
    flag.bodyEnd=.80f;flag.keel=.35f;flag.eyeS=.135f;flag.eyeY=.030f;flag.eyeR=.028f;flag.iris={.40f,.32f,.20f};flag.pupil=.74f;
    flag.dorsal={.27f,.42f,.06f,.78f,.10f,.62f,.45f,1.02f,.35f};       // the long white pennant
    flag.dorsal2={.41f,.745f,.095f,.125f,.050f,.45f,.45f,1.00f};
    flag.anal={.47f,.745f,.075f,.150f,.050f,.35f,.45f,1.00f};
    flag.caudal={.25f,.17f,.06f,1.5f,0};
    flag.pectoral={.265f,-.045f,.17f,.045f,.50f,.30f};
    flag.pelvic={.31f,0,.20f,.040f,.28f,.60f};
    flag.stiffness=3.1f;flag.amplitude=.72f;flag.rings=34;flag.sides=20;
    return list;
}

inline float sand(float x,float z) {
    float phase=18.f*z+4.f*x+1.25f*sinf(3.2f*x+z)+.86f*cosf(5.3f*z-x);
    return -.047f*z+.031f*sinf(2.7f*x+1.6f*z)+.014f*sinf(phase+.21f*sinf(phase));
}

struct Flat:PropMesh {
    World& w;
    Random rnd{964337};
    const V shell{.944f,.865f,.673f};
    explicit Flat(World& world):w(world) {}
    void outcrop(V c) {
        for(int i=0;i<18;++i) {
            float r=i?rnd(.057f,.221f):.365f;
            V p=c+ring(rnd(0,tau))*(i?rnd(.16f,.46f):0);
            p.y=sand(p.x,p.z)+r*.18f;
            boulder(p,{r,r*.93f,r*.91f},mix({.33f,.25f,.18f},{.59f,.44f,.37f},rnd()),2,rnd,i?6:9,1.18f,5);
            w.ball(p,r*1.39f);
        }
        // A magnificent anemone: a folded disc on a stout column, covered in
        // blunt fingers that stand up in the middle and spill over the rim.
        auto rim=[](float a) {return .262f*(1+.085f*sinf(3*a+.6f)+.05f*sinf(5*a+2.1f));};
        auto disc=[&](float a,float h) {
            V p=c+ring(a)*(rim(a)*h);
            p.y=c.y+.452f-.050f*h*h+.030f*h*h*sinf(4*a+1.1f);
            return p;
        };
        for(int i=0;i<=12;++i) for(int j=0;j<=44;++j) {
            cell(i,j,12,44);
            float t=i/12.f,a=tau*j/44;
            V top=disc(a,1);
            float r=lerpf(.185f,rim(a)+.004f,t*t*(1.6f-.6f*t));
            V p=c+ring(a)*r; p.y=lerpf(c.y+.20f,top.y-.004f,t);
            add(p,ring(a)*1.f+V{0,-.95f*t,0},{.42f,.072f,.245f},11,t,j/44.f);
        }
        for(int i=0;i<=5;++i) for(int j=0;j<=30;++j) {
            cell(i,j,5,30);
            V p=disc(tau*j/30,i/5.f); add(p,{0,1,0},{.10f,.062f,.036f},11,1,0);
        }
        const int fingers=176;
        for(int i=0;i<fingers;++i) {
            float a=i*2.39996f,h=sqrtf((i+.5f)/fingers);
            V p=disc(a,h*.985f),way=ring(a+rnd(-.5f,.5f));
            float len=rnd(.135f,.215f)*(1.06f-.20f*h);
            float lean=.12f+1.15f*h*h*h+rnd(-.10f,.22f);
            // Up first, then over: the outermost hang below the disc's edge.
            V mid=p+(V{0,1,0}*cosf(.55f*lean)+way*sinf(.55f*lean))*(.56f*len)+ring(rnd(0,tau))*.018f;
            V end=mid+(V{0,1,0}*cosf(1.55f*lean)+way*sinf(1.55f*lean))*(.52f*len)+ring(rnd(0,tau))*.016f;
            mid=mid+(mid-mix(p,end,.5f))*.9f;
            float r=rnd(.0115f,.0155f);
            V col=mix({.36f,.235f,.095f},{.29f,.245f,.115f},rnd())*rnd(.82f,1.16f);
            tube(p,mid,end,[&](float t){
                float k=std::max(0.f,t-.88f)/.12f;
                return r*(1.05f-.22f*t+.16f*expf(-90.f*(t-.88f)*(t-.88f)))*sqrtf(std::max(0.f,1-k*k));
            },11,7,col,3,0,0,rnd(-1.32f,1.32f));
            if(i%2) w.capsule(p,end,.07f,.10f);
        }
    }
    void landing(const Colony::Burrow& e,int level) {
        // The lip is raised above the undulating bed. The funnel gets
        // progressively darker where grains fall into the burrow.
        int sides=level==0?15:level==1?9:6;
        for(int i=0;i<=3;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,3,sides);
            float r=i==0?0:i==1?1.27f:i==2?2.06f:3.65f;
            V p=e.p+ring(j*tau/sides)*(e.radius*r);
            p.y=sand(p.x,p.z)+e.radius*(i==0?.21f:i==1?.36f:i==2?.67f:-.19f);
            V n=V{0,1,0}+ring(j*tau/sides)*(i<2?-.95f:.32f);
            add(p,n,shell*(i<=1?.042f:i==2?.79f:1.f),1);
        }
    }
    void garden(Colony& colony,float spread,float front,V reef) {
        // A jittered seed bed with a few feeding clearings. LOD changes
        // only between individuals, never on an eel under observation.
        for(int level=0;level<3;++level) {
            int count=(level==0?21:level==1?87:218);
            count+=int(std::max(0.f,spread-2.65f)*(level==0?4:11));
            float back=level==0?.23f:level==1?3.61f:10.68f;
            float near=level==0?front:level==1?.23f:3.61f;
            for(int i=0;i<count;++i) {
                for(int trial=0;trial<90;++trial) {
                    float z=rnd(near,back),x=rnd(-1.f,1.f)*(spread+z*(.78f+.19f*level));
                    float h=level==0?rnd(.57f,.81f):rnd(.427f,.691f);
                    float r=h*rnd(.027f,.038f);
                    V p={x,sand(x,z),z};
                    if(length(p-reef)<.76f || (fabsf(z+.24f)<.52f && fabsf(x)<2.62f)
                       || (fabsf(z+.90f)<.40f && fabsf(x)<1.13f)) continue;
                    bool free=true;
                    for(int k=0;k<=level;++k) for(auto& hole:colony.holes[k])
                        if(length(p-hole.p)<(level==0?.35f:level==1?.289f:.346f)) free=false;
                    if(!free) continue;
                    Colony::Burrow e{p,h,rnd(),rnd()>.53f?1.f:0.f,r,rnd(-.60f,.29f)};
                    if(level==0) e.kind=float(i%2); // both kinds up close
                    colony.holes[level].push_back(e);
                    landing(e,level);
                    w.capsule(p,p+V{.061f,h*.91f,0},.084f,.191f);
                    break;
                }
            }
        }
    }
    void floor(float distance) {
        // Concentrate rows on the near ripples. Distant sand fades into
        // the horizon before the tessellation gets coarse.
        constexpr int rows=211,cols=173;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float z=-2.56f+.046f*i+40.f*powf(i/float(rows),15.f);
            float x=(j*2.f/cols-1)*(.74f+1.49f*(z+distance));
            V n=unit({sand(x-.02f,z)-sand(x+.02f,z),.04f,sand(x,z-.02f)-sand(x,z+.02f)});
            add({x,sand(x,z),z},n,shell*(.87f+.101f*n.z+.023f*sinf(x*3+z)),0);
        }
    }
    // A transverse ring lofted from wing tip to wing tip gives the disk
    // thickness, a raised back, a pale underside and a thin live margin.
    void disk(bool ray) {
        int rows=ray?42:32,cols=ray?52:36;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float s=i*2.f/rows-1,a=j*tau/cols;
            float r=sqrtf(sat(1-s*s)), high=std::max(0.f,sinf(a));
            float wid=ray?.527f:.159f;
            float longR=ray?.412f:.253f;
            float x=cosf(a)*longR*r-(ray?.042f*s*s:0.f);
            float y=(ray?.086f:.047f)*sinf(a)*r*(.31f+.69f*expf(-7.f*s*s));
            y+=high*r*(ray?.014f:.008f);
            if(!ray && y<0) y*=.28f; // flat underneath
            V p={x,y,s*wid},n={cosf(a)*r*.19f,sinf(a),s*.35f};
            add(p,n,{},ray?4:7);
        }
        if(ray) {
            tube({-.262f,0,0},{-.79f,.021f,0},{-1.42f,.04f,0},
                 [](float t){return .029f*(1-t)+.003f;},31,9,{},5);
            for(float side:{-1.f,1.f})
                boulder({.238f,.074f,.072f*side},{.042f,.034f,.025f},{},6,rnd,7,.17f);
        } else {
            for(float side:{-1.f,1.f}) {
                for(int i=0;i<=37;++i) for(int j=0;j<=3;++j) {
                    cell(i,j,37,3);
                    float t=i/37.f,a=.31f+2.58f*t,d=1+j*.061f;
                    add({d*.245f*cosf(a),.003f*j,.151f*side*d*sinf(a)},{0,1,0},{},8,t);
                }
                boulder({.156f+side*.018f,.039f,side*.031f},{.021f,.023f,.019f},{},9,rnd,6,.08f);
            }
            for(int i=0;i<=10;++i) for(int j=0;j<=5;++j) {
                cell(i,j,10,5);
                float t=i*.2f-1,b=j*.2f;
                add({-.17f-b*(.137f-.033f*t*t),0,t*(.041f+.037f*b)},{0,1,0},{},8,t);
            }
        }
    }
};

// Small spurts of grit loosened at the tips of the two barbels. The heavier
// grains fall back while the fine suspended dust drifts with the current.
constexpr auto dustVS=R"glsl(
out vec2 corner;
out vec4 cloud;
void main() {
    int i=gl_InstanceID/96;
    vec4 src=user[2*i+1],fish=user[2*i+2];
    vec3 f=fish.xyz,up=normalize(vec3(0,1,0)-f.y*f);
    float id=float(gl_InstanceID);
    vec3 h=vec3(hash22(vec2(id,3.)),hash11(id+.79));
    float age=fract(TIME*loops(.66+.51*h.x)+h.z);
    float a=6.283*h.y;
    vec3 p=src.xyz+(.328*f-.226*up)*src.w;
    p.xz+=age*(vec2(cos(a),sin(a))*(.058+.15*h.x)-vec2(.097,0));
    p.y+=age*(.36+.38*h.x-.67*age);
    corner=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    float radius=mix(.002,.034*age+.016,step(.3,h.x));
    cloud=vec4(vec3(1.62,1.48,1.15)*nightTint(),fish.w*(1.-age)*.42);
    p+=(camRight.xyz*corner.x+camUp.xyz*corner.y)*radius;
    gl_Position=viewProj*vec4(p,1.);
}
)glsl";
constexpr auto dustFS=R"glsl(
in vec2 corner;
in vec4 cloud;
out vec4 pixel;
void main() {
    pixel=vec4(cloud.rgb,cloud.a*exp(-3.*dot(corner,corner)));
}
)glsl";

struct Shoals {
    World world;
    Camera cam;
    V reef{};
    float distance=0,half=0;
    Random rnd{27311},visits{8141};
    double time=0;
    static constexpr float step=1.f/50;
    struct Forager {
        Swimmer s;
        float angle=0,feed=0;
    };
    std::array<Forager,3> goats;
    std::array<Swimmer,2> pair;
    std::vector<Swimmer> pennants;
    Shoal school;

    // A pass is long enough for the wake to have cleared even the outside
    // screens before a different animal comes into the shallows.
    double crossing=14;
    float sign=1,speed=.56f,lane=-.24f;
    V ray(double t) const {
        float dt=float(t-crossing),x=dt*speed*sign;
        float z=lane+.108f*sinf(1.03f*x+.28f*crossing);
        return {x,sand(x,z)+.316f+.022f*cosf(dt*2),z};
    }
    V flatfish(double t) const {
        float x=.63f*sinf(t*.217f+.58f)+.085f*cosf(.27f*t);
        float z=-.84f+.072f*cosf(.217f*t+.58f);
        return {x,sand(x,z)+.019f,z};
    }
    void layout(float aspect) {
        cam.aspect=aspect;cam.fovy=fitFov(43,aspect);cam.far=64;
        distance=std::max(2.88f,1.12f/tanf(cam.fovy*.5f));
        half=cam.halfWidth(distance);
        reef={std::min(1.51f,half*.65f),0,.86f};
        reef.y=sand(reef.x,reef.z);
        float width=std::max(4.6f,half+2.1f);
        V lo={-width,-.51f,-1.89f},hi={width,3.32f,6.8f};
        world.init(lo,hi,.072f,.86f);
        world.floor(sand);
        world.shape(lo,hi,[&](V p){
            return std::min({width-fabsf(p.x),6.61f-p.z,3.17f-p.y,p.z+1.72f});
        });
    }
    void view(double t) {
        V eye={float(.139*sin(.119*t)),float(1.10+.045*cos(.107*t)),float(-distance+.078*sin(.156*t))};
        cam.look(eye,{-.29f*eye.x,.665f,.39f});
    }
    void forage(int i,float dt) {
        auto& g=goats[i];auto& s=g.s;
        const double t=time+dt;
        V visitor=ray(t);
        float alert=1-ease((fabsf(visitor.x-s.p.x)-1.14f)/1.33f);
        float dig=ease((sinf(.63f*t+.72f*sinf(t*.26f+i)+i*2.27f)+.22f)*1.65f)
                 *ease((fabsf(cosf(g.angle))-.29f)*2.73f)*(1-alert);
        g.angle=fmodf(g.angle+dt*(.43f+.064f*i+.12f*sinf(t*.47f+i))*(1-.72f*dig),tau);
        float a=g.angle;
        V p={(i-1)*1.42f+.492f*sinf(a),0,-.236f+.136f*cosf(a)};
        V heading=unit({.492f*cosf(a),0,-.136f*sinf(a)});
        float pitch=.073f+dig*(.46f+.079f*sinf(t*8.6f+2*i));
        V f=heading*cosf(pitch)-V{0,sinf(pitch),0};
        V up=cross(unit(cross(f,{0,1,0})),f);
        V tip=(f*.328f-up*.226f)*s.size;
        p.y=sand(p.x+tip.x,p.z+tip.z)-tip.y+.175f*(1-dig)+.424f*alert;
        if(dt>0) {
            s.v=(p-s.p)*(1/dt);
            // Use the tail beat and turn history while a sideways sweep
            // of the chin follows the ripple, independently of pitch.
            V v=s.v;
            s.v=f*length(v);s.animate(dt);s.v=v;
        }
        s.p=p;s.fwd=f;s.up=up;
        g.feed=ease((dig-.69f)*3.22f)*(.74f+.26f*sinf(t*8.6f+i));
    }
    void stock() {
        for(int i=0;i<3;++i) {
            auto& g=goats[i];auto& s=g.s;
            s.size=.54f+.045f*i;s.species=0;s.gait.supple=.57f;
            s.phase=rnd(0,tau);s.seed=rnd();g.angle=i*2.35f+.37f;
            forage(i,0);
        }
        for(int i=0;i<2;++i) {
            auto& s=pair[i];s.species=1;s.size=i?.32f:.398f;
            s.p=reef+V{i?.39f:-.32f,.87f,-.32f};
            s.seed=rnd();s.phase=rnd(0,tau);
            s.fwd=ring(i?pi:0);s.v=s.fwd*.19f;
            s.girth=.24f;s.maxPitch=.59f;s.maxTurn=3.6f;s.accel=.86f;
            s.gait.coast=.55f;s.gait.idle=.74f;
        }
        const int flags=std::clamp(int(2.2f+half*1.1f),3,8);
        for(int i=0;i<flags;++i) {
            Swimmer s;
            s.species=3;s.size=rnd(.44f,.60f);s.seed=rnd();s.phase=rnd(0,tau);s.girth=.15f;
            s.gait.coast=.5f;s.gait.row=1.3f;s.gait.idle=.35f;s.gait.supple=.6f;s.gait.lean=.3f;
            s.maxTurn=1.9f;s.maxPitch=.42f;s.accel=.6f;
            s.p={.2f+.62f*(i-.5f*(flags-1)),1.12f+.16f*sinf(i*2.3f),.35f+.42f*cosf(i*1.9f)};
            s.fwd=ring(i%2?.2f:.4f);s.v=s.fwd*.2f;
            pennants.push_back(s);
        }
        school.speed=.385f;school.space=1.02f;school.cohere=.36f;school.part=2.2f;
        int count=std::clamp(int(12+half*2.45f),15,30);
        for(int i=0;i<count;++i) {
            Swimmer s;
            s.species=2;s.seed=rnd();s.phase=rnd(0,tau);s.size=rnd(.389f,.587f);
            s.gait.coast=.34f;s.accel=.84f;s.maxTurn=2.28f;s.maxPitch=.36f;s.girth=.21f;
            do {
                s.p=rnd.inBox({-half*.87f,1.06f,-.13f},{half*.65f,1.61f,2.4f});
            } while(world.at(s.p)<.44f || crowded(s));
            s.fwd=ring(rnd(-.42f,.29f));s.v=s.fwd*school.speed;
            school.fish.push_back(s);
        }
    }
    bool crowded(const Swimmer& s) const {
        for(auto& b:school.fish) if(length(b.p-s.p)<.38f*(s.size+b.size)) return true;
        for(auto& b:pair) if(length(b.p-s.p)<.52f) return true;
        for(auto& b:pennants) if(length(b.p-s.p)<.6f) return true;
        return false;
    }
    void advance() {
        if(time-crossing>32) {
            crossing+=visits(46,87);speed=visits(.48f,.68f);
            lane=visits(-.32f,-.186f);sign=visits()<.72f?-sign:sign;
        }
        for(int i=0;i<3;++i) forage(i,step);
        for(int i=0;i<2;++i) {
            auto& s=pair[i];
            if(time>s.goalTime || length(s.p-s.goal)<.106f) {
                do {
                    s.goal=reef+ring(rnd(0,tau))*rnd(.18f,.747f)+V{0,rnd(.54f,1.07f),0};
                } while(world.at(s.goal)<.29f);
                s.goalTime=time+rnd(2.3f,6.1f);
            }
            V wish=unit(s.goal-s.p)*(.19f+.086f*sinf(2.7f*time+i))
                    +giveWay(s,pair[1-i],.53f);
            for(auto& b:school.fish) wish=wish+giveWay(s,b,.44f);
            s.steer(world.guide(s,wish,step),step);s.move(step);world.settle(s,step);s.animate(step);
        }
        // The pennantfish drift about together, each trailing after a place
        // beside the others and pausing to look when it gets there.
        const double ft=time;
        V rally={half*.58f*sinf(ft*.087f+.9f+.8f*sinf(ft*.031f)),1.17f+.15f*sinf(ft*.119f),.42f+.50f*sinf(ft*.071f+2)};
        V heading=unit({cosf(ft*.087f+.9f+.8f*sinf(ft*.031f)),0,.45f*cosf(ft*.071f+2)});
        for(size_t i=0;i<pennants.size();++i) {
            auto& s=pennants[i];
            float a=i*2.39996f+.6f*sinf(ft*.043f+i),r=.40f*sqrtf(i+.6f);
            V to=rally+V{cosf(a)*r*1.35f,.20f*sinf(a*1.7f+ft*.09f),sinf(a)*r}-s.p;
            float d=length(to);
            V wish=to*(std::min(.36f,.50f*std::max(0.f,d-.12f))/std::max(d,.05f))+heading*.075f;
            for(auto& b:pennants) if(&b!=&s) wish=wish+giveWay(s,b,.62f);
            for(auto& b:pair) wish=wish+giveWay(s,b,.60f);
            for(auto& b:school.fish) wish=wish+giveWay(s,b,.46f);
            for(auto& g:goats) wish=wish+giveWay(s,g.s,.60f);
            wish.y+=std::max(0.f,.86f-s.p.y)*1.4f;
            s.steer(world.guide(s,wish,step),step);s.move(step);world.settle(s,step);s.animate(step);
        }
        V centre={.53f*half*sinf(time*.219f)+.39f*sinf(time*.49f),
                  1.42f+.139f*cosf(time*.43f),1.55f+.89f*sinf(.15f*time)};
        school.step(world,step,[&](Swimmer& s,size_t j){
            float lane=2*s.seed-1;
            V target=centre+V{lane*half*.63f,.24f*sinf(j*9.92f),.57f*cosf(j*2.37f)};
            V wish=mul(target-s.p,{.54f,.83f,.492f});
            for(auto& b:pair) wish=wish+giveWay(s,b,.64f);
            for(auto& b:pennants) wish=wish+giveWay(s,b,.55f);
            for(auto& g:goats) wish=wish+giveWay(s,g.s,.58f);
            wish.y+=std::max(0.f,1.02f-s.p.y)*2.7f;
            return wish;
        });
        time+=step;
    }
    template<class F> void each(F f) {
        for(auto& g:goats) f(g.s);
        for(auto& s:pair) f(s);
        for(auto& s:pennants) f(s);
        for(auto& s:school.fish) f(s);
    }
};

class Scene {
    Shoals shoals;
    Colony colony;
    FrameUniforms frame;
    Water water;
    Pipeline pipe;
    ShadowMap shadow;
    Shader opaque,depth,dust;
    FishKit kit;
    GLuint vao=0;
    Batch terrain{},islet{},lips{},animals{};
    float night=0,target=0;
    double previous=0;

    void uniforms(double t,float ahead) {
        frame.camera(shoals.cam,pipe.W,pipe.H,t,night);
        frame.light(water.sunWater(),3.46f,shadow.mat);
        frame.user(0,water.sunAir,0);
        for(int i=0;i<3;++i) {
            auto& g=shoals.goats[i];
            frame.user(2*i+1,g.s.p+g.s.v*ahead,g.s.size);
            frame.user(2*i+2,g.s.fwd,g.feed);
        }
        V ray=shoals.ray(t),flat=shoals.flatfish(t);
        V d=shoals.ray(t+.04)-ray,fd=shoals.flatfish(t+.04)-flat;
        frame.user(7,ray,shoals.sign);
        frame.user(8,flat,loopTime(t));
        frame.user(9,{atan2f(d.z,d.x),atan2f(fd.z,fd.x),0},0);
        water.drift(frame,t,.84f);frame.upload();
    }
public:
    Scene(int w,int h) {
#ifdef REEF_TEST
        auto start=std::chrono::steady_clock::now();
#endif
        shoals.layout(float(w)/h);
        pipe.init(w,h);frame.init();commonTextures();shadow.init(1536);
        water.sunAir=unit({-.62f,.90f,-.52f}); // over the viewer's shoulder, so the fish show their colours
        water.init(palette);
        const char* env=water.env.c_str();
        Shader grains;grains.build("","",fullscreenVS,grainFS,"shell sand");
        bakeTexture(10,512,grains,pipe.quadVAO);
        opaque.build(env,"",sandVS,sandFS,"sandbank");
        depth.build(env,"#define SHADOW_PASS",sandVS,sandFS,"sandbank depth");
        dust.build(env,"",dustVS,dustFS,"feeding");
        kit.init(species(),env,paint);
        Flat mesh(shoals.world);
        int last=0;
        auto batch=[&]() {
            int end=int(mesh.indices.size());
            Batch b{last,end-last};last=end;return b;
        };
        mesh.floor(shoals.distance);terrain=batch();
        mesh.outcrop(shoals.reef);islet=batch();
        mesh.garden(colony,std::max(2.08f,shoals.half),-1.56f,shoals.reef);
        lips=batch();colony.build(env);
        mesh.disk(true);mesh.disk(false);
        for(int i=0;i<3;++i) for(float d:{-1.f,1.f}) {
            mesh.tube({.309f,-.047f,d*.017f},{.272f,-.19f,d*.054f},{.328f,-.226f,d*.057f},
                      [](float t){return .008f-.005f*t;},9,6,{.91f,.56f,.139f},10,0,0,float(i));
        }
        animals=batch();vao=mesh.upload();
        shoals.stock();
        shadow.aim(water.sunWater(),{0,.42f,2.f},shoals.half+3.2f,5.56f,13);
#ifdef REEF_TEST
        int tris=int(mesh.indices.size()/3)+colony.triangles;
        shoals.each([&](Swimmer& s){auto& m=kit.parts[s.species];tris+=(m.body.count+m.fins.count)/3;});
        fprintf(stderr,"Garden Eels: %d eels, %d triangles at full detail, %.1f ms startup\n",
                colony.total,tris,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        routes("Garden Eels",shoals.world,shoals.cam,shoals.step,[&]{shoals.advance();},
               [&](double t){shoals.view(t);},[&](auto f){shoals.each(f);});
#endif
    }
    void setScale(float s) {pipe.setScale(s);}
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void render(double t) {
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
#ifndef REEF_TEST
        if(t-shoals.time>1) {
            shoals.crossing+=t-shoals.step-shoals.time;
            shoals.time=t-shoals.step;
        }
#endif
        while(shoals.time+shoals.step<=t) shoals.advance();
        float ahead=float(t-shoals.time);
        shoals.view(t);
        auto& cam=shoals.cam;
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e);
            shoals.each([&](Swimmer& s){
                if(k--==0) cam.look(s.p-unit(cross(s.fwd,{0,1,0}))*(s.size*1.36f)+V{0,.09f*s.size,0},s.p);
            });
        }
#endif
        uniforms(t,ahead);
        kit.begin(cam,pipe.H);
        shoals.each([&](Swimmer& s){kit.add(s.species,s.instance(ahead));});
        kit.upload();

        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
        glBindVertexArray(vao);depth.use();
        if(shadow.beginStatic()) islet.draw();
        shadow.beginDynamic();animals.draw();
        kit.draw(true);colony.draw(true);
        GPU_MARK("shadows");
        pipe.beginScene();
        kit.draw(false);
        GPU_MARK("fish");
        glBindVertexArray(vao);opaque.use();
        animals.draw();islet.draw();
        colony.draw(false);
        GPU_MARK("colony");
        glBindVertexArray(vao);opaque.use();
        lips.draw();terrain.draw();
        GPU_MARK("sand");
        water.drawBackground(pipe);
        water.drawParticles(pipe,1900,night>.001f?112:0);
        glDepthMask(GL_FALSE);glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        dust.use();glBindVertexArray(pipe.quadVAO);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,288);
        glDisable(GL_BLEND);glDepthMask(GL_TRUE);
        GPU_MARK("water");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.0f,3.7f,night);
        g.bloom=lerpf(.056f,.109f,night);g.saturation=lerpf(1.18f,.88f,night);
        g.contrast=1.047f;g.vignette=.167f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};
} // namespace eels
using eels::Scene;
