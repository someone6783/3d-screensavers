#pragma once
// The deep sea on the continental slope. In the twilight zone (day) the
// last trace of blue daylight filters down; in the midnight zone (night)
// only living light remains. Anglerfish dangle glowing lures over the silt,
// viperfish and hatchetfish cruise past, lanternfish flash, and jellies
// pulse in the dark while marine snow drifts down through it all.
#include "fishkit.hpp"

namespace abyss {

constexpr int maxLights=24;
struct LightBlock {
    float pos[maxLights][4];   // xyz, radius of the glowing organ
    float color[maxLights][4]; // rgb intensity, reach in metres
    float info[4];             // count
};

constexpr auto env=R"glsl(
#define MAX_LIGHTS 24
layout(std140) uniform Lights {
    vec4 lightPos[MAX_LIGHTS];
    vec4 lightColor[MAX_LIGHTS];
    vec4 lightInfo;
};
const vec3 SIGMA=vec3(.32,.085,.055);
const float FOCUS=5.5;
float sq(float x) {return x*x;}
// Radiance of the water: the last daylight overhead in the twilight zone,
// practically black at midnight.
vec3 waterTint(vec3 d,float y) {
    float u=d.y;
    vec3 day=mix(vec3(.0003,.0025,.007),vec3(.003,.02,.055),pow(sat(u*.5+.5),2.4));
    day+=vec3(.002,.016,.045)*pow(sat(u),5.);
    vec3 night=vec3(.00008,.0003,.0007)*(.7+.3*u);
    return mix(day,night,NIGHT);
}
vec3 sunLight(vec3 p) {return vec3(.004,.028,.08)*(1.-NIGHT);}
vec3 ambientLight(vec3 n,vec3 p) {
    vec3 day=mix(vec3(.0005,.003,.008),vec3(.002,.014,.04),n.y*.5+.5);
    return mix(day,vec3(.0003,.0007,.0013)*(n.y*.3+.7),NIGHT);
}
vec3 envRadiance(vec3 d,vec3 p) {return waterTint(d,p.y)*1.3;}
vec3 fog(vec3 c,vec3 p) {
    vec3 d=p-camPos.xyz;
    float t=length(d);
    vec3 T=exp(-SIGMA*t);
    return c*T+waterTint(d/t,camPos.y)*(1.-T);
}
// Irradiance at p from glowing source i, and the direction towards it.
vec3 glowAt(int i,vec3 p,out vec3 l) {
    vec3 d=lightPos[i].xyz-p;
    float r2=dot(d,d), reach=lightColor[i].w;
    l=d*inversesqrt(max(r2,1e-8));
    if(r2>reach*reach) return vec3(0.);
    float core=lightPos[i].w;
    return lightColor[i].rgb/(r2+core*core)*sq(1.-r2/(reach*reach))*exp(-SIGMA*sqrt(r2));
}
vec3 extraLight(vec3 p,vec3 n) {
    vec3 s=vec3(0.);
    int count=int(lightInfo.x);
    for(int i=0;i<count;++i) {
        vec3 l;
        vec3 e=glowAt(i,p,l);
        s+=e*max(dot(n,l)*.85+.15,0.);
    }
    return s;
}
vec3 omniLight(vec3 p) {
    vec3 s=vec3(0.);
    int count=int(lightInfo.x);
    for(int i=0;i<count;++i) {vec3 l; s+=glowAt(i,p,l);}
    return s;
}
// The three together, for surfaces that need them all.
void livingLight(vec3 p,vec3 n,vec3 v,float r,out vec3 diffuse,out vec3 all,out vec3 gloss) {
    diffuse=all=gloss=vec3(0.);
    float a=max(r*r,.02), a2=a*a;
    int count=int(lightInfo.x);
    for(int i=0;i<count;++i) {
        vec3 l;
        vec3 e=glowAt(i,p,l);
        if(e.b<=0.) continue;
        float ndl=dot(n,l);
        all+=e;
        diffuse+=e*max(ndl*.85+.15,0.);
        if(ndl<=0. || r>.8) continue;
        float nh=max(dot(n,normalize(l+v)),0.);
        gloss+=e*min(a2/(PI*sq(nh*nh*(a2-1.)+1.)),80.)*ndl*.25;
    }
}
vec3 extraSpecular(vec3 p,vec3 n,vec3 v,float r) {
    vec3 s=vec3(0.);
    float a=max(r*r,.02), a2=a*a;
    int count=int(lightInfo.x);
    for(int i=0;i<count;++i) {
        vec3 l;
        vec3 e=glowAt(i,p,l);
        float ndl=dot(n,l);
        if(ndl<=0.) continue;
        float nh=max(dot(n,normalize(l+v)),0.);
        s+=e*min(a2/(PI*sq(nh*nh*(a2-1.)+1.)),80.)*ndl*.25;
    }
    return s;
}
)glsl";

constexpr auto backgroundFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    pixel=vec4(waterTint(viewRay(uv*2.-1.),camPos.y),1.);
}
)glsl";

// Light scattered towards the eye by the water around each glowing source,
// integrated analytically along the view ray up to the first surface.
constexpr auto glowFS=R"glsl(
uniform sampler2DMS depthTex;
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 d=viewRay(uv*2.-1.);
    float z=texelFetch(depthTex,ivec2(uv*textureSize(depthTex)),0).r;
    float n=clipInfo.x, f=clipInfo.y;
    float lin=2.*n*f/(f+n-(z*2.-1.)*(f-n));
    float dist=z>=1.?f:lin/max(dot(d,camFwd.xyz),.05);
    vec3 acc=vec3(0.);
    int count=int(lightInfo.x);
    for(int i=0;i<count;++i) {
        vec3 c=lightPos[i].xyz-camPos.xyz;
        float t0=dot(c,d);
        float h=sqrt(max(dot(c,c)-t0*t0,0.))+lightPos[i].w*.7;
        float a=atan((dist-t0)/h)-atan(-t0/h);
        acc+=lightColor[i].rgb*(a/h)*exp(-SIGMA*(max(t0,0.)+h));
    }
    pixel=vec4(acc*.06,1.);
}
)glsl";

// Marine snow: flakes of detritus that wrap around the camera, lit by the
// living lights, with a shallow depth of field close to the lens.
constexpr auto snowVS=R"glsl(
out vec2 vQuad;
out vec3 vColor;
out float vDisc;
void main() {
    vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    vQuad=q;
    float id=float(gl_InstanceID);
    vec3 h=vec3(hash11(id*.731+.13),hash11(id*1.37+.71),hash11(id*.293+.37));
    float h4=hash11(id*2.11+.5);
    const vec3 box=vec3(22.,12.,22.);
    vec3 drift=loops(vec3(.010,-.028,.004)*(.6+.8*h4),box)*TIME
              +vec3(sin(TIME*.19+id),.5*sin(TIME*.13+id*.7),cos(TIME*.15+id*1.3))*.04;
    vec3 p=camPos.xyz+mod(h*box+drift-camPos.xyz+box*.5,box)-box*.5;
    float dist=length(p-camPos.xyz);
    float size=.0012+.006*pow(h4,5.);
    float coc=.014*abs(dist-FOCUS)/max(dist,.1);
    float px=dist*TANFOV*2./clipInfo.w;
    float r=max(size+coc,px*1.25);
    float energy=size*size/(r*r);
    vec3 lit=omniLight(p)*.7+ambientLight(vec3(0,1,0),p)*.6+sunLight(p)*.1;
    vColor=lit*energy*exp(-SIGMA*dist)*vec3(.95,.97,1.);
    vDisc=sat(coc/r*1.5);
    gl_Position=viewProj*vec4(p+(camRight.xyz*q.x+camUp.xyz*q.y)*r,1.);
}
)glsl";
constexpr auto snowFS=R"glsl(
in vec2 vQuad;
in vec3 vColor;
in float vDisc;
out vec4 pixel;
void main() {
    float d2=dot(vQuad,vQuad);
    if(d2>1.) discard;
    float disc=smoothstep(1.,.8,sqrt(d2))*(.75+.25*d2)*.45;
    pixel=vec4(vColor*mix(exp(-d2*3.5),disc,vDisc),0.);
}
)glsl";

