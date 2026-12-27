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
    return vec3((p.xz-p.y*vec2(.21,.18)-vec2(0,4.54))*vec2(.461/max(1.,eye.w/3.55),.80),p.y*1.62);
#else
    return vec3((p.xz-p.y*vec2(.39,.24)-vec2(0,3.08))*vec2(.273/max(1.,eye.w/3.55),.404),p.y*.91);
#endif
}
vec4 project(vec3 p) {
#ifdef LIGHT_PASS
    return vec4(sunlight(p),1);
#else
    vec3 q=p-eye.xyz;
    vec2 xy=q.xy*clockData.w+q.z*clockData.yz;
#ifdef FISH_TANK
    return vec4(xy*vec2(2./eye.w,-2.),q.z*1.909-7.27,q.z);   // 2.5 to 8
#else
    return vec4(xy*vec2(2./eye.w,-2.),q.z*1.05-1.64,q.z);    // .8 to 33
#endif
#endif
}
)glsl";

constexpr auto lighting=R"glsl(
uniform sampler2D flow;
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
#ifdef FISH_TANK
// The back glass and the underside of the surface are planes of the tank.
// Rows of tubes above the water light both, and repeat along a wide tank.
const float backGlass=5.76, level=-.437;
float tubes(float x) {return pow(.5+.5*cos(x*1.26),1.7);}
vec3 water(vec2 p) {
    float glow=exp2(-2.7*(p.y+.47))*(.13+.87*tubes(p.x));
    vec3 c=vec3(.004,.040,.040)+vec3(.018,.315,.262)*glow;
    return mix(c,c*vec3(.109,.231,.42)+vec3(.001,.010,.030)+vec3(.013,.041,.112)*glow*.6,night);
}
vec3 haze(vec3 c,vec3 p,float distanceScale) {
    float z=max(0.,p.z-4.03)*distanceScale;
    vec2 far=eye.xy+(p.xy-eye.xy)*(backGlass-eye.z)/(p.z-eye.z);
    return mix(water(far),c,exp2(-vec3(.45,.31,.26)*z));
}
vec3 horizon(vec3 d) {
    float depth=backGlass-eye.z;
    float hit=min(depth,(level-eye.y)/min(d.y,-.0001));
    vec3 q=eye.xyz+d*hit;
    // Both textures are looked up before the branch to keep their gradients.
    vec2 st=q.xz*vec2(.58,.44);
    vec3 a=texture(flow,st+current.xy).rgb;
    vec3 b=texture(flow,st.yx*1.63+current.zw+(a.rg-.5)*.1).rgb;
    vec2 p=eye.xy+d.xy*depth;
    float net=texture(flow,p*vec2(2.1,1.7)+current.zy).b+texture(flow,p.yx*vec2(1.6,1.9)+current.wx).b;
    // Small travelling crests where the surface meets the back glass.
    float rim=level+.003*sin(13.*p.x+clockData.x*1.7)+.0018*sin(31.*p.x-clockData.x*2.3);
    if(p.y>rim) {
        vec3 c=water(p);
        c*=.93+.17*(net-.56);
        // The last of the light runs down the glass from the water line.
        c+=vec3(.05,.20,.17)*exp2(-(p.y-rim)*34.)*(.2+.8*tubes(p.x))*mix(1.,.3,night);
        return c;
    }
    // Seen this flat, the surface is a mirror of the tank below. Only the
    // steepest ripples let the lamps through.
    vec2 slope=a.rg+b.gr-1.;
    vec3 n=normalize(vec3(slope.x*.16,1.,slope.y*.16));
    vec3 r=reflect(d,n);
    vec2 behind=q.xy+r.xy*(depth-hit)/max(r.z,.3);
    vec3 c=water(vec2(behind.x,min(behind.y,.3)))*(1.02+.34*(a.b+b.b-.6));
    float lit=tubes(q.x+slope.x*.5);
    float glint=smoothstep(.34,.92,slope.y+.66*(a.b+b.b)-.22+.34*lit);
    c+=vec3(.27,.60,.45)*glint*(.05+.80*lit*lit*lit)*mix(vec3(1.),vec3(.09,.17,.30),night);
    return c;
}
#else
const float level=-.93;
const vec3 fade=vec3(.56,.30,.21);
// Colour of open water along a line of sight. Everything far away settles
// to this, so distant reef and sea bed dissolve without an edge.
vec3 water(vec3 d) {
    float up=clamp(.5-d.y*1.55,0.,1.);
    vec3 c=mix(vec3(.001,.185,.350),vec3(.008,.470,.735),up*up*(3.-2.*up));
    float bright=exp2(-2.1*abs(d.x+.13)-5.*max(0.,d.y+.29));
    c+=vec3(.045,.215,.165)*bright;
    vec3 dark=c*vec3(.075,.118,.215)+vec3(.030,.085,.125)*bright*bright;
    return mix(c,dark,night);
}
// Sheets of sunlight at a few depths. Following each back up the sun's
// rays to the surface gives the wave that focused it.
vec3 shafts(vec3 d,float reach) {
    const float sheet[5]=float[](3.3,4.6,6.4,8.9,12.4);
    float sum=0.;
    for(int i=0;i<5;++i) {
        float z=sheet[i];
        if(z>reach) break;
        vec3 p=eye.xyz+d*(z-eye.z);
        float below=p.y-level;
        if(below<0.) break;
        float x=p.x-below*.39;
        float ray=textureLod(flow,vec2(x*.145+.071*z,current.x+z*.37),2.).a
                 +textureLod(flow,vec2(x*.31-.13*z,current.w+z*.21),2.6).a;
        sum+=smoothstep(.80,1.42,ray)*smoothstep(0.,.42,below)*exp2(-1.9*below-.09*z);
    }
    return sum*mix(vec3(.07,.34,.31),vec3(.030,.080,.115),night);
}
vec3 haze(vec3 c,vec3 p,float distanceScale) {
    float z=max(.0,(p.z-1.25)*distanceScale);
    vec3 d=(p-eye.xyz)/(p.z-eye.z);
    return mix(water(d),c,exp2(-fade*z))+shafts(d,p.z);
}
vec3 horizon(vec3 d) {
    float hit=min(30.,(level-eye.y)/min(d.y,-.0001));
    vec3 q=eye.xyz+d*hit;
    vec3 a=texture(flow,q.xz*.185+current.xy).rgb;
    vec3 b=texture(flow,q.zx*.320+current.zw+(a.rg-.5)*.12).rgb;
    vec3 c=water(d);
    if(hit<30.) {
        // Snell's window is overhead, out of view. Wave faces that tip far
        // enough towards the viewer show the sky; the rest reflect the sea.
        vec2 slope=a.rg+b.gr-1.;
        float wave=a.b+b.b;
        vec3 mirror=water(vec3(d.x+slope.x*.2,-.20+slope.y*.35,1.))*(.92+.30*wave);
        float sky=smoothstep(.20,1.02,slope.y*1.2+.95*wave-.36+.35*slope.x);
        float bright=.30+.70*exp2(-1.5*abs(d.x+.13));
        vec3 light=vec3(.33,.62,.47)*mix(vec3(1.),vec3(.12,.20,.29),night);
        c=mix(c,mirror+light*sky*bright,exp2(-fade*.95*max(0.,hit-2.4)));
    }
    return c+shafts(d,hit);
}
#endif
)glsl";

