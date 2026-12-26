#pragma once
// Windows only exports OpenGL 1.1. Every later function the scenes call is a
// pointer with the usual name, looked up once a context exists. Regenerate the
// list when a scene starts using a new function: the compiler reports it.
#include <GL/glext.h>

#define GL_FUNCTIONS(X) \
    X(PFNGLACTIVETEXTUREPROC,glActiveTexture) \
    X(PFNGLATTACHSHADERPROC,glAttachShader) \
    X(PFNGLBEGINQUERYPROC,glBeginQuery) \
    X(PFNGLBINDBUFFERPROC,glBindBuffer) \
    X(PFNGLBINDBUFFERBASEPROC,glBindBufferBase) \
    X(PFNGLBINDFRAMEBUFFERPROC,glBindFramebuffer) \
    X(PFNGLBINDRENDERBUFFERPROC,glBindRenderbuffer) \
    X(PFNGLBINDVERTEXARRAYPROC,glBindVertexArray) \
    X(PFNGLBLITFRAMEBUFFERPROC,glBlitFramebuffer) \
    X(PFNGLBUFFERDATAPROC,glBufferData) \
    X(PFNGLBUFFERSUBDATAPROC,glBufferSubData) \
    X(PFNGLCHECKFRAMEBUFFERSTATUSPROC,glCheckFramebufferStatus) \
    X(PFNGLCOMPILESHADERPROC,glCompileShader) \
    X(PFNGLCOMPRESSEDTEXIMAGE2DPROC,glCompressedTexImage2D) \
    X(PFNGLCREATEPROGRAMPROC,glCreateProgram) \
    X(PFNGLCREATESHADERPROC,glCreateShader) \
    X(PFNGLDELETEFRAMEBUFFERSPROC,glDeleteFramebuffers) \
    X(PFNGLDELETEPROGRAMPROC,glDeleteProgram) \
    X(PFNGLDELETERENDERBUFFERSPROC,glDeleteRenderbuffers) \
    X(PFNGLDELETESHADERPROC,glDeleteShader) \
    X(PFNGLDETACHSHADERPROC,glDetachShader) \
    X(PFNGLDRAWARRAYSINSTANCEDPROC,glDrawArraysInstanced) \
    X(PFNGLDRAWELEMENTSINSTANCEDPROC,glDrawElementsInstanced) \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC,glEnableVertexAttribArray) \
    X(PFNGLENDQUERYPROC,glEndQuery) \
    X(PFNGLFRAMEBUFFERRENDERBUFFERPROC,glFramebufferRenderbuffer) \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC,glFramebufferTexture2D) \
    X(PFNGLGENBUFFERSPROC,glGenBuffers) \
    X(PFNGLGENERATEMIPMAPPROC,glGenerateMipmap) \
    X(PFNGLGENFRAMEBUFFERSPROC,glGenFramebuffers) \
    X(PFNGLGENQUERIESPROC,glGenQueries) \
    X(PFNGLGENRENDERBUFFERSPROC,glGenRenderbuffers) \
    X(PFNGLGENVERTEXARRAYSPROC,glGenVertexArrays) \
    X(PFNGLGETATTACHEDSHADERSPROC,glGetAttachedShaders) \
    X(PFNGLGETPROGRAMINFOLOGPROC,glGetProgramInfoLog) \
    X(PFNGLGETPROGRAMIVPROC,glGetProgramiv) \
    X(PFNGLGETQUERYIVPROC,glGetQueryiv) \
    X(PFNGLGETQUERYOBJECTUIVPROC,glGetQueryObjectuiv) \
    X(PFNGLGETSHADERINFOLOGPROC,glGetShaderInfoLog) \
    X(PFNGLGETSHADERIVPROC,glGetShaderiv) \
    X(PFNGLGETSTRINGIPROC,glGetStringi) \
    X(PFNGLGETUNIFORMBLOCKINDEXPROC,glGetUniformBlockIndex) \
    X(PFNGLGETUNIFORMLOCATIONPROC,glGetUniformLocation) \
    X(PFNGLLINKPROGRAMPROC,glLinkProgram) \
    X(PFNGLRENDERBUFFERSTORAGEPROC,glRenderbufferStorage) \
    X(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC,glRenderbufferStorageMultisample) \
    X(PFNGLSHADERSOURCEPROC,glShaderSource) \
    X(PFNGLTEXIMAGE2DMULTISAMPLEPROC,glTexImage2DMultisample) \
    X(PFNGLTEXIMAGE3DPROC,glTexImage3D) \
    X(PFNGLUNIFORM1FPROC,glUniform1f) \
    X(PFNGLUNIFORM1IPROC,glUniform1i) \
    X(PFNGLUNIFORM2FPROC,glUniform2f) \
    X(PFNGLUNIFORM3FPROC,glUniform3f) \
    X(PFNGLUNIFORM3FVPROC,glUniform3fv) \
    X(PFNGLUNIFORM4FPROC,glUniform4f) \
    X(PFNGLUNIFORM4FVPROC,glUniform4fv) \
    X(PFNGLUNIFORMBLOCKBINDINGPROC,glUniformBlockBinding) \
    X(PFNGLUSEPROGRAMPROC,glUseProgram) \
    X(PFNGLVERTEXATTRIBDIVISORPROC,glVertexAttribDivisor) \
    X(PFNGLVERTEXATTRIBPOINTERPROC,glVertexAttribPointer)

#define FISH_GL_DECLARE(type,name) static type name;
GL_FUNCTIONS(FISH_GL_DECLARE)
#undef FISH_GL_DECLARE

// Returns the name of the first missing function, or nullptr.
static const char *loadGL() {
    HMODULE gl=GetModuleHandleA("opengl32.dll");
    auto find=[gl](const char *name)->PROC {
        PROC p=wglGetProcAddress(name);
        // Some drivers return small integers instead of null.
        if(uintptr_t(p)<4 || intptr_t(p)==-1) p=gl?GetProcAddress(gl,name):nullptr;
        return p;
    };
#define FISH_GL_LOAD(type,name) if(!(name=reinterpret_cast<type>(reinterpret_cast<void(*)()>(find(#name))))) return #name;
    GL_FUNCTIONS(FISH_GL_LOAD)
#undef FISH_GL_LOAD
    return nullptr;
}