// The sea floor and its fauna. Materials: 0 silt, 1 rock, 2 glass sponge,
// 3 sea pen stalk, 4 sea pen polyps, 5 brittle star, 6 sea pig, 7 bamboo coral.
constexpr auto floorVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam;
out vec3 vWorld,vNormal,vColor;
out vec4 vParam;
flat out int vMat;
void main() {
    vec3 p=aPos;
    int m=int(aColor.w+.5);
    if(m==3 || m==4) {
        float w=aParam.x, ph=aParam.w;
        p.x+=sin(TIME*.31+ph*6.)*.09*w*w+sin(TIME*.83+ph*3.)*.012*w;
        p.z+=cos(TIME*.27+ph*5.)*.07*w*w;
    }
    vWorld=p; vNormal=aNormal; vColor=aColor.rgb; vParam=aParam; vMat=m;
    gl_Position=viewProj*vec4(p,1.);
}
)glsl";
constexpr auto floorFS=R"glsl(
in vec3 vWorld,vNormal,vColor;
in vec4 vParam;
flat in int vMat;
out vec4 fragColor;
vec3 silt(vec3 p,inout vec3 n) {
    float a=texture(noiseTex,p*.09).r, b=texture(noiseTex,p*.41+.3).g, c=texture(noiseTex,p*2.3).b;
    vec3 col=vec3(.40,.38,.34)*(.78+.3*a+.12*c);
    // Burrows, mounds and the meandering tracks of sea cucumbers.
    vec3 cl=cells(p.xz*1.6);
    float hole=smoothstep(.1,.04,cl.x)*step(.72,cl.y);
    float ring=smoothstep(.05,.0,abs(cl.x-.15))*step(.72,cl.y);
    col*=1.-.7*hole;
    col*=1.+.12*ring;
    float f=fbm3(vec3(p.xz*.13,1.7));
    float track=smoothstep(.014,.0,abs(f-.5))*smoothstep(.3,.6,b);
    col*=1.-.35*track;
    n=normalize(n+vec3(c-.5,0.,b-.5)*.25);
    return col;
}
void main() {
    vec3 n=normalize(vNormal);
    vec3 v=normalize(camPos.xyz-vWorld);
    vec3 albedo=vColor;
    float rough=.7, spec=.03, alpha=1., trans=0.;
    int m=vMat;
    if(m==0) {
        albedo=silt(vWorld,n);
        rough=.9;
    } else if(m==1) {
        vec4 a=texture(noiseTex,vWorld*.6), b=texture(noiseTex,vWorld*2.1+.4);
        albedo=vec3(.10,.095,.09)*(.7+.6*a.r);
        n=normalize(n+(b.rgb-.5)*.4);
        float crust=smoothstep(.66,.72,a.g*.6+b.b*.4);
        albedo=mix(albedo,vec3(.6,.58,.52),crust*.8);
        float dust=smoothstep(.3,.9,n.y);
        albedo=mix(albedo,vec3(.38,.36,.32),dust*.6);
        rough=.75;
    } else if(m==2) {
        // Venus' flower basket: a lattice of glassy spicules.
        float u=vParam.z*28., t=vParam.y*22.;
        vec2 g=abs(fract(vec2(u,t))-.5);
        vec2 w=fwidth(vec2(u,t))*1.2+.06;
        float diag=abs(fract((u+t)*.5)-.5);
        float lines=max(max(smoothstep(w.x,0.,.5-g.x),smoothstep(w.y,0.,.5-g.y)),
                        smoothstep(w.x*.7,0.,diag)*.7);
        alpha=max(lines,.08);
        albedo=vec3(.85,.84,.78);
        rough=.3; spec=.06; trans=.6;
    } else if(m==3) {
        albedo=vec3(.62,.52,.46); rough=.5; trans=.3;
    } else if(m==4) {
        albedo=vec3(.9,.78,.72); rough=.4; trans=.8;
    } else if(m==5 || m==6) {
        rough=.55; trans=m==6?.6:.2;
    } else if(m==7) {
        // Bamboo coral: white calcite joints between dark horny nodes.
        float node=smoothstep(.06,.03,abs(fract(vParam.y*vColor.r*14.)-.5)-.38);
        albedo=mix(vec3(.88,.86,.8),vec3(.08,.06,.05),node);
        rough=.35; spec=.05;
    } else if(m==8) {
        // Whale bone: pitted, stained at the seams, furred with pale bacteria.
        vec4 a=texture(noiseTex,vWorld*1.7), b=texture(noiseTex,vWorld*5.3+.2);
        albedo=mix(vec3(.50,.47,.38),vec3(.74,.71,.62),a.r)*(.72+.4*b.g);
        albedo=mix(albedo,vec3(.20,.15,.09),smoothstep(.55,.75,a.g)*.6);
        albedo=mix(albedo,vec3(.86,.86,.80),smoothstep(.55,.75,a.b)*smoothstep(.0,.7,n.y)*.7);
        n=normalize(n+(b.rgb-.5)*.45);
        rough=.6;
    }
    if(dot(n,v)<0. && m>=2) n=-n;
    vec3 L=sunDir.xyz;
    float ndl=dot(n,L);
    vec3 diffuse,all,gloss;
    livingLight(vWorld,n,v,rough,diffuse,all,gloss);
    vec3 light=sunLight(vWorld)*max(ndl,0.)+ambientLight(n,vWorld)+diffuse;
    vec3 col=albedo*light;
    if(trans>0.) col+=albedo*trans*(all*.35+sunLight(vWorld)*max(-ndl,0.)*.5);
    float fr=spec+(1.-spec)*pow(1.-max(dot(n,v),0.),5.);
    col+=gloss*fr*4.;
    col+=envRadiance(reflect(-v,n),vWorld)*fr*(1.-rough);
    fragColor=vec4(fog(col,vWorld),alpha);
}
)glsl";

// Jellies: a bell of revolution, inner organs and tentacles in one mesh per
// kind, animated by the contraction of the bell. Materials: 0 bell, 1 organ,
// 3 tentacle. Kinds: 0 Atolla, 1 Halitrephes, 2 comb jelly.
constexpr auto jellyVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam;
uniform vec4 jPos;  // xyz, size
uniform vec4 jUp;   // axis, contraction
uniform vec4 jSide; // side axis, seed
out vec3 vWorld,vNormal;
out vec4 vParam;
flat out int vMat;
void main() {
    vec3 p=aPos, n=aNormal;
    int m=int(aColor.w+.5);
    float c=jUp.w, seed=jSide.w;
    if(m<3) {
        float v=aParam.x;
        float k=1.-.2*c*v*v;
        p.xz*=k; p.y*=1.+.1*c-.06*c*v;
        n=normalize(vec3(n.x/k,n.y,n.z/k));
    } else {
        float t=aParam.z, len=aColor.r, s=aParam.w;
        p.xz*=mix(1.-.2*c,1.,t*.7);
        vec2 sway=vec2(sin(TIME*.55+s*6.+t*3.2),cos(TIME*.47+s*4.+t*2.7))*.22
                 +vec2(sin(TIME*1.3+s*9.+t*7.),cos(TIME*1.1+s*3.+t*6.))*.05;
        p.xz+=sway*t*t*len*.5;
        p.y+=c*t*len*.12;
    }
    vec3 fwd=normalize(cross(jSide.xyz,jUp.xyz));
    vWorld=jPos.xyz+(jSide.xyz*p.x+jUp.xyz*p.y+fwd*p.z)*jPos.w;
    vNormal=jSide.xyz*n.x+jUp.xyz*n.y+fwd*n.z;
    vParam=aParam;
    vMat=m;
    gl_Position=viewProj*vec4(vWorld,1.);
}
)glsl";
constexpr auto jellyFS=R"glsl(
uniform vec4 jInfo; // kind, glow, seed
uniform vec4 jPos;
// Light from every source except the jelly's own, which is inside it.
vec3 lightOthers(vec3 p,vec3 n) {
    vec3 s=vec3(0.);
    int count=int(lightInfo.x);
    for(int i=0;i<count;++i) {
        if(length(lightPos[i].xyz-jPos.xyz)<jPos.w*1.5) continue;
        vec3 l;
        vec3 e=glowAt(i,p,l);
        s+=e*max(dot(n,l)*.85+.15,0.);
    }
    return s;
}
in vec3 vWorld,vNormal;
in vec4 vParam;
flat in int vMat;
out vec4 fragColor;
void main() {
    vec3 n=normalize(vNormal), v=normalize(camPos.xyz-vWorld);
    if(dot(n,v)<0.) n=-n;
    float nv=max(dot(n,v),0.), rim=pow(1.-nv,2.5);
    int kind=int(jInfo.x+.5);
    float glow=jInfo.y, seed=jInfo.z;
    float vv=vParam.x, u=vParam.y;
    vec3 light=lightOthers(vWorld,n)+ambientLight(n,vWorld)*2.+sunLight(vWorld)*(.3+.7*max(n.y,0.));
    vec3 spec=vec3(0.);
    spec+=envRadiance(reflect(-v,n),vWorld)*(.04+.96*pow(1.-nv,5.));
    vec3 tissue=vec3(.8);
    float alpha=.2;
    vec3 emit=vec3(0.);
    if(vMat==3) {
        float t=vParam.z;
        if(kind==0) {tissue=vec3(.45,.05,.04); alpha=.85;}
        else {tissue=vec3(.85,.75,.65); alpha=.4*(1.-.5*t);}
        emit=vec3(.1,.4,1.)*glow*.05*(1.-t)*float(kind==0);
    } else if(kind==0) {
        // Atolla: deep red, clearer towards the rim, with a ring of blue
        // light chasing round the coronal groove.
        if(vMat==1) {tissue=vec3(.5,.02,.03); alpha=.92;}
        else {
            tissue=vec3(.55,.06,.05);
            alpha=mix(.3,.85,rim)*(.55+.45*smoothstep(1.,.45,vv));
            float lappet=smoothstep(.82,.95,vv);
            tissue=mix(tissue,vec3(.35,.04,.04),lappet);
        }
        float ring=exp(-sq((vv-.6)/.06))+.6*exp(-sq((vv-.9)/.05));
        float wheel=pow(.5+.5*cos(u*6.2832*3.-TIME*2.6+seed*6.),8.);
        emit+=vec3(.12,.45,1.)*ring*(wheel*.9+.03)*glow*2.2;
        // A hint of the red pigment, which no blue light can show.
        emit+=vec3(.05,.004,.003)*(vMat==1?2.:1.)*alpha;
    } else if(kind==1) {
        // Halitrephes: a clear bell with sixteen radial canals in yellow and
        // rose, like a firework.
        float cu=fract(u*16.), du=min(cu,1.-cu)*sin(vv*1.5+.05)*6.;
        float canal=smoothstep(.06,.02,du)*smoothstep(.04,.12,vv);
        float gonad=smoothstep(.12,.05,du)*exp(-sq((vv-.62)/.12));
        if(vMat==1) {tissue=vec3(1.,.55,.35); alpha=.5;}
        else {
            tissue=mix(vec3(.75,.85,.95),vec3(1.,.82,.3),canal);
            tissue=mix(tissue,vec3(1.,.35,.4),gonad);
            alpha=.07+.28*rim+.75*max(canal,gonad);
        }
        emit+=(vec3(1.,.7,.25)*canal+vec3(1.,.3,.4)*gonad)*glow*.35;
    } else {
        // Comb jelly: clear, with eight rows of beating comb plates that
        // diffract light into travelling rainbows.
        float cu=fract(u*8.), du=min(cu,1.-cu);
        float row=smoothstep(.055,.025,du)*smoothstep(.04,.14,vv)*smoothstep(.95,.82,vv);
        float id=floor(u*8.+.5);
        float beat=pow(.5+.5*sin(vv*85.-TIME*10.+id*1.7),3.);
        vec3 rainbow=thinFilm(vv*3.5-TIME*.8999866+u*2.+id*.3);
        if(vMat==1) {tissue=vec3(.9,.55,.35); alpha=.22;}
        else {tissue=vec3(.75,.82,.95); alpha=.05+.3*rim+.35*row;}
        float lum=dot(light,vec3(.3,.5,.2));
        emit+=rainbow*row*beat*(lum*20.+.012)+vec3(.15,.6,1.)*row*glow*.25;
    }
    vec3 col=(tissue*light+spec)*alpha+emit;
    col*=exp(-SIGMA*length(vWorld-camPos.xyz));
    fragColor=vec4(col,alpha);
}
)glsl";

