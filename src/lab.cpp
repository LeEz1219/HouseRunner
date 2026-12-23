// Headless full-session test. Run before creating the window, GL or audio
// threads. Workers share the read-only apartment geometry via copy on write.
#include "../tests/player_bot.hpp"
#include "../tests/room_fixture.hpp"
#include <charconv>
#include <memory>
#include <iomanip>
#ifndef _WIN32
#include <unistd.h>
#include <sys/wait.h>
#endif
#include <cerrno>
#include <cstring>

namespace {
constexpr const char* profiles[]={"beginner","ordinary","experienced","expert","exploit"};
struct Experiment {
    int tier=1,profile=1,runs=1,jobs=1,minutes=0,first=0,hero=-1,spawn=1;
    unsigned seed=31001,stride=1;
    bool traits=true;
    CycleSettings schedule{};
};
int integer(const std::string& s,int low,int high){
    int v;
    auto end=s.data()+s.size();
    auto res=std::from_chars(s.data(),end,v);
    if(res.ec!=std::errc()||res.ptr!=end||v<low||v>high)
        throw std::runtime_error("Value outside allowed range: "+s);
    return v;
}
Experiment parseLab(int argc,char** argv){
    Experiment a;
    if(argc<3)throw std::runtime_error("Use --balance easy|medium|hard");
    const std::string tier=argv[2];
    if(tier=="easy")a.tier=0;
    else if(tier=="hard")a.tier=2;
    else if(tier!="medium")throw std::runtime_error("Invalid tier");
    for(int i=3;i<argc;i++){
        const std::string key=argv[i];
        if(key=="--no-traits"){a.traits=false;continue;}
        if(++i>=argc)throw std::runtime_error("Missing value for "+key);
        std::string v=argv[i];
        if(key=="--runs")a.runs=integer(v,1,100000);
        else if(key=="--jobs")a.jobs=integer(v,1,32);
        else if(key=="--minutes")a.minutes=integer(v,1,1440);
        else if(key=="--seed")a.seed=integer(v,1,2000000000);
        else if(key=="--stride")a.stride=integer(v,1,1000000);
        else if(key=="--first")a.first=integer(v,0,10000000);
        else if(key=="--character")a.hero=integer(v,1,heroCount)-1;
        else if(key=="--travel")a.spawn=integer(v,1,9)-1;
        else if(key=="--cycle"){
            std::istringstream in(v);char l,r;
            auto& s=a.schedule.seconds;
            if(!(in>>s[0]>>l>>s[1]>>r>>s[2])||l!=','||r!=','||!in.eof()||!a.schedule.valid())
                throw std::runtime_error("Invalid phase lengths. Use --cycle 300,180,120");
        }else if(key=="--profile"){
            int p=0;while(p<5&&v!=profiles[p])++p;
            if(p==5)throw std::runtime_error("Unknown player profile");
            a.profile=p;
        }else throw std::runtime_error("Unknown experiment option "+key);
    }
    if(a.seed+uint64_t(a.first+a.runs-1)*a.stride>UINT32_MAX)
        throw std::runtime_error("Seed sequence would overflow");
    a.jobs=std::min(a.runs,a.jobs);
    if(!a.minutes)a.minutes=(a.schedule.total()*(a.tier==0?10:a.tier==1?4:3)+59)/60;
    return a;
}
std::string trial(Renderer& r,const Experiment& a,int index){
    int id=a.hero>=0?a.hero:index%heroCount;
    unsigned seed=a.seed+a.stride*index;
    auto state=std::make_unique<Game>(r);
    auto& g=*state;
    g.prefs.cycle=a.schedule;g.initialLocation=a.spawn;
    g.beginRun(true,a.tier,seed);
    check(g.equip(id,100,100,true),"Cannot equip hero");
    g.captured=true;
    PlayerBot bot(seed,a.profile,a.traits);
    auto& f=g.fauna;auto& stats=f.pace.stats;
    int trait=0,guard=0,guardRun=0,maxGuard=0,air=0,airRun=0,maxAir=0,scares=0;
    const int cap=a.minutes*60*tickRate;
    while(g.page==Play&&g.run.ticks<cap){
        trait+=g.traitLeft>0;
        if(f.guarded){++guard;maxGuard=std::max(maxGuard,++guardRun);}else guardRun=0;
        bot.step(g);
        if(g.m.flying){++air;maxAir=std::max(maxAir,++airRun);}else airRun=0;
        scares+=g.run.scares.remaining==ScareTrack::duration;
    }
    int damage=stats.damage[0]+stats.damage[1]+stats.damage[2];
    check(damage==100+stats.healing-f.health,"Health accounting failure");
    bool died=g.page==GameOver;
    check(died||g.run.ticks==cap,"Unexpected simulation stop");
    std::ostringstream out;
    const auto& t=a.schedule.seconds;
    out<<difficultyNames[a.tier]<<','<<seed<<','<<roster[id].name<<','<<heroClasses[roster[id].classId].name
       <<','<<profiles[a.profile]<<','<<a.traits<<','<<t[0]<<','<<t[1]<<','<<t[2]<<','<<a.minutes*60
       <<std::fixed<<std::setprecision(5)<<','<<double(g.run.ticks)/tickRate<<','<<died<<','<<f.kills<<','<<damage;
    for(int n:stats.damage)out<<','<<n;
    out<<','<<stats.healing<<','<<stats.traitHealing<<','<<stats.prevented;
    for(int n:{trait,guard,maxGuard,air,maxAir})out<<','<<double(n)/tickRate;
    for(int n:{bot.flights,bot.taps,bot.charged,bot.secondaries,bot.ultimates,bot.ultKills,bot.maxChain,
               bot.traits,stats.hunts,stats.attacks,stats.hits,stats.dispatches})out<<','<<n;
    out<<','<<f.pace.longestQuiet<<','<<scares<<','<<(died&&f.slayer>=0?wildlife[f.slayer].name:"")<<','<<a.spawn+1<<','<<stats.remoteCalls<<','<<stats.remoteOrders<<','<<stats.unsensedCalls
       <<','<<stats.routes<<','<<stats.replans<<','<<stats.reroutes
       <<','<<stats.reliefSeconds<<','<<stats.searchSeconds<<','<<stats.contactSeconds
       <<','<<stats.longGap<<','<<stats.peakMenace<<'\n';
    return out.str();
}
}
int survivalLab(int argc,char** argv){
    auto a=parseLab(argc,argv);
    Renderer room;room.room=loadRoom();
    constexpr const char* columns="difficulty,seed,hero,class,profile,traits_enabled,day_s,afternoon_s,night_s,limit_s,seconds,died,kills,damage,day_damage,afternoon_damage,night_damage,healing,trait_healing,prevented,trait_s,guard_s,max_guard_s,flight_s,max_flight_s,flights,taps,charged,secondaries,ultimates,ult_kills,max_chain,traits,hunts,attacks,hits,dispatches,quiet_s,scares,killer,spawn,remote_calls,remote_orders,unsensed_calls,routes,replans,reroutes,relief_s,searches_s,contact_s,long_gap_s,peak_menace";
#ifdef _WIN32
    // Game mutates room pieces. Reuse the same reset path as a POSIX worker,
    // without sharing mutable world state or depending on fork under Windows.
    if(a.jobs>1)std::fputs("Running balance trials sequentially on Windows.\n",stderr);
    puts(columns);
    for(int i=0;i<a.runs;++i){
        const auto row=trial(room,a,a.first+i);
        check(std::fputs(row.c_str(),stdout)>=0,"Cannot write balance result");
    }
#else
    std::vector<pid_t> pids;
    std::vector<FILE*> files;
    bool ok=true;
    for(int j=0;j<a.jobs;++j){
        FILE* f=std::tmpfile();
        if(!f){ok=false;break;}
        files.push_back(f);
        auto child=fork();
        if(child<0){ok=false;break;}
        if(!child){
            try{
                for(int i=j;i<a.runs;i+=a.jobs){
                    const auto result=trial(room,a,a.first+i);
                    if(fputs(result.c_str(),f)<0||fflush(f))_exit(2);
                }
                _exit(0);
            }catch(const std::exception& e){
                fprintf(stderr,"Trial failed: %s\n",e.what());_exit(1);
            }
        }
        pids.push_back(child);
    }
    for(pid_t pid:pids){
        int status=0;pid_t done;
        do done=waitpid(pid,&status,0);while(done<0&&errno==EINTR);
        if(done<0||!WIFEXITED(status)||WEXITSTATUS(status))ok=false;
    }
    if(!ok)throw std::runtime_error("Could not finish all balance workers");
    for(auto* f:files)rewind(f);
    puts(columns);
    char row[2048];
    for(int i=0;i<a.runs;i++){
        check(fgets(row,sizeof row,files[i%a.jobs])!=nullptr,"Missing simulation output");
        fputs(row,stdout);
    }
    for(auto* f:files)fclose(f);
#endif
    return 0;
}
