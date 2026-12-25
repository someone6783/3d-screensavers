#pragma once
#include "models.hpp"
#include "shaders.hpp"
#include "gl.hpp"

struct Swimmer {
    int model;
    float x,y,len,yaw,pitch,beat,effort,z,level,order;
};

struct Group {
    int model;
    float start,level,size,speed,depth;
    int population;
};
// Positions in screen heights, except start which is a fraction of the span.
// Signed velocities are the long-term drift, with a burst-and-glide cycle.
static constexpr Group groups[]={
    {4,.236,.430,.437, .055,.043,1},
    {1,.091,.295,.327, .055,.165,1},
    {2,.396,.350,.281,-.061,.102,2},
    {0,.112,.664,.227,-.061,.052,2},
    {3,.380,.673,.317, .055,.131,1},
    {5,.287,.214,.115,-.083,.286,8},
    {1,.714,.476,.432,-.061,.034,1},
    {3,.909,.292,.341,-.061,.080,1},
    {2,.794,.327,.285, .055,.131,1},
    {0,.605,.420,.252, .055,.040,2},
    {5,.698,.206,.128, .094,.284,7},
    {4,.858,.689,.329,-.061,.196,1},
    {2,.555,.644,.251,-.061,.136,1},
    {6,.458,.513,.044,-.076,1.3,24},
    {6,.745,.373,.043, .063,1.4,19},
    {3,-.070,.516,.242, .055,.244,1},
    {5,.993,.645,.166, .055,.165,3},
    {0,1.124,.400,.217,-.061,.120,1},
};

static float random01(unsigned key) {
    key^=key>>16; key*=0x7feb352d; key^=key>>15; key*=0x846ca68b; key^=key>>16;
    return (key>>8)*(1.f/16777216.f);
}
static double wrap(double x,double period) {
    return x-std::floor(x/period)*period;
}

