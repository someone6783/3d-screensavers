#pragma once
// A clear trout stream, seen from the bed looking across the current.
// Trout hold station in the slack water behind boulders, slip out to meet
// drifting nymphs and drop back again; the bigger ones take over the best
// places. Grayling work their way round the stones and under a fallen tree,
// and minnows shoal over the gravel.
// Weed streams in the flow, leaves drift on the surface overhead and the
// trees on the bank show through Snell's window.
#include "water.hpp"

namespace stream {

constexpr float flow=.38f; // surface current, towards -x

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.25,.125,.165);
const vec3 HORIZON=vec3(.075,.17,.135), ABOVE=vec3(.12,.28,.24), BELOW=vec3(.03,.07,.055);
const vec3 GLOW_WIDE=vec3(.08,.12,.08), GLOW_NARROW=vec3(.25,.3,.2);
const vec3 AMB_UP=vec3(.36,.5,.44), AMB_SIDE=vec3(.13,.21,.18), AMB_DOWN=vec3(.05,.07,.055);
const vec3 SUN_RGB=vec3(1.,.95,.84)*3.4, WINDOW_RGB=vec3(.6,.85,.7)*1.3;
const vec3 NIGHT_TINT=vec3(.55,.7,1.);
const float NIGHT_LEVEL=.05, DEPTH_DIM=.0;
const float CAUSTIC_SCALE=.55, CAUSTIC_GAIN=2.1;
const float SURFACE_SCALE=.32, SURFACE_CHOP=1.5, MIRROR_GAIN=.74;
const vec3 SNOW_BOX=vec3(14.,3.,10.), SNOW_DRIFT=vec3(-.36,.0,.0), SNOW_TINT=vec3(1.,.95,.8);
const float SNOW_SIZE=.0035;
const float SHAFT_SCALE=.3, SHAFT_RANGE=12.;
const vec3 SHAFT_RGB=vec3(.8,.95,.7)*.35;
)glsl";

// The bed: 0 gravel, 1 river stone, 2 weed, 3 bark, 4 bank and roots.
constexpr auto bedVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam;
out vec3 vWorld,vNormal,vColor;
out vec4 vParam;
flat out int vMat;
void main() {
    vec3 p=aPos, n=aNormal;
    int m=int(aColor.w+.5);
    if(m==2) {
        // Ribbons of weed stream out in the current and ripple along their length.
        float u=aParam.y, ph=aParam.w, len=aParam.x;
        float w=TIME*4.2+ph*6.;
        p.z+=sin(w-u*9.)*.05*u*len+sin(TIME*.7+ph*3.)*.06*u*u*len;
        p.y+=cos(w*.8-u*7.)*.025*u*len;
        n=normalize(n+vec3(0.,0.,cos(w-u*9.)*.5));
    }
    vWorld=p; vNormal=n; vColor=aColor.rgb; vParam=aParam; vMat=m;
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";
constexpr auto bedFS=R"glsl(
in vec3 vWorld,vNormal,vColor;
in vec4 vParam;
flat in int vMat;
#ifdef SHADOW_PASS
void main() {}
#else
out vec4 fragColor;
vec3 rockTone(float id) {
    return id<.3?vec3(.58,.52,.42):id<.5?vec3(.45,.45,.43):id<.68?vec3(.62,.44,.3):
           id<.82?vec3(.26,.26,.27):id<.92?vec3(.4,.42,.34):vec3(.78,.76,.7);
}
// Gravel: pebbles of mixed rock in two sizes, bedded in sand.
vec3 gravel(vec3 p,inout vec3 n) {
    vec3 col=vec3(.52,.46,.36)*(.8+.3*texture(noiseTex,p*.6).r);
    vec2 slope=vec2(0.);
    float ao=1.;
    for(int L=0;L<2;++L) {
        vec2 uv=L==0?p.xz*(6.5/16.):mat2(.8,.6,-.6,.8)*p.xz*(15./16.)+.31;
        vec4 pb=texture(detailTex,uv);
        // Far off, each pixel holds many pebbles: use their mean colour.
        float blur=smoothstep(5.,18.,min(length(dFdx(uv)),length(dFdy(uv)))*2048.);
        float on=mix(smoothstep(0.,.12,pb.a),.8,blur);
        vec3 tone=mix(rockTone(pb.b)*(.8+.35*fract(pb.b*31.7)),vec3(.49,.45,.375),blur);
        col=mix(col,tone,on);
        slope=mix(slope,(pb.xy-.5)*3.5,on);
        ao=min(ao,mix(1.,.78+.22*smoothstep(0.,.5,pb.a),on));
    }
    n=normalize(n+vec3(slope.x,0.,slope.y)*.35);
    float silt=smoothstep(.58,.72,texture(noiseTex,p*.35).r*.7+texture(noiseTex,p*1.3).g*.3);
    col=mix(col,vec3(.5,.44,.33),silt*.6);
    return col*ao;
}
void main() {
    vec3 n=normalize(vNormal);
    vec3 v=normalize(camPos.xyz-vWorld);
    vec3 albedo=vColor;
    float rough=.6, spec=.04, trans=0.;
    int m=vMat;
    if(m==0) {
        // The gravel gives way to the earth of the far bank.
        float earth=smoothstep(5.1,5.5,vWorld.z+texture(noiseTex,vWorld*.8).g*1.2-.6);
        albedo=earth<1.?gravel(vWorld,n):vec3(0.);
        albedo=mix(albedo,vec3(.15,.11,.07)*(.7+.5*texture(noiseTex,vWorld*vec3(3.,1.,3.)).r),earth);
        rough=.65;
    } else if(m==1) {
        // River stone: speckled rock under a film of diatoms on top.
        vec4 a=texture(noiseTex,vWorld*.9+vParam.w), b=texture(noiseTex,vWorld*4.7);
        albedo=vColor*(.72+.45*a.r)*(.9+.2*b.g);
        vec4 g=texture(noiseTex,vWorld*17.);
        albedo*=.78+.44*g.r;
        float speck=smoothstep(.62,.8,g.b*.7+b.b*.3);
        albedo=mix(albedo,vColor.r>.6?vec3(.3):vec3(.75),speck*vParam.z*.7);
        float band=smoothstep(.04,.0,abs(fract(dot(vWorld,vec3(2.1,3.7,1.3))+a.g)-.5)-.44)*step(.8,vParam.w);
        albedo=mix(albedo,vec3(.85,.83,.78),band);
        float film=smoothstep(.2,.9,n.y)*smoothstep(.35,.65,a.b+b.r*.3);
        albedo=mix(albedo,vec3(.22,.21,.09),film*.7);
        n=normalize(n+(b.rgb-.5)*.16+(g.rgb-.5)*.22);
        rough=mix(.32,.55,film); spec=.05;
    } else if(m==2) {
        if(dot(n,v)<0.) n=-n;
        albedo=vec3(.16,.38,.07)*(.8+.35*vParam.y);
        rough=.45; trans=.8;
    } else if(m==3) {
        float g=texture(noiseTex,vec3(vParam.z*6.,vParam.y*4.,vParam.w)).r;
        float groove=smoothstep(.3,.7,abs(fract(vParam.z*18.+g*1.5)-.5)*2.);
        albedo=vec3(.16,.12,.08)*(.6+.6*groove);
        float moss=smoothstep(.2,.8,n.y)*smoothstep(.45,.6,texture(noiseTex,vWorld*1.3).g);
        albedo=mix(albedo,vec3(.14,.2,.06),moss);
        n=normalize(n+(g-.5)*.4*cross(n,vec3(0,1,0)));
        rough=.8;
    } else {
        float g=texture(noiseTex,vWorld*vec3(3.,1.,3.)).r;
        albedo=vec3(.15,.11,.07)*(.7+.5*g);
        rough=.9;
    }
    float ndl=dot(n,sunDir.xyz);
    float sh=shadowAt(vWorld,.0008+.0018*(1.-abs(ndl)));
    vec3 sun=sunLight(vWorld)*sh;
    vec3 col=albedo*(sun*max(ndl,0.)+ambientLight(n,vWorld));
    if(trans>0.) col+=albedo*trans*sun*max(-ndl,0.)*1.5;
    vec3 h=normalize(sunDir.xyz+v);
    float a=rough*rough, a2=a*a, nh=max(dot(n,h),0.);
    float D=min(a2/(PI*pow(nh*nh*(a2-1.)+1.,2.)),40.);
    float fr=spec+(1.-spec)*pow(1.-max(dot(n,v),0.),5.);
    col+=sun*D*fr*max(ndl,0.)*.25;
    col+=envRadiance(reflect(-v,n),vWorld)*fr*.4*(1.-a);
    fragColor=vec4(fog(col,vWorld),1.);
}
#endif
)glsl";

