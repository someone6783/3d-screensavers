#pragma once
// A tropical sea bed for the scenes that need one: sand, reef rock, corals,
// sponges and sea fans, plus old timber and iron for things that sank. One
// shader covers it all. Everything solid is also entered in a World, so fish
// go round it.
#include "water.hpp"

// Materials
enum Ground { Sand=0, ReefRock=1, StonyCoral=2, Sponge=3, SeaFan=4, Timber=5, Iron=6 };

constexpr auto coralVS=R"glsl(
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColor;
layout(location=3) in vec4 aParam; // sway, along, across, seed
out vec3 vWorld,vNormal,vColor;
out vec4 vParam;
flat out int vMat;
void main() {
    vec3 p=aPos;
    if(aParam.x>0.) {
        float t=TIME, ph=aParam.w;
        vec2 s=vec2(sin(t*.55+p.x*.25+ph*.3)+.35*sin(t*1.3+ph),.6*sin(t*.47+p.z*.3+ph*.5));
        p.xz+=s*aParam.x*aParam.x;
    }
    vWorld=p; vNormal=aNormal; vColor=aColor.rgb; vParam=aParam; vMat=int(aColor.w+.5);
#ifdef SHADOW_PASS
    gl_Position=lightMat*vec4(p,1.);
#else
    gl_Position=viewProj*vec4(p,1.);
#endif
}
)glsl";

