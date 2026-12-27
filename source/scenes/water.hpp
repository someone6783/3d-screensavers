#pragma once
// Sunlit water beneath a moving surface, shared by the scenes that have
// one. Each scene supplies its palette as GLSL constants, prepended here.
#include "fishkit.hpp"

constexpr auto waterEnv=R"glsl(
vec3 sunAir() {return normalize(user[0].xyz);}
float level() {return mix(1.,NIGHT_LEVEL,NIGHT);}
vec3 nightTint() {return mix(vec3(1.),NIGHT_TINT*NIGHT_LEVEL,NIGHT);}
vec3 lightColor() {return SUN_RGB*nightTint();}
// Radiance of the water along d, seen from height y, without geometry.
vec3 waterTint(vec3 d,float y) {
    float u=d.y;
    vec3 c=u>0.?mix(HORIZON,ABOVE,pow(u,.85)):mix(HORIZON,BELOW,pow(-u,.55));
    float mu=max(dot(d,sunDir.xyz),0.);
    c+=GLOW_WIDE*pow(mu,6.)+GLOW_NARROW*pow(mu,48.);
    c*=exp(DEPTH_DIM*min(y-SURFACE,0.));
    return c*nightTint();
}
vec3 sunLight(vec3 p) {
    float depth=max(0.,SURFACE-p.y);
    vec3 T=exp(-SIGMA*depth/sunDir.y*.85);
    float c=causticAt(p,CAUSTIC_SCALE);
#ifdef CAUSTIC_FADE
    c*=exp(-CAUSTIC_FADE*distance(p,camPos.xyz)); // calms a busy background
#endif
    return lightColor()*T*max(.12,.72+CAUSTIC_GAIN*c);
}
vec3 ambientLight(vec3 n,vec3 p) {
    float fade=exp(DEPTH_DIM*1.15*min(p.y-SURFACE,0.));
    vec3 a=n.y>0.?mix(AMB_SIDE,AMB_UP,n.y):mix(AMB_SIDE,AMB_DOWN,-n.y);
    return a*fade*nightTint();
}
vec3 envRadiance(vec3 d,vec3 p) {
    vec3 c=waterTint(d,p.y);
    float fade=exp(DEPTH_DIM*min(p.y-SURFACE,0.));
    c+=WINDOW_RGB*smoothstep(.62,.72,d.y)*fade*level();
    return c;
}
vec3 fog(vec3 c,vec3 p) {
    vec3 d=p-camPos.xyz;
    float t=length(d);
    vec3 T=exp(-SIGMA*t);
    return c*T+waterTint(d/t,camPos.y)*(1.-T);
}
vec3 extraLight(vec3 p,vec3 n) {return vec3(0.);}
vec3 extraSpecular(vec3 p,vec3 n,vec3 v,float r) {return vec3(0.);}
)glsl";

