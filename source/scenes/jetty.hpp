#pragma once
// Under an old timber jetty in southern Australia. Sun falls between the deck
// boards and hangs in the water as rows of thin bright sheets. The piles are
// crusted with sponges, sea squirts and anemones; two leafy seadragons court
// among them, scad stream round the piles and salmon come through to scatter
// them. At night a lamp on the deck draws the small fish into its light.
#include "coral.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#endif

namespace jetty {

constexpr float bedY=-4.8f, bay=3.2f, firstRow=-2.55f, rowX=2.38f;

constexpr auto palette=R"glsl(
const vec3 SIGMA=vec3(.150,.054,.050);
const vec3 HORIZON=vec3(.030,.270,.330), ABOVE=vec3(.14,.52,.56), BELOW=vec3(.020,.150,.190);
const vec3 GLOW_WIDE=vec3(.10,.15,.13), GLOW_NARROW=vec3(.30,.32,.25);
const vec3 AMB_UP=vec3(.62,.82,.84), AMB_SIDE=vec3(.42,.54,.55), AMB_DOWN=vec3(.27,.30,.25);
const vec3 SUN_RGB=vec3(5.6,4.9,3.7), WINDOW_RGB=vec3(.8,.95,.95);
const vec3 NIGHT_TINT=vec3(.42,.72,1.25);
const float NIGHT_LEVEL=.085, DEPTH_DIM=.045;
const float CAUSTIC_SCALE=.31, CAUSTIC_GAIN=1.5;
const vec3 SNOW_BOX=vec3(15.,6.,15.), SNOW_DRIFT=vec3(.03,-.008,.045), SNOW_TINT=vec3(1.,.98,.86);
const float SNOW_SIZE=.0032;
const vec3 LAMP=vec3(3.05,1.75,2.6), LAMP_RGB=vec3(3.1,1.55,.50);
)glsl";

// The deck itself, for everything that light reaches: boards along the jetty
// with open joints between them, on a heavy bearer at each row of piles. The
// joints are averaged exactly over any width, so far ones blur, never flicker.
constexpr auto deckGLSL=R"glsl(
const float DECK=1.05, HALF=2.72, PITCH=.29, GAP=.052, THICK=.058, BAY=3.2, ROW0=-2.55;
const float SHARE=GAP/PITCH;
// The integral of the joints, less their average.
float joints(float k) {
    float f=fract(k);
    return min(f,SHARE)-SHARE*f;
}
float boards(float x,float w) {
    float k=x/PITCH+50.5, h=.5*w/PITCH;
    float open=clamp(SHARE+(joints(k+h)-joints(k-h))/(2.*h),0.,1.);
    return mix(open,1.,smoothstep(-.5*w-.01,.5*w+.01,abs(x)-HALF));
}
// What a slanting ray finds in the joints: x is how much of it goes clean
// through, y how much ends on the side of a board. lean is how far the ray
// moves across the boards on its way through them.
vec2 joint(float x,float lean,float w) {
    float k=x/PITCH+50.5, h=.5*w/PITCH, narrow=max(0.,GAP-abs(lean))/PITCH;
    float all=clamp(SHARE+(joints(k+h)-joints(k-h))/(2.*h),0.,1.);
    // Both faces must be open: the joint seen through is narrower, and to one side.
    float m=k-max(0.,-lean)/PITCH, a=fract(m+h), b=fract(m-h);
    float clean=clamp(narrow+(min(a,narrow)-narrow*a-min(b,narrow)+narrow*b)/(2.*h),0.,1.);
    clean=min(clean,all);
    return mix(vec2(clean,all-clean),vec2(1.,0.),smoothstep(-.5*w-.01,.5*w+.01,abs(x)-HALF));
}
float bearers(float x,float z,float w) {
    float d=abs(fract((z-ROW0)/BAY+.5)-.5)*BAY;
    return max(smoothstep(.17-.5*w,.17+.5*w,d),step(HALF+.1,abs(x)));
}
// Where sunlight reaching p came through the deck.
vec2 deckAt(vec3 p) {
    return p.xz+sunDir.xz/sunDir.y*(SURFACE-p.y)+user[0].xz/user[0].y*DECK;
}
float deckLight(vec3 p) {
    vec2 q=deckAt(p);
    float depth=max(0.,SURFACE-p.y);
    if(abs(q.x)>HALF+.6) return 1.;
    // The moving surface bends each sheet a little.
    q+=(textureLod(causticTex,q*.17+drift.xy,2.).xy-.5)*.042*depth;
    float w=.022+.010*depth;
    return boards(q.x,w)*bearers(q.x,q.y,w)*2.2;
}
// Skylight is weaker under the boards.
float deckShade(vec3 p) {return mix(.56,1.,smoothstep(HALF-1.2,HALF+2.2,abs(p.x)));}
vec3 lampLight(vec3 p,vec3 n) {
    if(NIGHT<.01) return vec3(0.);
    vec3 d=LAMP-p;
    float r=length(d);
    d/=r;
    float cone=smoothstep(.70,.93,d.y);
    return LAMP_RGB*cone*(.30+.70*max(dot(n,d),0.))*(9./(3.+r*r))*exp(-.05*r)*NIGHT;
}
)glsl";

// Looking up: the surface, and through it the underside of the deck.
constexpr auto surfaceFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 d=viewRay(uv*2.-1.);
    if(d.y<.004) {pixel=vec4(waterTint(d,camPos.y),1.); return;}
    float t=(SURFACE-camPos.y)/d.y;
    vec3 T=exp(-SIGMA*t), haze=waterTint(d,camPos.y)*(1.-T);
    vec3 c=vec3(0.);
    if(T.g>.012) {
        vec3 hit=camPos.xyz+d*t;
        vec2 q=hit.xz*.24;
        vec3 a=texture(causticTex,q+drift.xy*.7).xyz, b=texture(causticTex,q.yx*2.3+drift.zw*.9+.31).xyz;
        vec2 slope=(a.xy-.5)*.55+(b.yx-.5)*.42;
        // Far off, many ripples share a pixel and their bends cancel out.
        slope/=1.+.006*t*t;
        // The ray carries on, bent by the ripples, to the boards.
        vec2 bent=d.xz/(d.y+.02)+slope*(.16+.50*d.y), u=hit.xz+bent*DECK;
        float foot=(t+2.)*2.*TANFOV/clipInfo.w*1.2+.012;
        vec2 through=joint(u.x,bent.x*THICK,foot);
        float n=texture(noiseTex,vec3(u.x*3.1,u.y*.21,floor(u.x/PITCH+.5)*.137)).r;
        float shimmer=a.z*b.z;
        vec3 wood=vec3(.135,.110,.082)*(.45+1.2*n)*(1.+2.6*shimmer);
        wood*=.45+.55*bearers(0.,u.y,.02+foot);
        vec3 sky=vec3(2.05,2.75,2.90)+vec3(1.5,1.35,1.)*shimmer*2.;
        // Clear of the deck the ripples show bright sky and dark water by turns.
        float beyond=smoothstep(HALF-.02,HALF+.05,abs(u.x));
        vec3 far=mix(waterTint(vec3(d.x,-d.y,d.z),SURFACE)*1.25,sky*.62,smoothstep(.42,.86,a.z*.62+b.z*.55)*smoothstep(.02,.35,d.y)+.10);
        vec3 edge=vec3(.62,.50,.35)*(.5+.9*n)*(1.+1.5*shimmer);
        c=mix(mix(wood,edge,through.y)*(1.-through.x)+sky*through.x,far,beyond)*nightTint()*mix(1.,1.5,NIGHT);
        vec2 l=hit.xz-LAMP.xz+slope*.8;
        c+=LAMP_RGB*NIGHT*(3.2*exp(-9.*dot(l,l))+.35*exp(-.7*dot(l,l))*(.4+1.6*shimmer));
    }
    pixel=vec4(c*T+haze,1.);
}
)glsl";

// The sheets of light, integrated along each ray. A step's share of the open
// joints is known exactly, so a few steps are enough and nothing is grainy.
constexpr auto sheetsFS=R"glsl(
uniform sampler2DMS depthTex;
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 d=viewRay(uv*2.-1.);
    float z=texelFetch(depthTex,ivec2(uv*textureSize(depthTex)),0).r;
    float n=clipInfo.x, f=clipInfo.y;
    float lin=2.*n*f/(f+n-(z*2.-1.)*(f-n));
    float dist=z>=1.?f:lin/max(dot(d,camFwd.xyz),.05);
    if(d.y>0.) dist=min(dist,(SURFACE-camPos.y)/d.y);
    dist=min(dist,17.);
    const int N=6;
    float j=cell(gl_FragCoord.xy), slope=sunDir.x/sunDir.y;
    vec3 acc=vec3(0.), warm=vec3(0.);
    float t0=0.;
    for(int i=0;i<N;++i) {
        float k=float(i+1)/float(N), t1=dist*k*(.45+.55*k), dt=t1-t0;
        vec3 p=camPos.xyz+d*mix(t0,t1,j), mid=camPos.xyz+d*(.5*(t0+t1));
        vec2 q=deckAt(mid);
        float depth=max(0.,SURFACE-mid.y);
        vec3 wave=textureLod(causticTex,q*.17+drift.xy,2.).xyz;
        q+=(wave.xy-.5)*.042*depth;
        float w=abs((d.x-d.y*slope)*dt)+.03+.010*depth+.0045*t1;
        float open=boards(q.x,w);
        open=max(0.,SHARE*.6+(open-SHARE)*1.7)*1.25*bearers(q.x,q.y,.4+abs(d.z)*dt);
        open*=mix(2.1,.17,smoothstep(HALF-.1,HALF+.6,abs(q.x)))*(.45+1.1*wave.z);
        vec3 s=(lightMat*vec4(p,1.)).xyz*.5+.5;
        float vis=(s.x>0. && s.x<1. && s.y>0. && s.y<1. && s.z<1.)?texture(shadowTex,s-vec3(0,0,.002)):1.;
        vec3 fade=exp(-SIGMA*(depth/sunDir.y+t1));
        acc+=vis*open*fade*dt;
        if(NIGHT>.01) warm+=lampLight(p,vec3(0.,1.,0.))*exp(-SIGMA*t1)*dt;
        t0=t1;
    }
    pixel=vec4(acc*lightColor()*vec3(.0112,.0146,.0136)+warm*.020,dist);
}
)glsl";

enum Material { Wood=5, Metal=6, Crust=7, Rope=8, Leaf=9, Dragon=10, Lobe=11, DragonEye=12, Fin=13 };