// The pebbles, drawn once into a tile of 16 by 16: slope, kind of rock, height.
constexpr auto pebbleFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec2 x=uv*16., i=floor(x), f=fract(x);
    vec4 best=vec4(0.,0.,0.,-1.);
    for(int y=-1;y<=1;++y) for(int k=-1;k<=1;++k) {
        vec2 g=vec2(k,y), c=mod(i+g,16.);
        vec2 o=hash22(c)*.6+.2;
        vec2 r=f-g-o;
        float h=hash12(c+.5), ang=h*6.283;
        vec2 ax=vec2(.5+.14*h,.34+.12*hash12(c+2.3));
        vec2 q=mat2(cos(ang),-sin(ang),sin(ang),cos(ang))*r/ax;
        float hh=1.-dot(q,q);
        if(hh>best.w) best=vec4(mat2(cos(ang),sin(ang),-sin(ang),cos(ang))*(q/ax),h,hh);
    }
    vec2 slope=-best.xy*.35*inversesqrt(max(best.w,.05));
    pixel=vec4(clamp(slope/3.5+.5,0.,1.),fract(best.z*7.13),max(best.w,0.));
}
)glsl";

// Leaves: most float on the surface, a few sink and tumble in the current.
constexpr auto leafVS=R"glsl(
const int LEAVES=90;
uniform int floating;
uniform vec4 food[8]; // nymphs the trout are after, w = size
out vec2 vQuad;
out vec3 vWorld,vNormal,vColor;
void main() {
    vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    vQuad=q;
    float id=float(gl_InstanceID);
    vec3 h=vec3(hash11(id*.37+.1),hash11(id*.71+.3),hash11(id*1.13+.7));
    float h4=hash11(id*2.9+.2);
    bool sink=gl_InstanceID>=floating;
    const float span=26.;
    float speed=sink?.28:.38;
    float x=camPos.x+mod(h.x*span-loops(speed/span)*span*TIME-camPos.x+span*.5,span)-span*.5;
    float z=mix(-1.6,6.5,h.y);
    vec3 c;
    vec3 a1,a2;
    float size=.035+.03*h4;
    if(!sink) {
        float yaw=h.z*6.283+TIME*rate(.05+.1*h4)*(h.x>.5?1.:-1.);
        a1=vec3(cos(yaw),0.,sin(yaw)); a2=vec3(-sin(yaw),0.,cos(yaw));
        c=vec3(x,SURFACE-.008,z);
    } else {
        float life=fract(h.z+TIME*loops(.025*(.6+.8*h4)));
        float y=mix(SURFACE-.1,-1.,life);
        c=vec3(x,y,z);
        float t=TIME*rate(.6+h4)+id;
        a1=normalize(vec3(cos(t),sin(t*.7)*.6,sin(t)));
        a2=normalize(cross(a1,normalize(vec3(sin(t*.5),1.,cos(t*.8)))));
    }
    int nymph=gl_InstanceID-LEAVES;
    if(nymph>=0) {c=food[nymph].xyz; size=food[nymph].w;}
    vec3 nrm=normalize(cross(a1,a2));
    float curl=.25*q.y*q.y;
    vWorld=c+(a1*q.x*1.25+a2*q.y*.7)*size+nrm*curl*size;
    vNormal=nrm;
    float k=hash11(id*5.3+.9);
    vColor=k<.3?vec3(.75,.55,.08):k<.55?vec3(.7,.25,.04):k<.8?vec3(.35,.2,.08):vec3(.3,.45,.08);
    if(nymph>=0) vColor=vec3(.8,.72,.45);
    gl_Position=viewProj*vec4(vWorld,1.);
}
)glsl";
constexpr auto leafFS=R"glsl(
in vec2 vQuad;
in vec3 vWorld,vNormal,vColor;
out vec4 fragColor;
void main() {
    float x=vQuad.x, y=vQuad.y;
    float w=.95*sqrt(max(0.,1.-x*x))*(1.-.35*x)*(1.+.1*sin(x*20.));
    float stem=step(x,-.85)*step(-1.,x)*step(abs(y),.05);
    float inside=max(step(abs(y),w),stem);
    if(inside<.5) discard;
    vec3 n=normalize(vNormal), v=normalize(camPos.xyz-vWorld);
    if(dot(n,v)<0.) n=-n;
    float vein=smoothstep(.06,.0,abs(y))+smoothstep(.04,.0,abs(fract((x+abs(y))*3.5)-.5)-.4)*.5;
    vec3 albedo=vColor*(1.-.25*vein);
    vec3 sun=sunLight(vWorld);
    float ndl=dot(n,sunDir.xyz);
    vec3 col=albedo*(sun*max(ndl,0.)+ambientLight(n,vWorld));
    col+=albedo*sun*max(-ndl,0.)*.9;
    fragColor=vec4(fog(col,vWorld),1.);
}
)glsl";

