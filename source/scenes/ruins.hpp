#pragma once
// A drowned classical city in clear Mediterranean water. A processional way of
// marble columns runs past a weathered statue to a temple in the blue. Golden
// salema wind through the colonnade, damselfish hang over the capitals, a
// dusky grouper keeps the broken arch, and a moray moves between two amphorae.
#include "coral.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#endif

namespace ruins {

constexpr float floorY=-8.2f;

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.096,.034,.027);
const vec3 HORIZON=vec3(.020,.205,.355), ABOVE=vec3(.10,.44,.60), BELOW=vec3(.012,.105,.185);
const vec3 GLOW_WIDE=vec3(.16,.17,.12), GLOW_NARROW=vec3(.55,.45,.26);
const vec3 AMB_UP=vec3(.40,.58,.66), AMB_SIDE=vec3(.20,.33,.42), AMB_DOWN=vec3(.24,.23,.19);
const vec3 SUN_RGB=vec3(8.2,4.9,2.55), WINDOW_RGB=vec3(.8,.95,1.)*1.1;
const vec3 NIGHT_TINT=vec3(.36,.66,1.25);
const float NIGHT_LEVEL=.075, DEPTH_DIM=.03;
const float CAUSTIC_SCALE=.24, CAUSTIC_GAIN=1.45;
const float SURFACE_SCALE=.085, SURFACE_CHOP=.9, MIRROR_GAIN=1.;
const vec3 SNOW_BOX=vec3(22.,9.,22.), SNOW_DRIFT=vec3(.035,-.008,.02), SNOW_TINT=vec3(1.,.95,.8);
const float SNOW_SIZE=.0042;
const float SHAFT_SCALE=.12, SHAFT_RANGE=26.;
const vec3 SHAFT_RGB=vec3(.62,.72,.66)*.42;
)glsl";

// Materials on top of those in coral.hpp.
enum Stone { Marble=5, Mosaic=6, Paving=7, Clay=8, Leaf=9, Eel=10, EelEye=11 };

// The pavement, set once into a texture: a shield of turning triangles inside
// a running wave, cut into tesserae.
constexpr auto mosaicFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec2 q=uv*vec2(132.,164.), id=floor(q), f=fract(q)-.5;
    vec2 p=((id+.5)/vec2(132.,164.)-.5)*vec2(3.8,4.72);
    vec3 cream=vec3(.80,.72,.55), ink=vec3(.055,.075,.10), red=vec3(.50,.13,.065), ochre=vec3(.72,.44,.10), sea=vec3(.06,.30,.36);
    vec3 c=cream;
    float r=length(p), a=atan(p.y,p.x);
    if(r<1.52) {
        float ring=floor(r*7.2), n=a/6.2831853*28.+ring*.5;
        float k=fract(n), t=fract(r*7.2);
        bool tri=abs(k-.5)*2.<t;
        c=tri?mix(ink,sea,step(.5,fract(ring*.5))):mix(cream,mod(ring,3.)<1.?ochre:mod(ring,3.)<2.?cream:red,.85);
        if(r<.44) c=r<.36?sea:cream;
        if(r<.34) {
            // A small dolphin in the middle.
            vec2 d=p*vec2(1.,1.)-vec2(0.,-.02); d.y+=.9*d.x*d.x;
            float body=length(d*vec2(1.,2.9))-.21;
            float tail=max(abs(d.y)-.10*(-d.x-.13)/.1,abs(d.x+.22)-.045);
            float fin=max(abs(d.x-.0+.7*(d.y-.09))-.035,abs(d.y-.09)-.05);
            if(min(min(body,tail),fin)<0.) c=cream;
        }
        if(r>1.44) c=ink;
    } else {
        vec2 e=vec2(1.9,2.36)-abs(p);
        float edge=min(e.x,e.y), along=e.x<e.y?p.y:p.x;
        if(edge<.06) c=ink;
        else if(edge<.33) {
            // Running dog: a line of curling waves.
            vec2 w=vec2(fract(along*3.1)-.5,(edge-.19)*3.4);
            float s=length(w-vec2(.08,.05)), g=atan(w.y-.05,w.x-.08);
            float curl=smoothstep(.05,.0,abs(s-.06-.045*(g+3.1416)));
            c=mix(cream,sea,max(curl,step(w.y,-.24)));
        } else if(edge<.38) c=ink;
        else if(edge<.42) c=red;
        else c=mix(cream,ochre,.18*step(.5,hash12(id)));
    }
    float grout=smoothstep(.5,.36,max(abs(f.x),abs(f.y)));
    c*=.72+.42*hash12(id+7.);
    pixel=vec4(sqrt(mix(vec3(.22,.20,.16),c,grout)),1.);
}
)glsl";