constexpr auto pierVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam; // sway, along, across, seed or shade
uniform vec4 pose[2];              // a seadragon: place and size; yaw, pitch, phase, curl
out vec3 p,n,tint;
out vec4 param;
flat out int mat;
void main() {
    p=aPos; n=aNormal; tint=aColor.rgb; param=aParam;
    mat=int(aColor.w+.5);
    float t=TIME;
    if(mat>=10) {
        // The tail curls, the lobes trail in the surge, the fins shiver.
        float ph=pose[1].z, back=max(0.,-.16-p.x);
        p.y+=back*back*(1.1*pose[1].w+.5*sin(t*.7+ph));
        p.z+=back*back*1.3*sin(t*.53+ph*1.7);
        if(mat==11) {
            float w=aParam.x;
            p+=w*vec3(.20*sin(t*1.1+ph+aParam.w*6.+p.y*5.),.13*sin(t*1.43+aParam.w*9.),.34*sin(t*.9+ph+aParam.w*11.+p.x*4.));
        } else if(mat==13) p.z+=aParam.x*.35*sin(t*27.+aParam.y*19.);
        float cp=cos(pose[1].y), sp=sin(pose[1].y), cy=cos(pose[1].x), sy=sin(pose[1].x);
        p.xy=vec2(p.x*cp-p.y*sp,p.x*sp+p.y*cp); n.xy=vec2(n.x*cp-n.y*sp,n.x*sp+n.y*cp);
        p.xz=vec2(p.x*cy-p.z*sy,p.x*sy+p.z*cy); n.xz=vec2(n.x*cy-n.z*sy,n.x*sy+n.z*cy);
        p=pose[0].xyz+p*pose[0].w;
    } else if((mat==4 || mat==9) && aParam.x>0.) {
        float w=aParam.x*aParam.x;
        p.xz+=vec2(sin(t*.9+p.x*.5+p.z*.3)+.35*sin(t*2.1+p.z*3.+aParam.w*6.),.6*sin(t*.67+p.z*.6+aParam.w*4.))*w;
    }
    // What stands above the surface is seen through the ripples.
    if(p.y>SURFACE) p.x+=sin(p.y*19.+t*2.3+p.z*2.)*.035*min(1.,(p.y-SURFACE)*6.);
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto pierFS=R"glsl(
in vec3 p,n,tint;
in vec4 param;
flat in int mat;
#ifdef SHADOW_PASS
void main() {}
#else
out vec4 pixel;
void main() {
    vec3 v=camPos.xyz-p, N=normalize(n), albedo=tint;
    float away=length(v), gloss=.05, shine=24., trans=0., shade=1.;
    v/=away;
    if(mat==5) {
        shade=param.w;
        // Sawn and weathered timber: long grain, checks, and a hide of growth
        // that thickens from the tide line down.
        // The noise is read askew, or its lattice would line up with the pile.
        vec3 q=vec3(dot(p,vec3(.60,.64,.48)),dot(p,vec3(-.72,.69,-.02)),dot(p,vec3(-.35,-.33,.88)));
        vec4 big=texture(noiseTex,q*.52+tint.b);
        float deep=smoothstep(-.15,-1.5,p.y), cover=0.;
        if(deep>.01) {
            vec4 mid=texture(noiseTex,q*1.31+tint.g);
            // Bare wood shows between the patches, and the patches fray.
            vec4 fine=texture(noiseTex,q*3.3+.12*mid.rgb);
            float rag=.34*(fine.b-.5)+.22*(fine.r-.5);
            cover=smoothstep(.43,.66,mid.b*.50+big.r*.36+.10*deep+rag)*deep;
            float bow=param.z*4.+.10*big.r;
            vec4 grain=texture(noiseTex,vec3(bow,param.y*.043,tint.r*7.));
            vec4 fibre=texture(noiseTex,vec3(bow*3.1,param.y*.11,tint.g*5.));
            float split=smoothstep(.64,.74,fibre.r)*smoothstep(.40,.60,grain.g);
            albedo=mix(vec3(.135,.098,.066),vec3(.40,.315,.215),.62*grain.r+.38*fibre.g)*(1.-.75*split);
            N=normalize(N+(fibre.rgb-.5)*.35);
            // Brown turf and silt first; pink crust over it; sponge here and there.
            vec3 hide=mix(vec3(.150,.125,.050),vec3(.370,.275,.130),fine.g*.6+mid.g*.4);
            float pink=mid.r*.62+big.g*.38+rag*.8, sponge=big.b*.45+mid.g*.55+rag*.7;
            hide=mix(hide,mix(vec3(.36,.135,.145),vec3(.60,.310,.290),fine.r),smoothstep(.50,.62,pink)*.85);
            float s=smoothstep(.61,.69,sponge);
            hide=mix(hide*(1.-.3*smoothstep(.55,.61,sponge)*(1.-s)),mix(vec3(.80,.27,.045),vec3(.74,.45,.10),smoothstep(.42,.60,big.r)),s);
            hide*=.52+.55*fine.b+.35*fine.g;
            // The deepest splits still show as furrows.
            hide*=1.-.35*split;
            cover*=.94;
            albedo=mix(albedo,hide,cover);
            N=normalize(N+(fine.rgb-.5)*.7*cover);
        } else {
            float bow=param.z*4.+.10*big.r;
            vec4 grain=texture(noiseTex,vec3(bow,param.y*.043,tint.r*7.));
            vec4 fibre=texture(noiseTex,vec3(bow*3.1,param.y*.11,tint.g*5.));
            float split=smoothstep(.64,.74,fibre.r)*smoothstep(.40,.60,grain.g);
            albedo=mix(vec3(.135,.098,.066),vec3(.40,.315,.215),.62*grain.r+.38*fibre.g)*(1.-.75*split);
            N=normalize(N+(fibre.rgb-.5)*.35);
        }
        // Mussels crowd the band that the tide uncovers.
        float tide=smoothstep(-.95,-.70,p.y+.35*(big.r-.5))*smoothstep(.10,-.05,p.y);
        if(tide>.01) {
            vec3 m=cells(vec2(param.z*21.,p.y*15.));
            vec3 shell=mix(vec3(.020,.028,.055),vec3(.13,.15,.20),m.y)*smoothstep(.0,.22,m.z-m.x)*(1.3-.7*m.x);
            albedo=mix(albedo,shell,tide*.92);
            gloss=mix(gloss,.22,tide);
        }
    } else if(mat==0) {
        float w=texture(noiseTex,p*.23).r, fine=texture(noiseTex,p*5.1).b;
        float wave=dot(p.xz,vec2(.34,.94))*13.+w*8., calm=smoothstep(17.,4.,away);
        float ripple=sin(wave+.6*sin(wave));
        N=normalize(N+(vec3(.34,0.,.94)*cos(wave)*.17+(vec3(fine,.5,w)-.5)*.12)*calm);
        albedo=vec3(.78,.69,.52)*(.74+.34*w)*(.92+.08*ripple)*(.80+.38*fine);
        shade=param.w;
    } else if(mat==6) {
        vec4 g=texture(noiseTex,p*3.3);
        albedo=mix(vec3(.17,.085,.045),vec3(.36,.19,.09),g.r)*(.6+.8*g.g);
        albedo=mix(albedo,tint,smoothstep(.55,.66,g.b)*.6);
        N=normalize(N+(g.rgb-.5)*.55);
    } else if(mat==7) {
        // Sponges and sea squirts, pored and softly lit from within.
        vec4 g=texture(noiseTex,p*7.1+param.w);
        albedo*=(.50+.85*g.b)*mix(.45,1.1,smoothstep(0.,.45,param.y));
        N=normalize(N+(g.rgb-.5)*.45);
        trans=.22; shade=.55+.45*param.y;
    } else if(mat==8) {
        albedo*=.70+.35*sin(param.y*260.+param.z*12.6);
    } else if(mat==9) {
        albedo*=.55+.60*param.y+.13*sin(param.z*29.);
        trans=.6; gloss=.09;
    } else if(mat==10) {
        // Leafy seadragon: gold over olive, pale bars edged with violet, and
        // the rings of its armour standing proud.
        float s=param.y, side=param.z;
        float bars=abs(fract(s*13.)-.5);
        vec4 g=texture(noiseTex,vec3(s*5.,side*1.3,.3));
        albedo=mix(vec3(.80,.47,.07),vec3(.40,.34,.055),smoothstep(.35,.62,g.r+.18*N.y));
        float pale=smoothstep(.17,.11,bars)*step(.30,s);
        albedo=mix(albedo,vec3(.30,.16,.55),smoothstep(.23,.17,bars)*step(.30,s)*.8);
        albedo=mix(albedo,vec3(1.05,.92,.58),pale);
        albedo=mix(albedo,vec3(.86,.62,.20)*(.8+.4*g.g),smoothstep(.27,.20,s));
        albedo*=.80+.28*sin(s*210.);
        gloss=.10; trans=.12;
    } else if(mat==11) {
        float vein=abs(param.z-.5);
        albedo=mix(vec3(.46,.50,.075),vec3(.78,.60,.12),smoothstep(.2,1.,param.y));
        albedo=mix(albedo,vec3(.25,.20,.05),smoothstep(.09,.03,vein)*.6+smoothstep(.40,.50,vein)*.7);
        albedo*=.85+.3*sin(param.w*40.);
        trans=.7;
    } else if(mat==12) {
        albedo=mix(vec3(.004),vec3(.95,.72,.25),smoothstep(.34,.42,param.y)*smoothstep(.74,.66,param.y));
        gloss=.6; shine=140.;
    } else if(mat==13) {
        albedo=vec3(.95,.86,.55)*(.55+.55*step(.5,fract(param.y*11.)));
        trans=.7;
    } else {
        vec4 g=texture(noiseTex,p*4.3);
        albedo*=.55+.8*g.b;
        N=normalize(N+(g.rgb-.5)*.5);
        trans=mat==4?.5:0.;
    }
    if(trans>0. && dot(N,v)<0.) N=-N;
    float ndl=dot(N,sunDir.xyz);
    vec3 sun=vec3(0.);
    if(ndl>0. || trans>0.) {
        float bias=.0008+.0015*(1.-abs(ndl));
        vec3 l=(lightMat*vec4(p,1.)).xyz*.5+.5;
        bool inside=l.x>0. && l.y>0. && l.x<1. && l.y<1. && l.z<1.;
        sun=sunLight(p)*(away<5.?shadowAt(p,bias):inside?texture(shadowTex,l-vec3(0.,0.,bias)):1.);
    }
    vec3 c=albedo*(ambientLight(N,p)*shade+sun*(max(ndl,0.)+trans*max(-ndl,0.))+lampLight(p,N));
    c+=sun*gloss*pow(max(dot(N,normalize(v+sunDir.xyz)),0.),shine)*step(0.,ndl);
    if(mat>=10) c+=albedo*vec3(.34,.32,.26)*level();
    if(p.y>SURFACE) c*=.55;
    pixel=vec4(fog(c,p),1.);
}
#endif
)glsl";

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x, v=d.y;
    float m=texture(noiseTex,vec3(lp.xy*7.,seed*5.)).r;
    k.rough=.33;
    if(species==0) {
        // Yellowtail scad: bright silver, a teal back and a raised lateral line.
        k.albedo=mix(vec3(.95,.97,.92),vec3(.09,.30,.33),smoothstep(.12,.72,v))*(.92+.16*m);
        float line=v-.12+.34*smoothstep(.34,.52,s);
        k.albedo=mix(k.albedo,vec3(.95,.72,.12),smoothstep(.13,.04,abs(line))*.65);
        k.albedo=mix(k.albedo,vec3(.02),smoothstep(.026,.014,length(vec2(s-.215,lp.y-.030))));
        k.albedo=mix(k.albedo,vec3(1.,.68,.03),smoothstep(.70,.76,s));
        k.silver=.60; k.irid=.22; k.scale=.012; k.rough=.24;
    } else if(species==1) {
        // Old wife: silver, with dark zebra bars in broad and narrow pairs.
        k.albedo=mix(vec3(1.02,1.,.90),vec3(.78,.76,.60),smoothstep(.1,1.,v))*(.94+.12*m);
        float q=s+.030*v*v-.012*v, bar=0.;
        bar=max(bar,smoothstep(.022,.013,abs(q-.105)));
        bar=max(bar,smoothstep(.030,.020,abs(q-.215)));
        bar=max(bar,smoothstep(.018,.009,abs(q-.292)));
        bar=max(bar,smoothstep(.034,.024,abs(q-.372)));
        bar=max(bar,smoothstep(.018,.009,abs(q-.452)));
        bar=max(bar,smoothstep(.032,.022,abs(q-.535)));
        bar=max(bar,smoothstep(.018,.010,abs(q-.612)));
        bar=max(bar,smoothstep(.026,.016,abs(q-.695)));
        k.albedo=mix(k.albedo,vec3(.030,.024,.026),bar);
        k.silver=.34*(1.-bar); k.irid=.16; k.scale=.012; k.rough=.28;
        k.albedo*=1.-.6*mouthLine(lp,d,.045,-.032,-.044,.005);
    } else if(species==2) {
        // Southern blue devil: midnight blue, sown with brilliant blue spots.
        vec3 c=cells(lp.xy*27.);
        float spot=smoothstep(.36,.22,c.x)*step(.10,s);
        k.albedo=mix(vec3(.018,.030,.110),vec3(.030,.060,.210),m);
        k.albedo=mix(k.albedo,vec3(.10,.50,1.25),spot);
        k.emit=vec3(.02,.13,.42)*spot*.55*mix(1.,.16,NIGHT);
        k.silver=.05; k.irid=.2; k.rough=.4;
        k.albedo*=1.-.6*mouthLine(lp,d,.085,-.004,-.026,.006);
    } else if(species==3) {
        // Horseshoe leatherjacket: ochre, blue-scribbled face, a dark horseshoe.
        k.albedo=mix(vec3(.93,.78,.40),vec3(.52,.40,.13),smoothstep(-.6,.7,v+.5*(m-.5)));
        float face=smoothstep(.30,.24,s);
        float scribble=smoothstep(.17,.07,abs(fract(s*17.+v*2.6+1.1*m)-.5));
        k.albedo=mix(k.albedo,vec3(.07,.34,1.02),scribble*face*.9);
        vec2 h=vec2((s-.47)*1.15,lp.y+.030);
        float shoe=smoothstep(.022,.012,abs(length(h)-.088))*step(-.035,h.x+.4*h.y);
        k.albedo=mix(k.albedo,vec3(.045,.035,.045),shoe);
        k.albedo=mix(k.albedo,vec3(.10,.42,1.05),smoothstep(.011,.004,abs(length(h)-.114))*step(-.02,h.x));
        k.rough=.55; k.silver=.02;
        k.albedo*=1.-.6*mouthLine(lp,d,.026,-.034,-.036,.005);
    } else if(species==4) {
        // Blue groper: cobalt all over, each scale edged with a lighter dash.
        k.albedo=mix(vec3(.030,.135,.52),vec3(.022,.080,.33),smoothstep(-.2,.9,v))*(.80+.45*m);
        float dash=smoothstep(.30,.12,abs(fract(s*34.)-.5))*smoothstep(.36,.16,abs(fract(v*8.+.5*floor(s*34.))-.5));
        k.albedo=mix(k.albedo,vec3(.11,.42,1.05),dash*smoothstep(.22,.30,s)*(1.-smoothstep(.74,.80,s))*.75);
        float ring=length(vec2(s-.150,lp.y-.052));
        float rays=smoothstep(.2,.1,abs(fract(atan(lp.y-.052,s-.150)*1.6)-.5))*smoothstep(.022,.030,ring)*smoothstep(.085,.05,ring);
        k.albedo=mix(k.albedo,vec3(1.,.44,.08),rays*.85);
        k.albedo=mix(k.albedo,vec3(.60,.70,.85),smoothstep(.040,.018,s)*.6);
        k.irid=.14; k.silver=.07; k.rough=.38;
        k.albedo*=1.-.75*mouthLine(lp,d,.070,-.020,-.034,.006);
    } else {
        // Australian salmon: blue-green back freckled with gold, silver below.
        k.albedo=mix(vec3(.96,.97,.93),vec3(.070,.200,.215),smoothstep(-.02,.60,v))*(.92+.14*m);
        vec3 c=cells(vec2(s*34.,v*6.));
        k.albedo=mix(k.albedo,vec3(.70,.60,.22),smoothstep(.30,.16,c.x)*smoothstep(-.05,.3,v)*.8);
        k.silver=.66; k.irid=.16; k.scale=.010; k.rough=.23;
        k.albedo*=1.-.6*mouthLine(lp,d,.085,-.008,-.026,.005);
    }
    k.albedo*=1.-.36*gill(d,species==1?.24:species==3?.27:.225,.008);
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float ray=smoothstep(.45,.05,abs(fract(d.x*(fin==4?21.:17.))-.5));
    k.alpha=.92;
    if(species==0) {k.albedo=fin==4?vec3(1.,.70,.04):vec3(.70,.72,.52); k.alpha=.72+.24*ray;}
    else if(species==1) {
        // The bars climb into the tall fins.
        k.albedo=mix(vec3(.93,.90,.76),vec3(.035,.028,.030),smoothstep(.30,.16,abs(fract(d.x*2.4+.18-.12*d.y)-.5)));
        if(fin==4) k.albedo=vec3(.88,.84,.66);
        if(fin==6) k.albedo=vec3(.05,.04,.04);
    } else if(species==2) {
        vec3 c=cells(lp.xy*30.);
        float spot=smoothstep(.34,.20,c.x);
        k.albedo=mix(vec3(.022,.034,.13),vec3(.12,.55,1.25),spot);
        k.albedo=mix(k.albedo,vec3(.95,.75,.22),smoothstep(.90,.97,d.y)*float(fin==1 || fin==2));
        k.emit=vec3(.02,.13,.42)*spot*.4*mix(1.,.16,NIGHT);
    } else if(species==3) {
        k.albedo=fin==1?vec3(.50,.36,.14):fin==4?mix(vec3(.95,.58,.10),vec3(.05,.09,.30),smoothstep(.70,.82,d.y)):vec3(.92,.72,.22);
    } else if(species==4) k.albedo=mix(vec3(.03,.13,.52),vec3(.14,.55,1.15),smoothstep(.72,.95,d.y));
    else {k.albedo=fin==5?vec3(1.,.72,.06):mix(vec3(.30,.38,.32),vec3(.05,.08,.09),smoothstep(.6,1.,d.y));}
    k.albedo*=.74+.40*ray;
    k.trans=.5;
    k.alpha*=smoothstep(1.,.92,d.y);
    if(fin==5) k.alpha*=.72;
}
void eyePaint(inout Skin k,float r) {}
)glsl";

