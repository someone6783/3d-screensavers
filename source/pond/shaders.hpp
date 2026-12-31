#pragma once

constexpr auto pondGLSL=R"glsl(#version 330 core
uniform float night;
uniform float aspect;
uniform float time;
uniform sampler2D shade;    // sunlight stopped by the fish (red) and the lilies (green)
uniform sampler2D pigment;
uniform sampler2D waves;
uniform sampler3D mineral;
uniform sampler2D gravel;   // one square of the silt's grain, see grainFS
uniform sampler2D sky;
uniform vec2 lens;          // the viewer drifts, so deep things move behind shallow ones
uniform vec4 drift;
uniform vec4 fish;
uniform vec4 bones[34];
uniform vec4 location;
uniform vec4 variation;

#ifdef PONDSIDE
// Standing at the near edge and looking across. Water bends the view, so
// everything under it appears shallower than it is.
vec3 viewer() {return vec3(lens.x*2.,1.34+lens.y,-1.);}
vec4 project(vec3 p) {
    p.z*=p.z>0.?.70:1.;
    vec3 d=p-viewer();
    // 36 degrees down, 28 from top to bottom. The long lens keeps the fish
    // at the near edge from slipping out at the sides.
    float far=-.8090*d.y+.5878*d.z, up=-.5878*d.y-.8090*d.z;
    return vec4(4.0108*d.x/aspect,4.0108*up,(4.5*far-4.)/3.5,far);
}
vec3 toEye(vec3 p) {return normalize(viewer()-p);}
const float slant=1.05;     // light crosses more water on its way to the eye
#else
vec3 toEye(vec3 p) {return vec3(0.,0.,-1.);}
const float slant=1.;
vec4 project(vec3 p) {
    // Looking straight down. The surface fills the screen exactly, and what
    // lies deeper recedes from it.
    vec2 q=(p.xy+lens*p.z)/(1.+.15*p.z);
    return vec4(2.*q.x/aspect,-2.*q.y,1.45*p.z-.52,1.);
}
#endif
// Where sunlight reaching this point came through the surface.
const vec3 sun=vec3(-.134,-.188,-.973);
vec2 entry(vec3 p) {return p.xy-p.z*sun.xy/sun.z;}
// Include casters just outside the view, especially on tall screens.
vec2 shadeUV(vec2 p) {return p/vec2(aspect+.30,1.40)+.5;}

vec3 wave(vec2 p) {
    vec3 a=texture(waves,p*.83+drift.xy).rgb;
    vec3 b=texture(waves,p.yx*1.14+drift.zw+.084*a.xy).grb;
    return vec3(a.xy+b.xy-1.,.35*(a.z+b.z)+min(a.z,b.z)*.43-.33);
}

vec2 refraction(vec2 p) {
    vec2 a=textureLod(waves,p*.83+drift.xy,0.).xy;
    return a+textureLod(waves,p.yx*1.14+drift.zw+.084*a,0.).yx-1.;
}
)glsl";

