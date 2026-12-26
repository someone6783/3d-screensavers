#pragma once
// Shared renderer for the procedural scenes. Everything is drawn into a
// multisampled HDR target, then lit volumetrically, bloomed and tone mapped.
// World space is in metres with +Y up. The water surface, where there is
// one, is the plane y = surfaceY of the scene.
#include "../3d/mesh.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#ifndef _WIN32
#include <sys/mman.h>
#include <malloc.h>
#endif

inline V operator*(float f,V a) {return a*f;}
inline V neg(V a) {return {-a.x,-a.y,-a.z};}
inline V mul(V a,V b) {return {a.x*b.x,a.y*b.y,a.z*b.z};}
inline float lerpf(float a,float b,float t) {return a+(b-a)*t;}
inline float step01(float e0,float e1,float x) {return ease((x-e0)/(e1-e0));}
inline V rotateY(V p,float a) {float c=cosf(a),s=sinf(a); return {c*p.x+s*p.z,p.y,-s*p.x+c*p.z};}
// Rotate v around a unit axis.
inline V rotate(V v,V axis,float a) {
    float c=cosf(a),s=sinf(a);
    return v*c+cross(axis,v)*s+axis*(dot(axis,v)*(1-c));
}

struct Random {
    unsigned state;
    explicit Random(unsigned seed):state(seed) {}
    float operator()() {return noise(state++*2654435761u+977u);}
    float operator()(float a,float b) {return a+(*this)()*(b-a);}
    V inBox(V lo,V hi) {return {(*this)(lo.x,hi.x),(*this)(lo.y,hi.y),(*this)(lo.z,hi.z)};}
    V onSphere() {
        float z=(*this)(-1,1),a=(*this)(0,tau),r=sqrtf(std::max(0.f,1-z*z));
        return {r*cosf(a),z,r*sinf(a)};
    }
};

struct M4 {
    float m[16]={};
    static M4 identity() {M4 r; r.m[0]=r.m[5]=r.m[10]=r.m[15]=1; return r;}
    M4 operator*(const M4& b) const {
        M4 r;
        for(int c=0;c<4;++c) for(int row=0;row<4;++row) {
            float s=0;
            for(int k=0;k<4;++k) s+=m[k*4+row]*b.m[c*4+k];
            r.m[c*4+row]=s;
        }
        return r;
    }
};
inline M4 perspective(float fovy,float aspect,float n,float f) {
    M4 r; float t=1/tanf(fovy/2);
    r.m[0]=t/aspect; r.m[5]=t; r.m[10]=(f+n)/(n-f); r.m[11]=-1; r.m[14]=2*f*n/(n-f);
    return r;
}
inline M4 viewMatrix(V eye,V fwd,V up) {
    V f=unit(fwd), s=unit(cross(f,up)), u=cross(s,f);
    M4 r=M4::identity();
    r.m[0]=s.x; r.m[4]=s.y; r.m[8]=s.z;
    r.m[1]=u.x; r.m[5]=u.y; r.m[9]=u.z;
    r.m[2]=-f.x; r.m[6]=-f.y; r.m[10]=-f.z;
    r.m[12]=-dot(s,eye); r.m[13]=-dot(u,eye); r.m[14]=dot(f,eye);
    return r;
}
inline M4 ortho(float l,float r,float b,float t,float n,float f) {
    M4 o=M4::identity();
    o.m[0]=2/(r-l); o.m[5]=2/(t-b); o.m[10]=-2/(f-n);
    o.m[12]=-(r+l)/(r-l); o.m[13]=-(t+b)/(t-b); o.m[14]=-(f+n)/(f-n);
    return o;
}

// The clock the shaders see. It starts again now and then, because a float
// can't tell one frame from the next after a few days. A thousand turns of
// a wave with one radian a second fit, so waves whose rate has at most three
// decimals carry on without a jump.
inline float loopTime(double t) {return float(fmod(t,2000*3.14159265358979323846));}
// Sines of the time itself, exact however long the program has been running.
inline float sinf(double x) {return float(std::sin(x));}
inline float cosf(double x) {return float(std::cos(x));}
// Between a day and a night exposure. The light fades evenly, so the exposure
// has to rise late, or the picture would flare up halfway.
inline float exposure(float day,float dark,float night) {return 1/((1-night)/day+night/dark);}

// Uniform block shared by every program, std140 layout.
struct FrameBlock {
    M4 viewProj, lightMat;
    float camPos[4], camRight[4], camUp[4], camFwd[4], sunDir[4], drift[4], clip[4];
    float user[12][4];
};

