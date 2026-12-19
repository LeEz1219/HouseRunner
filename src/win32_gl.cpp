// Windows OpenGL entry points.
//
// On Linux the game links libGL.so.1, which exports every core GL function.
// On Windows opengl32.dll exports only OpenGL 1.1; everything newer has to be
// fetched from the installed driver after a context exists. This file gives
// every gl* symbol that platform.hpp and render.cpp declare a definition that
// resolves the real driver function on its first call. All calls happen on
// the render thread after SDL_GL_CreateContext, so lazy resolution is safe.
#ifdef _WIN32
#include "platform.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <string>

extern "C" void* SDL_GL_GetProcAddress(const char*);

// Hybrid-graphics laptops: ask the NVIDIA Optimus and AMD PowerXpress drivers
// to run the game on the discrete GPU, as "Auto" does on Linux.
extern "C" {
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

namespace {
[[noreturn]] void missing(const char* name) {
    std::string message = std::string("The graphics driver does not provide ") + name +
        ".\n\nHouseRunner needs OpenGL 3.3. Install the current driver for your "
        "GPU from NVIDIA, AMD or Intel (the generic Microsoft display driver "
        "only supports OpenGL 1.1).";
    std::fprintf(stderr, "HouseRunner: %s\n", message.c_str());
    SDL_ShowSimpleMessageBox(0x10, "HouseRunner could not start", message.c_str(), nullptr);
    std::exit(1);
}

void* resolve(const char* name) {
    // OpenGL 1.1 functions are real exports of opengl32.dll and forward to the
    // driver. wglGetProcAddress may return NULL or a sentinel for them.
    if (HMODULE gl = GetModuleHandleA("opengl32.dll"))
        if (FARPROC p = GetProcAddress(gl, name)) return reinterpret_cast<void*>(p);
    void* p = SDL_GL_GetProcAddress(name);
    const auto v = reinterpret_cast<std::intptr_t>(p);
    if (v == 0 || v == 1 || v == 2 || v == 3 || v == -1) missing(name);
    return p;
}
}

// APIENTRY is __stdcall on 32-bit Windows and has no effect on x64.
#define HR_GL(ret, name, params, args)                                         \
    extern "C" ret name params {                                               \
        using Fn = ret(APIENTRY*) params;                                      \
        static const Fn fn = reinterpret_cast<Fn>(resolve(#name));             \
        return fn args;                                                        \
    }

HR_GL(const B*, glGetString, (U a), (a))
HR_GL(U, glGetError, (), ())
HR_GL(void, glFinish, (), ())
HR_GL(void, glViewport, (int a, int b, int c, int d), (a, b, c, d))
HR_GL(void, glClearColor, (float a, float b, float c, float d), (a, b, c, d))
HR_GL(void, glClear, (U a), (a))
HR_GL(void, glClearDepth, (double a), (a))
HR_GL(void, glGetIntegerv, (U a, int* b), (a, b))
HR_GL(void, glEnable, (U a), (a))
HR_GL(void, glDisable, (U a), (a))
HR_GL(void, glDepthMask, (B a), (a))
HR_GL(void, glBlendFunc, (U a, U b), (a, b))
HR_GL(void, glDepthFunc, (U a), (a))
HR_GL(void, glColorMask, (B a, B b, B c, B d), (a, b, c, d))
HR_GL(void, glGenBuffers, (int a, U* b), (a, b))
HR_GL(void, glBindBuffer, (U a, U b), (a, b))
HR_GL(void, glBufferData, (U a, std::ptrdiff_t b, const void* c, U d), (a, b, c, d))
HR_GL(void, glGenVertexArrays, (int a, U* b), (a, b))
HR_GL(void, glBindVertexArray, (U a), (a))
HR_GL(void, glEnableVertexAttribArray, (U a), (a))
HR_GL(void, glVertexAttribPointer, (U a, int b, U c, B d, int e, const void* f), (a, b, c, d, e, f))
HR_GL(void, glVertexAttribDivisor, (U a, U b), (a, b))
HR_GL(void, glGenTextures, (int a, U* b), (a, b))
HR_GL(void, glBindTexture, (U a, U b), (a, b))
HR_GL(void, glActiveTexture, (U a), (a))
HR_GL(void, glTexBuffer, (U a, U b, U c), (a, b, c))
HR_GL(void, glTexParameteri, (U a, U b, int c), (a, b, c))
HR_GL(void, glTexImage2D, (U a, int b, int c, int d, int e, int f, U g, U h, const void* i), (a, b, c, d, e, f, g, h, i))
HR_GL(void, glGenerateMipmap, (U a), (a))
HR_GL(void, glGenFramebuffers, (int a, U* b), (a, b))
HR_GL(void, glBindFramebuffer, (U a, U b), (a, b))
HR_GL(void, glFramebufferTexture2D, (U a, U b, U c, U d, int e), (a, b, c, d, e))
HR_GL(void, glDrawBuffers, (int a, const U* b), (a, b))
HR_GL(U, glCheckFramebufferStatus, (U a), (a))
HR_GL(void, glDeleteFramebuffers, (int a, const U* b), (a, b))
HR_GL(void, glDeleteTextures, (int a, const U* b), (a, b))
HR_GL(U, glCreateProgram, (), ())
HR_GL(U, glCreateShader, (U a), (a))
HR_GL(void, glShaderSource, (U a, int b, const char* const* c, const int* d), (a, b, c, d))
HR_GL(void, glCompileShader, (U a), (a))
HR_GL(void, glGetShaderiv, (U a, U b, int* c), (a, b, c))
HR_GL(void, glGetShaderInfoLog, (U a, int b, int* c, char* d), (a, b, c, d))
HR_GL(void, glAttachShader, (U a, U b), (a, b))
HR_GL(void, glDeleteShader, (U a), (a))
HR_GL(void, glLinkProgram, (U a), (a))
HR_GL(void, glGetProgramiv, (U a, U b, int* c), (a, b, c))
HR_GL(void, glGetProgramInfoLog, (U a, int b, int* c, char* d), (a, b, c, d))
HR_GL(void, glUseProgram, (U a), (a))
HR_GL(int, glGetUniformLocation, (U a, const char* b), (a, b))
HR_GL(void, glUniform1f, (int a, float b), (a, b))
HR_GL(void, glUniform1i, (int a, int b), (a, b))
HR_GL(void, glUniform2f, (int a, float b, float c), (a, b, c))
HR_GL(void, glUniform3f, (int a, float b, float c, float d), (a, b, c, d))
HR_GL(void, glUniform3fv, (int a, int b, const float* c), (a, b, c))
HR_GL(void, glUniform4fv, (int a, int b, const float* c), (a, b, c))
HR_GL(void, glUniformMatrix3fv, (int a, int b, B c, const float* d), (a, b, c, d))
HR_GL(void, glDrawArrays, (U a, int b, int c), (a, b, c))
HR_GL(void, glDrawElementsInstanced, (U a, int b, U c, const void* d, int e), (a, b, c, d, e))
HR_GL(void, glMultiDrawElements, (U a, const int* b, U c, const void* const* d, int e), (a, b, c, d, e))
HR_GL(void, glReadPixels, (int a, int b, int c, int d, U e, U f, void* g), (a, b, c, d, e, f, g))
#endif
