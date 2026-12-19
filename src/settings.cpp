#include "settings.hpp"
#include "roster.hpp"
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iterator>
#include <string_view>
#include <type_traits>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

extern "C" const char* SDL_GetScancodeName(int);

namespace {
struct Binding { const char* name; int code; };
constexpr Binding bindings[]={
 {"Move forward",26}, {"Strafe left",4}, {"Move back",22}, {"Strafe right",7},
 {"Sprint",225}, {"Jump",44}, {"Wall grip",8}, {"Primary attack",20},
 {"Secondary attack",29}, {"Respawn",21}, {"Repair room",23}, {"Travel map",16},
 {"Characters",6}, {"Bright",30}, {"Theater",31}, {"Night vision",32},
 {"Toggle HUD",11}, {"Fullscreen",9}, {"Show FPS",60}, {"Cycle quality",61},
 {"Toggle sound",13}, {"VSync",25}, {"Lens blur",5}, {"Console",59},
 {"Pause",19}, {"Quit in pause",14}, {"Hover",224}, {"Ultimate",27}, {"Class trait",514}
};
static_assert(std::size(bindings)==ActionCount);

bool bindable(int code){
 if(code==514||code==516||code==517)return true;
 // Esc, backquote, F11, camera arrows and keypad travel stay available.
 if(code<4||code>=512||code==41||code==53||code==68||
    (code>=79&&code<=82)||(code>=89&&code<=97))return false;
 const char* name=SDL_GetScancodeName(code);
 return name&&*name;
}

bool valid(const Settings& s){
 if(!s.cycle.valid())return false;
 if(s.sfx<0||s.sfx>100||s.scares<0||s.scares>100)return false;
 if(s.sensitivity<10||s.sensitivity>400||s.music<0||s.music>100)return false;
 for(int score:s.records)if(score<0)return false;
 if(s.model<0||s.model>=heroCount||s.size<50||s.size>200||s.hitbox<75||s.hitbox>125||
    s.width<320||s.width>7680||s.height<180||s.height>4320||
    s.gpu<0||s.gpu>3||s.quality<0||s.quality>2)return false;
 for(int i=0;i<ActionCount;++i)
  if(!bindable(s.keys[i])||s.action(s.keys[i])!=i)return false;
 return true;
}

#ifdef _WIN32
// %APPDATA%\houserunner\demo3.conf, kept as UTF-8 for the narrow-string API
// and converted back to UTF-16 at each Win32 call.
std::wstring wide(const std::string& s){
 int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
 if(n<=0)return {};
 std::wstring w(size_t(n),L'\0');
 MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,w.data(),n);
 w.resize(size_t(n-1));
 return w;
}
std::string path(){
 const wchar_t* base=_wgetenv(L"APPDATA");
 if(!base||!*base)return {};
 std::wstring w=std::wstring(base)+L"\\houserunner\\demo3.conf";
 int n=WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,nullptr,0,nullptr,nullptr);
 if(n<=0)return {};
 std::string out(size_t(n),'\0');
 WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,out.data(),n,nullptr,nullptr);
 out.resize(size_t(n-1));
 return out;
}
#else
std::string path(){
 const char* base=std::getenv("XDG_CONFIG_HOME");
 if(base&&*base=='/')return std::string(base)+"/houserunner/demo3.conf";
 base=std::getenv("HOME");
 if(base&&*base=='/')return std::string(base)+"/.config/houserunner/demo3.conf";
 return {};
}
#endif

