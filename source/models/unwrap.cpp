// C interface over xatlas: positions, normals and faces in, charts out.
#include "xatlas.h"
#include <cstdint>
#include <cstring>
extern "C" int unwrap(const float*p,const float*n,int nv,const uint32_t*f,int nf,int res,int pad,float maxcost,
                      uint32_t*outRef,float*outUV,uint32_t*outFaces,int cap,int*w,int*h){
    xatlas::Atlas*a=xatlas::Create(); xatlas::MeshDecl d;
    d.vertexCount=nv; d.vertexPositionData=p; d.vertexPositionStride=12; d.vertexNormalData=n; d.vertexNormalStride=12;
    d.indexCount=nf*3; d.indexData=f; d.indexFormat=xatlas::IndexFormat::UInt32;
    if(xatlas::AddMesh(a,d)!=xatlas::AddMeshError::Success)return -1;
    xatlas::ChartOptions c; c.maxCost=maxcost; c.normalDeviationWeight=1.f; c.roundnessWeight=.01f; c.straightnessWeight=4; c.normalSeamWeight=1; c.maxIterations=4;
    xatlas::PackOptions k; k.resolution=res; k.padding=pad; k.bilinear=true; k.blockAlign=true; k.bruteForce=false;
    xatlas::Generate(a,c,k); const auto&m=a->meshes[0];
    if((int)m.vertexCount>cap){xatlas::Destroy(a);return -2;}
    for(uint32_t i=0;i<m.vertexCount;i++){outRef[i]=m.vertexArray[i].xref;outUV[i*2]=m.vertexArray[i].uv[0]/a->width;outUV[i*2+1]=m.vertexArray[i].uv[1]/a->height;}
    memcpy(outFaces,m.indexArray,m.indexCount*4);
    *w=a->width|(a->atlasCount<<16); *h=a->height|(a->chartCount<<16); int r=m.vertexCount; xatlas::Destroy(a); return r;
}
