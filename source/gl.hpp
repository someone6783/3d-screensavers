#pragma once
#ifndef _WIN32
#include <png.h>
#endif
#include <array>
#include <stdexcept>
#include <cstdint>

extern "C" const unsigned char reef_begin[],reef_end[],fish_begin[],fish_end[],light_begin[];

[[maybe_unused]] static GLuint shaderProgram(const char *vs,const char *fs) {
    GLuint program=glCreateProgram();
    char message[2048];
    GLint ok=0;
    for(GLenum stage:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}) {
        GLuint shader=glCreateShader(stage);
        const char *code=stage==GL_VERTEX_SHADER?vs:fs;
        glShaderSource(shader,1,&code,nullptr);
        glCompileShader(shader);
        glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if(!ok) {
            glGetShaderInfoLog(shader,sizeof(message),nullptr,message);
            throw std::runtime_error(message);
        }
        glAttachShader(program,shader);
        glDeleteShader(shader);
    }
    glLinkProgram(program);
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok) {
        glGetProgramInfoLog(program,sizeof(message),nullptr,message);
        throw std::runtime_error(message);
    }
    GLuint stages[2]; GLsizei count;
    glGetAttachedShaders(program,2,&count,stages);
    for(int i=0;i<count;++i) glDetachShader(program,stages[i]);
    return program;
}

static void texture(unsigned unit,int w,int h,const void *data,bool rgba) {
    GLuint name;
    glGenTextures(1,&name);
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D,name);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,unit==2?GL_REPEAT:GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,unit==2?GL_REPEAT:GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    const bool mips=unit==1 || unit==3;
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mips?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,rgba?GL_RGBA8:GL_RGB8,w,h,0,rgba?GL_RGBA:GL_RGB,GL_UNSIGNED_BYTE,data);
    if(mips) {
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,5);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
}

#ifdef _WIN32
// The Windows front end decodes with the system's own image codecs.
static std::vector<unsigned char> decodePNG(const unsigned char *data,size_t size,bool rgba,unsigned& w,unsigned& h);

[[maybe_unused]] static void pngTexture(unsigned unit,const unsigned char *begin,const unsigned char *end) {
    const bool rgba=unit==1 || unit==3;
    unsigned w=0,h=0;
    std::vector<unsigned char> pixels=decodePNG(begin,uintptr_t(end)-uintptr_t(begin),rgba,w,h);
    if(rgba) {
        for(size_t i=0;i<pixels.size();i+=4)
            for(int j=0;j<3;++j) pixels[i+j]=(pixels[i+j]*pixels[i+3]+127)/255;
    }
    texture(unit,w,h,pixels.data(),rgba);
}
#else
[[maybe_unused]] static void pngTexture(unsigned unit,const unsigned char *begin,const unsigned char *end) {
    png_image png{};
    png.version=PNG_IMAGE_VERSION;
    if(!png_image_begin_read_from_memory(&png,begin,uintptr_t(end)-uintptr_t(begin)))
        throw std::runtime_error(png.message);
    const bool rgba=unit==1 || unit==3;
    png.format=rgba?PNG_FORMAT_RGBA:PNG_FORMAT_RGB;
    std::vector<unsigned char> pixels(PNG_IMAGE_SIZE(png));
    if(!png_image_finish_read(&png,nullptr,pixels.data(),0,nullptr))
        throw std::runtime_error(png.message);
    if(rgba) {
        // Premultiply before downsampling to keep the transparent fin edges clean.
        for(size_t i=0;i<pixels.size();i+=4)
            for(int j=0;j<3;++j) pixels[i+j]=(pixels[i+j]*pixels[i+3]+127)/255;
    }
    texture(unit,png.width,png.height,pixels.data(),rgba);
}
#endif

