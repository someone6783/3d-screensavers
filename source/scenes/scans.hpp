#pragma once
// Fish modelled from photographs of real ones. models/bake.py makes these files
// from openly licensed scans (CREDITS.md lists them) and they are built
// into the program. A file holds four levels of detail, already laid along the
// fish frame with the snout at s=0 and the tip of the tail at s=1, the part of
// the fish each vertex belongs to, and two block-compressed textures: the whole
// skin for the nearer two, and for the others the fish seen from its side.
// A separate file adds the closest mesh, colour and surface normals on Ultra.
#include "engine.hpp"

#ifdef _WIN32
#define SCAN_SECTION ".section .rdata,\"dr\"\n"
#else
#define SCAN_SECTION ".section .rodata\n"
#endif
#define SCAN(id,file) \
    asm(SCAN_SECTION ".global scan_" #id "\n.balign 16\nscan_" #id ":\n.incbin \"models/baked/" file ".scan\"\n.incbin \"models/baked/" file ".ultra.scan\"\n.text\n"); \
    extern "C" const unsigned char scan_##id[];

struct ScanFile {
    struct Vertex {int16_t p[3]; uint16_t uv[2]; int16_t ray[3]; int8_t n[3]; uint8_t part,flex,pad[3];};
    static_assert(sizeof(Vertex)==24);
    struct Level {const Vertex* vertices; const uint16_t* indices; uint32_t points,corners;};
    static constexpr int levels=4;
    Level level[levels]{};
    uint32_t size=0;     // of the texture, in texels
    float eye[3]{};      // s, y and radius
    float low[3]{},high[3]{};
    static constexpr uint32_t sideSize=256;
    const unsigned char* texels=nullptr;
    const unsigned char* side=nullptr;
    Level close{};
    uint32_t skinSize=0,normalSize=0;
    float pupil=0;
    const unsigned char *skin=nullptr,*normal=nullptr;
    static size_t bytes(uint32_t w) {
        size_t n=0;
        for(;w>=4 && w%4==0;w/=2) n+=size_t(w/4)*(w/4)*8;
        return n;
    }
    explicit ScanFile(const unsigned char* at) {
        auto read=[&](void* to,size_t n) {memcpy(to,at,n); at+=n;};
        char magic[4]; uint32_t version,held;
        read(magic,4); read(&version,4); read(&held,4); read(&size,4);
        if(memcmp(magic,"SCAN",4) || version!=3 || held!=levels) throw std::runtime_error("Unknown fish model.");
        read(eye,12); read(low,12); read(high,12);
        for(auto& l:level) {read(&l.points,4); read(&l.corners,4);}
        auto mesh=[&](Level& l) {
            l.vertices=reinterpret_cast<const Vertex*>(at); at+=l.points*sizeof(Vertex);
            l.indices=reinterpret_cast<const uint16_t*>(at); at+=(l.corners*2+3)/4*4;
        };
        for(auto& l:level) mesh(l);
        texels=at;
        side=at+bytes(size);
        if(quality==Ultra) {
            at=side+bytes(sideSize);
            read(magic,4);
            if(memcmp(magic,"FIN1",4)) throw std::runtime_error("Unknown close fish model.");
            read(&close.points,4); read(&close.corners,4);
            read(&skinSize,4); read(&normalSize,4); read(&pupil,4);
            mesh(close);
            skin=at;
            normal=at+bytes(skinSize);
        }
    }
    // The skin, as stored where the card reads block compression, or unpacked.
    GLuint texture(unsigned unit,const unsigned char* at,uint32_t size,bool bc5=false) const {
        // RGTC is part of OpenGL 3.3. Some drivers omit S3TC.
        bool packed=bc5;
        GLint count=0;
        glGetIntegerv(GL_NUM_EXTENSIONS,&count);
        for(int i=0;i<count && !packed;++i) {
            auto name=reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,i));
            packed=!strcmp(name,"GL_EXT_texture_compression_s3tc") || !strcmp(name,"GL_EXT_texture_compression_dxt1");
        }
        GLuint t;
        glGenTextures(1,&t);
        glActiveTexture(GL_TEXTURE0+unit);
        glBindTexture(GL_TEXTURE_2D,t);
        int last=0;
        for(uint32_t w=size;w>=4 && w%4==0;w/=2,++last) {
            const size_t bytes=size_t(w/4)*(w/4)*(bc5?16:8);
            if(packed) glCompressedTexImage2D(GL_TEXTURE_2D,last,bc5?GL_COMPRESSED_RG_RGTC2:0x83F0 /*DXT1*/,w,w,0,GLsizei(bytes),at);
            else {
                auto plain=unpack(at,w);
                glTexImage2D(GL_TEXTURE_2D,last,GL_RGBA8,w,w,0,GL_RGBA,GL_UNSIGNED_BYTE,plain.data());
            }
            at+=bytes;
        }
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,last-1);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        filterSlopes();
        return t;
    }
    static std::vector<uint8_t> unpack(const unsigned char* at,int w) {
        std::vector<uint8_t> out(size_t(w)*w*4);
        for(int by=0;by<w;by+=4) for(int bx=0;bx<w;bx+=4,at+=8) {
            const unsigned a=at[0]|at[1]<<8, b=at[2]|at[3]<<8, bits=at[4]|at[5]<<8|at[6]<<16|unsigned(at[7])<<24;
            int c[4][3];
            const unsigned ends[2]={a,b};
            for(int k=0;k<2;++k) {
                c[k][0]=int((ends[k]>>11)*255/31); c[k][1]=int((ends[k]>>5&63)*255/63); c[k][2]=int((ends[k]&31)*255/31);
            }
            for(int i=0;i<3;++i) {
                c[2][i]=a>b?(2*c[0][i]+c[1][i])/3:(c[0][i]+c[1][i])/2;
                c[3][i]=a>b?(c[0][i]+2*c[1][i])/3:0;
            }
            for(int i=0;i<16;++i) {
                uint8_t* q=&out[(size_t(by+i/4)*w+bx+i%4)*4];
                const int* pick=c[bits>>(2*i)&3];
                q[0]=uint8_t(pick[0]); q[1]=uint8_t(pick[1]); q[2]=uint8_t(pick[2]); q[3]=255;
            }
        }
        return out;
    }
};

// How the skin in a scan takes the light. The photographs only hold its colour.
struct ScanLook {
    float gain=1;      // brightness of the photographs
    float silver=.25f; // how mirror-like the pale skin is
    float rough=.36f;
    float irid=.12f;   // sheen that shifts with the angle
    float clear=.5f;   // light through the fins
    V tint{1,1,1};
    float size=1;      // against the drawn fish whose place it takes
    float vivid=1.3f;  // strength of the colours, which fade once a fish is out of the water
    ScanLook& live(float light,float colour,V hue={1,1,1}) {gain=light; vivid=colour; tint=hue; return *this;}
    // Bright, mirror-sided fish of open water, and rough-skinned ones of the bottom.
    static ScanLook silvery() {return {1,.6f,.27f,.22f,.4f};}
    static ScanLook matt() {return {1,.12f,.46f,.04f,.5f};}
};
