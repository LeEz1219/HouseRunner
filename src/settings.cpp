#include "settings.hpp"
#include "sdl.hpp"
#include "roster.hpp"
#include <algorithm>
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
 {"Move forward",Key::W}, {"Strafe left",Key::A}, {"Move back",Key::S}, {"Strafe right",Key::D},
 {"Sprint",Key::LeftShift}, {"Jump",Key::Space}, {"Wall grip",Key::E}, {"Primary attack",Key::Q},
 {"Secondary attack",Key::Z}, {"Respawn",Key::R}, {"Repair room",Key::T}, {"Travel map",Key::M},
 {"Characters",Key::C}, {"Bright",Key::One}, {"Theater",Key::Two}, {"Night vision",Key::Three},
 {"Toggle HUD",Key::H}, {"Fullscreen",Key::F}, {"Show FPS",Key::F3}, {"Cycle quality",Key::F4},
 {"Toggle sound",Key::J}, {"VSync",Key::V}, {"Lens blur",Key::B}, {"Console",Key::F2},
 {"Pause",Key::P}, {"Quit in pause",Key::K}, {"Hover",Key::LeftCtrl}, {"Ultimate",Key::X}, {"Class trait",Mouse::Middle}
};
static_assert(std::size(bindings)==ActionCount);

bool bindable(int code){
 if(code==Mouse::Middle||code==Mouse::Side1||code==Mouse::Side2)return true;
 // Esc, backquote, F11, camera arrows and keypad travel stay available.
 if(code<Key::First||code>=Key::Count||code==Key::Escape||code==Key::Backquote||code==Key::F11||
    Key::arrow(code)||(code>=Key::Keypad1&&code<=Key::Keypad9))return false;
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
// The profile path under %APPDATA%, kept as UTF-8 for the narrow-string API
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

// Parse a complete profile into a default-initialized Settings. Any defect
// rejects the whole file, so a partial profile is never applied.
bool parse(std::string_view data,Settings& next){
 if(data.substr(0,configPrefix.size())!=configPrefix)return false;
 data.remove_prefix(configPrefix.size());
 int version=0;
 auto header=std::from_chars(data.data(),data.data()+data.size(),version);
 if(header.ec!=std::errc{}||version<1||version>configVersion||data.front()=='0'||
    header.ptr==data.data()+data.size()||*header.ptr!='\n')return false;
 data.remove_prefix(header.ptr+1-data.data());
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
  if(next.keys[Secondary]==Key::X){
   for(int k:{Key::Z,Key::U,Key::Y})if(next.action(k)<0){next.keys[Secondary]=k;break;}
   if(next.keys[Secondary]==Key::X)for(int k=Key::First;k<Key::Count;++k)
    if(bindable(k)&&next.action(k)<0){next.keys[Secondary]=k;break;}
  }
  for(int k:{Key::X,Key::Z,Key::U})if(next.action(k)<0){next.keys[Ultimate]=k;break;}
  for(int k=Key::First;!next.keys[Ultimate]&&k<Key::Count;++k)
   if(bindable(k)&&next.action(k)<0)next.keys[Ultimate]=k;
 }
 if(version==1&&parsed){
  // Preserve Ctrl if the player already bound it in 3.1.
  next.keys[Hover]=0;
  for(int k:{Key::LeftCtrl,Key::RightCtrl})if(next.action(k)<0){next.keys[Hover]=k;break;}
  for(int k=Key::First;!next.keys[Hover]&&k<Key::Count;++k)
   if(bindable(k)&&next.action(k)<0)next.keys[Hover]=k;
 }
 // Former slot eight was retired. Never silently turn its owner into a robot.
 if(version<5&&next.model==7)next.model=0;
 if(version<5&&next.model>=10)return false;
 return parsed&&data.empty()&&valid(next);
}

// Personal bests cannot be recreated, unlike bindings or display options.
// Recover them from complete "key=value" lines of a rejected HouseRunner
// profile, whatever its version or other defects, and never lower a best.
void salvage(std::string_view data,int (&records)[3]){
 if(data.substr(0,configPrefix.size())!=configPrefix)return;
 constexpr std::string_view keys[]={"easyBest=","mediumBest=","hardBest="};
 for(size_t end;(end=data.find('\n'))!=std::string_view::npos;data.remove_prefix(end+1)){
  const auto line=data.substr(0,end);
  for(int i=0;i<3;++i){
   if(line.substr(0,keys[i].size())!=keys[i])continue;
   const auto value=line.substr(keys[i].size());
   int x=0;
   auto r=std::from_chars(value.data(),value.data()+value.size(),x);
   if(r.ec==std::errc{}&&r.ptr==value.data()+value.size()&&x>records[i])records[i]=x;
  }
 }
}

#ifdef _WIN32
// Antivirus scanners and the search indexer briefly open new files without
// delete sharing, which makes a replace fail. Retry for up to ~0.5 s.
// Returns 0 on success, otherwise the last Win32 error.
DWORD move(const std::wstring& from,const std::wstring& to){
 DWORD e=0;
 for(int attempt=0;attempt<25;++attempt){
  if(MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return 0;
  e=GetLastError();
  if(e!=ERROR_SHARING_VIOLATION&&e!=ERROR_ACCESS_DENIED&&e!=ERROR_LOCK_VIOLATION)break;
  Sleep(20);
 }
 return e?e:ERROR_GEN_FAILURE;
}
#endif
}

const char* actionName(int id){
 return id>=0&&id<ActionCount?bindings[id].name:"?";
}