constexpr auto cityVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam; // sway, along, across, seed or shade
out vec3 p,n,tint;
out vec4 param;
flat out int mat;
void main() {
    p=aPos; n=aNormal; tint=aColor.rgb; param=aParam;
    mat=int(aColor.w+.5);
    if((mat==4 || mat==9) && aParam.x>0.) {
        float t=TIME, w=aParam.x*aParam.x;
        p.xz+=vec2(sin(t*.8+p.x*.5+p.z*.3)+.3*sin(t*1.9+p.z*3.),.5*sin(t*.63+p.z*.6))*w;
    }
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto cityFS=R"glsl(
in vec3 p,n,tint;
in vec4 param;
flat in int mat;
#ifdef SHADOW_PASS
void main() {}
#else
out vec4 pixel;
const mat3 ROT=mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
void main() {
    vec3 v=camPos.xyz-p, N=normalize(n), albedo=tint;
    float away=length(v);
    v/=away;
    float gloss=.05, shine=24., trans=0., shade=1.;
    if(mat==5) {
        // Weathered marble: soft clouds and veins, fine pits, a green film on
        // what faces up and encrusting pink where it is sheltered.
        shade=param.w;
        vec4 big=texture(noiseTex,p*.27);
        // The finest grain is lost to the water beyond a few metres.
        float close=smoothstep(12.,8.,away);
        vec4 fine=vec4(.5);
        if(close>0.) fine=mix(fine,texture(noiseTex,ROT*p*2.9),close);
        vec4 mid=texture(noiseTex,ROT*p*.83+big.rgb*.22);
        float vein=1.-abs(2.*mid.r-1.);
        vein*=vein; vein*=vein; vein*=vein;
        albedo*=.76+.34*big.b+.16*(fine.r-.5);
        albedo=mix(albedo,albedo*vec3(.62,.60,.60),vein*.55);
        float pit=smoothstep(.66,.80,fine.g);
        albedo*=1.-.42*pit;
        // Joints between the drums of a column.
        if(param.y>0.) {
            float j=abs(fract(param.y*.93)-.5);
            float chip=.012+.03*smoothstep(.6,.8,fine.r);
            albedo*=1.-.62*smoothstep(chip,chip*.35,j);
        }
        // param.x keeps the statue cleaner than the stones around it.
        float film=smoothstep(.36,.92,mid.g*.62+big.r*.55+N.y*.34-.14+.16*(fine.b-.5))*(1.-param.x);
        albedo=mix(albedo,mix(vec3(.23,.27,.085),vec3(.44,.40,.16),fine.b),film*.70);
        float pink=smoothstep(.56,.80,mid.b*.7+big.g*.42-.1*N.y+.12*(1.-shade)+.22*(fine.r-.5));
        albedo=mix(albedo,vec3(.52,.30,.31)*(.65+.7*fine.r),pink*.52*(1.-param.x));
        N=normalize(N+(fine.rgb-.5)*.30-vec3(0.,pit*.12,0.));
        gloss=.07;
    } else if(mat==0) {
        float w=texture(noiseTex,p*.19).r, fine=texture(noiseTex,p*4.7).b;
        float wave=dot(p.xz,vec2(.83,.55))*8.+w*9.;
        float ripple=sin(wave+.5*sin(wave)), calm=smoothstep(20.,6.,distance(p,camPos.xyz));
        N=normalize(N+(vec3(.83,0.,.55)*cos(wave)*.15+(vec3(fine,.5,w)-.5)*.1)*calm);
        albedo=vec3(.86,.73,.52)*(.78+.26*w)*(.94+.06*ripple)*(.84+.3*fine);
        shade=param.w;
    } else if(mat==6 || mat==7) {
        vec4 big=texture(noiseTex,p*.41);
        float dust=smoothstep(.42,.70,big.r*.72+big.b*.36), kept=0.;
        if(mat==6) {
            // Lost in bites from the edges inwards, and in a hole or two.
            vec4 bite=texture(noiseTex,p*.93+.4);
            vec2 e=min(param.xy,1.-param.xy)*vec2(3.8,4.7);
            float rim=min(e.x,e.y)-.62*bite.r-.34*big.g+.10*(texture(noiseTex,p*6.1).b-.5);
            kept=smoothstep(-.17,-.13,rim)*smoothstep(.335,.350,bite.b*.6+big.b*.4);
        }
        // Worn slabs, each its own shade, laid in a broken bond.
        vec2 q=p.xz*vec2(.78,1.05); q.x+=.5*mod(floor(q.y),2.);
        vec2 f=abs(fract(q)-.5);
        float edge=max(f.x*1.02,f.y);
        albedo=vec3(.78,.68,.52)*(.70+.42*hash12(floor(q)))*(.85+.3*big.g);
        albedo*=1.-.68*smoothstep(.462,.488,edge);
        if(kept>0.) {
            vec3 tile=texture(detailTex,param.xy).rgb;
            tile*=tile*1.12;
            albedo=mix(albedo*.62,tile,kept); // the bed it was laid in is darker
            gloss=mix(gloss,.12,kept); dust*=1.-.45*kept;
        }
        albedo=mix(albedo,vec3(.80,.69,.50)*(.8+.35*big.g),dust);
        shade=param.w;
    } else if(mat==8) {
        // Terracotta with throwing rings and a crust of growth.
        vec4 g=texture(noiseTex,p*1.7);
        albedo*=(.72+.5*g.b)*(.93+.07*sin(param.y*95.));
        albedo=mix(albedo,vec3(.62,.50,.42)*(.7+.6*g.g),smoothstep(.55,.66,g.r)*.75);
        N=normalize(N+(g.rgb-.5)*.25);
        shade=.6+.4*smoothstep(-8.3,-7.9,p.y);
    } else if(mat==9) {
        albedo*=.55+.55*param.y+.16*sin(param.z*37.);
        trans=.55; gloss=.09;
    } else if(mat==10) {
        // Mediterranean moray: dark brown under a net of gold.
        vec2 c=vec2(cos(param.z*6.2831853),sin(param.z*6.2831853));
        vec4 a=texture(noiseTex,vec3(param.y*1.15,c*.13+.4)), b=texture(noiseTex,vec3(param.y*2.9,c*.31+.1));
        float gold=smoothstep(.50,.60,a.g*.62+b.r*.46);
        albedo=mix(vec3(.075,.036,.020)*(.7+.8*b.b),vec3(.86,.58,.12)*(.75+.5*b.g),gold);
        albedo=mix(albedo,vec3(.32,.12,.11),param.x);
        gloss=.16; shine=48.;
    } else if(mat==11) {
        albedo=mix(vec3(.005),vec3(.95,.82,.45),smoothstep(.40,.48,param.y));
        gloss=.5; shine=160.;
    } else if(mat==4) {
        if(dot(N,v)<0.) N=-N;
        trans=.6;
    } else {
        vec4 g=texture(noiseTex,p*6.3);
        albedo*=.58+.74*g.b;
        N=normalize(N+(g.rgb-.5)*.45);
        trans=mat==3?.2:0.;
    }
    if(trans>0. && dot(N,v)<0.) N=-N;
    float ndl=dot(N,sunDir.xyz);
    vec3 sun=vec3(0.);
    if(ndl>0. || trans>0.) {
        // One sample is soft enough a few metres off.
        float bias=.0007+.0015*(1.-abs(ndl));
        vec3 l=(lightMat*vec4(p,1.)).xyz*.5+.5;
        bool inside=l.x>0. && l.y>0. && l.x<1. && l.y<1. && l.z<1.;
        sun=sunLight(p)*(away<7.?shadowAt(p,bias):inside?texture(shadowTex,l-vec3(0.,0.,bias)):1.);
    }
    vec3 c=albedo*(ambientLight(N,p)*shade+sun*(max(ndl,0.)+trans*max(-ndl,0.)));
    // Golden light thrown back up by the sand and the pale pavement.
    c+=albedo*lightColor()*.030*shade*max(0.,.45-N.y*.55)*smoothstep(-2.5,-8.2,p.y);
    c+=sun*gloss*pow(max(dot(N,normalize(v+sunDir.xyz)),0.),shine)*step(0.,ndl);
    pixel=vec4(fog(c,p),1.);
}
#endif
)glsl";

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x, v=d.y;
    float m=texture(noiseTex,vec3(lp.xy*7.,seed*5.)).r;
    k.rough=.32;
    if(species==0) {
        // Salema: silver with ten golden lines from the gill to the tail.
        k.albedo=mix(vec3(.93,.92,.86),vec3(.50,.58,.50),smoothstep(.35,1.,v))*(.92+.16*m);
        float q=v*5.4+.25*sin(s*3.6), on=smoothstep(.13,.19,s)*(1.-smoothstep(.76,.80,s))*smoothstep(-.86,-.74,v);
        float line=smoothstep(.30,.17,abs(fract(q)-.5))*on;
        k.albedo=mix(k.albedo,vec3(1.,.60,.035),line*.95);
        k.albedo=mix(k.albedo,vec3(.82,.66,.25),smoothstep(.13,.05,s)*.5);
        k.silver=.62*(1.-.75*line); k.irid=.16; k.scale=.011; k.rough=.27;
        k.albedo*=1.-.5*mouthLine(lp,d,.045,.0,-.012,.004);
    } else if(species==1) {
        // Two-banded bream: a black yoke behind the head, another at the tail.
        k.albedo=mix(vec3(.94,.94,.90),vec3(.56,.60,.56),smoothstep(-.1,1.,v))*(.93+.14*m);
        float lines=smoothstep(.32,.18,abs(fract(v*6.2+.2)-.5))*smoothstep(.26,.32,s)*(1.-smoothstep(.62,.68,s));
        k.albedo=mix(k.albedo,vec3(.86,.68,.22),lines*.5);
        float yoke=smoothstep(.040,.026,abs(s-.222-.030*v))*smoothstep(-.12,.10,v);
        float ring=smoothstep(.050,.034,abs(s-.715));
        float bar=max(yoke,ring);
        k.albedo=mix(k.albedo,vec3(.018,.02,.024),bar);
        k.silver=.66*(1.-bar); k.irid=.14; k.scale=.013; k.rough=.26;
        k.albedo*=1.-.5*mouthLine(lp,d,.05,-.012,-.026,.004);
    } else if(species==2) {
        // Gilthead: the gold band between the eyes, a dark blotch on the gill.
        k.albedo=mix(vec3(.93,.94,.93),vec3(.33,.42,.47),smoothstep(-.05,.95,v))*(.93+.14*m);
        float brow=smoothstep(.024,.012,abs(s-.062-.02*v))*smoothstep(.36,.55,v);
        k.albedo=mix(k.albedo,vec3(1.,.66,.07),brow);
        float blot=smoothstep(.055,.03,length(vec2(s-.215,(v-.34)*.11)));
        k.albedo=mix(k.albedo,vec3(.03,.025,.03),blot*.9);
        k.albedo=mix(k.albedo,vec3(.80,.32,.20),smoothstep(.05,.03,length(vec2(s-.205,(v+.02)*.09)))*.5);
        k.silver=.78*(1.-max(blot,brow)); k.irid=.2; k.scale=.012; k.rough=.24;
        k.albedo*=1.-.6*mouthLine(lp,d,.075,-.02,-.040,.005);
    } else if(species==3) {
        // Ornate wrasse. Males wear a blue and red sash, females five saddles.
        bool male=seed>.62;
        vec3 side=mix(vec3(.62,.70,.16),vec3(.17,.46,.24),smoothstep(-.2,.9,v));
        float thread=smoothstep(.34,.12,abs(fract(s*46.+.5*step(.5,fract(v*4.)))-.5));
        k.albedo=mix(side,vec3(.10,.38,.62),thread*.42);
        float head=smoothstep(.245,.215,s+.02*v);
        vec3 face=vec3(.80,.23,.075);
        float swirl=smoothstep(.16,.06,abs(fract(v*2.1+1.7*sin(s*17.)+.1)-.5));
        face=mix(face,vec3(.06,.42,.85),swirl*.85);
        k.albedo=mix(k.albedo,face,head);
        if(male) {
            k.albedo=mix(k.albedo,vec3(.08,.35,.95),smoothstep(.030,.020,abs(s-.285)));
            k.albedo=mix(k.albedo,vec3(.78,.10,.05),smoothstep(.016,.009,abs(s-.330)));
        } else {
            float sad=smoothstep(.16,.10,abs(fract((s-.27)*9.4)-.5))*step(.27,s)*(1.-smoothstep(.78,.80,s))*smoothstep(-.25,.35,v);
            k.albedo=mix(k.albedo,vec3(.03,.07,.05),sad*.85);
        }
        k.irid=.32; k.silver=.12; k.scale=.014; k.rough=.3;
        k.albedo*=1.-.6*mouthLine(lp,d,.045,.0,-.005,.004);
    } else if(species==4) {
        // Rainbow wrasse: a toothed orange ribbon on a blue-green back.
        k.albedo=mix(vec3(.95,.95,.88),vec3(.035,.24,.27),smoothstep(-.32,-.02,v));
        float tooth=.17*abs(fract(s*15.)-.5)*2.;
        float ribbon=smoothstep(.05,.0,abs(v-.20)-.14-tooth*.9)*smoothstep(.06,.12,s);
        k.albedo=mix(k.albedo,vec3(1.,.36,.03),ribbon);
        float blot=smoothstep(.02,.0,abs(v+.13)-.10)*smoothstep(.22,.25,s)*(1.-smoothstep(.46,.54,s));
        k.albedo=mix(k.albedo,vec3(.02,.02,.04),blot);
        k.albedo=mix(k.albedo,vec3(.12,.42,.86),smoothstep(.05,.02,abs(v+.30))*smoothstep(.02,.08,s)*.8);
        k.irid=.28; k.silver=.14; k.scale=.010; k.rough=.28;
        k.albedo*=1.-.6*mouthLine(lp,d,.05,.0,-.008,.004);
    } else if(species==5) {
        // Damselfish: umber edged with light, the youngest electric blue.
        float young=step(seed,.30);
        k.albedo=mix(vec3(.10,.064,.045),vec3(.30,.22,.13),.55*m)*(.8+.35*smoothstep(-.9,.2,v)); k.scale=.030;
        vec3 blue=mix(vec3(.02,.05,.20),vec3(.05,.32,1.),smoothstep(-.35,.25,sin(s*13.+v*2.)+.3));
        k.albedo=mix(k.albedo,blue,young);
        k.emit=blue*young*.10*mix(1.,.3,NIGHT);
        k.silver=.18; k.irid=.25; k.rough=.36;
    } else {
        // Dusky grouper: red-brown, clouded with pale gold, a yellow throat.
        vec3 back=vec3(.165,.085,.045), belly=vec3(.66,.42,.13);
        k.albedo=mix(belly,back,smoothstep(-.95,-.15,v))*(.7+.6*m);
        // Read askew, or the squares of the noise would show.
        vec3 q=vec3(dot(lp,vec3(.36,.48,-.80)),dot(lp,vec3(-.80,.60,0.)),dot(lp,vec3(.48,.64,.60)))+seed*3.;
        float a=texture(noiseTex,q*1.9).r, b=texture(noiseTex,q*4.7).g;
        float cloud=smoothstep(.42,.70,a*.65+b*.42);
        k.albedo=mix(k.albedo,vec3(.62,.57,.36),cloud*.62*smoothstep(-.8,-.2,v));
        k.albedo=mix(k.albedo,vec3(.55,.45,.28),smoothstep(.012,.004,abs(lp.y-.030+.55*(s-.08)))*step(.08,s)*step(s,.23)*.6);
        k.silver=.03; k.scale=.010; k.rough=.46;
        k.albedo*=1.-.8*mouthLine(lp,d,.125,.012,-.030,.006);
        k.albedo*=1.-.35*gill(d,.29,.010);
    }
    if(species<6) k.albedo*=1.-.34*gill(d,species==4 || species==3?.215:.225,.008);
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float ray=smoothstep(.45,.05,abs(fract(d.x*(fin==4?21.:18.))-.5));
    float edge=smoothstep(.80,.97,d.y);
    if(species==0) k.albedo=vec3(.72,.66,.40);
    else if(species==1) {
        k.albedo=vec3(.42,.42,.38);
        if(fin==1 || fin==3) k.albedo=mix(k.albedo,vec3(.03),smoothstep(.72,.90,d.x));
        if(fin==6) k.albedo=vec3(.05);
    } else if(species==2) k.albedo=mix(vec3(.50,.53,.55),vec3(.12,.12,.14),fin==1?smoothstep(.2,.05,abs(d.y-.5)):edge*float(fin==4));
    else if(species==3) k.albedo=mix(vec3(.80,.36,.09),vec3(.06,.38,.80),max(edge,fin==4?smoothstep(.72,.95,abs(d.x*2.-1.)):0.));
    else if(species==4) {
        k.albedo=mix(vec3(.92,.42,.12),vec3(.10,.45,.72),edge);
        if(fin==1) k.albedo=mix(k.albedo,vec3(.04,.02,.05),smoothstep(.13,.07,length(vec2((d.x-.09)*1.6,d.y-.55))));
    } else if(species==5) k.albedo=mix(vec3(.07,.05,.045),vec3(.03,.13,.55),step(seed,.30));
    else k.albedo=mix(vec3(.14,.08,.05),vec3(.62,.66,.62),smoothstep(.93,.99,d.y));
    k.albedo*=.72+.42*ray;
    k.trans=.5;
    k.alpha=(species==6?.97:species==5 || species==3?.90:.72+.24*ray)*smoothstep(1.,.90,d.y);
    if(fin==5) k.alpha*=species==6?.85:.55;
}
void eyePaint(inout Skin k,float r) {}
)glsl";

enum Kind { Salema, Bream, Gilthead, Ornate, Rainbow, Damsel, Grouper };

SCAN(goldlined_bream,"goldlined-bream")
SCAN(black_bream,"black-bream")
SCAN(red_bream,"red-bream")
SCAN(ornate_wrasse,"ornate-wrasse")
SCAN(rainbow_wrasse,"rainbow-wrasse")
SCAN(giant_bass,"giant-bass")

