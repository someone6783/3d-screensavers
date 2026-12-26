#pragma once
// Coral heads: weathered limestone with ledges, hollows and overhangs, and what
// grows on it. The rock is one continuous skin over a distance function, so
// growth can be seated on its surface and fish go round its true shape.
// Every vertex carries how open to the light its place is, which darkens the
// hollows and the insides of the colonies.
#include "coral.hpp"

// Relief tiles, one for each kind of surface.
enum Relief { Pitted=0, Maze=1, Cups=2, Porous=3 };

constexpr auto bommieVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor; // halved, and the material
layout(location=3) in vec4 aParam; // sway doubled, openness, paleness, relief
out vec3 vWorld,vNormal,vColor,vThrough,vScatter;
out vec2 vParam;
flat out int vMat;
flat out float vRelief;
void main() {
    vec3 p=aPos;
    if(aParam.x>0.) {
        vec2 s=vec2(sin(TIME*.55+p.x*.6)+.35*sin(TIME*1.3+p.z*2.1),.6*sin(TIME*.47+p.z*.7));
        p.xz+=s*aParam.x*aParam.x*.25;
    }
    vWorld=p; vNormal=aNormal; vColor=aColor.rgb*2.; vParam=aParam.yz;
    vMat=int(aColor.w*255.+.5); vRelief=floor(aParam.w*255.+.5);
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
    // The water in between changes slowly enough to work out per vertex.
    vec3 d=p-camPos.xyz;
    float l=length(d);
    vThrough=exp(-SIGMA*l);
    vScatter=waterTint(d/l,camPos.y)*(1.-vThrough);
#endif
}
)glsl";

constexpr auto bommieFS=R"glsl(
in vec3 vWorld,vNormal,vColor,vThrough,vScatter;
in vec2 vParam;
flat in int vMat;
flat in float vRelief;
#ifdef SHADOW_PASS
void main() {}
#else
out vec4 pixel;
const mat3 ROT=mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
float sunAt(vec3 p,float bias) {
    vec3 s=(lightMat*vec4(p,1.)).xyz*.5+.5;
    if(any(greaterThan(abs(s-.5),vec3(.5)))) return 1.;
    // The sea scatters sunlight, so shadows have soft edges a hand wide.
    s.z-=bias;
    const float R=1.9/2048.;
    return .25*(texture(shadowTex,s+vec3(-.45*R,-1.1*R,0.))+texture(shadowTex,s+vec3(1.1*R,-.45*R,0.))
               +texture(shadowTex,s+vec3(.45*R,1.1*R,0.))+texture(shadowTex,s+vec3(-1.1*R,.45*R,0.)));
}
#ifdef SAND
void main() {
    vec3 n=normalize(vNormal), p=vWorld;
    float w=texture(noiseTex,ROT*p*.21).r, fine=texture(noiseTex,ROT*p*5.3).b;
    float wave=dot(p.xz,vec2(.5,.87))*7.+w*10., ripple=sin(wave+.5*sin(wave));
    float calm=smoothstep(18.,6.,distance(p,camPos.xyz));
    n=normalize(n+(vec3(.5,0.,.87)*cos(wave)*.17+(vec3(fine,.5,w)-.5)*.12)*calm);
    vec3 c=vec3(.75,.68,.54)*(.80+.25*w)*(.93+.07*ripple)*(.86+.28*fine);
    vec3 col=c*(sunLight(p)*sunAt(p,.0011)*max(dot(n,sunDir.xyz),0.)+ambientLight(n,p)*vParam.x)*(1.-.35*NIGHT);
    pixel=vec4(col*vThrough+vScatter,1.);
}
#else
uniform sampler2DArray tiles;
void main() {
    vec3 n=normalize(vNormal), v=normalize(camPos.xyz-vWorld), L=sunDir.xyz, albedo;
    if(vMat!=1 && dot(n,v)<0.) n=-n;
    // Relief from three sides, weighted by the way the surface faces.
    vec3 w=n*n; w*=w; w/=w.x+w.y+w.z;
    vec3 q=vWorld*(vRelief<.5?1.02:vRelief<1.5?2.3:vRelief<2.5?2.1:1.7);
    vec4 a=texture(tiles,vec3(q.zy,vRelief)), b=texture(tiles,vec3(q.xz,vRelief)), c=texture(tiles,vec3(q.xy,vRelief));
    vec4 g=a*w.x+b*w.y+c*w.z;
    vec3 slope=vec3(0.,a.g-.5,a.r-.5)*w.x+vec3(b.r-.5,0.,b.g-.5)*w.y+vec3(c.rg-.5,0.)*w.z;
    float trans=0., open=vParam.x;
    if(vMat==1) {
        // Bare limestone, turf where light falls on it, and coralline algae
        // on the edges and in the shade. All of them thin out gradually.
        vec4 wide=texture(noiseTex,ROT*vWorld*.41+.17);
        // The same relief again, much larger, for knobs and pockets.
        q=vWorld*.31+.4;
        a=texture(tiles,vec3(q.zy,0.)); b=texture(tiles,vec3(q.xz,0.)); c=texture(tiles,vec3(q.xy,0.));
        vec4 G=a*w.x+b*w.y+c*w.z;
        slope=slope*1.35+(vec3(0.,a.g-.5,a.r-.5)*w.x+vec3(b.r-.5,0.,b.g-.5)*w.y+vec3(c.rg-.5,0.)*w.z)*1.25;
        float high=sat(.5+1.5*(.50*G.b+.50*g.b-.52));
        albedo=mix(vec3(.15,.125,.09),vec3(.62,.55,.43),high)*vColor;
        // Where each of them grows changes over a metre or so, but up close it
        // is a matter of single tufts and scales.
        vec4 tuft=texture(noiseTex,ROT*vWorld*8.7+wide.xyz);
        float turf=smoothstep(.50,.60,.27*wide.r+.13*n.y+.17*G.a+.42*tuft.r+.12*high);
        albedo=mix(albedo,mix(vec3(.12,.12,.035),vec3(.42,.36,.14),tuft.g),.72*turf);
        float pink=smoothstep(.50,.59,.30*wide.g+.16*(1.-G.a)+.42*tuft.b+.14*(1.-n.y));
        albedo=mix(albedo,mix(vec3(.36,.11,.16),vec3(.86,.46,.48),g.a),.55*pink);
        albedo*=.30+1.15*high;
        n=normalize(n-slope);
    } else {
        albedo=mix(vColor,min(vColor*1.45+.16,vec3(1.)),vParam.y);
        if(vMat==4) {trans=.55; albedo*=.75+.5*g.a;}
        else {
            albedo*=.34+1.12*g.b;
            n=normalize(n-slope*1.1);
            trans=vMat==3?.16:0.;
        }
    }
    float ndl=dot(n,L);
    vec3 sun=sunLight(vWorld)*sunAt(vWorld,.0010+.0016*(1.-abs(ndl)));
    // Light thrown back by the sand and the bright water in front keeps the
    // side in view from going grey.
    vec3 fill=vec3(.50,.35,.24)*level()*(.25+.75*max(dot(n,v),0.));
    fill+=vec3(.34,.40,.36)*level()*max(-n.y,0.);
    // At night the eye makes more of what light there is in the shade.
    float dusk=1.+1.9*NIGHT;
    vec3 col=albedo*(sun*(max(ndl,0.)*(.45+.55*open)+trans*max(-ndl,0.))+(ambientLight(n,vWorld)*1.15+fill)*(open*dusk));
    float nh=max(dot(n,normalize(L+v)),0.);
    col+=sun*open*.05*pow(nh,28.);
    pixel=vec4(col*vThrough+vScatter,1.);
}
#endif
#endif
)glsl";

