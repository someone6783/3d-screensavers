#pragma once
// The tank is viewed through a single continuous piece of glass. Highlights
// and the meniscus follow its physical sides, even at the display boundary.
constexpr auto glassFS=R"glsl(
in vec2 uv;
out vec4 pixel;
uniform sampler2D flow;
void main() {
    float x=min(uv.x,1.-uv.x)*eye.w, y=uv.y;
    vec2 sampleUV=vec2(uv.x*eye.w*1.56,y*3.);
    float ripple=texture(flow,sampleUV+current.xy).r-.5;
    float line=.028+.004*ripple+.0006*sin(uv.x*146.+clockData.x*2.);
    float glass=1.-smoothstep(.0,.021,x);
    vec3 tint=vec3(.38,.79,.73);
    float alpha=.38*glass;
    vec3 c=tint*.37*glass;
    float edge=1.-smoothstep(.0,.0018,abs(x-.009));
    c+=tint*edge*.27;
    float streak=abs(fract(uv.x*.99+y*.12+.103)-.39);
    c+=vec3(.011,.023,.024)*(1.-smoothstep(.006,.036,streak));
    if(y<line+.008) {
        float d=abs(y-line);
        float sparkle=.35+.37*texture(flow,sampleUV.yx+current.zw).b;
        c+=tint*(1.-smoothstep(.0,.0025,d))*sparkle;
        if(y<line-.0015) {
            alpha=.98;
            c=tint*(.043+.094*smoothstep(.010,line,y)+.17*(1.-smoothstep(.0,.0012,abs(y-.014))));
        }
    }
    if(y>.976) {
        float f=1.-smoothstep(.0,.002,abs(y-.981));
        c+=vec3(.18,.174,.137)*f;
        if(y>.983) {c=vec3(.021,.030,.029)+.077*vec3(1.)*(1.-smoothstep(.0,.003,abs(y-.986)));alpha=1.;}
    }
    if(x<.004 || y<.009 || y>.995) {c=vec3(.012,.016,.017);alpha=1.;}
    pixel=vec4(c*mix(vec3(1),vec3(.28,.35,.48),night),alpha);
}
)glsl";

