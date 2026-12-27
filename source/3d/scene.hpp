#pragma once
#include "fish.hpp"
#include "fishdetail.hpp"
#include "motion.hpp"
#include "submarine.hpp"
#ifdef FISH_TANK
#include "../tank/garden.hpp"
#else
#include "habitat.hpp"
#endif
#include "material.hpp"
#include "shaders.hpp"
#include <string>
#ifndef _WIN32
#include <sys/mman.h>
#include <malloc.h>
#endif

extern "C" const unsigned char art_end[];

struct Program {
    GLuint name;
    GLint eye,clock,current,poses,bones,dark,lamp,aim,craft;
    void compile(const char* vertex,const char* fragment,bool shadow=false,bool particles=false) {
        std::string preamble="#version 330 core\n";
#ifdef FISH_TANK
        preamble+="#define FISH_TANK\n";
#endif
        if(shadow) preamble+="#define LIGHT_PASS\n";
        bool ultra=quality==Ultra && vertex==fishVS;
        if(ultra) preamble+="#define ULTRA\n";
        preamble+=transforms;
        std::string vs=preamble+vertex;
        std::string fs=preamble+((shadow||particles)?"":lighting)+(ultra&&!shadow?fishDetail:"")+fragment;
        name=shaderProgram(vs.c_str(),fs.c_str());
        auto uniform=[&](const char *s){return glGetUniformLocation(name,s);};
        glUseProgram(name);
        eye=uniform("eye"); clock=uniform("clockData"); current=uniform("current"); poses=uniform("fish");
        bones=uniform("bones");
        dark=uniform("night"); lamp=uniform("lamp"); aim=uniform("aim"); craft=uniform("craft");
        glUniform1i(uniform("skin"),1);
        glUniform1i(uniform("flow"),2); glUniform1i(uniform("grain"),3);
        glUniform1i(uniform("shade"),4);
        glUniform1i(uniform("mineral"),5);
        glUniform1i(uniform("pebbles"),6);
    }
};

