#pragma once

// Shared camera and sunlight transforms. clip.w is distance along the camera
// axis, so the same perspective and depth test apply to all moving parts.
constexpr auto transforms=R"glsl(
uniform vec4 eye; // camera position, viewport aspect
uniform vec4 clockData; // time, camera shift x/y, focal length
uniform vec4 current;
uniform float night;
uniform vec4 lamp;
uniform vec3 aim;
vec3 sunlight(vec3 p) {
#ifdef FISH_TANK
    return vec3((p.xz-p.y*vec2(.21,.18)-vec2(0,4.42))*vec2(.461,.91),p.y*1.62);
#else
    return vec3((p.xz-p.y*vec2(.39,.24)-vec2(0,3.08))*vec2(.273,.404),p.y*.91);
#endif
}
vec4 project(vec3 p) {
#ifdef LIGHT_PASS
    return vec4(sunlight(p),1);
#else
    vec3 q=p-eye.xyz;
    vec2 xy=q.xy*clockData.w+q.z*clockData.yz;
    return vec4(xy*vec2(2./eye.w,-2.),q.z*1.06-.68,q.z);
#endif
}
)glsl";

constexpr auto lighting=R"glsl(
uniform sampler2D flow;
uniform sampler2D reef;
uniform sampler2D grain;
uniform sampler2DShadow shade;
out vec4 pixel;
const vec3 sun=vec3(-.355,-.910,-.218);
float torch(vec3 p) {
    if(lamp.w<.5) return 0.;
    vec3 d=p-lamp.xyz;
    float z=dot(d,aim);
    float r=max(.022,z*.235+.022);
    float spot=length(d-z*aim)/r;
    return (1.-smoothstep(.18,1.,spot))*(1.-smoothstep(.41,1.94,z))*step(.0,z);
}
float caustic(vec3 p) {
    vec2 q=(p.xz-p.y*vec2(.39,.24))*.95;
    vec3 a=texture(flow,q+current.xy).xyz;
    float b=texture(flow,q.yx*1.24+current.zw+(a.xy-.5)*.115).b;
    return .48*(a.z+b)+.50*min(a.z,b)-.393;
}
float shadow(vec3 p,float diffuse) {
    vec3 q=sunlight(p)*.5+.5;
    q.z-=.0011+.0026*(1.-max(0.,diffuse));
    vec2 d=vec2(.00074,.00105);
    return .25*(texture(shade,q+vec3(d,0))+texture(shade,q-vec3(d,0))+
                texture(shade,q+vec3(d.x,-d.y,0))+texture(shade,q+vec3(-d.x,d.y,0)));
}
vec3 haze(vec3 c,vec3 p,float distanceScale) {
#ifdef FISH_TANK
    float z=max(0.,p.z-4.03)*distanceScale;
    vec3 deep=vec3(.011,.132,.112)+vec3(.0,.09,.09)*(.46-p.y);
    return mix(deep,c,exp2(-vec3(.45,.31,.26)*z));
#else
    float z=max(.0,(p.z-1.25)*distanceScale);
    vec3 atten=exp2(-vec3(.56,.30,.21)*z);
    float sunlit=clamp(.57-p.y*.78,0.,1.);
    vec3 deep=mix(vec3(.008,.235,.375),vec3(.016,.514,.782),sunlit);
    return mix(deep,c,atten);
#endif
}
vec3 horizon(vec2 uv) {
#ifdef FISH_TANK
    vec2 r=(uv-vec2(.5,.029))*vec2(.997,1.086)+vec2(.5,0.);
    float top=1.-smoothstep(.008,.114,r.y);
    vec2 q=uv*vec2(6.4,3.);
    vec3 w=texture(flow,q+current.xy).rgb;
    vec3 v=texture(flow,q.yx*1.43+current.zw).rgb;
    r+=(w.rg+v.gr-1.)*vec2(.001,.002)*(1.+top*6.);
    vec3 c=texture(reef,r).rgb;
    c*=.865+.13*top+.11*(w.b+v.b-.52);
    float bar=exp(-6.*r.y)*(.71+.29*cos(r.x*14.+.18*sin(clockData.x)));
    c+=vec3(.055,.146,.167)*bar;
    c*=1.-.12*pow(abs(2.*uv.x-1.),5.);
    return c;
#else
    vec2 r=(uv-.5)*vec2(.895*min(1.,eye.w/3.1),.974)+vec2(.486,.493);
    r+=eye.xy*vec2(.047,.17);
    float surface=1.-smoothstep(.012,.14,r.y);
    vec2 q=vec2(r.x*5.,r.y*2.03);
    vec3 w=texture(flow,q+current.xy).rgb;
    vec3 v=texture(flow,q.yx*1.35+current.zw+w.rg*.084).rgb;
    vec2 slope=w.rg+v.gr-1.;
    r+=slope*vec2(.00032,.00128)*(1.+surface*6.);
    vec3 c=texture(reef,r).rgb;
    float a=(r.x-.37)/(1.+.78*r.y);
    float shaft=texture(flow,vec2(a*2.3+.022*sin(clockData.x*.19),r.y*.11+current.x)).a-.5;
    float cone=1.-smoothstep(.02,.77,r.y);
    float mist=smoothstep(.22,.75,r.y);
    c*=1.+(v.b+w.b-.56)*surface*.33+shaft*.115*cone;
    c+=vec3(.068,.174,.18)*(shaft+.32)*cone*cone*.79;
    c=mix(c,vec3(.0,.265,.45),.23*mist);
    c.g+=c.b*.046;
    c.b*=.905;
    c*=.991-.124*mist-.13*pow(abs(uv.x*2.-1.),4.);
    // Blue moonlight, concentrated near the brightest patch of surface.
    float moon=exp(-11.*abs(r.x-.39)-6.3*r.y);
    vec3 dark=c*vec3(.086,.131,.255)*(.65+.41*cone+.46*moon);
    dark+=vec3(.08,.18,.25)*moon*(.67+.57*shaft);
    return mix(c,dark,night);
#endif
}
)glsl";