inline std::vector<Spec> species() {
    std::vector<Spec> out(7);
    Spec& a=out[Salema];
    a.body={{0,.018f,-.014f,.010f},{.07f,.066f,-.052f,.036f},{.20f,.118f,-.108f,.056f},{.40f,.140f,-.136f,.062f},
            {.58f,.108f,-.106f,.046f},{.72f,.050f,-.050f,.024f},{.80f,.034f,-.034f,.016f}};
    a.eyeS=.075f; a.eyeY=.022f; a.eyeR=.027f; a.iris={.98f,.74f,.12f}; a.pupil=.52f;
    a.dorsal={.27f,.70f,.030f,.062f,.030f,.25f,.45f,.95f};
    a.anal={.50f,.71f,.030f,.050f,.024f,.2f,.55f,.95f};
    a.pectoral={.215f,-.035f,.135f,.030f,.45f,.30f}; a.pelvic={.30f,0,.085f,.024f,.30f,.45f};
    a.caudal={.27f,.20f,.55f,1.15f,0}; a.detail=0; a.rings=24; a.sides=14; a.amplitude=.95f;
    a.scan=scan_goldlined_bream; a.look=ScanLook::silvery(); a.look.live(1.5f,1.5f);
    Spec& b=out[Bream];
    b.body={{0,.008f,-.030f,.012f},{.07f,.080f,-.070f,.043f},{.20f,.182f,-.142f,.070f},{.36f,.216f,-.182f,.076f},
            {.54f,.172f,-.150f,.058f},{.70f,.068f,-.066f,.029f},{.80f,.042f,-.042f,.018f}};
    b.eyeS=.098f; b.eyeY=.040f; b.eyeR=.031f; b.iris={.85f,.78f,.55f}; b.pupil=.60f;
    b.dorsal={.25f,.72f,.040f,.092f,.030f,.28f,.42f,.95f}; b.anal={.50f,.72f,.040f,.070f,.024f,.2f,.50f,.95f};
    b.pectoral={.235f,-.045f,.205f,.036f,.46f,.34f}; b.pelvic={.31f,0,.135f,.032f,.28f,.42f};
    b.caudal={.32f,.20f,.50f,1.15f,0}; b.stiffness=2.8f; b.amplitude=.85f;
    b.scan=scan_black_bream; b.look={1.1f,.45f,.3f,.12f,.45f}; b.look.size=.85f; b.look.live(1.6f,1.2f);
    Spec& g=out[Gilthead];
    g=b; g.body={{0,.000f,-.040f,.014f},{.06f,.082f,-.070f,.045f},{.17f,.166f,-.122f,.072f},{.34f,.186f,-.152f,.080f},
            {.54f,.140f,-.124f,.060f},{.70f,.060f,-.058f,.030f},{.80f,.038f,-.038f,.018f}};
    g.eyeS=.105f; g.eyeY=.050f; g.eyeR=.026f; g.iris={.70f,.62f,.42f};
    g.dorsal={.25f,.72f,.036f,.074f,.028f,.28f,.42f,.95f}; g.caudal={.31f,.21f,.58f,1.2f,0};
    g.scan=scan_red_bream; g.look={1,.3f,.32f,.12f,.45f}; g.look.live(1.4f,1.4f);
    Spec& o=out[Ornate];
    o.body={{0,.012f,-.012f,.010f},{.07f,.055f,-.050f,.034f},{.20f,.098f,-.092f,.052f},{.42f,.112f,-.112f,.054f},
            {.62f,.088f,-.090f,.040f},{.75f,.058f,-.058f,.024f},{.82f,.050f,-.050f,.017f}};
    o.eyeS=.090f; o.eyeY=.026f; o.eyeR=.017f; o.iris={.90f,.34f,.12f};
    o.dorsal={.24f,.77f,.034f,.052f,.044f,.3f,.40f,.85f}; o.anal={.48f,.77f,.034f,.050f,.042f,.3f,.45f,.85f};
    o.pectoral={.225f,-.018f,.135f,.040f,.62f,.05f}; o.pelvic={.28f,0,.075f,.022f,.25f,.45f};
    o.caudal={.20f,.17f,.30f,2.2f,0}; o.waves=.9f; o.amplitude=.65f; o.bodyEnd=.82f;
    o.scan=scan_ornate_wrasse; o.look.live(1.5f,1.6f);
    Spec& r=out[Rainbow];
    r.body={{0,.010f,-.010f,.008f},{.07f,.040f,-.036f,.026f},{.20f,.066f,-.062f,.040f},{.42f,.076f,-.074f,.042f},
            {.64f,.062f,-.062f,.032f},{.76f,.044f,-.044f,.021f},{.83f,.040f,-.040f,.015f}};
    r.eyeS=.090f; r.eyeY=.017f; r.eyeR=.014f; r.iris={.95f,.45f,.15f}; r.bodyEnd=.83f;
    r.dorsal={.23f,.78f,.060f,.066f,.036f,.08f,.35f,.85f}; r.anal={.47f,.78f,.028f,.042f,.034f,.3f,.45f,.85f};
    r.pectoral={.215f,-.014f,.105f,.030f,.58f,.08f}; r.pelvic={.265f,0,.055f,.016f,.22f,.45f};
    r.caudal={.13f,.15f,-.10f,2.f,0}; r.waves=1.05f; r.amplitude=.7f;
    r.scan=scan_rainbow_wrasse; r.look.live(1.6f,1.6f);
    Spec& c=out[Damsel];
    c.body={{0,.012f,-.014f,.010f},{.08f,.080f,-.070f,.042f},{.22f,.140f,-.130f,.062f},{.42f,.156f,-.150f,.062f},
            {.60f,.112f,-.110f,.044f},{.72f,.050f,-.050f,.024f},{.78f,.040f,-.040f,.017f}};
    c.eyeS=.095f; c.eyeY=.030f; c.eyeR=.032f; c.iris={.55f,.50f,.42f}; c.bodyEnd=.78f;
    c.dorsal={.26f,.70f,.055f,.100f,.040f,.6f,.45f,1.f}; c.anal={.46f,.70f,.050f,.090f,.040f,.5f,.50f,1.f};
    c.pectoral={.23f,-.03f,.14f,.034f,.50f,.25f}; c.pelvic={.30f,0,.12f,.024f,.25f,.50f};
    c.caudal={.34f,.24f,.72f,.95f,0}; c.detail=0; c.rings=20; c.sides=12;
    Spec& e=out[Grouper];
    e.body={{0,.028f,-.040f,.022f},{.06f,.075f,-.090f,.055f},{.18f,.138f,-.140f,.090f},{.36f,.165f,-.158f,.100f},
            {.56f,.128f,-.122f,.074f},{.72f,.076f,-.074f,.042f},{.81f,.064f,-.062f,.026f}};
    e.eyeS=.105f; e.eyeY=.062f; e.eyeR=.017f; e.iris={.55f,.38f,.16f}; e.bodyEnd=.81f; e.round=2.2f;
    e.dorsal={.27f,.74f,.055f,.085f,.055f,.78f,.35f,.80f}; e.anal={.56f,.74f,.045f,.095f,.050f,.5f,.45f,.85f};
    e.pectoral={.285f,-.045f,.165f,.062f,.60f,.18f}; e.pelvic={.31f,0,.12f,.034f,.30f,.45f};
    e.caudal={.24f,.17f,-.10f,2.f,0}; e.waves=.92f; e.stiffness=2.6f; e.amplitude=.85f; e.breath=.009f;
    e.scan=scan_giant_bass; e.look=ScanLook::matt(); e.look.live(1.3f,1.3f);
    return out;
}

inline float ground(float x,float z) {
    float way=1-ease((fabsf(x)-2.1f)*.8f);
    float dune=.13f*sinf(x*.55f+.9f*sinf(z*.31f))*cosf(z*.47f+x*.21f)+.05f*sinf(z*1.3f+x*.9f)+.035f*sinf(x*2.1f-z*.8f);
    // On the way the sand lies thin, with the paving showing through.
    return floorY+lerpf(dune+.06f,dune*.42f-.026f,way)+.4f*ease((fabsf(x)-13)*.08f)+.5f*ease((z-27)*.1f);
}

// The two amphorae the moray lives in.
struct Pot {V foot,axis; float size;};
constexpr Pot pots[2]={{{-2.95f,floorY+.06f,1.45f},{.93f,.30f,.17f},1.12f},{{3.55f,floorY+.06f,1.40f},{-.93f,.30f,.17f},1.12f}};