// The surface of the water, across the whole screen.
constexpr auto fullVS=R"glsl(
out vec2 tex;
void main(){
    tex=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(tex*vec2(2.,-2.)+vec2(-1.,1.),project(vec3(0.)).z,1.);
}
)glsl";
#ifdef PONDSIDE
// Seen at an angle, the surface is a triangle that covers the whole pond.
constexpr auto surfaceVS=R"glsl(
out vec2 tex;
void main(){
    tex=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    vec2 p=vec2((tex.x-.5)*2.8*max(aspect,1.),tex.y*1.5-.86);
    tex=p/vec2(aspect,1.)+.5;
    gl_Position=project(vec3(p,0.));
}
)glsl";
#else
constexpr auto surfaceVS=fullVS;
#endif
// Reading the mineral volume twice for every pixel of the bottom is slow.
// Lay one square screen height of it out flat, once: how far the gravel shows,
// its broad tone, and the fine grain.
constexpr auto grainFS=R"glsl(
in vec2 tex;
out vec4 pixel;
void main() {
    // Wander through the volume so that its own small period never shows.
    vec2 a=tex*6.28318;
    float z=.75+.035*(sin(a.x)*cos(a.y*2.)+sin(a.x*3.+a.y)*.5+cos(a.y*5.-a.x*2.)*.35);
    vec4 b=textureLod(mineral,vec3(tex,z)*17.,0.), f=textureLod(mineral,vec3(tex*47.,z*31.),0.);
    pixel=vec4(smoothstep(.45,.72,b.r*.55+f.r*.45),b.g,f.g,f.b);
}
)glsl";
// The solid pond. Under water it wavers, carries caustics and dims with depth.
constexpr auto bedVS=R"glsl(
layout(location=0) in vec3 position;
layout(location=1) in vec4 facing;
layout(location=2) in vec4 color;
layout(location=3) in vec4 light;
out vec3 world,N,tint;
out vec4 lit;
flat out int kind;
void main() {
    world=position;
    kind=int(color.w*255.+.5);
    float a=time*.9+position.x*9.+position.y*7.;
    if(kind==4) world.xy+=facing.w*vec2(.42,.26)*vec2(sin(a),cos(a*.83));
    else world.xy+=facing.w*vec2(.05,.035)*sin(a*1.3);
    if(world.z>0.) world.xy-=.012*min(world.z,.6)*refraction(world.xy);
    N=facing.xyz; tint=color.rgb; lit=light;
    gl_Position=project(world);
}
)glsl";
constexpr auto bedFS=R"glsl(
in vec3 world,N,tint;
in vec4 lit;
flat in int kind;
out vec4 pixel;
void main() {
    vec3 n=normalize(N), c=tint;
    float leafy=0., rough=1.;
    if(kind==0) {
        // Silt, with fine gravel showing through.
        vec4 g=texture(gravel,world.xy);
        c*=.36+.44*texture(waves,world.xy*.61).b+.36*g.g+.28*g.a;
        c=mix(c,vec3(.27,.235,.165)*(.40+.85*g.a),g.r*.75);
        n=normalize(n+vec3(g.ba-.5,0.)*.5*(.4+g.r));
    } else if(kind==1) {
        vec4 a=texture(mineral,world*5.1), b=texture(mineral,world*17.), f=texture(mineral,world*vec3(47.,47.,31.));
        c*=.40+.72*a.r+.50*b.r*b.r+.18*f.b;
        float vein=1.-smoothstep(0.,.035,abs(a.g*.6+b.r*.4-.47));
        c=mix(c,vec3(.42,.42,.38),vein*.28);
        // Pale lichen above the water, algae below it.
        float crust=smoothstep(.60,.68,a.b*.35+b.g*.65)*smoothstep(-.012,-.04,world.z);
        c=mix(c,vec3(.47,.50,.42)*(.6+.6*f.b),crust*.62);
        float film=smoothstep(.0,.16,world.z)*smoothstep(.30,.75,a.g+.35*max(-n.z,0.));
        c=mix(c,vec3(.135,.155,.060)*(.55+1.0*b.r),film*.62);
        n=normalize(n+vec3(b.gba-.5)*.42+vec3(f.gba-.5)*.36);
    } else {
        leafy=1.;
        float t=lit.w, across=lit.z*2.-1.;
        c*=kind==2?vec3(.36,.44,.30)+vec3(.62,.92,.50)*t:vec3(.72+.35*t-.22*(1.-smoothstep(.0,.35,abs(across))));
        if(dot(n,toEye(world))<0.) n=-n;
    }
    vec2 through=entry(world);
    vec3 ripple=wave(through*1.18);
    float w=world.z+.004*ripple.x;
    float wet=smoothstep(-.022,-.004,w), below=smoothstep(-.001,.002,w);
    c*=mix(1.,.55,wet*(1.-leafy*.6));
    vec3 cover=vec3(0.);
    if(below>0.) {
        // Shadows soften with the distance to what casts them.
        float far=.52+2.85*clamp(world.z,0.,1.);
        vec2 at=shadeUV(through+.004*ripple.xy);
        cover=textureLod(shade,at,far).rgb;
        cover.r*=smoothstep(.08,.30,world.z);
    }
    float direct=lit.x*max(0.,dot(n,sun))*(1.-below*min(1.,cover.r*1.15+cover.g*.9));
    float wrap=leafy*lit.x*.32*(1.-below*cover.g*.8);
    float focus=mix(1.,max(.25,.74+ripple.z*2.15),below*smoothstep(0.,.14,world.z));
    float sky=lit.y*(.55+.45*max(0.,-n.z))*(1.-below*min(.75,cover.g*.6+cover.r*.60));
    vec3 day=c*(vec3(1.62,1.50,1.24)*(direct*focus+wrap)+vec3(.40,.52,.56)*sky);
    // Wet stone and leaves shine.
    float gloss=pow(max(0.,dot(n,normalize(sun+toEye(world)))),mix(26.,60.,wet));
    day+=vec3(.95,.97,.90)*gloss*lit.x*(.05+.32*wet*(1.-below))*(1.-below*.9);
    vec3 dark=c*(vec3(.17,.27,.43)*(direct*mix(1.,focus,.5)+wrap*.7)+vec3(.045,.085,.14)*sky);
    dark+=vec3(.20,.30,.42)*gloss*lit.x*(.03+.20*wet)*(1.-below);
    vec3 l=mix(day,dark,night);
    float z=clamp(world.z,0.,1.4)*slant;
    vec3 water=mix(vec3(.001,.026,.031),vec3(.0005,.007,.018),night);
    l=mix(l,mix(water,l,exp(-z*vec3(3.5,1.70,1.62))),below);
    // The film of water climbing the stone catches the light.
    float line=exp(-pow(abs(w)/.0024,2.))*(1.-leafy);
#ifdef PONDSIDE
    line=exp(-pow(abs(w)/.0013,2.))*(1.-leafy)*(.15+.45*smoothstep(.35,.7,texture(mineral,world*9.).g));
#endif
    l+=mix(vec3(.24,.33,.33),vec3(.05,.10,.15),night)*line*(.35+.65*lit.y);
    l=l/(1.+.30*max(l.r,max(l.g,l.b)));
    pixel=vec4(pow(l*1.12,vec3(1./2.05)),1.);
}
)glsl";