constexpr auto paint=R"glsl(
// One row of round photophores along the body.
float photo(vec4 d,float s0,float s1,float n,float v0,float rs,float rv) {
    float t=(d.x-s0)/(s1-s0)*n;
    float i=clamp(floor(t),0.,n-1.);
    float c=s0+(i+.5)*(s1-s0)/n;
    return smoothstep(1.,.45,length(vec2((d.x-c)/rs,(d.y-v0)/rv)));
}
void paintBody(inout Skin k,vec3 lp,vec4 d,float seed) {
    float s=d.x, v=d.y, glow=vMisc.w;
    float m=fbm3(vec3(lp.xy*7.,seed*5.));
    if(vMat==10) {
        // Lure stalk, darkening to the root, translucent towards the esca.
        k.albedo=vec3(.05,.04,.04); k.rough=.6;
        k.emit=vec3(.3,.8,1.)*smoothstep(.8,1.,d.x)*glow*.4;
        return;
    }
    if(vMat==11) {
        // The esca, packed with luminous bacteria.
        k.albedo=vec3(.6,.7,.7); k.rough=.3;
        float spots=.75+.25*sin(d.y*40.)*sin(d.x*25.);
        k.emit=vec3(.45,.9,1.)*(.6+2.6*glow)*spots;
        return;
    }
    if(vMat==12) {k.albedo=vec3(.72,.7,.62); k.rough=.18; k.trans=.6; k.silver=.12; return;}
    if(species==0) {
        // Black seadevil: velvety black with pale lateral-line pores.
        k.albedo=vec3(.045,.036,.034)*(.8+.5*m);
        k.rough=.5;
        k.albedo*=1.-.7*mouthLine(lp,d,.16,.0,-.05,.012);
        vec3 c=cells(vec2(s*26.,v*5.)+seed);
        k.albedo+=vec3(.12,.11,.1)*smoothstep(.12,.05,c.x)*step(.8,c.y)*smoothstep(.1,.25,s);
    } else if(species==1) {
        // Viperfish: dark, with a metallic blue-green sheen over a pattern of
        // hexagons, and rows of blue photophores on the belly.
        k.albedo=vec3(.016,.02,.028)*(.8+.4*m);
        k.silver=.45; k.irid=.7; k.rough=.3; k.scale=.024;
        float ph=photo(d,.10,.80,34.,-.86,.0075,.11)+photo(d,.12,.62,24.,-.58,.0065,.1);
        ph+=smoothstep(.014,.007,length(vec2(s-.075,(v+.15)*.07)));
        k.albedo=mix(k.albedo,vec3(.3,.34,.4),min(ph,1.));
        k.emit=vec3(.15,.45,1.)*ph*(.5+1.6*glow);
        k.albedo*=1.-.6*mouthLine(lp,d,.09,.0,-.01,.006);
    } else if(species==2) {
        // Lanternfish: blue-black back, dusky silver flanks, photophores.
        vec3 back=vec3(.01,.015,.03), flank=vec3(.2,.22,.25);
        k.albedo=mix(flank,back,smoothstep(-.1,.5,v))*(.85+.3*m);
        k.silver=mix(.8,.2,smoothstep(-.2,.5,v)); k.irid=.35; k.scale=.03; k.rough=.3;
        float ph=photo(d,.10,.52,9.,-.84,.011,.13)+photo(d,.14,.44,6.,-.52,.01,.12)
                +photo(d,.55,.72,5.,-.68,.01,.15)+photo(d,.20,.30,2.,.05,.011,.14);
        k.albedo=mix(k.albedo,vec3(.4,.45,.5),min(ph,1.));
        k.emit=vec3(.2,.55,1.)*ph*(.35+3.*glow);
    } else {
        // Hatchetfish: mirror flanks, a dark back, ventral photophores.
        float back=smoothstep(.55,.75,v);
        k.albedo=mix(vec3(.55,.58,.62),vec3(.03,.03,.04),back);
        k.silver=mix(1.,.1,back); k.irid=.25; k.rough=.18;
        float ph=photo(d,.12,.46,12.,-.94,.008,.035)+photo(d,.5,.62,4.,-.85,.007,.1);
        k.emit=vec3(.2,.55,1.)*ph*(.5+1.6*glow);
    }
}
void paintFin(inout Skin k,int fin,vec3 lp,vec4 d,float seed) {
    float u=d.x, r=d.y;
    float ray=smoothstep(.42,.0,abs(fract(u*14.)-.5));
    float edge=1.-smoothstep(.82,1.,r-.06*ray);
    k.alpha=(.5+.35*ray)*edge; k.trans=.5; k.rough=.5;
    if(species==0) {k.albedo=vec3(.03,.025,.025); k.alpha=(.75+.2*ray)*edge;}
    else if(species==1) {k.albedo=vec3(.03,.035,.045); k.alpha*=.8;}
    else if(species==2) {k.albedo=vec3(.12,.13,.16); k.alpha*=.6;}
    else {k.albedo=vec3(.35,.38,.42); k.alpha*=.55; k.silver=.3;}
}
void eyePaint(inout Skin k,float r) {
    // A reflective tapetum makes deep-sea eyes shine back.
    k.silver=max(k.silver,.25*smoothstep(.5,.2,r));
}
)glsl";