// The surface seen from below: Snell's window, total internal reflection
// beyond it, and the water column in between.
constexpr auto waterBackgroundFS=R"glsl(
#ifndef WINDOW_EDGE
#define WINDOW_EDGE 5. // lower for a softer edge
#endif
in vec2 uv;
out vec4 pixel;
vec3 sky(vec3 r) {
    vec3 s=sunAir();
    float h=max(r.y,0.);
    vec3 c=mix(vec3(.75,.88,1.)*2.2,vec3(.25,.5,1.)*1.6,pow(h,.5));
    float mu=max(dot(r,s),0.);
    c+=vec3(1.,.9,.7)*(pow(mu,1200.)*400.+pow(mu,30.)*1.5);
#ifdef SKY_TREES
    // Overhanging branches and leaves frame the window.
    float leaves=fbm3(vec3(r.xz*3.1,.3))*.7+fbm3(vec3(r.xz*9.,.7))*.3;
    float edge=smoothstep(.97,.55,h);
    c*=mix(1.,.07+.2*smoothstep(.55,.42,leaves),smoothstep(.48,.6,leaves+edge*.35));
#endif
    vec3 night=mix(vec3(.02,.03,.07),vec3(.005,.01,.03),h)+vec3(.8,.85,1.)*(pow(mu,2000.)*90.+pow(mu,40.)*.2);
    return mix(c,night*.35,NIGHT);
}
void main() {
    vec3 d=viewRay(uv*2.-1.);
    vec3 c;
    if(d.y>.001) {
        float t=(SURFACE-camPos.y)/d.y;
        vec3 hit=camPos.xyz+d*t;
        vec2 q=hit.xz*SURFACE_SCALE;
        vec3 a=texture(causticTex,q+drift.xy*.6).xyz;
        vec3 b=texture(causticTex,q.yx*1.37+drift.zw*.6+.31).xyz;
        vec3 e=texture(causticTex,q*3.7+drift.zw*1.3).xyz;
        vec3 f=texture(causticTex,q.yx*9.1-drift.xy*2.1).xyz;
        vec2 slope=((a.xy+b.yx-1.)*.2+(e.xy-.5)*.22+(f.yx-.5)*.16)*SURFACE_CHOP/(1.+t*.015);
        vec3 N=normalize(vec3(slope.x,1.,slope.y));
        vec3 r=refract(d,-N,1.333);
        vec3 rd=reflect(d,-N);
        vec3 T=exp(-SIGMA*t);
        vec3 inscatter=waterTint(d,camPos.y)*(1.-T);
#ifdef MIRROR_TEX
        // The underside reflects the scene below; the reflection pass has
        // already attenuated it along the whole path.
        vec2 ruv=uv+N.xz*vec2(.6,1.)*(.09/(1.+t*.3));
        vec3 mirror=texture(sceneTex0,ruv).rgb*MIRROR_GAIN;
#else
        vec3 mirror=(waterTint(rd,SURFACE)*MIRROR_GAIN)*T+inscatter;
#endif
        if(dot(r,r)<.01) c=mirror;
        else {
            float ct=max(dot(r,N),0.);
            float F=.02+.98*pow(1.-ct,WINDOW_EDGE);
            vec3 through=sky(r)+lightColor()*.05*pow(a.z*b.z,2.)*smoothstep(.55,.75,d.y);
            c=(through*T+inscatter)*(1.-F)+mirror*F;
        }
    } else c=waterTint(d,camPos.y);
    pixel=vec4(c,1.);
}
)glsl";

// Suspended particles in a box that wraps around the camera. Up to six
// moving sources make plankton glow at night (user[1..6], w = radius; a
// scene that uses those for more says which ones with GLOW_SLOT):
// instances past snowCount are dinoflagellates in a world-fixed box that
// wraps around each source, so they flash as a fish swims through them.
constexpr auto waterSnowVS=R"glsl(
#ifndef GLOW_SLOT
#define GLOW_SLOTS 6
#define GLOW_SLOT(i) (i+1)
#endif
uniform int snowCount;
uniform int glowCount;
out vec2 vQuad;
out vec3 vColor;
void main() {
    vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    vQuad=q;
    if(gl_InstanceID>=snowCount) {
        int k=gl_InstanceID-snowCount, source=k/glowCount;
        float id=float(k);
        vec4 S=source<GLOW_SLOTS?user[GLOW_SLOT(source)]:vec4(0.);
        vec3 h=vec3(hash11(id*.917+.31),hash11(id*1.13+.57),hash11(id*.371+.93));
        vec3 box=vec3(S.w*2.);
        if(S.w<=0. || NIGHT<.01) {vColor=vec3(0.); gl_Position=vec4(2.,2.,2.,1.); return;}
        vec3 p=S.xyz+mod(h*box*7.-S.xyz+box*.5,box)-box*.5;
        p.y=min(p.y,SURFACE-.03);
        vec3 o=p-S.xyz;
        float g=sat(1.-dot(o,o)/(S.w*S.w));
        float flick=pow(.5+.5*sin(TIME*rate(5.+4.*h.x)+id*2.3),6.);
        float dist=length(p-camPos.xyz);
        float size=SNOW_SIZE*.8;
        float r=max(size,dist*TANFOV*2./clipInfo.w*1.25);
        vColor=vec3(.2,.8,1.)*g*g*g*flick*60.*(size*size/(r*r))*exp(-SIGMA*dist)*NIGHT;
        gl_Position=viewProj*vec4(p+(camRight.xyz*q.x+camUp.xyz*q.y)*r,1.);
        return;
    }
    float id=float(gl_InstanceID);
    vec3 h=vec3(hash11(id*.731+.13),hash11(id*1.37+.71),hash11(id*.293+.37));
    float h4=hash11(id*2.11+.5);
    vec3 box=SNOW_BOX;
    vec3 drift3=loops(SNOW_DRIFT,SNOW_BOX)*TIME+vec3(sin(TIME*.3+id),cos(TIME*.23+id*1.3),sin(TIME*.19+id*.7))*.05;
    vec3 p=camPos.xyz+mod(h*box+drift3-camPos.xyz+box*.5,box)-box*.5;
    p.y=min(p.y,SURFACE-.03);
    float dist=length(p-camPos.xyz);
    float size=SNOW_SIZE*(.25+1.2*pow(h4,5.));
    float px=dist*TANFOV*2./clipInfo.w;
    float r=max(size,px*1.25);
    float energy=size*size/(r*r);
    vec3 wp=p+(camRight.xyz*q.x+camUp.xyz*q.y)*r;
    float mu=dot((p-camPos.xyz)/dist,sunDir.xyz);
    float phase=.15+2.2*pow(max(mu,0.),5.);
    vec3 lit=sunLight(p)*shadowAt(p,.003)*phase*.5+ambientLight(vec3(0,1,0),p)*.6;
    lit*=SNOW_TINT;
    float glow=0.;
    for(int i=0;i<GLOW_SLOTS;++i) {
        vec4 S=user[GLOW_SLOT(i)];
        if(S.w<=0.) continue;
        vec3 o=p-S.xyz;
        float k=sat(1.-dot(o,o)/(S.w*S.w));
        glow+=k*k;
    }
    glow*=step(.55,h4+h.x*.3)*(.6+.4*sin(TIME*9.+id));
    lit+=vec3(.15,.75,1.)*glow*NIGHT*2.5;
    vColor=lit*energy*exp(-SIGMA*dist);
    gl_Position=viewProj*vec4(wp,1.);
}
)glsl";
constexpr auto waterSnowFS=R"glsl(
in vec2 vQuad;
in vec3 vColor;
out vec4 pixel;
void main() {
    float a=exp(-dot(vQuad,vQuad)*3.5);
    pixel=vec4(vColor*a,0.);
}
)glsl";