constexpr auto skyVS=R"glsl(
out vec2 uv;
void main() {
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(uv*vec2(2,-2)+vec2(-1,1),1,1);
}
)glsl";
constexpr auto skyFS=R"glsl(
in vec2 uv;
void main(){
    vec3 c=horizon(uv);
#ifdef FISH_TANK
    vec3 dim=c*vec3(.109,.231,.42)+vec3(.0,.007,.019);
    dim+=vec3(.013,.041,.112)*exp(-uv.y*4.)*(.52+.48*cos(uv.x*13.));
    c=mix(c,dim,night);
#endif
    pixel=vec4(c,1);
}
)glsl";

constexpr auto fishVS=R"glsl(
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 skinData;
uniform vec4 fish[144];
out vec3 world,N;
out vec2 uv;
out float edge;
flat out int material;
flat out int kind;
void main() {
    vec4 centre=fish[gl_InstanceID*3], along=fish[gl_InstanceID*3+1], swim=fish[gl_InstanceID*3+2];
    vec3 p=position;
    vec3 n=normal;
    float t=p.x, phase=along.w;
    uv=skinData.xy;
    material=int(skinData.z+.5);
    kind=int(swim.w+.5);
    float flap=skinData.w;
    edge=flap;
    if(material==1) {
        p.z+=flap*.021*sin(phase-5.3*t-1.4);
        p.y+=flap*.005*sin(phase-4.*t);
    }
    if(material==2) {
        float stroke=sin(phase*1.5-flap*1.21);
        float extension=flap*(.59+.39*stroke);
        p.z+=sign(p.z)*extension*.097;
        p.x-=extension*.051;
        p.y+=flap*.024*cos(phase*1.5);
        n.x-=extension*.39;
    }
    // Rotate each cross-section perpendicular to the bending spine. During
    // a turn the tail follows the head through the previous heading.
    float wave=phase-5.85*t;
#ifdef FISH_TANK
    if(kind<2) swim.x*=.56;
    if(kind==3) swim.x*=1.13;
#endif
    float amp=(.010*(1.-t)+.116*t*t*t)*swim.x;
    float r=t-.405;
    float bend=amp*sin(wave)-swim.z*r*r*.63;
    float slope=(.348*t*t-.010)*swim.x*sin(wave)-5.85*amp*cos(wave)-1.26*swim.z*r;
    vec2 dir=normalize(vec2(1.,slope));
    p.x-=.435+dir.y*p.z+.036*t*t*t*t*t*swim.x*swim.x;
    p.z=p.z*dir.x+bend;
    n.xz=mat2(dir.x,dir.y,-dir.y,dir.x)*n.xz;
    vec3 back=along.xyz;
    vec3 flank=normalize(cross(back,vec3(0,1,0)));
    vec3 down=cross(flank,back);
    vec3 lateral=flank*cos(swim.y)+down*sin(swim.y);
    mat3 frame=mat3(back,cross(lateral,back),lateral);
    world=centre.xyz+frame*p*centre.w;
    N=frame*n;
    gl_Position=project(world);
}
)glsl";