struct Builder: Garden {
    std::vector<V> perches;
    explicit Builder(World& w):Garden(w,90210) {}
    V honey() {return mix({.80f,.70f,.53f},{.90f,.83f,.69f},rnd())*rnd(.90f,1.06f);}
    // A dressed stone with rounded edges, half sizes along three axes.
    void block(V c,V half,V ax,V ay,V az,float round=.03f,bool solid=true) {
        const float k[4]={-1,-1,1,1};
        round=std::min(round,.48f*std::min({half.x,half.y,half.z}));
        const V axes[3]={ax,ay,az};
        const float h[3]={half.x,half.y,half.z};
        V tint=honey();
        for(int f=0;f<6;++f) {
            int a=f/2,b=(a+1)%3,d=(a+2)%3;
            float s=f%2?1.f:-1.f;
            for(int i=0;i<4;++i) for(int j=0;j<4;++j) {
                if(i<3 && j<3) {
                    unsigned q=vertices.size();
                    if(s<0) indices.insert(indices.end(),{q,q+4,q+1,q+1,q+4,q+5});
                    else indices.insert(indices.end(),{q,q+1,q+4,q+1,q+5,q+4});
                }
                // Inner box corner plus a rounded offset.
                float u=k[i]*(h[b]-round), v=k[j]*(h[d]-round);
                V in=axes[a]*(s*(h[a]-round))+axes[b]*u+axes[d]*v;
                V o=axes[a]*s;
                if(i==0 || i==3) o=o+axes[b]*k[i];
                if(j==0 || j==3) o=o+axes[d]*k[j];
                o=unit(o);
                add(c+in+o*round,o,tint,Marble,0,0,0,1);
            }
        }
        if(solid) world.box(c,half,ax,ay,az);
    }
    void block(V c,V half,float yaw=0,float round=.03f,bool solid=true) {
        block(c,half,rotateY({1,0,0},yaw),{0,1,0},rotateY({0,0,1},yaw),round,solid);
    }
    // A broken bit, tipped any way.
    void chip(V c,V ax,float k) {
        const V az=unit(cross(ax,{0,1,0})), ay=cross(az,ax);
        block(c,{k,k*.55f,k*.75f},ax,ay,az,k*.22f,false);
    }
    // A fluted shaft from foot along axis. A ragged one has been snapped off.
    void shaft(V foot,V axis,float len,float r0,float r1,int sides,float ragged=0,bool lower=false,float from=.01f) {
        V u=unit(cross(axis,fabsf(axis.y)<.9f?V{0,1,0}:V{0,0,1})), w=cross(axis,u);
        V tint=honey();
        const int rows=ragged>0?8:6;
        float ph=rnd(0,tau), ph2=rnd(0,tau);
        auto jag=[&](float g){return ragged*(.55f*sinf(g+ph)+.30f*sinf(3*g+ph2)+.18f*sinf(7*g+ph));};
        auto flute=[&](float g) {
            float x=g*20/tau; x=2*(x-floorf(x))-1;
            return 1-.085f*sqrtf(std::max(0.f,1-x*x));
        };
        for(int i=0;i<=rows;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rows,sides);
            float t=i/float(rows), g=tau*(j%sides)/sides+1e-3f, e=.02f;
            float r=lerpf(r0,r1,t)+.012f*sinf(pi*t), y=t*len+jag(g)*t*t*t;
            float slope=(flute(g+e)-flute(g-e))/(2*e);
            V radial=u*cosf(g)+w*sinf(g), side=w*cosf(g)-u*sinf(g);
            add(foot+radial*(r*flute(g))+axis*y,radial*flute(g)-side*slope,tint,Marble,0,from+y,0,1);
        }
        // A whole column's ends are hidden. A break follows the flutes all the
        // way round and dips towards the middle.
        if(ragged>0) for(int end=lower?0:1;end<2;++end) {
            const V out=axis*(end?1.f:-1.f);
            const float r=end?r1:r0;
            for(int i=0;i<=4;++i) for(int j=0;j<=sides;++j) {
                cell(i,j,4,sides);
                const float f=1-i/4.f, g=tau*(j%sides)/sides+1e-3f;
                const float lip=end?jag(g):0.f, rough=ragged*(.16f*sinf(g*3+f*9+ph)+.12f*sinf(g*5-f*13+ph2))*f*(1-f)*4;
                V p=foot+(u*cosf(g)+w*sinf(g))*(r*f*(i?1.f:flute(g)))+axis*(end?len+lip*f*f:0.f)-out*(ragged*.5f*(1-f*f))+out*rough;
                add(p,out+(u*cosf(g*3+f*4)+w*sinf(g*2-f*5))*(.35f*f)-(u*cosf(g)+w*sinf(g))*(ragged*f),tint*(.90f+.06f*f),Marble,0,0,0,1);
            }
        }
        world.shape(foot-V{r0,r0,r0}+V{std::min(0.f,axis.x*len),std::min(0.f,axis.y*len),std::min(0.f,axis.z*len)},
                    foot+V{r0,r0,r0}+V{std::max(0.f,axis.x*len),std::max(0.f,axis.y*len),std::max(0.f,axis.z*len)},[&](V p) {
            V d=p-foot; float y=dot(d,axis);
            float a=length(d-axis*y)-lerpf(r0,r1,sat(y/len)), b=fabsf(y-len*.5f)-len*.5f-ragged*.4f;
            return std::min(std::max(a,b),0.f)+hypotf(std::max(a,0.f),std::max(b,0.f));
        });
    }
    void turned(V at,const std::vector<std::array<float,2>>& profile,int sides,V axis={0,1,0}) {
        int first=vertices.size();
        lathe(at,axis,profile,sides,honey(),Marble);
        for(size_t i=first;i<vertices.size();++i) {vertices[i].a0=vertices[i].a1=vertices[i].a2=0; vertices[i].a3=1;}
    }
    void base(V p,float r,int sides) {
        block(p+V{0,.07f,0},{r*1.38f,.075f,r*1.38f},0,.02f);
        turned(p+V{0,.14f,0},{{r*1.2f,0},{r*1.36f,.03f},{r*1.36f,.07f},{r*1.2f,.10f},{r*1.10f,.12f},{r*1.10f,.15f},{r*1.22f,.17f},{r*1.22f,.20f},{r*1.05f,.23f},{r*.98f,.26f}},sides);
    }
    // An Ionic capital: egg moulding, cushion and a pair of scrolls.
    void capital(V p,float r,bool fine) {
        turned(p,{{r*.98f,-.02f},{r*1.06f,.02f},{r*1.04f,.05f},{r*1.30f,.12f},{r*1.34f,.17f},{r*1.1f,.20f}},fine?28:16);
        block(p+V{0,.21f,0},{r*1.34f,.055f,r*1.10f},0,.03f,false);
        for(float side:{-1.f,1.f}) {
            V c=p+V{side*r*1.36f,.10f,0};
            float R=r*.50f;
            turned(c-V{0,0,r*1.12f},{{.0f,0},{R*.84f,.0f},{R,.02f},{R*.80f,r*.55f},{R*.70f,r*1.12f},{R*.80f,r*1.7f},{R,r*2.22f},{R*.84f,r*2.24f},{0,r*2.24f}},fine?20:12,{0,0,1});
            if(!fine) continue;
            // The scroll itself stands out from the face.
            V tint=honey();
            const int rows=34,ring_=5;
            for(int i=0;i<=rows;++i) for(int j=0;j<=ring_;++j) {
                cell(i,j,rows,ring_);
                float t=i/float(rows), a=pi*.5f-side*t*tau*2.1f, q=R*(1.02f-.86f*powf(t,.8f)), b=tau*j/ring_, w=r*.075f*(1-.5f*t);
                V out={cosf(a),sinf(a),0};
                V o=out*cosf(b)+V{0,0,-side*sinf(b)};
                add(c+V{0,0,-r*1.13f}+out*q+o*w,o,tint,Marble,0,0,0,1);
            }
        }
        block(p+V{0,.30f,0},{r*1.42f,.045f,r*1.30f},0,.02f);
        perches.push_back(p+V{rnd(-.2f,.2f),.35f,rnd(-.2f,.2f)});
    }
    static constexpr float shaftLength=4.05f, columnTop=.40f+shaftLength+.35f;
    // height: 1 for a whole column, less for one snapped off part of the way up
    void column(V p,float r,float height,int sides) {
        base(p,r,sides>60?28:16);
        float from=rnd(.2f,1.2f);
        if(height>=1) {
            shaft(p+V{0,.40f,0},{0,1,0},shaftLength,r,r*.86f,sides,0,false,from);
            capital(p+V{0,.40f+shaftLength,0},r*.86f,sides>60);
        } else {
            float len=shaftLength*height;
            shaft(p+V{0,.40f,0},{0,1,0},len,r,lerpf(r,r*.86f,height),sides,.17f,false,from);
            perches.push_back(p+V{0,.40f+len-.10f,0});
        }
        world.features.push_back({p+V{0,1.2f+1.4f*height,0},r*1.15f,.9f+.9f*height});
    }
    // Part of a shaft on the ground.
    void drum(V p,float yaw,float len,float r,int sides) {
        V axis=unit(V{cosf(yaw),rnd(-.05f,.07f),sinf(yaw)});
        p.y=ground(p.x,p.z)+r*.72f;
        shaft(p-axis*(len*.5f),axis,len,r,r*.94f,sides,.05f,true);
        perches.push_back(p+V{0,r*.95f,0});
        perches.push_back(p+axis*(len*.3f)+V{0,r*.93f,0});
        world.features.push_back({p+V{0,.25f,0},len*.45f,.35f});
    }
    // A beam of three stones laid on columns along z.
    void entablature(float x,float z0,float z1,float inner,bool broken) {
        float y=floorY+columnTop, len=(z1-z0)*.5f, mid=(z0+z1)*.5f;
        block({x,y+.23f,mid},{.33f,.23f,len},0,.02f);
        block({x,y+.46f,mid},{.37f,.035f,len+.02f},0,.015f,false);
        float cut=broken?len*.72f:len;
        block({x,y+.68f,mid+(len-cut)},{.31f,.19f,cut},0,.02f);
        for(float z=z0+.12f+2*(len-cut);z<z1;z+=.27f) block({x+inner*.36f,y+.83f,z},{.06f,.055f,.075f},0,.01f,false);
        block({x,y+.94f,mid+(len-cut)},{.50f,.075f,cut+.05f},0,.03f);
        for(float z=z0+.6f;z<z1;z+=1.4f) perches.push_back({x+inner*.2f,y+(z<z0+2*(len-cut)?.49f:1.02f),z});
    }
    void amphora(V foot,V axis,float size,float neck=1) {
        V c=mix({.62f,.29f,.15f},{.72f,.42f,.24f},rnd());
        lathe(foot,axis,{{.0f,0},{.045f*size,.03f*size},{.05f*size,.10f*size},{.15f*size,.30f*size},{.225f*size,.52f*size},{.235f*size,.66f*size},
                         {.19f*size,.80f*size},{.10f*size*neck,.89f*size},{.082f*size*neck,1.f*size},{.085f*size*neck,1.08f*size},{.115f*size*neck,1.12f*size},{.112f*size*neck,1.16f*size},
                         {.080f*size*neck,1.155f*size},{.068f*size*neck,1.05f*size},{.066f*size*neck,.92f*size},{.12f*size,.80f*size}},24,c,Clay,.015f);
        V u=unit(cross(axis,fabsf(axis.y)<.9f?V{0,1,0}:V{1,0,0}));
        for(float s:{-1.f,1.f}) {
            V a=foot+axis*(1.06f*size)+u*(s*.08f*size), b=foot+axis*(.76f*size)+u*(s*.20f*size);
            tube(a,mix(a,b,.25f)+u*(s*.17f*size),b,[=](float){return .022f*size;},9,7,c*.95f,Clay);
        }
        world.capsule(foot+axis*(.25f*size),foot+axis*(.78f*size),.17f*size,.22f*size);
        world.capsule(foot+axis*(.8f*size),foot+axis*(1.1f*size),.12f*size,.10f*size);
    }
    void tuft(V p,float h,int blades) {
        for(int k=0;k<blades;++k) {
            float a=rnd(0,tau), l=h*rnd(.55f,1.f), w=rnd(.008f,.014f);
            V foot=p+ring(rnd(0,tau))*rnd(0,.13f), lean=ring(a)*(l*rnd(.12f,.55f)), side=ring(a+pi*.5f);
            foot.y=ground(foot.x,foot.z)-.02f;
            V c=mix({.13f,.30f,.05f},{.34f,.46f,.10f},rnd());
            for(int i=0;i<=4;++i) for(int j=0;j<2;++j) {
                cell(i,j,4,1);
                float t=i*.25f;
                V q=foot+V{0,l*t*(1-.12f*t),0}+lean*(t*t)+side*((j?w:-w)*(1-.75f*t*t));
                add(q,unit(cross(side,V{0,1,0}+lean*(2*t/l))),c,Leaf,l*t*.30f,t,rnd());
            }
        }
    }

    // Carve a shape given as a distance function: naive surface nets with
    // normals taken from the function itself.
    template<class F> void sculpt(V lo,V hi,float h,V at,float yaw,V tint,F f) {
        int nx=int((hi.x-lo.x)/h)+2, ny=int((hi.y-lo.y)/h)+2, nz=int((hi.z-lo.z)/h)+2;
        std::vector<float> d(size_t(nx)*ny*nz);
        std::vector<int> id(d.size(),-1);
        auto I=[&](int x,int y,int z){return (size_t(z)*ny+y)*nx+x;};
        for(int z=0;z<nz;++z) for(int y=0;y<ny;++y) for(int x=0;x<nx;++x) d[I(x,y,z)]=f(lo+V{x*h,y*h,z*h});
        for(int z=0;z+1<nz;++z) for(int y=0;y+1<ny;++y) for(int x=0;x+1<nx;++x) {
            float c[8]; int mask=0;
            for(int k=0;k<8;++k) {c[k]=d[I(x+(k&1),y+(k>>1&1),z+(k>>2))]; mask|=(c[k]<0)<<k;}
            if(mask==0 || mask==255) continue;
            V sum{}; int n=0;
            for(int k=0;k<8;++k) for(int b=1;b<8;b<<=1) if(!(k&b) && (c[k]<0)!=(c[k|b]<0)) {
                float t=c[k]/(c[k]-c[k|b]);
                V a={float(k&1),float(k>>1&1),float(k>>2)};
                sum=sum+a+V{b==1?t:0.f,b==2?t:0.f,b==4?t:0.f}; ++n;
            }
            V p=lo+(V{float(x),float(y),float(z)}+sum*(1.f/n))*h;
            const float e=h*.45f;
            V g={f(p+V{e,0,0})-f(p-V{e,0,0}),f(p+V{0,e,0})-f(p-V{0,e,0}),f(p+V{0,0,e})-f(p-V{0,0,e})};
            id[I(x,y,z)]=vertices.size();
            add(at+rotateY(p,yaw),rotateY(unit(g),yaw),tint,Marble,.72f,0,0,1);
        }
        auto face=[&](int a,int b,int c,int e,bool flip) {
            if(a<0 || b<0 || c<0 || e<0) return;
            unsigned A=a,B=b,C=c,E=e;
            if(flip) indices.insert(indices.end(),{A,B,C,A,C,E}); else indices.insert(indices.end(),{A,C,B,A,E,C});
        };
        for(int z=1;z+1<nz;++z) for(int y=1;y+1<ny;++y) for(int x=1;x+1<nx;++x) {
            bool in=d[I(x,y,z)]<0;
            if(in!=(d[I(x+1,y,z)]<0)) face(id[I(x,y-1,z-1)],id[I(x,y,z-1)],id[I(x,y,z)],id[I(x,y-1,z)],in);
            if(in!=(d[I(x,y+1,z)]<0)) face(id[I(x-1,y,z-1)],id[I(x-1,y,z)],id[I(x,y,z)],id[I(x,y,z-1)],in);
            if(in!=(d[I(x,y,z+1)]<0)) face(id[I(x-1,y-1,z)],id[I(x,y-1,z)],id[I(x,y,z)],id[I(x-1,y,z)],in);
        }
    }
    // A robed woman, one arm lost, the other holding out a bowl. She stands
    // with her weight on one leg; 2.7 m from hem to hair, facing -z.
    static float robed(V p) {
        auto join=[](float a,float b,float k) {float h=std::max(k-fabsf(a-b),0.f)/k; return std::min(a,b)-h*h*k*.25f;};
        auto cone=[](V p,V a,V b,float ra,float rb) {
            V ab=b-a; float t=sat(dot(p-a,ab)/dot(ab,ab));
            return length(p-a-ab*t)-lerpf(ra,rb,t);
        };
        auto egg=[](V p,V c,V r) {
            V q=p-c; float a=length(V{q.x/r.x,q.y/r.y,q.z/r.z}), b=length(V{q.x/(r.x*r.x),q.y/(r.y*r.y),q.z/(r.z*r.z)});
            return b>1e-5f?a*(a-1)/b:-r.x;
        };
        const float y=p.y;
        // The skirt: an oval that widens to the hem, falling in deep folds.
        float hips=.075f*ease((y-.5f)*.9f)*(1-ease((y-1.35f)*2));
        V q={p.x+hips*.6f,y,p.z};
        float down=1-sat(y/1.55f), a=atan2f(q.z*1.18f,q.x);
        float fold=sinf(a*11+1.1f*sinf(y*1.7f)+.4f)+.45f*sinf(a*23+y*1.3f);
        float r=lerpf(.225f,.325f,powf(down,.8f))+.018f*fold*(.25f+down)+.035f*ease((.12f-y)*7);
        float skirt=std::max(sqrtf(q.x*q.x+q.z*q.z*1.4f)-r,std::max(.02f-y,y-1.56f))*.8f;
        // The free knee presses through the cloth.
        float leg=cone(p,{.115f,1.36f,-.03f},{.150f,.80f,-.215f},.125f,.105f);
        leg=join(leg,cone(p,{.150f,.80f,-.215f},{.165f,.10f,-.12f},.100f,.080f),.07f);
        float f=join(skirt,leg,.10f);
        // Feet under the hem.
        f=join(f,egg(p,{.17f,.045f,-.36f},{.055f,.05f,.13f}),.04f);
        f=join(f,egg(p,{-.12f,.045f,-.30f},{.055f,.05f,.12f}),.04f);
        // Trunk, bust and shoulders, with the girdle drawn in.
        V t={p.x,y,p.z*1.28f};
        float trunk=cone(t,{-.02f,1.50f,0},{0,1.93f,.0f},.195f,.215f);
        trunk=join(trunk,egg(p,{.095f,1.90f,-.135f},{.088f,.092f,.080f}),.07f);
        trunk=join(trunk,egg(p,{-.095f,1.90f,-.135f},{.088f,.092f,.080f}),.07f);
        trunk+=.008f*sinf(p.x*46+3*sinf(y*5))*step01(1.45f,1.7f,y)*(1-step01(1.95f,2.1f,y))*(p.z<0?1.f:.4f);
        f=join(f,trunk,.09f);
        f=join(f,fabsf(y-1.60f)<.2f?length(V{sqrtf(p.x*p.x+p.z*p.z*1.6f)-.205f,y-1.60f,0})-.022f:1.f,.03f);
        f=join(f,cone(p,{-.245f,2.10f,.005f},{.245f,2.105f,.005f},.098f,.098f),.10f);
        // The mantle: a rolled fold from shoulder to hip and a long fall behind.
        float roll=cone(p,{-.20f,2.13f,-.085f},{.235f,1.47f,-.150f},.055f,.075f)+.010f*sinf((p.x-p.y)*38);
        f=join(f,roll,.045f);
        float fall=cone({p.x,y,p.z*.8f},{-.285f,2.02f,.06f},{-.335f,.55f,.07f},.085f,.125f)+.014f*sinf(p.x*52+p.z*40+y*1.2f);
        f=join(f,std::max(fall,.5f-y),.05f);
        // Arms.
        float arm=cone(p,{.335f,2.07f,.01f},{.405f,1.70f,.03f},.080f,.066f);
        arm=join(arm,cone(p,{.405f,1.70f,.03f},{.300f,1.60f,-.315f},.064f,.044f),.04f);
        arm=join(arm,egg(p,{.285f,1.605f,-.375f},{.045f,.034f,.062f}),.03f);
        f=join(f,arm,.05f);
        float bowl=std::max(length(p-V{.265f,1.715f,-.410f})-.105f,y-1.700f);
        bowl=std::max(bowl,-(length(p-V{.265f,1.735f,-.410f})-.095f));
        f=join(f,bowl,.015f);
        float stump=cone(p,{-.335f,2.07f,.01f},{-.420f,1.74f,.0f},.080f,.070f);
        stump=std::max(stump,dot(p-V{-.405f,1.80f,0},unit(V{-.5f,-.85f,-.2f}))+.012f*sinf(p.z*60)*sinf(p.x*47));
        f=join(f,stump,.05f);
        // Neck and head, turned a little to one side.
        f=join(f,cone(p,{0,2.12f,.01f},{.005f,2.36f,-.015f},.076f,.066f),.06f);
        V h=rotateY(p-V{.005f,2.485f,-.03f},.30f);
        float head=egg(h,{0,.015f,.0f},{.104f,.142f,.122f});
        head=join(head,egg(h,{0,-.070f,-.040f},{.068f,.068f,.074f}),.06f);
        head=join(head,cone(h,{0,.028f,-.112f},{0,-.022f,-.139f},.010f,.018f),.018f);       // nose
        head=join(head,cone(h,{-.055f,.040f,-.098f},{.055f,.040f,-.098f},.013f,.013f),.022f); // brow
        for(float s:{-1.f,1.f}) {
            head=std::max(head,-(length(h-V{s*.040f,.016f,-.124f})-.017f));
            head=join(head,egg(h,{s*.040f,.014f,-.106f},{.019f,.011f,.012f}),.006f);
        }
        head=join(head,cone(h,{-.022f,-.060f,-.110f},{.022f,-.060f,-.110f},.0085f,.0085f),.012f); // lips
        head=join(head,egg(h,{0,-.100f,-.092f},{.024f,.020f,.022f}),.02f);
        // Hair: waves drawn back from a centre parting into a knot.
        float wave=.007f*sinf(atan2f(h.x,h.y+.02f)*26+h.z*30);
        float hair=std::max(egg(h,{0,.040f,.022f},{.122f,.142f,.130f})+wave,-(egg(h,{0,-.035f,-.125f},{.086f,.120f,.080f})));
        hair=join(hair,egg(h,{0,.0f,.150f},{.060f,.055f,.055f})+wave,.03f);
        hair=join(hair,length(V{hypotf(h.x,h.z-.012f)-.112f,h.y-.082f+.25f*h.z,0})-.012f,.012f); // fillet
        head=join(head,hair,.012f);
        f=join(f,head,.035f);
        // Four hundred storms have softened it.
        return f+.004f*sinf(p.x*31+p.y*17)*sinf(p.z*29+p.y*23);
    }
    void statue(V p) {
        float y=floorY;
        for(int k=0;k<2;++k) {
            float half=k?1.30f:1.78f;
            // Each course is four stones around a core.
            for(int s=0;s<2;++s) for(float side:{-1.f,1.f})
                block({p.x+(s?side*(half-.35f):side*half*.5f),y+.13f+.26f*k,p.z+(s?.36f:-half+.36f)},
                      s?V{.35f,.13f,half-.37f}:V{half*.5f-.004f,.13f,.36f},0,.022f,false);
            world.box({p.x,y+.13f+.26f*k,p.z},{half,.13f,half},{1,0,0},{0,1,0},{0,0,1});
        }
        y+=.52f;
        block({p.x,y+.09f,p.z},{.70f,.09f,.70f},0,.04f);
        block({p.x,y+.50f,p.z},{.56f,.34f,.56f},0,.02f);
        block({p.x,y+.90f,p.z},{.68f,.075f,.68f},0,.04f);
        V foot={p.x,y+.965f,p.z};
        block(foot+V{0,.03f,0},{.46f,.045f,.44f},.1f,.02f);
        sculpt({-.62f,-.02f,-.62f},{.60f,2.74f,.46f},.0255f,foot+V{0,.05f,0},.18f,{.93f,.86f,.73f},robed);
        world.capsule(foot,foot+V{0,1.5f,0},.38f,.30f);
        world.capsule(foot+V{0,1.5f,0},foot+V{0,2.1f,0},.36f,.40f);
        world.capsule(foot+V{0,2.1f,0},foot+V{0,2.7f,0},.24f,.17f);
        world.capsule(foot+V{-.35f,1.9f,0},foot+V{-.30f,1.65f,-.45f},.14f,.14f);
        world.features.push_back({foot+V{0,1.2f,0},.62f,1.2f});
        world.features.push_back({foot+V{0,2.f,0},.55f,.9f});
        for(float a:{.4f,2.2f,3.9f}) perches.push_back({p.x+cosf(a)*1.45f,floorY+.27f,p.z+sinf(a)*1.45f});
    }
    // One stone of an arch: a wedge between two angles and two radii.
    void wedge(V centre,float a0,float a1,float r0,float r1,float depth,float round) {
        const float am=(a0+a1)*.5f, rm=(r0+r1)*.5f, half=rm*fabsf(a1-a0)*.5f;
        const int first=vertices.size();
        block({0,0,0},{(r1-r0)*.5f,half,depth},{1,0,0},{0,1,0},{0,0,1},round,false);
        for(size_t i=first;i<vertices.size();++i) {
            PropVertex& v=vertices[i];
            const float a=am+v.p.y/rm, c=cosf(a), q=sinf(a);
            v.p=centre+V{c,q,0}*(rm+v.p.x)+V{0,0,v.p.z};
            v.n={v.n.x*c-v.n.y*q,v.n.x*q+v.n.y*c,v.n.z};
        }
        const V out={cosf(am),sinf(am),0};
        world.box(centre+out*rm,{(r1-r0)*.5f,half,depth},out,{-out.y,out.x,0},{0,0,1});
    }
    // An arch on two piers. Its stones have crept, but it still holds; what lies
    // about it came off the wall it once carried.
    void arch(V p,float span,float height) {
        const float depth=.52f;
        for(float side:{-1.f,1.f}) {
            for(int k=0;k<4;++k) {
                float h=height/4;
                block({p.x+side*(span+.42f)+rnd(-.02f,.02f),floorY+h*(k+.5f),p.z+rnd(-.02f,.02f)},{.42f,h*.5f-.004f,depth},rnd(-.03f,.03f),.035f);
            }
            block({p.x+side*(span+.42f),floorY+height+.06f,p.z},{.50f,.07f,depth+.07f},0,.03f);
        }
        const int stones=11;
        const V centre={p.x,floorY+height+.13f,p.z};
        for(int k=0;k<stones;++k) {
            const float gap=.006f, a0=pi*k/stones+gap, a1=pi*(k+1)/stones-gap;
            const bool key=k==stones/2;
            // The keystone stands a little proud and has slipped a finger's width.
            wedge(centre+V{0,key?-.035f:0,rnd(-.018f,.018f)},a0,a1,span,span+(key?.80f:rnd(.68f,.73f)),depth*(key?1.07f:rnd(.96f,1.f)),.028f);
        }
        // The last of the wall, still bedded on one shoulder.
        block({p.x-span-.36f,floorY+height+.42f,p.z},{.34f,.21f,depth*.92f},.02f,.05f);
        perches.push_back({p.x-span-.36f,floorY+height+.62f,p.z});
        perches.push_back({p.x+.35f,floorY+height+.13f+span+.69f,p.z});
        // What fell lies where it landed.
        const float fallen[][5]={{.9f,-.9f,.5f,.35f,.30f},{1.7f,-.2f,1.2f,-.25f,.30f},{.3f,.7f,2.1f,.15f,.28f},{2.6f,-1.1f,.2f,.6f,.31f},{1.9f,.9f,2.7f,.2f,.55f}};
        for(auto& s:fallen) {
            V ax=rotateY(unit(V{1,s[3],0}),s[2]), az=rotateY({0,0,1},s[2]), ay=cross(az,ax);
            V c={p.x+s[0],floorY+s[4]*.85f,p.z+s[1]};
            block(c,{.46f,.29f,.40f},ax,ay,az,.045f);
            perches.push_back(c+V{0,.34f,0});
        }
        world.features.push_back({{p.x,floorY+1.25f,p.z},.45f,.35f}); // the grouper's doorway
    }
    void temple(float z) {
        for(int k=0;k<3;++k) block({0,floorY+.15f+.24f*k,z+.4f*k},{7.6f-.45f*k,.13f,2.6f},0,.02f,false);
        float y=floorY+.75f;
        for(int i=0;i<6;++i) {
            V p={-6.1f+i*2.44f,y,z+1.2f};
            turned(p,{{.56f,0},{.56f,.12f},{.44f,.2f}},14);
            shaft(p+V{0,.18f,0},{0,1,0},3.7f,.43f,.36f,40,i==4?.12f:0);
            if(i!=4) turned(p+V{0,3.88f,0},{{.36f,0},{.52f,.16f},{.56f,.18f},{.56f,.30f},{0,.30f}},14);
        }
        y+=4.18f;
        block({-1.25f,y+.32f,z+1.2f},{5.4f,.32f,.5f},0,.02f,false);
        block({-1.25f,y+.70f,z+1.2f},{5.6f,.08f,.7f},0,.02f,false);
        // The pediment, its right-hand end gone.
        V apex={0,y+2.05f,0};
        for(int k=0;k<9;++k) {
            float x0=-6.7f+k*1.05f, x1=x0+1.05f, h0=1.27f*(1-fabsf(x0)/6.9f), h1=1.27f*(1-fabsf(x1)/6.9f);
            float top=(h0+h1)*.5f, tilt=atanf((h1-h0)/1.05f);
            block({(x0+x1)*.5f,y+.78f+top*.5f,z+1.25f},{.52f,std::max(.03f,top*.5f),.34f},0,.01f,false);
            block({(x0+x1)*.5f,y+.80f+top,z+1.12f},{.55f,.08f,.62f},rotate({1,0,0},{0,0,1},tilt),rotate({0,1,0},{0,0,1},tilt),{0,0,1},.02f,false);
        }
        (void)apex;
    }
    void build(float half) {
        // half: how far the view reaches to either side 10 m from the camera
        const V stand={.45f,0,4.1f};
        statue(stand);
        const float gap=3.3f, z0=-3.7f;
        const float left[]={1,1,1,1,1,.62f,1,1,1}, right[]={.12f,.46f,1,1,.30f,1,1,.7f,1};
        for(int i=0;i<9;++i) {
            float z=z0+gap*i;
            int sides=i<5?100:40;
            column({-3.25f,floorY,z},.35f,left[i],sides);
            column({3.45f,floorY,z},.35f,right[i],sides);
        }
        entablature(-3.25f,z0+gap-.4f,z0+gap*4+.4f,1,true);
        entablature(3.45f,z0+gap*2-.4f,z0+gap*3+.4f,-1,false);
        entablature(-3.25f,z0+gap*6-.4f,z0+gap*8+.4f,1,false);
        drum({1.95f,0,-1.55f},.50f,1.35f,.33f,100);
        drum({3.9f,0,-2.2f},-.35f,1.1f,.34f,100);
        drum({-1.75f,0,8.6f},.9f,1.5f,.33f,40);
        drum({5.3f,0,9.2f},-.6f,2.2f,.33f,40);
        arch({6.9f,0,5.6f},1.35f,2.45f);
        temple(30);
        // More of the city to either side, as far as the screen needs.
        const float reach=std::min(30.f,half*2.6f);
        for(float side:{-1.f,1.f}) for(int row=0;row<4;++row) {
            float x=side*(9.8f+6.4f*row)+(side>0 && row==0?1.6f:0);
            if(fabsf(x)>reach) break;
            for(int i=0;i<7;++i) {
                float z=(row?1.5f:3.2f)+i*3.9f+rnd(-.2f,.2f), k=rnd();
                if(k<.16f) {drum({x+rnd(-.8f,.8f),0,z},rnd(0,3),rnd(1.f,2.f),.33f,40); continue;}
                column({x+rnd(-.1f,.1f),floorY+std::max(0.f,ground(x,z)-floorY-.1f),z},.36f,k<.45f?rnd(.15f,.75f):1.f,40);
            }
            if(row%2==0) for(int i=0;i<4;++i) {
                V p={x-side*rnd(1.5f,3.f),0,rnd(-1.f,14.f)};
                if(world.at({p.x,floorY+.3f,p.z})<.5f) continue;
                block({p.x,ground(p.x,p.z)+rnd(.08f,.22f),p.z},{rnd(.4f,.7f),.24f,rnd(.3f,.45f)},rnd(0,3),.05f);
                perches.push_back({p.x,ground(p.x,p.z)+.4f,p.z});
            }
        }
        // The moray's two amphorae lie either side of the steps, others round about.
        for(auto& pot:pots) amphora(pot.foot,unit(pot.axis),pot.size,1.42f);
        amphora({-1.9f,floorY-.05f,-3.7f},unit(V{-.55f,.42f,.50f}),1.f);
        amphora({-2.25f,floorY-.02f,-.5f},unit(V{.2f,.95f,.25f}),.95f);
        amphora({4.7f,floorY+.02f,1.9f},unit(V{.7f,.2f,-.45f}),1.f);
        amphora({5.1f,floorY-.1f,.3f},unit(V{.15f,.97f,-.1f}),.9f);
        amphora({-5.2f,floorY,1.7f},unit(V{-.3f,.25f,-.8f}),1.f);
        // Chips lie where something broke, beside the drums and the short column.
        for(V at:{V{2.9f,0,-3.0f},V{-2.75f,0,-2.5f},V{1.2f,0,-.75f}}) for(int i=0;i<5;++i) {
            const V c=at+ring(rnd(0,tau))*(.12f+.42f*rnd());
            const float k=rnd(.05f,.15f);
            chip({c.x,std::max(floorY,ground(c.x,c.z))+k*.35f,c.z},unit(V{rnd(-1,1),rnd(-.3f,.3f),rnd(-1,1)}),k);
        }
        // What has moved in since.
        V current=unit(V{.5f,0,1});
        for(size_t i=0;i<perches.size();++i) {
            V p=perches[i];
            float k=rnd(), far=p.z>12?.6f:1.f;
            if(k<.30f) fan(p-V{0,.03f,0},rnd(.30f,.62f)*far,unit(cross({0,1,0},current)+V{rnd(-.4f,.4f),0,rnd(-.4f,.4f)}));
            else if(k<.52f) sponge(p,rnd(.14f,.34f));
            else if(k<.72f) lump(p,rnd(.06f,.13f));
            else if(k<.80f) whips(p,rnd(.22f,.4f));
        }
        for(int i=0,n=70+int(half*7);i<n;++i) {
            float x=rnd(-1.5f,1.5f)*half, z=rnd(-4.6f,13.f);
            if(fabsf(x)<2.3f && z<9 && rnd()<.93f) continue;
            if(fabsf(x-.15f)<2.1f && z>-4.8f && z<.4f) continue; // nothing roots in the mosaic
            if(world.at({x,floorY+.35f,z})<.22f) continue;
            tuft({x,0,z},rnd(.28f,.62f),z<3?15:7);
        }
        for(int i=0;i<26;++i) {
            float x=rnd(-1.7f,1.7f)*half, z=rnd(-3.f,20.f), r=rnd(.15f,.5f);
            if(fabsf(x)<4.6f || world.at({x,floorY+.3f,z})<r+.15f) continue;
            block({x,ground(x,z)+r*.15f,z},{r,r*.55f,r*.7f},rnd(0,3),.06f+.1f*r);
        }
    }
    // Sand over everything, and the pavement it has not yet covered.
    void bed(float half) {
        const float wide=std::max(26.f,half*3.4f);
        terrain(ground,-wide,wide,-9,46,120,90);
        for(auto& v:vertices) if(int(v.mat+.5f)==Sand) v.a3=1;
        auto slab=[&](float x0,float x1,float z0,float z1,float y,float mat) {
            for(int i=0;i<=12;++i) for(int j=0;j<=8;++j) {
                cell(i,j,12,8);
                float u=j/8.f,v=i/12.f;
                add({lerpf(x0,x1,u),y,lerpf(z0,z1,v)},{0,1,0},{1,1,1},mat,u,v,0,1);
            }
        };
        slab(-2.55f,2.75f,-9,29,floorY,Paving);
        slab(-1.75f,2.05f,-4.55f,.17f,floorY+.006f,Mosaic);
    }
    // Light reaches a corner less than an open face. The World already knows
    // how far everything is, so ask it a little way out along each normal.
    void occlude() {
        for(auto& v:vertices) {
            int m=int(v.mat+.5f);
            if(m!=Marble && m!=Sand && m!=Paving && m!=Mosaic) continue;
            float open=sat((world.at(v.p+v.n*.22f)+.02f)/.20f)*.5f+sat(world.at(v.p+v.n*.55f)/.50f)*.5f;
            v.a3=.30f+.70f*open;
        }
    }
    // Draw what is near first: the rest is then mostly hidden before it is shaded.
    // Blades of weed show both sides, so they go last, in a batch of their own.
    int blades=0;
    Batch nearFirst(V eye,int first) {
        constexpr int bins=49;
        std::vector<unsigned> out[bins];
        for(size_t i=first;i+2<indices.size();i+=3) {
            auto &A=vertices[indices[i]],&B=vertices[indices[i+1]],&C=vertices[indices[i+2]];
            V c=(A.p+B.p+C.p)*(1.f/3);
            // Turn every face to agree with its normals, so back faces can be culled.
            if(dot(cross(B.p-A.p,C.p-A.p),A.n+B.n+C.n)<0) std::swap(indices[i+1],indices[i+2]);
            int b=int(vertices[indices[i]].mat+.5f)==Leaf?bins-1:std::clamp(int(length(c-eye)*1.1f),0,bins-2);
            out[b].insert(out[b].end(),{indices[i],indices[i+1],indices[i+2]});
        }
        indices.resize(first);
        for(auto& b:out) indices.insert(indices.end(),b.begin(),b.end());
        blades=int(out[bins-1].size());
        return {first,int(indices.size())-first-blades};
    }
};