// Light shafts: in-scattered sunlight integrated along each view ray, with
// the shadow map for occluders and the caustic pattern for the shafts.
constexpr auto waterVolumeFS=R"glsl(
#ifndef SHAFT_STEPS
#define SHAFT_STEPS 10
#endif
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
    dist=min(dist,SHAFT_RANGE);
    const int N=int(float(SHAFT_STEPS)*MARCH+.5);
    float dt=dist/float(N);
    float j=cell(gl_FragCoord.xy);
    float mu=dot(d,sunDir.xyz);
    float g=.72;
    float phase=(1.-g*g)/pow(1.+g*g-2.*g*mu,1.5)*.08+.02;
    vec3 acc=vec3(0.);
    for(int i=0;i<N;++i) {
        float t=(float(i)+j)*dt;
        vec3 p=camPos.xyz+d*t;
        float depth=max(0.,SURFACE-p.y);
        vec2 q=(p.xz+sunDir.xz/sunDir.y*depth);
        float lod=.6+min(depth*.06,1.2);
        float a=textureLod(causticTex,q*SHAFT_SCALE+drift.xy*.3,lod).z;
        float b=textureLod(causticTex,q.yx*SHAFT_SCALE*1.55+drift.zw*.3+.5,lod+.4).z;
        float shaft=smoothstep(.2,.75,a)*.65+smoothstep(.25,.8,b)*.5;
        shaft*=shaft;
        vec4 s=lightMat*vec4(p,1.);
        vec3 sc=s.xyz*.5+.5;
        float vis=(sc.x>0. && sc.x<1. && sc.y>0. && sc.y<1. && sc.z<1.)?texture(shadowTex,sc-vec3(0,0,.002)):1.;
        acc+=vis*shaft*exp(-SIGMA*(depth/sunDir.y+t));
    }
    pixel=vec4(acc*dt*phase*lightColor()*SHAFT_RGB,dist);
}
)glsl";

