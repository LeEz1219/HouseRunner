#include "settings.hpp"
#include "RunnerFiles.hpp"
#include <chrono>
#include <fstream>
#include <stdexcept>

// Standalone checks only. Never read or write the user's active profile.
void VerifyRunnerProfile() {
    namespace fs=std::filesystem;
    const auto nonce=std::chrono::steady_clock::now().time_since_epoch().count();
    const auto folder=fs::temp_directory_path()/HRFiles::fromUTF8("HouseRunner Verify-\xc3\xa9-"+std::to_string(nonce));
    if(!fs::create_directory(folder)) throw std::runtime_error("Profile test folder unavailable");
    struct Cleanup {
        fs::path dir;
        ~Cleanup(){
            std::error_code ec;
            for(auto filename:{"slots.conf.tmp","slots.conf.bak","slots.conf"})fs::remove(dir/filename,ec);
            fs::remove(dir,ec);
        }
    } cleanup{folder};
    auto fresh=[&]{
        Settings s;
        const auto path=(folder/"slots.conf").u8string();
        s.profileFile.assign(reinterpret_cast<const char*>(path.data()),path.size());
        return s;
    };
    auto a=fresh();
    a.scares=37;a.music=22;a.greenNVG=true;a.records[0]=37;
    a.quality=0;a.width=1600;a.height=900;a.vsync=false;
    a.assign(Forward,a.keys[Back]);
    if(!a.save())throw std::runtime_error("Profile initial save");
    auto b=fresh();
    if(!b.load()||b.quality!=0||!b.greenNVG||b.scares!=37||b.keys[Forward]!=a.keys[Forward])
        throw std::runtime_error("Profile reload");
    a.records[1]=389;a.music=51;a.quality=2;
    if(!a.save())throw std::runtime_error("Profile other session");
    b.records[2]=72;b.sfx=67;
    int prior[3]={};
    if(!b.saveChanges(prior)||prior[1]!=389)throw std::runtime_error("Record merge");
    auto c=fresh();
    if(!c.load()||c.quality!=2||c.records[2]!=72||c.records[1]!=389||c.music!=51||c.sfx!=67)
        throw std::runtime_error("Concurrent profile preferences");
    // A preset edit must not change separate display choices, bindings or records.
    for(int tier:{1,0,2}){
        c.quality=tier;
        auto check=fresh();
        if(!c.saveChanges(prior)||!check.load()||check.quality!=tier||
           check.width!=1600||check.height!=900||check.vsync||!check.blur||
           check.keys[Forward]!=a.keys[Forward]||check.records[0]!=37||
           check.records[1]!=389||check.records[2]!=72||check.music!=51||check.sfx!=67)
            throw std::runtime_error("Graphics preset round trip");
    }
    // Windows stages to .tmp. POSIX uses mkstemp, so block the final
    // rename to a directory instead. Both tests leave slots.conf intact.
    if(!fs::create_directory(folder/"slots.conf.tmp"))throw std::runtime_error("Profile obstruction");
    auto blocked=c;
#ifndef _WIN32
    blocked.profileFile+=".tmp";
#endif
    if(blocked.save())throw std::runtime_error("Profile failed write");
    fs::remove(folder/"slots.conf.tmp");
    for(const auto& entry:fs::directory_iterator(folder))
        if(entry.path().filename()!="slots.conf")throw std::runtime_error("Profile temporary file left behind");
    if(!c.load()||c.records[1]!=389||!c.save())throw std::runtime_error("Profile retry");
    std::ofstream(folder/"slots.conf",std::ios::binary|std::ios::app)<<"invalid\n";
    auto d=fresh();
    if(d.load()||!d.preserve||d.records[1]!=389||!d.save()||!fs::exists(folder/"slots.conf.bak"))
        throw std::runtime_error("Damaged profile recovery");
}