// Bubbles from the riffle upstream: carried down by the current, rising to
// the surface where they ride along for a while.
constexpr auto bubbleVS=R"glsl(
out vec2 vQuad;
out vec3 vColor;
void main() {
    vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    vQuad=q;
    float id=float(gl_InstanceID);
    vec3 h=vec3(hash11(id*.53+.2),hash11(id*.97+.6),hash11(id*1.71+.4));
    float h4=hash11(id*3.1+.8);
    const float life=PERIOD/393.;
    float t=fract(TIME/life+h.x)*life;
    float x=camPos.x+7.-.4*t+h.y*1.5;
    float z=mix(-.5,5.,h.z);
    float y0=mix(-.9,-.3,h4);
    float rise=.06+.12*h4;
    float y=min(y0+rise*t,SURFACE-.004);
    vec3 p=vec3(x,y,z)+vec3(0.,0.,sin(t*3.+id)*.02);
    float size=.0015+.004*h4*h4;
    float dist=length(p-camPos.xyz);
    float px=dist*TANFOV*2./clipInfo.w;
    float r=max(size,px*1.2);
    float fade=smoothstep(0.,1.,t)*smoothstep(life,life-2.,t);
    vec3 env=envRadiance(vec3(0,1,0),p)*.6+sunLight(p)*.25;
    vColor=env*fade*size*size/(r*r)*exp(-SIGMA*dist);
    gl_Position=viewProj*vec4(p+(camRight.xyz*q.x+camUp.xyz*q.y)*r,1.);
}
)glsl";
constexpr auto bubbleFS=R"glsl(
in vec2 vQuad;
in vec3 vColor;
out vec4 pixel;
void main() {
    float r=length(vQuad);
    if(r>1.) discard;
    float ring=smoothstep(.6,.95,r)*smoothstep(1.,.93,r);
    float glint=smoothstep(.3,.0,length(vQuad-vec2(-.35,.4)));
    pixel=vec4(vColor*(ring*1.6+glint*2.5+.15),0.);
}
)glsl";

constexpr auto paint=R"glsl(
float spots(vec2 q,float density,float size,float seed) {
    vec3 c=cells(q*density+seed*13.);
    return smoothstep(size,size*.55,c.x)*step(.25,c.y);
}
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x, v=d.y;
    float m=fbm3(vec3(lp.xy*6.,seed*5.));
    vec2 q=vec2(s*1.,lp.y*1.);
    if(species==0) {
        // Rainbow trout: olive back, a pink band, silver belly, black spots.
        vec3 back=vec3(.16,.2,.1), flank=vec3(.62,.62,.56), belly=vec3(.9,.9,.86);
        k.albedo=mix(mix(belly,flank,smoothstep(-.8,-.25,v)),back,smoothstep(.15,.6,v))*(.88+.25*m);
        float band=exp(-pow((v-.02-.08*sin(s*4.))/.2,2.))*smoothstep(.06,.2,s)*(1.-smoothstep(.72,.8,s));
        k.albedo=mix(k.albedo,vec3(.78,.3,.32),band*.75);
        k.albedo=mix(k.albedo,vec3(.75,.32,.32),operculum(d,.21)*.6);
        float sp=spots(q,vec2(40.,40.).x,.17,seed)*smoothstep(-.35,.1,v);
        k.albedo=mix(k.albedo,vec3(.03,.03,.025),sp);
        k.silver=mix(.55,.15,smoothstep(.1,.5,v)); k.irid=.35; k.scale=.008; k.rough=.3;
        k.albedo*=1.-.55*mouthLine(lp,d,.12,.0,-.02,.005);
        k.albedo*=1.-.3*gill(d,.21,.008);
    } else if(species==1) {
        // Brown trout: bronze and gold, black spots and red spots with pale halos.
        vec3 back=vec3(.22,.15,.06), flank=vec3(.62,.48,.22), belly=vec3(.88,.78,.5);
        k.albedo=mix(mix(belly,flank,smoothstep(-.8,-.2,v)),back,smoothstep(.2,.7,v))*(.85+.3*m);
        vec3 c=cells(q*vec2(44.,44.)+seed*11.);
        float irregular=.12+.05*hash12(vec2(c.y*91.,seed));
        float spot=smoothstep(irregular,irregular*.6,c.x)*step(.35,c.y)*smoothstep(-.4,.1,v)*smoothstep(.04,.12,s);
        float halo=smoothstep(irregular*1.6,irregular*1.1,c.x)*step(.35,c.y)*smoothstep(-.4,.1,v);
        bool red=c.y>.82 && abs(v)<.3;
        k.albedo=mix(k.albedo,k.albedo*1.35+.05,halo*.35*float(red));
        k.albedo=mix(k.albedo,red?vec3(.62,.12,.06):vec3(.07,.045,.03),spot*.9);
        k.silver=.2; k.irid=.15; k.scale=.008; k.rough=.34;
        k.albedo*=1.-.55*mouthLine(lp,d,.13,.0,-.02,.005);
        k.albedo*=1.-.3*gill(d,.22,.008);
    } else if(species==2) {
        // Grayling: silver grey and bronze with fine dark stripes.
        vec3 back=vec3(.2,.2,.19), flank=vec3(.6,.58,.55), belly=vec3(.85,.85,.82);
        k.albedo=mix(mix(belly,flank,smoothstep(-.8,-.3,v)),back,smoothstep(.2,.65,v))*(.85+.3*m);
        float stripe=smoothstep(.25,.05,abs(fract(v*4.5)-.5))*smoothstep(-.6,-.2,v)*.35;
        k.albedo*=1.-stripe;
        k.albedo=mix(k.albedo,vec3(.03),spots(q,30.,.12,seed)*smoothstep(.3,.12,s)*smoothstep(-.3,.2,v));
        k.albedo=mix(k.albedo,k.albedo*vec3(1.15,.95,.8),smoothstep(-.2,.4,v)*.5);
        k.silver=.55; k.irid=.45; k.scale=.011; k.rough=.28;
        k.albedo*=1.-.5*mouthLine(lp,d,.05,-.005,-.01,.004);
    } else {
        // Minnow: olive back, dark blotches along the flank, gold belly.
        vec3 back=vec3(.2,.22,.12), belly=vec3(.85,.75,.45);
        k.albedo=mix(belly,back,smoothstep(-.4,.2,v))*(.85+.3*m);
        float blot=smoothstep(.3,.1,abs(fract(s*14.)-.5))*exp(-pow(v/.25,2.))*smoothstep(.15,.3,s);
        k.albedo=mix(k.albedo,vec3(.06,.07,.05),blot*.7);
        k.silver=.45; k.irid=.3; k.scale=.02;
    }
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float u=d.x, r=d.y;
    float n=fin==4?22.:fin==5?12.:16.;
    float ray=smoothstep(.42,.0,abs(fract(u*n)-.5));
    float edge=1.-smoothstep(.82,1.,r-.06*ray);
    k.alpha=(.55+.3*ray)*edge; k.trans=.5; k.rough=.45;
    vec2 q=lp.xy;
    if(species==0) {
        k.albedo=vec3(.38,.36,.3);
        if(fin==1 || fin==4 || fin==7) k.albedo=mix(k.albedo,vec3(.03),spots(q,40.,.2,seed));
        if(fin==6 || fin==3) k.albedo=mix(vec3(.75,.55,.5),vec3(.95),smoothstep(.75,.9,r));
    } else if(species==1) {
        k.albedo=vec3(.45,.35,.18);
        if(fin==1) k.albedo=mix(k.albedo,vec3(.04),spots(q,40.,.2,seed));
        if(fin==7) k.albedo=vec3(.8,.25,.08);
        if(fin==6 || fin==3) k.albedo=mix(k.albedo,vec3(.9,.85,.7),smoothstep(.7,.9,r));
    } else if(species==2) {
        k.albedo=vec3(.35,.32,.32);
        if(fin==1) {
            // The sail: rows of dark spots, a crimson margin and iridescence.
            float sp=spots(q,34.,.25,seed);
            k.albedo=mix(vec3(.3,.25,.3),vec3(.05,.02,.05),sp);
            k.albedo=mix(k.albedo,vec3(.75,.15,.25),smoothstep(.7,.92,r));
            k.irid=.8; k.alpha=(.75+.2*ray)*edge;
        }
        if(fin==6) k.albedo=vec3(.5,.3,.35);
    } else {
        k.albedo=vec3(.4,.38,.25); k.alpha*=.6;
        if(fin==5 || fin==6) k.albedo=vec3(.7,.35,.2);
    }
}
void eyePaint(inout Skin k,float r) {}
)glsl";