class Scene {
    static constexpr int sw=1536,sh=768;
    ScaledFrame screen;
    float aspect;
    GLuint floorVAO,fishVAO,shadowFBO,staticFBO,subVAO;
    Batch bottom,speciesMeshes[7],hull;
    Program sky,terrain,prepass,fish,terrainShadow,fishShadow,dust,sub,beam,subShadow;
#ifdef FISH_TANK
    Program glass;
#endif
    Swarm school;
    Voyage boat;
    float night=0,target=0;
    double previous=0;
    bool baked=false;
    float camera[4],light[4],clockData[4];
    void use(const Program &program) {
        glUseProgram(program.name);
        glUniform4fv(program.eye,1,camera);
        glUniform4fv(program.clock,1,clockData);
        glUniform4fv(program.current,1,light);
        glUniform1f(program.dark,night);
        glUniform4f(program.lamp,boat.lamp.x,boat.lamp.y,boat.lamp.z,boat.visible?1.f:0.f);
        glUniform3f(program.aim,boat.aim.x,boat.aim.y,boat.aim.z);
    }
    void drawSub(bool shadow) {
        if(!boat.visible)return;
        auto &program=shadow?subShadow:sub;
        use(program);
        glBindVertexArray(subVAO);
        glUniform3fv(program.craft,4,&boat.axes[0].x);
        hull.draw();
    }
    void drawTerrain(bool shadow) {
        use(shadow?terrainShadow:terrain);
        glBindVertexArray(floorVAO);
        bottom.draw();
    }
    void drawFish(bool shadow) {
        Program &program=shadow?fishShadow:fish;
        use(program);
        glBindVertexArray(fishVAO);
        static_assert(sizeof(Pose)==16*sizeof(float));
        // Six sets of 34 joints and four pose vectors fit GL 3.3's minimum
        // of 256 vertex uniform vectors, with room for the camera and light.
        const int batch=6;
        for(int i=shadow?5:6;i>=0;--i) {
            int start=school.first[i], copies=school.first[i+1]-start;
            if(!copies) continue;
            for(int j=0;j<copies;j+=batch) {
                int n=std::min(copies-j,batch);
                glUniform4fv(program.bones,34*n,&school.bones[start+j][0].x);
                glUniform4fv(program.poses,4*n,reinterpret_cast<const float*>(&school.poses[start+j]));
                speciesMeshes[i].draw(n);
            }
        }
    }
    void createShadowMap(GLuint& fbo) {
        GLuint depth;
        glGenTextures(1,&depth);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D,depth);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT16,sw,sh,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_BORDER);
        const float white[]={1,1,1,1};
        glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,white);
        glGenFramebuffers(1,&fbo);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
        glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to allocate the reef shadow map.");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    static void createGrain() {
        // A periodic, multi-scale material texture shared by sand, rock and coral.
        constexpr int w=256;
        std::vector<unsigned char> pixels(w*w*4);
        for(int y=0;y<w;++y) for(int x=0;x<w;++x) {
            auto value=[&](int s,unsigned k) {
                int i=x/s,j=y/s,m=w/s;
                float u=ease((x%s)/float(s)),v=ease((y%s)/float(s));
                auto h=[&](int a,int b){return noise(k+unsigned((a%m)+(b%m)*m));};
                return (1-v)*((1-u)*h(i,j)+u*h(i+1,j))+v*((1-u)*h(i,j+1)+u*h(i+1,j+1));
            };
            int p=(y*w+x)*4;
            pixels[p]=255*(.39f*value(32,3)+.30f*value(8,80)+.19f*value(4,102)+.12f*value(1,31));
            pixels[p+1]=255*(.59f*value(16,138)+.41f*value(3,24));
            pixels[p+2]=255*noise(p);
            pixels[p+3]=255;
        }
        texture(3,w,w,pixels.data(),true);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    }
    // Leave out what never shows: the empty triangles where a tube or a leaf
    // closes to a point, and whatever lies under the bed or beyond the sides.
    // This follows populate(), as the fish avoid the whole habitat.
    void trim(Habitat &mesh) const {
        const float slope=.5f*aspect/Swarm::focal;
        auto buried=[](V p) {
#ifdef FISH_TANK
            return p.y>Habitat::floorY(p.x,p.z)+.012f;
#else
            return p.y>.69f;
#endif
        };
        size_t kept=0;
        for(size_t i=0;i<mesh.indices.size();i+=3) {
            V p[3];
            int hidden=0,left=0,right=0;
            for(int k=0;k<3;++k) {
                p[k]=mesh.vertices[mesh.indices[i+k]].p;
                hidden+=buried(p[k]);
                // Wide enough for the lens drift and for shadows cast inwards.
                left+=p[k].x<-p[k].z*slope-.55f;
                right+=p[k].x>p[k].z*slope+.55f;
            }
            V n=cross(p[1]-p[0],p[2]-p[0]);
            if(hidden==3 || left==3 || right==3 || dot(n,n)<1.e-18f) continue;
            for(int k=0;k<3;++k) mesh.indices[kept++]=mesh.indices[i+k];
        }
        mesh.indices.resize(kept);
    }