// Versioned lines in a stable order. One schema for reading and writing.
constexpr std::string_view configPrefix="HouseRunner demo3 v";
constexpr int configVersion=6;
template<class State,class Field>
bool visit(State& s,Field field,int version=configVersion){
 if(!field("model",s.model)||!field("size",s.size)||!field("hitbox",s.hitbox)||
    !field("width",s.width)||!field("height",s.height)||!field("quality",s.quality)||
    !field("fullscreen",s.fullscreen)||!field("vsync",s.vsync)||!field("mute",s.mute)||
    !field("blur",s.blur)||!field("stats",s.stats))return false;
 for(int i=0;i<(version==1?Hover:version==2?Ultimate:version<5?ClassTrait:ActionCount);++i)
  if(!field(bindings[i].name,s.keys[i]))return false;
 if(version==1)return true;
 if(!field("gpu",s.gpu))return false;
 if(version==2)return true;
 if(!field("greenNVG",s.greenNVG)||!field("easyBest",s.records[0])||
    !field("mediumBest",s.records[1])||!field("hardBest",s.records[2]))return false;
 if(version==3)return true;
 if(!field("sensitivity",s.sensitivity)||!field("music",s.music))return false;
 if(version==4)return true;
 if(!field("sfx",s.sfx)||!field("scares",s.scares))return false;
 if(version==5)return true;
 return field("daySeconds",s.cycle.seconds[0])&&field("afternoonSeconds",s.cycle.seconds[1])&&
        field("nightSeconds",s.cycle.seconds[2]);
}
}

const char* actionName(int id){
 return id>=0&&id<ActionCount?bindings[id].name:"?";
}

std::string keyName(int code){
 switch(code){
 case 40:return "Enter";    case 41:return "Esc";    case 42:return "Bksp";
 case 70:return "PrtScr";   case 71:return "ScrLk";  case 101:return "Menu";
 case 224:return "L Ctrl";   case 228:return "R Ctrl";
 case 225:return "L Shift";  case 229:return "R Shift";
 case 226:return "L Alt";    case 230:return "R Alt";
 case 227:return "L Super";  case 231:return "R Super";
 case 513:return "LMB";      case 514:return "MMB";   case 515:return "RMB";
 case 516:return "Mouse 4";  case 517:return "Mouse 5";
 }
 const char* name=code>=4&&code<512?SDL_GetScancodeName(code):nullptr;
 if(!name||!*name)return "?";
 std::string label=name;
 if(label.compare(0,7,"Keypad ")==0)label.replace(0,7,"KP ");
 // Keep uncommon media controls and extended keypad labels inside HUD badges.
 return label.size()<=8?label:"Key "+std::to_string(code);
}

Settings::Settings(){defaults();}
void Settings::defaults(){
 for(int i=0;i<ActionCount;++i)keys[i]=bindings[i].code;
}

int Settings::action(int code) const{
 for(int i=0;i<ActionCount;++i)if(keys[i]==code)return i;
 return -1;
}

int Settings::assign(int id,int code){
 if(id<0||id>=ActionCount||!bindable(code))return -2;
 int previous=action(code);
 if(previous==id)return -1;
 if(previous>=0)keys[previous]=keys[id];
 keys[id]=code;
 return previous;
}