constexpr auto fishFS=R"glsl(
uniform sampler2D skin;
in vec3 world,N;
in vec2 uv;
in float edge;
flat in int material;
flat in int kind;
void main() {
    vec4 paint=texture(skin,uv);
    if(material==1 && paint.a<.085) discard;
#ifdef LIGHT_PASS
    if(material==1 && paint.a<.45) discard;
#else
    vec3 n=normalize(N);
    vec3 v=normalize(eye.xyz-world);
    if(dot(n,v)<0.) n=-n;
    if(material==0 && paint.a<.74) {
#ifdef FISH_TANK
        const vec2 centre[6]=vec2[](vec2(167,252),vec2(688,285),vec2(172,798),
            vec2(642,775),vec2(232,1226),vec2(640,1244));
        vec2 safe=mix(uv,centre[min(5,kind)]/vec2(1024,1536),.089);
#else
        const vec2 centre[7]=vec2[](vec2(242,171),vec2(1000,172),vec2(291,512),
            vec2(1032,525),vec2(235,853),vec2(994,855),vec2(994,855));
        vec2 safe=mix(uv,centre[kind]/vec2(1536,1024),.089);
#endif
        vec4 fill=textureLod(skin,safe,1.);
        paint=mix(fill,paint,smoothstep(.01,.74,paint.a));
    }
    vec3 base=paint.rgb/max(paint.a,.065);
    float opacity=1.;
    if(material==1) opacity=paint.a*.925;
#ifdef FISH_TANK
    if(material==1) {
        float clearFin=smoothstep(.26,.64,min(base.r,min(base.g,base.b)));
        opacity*=1.-clearFin*(kind==5?.78:.32);
    }
#endif
    if(material==2) opacity=paint.a*.82*smoothstep(.0,.09,1.-edge);
    if(kind==6) {
        float flash=pow(max(dot(n,normalize(sun+v)),0.),20.);
        base=vec3(.031,.135,.23)+vec3(.32,.61,.68)*flash;
    }
    float incidence=dot(n,sun);
    float rim=1.-clamp(dot(v,n),0.,1.);
    float spec=max(0.,dot(normalize(sun+v),n));
    float rays=caustic(world);
    float light=.822+.317*incidence+.088*max(0.,-n.y);
    light+=rays*.224*smoothstep(-.67,.74,incidence);
    if(material==1) light=mix(light,.96,.64);
    if(material==0) light=mix(.92,light,smoothstep(.0,.36,edge));
    vec3 c=base*light*vec3(1.,1.023,1.063);
    c+=vec3(.51,.88,1.)*(.09*rim*rim+(.11+.075*rays)*pow(spec,36.));
    if(material==3) {
        float r=length(uv);
        vec3 iris=kind==0 || kind==2 || kind==3?vec3(.69,.38,.10):vec3(.12,.20,.31);
        c=mix(vec3(.009,.012,.028),iris*(.76-.33*uv.y),smoothstep(.60,.67,r)*(1.-smoothstep(.78,.93,r)));
        c+=vec3(.08,.14,.19)*smoothstep(.36,.91,reflect(-v,n).y*-.96);
        c+=vec3(.86,1.,1.)*(.89*pow(spec,104.)+.58*pow(max(dot(n,normalize(v+vec3(.47,-.37,-.42))),0.),190.));
    }
    c=haze(c,world,kind==6?.48:.86);
    if(kind==6) opacity*=.81;
    float moonlight=smoothstep(-.93,.87,incidence);
    vec3 dark=c*vec3(.355,.417,.57)*(.56+.53*moonlight);
    dark+=vec3(.016,.086,.15)*(rim*rim+.47*pow(spec,13.))*moonlight;
    if(material==3) dark+=vec3(.4,.63,.8)*pow(spec,104.);
    c=mix(c,dark,night);
#ifdef FISH_TANK
    float neon=smoothstep(.41,.84,base.b)*smoothstep(.18,.56,base.g);
    if(kind==5 || kind==3 || kind==1) c+=vec3(.03,.31,.46)*neon*(.23+.64*night);
#endif
    c+=torch(world)*(.56+.39*night)*(base+vec3(.08,.22,.31))*(.67+.32*dot(n,-aim));
    pixel=vec4(c*opacity,opacity);
#endif
}
)glsl";

