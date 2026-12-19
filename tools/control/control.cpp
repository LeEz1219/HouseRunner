// Medium control on the unmodified demo3.7 runtime. Only the simulated player
// and this harness are new. Copy tests/player_bot.hpp from demo3.8 into the
// 3.7 tests directory. From the demo3.7 root, compile after building the game:
//   g++ -O3 -DNDEBUG -fno-math-errno -std=c++17 -pthread -Itests control.cpp $(find .build -maxdepth 1 -name '*.o' ! -name main.o) -l:libGL.so.1 -l:libSDL2-2.0.so.0 -o .build/control
//   .build/control > baseline.csv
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