// The sun's view of the fish and lilies, laid flat on the surface.
constexpr auto castVS=R"glsl(
out vec2 uv;
void main(){
    int i=gl_VertexID/2;
    float x=float(i)/32.;
    vec4 b=bones[i];
    float s=float(gl_VertexID&1)*2.-1.;
    vec2 p=b.xy+vec2(-b.w,b.z)*s*(.150-.075*x)*fish.x;
    uv=vec2(x,s);
    p=entry(vec3(p,fish.y));
    gl_Position=vec4(2.*shadeUV(p)-1.,0.,1.);
}
)glsl";
constexpr auto castFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main(){
    float t=uv.x;
    float width=smoothstep(.0,.16,t)*(1.-smoothstep(.45,.86,t)*.82);
    // The tail fin spreads again behind its narrow root.
    width=max(width,.75*smoothstep(.86,1.,t));
    float a=1.-smoothstep(width*.62,width*.95+.01,abs(uv.y));
    pixel=vec4(a,0.,0.,1.);
}
)glsl";

constexpr auto carpVS=R"glsl(
layout(location=0) in vec3 local;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 mat;
out vec2 uv;
out vec3 world,N;
out float weight;
#ifdef ULTRA
out vec3 skinPoint,spineAxis,acrossAxis;
#endif
vec3 pitch(vec3 v) {
    float x=dot(v.xy,location.xy);
    return vec3(v.xy+location.xy*((location.z-1.)*x-location.w*v.z),location.z*v.z+location.w*x);
}
flat out int part;
void main() {
    vec3 p=local, n=normal;
    part=int(mat.z+.5);
    uv=mat.xy;
    float f=mat.w,phase=fish.z;
#ifdef ULTRA
    skinPoint=local;
#endif
    float side=sign(p.y),air=.5+.5*sin(variation.x*.875);
    if(part==0) {
        float g=p.x-.205+.05*n.y*n.y;
        float lift=smoothstep(-.066,-.012,g)*(1.-smoothstep(-.012,.012,g));
        // Only the lower cheeks move. The skull stays smooth across the back.
        p.y+=.0028*side*air*air*lift*smoothstep(.58,.98,abs(n.y));
        p.z+=.011*(1.-air)*(1.-smoothstep(.0,.045,p.x));
#ifdef ULTRA
        skinPoint.z=g;
#endif
    } else if(part==1 || part==6) {
        float a=variation.x+side*(.45+.63*variation.y)-f*.86-4.*p.x;
        a-=.31*cos(a);
        float fold=.63-.31*variation.y+(.26+.16*variation.y)*sin(a);
        float len=f*(part==1?.14:.059);
        p.x+=len*sin(fold);
        p.y-=side*len*(1.-cos(fold));
        p.z+=len*(.40*cos(a)-.07+.046*sin(2.*a+24.*p.x));
        n.y-=side*.50*cos(a);
        n.x+=.22*sin(a);
    } else if(part==2) {
        float lag=phase-1.53*f-3.1*abs(p.y);
        float edge=f*f;
        p.y*=1.+f*(.086*cos(2.*lag)-.084+.10*variation.y);
        p.y+=.007*edge*sin(lag-1.);
        p.z+=edge*(.023*variation.w*cos(lag)+.006*sin(2.*variation.x+68.*p.y));
        n.y+=.54*edge*sin(lag);
        n.x-=.2*f*cos(lag);
    } else if(part==3) {
        float edge=sin(3.14159*f)*(1.-abs(p.y)*108.);
        p.y+=edge*(.015*sin(phase-4.5*f)+.006*sin(2.*variation.x-13.*f));
    } else if(part==5) {
        p.x+=f*.009*sin(phase*1.5+p.y);
        p.y+=f*f*.005*sin(variation.x-2.*f);
    }
    float t=clamp(32.*p.x,0.,32.);
    int i=int(t);
    vec4 joint=mix(bones[i],bones[i+1],fract(t));
    vec2 tangent=normalize(joint.zw);
    vec2 across=vec2(-tangent.y,tangent.x);
    float scale=fish.x;
    vec3 pivot=vec3(bones[9].xy,fish.y);
    world=pivot+pitch(vec3(joint.xy-pivot.xy+across*p.y*scale,scale*p.z));
    world.xy-=.010*world.z*refraction(world.xy);
#ifdef ULTRA
    spineAxis=pitch(vec3(tangent,0));
    acrossAxis=pitch(vec3(across,0));
#endif
    float curve=32.*dot(bones[i+1].zw-bones[i].zw,across);
    n.x/=max(.38,1.-curve*p.y);
    N=pitch(vec3(tangent*n.x+across*n.y,n.z));
    weight=f;
    gl_Position=project(world);
}
)glsl";
constexpr auto carpFS=R"glsl(
in vec2 uv;
in vec3 world,N;
in float weight;
#ifdef ULTRA
in vec3 skinPoint,spineAxis,acrossAxis;
#endif
flat in int part;
out vec4 pixel;
void main() {
    vec4 sampleColor=texture(pigment,uv);
    vec3 tint=sampleColor.rgb/max(.062,sampleColor.a);
    float a=1.;
    if(part==1 || part==2) {
        if(sampleColor.a<.085) discard;
        a=sampleColor.a*(.88-.26*weight);
#ifdef ULTRA
        a*=part==1?1.-smoothstep(.91,.98,weight):smoothstep(.0,.19,weight);
        if(a<.02) discard;
#endif
        tint*=vec3(1.,1.036,1.014);
    } else if(part==5) {
        tint=vec3(.94,.69,.42);
        a=.64;
    } else if(part==6) {
#ifdef ULTRA
        tint=vec3(.83,.77,.65);
#else
        tint=vec3(.96,.88,.71)*(.84+.11*cos(54.*uv.x));
#endif
        a=.42-.14*weight;
    } else if(part==0 && sampleColor.a<.65) {
        vec2 safe=vec2(uv.x,mix(uv.y,fish.w,.34));
        vec4 extra=textureLod(pigment,safe,1.);
        tint=mix(extra.rgb/max(.12,extra.a),tint,smoothstep(.18,.68,sampleColor.a));
    }
    vec3 n=normalize(N), eye=toEye(world);
    if(dot(n,eye)<0.) n=-n;
#ifdef ULTRA
    float pearl=0.;
    if(part==0) {
        float x=skinPoint.x,g=skinPoint.z;
        float mask=smoothstep(.19,.26,x)*(1.-smoothstep(.73,.825,x))*smoothstep(.06,.92,-n.z);
        pearl=scales(skinPoint.xy*vec2(24.,20.),mask*.91*(1.-weight),spineAxis,acrossAxis,n,tint);
        float air=.5+.5*sin(variation.x*.875);
        float slit=(1.-smoothstep(.001,.014,abs(g)))*smoothstep(.61,.99,abs(n.y));
        tint*=1.-slit*(.04+.11*air);
        float mouth=length(skinPoint.xy/vec2(.005+.010*(1.-air)+.014*variation.z,.023));
        tint=mix(vec3(.14,.044,.027),tint,smoothstep(.48,.9,mouth));
    } else if(part==1 || part==2 || part==6) {
        float ray=part==2?atan(skinPoint.y,skinPoint.x-.69)*34.:
                  part==1?(skinPoint.x-.26)*122./(.55+weight):
                  uv.x*14.;
        float rib=finRay(ray,weight);
        float through=clamp(-dot(N,sun),0.,1.);
        tint*=vec3(1.)+.14*through-vec3(.13,.21,.28)*rib;
        a*=.92+.08*rib;
    }
#endif
    vec3 h=normalize(sun+eye);
    vec3 w=wave(world.xy*1.27);
    float lit=max(0.,dot(n,sun));
    float spec=pow(max(0.,dot(n,h)),44.);
    float highlight=.088*spec;
    vec3 c=tint*(.687+.431*lit+.245*w.z*lit)+vec3(.98,1.,.94)*highlight;
#ifdef ULTRA
    c+=vec3(1.,.94,.74)*(.095*pow(clamp(dot(n,h),0.,1.),82.)+
                         pearl*(.055+.44*pow(clamp(dot(n,h),0.,1.),24.)));
    if(part==4) c=cornea(uv,vec3(.62,.44,.18),clamp(dot(n,h),0.,1.),true);
#else
    if(part==4) {
        float shine=pow(max(0.,dot(h,n)),32.);
        c=mix(vec3(.007,.008,.019),vec3(.43,.34,.17),smoothstep(.74,.95,abs(n.z-.04)));
        c+=vec3(.8,.95,1.)*shine;
    }
#endif
    float z=clamp(world.z,0.,.58)*slant;
    vec3 water=vec3(.009,.172,.163);
    c=mix(water,c,exp2(-z*vec3(1.54,1.09,.97)));
    vec3 moon=c*vec3(.32,.409,.515)+vec3(.0,.021,.034)*(.32+.67*lit);
    moon+=vec3(.058,.104,.142)*spec;
    pixel=vec4(mix(c,moon,night)*a,a);
}
)glsl";

