#pragma once
#include "koi.hpp"
#include "shaders.hpp"
#include "garden.hpp"
#include <string>
#ifndef _WIN32
#include <sys/mman.h>
#include <malloc.h>
#endif

extern "C" const unsigned char lily_begin[],lily_end[],art_end[];

struct Pass {
    GLuint id;
    int night,time,drift,fish,bones,location,variation;
    void build(const char *vs,const char *fs,float aspect) {
        auto code=[](const char *src){return std::string(pondGLSL)+src;};
        id=shaderProgram(code(vs).c_str(),code(fs).c_str());
        auto loc=[&](const char *name){return glGetUniformLocation(id,name);};
        glUseProgram(id);
        glUniform1i(loc("bottomMap"),0);glUniform1i(loc("pigment"),1);
        glUniform1i(loc("waves"),2);glUniform1i(loc("flowers"),3);
        glUniform1i(loc("sky"),4);glUniform1f(loc("aspect"),aspect);
        time=loc("time");night=loc("night");drift=loc("drift");
        fish=loc("fish");bones=loc("bones");location=loc("location");variation=loc("variation");
    }
    void use(float dim,double t) const {
        glUseProgram(id);
        glUniform1f(time,t);
        glUniform1f(night,dim);
        glUniform4f(drift,fmod(.032*t,1.),fmod(.019*t,1.),fmod(-.024*t,1.),fmod(.015*t,1.));
    }
};

class Scene {
    Pond pond;
    GLuint bodyVAO,flowerVAO;
    Batch carp[6],lilies;
    Pass floorPass,koiPass,shadow,lilyPass,reflections,ringPass,motes;
    float night=0,target=0;
    double previous=0;
    struct Ripple {V p{}; double start=-100.;};
    std::array<Ripple,12> circles;
    int next=0;
    double nextRise=1.23;
    std::array<std::array<Pond::Bone,34>,11> bones;
    void shoal(Pass &pass,double t,bool cast) {
        constexpr float centres[]={196,195,511,514,837,836};
        pass.use(night,t);
        for(int i=0;i<pond.count;++i) {
            auto& f=pond.fish[i];
            glUniform4f(pass.fish,f.size,f.p.z,f.phase,centres[f.pattern]/1024);
            glUniform4fv(pass.bones,34,&bones[i][0].x);
            if(cast) glDrawArrays(GL_TRIANGLE_STRIP,0,66);
            else carp[f.pattern].draw();
        }
    }
public:
    Scene(int w,int h):pond(float(w)/h) {
        float a=pond.aspect;
        floorPass.build(fullVS,floorFS,a);
        shadow.build(shadowVS,shadowFS,a);
        koiPass.build(carpVS,carpFS,a);
        lilyPass.build(lilyVS,lilyFS,a);
        ringPass.build(ringVS,ringFS,a);
        reflections.build(fullVS,reflectionFS,a);
        motes.build(motesVS,motesFS,a);
        pngTexture(0,reef_begin,reef_end);
        pngTexture(1,fish_begin,fish_end);
        texture(2,384,384,light_begin,true);
        pngTexture(3,lily_begin,lily_end);
        Canopy{};
        {
            CarpMesh mesh;
            for(int i=0;i<6;++i) carp[i]=mesh.create(i);
            bodyVAO=mesh.upload();
        }
        {
            Lilies mesh(a);
            lilies={0,int(mesh.indices.size())};
            flowerVAO=mesh.upload();
        }
        glViewport(0,0,w,h);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
#ifndef _WIN32
        madvise(const_cast<unsigned char*>(reef_begin),uintptr_t(art_end)-uintptr_t(reef_begin),MADV_DONTNEED);
#endif
#ifdef __GLIBC__
        malloc_trim(0);
#endif
    }
    void setNight(bool dim,bool instant=false) {
        target=dim?1.f:0.f;
        if(instant) night=target;
    }
    void render(double t) {
        float dt=std::clamp(float(t-previous),0.f,.10f); previous=t;
        night+=std::clamp(target-night,-.71f*dt,.71f*dt);
        pond.update(t);
        int shallowest=0;
        for(int i=0;i<pond.count;++i) {
            bones[i]=pond.spine(i);
            if(pond.fish[i].p.z<pond.fish[shallowest].p.z) shallowest=i;
        }
        if(t>=nextRise) {
            auto nose=bones[shallowest][0];
            V p={nose.x,nose.y,0};
            circles[next++%circles.size()]={p,t};
            circles[next++%circles.size()]={p,t+.39};
            nextRise=t+3.42+noise(next)*2.85;
        }
        glBindVertexArray(bodyVAO);
        floorPass.use(night,t);
        glDrawArrays(GL_TRIANGLES,0,3);
        glEnable(GL_BLEND);
        shoal(shadow,t,true);
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        shoal(koiPass,t,false);
        glDisable(GL_DEPTH_TEST);
        reflections.use(night,t);
        glDrawArrays(GL_TRIANGLES,0,3);
        ringPass.use(night,t);
        for(auto &r:circles) {
            float age=(t-r.start)/2.7;
            if(age<0 || age>1) continue;
            glUniform4f(ringPass.location,r.p.x,r.p.y,age,0);
            glDrawArrays(GL_TRIANGLE_STRIP,0,4);
        }
        motes.use(night,t);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,595);
        glBindVertexArray(flowerVAO);
        lilyPass.use(night,t);
        glUniform4f(lilyPass.variation,1,0,0,0);
        lilies.draw();
        glUniform4f(lilyPass.variation,0,0,0,0);
        glEnable(GL_DEPTH_TEST);
        lilies.draw();
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
    }
};