SCAN(trout,"trout")
SCAN(brown_trout,"brown-trout")
SCAN(ayu,"ayu")
SCAN(minnow,"minnow")

inline std::vector<Spec> species() {
    std::vector<Spec> out(4);
    auto salmonid=[](Spec& s) {
        s.body={{0,.022f,-.022f,.018f},{.05f,.07f,-.06f,.045f},{.12f,.10f,-.09f,.06f},{.25f,.115f,-.105f,.065f},
                {.40f,.11f,-.10f,.06f},{.55f,.09f,-.08f,.05f},{.68f,.06f,-.05f,.032f},{.76f,.05f,-.045f,.024f},
                {.80f,.048f,-.043f,.022f}};
        s.bodyEnd=.80f; s.nose=.04f; s.keel=.15f;
        s.dorsal={.33f,.47f,.05f,.10f,.03f,.3f,.5f,1.f};
        s.adipose={.66f,.71f,.01f,.025f,.015f,.5f,.7f,1.f};
        s.anal={.60f,.70f,.05f,.08f,.02f,.3f,.6f,1.f};
        s.caudal={.26f,.18f,.12f,1.4f,0};
        s.pectoral={.17f,-.05f,.11f,.03f,.5f,.3f};
        s.pelvic={.44f,0,.08f,.02f,.3f,.5f};
        s.eyeS=.075f; s.eyeY=.03f; s.eyeR=.022f; s.iris={.8f,.68f,.38f}; s.pupil=.6f;
        s.waves=1.f; s.stiffness=2.3f; s.pivot=.36f; s.amplitude=.9f;
        s.rings=48; s.sides=28;
    };
    salmonid(out[0]);
    salmonid(out[1]);
    out[1].body[3]={.25f,.12f,-.11f,.068f};
    out[1].caudal.fork=.02f;
    out[0].scan=scan_trout; out[0].look={1,.4f,.3f,.15f,.5f}; out[0].look.live(1.4f,1.45f);
    out[1].scan=scan_brown_trout; out[1].look={1.15f,.25f,.32f,.1f,.45f}; out[1].look.live(1.5f,1.4f);
    {
        Spec& s=out[2]; // Grayling
        salmonid(s);
        s.body={{0,.018f,-.02f,.015f},{.05f,.06f,-.05f,.04f},{.12f,.09f,-.08f,.055f},{.25f,.11f,-.10f,.06f},
                {.40f,.105f,-.095f,.056f},{.55f,.085f,-.075f,.046f},{.68f,.055f,-.045f,.03f},{.76f,.045f,-.04f,.022f},
                {.80f,.043f,-.038f,.02f}};
        s.dorsal={.26f,.58f,.07f,.19f,.15f,.62f,.25f,.55f};
        s.adipose={.66f,.70f,.01f,.02f,.012f,.5f,.7f,1.f};
        s.caudal={.28f,.19f,.38f,1.3f,0};
        s.pelvic={.42f,0,.09f,.025f,.3f,.5f};
        s.eyeS=.065f; s.eyeY=.025f; s.eyeR=.024f; s.iris={.75f,.6f,.45f};
        s.scan=scan_ayu; s.look=ScanLook::silvery(); s.look.live(1.4f,1.3f);
    }
    {
        Spec& s=out[3]; // Minnow
        s.body={{0,.02f,-.02f,.016f},{.05f,.06f,-.05f,.04f},{.15f,.085f,-.075f,.05f},{.35f,.085f,-.07f,.048f},
                {.55f,.06f,-.05f,.036f},{.70f,.04f,-.035f,.022f},{.78f,.035f,-.03f,.018f}};
        s.bodyEnd=.78f; s.nose=.04f;
        s.dorsal={.42f,.52f,.05f,.07f,.03f,.3f,.6f,1.f};
        s.anal={.56f,.64f,.04f,.05f,.02f,.3f,.6f,1.f};
        s.caudal={.22f,.16f,.35f,1.3f,0};
        s.pectoral={.16f,-.04f,.08f,.02f,.5f,.3f};
        s.pelvic={.38f,0,.06f,.015f,.3f,.5f};
        s.eyeS=.07f; s.eyeY=.02f; s.eyeR=.03f; s.iris={.8f,.7f,.4f};
        s.waves=1.1f; s.stiffness=2.f; s.pivot=.38f;
        s.scan=scan_minnow; s.look={1,.35f,.32f,.12f,.5f}; s.look.live(1.4f,1.4f);
        s.rings=18; s.sides=10; s.detail=0;
    }
    return out;
}

inline float vnoise(float x,float z,unsigned seed) {
    int i=int(floorf(x)), j=int(floorf(z));
    float fx=x-i, fz=z-j;
    auto h=[&](int a,int b) {return noise(unsigned(a)*73856093u^unsigned(b)*19349663u^seed);};
    float u=fx*fx*(3-2*fx), v=fz*fz*(3-2*fz);
    return lerpf(lerpf(h(i,j),h(i+1,j),u),lerpf(h(i,j+1),h(i+1,j+1),u),v);
}
// The channel deepens in the middle and shelves up to the far bank.
inline float bed(float x,float z) {
    float h=-1.32f+.18f*(vnoise(x*.25f,z*.25f,3)-.5f)+.05f*(vnoise(x*1.1f,z*1.1f,9)-.5f);
    h+=.55f*ease((z-3.2f)/2.6f)+.6f*ease((z-5.6f)/1.4f);
    h+=.35f*ease((-1.8f-z)/2.f);
    return std::min(h,-.05f);
}

struct Stone {V c,r; float yaw; bool big;};
struct Rod {V a,b; float ra,rb;}; // the tree and its branches

