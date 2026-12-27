#pragma once
// At blade height in a meadow of eelgrass. X points to the viewer's left.
// The two hitching posts and the tails that hold them share a sway function.
#include "coral.hpp"
#ifdef REEF_TEST
#include "check.hpp"
#include <chrono>
#include <ctime>
#endif

namespace meadow {

constexpr auto palette=R"glsl(
#define GLOW_SLOTS 3
#define GLOW_SLOT(i) (2+2*(i))
const vec3 SIGMA=vec3(.151,.073,.081);
const vec3 HORIZON=vec3(.068,.524,.651), ABOVE=vec3(.41,1.09,.97), BELOW=vec3(.018,.249,.236);
const vec3 GLOW_WIDE=vec3(.23,.39,.28), GLOW_NARROW=vec3(.59,.69,.42);
const vec3 AMB_UP=vec3(.44,.61,.52), AMB_SIDE=vec3(.365,.44,.376), AMB_DOWN=vec3(.30,.26,.16);
const vec3 SUN_RGB=vec3(3.06,2.62,2.08), WINDOW_RGB=vec3(1.,1.1,.92);
const vec3 NIGHT_TINT=vec3(.44,.69,1.19);
const float NIGHT_LEVEL=.102, DEPTH_DIM=.098;
const float CAUSTIC_SCALE=.44, CAUSTIC_GAIN=1.68;
const float SURFACE_SCALE=.36, SURFACE_CHOP=1.95, MIRROR_GAIN=.58;
const vec3 SNOW_BOX=vec3(17.,3.9,11.), SNOW_DRIFT=vec3(.04,.004,.024), SNOW_TINT=vec3(.93,1.,.82);
const float SNOW_SIZE=.0032;
const float SHAFT_SCALE=.23, SHAFT_RANGE=8.;
const vec3 SHAFT_RGB=vec3(.55,.83,.55);
)glsl";

// Looking almost tangentially along the interface. Broken glints follow
// the same capillary waves as the caustic flecks on the sand.
constexpr auto surfaceFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 d=viewRay(uv*2.-1.);
    vec3 c=waterTint(d,camPos.y);
    if(d.y>.001) {
        float t=(SURFACE-camPos.y)/d.y;
        vec2 q=(camPos.xz+t*d.xz)*SURFACE_SCALE;
        vec3 a=texture(causticTex,q+drift.xy).xyz;
        vec3 b=texture(causticTex,q.yx*1.52+drift.zw+.31).xyz;
        vec3 e=texture(causticTex,q*4.2+drift.zw*1.82+b.xy*.054).xyz;
        vec2 slope=((a.xy+b.yx-1.)*.64+(e.xy-.5)*.83);
        vec3 n=normalize(vec3(slope.x,1.,slope.y));
        vec3 r=reflect(d,n);
        float w=smoothstep(.48,.72,dot(d,n));
        vec3 v=waterTint(r,SURFACE)*(.76+.39*b.z);
        v+=nightTint()*vec3(.69,.99,.87)*(w*(1.1+e.z)+a.z*b.z*.47);
        v+=nightTint()*vec3(3.,3.6,3.)*smoothstep(.67,.72,dot(d,n));
        c=mix(c,v,exp(-SIGMA*(t*(1.+.14*t))));
    }
    pixel=vec4(c,1.);
}
)glsl";
constexpr auto bladesVS=R"glsl(
layout(location=0) in vec3 uv;
layout(location=4) in vec4 root;
layout(location=5) in vec4 lean;
layout(location=6) in vec4 pigment;
out vec3 col,veil;
out vec3 coord;
void main() {
    float t=uv.y,u=uv.x;
    float a=lean.w+t*pigment.a;
    float wave=root.x*1.96+root.z*1.28;
#ifndef SHADOW_PASS
    wave+=1.3*TIME;
#endif
    vec2 drift=vec2(.17*sin(wave-1.6*t)+.07*cos(wave*.73-1.72*t),.084*sin(wave+.87-t));
    vec2 bend=lean.xy*(.52+.65*t)+drift+vec2(.082*sin(5.*t+lean.w),.062*cos(6.*t+lean.w));
    vec3 along=normalize(vec3(2.*t*bend.x,1.-.54*dot(bend,bend)*t,2.*t*bend.y));
    vec3 across=vec3(cos(a),0,sin(a));
    vec3 N=normalize(cross(along,across));
    vec3 p=root.xyz+root.w*vec3(bend.x*t*t,t-.18*dot(bend,bend)*t*t*t,bend.y*t*t);
    p+=cross(N,along)*u*lean.z*(.74+.26*sin(t*3.4))*(1.-.89*smoothstep(.82,1.,t));
    // Stiff leaf used as a holdfast, with the same deflection as the tail.
    if(lean.z<0.) {
        p=root.xyz+vec3(.088*sin(wave)*t*t,t*root.w,.048*cos(wave)*t*t);
        p+=across*u*abs(lean.z)*(1.-.85*smoothstep(.86,1.,t));
    }
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
    float mu=dot(N,sunDir.xyz);
    vec3 L=ambientLight(vec3(0,.4,0),p)+sunLight(p)*(.12+1.07*abs(mu));
    L+=vec3(.52,.41,.11)*nightTint()*smoothstep(.54,1.,t);
    vec3 light=L*pigment.rgb*(.125+1.02*smoothstep(.01,.79,t));
    vec3 d=p-camPos.xyz;
    float dist=length(d);
    vec3 T=exp(-SIGMA*dist);
    col=light*T;
    veil=waterTint(d/dist,camPos.y)*(1.-T);
    coord=vec3(u,t,root.x*71.+root.z*137.);
#endif
}
)glsl";

constexpr auto bladesFS=R"glsl(
#ifdef SHADOW_PASS
void main() {}
#else
in vec3 col,veil,coord;
out vec4 pixel;
void main() {
    float u=abs(coord.x), t=coord.y;
    float line=.89+.062*cos(u*26.)+.23*smoothstep(.12,.012,u)+.29*smoothstep(.81,.99,u);
    vec3 c=col*line+veil;
    if(NIGHT>.001) {
        float a=fract(coord.z*3.27);
        vec2 dotUV=vec2(coord.x-.9*sin(coord.z),28.*(t-.65-.22*cos(coord.z)));
        float flash=max(0.,sin(2.3*TIME+coord.z*3.)-.67);
        c+=vec3(.12,1.9,2.6)*NIGHT*flash*exp(-4.*dot(dotUV,dotUV))*step(.81,a);
    }
    pixel=vec4(c,1.);
}
#endif
)glsl";

inline float bed(float x,float z) {
    return .057f*sinf(1.92f*x+z*.82f)+.064f*cosf(2.16f*z-.63f*x)+.018f*sinf(5*x-3*z)
            +.31f*ease((z-3)*.34f);
}

