#pragma once
#include "RunnerFrame.h"
#include <string>

namespace Runner
{
struct WorldFrame;
struct SpatialOutput;
struct Display
{
    bool playing=true, capture=false, typing=false, resize=false, fullscreen=false, syncChanged=false, vsync=false;
    int width=1280, height=720, quality=1;
};
class Session
{
public:
    Session(const std::string& data,const std::string& profile,const std::string& gpu,bool sound);
    ~Session();
    void setSize(int w,int h);
    void key(int id,bool down,bool repeated,int x,int y,uint32_t ms);
    void pointer(int x,int y,int dx,int dy);
    void text(char letter);
    void wheel(int direction);
    void focusLost();
    void advance(float dt);
    Display display();
    void use1920Window();
    void audio(float* out,int samples);
    void spatial(SpatialOutput* output,bool test=false);
    void save();
    std::string checks(bool day = false,std::string* daySummary = nullptr);
    bool bedChecks(std::string& report);
    const char* screenName() const;
    std::string warning() const;
    void scene(int index);
    const WorldFrame& world() const;
    void prepare(int width,int height);
    std::shared_ptr<Frame> paint(int width,int height);
private:
    struct State;
    std::unique_ptr<State> state;
};
}
