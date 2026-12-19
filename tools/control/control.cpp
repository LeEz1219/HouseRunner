// Frozen Medium control harness. Its output uses a separate CSV schema.
// Consult docs/lab/medium-control.csv for the recorded control cohort.
#include "player_bot.hpp"
#include "room_fixture.hpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
int main(int argc,char**argv){
    const int first=argc>1?std::atoi(argv[1]):0;
    const int end=argc>2?std::atoi(argv[2]):heroCount;
    check(first>=0&&first<end&&end<=heroCount,"Invalid hero range");
    Renderer renderer;
    renderer.room=loadRoom();
    auto state=std::make_unique<Game>(renderer);
    auto& game=*state;
    game.initialLocation=1;  // coffee table
    constexpr int cap=30*60*tickRate;
    std::puts("difficulty,hero,seed,seconds,died,kills");
    for(int id=first;id<end;++id){
        const unsigned seed=31001u+id;
        game.beginRun(true,1,seed);
        check(game.equip(id,100,100,true),"Cannot equip hero");
        PlayerBot player(seed,1,true);
        while(game.run.ticks<cap&&game.page==Play)player.step(game);
        check(game.run.ticks==cap||game.page==GameOver,"Premature exit");
        std::printf("Medium,%s,%u,%.6f,%d,%d\n",roster[id].name,seed,
                    double(game.run.ticks)/tickRate,int(game.page==GameOver),game.fauna.kills);
        std::fflush(stdout);
    }
}
