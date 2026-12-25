#pragma once

constexpr auto pondGLSL=R"glsl(#version 330 core
uniform float night;
uniform float aspect;
uniform float time;
uniform sampler2D bottomMap;
uniform sampler2D pigment;
uniform sampler2D waves;
uniform sampler2D flowers;
uniform sampler2D sky;
uniform vec4 drift;
uniform vec4 fish;
uniform vec4 bones[34];
uniform vec4 location;
uniform vec4 variation;

vec4 project(vec3 p) {
    return vec4(2.*p.x/aspect,-2.*p.y,1.45*p.z-.52,1.);
}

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

constexpr auto fullVS=R"glsl(
out vec2 tex;
void main(){
    tex=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(tex*vec2(2.,-2.)+vec2(-1.,1.),0.,1.);
}
)glsl";
constexpr auto floorFS=R"glsl(
in vec2 tex;
out vec4 pixel;
void main(){
    vec2 p=(tex-.5)*vec2(aspect,1.);
    vec3 w=wave(p);
    vec2 r=(tex-.5)*vec2(1.,.996)+.5;
    vec3 base=texture(bottomMap,r).rgb;
    float shore=smoothstep(.208,.496,abs(tex.x-.5))*
        smoothstep(.14,.45,abs(tex.y-.5))*step(.0,-p.x*p.y);
    vec3 c=texture(bottomMap,r+w.xy*vec2(.003,.0084)*(1.-shore)).rgb;
    c*=vec3(1.09,1.17,1.28)*(1.+w.z*.73*(1.-shore));
    c+=vec3(.007,.035,.056)*(1.-shore)*(.76+.24*cos(3.*p.x+2.*p.y));
    c=mix(c,base,shore*.78);
    c=mix(c,c*vec3(.11,.27,.42)+vec3(.0,.012,.033),night);
    pixel=vec4(c,1.);
}
)glsl";

constexpr auto carpVS=R"glsl(
layout(location=0) in vec3 local;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 mat;
out vec2 uv;
out vec3 world,N;
out float weight;
flat out int part;
void main() {
    vec3 p=local, n=normal;
    part=int(mat.z+.5);
    uv=mat.xy;
    float f=mat.w,phase=fish.z;
    if(part==1 || part==6) {
        // Each paddle sweeps backwards and down, then feathers on recovery.
        float a=phase*.5+sign(p.y)*.59+f*.83;
        float back=(.32+.30*sin(a))*f;
        p.x+=.101*back;
        p.y*=1.-.19*back;
        p.z+=f*(.046*cos(a)-.011);
        n.y-=sign(p.y)*.51*cos(a);
        n.x+=.13*sin(a);
    } else if(part==2) {
        p.z+=.018*f*cos(phase-5.9*f)+p.y*.47*sin(phase-.92);
        p.y*=.88+.11*cos(phase*2.);
    } else if(part==3) {
        p.y+=.01*sin(phase-3.8*f)*f;
    } else if(part==5) {
        p.x+=f*.009*sin(phase*1.5+p.y);
    }
    float t=clamp(32.*p.x,0.,32.);
    int i=int(t);
    vec4 joint=mix(bones[i],bones[i+1],fract(t));
    vec2 tangent=normalize(joint.zw);
    vec2 across=vec2(-tangent.y,tangent.x);
    float scale=fish.x;
    world=vec3(joint.xy+across*p.y*scale,fish.y+scale*p.z);
    world.xy-=.010*world.z*refraction(world.xy);
    N=vec3(tangent*n.x+across*n.y,n.z);
    weight=f;
    gl_Position=project(world);
}
)glsl";
constexpr auto carpFS=R"glsl(
in vec2 uv;
in vec3 world,N;
in float weight;
flat in int part;
out vec4 pixel;
void main() {
    vec4 sampleColor=texture(pigment,uv);
    vec3 tint=sampleColor.rgb/max(.062,sampleColor.a);
    float a=1.;
    if(part==1 || part==2) {
        if(sampleColor.a<.085) discard;
        a=sampleColor.a*(.88-.26*weight);
        tint*=vec3(1.,1.036,1.014);
    } else if(part==5) {
        tint=vec3(.94,.69,.42);
        a=.64;
    } else if(part==6) {
        tint=vec3(.96,.88,.71)*(.84+.11*cos(54.*uv.x));
        a=.42-.14*weight;
    } else if(part==0 && sampleColor.a<.65) {
        vec2 safe=vec2(uv.x,mix(uv.y,fish.w,.34));
        vec4 extra=textureLod(pigment,safe,1.);
        tint=mix(extra.rgb/max(.12,extra.a),tint,smoothstep(.18,.68,sampleColor.a));
    }
    vec3 n=normalize(N);
    if(n.z>0.) n=-n;
    vec3 sun=vec3(-.322,-.448,-.832);
    vec3 h=normalize(sun+vec3(0,0,-1));
    vec3 w=wave(world.xy*1.27);
    float lit=max(0.,dot(n,sun));
    float spec=pow(max(0.,dot(n,h)),44.);
    float highlight=.088*spec;
    vec3 c=tint*(.687+.431*lit+.245*w.z*lit)+vec3(.98,1.,.94)*highlight;
    if(part==4) {
        float shine=pow(max(0.,dot(h,n)),32.);
        c=mix(vec3(.007,.008,.019),vec3(.43,.34,.17),smoothstep(.74,.95,abs(n.z-.04)));
        c+=vec3(.8,.95,1.)*shine;
    }
    float z=clamp(world.z,0.,.58);
    vec3 water=vec3(.009,.172,.163);
    c=mix(water,c,exp2(-z*vec3(1.54,1.09,.97)));
    vec3 moon=c*vec3(.32,.409,.515)+vec3(.0,.021,.034)*(.32+.67*lit);
    moon+=vec3(.058,.104,.142)*spec;
    pixel=vec4(mix(c,moon,night)*a,a);
}
)glsl";