// A triangle behind everything. "ray" is the line of sight per unit of depth.
constexpr auto skyVS=R"glsl(
out vec2 uv;
out vec3 ray;
void main() {
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    ray=vec3(((uv-.5)*vec2(eye.w,1.)-clockData.yz)/clockData.w,1.);
    gl_Position=vec4(uv*vec2(2,-2)+vec2(-1,1),1,1);
}
)glsl";
constexpr auto skyFS=R"glsl(
in vec3 ray;
void main() {pixel=vec4(horizon(ray),1);}
)glsl";

constexpr auto fishVS=R"glsl(
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 skinData;
layout(location=3) in vec2 face;
uniform vec4 fish[24],bones[204];
#ifdef ULTRA
out vec4 skinPoint;
out vec3 spineAxis,downAxis;
flat out float breath;
#endif
out vec3 world,N;
out vec2 uv;
out float edge;
flat out int material;
flat out int kind;
void main() {
    vec4 centre=fish[gl_InstanceID*4], along=fish[gl_InstanceID*4+1], swim=fish[gl_InstanceID*4+2];
    vec4 fins=fish[gl_InstanceID*4+3];
    vec3 p=position;
    vec3 n=normal;
    float t=p.x, phase=along.w;
    uv=skinData.xy;
    material=int(skinData.z+.5);
    kind=int(swim.w+.5);
    float flap=skinData.w;
    edge=flap;
    float side=sign(p.z);
    float air=.5+.5*sin(fins.y*.75);
    float gill=t-face.x+.058*(1.-edge*edge);
#ifdef ULTRA
    skinPoint=vec4(t,p.y,material==1?face.x:gill,face.y);
    if(material==0) skinPoint.w-=.004*(1.-air);
#endif
    if(material==0) {
        float lift=smoothstep(-.084,-.012,gill)*(1.-smoothstep(-.012,.012,gill));
        p.z+=side*.012*lift*air*air*abs(n.z);
        p.y+=.009*(1.-air)*(1.-smoothstep(.0,.068,t))*smoothstep(-.006,.008,face.y);
    } else if(material==1) {
        float trailing=smoothstep(.68,1.,t);
        float free=max(flap,trailing);
        float load=sin(phase-5.84*t-1.24-1.3*free);
        p.z+=free*free*(.019*swim.x*load+.007*sin(2.*fins.y-21.*t+7.*p.y));
        p.y*=1.+trailing*(.058*cos(phase*2.-1.2*flap)+.066*fins.z);
    } else if(material==2) {
        // Spread to brake, then feather each fin on its own recovery.
        float a=fins.y+(.47+.59*fins.z)*side-1.2*flap-4.*p.y;
        a+=.34*cos(a);
        float fan=.31+.53*fins.z+(.18+.27*fins.z)*sin(a);
        float angle=fan;
        p.z+=side*.15*flap*sin(angle);
        p.x-=.15*flap*(1.-cos(angle));
        p.y+=flap*.033*cos(a);
        n.xz=mat2(cos(angle),side*sin(angle),-side*sin(angle),cos(angle))*n.xz;
    }
    float joint=clamp(p.x*32.,0.,32.);
    int i=gl_InstanceID*34+int(joint);
    vec4 b=mix(bones[i],bones[i+1],fract(joint));
    vec2 dir=normalize(b.zw);
    vec2 across=vec2(-dir.y,dir.x);
    // The inside of a bend is shorter. Apply the inverse scale to its normal.
    float curve=32.*dot(bones[i+1].zw-bones[i].zw,across);
    n.x/=max(.38,1.-curve*p.z);
    p.xz=b.xy+across*p.z;
    n.xz=mat2(dir.x,dir.y,-dir.y,dir.x)*n.xz;
    vec3 back=along.xyz;
    vec3 flank=normalize(cross(back,vec3(0,1,0)));
    vec3 down=cross(flank,back);
    vec3 lateral=flank*cos(swim.y)+down*sin(swim.y);
    mat3 frame=mat3(back,cross(lateral,back),lateral);
    world=centre.xyz+frame*p*centre.w;
    N=frame*n;
#ifdef ULTRA
    spineAxis=frame*vec3(dir.x,0,dir.y);
    downAxis=frame[1];
    breath=fins.y;
#endif
    gl_Position=project(world);
}
)glsl";