// The moray is one long body drawn along a path between the two amphorae.
struct Moray {
    static constexpr float length_=1.95f;
    std::vector<V> path;      // points a fixed distance apart
    float spacing=.04f, home[2]={};
    GLuint vao=0,vbo=0; int count=0;
    int place=0;              // the amphora it is in, or heading for
    double leave=16;
    float head=0,rate=0,gape=0;
    bool moving=false,facing=false;
    float hidden=0;
    PropMesh mesh;
    void init() {
        // From deep in one pot, through its neck, over the steps and into the other.
        auto in=[](int k,float along) {return pots[k].foot+unit(pots[k].axis)*(pots[k].size*along);};
        const V way[]={in(0,.15f),in(0,.45f),in(0,.90f),in(0,1.22f),{-1.25f,floorY+.47f,1.86f},
                       {-.85f,floorY+.37f,2.45f},{-.10f,floorY+.355f,2.62f},{.65f,floorY+.355f,2.44f},{1.35f,floorY+.37f,2.60f},{1.92f,floorY+.45f,1.86f},
                       in(1,1.22f),in(1,.90f),in(1,.45f),in(1,.15f)};
        const int n=int(sizeof(way)/sizeof(*way));
        V last=way[1]; path.push_back(last);
        float run=0;
        for(int i=1;i+2<n;++i) for(int k=1;k<=200;++k) {
            float f=k/200.f;
            V a=way[i-1],b=way[i],c=way[i+1],d=way[i+2];
            V p=(b*2+(c-a)*f+(a*2-b*5+c*4-d)*(f*f)+(b*3-a-c*3+d)*(f*f*f))*.5f;
            run+=length(p-last); last=p;
            if(run>=spacing) {path.push_back(p); run=0;}
            // The lip of each amphora, where it looks out from.
            if(k==200 && i==2) home[0]=path.size()*spacing;
            if(k==200 && i==9) home[1]=path.size()*spacing;
        }
        head=home[0]+.42f;
        glGenVertexArrays(1,&vao); glBindVertexArray(vao);
        glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
        PropVertex::layout();
        glBindVertexArray(0);
    }
    float total() const {return (path.size()-1)*spacing;}
    // Distance s along the path in the direction it is travelling.
    V at(float s) const {
        if(facing) s=total()-s;
        s=std::clamp(s/spacing,0.f,path.size()-1.001f);
        int i=int(s);
        return mix(path[i],path[i+1],s-i);
    }
    float lip(int which) const {return facing?total()-home[which]:home[which];}
    void step(double t,float dt) {
        if(!moving && t>leave) {moving=true; place^=1;}
        if(moving) {
            // Out across the steps, in at the far neck, and round inside.
            float in=lip(place)+length_+.25f;
            float want=head<in?.40f+.10f*sinf(t*1.7f):0;
            rate+=(want-rate)*(1-expf(-dt*1.6f));
            head+=rate*dt;
            if(head>=in-.02f) {
                hidden+=dt;
                if(hidden>2.5f) {
                    hidden=0; moving=false; rate=0;
                    facing=!facing;
                    head=lip(place)-.25f;
                    leave=t+48+46*noise(unsigned(t*7)+91);
                }
            }
        } else {
            float want=lip(place)+.42f+.10f*sinf(t*.31f)+.05f*sinf(t*.83f);
            head+=std::clamp(want-head,-.16f*dt,.16f*dt);
        }
        gape=.13f+.11f*sinf(t*1.9f)+.05f*sinf(t*.7f);
    }
    void draw(double t,float ahead) {
        mesh.vertices.clear(); mesh.indices.clear();
        const float s0=head+rate*ahead, ft=loopTime(t);
        const int rows=58,sides=12;
        auto spine=[&](float back) {
            float s=s0-back;
            // What is past the end of the path is coiled up in the pot, out of sight.
            s=std::clamp(s,.06f,total()-.06f);
            V p=at(s), d=unit(at(s+.05f)-at(s-.05f));
            V side=unit(cross(d,{0,1,0}));
            // It swims by throwing its body from side to side, and sways at rest.
            float out=sat((s-lip(place^(moving?1:0)))*2.2f), in=moving?sat((lip(place)-s)*2.5f):1.f;
            float swing=(moving?.075f*sinf(back*7.2f-ft*5.2f)*sat(rate*3):.05f*sinf(ft*.63f+back*2.4f)*sat(1.3f-back*2))*out*in;
            if(!moving) p.y+=.07f*out*sat(.6f-back)*(1+.35f*sinf(ft*.41f));
            return p+side*swing;
        };
        auto frame=[&](float back,V& p,V& f,V& s,V& u) {
            p=spine(back); f=spine(back-.03f)-spine(back+.03f);
            if(length(f)<.02f) {const float q=std::clamp(s0-back,.06f,total()-.06f); f=at(q+.05f)-at(q-.05f);}
            f=unit(f);
            s=unit(cross(f,{0,1,0})); u=cross(s,f);
        };
        V p,f,s,u;
        for(int i=0;i<=rows;++i) {
            float k=i/float(rows), back=.112f+(length_-.112f)*powf(k,1.15f);
            frame(back,p,f,s,u);
            float r=.066f*(1+.22f*sinf(sat((back-.1f)*2.2f)*pi))*powf(1-powf(k,2.6f),.8f)+.004f;
            float fin=1+.55f*sat((back-.30f)*4);
            for(int j=0;j<=sides;++j) {
                mesh.cell(i,j,rows,sides);
                float a=tau*j/sides, c=cosf(a), q=sinf(a);
                V o=u*(c*(c>0?fin:1.12f))+s*(q*.86f*(1-.25f*sat(k*1.4f)));
                // The first of it narrows to the back of the skull and runs inside it.
                const float join=step01(.105f,.30f,back);
                o=mix(u*(c*(c>0?.061f:.048f)/r)+s*(q*.051f/r),o,join);
                mesh.add(p+o*r,u*c+s*(q*1.2f),{1,1,1},Eel,0,back,j/float(sides));
            }
        }
        // Skull and jaw are separate, so the mouth can open and close.
        frame(.135f,p,f,s,u);
        for(int jaw=0;jaw<2;++jaw) {
            V d=rotate(f,s,jaw?-gape*1.5f:gape*.55f), up=cross(s,d);
            const int n=12;
            const float reach=jaw?.172f:.190f;
            V spot=p-f*.030f;
            for(int i=0;i<=n;++i) {
                float k=i/float(n), taper=sqrtf(std::max(0.f,1-powf(k,5)));
                // The cheek holds still; from the corner of the mouth on it opens.
                if(i) spot=spot+unit(mix(f,d,step01(.18f,.52f,k)))*(reach/n);
                V c=spot+up*(jaw?-.026f*(1-.35f*k):.022f*(1-.25f*k));
                float w=(jaw?.050f:.056f)*(1-.50f*k)*taper, h=(jaw?.026f:.044f)*(1-.48f*k)*taper;
                for(int j=0;j<=10;++j) {
                    mesh.cell(i,j,n,10);
                    float a=tau*j/10;
                    V o=up*(cosf(a)*h)+s*(sinf(a)*w);
                    bool inside=jaw?cosf(a)>.55f:cosf(a)<-.55f;
                    mesh.add(c+o,up*(cosf(a)*w)+s*(sinf(a)*h),{1,1,1},Eel,inside?.9f:0.f,-.16f*k,j/10.f);
                }
            }
            if(jaw) continue;
            for(float side:{-1.f,1.f}) {
                V c=p+mix(f,d,.6f)*.092f+up*.044f+s*(side*.027f), axis=unit(s*side+up*.35f+d*.25f);
                V a=unit(cross(axis,d)), b=cross(a,axis);
                for(int i=0;i<=5;++i) for(int j=0;j<=9;++j) {
                    mesh.cell(i,j,5,9);
                    float th=i*.34f, ph=tau*j/9;
                    V o=axis*cosf(th)+(a*cosf(ph)+b*sinf(ph))*sinf(th);
                    mesh.add(c+o*.0135f,o,{1,1,1},EelEye,0,i/5.f);
                }
            }
        }
        // Soft enough to need no index buffer of its own.
        std::vector<PropVertex> flat; flat.reserve(mesh.indices.size());
        for(unsigned i:mesh.indices) flat.push_back(mesh.vertices[i]);
        count=int(flat.size());
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,flat.size()*sizeof(PropVertex),flat.data(),GL_STREAM_DRAW);
    }
    void show() const {
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES,0,count);
    }
};