inline std::vector<Spec> species() {
    std::vector<Spec> out(4);
    {
        Spec& s=out[0]; // Black seadevil
        s.body={{0,.07f,-.13f,.08f},{.04f,.17f,-.24f,.17f},{.12f,.27f,-.30f,.25f},{.25f,.31f,-.29f,.28f},
                {.40f,.27f,-.23f,.24f},{.52f,.18f,-.14f,.15f},{.62f,.09f,-.07f,.07f},{.70f,.06f,-.05f,.04f},
                {.74f,.055f,-.045f,.035f}};
        s.bodyEnd=.74f; s.nose=.018f; s.round=2.2f;
        s.dorsal2={.52f,.64f,.05f,.08f,.04f,.4f,.6f,1.1f};
        s.anal={.56f,.66f,.04f,.06f,.03f,.4f,.7f,1.1f};
        s.caudal={.30f,.22f,-.25f,1.5f,0};
        s.pectoral={.42f,-.04f,.09f,.05f,.6f,.15f};
        s.eyeS=.14f; s.eyeY=.19f; s.eyeR=.016f; s.iris={.15f,.15f,.18f}; s.pupil=.7f;
        s.lure=.42f; s.teeth=18; s.toothLength=.1f; s.mouth=.6f;
        s.waves=.55f; s.stiffness=3.2f; s.pivot=.42f; s.amplitude=.45f;
        s.rings=48; s.sides=32;
    }
    {
        Spec& s=out[1]; // Viperfish
        s.body={{0,.018f,-.026f,.016f},{.03f,.05f,-.055f,.03f},{.08f,.068f,-.068f,.038f},{.18f,.07f,-.068f,.036f},
                {.35f,.064f,-.06f,.032f},{.55f,.05f,-.046f,.026f},{.70f,.035f,-.03f,.018f},{.80f,.025f,-.021f,.012f},
                {.85f,.022f,-.019f,.011f}};
        s.bodyEnd=.85f; s.nose=.02f; s.keel=.15f;
        s.dorsal={.15f,.22f,.06f,.07f,.04f,.3f,.5f,.9f};
        s.adipose={.70f,.75f,.015f,.02f,.01f,.5f,.7f,1.f};
        s.anal={.70f,.80f,.03f,.04f,.02f,.3f,.6f,1.f};
        s.caudal={.16f,.12f,.45f,1.3f,0};
        s.pectoral={.12f,-.035f,.06f,.02f,.5f,.3f};
        s.pelvic={.40f,0,.05f,.015f,.3f,.5f};
        s.eyeS=.055f; s.eyeY=.02f; s.eyeR=.026f; s.iris={.3f,.35f,.4f}; s.pupil=.7f;
        s.lure=.28f; s.teeth=5; s.toothLength=.075f; s.mouth=.85f;
        s.waves=1.1f; s.stiffness=1.8f; s.pivot=.3f; s.amplitude=.8f;
        s.rings=56; s.sides=20;
    }
    {
        Spec& s=out[2]; // Lanternfish
        s.body={{0,.025f,-.02f,.018f},{.04f,.075f,-.065f,.04f},{.10f,.10f,-.09f,.052f},{.25f,.105f,-.095f,.054f},
                {.45f,.085f,-.075f,.045f},{.60f,.058f,-.048f,.032f},{.72f,.04f,-.034f,.021f},{.78f,.036f,-.031f,.018f}};
        s.bodyEnd=.78f; s.nose=.05f;
        s.dorsal={.33f,.48f,.06f,.07f,.03f,.3f,.6f,1.f};
        s.adipose={.63f,.67f,.015f,.02f,.01f,.5f,.7f,1.f};
        s.anal={.48f,.64f,.04f,.05f,.03f,.3f,.7f,1.f};
        s.caudal={.24f,.17f,.45f,1.2f,0};
        s.pectoral={.17f,-.03f,.08f,.02f,.5f,.3f};
        s.pelvic={.30f,0,.05f,.015f,.3f,.5f};
        s.eyeS=.075f; s.eyeY=.02f; s.eyeR=.042f; s.iris={.6f,.65f,.7f}; s.pupil=.72f;
        s.waves=.9f; s.stiffness=2.2f; s.pivot=.37f;
        s.rings=20; s.sides=12; s.detail=0;
    }
    {
        Spec& s=out[3]; // Hatchetfish
        s.body={{0,.03f,-.035f,.012f},{.04f,.11f,-.13f,.02f},{.12f,.16f,-.26f,.026f},{.24f,.17f,-.32f,.028f},
                {.36f,.16f,-.29f,.026f},{.46f,.11f,-.17f,.02f},{.54f,.055f,-.055f,.014f},{.64f,.042f,-.036f,.01f},
                {.70f,.04f,-.032f,.009f}};
        s.bodyEnd=.70f; s.nose=.03f; s.keel=.55f;
        s.dorsal={.40f,.48f,.04f,.05f,.03f,.3f,.5f,1.f};
        s.anal={.50f,.58f,.03f,.04f,.02f,.3f,.6f,1.f};
        s.caudal={.22f,.15f,.4f,1.2f,0};
        s.pectoral={.20f,-.1f,.09f,.02f,.4f,.3f};
        s.eyeS=.09f; s.eyeY=.11f; s.eyeR=.045f; s.iris={.75f,.8f,.85f}; s.pupil=.65f;
        s.waves=.9f; s.stiffness=2.5f; s.pivot=.37f;
        s.rings=28; s.sides=18;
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
// Silt over a gentle swell, rising into the continental slope far ahead.
inline float seabed(float x,float z) {
    float h=.35f*(vnoise(x*.13f,z*.13f,3)-.5f)+.08f*(vnoise(x*.7f,z*.7f,8)-.5f);
    h+=7.f*ease((z-15)/24.f)+2.f*ease((z-10)/14.f)*vnoise(x*.09f,z*.09f,4);
    return h;
}

struct Rock {V c; float r;};

struct Seabed: PropMesh {
    Random rnd{4242};
    std::vector<Rock> rocks;
    static bool cameraZone(float x,float z) {return fabsf(x)<4.5f && z<.5f;}
    // Kept clear for the whale fall.
    static bool whale(float x,float z) {return fabsf(x-.2f)<4.3f && fabsf(z-6.f)<1.6f;}
    float top(float x,float z) const {
        float y=seabed(x,z);
        for(auto& b:rocks) {
            float dx=x-b.c.x, dz=z-b.c.z, d2=dx*dx+dz*dz;
            if(d2<b.r*b.r*.7f) y=std::max(y,b.c.y+b.r*.55f*sqrtf(1-d2/(b.r*b.r)));
        }
        return y;
    }
    void terrain() {
        const int rows=150, cols=220;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=i/float(rows);
            float z=-9+56*powf(t,1.3f), x=-40+80.f*j/cols;
            float y=seabed(x,z), e=.05f;
            V n=unit({seabed(x-e,z)-seabed(x+e,z),2*e,seabed(x,z-e)-seabed(x,z+e)});
            add({x,y,z},n,{0,0,0},0);
        }
    }
    void outcrops() {
        auto pile=[&](V at,int n,float spread,float big) {
            for(int k=0;k<n;++k) {
                float x=at.x+rnd(-spread,spread), z=at.z+rnd(-spread,spread)*.7f;
                if(cameraZone(x,z)) continue;
                float r=big*rnd(.35f,1.f);
                V c={x,seabed(x,z)-r*.25f,z};
                boulder(c,{r*rnd(.9f,1.3f),r*rnd(.8f,1.1f),r*rnd(.8f,1.2f)},{1,1,1},1,rnd,r>.8f?20:13,.7f,6+int(rnd()*4));
                rocks.push_back({c,r});
            }
        };
        pile({-6.5f,0,9},7,2.2f,1.5f);
        pile({7,0,13},6,2.4f,1.8f);
        pile({-1,0,19},5,3.f,2.2f);
        pile({-3.4f,0,3.6f},4,.7f,.62f);
        pile({3.7f,0,4.2f},4,.8f,.7f);
        for(int k=0;k<40;++k) {
            float x=rnd(-16,16), z=rnd(1,22);
            if(cameraZone(x,z) || whale(x,z)) continue;
            float r=rnd(.08f,.35f);
            V c={x,seabed(x,z)-r*.3f,z};
            boulder(c,{r,r*.7f,r*.9f},{1,1,1},1,rnd,7,.8f,5);
        }
    }
    // The skeleton of a whale that sank long ago. The ribs still stand, an open
    // cage that fish swim through.
    struct Rod {V a,b; float r;};
    std::vector<Rod> bones;
    void whaleFall(V at,float yaw) {
        V f={cosf(yaw),0,sinf(yaw)}, side={-sinf(yaw),0,cosf(yaw)};
        const V color={1,1,1};
        auto ground=[&](V p) {return V{p.x,seabed(p.x,p.z),p.z};};
        auto rod=[&](V a,V ctrl,V b,float r0,float r1,int rows,int sides) {
            tube(a,ctrl,b,[r0,r1](float t) {return lerpf(r0,r1,t)*(1+.12f*sinf(t*9));},rows,sides,color,8);
            V was=a;
            for(int i=1;i<=5;++i) {
                float t=i/5.f;
                V p=a*((1-t)*(1-t))+ctrl*(2*t*(1-t))+b*(t*t);
                bones.push_back({was,p,std::max(r0,.04f)});
                was=p;
            }
        };
        // The backbone runs from the skull, over the ribs, down to the silt.
        auto spine=[&](float u) {
            V p=ground(at+f*(2.2f-5.4f*u)+side*(.35f*sinf(u*4)));
            p.y+=1.12f*(1-ease((u-.42f)/.5f))*(.82f+.18f*sinf(u*7+1))+.05f;
            return p;
        };
        V before=spine(0);
        for(int k=0;k<30;++k) {
            float u=k/29.f, r=lerpf(.15f,.055f,ease((u-.2f)/.8f));
            V p=spine(u);
            boulder(p,{r*.62f,r,r},color,8,rnd,6,.7f);
            tube(p,p+V{0,r*1.3f,0}-f*(r*.5f),p+V{0,r*2.4f,0}-f*(r*1.4f),[r](float t) {return r*.22f*(1-.6f*t);},4,5,color,8);
            if(k) bones.push_back({before,p,r});
            before=p;
        }
        for(int k=0;k<11;++k) for(float sd:{-1.f,1.f}) {
            float u=.07f+.036f*k;
            if(rnd()<.13f) continue; // a few have fallen
            V p=spine(u);
            float w=(.55f+.55f*sinf(pi*(.18f+.075f*k)))*rnd(.92f,1.08f);
            V foot=ground(p+side*(sd*w*.92f)-f*rnd(.05f,.3f));
            foot.y+=rnd()<.3f?rnd(.15f,.4f):-.04f; // some are broken short
            rod(p+side*(sd*.08f),p+side*(sd*w*1.45f)+V{0,.10f,0},foot,.052f,.03f,14,7);
        }
        for(int k=0;k<3;++k) {
            V p=ground(at+f*rnd(-1.5f,1.5f)+side*(rnd()<.5f?-1.7f:1.7f));
            V d=unit(f*rnd(-1,1)+side*rnd(-1,1));
            rod(p+V{0,.03f,0},p+d*.45f+cross(d,{0,1,0})*.3f+V{0,.05f,0},p+d*.9f+V{0,.02f,0},.045f,.025f,10,6);
        }
        // Skull and the long arches of the lower jaw.
        V head=ground(at+f*3.f); head.y+=.34f;
        boulder(head,{.62f,.40f,.52f},color,8,rnd,16,.8f,5);
        V beak=ground(at+f*4.1f); beak.y+=.17f;
        rod(head+f*.3f+V{0,.05f,0},mix(head,beak,.6f)+V{0,.16f,0},beak,.26f,.07f,14,9);
        for(float sd:{-1.f,1.f}) {
            V a=ground(at+f*2.75f+side*(sd*.62f)), b=ground(at+f*4.4f+side*(sd*.12f));
            a.y+=.1f; b.y+=.07f;
            rod(a,mix(a,b,.5f)+side*(sd*.42f)+V{0,.1f,0},b,.085f,.05f,16,8);
        }
        rocks.push_back({head,.55f});
    }
    void glassSponge(V base,float h,float r) {
        int rows=26, cols=30;
        float lean=rnd(-.08f,.08f), ph=rnd(0,tau);
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=i/float(rows), u=j/float(cols), a=tau*u;
            float rad=r*(.35f+.65f*sinf(.25f+t*2.6f)*.9f+.25f*t)*(1+.04f*sinf(a*3+ph));
            V c=base+V{lean*t*h,t*h,0};
            V d={cosf(a),0,sinf(a)};
            V n=unit(d+V{0,-.25f*cosf(.25f+t*2.6f),0});
            add(c+d*rad,n,{0,0,0},2,0,t,u,0);
        }
        // The sieve plate across the top.
        unsigned c0=vertices.size();
        V top=base+V{lean*h,h,0};
        float rt=r*(.35f+.65f*sinf(.25f+2.6f)*.9f+.25f);
        add(top,{0,1,0},{0,0,0},2,0,1,0,0);
        for(int j=0;j<=cols;++j) {
            float a=tau*j/cols;
            add(top+V{cosf(a)*rt,0,sinf(a)*rt},{0,1,0},{0,0,0},2,0,1.f-.04f*j/cols,j/float(cols)*.5f,0);
        }
        for(int j=0;j<cols;++j) indices.insert(indices.end(),{c0,c0+1+j,c0+2+j});
        // Rooting tuft.
        for(int k=0;k<8;++k) {
            float a=k*.8f+ph;
            V e=base+V{cosf(a)*r*.6f,-.02f,sinf(a)*r*.6f};
            tube(base+V{0,.04f,0},base+V{cosf(a)*r*.3f,.0f,sinf(a)*r*.3f},e,[](float t){return .003f*(1-.6f*t);},4,3,{0,0,0},2,0,0,0);
        }
    }
    void seaPen(V base,float h) {
        float ph=rnd(0,tau);
        V lean={rnd(-.15f,.15f),0,rnd(-.15f,.15f)};
        V tip=base+V{0,h,0}+lean*h;
        tube(base,base+V{0,h*.5f,0}+lean*(h*.2f),tip,[](float t){return .0055f*(1-.4f*t);},
             int(h*14)+6,5,{0,0,0},3,0,1,ph);
        // The crown of feeding polyps.
        for(int k=0;k<7;++k) {
            float a=k*tau/7+rnd(-.2f,.2f);
            V out=V{cosf(a),0,sinf(a)};
            V end=tip+out*.07f+V{0,-.04f,0};
            tube(tip,tip+out*.04f+V{0,.02f,0},end,[](float t){return .012f*sinf(pi*std::min(1.f,.15f+t))+.002f;},
                 6,6,{0,0,0},4,1,1,ph);
            for(int f=0;f<8;++f) {
                float b=f*tau/8;
                V dir=unit(out*.6f+V{cosf(b),.2f+sinf(b)*.5f,sinf(b)}*.7f);
                tube(end,end+dir*.025f,end+dir*.05f+V{0,-.01f,0},[](float t){return .0016f*(1-.7f*t);},
                     3,3,{0,0,0},4,1,1,ph);
            }
        }
    }
    void brittleStar(V p) {
        V color={.72f,.52f,.40f};
        float rot=rnd(0,tau), s=rnd(.7f,1.2f);
        boulder(p+V{0,.006f*s,0},V{.018f,.007f,.018f}*s,color,5,rnd,5,0);
        for(int k=0;k<5;++k) {
            float a=rot+k*tau/5, bend=rnd(-.9f,.9f);
            V d={cosf(a),0,sinf(a)}, side={-sinf(a),0,cosf(a)};
            V ctrl=p+d*(.07f*s)+side*(bend*.04f*s)+V{0,.008f,0};
            V end=p+d*(.13f*s)+side*(bend*.09f*s)+V{0,.004f,0};
            tube(p+V{0,.006f*s,0}+d*.012f*s,ctrl,end,[s](float t){return .0045f*s*(1-.8f*t);},10,4,color,5);
        }
    }
    void seaPig(V p,float yaw) {
        V color={.82f,.62f,.62f};
        V f={cosf(yaw),0,sinf(yaw)}, side={-sinf(yaw),0,cosf(yaw)};
        float L=rnd(.1f,.15f);
        for(int i=0;i<=10;++i) for(int j=0;j<=12;++j) {
            cell(i,j,10,12);
            float t=i/10.f, a=tau*j/12;
            float r=L*.32f*powf(sinf(pi*std::clamp(t,.02f,.98f)),.6f);
            V c=p+f*(L*(t-.5f))+V{0,L*.22f,0};
            V d=side*cosf(a)+V{0,sinf(a)*.8f,0};
            V q=c+d*r; q.y=std::max(q.y,p.y+.004f);
            add(q,d,color,6);
        }
        for(int k=0;k<6;++k) for(float sd:{-1.f,1.f}) {
            V root=p+f*(L*(k/5.f-.5f)*.8f)+side*(sd*L*.22f)+V{0,L*.1f,0};
            V foot=root+side*(sd*L*.12f)+V{0,-L*.11f,0};
            tube(root,mix(root,foot,.5f)+side*(sd*.01f),foot,[L](float t){return L*.04f*(1-.5f*t);},4,4,color,6);
        }
        for(int k=0;k<2;++k) {
            V root=p+f*(L*(.25f+k*.1f))+V{0,L*.36f,0}+side*((k?1:-1)*L*.05f);
            tube(root,root+V{0,L*.25f,0}+f*(L*.08f),root+V{0,L*.42f,0}+f*(L*.22f),
                 [L](float t){return L*.03f*(1-.7f*t);},6,4,color,6);
        }
    }
    void branch(V a,V dir,float len,float r,int depth) {
        V side=unit(cross(dir,fabsf(dir.y)<.9f?V{0,1,0}:V{1,0,0}));
        V b=a+dir*len+side*(len*rnd(-.12f,.12f));
        tube(a,mix(a,b,.5f)+side*(len*rnd(-.06f,.06f)),b,[r](float t){return r*(1-.35f*t);},
             std::max(3,int(len*30)),5,{len,0,0},7);
        if(depth<=0) return;
        int kids=depth>2?2:2+int(rnd()*2);
        for(int k=0;k<kids;++k) {
            V nd=unit(dir+rotate(side,dir,rnd(0,tau))*rnd(.4f,.9f)+V{0,.25f,0});
            branch(mix(a,b,rnd(.55f,1.f)),nd,len*rnd(.55f,.8f),r*.65f,depth-1);
        }
    }
    void fauna() {
        // Glass sponges stand on the rocks; sea pens and brittle stars on the silt.
        for(int k=0;k<9;++k) {
            float x=rnd(-12,12), z=rnd(3,18);
            if(cameraZone(x,z)) continue;
            glassSponge({x,top(x,z)-.03f,z},rnd(.3f,.6f),rnd(.06f,.1f));
        }
        for(int k=0;k<34;++k) {
            float x=rnd(-14,14), z=rnd(1.5f,20);
            if(cameraZone(x,z)) continue;
            seaPen({x,seabed(x,z)-.02f,z},rnd(.6f,1.4f));
        }
        for(int k=0;k<180;++k) {
            float x=rnd(-12,12), z=rnd(0,16);
            if(cameraZone(x,z)) continue;
            brittleStar({x,top(x,z),z});
        }
        for(int k=0;k<5;++k) {
            float x=rnd(-4,5), z=rnd(2.5f,9);
            if(cameraZone(x,z)) continue;
            seaPig({x,seabed(x,z),z},rnd(0,tau));
        }
        for(size_t k=0;k<rocks.size() && k<14;k+=2) {
            auto& r=rocks[k];
            V at={r.c.x,0,r.c.z}; at.y=top(at.x,at.z)-.03f;
            branch(at,unit(V{rnd(-.2f,.2f),1,rnd(-.2f,.2f)}),rnd(.25f,.4f),.012f,3);
        }
    }
};