class Scene {
    std::array<Swimmer,128> school{};
    int count=0;
    // Analytic tracks let us resume immediately after sleep, and avoid accumulating
    // integration error or increasing speed when frames are dropped.
    void populate(float aspect,double time) {
        count=0;
        float scale=std::clamp(aspect/3.4f,.69f,1.f);
        for(unsigned i=0;i<std::size(groups);++i) {
            Group g=groups[i];
            if(aspect<2.5f && (i==2 || i==6 || i==10 || i==11 || i>=14)) continue;
            const bool distant=g.model==6;
            const float dir=g.speed<0?-1:1;
            const double a=i*4.583, freq=.46+random01(19+i)*.24;
            const float speed=g.speed*scale;
            // Each current carries several loosely spaced groups. Keeping their
            // mean speed equal prevents a long empty stretch on either display.
            double path=aspect*g.start+speed*(time+.77*(sin(time*freq+a)-sin(a))
                                +1.74*(sin(time*.201+a*3)-sin(a*3))
                                +2.85*(sin(time*.074+a*5)-sin(a*5)));
            float pad=g.population>4?.61f:.48f;
            float x0=wrap(path+pad,aspect+pad*2)-pad;
            float cruise=1+.77*freq*cos(time*freq+a)+.35*cos(time*.201+a*3)+.21*cos(time*.074+a*5);
            for(int j=0;j<g.population;++j) {
                unsigned id=83*i+j;
                float key=6.28318f*random01(id+300);
                float dx=0,dy=0,ratio=1;
                if(g.population==2 && j) {
                    dx=-dir*g.size*.99f;
                    dy=g.model==2?.080f:-.072f;
                    ratio=.724f;
                } else if(g.population>2) {
                    float spread=distant?.53:.405;
                    // Stagger followers on both sides of a slowly bending path.
                    int rank=(j+1)/2;
                    dx=-dir*spread*(2.f*rank/g.population-.46f);
                    dx+=(random01(id+411)-.5f)*g.size;
                    dy=(j%2?1:-1)*(.018f+random01(id+32)*.055f)*sin(2.8f*j/g.population+.31f);
                    if(distant) dy+=(random01(id+911)-.5f)*.074f;
                    ratio=.62f+.48f*random01(id+153);
                }
                double local=time+j*.32;
                float x=x0+scale*(dx+.019*sin(local*.66+key));
                if(x<-.31f || x>aspect+.31f) continue;
                double u=local*.214+a, v=local*.517+key, slow=local*.097+key;
                float excursion=g.level<.24?.044f:.084f;
                float y=g.level+dy+excursion*(sin(u)*.66+sin(slow)*.51)+.018*sin(v);
                float vy=excursion*(.141*cos(u)+.049*cos(slow))+.0093*cos(v);
                float pitch=std::clamp(atan2f(dir*vy,.062f+fabsf(speed)*cruise),-.26f,.26f);
                float dive=sin(local*.291+key);
                float z=g.depth+.054f*dive+.035f*sin(slow)+(1-ratio)*.35f;
                if(distant) z=1.09f+.60f*random01(434+id)+.07f*dive;
                float len=g.size*scale*ratio*(1-.119*dive+.049*cos(slow));
                double rate=4.15+.41/g.size+random01(343+id)*.85;
                double beat=wrap(time*rate+.82*sin(time*freq+a)+key,12.56637061436);
                float yaw=(dir>0?3.14159265f:0)+.465*cos(local*.291+key)+.144*sin(u)+.055*sin(beat);
                school[count++]={g.model,x,y,len,yaw,pitch,(float)beat,.52f+.37f*cruise,std::max(0.f,z),
                                 g.level+dy,g.depth+(1-ratio)*.35f};
            }
        }
        // Avoid long superpositions of similarly sized fish swimming abreast.
        // Displace both routes continuously as they come into one another's range.
        for(int pass=0;pass<3;++pass) for(int i=0;i<count;++i) for(int j=0;j<i;++j) {
            auto& a=school[i]; auto& b=school[j];
            if(a.model>=5 || b.model>=5) continue;
            float span=(a.len+b.len)*.5f;
            float dx=fabsf(a.x-b.x)/span;
            if(dx>1.42f) continue;
            float side=a.level>b.level?1.f:-1.f;
            float clearance=span*(.59f-.20f*dx*dx);
            float s=std::clamp((1.42f-dx)*1.52f,0.f,1.f);
            float push=.48f*side*s*s*(3-2*s)*std::max(0.f,clearance-side*(a.y-b.y));
            a.y=std::clamp(a.y+push,.085f+a.len*.28f,.916f-a.len*.28f);
            b.y=std::clamp(b.y-push,.085f+b.len*.28f,.916f-b.len*.28f);
        }
        std::sort(school.begin(),school.begin()+count,[](auto& a,auto& b){return a.order>b.order;});
    }
    Model meshes[7]{};
    GLuint water,fish,dust;
    GLint currentWater,currentFish,drift,pose,swim,dustTime,bubbles;
    float aspect;
public:
    Scene(int w,int h):aspect(float(w)/h) {
        water=shaderProgram(waterVS,waterFS);
        fish=shaderProgram(fishVS,fishFS);
        dust=shaderProgram(dustVS,dustFS);
        for(GLuint program:{water,fish,dust}) {
            glUseProgram(program);
            glUniform1f(glGetUniformLocation(program,"aspect"),aspect);
            glUniform1i(glGetUniformLocation(program,"reef"),0);
            glUniform1i(glGetUniformLocation(program,"skin"),1);
            glUniform1i(glGetUniformLocation(program,"flow"),2);
        }
        currentWater=glGetUniformLocation(water,"current");
        currentFish=glGetUniformLocation(fish,"current");
        drift=glGetUniformLocation(water,"drift");
        pose=glGetUniformLocation(fish,"pose");
        swim=glGetUniformLocation(fish,"swim");
        dustTime=glGetUniformLocation(dust,"time");
        bubbles=glGetUniformLocation(dust,"bubbles");
        pngTexture(0,reef_begin,reef_end);
        pngTexture(1,fish_begin,fish_end);
        texture(2,384,384,light_begin,true);
        GLuint array,buffer[2];
        glGenVertexArrays(1,&array);
        glBindVertexArray(array);
        glGenBuffers(2,buffer);
        Geometry geo;
        for(int i=0;i<6;++i) meshes[i]=geo.create(i);
        meshes[6]=geo.create(5,true);
        glBindBuffer(GL_ARRAY_BUFFER,buffer[0]);
        glBufferData(GL_ARRAY_BUFFER,geo.vertices.size()*sizeof(Vertex),geo.vertices.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffer[1]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,geo.indices.size()*sizeof(unsigned),geo.indices.data(),GL_STATIC_DRAW);
        auto attr=[](int i,int n,size_t offset) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offset));
        };
        attr(0,3,offsetof(Vertex,x)); attr(1,2,offsetof(Vertex,u));
        attr(2,3,offsetof(Vertex,nx)); attr(3,3,offsetof(Vertex,fin));
        glFrontFace(GL_CW);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_DITHER);
        glViewport(0,0,w,h);
    }
    void render(double t) {
        populate(aspect,t);
        float currents[]={(float)wrap(t*.038,1),(float)wrap(t*.016,1),
                          (float)wrap(t*-.025,1),(float)wrap(t*.043,1)};
        glUseProgram(water);
        glUniform4fv(currentWater,1,currents);
        glUniform4f(drift,sin(t*.13),sin(t*.21),sin(t*.19)*.015,wrap(t*.035,1));
        glDrawArrays(GL_TRIANGLES,0,3);
        glEnable(GL_BLEND);
        glEnable(GL_CULL_FACE);
        glUseProgram(fish);
        glUniform4fv(currentFish,1,currents);
        float poses[64*4], swims[64*4];
        for(int i=0;i<count;) {
            int id=school[i].model;
            int batch=0;
            while(i<count && school[i].model==id && batch<64) {
                auto &s=school[i++];
                auto p=poses+4*batch, b=swims+4*batch;
                p[0]=s.x; p[1]=s.y; p[2]=s.len; p[3]=s.yaw;
                b[0]=s.pitch; b[1]=s.beat; b[2]=s.effort; b[3]=s.z;
                ++batch;
            }
            glUniform4fv(pose,batch,poses);
            glUniform4fv(swim,batch,swims);
            auto m=meshes[id];
            glDrawElementsInstanced(GL_TRIANGLES,m.count,GL_UNSIGNED_INT,
                reinterpret_cast<void*>(m.first*sizeof(unsigned)),batch);
        }
        glDisable(GL_CULL_FACE);
        glUseProgram(dust);
        glUniform1f(dustTime,t);
        glUniform1i(bubbles,0);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,int(aspect*230));
        glUniform1i(bubbles,1);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,22);
        glDisable(GL_BLEND);
    }
};