bool Settings::load(){
 const std::string file=path();
 if(file.empty())return false;
 // Bound the amount read even on a damaged config, then commit only if complete.
#ifdef _WIN32
 FILE* f=_wfopen(wide(file).c_str(),L"rb");
 if(!f)return false;
 char buffer[4096];
 long long n=(long long)std::fread(buffer,1,sizeof buffer,f);
 std::fclose(f);
 if(n<=0||n>=(long long)sizeof buffer)return false;
#else
 int fd=open(file.c_str(),O_RDONLY|O_CLOEXEC|O_NONBLOCK);
 if(fd<0)return false;
 char buffer[4096];
 ssize_t n=read(fd,buffer,sizeof buffer);
 close(fd);
 if(n<=0||n>=ssize_t(sizeof buffer))return false;
#endif
 std::string_view data(buffer,n);
 if(data.substr(0,configPrefix.size())!=configPrefix)return false;
 data.remove_prefix(configPrefix.size());
 int version=0;
 auto header=std::from_chars(data.data(),data.data()+data.size(),version);
 if(header.ec!=std::errc{}||version<1||version>configVersion||data.front()=='0'||
    header.ptr==data.data()+data.size()||*header.ptr!='\n')return false;
 data.remove_prefix(header.ptr+1-data.data());
 Settings next;
 bool parsed=visit(next,[&](std::string_view key,auto& value){
  if(data.size()<=key.size()||data.substr(0,key.size())!=key||data[key.size()]!='=')return false;
  data.remove_prefix(key.size()+1);
  int x=0;
  auto end=data.data()+data.size();
  auto r=std::from_chars(data.data(),end,x);
  if(r.ec!=std::errc{}||r.ptr==end||*r.ptr!='\n')return false;
  if constexpr(std::is_same_v<decltype(value),bool&>)if(x!=0&&x!=1)return false;
  value=x;
  data.remove_prefix(r.ptr+1-data.data());
  return true;
 },version);
 if(version<3 && parsed){
  // Upgrade the former X secondary binding. A custom assignment on X wins.
  next.keys[Ultimate]=0;
  if(next.keys[Secondary]==27){
   for(int k:{29,24,28})if(next.action(k)<0){next.keys[Secondary]=k;break;}
   if(next.keys[Secondary]==27)for(int k=4;k<512;++k)
    if(bindable(k)&&next.action(k)<0){next.keys[Secondary]=k;break;}
  }
  for(int k:{27,29,24})if(next.action(k)<0){next.keys[Ultimate]=k;break;}
  for(int k=4;!next.keys[Ultimate]&&k<512;++k)
   if(bindable(k)&&next.action(k)<0)next.keys[Ultimate]=k;
 }
 if(version==1&&parsed){
  // Preserve Ctrl if the player already bound it in 3.1.
  next.keys[Hover]=0;
  for(int k:{224,228})if(next.action(k)<0){next.keys[Hover]=k;break;}
  for(int k=4;!next.keys[Hover]&&k<512;++k)
   if(bindable(k)&&next.action(k)<0)next.keys[Hover]=k;
 }
 // Former slot eight was retired. Never silently turn its owner into a robot.
 if(version<5&&next.model==7)next.model=0;
 if(version<5&&next.model>=10)return false;
 if(!parsed||!data.empty()||!valid(next))return false;
 *this=next;
 return true;
}

bool Settings::save() const{
 const std::string file=path();
 if(file.empty()||!valid(*this))return false;
 std::error_code error;
#ifdef _WIN32
 std::filesystem::create_directories(std::filesystem::path(wide(file)).parent_path(),error);
#else
 std::filesystem::create_directories(std::filesystem::path(file).parent_path(),error);
#endif
 if(error)return false;
 std::string data=std::string(configPrefix)+std::to_string(configVersion)+"\n";
 visit(*this,[&](const char* key,int value){
  data+=key;
  data+='=';
  data+=std::to_string(value);
  data+='\n';
  return true;
 });
 // A failed write or power loss during a write must not truncate a valid config.
#ifdef _WIN32
 const std::wstring target=wide(file),temp=target+L".tmp";
 HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return false;
 DWORD written=0;
 bool complete=WriteFile(h,data.data(),DWORD(data.size()),&written,nullptr)&&
               written==data.size()&&FlushFileBuffers(h);
 bool closed=CloseHandle(h)!=0;
 // Antivirus scanners and the search indexer briefly open new files without
 // delete sharing, which makes the replace fail. Retry for up to ~0.5 s.
 for(int attempt=0;complete&&closed&&attempt<25;++attempt){
  if(MoveFileExW(temp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
  const DWORD e=GetLastError();
  if(e!=ERROR_SHARING_VIOLATION&&e!=ERROR_ACCESS_DENIED&&e!=ERROR_LOCK_VIOLATION)break;
  Sleep(20);
 }
 DeleteFileW(temp.c_str());
 return false;
#else
 std::string temp=file+".XXXXXX";
 int fd=mkstemp(temp.data());
 if(fd<0)return false;
 size_t used=0;
 while(used<data.size()){
  ssize_t n=write(fd,data.data()+used,data.size()-used);
  if(n<0&&errno==EINTR)continue;
  if(n<=0)break;
  used+=size_t(n);
 }
 bool complete=used==data.size()&&fsync(fd)==0;
 bool closed=close(fd)==0;
 if(complete&&closed&&std::rename(temp.c_str(),file.c_str())==0)return true;
 unlink(temp.c_str());
 return false;
#endif
}