constexpr auto shadowVS=R"glsl(
out vec2 uv;
void main(){
    int i=gl_VertexID/2;
    float x=float(i)/32.;
    vec4 b=bones[i];
    float s=float(gl_VertexID&1)*2.-1.;
    float radius=.167-.080*x+.015*fish.y;
    vec2 p=b.xy+vec2(-b.w,b.z)*s*radius*fish.x+vec2(.080,.126)*(.68-fish.y);
    p+=.006*refraction(p);
    uv=vec2(x,s);
    gl_Position=project(vec3(p,.77));
}
)glsl";

constexpr auto shadowFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main(){
    float t=uv.x;
    float profile=smoothstep(.0,.185,t)*(1.-smoothstep(.42,.985,t));
    float shadow=profile*(1.-smoothstep(.09,.97,abs(uv.y)))*(.65+.26*fish.y);
    pixel=vec4(.001,.009,.016,1.)*shadow;
}
)glsl";

// Each flower is a raised bowl above the water. Leaves have a slight curl
// around the edge. Their positions bob and yaw around anchored stems.
constexpr auto lilyVS=R"glsl(
layout(location=0) in vec3 anchor;
layout(location=1) in vec4 point;
layout(location=2) in vec4 info;
out vec2 uv;
out float slope,brightness;
flat out int kind;
void main(){
    kind=int(info.z);
    vec2 local=point.xy;
    float k=info.y;
    float theta=info.x+.049*sin(time*.44+k);
    vec2 dir=vec2(cos(theta),sin(theta));
    vec2 p=mat2(dir,vec2(-dir.y,dir.x))*local;
    float r=length(local);
    float tilt=.11*sin(.87*time+k);
    float rise=kind<3?.068*r*r:.26*(1.-smoothstep(.0,.84,r))+.27*r*r;
    vec2 centre=anchor.xy+.006*vec2(sin(.37*time+anchor.x*5.+k),cos(.44*time+anchor.y*7.+k));
    vec3 position=vec3(centre+p*anchor.z, -.04-info.w-anchor.z*(rise+tilt*p.x));
    if(variation.x>.5) position.xy+=vec2(.009,.012);
    uv=point.zw;
    brightness=.93+.078*sin(k*12.);
    slope=dot(p,vec2(-.72,-.67))*(kind<3?.18:.13)+tilt*.52;
    gl_Position=project(position);
}
)glsl";
constexpr auto lilyFS=R"glsl(
in vec2 uv;
in float slope,brightness;
flat in int kind;
out vec4 pixel;
void main() {
    if(variation.x>.5) {
        float a=textureLod(flowers,uv,5.).a*.54;
        pixel=vec4(.005,.014,.010,1.)*a;
        return;
    }
    vec4 flower=texture(flowers,uv);
    if(flower.a<.04) discard;
    vec3 tint=flower.rgb*(brightness+slope);
    if(kind<3) tint*=vec3(.76,.90,.85);
    else tint*=1.105;
    vec3 moon=kind<3?vec3(.13,.238,.46):vec3(.42,.44,.59);
    pixel=vec4(mix(tint,tint*moon+vec3(.0,.015,.028)*flower.a,night),flower.a);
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
