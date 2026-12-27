#pragma once
#ifdef HR_SIMULATION
#error "The simulation must not depend on SDL"
#endif
// The SDL2 types and values this game uses, written by hand so that a build
// needs only the runtime library. platform.hpp declares the functions.
// tests/platform_test.cpp compares everything here with the real headers.
#include <cstddef>
#include <cstdint>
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

// Physical key positions, as SDL numbers them. Settings store one of these,
// or a Mouse code, for every action.
namespace Key {
enum : int {
 A=4,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P,Q,R,S,T,U,V,W,X,Y,Z,
 One,Two,Three,Four,Five,Six,Seven,Eight,Nine,Zero,
 Enter,Escape,Backspace,Tab,Space,Minus,Equals,LeftBracket,RightBracket,
 Backquote=53,
 F1=58,F2,F3,F4,F5,F6,F7,F8,F9,F10,F11,F12,PrintScreen,ScrollLock,
 PageUp=75,PageDown=78,Right,Left,Down,Up,
 Keypad1=89,Keypad9=97,Menu=101,
 LeftCtrl=224,LeftShift,LeftAlt,LeftSuper,RightCtrl,RightShift,RightAlt,RightSuper,
 First=A,Count=512
};
inline constexpr bool arrow(int k){return k>=Right&&k<=Up;}
inline constexpr bool confirm(int k){return k==Enter||k==Space;}
// The signed step of an arrow pair: right and down count up, others are 0.
inline constexpr int across(int k){return k==Right?1:k==Left?-1:0;}
inline constexpr int along(int k){return k==Down?1:k==Up?-1:0;}
}
// Mouse buttons share the number line with keys, above the last scancode.
namespace Mouse {
inline constexpr int Base=Key::Count,Left=Base+1,Middle=Base+2,Right=Base+3,Side1=Base+4,Side2=Base+5;
inline constexpr U bit(int code){return 1u<<(code-Left);} // in SDL's held-button mask
}
namespace EventType {
enum : U {
 Quit=0x100,WindowChange=0x200,KeyDown=0x300,KeyUp=0x301,Text=0x303,
 Motion=0x400,ButtonDown=0x401,ButtonUp=0x402,Wheel=0x403
};
}
namespace WindowChange {enum : B {FocusLost=13,Close=14};}
namespace Sdl {
enum : U {
 Audio=0x10,Video=0x20,FloatSamples=0x8120,ErrorBox=0x10,
 // Window flags, and the position that asks for a centred window.
 OpenGL=0x2,Shown=0x4,Hidden=0x8,Resizable=0x20,Minimized=0x40,
 DesktopFullscreen=0x1001,HighDpi=0x2000,Centered=0x2fff0000
};
// Attributes of the GL context, and the values given to them.
enum : int {
 DoubleBuffer=5,DepthBits=6,ContextMajor=17,ContextMinor=18,ContextFlags=20,ContextProfile=21,
 CoreProfile=1,ForwardCompatible=2
};
}
