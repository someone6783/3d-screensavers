// Offline, seamless maps of water displacement, irradiance and sunlight.
// A bundle of parallel rays travels through a periodic field of small waves.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

constexpr int N=384, oversample=6;
constexpr double tau=6.283185307179586;
struct Wave { int x,y; double dx,dy,offset; };
struct Texel { unsigned char x,y,light,shaft; };

static unsigned char pack(double x) {
    return (unsigned char)std::clamp(int(x*255+.5),0,255);
}

int main(int argc, char **argv) {
    if (argc!=2) return 1;
    std::mt19937 rng(7145);
    auto rand=[&] {return rng()/4294967296.;};
    std::vector<Wave> waves;
    for (int i=0; i<40; ++i) {
        double a=tau*rand(), radius=2.5+rand()*6;
        int x=std::lround(cos(a)*radius), y=std::lround(sin(a)*radius);
        double s=1.28/sqrt(radius);
        waves.push_back({x,y,x*s,y*s,tau*rand()});
    }
    std::vector<double> tx(N*N),ty(N*N),flux(N*N);
    std::vector<Texel> result(N*N);
    for (int i=0; i<N*N; ++i) {
        const double u=(i%N)*tau/N, v=(i/N)*tau/N;
        for (auto w: waves) {
            double f=sin(w.x*u+w.y*v+w.offset);
            tx[i]+=w.dx*f;
            ty[i]+=w.dy*f;
        }
        double ray=0;
        for(int j=0;j<23;++j) {
            double k=3+j*j/4;
            ray+=sin(k*u+(j%3-1)*v+127.3*j)/(1+.037*k);
        }
        result[i]={pack(.5+tx[i]*.019),pack(.5+ty[i]*.019),0,pack(.50+.117*ray)};
    }
    for(int y=0;y<N*oversample;++y) for(int x=0;x<N*oversample;++x) {
        double u=double(x)/oversample, v=double(y)/oversample;
        int x0=int(u), x1=(x0+1)%N, y0=int(v)*N, y1=(y0+N)%(N*N);
        double sx=u-x0, sy=v-int(v);
        auto interp=[&](auto& map) {
            return (map[y0+x0]*(1-sx)+map[y0+x1]*sx)*(1-sy)
                 + (map[y1+x0]*(1-sx)+map[y1+x1]*sx)*sy;
        };
        u+=1.32*interp(tx)+N; v+=1.32*interp(ty)+N;
        x0=int(u)%N; y0=(int(v)%N)*N; x1=(x0+1)%N; y1=(y0+N)%(N*N);
        sx=u-int(u); sy=v-int(v);
        flux[y0+x0]+=(1-sx)*(1-sy);
        flux[y0+x1]+=sx*(1-sy);
        flux[y1+x0]+=(1-sx)*sy;
        flux[y1+x1]+=sx*sy;
    }
    for(int i=0;i<N*N;++i)
        result[i].light=pack(log1p(flux[i]/(oversample*oversample))*.54);
    FILE *f=fopen(argv[1],"wb");
    if(!f) return 1;
    return fwrite(result.data(),sizeof(Texel),result.size(),f)==result.size() && !fclose(f) ? 0:1;
}