constexpr auto terrainVS=R"glsl(
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 color;
layout(location=3) in vec2 info;
out vec3 world,N,tint;
out vec2 param;
flat out int type;
void main(){
    world=position;
    type=int(255.*color.w+.5);
    if(type==2 || type==3) {
        float a=clockData.x*1.45+position.x*3.9+position.z*11.;
        float h=clamp(.42-world.y,0.,.9);
        world.xz+=h*info.y*(vec2(.041,.021)*sin(a)+vec2(.025,-.012)*cos(a*.67));
    }
    if(type==6) {
        float a=clockData.x*1.31+position.x*4.7+position.z*9.;
        world.xz+=info.x*(vec2(.041,.018)*sin(a)+vec2(.022,-.010)*cos(a*.61));
    }
    tint=color.xyz;
    N=normal;
    param=info;
    gl_Position=project(world);
}
)glsl";
constexpr auto terrainFS=R"glsl(
in vec3 world,N,tint;
uniform sampler3D mineral;
uniform sampler2D pebbles;
in vec2 param;
flat in int type;
void main(){
    vec3 n=normalize(N);
    vec3 v=normalize(eye.xyz-world);
    float ray=caustic(world), d=dot(n,sun), vis=shadow(world,d);
    vec3 c=tint;
    if(type==0) {
        // Seen almost edge on, a flat pebble would vanish. Stretching the
        // stones away from the viewer gives them back their height.
        vec2 uv=world.xz*vec2(3.7,1.21);
        vec3 gravel=texture(pebbles,uv).rgb;
        c=gravel*(.71+.29*texture(grain,world.xz*1.28).r);
        c*=1.-.47*smoothstep(.48,1.32,abs(world.x));
    } else if(type==1) {
        vec4 rough=texture(mineral,world*8.);
        vec4 fine=texture(mineral,world*23.);
        float vein=1.-smoothstep(.0,.028,abs(rough.x+fine.y*.12-.52));
        c*=.57+.61*rough.x+.29*fine.z;
        c+=vec3(.21,.20,.16)*vein;
        n=normalize(n+(rough.yzw-.5)*.47);
        d=dot(n,sun);
    } else if(type==5) {
        float graininess=texture(grain,vec2(param.x*2.1+sin(param.y*13.)*.053,param.y*.27)).g;
        c*=.26+graininess*1.5;
        c*=1.-.21*sin(param.x*137.+graininess*6.);
    } else if(type==4) {
        c*=.54+.66*texture(mineral,world*57.).z;
    } else if(type==6) {
        // Thin leaves pass on some of the light that falls on their far side.
        n=faceforward(n,-v,n);
        float through=dot(n,sun);
        d=max(through,-.72*through)*.74+.43;
        c*=vec3(.32,.33,.28)+vec3(1.34,1.12,.80)*param.y;
        c+=c*vec3(.55,.42,.0)*max(0.,-through)*param.y;
        vis=.30+.70*vis;
    } else {
        float u=abs(param.x),t=param.y;
        float centre=(1.-smoothstep(.0,.046,u));
        float ribs=pow(.5+.5*cos((t-u*.144)*115.),9.);
        if(type==3) ribs=.5+.5*sin(u*16.);
        c*=.81+.165*ribs+.26*t-.095*u;
        c+=vec3(.18,.24,.068)*centre;
        d=.47+.46*abs(d);
        c*=.43+.57*smoothstep(.06,.75,t);
        vis=.44+.56*vis;
        n=faceforward(n,-v,n);
    }
    c*=vec3(.32,.41,.38)+max(0.,d)*vis*(.84+ray*.32);
    c+=vec3(.74,.91,.85)*pow(max(0.,dot(normalize(v+sun),n)),41.)*.113*vis;
    c=mix(c,c*vec3(.125,.245,.418)+vec3(.002,.009,.026),night);
    c=haze(c,world,.62);
    c+=torch(world)*(tint+vec3(.14,.25,.29))*.66;
    pixel=vec4(c,1);
}
)glsl";
constexpr auto dustVS=R"glsl(
out vec2 local;
out float brightness;
flat out int bubble;
float rand(float k){return fract(sin(k*75.4+2.1)*1345.41);}
void main(){
    float k=float(gl_InstanceID),r=rand(k),s=rand(k+39.),t=clockData.x;
    local=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    float z=3.94+rand(k+32.)*1.2;
    float f=fract(s+t*(.004+.007*r));
    float x=fract(rand(k+70.)+.003*t*s);
    vec3 p=vec3((x-.5)*z*eye.w/4.4+.013*sin(f*12.+k),(.5-f)*1.17,z);
    float radius=.00058+r*r*.00119;
    brightness=(.047+.14*r)*(.8+.2*sin(t+k));
    bubble=k<146.?1:0;
    if(bubble==1){
        float sign=mod(k,2.)<1.?1.:-1.;
        float w=eye.w/3.5556;
        float rise=fract(s+t*(.139+.075*r));
        p=vec3(sign*.956*w,.375-.851*rise,4.46);
        p.x+=(rand(k+301.)-.5)*(.069+.025*rise)+.016*sin(12.*rise+k)+.005*sin(rise*38.+k)+.036*sin(3.*rise+t*.78)*rise;
        p.z+=.049*cos(12.*rise+k);
        radius=.0017+.0047*r*r+.0018*rise;
        brightness=smoothstep(0.,.039,rise)*(1.-smoothstep(.946,1.,rise))*.88;
        local.y*=1.+.084*sin(18.*t+k);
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
void main(){
    float r=length(local);
    float a=1.-smoothstep(.08,.95,r);
    vec3 c=vec3(.71,.97,.91);
    if(bubble==1) {
        float edge=smoothstep(.49,.81,r)*(1.-smoothstep(.78,.99,r));
        float glint=1.-smoothstep(.04,.39,length(local+vec2(.22,.47)));
        a=.16*a+.72*edge+glint;
        c=c*(edge*(.49-.32*local.y)+glint+.055);
    } else c*=a;
    pixel=vec4(c*mix(vec3(1.),vec3(.22,.45,.65),night),a)*brightness;
}
)glsl";