constexpr auto commonGLSL=R"glsl(#version 330 core
layout(std140) uniform Frame {
    mat4 viewProj;
    mat4 lightMat;
    vec4 camPos;   // xyz, time
    vec4 camRight; // xyz, aspect
    vec4 camUp;    // xyz, tan(fovy/2)
    vec4 camFwd;   // xyz, night blend
    vec4 sunDir;   // direction towards the (refracted) light, w: surface height
    vec4 drift;    // caustic scroll offsets
    vec4 clipInfo; // near, far, width, height
    vec4 user[12]; // scene specific
};
#define TIME camPos.w
#define PERIOD 6283.185307 // TIME starts again after this long, see loopTime()
#define smoothstep ramp    // the edges may be given in either order here
#define NIGHT camFwd.w
#define ASPECT camRight.w
#define TANFOV camUp.w
#define SURFACE sunDir.w
uniform sampler2D causticTex;
uniform sampler2DShadow shadowTex;
uniform sampler3D noiseTex;
uniform sampler2D sceneTex0;
uniform sampler2D sceneTex1;
uniform sampler2D detailTex;
const float PI=3.14159265;
float sat(float x) {return clamp(x,0.,1.);}
float ramp(float a,float b,float x) {x=clamp((x-a)/(b-a),0.,1.); return x*x*(3.-2.*x);}
vec2 ramp(vec2 a,vec2 b,vec2 x) {x=clamp((x-a)/(b-a),0.,1.); return x*x*(3.-2.*x);}
vec3 ramp(vec3 a,vec3 b,vec3 x) {x=clamp((x-a)/(b-a),0.,1.); return x*x*(3.-2.*x);}
vec2 ramp(float a,float b,vec2 x) {return ramp(vec2(a),vec2(b),x);}
vec3 ramp(float a,float b,vec3 x) {return ramp(vec3(a),vec3(b),x);}
// Nothing may jump when TIME starts again. sin(TIME*w) is safe when w has at
// most three decimals; these bring other rates to the nearest that is.
float rate(float w) {return floor(w*100.+.5)*.01;}
float loops(float perSecond) {return floor(perSecond*PERIOD+.5)/PERIOD;}
vec3 loops(vec3 speed,vec3 box) {return floor(speed*PERIOD/box+.5)*box/PERIOD;}
float hash11(float p) {p=fract(p*.1031); p*=p+33.33; p*=p+p; return fract(p);}
float hash12(vec2 p) {vec3 q=fract(p.xyx*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z);}
vec2 hash22(vec2 p) {vec3 q=fract(p.xyx*vec3(.1031,.1030,.0973)); q+=dot(q,q.yzx+33.33); return fract((q.xx+q.yz)*q.zy);}
float ign(vec2 f) {return fract(52.9829189*fract(dot(f,vec2(.06711056,.00583715))));}
// Ordered dither in 8x8 cells, 0 to 1, for the marches that Pipeline::volume
// smooths. Every 4x4 part of a cell already has sixteen even steps.
float cell(vec2 f) {
    ivec2 p=ivec2(f), q=p&3, b=(p>>2)&1;
    int a=q.x^q.y, fine=(b.x^b.y)<<1|b.y;
    return (float((a&1)<<3|(q.y&1)<<2|(a&2)|(q.y&2)>>1)+(float(fine)+.5)/4.)/16.;
}
float fbm3(vec3 p) {
    vec4 a=texture(noiseTex,p), b=texture(noiseTex,p*2.03+.37);
    return a.r*.5+a.g*.25+b.g*.15+b.b*.1;
}
vec3 viewRay(vec2 ndc) {
    return normalize(camFwd.xyz+ndc.x*TANFOV*ASPECT*camRight.xyz+ndc.y*TANFOV*camUp.xyz);
}
float shadowAt(vec3 p,float bias) {
    vec4 q=lightMat*vec4(p,1.);
    vec3 s=q.xyz*.5+.5;
    if(s.x<0. || s.y<0. || s.x>1. || s.y>1. || s.z>1.) return 1.;
    s.z-=bias;
    vec2 t=1./vec2(textureSize(shadowTex,0));
    return .25*(texture(shadowTex,s+vec3(-.6*t.x,-1.3*t.y,0))+texture(shadowTex,s+vec3(1.3*t.x,-.6*t.y,0))
               +texture(shadowTex,s+vec3(.6*t.x,1.3*t.y,0))+texture(shadowTex,s+vec3(-1.3*t.x,.6*t.y,0)));
}
// Sunlight focused by the moving surface. The pattern is followed back up
// the refracted ray and loses contrast with depth.
float causticAt(vec3 p,float scale) {
    float depth=max(0.,SURFACE-p.y);
    vec2 q=(p.xz+sunDir.xz/sunDir.y*depth)*scale;
    float lod=clamp(log2(1.+depth*.45),0.,3.5);
    vec3 a=textureLod(causticTex,q+drift.xy,lod).xyz;
    float b=textureLod(causticTex,q.yx*1.24+drift.zw+(a.xy-.5)*.115,lod).z;
    return .48*(a.z+b)+.50*min(a.z,b)-.393;
}
// Cellular noise: x = distance to nearest feature, y = its id, z = second distance.
vec3 cells(vec2 x) {
    vec2 i=floor(x), f=fract(x);
    float d1=8.,d2=8.,id=0.;
    for(int y=-1;y<=1;++y) for(int k=-1;k<=1;++k) {
        vec2 g=vec2(k,y), o=hash22(i+g);
        vec2 r=g+o-f;
        float d=dot(r,r);
        if(d<d1) {d2=d1; d1=d; id=hash12(i+g+.5);}
        else d2=min(d2,d);
    }
    return vec3(sqrt(d1),id,sqrt(d2));
}
vec3 thinFilm(float c) {
    // Approximate interference colours of guanine platelets.
    return .5+.5*cos(6.2831*(vec3(.0,.33,.67)+c*1.7+.1));
}
)glsl";

constexpr auto fullscreenVS=R"glsl(
out vec2 uv;
void main() {
    vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    uv=p;
    gl_Position=vec4(p*2.-1.,1.,1.);
}
)glsl";

