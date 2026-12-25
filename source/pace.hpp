#pragma once
// Keeps the frame rate steady on any screen and graphics card. It times each
// frame on the GPU. When a scene takes too much of the frame, it is drawn at a
// lower resolution and scaled up to the window; when there's plenty to spare,
// the resolution goes back up. Include after the OpenGL functions.
#include <algorithm>
#include <cmath>

class Pace {
    static constexpr int slots=4;
    GLuint query[slots]{};
    int issued=0,taken=0,skip=0,count=0,window=0;
    bool on=false,open=false;
    double budget=0,sum=0,rest=0,forget=0;
    float cap=1,failed=2;
public:
    static constexpr float least=.5f;
    float scale=1; // of the window's width and height
    // Bound the very first allocation too: a large span can run out of
    // texture space or memory before the first timing result comes back.
    static float initial(int w,int h) {
        GLint tex=0,buffer=0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE,&tex);
        glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE,&buffer);
        return std::min({1.f,sqrtf(8.4e6f/(float(w)*h)),float(std::min(tex,buffer))/std::max(w,h)});
    }
    // Called once per context. A layout change destroys the previous one.
    float init(int w,int h,int fps) {
        *this=Pace();
        GLint bits=0;
        glGetQueryiv(GL_TIME_ELAPSED,GL_QUERY_COUNTER_BITS,&bits);
        on=bits>0;
        if(on) glGenQueries(slots,query);
        budget=1000./fps;
        cap=initial(w,h);
        scale=cap;
        skip=3; window=8;
        return scale;
    }
    void begin() {
        if(!on || issued-taken>=slots) return;
        glBeginQuery(GL_TIME_ELAPSED,query[issued%slots]);
        open=true;
    }
    void end() {
        if(!open) return;
        glEndQuery(GL_TIME_ELAPSED);
        open=false;
        ++issued;
    }
    // Reads the times that have come in. True when the scale should change.
    bool update(double t) {
        while(taken<issued) {
            GLuint ready=0,ns=0;
            glGetQueryObjectuiv(query[taken%slots],GL_QUERY_RESULT_AVAILABLE,&ready);
            if(!ready) break;
            glGetQueryObjectuiv(query[taken++%slots],GL_QUERY_RESULT,&ns);
            if(skip>0) {--skip; continue;}
            sum+=ns*1e-6; ++count;
        }
        if(count<window) return false;
        const float share=float(sum/count/budget);
        sum=0; count=0; window=24;
        float next=scale;
        if(share>.90f) {
            // Too slow. Remember where, so as not to keep trying it.
            failed=scale; forget=t+600; rest=t+30;
            next=scale*sqrtf(.74f/share);
        } else if(share<.50f && scale<cap && t>rest) {
            next=scale*std::min(1.25f,sqrtf(.70f/std::max(share,.05f)));
            if(t<forget) next=std::min(next,failed-.05f);
            rest=t+10;
        }
        next=std::clamp(floorf(next*20+.5f)/20,least,std::max(least,cap));
        if(next>cap) next=cap;
        if(fabsf(next-scale)<.02f) return false;
        scale=next;
        skip=slots+1;
        return true;
    }
};
