#pragma once
// A clear trout stream, seen from the bed looking across the current.
// Rainbow and brown trout and grayling hold station behind boulders,
// darting up to take drifting nymphs; minnows shoal over the gravel.
// Weed streams in the flow, leaves drift on the surface overhead and the
// trees on the bank show through Snell's window.
#include "water.hpp"

namespace stream {

constexpr float flow=.38f; // surface current, towards -x

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.2,.095,.12);
const vec3 HORIZON=vec3(.03,.08,.07), ABOVE=vec3(.1,.26,.24), BELOW=vec3(.01,.03,.025);
const vec3 GLOW_WIDE=vec3(.08,.12,.08), GLOW_NARROW=vec3(.25,.3,.2);
const vec3 AMB_UP=vec3(.36,.5,.44), AMB_SIDE=vec3(.13,.21,.18), AMB_DOWN=vec3(.05,.07,.055);
const vec3 SUN_RGB=vec3(1.,.95,.84)*3.4, WINDOW_RGB=vec3(.6,.85,.7)*1.3;
const vec3 NIGHT_TINT=vec3(.55,.7,1.);
const float NIGHT_LEVEL=.05, DEPTH_DIM=.0;
const float CAUSTIC_SCALE=.55, CAUSTIC_GAIN=2.8;
const float SURFACE_SCALE=.32, SURFACE_CHOP=1.5, MIRROR_GAIN=.82;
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
// Gravel: rounded pebbles of mixed rock, two sizes, bedded in sand.
vec4 pebbles(vec2 x,float seed) {
    vec2 i=floor(x), f=fract(x);
    vec4 best=vec4(0.,0.,0.,-1.);
    for(int y=-1;y<=1;++y) for(int k=-1;k<=1;++k) {
        vec2 g=vec2(k,y), c=i+g;
        vec2 o=hash22(c+seed)*.6+.2;
        vec2 r=f-g-o;
        float h=hash12(c+seed+.5), ang=h*6.283;
        vec2 ax=vec2(.5+.14*h,.34+.12*hash12(c+seed+2.3));
        vec2 q=mat2(cos(ang),-sin(ang),sin(ang),cos(ang))*r/ax;
        float hh=1.-dot(q,q);
        if(hh>best.w) {
            vec2 gq=mat2(cos(ang),sin(ang),-sin(ang),cos(ang))*(q/ax);
            best=vec4(gq,h,hh);
        }
    }
    return best;
}
vec3 rockTone(float id) {
    return id<.3?vec3(.58,.52,.42):id<.5?vec3(.45,.45,.43):id<.68?vec3(.62,.44,.3):
           id<.82?vec3(.26,.26,.27):id<.92?vec3(.4,.42,.34):vec3(.78,.76,.7);
}
vec3 gravel(vec3 p,inout vec3 n) {
    vec3 col=vec3(.52,.46,.36)*(.8+.3*texture(noiseTex,p*.6).r);
    vec2 slope=vec2(0.);
    float ao=1.;
    for(int L=0;L<2;++L) {
        vec4 pb=pebbles(p.xz*(L==0?6.5:15.),float(L)*17.3);
        float on=smoothstep(0.,.12,pb.w);
        if(on<=0.) continue;
        vec3 tone=rockTone(fract(pb.z*7.13))*(.8+.35*fract(pb.z*31.7));
        col=mix(col,tone,on);
        slope=mix(slope,-pb.xy*.35*inversesqrt(max(pb.w,.05)),on);
        ao=min(ao,mix(1.,.78+.22*smoothstep(0.,.5,pb.w),on));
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
        albedo=gravel(vWorld,n);
        rough=.65;
    } else if(m==1) {
        // River stone: speckled rock under a film of diatoms on top.
        vec4 a=texture(noiseTex,vWorld*.9+vParam.w), b=texture(noiseTex,vWorld*4.7);
        albedo=vColor*(.72+.45*a.r)*(.9+.2*b.g);
        float speck=smoothstep(.72,.8,b.b);
        albedo=mix(albedo,vColor.r>.6?vec3(.3):vec3(.85),speck*vParam.z);
        float band=smoothstep(.04,.0,abs(fract(dot(vWorld,vec3(2.1,3.7,1.3))+a.g)-.5)-.44)*step(.8,vParam.w);
        albedo=mix(albedo,vec3(.85,.83,.78),band);
        float film=smoothstep(.2,.9,n.y)*smoothstep(.35,.65,a.b+b.r*.3);
        albedo=mix(albedo,vec3(.22,.21,.09),film*.7);
        n=normalize(n+(b.rgb-.5)*.12);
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

// Leaves: most float on the surface, a few sink and tumble in the current.
constexpr auto leafVS=R"glsl(
uniform int floating;
out vec2 vQuad;
out vec3 vWorld,vNormal,vColor;
void main() {
    vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    vQuad=q;
    float id=float(gl_InstanceID);
    vec3 h=vec3(hash11(id*.37+.1),hash11(id*.71+.3),hash11(id*1.13+.7));
    float h4=hash11(id*2.9+.2);
    bool sink=gl_InstanceID>=floating;
    const float span=22.;
    float speed=sink?.28:.42;
    float x=camPos.x+mod(h.x*span-speed*TIME-camPos.x+span*.5,span)-span*.5;
    float z=mix(-1.6,6.5,h.y);
    vec3 c;
    vec3 a1,a2;
    float size=.035+.03*h4;
    if(!sink) {
        float yaw=h.z*6.283+TIME*(.05+.1*h4)*(h.x>.5?1.:-1.);
        a1=vec3(cos(yaw),0.,sin(yaw)); a2=vec3(-sin(yaw),0.,cos(yaw));
        c=vec3(x,SURFACE-.008,z);
    } else {
        float life=fract(h.z+TIME*.025*(.6+.8*h4));
        float y=mix(SURFACE-.1,-1.,life);
        c=vec3(x,y,z);
        float t=TIME*(.6+h4)+id;
        a1=normalize(vec3(cos(t),sin(t*.7)*.6,sin(t)));
        a2=normalize(cross(a1,normalize(vec3(sin(t*.5),1.,cos(t*.8)))));
    }
    vec3 nrm=normalize(cross(a1,a2));
    float curl=.25*q.y*q.y;
    vWorld=c+(a1*q.x*1.25+a2*q.y*.7)*size+nrm*curl*size;
    vNormal=nrm;
    float k=hash11(id*5.3+.9);
    vColor=k<.3?vec3(.75,.55,.08):k<.55?vec3(.7,.25,.04):k<.8?vec3(.35,.2,.08):vec3(.3,.45,.08);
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
    const float life=16.;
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
        s.waves=.85f; s.stiffness=2.3f; s.pivot=.36f; s.amplitude=.85f;
        s.rings=48; s.sides=28;
    };
    salmonid(out[0]);
    salmonid(out[1]);
    out[1].body[3]={.25f,.12f,-.11f,.068f};
    out[1].caudal.fork=.02f;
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
        s.waves=1.f; s.stiffness=2.f; s.pivot=.38f;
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

struct Stone {V c; float r;};

struct Bed: PropMesh {
    Random rnd{777};
    std::vector<Stone> stones;
    static bool cameraZone(float x,float z) {return z<-1.2f && fabsf(x)<3.5f;}
    void terrain() {
        const int rows=150, cols=260;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=i/float(rows);
            float z=-4+14*powf(t,1.15f), x=-16+32.f*j/cols;
            float y=bed(x,z), e=.03f;
            V n=unit({bed(x-e,z)-bed(x+e,z),2*e,bed(x,z-e)-bed(x,z+e)});
            add({x,y,z},n,{0,0,0},z>5.3f && y>-.6f?4:0);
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
            if(d2<s.r*s.r*.5f) y=std::max(y,s.c.y+s.r*.4f);
        }
        return y;
    }
    void stones_() {
        // Boulders the trout hold behind, then cobbles packed over the gravel.
        const V big[]={{-3.4f,0,1.6f},{1.2f,0,2.4f},{4.4f,0,1.f},{-.8f,0,3.6f},{6.6f,0,3.2f},{-6.2f,0,2.8f},{2.8f,0,4.4f}};
        for(V b:big) {
            float r=rnd(.38f,.55f);
            V c={b.x,bed(b.x,b.z)+r*.18f,b.z};
            stone(c,{r*1.25f,r*.7f,r},rnd(0,tau),rnd(-.15f,.15f),rockColor(),rnd(),18);
            stones.push_back({c,r*1.1f});
        }
        for(int k=0;k<5000 && stones.size()<900;++k) {
            float x=rnd(-12,12), z=rnd(-3.f,6.5f);
            if(cameraZone(x,z)) continue;
            float near=std::clamp(1.f-(z+3.f)/9.f,0.f,1.f);
            float r=rnd(.04f,.11f)+rnd()*rnd()*.16f*(1-near*.5f);
            bool ok=true;
            for(auto& s:stones) {float dx=s.c.x-x,dz=s.c.z-z; if(dx*dx+dz*dz<(s.r+r)*(s.r+r)*.55f) {ok=false; break;}}
            if(!ok) continue;
            V c={x,bed(x,z)+r*.12f,z};
            stone(c,{r*rnd(1.1f,1.5f),r*rnd(.45f,.65f),r},rnd(0,tau),rnd(-.25f,.25f),rockColor(),rnd(),r>.12f?12:8);
            stones.push_back({c,r});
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
        V a={-7.5f,0,3.f}, b={-2.6f,0,4.6f};
        a.y=bed(a.x,a.z)+.1f; b.y=bed(b.x,b.z)+.2f;
        auto bark=[&](V p0,V ctrl,V p1,float r0,float r1,int rows,float seed) {
            V axis0=unit(p1-p0);
            V side=unit(cross(axis0,{0,1,0}));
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
            }
        };
        bark(a,mix(a,b,.5f)+V{0,.05f,0},b,.16f,.11f,30,.1f);
        for(int k=0;k<4;++k) {
            float t=.2f+k*.2f;
            V p=mix(a,b,t)+V{0,.08f,0};
            V d=unit(V{rnd(-.5f,.5f),rnd(.1f,.7f),rnd(-1,1)});
            float l=rnd(.4f,.9f);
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

struct Holder {
    Swimmer s;
    V station;
    double next=0, back=0;
    bool darting=false;
    V target;
};

class Scene {
    int W,H;
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Camera cam;
    Water water;
    Mirror mirror;
    Shader bedShader,bedShadow,leafShader,bubbleShader;
    GLuint bedVAO=0;
    Batch staticPart,weedPart;
    std::vector<Stone> stones;
    std::vector<Holder> trout;
    std::vector<Swimmer> minnows;
    double simulated=0,previous=0;
    float night=0,target=0;
    V camPos{0,-.8f,-2.4f};
    static constexpr float step=1.f/60;
    static V current(V p) {
        float depth=std::clamp((p.y-bed(p.x,p.z))/.5f,0.f,1.f);
        return {-flow*(.35f+.65f*depth),0,0};
    }
    V avoid(const Swimmer& s,float clearance) const {
        V f{};
        float c=s.p.y-bed(s.p.x,s.p.z)-s.size*.3f;
        if(c<clearance) f.y+=(clearance-c)*3;
        if(s.p.y>-.12f-s.size*.2f) f.y-=(s.p.y+.12f+s.size*.2f)*4;
        for(auto& b:stones) {
            if(b.r<.15f) continue;
            V d=s.p-b.c; float l=length(d), m=b.r*1.1f+s.size*.4f;
            if(l<m) f=f+d*((m-l)*3/std::max(l,.01f));
        }
        if(s.p.z>5.f) f.z-=(s.p.z-5.f)*2;
        if(s.p.z<-1.f) f.z+=(-1.f-s.p.z)*2;
        V c2=s.p-camPos; float l=length(c2), r=.8f+s.size;
        if(l<r) f=f+c2*((r-l)*2/std::max(l,.01f));
        return f;
    }
    // Swim relative to the water: v is the fish's own speed through it.
    void swim(Swimmer& s,V desiredWorld,float dt) {
        V c=current(s.p);
        s.steer(desiredWorld-c,dt);
        s.p=s.p+(s.v+c)*dt;
        s.animate(dt);
    }
    void hold(Holder& h,double t,float dt) {
        Swimmer& s=h.s;
        Random rnd(unsigned(t*997)+unsigned(s.seed*1e6f));
        if(!h.darting && t>h.next) {
            // Rise to take a drifting nymph upstream, then drop back.
            h.darting=true;
            h.target=h.station+V{rnd(.6f,1.4f),rnd(.15f,.45f),rnd(-.4f,.4f)};
            h.back=t+rnd(1.2f,2.f);
        }
        V goal=h.darting?h.target:h.station+V{.1f*sinf(float(t)*.3f+s.seed*9),.04f*sinf(float(t)*.5f+s.seed*4),.12f*sinf(float(t)*.23f+s.seed*7)};
        if(h.darting && (t>h.back || length(h.target-s.p)<s.size*.3f)) {
            h.darting=false;
            h.next=t+rnd(14,40);
        }
        V to=goal-s.p;
        float d=length(to);
        float sp=h.darting?1.1f:std::min(.5f,d*1.2f);
        V desired=to*(sp/std::max(d,.01f))+avoid(s,.12f);
        for(auto& o:trout) if(&o!=&h) {
            V e=s.p-o.s.p; float l=length(e), m=(s.size+o.s.size)*.6f;
            if(l<m) desired=desired+e*((m-l)*2/std::max(l,.01f));
        }
        s.maxTurn=h.darting?3.f:1.2f;
        swim(s,desired,dt);
    }
    void shoal(float dt,double t) {
        float ft=float(t);
        V centre={-1.f+2.5f*sinf(ft*.02f),-1.05f+.08f*sinf(ft*.05f),1.2f+.8f*sinf(ft*.013f)};
        V radius={1.6f,.2f,.8f};
        for(size_t i=0;i<minnows.size();++i) {
            Swimmer& s=minnows[i];
            V sep{},ali{},coh{}; int n=0;
            for(size_t j=0;j<minnows.size();++j) if(j!=i) {
                V d=s.p-minnows[j].p; float d2=dot(d,d);
                if(d2>.3f) continue;
                ++n; ali=ali+minnows[j].v; coh=coh+minnows[j].p;
                float m=s.size*2.f;
                if(d2<m*m) sep=sep+d*((m*m-d2)/(d2+.002f));
            }
            V desired{};
            if(n) desired=(coh*(1.f/n)-s.p)*.4f+(ali*(1.f/n)+current(s.p))*.3f;
            desired=desired+sep*.5f;
            V rel=s.p-centre;
            float out=length(V{rel.x/radius.x,rel.y/radius.y,rel.z/radius.z});
            if(out>1) desired=desired-rel*((out-1)*.6f/out);
            desired=desired+V{sinf(ft*.4f+s.seed*9),.2f*sinf(ft*.3f+s.seed*5),cosf(ft*.35f+s.seed*7)}*.05f;
            desired=desired+avoid(s,.06f);
            float l=length(desired);
            if(l>.35f) desired=desired*(.35f/l);
            swim(s,desired,dt);
        }
    }
    void advance(double t) {
        float dt=step;
        for(auto& h:trout) hold(h,t,dt);
        shoal(dt,t);
        simulated+=dt;
    }
public:
    Scene(int w,int h):W(w),H(h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(4096);
        water.sunAir=unit({-.25f,.85f,-.45f});
        water.init(palette,"#define SKY_TREES\n#define MIRROR_TEX");
        mirror.init(w,h);
        kit.init(species(),water.env.c_str(),paint);
        bedShader.build(water.env.c_str(),"",bedVS,bedFS,"stream bed");
        bedShadow.build(water.env.c_str(),"#define SHADOW_PASS",bedVS,bedFS,"stream bed shadow");
        leafShader.build(water.env.c_str(),"",leafVS,leafFS,"leaves");
        bubbleShader.build(water.env.c_str(),"",bubbleVS,bubbleFS,"bubbles");
        cam.aspect=float(w)/h;
        cam.fovy=48*pi/180;
        cam.far=40;
        cam.near=.03f;
        {
            Bed b;
            b.terrain();
            b.stones_();
            b.log();
            int split=b.indices.size();
            for(int k=0;k<46;++k) {
                float x=b.rnd(-10,10), z=b.rnd(-.8f,5.f);
                if(Bed::cameraZone(x,z)) continue;
                b.weed({x,b.top(x,z)-.02f,z},b.rnd(.5f,1.2f),6+int(b.rnd()*6));
            }
            bedVAO=b.upload();
            staticPart={0,split};
            weedPart={split,int(b.indices.size())-split};
            stones=b.stones;
#ifdef REEF_TEST
            fprintf(stderr,"Bed: %zu vertices, %zu triangles, %zu stones\n",b.vertices.size(),b.indices.size()/3,stones.size());
#endif
        }
        Random rnd(5);
        // Stations in the lee of the big boulders.
        const struct {int sp; V at; float size;} fish[]={
            {0,{-4.3f,0,1.5f},.48f},{1,{.2f,0,2.3f},.6f},{0,{3.4f,0,.9f},.44f},
            {2,{-1.8f,0,.7f},.4f},{1,{5.6f,0,3.1f},.5f},{2,{-.4f,0,1.2f},.38f},
            {0,{1.8f,0,4.2f},.44f},{2,{-7.2f,0,2.7f},.38f},
        };
        for(auto& f:fish) {
            Holder hd;
            hd.s.species=f.sp; hd.s.size=f.size; hd.s.seed=rnd(); hd.s.phase=rnd(0,tau);
            hd.station=f.at; hd.station.y=bed(f.at.x,f.at.z)+.24f+f.size*.3f;
            hd.s.p=hd.station; hd.s.v={flow,0,0};
            hd.s.maxTurn=1.2f; hd.s.accel=1.2f; hd.s.maxPitch=.45f;
            hd.next=rnd(5,30);
            trout.push_back(hd);
        }
        for(int i=0;i<70;++i) {
            Swimmer s;
            s.species=3; s.size=rnd(.055f,.08f); s.seed=rnd(); s.phase=rnd(0,tau);
            s.p={-1+rnd(-1.5f,1.5f),-1.05f+rnd(-.1f,.1f),1.2f+rnd(-.7f,.7f)};
            s.v={flow,0,0};
            s.maxTurn=3.f; s.accel=1.5f;
            minnows.push_back(s);
        }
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
    void render(double t) {
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        float ft=float(t);
        camPos={1.4f*sinf(ft*.015f)+.5f*sinf(ft*.037f+1),-.92f+.06f*sinf(ft*.021f),-2.1f+.25f*sinf(ft*.011f+2)};
        if(t-simulated>30) simulated=t-30;
        while(simulated+step*.5<t) advance(simulated);

        float yaw=.12f*sinf(ft*.013f+.5f)+.06f*sinf(ft*.031f);
        float pitch=.12f+.03f*sinf(ft*.019f);
        V dir={sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)};
        V eye=camPos, look=camPos+dir;
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e);
            const Swimmer& s=k<int(trout.size())?trout[k].s:minnows[0];
            V side=unit(cross(s.fwd,{0,1,0}));
            eye=s.p-side*(s.size*1.6f)+V{0,s.size*.1f,0};
            look=s.p;
        }
#endif
        cam.look(eye,look);
#ifdef REEF_TEST
        if(getenv("STREAMDEBUG")) for(auto& h:trout)
            fprintf(stderr,"sp %d at %.2f %.2f %.2f station %.2f %.2f %.2f dart %d\n",h.s.species,h.s.p.x,h.s.p.y,h.s.p.z,
                    h.station.x,h.station.y,h.station.z,int(h.darting));
#endif

        V sun=water.sunWater();
        shadow.aim(sun,camPos+V{0,-.5f,4},9,6,8);
        frame.camera(cam,W,H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        for(int i=1;i<=6;++i) frame.user(i,{0,0,0},0);
        water.drift(frame,t,1.6f);
        frame.upload();

        kit.clear();
        for(auto& h:trout) kit.lists[h.s.species].push_back(h.s.instance());
        for(auto& m:minnows) kit.lists[3].push_back(m.instance());
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            bedShadow.use();
            glBindVertexArray(bedVAO);
            staticPart.draw();
        }
        shadow.beginDynamic();
        bedShadow.use();
        glBindVertexArray(bedVAO);
        weedPart.draw();
        kit.draw(true);

        V nightTint=V{.55f,.7f,1.f}*.05f;
        V clear=mul(V{.02f,.05f,.045f},mix(V{1,1,1},nightTint,night));
        mirror.begin(frame,cam,0,clear);
        bedShader.use();
        glBindVertexArray(bedVAO);
        staticPart.draw();
        weedPart.draw();
        kit.draw(false);
        mirror.end(frame,cam);

        pipe.beginScene();
        water.drawBackground(pipe);
        bedShader.use();
        glBindVertexArray(bedVAO);
        staticPart.draw();
        weedPart.draw();
        kit.draw(false);
        leafShader.use();
        glUniform1i(leafShader.loc("floating"),70);
        glBindVertexArray(pipe.quadVAO);
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,90);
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
        pipe.resolve();
        pipe.volume(water.volume);
        Grade g;
        g.exposure=lerpf(1.f,3.4f,night);
        g.bloom=lerpf(.05f,.07f,night);
        g.vignette=.3f;
        g.saturation=lerpf(1.08f,.8f,night);
        g.contrast=1.05f;
        g.tint=V{1.04f,1.f,.96f};
        pipe.present(g,t);
    }
};

} // namespace stream
using stream::Scene;