struct Shader {
    GLuint id=0;
    static std::string numbered(const std::string& s) {
        std::string out; int line=1; size_t a=0;
        while(a<s.size()) {
            size_t b=s.find('\n',a); if(b==std::string::npos) b=s.size();
            char tag[16]; snprintf(tag,sizeof tag,"%4d ",line++);
            out+=tag; out+=s.substr(a,b-a); out+='\n'; a=b+1;
        }
        return out;
    }
    static GLuint stage(GLenum type,const std::string& src,const char* label) {
        GLuint s=glCreateShader(type);
        const char* c=src.c_str();
        glShaderSource(s,1,&c,nullptr);
        glCompileShader(s);
        GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
        if(!ok) {
            char log[4096]; glGetShaderInfoLog(s,sizeof log,nullptr,log);
            if(getenv("SCENE_SHADER_DEBUG")) fprintf(stderr,"%s\n",numbered(src).c_str());
            throw std::runtime_error(std::string(label)+(type==GL_VERTEX_SHADER?" vertex: ":" fragment: ")+log);
        }
        return s;
    }
    // Pass the full sources, already including the common header.
    void build(const std::string& vs,const std::string& fs,const char* label="shader") {
        id=glCreateProgram();
        GLuint a=stage(GL_VERTEX_SHADER,vs,label), b=stage(GL_FRAGMENT_SHADER,fs,label);
        glAttachShader(id,a); glAttachShader(id,b);
        glLinkProgram(id);
        GLint ok=0; glGetProgramiv(id,GL_LINK_STATUS,&ok);
        if(!ok) {
            char log[4096]; glGetProgramInfoLog(id,sizeof log,nullptr,log);
            throw std::runtime_error(std::string(label)+" link: "+log);
        }
        glDetachShader(id,a); glDetachShader(id,b);
        glDeleteShader(a); glDeleteShader(b);
        glUseProgram(id);
        GLuint block=glGetUniformBlockIndex(id,"Frame");
        if(block!=GL_INVALID_INDEX) glUniformBlockBinding(id,block,0);
        GLuint lights=glGetUniformBlockIndex(id,"Lights");
        if(lights!=GL_INVALID_INDEX) glUniformBlockBinding(id,lights,1);
        const char* samplers[]={"causticTex","shadowTex","noiseTex","sceneTex0","sceneTex1",
                                "hdrTex","depthTex","bloomTex","volTex","src","detailTex","colorTex"};
        for(int i=0;i<int(sizeof(samplers)/sizeof(*samplers));++i) {
            GLint l=glGetUniformLocation(id,samplers[i]);
            if(l>=0) glUniform1i(l,i);
        }
    }
    // Common header + scene environment + defines + body.
    void build(const char* env,const char* defines,const char* vs,const char* fs,const char* label) {
        std::string head=std::string(commonGLSL)+defines+"\n"+env+"\n";
        // After the version, which has to come first.
        char setting[64];
        snprintf(setting,sizeof setting,"#define QUALITY %d\n#define MARCH %.2f\n",quality,detail().march);
        head.insert(head.find('\n')+1,setting);
        build(head+vs,head+fs,label);
    }
    GLint loc(const char* n) const {return glGetUniformLocation(id,n);}
    void use() const {glUseProgram(id);}
    void set(const char* n,float a) const {glUniform1f(loc(n),a);}
    void set(const char* n,float a,float b) const {glUniform2f(loc(n),a,b);}
    void set(const char* n,float a,float b,float c,float d) const {glUniform4f(loc(n),a,b,c,d);}
    void set(const char* n,int a) const {glUniform1i(loc(n),a);}
};

static GLuint makeTexture2D(unsigned unit,int w,int h,GLenum internal,GLenum format,GLenum type,
                            const void* data,GLenum wrap,bool mips) {
    GLuint t;
    glGenTextures(1,&t);
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D,t);
    glTexImage2D(GL_TEXTURE_2D,0,internal,w,h,0,format,type,data);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mips?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
    if(mips) {
        glGenerateMipmap(GL_TEXTURE_2D);
        filterSlopes();
    }
    return t;
}

// Draw a pattern once into a tiling texture, to look up instead of computing it
// for every pixel of every frame. The shader is given uv over the whole tile.
[[maybe_unused]] static GLuint bakeTexture(unsigned unit,int size,const Shader& pattern,GLuint anyVAO) {
    GLuint t=makeTexture2D(unit,size,size,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,nullptr,GL_REPEAT,false), fbo;
    glGenFramebuffers(1,&fbo);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);
    glViewport(0,0,size,size);
    glDisable(GL_DEPTH_TEST);
    pattern.use();
    glBindVertexArray(anyVAO);
    glDrawArrays(GL_TRIANGLES,0,3);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glDeleteFramebuffers(1,&fbo);
    glActiveTexture(GL_TEXTURE0+unit);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    filterSlopes();
    return t;
}

// Light is kept in packed 11 and 10 bit floats: half the memory traffic of 16
// bit channels, and finer than the display after the dither in the last pass.
constexpr GLenum HDR=0x8C3A; // GL_R11F_G11F_B10F

// Shared lookup textures: the precomputed caustics map and a tiling noise volume.
static void commonTextures() {
    makeTexture2D(0,384,384,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,light_begin,GL_REPEAT,true);
    constexpr int n=64;
    std::vector<uint8_t> volume(n*n*n*4);
    auto lattice=[&](int x,int y,int z,int pitch,unsigned seed) {
        int m=n/pitch;
        float fx=(x%pitch)/float(pitch), fy=(y%pitch)/float(pitch), fz=(z%pitch)/float(pitch);
        auto q=[](float t){return t*t*t*(t*(t*6-15)+10);};
        float u=q(fx),v=q(fy),w=q(fz);
        int i=x/pitch,j=y/pitch,k=z/pitch;
        auto h=[&](int a,int b,int c){return noise(seed+unsigned(((a%m)*m+(b%m))*m+(c%m))*7919u);};
        auto plane=[&](int c) {
            return (h(i,j,c)*(1-u)+h(i+1,j,c)*u)*(1-v)+(h(i,j+1,c)*(1-u)+h(i+1,j+1,c)*u)*v;
        };
        return plane(k)*(1-w)+plane(k+1)*w;
    };
    for(int z=0;z<n;++z) for(int y=0;y<n;++y) for(int x=0;x<n;++x) {
        int p=4*((z*n+y)*n+x);
        volume[p]=uint8_t(255*lattice(x,y,z,8,11));
        volume[p+1]=uint8_t(255*lattice(x,y,z,4,57));
        volume[p+2]=uint8_t(255*lattice(x,y,z,16,93));
        volume[p+3]=uint8_t(255*noise(p*31u+5u));
    }
    GLuint t;
    glGenTextures(1,&t);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_3D,t);
    glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,n,n,n,0,GL_RGBA,GL_UNSIGNED_BYTE,volume.data());
    glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    for(GLenum w:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T,GL_TEXTURE_WRAP_R})
        glTexParameteri(GL_TEXTURE_3D,w,GL_REPEAT);
    glGenerateMipmap(GL_TEXTURE_3D);
}