// Jelly meshes, one per kind.
struct JellyMesh: PropMesh {
    template<class F> void dome(F profile,int rows,int cols,float mat,float v1=1) {
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float v=v1*i/float(rows), u=j/float(cols), e=.002f;
            V p=profile(v,u);
            V n=cross(profile(v,u+e)-profile(v,u-e),profile(std::min(v+e,1.f),u)-profile(std::max(v-e,0.f),u));
            if(length(n)<1e-7f) n={0,1,0};
            add(p,n,{0,0,0},mat,v,u,0,0);
        }
    }
    void tentacle(V root,V ctrl,V end,float r,int rows,float seed) {
        float len=length(end-root);
        tube(root,ctrl,end,[r](float t){return r*(1-.7f*t);},rows,3,{len,0,0},3,0,0,seed);
        // tube() writes t into a1; the jelly shader reads a2, so fix the params.
        int n=(rows+1)*4;
        for(int k=int(vertices.size())-n;k<int(vertices.size());++k) {
            auto& vx=vertices[k];
            vx.a2=vx.a1; vx.a3=seed;
        }
    }
    Batch atolla(Random& rnd) {
        int start=indices.size();
        auto bell=[](float v,float u) {
            float th=v*1.6f;
            float r=sinf(th), y=.42f*cosf(th);
            float g=expf(-powf((v-.55f)/.05f,2));
            r-=.03f*g; y-=.03f*g;
            float s=ease((v-.82f)/.18f), lobe=.5f+.5f*cosf(u*tau*22);
            r+=.05f*s*lobe; y-=.14f*s*(.4f+.6f*lobe);
            return V{r*cosf(u*tau),y,r*sinf(u*tau)};
        };
        dome(bell,30,88,0);
        dome([](float v,float u){float th=v*1.5f; return V{.42f*sinf(th)*cosf(u*tau),.3f*cosf(th)-.04f,.42f*sinf(th)*sinf(u*tau)};},12,32,1,.9f);
        for(int k=0;k<22;++k) {
            float a=(k+.5f)*tau/22;
            V d={cosf(a),0,sinf(a)};
            V root=d*1.f+V{0,-.08f,0};
            float len=rnd(.9f,1.4f);
            tentacle(root,root+d*.3f+V{0,-.15f,0},root+d*.35f+V{0,-len,0},.016f,10,rnd());
        }
        V root={cosf(.3f)*.95f,-.08f,sinf(.3f)*.95f};
        tentacle(root,root+V{.2f,-2.5f,.1f},root+V{-.1f,-6.f,.3f},.02f,40,rnd());
        return {start,int(indices.size())-start};
    }
    Batch halitrephes(Random& rnd) {
        int start=indices.size();
        dome([](float v,float u){float th=v*1.62f; return V{sinf(th)*cosf(u*tau),.8f*cosf(th),sinf(th)*sinf(u*tau)};},26,96,0);
        dome([](float v,float u){float th=v*1.4f; return V{.12f*sinf(th)*cosf(u*tau),.55f*cosf(th)-.12f-.25f*v,.12f*sinf(th)*sinf(u*tau)};},10,16,1);
        for(int k=0;k<56;++k) {
            float a=(k+.5f)*tau/56;
            V d={cosf(a),0,sinf(a)};
            V root=d*.98f+V{0,-.05f,0};
            float len=rnd(.35f,.8f);
            tentacle(root,root+d*.15f+V{0,-.1f,0},root+d*.2f+V{0,-len,0},.006f,6,rnd());
        }
        return {start,int(indices.size())-start};
    }
    Batch combJelly() {
        int start=indices.size();
        dome([](float v,float u){float th=v*pi; float r=.52f*sinf(th)*(1-.18f*v); return V{r*cosf(u*tau),cosf(th),r*sinf(u*tau)};},36,64,0,.95f);
        dome([](float v,float u){float th=v*pi; float r=.14f*sinf(th); return V{r*cosf(u*tau),.75f*cosf(th)-.05f,r*sinf(u*tau)};},12,16,1,.92f);
        return {start,int(indices.size())-start};
    }
};

