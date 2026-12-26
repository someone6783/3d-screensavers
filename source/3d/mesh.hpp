#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "../gl.hpp"
#include "../pace.hpp" // and quality.hpp
#include <cstring>

constexpr float pi=3.14159265f, tau=2*pi;
struct V {
    float x,y,z;
    V operator+(V b) const {return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const {return {x-b.x,y-b.y,z-b.z};}
    V operator*(float f) const {return {x*f,y*f,z*f};}
};
inline V mix(V a,V b,float t) {return a+(b-a)*t;}
inline float dot(V a,V b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b) {return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(V a) {return sqrtf(dot(a,a));}
inline V unit(V a) {return a*(1.f/std::max(length(a),1.e-8f));}
inline V ring(float a) {return {cosf(a),0,sinf(a)};}
inline float sat(float f) {return std::clamp(f,0.f,1.f);}
inline float ease(float x) {x=sat(x);return x*x*(3-2*x);}
inline float noise(unsigned x) {
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16;
    return (x>>8)*(1.f/16777216.f);
}

struct Batch {
    int start,count;
    void draw(int copies=1) const {
        glDrawElementsInstanced(GL_TRIANGLES,count,GL_UNSIGNED_INT,
              reinterpret_cast<void*>(start*sizeof(unsigned)),copies);
    }
};

template<class Vertex> struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    void quad(unsigned i, unsigned stride) {
        indices.insert(indices.end(),{i,i+stride,i+1,i+1,i+stride,i+stride+1});
    }
    // Vertices of a parametric surface in (row, column) order.
    void cell(int i,int j,int rows,int cols) {
        if(i<rows && j<cols) quad(vertices.size(),cols+1);
    }
    GLuint upload() {
        GLuint vao,buf[2];
        glGenVertexArrays(1,&vao);
        glBindVertexArray(vao);
        glGenBuffers(2,buf);
        glBindBuffer(GL_ARRAY_BUFFER,buf[0]);
        glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buf[1]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(unsigned),indices.data(),GL_STATIC_DRAW);
        Vertex::layout();
        return vao;
    }
};

static void attrib(int index,int size,int stride,size_t offset,GLenum type=GL_FLOAT) {
    glEnableVertexAttribArray(index);
    glVertexAttribPointer(index,size,type,type==GL_FLOAT?GL_FALSE:GL_TRUE,stride,reinterpret_cast<void*>(offset));
}

// Anisotropic filtering helps grazing views of the bed and surface, but
// is optional on OpenGL 3.3. Check once per texture at setup.
inline void filterSlopes() {
    GLint count=0;
    glGetIntegerv(GL_NUM_EXTENSIONS,&count);
    for(int i=0;i<count;++i) {
        auto name=reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,i));
        if(!std::strcmp(name,"GL_EXT_texture_filter_anisotropic") || !std::strcmp(name,"GL_ARB_texture_filter_anisotropic")) {
            GLfloat limit=1;
            glGetFloatv(0x84FF /*MAX_TEXTURE_MAX_ANISOTROPY*/, &limit);
            glTexParameterf(GL_TEXTURE_2D,0x84FE /*MAX_ANISOTROPY*/,std::min(detail().slopes,limit));
            break;
        }
    }
}

// Fine leaves and branches need several samples per pixel, so the picture is
// drawn into a multisampled buffer and resolved to the window. The size can
// change at any time, when the governor trades resolution for speed. These GL
// names live for one context, like the meshes.
struct ScaledFrame {
    int width,height,w=0,h=0;
    GLuint frame[2]={},store[3]={};   // samples and one resolved copy
    ScaledFrame(int width,int height):width(width),height(height) {resize(Pace::initial(width,height));}
    bool native() const {return w==width && h==height;}
    void resize(float scale) {
        scale=std::clamp(scale,0.f,1.f);
        int x=std::max(1,int(width*scale+.5f)),y=std::max(1,int(height*scale+.5f));
        if(x==w && y==h) return;
        w=x; h=y;
        if(!frame[0]) {
            glGenFramebuffers(2,frame);
            glGenRenderbuffers(3,store);
        }
        GLint limit=0;
        glGetIntegerv(GL_MAX_SAMPLES,&limit);
        // Two samples smooth the foliage for a third of the cost of four.
        int samples=detail().samples>1?std::min(detail().samples,int(limit)):0;
        auto attach=[&](int buffer,int count,GLenum format,GLenum slot,int a,int b) {
            glBindRenderbuffer(GL_RENDERBUFFER,store[buffer]);
            glRenderbufferStorageMultisample(GL_RENDERBUFFER,count,format,a,b);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,slot,GL_RENDERBUFFER,store[buffer]);
            if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Unable to allocate the picture buffer.");
        };
        glBindFramebuffer(GL_FRAMEBUFFER,frame[0]);
        attach(0,samples,GL_RGBA8,GL_COLOR_ATTACHMENT0,w,h);
        attach(1,samples,GL_DEPTH_COMPONENT24,GL_DEPTH_ATTACHMENT,w,h);
        // Samples can only be resolved one to one, so a stretched picture
        // goes through this second buffer.
        glBindFramebuffer(GL_FRAMEBUFFER,frame[1]);
        attach(2,0,GL_RGBA8,GL_COLOR_ATTACHMENT0,native()?1:w,native()?1:h);
        glBindRenderbuffer(GL_RENDERBUFFER,0);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void begin() const {
        glBindFramebuffer(GL_FRAMEBUFFER,frame[0]);
        glViewport(0,0,w,h);
    }
    void present() const {
        glBindFramebuffer(GL_READ_FRAMEBUFFER,frame[0]);
        if(!native()) {
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,frame[1]);
            glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,frame[1]);
        }
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
        glBlitFramebuffer(0,0,w,h,0,0,width,height,GL_COLOR_BUFFER_BIT,native()?GL_NEAREST:GL_LINEAR);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
    }
};