// The vertical field of view for a window of any shape. Scenes are composed for
// 16:9. A tall window opens the view so it isn't a slit, and a very wide one
// narrows it so fish near the ends aren't stretched.
inline float fitFov(float degrees,float aspect) {
    const float rad=pi/180;
    float half=std::min(tanf(degrees*.5f*rad),tanf(53*rad)/aspect);
    return 2*atanf(std::max(half,std::min(tanf(20*rad)/aspect,tanf(33*rad))));
}

struct Camera {
    V pos{0,0,0}, fwd{0,0,1}, up{0,1,0}, right{1,0,0};
    float fovy=.62f, aspect=1, near=.05f, far=80;
    M4 view, proj, viewProj;
    void look(V eye,V target) {
        pos=eye; fwd=unit(target-eye);
        right=unit(cross(fwd,{0,1,0}));
        up=cross(right,fwd);
        view=viewMatrix(pos,fwd,up);
        proj=perspective(fovy,aspect,near,far);
        viewProj=proj*view;
    }
    // Half the width and height of the view at a distance.
    float halfWidth(float z) const {return z*tanf(fovy*.5f)*aspect;}
    float halfHeight(float z) const {return z*tanf(fovy*.5f);}
    // True if a ball is at least partly in view.
    bool sees(V p,float r) const {
        V d=p-pos;
        float z=dot(d,fwd);
        if(z<-r || z>far+r) return false;
        float t=tanf(fovy*.5f), a=t*aspect;
        return fabsf(dot(d,up))<z*t+r*sqrtf(1+t*t) && fabsf(dot(d,right))<z*a+r*sqrtf(1+a*a);
    }
};