// Leaves and petals. Everything bobs and turns about its stem.
constexpr auto lilyVS=R"glsl(
layout(location=0) in vec3 anchor;
layout(location=1) in vec3 local;
layout(location=2) in vec3 normal;
layout(location=3) in vec4 info;
out vec2 uv;
out vec3 N,world;
out float phase;
flat out int kind;
void main(){
    kind=int(info.z+.5);
    uv=info.xy; phase=info.w;
    float k=info.w;
    float theta=.049*sin(time*.44+k);
    mat2 turn=mat2(cos(theta),sin(theta),-sin(theta),cos(theta));
    vec2 centre=anchor.xy+.006*vec2(sin(.37*time+anchor.x*5.+k),cos(.44*time+anchor.y*7.+k));
    vec2 tilt=.05*vec2(sin(.87*time+k),cos(.71*time+k*1.7));
    vec3 q=vec3(turn*local.xy,local.z);
    q.z+=dot(q.xy,tilt);
    N=normalize(vec3(turn*normal.xy-tilt*normal.z,-normal.z));
    world=vec3(centre+q.xy*anchor.z,-.006-anchor.z*q.z);
    if(variation.x>.5) {
        // Into the map of shadows.
        gl_Position=vec4(2.*shadeUV(entry(world))-1.,0.,1.);
        return;
    }
    gl_Position=project(world);
}
)glsl";
constexpr auto lilyFS=R"glsl(
in vec2 uv;
in vec3 N,world;
in float phase;
flat in int kind;
out vec4 pixel;
void main() {
    if(variation.x>.5) {pixel=vec4(0.,1.,0.,1.); return;}
    if(kind==7) {
        float a=.62*(1.-smoothstep(.25,1.,uv.y));
        pixel=vec4(0.,.004,.003,1.)*a;
        return;
    }
    vec3 n=normalize(N), eye=toEye(world);
    if(dot(n,eye)<0.) n=-n;
    vec3 c, through;
    float gloss=.0, shine=30.;
    vec4 a=texture(mineral,vec3(world.xy*7.,phase)), f=texture(mineral,vec3(world.xy*31.,phase*2.));
    if(kind<3) {
        float r=uv.y, s=uv.x;
        // Main ribs fork towards the rim. Between them lies a finer net.
        float ribs=17., p=abs(fract(s*ribs)-.5)*2.;
        float line=smoothstep(1.-.10/max(r*3.,.35),1.,p);
        float split=smoothstep(.45,.62,r), q=abs(fract(s*ribs+.25+.25*(r-.5))-.5)*2.;
        line=max(line,split*.65*smoothstep(1.-.075/max(r*2.,.3),1.,q));
        c=kind==0?vec3(.016,.080,.018):kind==1?vec3(.038,.118,.016):vec3(.050,.092,.020);
        c*=.78+.40*a.r+.22*f.r;
        c=mix(c,vec3(.105,.185,.045),line*.52);
        c=mix(c,vec3(.12,.19,.045),(1.-smoothstep(.0,.13,r))*.75);
        // Age shows at the rim, in browns and yellows.
        float age=kind==2?.95:kind==1?.42:.22;
        c=mix(c,vec3(.16,.072,.018),age*smoothstep(.62,1.02,r+.22*(a.g-.5))*(.45+.55*f.g));
        c=mix(c,vec3(.11,.022,.014),.8*smoothstep(.965,.99,r));
        n=normalize(n+vec3((f.gb-.5)*.16+(a.gb-.5)*.14,0.));
        through=c*vec3(1.1,1.5,.5)*.14;
        gloss=.15; shine=38.;
    } else if(kind==6) {
        c=mix(vec3(.62,.24,.012),vec3(.92,.60,.06),uv.y);
        through=c*.45; gloss=.05;
    } else {
        float t=uv.y;
        vec3 pale=kind==4?vec3(.72,.70,.58):kind==3?vec3(.74,.50,.50):vec3(.66,.24,.34), deep=kind==4?vec3(.78,.77,.72):kind==3?vec3(.66,.155,.27):vec3(.50,.022,.13);
        c=mix(pale,deep,smoothstep(.05,.95,t));
        c=mix(c,vec3(.88,.74,.36),.55*(1.-smoothstep(.0,.24,t)));
        float veins=.5+.5*cos(uv.x*24.+sin(t*4.)*.7);
        c*=.90+.10*veins+.06*(f.r-.5);
        through=c*c*.34; gloss=.06; shine=18.;
    }
    float d=dot(n,sun);
    float light=max(0.,d);
    vec3 h=normalize(sun+eye);
    float spec=pow(max(0.,dot(n,h)),shine)*gloss;
    // Petals shade one another towards the middle of the blossom.
    float room=kind<3?1.:kind==6?.9:mix(.50,1.,smoothstep(.0,.55,uv.y));
    vec3 day=(c*(vec3(1.62,1.50,1.24)*light+vec3(.40,.52,.56)*(.5-.5*n.z))+through*1.6)*room+vec3(.95,1.,.92)*spec*1.7;
    vec3 dark=(c*(vec3(.19,.30,.48)*light+vec3(.050,.092,.15)*(.5-.5*n.z))+through*vec3(.14,.22,.34))*room+vec3(.20,.32,.46)*spec;
    vec3 l=mix(day,dark,night);
#ifdef PONDSIDE
    // From the side the hollow of each petal shows, darker than its rim.
    if(kind>2 && kind<6) l*=.40+.30*light*light+.16*smoothstep(.2,1.,uv.y)-.10*(1.-abs(uv.x));
#endif
    l=l/(1.+.30*max(l.r,max(l.g,l.b)));
    pixel=vec4(pow(l*1.12,vec3(1./2.05)),1.);
}
)glsl";