struct Bed: PropMesh {
    Random rnd{777};
    std::vector<Stone> stones;
    std::vector<Rod> rods;
    static bool cameraZone(float x,float z) {return z<-1.2f && fabsf(x)<3.5f;}
    void terrain() {
        const int rows=150, cols=260;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=i/float(rows);
            float z=-4+14*powf(t,1.15f), x=-16+32.f*j/cols;
            float y=bed(x,z), e=.03f;
            V n=unit({bed(x-e,z)-bed(x+e,z),2*e,bed(x,z-e)-bed(x,z+e)});
            add({x,y,z},n,{0,0,0},0);
        }
    }
    // A smooth, flattened river stone of the given size and orientation.
    void stone(V c,V r,float yaw,float tilt,V color,float speckle,int rings) {
        int sides=rings*2;
        float ph[4]; for(float& f:ph) f=rnd(0,tau);
        V ax={cosf(yaw),0,sinf(yaw)}, az={-sinf(yaw),0,cosf(yaw)};
        float seed=rnd();
        auto surf=[&](float u,float v) {
            float a=tau*u,b=pi*v;
            V d={cosf(a)*sinf(b),-cosf(b),sinf(a)*sinf(b)};
            float h=1+.06f*sinf(d.x*2.1f+d.z*1.6f+ph[0])*cosf(d.y*2.3f+ph[1])+.03f*sinf(d.x*4.f-d.z*3.f+ph[2]);
            V q=mul(r,d)*h;
            q.y=std::max(q.y,-r.y*.55f);
            V w=ax*q.x+V{0,q.y,0}+az*q.z;
            w=rotate(w,ax,tilt);
            return c+w;
        };
        for(int i=0;i<=rings;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rings,sides);
            float v=i/float(rings), u=j/float(sides);
            float vs=std::clamp(v,.003f,.997f);
            V p=surf(u,v);
            V n=cross(surf(u,vs+.004f)-surf(u,vs-.004f),surf(u+.004f,vs)-surf(u-.004f,vs));
            if(dot(n,p-c)<0) n=neg(n);
            if(i==0) n={0,-1,0};
            if(i==rings) n={0,1,0};
            add(p,n,color,1,0,0,speckle,seed);
        }
    }
    V rockColor() {
        float k=rnd();
        V c=k<.28f?V{.5f,.48f,.45f}:k<.5f?V{.55f,.45f,.33f}:k<.65f?V{.2f,.2f,.21f}:k<.8f?V{.52f,.34f,.22f}:k<.92f?V{.36f,.38f,.31f}:V{.7f,.68f,.64f};
        return c*rnd(.8f,1.15f);
    }
    float top(float x,float z) const {
        float y=bed(x,z);
        for(auto& s:stones) {
            float dx=x-s.c.x, dz=z-s.c.z, d2=dx*dx+dz*dz;
            if(d2<s.r.z*s.r.z*.5f) y=std::max(y,s.c.y+s.r.y*.55f);
        }
        return y;
    }
    void stones_() {
        // Boulders the fish hold behind and swim around, then cobbles packed
        // over the gravel.
        const struct {float x,z,r,h;} big[]={
            {1.55f,.65f,.29f,.95f},{-1.05f,1.35f,.36f,1.f},{.9f,2.35f,.42f,1.05f},{3.3f,1.7f,.40f,.95f},{-2.9f,.55f,.30f,.9f},
            {-3.4f,2.7f,.42f,.95f},{2.9f,3.9f,.5f,.95f},{6.4f,1.3f,.46f,.95f},{-6.3f,1.9f,.48f,.95f},{7.4f,3.7f,.5f,.9f},{-8.7f,3.4f,.5f,.9f},
        };
        for(auto& b:big) {
            float r=b.r*rnd(.95f,1.08f);
            V c={b.x,bed(b.x,b.z)+r*b.h*.35f,b.z}, half={r*1.25f,r*b.h,r};
            float yaw=rnd(-.5f,.5f);
            stone(c,half,yaw,rnd(-.12f,.12f),rockColor(),rnd(),20);
            stones.push_back({c,half,yaw,true});
        }
        for(int k=0;k<6000 && stones.size()<900;++k) {
            float x=rnd(-12,12), z=rnd(-3.f,6.5f);
            if(cameraZone(x,z)) continue;
            float near=std::clamp(1.f-(z+3.f)/9.f,0.f,1.f);
            float r=rnd(.04f,.11f)+rnd()*rnd()*.16f*(1-near*.5f);
            bool ok=true;
            for(auto& s:stones) {float dx=s.c.x-x,dz=s.c.z-z,m=s.r.z+r; if(dx*dx+dz*dz<m*m*.55f) {ok=false; break;}}
            if(!ok) continue;
            V c={x,bed(x,z)+r*.12f,z}, half={r*rnd(1.1f,1.5f),r*rnd(.45f,.65f),r};
            float yaw=rnd(0,tau);
            stone(c,half,yaw,rnd(-.25f,.25f),rockColor(),rnd(),r>.12f?12:7);
            stones.push_back({c,half,yaw,false});
        }
    }
    void weed(V base,float len,int ribbons) {
        float ph=rnd(0,tau);
        for(int k=0;k<ribbons;++k) {
            V root=base+V{rnd(-.08f,.08f),0,rnd(-.08f,.08f)};
            float l=len*rnd(.6f,1.1f), w=rnd(.016f,.028f);
            float rise=rnd(.15f,.4f), side=rnd(-.15f,.15f);
            int rows=18;
            for(int i=0;i<=rows;++i) {
                float u=i/float(rows);
                // Bent down by the current, curving from upright to streaming.
                V c=root+V{-l*u*(.35f+.65f*u),l*rise*sinf(u*1.9f)*(1-.4f*u)+.02f,l*side*u};
                V dir=unit(V{-(.35f+1.3f*u),rise*1.9f*cosf(u*1.9f)*(1-.4f*u),side});
                V across=unit(cross(dir,{0,1,0}));
                V n=cross(across,dir);
                for(int j=0;j<2;++j) {
                    if(i<rows && j==0) indices.insert(indices.end(),{unsigned(vertices.size()),unsigned(vertices.size()+2),unsigned(vertices.size()+1),
                                                         unsigned(vertices.size()+1),unsigned(vertices.size()+2),unsigned(vertices.size()+3)});
                    add(c+across*(w*(j?1:-1)*(1-.5f*u)),n,{0,0,0},2,l,u,float(j),ph+k*.37f);
                }
            }
        }
    }
    void log() {
        // A fallen tree, its root end on the bed and the other propped on a
        // boulder, with room to swim underneath.
        V a={-4.9f,0,2.35f}, b={.75f,0,3.05f};
        a.y=bed(a.x,a.z)+.12f; b.y=bed(b.x,b.z)+.80f;
        auto bark=[&](V p0,V ctrl,V p1,float r0,float r1,int rows,float seed) {
            V axis0=unit(p1-p0);
            V side=unit(cross(axis0,{0,1,0})), last=p0;
            float lr=r0;
            for(int i=0;i<=rows;++i) {
                float t=i/float(rows);
                V p=p0*((1-t)*(1-t))+ctrl*(2*t*(1-t))+p1*(t*t);
                V d=unit((ctrl-p0)*(2*(1-t))+(p1-ctrl)*(2*t));
                V u=unit(cross(d,side)), w=cross(u,d);
                float r=lerpf(r0,r1,t);
                for(int j=0;j<=10;++j) {
                    cell(i,j,rows,10);
                    float ang=tau*j/10;
                    V rad=u*cosf(ang)+w*sinf(ang);
                    add(p+rad*r*(1+.06f*sinf(ang*3+t*9)),rad,{0,0,0},3,0,t*length(p1-p0),j/10.f,seed);
                }
                if(i>0) rods.push_back({last,p,lr,r});
                last=p; lr=r;
            }
        };
        bark(a,mix(a,b,.5f)+V{0,.05f,0},b,.17f,.10f,24,.1f);
        for(int k=0;k<6;++k) {
            float t=.12f+k*.15f;
            V p=mix(a,b,t)+V{0,.05f,0};
            V d=unit(V{rnd(-.6f,.6f),rnd(.0f,.5f)*(k%3==1?-1.f:1.f),(k%2?1.f:-1.f)*rnd(.4f,1)});
            float l=rnd(.4f,.8f);
            bark(p,p+d*(l*.5f)+V{0,-.05f,0},p+d*l+V{0,-.15f,0},.035f,.012f,8,k*.3f);
        }
    }
    void roots() {
        // Fine roots hang from the undercut far bank.
        for(int k=0;k<70;++k) {
            float x=rnd(-12,12), z=rnd(6.f,6.8f);
            V a={x,-.06f,z}, b={x+rnd(-.3f,.3f),-.06f-rnd(.2f,.6f),z-rnd(0,.4f)};
            tube(a,mix(a,b,.5f)+V{rnd(-.1f,.1f),0,-.1f},b,[](float t){return .012f*(1-.8f*t);},8,4,{0,0,0},4);
        }
    }
};