struct ShadowMap {
    int size=0;
    GLuint tex=0,fbo=0,cacheTex=0,cacheFBO=0;
    bool cached=false;
    M4 mat;
    static void depthTarget(int size,GLuint& tex,GLuint& fbo,bool compare) {
        glGenTextures(1,&tex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT16,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        if(compare) {
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
        }
        glGenFramebuffers(1,&fbo);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,tex,0);
        glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to allocate a shadow map.");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    // Pass still=false when nothing in the scene is static, to skip the cache.
    void init(int n,bool still=true) {
        n=int(n*detail().shadow)/64*64;
        size=n;
        if(still) depthTarget(n,cacheTex,cacheFBO,false);
        depthTarget(n,tex,fbo,true);
    }
    // An orthographic view looking down the light direction, covering a box.
    void aim(V towardLight,V centre,float halfWidth,float halfHeight,float depth) {
        V f=neg(unit(towardLight));
        V eye=centre-f*depth;
        mat=ortho(-halfWidth,halfWidth,-halfHeight,halfHeight,.1f,depth*2)*viewMatrix(eye,f,{0,0,1});
    }
    // Returns true when the static layer must be drawn now.
    bool beginStatic() {
        if(cached) return false;
        glBindFramebuffer(GL_FRAMEBUFFER,cacheFBO);
        glViewport(0,0,size,size);
        glClear(GL_DEPTH_BUFFER_BIT);
        cached=true;
        return true;
    }
    void beginDynamic() {
        if(!cacheFBO) {
            glBindFramebuffer(GL_FRAMEBUFFER,fbo);
            glViewport(0,0,size,size);
            glClear(GL_DEPTH_BUFFER_BIT);
            return;
        }
        glBindFramebuffer(GL_READ_FRAMEBUFFER,cacheFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
        glBlitFramebuffer(0,0,size,size,0,0,size,size,GL_DEPTH_BUFFER_BIT,GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glViewport(0,0,size,size);
    }
};

struct FrameUniforms {
    GLuint ubo=0;
    FrameBlock d{};
    static void put(float* dst,V v,float w) {dst[0]=v.x; dst[1]=v.y; dst[2]=v.z; dst[3]=w;}
    void init() {
        glGenBuffers(1,&ubo);
        glBindBuffer(GL_UNIFORM_BUFFER,ubo);
        glBufferData(GL_UNIFORM_BUFFER,sizeof(FrameBlock),nullptr,GL_DYNAMIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER,0,ubo);
    }
    void camera(const Camera& c,int w,int h,double t,float night) {
        d.viewProj=c.viewProj;
        put(d.camPos,c.pos,loopTime(t));
        put(d.camRight,c.right,c.aspect);
        put(d.camUp,c.up,tanf(c.fovy*.5f));
        put(d.camFwd,c.fwd,night);
        d.clip[0]=c.near; d.clip[1]=c.far; d.clip[2]=float(w); d.clip[3]=float(h);
    }
    void light(V towardLight,float surface,const M4& shadow) {
        put(d.sunDir,unit(towardLight),surface);
        d.lightMat=shadow;
    }
    void user(int i,V v,float w) {put(d.user[i],v,w);}
    void upload() {
        glBindBuffer(GL_UNIFORM_BUFFER,ubo);
        glBufferSubData(GL_UNIFORM_BUFFER,0,sizeof(FrameBlock),&d);
    }
};

#ifdef REEF_TEST
// Test builds: GPU time between marks, averaged over a run. GPUMARKS=1 prints it.
struct GpuMarks {
    static constexpr int ring=6,most=24;
    GLuint query[ring][most]={};
    const char* label[ring][most]={};
    int used[ring]={},frame=0,frames=0;
    double sum[most]={};
    const char* names[most]={};
    int count=0;
    const bool on=getenv("GPUMARKS")!=nullptr;
    void begin() {
        if(!on) return;
        int r=++frame%ring;
        if(!query[r][0]) glGenQueries(most,query[r]);
        else if(frame>2*ring) {
            GLuint64 last=0;
            for(int i=0;i<used[r];++i) {
                GLuint64 t; glGetQueryObjectui64v(query[r][i],GL_QUERY_RESULT,&t);
                if(i) {
                    int k=0; while(k<count && strcmp(names[k],label[r][i])) ++k;
                    if(k==count && count<most) names[count++]=label[r][i];
                    if(k<most) sum[k]+=(t-last)*1e-6;
                }
                last=t;
            }
            ++frames;
        }
        used[r]=0;
        mark("start");
    }
    void mark(const char* name) {
        if(!on) return;
        int r=frame%ring;
        if(used[r]>=most) return;
        label[r][used[r]]=name;
        glQueryCounter(query[r][used[r]++],GL_TIMESTAMP);
    }
    ~GpuMarks() {
        for(int k=0;k<count;++k) fprintf(stderr,"  %-12s %7.3f ms\n",names[k],sum[k]/std::max(1,frames));
    }
};
inline GpuMarks gpu;
#define GPU_FRAME() gpu.begin()
#define GPU_MARK(name) gpu.mark(name)
#else
#define GPU_FRAME()
#define GPU_MARK(name)
#endif

struct Grade {
    float exposure=1, bloom=.05f, vignette=.25f, saturation=1;
    V tint{1,1,1};
    float contrast=1;
};

constexpr auto downFS=R"glsl(#version 330 core
uniform sampler2D src;
uniform vec2 texel;
uniform int first;
in vec2 uv;
out vec4 pixel;
vec3 karis(vec3 a,vec3 b,vec3 c,vec3 d) {
    float wa=1./(1.+max(a.r,max(a.g,a.b))), wb=1./(1.+max(b.r,max(b.g,b.b)));
    float wc=1./(1.+max(c.r,max(c.g,c.b))), wd=1./(1.+max(d.r,max(d.g,d.b)));
    return (a*wa+b*wb+c*wc+d*wd)/(wa+wb+wc+wd);
}
void main() {
    vec2 t=texel;
    vec3 a=texture(src,uv+t*vec2(-2,2)).rgb, b=texture(src,uv+t*vec2(0,2)).rgb, c=texture(src,uv+t*vec2(2,2)).rgb;
    vec3 d=texture(src,uv+t*vec2(-2,0)).rgb, e=texture(src,uv).rgb, f=texture(src,uv+t*vec2(2,0)).rgb;
    vec3 g=texture(src,uv+t*vec2(-2,-2)).rgb, h=texture(src,uv+t*vec2(0,-2)).rgb, i=texture(src,uv+t*vec2(2,-2)).rgb;
    vec3 j=texture(src,uv+t*vec2(-1,1)).rgb, k=texture(src,uv+t*vec2(1,1)).rgb;
    vec3 l=texture(src,uv+t*vec2(-1,-1)).rgb, m=texture(src,uv+t*vec2(1,-1)).rgb;
    vec3 c0;
    if(first==1) {
        c0=karis(j,k,l,m)*.5+karis(a,b,d,e)*.125+karis(b,c,e,f)*.125+karis(d,e,g,h)*.125+karis(e,f,h,i)*.125;
    } else {
        c0=e*.125+(a+c+g+i)*.03125+(b+d+f+h)*.0625+(j+k+l+m)*.125;
    }
    pixel=vec4(max(c0,vec3(0.)),1.);
}
)glsl";
constexpr auto upFS=R"glsl(#version 330 core
uniform sampler2D src;
uniform vec2 texel;
uniform float radius;
in vec2 uv;
out vec4 pixel;
void main() {
    vec2 t=texel*radius;
    vec3 c=texture(src,uv).rgb*4.;
    c+=(texture(src,uv+vec2(-t.x,0)).rgb+texture(src,uv+vec2(t.x,0)).rgb+
        texture(src,uv+vec2(0,-t.y)).rgb+texture(src,uv+vec2(0,t.y)).rgb)*2.;
    c+=texture(src,uv-t).rgb+texture(src,uv+t).rgb+texture(src,uv+vec2(t.x,-t.y)).rgb+texture(src,uv+vec2(-t.x,t.y)).rgb;
    pixel=vec4(c/16.,1.);
}
)glsl";
// Smooths a dithered march along one axis. The alpha channel holds the distance
// marched, so that light doesn't spread around the outlines of things.
constexpr auto volSmoothFS=R"glsl(#version 330 core
uniform sampler2D volTex;
uniform vec2 axis;
out vec4 pixel;
void main() {
    ivec2 at=ivec2(gl_FragCoord.xy), last=textureSize(volTex,0)-1, step=ivec2(axis)*2;
    vec4 mid=texelFetch(volTex,at,0);
    vec3 c=mid.rgb*2.;
    float sum=2.;
    for(int i=-2;i<=2;++i) if(i!=0) {
        vec4 s=texelFetch(volTex,clamp(at+step*i,ivec2(0),last),0);
        float r=8.*(s.a-mid.a)/max(min(s.a,mid.a),.1);
        r*=r;
        float w=(abs(i)==2?1.:2.)/(1.+r*r);
        c+=s.rgb*w; sum+=w;
    }
    pixel=vec4(c/sum,mid.a);
}
)glsl";
// Average a 4x4 dither cell with four bilinear reads at the low resolution.
// These boxes are centred on texel corners. Shift back when interpolating.
constexpr auto volBoxFS=R"glsl(#version 330 core
uniform sampler2D volTex;
uniform vec2 texel;
in vec2 uv;
out vec4 pixel;
void main() {
    vec2 a=uv-texel*.5, b=uv+texel*1.5;
    pixel=.25*(texture(volTex,a)+texture(volTex,b)+texture(volTex,vec2(a.x,b.y))+texture(volTex,vec2(b.x,a.y)));
}
)glsl";
constexpr auto volComposeFS=R"glsl(#version 330 core
uniform sampler2D volTex;
uniform sampler2DMS colorTex;
uniform int samples;
uniform vec2 texel;
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 c=texture(volTex,uv-texel*.5).rgb;
    // Gather covered samples and add the scattered light in the same pass.
    ivec2 pos=ivec2(gl_FragCoord.xy);
    vec3 lit=texelFetch(colorTex,pos,0).rgb;
    for(int k=1;k<samples;++k) lit+=texelFetch(colorTex,pos,k).rgb;
    pixel=vec4(c+lit/float(samples),1.);
}
)glsl";
constexpr auto composeFS=R"glsl(#version 330 core
uniform sampler2D hdrTex;
uniform sampler2D bloomTex;
uniform vec4 grade0; // exposure, bloom, vignette, saturation
uniform vec4 grade1; // tint, contrast
uniform vec2 frame;  // aspect, time
uniform float sharp; // > 0 when the image is drawn smaller than the window
in vec2 uv;
out vec4 pixel;
vec3 aces(vec3 x) {
    // Hill's fit of the ACES reference rendering transform.
    const mat3 i=mat3(.59719,.07600,.02840,.35458,.90834,.13383,.04823,.01566,.83777);
    const mat3 o=mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602);
    x=i*x;
    vec3 a=x*(x+.0245786)-.000090537, b=x*(.983729*x+.4329510)+.238081;
    return clamp(o*(a/b),0.,1.);
}
float ign(vec2 f) {return fract(52.9829189*fract(dot(f,vec2(.06711056,.00583715))));}
void main() {
    vec3 c=texture(hdrTex,uv).rgb;
    if(sharp>0.) {
        // Restore some of the edge contrast lost in scaling, without ringing.
        vec2 t=1./vec2(textureSize(hdrTex,0));
        vec3 n=texture(hdrTex,uv+vec2(0,t.y)).rgb, s=texture(hdrTex,uv-vec2(0,t.y)).rgb;
        vec3 e=texture(hdrTex,uv+vec2(t.x,0)).rgb, w=texture(hdrTex,uv-vec2(t.x,0)).rgb;
        vec3 lo=min(c,min(min(n,s),min(e,w))), hi=max(c,max(max(n,s),max(e,w)));
        c=clamp(c+(c*4.-n-s-e-w)*sharp,lo,hi);
    }
    vec3 b=texture(bloomTex,uv).rgb;
    c=mix(c,b,grade0.y);
    c*=grade0.x*grade1.rgb;
    float l=dot(c,vec3(.2126,.7152,.0722));
    c=max(mix(vec3(l),c,grade0.w),0.);
    vec2 q=(uv-.5)*vec2(min(frame.x,1.9),1.);
    c*=1.-grade0.z*smoothstep(.25,1.05,length(q));
    c=aces(c);
    c=pow(c,vec3(grade1.w));
    c=pow(c,vec3(1./2.2));
    c+=(ign(gl_FragCoord.xy+fract(frame.y)*vec2(37.,17.))-.5)/180.;
    pixel=vec4(c,1.);
}
)glsl";