enum Kind { Scad, OldWife, BlueDevil, Leatherjacket, Groper, Salmon };

SCAN(jack_mackerel,"jack-mackerel")
SCAN(boarfish,"boarfish")
SCAN(parrotfish,"parrotfish")
SCAN(kingfish,"kingfish")

inline std::vector<Spec> species() {
    std::vector<Spec> out(6);
    Spec& a=out[Scad];
    a.body={{0,.010f,-.020f,.011f},{.08f,.056f,-.054f,.036f},{.22f,.100f,-.100f,.053f},{.42f,.108f,-.112f,.054f},
            {.62f,.072f,-.074f,.034f},{.75f,.024f,-.025f,.013f},{.80f,.019f,-.020f,.010f}};
    a.eyeS=.088f; a.eyeY=.022f; a.eyeR=.030f; a.iris={.85f,.80f,.55f}; a.pupil=.56f;
    a.dorsal={.27f,.42f,.020f,.095f,.012f,.35f,.45f,.95f}; a.dorsal2={.45f,.73f,.075f,.080f,.022f,.08f,.65f,1.05f};
    a.anal={.47f,.73f,.070f,.075f,.022f,.08f,.65f,1.05f}; a.pectoral={.225f,-.018f,.20f,.030f,.36f,.28f};
    a.caudal={.29f,.20f,.62f,1.1f,0}; a.stiffness=2.9f; a.detail=0; a.rings=18; a.sides=11;
    a.waves=1.f; a.scan=scan_jack_mackerel; a.look=ScanLook::silvery(); a.look.live(1.5f,1.4f);
    Spec& w=out[OldWife];
    w.body={{0,-.022f,-.052f,.011f},{.08f,.040f,-.086f,.033f},{.19f,.185f,-.150f,.058f},{.35f,.262f,-.205f,.067f},
            {.52f,.212f,-.182f,.052f},{.68f,.090f,-.088f,.028f},{.80f,.046f,-.046f,.016f}};
    w.eyeS=.108f; w.eyeY=.024f; w.eyeR=.027f; w.iris={.42f,.33f,.20f}; w.pupil=.66f; w.keel=.25f;
    w.dorsal={.27f,.455f,.05f,.255f,.045f,.50f,.22f,.72f,.75f}; w.dorsal2={.47f,.70f,.08f,.330f,.040f,.20f,.62f,1.20f,.36f};
    w.anal={.49f,.70f,.06f,.270f,.036f,.22f,.58f,1.15f,.38f};
    w.pectoral={.255f,-.030f,.17f,.036f,.50f,.28f}; w.pelvic={.30f,0,.24f,.040f,.22f,.58f};
    w.caudal={.27f,.19f,.32f,1.25f,0}; w.stiffness=3.f; w.amplitude=.75f; w.rings=34; w.sides=20;
    w.scan=scan_boarfish; w.look.live(1.3f,1.3f);
    Spec& b=out[BlueDevil];
    b.body={{0,.010f,-.030f,.018f},{.07f,.070f,-.080f,.050f},{.20f,.130f,-.130f,.078f},{.42f,.148f,-.148f,.078f},
            {.62f,.108f,-.108f,.052f},{.74f,.066f,-.066f,.030f},{.80f,.060f,-.060f,.020f}};
    b.eyeS=.098f; b.eyeY=.042f; b.eyeR=.024f; b.iris={.55f,.42f,.20f}; b.round=2.2f;
    b.dorsal={.25f,.73f,.050f,.175f,.120f,.86f,.35f,1.05f}; b.anal={.47f,.73f,.060f,.185f,.100f,.84f,.45f,1.05f};
    b.pectoral={.245f,-.020f,.18f,.050f,.62f,.18f}; b.pelvic={.265f,0,.27f,.044f,.20f,.62f};
    b.caudal={.24f,.25f,-.30f,1.6f,0}; b.stiffness=2.3f; b.amplitude=.8f; b.rings=34; b.sides=20;
    Spec& l=out[Leatherjacket];
    l.body={{0,-.020f,-.044f,.012f},{.10f,.035f,-.095f,.030f},{.22f,.128f,-.160f,.047f},{.38f,.152f,-.210f,.055f},
            {.55f,.118f,-.158f,.042f},{.72f,.046f,-.054f,.022f},{.80f,.042f,-.046f,.016f}};
    l.eyeS=.205f; l.eyeY=.076f; l.eyeR=.021f; l.iris={.85f,.60f,.20f};
    l.dorsal={.225f,.255f,.150f,.205f,.02f,.20f,.45f,.62f}; l.dorsal2={.48f,.74f,.035f,.090f,.030f,.25f,.45f,.95f};
    l.anal={.50f,.74f,.035f,.085f,.030f,.25f,.45f,.95f}; l.pectoral={.28f,-.030f,.10f,.040f,.62f,.08f};
    l.caudal={.23f,.18f,-.18f,1.5f,0}; l.stiffness=3.2f; l.amplitude=.6f; l.rings=32; l.sides=18;
    Spec& g=out[Groper];
    g.body={{0,.012f,-.050f,.030f},{.05f,.066f,-.085f,.054f},{.18f,.132f,-.134f,.090f},{.40f,.152f,-.152f,.096f},
            {.60f,.124f,-.124f,.070f},{.74f,.084f,-.084f,.040f},{.81f,.078f,-.078f,.025f}};
    g.eyeS=.150f; g.eyeY=.052f; g.eyeR=.016f; g.iris={1.f,.50f,.12f}; g.bodyEnd=.81f; g.round=2.3f;
    g.dorsal={.27f,.77f,.040f,.066f,.056f,.7f,.35f,.80f}; g.anal={.50f,.77f,.040f,.064f,.050f,.6f,.45f,.85f};
    g.pectoral={.245f,-.030f,.15f,.052f,.62f,.10f}; g.pelvic={.29f,0,.09f,.030f,.25f,.45f};
    g.caudal={.22f,.16f,-.06f,1.8f,0}; g.waves=.92f; g.amplitude=.75f; g.scan=scan_parrotfish; g.look.size=.72f; g.look.live(2.1f,1.5f,{.75f,.92f,1.5f});
    Spec& s=out[Salmon];
    s.body={{0,.004f,-.022f,.014f},{.09f,.056f,-.062f,.044f},{.26f,.104f,-.104f,.066f},{.48f,.100f,-.096f,.057f},
            {.68f,.048f,-.048f,.027f},{.80f,.028f,-.028f,.014f}};
    s.eyeS=.090f; s.eyeY=.020f; s.eyeR=.019f; s.iris={.80f,.72f,.40f};
    s.dorsal={.28f,.44f,.030f,.085f,.040f,.35f,.45f,.85f}; s.dorsal2={.45f,.73f,.050f,.052f,.022f,.1f,.55f,.95f};
    s.anal={.54f,.73f,.060f,.066f,.022f,.12f,.55f,1.f}; s.pectoral={.225f,-.018f,.13f,.030f,.42f,.24f};
    s.pelvic={.32f,0,.085f,.024f,.28f,.42f}; s.caudal={.34f,.23f,.60f,1.08f,0}; s.stiffness=2.8f; s.amplitude=.95f;
    s.waves=1.f; s.sway=.12f; s.scan=scan_kingfish; s.look=ScanLook::silvery(); s.look.live(1.5f,1.3f);
    return out;
}

