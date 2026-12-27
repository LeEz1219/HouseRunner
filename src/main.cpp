#include "game.hpp"
#include "insignia.hpp"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <cerrno>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <stdlib.h>
#else
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#endif
using std::string;
using std::vector;
static double now(){
 return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
static void require(bool ok,string message){
 if(!ok)throw std::runtime_error(message);
}
#include "../tests/integration.hpp"
#include "../tests/guide.hpp"
#include "../tests/survival.hpp"
struct Options : Settings {
 int specimen=1,animation=2,level=-1,startAt=0,scareId=-1;
 uint32_t seed=0;
 int travel=2,mode=1,benchmark=0;
 bool directorHud=false,hud=true,test=false,hidden=false,showHitbox=false,prepass=false;
 string capture;
 std::filesystem::path launchFolder; // where a relative --capture belongs
 bool explicitGpu=false,recovery=false,previewFlight=false;
 Page page=Title;
 void parse(int argc,char** argv){
  for(int i=1;i<argc;i++){
   string arg=argv[i];
   auto next=[&](){require(i+1<argc,"Missing value for "+arg);return string(argv[++i]);};
   auto number=[&](){
    int n=-1;const string s=next();std::istringstream in(s);
    require(bool(in>>n)&&in.eof(),"Expected a number for "+arg+", got "+s);return n;
   };
   if(arg=="--help"){
    puts("HouseRunnerV" HR_VERSION "  |  HouseRunner [options]\n"
         " --quality performance|balanced|high    --size 1280x720\n"
         " --fullscreen   --windowed   --no-vsync   --mute   --stats   --director   --no-hud\n"
         " --travel 1..9   --light 1..3   --benchmark FRAMES   --prepass (experimental depth pre-pass)\n"
         " --gpu auto|nvidia|intel|system (Linux)\n"
         " --character 1..33   --roster   --show-hitbox\n"
         " --survival easy|medium|hard   --setup   --phosphor white|green    --seed N\n"
         " --balance easy|medium|hard  [--runs N] [--minutes N] [--jobs N] [--first N] [--seed N] [--stride N] [--no-traits]\n"
         "    [--profile beginner|ordinary|experienced|expert|exploit] [--character N] [--cycle D,A,N] [--travel N]\n"
         " --cycle DAY,AFTERNOON,NIGHT (seconds, multiples of 30, each 30..1200)\n"
         " --start-at SECONDS   --scare 1..30    --play   --title   --flight-preview   --pause   --controls   --graphics   --map   --console\n"
         " --scare-guide    --guide 1..40    --clip 1..6    --capture FILE.ppm   --test   --offscreen");
    std::exit(0);
   }else if(arg=="--size"){
    std::istringstream in(next());char x;
    require((in>>width>>x>>height)&&in.eof()&&x=='x'&&width>=320&&height>=180&&width<=7680&&height<=4320,"Invalid size");
   }else if(arg=="--quality"){
    string s=next();quality=s=="performance"?0:s=="balanced"?1:s=="high"?2:-1;
    require(quality>=0,"Use performance, balanced or high");
   }else if(arg=="--travel"){travel=number();require(travel>0&&travel<10,"Travel point must be 1..9");}
   else if(arg=="--light"){mode=number();require(mode>0&&mode<4,"Light must be 1..3");}
   else if(arg=="--benchmark"){benchmark=number();require(benchmark>=1&&benchmark<=1000000,"Invalid frame count");vsync=false;}
   else if(arg=="--no-vsync")vsync=false;
   else if(arg=="--prepass")prepass=true;
   else if(arg=="--mute")mute=true;
   else if(arg=="--no-hud")hud=false;
   else if(arg=="--stats")stats=true;
   else if(arg=="--director")directorHud=true;
   else if(arg=="--fullscreen")fullscreen=true;
   else if(arg=="--offscreen")hidden=true;
   else if(arg=="--test")test=true;
   else if(arg=="--guide"){specimen=number();require(specimen>0&&specimen<=speciesCount,"Guide entry must be 1..40");page=Guide;}
   else if(arg=="--clip"){animation=number();require(animation>0&&animation<=6,"Clip must be 1..6");}
   else if(arg=="--map")page=Map;
   else if(arg=="--play"){page=Play;level=-1;}
   else if(arg=="--scare-guide")page=ScareGuide;
   else if(arg=="--setup")page=SurvivalSetup;
   else if(arg=="--survival"){
    string s=next();level=s=="easy"?0:s=="medium"?1:s=="hard"?2:-1;
    require(level>=0,"Choose easy, medium or hard");page=Play;
   }
   else if(arg=="--phosphor"){string s=next();require(s=="green"||s=="white","Choose green or white");greenNVG=s=="green";}
   else if(arg=="--seed"){int n=number();require(n>0,"Expected positive seed");seed=uint32_t(n);}
   else if(arg=="--cycle"){
    std::istringstream in(next());char a,b;
    auto& t=cycle.seconds;
    require(bool(in>>t[0]>>a>>t[1]>>b>>t[2])&&in.eof()&&a==','&&b==','&&cycle.valid(),
            "Use --cycle 300,180,120 with each duration 30..1200 seconds in 30-second steps");
   }
   else if(arg=="--start-at"){startAt=number();}
   else if(arg=="--scare"){scareId=number()-1;require(scareId>=0&&scareId<30,"Scare must be 1..30");page=Play;}
   else if(arg=="--title")page=Title;
   else if(arg=="--flight-preview"){previewFlight=true;page=Cast;}
   else if(arg=="--safe-display")recovery=true;
   else if(arg=="--pause")page=Pause;
   else if(arg=="--console")page=Console;
   else if(arg=="--capture")capture=next();
   else if(arg=="--roster")page=Cast;
   else if(arg=="--show-hitbox")showHitbox=true;
   else if(arg=="--controls")page=Bindings;
   else if(arg=="--graphics")page=Graphics;
   else if(arg=="--character"){int n=number();require(n>0&&n<=heroCount,"Character must be 1..33");model=n-1;}
   else if(arg=="--windowed")fullscreen=false;
   else if(arg=="--gpu"||arg.rfind("--gpu=",0)==0){
    gpu=GpuChoice::parse(arg=="--gpu"?next():arg.substr(6));explicitGpu=true;
    require(gpu>=0,"Use --gpu auto, nvidia, intel or system");
   }
   else throw std::runtime_error("Unknown option "+arg+". Try --help");
  }
  if(benchmark||test)page=Play;
  require(startAt>=0&&startAt<cycle.total(),"Start time outside configured cycle");
  require(!startAt||(!capture.empty()||benchmark),"Start-at is for captures or benchmarks");
  if(test||!capture.empty())hidden=true;
  if(hidden)vsync=false;
  if(hidden&&!benchmark&&!test&&capture.empty())throw std::runtime_error("Use --offscreen with --benchmark, --capture or --test");
 }
};
void save(const string& name,int w,int h){
 vector<B> pixels(size_t(w)*h*4),row(w*3);
 glReadPixels(0,0,w,h,GL::RGBA,GL::UByte,pixels.data());
 checkGl("Readback");
 FILE* out=fopen(name.c_str(),"wb");require(out,"Unable to open "+name);
 fprintf(out,"P6\n%d %d\n255\n",w,h);
 for(int y=h-1;y>=0;y--){
  for(int x=0;x<w;x++)memcpy(row.data()+x*3,&pixels[(y*w+x)*4],3);
  require(fwrite(row.data(),1,row.size(),out)==row.size(),"Screenshot write failed");
 }
 fclose(out);
}
struct DisplayError:std::runtime_error{using std::runtime_error::runtime_error;};
struct Platform {
 Window* win=nullptr;void* context=nullptr;U device=0;
 void open(const Options& o,const GpuChoice& deviceChoice){
  // Cocoa and Windows use a hidden native window for test captures.
#ifdef __linux__
  if(o.hidden)setenv("SDL_VIDEODRIVER","offscreen",1);
#endif
  if(SDL_Init(Sdl::Video)!=0)throw std::runtime_error(SDL_GetError());
#ifdef __APPLE__
  // Cocoa offers a 4.1 core profile for our GLSL 330 shaders.
  SDL_GL_SetAttribute(Sdl::ContextMajor,4);SDL_GL_SetAttribute(Sdl::ContextMinor,1);
  SDL_GL_SetAttribute(Sdl::ContextFlags,Sdl::ForwardCompatible);
#else
  SDL_GL_SetAttribute(Sdl::ContextMajor,3);SDL_GL_SetAttribute(Sdl::ContextMinor,3);
#endif
  SDL_GL_SetAttribute(Sdl::ContextProfile,Sdl::CoreProfile);
  SDL_GL_SetAttribute(Sdl::DoubleBuffer,1);SDL_GL_SetAttribute(Sdl::DepthBits,24);
  const U shown=Sdl::Shown|Sdl::Resizable|Sdl::HighDpi;
  win=SDL_CreateWindow("HouseRunnerV" HR_VERSION,Sdl::Centered,Sdl::Centered,o.width,o.height,
       Sdl::OpenGL|(o.hidden?U(Sdl::Hidden):shown)|(o.fullscreen&&!o.hidden?U(Sdl::DesktopFullscreen):0));
  if(!win)throw std::runtime_error(string("SDL window creation failed. ")+SDL_GetError());
  context=SDL_GL_CreateContext(win);
  if(!context)throw std::runtime_error(string("OpenGL 3.3 core required. ")+SDL_GetError());
  SDL_GL_SetSwapInterval(o.vsync?1:0);
  string card=reinterpret_cast<const char*>(glGetString(0x1f01));
  string vendor=reinterpret_cast<const char*>(glGetString(0x1f00));
  printf("HouseRunnerV" HR_VERSION "  |  %s  |  OpenGL %s\n",card.c_str(),glGetString(0x1f02));fflush(stdout);
  if(!deviceChoice.matches(vendor,card)){
   const string request=deviceChoice.requestedNvidia()?"NVIDIA":"Intel";
   throw DisplayError(request+" requested but OpenGL selected "+card+". Check the graphics driver or select System default.");
  }
 }
 void sound(Game& g){
  if(SDL_InitSubSystem(Sdl::Audio)==0){
   SoundSpec spec{48000,Sdl::FloatSamples,2,0,512,0,0,[](void* data,B* dst,int n){
    auto& game=*static_cast<Game*>(data);
    game.audio.render(reinterpret_cast<float*>(dst),n/8);
    if(game.muted.load())memset(dst,0,n);
   },&g};
   device=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
  }
  if(device){g.sound=true;SDL_PauseAudioDevice(device,0);}
  else fprintf(stderr,"Continuing without audio: %s\n",SDL_GetError());
 }
 ~Platform(){
  if(device)SDL_CloseAudioDevice(device);
  if(context)SDL_GL_DeleteContext(context);
  if(win)SDL_DestroyWindow(win);
  SDL_Quit();
 }
};
static void tests(Game& g,UI& ui,int w,int h){
 auto& r=g.r;
 require(r.faunaRig.id&&r.specimenRig.id&&r.specimenStudio.id&&g.fauna.navigation.ready(),
         "Animals, portrait or navigation left to load during play");
 g.equip(0,100,100,true);
 auto draw=[&](){
  g.paint(ui,1.f/60,w,h);checkGl("Smoke test");
  vector<B> buffer(w*h*4);glReadPixels(0,0,w,h,GL::RGBA,GL::UByte,buffer.data());
  int lo=255,hi=0;uint64_t hash=0;
  for(size_t i=0;i<buffer.size();i+=16){int v=buffer[i+1];lo=std::min(lo,v);hi=std::max(hi,v);hash=hash*31+v;}
  require(hi-lo>20&&r.tris>20000,"Empty frame");return hash;
 };
 auto key=[&](int k,bool down=true){
  Event ev{};ev.type=down?EventType::KeyDown:EventType::KeyUp;ev.key.scan=k;g.input(nullptr,ev);
 };
 for(int i=0;i<9;i++){
  g.travel(i);g.tick(1.f/120,0,0,false);draw();
  require(g.m.pose.grounded,"Missing support");V eye=g.m.camera.eye;
  key(44);for(int j=0;j<17;j++)g.tick(1.f/120,0,0,false);
  require(!g.m.pose.grounded&&len(g.m.camera.eye-eye)<.0001f,"Unstable jump");
 }
 g.travel(1);key(30);auto a=draw();key(31);auto b=draw();key(32);auto c=draw();
 require(a!=b&&a!=c&&b!=c,"Identical lighting modes");
 key(16);draw();key(37);require(g.page==Play&&g.m.location==7,"Map travel");
 key(41);draw();key(41);key(59);draw();g.command("hrtravel 2");key(59);
 key(20);for(int i=0;i<60;i++)g.tick(1.f/120,0,0,false);key(20,false);draw();
 require(g.m.pose.charge==0&&!g.charging&&!g.d.parts.empty(),"Blast missing");
 key(23);key(27);draw();
 require(!g.d.removed&&g.d.structure.piece>=0&&g.d.structure.hp==120,"First X must leave a half-strength surface");
 key(27);draw();require(g.d.removed>0,"Two Shockwaves should break the surface");
 for(auto& p:r.room.pieces)require(!(p.gone&&(p.flags&1)),"Protected geometry lost");
 key(23);require(!g.d.removed&&g.d.parts.empty(),"Repair failed");
 for(int i=0;i<3;++i){key(61);draw();draw();}
 exerciseFlight(g,draw);
 exerciseSurvival(g,key,draw);
 exerciseGuide(g,key,draw);
 exerciseMenus(g,key,draw);
 checkGl("Final frame");
 puts("PASS: 9 spawns and jumps, 3 lighting modes, map and console, charge, repeated Shockwave, protected geometry, repair, quality switches");
}
static bool run(const Options& o,const GpuChoice& deviceChoice){
 Renderer renderer;UI ui;std::unique_ptr<Game> state;
 // The audio device must shut down before its callback target is freed.
 Platform platform;
 try{platform.open(o,deviceChoice);}
 catch(const std::exception& error){throw DisplayError(error.what());}
 // Load the animals and the navigation grid here, not in the first hunt.
 double start=now();renderer.init();renderer.initFauna();ui.init();Insignia::load();
 renderer.prepass=o.prepass&&Renderer::canPrepass();
 if(o.prepass&&!renderer.prepass)fputs("This driver lacks clip control. Running without the depth pre-pass.\n",stderr);
 state=std::make_unique<Game>(renderer);Game& g=*state;
 g.prefs=o;g.cast.showBox=o.showHitbox;g.activeGpu=o.recovery?3:o.gpu;
 if(o.recovery)g.warning=string(o.gpu==0?"NVIDIA":GpuChoice::label(o.gpu))+" unavailable. Using the system GPU. Check Graphics.";
 g.persist=!o.hidden&&!o.benchmark;
 g.gpu=reinterpret_cast<const char*>(glGetString(0x1f01));
 g.fauna.navigation.prepare(renderer.room);
 g.horror.init();g.initialLocation=o.travel-1;g.explorationLight=o.mode-1;
 g.m.travel(g.initialLocation);g.fauna.onTravel();g.guide.specimen=o.specimen-1;g.guide.clip=o.animation-1;g.mode=g.explorationLight;g.hud=o.hud;g.stats=o.stats;g.directorHud=o.directorHud;
 g.fullscreen=o.fullscreen;g.vsync=SDL_GL_GetSwapInterval()!=0;g.muted=o.mute;renderer.quality=o.quality;
 renderer.aperture=o.blur?.65f:0;
 if(!g.equip(o.model,o.size,o.hitbox,true))g.equip(o.model,100,100,true);
 g.resizeDisplay(o.hidden?nullptr:platform.win);
 if(!g.audio.fauna.open("assets/fauna/wav"))fprintf(stderr,"Some fauna audio clips are missing or invalid.\n");
 if(!g.audio.openScares("assets/horror/sounds"))fprintf(stderr,"Missing or invalid jump scare audio.\n");
 g.audio.levels(g.prefs.sfx,g.prefs.scares);
 if(g.persist)platform.sound(g);
 int w,h;SDL_GL_GetDrawableSize(platform.win,&w,&h);
 // Compile the strike portrait's shaders now, not at the moment of defeat.
 renderer.specimen(0,4,.45f,.83f,w,h);checkGl("Portrait warm-up");
 printf("Ready in %.2fs  |  %zu pieces, %zu full-detail triangles  |  %s\n",now()-start,renderer.room.pieces.size(),renderer.room.idx.size()/3,tiers[o.quality]);
 printf("Render target %d x %d  |  %s  |  body %d%%, hitbox %d%%%s\n",g.prefs.width,g.prefs.height,roster[g.prefs.model].name,g.prefs.size,g.prefs.hitbox,renderer.prepass?"  |  depth pre-pass":"");
 fflush(stdout);
 if(!o.test&&o.page==Play){
  g.beginRun(o.level>=0,o.level<0?1:o.level,o.seed);
  if(o.startAt&&g.run.survival){
   g.run.ticks=o.startAt*tickRate;g.survivalLight();g.noticeTime=0;
  }
  if(o.scareId>=0){
   auto& track=g.run.scares;
   track.id=o.scareId;track.remaining=ScareTrack::duration-(o.capture.empty()?0:43);
   g.audio.scare(track.id);
  }
 }else g.run.start(false,1,1833);
 if(o.test){tests(g,ui,w,h);return false;}
 SDL_StopTextInput();
 if(!o.hidden&&o.page==Play){
  g.captured=SDL_SetRelativeMouseMode(1)==0;
  if(!g.captured)g.popup("Drag MMB to aim    /    Tap MMB for trait");
 }else if(o.page!=Play){
  g.front=(o.page==Guide||o.page==ScareGuide||o.page==Graphics||o.page==Cast||o.page==Bindings);
  g.change(o.page);
  if(o.previewFlight){g.previewFlight=true;g.preview.flight=1;}
 }
 if(g.prefs.preserve){
  // Settings::load rejected an existing profile but recovered its records.
  fputs("The settings file could not be used. Running with defaults and the saved records.\n"
        "The previous file is kept as demo3.conf.bak when settings are next saved.\n",stderr);
  g.popup("Settings file unreadable. Defaults in use, records kept.");g.noticeTime=6;
 }
 constexpr float tick=1.f/tickRate;
 double then=now(),benchStart=0;
 bool suspended=false;
 int frame=0;vector<float> timings;
 while(g.playing){
  Event event{};while(g.playing&&SDL_PollEvent(&event))g.input(platform.win,event);
  if(!g.playing)break;
  SDL_GL_GetDrawableSize(platform.win,&w,&h);
  if(w<=0||h<=0||(!o.hidden&&(SDL_GetWindowFlags(platform.win)&Sdl::Minimized))){
   if(!suspended&&platform.device)SDL_PauseAudioDevice(platform.device,1);
   suspended=true;
   if(g.page==Play)g.change(Pause);
   // Write at once, then back off if the profile is unavailable.
   g.settleSettings(g.saveFailed?.08f:g.saveQuiet);
   SDL_Delay(80);then=now();continue;
  }
  double current=now();float actual=float(current-then);then=current;
  float dt=std::min(.08333f,actual);
  if(o.hidden||o.benchmark)dt=1.f/60;
  g.settleSettings(actual);
  g.elapsed+=actual;++g.frames;
  if(g.elapsed>.4f){g.fps=g.frames/g.elapsed;g.frames=0;g.elapsed=0;}
  const B* keys=SDL_GetKeyboardState(nullptr);
  U mouse=SDL_GetMouseState(nullptr,nullptr);
  auto held=[&](int action){return g.held(action,keys,mouse);};
  float walk=held(Forward)-held(Back),strafe=held(Right)-held(Left);bool run=held(Sprint);
  if(o.benchmark){
   g.m.look(.008f,0);g.page=Play;
   if(frame==8){glFinish();benchStart=current=now();}
  }
  if(g.page==Play){
   g.m.look((keys[Key::Right]-keys[Key::Left])*dt*2.05f,(keys[Key::Up]-keys[Key::Down])*dt*1.32f);
   g.dtBank+=dt*g.rate;
   while(g.page==Play&&g.dtBank>=tick){g.tick(tick,walk,strafe,run);g.dtBank-=tick;}
  }
  const auto& pose=g.m.pose;
  g.audio.levels(g.prefs.sfx,g.prefs.scares);
  g.audio.score.set(g.prefs.music,g.musicScene(actual));
  g.audio.flight(g.prefs.model,g.page==Play&&g.m.flying,g.m.hovering);
  g.audio.update(pose.speed,pose.grounded,pose.charge,g.mode,g.page!=Play);
  if(suspended&&platform.device)SDL_PauseAudioDevice(platform.device,0);
  suspended=false;
  g.paint(ui,dt,w,h);
  if(o.hidden||o.benchmark)checkGl("Frame");else reportGl("Frame");
  if(!o.capture.empty()&&frame>=5){
   if(!o.launchFolder.empty())std::filesystem::current_path(o.launchFolder);
   save(o.capture,w,h);break;
  }
  SDL_GL_SwapWindow(platform.win);
  if(o.benchmark&&frame>=8){
   if(frame==o.benchmark+7)glFinish();
   timings.push_back((now()-current)*1000);
   if(frame==o.benchmark+7){
    double total=now()-benchStart;std::sort(timings.begin(),timings.end());
    printf("%d frames | %d x %d internal | %.2f fps | mean %.2f ms | p95 CPU submission + swap %.2f ms\n",
      o.benchmark,renderer.main.w,renderer.main.h,o.benchmark/total,total*1000/o.benchmark,timings[(timings.size()-1)*95/100]);break;
   }
  }
  if(g.page!=Play&&!o.hidden&&!o.benchmark){
   if(const U rest=menuDelay(g.vsync,now()-current))SDL_Delay(rest);
  }
  frame++;
 }
 if(g.unsaved&&!g.flushSettings())fprintf(stderr,"Could not save preferences or personal bests.\n");
 return g.restart;
}

#ifdef _WIN32
static void useAssetDirectory(){
 wchar_t path[32768];
 const DWORD length=GetModuleFileNameW(nullptr,path,32768);
 require(length>0&&length<32767,"Cannot locate the HouseRunner executable.");
 path[length]=0;
 auto slash=wcsrchr(path,L'\\');
 require(slash,"Cannot locate game directory.");*slash=0;
 require(SetCurrentDirectoryW(path)!=0,"Cannot open the game directory.");
}
// Quote one argument by the rules CommandLineToArgvW and the CRT parse.
static void quote(std::wstring& line,const std::wstring& arg){
 if(!line.empty())line+=L' ';
 if(!arg.empty()&&arg.find_first_of(L" \t\n\v\"")==std::wstring::npos){line+=arg;return;}
 line+=L'"';
 size_t slashes=0;
 for(wchar_t c:arg){
  if(c==L'\\'){slashes++;continue;}
  if(c==L'"')line.append(slashes*2+1,L'\\');else line.append(slashes,L'\\');
  slashes=0;line+=c;
 }
 line.append(slashes*2,L'\\');
 line+=L'"';
}
[[noreturn]] static void reopen(GpuChoice& gpu,vector<char*> args){
 // Windows has no exec(): start a fresh copy of this executable with the same
 // arguments, then leave. The new process gets a clean GL/driver state.
 gpu.restore();
 wchar_t exe[32768];
 const DWORD length=GetModuleFileNameW(nullptr,exe,32768);
 require(length>0&&length<32767,"Cannot locate the HouseRunner executable.");
 exe[length]=0;
 std::wstring line;
 quote(line,exe);
 for(size_t i=1;i<args.size();++i){
  const char* a=args[i];
  int n=MultiByteToWideChar(CP_ACP,0,a,-1,nullptr,0);
  std::wstring w(size_t(n>0?n:1),L'\0');
  if(n>0)MultiByteToWideChar(CP_ACP,0,a,-1,w.data(),n);
  w.resize(wcslen(w.c_str()));
  quote(line,w);
 }
 STARTUPINFOW si{};si.cb=sizeof si;PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe,line.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi))
  throw std::runtime_error("Unable to restart HouseRunner. Windows error "+std::to_string(GetLastError()));
 CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
 SDL_Quit();
 fflush(stdout);fflush(stderr);
 ExitProcess(0);
}
#elif defined(__APPLE__)
static std::filesystem::path executablePath(){
 uint32_t n=0;
 _NSGetExecutablePath(nullptr,&n);
 vector<char> path(n);
 require(n && _NSGetExecutablePath(path.data(),&n)==0,"Cannot locate HouseRunner.");
 return std::filesystem::canonical(path.data());
}
static void useAssetDirectory(){
 auto folder=executablePath().parent_path();
 auto resources=folder.parent_path()/"Resources";
 if(folder.filename()=="MacOS" && std::filesystem::is_directory(resources/"assets"))folder=resources;
 std::filesystem::current_path(folder);
}
[[noreturn]] static void reopen(GpuChoice& gpu,vector<char*> args){
 gpu.restore();
 args.push_back(nullptr);
 execv(executablePath().c_str(),args.data());
 throw std::runtime_error(string("Unable to restart HouseRunner. ")+std::strerror(errno));
}
#else
static void useAssetDirectory(){
 char path[8192];
 const auto length=readlink("/proc/self/exe",path,sizeof path-1);
 require(length>0&&length<long(sizeof path-1),"Cannot locate the HouseRunner executable.");
 path[length]=0;
 auto slash=std::strrchr(path,'/');
 require(slash,"Cannot locate game directory.");*slash=0;
 require(chdir(path)==0,"Cannot open the game directory.");
}
[[noreturn]] static void reopen(GpuChoice& gpu,vector<char*> args){
 // Tear down SDL and its audio callback first. A new process image also
 // clears the GLVND vendor and display state cached by the former driver.
 gpu.restore();
 args.push_back(nullptr);
 execv("/proc/self/exe",args.data());
 throw std::runtime_error(string("Unable to restart HouseRunner. ")+std::strerror(errno));
}
#endif
int survivalLab(int argc,char** argv);
int main(int argc,char** argv){
 try{
  std::error_code unknown; // A deleted launch folder only matters to --capture.
  const auto launchFolder=std::filesystem::current_path(unknown);
  useAssetDirectory();
  if(argc>1&&string(argv[1])=="--balance")return survivalLab(argc,argv);
  SDL_SetMainReady();
  Options options;options.parse(argc,argv);
  if(!options.hidden&&!options.benchmark){
   if(options.load())options.parse(argc,argv);
   options.sessionOnly();
  }
  options.launchFolder=launchFolder;
#ifndef __linux__
  if(options.explicitGpu && (options.gpu==1||options.gpu==2))
   throw std::runtime_error("Use the operating system to select a GPU on this platform.");
  options.gpu=3;
#endif
  GpuChoice gpu;
  const int id=options.recovery?3:options.gpu;
  try{
   gpu.select(id);
   if(run(options,gpu))reopen(gpu,{argv[0]});
  }catch(const DisplayError& e){
   if(id==3||(options.explicitGpu&&id!=0)||options.hidden||
       (id==0&&!gpu.requestedNvidia()))throw;
   // A stale preference must never lock the player out of the GPU selector.
   fprintf(stderr,"%s\nRestarting once with system graphics.\n",e.what());fflush(stderr);
   vector<char*> args(argv,argv+argc);char flag[]="--safe-display";args.push_back(flag);
   reopen(gpu,args);
  }
  return 0;
 }catch(const std::exception& e){
  fprintf(stderr,"HouseRunner: %s\n",e.what());
  if(argc==1||(argc==2&&string(argv[1])=="--safe-display"))
   SDL_ShowSimpleMessageBox(Sdl::ErrorBox,"HouseRunner could not start",e.what(),nullptr);
  return 1;
 }
}
