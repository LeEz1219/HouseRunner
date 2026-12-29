#pragma once
#include "RunnerFiles.hpp"

// Stable physical key IDs for HouseRunner profile compatibility. Events are
// produced by the Unreal viewport adapter. No external input library is used.
using U = unsigned;
using B = unsigned char;
struct Window {
    int width=1280, height=720;
    bool resize=false, syncChanged=false;
};

struct Event {
    U type=0,time=0; // Monotonic milliseconds, used to recognize double taps.
    struct { B id=0; } win;
    struct { B repeat=0; int scan=0; } key;
    struct { U buttons=0; int x=0,y=0,dx=0,dy=0; } motion;
    struct { B id=0; int x=0,y=0; } button;
    struct { int x=0,y=0; U flipped=0; } wheel;
    char text[32]{};
};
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