// Four tiling surfaces in the layers of one texture: slope in red and green,
// height in blue, and an uneven tone in alpha.
inline GLuint reliefTiles(unsigned unit) {
    constexpr int n=512, half=n/2;
    std::vector<uint8_t> texels(size_t(n)*n*4*4);
    std::vector<float> h(n*n), tone(n*n);
    auto lattice=[](float x,float y,int m,unsigned seed) {
        x*=m; y*=m;
        int i=int(x), j=int(y);
        float u=x-i, v=y-j;
        u=u*u*(3-2*u); v=v*v*(3-2*v);
        auto at=[&](int a,int b) {return noise(unsigned((b%m)*m+a%m)*7919u+seed);};
        return lerpf(lerpf(at(i,j),at(i+1,j),u),lerpf(at(i,j+1),at(i+1,j+1),u),v);
    };
    auto ridge=[](float f) {return 1-fabsf(2*f-1);};
    // Adds a round mark, wrapping at the edges. shape gets 0 at the centre, 1 at the rim.
    auto stamp=[&](float x,float y,float r,auto shape) {
        for(int j=int(y-r)-1;j<=int(y+r)+1;++j) for(int i=int(x-r)-1;i<=int(x+r)+1;++i) {
            float d=hypotf(i-x,j-y)/r;
            if(d<1) shape(h[size_t(j&(n-1))*n+(i&(n-1))],d);
        }
    };
    auto store=[&](int layer,float steep) {
        float lo=1e9f,hi=-1e9f;
        for(float f:h) {lo=std::min(lo,f); hi=std::max(hi,f);}
        const float k=1/std::max(hi-lo,1e-6f);
        for(int y=0;y<n;++y) for(int x=0;x<n;++x) {
            auto at=[&](int i,int j) {return h[size_t(j&(n-1))*n+(i&(n-1))];};
            uint8_t* t=&texels[(size_t(layer)*n*n+size_t(y)*n+x)*4];
            auto byte=[](float f) {return uint8_t(255*sat(f)+.5f);};
            t[0]=byte(.5f+(at(x+1,y)-at(x-1,y))*k*steep);
            t[1]=byte(.5f+(at(x,y+1)-at(x,y-1))*k*steep);
            t[2]=byte((at(x,y)-lo)*k);
            t[3]=byte(tone[size_t(y)*n+x]);
        }
    };
    auto each=[&](auto f) {
        for(int y=0;y<n;++y) for(int x=0;x<n;++x) f(size_t(y)*n+x,x/float(n),y/float(n));
    };
    Random rnd(4711);
    each([&](size_t i,float x,float y) {
        float warp=lattice(x,y,5,1)*.05f;
        x=fmodf(x+warp,1); y=fmodf(y+warp,1);
        h[i]=.42f*ridge(lattice(x,y,5,11))+.27f*ridge(lattice(x,y,11,23))+.17f*lattice(x,y,29,37)+.09f*lattice(x,y,67,53)+.05f*lattice(x,y,151,71);
        tone[i]=.5f*lattice(x,y,17,91)+.5f*lattice(x,y,61,17);
    });
    // Borings of clams and worms.
    for(int k=0;k<170;++k) {
        float r=5+22*powf(rnd(),3), deep=rnd(.10f,.26f);
        stamp(rnd(0,n),rnd(0,n),r,[&](float& f,float d) {f-=deep*(1-d*d)*(1-d*d);});
    }
    store(Pitted,7.f);

    // Brain coral. Noise sharpened again and again at one width sorts itself
    // into the winding ridges that the living coral makes in much the same way.
    {
        std::vector<float> a(half*half),b(half*half),c(half*half),line(half);
        for(auto& f:a) f=rnd(-1,1);
        auto blur=[&](const std::vector<float>& in,std::vector<float>& out,int r) {
            const float k=1.f/(2*r+1);
            // Three runs of a box each way come close to a round blur.
            for(int pass=0;pass<6;++pass) for(int y=0;y<half;++y) {
                const bool down=pass&1;
                auto at=[&](int x)->float {x&=half-1; return down?out[size_t(x)*half+y]:(pass?out:in)[size_t(y)*half+x];};
                float sum=0;
                for(int x=-r;x<=r;++x) sum+=at(x);
                for(int x=0;x<half;++x) {line[x]=sum*k; sum+=at(x+r+1)-at(x-r);}
                for(int x=0;x<half;++x) out[down?size_t(x)*half+y:size_t(y)*half+x]=line[x];
            }
        };
        for(int k=0;k<14;++k) {
            blur(a,b,2); blur(a,c,4);
            for(size_t i=0;i<a.size();++i) a[i]=std::clamp(a[i]*.3f+(b[i]-c[i])*7.f,-1.f,1.f);
        }
        blur(a,b,1);
        each([&](size_t i,float x,float y) {
            float u=x*half,v=y*half; int p=int(u),q=int(v); u-=p; v-=q;
            auto at=[&](int s,int t) {return b[size_t(t&(half-1))*half+(s&(half-1))];};
            float f=lerpf(lerpf(at(p,q),at(p+1,q),u),lerpf(at(p,q+1),at(p+1,q+1),u),v);
            h[i]=ease(.5f+.62f*f)+.06f*lattice(x,y,97,5);
            tone[i]=.6f*lattice(x,y,9,3)+.4f*lattice(x,y,41,8);
        });
    }
    store(Maze,5.f);

    // Cups of star corals, packed close and each with its raised rim.
    each([&](size_t i,float x,float y) {
        h[i]=.35f+.16f*lattice(x,y,7,3)+.08f*lattice(x,y,83,9);
        tone[i]=.6f*lattice(x,y,13,31)+.4f*lattice(x,y,53,77);
    });
    for(int j=0;j<24;++j) for(int i=0;i<21;++i) {
        const float s=n/21.f, x=(i+(j%2)*.5f+rnd(-.17f,.17f))*s, y=(j+rnd(-.17f,.17f))*n/24.f;
        stamp(x,y,s*rnd(.50f,.60f),[](float& f,float d) {
            f+=.52f*expf(-(d-.62f)*(d-.62f)*22)-.30f*sat(1-d*2.2f);
        });
    }
    store(Cups,5.f);

    // Sponge: soft hummocks full of holes.
    each([&](size_t i,float x,float y) {
        h[i]=.55f*lattice(x,y,13,3)+.30f*lattice(x,y,37,9)+.15f*lattice(x,y,89,15);
        tone[i]=lattice(x,y,23,5);
    });
    for(int k=0;k<420;++k) stamp(rnd(0,n),rnd(0,n),rnd(4,10),[](float& f,float d) {f-=.38f*(1-d*d);});
    store(Porous,5.f);

    GLuint t;
    glGenTextures(1,&t);
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D_ARRAY,t);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,n,n,4,0,GL_RGBA,GL_UNSIGNED_BYTE,texels.data());
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    return t;
}

// Smooth noise from -1 to 1 that repeats after 32 units, quick enough to call
// some millions of times while the reef is built.
struct Lumps {
    static constexpr int n=32;
    std::vector<float> v;
    Lumps():v(n*n*n) {for(size_t i=0;i<v.size();++i) v[i]=noise(unsigned(i)*7919u+3)*2-1;}
    float operator()(V p) const {
        float x=floorf(p.x), y=floorf(p.y), z=floorf(p.z);
        int i=int(x)&31, j=int(y)&31, k=int(z)&31, I=(i+1)&31, J=((j+1)&31)*n, K=((k+1)&31)*n*n;
        j*=n; k*=n*n;
        x=p.x-x; y=p.y-y; z=p.z-z;
        x=x*x*(3-2*x); y=y*y*(3-2*y); z=z*z*(3-2*z);
        float a=lerpf(lerpf(v[i+j+k],v[I+j+k],x),lerpf(v[i+J+k],v[I+J+k],x),y);
        float b=lerpf(lerpf(v[i+j+K],v[I+j+K],x),lerpf(v[i+J+K],v[I+J+K],x),y);
        return lerpf(a,b,z);
    }
};