// The sky canopy is reflected at the surface. Its normal comes from two
// drifting sets of ripples, separate from the weak refraction below.
constexpr auto reflectionFS=R"glsl(
in vec2 tex;
out vec4 pixel;
void main(){
    vec2 p=(tex-.5)*vec2(aspect,1.);
    vec2 q=vec2(p.x,p.y*1.6);
    vec3 a=texture(waves,q*.91+drift.xy).rgb;
    vec3 b=texture(waves,q.yx*1.37+drift.zw+.10*a.xy).grb;
    vec2 shift=a.xy+b.xy-1.;
#ifdef PONDSIDE
    {
    // The mirrored ray leaves for the canopy, or meets the far bank first.
    vec3 world=vec3(p,0.), eye=toEye(world);
    vec3 n=normalize(vec3(shift*vec2(.10,.17),-1.));
    vec3 r=reflect(-eye,n);
    float fresnel=.02+.98*pow(1.-max(0.,dot(n,eye)),5.);
    float reach=(p.y+.56)/max(.05,-r.y), height=reach*-r.z;
    vec2 at=vec2(p.x+r.x*reach,height);
    vec4 leaves=texture(mineral,vec3(at*vec2(3.1,2.3),.4));
    float bank=1.-smoothstep(.16,.34,height+.16*(leaves.r-.5));
    vec2 up=r.xy/max(.2,-r.z);
    float open=texture(sky,vec2(.5,.45)+up*vec2(.16,.30)+p*vec2(.12/aspect,.10)).r;
    vec3 heaven=mix(vec3(.50,.70,.80),vec3(.055,.105,.19),night)*(.16+1.25*open);
    vec3 green=mix(vec3(.050,.082,.030),vec3(.006,.013,.019),night)*(.35+1.3*leaves.g);
    // Boulders stand along the water, so their grey comes first.
    float stones=(1.-smoothstep(.045,.10,height+.05*(leaves.b-.5)))*smoothstep(.30,.42,texture(mineral,vec3(at.x*1.7,.3,.8)).r);
    green=mix(green,mix(vec3(.21,.21,.18),vec3(.026,.036,.052),night)*(.6+.7*leaves.r),stones);
    vec3 seen=mix(heaven,green*2.2,bank);
    float f=clamp(.05+fresnel*3.,0.,.75);
    // Small facets that point the sun at the viewer.
    vec2 fine=texture(waves,p*vec2(4.7,6.1)+drift.zw*3.).xy+texture(waves,p.yx*vec2(7.3,5.2)-drift.xy*2.).yx-1.;
    float spark=pow(max(0.,dot(normalize(vec3(shift*.34+fine*.62,-1.)),normalize(sun+eye))),900.);
    vec3 glitter=mix(vec3(1.,.96,.84),vec3(.30,.42,.56),night)*spark*(1.-bank)*.30;
    pixel=vec4(seen*f+glitter,f);
    return;
    }
#endif
    vec2 coord=vec2(tex.x,tex.y)+shift*vec2(.022,.056);
    vec3 c=texture(sky,coord).rgb;
    float intensity=1.-smoothstep(.0,.55,abs(coord.y-.098));
    float glint=pow(max(0.,1.-length(shift+vec2(.07,-.03))*1.53),19.);
    float f=glint*.58*intensity*c.r;
    float alpha=c.r*(.104+.136*intensity);
    vec3 light=vec3(.54,.794,.86);
    float moon=exp(-4.1*length((coord-vec2(.685,.186))*vec2(aspect,1.)));
    vec3 skyColor=mix(light*alpha+f,vec3(.287,.556,.934)*(alpha*.44+f*.57+moon*moon*.28*c.r),night);
    pixel=vec4(skyColor,alpha*.76);
}
)glsl";

