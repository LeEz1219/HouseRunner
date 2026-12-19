#pragma once
// 64-bit SDL2 and desktop OpenGL ABI subset for Linux, Win64 and macOS.
// Windows resolves GL symbols through the driver after creating the context.
#include <cstdint>
#include <cstddef>
using U=unsigned;
using B=unsigned char;
struct Window;
struct alignas(8) Event {
 U type,time,window;
 union {
  struct { B id,pad[3]; int a,b; } win;
  struct { B state,repeat,pad[2]; int scan,key; unsigned short mod; } key;
  struct { U which,buttons; int x,y,dx,dy; } motion;
  struct { U which; B id,state,clicks,pad; int x,y; } button;
  struct { U which; int x,y; U flipped; } wheel;
  char text[32];
  char storage[44];
 };
};
static_assert(sizeof(Event)==56);
struct SoundSpec {
 int hz; unsigned short fmt; B channels,silence; unsigned short samples,pad;
 U size; void (*callback)(void*,B*,int); void* user;
};
static_assert(sizeof(void*)==8 && sizeof(SoundSpec)==32);
extern "C" {
void SDL_SetMainReady();
int SDL_ShowSimpleMessageBox(U,const char*,const char*,Window*);
int SDL_Init(U); int SDL_InitSubSystem(U);void SDL_Quit();const char* SDL_GetError();
Window* SDL_CreateWindow(const char*,int,int,int,int,U);
int SDL_GetWindowDisplayIndex(Window*);int SDL_GetDisplayUsableBounds(int,int*);
U SDL_GetMouseState(int*,int*);
void SDL_SetWindowSize(Window*,int,int);void SDL_SetWindowPosition(Window*,int,int);
void SDL_GetWindowSize(Window*,int*,int*); void SDL_DestroyWindow(Window*);
U SDL_GetWindowFlags(Window*);int SDL_GL_GetSwapInterval();
int SDL_SetWindowFullscreen(Window*,U); int SDL_SetRelativeMouseMode(int);
int SDL_PollEvent(Event*);const B* SDL_GetKeyboardState(int*);
void SDL_StartTextInput();void SDL_StopTextInput();
int SDL_GL_SetAttribute(int,int);void* SDL_GL_CreateContext(Window*);
int SDL_GL_SetSwapInterval(int);void SDL_GL_DeleteContext(void*);void SDL_GL_SwapWindow(Window*);
void SDL_GL_GetDrawableSize(Window*,int*,int*);void SDL_Delay(U);
U SDL_OpenAudioDevice(const char*,int,const SoundSpec*,SoundSpec*,int);
void SDL_PauseAudioDevice(U,int);void SDL_CloseAudioDevice(U);
const B* glGetString(U);U glGetError();void glFinish();
void glViewport(int,int,int,int);void glClearColor(float,float,float,float);void glClear(U);
void glEnable(U);void glDisable(U);void glDepthMask(B);void glBlendFunc(U,U);
void glDepthFunc(U);void glColorMask(B,B,B,B);
void glGenBuffers(int,U*);void glBindBuffer(U,U);void glBufferData(U,std::ptrdiff_t,const void*,U);
void glGenVertexArrays(int,U*);void glBindVertexArray(U);
void glEnableVertexAttribArray(U);void glVertexAttribPointer(U,int,U,B,int,const void*);void glVertexAttribDivisor(U,U);
void glGenTextures(int,U*);void glBindTexture(U,U);void glActiveTexture(U);
void glTexBuffer(U,U,U);
void glTexParameteri(U,U,int);void glTexImage2D(U,int,int,int,int,int,U,U,const void*);void glGenerateMipmap(U);
void glGenFramebuffers(int,U*);void glBindFramebuffer(U,U);void glFramebufferTexture2D(U,U,U,U,int);
void glDrawBuffers(int,const U*);U glCheckFramebufferStatus(U);void glDeleteFramebuffers(int,const U*);void glDeleteTextures(int,const U*);
U glCreateProgram();U glCreateShader(U);void glShaderSource(U,int,const char*const*,const int*);
void glCompileShader(U);void glGetShaderiv(U,U,int*);void glGetShaderInfoLog(U,int,int*,char*);
void glAttachShader(U,U);void glDeleteShader(U);void glLinkProgram(U);void glGetProgramiv(U,U,int*);
void glGetProgramInfoLog(U,int,int*,char*);void glUseProgram(U);
int glGetUniformLocation(U,const char*);void glUniform1f(int,float);void glUniform1i(int,int);
void glUniform2f(int,float,float);void glUniform3f(int,float,float,float);void glUniform3fv(int,int,const float*);
void glUniform4fv(int,int,const float*);void glUniformMatrix3fv(int,int,B,const float*);
void glDrawArrays(U,int,int);void glDrawElementsInstanced(U,int,U,const void*,int);
void glMultiDrawElements(U,const int*,U,const void*const*,int);
void glReadPixels(int,int,int,int,U,U,void*);
}
namespace GL {
constexpr U Tri=4,Tex=0x0de1,Tex0=0x84c0,RGBA=0x1908,RGBA8=0x8058,Depth=0x1902,Depth24=0x81a6,
 Byte=0x1400,UByte=0x1401,UShort=0x1403,UInt=0x1405,Float=0x1406,
 Frame=0x8d40,Color0=0x8ce0,DepthAttachment=0x8d00,Complete=0x8cd5,
 Array=0x8892,Elements=0x8893,Static=0x88e4,Stream=0x88e0,
 Blend=0xbe2,Test=0xb71,Cull=0xb44,SrcAlpha=0x302,OneMinus=0x303,
 Linear=0x2601,Nearest=0x2600,Clamp=0x812f,Repeat=0x2901,MipLinear=0x2703;
}
