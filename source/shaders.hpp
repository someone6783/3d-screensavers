#pragma once
constexpr const char *waterVS=R"glsl(
#version 330 core
out vec2 uv;
void main() {
    uv = vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(uv*vec2(2,-2)+vec2(-1,1),0,1);
}
)glsl";

constexpr const char *waterFS=R"glsl(
#version 330 core
in vec2 uv;
out vec4 color;
uniform float aspect;
uniform sampler2D reef;
uniform sampler2D flow;
uniform vec4 current;
uniform vec4 drift;
void main() {
    // Preserve the height of the reef on ultrawide screens. A narrow viewport
    // looks through a smaller portion of the panorama.
    vec2 p=vec2(uv.x*aspect,uv.y);
    vec2 r=(uv-.5)*vec2(min(1.,aspect/3.03),.963)+vec2(.5,.485);
    float top=1.-smoothstep(.0,.145,uv.y);
    float bed=smoothstep(.38,.84,uv.y);
    vec2 q=p*vec2(1.55,1.31+bed*.56);
    vec3 w=texture(flow,q+current.xy).rgb;
    vec3 v=texture(flow,q.yx*1.31+current.zw+(w.rg-.5)*.115).rgb;
    vec2 slope=w.rg+v.gr-1.;
    r+=slope*vec2(.00054,.0014)*(1.+top*6.2+bed*.8);
    r+=drift.xy*vec2(.0012,.0021);
    vec3 c=texture(reef,r).rgb;
    // The shafts diverge below the two bright patches of surface water.
    float a=(r.x-.37)/(1.+.82*r.y);
    float shaft=texture(flow,vec2(a*2.3+drift.z,r.y*.11+drift.w)).a-.5;
    float cone=1.-smoothstep(.0,.79,r.y);
    float terrain=smoothstep(.80,.96,uv.y+.40*pow(abs(uv.x*2.-1.),2.));
    float caustic=(min(w.b,v.b)*.56+.27*(v.b+w.b)-.25);
    c*=1.+caustic*(terrain*.29+top*.48)+shaft*.085*cone;
    c+=vec3(.085,.135,.16)*(shaft+.29)*cone*cone;
    // A gentle exposure gradient keeps the foreground in shade.
    c*=vec3(.94,.96,.98)*(1.-.185*bed-.158*pow(abs(uv.x*2.-1.),4.));
    c.g+=.04*c.b;
    c.rb*=vec2(.92+.08*top,.94+.06*top);
    c+=vec3(.0,.027,.06)*terrain;
    color=vec4(c,1);
}
)glsl";

constexpr const char *fishVS=R"glsl(
#version 330 core
layout(location=0) in vec3 point;
layout(location=1) in vec2 atlas;
layout(location=2) in vec3 normal;
layout(location=3) in vec3 joint;
uniform vec4 pose[64]; // x, y, apparent length, yaw
uniform vec4 swim[64]; // pitch, phase, effort, distance
uniform float aspect;
out vec2 coord;
out vec3 n;
out vec2 screen;
out vec3 depthFin;
void rotate(inout float x,inout float y,float a) {
    float c=cos(a),s=sin(a);
    float u=x*c-y*s;
    y=x*s+y*c; x=u;
}
void main() {
    vec4 f=pose[gl_InstanceID], s=swim[gl_InstanceID];
    vec3 p=point;
    n=normal;
    float t=p.x;
    float phase=s.y;
    // A traveling curvature wave. Tail excursion rises towards the caudal fin.
    // The cross-sections turn with the tangent and the spine shortens in x as
    // it bends, keeping the tail from stretching on a strong stroke.
    float wave=phase-5.4*t;
    float amp=(.012*(1.-t)+.112*t*t*t)*s.z;
    float bend=amp*sin(wave);
    float slope=(.336*t*t-.012)*s.z*sin(wave)-5.4*amp*cos(wave);
    float correction=t*t*t*t*t*.032*s.z*s.z;
    float sn=slope*inversesqrt(1.+slope*slope);
    float cs=inversesqrt(1.+slope*slope);
    if(joint.x>1.5) {
        float stroke=sin(phase*1.5-joint.y*1.3);
        float flap=joint.y*(.56+.44*stroke);
        p.z+=sign(p.z)*flap*.072;
        p.x-=flap*.038;
        p.y+=joint.y*cos(phase*1.5)*.028;
        n.x-=.45*flap;
    } else if(joint.x>.5) {
        p.z+=joint.y*.017*sin(wave-1.25);
        p.y+=joint.y*.004*cos(wave);
    }
    p.x-=.47+correction+sn*p.z;
    p.z=p.z*cs+bend;
    n.xz=mat2(cs,sn,-sn,cs)*n.xz;
    rotate(p.x,p.z,f.w);
    rotate(n.x,n.z,f.w);
    rotate(p.x,p.y,s.x);
    rotate(n.x,n.y,s.x);
    screen=f.xy+p.xy*f.z/(1.-p.z*f.z*.42);
    gl_Position=vec4(screen*vec2(2./aspect,-2.)+vec2(-1,1),0,1);
    coord=atlas;
    depthFin=vec3(s.w,joint.xz);
}
)glsl";