struct Grass {
    struct Blade {V root; float h; float dx,dz,r,a; V color; float twist;};
    struct Patch {
        std::vector<Blade> blades;
        GLuint vao=0;
        Batch strip{};
        void finish(int rows) {
            PropMesh m;
            for(int i=0;i<=rows;++i) for(int j=0;j<2;++j) {
                m.cell(i,j,rows,1);
                m.add({j*2.f-1,i/float(rows),0},{0,1,0},{},0);
            }
            strip={0,int(m.indices.size())};
            vao=m.upload();
            std::sort(blades.begin(),blades.end(),[](const Blade& a,const Blade& b){return a.root.z<b.root.z;});
            GLuint buf;
            glGenBuffers(1,&buf);
            glBindBuffer(GL_ARRAY_BUFFER,buf);
            glBufferData(GL_ARRAY_BUFFER,blades.size()*sizeof(Blade),blades.data(),GL_STATIC_DRAW);
            for(int i=0;i<3;++i) {
                attrib(4+i,4,sizeof(Blade),16*i);
                glVertexAttribDivisor(4+i,1);
            }
        }
    } lod[3];
    void draw(const Shader& shader,bool shadow) const {
        shader.use();
        for(auto& p:lod) {
            if(shadow && &p==&lod[2]) break;
            glBindVertexArray(p.vao);
            p.strip.draw(p.blades.size());
        }
    }
    int triangles() const {
        int n=0;
        for(auto& p:lod) n+=p.blades.size()*p.strip.count/3;
        return n;
    }
    void grow(World& w,float half,float centre,float z0) {
        Random dice(1274);
        for(float s:{-1.f,1.f}) {
            float x=centre+s*.215f;
            V foot={x,bed(x,z0)-.034f,z0};
            lod[0].blades.push_back({foot,.73f,0,0,-.029f,.22f,{.25f,.62f,.032f},.12f});
            w.capsule(foot,foot+V{0,.73f,0},.05f,.113f);
        }
        // A clump's collision envelope encloses the whole sweep of its blades.
        auto tuft=[&](float x,float z,float height,int count,int detail) {
            V p={x,bed(x,z)-.045f,z};
            float angle=dice(0,tau);
            V color=mix({.03f,.34f,.041f},{.385f,.67f,.019f},dice());
            for(int j=0;j<count;++j) {
                angle+=2.4f;
                V d=ring(angle);
                float h=height*dice(.36f,1.03f), spread=dice(.09f,.39f);
                float r=dice(.011f,.031f)*(1+.39f*detail);
                lod[detail].blades.push_back({p+d*dice(.01f,.106f),h,d.x*spread,d.z*spread,
                    r,angle+dice(.43f,2.42f),color*dice(.54f,1.23f),dice(-2.4f,2.4f)});
            }
            if(z<5.5f && fabsf(x)<half+1.2f)
                w.shape(p-V{1,.12f,1},p+V{1,height+.04f,1},[=](V q){
                    V d=q-p;float t=sat(d.y/height);
                    return std::max(d.y-height*1.03f-.023f,
                                    sqrtf(d.x*d.x+d.z*d.z)-.14f-.72f*height*t*t);
                });
        };
        // Low hummocks on either side of a winding sand channel.
        for(int k=0;k<3;++k) {
            int count=int((k==0?130:k==1?370:735)*std::max(1.f,std::min(1.37f,half*.28f)));
            for(int i=0;i<count;++i) {
                float z=k==0?dice(-2.19f,.51f):k==1?dice(.52f,4.65f):dice(4.66f,13.8f);
                float width=half+(.75f+z)*std::min(1.38f,half*.36f)+.73f;
                float x=dice(-width,width);
                float path=fabsf(x+.65f+.58f*sinf(1.21f*z));
                float h=.28f+.78f*valueNoise(x*1.37f,z*.92f,775);
                if(k<2) {
                    if(path<.61f && z<3.5f) continue;
                    if(fabsf(x-centre)<.73f && z<z0+.29f) continue;
                    if(z<.1f && fabsf(x)<1.3f) h*=.55f;
                    if(z<-.86f && fabsf(x)<1.7f) h*=.79f;
                } else h*=1.23f;
                tuft(x,z,h,k==0?11:k==1?9:7,k);
            }
        }
        for(int i=0;i<15;++i)
            tuft(-.45f+dice(-.24f,.24f),.51f+dice(-.21f,.21f),dice(.24f,.48f),7,0);
        lod[0].finish(12); lod[1].finish(7); lod[2].finish(4);
    }
};

