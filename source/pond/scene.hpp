#pragma once
#include "koi.hpp"
#include "../3d/fishdetail.hpp"
#include "shaders.hpp"
#include "garden.hpp"
#include "bed.hpp"
#include "../3d/material.hpp"
#include <string>
#ifndef _WIN32
#include <sys/mman.h>
#include <malloc.h>
#endif

extern "C" const unsigned char art_end[];

struct Pass {
    GLuint id;
    int night,time,drift,fish,bones,location,variation,lens;
    void build(const char *vs,const char *fs,float aspect) {
        auto code=[](const char *src){
            std::string head=pondGLSL;
#ifdef PONDSIDE
            head.insert(head.find('\n')+1,"#define PONDSIDE\n");
#endif
            if(quality==Ultra && (src==carpVS || src==carpFS)) {
                head+="#define ULTRA\n";
                if(src==carpFS) head+=fishDetail;
            }
            return head+src;
        };
        id=shaderProgram(code(vs).c_str(),code(fs).c_str());
        auto loc=[&](const char *name){return glGetUniformLocation(id,name);};
        glUseProgram(id);
        glUniform1i(loc("shade"),0);glUniform1i(loc("pigment"),1);
        glUniform1i(loc("waves"),2);glUniform1i(loc("gravel"),3);glUniform1i(loc("mineral"),5);
        glUniform1i(loc("sky"),4);glUniform1f(loc("aspect"),aspect);
        time=loc("time");night=loc("night");drift=loc("drift");
        fish=loc("fish");bones=loc("bones");location=loc("location");variation=loc("variation");lens=loc("lens");
    }
    void use(float dim,double t) const {
        glUseProgram(id);
        glUniform1f(time,t);
        glUniform1f(night,dim);
        glUniform2f(lens,.030f*sinf(float(fmod(t*.113,2*3.14159265358979))),.021f*sinf(float(fmod(t*.079,2*3.14159265358979))+1));
        glUniform4f(drift,fmod(.032*t,1.),fmod(.019*t,1.),fmod(-.024*t,1.),fmod(.015*t,1.));
    }
};