inline float ground(float x,float z) {
    float y=bedY+.10f*sinf(x*.62f+.8f*sinf(z*.37f))*cosf(z*.41f+x*.17f)+.045f*sinf(z*1.4f-x*.8f)-.012f*std::max(0.f,z);
    // The current scours a hollow round each pile.
    for(float side:{-rowX,rowX}) {
        float k=roundf((z-firstRow)/bay), dz=z-firstRow-k*bay, dx=x-side;
        if(k>=0) y-=.13f*expf(-(dx*dx+dz*dz)*3.4f);
    }
    return y;
}

struct Builder: Garden {
    std::vector<V> spots;          // places for growth, and which way is out
    int blades=0;
    explicit Builder(World& w):Garden(w,61803) {}
    V growthColor() {
        const V colors[]={{.95f,.30f,.03f},{.98f,.66f,.08f},{.50f,.16f,.58f},{.93f,.88f,.76f},{.92f,.22f,.26f},{.98f,.47f,.10f}};
        return colors[std::min(5,int(rnd()*6))]*rnd(.8f,1.1f);
    }
    V barkTint() {return {rnd(),rnd(),rnd()};}
    // The surface of a pile: tapered, leaning and lumpy with old crust. What
    // grows on it is planted on this, so nothing ever hangs beside the wood.
    struct Pile {
        V foot{},lean{}; float len=1,r=.2f,a0=0,a1=0,a2=0;
        V at(float t,float g) const {
            float y=foot.y+len*t, crust=sat((-.7f-y)*.8f);
            float k=1+.030f*sinf(3*g+a0+y*.4f)+.018f*sinf(7*g+a1)
                   +crust*(.055f*sinf(5*g+a1+y*4.1f)*cosf(y*3.3f+a2)+.045f*sinf(2*g-y*2.3f+a0));
            return foot+V{0,len*t,0}+lean*(len*t)+ring(g)*(r*(1.05f-.10f*t)*k);
        }
        V normal(float t,float g) const {
            V n=cross(at(t,g+.02f)-at(t,g-.02f),at(t+.004f,g)-at(t-.004f,g));
            return unit(dot(n,ring(g))<0?neg(n):n);
        }
        // The place at height y on the side that faces g, a little under the skin.
        V skin(float y,float g,V& out,float bury=.015f) const {
            float t=sat((y-foot.y)/len);
            out=normal(t,g);
            return at(t,g)-out*bury;
        }
        float top() const {return foot.y+len;}
        V head() const {return foot+V{0,len,0}+lean*len;}
    };
    Pile pile(V foot,float top,float r,int sides,int rows,V lean={0,0,0},bool worn=false) {
        V seed=barkTint();
        Pile q; q.foot=foot; q.lean=lean; q.len=top-foot.y; q.r=r; q.a0=rnd(0,tau); q.a1=rnd(0,tau); q.a2=rnd(0,tau);
        const float notch=rnd(0,tau);
        auto wear=[&](float g) {return worn?(.045f+.035f*sinf(2*g+notch)+.022f*sinf(5*g+notch*3))*(1+r):0.f;};
        for(int i=0;i<=rows;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rows,sides);
            float t=i/float(rows), g=tau*(j%sides)/sides;
            V p=q.at(t,g); if(i==rows) p.y-=wear(g);
            add(p,q.normal(t,g),seed,Wood,0,q.len*t,j/float(sides),1);
        }
        if(worn) {
            // The broken top: a rim worn unevenly round a hollow heart.
            for(int i=0;i<=3;++i) for(int j=0;j<=sides;++j) {
                cell(i,j,3,sides);
                const float f=i/3.f, g=tau*(j%sides)/sides;
                V rim=q.at(1,g); rim.y-=wear(g);
                V heart=q.head()-V{0,.11f+.25f*r,0};
                V p=mix(rim,heart,f)+V{0,.020f*sinf(g*3+f*5+notch)*sinf(pi*f),0};
                add(p,unit(V{0,1,0}-ring(g)*(.45f*(1-f))),seed,Wood,0,q.len+f*r,j/float(sides)*.3f+f*.2f,1);
            }
        }
        world.capsule(foot-V{0,.3f,0},foot+V{0,q.len,0}+lean*q.len,r*1.12f,r*1.05f);
        return q;
    }
    // A squared timber between two points, its edges worn round and its ends
    // closed. near asks for more of the wear to be modelled.
    void beam(V a,V b,float wide,float thick,bool solid=true,bool near=false) {
        V d=b-a; float len=length(d); d=d*(1/len);
        V u=unit(cross(d,fabsf(d.y)<.9f?V{0,1,0}:V{0,0,1})),w=cross(u,d);
        V seed=barkTint();
        const float cut=std::min(.016f,thick*.22f), hw=wide*.5f, ht=thick*.5f, ph=rnd(0,tau);
        // Round the section: each face keeps its own normal, and the narrow
        // strips between them turn from one to the next.
        struct P {float x,y; V n; float s;};
        const P ps[]={{-hw+cut,ht,w,0},{hw-cut,ht,w,.18f},{hw,ht-cut,u,.25f},{hw,-ht+cut,u,.34f},
                      {hw-cut,-ht,neg(w),.5f},{-hw+cut,-ht,neg(w),.68f},{-hw,-ht+cut,neg(u),.75f},{-hw,ht-cut,neg(u),.84f},{-hw+cut,ht,w,1.f}};
        const int rows=std::max(2,int(len*(near?5.f:1.5f)));
        auto place=[&](int i,const P& q) {
            const float t=i/float(rows), l=len*t;
            float worn=near?.007f*sinf(l*5.3f+q.s*19+ph)+.005f*sinf(l*11.7f+q.s*31+ph*2):0.f;
            return a+d*l+u*(q.x+(q.x>0?-worn:worn))+w*(q.y+(q.y>0?-worn:worn)*.6f);
        };
        for(int i=0;i<=rows;++i) for(int j=0;j<=8;++j) {
            cell(i,j,rows,8);
            add(place(i,ps[j]),ps[j].n,seed,Wood,0,len*i/float(rows),ps[j].s,1);
        }
        for(int end:{0,rows}) for(int i=0;i<=1;++i) for(int j=0;j<=8;++j) {
            cell(i,j,1,8);
            V p=place(end,ps[j]), c=a+d*(len*end/float(rows));
            add(mix(p,c,float(i)),end?d:neg(d),seed,Wood,0,ps[j].y*2+i*.05f,ps[j].x,1);
        }
        if(solid) world.capsule(a,b,wide*.5f,wide*.5f);
    }
    void bolt(V p,V out) {
        lathe(p-out*.012f,out,{{.024f,0},{.024f,.020f},{.016f,.030f},{.002f,.032f}},7,{.42f,.20f,.12f},Metal);
    }
    void dome(V p,V out,float r,V color) {
        V u=unit(cross(out,fabsf(out.y)<.9f?V{0,1,0}:V{1,0,0})),w=cross(u,out);
        float seed=rnd(), flat=rnd(.55f,.95f);
        for(int i=0;i<=4;++i) for(int j=0;j<=9;++j) {
            cell(i,j,4,9);
            float t=pi*.56f*i/4, g=tau*j/9, k=1+.10f*sinf(g*3+seed*9);
            V d=(u*cosf(g)+w*sinf(g))*sinf(t)+out*(cosf(t)*flat);
            add(p+d*(r*k),d,color,Crust,0,1-.8f*i/4,0,seed);
        }
    }
    // A finger or vase sponge, or a sea squirt when small.
    void vase(V p,V axis,float h,float r,V color) {
        lathe(p-axis*.02f,axis,{{r*.55f,0},{r*.80f,h*.30f},{r*1.02f,h*.72f},{r*.98f,h*.95f},{r*.78f,h},{r*.55f,h*.92f},{r*.42f,h*.62f}},9,color,Crust,.07f,rnd());
    }
    void anemone(V p,V out,float r,V color) {
        dome(p,out,r*.42f,color*.7f);
        V u=unit(cross(out,fabsf(out.y)<.9f?V{0,1,0}:V{1,0,0})),w=cross(u,out);
        const int arms=13;
        float seed=rnd();
        for(int k=0;k<arms;++k) {
            float g=tau*k/arms;
            V d=u*cosf(g)+w*sinf(g), a=p+out*(r*.30f)+d*(r*.26f), b=a+d*(r*.62f)+out*(r*rnd(.30f,.60f));
            tube(a,mix(a,b,.5f)+out*(r*.16f),b,[&](float t){return r*(.085f-.03f*t);},2,4,color,Crust,0,0,seed);
            for(size_t i=vertices.size()-15;i<vertices.size();++i) {vertices[i].a1=1; vertices[i].a2=0;}
        }
    }
    void strap(V foot,V dir,V droop,float len,float wide,V color,int rows=6) {
        V side=unit(cross(dir,fabsf(dir.y)<.9f?V{0,1,0}:V{1,0,0}));
        side=rotate(side,unit(dir),rnd(-.8f,.8f));
        float seed=rnd();
        for(int i=0;i<=rows;++i) for(int j=0;j<=2;++j) {
            cell(i,j,rows,2);
            float t=i/float(rows), w=wide*sinf(pi*(.10f+.88f*t))*(1+.18f*sinf(t*17+seed*9));
            V q=foot+dir*(len*t)+droop*(len*t*t), along=dir+droop*(2*t);
            V n=unit(cross(side,along));
            add(q+side*(w*(j-1))+n*(j==1?0.f:.25f*w),n,color,Leaf,len*t*.42f,t,j*.5f,seed);
        }
    }
    void kelp(V foot,float h) {
        V top=foot+V{rnd(-.10f,.10f),h*.45f,rnd(-.10f,.10f)};
        V c=mix({.30f,.20f,.045f},{.44f,.33f,.07f},rnd());
        tube(foot,mix(foot,top,.5f),top,[&](float){return .013f+.012f*h;},4,5,c,Leaf,0,h*.10f,rnd());
        for(int k=0;k<10;++k) {
            float g=k*2.4f+rnd(-.2f,.2f);
            strap(top,unit(ring(g)*rnd(.55f,.95f)+V{0,rnd(.5f,1.f),0}),V{0,-rnd(.45f,.9f),0},h*rnd(.45f,.75f),h*.055f,c*rnd(.8f,1.2f));
        }
    }
    void tuft(V p,float h,int count) {
        for(int k=0;k<count;++k) {
            V foot=p+ring(rnd(0,tau))*rnd(0,.17f);
            foot.y=ground(foot.x,foot.z)-.02f;
            strap(foot,unit(V{rnd(-.25f,.25f),1,rnd(-.25f,.25f)}),ring(rnd(0,tau))*rnd(.05f,.35f),h*rnd(.6f,1.f),rnd(.010f,.016f),mix({.12f,.33f,.06f},{.30f,.48f,.10f},rnd()),4);
        }
    }
    // What has settled on a pile. The nearer it is, the more of it is modelled.
    void dress(const Pile& q,int things,bool rich) {
        const float low=ground(q.foot.x,q.foot.z), high=std::min(-.85f,q.top()-.16f);
        if(high<low+.3f) return;
        for(int k=0;k<things;++k) {
            const float y=lerpf(low+.25f,high,powf(rnd(),.85f));
            float g=rnd(0,tau);
            // Favour the side that shows.
            if(rnd()<.55f && g>0 && g<pi) g=-g;
            auto near=[&](float round,float along,V& out,float bury=.015f) {
                return q.skin(std::clamp(y+rnd(-along,along),low+.05f,high),g+rnd(-round,round)/q.r,out,bury);
            };
            const float pick=rnd();
            V o;
            if(pick<.34f) {
                // Sponges stand together on a crust of their own.
                V c=growthColor(), base=q.skin(y,g,o,.05f);
                dome(base,o,rnd(.075f,.105f),c*.62f);
                for(int i=0,n=rich?3+int(rnd()*4):2;i<n;++i) {
                    V foot=near(.055f,.075f,o,.03f);
                    vase(foot,unit(o*.8f+V{0,.7f,0}+rnd.onSphere()*.35f),rnd(.09f,.24f),rnd(.026f,.046f),c);
                }
            } else if(pick<.62f) {
                V c=growthColor();
                for(int i=0,n=rich?4:2;i<n;++i) {
                    const float r=rnd(.045f,.115f);
                    V p=near(.11f,.16f,o,r*.25f);
                    dome(p,o,r,c*rnd(.85f,1.1f));
                }
            } else if(pick<.80f && rich) {
                V c=rnd()<.6f?V{1.f,.28f,.46f}:rnd()<.5f?V{.98f,.55f,.22f}:V{.62f,.90f,.42f};
                for(int i=0;i<5;++i) {
                    V p=near(.10f,.14f,o,.010f);
                    anemone(p,o,rnd(.045f,.075f),c);
                }
            } else if(y>-3.4f) {
                V c=rnd()<.5f?V{.52f,.09f,.10f}:V{.36f,.27f,.06f};
                for(int i=0;i<(rich?6:3);++i) {
                    V p=near(.02f,.07f,o,.012f);
                    strap(p,unit(o+V{0,rnd(-.2f,.7f),0}+rnd.onSphere()*.4f),V{0,-rnd(.2f,.8f),0},rnd(.16f,.36f),rnd(.012f,.028f),c*rnd(.8f,1.2f),4);
                }
            } else {
                V p=V{q.foot.x,0,q.foot.z}+ring(g)*(q.r+rnd(.10f,.34f));
                p.y=ground(p.x,p.z)-.03f;
                kelp(p,rnd(.35f,.70f));
            }
        }
    }
    void hoop(V c,V axis,float r,float thick,V color,int mat,int sides=22) {
        V u=unit(cross(axis,fabsf(axis.y)<.9f?V{0,1,0}:V{1,0,0})),w=cross(u,axis);
        for(int i=0;i<=sides;++i) for(int j=0;j<=5;++j) {
            cell(i,j,sides,5);
            float g=tau*i/sides,a=tau*j/5;
            V o=u*cosf(g)+w*sinf(g),n=o*cosf(a)+axis*sinf(a);
            add(c+o*r+n*thick,n,color,mat,0,g*r,j/5.f,0);
        }
    }
    // A cane craypot of the old beehive pattern.
    void craypot(V p,float r) {
        const V cane={.50f,.36f,.18f};
        const float hs[]={0,.32f,.62f,.86f},rs[]={1.f,.98f,.78f,.40f};
        for(int k=0;k<4;++k) hoop(p+V{0,.05f+hs[k]*r,0},{0,1,0},rs[k]*r,.016f,cane*(k==3?.8f:1.f),Rope);
        for(int k=0;k<20;++k) {
            V o=ring(tau*k/20);
            V a=p+o*r+V{0,.03f,0}, m=p+o*(r*1.10f)+V{0,.55f*r,0}, b=p+o*(r*.40f)+V{0,.05f+.86f*r,0};
            tube(a,m,b,[](float){return .010f;},7,4,cane*rnd(.7f,1.1f),Rope);
        }
        world.ellipsoid(p+V{0,.42f*r,0},{r*1.08f,r*.62f,r*1.08f});
    }
    void anchor(V p,float yaw,float s) {
        const V c={.55f,.20f,.24f};
        V along=rotateY(unit(V{.86f,.42f,.10f}),yaw), side=unit(cross(along,{0,1,0})), up=cross(side,along);
        V crown=p, head=p+along*(1.35f*s);
        tube(crown,mix(crown,head,.5f),head,[&](float t){return (.055f-.015f*t)*s;},8,8,c,Metal);
        for(float k:{-1.f,1.f}) {
            V tip=crown+up*(k*.52f*s)+along*(.30f*s);
            tube(crown,crown+up*(k*.40f*s)-along*(.05f*s),tip,[&](float t){return (.058f-.030f*t)*s;},8,7,c,Metal);
            boulder(tip,{.09f*s,.07f*s,.12f*s},c,Metal,rnd,5,.3f);
        }
        V bar=head-along*(.14f*s);
        tube(bar-side*(.55f*s),bar,bar+side*(.55f*s),[&](float){return .032f*s;},4,6,c,Metal);
        hoop(head+along*(.09f*s),side,.10f*s,.018f*s,c,Metal,14);
        world.capsule(crown,head,.08f*s,.07f*s);
        world.capsule(crown-up*(.5f*s),crown+up*(.5f*s),.09f*s,.09f*s);
        world.capsule(bar-side*(.55f*s),bar+side*(.55f*s),.06f*s,.06f*s);
        for(int k=0;k<6;++k) dome(mix(crown,head,rnd(.1f,.9f))+V{0,.05f*s,0},{0,1,0},rnd(.03f,.07f),growthColor());
    }
    void build(float half) {
        const float top=1.06f;
        std::array<Pile,30> piles;
        for(int row=0;row<15;++row) {
            const float z=firstRow+row*bay;
            const bool close=row<3;
            for(int k=0;k<2;++k) {
                V foot={(k?1.f:-1.f)*rowX+rnd(-.05f,.05f),bedY-.45f,z};
                const float r=rnd(.215f,.25f);
                Pile& q=piles[row*2+k];
                q=pile(foot,top,r,close?26:row<6?16:9,close?44:row<6?20:6,{rnd(-.010f,.010f),0,rnd(-.008f,.008f)});
                if(row<8) dress(q,row==0?46:row<3?34:row<5?16:7,row<2);
                world.features.push_back({{foot.x,-3.0f,z},r+.1f,1.2f});
            }
        }
        // Timber bolted to the piles where they really are: g says which side.
        auto brace=[&](const Pile& p,float y0,const Pile& q,float y1,float g,float wide,float thick,float off,bool near) {
            V o0,o1;
            V a=p.skin(y0,g,o0,0),b=q.skin(y1,g,o1,0);
            V out=ring(g), along=unit(b-a);
            // Let it bite a little into each pile and run on past the bolt.
            const float lift=thick*.5f-.022f+off;
            a=a+out*lift; b=b+out*lift;
            beam(a-along*(wide*.55f),b+along*(wide*.55f),wide,thick,true,near);
            if(near) for(int e:{0,1}) for(float s:{-.24f,.24f})
                bolt((e?b:a)+out*(thick*.5f)+along*(s*wide)+cross(out,along)*(s*wide*.7f),out);
        };
        for(int row=0;row<15;++row) {
            const float z=firstRow+row*bay;
            const Pile &l=piles[row*2],&r=piles[row*2+1];
            // Capping beams under the deck, a waler near low water, and braces.
            beam({-HalfDeck,.90f,z},{HalfDeck,.90f,z},.30f,.26f,false);
            if(row>=4 && row%2==0) {
                brace(l,-.9f,r,-3.9f,-pi/2,.21f,.075f,0,false);
                brace(r,-.9f,l,-3.9f,pi/2,.21f,.075f,0,false);
            }
            if(row<10) for(int k=0;k<2;++k) {
                const Pile &p=piles[row*2+k],&q=piles[row*2+2+k];
                const float g=k?0.f:pi;
                if((row+k)%3!=2) brace(p,-.68f,q,-3.6f,g,.20f,.070f,0,row<3);
                if((row+k)%3==0) brace(p,-3.6f,q,-.68f,g,.20f,.070f,.070f,row<3);
                brace(p,-.40f,q,-.40f,g,.19f,.09f,0,row<2);
            }
        }
        // Stumps of an older jetty, out in the sun on either side.
        const float reach=half*1.8f+4;
        for(float side:{-1.f,1.f}) for(int lane=0;lane<4;++lane) {
            float x=side*(6.6f+3.6f*lane)+(side>0?.8f:0);
            if(fabsf(x)>reach) break;
            for(int i=0;i<6;++i) {
                float z=(lane%2?.4f:2.1f)+i*2.9f+rnd(-.5f,.5f), h=rnd(.7f,3.4f), r=rnd(.15f,.24f);
                V foot={x+rnd(-.5f,.5f),bedY-.4f,z};
                const Pile q=pile(foot,bedY+h,r,i<2?16:10,i<2?18:8,{rnd(-.10f,.10f),0,rnd(-.08f,.08f)},true);
                // A little has settled on the broken top as well.
                for(int k=0;k<(i<2?3:1);++k) {
                    const float g=rnd(0,tau), d=rnd(.035f,.075f);
                    V o; V p=q.skin(q.top(),g,o,.35f*r); p.y-=.07f*(1+r);
                    dome(p,unit(V{0,1,0}+ring(g)*.3f),d,growthColor()*.75f);
                }
                dress(q,i<2?9:4,false);
                world.features.push_back({{q.head().x,bedY+.7f*h,q.head().z},r+.05f,.5f});
            }
        }
        // Things that went over the side.
        craypot({.95f,ground(.95f,.55f),.55f},.40f);
        world.features.push_back({{.95f,bedY+.45f,.55f},.45f,.2f});
        V a={1.05f,bedY+.40f,.55f}, b={rowX-.27f,.95f,firstRow+bay+.10f};
        const V slack={1.0f,-1.3f,.4f};
        tube(a,slack,b,[](float){return .013f;},22,5,{.62f,.54f,.38f},Rope);
        for(int k=0;k<8;++k) {
            auto on=[&](float t) {return mix(mix(a,slack,t),mix(slack,b,t),t);};
            world.capsule(on(k/8.f),on((k+1)/8.f),.03f,.03f); // the fish go round the rope
        }
        anchor({-1.62f,ground(-1.62f,1.75f)+.16f,1.75f},-.35f,.95f);
        world.features.push_back({{-1.1f,bedY+.6f,1.6f},.5f,.25f});
        for(int k=0;k<5;++k) hoop(V{-.55f,ground(-.55f,-.55f)+.03f+.030f*k,-.55f}+V{rnd(-.03f,.03f),0,rnd(-.03f,.03f)},unit(V{rnd(-.06f,.06f),1,rnd(-.06f,.06f)}),.25f-.012f*k,.019f,{.55f,.47f,.33f},Rope,26);
        world.ellipsoid({-.55f,bedY+.06f,-.55f},{.30f,.13f,.30f});
        // Weed on the sand, thick in the sun and thin under the deck.
        for(int i=0,n=130+int(half*26);i<n;++i) {
            float x=rnd(-1.45f,1.45f)*half, z=rnd(-3.4f,13.f);
            if(fabsf(x)<3.1f && rnd()<.90f) continue;
            if(world.at({x,bedY+.4f,z})<.15f) continue;
            tuft({x,0,z},rnd(.30f,.66f),z<3?15:8);
        }
        for(int i=0;i<30;++i) {
            float x=rnd(-1.5f,1.5f)*half, z=rnd(-2.8f,12.f), r=rnd(.05f,.20f);
            if(world.at({x,bedY+.3f,z})<r+.18f) continue;
            V c={x,ground(x,z)+r*.2f,z};
            boulder(c,{r,r*.6f,r*.8f},{.40f,.36f,.29f},ReefRock,rnd,6,.8f,4);
            if(r>.11f) {dome(c+V{0,r*.5f,0},{0,1,0},r*.5f,growthColor()); world.ball(c,r);}
        }
    }
    static constexpr float HalfDeck=2.70f;
    void bed(float half) {
        const float wide=std::max(22.f,half*3.4f);
        int first=vertices.size();
        terrain(ground,-wide,wide,-7.5f,44,150,110);
        for(size_t i=first;i<vertices.size();++i) vertices[i].a3=1;
    }
    void occlude() {
        for(auto& v:vertices) {
            int m=int(v.mat+.5f);
            if(m!=Wood && m!=Sand) continue;
            float open=sat((world.at(v.p+v.n*.20f)+.02f)/.18f)*.5f+sat(world.at(v.p+v.n*.50f)/.45f)*.5f;
            v.a3=.34f+.66f*open;
        }
    }
    // Draw what is near first: the rest is then mostly hidden before it is
    // shaded. Weed shows both sides, so it goes last, in a batch of its own.
    Batch nearFirst(V eye) {
        constexpr int bins=49;
        std::vector<unsigned> out[bins];
        for(size_t i=0;i+2<indices.size();i+=3) {
            auto &a=vertices[indices[i]],&b=vertices[indices[i+1]],&c=vertices[indices[i+2]];
            V mid=(a.p+b.p+c.p)*(1.f/3);
            if(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)<0) std::swap(indices[i+1],indices[i+2]);
            int k=int(a.mat+.5f)==Leaf?bins-1:std::clamp(int(length(mid-eye)*1.4f),0,bins-2);
            out[k].insert(out[k].end(),{indices[i],indices[i+1],indices[i+2]});
        }
        indices.clear();
        for(auto& b:out) indices.insert(indices.end(),b.begin(),b.end());
        blades=int(out[bins-1].size());
        return {0,int(indices.size())-blades};
    }
    // A leafy seadragon, one unit long, facing +x. The body follows a curve
    // through the neck's sharp bend; leaves grow from the armour in pairs.
    Batch dragon() {
        const int first=indices.size();
        struct K {float x,y,r;};
        const K k[]={{.500f,.128f,.0135f},{.470f,.132f,.0150f},{.400f,.146f,.0125f},{.320f,.164f,.0145f},{.262f,.180f,.0290f},{.215f,.186f,.0330f},
                     {.165f,.168f,.0270f},{.125f,.118f,.0230f},{.085f,.058f,.0300f},{.030f,.012f,.0470f},{-.040f,-.008f,.0600f},{-.110f,.006f,.0560f},
                     {-.175f,.034f,.0360f},{-.240f,.050f,.0230f},{-.320f,.036f,.0170f},{-.400f,-.008f,.0125f},{-.462f,-.070f,.0085f},{-.500f,-.140f,.0035f}};
        const int n=sizeof(k)/sizeof(k[0]);
        auto at=[&](float t) {
            float u=sat(t)*(n-1); int i=std::min(n-2,int(u)); float f=u-i;
            const K &a=k[std::max(0,i-1)],&b=k[i],&c=k[i+1],&d=k[std::min(n-1,i+2)];
            auto cr=[&](float A,float B,float C,float D){return .5f*(2*B+(C-A)*f+(2*A-5*B+4*C-D)*f*f+(3*B-A-3*C+D)*f*f*f);};
            return K{cr(a.x,b.x,c.x,d.x),cr(a.y,b.y,c.y,d.y),std::max(.003f,cr(a.r,b.r,c.r,d.r))};
        };
        const int rows=76,sides=14;
        for(int i=0;i<=rows;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rows,sides);
            float t=i/float(rows), g=tau*j/sides;
            K c=at(t),a=at(t-.004f),b=at(t+.004f);
            V d=unit(V{b.x-a.x,b.y-a.y,0}), up={-d.y,d.x,0};
            // Square-shouldered in section, and ridged where the plates meet.
            float plate=t>.30f?1+.075f*powf(fabsf(sinf(t*105)),6):1.f;
            float r=c.r*plate*(i==0||i==rows?.15f:1.f);
            V o=up*(cosf(g)*(1+.10f*cosf(4*g)))+V{0,0,1}*(sinf(g)*.80f*(1+.10f*cosf(4*g)));
            add(V{c.x,c.y,0}+o*r,o+d*((a.r-b.r)*14),{1,1,1},Dragon,0,t,j/float(sides),0);
        }
        for(float side:{-1.f,1.f}) {
            V c={.224f,.196f,side*.0225f}, ax=unit(V{.15f,.12f,side}), u=unit(cross(ax,{0,1,0})), w=cross(u,ax);
            for(int i=0;i<=6;++i) for(int j=0;j<=12;++j) {
                cell(i,j,6,12);
                float th=i*pi*.10f, g=tau*j/12;
                V d=ax*cosf(th)+(u*cosf(g)+w*sinf(g))*sinf(th);
                add(c+d*.0155f,d,{1,1,1},DragonEye,0,i/6.f,0,0);
            }
        }
        // Each leaf: a stalk that forks into flat, veined lobes.
        auto lobe=[&](V a,V dir,V flat,float len,float wide,float base,float seed) {
            V side=unit(cross(dir,flat));
            for(int i=0;i<=5;++i) for(int j=0;j<=2;++j) {
                cell(i,j,5,2);
                float t=i/5.f,w=wide*(.10f+.95f*sinf(pi*powf(t,.72f)*.93f))*(1+.12f*t*sinf(t*13+seed*20));
                V p=a+dir*(len*t)+flat*(len*.12f*(sinf(t*5+seed*8)-sinf(seed*8)))+side*(w*(j-1));
                add(p,flat+side*(.5f*(j-1)),{1,1,1},Lobe,base+len*t,t,j*.5f,seed);
            }
        };
        auto leaf=[&](V root,V dir,float len,float z) {
            dir=unit(dir+V{0,0,z});
            float seed=rnd();
            V flat=unit(cross(dir,cross({0,0,1},dir))+rnd.onSphere()*.25f);
            V mid=root+dir*(len*.42f);
            tube(root,mix(root,mid,.5f)+rnd.onSphere()*(.06f*len),mid,[&](float t){return .0042f*(1.3f-.6f*t);},3,4,{1,1,1},Lobe,0,len*.42f,seed);
            for(int k=0;k<4;++k) {
                float a=(k-1.5f)*.62f+rnd(-.15f,.15f);
                V d=unit(rotate(dir,flat,a)), from=mix(root,mid,k==0||k==3?.62f:1.f);
                lobe(from-d*(len*.03f),d,flat,len*rnd(.42f,.62f),len*rnd(.085f,.125f),len*(k==0||k==3?.62f*.42f:.42f),seed);
            }
        };
        leaf({.205f,.215f,0},{-.35f,1,0},.150f,0);
        leaf({.262f,.155f,0},{.10f,-1,0},.075f,0);
        for(float z:{-.5f,.5f}) {
            leaf({.135f,.150f,0},{-.55f,.85f,0},.150f,z);
            leaf({.020f,.055f,z*.04f},{-.20f,1,0},.190f,z);
            leaf({.040f,-.030f,z*.04f},{.30f,-1,0},.165f,z);
            leaf({-.095f,.058f,z*.05f},{-.45f,.95f,0},.185f,z*.9f);
            leaf({-.080f,-.050f,z*.04f},{-.25f,-1,0},.175f,z);
            leaf({-.215f,.064f,0},{-.50f,.90f,0},.160f,z);
            leaf({-.245f,.030f,0},{-.35f,-.95f,0},.140f,z);
            leaf({-.330f,.045f,0},{-.60f,.85f,0},.135f,z);
            leaf({-.370f,.000f,0},{-.35f,-.95f,0},.115f,z);
            leaf({-.440f,-.040f,0},{-.90f,.35f,0},.110f,z);
        }
        // A dorsal fin far back, and one behind each cheek, all of it in motion.
        auto fin=[&](V a,V b,V up,float h) {
            for(int i=0;i<=16;++i) for(int j=0;j<=2;++j) {
                cell(i,j,16,2);
                float t=i/16.f, v=j*.5f;
                add(mix(a,b,t)+up*(h*v*(.55f+.45f*sinf(pi*t))),{0,0,1},{1,1,1},Fin,h*v,t,v,0);
            }
        };
        fin({-.145f,.070f,0},{-.235f,.066f,0},{-.35f,1,0},.062f);
        for(float s:{-1.f,1.f}) fin({.165f,.185f,s*.022f},{.170f,.145f,s*.022f},{-1.f,0,s*.5f},.036f);
        return {first,int(indices.size())-first};
    }
};