constexpr auto coralFS=R"glsl(
in vec3 vWorld,vNormal,vColor;
in vec4 vParam;
flat in int vMat;
#if defined(SHADOW_PASS) || defined(DEPTH_PASS)
void main() {}
#else
out vec4 fragColor;
// The noise volume holds three octaves in its channels (blue, red, green), so
// one lookup does for an fbm. Turning the lattice hides its grain.
const mat3 ROT=mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
float two(vec3 p) {vec2 t=texture(noiseTex,ROT*p*2.).rg; return t.x*.667+t.y*.333;}
float three(vec3 p) {vec3 t=texture(noiseTex,ROT*p*4.).brg; return dot(t,vec3(.571,.286,.143));}
// Relief from a height function's change across the pixel's surroundings.
float bumps(vec3 p) {
    float ridge=1.-abs(two(p*.33)*2.-1.);
    return ridge*ridge*.10+two(p*1.3+.2)*.034+texture(noiseTex,ROT*p*5.7).b*.016;
}
vec3 relief(vec3 p,vec3 n,float amount,out float h) {
    const float e=.012;
    const vec3 k1=vec3(1,-1,-1),k2=vec3(-1,-1,1),k3=vec3(-1,1,-1),k4=vec3(1,1,1);
    float h1=bumps(p+k1*e),h2=bumps(p+k2*e),h3=bumps(p+k3*e),h4=bumps(p+k4*e);
    vec3 g=(k1*h1+k2*h2+k3*h3+k4*h4)/(4.*e);
    h=(h1+h2+h3+h4)*.25;
    return normalize(n-(g-n*dot(g,n))*amount);
}
// What has settled on a hard surface: colour, and how much of it there is.
vec4 crust(vec3 p,vec3 n) {
    float big=three(p*.23+3.1), mid=two(p*.55+7.7), fine=texture(noiseTex,ROT*p*2.3+.4).b;
    float a=smoothstep(.50,.60,big+(mid-.5)*.9);
    vec3 c=vec3(.52,.27,.33)*(.7+.6*fine);
    float turf=smoothstep(.1,.8,n.y)*smoothstep(.42,.6,mid+(fine-.5)*.4)*(1.-a);
    c=mix(c,mix(vec3(.17,.21,.07),vec3(.36,.24,.10),fine),turf);
    a=max(a,turf*.85);
    float patchy=two(p*.47+9.1)+(fine-.5)*.10, s=smoothstep(.655,.68,patchy);
    float hue=texture(noiseTex,p*.09+.3).b;
    vec3 sc=hue<.42?vec3(.95,.38,.05):hue<.56?vec3(.88,.62,.10):vec3(.44,.13,.24);
    c=mix(c,sc*(.75+.4*fine),s);
    return vec4(c,max(a,s));
}
vec3 sand(vec3 p,inout vec3 n) {
    float w=texture(noiseTex,p*.21).r, fine=texture(noiseTex,p*5.3).b;
    float wave=dot(p.xz,vec2(.5,.87))*7.+w*10.;
    float ripple=sin(wave+.5*sin(wave));
    float calm=smoothstep(18.,6.,distance(p,camPos.xyz));
    n=normalize(n+(vec3(.5,0.,.87)*cos(wave)*.16+(vec3(fine,.5,w)-.5)*.12)*calm);
    vec3 c=vec3(.74,.67,.53)*(.80+.25*w)*(.93+.07*ripple);
    return c*(.86+.28*fine);
}
void main() {
    vec3 n=normalize(vNormal), v=normalize(camPos.xyz-vWorld), L=sunDir.xyz, albedo;
    float rough=.7, trans=0., spec=.04;
    int m=vMat;
    float away=distance(vWorld,camPos.xyz);
    if(m==0) albedo=sand(vWorld,n);
    else if(m==1) {
        float h=.08;
        if(away<14.) {float g; n=relief(vWorld,n,1.-smoothstep(9.,14.,away),g); h=mix(g,h,smoothstep(9.,14.,away));}
        vec4 c=crust(vWorld,n);
        albedo=mix(vec3(.34,.31,.26)*(.7+.5*three(vWorld*.8)),c.rgb,c.a);
        albedo*=.55+.45*smoothstep(.02,.07,h);
    } else if(m==2) {
        // Stony coral: ridged like a brain, or pitted with polyps.
        float f=texture(noiseTex,ROT*vWorld*1.6+vParam.w).r, near=1.-smoothstep(4.,9.,away);
        if(vParam.w<.45) {
            float maze=abs(sin(f*34.+vParam.w*9.));
            albedo=vColor*mix(.82,.5+.7*maze,near);
        } else {
            vec4 q=texture(noiseTex,vWorld*13.);
            albedo=vColor*mix(1.,.62+.76*q.b,near);
            n=normalize(n+(q.brg-.5)*.55*near);
        }
        albedo*=.55+.6*smoothstep(-.6,.9,n.y);
        albedo=mix(albedo,min(vColor*1.6+.1,vec3(1.)),smoothstep(.75,1.,vParam.y)*step(.0001,vParam.z)*.6);
        rough=.62;
    } else if(m==3) {
        vec4 q=texture(noiseTex,vWorld*7.);
        albedo=vColor*(.65+.65*q.b);
        n=normalize(n+(q.rbg-.5)*.5);
        trans=.25; rough=.8;
    } else if(m==4) {
        if(dot(n,v)<0.) n=-n;
        albedo=vColor*(.8+.4*texture(noiseTex,vWorld*9.).b);
        trans=.6; rough=.75;
    } else if(m==5) {
        // Timber, long under water: grain along it, worm holes, soft edges.
        vec4 g=texture(noiseTex,vec3(vParam.y*.35,vParam.z*3.7,vParam.w));
        float grain=smoothstep(.25,.75,g.g*.6+g.r*.4);
        albedo=mix(vec3(.10,.066,.038),vec3(.40,.28,.165),grain)*(.75+.5*g.b);
        if(away<9.) {
            float hole=smoothstep(.76,.82,texture(noiseTex,ROT*vWorld*6.2).g);
            albedo*=1.-.8*hole*(1.-smoothstep(5.,9.,away));
        }
        n=normalize(n+(vec3(g.g,g.r,g.b)-.5)*.5);
        vec4 c=crust(vWorld,n);
        albedo=mix(albedo,c.rgb,c.a*.55);
        // Fine sediment lies on whatever faces up.
        albedo=mix(albedo,vec3(.5,.47,.36),smoothstep(.55,1.,n.y)*.35);
        rough=.85;
    } else {
        float g=three(vWorld*1.7);
        albedo=mix(vec3(.10,.045,.025),vec3(.36,.15,.05),g);
        n=normalize(n+(texture(noiseTex,vWorld*5.).rgb-.5)*.5);
        vec4 c=crust(vWorld,n);
        albedo=mix(albedo,c.rgb,c.a*.8);
        rough=.8;
    }
    float ndl=dot(n,L);
    float sh=shadowAt(vWorld,.0006+.0014*(1.-abs(ndl)));
    vec3 sun=sunLight(vWorld)*sh;
    vec3 col=albedo*(sun*max(ndl,0.)+ambientLight(n,vWorld));
    col+=albedo*trans*(sun*max(-ndl,0.)*1.2+ambientLight(-n,vWorld)*.3);
    vec3 h=normalize(L+v);
    float a=rough*rough, a2=a*a, nh=max(dot(n,h),0.);
    float D=min(a2/(PI*pow(nh*nh*(a2-1.)+1.,2.)),40.);
    float fr=spec+(1.-spec)*pow(1.-max(dot(n,v),0.),5.);
    col+=sun*D*fr*max(ndl,0.)*.25;
    col+=envRadiance(reflect(-v,n),vWorld)*fr*.35*(1.-a);
    fragColor=vec4(fog(col,vWorld),1.);
}
#endif
)glsl";