public:
    Scene(int w,int h):screen(w,h),aspect(float(w)/h),school(aspect) {
        sky.compile(skyVS,skyFS);
        terrain.compile(terrainVS,terrainFS);
        prepass.compile(terrainVS,"void main(){}",false,true);
        fish.compile(fishVS,fishFS);
        fishShadow.compile(fishVS,fishFS,true);
        terrainShadow.compile(terrainVS,"void main(){}",true);
        dust.compile(dustVS,dustFS,false,true);
        sub.compile(subVS,subFS);
        subShadow.compile(subVS,"void main(){}",true);
        beam.compile(beamVS,beamFS,false,true);
        pngTexture(1,fish_begin,fish_end);
        texture(2,384,384,light_begin,true);
        // The surface recedes almost edge on, so filter along the view too.
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        filterSlopes();
        createGrain();
        mineralTexture();
#ifdef FISH_TANK
        glass.compile(skyVS,glassFS,false,true);
        gravelTexture();
#endif
        createShadowMap(staticFBO);
        createShadowMap(shadowFBO);
        {
            SubMesh model;
            model.build();
            subVAO=model.upload();
            hull={0,int(model.indices.size())};
        }
        {
            FishMesh geometry;
            for(int i=0;i<6;++i) speciesMeshes[i]=geometry.build(i,false,h>=1620);
            speciesMeshes[6]=geometry.build(5,true);
            fishVAO=geometry.upload();
        }
        {
            Habitat reef;
            reef.build(school.width);
            school.populate(reef);
#ifndef FISH_TANK
            reef.distance(school.width);
#endif
            trim(reef);
            floorVAO=reef.upload();
            bottom={0,int(reef.indices.size())};
#ifdef REEF_TEST
            GLint bits;
            glGetIntegerv(GL_DEPTH_BITS,&bits);
            fprintf(stderr,"Terrain: %zu vertices, %zu triangles, %d-bit depth\n",
                    reef.vertices.size(),reef.indices.size()/3,bits);
#endif
        }
        glEnable(GL_DEPTH_TEST);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_DITHER);
        // The desktop build has no asset streaming. Once the driver has
        // copied the meshes and textures, release the temporary CPU pages.
#ifndef _WIN32
        madvise(const_cast<unsigned char*>(fish_begin),uintptr_t(art_end)-uintptr_t(fish_begin),MADV_DONTNEED);
#endif
#ifdef __GLIBC__
        malloc_trim(0);
#endif
    }

    void setScale(float s) {screen.resize(s);}
    void render(double t) {
        float delta=std::clamp(float(t-previous),0.f,.10f);
        previous=t;
        night+=std::clamp(target-night,-.71f*delta,.71f*delta);
        boat.move(t,aspect);
        school.update(t,boat);
        camera[0]=(.105*sin(t*.19)+.047*sin(t*.34))*school.pan;
        camera[1]=.023*sin(t*.263)+.009*sin(t*.443);
        camera[2]=.064*sin(t*.163);
        camera[3]=aspect;
        clockData[0]=t;
        clockData[1]=camera[0]*.28f;
        clockData[2]=camera[1]*.24f;
        clockData[3]=1.74f;
#ifdef FISH_TANK
        camera[0]*=.071f;
        camera[1]*=.145f;
        camera[2]*=.106f;
        clockData[3]=4.4f;
#endif
        light[0]=fmod(t*.040,1.); light[1]=fmod(t*.016,1.);
        light[2]=fmod(t*-.029,1.); light[3]=fmod(t*.041,1.);

        // Cache the reef's shadow, then add the moving silhouettes.
        glViewport(0,0,sw,sh);
        if(!baked) {
            glBindFramebuffer(GL_FRAMEBUFFER,staticFBO);
            glClear(GL_DEPTH_BUFFER_BIT);
            drawTerrain(true);
            baked=true;
        }
        glBindFramebuffer(GL_READ_FRAMEBUFFER,staticFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,shadowFBO);
        glBlitFramebuffer(0,0,sw,sh,0,0,sw,sh,GL_DEPTH_BUFFER_BIT,GL_NEAREST);
        drawFish(true);
        drawSub(true);

        screen.begin();
        glClear(GL_DEPTH_BUFFER_BIT);
        // Only shade the visible surfaces of the branching reef. The first
        // pass uses no texture lookups and shares the window's depth buffer.
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        use(prepass);
        glBindVertexArray(floorVAO);
        bottom.draw();
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glDepthFunc(GL_EQUAL);
        drawTerrain(false);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        use(sky);
        glDrawArrays(GL_TRIANGLES,0,3);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
        drawSub(false);
        glEnable(GL_BLEND);
        drawFish(false);
        glDepthMask(GL_FALSE);
        if(boat.visible) {
            use(beam);
            glUniform3fv(beam.craft,4,&boat.axes[0].x);
            glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,42);
        }
        use(dust);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,1300);
#ifdef FISH_TANK
        glDisable(GL_DEPTH_TEST);
        use(glass);
        glDrawArrays(GL_TRIANGLES,0,3);
        glEnable(GL_DEPTH_TEST);
#endif
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        screen.present();
    }
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void callSub(double t) {boat.call(t);}
};