struct Pier {
    World world;
    Camera cam;
    std::vector<Explorer> residents;
    std::vector<Swimmer> hunters;
    Shoal scad;
    std::vector<V> trail;
    struct Drake {Swimmer s; float yaw=0,pitch=0,curl=0,phase=0; V goal{}; double until=0;};
    std::array<Drake,2> dragons;
    Random dice{1789};
    double simulated=0, pass=24, dance=11;
    float along=0,half=5,run=1,night=0,from=-1;
    bool hunting=false;
    static constexpr float step=1.f/60, dancing=21;
    void layout(float aspect) {
        cam.aspect=aspect;
        cam.fovy=fitFov(50,aspect);
        cam.far=60;
        half=cam.halfWidth(8);
        float w=std::clamp(half*1.8f,5.f,24.f);
        world.init({-w,bedY-.6f,-5.f},{w,-.12f,16},.125f,1.f);
        world.floor(ground);
    }
    void view(double t,Camera& c) const {
        const double f=t;
        V eye={.22f+.42f*sinf(f*.026f+.5f)+.12f*sinf(f*.061f),-3.02f+.13f*sinf(f*.021f+1),-6.15f+.30f*sinf(f*.017f)};
        c.look(eye,{.02f+.25f*sinf(f*.019f+2),-2.62f+.07f*sinf(f*.029f),2.f});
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
        float l=length(d), r=1.35f+s.size*1.4f;
        if(l<r) f=f+d*((r-l)*1.5f/std::max(l,.05f));
        float roof=-.55f-s.size*.25f;
        if(s.p.y>roof) f.y-=(s.p.y-roof)*2;
        float z=dot(d,cam.fwd), x=dot(d,cam.right), edge=cam.halfWidth(std::max(z,1.f))*.95f;
        if(fabsf(x)>edge) f=f-cam.right*(std::copysign(std::min(1.f,(fabsf(x)-edge)*.5f)*.35f,x));
        return f;
    }
    void populate() {
        Random rnd(2718);
        const float x=std::min(half*.45f,1.7f);
        for(V p:{V{-x*.7f,-2.6f,-2.7f},V{x*.65f,-3.2f,-2.6f},V{0,-2.2f,-.8f},V{-x*.4f,-3.4f,.6f},V{x*.3f,-2.7f,2.4f},V{-.2f,-2.f,4.6f}})
            world.features.push_back({p,.45f,.45f});
        const float crowd=std::clamp(half/6.6f,.6f,1.8f);
        auto some=[&](int n) {return std::max(1,int(n*crowd+.5f));};
        auto resident=[&](int sp,float size,float speed,float turn,float girth,Gait gait) -> Explorer& {
            Explorer e; Swimmer& s=e.s;
            s.species=sp; s.size=size*rnd(.87f,1.13f); s.seed=rnd(); s.phase=rnd(0,tau); s.girth=girth; s.gait=gait;
            e.speed=speed*rnd(.9f,1.1f); s.maxTurn=turn; s.accel=speed*2.2f; s.maxPitch=.5f;
            float top=-9;
            for(int k=0;k<60;++k) {
                V p=rnd.inBox({-half*.6f,bedY+.6f,-2.9f},{half*.6f,-1.2f,3.2f}); float d=world.at(p);
                for(auto& o:residents) d=std::min(d,length(o.s.p-p)-.4f);
                if(d>top) {top=d; s.p=p;}
                if(d>s.size*.9f) break;
            }
            s.fwd=ring(rnd(0,tau)); s.v=s.fwd*(speed*.7f);
            residents.push_back(e);
            return residents.back();
        };
        Gait tall; tall.coast=.55f; tall.row=1.2f; tall.idle=.3f; tall.lean=.4f; tall.supple=.6f; tall.fold=.15f;
        Gait hover; hover.coast=.3f; hover.row=1.6f; hover.idle=.25f; hover.supple=.8f; hover.fold=.1f;
        Gait giant; giant.coast=.5f; giant.lean=.35f; giant.idle=.22f; giant.row=1.3f; giant.stride=.75f; giant.fly=1.8f;
        {auto& e=resident(Groper,1.42f,.40f,.8f,.14f,giant); e.pause=.35f; e.gap=.42f; e.low=.1f; e.high=.7f; e.loop=.7f;}
        for(int i=0;i<some(7);++i) {auto& e=resident(OldWife,.56f,.33f,1.7f,.14f,tall); e.pause=.4f; e.gap=.75f; e.low=.3f; e.high=1.f;}
        for(int i=0;i<some(2);++i) {auto& e=resident(BlueDevil,.70f,.26f,1.5f,.14f,hover); e.pause=.65f; e.gap=.55f; e.low=.0f; e.high=.6f; e.loop=.7f;}
        for(int i=0;i<some(4);++i) {auto& e=resident(Leatherjacket,.54f,.28f,1.8f,.13f,hover); e.pause=.6f; e.gap=.58f; e.low=.1f; e.high=1.f; e.graze=.35f;}
        // Down the middle, out between the piles into the sun, and back in.
        for(V p:{V{-.6f,-2.3f,-2.7f},V{.7f,-2.5f,-2.5f},V{1.3f,-2.2f,-1.f},V{2.38f,-2.1f,-.95f},V{3.7f,-2.3f,-.6f},V{4.1f,-2.6f,1.f},V{3.6f,-2.5f,2.1f},V{2.38f,-2.3f,2.25f},
                 V{.9f,-2.2f,2.4f},V{-.5f,-2.f,3.4f},V{-.4f,-2.2f,5.6f},V{.9f,-2.4f,7.2f},V{0,-2.6f,8.4f},V{-1.2f,-2.4f,6.9f},V{-2.38f,-2.2f,5.45f},V{-3.7f,-2.4f,4.7f},
                 V{-4.2f,-2.7f,2.9f},V{-3.6f,-2.6f,1.9f},V{-2.38f,-2.4f,2.2f},V{-1.1f,-2.6f,1.1f},V{-.9f,-2.9f,-.9f}}) {
            if(half<5) p.x=std::fabs(p.x)>2.f?p.x*.92f:p.x;
            trail.push_back(p);
        }
        run=0;
        for(int i=0;i<int(trail.size())*20;++i) run+=length(onTrail((i+1)/20.f)-onTrail(i/20.f));
        run/=trail.size(); // metres to the point
        Gait quick; quick.coast=.45f; quick.lean=.35f;
        scad.speed=.72f; scad.space=.95f; scad.sight=3.6f; scad.align=.9f; scad.cohere=.25f;
        const int many=some(86);
        for(int i=0;i<many;++i) {
            Swimmer s;
            s.species=Scad; s.size=rnd(.27f,.35f); s.seed=rnd(); s.phase=rnd(0,tau); s.girth=.10f; s.gait=quick;
            for(int k=0;k<30;++k) {
                s.p=onTrail(-lag(i,many))+V{rnd(-.3f,.3f),rnd(-.28f,.28f),rnd(-.3f,.3f)};
                if(world.at(s.p)>s.size*.45f+.03f) break;
            }
            s.v=V{rnd(-1,1),0,rnd(-1,1)}*.4f; s.fwd=unit(s.v); s.maxTurn=3.6f; s.accel=2.6f;
            scad.fish.push_back(s);
        }
        Gait hunter; hunter.stride=.6f; hunter.coast=.35f; hunter.row=0; hunter.lean=.5f;
        for(int i=0;i<4;++i) {
            Swimmer s;
            s.species=Salmon; s.size=rnd(.86f,1.04f); s.seed=rnd(); s.phase=rnd(0,tau); s.girth=.10f; s.gait=hunter;
            s.maxTurn=2.2f; s.accel=1.9f; s.maxPitch=.45f;
            s.p={-1.f-.9f*i,-2.4f+.2f*(i%2),12.5f+.5f*i}; s.v={.6f,0,0}; s.fwd={1,0,0};
            hunters.push_back(s);
        }
        for(int i=0;i<2;++i) {
            Drake& d=dragons[i];
            d.s.species=-1; d.s.size=1.16f-.10f*i; d.s.seed=.3f+.4f*i; d.phase=i*2.4f;
            d.s.p=i?V{.95f,-3.35f,-2.3f}:V{-.95f,-2.8f,-2.8f};
            if(half<5) d.s.p.x*=.6f;
            d.yaw=i?pi-.2f:.25f; d.goal=d.s.p; d.until=4+3*i;
        }
    }
    float lag(int i,int count) const {return 7.2f*i/count/std::max(run,.1f);}
    // Seadragons barely swim: they drift from place to place on whirring fins.
    // Now and then the pair come together, face to face, and rise and sink as
    // if each were the other's reflection.
    void drift(double t) {
        const float ft=float(t), k=float(t-dance);
        const bool pair=k>0 && k<dancing;
        if(k>dancing) dance=t+dice(34,72);
        float join=pair?ease(sat(k/5))*ease(sat((dancing-k)/3)):0;
        const V stage={-.05f*std::min(1.f,half/6),-2.96f,std::max(-2.75f,1.55f/cam.halfWidth(1)-6.15f)};
        for(int i=0;i<2;++i) {
            Drake& d=dragons[i];
            Swimmer& s=d.s;
            const Swimmer& o=dragons[1-i].s;
            float sign=i?1.f:-1.f;
            if(t>d.until) {
                d.until=t+dice(9,19);
                for(int n=0;n<20;++n) {
                    float wide=std::min(1.55f,half*.30f);
                    V p={dice(-wide,wide),dice(-3.75f,-2.2f),dice(-3.1f,-.9f)};
                    if(world.at(p)<.75f || length(p-o.p)<1.35f || length(p-s.p)<.5f) continue;
                    d.goal=p; break;
                }
            }
            V to=d.goal-s.p;
            float turn=.26f*sinf(k*.31f);
            V mark=stage+V{cosf(turn)*sign*.70f,.21f*sinf(k*.92f),sinf(turn)*sign*.35f};
            V want=unit(to)*std::min(.13f,length(to)*.35f);
            want=mix(want,(mark-s.p)*.9f,join);
            float l=length(want); if(l>.42f) want=want*(.42f/l);
            V n; float gap=world.at(s.p,&n);
            if(gap<.62f) want=want+n*((.62f-gap)*.7f);
            V apart=s.p-o.p; float a=length(apart);
            if(a<1.15f) want=want+apart*((1.15f-a)*.6f/std::max(a,.05f));
            want.y+=.030f*sinf(ft*.8f+d.phase);
            s.v=s.v+(want-s.v)*(1-expf(-step*1.4f));
            s.p=s.p+s.v*step;
            // Face the way it is going, or its partner, turning slowly.
            float aim=d.yaw;
            float ahead=length(V{s.v.x,0,s.v.z});
            if(join>.05f) aim=atan2f(o.p.z-s.p.z,o.p.x-s.p.x);
            else if(ahead>.045f) aim=atan2f(s.v.z*.55f,s.v.x);
            float off=aim-d.yaw; off-=tau*floorf((off+pi)/tau);
            d.yaw+=std::clamp(off*.8f,-.62f,.62f)*step;
            float nod=.16f*sinf(ft*.37f+d.phase)+join*.30f*sinf(k*.92f+1.2f);
            d.pitch+=(nod-d.pitch)*(1-expf(-step*2));
            d.curl+=((.5f+.4f*sinf(ft*.23f+d.phase))*(1-join)+join*(-.6f)-d.curl)*(1-expf(-step*1.5f));
            s.fwd={cosf(d.yaw),0,sinf(d.yaw)};
        }
    }
    void hunt(double t) {
        if(!hunting && t>pass) {hunting=true; from=dice()<.5f?-1.f:1.f;}
        // In from the haze, down the middle of the jetty, and out through a bay.
        float k=float(t-pass);
        for(size_t i=0;i<hunters.size();++i) {
            Swimmer& s=hunters[i];
            float w=k-.55f*i;
            V to; float speed=1.25f;
            if(!hunting) {to=V{1.6f*sinf(t*.21f+i),-2.4f+.3f*sinf(i*2.f),12.6f+.9f*cosf(t*.21f+i*1.3f)}; speed=.55f;}
            else if(w<9) to={from*(.55f*sinf(s.p.z*.45f)+.3f*(i%2)),-2.35f-.25f*(i%3),s.p.z-2};
            else to={from*8,-2.6f,firstRow+bay*1.5f};
            if(hunting && s.p.z<-1.2f) to={from*4.5f,-2.5f,firstRow+bay*.5f};
            if(hunting && fabsf(s.p.x)>1.8f) to={from*(fabsf(s.p.x)+2),-2.6f,s.p.z+1.4f*float(fabsf(s.p.x)>3.2f)};
            V d=to-s.p;
            V want=unit(d)*std::min(speed,length(d)*1.5f+.2f);
            for(auto& o:hunters) if(&o!=&s) want=want+giveWay(s,o,.6f);
            for(auto& o:residents) want=want+giveWay(s,o.s,.55f);
            for(auto& o:dragons) want=want+giveWay(s,o.s,.62f);
            V lens=s.p-cam.pos; float l=length(lens);
            if(l<2.4f) want=want+lens*((2.4f-l)*1.2f/l);
            if(s.p.y>-.9f) want.y-=(s.p.y+.9f)*2;
            want=world.guide(s,want,step);
            s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
        }
        if(hunting && k>19) {
            hunting=false; pass=t+dice(33,66);
            // They have gone round through open water and come back up the far end.
        }
    }
    void advance() {
        const double t=simulated;
        const double ft=t;
        view(t,cam);
        const float calm=night>.5f?.8f:1.f;
        drift(t);
        hunt(t);
        for(auto& e:residents) {
            Swimmer& s=e.s;
            V want=e.wish(world,t,[&](const World::Feature& f) {
                V d=f.c-cam.pos;
                float z=dot(d,cam.fwd), x=fabsf(dot(d,cam.right));
                if(z<2.6f || z>(s.size>1?13.f:11.f)) return 0.f;
                float in=1-sat((x-cam.halfWidth(z)*.80f)/1.f);
                V to=f.c-s.p; float far=length(to)-f.r;
                float open=far>.5f && world.clear(s.p,unit(to),s.size*s.girth+.05f,far)<far*.9f?.25f:1.f;
                return in*open*(1.5f-z/11);
            })*calm;
            want=want+polite(s);
            for(auto& o:residents) if(&o!=&e) want=want+giveWay(s,o.s,.70f);
            for(auto& o:dragons) want=want+giveWay(s,o.s,.66f);
            for(auto& o:hunters) want=want+giveWay(s,o,.5f);
            want=world.guide(s,want,step);
            s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
        }
        along=fmodf(along+step*.62f*calm/std::max(run,.1f),float(trail.size()));
        const int many=scad.fish.size();
        // By night they gather in the pool of lamplight and circle there.
        const V pool={half<5?1.0f:1.75f,-2.15f,2.0f};
        scad.step(world,step,[&](Swimmer& s,size_t i) {
            float w=float(i)*2.39996f;
            V to=onTrail(along-lag(int(i),many))+V{.20f*cosf(w),.24f*sinf(w*1.3f)+.05f*sinf(ft*.6f+i*.35f),.20f*sinf(w)}-s.p;
            if(night>.5f && i%5!=0) {
                float a=ft*.42f+w, r=.55f+.62f*s.seed;
                to=pool+V{cosf(a)*r,.62f*sinf(w*1.7f)+.1f*sinf(ft*.5f+w),sinf(a)*r*.8f}-s.p;
            }
            float d=length(to);
            V go=to*(scad.speed*std::min(1.8f,std::max(0.f,d-.10f)*1.8f)/std::max(d,.05f));
            for(auto& h:hunters) {
                V e=s.p-h.p-h.v*.25f; float l=length(e);
                if(l<1.7f) {
                    V aside=e-h.fwd*(dot(e,h.fwd)*.75f);
                    go=go+unit(aside)*((1-l/1.7f)*3.2f);
                    if(l<1.15f) s.startle(.9f);
                }
            }
            for(auto& r:residents) if(r.s.size>.62f) go=go+giveWay(s,r.s,.55f);
            for(auto& o:dragons) go=go+giveWay(s,o.s,.62f);
            return go+polite(s);
        });
        simulated+=step;
    }
};