class Pipeline {
    void allocate() {
        glGenFramebuffers(1,&msFBO);
        glBindFramebuffer(GL_FRAMEBUFFER,msFBO);
        // Read the samples in place: the light march only needs depth at its
        // own resolution. No full-size depth copy or separate colour resolve.
        GLint colour=1,deep=1;
        glGetIntegerv(GL_MAX_COLOR_TEXTURE_SAMPLES,&colour);
        glGetIntegerv(GL_MAX_DEPTH_TEXTURE_SAMPLES,&deep);
        const int wanted=std::max(1,std::min({detail().samples,int(colour),int(deep)}));
        auto attach=[&](GLuint& tex,int unit,GLenum format,GLenum slot) {
            glGenTextures(1,&tex);
            glActiveTexture(GL_TEXTURE0+unit);
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,tex);
            glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE,wanted,format,W,H,GL_TRUE);
            glFramebufferTexture2D(GL_FRAMEBUFFER,slot,GL_TEXTURE_2D_MULTISAMPLE,tex,0);
        };
        attach(msDepth,6,GL_DEPTH_COMPONENT24,GL_DEPTH_ATTACHMENT);
        attach(msColor,11,HDR,GL_COLOR_ATTACHMENT0);
        // Some drivers round two samples up to four.
        glGetTexLevelParameteriv(GL_TEXTURE_2D_MULTISAMPLE,0,GL_TEXTURE_SAMPLES,&samples);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to allocate the multisampled frame buffer.");
        hdrTex=makeTexture2D(5,W,H,HDR,GL_RGB,GL_HALF_FLOAT,nullptr,GL_CLAMP_TO_EDGE,false);
        glGenFramebuffers(1,&resFBO);
        glBindFramebuffer(GL_FRAMEBUFFER,resFBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,hdrTex,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to allocate the HDR frame buffer.");
        // Shafts of light are soft, so about a quarter of the resolution is plenty.
        const int coarse=detail().shafts;
        vw=(W+coarse-1)/coarse; vh=(H+coarse-1)/coarse;
        glGenFramebuffers(2,volFBO);
        for(int i=0;i<2;++i) {
            volTex[i]=makeTexture2D(8,vw,vh,GL_RGBA16F,GL_RGBA,GL_HALF_FLOAT,nullptr,GL_CLAMP_TO_EDGE,false);
            glBindFramebuffer(GL_FRAMEBUFFER,volFBO[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,volTex[i],0);
        }
        int w2=W,h2=H;
        for(int i=0;i<detail().bloom && w2>8 && h2>8;++i) {
            w2=(w2+1)/2; h2=(h2+1)/2;
            GLuint t=makeTexture2D(7,w2,h2,HDR,GL_RGB,GL_HALF_FLOAT,nullptr,GL_CLAMP_TO_EDGE,false);
            GLuint f; glGenFramebuffers(1,&f);
            glBindFramebuffer(GL_FRAMEBUFFER,f);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);
            bloomTex.push_back(t); bloomFBO.push_back(f); bw.push_back(w2); bh.push_back(h2);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void release() {
        const GLuint frames[]={msFBO,resFBO,volFBO[0],volFBO[1]};
        const GLuint maps[]={msColor,msDepth,hdrTex,volTex[0],volTex[1]};
        glDeleteFramebuffers(4,frames);
        glDeleteTextures(5,maps);
        glDeleteFramebuffers(int(bloomFBO.size()),bloomFBO.data());
        glDeleteTextures(int(bloomTex.size()),bloomTex.data());
        bloomFBO.clear(); bloomTex.clear(); bw.clear(); bh.clear();
    }
public:
    // W x H is the size the scene is drawn at; the window is outW x outH.
    int W=0,H=0,outW=0,outH=0,samples=2;
    GLuint msFBO=0,msColor=0,msDepth=0,resFBO=0,hdrTex=0,volFBO[2]{},volTex[2]{},quadVAO=0;
    int vw=0,vh=0;
    std::vector<GLuint> bloomFBO,bloomTex;
    std::vector<int> bw,bh;
    Shader down,up,compose,volSmooth,volBox,volCompose;
    void init(int w,int h) {
        outW=w; outH=h;
        setScale(Pace::initial(w,h));
        std::string v=std::string("#version 330 core\n")+fullscreenVS;
        down.build(v,downFS,"bloom down");
        up.build(v,upFS,"bloom up");
        compose.build(v,composeFS,"compose");
        volSmooth.build(v,volSmoothFS,"volume smooth");
        volBox.build(v,volBoxFS,"volume filter");
        volCompose.build(v,volComposeFS,"volume compose");
        glGenVertexArrays(1,&quadVAO);
    }
    // Draws at a fraction of the window's size, for slow GPUs and huge screens.
    void setScale(float s) {
        s=std::clamp(s,0.f,1.f);
        int w=std::max(16,int(outW*s+.5f)), h=std::max(16,int(outH*s+.5f));
        if(w==W && h==H) return;
        if(msFBO) release();
        W=w; H=h;
        allocate();
    }
    void fullscreen() const {
        glBindVertexArray(quadVAO);
        glDrawArrays(GL_TRIANGLES,0,3);
    }
    void beginScene() const {
        glBindFramebuffer(GL_FRAMEBUFFER,msFBO);
        glViewport(0,0,W,H);
        glDepthMask(GL_TRUE);
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    // Runs a background shader only where nothing has been drawn yet.
    void behind(const Shader& program) const {
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        program.use();
        fullscreen();
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
    }
    // Low-resolution light scattering, added to the resolved image. A dithered
    // program writes the distance it marched to alpha, and gets smoothed.
    void volume(const Shader& program,bool dithered=true) const {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_BLEND);
        glViewport(0,0,vw,vh);
        glActiveTexture(GL_TEXTURE8);
        glBindTexture(GL_TEXTURE_2D,volTex[1]);
        glBindFramebuffer(GL_FRAMEBUFFER,volFBO[0]);
        program.use();
        fullscreen();
        glBindTexture(GL_TEXTURE_2D,volTex[0]);
        if(dithered) {
            volSmooth.use();
            volSmooth.set("axis",1.f,0.f);
            glBindFramebuffer(GL_FRAMEBUFFER,volFBO[1]);
            fullscreen();
            volSmooth.set("axis",0.f,1.f);
            glBindTexture(GL_TEXTURE_2D,volTex[1]);
            glBindFramebuffer(GL_FRAMEBUFFER,volFBO[0]);
            fullscreen();
            glBindTexture(GL_TEXTURE_2D,volTex[0]);
        }
        volBox.use();
        volBox.set("texel",1.f/vw,1.f/vh);
        glBindFramebuffer(GL_FRAMEBUFFER,volFBO[1]);
        fullscreen();
        glBindTexture(GL_TEXTURE_2D,volTex[1]);
        glBindFramebuffer(GL_FRAMEBUFFER,resFBO);
        glViewport(0,0,W,H);
        volCompose.use();
        volCompose.set("samples",samples);
        volCompose.set("texel",1.f/vw,1.f/vh);
        fullscreen();
    }
    void present(const Grade& g,double t) {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_BLEND);
        down.use();
        for(size_t i=0;i<bloomTex.size();++i) {
            glBindFramebuffer(GL_FRAMEBUFFER,bloomFBO[i]);
            glViewport(0,0,bw[i],bh[i]);
            glActiveTexture(GL_TEXTURE9);
            glBindTexture(GL_TEXTURE_2D,i==0?hdrTex:bloomTex[i-1]);
            int sw=i==0?W:bw[i-1], sh=i==0?H:bh[i-1];
            down.set("texel",1.f/sw,1.f/sh);
            down.set("first",i==0?1:0);
            fullscreen();
        }
        up.use();
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE);
        for(int i=int(bloomTex.size())-1;i>0;--i) {
            glBindFramebuffer(GL_FRAMEBUFFER,bloomFBO[i-1]);
            glViewport(0,0,bw[i-1],bh[i-1]);
            glActiveTexture(GL_TEXTURE9);
            glBindTexture(GL_TEXTURE_2D,bloomTex[i]);
            up.set("texel",1.f/bw[i],1.f/bh[i]);
            up.set("radius",1.f);
            fullscreen();
        }
        glDisable(GL_BLEND);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glViewport(0,0,outW,outH);
        compose.use();
        glActiveTexture(GL_TEXTURE7);
        glBindTexture(GL_TEXTURE_2D,bloomTex[0]);
        // The pyramid sums every level, so normalise its weight.
        float levels=float(bloomTex.size());
        compose.set("grade0",g.exposure,g.bloom/levels*1.6f,g.vignette,g.saturation);
        compose.set("grade1",g.tint.x,g.tint.y,g.tint.z,g.contrast);
        compose.set("sharp",W<outW?.12f+.1f*(1-float(W)/outW):0.f);
        compose.set("frame",float(W)/H,float(fmod(t,100.)));
        fullscreen();
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }
};