// Planar reflection of the scene in the underside of the surface, rendered
// at half resolution with the geometry mirrored in the plane y = SURFACE.
struct Mirror {
    GLuint fbo=0,tex=0,depth=0;
    int w=0,h=0;
    void init(int W,int H) {
        if(w==(W+1)/2 && h==(H+1)/2) return;
        if(fbo) {
            glDeleteFramebuffers(1,&fbo);
            glDeleteRenderbuffers(1,&depth);
            glDeleteTextures(1,&tex);
        }
        w=(W+1)/2; h=(H+1)/2;
        tex=makeTexture2D(3,w,h,HDR,GL_RGB,GL_HALF_FLOAT,nullptr,GL_CLAMP_TO_EDGE,false);
        glGenRenderbuffers(1,&depth);
        glBindRenderbuffer(GL_RENDERBUFFER,depth);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
        glGenFramebuffers(1,&fbo);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to allocate the reflection buffer.");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    // Point the frame uniforms at the mirrored view, clear, and flip winding.
    void begin(FrameUniforms& f,const Camera& c,float surface,V clear) {
        M4 s=M4::identity();
        s.m[5]=-1; s.m[13]=2*surface;
        f.d.viewProj=c.viewProj*s;
        FrameUniforms::put(f.d.camPos,{c.pos.x,2*surface-c.pos.y,c.pos.z},f.d.camPos[3]);
        f.upload();
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glViewport(0,0,w,h);
        glClearColor(clear.x,clear.y,clear.z,1);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glFrontFace(GL_CW);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
    }
    void end(FrameUniforms& f,const Camera& c) {
        glFrontFace(GL_CCW);
        f.d.viewProj=c.viewProj;
        FrameUniforms::put(f.d.camPos,c.pos,f.d.camPos[3]);
        f.upload();
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D,tex);
    }
};

struct Water {
    std::string env;
    Shader background,snow,volume;
    V sunAir{0,1,0};
    GLuint softTex=0,softFBO=0; // a small copy of the shadow map
    void init(const char* palette,const char* defines="") {
        env=std::string(defines)+"\n"+palette+waterEnv;
        background.build(env.c_str(),"",fullscreenVS,waterBackgroundFS,"surface");
        snow.build(env.c_str(),"",waterSnowVS,waterSnowFS,"particles");
        volume.build(env.c_str(),"",fullscreenVS,waterVolumeFS,"light shafts");
    }
    // The direction toward the sun after refraction at a flat surface.
    V sunWater() const {
        V a=unit(sunAir);
        float h=sqrtf(a.x*a.x+a.z*a.z), sinT=h/1.333f;
        if(h<1e-4f) return {0,1,0};
        float cosT=sqrtf(1-sinT*sinT);
        return unit({a.x/h*sinT,cosT,a.z/h*sinT});
    }
    void drift(FrameUniforms& f,double t,float speed=1) const {
        // Shaders scale these by factors with two decimals, so a hundred tiles
        // is the shortest way that brings every one of them back to the start.
        const double rates[]={.013,.007,-.009,.011};
        for(int i=0;i<4;++i) f.d.drift[i]=float(fmod(t*speed*rates[i],100.));
    }
    // Adds the light shafts. Every ray looks right across the shadow map and the
    // ripples, more than a card can keep at hand, which made this the slowest
    // part of a frame on Ultra. The shafts are too soft to tell either of them
    // from a smaller copy. Small maps are quick enough as they are.
    void drawShafts(const Pipeline& p,const ShadowMap& shadow) {
        const int size=shadow.size;
        if(size<=1024) {
            p.volume(volume);
            return;
        }
        const int small=size/4;
        if(!softFBO) ShadowMap::depthTarget(small,softTex,softFBO,true);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,shadow.fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,softFBO);
        glBlitFramebuffer(0,0,size,size,0,0,small,small,GL_DEPTH_BUFFER_BIT,GL_NEAREST);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D,softTex);
        glActiveTexture(GL_TEXTURE0);
        glTexParameterf(GL_TEXTURE_2D,GL_TEXTURE_MIN_LOD,1);
        p.volume(volume);
        glActiveTexture(GL_TEXTURE0);
        glTexParameterf(GL_TEXTURE_2D,GL_TEXTURE_MIN_LOD,-1000);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D,shadow.tex);
    }
    // Call after the opaque geometry: only the water still in view is shaded.
    void drawBackground(const Pipeline& p) const {
        p.behind(background);
    }
    // count drifting particles, plus glowPer flashing plankton around each
    // of the six glow sources.
    void drawParticles(const Pipeline& p,int count,int glowPer=0) const {
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE);
        snow.use();
        glUniform1i(snow.loc("snowCount"),count);
        glUniform1i(snow.loc("glowCount"),std::max(glowPer,1));
        glBindVertexArray(p.quadVAO);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,count+6*glowPer);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
    }
};