class Scene {
    Pier pier;
    Pipeline pipe;
    FrameUniforms frame;
    ShadowMap shadow;
    FishKit kit;
    Water water;
    Shader wood,cast;
    GLuint vao=0;
    Batch timber{},weed{},bed{},dragon{};
    std::vector<const Swimmer*> order;
    float night=0,target=0;
    double previous=0;
    static constexpr float lived=8;
    void showDragons(const Shader& s,double t,float ahead) {
        for(auto& d:pier.dragons) {
            V p=d.s.p+d.s.v*ahead;
            const float pose[8]={p.x,p.y,p.z,d.s.size,d.yaw,d.pitch,d.phase,d.curl};
            glUniform4fv(s.loc("pose[0]"),2,pose);
            dragon.draw();
        }
        (void)t;
    }
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        shadow.init(1536);
        water.sunAir=unit({.40f,.84f,-.38f});
        // Everything lit by the sun is lit through the deck.
        std::string env=std::string(palette)+waterEnv;
        auto swap=[&](const std::string& a,const std::string& b) {
            size_t at=env.find(a);
            if(at==std::string::npos) throw std::runtime_error("water.hpp has changed under the jetty.");
            env.replace(at,a.size(),b);
        };
        swap("vec3 sunLight(vec3 p) {",std::string(deckGLSL)+"vec3 sunLight(vec3 p) {");
        swap("return lightColor()*T*max(","return lightColor()*T*deckLight(p)*max(");
        swap("return a*fade*nightTint();","return a*fade*nightTint()*deckShade(p);");
        swap("vec3 extraLight(vec3 p,vec3 n) {return vec3(0.);}","vec3 extraLight(vec3 p,vec3 n) {return lampLight(p,n);}");
        water.env=env;
        water.background.build(env.c_str(),"",fullscreenVS,surfaceFS,"deck and surface");
        water.snow.build(env.c_str(),"",waterSnowVS,waterSnowFS,"particles");
        water.volume.build(env.c_str(),"",fullscreenVS,sheetsFS,"sheets of light");
        kit.init(species(),env.c_str(),paint);
        wood.build(env.c_str(),"",pierVS,pierFS,"jetty");
        cast.build(env.c_str(),"#define SHADOW_PASS",pierVS,pierFS,"jetty shadow");
        pier.layout(float(w)/h);
        {
            Builder b(pier.world);
            b.build(pier.half);
            Camera c=pier.cam; pier.view(0,c);
            timber=b.nearFirst(c.pos);
            weed={timber.count,b.blades};
            int first=b.indices.size();
            b.bed(pier.half);
            bed={first,int(b.indices.size())-first};
            b.occlude();
            dragon=b.dragon();
            vao=b.upload();
#ifdef REEF_TEST
            fprintf(stderr,"Jetty: %zu vertices, %zu triangles, of which %d weed and %d a seadragon\n",b.vertices.size(),b.indices.size()/3,weed.count/3,dragon.count/3);
#endif
        }
        pier.view(0,pier.cam);
        pier.populate();
        while(pier.simulated<lived) pier.advance(); // let the scad string out
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
#ifdef __GLIBC__
        malloc_trim(0);
#endif
#ifdef REEF_TEST
        routes("Jetty",pier.world,pier.cam,Pier::step,[&]{pier.advance();},[&](double){pier.view(pier.simulated,pier.cam);},[&](auto f) {
            for(auto& r:pier.residents) f(r.s);
            for(auto& s:pier.scad.fish) f(s);
            for(auto& s:pier.hunters) f(s);
            for(auto& d:pier.dragons) f(d.s);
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
        t+=lived;
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        pier.night=night;
#ifdef REEF_TEST
        const double most=1e9; // captures ask for any moment
#else
        const double most=30;
#endif
        if(t-pier.simulated>most) pier.simulated=t-most;
        while(pier.simulated+Pier::step<=t) pier.advance();
        const float ahead=float(t-pier.simulated);
        Camera& cam=pier.cam;
        pier.view(t,cam);
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            int k=atoi(e), n=pier.residents.size();
            if(k<0) {const Swimmer& s=pier.dragons[-k-1].s; cam.look(s.p+V{s.fwd.z*1.1f,.10f,-1.45f},s.p);}
            else {
                const Swimmer& s=k<n?pier.residents[k].s:k==n?pier.scad.fish[10]:pier.hunters[0];
                V side=unit(cross(s.fwd,{0,1,0}));
                if(side.z<0) side=neg(side);
                cam.look(s.p-side*(s.size*1.6f)+V{0,s.size*.15f,0},s.p);
            }
        }
#endif
        V sun=water.sunWater();
        shadow.aim(sun,{0,-2.2f,3.2f},std::clamp(pier.half*1.35f,7.f,18.f),8.5f,14);
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(sun,0,shadow.mat);
        frame.user(0,water.sunAir,0);
        for(int i=0;i<6;++i) {
            const Swimmer& s=i<3?pier.residents[i].s:i<5?pier.dragons[i-3].s:pier.scad.fish[0];
            frame.user(1+i,s.p-s.fwd*(s.size*.3f),.25f+s.size*.6f);
        }
        water.drift(frame,t,.9f);
        frame.upload();
        kit.begin(cam,pipe.H);
        // Nearest first, so that fish behind others cost next to nothing.
        order.clear();
        for(auto& r:pier.residents) order.push_back(&r.s);
        for(auto& s:pier.hunters) order.push_back(&s);
        for(auto& s:pier.scad.fish) order.push_back(&s);
        std::sort(order.begin(),order.end(),[&](auto* a,auto* b) {return dot(a->p-b->p,cam.fwd)<0;});
        for(auto* s:order) kit.add(s->species,s->instance(ahead));
        kit.upload();

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            cast.use();
            glBindVertexArray(vao);
            timber.draw(); weed.draw();
        }
        shadow.beginDynamic();
        kit.draw(true);
        cast.use();
        glBindVertexArray(vao);
        showDragons(cast,t,ahead);
        GPU_MARK("shadow");
        pipe.beginScene();
        kit.draw(false);
        wood.use();
        glBindVertexArray(vao);
        showDragons(wood,t,ahead);
        GPU_MARK("fish");
        glEnable(GL_CULL_FACE);
        timber.draw();
        glDisable(GL_CULL_FACE);
        GPU_MARK("timber");
        weed.draw();
        GPU_MARK("weed");
        bed.draw();
        GPU_MARK("bed");
        water.drawBackground(pipe);
        GPU_MARK("surface");
        water.drawParticles(pipe,2200,night>0?220:0);
        GPU_MARK("particles");
        water.drawShafts(pipe,shadow);
        GPU_MARK("sheets");
        Grade g;
        g.exposure=exposure(1.08f,4.6f,night);
        g.bloom=lerpf(.07f,.12f,night);
        g.vignette=.24f;
        g.saturation=lerpf(1.20f,1.02f,night);
        g.contrast=1.12f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace jetty
using jetty::Scene;