constexpr auto shapesVS=R"glsl(
layout(location=0) in vec3 pos;
layout(location=1) in vec3 norm;
layout(location=2) in vec4 color;
layout(location=3) in vec4 data;
out vec3 p,N,base,local;
out vec4 uv;
flat out int mat;
uniform int animal;
void main() {
    mat=int(color.w+.5); base=color.rgb; uv=data; local=pos;
    p=pos; N=norm;
    if(animal>0) {
        int j=animal*2;
        vec4 anchor=user[j],dir=user[j+1];
        vec3 f=dir.xyz,u=normalize(cross(cross(f,vec3(0,1,0)),f)),r=cross(f,u);
        if(animal<=2) {
            float w=TIME*1.4+float(j);
            float bend=smoothstep(.074,.415,p.y);
            // Rotate the last whorl around the stem. Above the blade it
            // opens back into a planar curl to interlock with its partner.
            if(mat==10 && uv.x>27.) {
                float a=-.85*(1.-user[10].x)*smoothstep(34.,41.,uv.x);
                mat2 twist=mat2(cos(a),sin(a),-sin(a),cos(a));
                p.yz=twist*p.yz; N.yz=twist*N.yz;
                if(animal==1) {p.z=-p.z; N.z=-N.z;}
            }
            p.x+=bend*.044*sin(w)+(1.-bend)*.175*user[10].x;
            p.z+=bend*.043*cos(.7*w);
            // Breathing in the pouch, a nod and a searching turn of the
            // whole head, including the crown, eyes and cheek fins.
            float breath=sin(w*3.54+.47*cos(w));
            float chest=smoothstep(.17,.38,pos.y)*(1.-smoothstep(.44,.62,pos.y));
            p.xz+=chest*breath*vec2(.041*(pos.x+.128),.05*pos.z);
            float head=smoothstep(.50,.65,pos.y);
            float a=head*(.118*sin(.76*w)+.043*sin(w*1.64)+.018*breath);
            float b=head*(.25*sin(.53*w)+.082*cos(1.47*w));
            mat2 pitch=mat2(cos(a),sin(a),-sin(a),cos(a));
            mat2 yaw=mat2(cos(b),sin(b),-sin(b),cos(b));
            vec3 neck=vec3(-.194+.044*sin(w),.611,.043*cos(.7*w));
            p-=neck;
            p.xy=pitch*p.xy; p.xz=yaw*p.xz; p+=neck;
            N.xy=pitch*N.xy; N.xz=yaw*N.xz;
            if(mat==11) {
                float beat=49.*TIME+uv.x*10.+float(j);
                p.z+=.035*uv.y*sin(beat);
                p.x+=.015*uv.y*cos(beat);
                N.x+=.59*cos(beat);
            }
            if(mat==10) {
                base=mix(base,vec3(1.,.75,.072),dir.w);
                if(animal==2) base=mix(base,vec3(1.,.142,.029),1.-dir.w);
            }
        } else if(animal==4) {
            u=user[11].xyz; r=cross(f,u);
        } else if(animal==3) {
            if(mat==15) {
                // A stroke of the front flippers, as filmed (van der Geest and
                // others, 2022): up and forward, then down and back with the
                // leading edge dipped, and a long glide with the flippers trailing.
                float side=sign(p.z), t=uv.x;
                float c=fract(TIME*1.571/6.2831853-.05*t);
                float rise=smoothstep(0.,.28,c), fall=smoothstep(.28,.54,c), rest=smoothstep(.54,.78,c);
                float work=1.-.72*smoothstep(0.,.25,dir.w);
                float a=work*mix(mix(mix(-.10,.78,rise),-.68,fall),-.10,rest)-.10;
                float b=work*mix(mix(mix(-.32,.30,rise),-.46,fall),-.32,rest);
                float turn=work*2.*(rise*(1.-rise)-1.25*fall*(1.-fall))*smoothstep(0.,.3,t);
                vec2 o=p.xy-vec2(.239+.12*t-.51*t*t,-.029);
                p.xy+=vec2(o.x*cos(turn)-o.y*sin(turn),o.x*sin(turn)+o.y*cos(turn))-o;
                N.xy=vec2(N.x*cos(turn)-N.y*sin(turn),N.x*sin(turn)+N.y*cos(turn));
                float k=abs(p.z)-.135;
                vec3 r=vec3(p.x-.239,p.y+.029,k);
                r=vec3(r.x*cos(b)+r.z*sin(b),r.y,r.z*cos(b)-r.x*sin(b));
                r=vec3(r.x,r.y*cos(a)+r.z*sin(a),r.z*cos(a)-r.y*sin(a));
                p=vec3(.239+r.x,r.y-.029,side*(.135+r.z));
                N.z*=side;
                N=vec3(N.x*cos(b)+N.z*sin(b),N.y,N.z*cos(b)-N.x*sin(b));
                N=vec3(N.x,N.y*cos(a)+N.z*sin(a),(N.z*cos(a)-N.y*sin(a))*side);
            } else if(p.x<-.3 && abs(p.z)>.1) {
                // The hind flippers only steer.
                float a=.16*sin(.61*TIME+sign(p.z));
                p.y+=(-.3-p.x)*sin(a);
            }
            if(mat==16 || mat==12 || mat==17) {
                float a=-dir.w*smoothstep(.25,.43,p.x);
                p.xy=mat2(cos(a),sin(a),-sin(a),cos(a))*(p.xy-vec2(.25,0))+vec2(.25,0);
            }
        }
        p=anchor.xyz+mat3(f,u,r)*p*anchor.w;
        N=mat3(f,u,r)*N;
    }
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";
constexpr auto shapesFS=R"glsl(
#ifdef SHADOW_PASS
void main() {}
#else
in vec3 p,N,base,local;
in vec4 uv;
flat in int mat;
out vec4 pixel;
void main() {
    vec3 n=normalize(N),v=normalize(camPos.xyz-p),a=base;
    if(dot(n,v)<0.) n=-n;
    float shine=.032,back=0.;
    if(mat==0) {
        vec4 g=texture(detailTex,p.xz*.76);
        float wave=sin(32.*p.z+8.*p.x+g.r*2.+sin(4.*p.x+2.*p.z));
        a=vec3(.81,.642,.348)*(.49+.26*g.g+.53*g.a+.135*wave);
        n=normalize(n+vec3(g.g*.064,0.,.11*wave));
    } else if(mat<10) {
        vec4 g=texture(detailTex,(p.xz+p.yy*.85)*2.);
        a*=.41+.4*g.a+.57*g.r;
        if(mat==3) a*=.58+.53*smoothstep(.3,.54,uv.y);
        if(mat==8) a*=.78+.22*cos(uv.x*77.);
    } else if(mat==10) {
        vec4 g=texture(noiseTex,local*6.8);
        float spot=smoothstep(.69,.83,g.r+.12*g.g);
        float pores=texture(noiseTex,local*18.).g;
        a*=.55+.5*g.g+.26*pores+.13*cos(uv.x*6.283);
        a+=vec3(1.,.84,.51)*smoothstep(.78,.87,pores);
        a=mix(a,vec3(1.,.87,.52),.42*spot+.22*uv.z);
        a*=1.+.46*max(0.,-local.x-.08);
        shine=.11;
    } else if(mat==11) {
        a*=.78+.42*cos(uv.x*88.);
        back=.66;
    } else if(mat==12) {
        shine=.59;
    } else if(mat==14) {
        // Central and costal scutes outlined in amber, edged with marginal plates.
        vec2 q=local.xz*vec2(6.,5.7);
        float row=floor(q.y+.5);
        vec2 d=vec2(fract(q.x+.5+abs(row)*.5)-.5,fract(q.y+.5)-.5);
        float edge=max(abs(d.x),abs(d.y)+.3*abs(d.x)-.073);
        vec4 g=texture(noiseTex,local*2.2);
        a=mix(vec3(.061,.102,.028),vec3(.52,.34,.055),g.r*.87+.19*sin(length(d)*48.+g.g*7.));
        a=mix(a,vec3(.76,.63,.27),smoothstep(.458,.512,edge));
        a=mix(a,vec3(.91,.77,.46),smoothstep(.024,-.02,local.y));
        shine=.105;
    } else if(mat==15 || mat==16) {
        vec3 g=cells((local.xy+local.z*vec2(.44,.9))*(mat==15?29.:39.));
        a=mix(vec3(.14,.21,.077)*(.45+g.y),vec3(.78,.72,.38),smoothstep(.15,.032,g.z-g.x));
        a=mix(a,vec3(.95,.84,.57),smoothstep(-.025,-.068,local.y));
    }
    float d=dot(n,sunDir.xyz);
    vec3 sun=sunLight(p)*shadowAt(p,.00068+.001*(1.-abs(d)));
    vec3 c=a*(ambientLight(n,p)*(mat>=10?1.31+.52*NIGHT:1.)+sun*(max(d,0.)+back*max(0.,-d)));
    c+=shine*sun*pow(max(dot(n,normalize(sunDir.xyz+v)),0.),mat==12?61.:24.);
    if(mat==12) c+=nightTint()*vec3(1.5)*smoothstep(.967,.994,dot(n,normalize(v+vec3(.29,.47,0))));
    pixel=vec4(fog(c,p),1.);
}
#endif
)glsl";
constexpr auto sandFS=R"glsl(
in vec2 uv;
out vec4 pixel;
void main() {
    pixel=vec4(texture(noiseTex,vec3(uv,.4)).rg,0.,hash12(gl_FragCoord.xy));
}
)glsl";