// A trout keeps a post out of the current and leaves it only to feed.
struct Trout {
    Swimmer s;
    int post=-1;
    bool feeding=false;
    double next=0,until=0;
    V food{};
};

class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Camera cam;
    Water water;
    Mirror mirror;
    Shader bedShader,bedShadow,leafShader,bubbleShader;
    GLuint bedVAO=0;
    Batch terrainPart,stonePart,weedPart;
    std::vector<Stone> boulders;
    World world;
    std::vector<V> posts;
    std::vector<Trout> trout;
    std::vector<Explorer> grayling;
    Shoal minnows;
    double simulated=0,previous=0,reshuffle=6;
    unsigned dice=0;
    float night=0,target=0;
    static constexpr float step=1.f/60;
    void place(double t,Camera& c) const {
        const double ft=t;
        V eye={.9f*sinf(ft*.017f)+.35f*sinf(ft*.041f+1),-.80f+.06f*sinf(ft*.021f),-1.85f+.2f*sinf(ft*.013f+2)};
        float yaw=-.10f*sinf(ft*.017f+.3f)+.05f*sinf(ft*.031f);
        float pitch=-.01f+.03f*sinf(ft*.019f);
        c.look(eye,eye+V{sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)});
    }
    // The water runs slower near the bed and in the lee of the boulders.
    V current(V p) const {
        float deep=sat((p.y-bed(p.x,p.z))/.5f), run=flow*(.35f+.65f*deep);
        for(auto& b:boulders) {
            float back=(b.c.x-p.x)/b.r.x;
            if(back<0 || back>4) continue;
            float side=(p.z-b.c.z)/b.r.z, up=(p.y-b.c.y)/b.r.y;
            run*=1-.7f*sat(1.2f-side*side)*sat(1.5f-up)*(1-back*.25f);
        }
        return {-run,0,0};
    }
    // Leave room for the camera, and stay between the surface and the banks.
    V polite(const Swimmer& s,const Camera& c) const {
        V f{};
        V d=s.p-c.pos; float l=length(d), r=.75f+s.size*.8f;
        if(l<r) f=f+d*((r-l)*1.6f/std::max(l,.05f));
        float roof=-.07f-s.size*.13f;
        if(s.p.y>roof) f.y-=(s.p.y-roof)*4;
        if(s.p.z>4.9f) f.z-=(s.p.z-4.9f)*1.5f;
        if(s.p.z<c.pos.z+.5f) f.z+=(c.pos.z+.5f-s.p.z)*1.5f;
        return f;
    }
    // Fish are steered through the water, which itself is moving.
    void swim(Swimmer& s,V wanted,V c) {
        s.steer(world.guide(s,wanted,step)-c,step);
        s.move(step);
        s.p=s.p+c*step;
        world.settle(s,step);
        s.animate(step);
    }
    int freePost(const Trout& f,const Camera& c,Random& rnd,float rank) const {
        float total=0; int best=-1;
        for(int i=0;i<int(posts.size());++i) if(i!=f.post) {
            V d=posts[i]-c.pos;
            float k=1.2f-sat((fabsf(dot(d,c.right))-c.halfWidth(d.z)*.7f)/1.5f);
            k/=.5f+length(posts[i]-f.s.p)*.5f;
            for(auto& o:trout) if(o.post==i) k*=o.s.size<rank?.5f:0;
            total+=k;
            if(k>0 && rnd()*total<k) best=i;
        }
        return best;
    }
    void live(Trout& f,double t,const Camera& c) {
        Swimmer& s=f.s;
        const V cur=current(s.p), post=posts[f.post];
        V want;
        if(!f.feeding && t>f.next && length(post-s.p)<s.size*.5f) {
            // Something edible comes down with the current, to one side or above.
            Random rnd(++dice*31u);
            float ground=bed(s.p.x+1.4f,s.p.z);
            f.food=s.p+V{rnd(1.3f,2.2f),0,rnd(-.7f,.7f)};
            f.food.y=lerpf(ground+.35f,rnd()<.35f?-.03f:-.2f,rnd(.3f,1.f));
            if(world.at(f.food)>.12f) {f.feeding=true; f.until=t+5;}
            else f.next=t+.5f;
        }
        s.maxTurn=1.7f; s.accel=.9f; s.maxPitch=.5f;
        if(f.feeding) {
            f.food=f.food+current(f.food)*step+V{0,-.01f*step,0};
            V mouth=s.p+s.fwd*(s.size*.38f), to=f.food-mouth;
            float d=length(to);
            // Meet it where it will be, unhurried until it is close.
            V aim=to+current(f.food)*std::min(d/.9f,1.2f);
            float pace=d<1.1f?.75f:.12f;
            want=unit(aim)*pace;
            want.x=std::max(want.x,.35f*cur.x);
            s.maxTurn=3.4f; s.accel=2.6f; s.maxPitch=.85f;
            if(d<.07f || t>f.until || f.food.x<mouth.x-.12f) {
                Random rnd(++dice*17u);
                f.feeding=false;
                f.next=t+rnd(5,18);
            }
        } else {
            // Hang in the slack water with small corrections, easing back
            // downstream tail first when ahead of the place.
            const double ft=t;
            V goal=post+V{.05f*sinf(ft*.31f+s.seed*9),.025f*sinf(ft*.47f+s.seed*4),.07f*sinf(ft*.23f+s.seed*7)};
            V to=goal-s.p;
            float d=length(to);
            want=to*(std::min(d*1.1f,d>1.2f?.55f:.34f)/std::max(d,.01f));
            if(d<2.5f) want.x=std::max(want.x,cur.x*.8f-.02f);
        }
        want=want+polite(s,c);
        for(auto& o:trout) if(&o!=&f) want=want+giveWay(s,o.s);
        for(auto& g:grayling) want=want+giveWay(s,g.s);
        swim(s,want,cur);
    }
    void live(Explorer& e,double t,const Camera& c) {
        Swimmer& s=e.s;
        V want=e.wish(world,t,[&](const World::Feature& f) {
            V d=f.c-c.pos;
            float z=dot(d,c.fwd), x=fabsf(dot(d,c.right));
            if(z<1.f || z>8) return 0.f;
            return (.03f+1-sat((x-c.halfWidth(z)*.8f)/1.5f))*(1.3f-z/8);
        });
        want=want+polite(s,c);
        for(auto& o:grayling) if(&o!=&e) want=want+giveWay(s,o.s);
        for(auto& o:trout) want=want+giveWay(s,o.s);
        swim(s,want,current(s.p));
    }
    void advance(double t) {
        Camera c=cam;
        place(t,c);
        if(t>reshuffle) {
            // Now and then one looks for a better place. A bigger fish turns a
            // smaller one out of its own, which has to find another.
            Random rnd(++dice*53u);
            reshuffle=t+rnd(7,15);
            Trout& f=trout[std::min(int(trout.size())-1,int(rnd()*trout.size()))];
            int to=f.feeding?-1:freePost(f,c,rnd,f.s.size);
            if(to>=0) {
                for(auto& o:trout) if(&o!=&f && o.post==to) {
                    int other=freePost(o,c,rnd,0);
                    if(other<0) other=f.post;
                    o.post=other; o.feeding=false; o.next=t+rnd(5,15);
                    o.s.startle(.45f);
                }
                f.post=to; f.next=t+rnd(4,12);
            }
        }
        for(auto& f:trout) live(f,t,c);
        for(auto& g:grayling) live(g,t,c);
        const double ft=t;
        V mid={c.pos.x+(c.halfWidth(2.6f)*.7f)*sinf(ft*.041f+.4f),-1.f+.10f*sinf(ft*.09f),.55f+.75f*sinf(ft*.027f+1)};
        minnows.step(world,step,[&](Swimmer& s,size_t) {
            V rel=mid-s.p; rel.y*=2;
            float d=length(rel);
            V go=current(s.p)*-1.f+rel*(minnows.speed*std::min(1.2f,std::max(0.f,d-.45f)*1.6f)/std::max(d,.05f));
            go=go+V{sinf(ft*.5f+s.seed*40),.3f*sinf(ft*.61f+s.seed*70),cosf(ft*.43f+s.seed*50)}*(minnows.speed*.25f);
            auto wary=[&](const Swimmer& big) {
                V e=s.p-big.p; float l=length(e), m=big.size*.5f+.2f+length(big.v)*.25f;
                if(l<m) {go=go+e*((m-l)*3/std::max(l,.05f)); if(length(big.v)>.45f) s.startle(1-.5f*l/m);}
            };
            for(auto& f:trout) wary(f.s);
            for(auto& g:grayling) wary(g.s);
            return go+polite(s,c);
        });
        simulated+=step;
    }
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(2048);
        water.sunAir=unit({-.25f,.85f,-.45f});
        water.init(palette,"#define SKY_TREES\n#define MIRROR_TEX\n#define CAUSTIC_FADE .16\n#define SHAFT_STEPS 9");
        kit.init(species(),water.env.c_str(),paint);
        bedShader.build(water.env.c_str(),"",bedVS,bedFS,"stream bed");
        bedShadow.build(water.env.c_str(),"#define SHADOW_PASS",bedVS,bedFS,"stream bed shadow");
        leafShader.build(water.env.c_str(),"",leafVS,leafFS,"leaves");
        bubbleShader.build(water.env.c_str(),"",bubbleVS,bubbleFS,"bubbles");
        Shader pebbles;
        pebbles.build(water.env.c_str(),"",fullscreenVS,pebbleFS,"pebbles");
        bakeTexture(10,2048,pebbles,pipe.quadVAO);
        cam.aspect=float(w)/h;
        cam.fovy=fitFov(46,cam.aspect);
        cam.far=40;
        cam.near=.03f;
        {
            Bed b;
            b.terrain();
            int ground=b.indices.size();
            b.stones_();
            b.log();
            int split=b.indices.size();
            for(int k=0;k<46;++k) {
                float x=b.rnd(-10,10), z=b.rnd(-.6f,5.f);
                if(Bed::cameraZone(x,z)) continue;
                b.weed({x,b.top(x,z)-.02f,z},b.rnd(.5f,1.2f),6+int(b.rnd()*6));
            }
            bedVAO=b.upload();
            terrainPart={0,ground};
            stonePart={ground,split-ground};
            weedPart={split,int(b.indices.size())-split};
            // The fish see the bed, the stones and the tree.
            world.init({-12.5f,-1.65f,-3.5f},{12.5f,.05f,6.8f},.1f,.6f);
            world.floor(bed);
            for(auto& s:b.stones) {
                if(s.r.z<.08f) continue;
                V ax={cosf(s.yaw),0,sinf(s.yaw)}, az={-sinf(s.yaw),0,cosf(s.yaw)};
                float m=std::max(s.r.x,s.r.z);
                world.shape(s.c-V{m,s.r.y,m},s.c+V{m,s.r.y,m},[&](V p) {
                    V d=p-s.c, q={dot(d,ax)/s.r.x,d.y/s.r.y,dot(d,az)/s.r.z};
                    float l=length(q), g=length(V{q.x/s.r.x,q.y/s.r.y,q.z/s.r.z});
                    return g>1e-5f?l*(l-1.04f)/g:-.1f;
                });
                if(!s.big) continue;
                boulders.push_back(s);
                world.features.push_back({s.c+V{0,s.r.y*.45f,0},s.r.z*1.12f,s.r.y*.5f});
                // Room behind it, beside its tail and on the cushion of water in front.
                float y=bed(s.c.x-m-.3f,s.c.z)+.27f;
                posts.push_back({s.c.x-m-.34f,y,s.c.z-.04f});
                posts.push_back({s.c.x-m*.75f-.3f,y+.17f,s.c.z-s.r.z*.75f-.22f});
                posts.push_back({s.c.x+m+.34f,y+.08f,s.c.z-.15f});
            }
            for(auto& r:b.rods) world.capsule(r.a,r.b,r.ra,r.rb);
            for(float t:{.3f,.6f,.85f}) {
                V a=b.rods[0].a, z=b.rods[23].b;
                world.features.push_back({mix(a,z,t)-V{0,.05f,0},.22f,.2f});
            }
            posts.erase(std::remove_if(posts.begin(),posts.end(),[&](V p) {return world.at(p)<.14f;}),posts.end());
#ifdef REEF_TEST
            fprintf(stderr,"Bed: %zu vertices, %zu triangles, %zu stones, %zu posts\n",b.vertices.size(),b.indices.size()/3,b.stones.size(),posts.size());
#endif
        }
        Random rnd(5);
        place(0,cam);
        const float crowd=std::clamp(cam.halfWidth(4)/3.f,.6f,1.8f);
        auto some=[&](int n) {return std::max(1,int(n*crowd+.5f));};
        Gait steady; steady.idle=.8f; steady.row=.6f; steady.stride=.6f; steady.lean=.3f; steady.fold=.4f;
        const float sizes[]={.62f,.50f,.56f,.46f,.52f,.44f,.58f,.48f};
        const int n=std::min(some(7),int(posts.size())-3);
        for(int i=0;i<n;++i) {
            Trout f;
            f.s.species=i%2?0:1; f.s.size=sizes[i%8]*rnd(.95f,1.05f); f.s.seed=rnd(); f.s.phase=rnd(0,tau);
            f.s.girth=.10f; f.s.gait=steady; f.s.p={0,-.7f,2};
            trout.push_back(f);
            int at=freePost(trout.back(),cam,rnd,0);
            trout.back().post=std::max(0,at);
            trout.back().s.p=posts[std::max(0,at)];
            trout.back().s.v={flow,0,0};
            trout.back().next=rnd(0,12);
        }
        Gait glide=steady; glide.coast=.4f; glide.fold=.7f; glide.lean=.45f;
        for(int i=0;i<some(5);++i) {
            Explorer e;
            Swimmer& s=e.s;
            s.species=2; s.size=rnd(.34f,.44f); s.seed=rnd(); s.phase=rnd(0,tau);
            s.girth=.09f; s.gait=glide; s.maxTurn=2.f; s.accel=.9f; s.maxPitch=.55f;
            e.speed=rnd(.24f,.34f); e.pause=.4f; e.gap=.38f; e.low=.45f; e.high=1.2f;
            s.p={rnd(-1,1)*cam.halfWidth(4),-.55f,rnd(1.2f,3.f)};
            s.v={flow,0,0};
            grayling.push_back(e);
        }
        minnows.speed=.22f; minnows.space=1.5f; minnows.sight=6; minnows.align=.8f; minnows.cohere=.3f;
        minnows.flow=[this](V p) {return current(p);};
        for(int i=0;i<some(90);++i) {
            Swimmer s;
            s.species=3; s.size=rnd(.07f,.10f); s.seed=rnd(); s.phase=rnd(0,tau);
            s.p={rnd(-1.f,1.f),-.95f+rnd(-.12f,.12f),.6f+rnd(-.5f,.5f)};
            s.v={flow,0,0};
            s.maxTurn=3.6f; s.accel=1.2f; s.girth=.08f; s.gait.coast=.6f; s.gait.idle=1.6f;
            minnows.fish.push_back(s);
        }
        while(simulated<6) advance(simulated); // settle in before the first frame
        for(auto& f:trout) f.next-=simulated;
        for(auto& g:grayling) g.until-=simulated;
        reshuffle-=simulated;
        simulated=0;
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
#ifdef __GLIBC__
        malloc_trim(0);