// Everything that moves, advanced in fixed steps.
struct City {
    World world;
    Camera cam;
    std::vector<Explorer> residents;
    Shoal salema,damsels;
    std::vector<V> trail,roosts;
    Moray moray;
    double simulated=0;
    float along=0,half=5,run=1;
    int doorway=-1;
    double outing=22; bool abroad=false;
    static constexpr float step=1.f/60;

    void layout(float aspect) {
        cam.aspect=aspect; cam.fovy=fitFov(47,aspect); cam.near=.08f; cam.far=75;
        half=cam.halfWidth(10);
        float w=std::clamp(half*1.75f,6.f,24.f);
        world.init({-w,floorY-.5f,-8.6f},{w,-.4f,17},.15f,.9f);
        world.floor(ground);
    }
    void view(double t,Camera& c) const {
        const double f=t;
        V eye={-.55f+1.05f*sinf(f*.023f+.4f)+.25f*sinf(f*.051f),floorY+2.28f+.28f*sinf(f*.019f+1),-9.35f+.45f*sinf(f*.015f)};
        c.look(eye,{.32f+.35f*sinf(f*.017f+2),floorY+2.62f+.12f*sinf(f*.027f),3.f});
    }
    V onTrail(float u) const {
        const int n=trail.size();
        u-=n*floorf(u/n);
        int i=int(u); float f=u-i;
        V a=trail[(i+n-1)%n],b=trail[i%n],c=trail[(i+1)%n],d=trail[(i+2)%n];
        return (b*2+(c-a)*f+(a*2-b*5+c*4-d)*(f*f)+(b*3-a-c*3+d)*(f*f*f))*.5f;
    }
    V polite(const Swimmer& s) const {
        V f{}, d=s.p-cam.pos;
        float l=length(d), r=1.5f+s.size*1.5f;
        if(l<r) f=f+d*((r-l)*1.5f/std::max(l,.05f));
        if(s.p.y>-1.7f) f.y-=(s.p.y+1.7f)*2;
        // Turn back before leaving the picture.
        float z=dot(d,cam.fwd), x=dot(d,cam.right), edge=cam.halfWidth(std::max(z,1.f))*.96f;
        if(fabsf(x)>edge) f=f-cam.right*(std::copysign(std::min(1.f,(fabsf(x)-edge)*.5f)*.35f,x));
        return f;
    }
    void populate() {
        Random rnd(4711);
        // Places in open water worth passing through, near enough to be seen well.
        const float x=std::min(half*.52f,4.2f);
        for(V p:{V{-x*.62f,floorY+2.1f,-3.7f},V{x*.70f,floorY+2.5f,-3.1f},V{0,floorY+3.1f,-1.2f},V{-x,floorY+2.8f,1.2f},V{x*1.25f,floorY+3.f,1.6f},V{.1f,floorY+1.2f,-2.4f},
              V{-x*.44f,floorY+2.5f,-5.7f},V{x*.40f,floorY+1.7f,-5.5f},V{.1f,floorY+3.2f,-4.9f},V{-x*.62f,floorY+1.5f,-4.9f},V{x*.60f,floorY+3.0f,-4.6f}})
            world.features.push_back({p,.50f,.50f});
        for(int i=0;i<int(world.features.size());++i) {
            auto& f=world.features[i];
            if(doorway<0 && fabsf(f.c.x-6.9f)<.01f && fabsf(f.c.z-5.6f)<.01f) doorway=i;
        }
        if(half<=6) {
            // The arch is out of the picture: it sits before the statue instead.
            doorway=int(world.features.size());
            world.features.push_back({{.55f,floorY+.85f,.35f},.30f,.25f});
        }
        const float crowd=std::clamp(half/7.9f,.55f,1.8f);
        auto some=[&](int n) {return std::max(1,int(n*crowd+.5f));};
        auto clear=[&](V lo,V hi,float room) {
            V best{}; float top=-9;
            for(int k=0;k<60;++k) {
                V p=rnd.inBox(lo,hi); float d=world.at(p);
                for(auto& o:residents) d=std::min(d,length(o.s.p-p)-.4f);
                if(d>top) {top=d; best=p;}
                if(d>room) break;
            }
            return best;
        };
        auto resident=[&](int sp,float size,float speed,float turn,float girth,Gait gait) -> Explorer& {
            Explorer e; Swimmer& s=e.s;
            s.species=sp; s.size=size*rnd(.86f,1.14f); s.seed=rnd(); s.phase=rnd(0,tau); s.girth=girth; s.gait=gait;
            e.speed=speed*rnd(.9f,1.1f); s.maxTurn=turn; s.accel=speed*2.2f; s.maxPitch=.5f;
            s.p=clear({-half*.62f,floorY+.9f,-3.6f},{half*.62f,floorY+3.6f,5.f},s.size*.9f);
            s.fwd=ring(rnd(0,tau)); s.v=s.fwd*(speed*.7f);
            residents.push_back(e);
            return residents.back();
        };
        Gait disc; disc.coast=.55f; disc.row=1.2f; disc.idle=.3f; disc.lean=.45f; disc.supple=.75f;
        Gait rower; rower.coast=.25f; rower.row=1.7f; rower.idle=.2f; rower.stride=.9f; rower.supple=1.1f; rower.lean=.3f; rower.fly=2.4f;
        Gait giant; giant.coast=.6f; giant.lean=.4f; giant.idle=.22f; giant.row=.9f; giant.stride=.6f;
        {auto& e=resident(Grouper,1.85f,.36f,.75f,.15f,giant); e.pause=.75f; e.gap=.30f; e.low=.3f; e.high=.9f; e.loop=.6f;
         if(doorway>=0) e.s.p=world.features[doorway].c+V{0,.1f,-1.7f};}
        for(int i=0;i<some(8);++i) {auto& e=resident(Bream,.80f,.34f,1.7f,.13f,disc); e.pause=.4f; e.gap=.75f; e.low=.2f; e.high=1.f; e.graze=.3f;}
        for(int i=0;i<some(4);++i) {auto& e=resident(Gilthead,1.02f,.38f,1.4f,.13f,disc); e.pause=.35f; e.gap=.7f; e.low=.1f; e.high=.8f; e.graze=.35f;}
        for(int i=0;i<some(7);++i) {auto& e=resident(Ornate,.64f,.32f,2.4f,.11f,rower); e.pause=.5f; e.gap=.6f; e.low=.1f; e.high=1.f; e.graze=.5f;}
        for(int i=0;i<some(5);++i) {auto& e=resident(Rainbow,.62f,.34f,2.4f,.09f,rower); e.pause=.4f; e.gap=.6f; e.low=.1f; e.high=.9f; e.graze=.35f;}
        // In and out of the columns, round the statue and back.
        const float f=floorY, n=std::clamp(half/7.f,.55f,1.f);
        for(V p:{V{1.5f*n,f+2.0f,-3.4f},V{-.9f*n,f+2.3f,-3.3f},V{-2.1f,f+2.5f,-2.3f},V{-3.4f,f+2.4f,-1.9f},V{-4.6f,f+2.3f,-.4f},V{-4.2f,f+2.4f,1.1f},V{-3.1f,f+2.6f,1.35f},
                 V{-1.9f,f+2.7f,2.6f},V{-2.1f,f+2.8f,4.3f},V{-3.3f,f+2.7f,4.7f},V{-4.6f,f+2.6f,6.2f},V{-3.3f,f+2.7f,7.9f},V{-1.4f,f+2.9f,7.7f},V{.6f,f+3.0f,7.3f},
                 V{2.2f,f+2.8f,7.7f},V{3.6f,f+2.6f,7.9f},V{4.9f,f+2.4f,6.5f},V{4.5f,f+2.4f,4.9f},V{3.4f,f+2.5f,4.5f},V{2.2f,f+2.6f,2.4f},V{2.0f,f+2.5f,.2f},V{2.3f,f+2.2f,-1.8f}})
            trail.push_back(p);
        run=0;
        for(int i=0;i<int(trail.size())*20;++i) run+=length(onTrail((i+1)/20.f)-onTrail(i/20.f));
        run/=trail.size(); // metres to the point
        auto fill=[&](Shoal& shoal,int sp,int count,float a,float b,float girth,Gait gait,auto where) {
            for(int i=0;i<count;++i) {
                Swimmer s;
                s.species=sp; s.size=rnd(a,b); s.seed=rnd(); s.phase=rnd(0,tau); s.girth=girth; s.gait=gait;
                for(int k=0;k<30;++k) {s.p=where(i); if(world.at(s.p)>s.size*.45f+.03f) break;}
                s.v=V{rnd(-1,1),0,rnd(-1,1)}*shoal.speed*.7f; s.fwd=unit(s.v);
                s.maxTurn=3.f; s.accel=shoal.speed*3.5f;
                shoal.fish.push_back(s);
            }
        };
        Gait ribbon; ribbon.coast=.5f; ribbon.lean=.35f;
        salema.speed=.62f; salema.space=.92f; salema.sight=3.6f; salema.align=.9f; salema.cohere=.28f;
        const int many=some(74);
        fill(salema,Salema,many,.36f,.45f,.10f,ribbon,[&](int i) {
            return onTrail(-lag(i,many))+V{rnd(-.3f,.3f),rnd(-.25f,.25f),rnd(-.3f,.3f)};});
        roosts={{-3.25f,f+5.35f,-.4f},{-2.9f,f+5.1f,2.9f},{3.3f,f+5.4f,3.f},{.45f,f+4.9f,4.0f},{3.2f,f+3.0f,-.4f}};
        if(half<6) roosts={{-1.1f,f+4.6f,1.f},{.45f,f+5.0f,4.0f},{1.5f,f+4.1f,1.6f}};
        if(half>11) {roosts.push_back({-9.6f,f+4.6f,4.f}); roosts.push_back({10.6f,f+4.4f,4.5f});}
        damsels.speed=.17f; damsels.space=1.7f; damsels.sight=5; damsels.align=.35f; damsels.cohere=.10f; damsels.part=2.f;
        Gait hover; hover.coast=.4f; hover.row=1.5f; hover.idle=.8f; hover.fly=1.5f;
        fill(damsels,Damsel,some(64),.17f,.24f,.13f,hover,[&](int i) {
            V d=rnd.onSphere()*rnd(.2f,1); return roosts[i%roosts.size()]+V{d.x*1.1f,d.y*.6f,d.z*.9f};});
    }
    // How far behind the leader a salema swims, in points of the trail.
    float lag(int i,int count) const {return 6.4f*i/count/std::max(run,.1f);}
    void advance() {
        const double t=simulated;
        const double ft=t;
        view(t,cam);
        const float calm=night_>.5f?.78f:1.f;
        // The grouper sits in its doorway and now and then makes its rounds.
        if(t>outing) {
            abroad=!abroad;
            outing=t+(abroad?36:18+20*noise(unsigned(t)));
            residents[0].at=-1;
        }
        for(size_t i=0;i<residents.size();++i) {
            Explorer& e=residents[i];
            Swimmer& s=e.s;
            const bool lord=i==0;
            V want=e.wish(world,t,[&](const World::Feature& f) {
                int k=int(&f-world.features.data());
                if(lord && !abroad && doorway>=0) return k==doorway?1.f:0.f;
                if(!lord && k==doorway) return .05f;
                V d=f.c-cam.pos;
                float z=dot(d,cam.fwd), x=fabsf(dot(d,cam.right));
                if(z<3.f || z>(lord?16.f:15.f)) return 0.f;
                float in=1-sat((x-cam.halfWidth(z)*.78f)/1.2f);
                V to=f.c-s.p; float far=length(to)-f.r;
                float open=far>.5f && world.clear(s.p,unit(to),s.size*s.girth+.05f,far)<far*.9f?.25f:1.f;
                // Come close: that is where the colours show.
                return in*open*(z<7.5f?2.f-z*.07f:.9f-z*.045f)*(f.c.y>floorY+3.6f?.4f:1.f);
            })*calm;
            want=want+polite(s);
            for(auto& o:residents) if(&o!=&e) want=want+giveWay(s,o.s,&o==&residents[0]?.62f:.72f);
            want=world.guide(s,want,step);
            s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
        }
        const Swimmer& big=residents[0].s;
        auto wary=[&](Swimmer& s,V& go) {
            V d=s.p-(big.p+big.fwd*(big.size*.12f)); float l=length(d), m=big.size*.62f+.75f;
            if(l>=m) return;
            V aside=d-big.fwd*(dot(d,big.fwd)*.7f);
            go=go+unit(aside)*((1-l/m)*(1.3f+length(big.v)));
            if(l<m*.62f) s.startle(.7f);
        };
        along=fmodf(along+step*.54f*calm/std::max(run,.1f),float(trail.size()));
        const int many=salema.fish.size();
        salema.step(world,step,[&](Swimmer& s,size_t i) {
            float w=float(i)*2.39996f;
            V to=onTrail(along-lag(int(i),many))+V{.17f*cosf(w),.20f*sinf(w*1.3f)+.05f*sinf(ft*.6f+i*.35f),.17f*sinf(w)}-s.p;
            float d=length(to);
            V go=to*(salema.speed*std::min(1.7f,std::max(0.f,d-.12f)*1.7f)/std::max(d,.05f));
            wary(s,go);
            for(size_t k=1;k<residents.size();++k) if(residents[k].s.size>.55f) go=go+giveWay(s,residents[k].s,.5f);
            return go+polite(s);
        });
        damsels.step(world,step,[&](Swimmer& s,size_t i) {
            V rel=roosts[i%roosts.size()]+V{.25f*sinf(ft*.13f+i),0,.2f*cosf(ft*.11f+i*.7f)}-s.p;
            V go=mul(rel,{.13f,.26f,.13f});
            go=go+V{sinf(ft*.5f+s.seed*40),.5f*sinf(ft*.37f+s.seed*23),cosf(ft*.43f+s.seed*31)}*.055f;
            wary(s,go);
            return go+polite(s);
        });
        moray.step(t,step);
        simulated+=step;
    }
    float night_=0;
};