struct Models:Garden {
    using Garden::Garden;
    Batch bottom{},pony{},turtle{},horns{};
    int last=0;
    Batch finish() {
        int end=int(indices.size());
        Batch batch{last,end-last};
        last=end;
        return batch;
    }
    void pebbleBeach(float half) {
        // Ribbed scallop valves and ochre sea stars with a dorsal row of knobs.
        for(int k=0;k<70;++k) {
            float x=rnd(-half,half),z=rnd(-.81f,3.1f);
            V p={x,bed(x,z)+.012f,z},axis=ring(rnd(0,tau)),side=cross(axis,{0,1,0});
            float r=rnd(.03f,.102f);
            V c=mix({.61f,.23f,.097f},{1.f,.91f,.68f},rnd());
            for(int i=0;i<=5;++i) for(int j=0;j<=16;++j) {
                cell(i,j,5,16);
                float t=i/5.f,a=(j-8)*.143f;
                V d=axis*cosf(a)+side*sinf(a);
                V q=p+d*(r*t*(.91f+.08f*cosf(a*3)))+V{0,r*sinf(pi*t)*(.27f+.036f*(j%2)),0};
                add(q,unit(d*(-cosf(pi*t))+V{0,1,0}),c,8,j/16.f,t);
            }
            world.ball(p,r);
        }
        for(V p:{V{-.81f,0,-.34f},V{1.19f,0,.28f},V{.2f,0,1.72f},V{-2.05f,0,1.53f}}) {
            p.y=bed(p.x,p.z)+.023f;
            float a=rnd(0,tau),r=rnd(.142f,.231f);
            V c={.98f,.139f,.026f};
            for(int i=0;i<5;++i) {
                V d=ring(a+i*tau/5),tip=p+d*r;
                tip.y=bed(tip.x,tip.z)+.018f;
                V mid=mix(p,tip,.5f)+V{0,.036f,0}+ring(a+i)*.022f;
                tube(p,mid,tip,[=](float t){return r*(.253f-.212f*t);},7,8,c,7);
                for(int j=0;j<6;++j) {
                    float t=j*.14f;
                    V q=mix(mix(p,mid,t),mix(mid,tip,t),t)+V{0,r*(.245f-.21f*t),0};
                    boulder(q,{.008f,.008f,.008f},{1,.65f,.31f},7,rnd,3);
                }
            }
            world.ellipsoid(p,{r,.088f,r});
        }
        for(V p:{V{1.58f,0,-.21f},V{-1.55f,0,.63f},V{.28f,0,2.47f},V{-2.74f,0,1.11f},V{3.35f,0,.67f}}) {
            p.y=bed(p.x,p.z);
            boulder(p,{.32f,.14f,.22f},{.19f,.17f,.104f},ReefRock,rnd,8,1,6);
            sponge(p+V{0,.075f,0},.43f);
            world.capsule(p,p+V{0,.4f,0},.42f,.25f);
        }
        terrain(bed,-23,23,-3.5f,22,190,71);
        bottom=finish();
    }
    void eye(V p,float r,float side) {
        V d=unit({.29f,.09f,side});
        boulder(p,{r,r,r},{.097f,.041f,.01f},12,rnd,8,0);
        boulder(p+d*(r*.29f),V{r,r,r*.81f}*.97f,{.99f,.59f,.115f},12,rnd,8,0);
        boulder(p+d*(r*.75f),V{r,r,r*.8f}*.62f,{.004f,.006f,.007f},12,rnd,8,0);
    }
    void seahorse() {
        // Profile follows the spine, from the trumpet through the nape
        // and the brood pouch to the start of the diminishing spiral.
        struct Joint {float x,y,r,w;};
        std::vector<Joint> spine={
            {.283f,.66f,0,0},{.282f,.66f,.028f,.025f},{.267f,.665f,.032f,.028f},
            {.245f,.673f,.022f,.021f},{.178f,.699f,.024f,.021f},{.139f,.718f,.039f,.038f},
            {.102f,.747f,.068f,.057f},{.068f,.761f,.083f,.067f},{.029f,.764f,.091f,.066f},
            {-.014f,.752f,.099f,.062f},{-.043f,.724f,.086f,.057f},{-.06f,.687f,.073f,.051f},
            {-.065f,.64f,.068f,.05f},{-.06f,.598f,.079f,.056f},{-.039f,.554f,.091f,.066f},
            {-.014f,.51f,.105f,.076f},{.011f,.46f,.116f,.08f},{.03f,.414f,.119f,.081f},
            {.042f,.368f,.113f,.077f},{.044f,.322f,.102f,.071f},{.041f,.28f,.084f,.061f},
            {.034f,.239f,.064f,.05f},{.025f,.202f,.052f,.043f},{.02f,.166f,.043f,.039f},
            {.022f,.129f,.037f,.034f},{.033f,.092f,.033f,.031f},{.043f,.061f,.032f,.03f}};
        for(int i=0;i<=33;++i) {
            float t=i/33.f,a=pi+8.65f*t,r=.122f-.098f*t;
            spine.push_back({.169f+r*cosf(a),.03f+r*sinf(a),.031f-.026f*t,.03f-.025f*t});
        }
        auto at=[](Joint q){return V{q.x-.169f,q.y-.03f,0};};
        V gold={1.f,.386f,.022f},ivory={1,.84f,.44f};
        int rows=int(spine.size())-1;
        auto tangent=[&](int i) {return unit(at(spine[std::min(rows,i+1)])-at(spine[std::max(0,i-1)]));};
        for(int i=0;i<=rows*3;++i) {
            int k=std::min(i/3,rows-1);
            float f=i/3.f-k;
            Joint a=spine[k],b=spine[k+1];
            V o=mix(at(a),at(b),f),t=unit(mix(tangent(k),tangent(k+1),f)),u={-t.y,t.x,0};
            float r=lerpf(a.r,b.r,f),w=lerpf(a.w,b.w,f);
            if(k>=27) o.z=.047f*sinf((k+f-27)*8.65f/33)*ease((41-k-f)*.2f);
            for(int j=0;j<=24;++j) {
                cell(i,j,rows*3,24);
                float ang=tau*j/24,ca=cosf(ang),sa=sinf(ang);
                float ridge=k>9 && j%3==0?1:0;
                float rim=k>9 && i%3==1?1:0;
                V n=u*ca+V{0,0,sa};
                V p=o+(u*(r*ca)+V{0,0,w*sa})*(1+ridge*.098f+rim*.068f);
                V col=mix(gold,ivory,.54f*sat(ca)+.12f*ridge);
                if(k==0) col=col*.24f;
                add(p,n+t*((i%3-1)*.24f*step01(8,11,k)),col,10,k+f,ang,ridge+rim);
            }
        }
        // Spiny keel, cheek points and a five-pronged crown.
        auto spike=[&](V root,V d,float r) {
            tube(root,root+d*.68f+V{-.005f,0,0},root+d,[&](float f){return r*(1-f*.94f);},4,7,gold,10);
            boulder(root+d,V{1,1,1}*(.19f*r),ivory,9,rnd,3,.2f);
        };
        for(int k=10;k<28;++k) {
            auto a=spine[k]; V t=tangent(k),d={t.y,-t.x,0};
            spike(at(a)+d*(a.r*.88f),d*(.45f*a.r)+V{0,.009f,0},a.r*.19f);
        }
        V crown={-.192f,.783f,0};
        tube(crown,crown+V{-.009f,.05f,0},crown+V{-.031f,.089f,0},
            [](float t){return .045f-.023f*sinf(t*pi);},8,12,gold,10);
        for(int j=0;j<6;++j) {
            V d=ring(tau*j/6);
            spike(crown+d*.023f+V{-.023f,.061f,0},d*.031f+V{-.012f,.046f+.011f*(j%2),0},.016f);
        }
        for(float s:{-1.f,1.f}) {
            eye({-.084f,.724f,s*.057f},.029f,s);
            spike({-.107f,.755f,s*.045f},{-.013f,.053f,s*.023f},.018f);
            spike({-.102f,.665f,s*.036f},{-.018f,-.028f,s*.033f},.014f);
        }
        for(int j=-1;j<=1;++j) for(int i=0;i<=26;++i) for(int l=0;l<=4;++l) {
            cell(i,l,26,4);
            float t=i/26.f,v=l/4.f,k=v*sqrtf(sinf(pi*t)*.97f+.03f);
            V p=j?V{-.227f-.061f*k,.67f-.065f*t-.022f*k,j*(.046f+.034f*k)}:
                  V{-.267f-.084f*k,.511f-.187f*t-.034f*k,.009f*k*cosf(8*t)};
            add(p,{0,0,1},mix(ivory,gold,.7f*v),11,t,k);
        }
        pony=finish();
    }
    void greenTurtle() {
        for(int i=0;i<=24;++i) for(int j=0;j<=48;++j) {
            cell(i,j,24,48);
            float a=tau*j/48,b=(i-12)*pi/24;
            V d={cosf(b)*cosf(a),sinf(b),cosf(b)*sinf(a)};
            float h=d.y>0?.212f:.105f;
            V p={.455f*d.x,h*d.y,.36f*d.z*(1+.25f*d.x)};
            add(p,{d.x/.455f,d.y/h,d.z/.36f},{},14);
        }
        boulder({.335f,0,0},{.194f,.086f,.096f},{},16,rnd,12,.14f);
        boulder({.523f,.014f,0},{.138f,.103f,.103f},{},16,rnd,13,.15f);
        boulder({.603f,-.04f,0},{.07f,.058f,.079f},{.82f,.68f,.36f},17,rnd,9,.11f);
        for(float s:{-1.f,1.f}) {
            eye({.591f,.032f,.077f*s},.022f,s);
            V start={.66f,-.049f,0},tip={.59f,-.047f,.083f*s};
            tube(start,{.66f,-.064f,.083f*s},tip,[](float){return .005f;},8,5,{.065f,.042f,.012f},17);
            boulder({-.4f,-.034f,s*.178f},{.172f,.035f,.084f},{},16,rnd,9,.14f);
            for(int i=0;i<=25;++i) for(int j=0;j<=12;++j) {
                cell(i,j,25,12);
                float t=i/25.f,a=tau*j/12;
                float width=.11f*sqrtf(1-t)*(.75f+.45f*sinf(pi*t));
                V p={.239f+.12f*t-.51f*t*t+width*cosf(a),-.029f+.039f*sinf(a)*(1-t),
                     s*(.135f+.61f*t-.079f*t*t)};
                add(p,{cosf(a),2*sinf(a),s*(1.53f*t-.23f)*cosf(a)},{},15,t);
            }
        }
        turtle=finish();
        for(float s:{-1.f,1.f}) for(int i=0;i<2;++i) {
            V a=i?V{-.192f,-.098f,s*.067f}:V{.202f,.101f,s*.085f};
            V b=a+(i?V{-.124f,-.044f,s*.063f}:V{.159f,.059f,s*.096f});
            tube(a,mix(a,b,.57f)+V{0,i?-.006f:.009f,0},b,[i](float t){
                return (i?.016f:.019f)*(1-.94f*t);
            },8,9,{1,.77f,.156f},9);
        }
        horns=finish();
    }
};