struct Jelly {
    int kind=0;
    V home{}, p{}, axis{0,1,0}, aim{0,1,0}, side{1,0,0};
    float size=.14f, phase=0, rate=.5f, glow=.5f, seed=0, pulse=0;
};

class Scene {
    Pipeline pipe;
    FrameUniforms frame;
    FishKit kit;
    Camera cam;
    Shader background,glow,snow,floorShader,floorDepth,jellyShader;
    GLuint floorVAO=0,jellyVAO=0,lightUBO=0;
    Batch solid,delicate,jellyKinds[3];
    LightBlock lights{};
    World world;
    std::vector<Explorer> anglers,vipers;
    std::vector<double> hungry;     // when each viperfish may strike again
    Shoal lantern,hatchets;
    std::vector<float> lanternFlash;
    std::vector<Jelly> jellies;
    V escaOffset[2];
    double simulated=0,previous=0;
    float night=0,target=0;
    static constexpr float step=1.f/60;
    int lightCount=0;
    void addLight(V p,float core,V color,float reach) {
        int& n=lightCount;
        if(n>=maxLights) return;
        lights.pos[n][0]=p.x; lights.pos[n][1]=p.y; lights.pos[n][2]=p.z; lights.pos[n][3]=core;
        lights.color[n][0]=color.x; lights.color[n][1]=color.y; lights.color[n][2]=color.z; lights.color[n][3]=reach;
        ++n;
    }
    static void place(double t,Camera& c) {
        const double ft=t;
        V eye={1.6f*sinf(ft*.017f)+.6f*sinf(ft*.041f),1.5f+.3f*sinf(ft*.023f),-.5f+.8f*sinf(ft*.013f)};
        float yaw=.2f*sinf(ft*.012f+.5f)+.1f*sinf(ft*.029f);
        float pitch=-.03f+.04f*sinf(ft*.02f);
        c.look(eye,eye+V{sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)});
    }
    V polite(const Swimmer& s,const Camera& c) const {
        V d=s.p-c.pos; float l=length(d), r=.8f+s.size;
        return l<r?d*((r-l)*1.2f/std::max(l,.05f)):V{};
    }
    void live(Explorer& e,std::vector<Explorer>& group,double t,const Camera& c,V urge,float reachOut) {
        Swimmer& s=e.s;
        V want=urge;
        if(dot(urge,urge)==0) want=e.wish(world,t,[&](const World::Feature& f) {
            V d=f.c-c.pos;
            float z=dot(d,c.fwd), x=fabsf(dot(d,c.right));
            if(z<1.3f || z>12) return .0f;
            return (.03f+1-sat((x-c.halfWidth(z)*.8f)/1.5f))*(.06f+1-sat((z-reachOut)/4));
        });
        want=want+polite(s,c);
        for(auto& o:group) if(&o!=&e) want=want+giveWay(s,o.s,.9f);
        want=world.guide(s,want,step);
        s.steer(want,step); s.move(step); world.settle(s,step); s.animate(step);
    }
    // A viperfish hangs waiting, then lunges at a lanternfish that comes close.
    V lunge(size_t i,double t) {
        Swimmer& s=vipers[i].s;
        if(t<hungry[i]) return {};
        float best=1.5f*1.5f; V to{};
        for(auto& f:lantern.fish) {
            V d=f.p+f.v*.25f-s.p;
            float d2=dot(d,d);
            if(d2<best && dot(d,s.fwd)>.3f*sqrtf(d2)) {best=d2; to=d;}
        }
        if(dot(to,to)==0) return {};
        if(best<sq(s.size*.55f)) {hungry[i]=t+14+12*noise(unsigned(t*10)+unsigned(i)); return {};}
        s.fear=std::max(s.fear,.5f); // all speed
        return unit(to)*1.5f;
    }
    static float sq(float x) {return x*x;}
    void shoals(double t,const Camera& c) {
        const double ft=t;
        auto herd=[&](Shoal& shoal,V centre,V radius,float stir) {
            shoal.step(world,step,[&](Swimmer& s,size_t) {
                V rel=s.p-centre;
                float out=length(V{rel.x/radius.x,rel.y/radius.y,rel.z/radius.z});
                V go=V{sinf(ft*.2f+s.seed*90),.35f*sinf(ft*.17f+s.seed*50),cosf(ft*.23f+s.seed*70)}*(shoal.speed*stir);
                if(out>1) go=go-rel*(std::min(1.2f,out-1)*shoal.speed*1.8f/std::max(length(rel),.1f));
                for(auto& v:vipers) {
                    V d=s.p-v.s.p; float l=length(d), m=.45f+.5f*length(v.s.v);
                    if(l<m) {go=go+d*((1-l/m)*2/std::max(l,.03f)); if(length(v.s.v)>.4f) s.startle(1-.5f*l/m);}
                }
                return go+polite(s,c);
            });
        };
        // The lanternfish wind through the bones and between the rocks.
        float a=ft*.047f, half=c.halfWidth(5);
        herd(lantern,{c.pos.x*.6f+half*.75f*sinf(a),1.15f+.5f*sinf(ft*.031f),4.6f+1.9f*sinf(a*2+.4f)},{1.5f,.5f,.8f},.2f);
        herd(hatchets,{c.pos.x*.6f-half*.45f*cosf(ft*.019f),1.9f+.25f*sinf(ft*.027f),3.4f+.8f*sinf(ft*.015f)},{1.f,.4f,.6f},.3f);
        for(size_t i=0;i<lantern.fish.size();++i) {
            // Photophore flashes, more of them when alarmed.
            float& f=lanternFlash[i];
            f*=expf(-step*5);
            if(noise(unsigned(t*60)*7919u+unsigned(i)*104729u)<.0010f+.012f*lantern.fish[i].fear) f=1;
            lantern.fish[i].glow=f;
        }
    }
    void drift(Jelly& j,float dt,double t) {
        j.phase+=dt*j.rate;
        j.phase-=floorf(j.phase);
        float f=j.phase;
        // The bell shuts for a fifth of the beat, springs open, and then rests for
        // half of it. The ring of water it leaves behind pushes it on again while
        // it rests, for a third of the distance (Gemmell and others, 2013).
        float c=ease(f/.2f)*(1-ease((f-.2f)/.3f));
        const float coast=ease((f-.42f)/.12f)*(1-ease((f-.60f)/.25f));
        j.pulse=c;
        // Tilt slowly towards a wandering aim, back towards the middle when far out.
        Random rnd(unsigned(t/9.)+unsigned(j.seed*1e6f));
        V back=j.home-j.p;
        V want=unit(V{rnd(-.4f,.4f),1,rnd(-.4f,.4f)}+V{back.x,0,back.z}*.35f);
        j.aim=unit(mix(j.aim,want,1-expf(-dt*.15f)));
        j.axis=unit(mix(j.axis,j.aim,1-expf(-dt*.3f)));
        j.side=unit(j.side-j.axis*dot(j.side,j.axis));
        // Swim up when below home, rest and sink slowly when above it.
        float effort=std::clamp(.5f+back.y*.8f,0.f,1.f);
        float speed=(j.kind==2?.03f:.05f)*effort;
        j.p=j.p+j.axis*(speed*(3.3f*c+1.6f*coast)*dt)+V{.006f,-.018f,.003f}*dt;
        // The water carries it round rocks and bones.
        V n; float gap=world.at(j.p-j.axis*(j.size*.8f),&n)-j.size*2.f;
        if(gap<0) j.p=j.p+n*(-gap*.8f*dt);
        if(j.kind==0) j.glow=.35+.65f*powf(.5f+.5f*sinf(t*.21f+j.seed*20),4.f);
        else j.glow=.5f+.5f*sinf(t*.3f+j.seed*10);
    }
    void advance(double t) {
        Camera c=cam;
        place(t,c);
        for(auto& a:anglers) {
            live(a,anglers,t,c,{},2.6f);
            a.s.glow=.55f+.3f*sinf(t*.9f+a.s.seed*7)+.15f*sinf(t*2.3f+a.s.seed*3);
        }
        for(size_t i=0;i<vipers.size();++i) {
            live(vipers[i],vipers,t,c,lunge(i,t),3.2f);
            vipers[i].s.glow=.4f+.2f*sinf(t*.5f+vipers[i].s.seed*9);
        }
        shoals(t,c);
        for(auto& j:jellies) drift(j,step,t);
        simulated+=step;
    }
