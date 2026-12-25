#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "../gl.hpp"

constexpr float pi=3.14159265f, tau=2*pi;
struct V {
    float x,y,z;
    V operator+(V b) const {return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const {return {x-b.x,y-b.y,z-b.z};}
    V operator*(float f) const {return {x*f,y*f,z*f};}
};
inline V mix(V a,V b,float t) {return a+(b-a)*t;}
inline float dot(V a,V b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b) {return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(V a) {return sqrtf(dot(a,a));}
inline V unit(V a) {return a*(1.f/std::max(length(a),1.e-8f));}
inline V ring(float a) {return {cosf(a),0,sinf(a)};}
inline float sat(float f) {return std::clamp(f,0.f,1.f);}
inline float ease(float x) {x=sat(x);return x*x*(3-2*x);}
inline float noise(unsigned x) {
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16;
    return (x>>8)*(1.f/16777216.f);
}

struct Batch {
    int start,count;
    void draw(int copies=1) const {
        glDrawElementsInstanced(GL_TRIANGLES,count,GL_UNSIGNED_INT,
              reinterpret_cast<void*>(start*sizeof(unsigned)),copies);
    }
};

template<class Vertex> struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    void quad(unsigned i, unsigned stride) {
        indices.insert(indices.end(),{i,i+stride,i+1,i+1,i+stride,i+stride+1});
    }
    // Vertices of a parametric surface in (row, column) order.
    void cell(int i,int j,int rows,int cols) {
        if(i<rows && j<cols) quad(vertices.size(),cols+1);
    }
    GLuint upload() {
        GLuint vao,buf[2];
        glGenVertexArrays(1,&vao);
        glBindVertexArray(vao);
        glGenBuffers(2,buf);
        glBindBuffer(GL_ARRAY_BUFFER,buf[0]);
        glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buf[1]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(unsigned),indices.data(),GL_STATIC_DRAW);
        Vertex::layout();
        return vao;
    }
};

static void attrib(int index,int size,int stride,size_t offset,GLenum type=GL_FLOAT) {
    glEnableVertexAttribArray(index);
    glVertexAttribPointer(index,size,type,type==GL_FLOAT?GL_FALSE:GL_TRUE,stride,reinterpret_cast<void*>(offset));
}