constexpr const char *fishFS=R"glsl(
#version 330 core
uniform sampler2D skin;
uniform sampler2D flow;
uniform vec4 current;
in vec2 coord;
in vec3 n;
in vec2 screen;
in vec3 depthFin;
out vec4 color;
void main() {
    vec4 tex=texture(skin,coord)*depthFin.z;
    float alpha=tex.a;
    float z=depthFin.x;
    vec3 normal=normalize(n);
    if(depthFin.y>.5 && depthFin.y<1.5) normal.z=abs(normal.z);
    float diffuse=dot(normal,vec3(-.19,-.87,.45));
    float rim=1.-abs(normal.z);
    float gleam=max(dot(normal,vec3(-.14,-.54,.83)),0.);
    float lit=texture(flow,screen*vec2(2.5,3.6)+current.xy+z*.4).b;
    float light=.934+.21*diffuse+(.195*lit-.068)*smoothstep(-.65,.90,diffuse);
    vec3 c=tex.rgb*light*vec3(1.,1.01,1.05);
    c+=vec3(.48,.85,1.)*alpha*(.08*rim*rim+.112*pow(gleam,28.)*(.56+lit));
    if(depthFin.y>.5 && depthFin.y<1.5) {
        c*=.949;
        alpha*=.941;
    }
    // Red light falls off faster than blue. Distant schools fade into the haze.
    c*=vec3(1.-.45*z,1.-.21*z,1.-.05*z);
    vec3 haze=mix(vec3(.035,.53,.76),vec3(.0,.24,.49),smoothstep(.1,.75,screen.y));
    c=mix(c,alpha*haze,z*.79);
    if(z>1.) {
        c=alpha*(vec3(.004,.184,.34)+vec3(.02,.24,.38)*((z-1.)*.85+lit*.11));
        c*=.74; alpha*=.74;
    }
    color=vec4(c,alpha);
}
)glsl";

constexpr const char *dustVS=R"glsl(
#version 330 core
uniform float aspect;
uniform float time;
uniform int bubbles;
out vec2 offset;
out float strength;
float hash(float k) { return fract(sin(k*47.62+1.037)*825.172); }
void main() {
    float k=float(gl_InstanceID);
    float seed=hash(k), speed=hash(k+47.);
    offset=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    float radius;
    vec2 pos;
    if(bubbles==1) {
        float group=mod(k,3.);
        float cycle=fract(speed+time*(.071+.019*group));
        float x=group<.5?.118:group<1.5?.392:.888;
        pos=vec2(x*aspect+.036*(seed-.5)+.014*sin(cycle*7.+seed)+.005*sin(51.*cycle+seed*4.),
                 .86-cycle*.98);
        strength=smoothstep(0.,.10,cycle)*(1.-smoothstep(.67,.88,cycle))*.62;
        radius=.0014+.0044*seed*seed;
    } else {
        float y=fract(hash(k+705.)-time*(.001+.005*speed));
        pos=vec2(fract(hash(k+372.)+time*.0015*speed)*aspect+.01*sin(y*18.+k),y);
        radius=.00064+.00158*seed*seed;
        strength=(.124+.23*speed)*(.8+.2*sin(time*.98+seed*31.));
    }
    gl_Position=vec4((pos+radius*offset)*vec2(2./aspect,-2.)+vec2(-1,1),0,1);
}
)glsl";

constexpr const char *dustFS=R"glsl(
#version 330 core
uniform int bubbles;
in vec2 offset;
in float strength;
out vec4 color;
void main() {
    float r=length(offset);
    float a=strength*(1.-smoothstep(.03,1.,r));
    if(bubbles==1) {
        float edge=(1.-smoothstep(.74,.98,r))*smoothstep(.45,.79,r);
        float spec=1.-smoothstep(.08,.36,length(offset+vec2(.26,.44)));
        a=strength*(edge*(.42-.34*offset.y)+spec);
    }
    color=vec4(vec3(.68,.93,1.)*a,a);
}
)glsl";