#ifdef FISH_TANK
#include "../tank/glass.hpp"
#else
constexpr auto terrainVS=R"glsl(
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 color;
layout(location=3) in float growth;
out vec3 world,N,tint;
out float detail;
flat out int type;
void main(){
    world=position;
    type=int(255.*color.w+.5);
    if(type==4) {
        float a=clockData.x*1.43+position.x*6.+position.z*14.;
        world.xz+=growth*growth*(vec2(.017,.009)*sin(a)+vec2(.009,-.006)*cos(a*.73));
    }
    tint=color.xyz;
    N=normal;
    detail=growth;
    gl_Position=project(world);
}
)glsl";
constexpr auto terrainFS=R"glsl(
in vec3 world,N,tint;
uniform sampler3D mineral;
in float detail;
flat in int type;
void main(){
    vec3 n=normalize(N);
    vec3 v=normalize(eye.xyz-world);
    vec3 base=tint;
    vec2 st=world.xz;
    float sparkle=0.;
    if(type==0) {
        vec4 noise=texture(grain,st*1.83);
        float a=world.z*67.+sin(world.x*4.+world.z*5.)*2.6+noise.r*.71;
        float graininess=texture(grain,st*5.87).b;
        n=normalize(n+vec3(.03,0,.14)*sin(a));
        base*=vec3(.78,.99,1.08)*(.70+.28*noise.r+.34*graininess+.05*cos(a));
    } else if(type==1) {
        vec4 stone=texture(mineral,world*3.47);
        vec4 fine=texture(mineral,world*12.31);
        vec4 moss=texture(mineral,world*1.39);
        float crag=.54*stone.r+.46*fine.r;
        float growth=moss.x*.66+stone.g*.21+fine.b*.13;
        base=mix(base,vec3(.138,.265,.21),smoothstep(.37,.50,growth));
        base=mix(base,vec3(.72,.235,.31),smoothstep(.58,.69,growth));
        base=mix(base,vec3(.85,.61,.32),smoothstep(.67,.79,crag));
        base*=.24+1.1*crag+.48*fine.b;
        n=normalize(n+vec3(fine.gba-.5)*.64+vec3(stone.gba-.5)*.53);
    } else {
        vec4 fine=texture(mineral,world*13.8);
        base*=.59+.33*fine.r+.38*fine.b;
        if(type==5) base*=.94+.13*sin(detail*237.+fine.g*13.);
        if(type==3 || type==2) {
            base*=1.14-.33*smoothstep(.63,.80,fine.g);
            n=normalize(n+.36*(fine.gba-.5));
        }
        if(type==4) sparkle=.15*pow(detail,5.);
        if(type==4) n=normalize(n+.15*(fine.rgb-.5));
    }
    float d=dot(sun,n);
    float visibility=shadow(world,d);
    float ray=caustic(world);
    vec3 c=base*(vec3(.27,.39,.56)+vec3(.87,.78,.73)*max(d,0.)*visibility*(1.+ray*.74));
    c+=vec3(.5,.86,1.)*pow(max(dot(n,normalize(v+sun)),0.),33.)*.115*visibility;
    if(type>1) c+=base*(.17+sparkle+.142*pow(1.-abs(dot(n,v)),2.));
    if(type==1) c+=vec3(.0,.025,.062);
    if(type==3) c+=base*vec3(.24,.15,.1);
    c=haze(c,world,.98);
    vec3 dark=c*vec3(.17,.24,.385);
    if(type==0) dark*=vec3(.60,.89,.99);
    // Fluorescence is strongest on the growing tips and the polyp rings.
    if(type>1) {
        float glow=smoothstep(.47,.98,max(tint.r,max(tint.g,tint.b)));
        vec3 emission=mix(vec3(.01,.61,.52),vec3(.54,.075,.51),smoothstep(.0,.62,tint.r-tint.g+.22));
        if(type==4) emission=mix(vec3(.025,.78,.66),vec3(.51,.13,.86),tint.b);
        if(type==3) emission=vec3(.74,.24,.055);
        if(type==5) glow*=.24;
        dark+=glow*emission*(.43+.32*detail)*(.86+.14*sin(clockData.x*1.14+world.x*11.+world.z*6.))
              *(1.-smoothstep(1.32,4.42,world.z));
    }
    c=mix(c,dark,night);
    c+=torch(world)*(base+vec3(.18,.31,.39))*(.44+.38*night)*(.49+.49*max(0.,dot(n,-aim)));
    if(world.z>4.1) {
        vec4 clip=project(world);
        vec2 uv=clip.xy/clip.w*vec2(.5,-.5)+.5;
        c=mix(c,horizon(uv),smoothstep(4.1,5.95,world.z));
    }
    pixel=vec4(c,1);
}
)glsl";