#endif
    }
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void setScale(float s) {pipe.setScale(s);}
    void render(double t) {
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        if(t-simulated>30) simulated=t-30;
        while(simulated+step<=t) advance(simulated);
        const float ahead=float(t-simulated);
        place(t,cam);
        auto drawn=[&](const Swimmer& s) {
            FishInstance f=s.instance(ahead);
            f.px+=current(s.p).x*ahead;
            return f;
        };
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e), n=trout.size();
            const Swimmer& s=k<n?trout[k].s:k-n<int(grayling.size())?grayling[k-n].s:minnows.fish[0];
            V side=unit(cross(s.fwd,{0,1,0}));
            cam.look(s.p-side*(s.size*1.6f)+V{0,s.size*.1f,0},s.p);
        }
#endif
        // The light covers a fixed stretch of the stream, so the shadows of
        // the bed need drawing only once.
        V sun=water.sunWater();
        shadow.aim(sun,{0,-.8f,2.f},10.5f,5.2f,9);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        for(int i=1;i<=6;++i) frame.user(i,{0,0,0},0);
        water.drift(frame,t,1.6f);
        frame.upload();

        kit.begin(cam,pipe.H);
        for(auto& f:trout) kit.add(f.s.species,drawn(f.s));
        for(auto& g:grayling) kit.add(2,drawn(g.s));
        for(auto& m:minnows.fish) kit.add(3,drawn(m));
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            bedShadow.use();
            glBindVertexArray(bedVAO);
            terrainPart.draw(); stonePart.draw();
        }
        shadow.beginDynamic();
        bedShadow.use();
        glBindVertexArray(bedVAO);
        weedPart.draw();
        kit.draw(true);
        GPU_MARK("shadow");

        V nightTint=V{.55f,.7f,1.f}*.05f;
        V clear=mul(V{.02f,.05f,.045f},mix(V{1,1,1},nightTint,night));
        mirror.init(pipe.W,pipe.H);
        mirror.begin(frame,cam,0,clear);
        kit.draw(false,true);
        bedShader.use();
        glBindVertexArray(bedVAO);
        stonePart.draw(); weedPart.draw(); terrainPart.draw();
        mirror.end(frame,cam);
        GPU_MARK("mirror");

        pipe.beginScene();
        kit.draw(false);
        GPU_MARK("fish");
        bedShader.use();
        glBindVertexArray(bedVAO);
        stonePart.draw(); weedPart.draw(); terrainPart.draw();
        GPU_MARK("bed");
        water.drawBackground(pipe);
        GPU_MARK("background");
        leafShader.use();
        glUniform1i(leafShader.loc("floating"),70);
        float food[32]={};
        for(size_t i=0;i<trout.size() && i<8;++i) if(trout[i].feeding) {
            V p=trout[i].food;
            food[i*4]=p.x; food[i*4+1]=p.y; food[i*4+2]=p.z; food[i*4+3]=.011f;
        }
        glUniform4fv(leafShader.loc("food"),8,food);
        glBindVertexArray(pipe.quadVAO);
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,98);
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        water.drawParticles(pipe,2500);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE);
        bubbleShader.use();
        glBindVertexArray(pipe.quadVAO);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,500);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        GPU_MARK("particles");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.f,4.3f,night);
        g.bloom=lerpf(.05f,.07f,night);
        g.vignette=.3f;
        g.saturation=lerpf(1.08f,.8f,night);
        g.contrast=1.05f;
        g.tint=V{1.04f,1.f,.96f};
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace stream
using stream::Scene;