// One coral head as a distance function: ledges run together, weathered, with
// hollows worn into them.
struct Head {
    struct Blob {V c,r; float reach;};
    const Lumps* lumps=nullptr;
    std::vector<Blob> ledges,hollows;
    V lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
    float rough=1;
    void ledge(V c,V r) {
        ledges.push_back({c,r,std::max({r.x,r.y,r.z})});
        const float m=.35f;
        lo={std::min(lo.x,c.x-r.x-m),std::min(lo.y,c.y-r.y-m),std::min(lo.z,c.z-r.z-m)};
        hi={std::max(hi.x,c.x+r.x+m),std::max(hi.y,c.y+r.y+m),std::max(hi.z,c.z+r.z+m)};
    }
    void hollow(V c,V r) {hollows.push_back({c,r,std::max({r.x,r.y,r.z})});}
    static float beyond(const Blob& b,V p) {
        V q=p-b.c, s={q.x/b.r.x,q.y/b.r.y,q.z/b.r.z};
        float a=length(s), k=length(V{s.x/b.r.x,s.y/b.r.y,s.z/b.r.z});
        return k>1e-5f?a*(a-1)/k:-std::min({b.r.x,b.r.y,b.r.z});
    }
    // Without the weathering.
    float mass(V p) const {
        constexpr float K=.20f;
        float d=9;
        for(auto& b:ledges) {
            V q=p-b.c; float m=b.reach+d+.25f;
            if(dot(q,q)>m*m) continue;
            float e=beyond(b,p), h=std::max(0.f,K-fabsf(d-e))/K;
            d=std::min(d,e)-h*h*K*.25f;
        }
        for(auto& b:hollows) {
            V q=p-b.c; float m=b.reach+.6f;
            if(dot(q,q)>m*m) continue;
            float e=-beyond(b,p), h=std::max(0.f,K-fabsf(d-e))/K;
            d=std::max(d,e)+h*h*K*.25f;
        }
        return d;
    }
    float operator()(V p) const {
        float d=mass(p);
        if(d>.7f || d<-.7f) return d;
        const Lumps& f=*lumps;
        float seam=f(p*1.9f+V{3,1,7});
        return d+rough*(.15f*f(p*.85f)+.10f*f(p*2.1f)+.07f*(1-2.6f*fabsf(seam))+.055f*(.4f-fabsf(f(p*4.7f)))+.022f*f(p*9.1f));
    }
    V slope(V p,float e=.03f) const {
        const Head& f=*this;
        float a=f(p+V{e,-e,-e}), b=f(p+V{-e,-e,e}), c=f(p+V{-e,e,-e}), d=f(p+V{e,e,e});
        return unit(V{a-b-c+d,-a-b+c+d,-a+b-c+d});
    }
    // How much of the light around reaches a place, 0 to 1.
    float open(V p,V n,float floor) const {
        float s=0,w=0;
        for(float h:{.12f,.32f,.75f,1.4f}) {
            V q=p+n*h+V{0,h*.35f,0};
            s+=sat(std::min(mass(q),q.y-floor+h*.4f)/h*1.05f)/(1+h); w+=1/(1+h);
        }
        return s/w;
    }
};

struct Seat {V p,n; float open;};

// What the graphics card gets: less than half the size of a PropVertex, which
// matters when there are several hundred thousand.
struct ReefVertex {
    V p; int8_t n[4]; uint8_t color[4],param[4];
    static void layout() {
        attrib(0,3,sizeof(ReefVertex),offsetof(ReefVertex,p));
        attrib(1,4,sizeof(ReefVertex),offsetof(ReefVertex,n),GL_BYTE);
        attrib(2,4,sizeof(ReefVertex),offsetof(ReefVertex,color),GL_UNSIGNED_BYTE);
        attrib(3,4,sizeof(ReefVertex),offsetof(ReefVertex,param),GL_UNSIGNED_BYTE);
    }
};

struct Bommie: Garden {
    Lumps lumps;
    V current=unit(V{.42f,0,1});
    std::vector<V> eyes;           // where the camera may be, at the ends of its drift
    float weave=.08f;              // how coarse the skin of the rock is
    V eye{},drift{};               // the middle of the box that it stays in, and half its size
    std::vector<unsigned> behind;  // rock that faces away from all of them, for shadows only
    std::vector<unsigned> stone;   // the rock in view of the head being built
    // Finished heads. Drawn from the nearest on, growth before the rock that it
    // hides, few pixels are shaded twice.
    struct Part {float far; std::vector<unsigned> indices;};
    std::vector<Part> parts;
    float (*bed)(float,float);
    float fine=1; // spacing of the detail: 1 near the camera, more further off
    struct Taken {V p; float r;};
    std::vector<Taken> taken;
    Bommie(World& w,unsigned seed,float (*bed)(float,float)):Garden(w,seed),bed(bed) {}

    // --- The rock ---------------------------------------------------------

    // Ledges piled up unevenly round a core, widest at the foot. taper says how
    // much narrower it is at the top.
    Head pile(V at,float r,float h,int count,float taper=.6f) {
        Head f; f.lumps=&lumps; f.rough=std::min(1.f,.35f+.35f*r);
        at.y=bed(at.x,at.z);
        for(int k=0;k<3;++k) f.ledge(at+V{r*rnd(-.08f,.08f),h*(.10f+.26f*k),0},{r*(.62f-.20f*taper*k),h*.24f,r*(.60f-.20f*taper*k)});
        for(int k=0;k<count;++k) {
            float t=(k+.4f)/count, a=k*2.39996f+at.x*1.7f, wide=r*(1-taper*powf(t,1.6f));
            float s=r*rnd(.25f,.46f)*(1-.22f*t);
            f.ledge(at+V{cosf(a)*wide*.70f,h*t*.86f,sinf(a)*wide*.70f},{s*rnd(1.f,1.3f),s*rnd(.42f,.74f),s*rnd(.95f,1.2f)});
        }
        // Hollows under the ledges, mostly on the side in view.
        for(int k=0;k<count/3;++k) {
            float a=-pi*.5f+rnd(-1.5f,1.5f), y=rnd(.02f,.62f), s=r*rnd(.14f,.27f);
            f.hollow(at+V{cosf(a)*r*(1.02f-.55f*y),h*y,sinf(a)*r*(1.02f-.55f*y)},{s*1.25f,s*.62f,s});
        }
        return f;
    }
    // A skin of even quads over the zero of the distance function. Blocks the
    // surface cannot reach are not looked into.
    void skin(const Head& f,float cell) {
        weave=cell;
        const int nx=int((f.hi.x-f.lo.x)/cell)+2, ny=int((f.hi.y-f.lo.y)/cell)+2, nz=int((f.hi.z-f.lo.z)/cell)+2;
        auto idx=[&](int i,int j,int k) {return (size_t(k)*ny+j)*nx+i;};
        auto at=[&](float i,float j,float k) {return f.lo+V{i,j,k}*cell;};
        std::vector<float> d(size_t(nx)*ny*nz);
        constexpr int B=6;
        for(int k=0;k<nz;k+=B) for(int j=0;j<ny;j+=B) for(int i=0;i<nx;i+=B) {
            const float mid=f.mass(at(i+B*.5f,j+B*.5f,k+B*.5f)), far=cell*B*.87f*1.3f+.42f;
            for(int c=k;c<std::min(nz,k+B);++c) for(int b=j;b<std::min(ny,j+B);++b) for(int a=i;a<std::min(nx,i+B);++a)
                d[idx(a,b,c)]=fabsf(mid)>far?mid:f(at(a,b,c));
        }
        std::vector<int> id(d.size(),-1);
        for(int k=0;k+1<nz;++k) for(int j=0;j+1<ny;++j) for(int i=0;i+1<nx;++i) {
            float v[8]; int in=0;
            for(int c=0;c<8;++c) {v[c]=d[idx(i+(c&1),j+(c>>1&1),k+(c>>2))]; in+=v[c]<0;}
            if(!in || in==8) continue;
            V sum{}; int hits=0;
            for(int c=0;c<8;++c) for(int bit:{1,2,4}) if(!(c&bit) && (v[c]<0)!=(v[c|bit]<0)) {
                float t=v[c]/(v[c]-v[c|bit]);
                sum=sum+V{(c&1)+(bit==1?t:0.f),(c>>1&1)+(bit==2?t:0.f),(c>>2)+(bit==4?t:0.f)}; ++hits;
            }
            V p=at(i,j,k)+sum*(cell/hits);
            const float floor=bed(p.x,p.z);
            if(p.y<floor-.25f) continue;
            V n=f.slope(p,cell*.5f);
            const float o=f.open(p,n,floor), tint=.92f+.22f*lumps(p*.6f+V{9,2,4});
            id[idx(i,j,k)]=vertices.size();
            add(p,n,V{1,.99f,.97f}*tint,ReefRock,0,.10f+.90f*o,0,Pitted);
        }
        // Every edge that crosses the surface joins the four cells round it.
        const int step[3][3]={{1,0,0},{0,1,0},{0,0,1}};
        for(int k=1;k+1<nz;++k) for(int j=1;j+1<ny;++j) for(int i=1;i+1<nx;++i) for(int e=0;e<3;++e) {
            const int *s=step[e], *u=step[(e+1)%3], *w=step[(e+2)%3];
            float a=d[idx(i,j,k)], b=d[idx(i+s[0],j+s[1],k+s[2])];
            if((a<0)==(b<0)) continue;
            int q[4]={id[idx(i-u[0]-w[0],j-u[1]-w[1],k-u[2]-w[2])],id[idx(i-w[0],j-w[1],k-w[2])],id[idx(i,j,k)],id[idx(i-u[0],j-u[1],k-u[2])]};
            if(std::min({q[0],q[1],q[2],q[3]})<0) continue;
            if(a>=0) std::swap(q[1],q[3]);
            for(int c:{1,2}) {
                // Rock with its back to everywhere the camera goes is only wanted for its shadow.
                const V p=vertices[q[0]].p, n=cross(vertices[q[c]].p-p,vertices[q[c+1]].p-p);
                const bool away=!eyes.empty() && dot(n,eye-p)+fabsf(n.x)*drift.x+fabsf(n.y)*drift.y+fabsf(n.z)*drift.z<0;
                for(int v:{q[0],q[c],q[c+1]}) (away?behind:stone).push_back(v);
            }
        }
    }
    bool seat(const Head& f,V from,V dir,float far,Seat& s) const {
        float t=0;
        for(int i=0;i<60 && t<far;++i) {
            V p=from+dir*t; float d=f(p);
            if(d<.008f) {
                s.p=p; s.n=f.slope(p,.07f); s.open=f.open(p,s.n,bed(p.x,p.z));
                return p.y>bed(p.x,p.z)+.06f;
            }
            t+=std::max(d*.75f,.012f);
        }
        return false;
    }