inline float valueNoise(float x,float z,unsigned seed) {
    int i=int(floorf(x)), j=int(floorf(z));
    float fx=x-i, fz=z-j;
    auto h=[&](int a,int b) {return noise(unsigned(a)*73856093u^unsigned(b)*19349663u^seed);};
    float u=fx*fx*(3-2*fx), v=fz*fz*(3-2*fz);
    return lerpf(lerpf(h(i,j),h(i+1,j),u),lerpf(h(i,j+1),h(i+1,j+1),u),v);
}

struct Garden: PropMesh {
    Random rnd;
    World& world;
    explicit Garden(World& w,unsigned seed):rnd(seed),world(w) {}

    template<class F> void terrain(F height,float x0,float x1,float z0,float z1,int cols,int rows) {
        for(int i=0;i<=rows;++i) for(int j=0;j<=cols;++j) {
            cell(i,j,rows,cols);
            // Closer rows near the camera, which looks along +z.
            float t=i/float(rows), z=z0+(z1-z0)*powf(t,1.4f), x=x0+(x1-x0)*j/cols, e=.06f;
            V n=unit({height(x-e,z)-height(x+e,z),2*e,height(x,z-e)-height(x,z+e)});
            add({x,height(x,z),z},n,{1,1,1},Sand);
        }
    }
    // A solid of revolution about an axis, from a profile of radius and height.
    void lathe(V at,V axis,const std::vector<std::array<float,2>>& profile,int sides,V color,float mat,
               float wobble=0,float seed=0,float sway=0) {
        V u=unit(cross(axis,fabsf(axis.y)<.9f?V{0,1,0}:V{1,0,0})), w=cross(axis,u);
        const int rows=int(profile.size())-1;
        float ph=rnd(0,tau), ph2=rnd(0,tau), total=0, along=0;
        for(int i=0;i<rows;++i) total+=hypotf(profile[i+1][0]-profile[i][0],profile[i+1][1]-profile[i][1]);
        for(int i=0;i<=rows;++i) {
            auto &p=profile[i], &a=profile[std::max(0,i-1)], &b=profile[std::min(rows,i+1)];
            if(i) along+=hypotf(p[0]-a[0],p[1]-a[1]);
            float dr=b[0]-a[0], dy=b[1]-a[1];
            for(int j=0;j<=sides;++j) {
                cell(i,j,rows,sides);
                float g=tau*j/sides, k=1+wobble*(sinf(g*3+ph)*.5f+sinf(g*5+ph2)*.3f+sinf(g*2+ph2)*.4f);
                V radial=u*cosf(g)+w*sinf(g);
                add(at+radial*(p[0]*k)+axis*p[1],radial*dy-axis*dr,color,mat,sway*std::max(0.f,p[1]),
                    std::min(.74f,along/total),j/float(sides),seed);
            }
        }
    }
    void rock(V c,V r,bool feature=false) {
        int first=vertices.size();
        boulder(c,r,{1,1,1},ReefRock,rnd,r.x>1?22:13,.8f,6+int(rnd()*4));
        for(size_t i=first;i<vertices.size();++i) vertices[i].a0=0;
        world.ellipsoid(c,r*1.1f);
        if(feature) world.features.push_back({c+V{0,r.y*.3f,0},std::max(r.x,r.z)*1.08f,r.y*.6f});
    }
    V coralColor() {
        const V colors[]={{.62f,.45f,.20f},{.36f,.50f,.22f},{.45f,.27f,.55f},{.85f,.42f,.42f},{.78f,.66f,.46f},{.42f,.44f,.34f}};
        return colors[std::min(5,int(rnd()*6))]*rnd(.8f,1.15f);
    }
    // out: which way the surface it grows on faces.
    void lump(V p,float r,V out={0,1,0}) {
        int first=vertices.size();
        p=p+out*(r*.22f);
        boulder(p,{r,r*rnd(.6f,.85f),r*rnd(.85f,1.1f)},coralColor(),StonyCoral,rnd,r>.3f?14:9,.45f);
        float seed=rnd();
        for(size_t i=first;i<vertices.size();++i) {vertices[i].a0=0; vertices[i].a1=0; vertices[i].a2=0; vertices[i].a3=seed;}
        if(r>.14f) world.ball(p,r*.9f);
    }
    void table(V p,float r,float h) {
        V c=coralColor(), axis=unit(V{rnd(-.18f,.18f),1,rnd(-.18f,.18f)});
        lathe(p,axis,{{r*.13f,-.1f},{r*.09f,h*.45f},{r*.2f,h*.8f},{r*.62f,h*.95f},{r,h+.03f},{r*.985f,h+.06f},{r*.7f,h+.055f},{r*.3f,h+.03f},{.0f,h+.03f}},
              26,c,StonyCoral,.16f,rnd(.5f,1.f));
        V top=p+axis*h;
        world.shape(top-V{r,.12f,r},top+V{r,.12f,r},[&](V q) {
            V d=q-top; float y=dot(d,axis), f=length(d-axis*y)-r;
            return std::max(f,fabsf(y)-.08f);
        });
    }
    void staghorn(V p,float r) {
        V c=coralColor();
        float seed=rnd(.5f,1.f);
        int n=16+int(r*20);
        for(int k=0;k<n;++k) {
            float a=k*2.39996f, out=sqrtf((k+.5f)/n), l=r*rnd(.7f,1.05f);
            V d=unit(V{cosf(a)*out*1.2f,1.15f-out*.6f,sinf(a)*out*1.2f}), foot=p+V{cosf(a),0,sinf(a)}*(r*.35f*out);
            V tip=foot+d*l+V{0,l*.15f,0};
            tube(foot,foot+d*(l*.5f),tip,[&](float t){return .028f*(1-.45f*t)*(.6f+r);},4,5,c,StonyCoral,0,0,seed);
            for(int b=0;b<2;++b) {
                V s=foot+d*(l*rnd(.4f,.7f)), e=unit(d+V{rnd(-.8f,.8f),rnd(.1f,.7f),rnd(-.8f,.8f)});
                tube(s,s+e*(l*.2f),s+e*(l*rnd(.3f,.45f)),[&](float t){return .02f*(1-.45f*t)*(.6f+r);},3,4,c,StonyCoral,0,0,seed);
            }
        }
        world.ellipsoid(p+V{0,r*.5f,0},{r*.9f,r*.7f,r*.9f});
    }
    void sponge(V p,float h) {
        const V colors[]={{.85f,.30f,.06f},{.55f,.22f,.62f},{.90f,.68f,.12f},{.75f,.16f,.20f}};
        V c=colors[std::min(3,int(rnd()*4))];
        int n=2+int(rnd()*4);
        for(int k=0;k<n;++k) {
            float a=rnd(0,tau), l=h*rnd(.55f,1.f), r=l*rnd(.13f,.19f);
            V axis=unit(V{cosf(a)*.28f,1,sinf(a)*.28f}), foot=p+V{cosf(a)*r*1.2f,-.03f,sinf(a)*r*1.2f};
            lathe(foot,axis,{{r*.7f,0},{r*.95f,l*.4f},{r*1.05f,l*.85f},{r*1.02f,l},{r*.8f,l*1.01f},{r*.66f,l*.9f},{r*.5f,l*.5f}},12,c,Sponge,.05f,rnd());
            if(l>.3f) world.capsule(foot,foot+axis*l,r,r);
        }
    }
private:
    void twig(V p,V dir,V side,float len,float r,float base,float size,int depth,V color,float seed) {
        V e=p+dir*len;
        auto sway=[&](V q) {return std::max(0.f,q.y-base)/size*.28f*sqrtf(size);};
        tube(p,mix(p,e,.5f)+side*(len*rnd(-.12f,.12f)),e,[&](float t){return r*(1-.3f*t);},2,3,color,SeaFan,sway(p),sway(e),seed);
        if(!depth) return;
        int n=depth>3?3:2;
        for(int k=0;k<n;++k) {
            float a=(n==3?(k-1)*.62f:(k?.42f:-.42f))+rnd(-.16f,.16f);
            V d=unit(dir*cosf(a)+side*sinf(a)+V{0,.12f,0});
            twig(e,d,unit(cross(cross(d,side),d)),len*rnd(.72f,.9f),r*.72f,base,size,depth-1,color,seed);
        }
    }
public:
    // A sea fan spreads in one plane, across the current.
    void fan(V p,float size,V side) {
        const V colors[]={{.60f,.18f,.50f},{.85f,.30f,.12f},{.85f,.62f,.16f},{.70f,.10f,.18f}};
        V c=colors[std::min(3,int(rnd()*4))];
        twig(p-V{0,.04f,0},unit(V{side.x*.1f,1,side.z*.1f}),side,size*.24f,size*.022f,p.y,size,5,c,rnd());
    }
    void whips(V p,float h) {
        V c=rnd()<.5f?V{.80f,.34f,.10f}:V{.70f,.62f,.30f};
        int n=4+int(rnd()*6);
        float seed=rnd();
        for(int k=0;k<n;++k) {
            V d={rnd(-.35f,.35f),1,rnd(-.35f,.35f)};
            float l=h*rnd(.6f,1.f);
            tube(p,p+d*(l*.5f)+V{rnd(-.1f,.1f),0,rnd(-.1f,.1f)},p+d*l+V{rnd(-.2f,.2f),0,rnd(-.2f,.2f)},
                 [](float t){return .013f*(1-.5f*t);},7,4,c,SeaFan,0,l*.35f,seed);
        }
    }
    // Something suited to the size of the place.
    void settle(V p,float size,V side) {
        float k=rnd();
        if(k<.26f) lump(p,size*rnd(.25f,.55f));
        else if(k<.44f) staghorn(p,size*rnd(.35f,.6f));
        else if(k<.62f) sponge(p,size*rnd(.5f,.95f));
        else if(k<.82f) fan(p,size*rnd(.8f,1.5f),side);
        else if(k<.92f) whips(p,size*rnd(.8f,1.4f));
        else table(p,size*rnd(.5f,.9f),size*rnd(.3f,.5f));
    }
};