class Scene {
    City city;
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Water water;
    Shader stone,cast;
    GLuint vao=0;
    Batch masonry{},weed{},bed{};
    std::vector<const Swimmer*> order;
    float night=0,target=0;
    double previous=0;
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(1536);
        water.sunAir=unit({-.70f,.60f,-.34f});
        water.init(palette,"#define SHAFT_STEPS 6");
        kit.init(species(),water.env.c_str(),paint);
        stone.build(water.env.c_str(),"",cityVS,cityFS,"ruins");
        cast.build(water.env.c_str(),"#define SHADOW_PASS",cityVS,cityFS,"ruins shadow");
        Shader pattern;
        pattern.build("","",fullscreenVS,mosaicFS,"mosaic");
        bakeTexture(10,1024,pattern,pipe.quadVAO);
        glDeleteProgram(pattern.id);
        city.layout(float(w)/h);
        {
            Builder b(city.world);
            b.build(city.half);
            int solid=b.indices.size();
            b.bed(city.half);
            b.occlude();
            Batch sand={solid,int(b.indices.size())-solid};
            std::vector<unsigned> tail(b.indices.begin()+solid,b.indices.end());
            b.indices.resize(solid);
            Camera c=city.cam; city.view(0,c);
            masonry=b.nearFirst(c.pos,0);
            weed={masonry.start+masonry.count,b.blades};
            b.indices.insert(b.indices.end(),tail.begin(),tail.end());
            bed=sand;
            vao=b.upload();
#ifdef REEF_TEST
            fprintf(stderr,"Sunken City: %zu vertices, %zu triangles, %zu features\n",b.vertices.size(),b.indices.size()/3,city.world.features.size());
#endif
        }
        city.moray.init();
        city.view(0,city.cam);
        city.populate();
        while(city.simulated<9) city.advance(); // let the ribbon form
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
#ifdef __GLIBC__
        malloc_trim(0);
#endif
#ifdef REEF_TEST
        routes("Sunken City",city.world,city.cam,City::step,[&]{city.advance();},[&](double){city.view(city.simulated,city.cam);},[&](auto f) {
            for(auto& r:city.residents) f(r.s);
            for(auto* shoal:{&city.salema,&city.damsels}) for(auto& s:shoal->fish) f(s);
        });
#endif
    }
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void setScale(float s) {pipe.setScale(s);}
    void render(double t) {
        GPU_FRAME();
        t+=9; // the time already lived through
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        city.night_=night;
#ifdef REEF_TEST
        const double most=1e9; // captures ask for any moment
#else
        const double most=30;
#endif
        if(t-city.simulated>most) city.simulated=t-most;
        while(city.simulated+City::step<=t) city.advance();
        const float ahead=float(t-city.simulated);
        Camera& cam=city.cam;
        city.view(t,cam);
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e), n=city.residents.size();
            if(k==-1) {V p=city.moray.at(city.moray.head); cam.look(p+V{.5f,.35f,-1.25f},p);}
            else if(k==-2) cam.look({.0f,floorY+3.1f,1.0f},{.45f,floorY+3.0f,4.1f});
            else {
                const Swimmer& s=k<n?city.residents[k].s:k==n?city.salema.fish[10]:city.damsels.fish[3];
                V side=unit(cross(s.fwd,{0,1,0}));
                cam.look(s.p-side*(s.size*1.6f)+V{0,s.size*.15f,0},s.p);
            }
        }