constexpr auto fishFS=R"glsl(
uniform sampler2D skin;
#ifdef ULTRA
in vec4 skinPoint;
in vec3 spineAxis,downAxis;
flat in float breath;
#endif
in vec3 world,N;
in vec2 uv;
in float edge;
flat in int material;
flat in int kind;
void main() {
    vec4 paint=texture(skin,uv);
#ifdef ULTRA
    if(material==1) paint*=smoothstep(.09,.20,skinPoint.x);
#endif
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
#ifdef ULTRA
    float pearl=0.;
    if(material==0) {
        vec2 st=skinPoint.xy;
        float g=skinPoint.z;
        float mask=smoothstep(.005,.06,g)*(1.-smoothstep(.68,.84,st.x))*smoothstep(.09,.55,edge);
#ifdef FISH_TANK
        float count=kind==0 || kind==1?48.:kind==2?33.:37.;
        float depth=kind==2 || kind==5?.68:.43;
#else
        float count=kind==1 || kind==2?56.:43.;
        float depth=kind==0 || kind==5?.58:.39;
#endif
        pearl=scales(st*vec2(count,count*.84),mask*depth,spineAxis,downAxis,n,base);
        float air=.5+.5*sin(breath*.75);
        float slit=(1.-smoothstep(.0,.012,abs(g)))*edge*edge*
                   smoothstep(-.08,.012,st.y)*(1.-smoothstep(.075,.13,st.y));
        base*=1.-slit*(.05+.10*air);
        float lip=abs(skinPoint.w+.005*smoothstep(0.,.058,st.x));
        float mouth=(1.-smoothstep(.005,.049,st.x))*(1.-smoothstep(.001,.0025+.0035*(1.-air),lip));
        base=mix(base,vec3(.085,.025,.013),(.18+.37*(1.-air))*mouth);
#ifdef FISH_TANK
        if(kind==5) {
            float stripe=smoothstep(.12,.43,base.b-base.r);
            base+=stripe*vec3(.02,.30,.27)*(.5+.5*cos(dot(v,n)*10.+st.x*6.));
        }
#endif
    } else if(material==1 || material==2) {
        float x=skinPoint.x,y=skinPoint.y;
        float tail=x-skinPoint.z;
        float cycle=(x-.48*abs(y))*71.,span=clamp(10.*skinPoint.w,0.,1.);
        float strength=.48*smoothstep(.012,.045,skinPoint.w);
        if(material==2) {
            cycle=(y-.032)*67./(.53+edge);
            span=edge;
            strength=.72;
        } else if(tail>-.012) {
            cycle=atan(y,max(.08,tail+.11))*24.;
            span=(tail+.012)/(1.012-skinPoint.z);
            strength=1.;
        }
        float rib=strength*finRay(cycle,span);
        float through=clamp(-dot(n,sun),0.,1.);
        base*=vec3(.99,.99,.99)+.22*through-rib*vec3(.095,.159,.21);
        opacity*=.91+.09*rib;
        if(material==2) opacity*=.72;
    }
#endif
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
#ifdef ULTRA
    c+=vec3(.74,.92,1.)*(.21+.38*pearl)*pow(clamp(spec,0.,1.),78.);
#endif
    if(material==3) {
        vec3 iris=kind==0 || kind==2 || kind==3?vec3(.69,.38,.10):vec3(.12,.20,.31);
#ifdef ULTRA
        c=cornea(uv,iris,clamp(spec,0.,1.),false);
#else
        float r=length(uv);
        c=mix(vec3(.009,.012,.028),iris*(.76-.33*uv.y),smoothstep(.60,.67,r)*(1.-smoothstep(.78,.93,r)));
        c+=vec3(.08,.14,.19)*smoothstep(.36,.91,reflect(-v,n).y*-.96);
        c+=vec3(.86,1.,1.)*(.89*pow(spec,104.)+.58*pow(max(dot(n,normalize(v+vec3(.47,-.37,-.42))),0.),190.));
#endif
    }
    if(kind==6) opacity*=.81;
    float moonlight=smoothstep(-.93,.87,incidence);
    vec3 dark=c*vec3(.355,.417,.57)*(.56+.53*moonlight);
    dark+=vec3(.016,.086,.15)*(rim*rim+.47*pow(spec,13.))*moonlight;
#ifdef ULTRA
    if(material==3) dark+=vec3(.28,.42,.56)*pow(clamp(spec,0.,1.),266.);
#else
    if(material==3) dark+=vec3(.4,.63,.8)*pow(spec,104.);
#endif
    c=haze(mix(c,dark,night),world,kind==6?.48:.86);
#ifdef ULTRA
    if(material==3) base=vec3(.018);
#endif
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
    c=haze(mix(c,dark,night),world,.98);
    c+=torch(world)*(base+vec3(.18,.31,.39))*(.44+.38*night)*(.49+.49*max(0.,dot(n,-aim)));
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
    vec3 p=vec3((x-.5)*z*eye.w/1.74+.023*sin(y*17.+k), (y-.5)*z*.89, z);
    float radius=.00078+r*r*.00135;
    brightness=(.055+.29*r)*(.82+.18*sin(t+k))*.93;
    if(bubble==1) {
        float group=mod(k,3.);
        float rise=fract(seed+t*(.066+.013*group));
        p=group==0.?vec3(-1.24,.34,1.65):group==1.?vec3(.31,.43,1.94):vec3(1.57,.42,2.43);
        p.x*=eye.w/3.5556;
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