constexpr auto dustVS=R"glsl(
out vec2 local;
out float brightness;
flat out int bubble;
float rand(float k) {return fract(sin(k*75.4+2.1)*1345.41);}
void main(){
    float k=float(gl_InstanceID);
    bubble=k<43.?1:0;
    float seed=rand(k+39.), r=rand(k), t=clockData.x;
    local=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    float z=1.02+rand(k+32.)*3.36;
    float y=fract(seed-t*(.001+.0041*r));
    float x=fract(rand(k+70.)+.0014*t*seed);
    vec3 p=vec3((x-.5)*z*2.34+.023*sin(y*17.+k), (y-.5)*z*.89, z);
    float radius=.00078+r*r*.00135;
    brightness=(.055+.29*r)*(.82+.18*sin(t+k))*.93;
    if(bubble==1) {
        float group=mod(k,3.);
        float rise=fract(seed+t*(.066+.013*group));
        p=group==0.?vec3(-1.24,.34,1.65):group==1.?vec3(.31,.43,1.94):vec3(1.57,.42,2.43);
        p.y-=1.23*rise;
        p.x+=.058*(r-.5)+.016*sin(9.*rise+k)+.004*sin(rise*43.+k);
        p.z+=.052*cos(13.*rise+k);
        radius=.00125+.0049*r*r+.001*rise;
        brightness=smoothstep(.02,.14,rise)*(1.-smoothstep(.63,.87,rise))*.59;
    }
    p.xy+=local*radius;
    gl_Position=project(p);
}
)glsl";
constexpr auto dustFS=R"glsl(
in vec2 local;
in float brightness;
flat in int bubble;
out vec4 pixel;
void main() {
    float r=length(local);
    float alpha=1.-smoothstep(.04,1.,r);
    if(bubble==1) {
        float edge=smoothstep(.49,.81,r)*(1.-smoothstep(.78,.99,r));
        alpha=edge*(.43-.35*local.y)+1.-smoothstep(.01,.34,length(local+vec2(.23,.41)));
    }
    float pulse=.45+.43*sin(clockData.x*1.32+gl_FragCoord.x*.013);
    vec3 color=mix(vec3(.70,.92,1.),vec3(.08,.81,1.)*(.4+.51*pulse),night);
    pixel=vec4(color,1.)*(brightness*alpha);
}
)glsl";
#endif