#endif
        V sun=water.sunWater();
        float span=std::clamp(city.half*1.55f,9.f,19.f);
        shadow.aim(sun,{0,floorY+1.5f,4.5f},span,12.5f,20);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        for(int i=0;i<6;++i) {
            const Swimmer& s=i<4?city.residents[i].s:city.salema.fish[(i-4)*30%city.salema.fish.size()];
            frame.user(1+i,s.p-s.fwd*(s.size*.4f),.25f+s.size*.8f);
        }
        water.drift(frame,t,.8f);
        frame.upload();
        kit.begin(cam,pipe.H);
        // Nearest first, so that fish behind others cost next to nothing.
        order.clear();
        for(auto& r:city.residents) order.push_back(&r.s);
        for(auto* shoal:{&city.salema,&city.damsels}) for(auto& s:shoal->fish) order.push_back(&s);
        std::sort(order.begin(),order.end(),[&](auto* a,auto* b) {return dot(a->p-b->p,cam.fwd)<0;});
        for(auto* s:order) kit.add(s->species,s->instance(ahead));
        kit.upload();
        city.moray.draw(t,ahead);

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            cast.use();
            glBindVertexArray(vao);
            masonry.draw(); weed.draw();
        }
        shadow.beginDynamic();
        kit.draw(true);
        cast.use();
        city.moray.show();
        GPU_MARK("shadow");
        pipe.beginScene();
        kit.draw(false);
        GPU_MARK("fish");
        stone.use();
        city.moray.show();
        glBindVertexArray(vao);
        glEnable(GL_CULL_FACE);
        masonry.draw();
        glDisable(GL_CULL_FACE);
        weed.draw();
        GPU_MARK("masonry");
        bed.draw();
        GPU_MARK("bed");
        water.drawBackground(pipe);
        GPU_MARK("background");
        water.drawParticles(pipe,2600,night>0?260:0);
        GPU_MARK("particles");
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.0f,5.2f,night);
        g.bloom=lerpf(.06f,.10f,night);
        g.vignette=.28f;
        g.saturation=lerpf(1.10f,.86f,night);
        g.tint={1.05f,1.f,.95f};
        g.contrast=1.06f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace ruins
using ruins::Scene;
