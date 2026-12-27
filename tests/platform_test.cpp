// The game declares its own SDL2 types and values. Where the development
// headers are installed, compare every one of them with SDL's.
#include "../src/sdl.hpp"
#include <cstdio>
#if __has_include(<SDL2/SDL.h>)
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>

template<int Ours,int Theirs>struct Same{static_assert(Ours==Theirs,"A key name has the wrong scancode");};
#define KEY(ours,theirs) template struct Same<Key::ours,SDL_SCANCODE_##theirs>;
#define SAME(ours,theirs) static_assert((long long)(ours)==(long long)(theirs),#ours " differs from " #theirs);
#define FIELD(ours,theirs) static_assert(offsetof(Event,ours)==offsetof(SDL_Event,theirs)&& \
 sizeof(Event::ours)==sizeof(SDL_Event::theirs),#ours " does not match " #theirs);
#define LETTER(x) KEY(x,x)
LETTER(A)LETTER(B)LETTER(C)LETTER(D)LETTER(E)LETTER(F)LETTER(G)LETTER(H)LETTER(I)LETTER(J)LETTER(K)LETTER(L)LETTER(M)
LETTER(N)LETTER(O)LETTER(P)LETTER(Q)LETTER(R)LETTER(S)LETTER(T)LETTER(U)LETTER(V)LETTER(W)LETTER(X)LETTER(Y)LETTER(Z)
LETTER(F1)LETTER(F2)LETTER(F3)LETTER(F4)LETTER(F5)LETTER(F6)LETTER(F7)LETTER(F8)LETTER(F9)LETTER(F10)LETTER(F11)LETTER(F12)
KEY(One,1)KEY(Two,2)KEY(Three,3)KEY(Four,4)KEY(Five,5)KEY(Six,6)KEY(Seven,7)KEY(Eight,8)KEY(Nine,9)KEY(Zero,0)
KEY(Enter,RETURN)KEY(Escape,ESCAPE)KEY(Backspace,BACKSPACE)KEY(Tab,TAB)KEY(Space,SPACE)KEY(Minus,MINUS)KEY(Equals,EQUALS)
KEY(LeftBracket,LEFTBRACKET)KEY(RightBracket,RIGHTBRACKET)KEY(Backquote,GRAVE)KEY(PrintScreen,PRINTSCREEN)KEY(ScrollLock,SCROLLLOCK)
KEY(PageUp,PAGEUP)KEY(PageDown,PAGEDOWN)KEY(Right,RIGHT)KEY(Left,LEFT)KEY(Down,DOWN)KEY(Up,UP)
KEY(Keypad1,KP_1)KEY(Keypad9,KP_9)KEY(Menu,APPLICATION)
KEY(LeftCtrl,LCTRL)KEY(LeftShift,LSHIFT)KEY(LeftAlt,LALT)KEY(LeftSuper,LGUI)
KEY(RightCtrl,RCTRL)KEY(RightShift,RSHIFT)KEY(RightAlt,RALT)KEY(RightSuper,RGUI)
SAME(Key::Count,SDL_NUM_SCANCODES)
SAME(Mouse::Left-Mouse::Base,SDL_BUTTON_LEFT)SAME(Mouse::Middle-Mouse::Base,SDL_BUTTON_MIDDLE)SAME(Mouse::Right-Mouse::Base,SDL_BUTTON_RIGHT)
SAME(Mouse::Side1-Mouse::Base,SDL_BUTTON_X1)SAME(Mouse::Side2-Mouse::Base,SDL_BUTTON_X2)
SAME(Mouse::bit(Mouse::Left),SDL_BUTTON_LMASK)SAME(Mouse::bit(Mouse::Middle),SDL_BUTTON_MMASK)SAME(Mouse::bit(Mouse::Side2),SDL_BUTTON_X2MASK)
SAME(EventType::Quit,SDL_QUIT)SAME(EventType::WindowChange,SDL_WINDOWEVENT)SAME(EventType::KeyDown,SDL_KEYDOWN)SAME(EventType::KeyUp,SDL_KEYUP)
SAME(EventType::Text,SDL_TEXTINPUT)SAME(EventType::Motion,SDL_MOUSEMOTION)SAME(EventType::ButtonDown,SDL_MOUSEBUTTONDOWN)
SAME(EventType::ButtonUp,SDL_MOUSEBUTTONUP)SAME(EventType::Wheel,SDL_MOUSEWHEEL)
SAME(WindowChange::FocusLost,SDL_WINDOWEVENT_FOCUS_LOST)SAME(WindowChange::Close,SDL_WINDOWEVENT_CLOSE)
SAME(Sdl::Audio,SDL_INIT_AUDIO)SAME(Sdl::Video,SDL_INIT_VIDEO)SAME(Sdl::FloatSamples,AUDIO_F32LSB)SAME(Sdl::ErrorBox,SDL_MESSAGEBOX_ERROR)
SAME(Sdl::OpenGL,SDL_WINDOW_OPENGL)SAME(Sdl::Shown,SDL_WINDOW_SHOWN)SAME(Sdl::Hidden,SDL_WINDOW_HIDDEN)SAME(Sdl::Resizable,SDL_WINDOW_RESIZABLE)
SAME(Sdl::Minimized,SDL_WINDOW_MINIMIZED)SAME(Sdl::DesktopFullscreen,SDL_WINDOW_FULLSCREEN_DESKTOP)SAME(Sdl::HighDpi,SDL_WINDOW_ALLOW_HIGHDPI)
SAME(Sdl::Centered,SDL_WINDOWPOS_CENTERED)
SAME(Sdl::DoubleBuffer,SDL_GL_DOUBLEBUFFER)SAME(Sdl::DepthBits,SDL_GL_DEPTH_SIZE)SAME(Sdl::ContextMajor,SDL_GL_CONTEXT_MAJOR_VERSION)
SAME(Sdl::ContextMinor,SDL_GL_CONTEXT_MINOR_VERSION)SAME(Sdl::ContextFlags,SDL_GL_CONTEXT_FLAGS)SAME(Sdl::ContextProfile,SDL_GL_CONTEXT_PROFILE_MASK)
SAME(Sdl::CoreProfile,SDL_GL_CONTEXT_PROFILE_CORE)SAME(Sdl::ForwardCompatible,SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG)
SAME(sizeof(Event),sizeof(SDL_Event))
FIELD(type,type)FIELD(time,common.timestamp)FIELD(win.id,window.event)FIELD(win.a,window.data1)
FIELD(key.state,key.state)FIELD(key.repeat,key.repeat)FIELD(key.scan,key.keysym.scancode)FIELD(key.key,key.keysym.sym)FIELD(key.mod,key.keysym.mod)
FIELD(motion.which,motion.which)FIELD(motion.buttons,motion.state)FIELD(motion.x,motion.x)FIELD(motion.y,motion.y)FIELD(motion.dx,motion.xrel)FIELD(motion.dy,motion.yrel)
FIELD(button.id,button.button)FIELD(button.state,button.state)FIELD(button.clicks,button.clicks)FIELD(button.x,button.x)FIELD(button.y,button.y)
FIELD(wheel.x,wheel.x)FIELD(wheel.y,wheel.y)FIELD(wheel.flipped,wheel.direction)FIELD(text,text.text)
SAME(sizeof(SoundSpec),sizeof(SDL_AudioSpec))
SAME(offsetof(SoundSpec,fmt),offsetof(SDL_AudioSpec,format))SAME(offsetof(SoundSpec,channels),offsetof(SDL_AudioSpec,channels))
SAME(offsetof(SoundSpec,samples),offsetof(SDL_AudioSpec,samples))SAME(offsetof(SoundSpec,callback),offsetof(SDL_AudioSpec,callback))
SAME(offsetof(SoundSpec,user),offsetof(SDL_AudioSpec,userdata))

int main(){puts("PASS: key names, mouse codes, event layout and window values match the SDL2 headers");}
#else
int main(){puts("SKIP: SDL2 development headers are not installed");return 77;}
#endif
