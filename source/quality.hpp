#pragma once
// How much work to spend on the picture. Every scene follows the same four
// settings, chosen before it is built. Pace still lowers the resolution when a
// graphics card can't keep up with the one chosen.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

struct Quality {
    const char* name;
    int samples;      // of each pixel, for smooth outlines
    float resolution; // the largest share of the window's width and height drawn
    float nearer;     // how much nearer a fish must come to be drawn in full
    float shadow;     // size of the shadow maps
    int shafts;       // light shafts are worked out once for this many pixels across
    float march;      // steps along each shaft
    int bloom;        // levels of glow around bright things
    float slopes;     // anisotropic filtering of textures
    bool scans;       // fish modelled from photographs, where there are some
};
inline constexpr Quality qualities[]={
    {"efficient",1,.70f,2.4f,.5f,6,.6f,5,2,false},
    {"balanced",2,1,1,1,4,1,7,8,false},
    {"realistic",2,1,.8f,1,4,1,7,8,true},
    {"ultra",4,1,.4f,1.5f,3,1.5f,7,16,true},
};
constexpr int qualityCount=int(sizeof(qualities)/sizeof(*qualities));
enum {Efficient,Balanced,Realistic,Ultra};
inline int quality=Realistic;
inline const Quality& detail() {return qualities[quality];}

// Efficient, or a number from 1 to 4. Returns -1 for anything else.
inline int qualityNamed(const char* text) {
    for(int i=0;i<qualityCount;++i) {
        const char digit[2]={char('1'+i),0};
        if(!strcmp(text,qualities[i].name) || !strcmp(text,digit)) return i;
    }
    return -1;
}

// The choice made in the settings window, for hosts that start a scene without
// saying: the line "quality = ..." of the helper's file.
inline int savedQuality() {
#ifndef _WIN32
    std::string path;
    if(const char* c=getenv("XDG_CONFIG_HOME"); c && *c) path=c;
    else if(const char* h=getenv("HOME")) path=std::string(h)+"/.config";
    path+="/fish-screensaver/screensaver.conf";
    if(FILE* f=fopen(path.c_str(),"r")) {
        char line[256],word[32];
        int found=-1;
        while(fgets(line,sizeof line,f))
            if(sscanf(line," quality = %31[a-z]",word)==1 || sscanf(line," quality=%31[a-z]",word)==1) found=qualityNamed(word);
        fclose(f);
        if(found>=0) return found;
    }
#endif
    return quality;
}
