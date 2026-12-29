#include "RunnerSession.h"
#include "RunnerWorld.h"
#include "Game/game.hpp"
#include "Game/RunnerChecks.hpp"

namespace Runner
{
struct Session::State
{
    Encoder resources;
    WorldFrame snapshot;
    std::shared_ptr<Frame> overlay;
    Renderer renderer;
    UI ui;
    Window window;
    std::unique_ptr<Game> game;
    float elapsed=0;
    int inspection=-1;
    bool audioTested=false;
    void send(Event event){game->input(&window,event);}
};

Session::Session(const std::string& data,const std::string& profile,const std::string& gpu,bool sound)
    :state(std::make_unique<State>())
{
    HRFiles::setRoot(data);
    State& s=*state;
    activeEncoder=&s.resources;
    s.renderer.init();
    s.renderer.initFauna();
    s.ui.init();
    s.game=std::make_unique<Game>(s.renderer);
    s.game->initialize(s.window,profile,gpu,sound);
}
Session::~Session()=default;
void Session::save()
{
    auto& g=*state->game;
    g.endSlide();
    if(g.unsaved) g.flushSettings();
}
std::string Session::warning() const{return state->game->warning;}
void Session::setSize(int w,int h)
{
    if(w>0&&h>0){state->window.width=w;state->window.height=h;}
}
void Session::key(int id,bool down,bool repeated,int x,int y,uint32_t ms)
{
    Event e{};e.time=ms;
    if(id>=Mouse::Left&&id<=Mouse::Side2){
        e.type=down?EventType::ButtonDown:EventType::ButtonUp;
        e.button.id=B(id-Mouse::Base);e.button.x=x;e.button.y=y;
    }else{
        e.type=down?EventType::KeyDown:EventType::KeyUp;
        e.key.scan=id;e.key.repeat=repeated;
    }
    state->send(e);
}
void Session::pointer(int x,int y,int dx,int dy)
{
    Event e{};e.type=EventType::Motion;
    e.motion.x=x;e.motion.y=y;e.motion.dx=dx;e.motion.dy=dy;
    e.motion.buttons=state->game->heldButtons;
    state->send(e);
}
void Session::text(char letter)
{
    Event e{};e.type=EventType::Text;e.text[0]=letter;state->send(e);
}
void Session::wheel(int direction)
{
    Event e{};e.type=EventType::Wheel;e.wheel.y=direction;state->send(e);
}
void Session::focusLost()
{
    Event e{};e.type=EventType::WindowChange;e.win.id=WindowChange::FocusLost;state->send(e);
}
void Session::advance(float dt)
{
    // The world can have a live pawn before the first viewport paint.
    if(Collision)Collision->InstallBedClosures(state->game->m.bedSections());
    state->elapsed+=state->game->advance(dt);
}
Display Session::display()
{
    auto& g=*state->game;
    auto& w=state->window;
    Display result{g.playing,g.page==Play,g.page==Console,w.resize,g.fullscreen,w.syncChanged,g.vsync,g.prefs.width,g.prefs.height,g.r.quality};
    w.syncChanged=w.resize=false;
    return result;
}
void Session::use1920Window()
{
    // Launch override only. A later preset edit must not overwrite the player's
    // saved display preferences unless they also change the display controls.
    auto& g=*state->game;
    g.prefs.width=1920;g.prefs.height=1200;
    g.fullscreen=g.prefs.fullscreen=false;
    g.prefs.sessionOnly();
    g.resizeDisplay(&state->window);
}
void Session::audio(float* out,int samples)
{
    auto& g=*state->game;
    g.audio.render(out,samples/2);
    if(g.muted.load())std::fill_n(out,samples,0.f);
    else if(samples%2)out[samples-1]=0;
}
void Session::spatial(SpatialOutput* output,bool test)
{
    auto& g=*state->game;
    auto& animals=g.audio.fauna;
    animals.spatial=output;
    if(!output)return;
    AcousticFrame frame;
    static_assert(speciesCount==std::tuple_size_v<decltype(frame.source)>);
    frame.playing=g.page==Play;
    frame.wildlife=g.fauna.enabled;
    const auto& body=g.m.pose.center;
    frame.listener={body.x,body.y,body.z};
    frame.muted=g.muted.load(std::memory_order_relaxed);
    frame.sfx=g.prefs.sfx;
    frame.impactLevel=g.audio.impactLevel();
    if(frame.playing&&frame.wildlife){
        for(int i=0;i<speciesCount;++i){
            const V p=g.fauna.center(i);
            frame.source[i]={p.x,p.y,p.z,len(p-g.m.pose.center)};
        }
    }
    output->update(frame);
    if(test && frame.playing && frame.wildlife && !state->audioTested){
        // Probe only a disposable, silenced tour. Use real spawned species,
        // simulation positions and the same emit path as normal gameplay.
        state->audioTested=true;
        int previous=-1;
        for(int n=0;n<2;++n){
            int index=-1;
            float nearest=SpatialCue::Radius;
            for(int i=0;i<speciesCount;++i){
                if(i!=previous && g.fauna.actors[i].spawned && frame.source[i].metres<nearest){
                    nearest=frame.source[i].metres;index=i;
                }
            }
            if(index<0)break;
            g.fauna.emit(index,n?FaunaAudio::Attack:FaunaAudio::Alert);
            previous=index;
        }
    }
}
const WorldFrame& Session::world() const { return state->snapshot; }
void Session::prepare(int width,int height)
{
    activeEncoder=&state->resources;
    state->game->paint(state->ui,std::min(.08333f,state->elapsed),width,height);
    state->elapsed=0;
    auto next=state->resources.submit();
    if(state->overlay)for(auto& item:state->overlay->resources)
        if(item.kind==Kind::Image)next->resources.push_back(std::move(item));
    state->overlay=std::move(next);
    auto& s=state->snapshot;const auto& g=*state->game;const auto& m=g.m;
    auto vec=[](V p){return Vec{p.x,p.y,p.z};};
    Camera cam=m.camera;
    if(g.front){
        cam.eye.z+=.019f;cam.forward=unit(cam.forward+cam.up*.12f);
        cam.up=unit(cross(cam.right,cam.forward));
    }
    s.eye=vec(cam.eye);s.forward=vec(cam.forward);s.right=vec(cam.right);s.up=vec(cam.up);
    s.center=vec(m.pose.center);s.facing=vec(m.pose.facing);s.bodyUp=vec(m.pose.up);
    s.radius=m.radius;s.scale=m.size;s.grip=m.grip;s.flying=m.flying;s.hovering=m.hovering;
    s.phasing=m.phasing;s.grounded=m.pose.grounded;s.location=m.location;
    s.playing=g.page==Play;s.front=g.front;s.showHero=!g.front&&cam.show;s.hero=g.hero;
    s.mode=g.front?0:g.mode;s.quality=g.r.quality;s.exposure=g.r.exposure;s.lens=g.r.aperture>0;s.greenNVG=g.r.greenNVG;
    s.daylightBlend=g.front?-1:g.r.daylightBlend;
    s.impact=vec(g.d.impactPoint);s.impactCount=g.d.impactCount;s.impactRadius=g.d.impactRadius;
    s.repair=s.serial!=g.d.serial&&!g.d.removed;s.serial=g.d.serial;
    if(s.revision!=g.r.room.revision||s.gone.empty()){
        s.revision=g.r.room.revision;s.gone.clear();
        for(const Piece& piece:g.r.room.pieces)s.gone.push_back(piece.gone);
    }
    s.effects.clear();
    auto copy=[&](const Instance& p){s.effects.push_back({vec(p.center),vec(p.ax),vec(p.ay),vec(p.az),vec(p.color),p.coat});};
    for(const auto& p:g.d.parts)copy(p);
    for(const auto& p:g.r.strikes)copy(p);
    s.webs.clear();
    for(const auto& web:g.r.webs)s.webs.push_back({vec(web.feet),web.length});
    CaptureCharacterFrame(s.characters,g);
    if(state->inspection>=0){
        // Composition checks at real map coordinates. Only the verification
        // route can select these. No meshes, material overrides or lights spawn.
        static const V shots[][2]={
            {{.359f,-.166f,.561f},{.19f,-.060f,.586f}},
            {{3.20f,.516f,.446f},{3.28f,.85f,.395f}},
            {{1.071f,1.302f,.906f},{1.081f,1.539f,.733f}},
            {{.179f,-.328f,.123f},{.034f,-.129f,.162f}},
            {{4.571f,-.905f,.585f},{4.25f,-.93f,.515f}},
            {{1.061f,-.255f,.335f},{1.45f,-1.182f,.285f}},
            {{-.276f,-.459f,.729f},{-.82f,-.603f,.553f}},
            {{1.68f,-.306f,1.045f},{2.245f,-1.14f,.89f}},
            {{4.648f,-.19f,1.206f},{5.416f,1.611f,.85f}},
            {{1.69f,.31f,.79f},{-.07f,-.19f,.39f}}
        };
        const auto& View=shots[state->inspection];
        const V Aim=unit(View[1]-View[0]),Side=unit(cross(Aim,V{0,0,1}));
        s.eye=vec(View[0]);s.forward=vec(Aim);s.right=vec(Side);s.up=vec(cross(Side,Aim));
        s.lens=false;s.characters.Hero.Index=-1;
    }
}
std::shared_ptr<Frame> Session::paint(int width,int height)
{
    if(!state->overlay)prepare(width,height);
    return std::move(state->overlay);
}
const char* Session::screenName() const
{
    const char* names[]={"Play","Pause","Map","Console","Cast","Bindings","Graphics","Title","Guide","Setup","Results","Scares"};
    return names[state->game->page];
}
std::string Session::checks(bool day,std::string* daySummary)
{
    activeEncoder=&state->resources;
    return RunRunnerChecks(*state->game,state->window,day,daySummary);
}

bool Session::bedChecks(std::string& report)
{
    return RunBedChecks(*state->game,report);
}

// Deterministic preview route for -RunnerTour, using a disposable profile.
// The same scene and UI methods supply the output as in live play.
void Session::scene(int index)
{
    auto& g=*state->game;
    if(index>=22&&index<32){g.light(0);state->inspection=index-22;return;}
    if(index>=100&&index<100+CharacterCount){
        const int Id=index-100;
        if(Id<FirstAnimal){
            if(g.page!=Cast)g.change(Cast);
            g.choose(Id);g.previewFlight=Id%2==0;
        }else if(Id<FirstScare){
            if(g.page!=Guide)g.change(Guide);
            g.guide.specimen=Id-FirstAnimal;g.guide.clip=Id%6;g.previewAge=.16f;
        }else{
            if(g.page!=ScareGuide)g.change(ScareGuide);
            g.scareGuide.entry=Id-FirstScare;g.scareGuide.age=.32f;
        }
        return;
    }
    switch(index)
    {
        case 1:g.beginRun(false,1,153);break;
        case 2:g.change(Map);break;
        case 3:g.change(Cast);g.choose(22);break;
        case 4:g.change(Guide);g.guide.specimen=14;break;
        case 5:g.change(ScareGuide);g.scareGuide.preview(g,2);g.scareGuide.age=.38f;break;
        case 6:g.change(Play);g.travel(7);g.light(2);g.quality(0);break;
        case 7:g.change(Play);g.light(0);g.quality(2);g.travel(4);g.command("blast 0.15");break;
        case 8:g.returnToTitle();g.change(SurvivalSetup);break;
        case 9:g.beginRun(true,1,153);g.directorHud=true;break;
        // Timed gameplay views keep the normal HUD and use a repeatable start.
        case 32:case 33:g.beginRun(true,index-31,153);break;
        case 10:g.change(Pause);break;
        case 11:g.change(Bindings);break;
        case 12:g.change(Graphics);break;
        case 13:g.change(Console);break;
        case 14:g.fauna.slayer=9;g.change(GameOver);break;
        case 17:g.travel(7);break;
        case 18:g.travel(4);break;
        case 19:g.travel(2);break;
        case 20:g.travel(5);break;
        case 21:g.travel(1);g.light(1);break;
        case 16:g.travel(0);g.m.look(3.14159265f+2.44f,0);g.m.teleport({1.425f,-1.29f,g.m.radius+.00005f});break;
        case 15:g.returnToTitle();break;
        default:break;
    }
}
}