// Generic static geometry: position, normal, colour + material id, four
// free parameters (sway weight, texture coordinates, etc).
struct PropVertex {
    V p,n;
    float r,g,b,mat;
    float a0,a1,a2,a3;
    static void layout() {
        attrib(0,3,sizeof(PropVertex),offsetof(PropVertex,p));
        attrib(1,3,sizeof(PropVertex),offsetof(PropVertex,n));
        attrib(2,4,sizeof(PropVertex),offsetof(PropVertex,r));
        attrib(3,4,sizeof(PropVertex),offsetof(PropVertex,a0));
    }
};

struct PropMesh: Mesh<PropVertex> {
    void add(V p,V n,V c,float mat,float a0=0,float a1=0,float a2=0,float a3=0) {
        vertices.push_back({p,unit(n),c.x,c.y,c.z,mat,a0,a1,a2,a3});
    }
    // A lumpy boulder. Displacement uses several octaves of trig noise.
    // A lumpy ellipsoid. With facets > 0 it is cut by that many random
    // planes, rounded at the edges, for the blocky look of broken reef rock.
    void boulder(V centre,V radius,V color,float mat,Random& rnd,int rings=14,float rough=1,int facets=0) {
        int sides=rings*2;
        float ph[6]; for(float& f:ph) f=rnd(0,tau);
        std::vector<V> planes;
        for(int k=0;k<facets;++k) {V n=rnd.onSphere(); if(n.y<-.3f) n.y=-n.y; planes.push_back(n);}
        auto surface=[&](float u,float v) {
            float a=tau*u,b=pi*v;
            V d={cosf(a)*sinf(b),-cosf(b),sinf(a)*sinf(b)};
            float cut=1;
            if(facets) {
                // Smooth minimum of the distances to each plane along d.
                float sum=0;
                for(V& n:planes) sum+=expf(-9*std::min(1/std::max(dot(d,n),.25f),2.5f));
                cut=std::clamp(-logf(std::max(sum,1e-9f))/9,.75f,1.6f);
                cut=1+(cut-1)*.8f;
            }
            float h=cut+rough*(.11f*sinf(d.x*2.3f+d.z*1.7f+ph[0])*cosf(d.y*2.9f+ph[1])
                     +.06f*sinf(d.x*5.1f-d.y*4.3f+ph[2])*sinf(d.z*4.7f+ph[3])
                     +.025f*sinf(d.x*11.f+d.z*9.f+ph[4])+.016f*cosf(d.y*13.f+d.x*7.f+ph[5]));
            V p=centre+mul(radius,d)*h;
            return p;
        };
        for(int i=0;i<=rings;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rings,sides);
            float v=i/float(rings),u=j/float(sides);
            float vs=std::clamp(v,.002f,.998f);
            V p=surface(u,v);
            V n=cross(surface(u,vs+.003f)-surface(u,vs-.003f),surface(u+.003f,vs)-surface(u-.003f,vs));
            if(dot(n,p-centre)<0) n=neg(n);
            if(i==0) n={0,-1,0};
            if(i==rings) n={0,1,0};
            add(p,n,color,mat,v,u,0,0);
        }
    }
    // A tube along a quadratic Bezier with a radius profile.
    template<class R> void tube(V a,V ctrl,V b,R radius,int rows,int sides,V color,float mat,
                                 float swayBase=0,float swayTip=0,float param=0) {
        V axis0=unit(b-a);
        V ref=fabsf(axis0.y)<.9f?V{0,1,0}:V{1,0,0};
        V side=unit(cross(axis0,ref));
        for(int i=0;i<=rows;++i) {
            float t=i/float(rows);
            V p=a*((1-t)*(1-t))+ctrl*(2*t*(1-t))+b*(t*t);
            V d=unit((ctrl-a)*(2*(1-t))+(b-ctrl)*(2*t));
            V u=unit(cross(d,side)); V w=cross(u,d);
            float r=radius(t);
            for(int j=0;j<=sides;++j) {
                cell(i,j,rows,sides);
                float ang=tau*j/sides;
                V radial=u*cosf(ang)+w*sinf(ang);
                add(p+radial*r,radial,color,mat,lerpf(swayBase,swayTip,t),t,j/float(sides),param);
            }
        }
    }
};
