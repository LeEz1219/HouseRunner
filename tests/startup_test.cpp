// Test-only simulation of SDL input. Link with --wrap to check the actual GUI
// restart path in a second executable. Never linked into the distributed game.
#include "../src/platform.hpp"
#include "../src/settings.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

extern "C" const B* __real_glGetString(U);
extern "C" const B* __wrap_glGetString(U name){
 // No physical discrete GPU is needed. Simulate an Intel device returned
 // after an offload request, so the recovery path always runs.
 if(name==0x1f01)return reinterpret_cast<const B*>("Intel simulated display");
 if(name==0x1f00)return reinterpret_cast<const B*>("Intel");
 return __real_glGetString(name);
}
namespace {
void verify(bool condition,const char* message){
 if(!condition){std::fprintf(stderr,"FAIL: %s\n",message);std::_Exit(3);}
}
void stage(const char* to){verify(setenv("HR_TEST_STEP",to,1)==0,"Cannot mark restart");}
}
extern "C" int __wrap_SDL_PollEvent(Event* ev){
 static int frame=0;
 static unsigned stamp=0;
 auto key=[&](int k){*ev={};ev->type=0x300;ev->time=(stamp+=25);ev->key.scan=k;return 1;};
 const char* s=getenv("HR_TEST_STEP");
 // Exercise the actual 800x600 (4:3) window-to-menu transform. Drag outside
 // the track vertically before releasing, then set all three audio buses.
 static int gesture=0;
 if(!s&&frame==1&&gesture<37){
  auto mouse=[&](U type,int x,int y){
   *ev={};ev->type=type;ev->time=(stamp+=22);
   if(type==0x400){ev->motion.x=x;ev->motion.y=y;ev->motion.buttons=1;}
   else{ev->button.id=1;ev->button.x=x;ev->button.y=y;}
   return 1;
  };
  switch(gesture++){
   case 0:case 1:case 2:case 3:return key(81);
   case 4:return key(40);
   case 5:return mouse(0x401,56,181);
   case 6:return mouse(0x400,197,199);
   case 7:return mouse(0x402,126,209); // 62%. Adjacent pixel is 64%.
   case 8:return key(79);              // Fine adjustment to 63%.
   case 9:return mouse(0x401,241,181);
   case 10:return mouse(0x400,310,181);
   case 11:return mouse(0x402,273,181); // Music 25%
   case 12:return mouse(0x401,429,181);
   case 13:return mouse(0x400,505,181);
   case 14:return mouse(0x402,530,181); // Sound FX 75%
   case 15:return mouse(0x401,740,181);
   case 16:return mouse(0x400,683,181);
   case 17:return mouse(0x402,621,181); // Jump scares 13%
   case 18:return mouse(0x401,625,441); // Last row, second column
   case 19:return mouse(0x402,625,441);
   case 20:return key(24);             // Rebind class trait to U
   case 21:return 0;
   case 22:return mouse(0x401,625,458); // Survival settings below Class trait
   case 23:return mouse(0x402,625,458);
   case 24:return mouse(0x401,476,327);
   case 25:return mouse(0x400,701,180);
   case 26:return mouse(0x402,522,389); // Day 4:30, released outside the row
   case 27:return mouse(0x401,527,382);
   case 28:return mouse(0x400,676,330);
   case 29:return mouse(0x402,574,382); // Afternoon 9:00
   case 30:return mouse(0x401,667,437);
   case 31:return mouse(0x400,602,437);
   case 32:return mouse(0x402,511,437); // Night 3:30
   case 33:return 0;
   case 34:return key(41);
   case 35:return key(82);              // From Survival back to Exploration
   case 36:return 0;
  }
 }
 verify(frame<16,"Restart did not run");
 switch(frame++){
 case 0:{
  Settings settings;
  if(!s)verify(!settings.load(),"Expected an isolated test directory");
  else{
   verify(settings.load(),"GPU preference was lost at restart");
   verify(settings.sensitivity==63&&settings.music==25&&settings.sfx==75&&settings.scares==13,
          "Drag position or slider persistence incorrect");
   verify(settings.width==1280&&settings.height==720&&settings.quality==1,"Launch options were saved to the profile");
   verify(settings.cycle.seconds==std::array<int,3>{270,540,210},"Survival slider drag or reload failed");
   verify(settings.action(24)==ClassTrait&&settings.action(514)==-1,"Class trait binding lost on restart");
   std::fprintf(stderr,"App restarted with GPU id %d model %d.\n",settings.gpu,settings.model);
   verify(getenv("__NV_PRIME_RENDER_OFFLOAD")==nullptr,"Inherited stale PRIME selection");
   if(!std::strcmp(s,"fallback"))verify(settings.gpu==1,"NVIDIA choice lost");
   else{
    verify(settings.gpu==0&&settings.model==1,"Saved graphics or character incorrect");
    puts("PASS seven SDL slider drags, trait remap, 4:3 coordinates, GUI GPU restart, renderer mismatch recovery, environment and profile reload");
    *ev={};ev->type=0x100;return 1;
   }
  }
  return 0;
 }
 case 1:case 2:return key(81);
 case 3:return key(81);
 case 4:return key(40); // Graphics
 case 5:return key(s?80:79); // NVIDIA on first launch, Auto after recovery
 case 6:return 0;
 case 7:
  if(!s){stage("fallback");return key(62);}
  return key(41);
 case 8:return key(79); // Next character on the title screen
 case 9:case 10:case 11:return key(81);
 case 12:return key(40);
 case 13:return 0;
 case 14:stage("complete");return key(62);
 default:return 0;
 }
}