    // Whether something that stands out from the rock by reach can ever be seen.
    bool seen(const Head& f,Seat s,float reach) const {
        const V p=s.p+s.n*(reach*.8f)+V{0,reach*.3f,0};
        for(V eye:eyes) {
            V d=eye-p; const float far=length(d); d=d*(1/far);
            bool clear=true;
            for(float t=.05f;t<far && clear && f.lo.z<p.z+d.z*t;) {float g=f.mass(p+d*t); clear=g>0; t+=std::max(g,.08f);}
            if(clear) return true;
        }
        return eyes.empty();
    }

    // --- Pieces that the colonies are made of -----------------------------

    // Whether there is rock all the way round under something of radius r.
    static bool firm(const Head& f,Seat s,float r) {
        V u,w; frame(s.n,u,w);
        for(int k=0;k<6;++k) if(f(s.p+(u*cosf(k*tau/6)+w*sinf(k*tau/6))*r-s.n*(r*.30f))>r*.12f) return false;
        return true;
    }
    static V flat(V n) {return {n.x,0,n.z};}
    static void frame(V axis,V& u,V& w) {
        u=unit(cross(axis,fabsf(axis.y)<.9f?V{0,1,0}:V{0,0,1})); w=cross(u,axis);
    }
    struct Tone {V c; float open=1,pale=0;};
    // A bent limb from a to b by way of m, rounded off at the far end.
    void limb(V a,V m,V b,float ra,float rb,int rows,int sides,Tone from,Tone to,int mat,float relief,
              float swayA=0,float swayB=0,bool cap=true) {
        V d0=unit(b-a), side=unit(cross(d0,fabsf(d0.y)<.9f?V{0,1,0}:V{1,0,0}));
        const int last=rows+(cap?1:0);
        for(int i=0;i<=last;++i) {
            float t=std::min(1.f,i/float(rows));
            V d=unit((m-a)*(1-t)+(b-m)*t), p=a*((1-t)*(1-t))+m*(2*t*(1-t))+b*(t*t);
            V u=unit(side-d*dot(side,d)), w=cross(d,u);
            float r=i>rows?0:lerpf(ra,rb,t);
            if(i>rows) p=p+d*(rb*.75f);
            Tone k={mix(from.c,to.c,t),lerpf(from.open,to.open,t),lerpf(from.pale,to.pale,t)};
            for(int j=0;j<=sides;++j) {
                cell(i,j,last,sides);
                V o=u*cosf(tau*j/sides)+w*sinf(tau*j/sides);
                add(p+o*r,i>rows?d:cap && i==rows?o+d*.6f:o,k.c,mat,lerpf(swayA,swayB,t),k.open,k.pale,relief);
            }
        }
    }
    // A single short branchlet: four sides and a point.
    void spike(V p,V d,float r,float h,Tone foot,Tone tip,float turn) {
        V u,w; frame(d,u,w);
        unsigned q=vertices.size();
        for(int j=0;j<4;++j) {
            V o=u*cosf(turn+j*tau/4)+w*sinf(turn+j*tau/4);
            add(p+o*r,o+d*.35f,foot.c,StonyCoral,0,foot.open,foot.pale,Cups);
        }
        add(p+d*h,d,tip.c,StonyCoral,0,tip.open,tip.pale,Cups);
        for(unsigned j=0;j<4;++j) indices.insert(indices.end(),{q+j,q+4,q+(j+1)%4});
    }
    // Any surface over the unit square. paint(u,v) gives its colour, and sign
    // says which side of it is the outside.
    template<class F,class P> void sheet(int rows,int cols,F at,P paint,int mat,float relief,float sign=1) {
        const float e=.004f;
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float u=i/float(rows), v=j/float(cols), a=std::clamp(u,e,1-e);
            V n=cross(at(a+e,v)-at(a-e,v),at(a,v+e)-at(a,v-e));
            Tone k=paint(u,v);
            add(at(u,v),n*sign,k.c,mat,0,k.open,k.pale,relief);
        }
    }
    // Turned about an axis. The profile holds radius, height, openness and paleness.
    template<class W> void turned(V p,V axis,const std::vector<std::array<float,4>>& profile,int sides,V c,int mat,float relief,W wobble) {
        V u,w; frame(axis,u,w);
        const int rows=int(profile.size())-1;
        for(int i=0;i<=rows;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rows,sides);
            auto &o=profile[i], &a=profile[std::max(0,i-1)], &b=profile[std::min(rows,i+1)];
            float g=tau*j/sides, k=wobble(g,i/float(rows)), slope=(wobble(g+.05f,i/float(rows))-wobble(g-.05f,i/float(rows)))*10;
            V out=u*cosf(g)+w*sinf(g), along=w*cosf(g)-u*sinf(g);
            add(p+out*(o[0]*k)+axis*o[1],(out*k-along*slope)*(b[1]-a[1])-axis*(b[0]-a[0]),c,mat,0,o[2],o[3],relief);
        }
    }
    template<int N> V pick(const V (&colors)[N],float vary=.14f) {return colors[std::min(N-1,int(rnd()*N))]*rnd(1-vary,1+vary);}
    int sidesFor(float n,int least) const {return std::max(least,int(n/sqrtf(fine)));}

    // --- Corals -----------------------------------------------------------

    // Table coral: a flat crown of upright branchlets on a short stem.
    void table(const Head& f,Seat s,float r) {
        const V colors[]={{.50f,.33f,.13f},{.44f,.42f,.15f},{.56f,.40f,.25f},{.36f,.32f,.46f}};
        V c=pick(colors), reach=flat(s.n)*(1-sat(s.n.y)*.6f);
        V axis=unit(V{0,1,0}+flat(s.n)*.16f+V{rnd(-.09f,.09f),0,rnd(-.09f,.09f)}), u,w;
        const float h=r*rnd(.30f,.44f)+.06f, a=rnd(0,tau), b=rnd(0,tau), e=rnd(0,tau);
        V hub=s.p+axis*h+reach*(r*.6f);
        frame(axis,u,w);
        auto edge=[&](float g) {return r*(1+.12f*sinf(2*g+a)+.08f*sinf(3*g+b)+.05f*sinf(7*g+e)+.03f*sinf(12*g+a+b));};
        auto lift=[&](float k,float g) {return r*(.10f*k*k+.035f*k*sinf(3*g+e)+.022f*k*k*sinf(8*g+a));};
        const V foot=s.p-s.n*(.06f+r*.20f);
        limb(foot,mix(s.p,hub,.50f)-axis*(h*.10f),hub-axis*(r*.03f),r*.20f,r*.15f,5,sidesFor(12,8),{c*.62f+V{.09f,.08f,.06f},.80f},{c*.75f,.62f},StonyCoral,Cups,0,0,false);
        // It spreads over the rock where it began, as a crust of the same colour.
        const Random before=rnd;
        const V base=mix(c*.85f,{.34f,.29f,.22f},.45f);
        crust(f,s,r*.38f,&base);
        rnd=before;
        const int sides=sidesFor(44,18);
        for(int under:{0,1}) sheet(under?4:3,sides,[&](float k,float v) {
            float g=tau*v; k=.02f+.98f*k;
            float y=lift(k,g)-(under?.010f+r*(.17f*(1-k)*(1-k)*(1-k)+.02f*(1-k)*(1+sinf(g*17))):0.f);
            return hub+(u*cosf(g)+w*sinf(g))*(edge(g)*k)+axis*y;
        },[&](float k,float v) {return under?Tone{c*(.70f+.22f*sinf(tau*17*v)),.48f+.30f*k,0}:Tone{c*.6f,.55f+.2f*k,0};},StonyCoral,Cups,under?1.f:-1.f);
        // Crowded branchlets, leaning out towards the rim.
        const float q=.066f*powf(fine,.9f), span=r*1.25f;
        for(int j=0;j*q*.866f<2*span;++j) for(int i=0;i*q<2*span;++i) {
            float x=(i+(j&1)*.5f+rnd(-.25f,.25f))*q-span, z=(j+rnd(-.25f,.25f))*q*.866f-span, g=atan2f(z,x), l=hypotf(x,z), k=l/edge(g);
            if(k>.97f) continue;
            V out=u*cosf(g)+w*sinf(g);
            float tall=q*rnd(.75f,1.45f);
            spike(hub+u*x+w*z+axis*(lift(k,g)-.006f),unit(axis+out*(.9f*k*k)+V{rnd(-.16f,.16f),0,rnd(-.16f,.16f)}),q*.40f,tall,
                  {c*.7f,.45f,0},{c*1.2f,1,.35f+.35f*k},i*.7f);
        }
        const int rim=int(tau*r/(q*.62f));
        for(int i=0;i<rim;++i) {
            float g=tau*(i+rnd(-.3f,.3f))/rim;
            V out=u*cosf(g)+w*sinf(g);
            spike(hub+out*(edge(g)*.975f)+axis*(lift(1,g)-.008f),unit(out+axis*rnd(.15f,.75f)),q*.34f,q*rnd(.9f,1.7f),{c*.9f,.7f,.15f},{c*1.2f,1,.85f},i*.9f);
        }
        V top=hub+axis*(r*.05f);
        world.capsule(s.p,hub,r*.13f,r*.18f);
        world.shape(top-V{r,.16f,r},top+V{r,.16f,r},[&](V p) {
            V d=p-top; float y=dot(d,axis);
            return std::max(length(d-axis*y)-r*1.04f,fabsf(y)-(.05f+.07f*r));
        });
    }
    void antler(V a,V d,float len,float r,int depth,float t0,float t1,V c,V tip) {
        V b=a+d*len+V{0,len*.10f,0}, m=mix(a,b,.5f)+V{rnd(-.09f,.09f),rnd(-.06f,.02f),rnd(-.09f,.09f)}*len;
        const float mid=lerpf(t0,t1,depth?1.f/(depth+1):1.f);
        auto tone=[&](float t) {return Tone{mix(c*.7f,mix(c,tip,t*t),sat(t*1.4f)),.22f+.78f*t,sat(t*2-1.25f)*.9f};};
        limb(a,m,b,r,r*(depth?.76f:.55f),2,fine>1.35f?4:5,tone(t0),tone(mid),StonyCoral,Cups);
        if(!depth) return;
        const int n=2+(rnd()<.45f);
        V u,w; frame(d,u,w);
        const float turn=rnd(0,tau);
        for(int k=0;k<n;++k) {
            const float t=k?rnd(.45f,.85f):1.f, g=turn+tau*k/n+rnd(-.4f,.4f), wide=k?rnd(.7f,1.15f):rnd(.1f,.45f);
            V from=a*((1-t)*(1-t))+m*(2*t*(1-t))+b*(t*t);
            antler(from,unit(d+(u*cosf(g)+w*sinf(g))*wide+V{0,.30f,0}),len*rnd(.58f,.86f),r*.76f,depth-1,lerpf(t0,mid,t),t1,c,tip);
        }
    }
    // Staghorn: an open thicket of tapering branches with pale growing tips.
    void staghorn(Seat s,float r) {
        const V colors[]={{.50f,.32f,.10f},{.46f,.36f,.17f},{.34f,.30f,.46f},{.38f,.42f,.20f}}, tips[]={{.86f,.74f,.48f},{.80f,.82f,.70f},{.60f,.66f,.98f},{.78f,.86f,.50f}};
        const int kind=std::min(3,int(rnd()*4));
        V c=colors[kind]*rnd(.88f,1.12f), up=unit(s.n*.6f+V{0,.7f,0}), u,w;
        frame(up,u,w);
        const int n=std::max(6,int((8+13*r)/sqrtf(fine)));
        for(int k=0;k<n;++k) {
            float g=k*2.39996f, out=sqrtf((k+.5f)/n);
            V o=u*cosf(g)+w*sinf(g);
            antler(s.p+o*(r*.38f*out)-s.n*.05f,unit(up*(1.25f-.75f*out)+o*(1.05f*out)),r*rnd(.42f,.60f),(.013f+.016f*r)*sqrtf(fine),fine>1.8f?1:2,0,1,c,tips[kind]);
        }
        world.ellipsoid(s.p+up*(r*.5f),{r*.95f,r*.78f,r*.95f});
    }
    // Lobed mounds and brain corals. Never quite round, and set into the rock.
    void mound(const Head& f,Seat s,float r) {
        const V colors[]={{.58f,.42f,.12f},{.33f,.37f,.12f},{.52f,.31f,.24f},{.37f,.42f,.29f},{.60f,.46f,.27f},{.44f,.29f,.36f}};
        V c=pick(colors), axis=unit(s.n+V{0,.4f,0}), u,w;
        frame(axis,u,w);
        const bool maze=rnd()<.45f;
        struct Lobe {V d; float cut,high;};
        std::vector<Lobe> lobes;
        for(int k=0,n=maze?7:16;k<n;++k) {
            float y=1-1.15f*(k+.5f)/n, g=k*2.39996f+c.x*40, q=sqrtf(std::max(0.f,1-y*y));
            V d=unit(V{q*cosf(g)+rnd(-.2f,.2f),y+rnd(-.12f,.12f),q*sinf(g)+rnd(-.2f,.2f)});
            float wide=maze?rnd(.75f,1.05f):rnd(.42f,.66f);
            lobes.push_back({d,cosf(wide),rnd(.6f,1.f)*(maze?.7f:1.f)});
        }
        const float deep=rnd(.46f,.80f), lean=rnd(0,tau), oval=rnd(.06f,.20f);
        auto lobe=[&](V d) {
            float most=0;
            for(auto& l:lobes) {float k=sat((dot(d,l.d)-l.cut)/(1-l.cut)); most=std::max(most,l.high*sqrtf(k)*(1.6f-.6f*k));}
            return most;
        };
        auto dir=[&](float t,float v) {t=t*1.75f; float g=tau*v; return V{sinf(t)*cosf(g),cosf(t),sinf(t)*sinf(g)};};
        auto at=[&](float t,float v) {
            // The foot spreads over the rock instead of curling under.
            V d=dir(std::max(t,.004f),v); float foot=ease((t-.62f)/.38f), k=r*(.76f+.30f*lobe(d)+.16f*foot)*(1+oval*cosf(2*(tau*v+lean)));
            V p=s.p+(u*d.x+w*d.z)*k+axis*(d.y*k*deep-r*.16f);
            return foot>0?p-s.n*(foot*std::clamp(f(p)+.05f,-.4f*r,.4f*r)):p;
        };
        const int rows=sidesFor(maze?12:16,7);
        sheet(rows,rows*2,at,[&](float t,float v) {
            float l=lobe(dir(t,v)), low=1-.62f*ease((t-.55f)/.45f);
            return Tone{c*(.70f+.42f*l),low*(.52f+.48f*l),.10f*l*(1-t)};
        },StonyCoral,maze?Maze:Cups,-1);
        world.ellipsoid(s.p,{r,r*.80f,r});
    }
    // Cauliflower and finger corals: a tight clump of stubby branches.
    void clump(Seat s,float r) {
        const V colors[]={{.86f,.26f,.36f},{.80f,.36f,.52f},{.70f,.52f,.22f},{.62f,.32f,.62f},{.76f,.60f,.38f},{.42f,.50f,.18f}};
        V c=pick(colors), axis=unit(s.n+V{0,.35f,0}), u,w;
        frame(axis,u,w);
        const int n=std::max(18,int((36+80*r)/fine)), sides=fine>1.1f?4:5;
        const float thick=1.22f*r/sqrtf(float(n));
        for(int k=0;k<n;++k) {
            float y=1-1.02f*(k+.5f)/n, g=k*2.39996f, q=sqrtf(std::max(0.f,1-y*y));
            V d=unit((u*cosf(g)+w*sinf(g))*q+axis*y+V{rnd(-.13f,.13f),rnd(-.13f,.13f),rnd(-.13f,.13f)});
            float l=r*rnd(.76f,1.14f)*(.86f+.14f*y);
            V a=s.p+d*(r*.18f)-s.n*.02f, b=s.p+d*l;
            limb(a,mix(a,b,.55f)+axis*(r*.06f),b,thick*.55f,thick*rnd(.80f,1.25f),fine>1.05f?1:2,sides,{c*.50f,.10f,0},{c*1.05f,.62f+.38f*y,.34f},StonyCoral,Cups);
        }
        world.ball(s.p+axis*(r*.25f),r*.9f);
    }
    // Leaf corals: thin scrolls in tiers, each with a pale living rim.
    void leaves(Seat s,float r) {
        const V colors[]={{.42f,.30f,.13f},{.33f,.38f,.14f},{.50f,.30f,.20f},{.33f,.27f,.40f}};
        V c=pick(colors), out=unit(flat(s.n)+V{0,.001f,-.02f}), up=unit(s.n*.45f+V{0,.8f,0}), side=unit(cross(up,out));
        const int tiers=5+int(rnd()*4), cols=sidesFor(17,9);
        for(int k=0;k<tiers;++k) {
            const float f=(k+.5f)/tiers, turn=(k%2?1.f:-1.f)*rnd(.1f,.75f), size=r*rnd(.62f,1.f)*(1.05f-.35f*f), ph=rnd(0,tau), tilt=rnd(.16f,.46f)+.25f*f, curl=rnd(.20f,.42f);
            V a=out*cosf(turn)+side*sinf(turn), b=side*cosf(turn)-out*sinf(turn), foot=s.p-s.n*.05f+up*(r*(f-.35f)*1.05f)+b*(r*rnd(-.22f,.22f));
            const float wide=rnd(1.15f,1.55f);
            sheet(4,cols,[&](float q,float v) {
                float g=(v*2-1)*wide, l=size*q*(1+.09f*sinf(g*5+ph)+.05f*sinf(g*11+ph*2));
                return foot+(a*cosf(g)+b*sinf(g))*l+up*(size*(tilt*q+curl*q*q*q*(.6f+.4f*cosf(g))+.075f*q*q*sinf(g*7+ph)));
            },[&](float q,float) {return Tone{c*(.85f+.5f*q),.30f+.70f*q,q>.9f?.95f:0.f};},StonyCoral,Cups,-1);
        }
        world.ellipsoid(s.p+out*(r*.35f)+up*(r*.15f),{r*.85f,r*.62f,r*.85f});
    }
    // Leather coral: a fleshy mushroom, its rim thrown into soft folds.
    void leather(Seat s,float r) {
        const V colors[]={{.56f,.43f,.22f},{.46f,.42f,.20f},{.55f,.37f,.27f},{.42f,.45f,.28f}};
        V c=pick(colors), axis=unit(s.n*.5f+V{0,.8f,0}), u,w, hub=s.p+axis*(r*rnd(.55f,.8f));
        frame(axis,u,w);
        const float ph=rnd(0,tau); const int folds=6+int(rnd()*4);
        auto rim=[&](float g) {return sinf(folds*g+ph)*.7f+.45f*sinf((folds+3)*g+ph*2);};
        limb(s.p-s.n*.06f,mix(s.p,hub,.5f),hub-axis*(r*.10f),r*.46f,r*.40f,3,sidesFor(12,8),{c*.8f,.45f},{c*.8f,.45f},Sponge,Porous,0,0,false);
        // One skin from the middle of the top, over the lip and in below.
        sheet(11,sidesFor(40,22),[&](float t,float v) {
            float a=.02f+.98f*t, g=tau*v, th=a*pi*.80f, q=sinf(std::min(th,pi*.5f)), under=th>pi*.5f?1-sinf(th):0.f;
            float l=r*(q*(1+.06f*sinf(3*g+ph)+.075f*q*q*rim(g))-.95f*under);
            return hub+(u*cosf(g)+w*sinf(g))*l+axis*(r*(.24f*cosf(th)+.15f*q*q*q*rim(g+.25f)-.10f*q*q-.05f));
        },[&](float t,float v) {
            float k=ease((t-.62f)/.2f), f=.5f+.4f*rim(tau*v+.35f);
            return Tone{c*(.85f+.25f*t),lerpf(1-.4f*t*t*(1-f),.34f,k),.22f*t*f*(1-k)};
        },Sponge,Cups);
        world.capsule(s.p,hub,r*.5f,r*.95f);
    }
    // A growth that follows the rock it covers, thinning out to nothing.
    void crust(const Head& f,Seat s,float r,const V* tint=nullptr) {
        const V colors[]={{.60f,.33f,.32f},{.50f,.33f,.20f},{.44f,.40f,.19f},{.58f,.46f,.28f},{.44f,.30f,.38f},{.66f,.30f,.14f}};
        V c=pick(colors,.2f), u,w; frame(s.n,u,w);
        if(tint) c=*tint;
        const float a=rnd(0,tau), b=rnd(0,tau), high=.03f+.17f*r, knobs=3.4f/std::max(r,.12f);
        const bool sponge=rnd()<.25f && !tint;
        const int rows=fine>1.2f?5:7, sides=sidesFor(23,13);
        const int first=vertices.size();
        for(int i=0;i<=rows;++i) for(int j=0;j<=sides;++j) {
            cell(i,j,rows,sides);
            float k=i/float(rows), g=tau*(j%sides)/sides, l=r*k*(1+.24f*sinf(2*g+a)+.17f*sinf(3*g+b)+.09f*sinf(5*g+a*2)+.05f*sinf(9*g+b*2));
            V p=s.p+(u*cosf(g)+w*sinf(g))*l;
            for(int q=0;q<3;++q) p=p-s.n*std::clamp(f(p),-.08f,.08f);
            V up=s.n;
            // Where the rock falls away, round the lip after it instead of hanging in the open.
            if(fabsf(f(p))>.015f) for(int q=0;q<5;++q) {up=f.slope(p,.05f); p=p-up*std::clamp(f(p),-.12f,.12f);}
            float lump=sat(.5f+.75f*lumps(p*knobs+V{a,b,0})), y=(high*(.40f+.80f*lump)+.28f*weave)*(1-k*k*k)-.030f*k*k*k; // clear of the rock's facets
            add(p+up*y,up,c*(.72f+.5f*lump),sponge?Sponge:StonyCoral,0,sat(s.open*1.05f+.1f)*(.62f+.38f*lump)*(1-.35f*k*k*k),.16f*lump+.30f*ease((k-.7f)/.2f)*(1-ease((k-.88f)/.1f)),sponge?Porous:Cups);
        }
        // Normals from the finished shape.
        for(int i=0;i<=rows;++i) for(int j=0;j<=sides;++j) {
            auto at=[&](int x,int y) {return vertices[first+std::clamp(x,0,rows)*(sides+1)+(y+sides)%sides].p;};
            V n=cross(at(i+1,j)-at(i-1,j),at(i,j+1)-at(i,j-1));
            // Until now each normal has been the way out of the rock.
            V& up=vertices[first+i*(sides+1)+j].n;
            if(dot(n,up)<0) n=neg(n);
            if(i) up=unit(unit(n)+up*.25f);
        }
    }

    // --- Sponges and the rest ---------------------------------------------

    void tubes(Seat s,float h) {
        const V colors[]={{.62f,.20f,.13f},{.86f,.60f,.14f},{.54f,.24f,.48f},{.74f,.36f,.14f}};
        V c=pick(colors);
        const int n=3+int(rnd()*4);
        for(int k=0;k<n;++k) {
            float g=k*2.39996f+c.y*30, l=h*(k?rnd(.45f,.9f):1.f), r=h*rnd(.095f,.125f), ph=rnd(0,tau);
            V axis=unit(s.n*.45f+V{0,1,0}+ring(g)*(k?.42f:.06f)), foot=s.p+ring(g)*(k?r*1.5f:0.f)-s.n*.04f;
            turned(foot,axis,{{r*.62f,-.05f,.35f,0},{r*.88f,l*.22f,.6f,0},{r*1.08f,l*.55f,.85f,0},{r*.98f,l*.84f,1,0},{r*1.02f,l*.965f,1,.25f},
                              {r*.92f,l,1,.7f},{r*.74f,l*.985f,.8f,.45f},{r*.64f,l*.88f,.25f,0},{r*.52f,l*.55f,.03f,0},{0,l*.45f,.0f,0}},
                   sidesFor(14,8),c,Sponge,Porous,[&](float a,float t) {return 1+.06f*sinf(3*a+ph+t*5)+.035f*sinf(7*a+t*9);});
            if(l>.28f) world.capsule(foot,foot+axis*l,r,r);
        }
    }
    // Barrel sponge: a rough, thick-walled urn, deeply and unevenly buttressed.
    void barrel(const Head& f,Seat s,float h) {
        V c=mix({.62f,.22f,.20f},{.70f,.36f,.30f},rnd()), axis=unit(V{rnd(-.1f,.1f),1,rnd(-.1f,.1f)}+s.n*.25f);
        const float r=h*rnd(.38f,.50f), ph=rnd(0,tau), swell=rnd(.30f,.60f); const int ribs=9+int(rnd()*4);
        // Nothing grows with its mouth against a ledge.
        for(float up:{1.f,1.35f,1.8f}) if(f.mass(s.p+axis*(h*up))<r*.6f) return;
        auto shape=[&](float a,float t) {
            float rib=1-fabsf(sinf(ribs*.5f*a+ph+.55f*sinf(t*9+a*2)+.3f*sinf(a*3+ph))), knob=lumps(V{cosf(a)*3+ph,t*7,sinf(a)*3});
            return 1+(.24f*rib*rib-.06f+.09f*knob)*(t<.72f?1.f:.4f)+.07f*sinf(2*a+ph)+.04f*sinf(5*a+t*6);
        };
        std::vector<std::array<float,4>> profile;
        for(int i=0;i<=8;++i) {float t=i/8.f; profile.push_back({r*(.66f+.34f*sinf(pi*std::min(1.f,t/(2*swell)*.8f+.1f*t))),h*.94f*t,.30f+.70f*sqrtf(t),t>.99f?.25f:0.f});}
        const float top=profile.back()[0];
        for(auto q:{std::array<float,4>{.93f,1.f,1,.4f},{.80f,.985f,.7f,.15f},{.66f,.88f,.28f,0},{.52f,.62f,.05f,0},{0,.48f,0,0}}) profile.push_back({top*q[0],h*q[1],q[2],q[3]});
        turned(s.p-axis*.08f,axis,profile,sidesFor(ribs*4.f,28),c,Sponge,Porous,shape);
        world.capsule(s.p+axis*(r*.7f),s.p+axis*(h-r*.6f),r*.95f,r*1.02f);
    }
    void web(V p,V d,V side,float len,float r,int depth,float base,float size,V c) {
        V b=p+d*len;
        auto sway=[&](V q) {return std::max(0.f,q.y-base)/size*.26f*sqrtf(size);};
        const float o=.55f+.45f*sat((p.y-base)/size*2);
        limb(p,mix(p,b,.5f)+side*(len*rnd(-.12f,.12f)),b,r,r*.74f,depth>3 && fine<1.15f?2:1,3,{c*(depth>3?.75f:1.f),o},{c*(depth>3?.8f:1.f),o,depth?0.f:.35f},SeaFan,Porous,sway(p),sway(b),false);
        if(!depth) return;
        const int n=depth>=5 || (depth==4 && rnd()<.5f)?3:2;
        for(int k=0;k<n;++k) {
            float a=(n==3?(k-1)*.62f:k?.40f:-.40f)+rnd(-.17f,.17f);
            V e=unit(d*cosf(a)+side*sinf(a)+V{0,.07f,0});
            web(b,e,unit(cross(cross(e,side),e)),len*rnd(.72f,.93f),std::max(r*.74f,.0032f*fine),depth-1,base,size,c);
        }
    }
    // A sea fan spreads in one plane, across the current.
    void fan(Seat s,float size) {
        const V colors[]={{.70f,.08f,.12f},{.50f,.12f,.46f},{.90f,.30f,.05f},{.84f,.54f,.10f},{.62f,.10f,.28f}};
        V c=pick(colors), side=unit(cross({0,1,0},current)+V{rnd(-.3f,.3f),0,rnd(-.3f,.3f)}), d=unit(V{0,1,0}+s.n*.55f);
        side=unit(side-d*dot(side,d));
        web(s.p-s.n*.05f,d,side,size*.215f,size*.021f,fine>1.15f?5:6,s.p.y,size,c);
        world.box(s.p+d*(size*.52f),{size*.42f,size*.45f,.03f},side,d,cross(side,d));
    }
    void whips(Seat s,float h) {
        V c=rnd()<.5f?V{.82f,.30f,.08f}:V{.72f,.60f,.24f};
        const int n=5+int(rnd()*6);
        for(int k=0;k<n;++k) {
            V d=unit(V{rnd(-.4f,.4f),1,rnd(-.4f,.4f)}+s.n*.5f), foot=s.p+V{rnd(-.06f,.06f),-.03f,rnd(-.06f,.06f)};
            float l=h*rnd(.55f,1.f);
            V b=foot+d*(l*.75f)+V{rnd(-.2f,.2f)*l,l*.25f,rnd(-.2f,.2f)*l};
            limb(foot,foot+d*(l*.5f),b,.013f*sqrtf(fine),.007f*sqrtf(fine),7,4,{c*.7f,.5f},{c,1,.2f},SeaFan,Porous,0,l*.32f);
        }
    }
    // A feather star, its arms raised into the current.
    void feather(Seat s,float r) {
        const V low[]={{.035f,.03f,.025f},{.30f,.03f,.04f},{.55f,.20f,.04f},{.06f,.10f,.04f}}, high[]={{.86f,.66f,.12f},{.78f,.16f,.14f},{.92f,.50f,.14f},{.50f,.66f,.16f}};
        const int kind=std::min(3,int(rnd()*4)), arms=11+int(rnd()*6), notches=fine>1.2f?6:9;
        V axis=unit(s.n+V{0,.6f,0}), u,w, hub=s.p+axis*(r*.12f);
        frame(axis,u,w);
        for(int k=0;k<arms;++k) {
            float g=tau*k/arms+rnd(-.15f,.15f), l=r*rnd(.8f,1.1f), curl=rnd(.30f,.68f);
            V o=u*cosf(g)+w*sinf(g), across=cross(axis,o), m=hub+o*(l*.95f)+axis*(l*.12f), b=hub+o*(l*(1.05f-.45f*curl))+axis*(l*curl);
            limb(hub,m,b,r*.042f,r*.020f,4,3,{low[kind],.6f},{high[kind],1},SeaFan,Porous,0,r*.35f,false);
            for(int i=1;i<=notches;++i) for(float z:{-1.f,1.f}) {
                float t=i/float(notches), t2=std::min(1.f,t+.09f);
                auto at=[&](float q) {return hub*((1-q)*(1-q))+m*(2*q*(1-q))+b*(q*q);};
                V p=at(t), d=unit(at(t2)-at(t-.09f)), end=p+(across*z+d*.60f)*(r*.27f*(1.1f-.6f*t)), n=cross(d,across);
                unsigned q=vertices.size();
                float sway=r*.35f*t;
                add(p-d*(r*.045f),n,mix(low[kind],high[kind],.35f*t),SeaFan,sway,.8f,0,Porous);
                add(p+d*(r*.045f),n,mix(low[kind],high[kind],.35f*t),SeaFan,sway,.8f,0,Porous);
                add(end,n,high[kind],SeaFan,sway,1,.1f,Porous);
                indices.insert(indices.end(),{q,q+1,q+2});
            }
        }
    }

    // --- Putting it together ----------------------------------------------

    enum Kind {Table,Staghorn,Mound,Clump,Leaves,Leather,Crust,Tubes,Barrel,Fan,Whips,Feather};
    // How many of what, how large, on slopes facing up by how much, and in
    // which part of the head's height.
    struct Crop {Kind kind; float count,least,most,upLow,upHigh,from,to;};
    void plant(const Head& f,Kind kind,Seat s,float size) {
        switch(kind) {
            case Table: table(f,s,size); break;
            case Staghorn: staghorn(s,size); break;
            case Mound: mound(f,s,size); break;
            case Clump: clump(s,size); break;
            case Leaves: leaves(s,size); break;
            case Leather: leather(s,size); break;
            case Crust: crust(f,s,size); break;
            case Tubes: tubes(s,size); break;
            case Barrel: barrel(f,s,size); break;
            case Fan: fan(s,size); break;
            case Whips: whips(s,size); break;
            case Feather: feather(s,size); break;
        }
    }
    void grow(const Head& f,V at,float r,float h,const std::vector<Crop>& crops,float amount,float scale) {
        at.y=bed(at.x,at.z);
        for(auto& c:crops) {
            const int want=int(c.count*amount+rnd());
            for(int k=0,tries=0;k<want && tries<want*16;++tries) {
                float a=rnd()<.78f?-pi*.5f+rnd(-1.65f,1.65f):rnd(0,tau), y=h*rnd(c.from,c.to);
                V d=unit(V{cosf(a),rnd(-.10f,.95f)*(c.upLow>.3f?1.6f:.7f),sinf(a)}), from=at+V{0,y,0}+d*(r*2.4f);
                Seat s;
                if(!seat(f,from,neg(d),r*2.5f,s) || s.n.y<c.upLow || s.n.y>c.upHigh || s.open<(c.kind==Crust?.12f:.38f)) continue;
                if(s.p.y<at.y+h*(c.from-.1f) || s.p.y>at.y+h*(c.to+.15f)) continue;
                const float size=scale*lerpf(c.least,c.most,powf(rnd(),1.4f));
                if((c.kind==Mound || c.kind==Crust) && !firm(f,s,size*.85f)) continue;
                if(!seen(f,s,c.kind==Crust?.05f:size)) continue;
                const float room=size*(c.kind==Fan || c.kind==Whips?.30f:c.kind==Tubes || c.kind==Barrel?.42f:c.kind==Feather?.5f:c.kind==Table?.80f:.86f);
                bool free=true;
                for(auto& t:taken) if(length(t.p-s.p)<(t.r+room)*(c.kind==Crust?.80f:.90f)) {free=false; break;}
                if(!free) continue;
                taken.push_back({s.p,room});
                plant(f,c.kind,s,size);
                ++k;
            }
        }
    }
    void finish(float far) {
        indices.insert(indices.end(),stone.begin(),stone.end());
        parts.push_back({far,std::move(indices)});
        indices.clear(); stone.clear();
    }
    void assemble() {
        std::stable_sort(parts.begin(),parts.end(),[](const Part& a,const Part& b) {return a.far<b.far;});
        for(auto& p:parts) indices.insert(indices.end(),p.indices.begin(),p.indices.end());
        parts.clear();
    }
    GLuint pack() {
        Mesh<ReefVertex> out;
        out.vertices.reserve(vertices.size());
        auto byte=[](float f) {return uint8_t(255*sat(f)+.5f);};
        auto turn=[](float f) {return int8_t(lroundf(127*std::clamp(f,-1.f,1.f)));};
        for(auto& v:vertices) out.vertices.push_back({v.p,{turn(v.n.x),turn(v.n.y),turn(v.n.z),0},
            {byte(v.r*.5f),byte(v.g*.5f),byte(v.b*.5f),uint8_t(v.mat)},{byte(v.a0*2),byte(v.a1),byte(v.a2),uint8_t(v.a3)}});
        out.indices=std::move(indices);
        vertices.clear();
        return out.upload();
    }
    void loose(V c,float r) {
        int first=vertices.size();
        boulder(c,{r*rnd(.9f,1.3f),r*rnd(.5f,.8f),r},{1,1,1},ReefRock,rnd,r>.15f?7:4,1.1f,5);
        const float floor=bed(c.x,c.z), tint=rnd(.85f,1.15f);
        for(size_t i=first;i<vertices.size();++i) {
            auto& v=vertices[i];
            v.r=v.g=v.b=tint; v.a0=0; v.a1=sat(.35f+(v.p.y-floor)/r*.6f); v.a2=0; v.a3=Pitted;
        }
        if(r>.12f) world.ellipsoid(c,{r*1.2f,r*.75f,r*1.05f});
    }
    // The sea bed, finest in front of the camera and shaded where rock is near.
    void floor(const std::vector<Head>& heads,float wide,float z0,float z1,int cols,int rows) {
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            float t=i/float(rows), q=2.f*j/cols-1, z=z0+(z1-z0)*powf(t,1.4f), x=wide*(.35f*q+.65f*q*q*q), e=.06f, near=1.2f;
            V p={x,bed(x,z),z}, up=p+V{0,.12f,0};
            for(auto& f:heads) if(up.x>f.lo.x-1 && up.x<f.hi.x+1 && up.z>f.lo.z-1 && up.z<f.hi.z+1) near=std::min(near,f.mass(up));
            add(p,{bed(x-e,z)-bed(x+e,z),2*e,bed(x,z-e)-bed(x,z+e)},{1,1,1},Sand,0,.38f+.62f*ease(near/1.1f+.12f));
        }
    }
};