public:
    Scene(int w,int h) {
        pipe.init(w,h);
        frame.init();
        commonTextures();
        glGenBuffers(1,&lightUBO);
        glBindBuffer(GL_UNIFORM_BUFFER,lightUBO);
        glBufferData(GL_UNIFORM_BUFFER,sizeof(LightBlock),nullptr,GL_DYNAMIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER,1,lightUBO);
        auto specs=species();
        kit.init(specs,env,paint);
        background.build(env,"",fullscreenVS,backgroundFS,"abyss background");
        glow.build(env,"",fullscreenVS,glowFS,"abyss glow");
        snow.build(env,"",snowVS,snowFS,"marine snow");
        floorShader.build(env,"",floorVS,floorFS,"sea floor");
        floorDepth.build(env,"",floorVS,"void main() {}","sea floor depth");
        jellyShader.build(env,"",jellyVS,jellyFS,"jellies");
        cam.aspect=float(w)/h;
        cam.fovy=fitFov(44,cam.aspect);
        cam.far=60;
        place(0,cam);
        for(int k=0;k<2;++k) {
            FishBuilder b; b.sp=&specs[k];
            auto q=b.slice(.07f);
            escaOffset[k]={b.x(0)+specs[k].lure*.55f,q.top+specs[k].lure*.62f,0};
        }
        {
            Seabed bed;
            bed.terrain();
            bed.outcrops();
            bed.whaleFall({-.1f,0,6.f},.22f);
            int split=bed.indices.size();
            bed.fauna();
            floorVAO=bed.upload();
            solid={0,split}; delicate={split,int(bed.indices.size())-split};
            world.init({-12,-1,-2},{12,5,16},.13f,.9f);
            world.floor(seabed);
            for(auto& r:bed.rocks) {
                world.ellipsoid(r.c,{r.r*1.1f,r.r*.95f,r.r});
                if(r.r>.3f && r.c.z<12) world.features.push_back({r.c+V{0,r.r*.3f,0},r.r,r.r*.6f+.2f});
            }
            for(auto& b:bed.bones) world.capsule(b.a,b.b,b.r,b.r);
            for(float x:{-1.6f,0.f,1.4f}) world.features.push_back({V{x,.7f,6.f+x*.22f},.75f,.6f});
#ifdef REEF_TEST
            fprintf(stderr,"Seabed: %zu vertices, %zu triangles\n",bed.vertices.size(),bed.indices.size()/3);
#endif
        }
        Random rnd(31);
        {
            JellyMesh jm;
            jellyKinds[0]=jm.atolla(rnd);
            jellyKinds[1]=jm.halitrephes(rnd);
            jellyKinds[2]=jm.combJelly();
            jellyVAO=jm.upload();
        }
        const float half=cam.halfWidth(5), crowd=std::clamp(half/3.6f,.6f,2.f);
        auto drifter=[&](std::vector<Explorer>& list,int sp,V at,float size,float speed,float pause) {
            Explorer e;
            Swimmer& s=e.s;
            s.species=sp; s.size=size*rnd(.9f,1.1f); s.seed=rnd(); s.phase=rnd(0,tau);
            s.p=at; s.v=unit(V{rnd(-1,1),0,rnd(-1,1)})*(speed*.5f); s.fwd=unit(s.v);
            s.cruise=e.speed=speed; s.accel=sp==0?.08f:.5f; s.maxTurn=sp==0?.5f:1.3f;
            s.girth=sp==0?.26f:.06f; s.maxPitch=.4f;
            s.gait.coast=sp==0?.3f:.8f; s.gait.idle=sp==0?.16f:.12f; s.gait.row=sp==0?1.3f:.7f;
            s.gait.stride=.5f; s.gait.lean=.2f; s.gait.supple=sp==0?.4f:1.5f;
            e.pause=pause; e.gap=sp==0?.7f:1.2f; e.low=.7f; e.high=1.25f;
            list.push_back(e);
        };
        drifter(anglers,0,{-.9f,.9f,2.6f},.44f,.07f,.7f);
        drifter(anglers,0,{1.9f,1.1f,4.2f},.38f,.07f,.7f);
        if(half>6) drifter(anglers,0,{half*.8f,1.f,4.f},.42f,.07f,.7f);
        for(int i=0;i<(half>6?4:3);++i) drifter(vipers,1,{rnd(-.7f,.7f)*half,rnd(1.f,1.9f),rnd(2.8f,5.f)},.34f,.13f,.75f);
        hungry.assign(vipers.size(),0);
        for(size_t i=0;i<hungry.size();++i) hungry[i]=4+7.*i;
        auto fill=[&](Shoal& shoal,int species,int n,V at,V spread,float a,float b) {
            for(int i=0;i<n;++i) {
                Swimmer s;
                s.species=species; s.size=rnd(a,b); s.seed=rnd(); s.phase=rnd(0,tau);
                s.p=at+V{rnd(-1,1)*spread.x,rnd(-1,1)*spread.y,rnd(-1,1)*spread.z};
                s.v=V{1,0,rnd(-.3f,.3f)}*(shoal.speed*.8f); s.fwd=unit(s.v);
                s.maxTurn=2.6f; s.accel=.8f; s.girth=.07f; s.glow=.5f;
                s.gait.coast=.8f; s.gait.lean=.2f; s.gait.idle=.5f;
                shoal.fish.push_back(s);
            }
        };
        lantern.speed=.24f; lantern.space=1.9f; lantern.sight=7; lantern.align=.9f; lantern.cohere=.4f;
        hatchets.speed=.10f; hatchets.space=2.4f; hatchets.sight=8; hatchets.align=.4f; hatchets.cohere=.25f;
        fill(lantern,2,int(130*crowd),{1.f,1.4f,4.6f},{1.4f,.5f,.8f},.075f,.1f);
        fill(hatchets,3,int(24*crowd),{-1.4f,1.9f,3.4f},{1.f,.4f,.6f},.065f,.09f);
        lanternFlash.assign(lantern.fish.size(),0);
        const struct {int kind; V p; float size;} placed[]={
            {0,{-2.2f,2.2f,4.f},.15f},{0,{2.8f,2.8f,6.5f},.14f},{0,{-.5f,3.4f,8.5f},.14f},
            {1,{1.f,1.9f,3.4f},.11f},{1,{-3.5f,3.f,7.f},.12f},
            {2,{.3f,1.5f,2.4f},.07f},{2,{-1.3f,2.6f,5.f},.08f},{2,{3.2f,1.8f,4.5f},.065f},
        };
        for(auto& pl:placed) {
            Jelly j;
            j.kind=pl.kind; j.p=j.home=pl.p; j.size=pl.size;
            j.seed=rnd(); j.phase=rnd(); j.rate=pl.kind==2?.25f:rnd(.35f,.5f);
            j.axis=unit(V{rnd(-.3f,.3f),1,rnd(-.3f,.3f)}); j.aim=j.axis;
            j.side=unit(cross(j.axis,V{rnd(-1,1),0,rnd(-1,1)}));
            if(cam.aspect>2.4f) {j.p.x*=1.5f; j.home=j.p;}
            jellies.push_back(j);
        }
        while(simulated<8) advance(simulated);  // settle in before the first frame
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
    void gatherLights() {
        lightCount=0;
        for(auto& a:anglers) {
            const Swimmer& s=a.s;
            V o=escaOffset[0];
            V p=s.p+(s.fwd*o.x+s.up*o.y)*s.size;
            addLight(p,.012f,V{.35f,.85f,1.f}*(.05f*(.4f+s.glow)),4.f);
        }
        for(auto& v:vipers) {
            const Swimmer& s=v.s;
            V o=escaOffset[1];
            addLight(s.p+(s.fwd*o.x+s.up*o.y)*s.size,.006f,V{.3f,.6f,1.f}*.004f,1.5f);
            addLight(s.p-s.up*(s.size*.08f),.05f,V{.15f,.4f,1.f}*.003f,1.f);
        }
        for(auto& j:jellies) {
            V c=j.p+j.axis*(j.size*.15f);
            if(j.kind==0) addLight(c,j.size*.6f,V{.15f,.45f,1.f}*(.05f*j.glow),4.f);
            else if(j.kind==1) addLight(c,j.size*.6f,V{1.f,.7f,.35f}*(.004f*j.glow),2.f);
            else addLight(c,j.size*.5f,V{.2f,.6f,1.f}*(.003f*j.glow),1.5f);
        }
        // The brightest lanternfish flashes.
        std::vector<int> order(lantern.fish.size());
        for(size_t i=0;i<order.size();++i) order[i]=i;
        std::partial_sort(order.begin(),order.begin()+6,order.end(),
                          [&](int a,int b){return lanternFlash[a]>lanternFlash[b];});
        for(int k=0;k<6;++k) {
            int i=order[k];
            if(lanternFlash[i]<.05f) break;
            addLight(lantern.fish[i].p,.02f,V{.2f,.55f,1.f}*(.012f*lanternFlash[i]),1.5f);
        }
        lights.info[0]=float(lightCount);
        glBindBuffer(GL_UNIFORM_BUFFER,lightUBO);
        glBufferSubData(GL_UNIFORM_BUFFER,0,sizeof(LightBlock),&lights);
    }
    void drawJellies() {
        std::vector<int> order(jellies.size());
        for(size_t i=0;i<order.size();++i) order[i]=i;
        std::sort(order.begin(),order.end(),[&](int a,int b){
            return length(jellies[a].p-cam.pos)>length(jellies[b].p-cam.pos);});
        jellyShader.use();
        glBindVertexArray(jellyVAO);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for(int i:order) {
            auto& j=jellies[i];
            glUniform4f(jellyShader.loc("jPos"),j.p.x,j.p.y,j.p.z,j.size);
            glUniform4f(jellyShader.loc("jUp"),j.axis.x,j.axis.y,j.axis.z,j.pulse);
            glUniform4f(jellyShader.loc("jSide"),j.side.x,j.side.y,j.side.z,j.seed);
            glUniform4f(jellyShader.loc("jInfo"),float(j.kind),j.glow,j.seed,0);
            glUniform1f(jellyShader.loc("pulse"),j.pulse);
            jellyKinds[j.kind].draw();
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    void render(double t) {
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);
        previous=t;
        night+=std::clamp(target-night,-.5f*dt,.5f*dt);
        if(t-simulated>30) simulated=t-30;
        while(simulated+step<=t) advance(simulated);
        const float ahead=float(t-simulated);
        place(t,cam);
#ifdef REEF_TEST
        if(const char* e=getenv("FISHCAM")) {
            // 0-1 anglers, 2-3 viperfish, 4 hatchetfish, 5 lanternfish, 6+ jellies.
            int k=atoi(e);
            V p,f; float size;
            if(k<6) {
                const Swimmer& s=k<2?anglers[k].s:k<4?vipers[k-2].s:k==4?hatchets.fish[0]:lantern.fish[0];
                p=s.p; f=s.fwd; size=s.size;
            } else {
                auto& j=jellies[std::min<size_t>(k-6,jellies.size()-1)];
                p=j.p; f={1,0,0}; size=j.size*4;
            }
            V side=unit(cross(f,{0,1,0}));
            cam.look(p-side*(size*1.8f)+V{0,size*.2f,0}+f*(size*.3f),p);
        }
#endif
        frame.camera(cam,pipe.W,pipe.H,t,night);
        // No shadow map: this matrix puts everything beyond its far plane.
        M4 none; none.m[14]=4; none.m[15]=1;
        frame.light({0,1,0},40,none);
        frame.upload();
        gatherLights();

        kit.begin(cam,pipe.H);
        for(auto& a:anglers) kit.add(0,a.s.instance(ahead));
        for(auto& v:vipers) kit.add(1,v.s.instance(ahead));
        for(auto& s:lantern.fish) kit.add(2,s.instance(ahead));
        for(auto& s:hatchets.fish) kit.add(3,s.instance(ahead));
        kit.upload();

        pipe.beginScene();
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        kit.draw(false);
        GPU_MARK("fish");
        glBindVertexArray(floorVAO);
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        floorDepth.use();
        solid.draw();
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        floorShader.use();
        solid.draw();
        glDepthFunc(GL_LESS);
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        delicate.draw();
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        GPU_MARK("floor");
        pipe.behind(background);
        GPU_MARK("background");
        drawJellies();
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE);
        snow.use();
        glBindVertexArray(pipe.quadVAO);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,9000);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        GPU_MARK("jellies");
        pipe.volume(glow,false);
        GPU_MARK("glow");
        Grade g;
        g.exposure=exposure(4.6f,4.4f,night);
        g.bloom=.14f;
        g.vignette=.36f;
        g.saturation=1.1f;
        g.contrast=1.05f;
        pipe.present(g,t);
        GPU_MARK("present");
    }
};

} // namespace abyss
using abyss::Scene;