constexpr auto ringVS=R"glsl(
out vec2 local;
out float age;
void main(){
    age=location.z;
    local=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    float r=.022+.196*age;
    vec2 p=location.xy+local*r;
    gl_Position=project(vec3(p,0.));
}
)glsl";
constexpr auto ringFS=R"glsl(
in vec2 local;
in float age;
out vec4 pixel;
void main(){
    float r=length(local);
    float d=(r-.89)*(.022+.196*age);
    float ring=cos(342.*d+age*5.6)*exp(-d*d*1230.)*(1.-smoothstep(.85,1.,r));
    float strength=ring*smoothstep(.0,.114,age)*(1.-smoothstep(.19,1.,age));
    vec3 color=mix(vec3(.45,.83,.84),vec3(.165,.42,.61),night);
    pixel=vec4(color*max(0.,strength)*.32,abs(strength)*.252);
}
)glsl";

constexpr auto motesVS=R"glsl(
out vec2 uv;
out float k;
void main() {
    k=float(gl_InstanceID);
    vec2 seed=fract(sin(k*vec2(137.11,83.199))*6341.45);
    vec2 p=fract(seed+time*vec2(.00131,-.00198))-.5;
    p.x=p.x*aspect+.025*sin(time*.39+k+11.*p.y);
    p.y+=.013*cos(time*.31+k);
    uv=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    float a=k+time*(.18+seed.x*.36);
    float scale=k<24.?.003+seed.y*.004:.00053+seed.x*.00143;
    p+=mat2(cos(a),sin(a),-sin(a),cos(a))*(k<24.?vec2(.65,1.27):vec2(1.))*uv*scale;
    gl_Position=project(vec3(p,0.));
}
)glsl";

constexpr auto motesFS=R"glsl(
in vec2 uv;
in float k;
out vec4 pixel;
void main(){
    float r=length(uv);
    float a=.51*(1.-smoothstep(.05,1.,r));
    vec3 c=vec3(.91,.94,.67);
    if(k<24.) {
        a=.81*(1.-smoothstep(.71,1.,r));
        c=mix(vec3(.93,.41,.46),vec3(1.,.88,.80),.5+.5*uv.y);
    }
    c*=mix(1.,.46,night);
    pixel=vec4(c*a,a);
}
)glsl";