std::string keyName(int code){
 switch(code){
 case Key::Enter:return "Enter";    case Key::Escape:return "Esc";    case Key::Backspace:return "Bksp";
 case Key::PrintScreen:return "PrtScr";   case Key::ScrollLock:return "ScrLk";  case Key::Menu:return "Menu";
 case Key::LeftCtrl:return "L Ctrl";   case Key::RightCtrl:return "R Ctrl";
 case Key::LeftShift:return "L Shift";  case Key::RightShift:return "R Shift";
 case Key::LeftAlt:return "L Alt";    case Key::RightAlt:return "R Alt";
 case Key::LeftSuper:return "L Super";  case Key::RightSuper:return "R Super";
 case Mouse::Left:return "LMB";      case Mouse::Middle:return "MMB";   case Mouse::Right:return "RMB";
 case Mouse::Side1:return "Mouse 4";  case Mouse::Side2:return "Mouse 5";
 }
 const char* name=code>=Key::First&&code<Key::Count?SDL_GetScancodeName(code):nullptr;
 if(!name||!*name)return "?";
 std::string label=name;
 if(label.compare(0,7,"Keypad ")==0)label.replace(0,7,"KP ");
 // Keep uncommon media controls and extended keypad labels inside HUD badges.
 return label.size()<=8?label:"Key "+std::to_string(code);
}

ProfileValues::ProfileValues(){defaults();}
void ProfileValues::defaults(){
 for(int i=0;i<ActionCount;++i)keys[i]=bindings[i].code;
}

int ProfileValues::action(int code) const{
 for(int i=0;i<ActionCount;++i)if(keys[i]==code)return i;
 return -1;
}

int ProfileValues::assign(int id,int code){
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
 // Only a missing file means "no profile". Anything else that exists but
 // cannot be used is kept aside before the next save replaces it.
 char buffer[4096];
#ifdef _WIN32
 FILE* f=_wfopen(wide(file).c_str(),L"rb");
 if(!f){preserve=errno!=ENOENT;return false;}
 long long n=(long long)std::fread(buffer,1,sizeof buffer,f);
 if(std::ferror(f))n=-1;
 std::fclose(f);
#else
 int fd=open(file.c_str(),O_RDONLY|O_CLOEXEC|O_NONBLOCK);
 if(fd<0){preserve=errno!=ENOENT&&errno!=ENOTDIR;return false;}
 ssize_t n=read(fd,buffer,sizeof buffer);
 close(fd);
#endif
 const std::string_view data(buffer,n>0?size_t(n):0);
 Settings next;
 if(n>0&&n<(long long)sizeof buffer&&parse(data,next)){
  *this=next;stored=baseline=*this;
  return true;
 }
 salvage(data,records);
 preserve=true;
 return false;
}

bool Settings::saveChanges(int (&priorRecords)[3]){
 if(!valid(*this))return false;
 Settings disk;
 const bool loaded=disk.load();
 for(int i=0;i<3;++i){
  priorRecords[i]=disk.records[i];
  records[i]=std::max(records[i],disk.records[i]);
 }
 if(!loaded){
  // A rejected file can still contain records. Keep the original as usual,
  // and rebuild from the last known profile.
  preserve=preserve||disk.preserve;
  static_cast<ProfileValues&>(disk)=stored;
  disk.preserve=preserve;
 }
 // Write only local edits over the recovered profile. Do not apply another
 // hero, body, display mode or key layout to a running game during a retry.
 using P=ProfileValues;
 for(auto field:{&P::model,&P::size,&P::hitbox,&P::width,&P::height,&P::quality,
                 &P::gpu,&P::sensitivity,&P::music,&P::sfx,&P::scares})
  if(this->*field!=baseline.*field)disk.*field=this->*field;
 for(auto field:{&P::fullscreen,&P::vsync,&P::mute,&P::blur,&P::stats,&P::greenNVG})
  if(this->*field!=baseline.*field)disk.*field=this->*field;
 for(int i=0;i<3;++i){
  if(cycle.seconds[i]!=baseline.cycle.seconds[i])disk.cycle.seconds[i]=cycle.seconds[i];
  disk.records[i]=records[i];
 }
 // Reapply swaps through assign so two actions cannot share a key.
 for(int i=0;i<ActionCount;++i)if(keys[i]!=baseline.keys[i])disk.assign(i,keys[i]);
 if(!disk.save())return false;
 baseline=*this;stored=disk;preserve=false;
 return true;
}

bool Settings::save(){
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
 // A rejected profile moves to demo3.conf.bak only once the replacement is
 // complete on disk. If that move fails, the original stays in place.
#ifdef _WIN32
 const std::wstring target=wide(file),temp=target+L".tmp";
 HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return false;
 DWORD written=0;
 bool complete=WriteFile(h,data.data(),DWORD(data.size()),&written,nullptr)&&
               written==data.size()&&FlushFileBuffers(h);
 bool closed=CloseHandle(h)!=0;
 if(complete&&closed){
  const DWORD kept=preserve?move(target,target+L".bak"):0;
  if((kept==0||kept==ERROR_FILE_NOT_FOUND)&&move(temp,target)==0){stored=baseline=*this;preserve=false;return true;}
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
 if(complete&&closed&&
    (!preserve||std::rename(file.c_str(),(file+".bak").c_str())==0||errno==ENOENT)&&
    std::rename(temp.c_str(),file.c_str())==0){
  stored=baseline=*this;preserve=false;
  return true;
 }
 unlink(temp.c_str());
 return false;
#endif
}
