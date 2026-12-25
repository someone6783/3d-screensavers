#pragma once
#include "mesh.hpp"

static void mineralTexture() {
    // Use volume texture coordinates on the reef. This keeps the scale of
    // mineral deposits, pores, and algae the same on all sides of a rock.
    const int n=64;
    std::vector<uint8_t> volume(n*n*n*4);
    for(int z=0;z<n;++z) for(int y=0;y<n;++y) for(int x=0;x<n;++x) {
        auto lattice=[&](int pitch,unsigned seed) {
            int mask=n/pitch-1;
            float u=ease((x%pitch)/float(pitch)),v=ease((y%pitch)/float(pitch)),w=ease((z%pitch)/float(pitch));
            auto plane=[&](int g){
                auto h=[&](int i,int j) {
                    unsigned cell=(((x/pitch+i)&mask)*137+((y/pitch+j)&mask))*73+(g&mask);
                    return noise(cell+seed);
                };
                return (h(0,0)*(1-u)+h(1,0)*u)*(1-v)+(h(0,1)*(1-u)+h(1,1)*u)*v;
            };
            return plane(z/pitch)*(1-w)+plane(z/pitch+1)*w;
        };
        int p=4*((z*n+y)*n+x);
        float fine=noise(p);
        float h=lattice(8,17)*.46f+lattice(4,42)*.28f+lattice(2,25)*.18f+fine*.08f;
        volume[p]=255*sat(1.43f*h-.215f);
        volume[p+1]=255*lattice(4,107);
        volume[p+2]=255*fine;
        volume[p+3]=255*noise(p+4);
    }
    GLuint name;
    glGenTextures(1,&name);
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_3D,name);
    glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,n,n,n,0,GL_RGBA,GL_UNSIGNED_BYTE,volume.data());
    glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_3D);
}