constexpr auto paint=R"glsl(
void paintBody(inout Skin k,vec3 p,vec4 d,float seed) {
    float s=d.x,v=d.y;
    vec3 ink=vec3(.014,.025,.035),lemon=vec3(1.,.64,.007);
    if(species==0) {
        float w=v+.13*sin(s*15.);
        vec3 emerald=mix(vec3(.031,.74,.31),vec3(.018,.21,.91),smoothstep(.38,.69,seed));
        k.albedo=mix(vec3(.76,.96,.53),emerald,smoothstep(-.83,-.18,w));
        k.albedo=mix(k.albedo,vec3(.005,.16,.134),smoothstep(.37,.88,v)*.71);
        float line=abs(fract(w*2.6+.37*sin(s*25.))-.5);
        k.albedo=mix(k.albedo,vec3(.97,.14,.033),smoothstep(.154,.062,line)*smoothstep(.36,.15,s));
        k.albedo=mix(k.albedo,vec3(.073,.95,1.),smoothstep(.145,.06,abs(w-.21))*.84);
        k.albedo+=lemon*.48*smoothstep(.34,.14,abs(fract(13.*s+.37*v)-.5))*smoothstep(.01,.2,v);
        k.albedo=mix(k.albedo,ink,smoothstep(.046,.027,length(vec2(s-.29,p.y-.077))));
        k.irid=.58;k.silver=.21;k.scale=.019;
    } else if(species==1) {
        k.albedo=mix(vec3(.97,.91,.67),lemon,smoothstep(-.75,.04,v));
        vec2 f=vec2(s,p.y)*13.;
        f.x+=.5*mod(floor(f.y),2.);
        float spot=length(fract(f)-.5);
        k.albedo=mix(k.albedo,ink,smoothstep(.21,.128,spot)*smoothstep(1.,.73,abs(v)));
        k.albedo=mix(k.albedo,vec3(.08,.67,.98),smoothstep(.112,.047,spot)*seed);
        // The rigid carapace is built from small, hexagonal plates.
        vec2 h=vec2(s+p.z*.18,p.y+p.z*.42)*18.;
        vec2 cell=vec2(1.,1.732);
        vec2 l=mod(h,cell)-cell*.5, r=mod(h+cell*.5,cell)-cell*.5;
        vec2 edge=abs(dot(l,l)<dot(r,r)?l:r);
        float wall=max(edge.x,dot(edge,vec2(.5,.866)));
        k.albedo*=1.05-.16*smoothstep(.43,.5,wall);
        k.silver=.044;k.irid=.14;
    } else if(species==2) {
        k.albedo=mix(vec3(.91,.84,.39),vec3(.32,.48,.046),smoothstep(-.91,.22,v));
        k.albedo*=.66+.37*smoothstep(.03,.18,abs(fract(s*39.)-.5));
        k.albedo=mix(k.albedo,ink,smoothstep(.26,.11,abs(v-.11)));
        k.albedo+=vec3(.6,.44,.19)*smoothstep(.18,.06,abs(v+.27));
        k.silver=.09;
    } else {
        float band=abs(fract((v-.12*sin(5.*s))*2.4+.48)-.5);
        k.albedo=mix(vec3(.86,.91,.97),vec3(.12,.32,.48),smoothstep(.28,.94,v));
        k.albedo=mix(k.albedo,lemon,max(smoothstep(.24,.09,band),smoothstep(.55,.76,s)));
        k.silver=.49;k.irid=.26;k.scale=.026;
    }
    k.albedo*=1.19+.37*NIGHT-.46*gill(d,species==2?.24:.203,.009)-.64*mouthLine(p,d,.095,species==1?-.069:-.017,species==1?-.075:-.032,.005);
}
void paintFin(inout Skin k,int fin,vec3 p,vec4 d,float seed) {
    float ray=.5+.5*cos(88.*d.x);
    k.albedo=species==0?mix(vec3(.01,.39,.84),vec3(.99,.24,.071),smoothstep(.61,.89,d.y)):
             species==2?vec3(.54,.69,.15):vec3(1.,.59,.036);
    if(species==1) {
        k.albedo=mix(vec3(1.,.75,.126),vec3(.12,.22,.15),smoothstep(.66,.91,d.y));
        if(fin==5) k.albedo=mix(vec3(1.,.86,.46),vec3(.55,.31,.03),smoothstep(.14,.98,d.y));
    }
    k.albedo*=.63+.52*ray;
    k.alpha=(fin==5?.53:.82)+.16*ray;k.trans=.53;
}
void eyePaint(inout Skin k,float r) {}
)glsl";
SCAN(rainbow_wrasse,"rainbow-wrasse")
SCAN(pipefish,"pipefish")
SCAN(grunt,"grunt")