class Scene {
    Pond pond;
    ScaledFrame screen;
    GLuint bodyVAO,flowerVAO,bedVAO,shadeFBO=0;
    int shadeW=0;
    static constexpr int shadeH=512;
    Batch carp[6],leaves,flowers,silt,growth;
    Pass bedPass,koiPass,cast,lilyPass,reflections,ringPass,motes;
    float night=0,target=0;
    double previous=0;
    std::vector<std::array<Pond::Bone,34>> bones;
    void shoal(Pass &pass,double t,bool shadow) {
        constexpr float centres[]={196,195,511,514,837,836};
        pass.use(night,t);
        for(int i=0;i<pond.count;++i) {
            auto& f=pond.display[i];
            if(!shadow) glUniform4f(pass.variation,f.fin,f.brake,f.tilt,f.effort);
            if(!shadow)
                glUniform4f(pass.location,-cosf(f.trail[0]),-sinf(f.trail[0]),cosf(f.tilt),sinf(f.tilt));
            glUniform4f(pass.fish,f.size,f.p.z,f.phase,centres[f.pattern]/1024);
            glUniform4fv(pass.bones,34,&bones[i][0].x);
            if(shadow) glDrawArrays(GL_TRIANGLE_STRIP,0,66);
            else carp[f.pattern].draw();
        }
    }
    void createShade() {
        // Mipmaps give softer shadows further below what casts them.
        shadeW=std::clamp(int(shadeH*(pond.aspect+.30f)/1.40f)&~31,256,4096);
        texture(0,shadeW,shadeH,nullptr,false);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        GLuint name;
        glGetIntegerv(GL_TEXTURE_BINDING_2D,reinterpret_cast<GLint*>(&name));
        glGenerateMipmap(GL_TEXTURE_2D);
        glGenFramebuffers(1,&shadeFBO);
        glBindFramebuffer(GL_FRAMEBUFFER,shadeFBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,name,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to allocate the pond's shadow map.");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void createGravel(int h) {
        const int n=h>1300?2048:1024;
        Pass grain;
        grain.build(fullVS,grainFS,1);
        texture(3,n,n,nullptr,true);
        GLuint name,fbo;
        glGetIntegerv(GL_TEXTURE_BINDING_2D,reinterpret_cast<GLint*>(&name));
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        glGenFramebuffers(1,&fbo);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,name,0);
        glViewport(0,0,n,n);
        glBindVertexArray(bodyVAO);
        glDrawArrays(GL_TRIANGLES,0,3);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glDeleteFramebuffers(1,&fbo);
        glDeleteProgram(grain.id);
        glActiveTexture(GL_TEXTURE3);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    // Fish and lilies block the sunlight on its way down.
    void castShadows(double t) {
        glBindFramebuffer(GL_FRAMEBUFFER,shadeFBO);
        glViewport(0,0,shadeW,shadeH);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_COLOR);
        glBindVertexArray(bodyVAO);
        shoal(cast,t,true);
        glBindVertexArray(flowerVAO);
        lilyPass.use(night,t);
        glUniform4f(lilyPass.variation,1,0,0,0);
        leaves.draw();
        glUniform4f(lilyPass.variation,0,0,0,0);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_BLEND);
        glActiveTexture(GL_TEXTURE0);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
public:
    Scene(int w,int h):pond(float(w)/h),screen(w,h),bones(pond.count) {
        float a=pond.aspect;
        bedPass.build(bedVS,bedFS,a);
        cast.build(castVS,castFS,a);
        koiPass.build(carpVS,carpFS,a);
        lilyPass.build(lilyVS,lilyFS,a);
        ringPass.build(ringVS,ringFS,a);
        reflections.build(surfaceVS,reflectionFS,a);
        motes.build(motesVS,motesFS,a);
        pngTexture(1,fish_begin,fish_end);
        texture(2,384,384,light_begin,true);
        mineralTexture();
        createShade();
        Canopy{};
        {
            CarpMesh mesh;
            for(int i=0;i<6;++i) carp[i]=mesh.create(i);
            bodyVAO=mesh.upload();
        }
        createGravel(h);
        {
            Lilies mesh(a);
            pond.pads=std::move(mesh.shelters);
            leaves=mesh.leaves; flowers=mesh.flowers;
            flowerVAO=mesh.upload();
        }
        {
            Bed mesh(a,pond.bank);
            silt=mesh.floor; growth=mesh.growth;
            bedVAO=mesh.upload();
#ifdef REEF_TEST
            fprintf(stderr,"Pond: %zu vertices, %zu triangles\n",mesh.vertices.size(),mesh.indices.size()/3);
#endif
        }
        glViewport(0,0,w,h);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
#ifndef _WIN32
        madvise(const_cast<unsigned char*>(fish_begin),uintptr_t(art_end)-uintptr_t(fish_begin),MADV_DONTNEED);
#endif
#ifdef __GLIBC__
        malloc_trim(0);
#endif
    }
    void setNight(bool dim,bool instant=false) {
        target=dim?1.f:0.f;
        if(instant) night=target;
    }
    void setScale(float s) {screen.resize(s);}
    void render(double t) {
        float dt=std::clamp(float(t-previous),0.f,.10f); previous=t;
        night+=std::clamp(target-night,-.71f*dt,.71f*dt);
        pond.update(t);
        for(int i=0;i<pond.count;++i) bones[i]=pond.spine(i);
        castShadows(t);
        screen.begin();
        glDepthMask(GL_TRUE);
        glClearColor(.004f,.03f,.035f,1);
        glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);
        glClearColor(0,0,0,0);
        glEnable(GL_DEPTH_TEST);
        glBindVertexArray(bedVAO);
        bedPass.use(night,t);
        growth.draw();   // what stands on the silt hides much of it
        silt.draw();
        glEnable(GL_BLEND);
        glBindVertexArray(bodyVAO);
        shoal(koiPass,t,false);
        // What lies on the surface: reflections, rings and fallen petals.
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        reflections.use(night,t);
        glDrawArrays(GL_TRIANGLES,0,3);
        ringPass.use(night,t);
        for(auto &r:pond.circles) {
            float age=(t-r.start)/2.7;
            if(age<0 || age>1) continue;
            glUniform4f(ringPass.location,r.p.x,r.p.y,age,0);
            glDrawArrays(GL_TRIANGLE_STRIP,0,4);
        }
        motes.use(night,t);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,595);
        glDepthFunc(GL_LESS);
        glBindVertexArray(flowerVAO);
        lilyPass.use(night,t);
        glUniform4f(lilyPass.variation,0,0,0,0);
        glDepthMask(GL_TRUE);
        leaves.draw();
        flowers.draw();
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        screen.present();
    }
};