inline std::vector<Spec> species() {
    std::vector<Spec> out(4);
    Spec& wrasse=out[0];
    wrasse.body={{0,.014f,-.039f,.016f},{.103f,.074f,-.067f,.052f},{.28f,.121f,-.102f,.074f},
                 {.48f,.11f,-.087f,.067f},{.735f,.046f,-.03f,.023f},{.8f,.048f,-.043f,.016f}};
    wrasse.dorsal={.203f,.728f,.027f,.066f,.045f,.64f,.43f,1.13f};
    wrasse.anal={.45f,.706f,.021f,.045f,.028f,.63f,.35f,.87f};
    wrasse.pectoral={.191f,-.022f,.139f,.035f,.47f,.39f};
    wrasse.pelvic={.24f,.013f,.089f,.026f,.27f,.45f};
    wrasse.caudal={.226f,.20f,.052f,1,0};wrasse.eyeS=.11f;wrasse.eyeY=.028f;
    wrasse.iris={1,.64f,.043f};wrasse.rings=31;wrasse.sides=16;
    wrasse.scan=scan_rainbow_wrasse; wrasse.look.live(1.6f,1.6f);
    Spec& cow=out[1];
    cow.body={{0,-.042f,-.089f,.035f},{.058f,.036f,-.12f,.067f},{.14f,.139f,-.149f,.114f},
              {.24f,.164f,-.149f,.132f},{.44f,.135f,-.138f,.122f},{.576f,.079f,-.118f,.091f},
              {.649f,.022f,-.039f,.032f},{.748f,.018f,-.035f,.02f}};
    cow.round=2.95f;cow.bodyEnd=.748f;cow.eyeS=.136f;cow.eyeY=.042f;cow.eyeR=.045f;
    cow.iris={.27f,.81f,.91f};cow.pivot=.36f;
    cow.dorsal={.51f,.626f,.024f,.116f,.069f,.34f,.78f,.8f};
    cow.anal={.566f,.648f,.024f,.104f,.052f,.42f,.6f,1.13f};
    cow.pectoral={.228f,-.006f,.137f,.06f,.43f,.51f};
    cow.caudal={.245f,.208f,-.20f,.58f,0};cow.amplitude=.46f;cow.stiffness=7.6f;
    Spec& pipe=out[2];
    pipe.body={{0,.013f,-.007f,.009f},{.124f,.014f,-.009f,.01f},{.17f,.033f,-.021f,.028f},
               {.27f,.026f,-.033f,.027f},{.49f,.024f,-.034f,.023f},{.73f,.014f,-.017f,.016f},
               {.952f,.005f,-.004f,.005f}};
    pipe.bodyEnd=.952f; pipe.nose=.009f; pipe.round=2.8f;
    pipe.dorsal={.35f,.56f,.012f,.042f,.019f,.49f,.48f,.86f};
    pipe.pectoral={.225f,0,.049f,.01f,.62f,.22f};
    pipe.caudal={.047f,.048f,-.24f,1,0};
    pipe.eyeS=.156f;pipe.eyeY=.014f;pipe.eyeR=.012f;pipe.sides=12;pipe.rings=33;
    pipe.amplitude=.54f;pipe.waves=1.24f;pipe.scan=scan_pipefish;pipe.look=ScanLook::matt();pipe.look.live(1.3f,1.3f);
    Spec& grunt=out[3];
    grunt.body={{0,.006f,-.041f,.018f},{.136f,.092f,-.089f,.048f},{.36f,.136f,-.097f,.071f},
                {.53f,.106f,-.076f,.048f},{.716f,.041f,-.036f,.02f},{.8f,.055f,-.047f,.012f}};
    grunt.eyeS=.114f;grunt.eyeY=.029f;grunt.eyeR=.033f;
    grunt.dorsal={.242f,.69f,.053f,.077f,.021f,.28f,.42f,.97f};
    grunt.anal={.516f,.726f,.046f,.059f,.035f,.34f,.61f,.94f};
    grunt.caudal={.31f,.20f,.47f,1.35f,0};grunt.pectoral={.203f,-.016f,.124f,.029f,.44f,.26f};
    grunt.detail=0;grunt.sides=10;grunt.rings=18;
    grunt.scan=scan_grunt;grunt.look={1.1f,.4f,.3f,.12f,.45f};grunt.look.live(1.4f,1.4f);
    return out;
}

constexpr float surface=2.48f;
struct Motion {
    World world;
    Camera cam;
    float half=0,distance=0,centre=0,postZ=0;
    std::vector<Swimmer> fish;
    struct Track {V home,last,drift; float idle=0,escape=0;};
    std::vector<Track> paths;
    int school=0;
    static constexpr float step=1.f/50;
    double now=0;
    struct Event {
        double start; unsigned seed;
        float age(double t,float duration) {
            while(t>start+duration) start+=duration+38+noise(seed++)*65;
            return float(t-start);
        }
    } dance{14,231},visit{47,793};
    struct Pose {V p,f; float scale,bend;};
    Pose horses[2]{},turtle{};
    float joined=0,visiting=0;
    void layout(float aspect) {
        cam.aspect=aspect;cam.fovy=fitFov(47,aspect);cam.far=32;
        distance=std::max(3.42f,1.27f/tanf(.5f*cam.fovy))+.25f*ease((1-aspect)*2.5f);
        half=cam.halfWidth(distance);
        centre=std::min(.58f,.41f*(half-1.06f));
        postZ=-1.15f;
        V lo={-half-1,-.32f,-2.1f},hi={half+1,2.8f,5.1f};
        world.init(lo,hi,.077f,.58f);
        world.floor(bed);
        world.shape(lo,hi,[&](V p){
            return std::min({surface-.067f-p.y,p.z+1.31f,4.59f-p.z,half+.18f-fabsf(p.x),
                .79f*(cam.halfWidth(distance+p.z)+.23f-fabsf(p.x))});
        });
    }
    void view(double t) {
        V from={float(.151*sin(.096*t)),float(1.08+.044*sin(.063*t)),float(-distance+.099*sin(.08*t))};
        // Let the turtle fit into a tall display at the grazing stop.
        float pan=ease((1.24f-cam.aspect)*1.5f)*visiting;
        from.z-=pan*1.04f;
        cam.look(from,{.16f*from.x-.36f*pan,float(1.124+.035*sin(.103*t)),.03f});
    }
    void pose(double time) {
        float t=loopTime(time);
        float a=dance.age(time,27),lift=ease(a/3)*ease((27-a)/3);
        float link=ease((a-2.6f)/2.4f)*ease((24.4f-a)/2.4f);
        joined=link;
        float rise=ease((a-4)/6)*ease((23-a)/6),yaw=rise*.35f*sinf(a*1.1f);
        for(int i=0;i<2;++i) {
            float s=i?1.f:-1.f,x=centre+.215f*s;
            float wave=t*1.3f+x*1.96f+postZ*1.28f;
            float h=.584f+lift*.274f,bend=sat(h/.73f);
            V rest={x+.088f*bend*bend*sinf(wave),bed(x,postZ)-.034f+h,postZ+.048f*bend*bend*cosf(wave)};
            V clasp=V{centre-.18f*rise+.13f*rise*sinf(a*.65f),.868f+rise*(.151f+.057f*sinf(a*2)),
                      postZ+.044f*rise}+rotateY({.227f*s,.027f*s,-.018f*s},yaw);
            V dir=rotateY({-s,0,0},yaw+s*(.09f+.135f*sinf(.63f*t+i))*(1-link));
            horses[i]={mix(rest,clasp,link),dir,i?.983f:.92f,rise};
        }
        float b=visit.age(time,40);
        float arrive=ease(b/14),leave=ease((b-24)/16),feed=ease((b-12)/3)*ease((26-b)/3);
        visiting=arrive*(1-leave);
        float bite=.5f+.5f*sinf(t*2.6f+.4f*sinf(t));
        V p=mix({-6.3f,1.76f,18.8f},{-1.23f,.92f,.65f},arrive);
        p=mix(p,{8.6f,1.86f,17.4f},leave);
        p.y+=.39f*sinf(pi*arrive)+.41f*sinf(pi*leave);
        p.y+=.053f*sinf(t*1.42f)-feed*(.127f+.065f*bite);
        float angle=lerpf(-1.29f,-.17f,ease((b-10)/5))+1.19f*ease((b-23)/5);
        turtle={p,unit(ring(angle)+V{0,-.14f*arrive+.35f*ease((b-23)/6),0}),1.28f,feed*(.28f+.31f*bite)};
    }
    void populate() {
        Random r(162436);
        pose(0);
        school=std::max(8,5+int(half*2.38f));
        int count=school+std::min(42,14+int(half*3));
        for(int i=0;i<count;++i) {
            Swimmer s;
            int k=s.species=i==0?1:i<school-3?0:i<school?2:3;
            s.seed=r();s.phase=r(0,tau);
            s.size=(k==0?.556f:k==1?.65f:k==2?.514f:.235f)*r(.88f,1.12f);
            s.girth=k==1?.25f:.17f;s.gait.coast=k==1?0:.62f;s.maxTurn=k==3?3.1f:k==1?1.32f:2.24f;
            s.gait.supple=k==1?.05f:k==2?.48f:.67f;s.gait.row=k==1?1.18f:1;s.gait.fly=k==0?2.4f:0;
            s.gait.lean=k==1?.066f:.24f;s.accel=.97f;s.maxPitch=k==1?.19f:k==2?.33f:.39f;
            s.cruise=k==0?.28f:k==1?.113f:k==2?.154f:.336f;
            V home={r(-half*.8f,half*.8f),r(1.08f,1.78f),r(-.41f,1.27f)};
            if(k==1) home={-std::min(2.76f,.454f*half),1.27f,-.46f};
            if(k==0) home.x=(2*(i-1.f)/(school-5)-1)*half*.79f;
            if(k==2) home.y=.73f;
            if(k==3) home={-.24f*half,1.97f,1.87f};

            float best=-1e6f;
            for(int j=0;j<108;++j) {
                V p=home+r.inBox({-.89f,-.43f,-.91f},{.83f,.39f,.81f})*(k==1?.36f:1.f);
                if(j>75) p=r.inBox({-half*.75f,1.39f,-.76f},{half*.75f,1.85f,2.94f});
                float q=std::min(world.at(p),s.size*.74f)-.063f*length(p-home);
                if(world.at(p)<s.size*.64f+.018f) continue;
                for(auto& f:fish) q-=std::max(0.f,.52f*(f.size+s.size)-length(p-f.p));
                if(q>best) {best=q;s.p=p;}
            }
            s.fwd=ring((k==3 || i%2==0?0:pi)+r(-.24f,.24f));
            s.v=s.fwd*s.cruise;
            fish.push_back(s);
            paths.push_back({home,s.p,{}});
        }
    }
    static V middle(const Swimmer& s) {return s.p-s.fwd*(s.size*.126f);}
    // Extent along the separation axis of a capsule enclosing the fins
    // and the arc swept out by the tail.
    static float extent(const Swimmer& s,V n) {
        float r=s.species==1?.27f:.215f;
        return s.size*(r+(.555f-r)*fabsf(dot(n,s.fwd)));
    }
    void advance() {
        now+=step;pose(now);
        const double t=now;
        view(now);
        V eye=cam.pos;
        V focus={half*.56f*sinf(.17f*t),1.875f+.154f*sinf(.25f*t),1.97f+.72f*cosf(.237f*t)};
        for(int i=0;i<int(fish.size());++i) {
            auto& s=fish[i];auto& path=paths[i];int k=s.species;
            if(now>s.goalTime) {
                Random r(unsigned(33441*s.seed+now*1731));
                s.goalTime=now+r(3,9);
                V target=path.home+r.inBox({-1.63f,-.47f,-.61f},{1.61f,.45f,1.22f})*(k==1?.48f:1.f);
                s.goal={std::clamp(target.x,-half*.86f,half*.86f),target.y,target.z};
            }
            const double phase=5*s.seed+t;
            V dest=k==3?focus+V{1.12f*cosf(i*1.6f),.32f*sinf(i*3.7f),.71f*sinf(i*2.4f)}:s.goal;
            V wish=unit(dest-s.p+ring(float(fmod(phase*.76,tau)))*.23f)*s.cruise;
            if(k==1) {
                float hover=step01(.02f,.59f,sinf(phase*.61f));
                wish=mix(wish,s.fwd*.019f+V{0,.011f*sinf(phase*1.53f),.006f*cosf(phase)},hover);
                wish=wish+(path.home+V{0,.36f*visiting,0}-s.p)*.15f;
            }
            if(k==2) wish.y-=.043f;
            V slip{};
            V a=middle(s)+s.v*.41f-eye;
            for(auto& other:fish) if(&s!=&other) {
                V delta=s.p-other.p;
                // Leave a little space in silhouette as well as in depth.
                // The smaller fish yield first and pass above or below.
                if(k!=1 && (k==3 || other.species!=3)) {
                    V b=middle(other)+other.v*.41f-eye;
                    float ratio=a.z/b.z;
                    V side=a-b*ratio;
                    float span=s.size+other.size*ratio;
                    side.y*=1.98f;
                    float room=other.species==1?.88f:.66f;
                    float e=length(side)/(room*span);
                    if(e<1) {
                        float gain=ease((1-e)*1.73f)*(other.species==1?.53f:.235f);
                        V give=unit(side)*gain;
                        wish=wish+give;
                        slip=slip+give*.65f;
                    }
                }
                float m=(s.size+other.size)*.65f;
                if(dot(delta,delta)>4*m*m) continue;
                if(k==3 && other.species==3) wish=wish+(other.v-s.v)*.16f;
                V gap=middle(s)-middle(other);
                V normal=unit(gap);
                float room=extent(s,normal)+extent(other,normal);
                float near=ease((room*1.37f-length(gap))/(.42f*room));
                slip=slip+normal*(.47f*near);
                wish=wish+giveWay(s,other,.6f)+unit(delta)*(.73f*ease(1-length(delta)/m));
            }
            V d=s.p-turtle.p;
            float dist=length(d);
            if(dist<1.7f) {
                if(k==3 && dist<1.39f) s.startle(.32f);
                wish=wish+unit(d)*(1.22f*ease((1.7f-dist)/.91f));
            }
            for(auto& h:horses) {
                V away=s.p-h.p;away.y-=std::clamp(away.y,0.f,.88f);
                wish=wish+unit(away)*ease((.62f+.33f*s.size-length(away))/.45f);
            }
            if(k!=1) {
                // The little school parts as the pair rise.
                V b=mix(horses[0].p,horses[1].p,.5f)-eye;
                float ratio=a.z/b.z;
                V q=a-b*ratio;
                q.y-=std::clamp(q.y,0.f,.875f*ratio);
                q.y*=1.85f;
                float width=.62f*ratio+.41f*s.size;
                V clear=unit(q)*(.52f*ease((width-length(q))/(width*.52f)));
                wish=wish+clear;
                slip=slip+clear*.41f;
            }
            V old=s.p;
            float room=s.size*.64f+.015f;
            wish=world.guide(s,wish,step);
            V n;float space=world.at(s.p,&n)-room;
            if(space<.13f) wish=wish+n*(.39f*ease((.13f-space)/.17f));
            // Back out of a dead end if blade clearance and the shoal
            // leave too little room to turn towards the current goal.
            path.idle+=step;
            if(length(s.p-path.last)>.228f*s.size) {path.last=s.p;path.idle=0;}
            if(path.idle>5 && k!=1) {
                path.escape=2.15f;path.idle=0;s.goalTime=now;
            }
            if(path.escape>0) {
                path.escape-=step;
                wish=unit(V{0,1.59f,1.8f}-s.p+n*.44f)*s.cruise;
                slip=slip*.29f;
            }
            float speed=length(wish),limit=s.cruise*(1.41f+s.fear);
            if(speed>limit) wish=wish*(limit/speed);
            V heading=s.fwd;
            s.steer(wish,step);s.move(step);s.animate(step);
            s.p=s.p+slip*(step/std::max(1.f,length(slip)/.168f));
            if(k==1) {
                // A boxfish can scull backwards or crab sideways without
                // swinging its rigid trunk around to point along its course.
                float h=sinf(.34f*t)+.5f*sinf(.57f*t+1.3f);
                V aim=unit({.87f*h+.35f,.095f*sinf(phase*.96f),-.41f-.25f*cosf(.62f*t)});
                s.fwd=unit(mix(heading,aim,step*2.4f));
                s.up=unit(V{0,1,0}-s.fwd*s.fwd.y);
                s.turn=s.trail=0;
                s.finPhase=fmodf(s.finPhase+step*tau*1.91f,64*tau);
            }
            // Keep the tail sweeps apart even at a sudden change of
            // heading. Avoid forcing a neighbour into a tuft of grass.
            for(auto& other:fish) if(&other!=&s) {
                V d=middle(s)-middle(other);
                float broad=.56f*(s.size+other.size);
                if(dot(d,d)>broad*broad) continue;
                V axis=unit(d);
                float push=extent(s,axis)+extent(other,axis)-length(d);
                if(push>0) s.p=s.p+axis*std::min(push,.16f*step);
            }
            // Reserve a turning circle even while the tail is sweeping out.
            float gap=world.at(s.p,&n)-room;
            if(gap<0) {
                s.p=s.p-n*gap;
                if(world.at(s.p)<room-.003f) s.p=old;
            }
            path.drift=(s.p-old)*(1/step)-s.v;
        }
    }
};

class Scene {
    Motion life;
    Pipeline pipe;
    Water water;
    ShadowMap shadow;
    FrameUniforms frame;
    FishKit kit;
    Grass meadow;
    Shader shapes,shade,blades,dapple;
    GLuint vao=0;
    Batch groups[5]{};
    float night=0,target=0;
    double previous=0;
#ifdef REEF_TEST
    double cpu=0;
    int frames=0;
#endif
    void draw(const Shader& program,int first,int last) {
        program.use(); glBindVertexArray(vao);
        for(int j=first;j<=last;++j) {
            if(j==3 && life.turtle.p.z>17) continue;
            program.set("animal",j);
            groups[j].draw();
        }
    }
public:
    Scene(int w,int h) {
#ifdef REEF_TEST
        auto start=std::chrono::steady_clock::now();
#endif
        pipe.init(w,h);frame.init();commonTextures();shadow.init(1280);
        water.sunAir=unit({-.72f,.63f,-.66f});
        water.init(palette,"#define SHAFT_STEPS 7\n#define CAUSTIC_FADE .084");
        auto env=water.env.c_str();
        glDeleteProgram(water.background.id);
        water.background.build(env,"",fullscreenVS,surfaceFS,"ripples");
        shapes.build(env,"",shapesVS,shapesFS,"meadow");
        shade.build(env,"#define SHADOW_PASS",shapesVS,shapesFS,"meadow shadow");
        blades.build(env,"",bladesVS,bladesFS,"leaves");
        dapple.build(env,"#define SHADOW_PASS",bladesVS,bladesFS,"shadows of leaves");
        Shader tile;
        tile.build(env,"",fullscreenVS,sandFS,"grains");
        bakeTexture(10,512,tile,pipe.quadVAO);
        kit.init(species(),env,paint);
        life.layout(float(w)/h);
        meadow.grow(life.world,life.half,life.centre,life.postZ);
        Models m(life.world,6713);
        m.pebbleBeach(life.half);m.seahorse();m.greenTurtle();
        groups[0]=m.bottom;groups[1]=groups[2]=m.pony;groups[3]=m.turtle;groups[4]=m.horns;
        vao=m.upload();
        life.populate();
        shadow.aim(water.sunWater(),{0,1,1},life.half+1.47f,5.28f,11);
#ifdef REEF_TEST
        int tris=meadow.triangles();
        for(auto b:groups) tris+=b.count/3;
        for(auto& s:life.fish) {
            auto& part=kit.parts[s.species];
            tris+=(part.body.count+part.fins.count)/3;
        }
        fprintf(stderr,"Seagrass Meadow: %d triangles (%d leaves), %.1f ms startup\n",tris,meadow.triangles(),
                std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        int n=0,touch=0,crowd=0;
        routes("Seagrass",life.world,life.cam,life.step,[&]{life.advance();},
               [&](double t){life.view(t);},[&](auto f){
            ++n;
            bool near=false,crossing=false;
            for(auto& s:life.fish) {
                f(s);
                for(auto& other:life.fish) {
                    if(&other==&s) break;
                    V a=s.p-s.fwd*(s.size*.12f)-life.cam.pos;
                    V b=other.p-other.fwd*(other.size*.12f)-life.cam.pos;
                    float ratio=a.z/b.z;
                    V d=a-b*ratio;
                    d.y*=2.2f;
                    if(other.species==1 && length(d)<.46f*(s.size+other.size*ratio)) crossing=true;
                    V axis=unit(a-b);
                    if(length(a-b)<.92f*(life.extent(s,axis)+life.extent(other,axis))) near=true;
                }
            }
            touch+=near;crowd+=crossing;
            if(n%1000==0) fprintf(stderr,"%d near %d cow %d\n",n,touch,crowd);
        });
#endif
    }
    void setNight(bool dark,bool instant=false) {
        target=dark?1.f:0.f;
        if(instant) night=target;
    }
    void setScale(float s) {pipe.setScale(s);}
    void render(double t) {
#ifdef REEF_TEST
        auto begin=std::clock();
#endif
        GPU_FRAME();
        float dt=std::clamp(float(t-previous),0.f,.1f);previous=t;
        night+=std::clamp(target-night,-dt*.56f,dt*.56f);
#ifndef REEF_TEST
        if(t-life.now>.5) life.now=t-.5;
#endif
        while(life.now+life.step<=t) life.advance();
        float ahead=float(t-life.now);
        life.pose(t);life.view(t);
        auto& cam=life.cam;
#ifdef REEF_TEST
        if(auto e=getenv("FISHCAM")) {
            int i=atoi(e);
            if(i<0) {
                auto& h=i==-3?life.turtle:life.horses[i==-2];
                V q=i==-3?h.p:h.p+V{0,.39f,0};
                cam.look(q+V{0,.063f,i==-3?-2.41f:-1.31f},q);
            } else {
                auto& s=life.fish[i%life.fish.size()];
                cam.look(s.p-unit(cross(s.fwd,{0,1,0}))*(s.size*1.44f)+V{0,s.size*.1f,0},s.p);
            }
        }
#endif
        frame.camera(cam,pipe.W,pipe.H,t,night);
        frame.light(water.sunWater(),surface,shadow.mat);
        frame.user(0,water.sunAir,0);
        int j=2;
        for(auto& q:{life.horses[0],life.horses[1],life.turtle}) {
            frame.user(j++,q.p,q.scale);frame.user(j++,q.f,q.bend);
        }
        auto& box=life.fish[0];
        frame.user(10,{life.joined,0,0},0);
        frame.user(8,box.p+(box.v+life.paths[0].drift)*ahead,box.size);frame.user(9,box.fwd,0);frame.user(11,box.up,0);
        water.drift(frame,t,.81f);frame.upload();
        kit.begin(cam,pipe.H);
        for(size_t i=0;i<life.fish.size();++i) {
            auto& f=life.fish[i];
            FishInstance instance=f.instance(ahead);
            V d=life.paths[i].drift*ahead;
            instance.px+=d.x;instance.py+=d.y;instance.pz+=d.z;
            kit.add(f.species,instance);
        }
        kit.upload();
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
        if(shadow.beginStatic()) {
            draw(shade,0,0);
            meadow.draw(dapple,true);
        }
        shadow.beginDynamic();draw(shade,1,4);kit.draw(true);
        GPU_MARK("shadow");
        pipe.beginScene();
        draw(shapes,1,4);kit.draw(false);
        GPU_MARK("animals");
        meadow.draw(blades,false);
        GPU_MARK("leaves");
        draw(shapes,0,0);
        GPU_MARK("sand");
        water.drawBackground(pipe);
        GPU_MARK("surface");
        water.drawParticles(pipe,2310);
        water.drawShafts(pipe,shadow);
        GPU_MARK("shafts");
        Grade g;
        g.exposure=exposure(1.06f,4.65f,night);
        g.bloom=lerpf(.071f,.124f,night);
        g.saturation=lerpf(1.13f,1.02f,night);g.contrast=1.093f;
        pipe.present(g,t);
        GPU_MARK("present");
#ifdef REEF_TEST
        if(++frames>12) cpu+=1000.*(std::clock()-begin)/CLOCKS_PER_SEC;
#endif
    }
#ifdef REEF_TEST
    ~Scene() {
        if(frames>12) fprintf(stderr,"%.3f ms CPU/frame in render()\n",cpu/(frames-12));
    }
#endif
};
} // namespace meadow
using meadow::Scene;
