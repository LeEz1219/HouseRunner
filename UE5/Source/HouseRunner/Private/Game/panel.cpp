#include "game.hpp"
#include "../RunnerQuality.h"

namespace {
using std::string;
using std::to_string;
constexpr U white=0xfffaffff,ink=0xff171815,soft=0xffc2caca,mint=0xffc2f36a;
constexpr U tile=0xff2d2620,stripe=0xff28221c,quiet=0xffb3a79a,rule=0xff453c34,keyFill=0xff443b32;
constexpr U danger=0xff9f99ff;

// The pages in the order of the tabs and of the pause menu. A sixth entry
// quits in both.
constexpr Page tabs[]={Play,Cast,Bindings,Graphics,Map};
constexpr int tabCount=int(std::size(tabs))+1,quitTab=tabCount-1;
constexpr float tabWidth=180;
constexpr Box tabStrip{-540,-301,tabWidth*tabCount,48};

constexpr Rows pauseMenu{86,-205,454,74,tabCount};
constexpr Box mainMenu{-540,263,235,44},fieldGuide{259,263,281,44};

constexpr int controlsOrder[]={Forward,Left,Back,Right,Sprint,Jump,Hover,Grip,Primary,Secondary,Respawn,Repair,TravelMap,Characters,
    Light1,Light2,Light3,ToggleHUD,Fullscreen,ToggleFPS,CycleQuality,ToggleSound,ToggleVSync,ToggleBlur,OpenConsole,PauseMenu,QuitGame,Ultimate,ClassTrait};
static_assert(std::size(controlsOrder)==ActionCount);
constexpr int sliderCount=4;
constexpr Rows sliderCard(int i){return {-540.f+275*i,rowTop,255,67,1};}
constexpr Rows bindColumn(int i){return {i?10.f:-540.f,bindTop,530,bindPitch,bindRows};}
// The free place at the end of the second column.
constexpr Rows cycleLink{10,bindTop+14*bindPitch,530,bindPitch,1};
constexpr Box resetKeys{296,264,244,42};
float sliderPosition(const Settings& prefs,int i){
    return i==0?std::log(prefs.sensitivity/10.f)/std::log(40.f):prefs.slider(i)*.01f;
}

constexpr int graphicsOrder[]={8,0,1,2,3,4,5,6,7,9};
constexpr const char* graphicsLabels[]={"Target resolution","Display mode","Detail preset","Vertical sync","Lens blur","FPS and timing","Sound","Room lighting","GPU selection","NVG phosphor"};
static_assert(std::size(Runner::RenderPercent)==std::size(tiers));
constexpr int videoRows=int(std::size(graphicsOrder));
static_assert(videoRows==std::size(graphicsLabels));
constexpr Rows videoOptions{-540,rowTop,640,videoPitch,videoRows};

void chevron(UI& u,float x,float y,float size,int direction,U c){
    u.line(x-size*.5f*direction,y-size,x+size*.5f*direction,y,2.3f,c);
    u.line(x+size*.5f*direction,y,x-size*.5f*direction,y+size,2.3f,c);
}

void pauseIcon(UI& u,int id,float x,float y,U c){
    auto stroke=[&](float a,float b,float d,float e){u.line(x+a,y+b,x+d,y+e,2.2f,c);};
    switch(id){
    case 0:
        stroke(-6,-10,10,0);stroke(10,0,-6,10);stroke(-6,11,-6,-11);
        break;
    case 1:
        u.ring(x,y-5,5,2.2f,c);
        stroke(-10,9,-7,4);stroke(-7,4,7,4);stroke(7,4,10,9);stroke(10,9,-10,9);
        break;
    case 2:
        stroke(-12,-8,12,-8);stroke(-12,8,12,8);
        stroke(-12,-9,-12,9);stroke(12,-9,12,9);
        for(int i=-1;i<=1;i++)u.rect(x-1.5f+6*i,y-4,3,3,c);
        stroke(-6,3,6,3);
        break;
    case 3:
        for(int j=-1;j<=1;j++){
            float q=j==0?-5:4,h=j*8;
            stroke(-11,h,q-3,h);stroke(q+3,h,11,h);u.ring(x+q,y+h,2.5f,2,c);
        }
        break;
    case 4:
        u.ring(x,y-3,7.7f,2.2f,c);
        u.ring(x,y-3,1.7f,2,c);
        stroke(-6,2,0,11);stroke(6,2,0,11);
        break;
    case 5:
        stroke(1,-10,-10,-10);stroke(-10,-11,-10,11);stroke(-10,10,1,10);
        stroke(-4,0,10,0);chevron(u,x+7,y,6,1,c);
        break;
    }
}

float keycap(UI& u,const string& key,float x,float y,U fill=keyFill,U fg=white){
    float w=std::max(32.f,u.length(key,15,1)+19);
    u.rect(x,y-13,w,26,fill);
    u.text(key,x+w*.5f,y+5,15,fg,1,1);
    return w;
}

// Wrap driver names and contextual notes by their actual font metrics.
// Some Mesa renderer strings include a lengthy driver description.
void paragraph(UI& u,string words,float x,float y,float maxWidth,int lines,float size,U c,int face=0){
    for(int i=0;i<lines&&!words.empty();i++){
        if(u.length(words,size,face)<=maxWidth){
            u.text(words,x,y,size,c,face);
            return;
        }
        bool last=i+1==lines;
        string suffix=last?"...":"";
        size_t n=words.size();
        while(n&&u.length(words.substr(0,n)+suffix,size,face)>maxWidth)--n;
        auto split=words.rfind(' ',n);
        if(!last&&split!=string::npos&&split>0)n=split;
        u.text(words.substr(0,n)+suffix,x,y,size,c,face);
        words.erase(0,n);
        words.erase(0,words.find_first_not_of(' '));
        y+=size+6;
    }
}

// Key hints along the bottom, from left to right.
struct Hints {
    UI& ui;
    float cursor,y;
    void operator()(const string& key,const string& label){
        cursor+=keycap(ui,key,cursor,y)+11;
        cursor=ui.text(label,cursor,y+6,17,soft,0)+29;
    }
};
} // namespace

bool PanelScreen::clickTab(Game& g,float x,float y){
    if(!tabStrip.holds(x,y)||x>=tabStrip.x+tabStrip.w)return false;
    const int tab=int((x-tabStrip.x)/tabWidth);
    if(tab==quitTab)g.playing=false;
    else if(g.front&&tabs[tab]==Map)g.beginRun(false,g.run.difficulty);
    else if(g.front&&tabs[tab]==Play)g.change(Title);
    else g.change(tabs[tab]);
    return true;
}
void PanelScreen::heading(UI& ui,Game& g,float x,float y){
    const char* names[tabCount]={g.front?"MAIN MENU":"RESUME","CHARACTERS","CONTROLS & AUDIO","GRAPHICS",
        g.front?"EXPLORATION":g.run.survival?"APARTMENT MAP":"TRAVEL MAP","QUIT"};
    for(int i=0;i<tabCount;i++){
        const bool on=i!=quitTab&&g.page==tabs[i];
        const float a=x+tabStrip.x+i*tabWidth,b=y+tabStrip.y;
        if(on){
            ui.rect(a,b,tabWidth,tabStrip.h,0xff393023);
            ui.rect(a,b+46,tabWidth,3,ui.accent);
        }
        ui.text(names[i],a+tabWidth*.5f,y-271,tabs[std::min(i,quitTab-1)]==Bindings?15:17,on?ui.accent:i==quitTab?danger:soft,1,1);
    }
}
void PanelScreen::draw(UI& ui,Game& g,float x,float y){
    ui.rect(0,0,ui.w,ui.h,0xb506090a);
    ui.rect(x-566,y-323,1132,646,0xff201a12);
    ui.rect(x-540,y-240,1080,1,0xff433d37);ui.rect(x-540,y+257,1080,1,0xff433d37);
    heading(ui,g,x,y);
    content(ui,g,x,y);
    if(g.noticeTime>0){
        float tw=ui.length(g.note,17,1);
        ui.rect(x-tw/2-22,y+269,tw+44,34,0xff171411);
        ui.text(g.note,x,y+291,17,mint,1,1);
    }
}

void PauseScreen::key(Game& g,Window* win,int k,int action){
    auto open=[&](int item){if(item==quitTab)g.playing=false;else g.change(tabs[item]);};
    if(k==Key::G)g.change(Guide);
    else if(g.menuKey(k))return;
    else if(k==Key::Backspace)g.returnToTitle();
    else if(action==QuitGame)g.playing=false;
    else if(const int d=Key::along(k))g.row=(g.row+d+tabCount)%tabCount;
    else if(k==Key::Enter)open(g.row);
    else if(k==Key::Tab)g.change(Cast);
    else g.hotkey(win,action);
}
void PauseScreen::click(Game& g,Window*,float x,float y){
    const int item=pauseMenu.at(x,y);
    if(mainMenu.holds(x,y))g.returnToTitle();
    else if(fieldGuide.holds(x,y))g.change(Guide);
    else if(item==quitTab)g.playing=false;
    else if(item>=0)g.change(tabs[item]);
}
void PauseScreen::heading(UI& ui,Game& g,float x,float y){
    ui.rect(x-540,y-284,42,4,ui.accent);
    ui.text("APARTMENT    /    "+areaName(g.m.pose.center),x-482,y-276,16,white);
    ui.text("V" HR_VERSION "    /    UNREAL 5",x+540,y-276,15,soft,1,2);
}

void PauseScreen::content(UI& ui,Game& g,float x,float y){
    const U accent=ui.accent;
    float l=x-540;
    const auto& actor=roster[g.prefs.model];
    ui.rect(l,y-197,5,17,accent);ui.rect(l+9,y-197,5,17,accent);
    ui.text("PAUSED",l+27,y-182,16,accent);
    float next=ui.text("HOUSE ",l-2,y-92,90,white,2);
    ui.text("RUNNER",next,y-92,90,accent,2);
    ui.rect(l,y-62,545,1,rule);
    ui.text("CHARACTER",l,y-23,15,quiet);
    ui.text(actor.name,l,y+20,37,white);
    ui.text(heroClasses[actor.classId].name,l,y+51,20,soft,0);
    ui.text("SIZE",l+320,y-23,15,quiet);
    ui.text(to_string(g.prefs.size)+"%",l+320,y+17,29,white);
    ui.text("HITBOX",l+440,y-23,15,quiet);
    ui.text(to_string(g.prefs.hitbox)+"%",l+440,y+17,29,white);
    ui.rect(l,y+84,545,1,rule);
    for(int i=0;i<2;i++){
        float a=l+i*282;
        ui.text(i?"SECONDARY":"PRIMARY",a,y+126,15,quiet);
        ui.text(i?actor.secondary:actor.primary,a,y+158,22,white);
        float w=keycap(ui,g.key(i?Secondary:Primary),a,y+196);
        ui.text(i?"or right click":"or hold left click",a+w+13,y+202,17,soft,0);
    }

    ui.fill(x,y,mainMenu,tile);
    keycap(ui,"Bksp",x-528,y+285);ui.text("Main menu",x-452,y+292,18,white);
    ui.text(g.key(Ultimate)+"   "+actor.ultimate,x-282,y+292,16,mint);
    ui.text(g.key(ClassTrait)+"   "+heroClasses[actor.classId].trait,x+232,y+292,16,accent,1,2);
    ui.fill(x,y,fieldGuide,tile);
    keycap(ui,"G",x+271,y+285);
    ui.text("Field guide",x+321,y+292,19,white);
    chevron(ui,x+516,y+285,6,1,mint);
    const char* names[tabCount]={"Resume","Characters","Controls & audio","Graphics",g.run.survival?"Apartment map":"Travel map","Quit"};
    for(int i=0;i<tabCount;i++){
        float a=x+pauseMenu.x,b=y+pauseMenu.top(i);
        bool on=g.row==i;
        U mark=on?ink:i==quitTab?danger:accent;
        ui.rect(a,b,pauseMenu.w,pauseMenu.pitch-10,on?accent:tile);
        pauseIcon(ui,i,a+33,b+32,mark);
        ui.text(names[i],a+67,b+40,23,on?ink:white);
        string key;
        if(i==0)key="Esc";
        if(i==1)key=g.key(Characters);
        if(i==4)key=g.key(TravelMap);
        if(i==quitTab)key=g.key(QuitGame);
        if(!key.empty())ui.text(key,a+394,b+38,17,on?ink:soft,1,2);
        chevron(ui,a+424,b+32,6,1,on?ink:quiet);
    }
}

void BindingsScreen::enter(Game& g,Page){g.row=-sliderCount;}
bool BindingsScreen::repeats(const Game& g,int k)const{return g.row<0&&binding<0&&Key::across(k);}
bool BindingsScreen::capture(Game& g,Window*,const Press& p){
    if(binding<0)return false;
    if(!p.down)return true;
    if(p.code==Key::Escape){binding=-1;return true;}
    const int other=g.prefs.assign(binding,p.code);
    if(other==-2){g.popup("Reserved control. Choose a different key.");return true;}
    g.popup(other>=0?string("Swapped with ")+actionName(other):string(actionName(binding))+"  /  "+keyName(p.code));
    binding=-1;g.saveSettings();
    return true;
}
void BindingsScreen::key(Game& g,Window*,int k,int){
    if(g.menuKey(k))return;
    auto& row=g.row;
    g.endSlide();
    if(k==Key::F6&&g.front){
        g.change(SurvivalSetup);g.setup.focus(g,cycleUI::firstRow);return;
    }
    if(const int d=Key::along(k)){
        // Each column is a slider above its share of the bindings.
        int col=row<0?(row+4)/2:row/bindRows;
        int n=std::min(bindRows,ActionCount-col*bindRows);
        int cell=row<0?0:1+row%bindRows;
        cell=(cell+d+n+1)%(n+1);
        row=cell?cell-1+col*bindRows:2*col-4;
    }else if(row<0){
        const int slider=row+sliderCount;
        int& v=g.prefs.slider(slider);
        const int lowest=slider==0?10:0,highest=slider==0?400:100;
        const int standard=slider==0?Settings::baseSensitivity:slider==1?Settings::baseMusic:100;
        const int step=slider==0&&v>100?5:1,adjustment=Key::across(k);
        if(adjustment||k==Key::Enter){
            v=adjustment?std::clamp(v+adjustment*step,lowest,highest):standard;
            g.noticeTime=0;g.saveSettings();
        }else if(k==Key::Tab&&row<-1){++row;return;}
    }else if(Key::across(k))row=row>=bindRows?row-bindRows:std::min(ActionCount-1,row+bindRows);
    else if(k==Key::Enter){binding=controlsOrder[row];g.noticeTime=0;}
    if(k==Key::F1){g.prefs.defaults();g.popup("Default controls restored");g.saveSettings();}
    if(k==Key::Tab)g.change(Graphics);
}
void BindingsScreen::click(Game& g,Window*,float x,float y){
    if(clickTab(g,x,y))return;
    if(g.front&&cycleLink.at(x,y)==0){
        g.change(SurvivalSetup);g.setup.focus(g,cycleUI::firstRow);return;
    }
    if(resetKeys.holds(x,y)){g.prefs.defaults();g.popup("Default controls restored");g.saveSettings();}
    for(int i=0;i<sliderCount;i++)if(sliderCard(i).at(x,y)==0){
        g.row=i-sliderCount;g.noticeTime=0;
        // The label only takes focus. The track below it also drags.
        if(y>=rowTop+29){g.sliderDrag=i;slide(g,i,x);}
        return;
    }
    for(int i:{0,1})if(const int row=bindColumn(i).at(x,y);row>=0){
        const int id=row+i*bindRows;
        if(id<ActionCount){g.row=id;binding=controlsOrder[id];g.noticeTime=0;}
    }
}
void BindingsScreen::slide(Game& g,int i,float x){
    const float t=clamp((x-sliderStart(i))/sliderWidth,0,1);
    // A logarithmic slider devotes most of the track to precise slow aiming.
    if(i==0)g.prefs.sensitivity=int(std::lround(10*std::pow(40.f,t)));
    else g.prefs.slider(i)=int(std::lround(100*t));
}
void BindingsScreen::content(UI& ui,Game& g,float x,float y){
    const U accent=ui.accent;
    constexpr const char* labels[]={"Mouse speed","Music","Sound FX","Jump scares"};
    for(int i=0;i<sliderCount;++i){
        const Rows card=sliderCard(i);
        float a=x+card.x,b=y+card.y;
        bool focus=g.row==i-sliderCount&&binding<0;
        ui.rect(a,b,card.w,card.pitch-4,focus?0xff3a3026:tile);
        if(focus)ui.rect(a,b,3,63,accent);
        const float left=x+sliderStart(i),right=left+sliderWidth;
        char value[32];
        if(i)snprintf(value,sizeof value,"%d%%",g.prefs.slider(i));
        else snprintf(value,sizeof value,"%.2fx",g.prefs.sensitivity*.01);
        ui.text(labels[i],left,b+25,17,white);
        ui.text(value,right,b+25,18,accent,1,2);
        if(i&&g.muted)ui.text("OFF",right-61,b+24,12,danger,1,2);
        const float knob=left+sliderWidth*sliderPosition(g.prefs,i);
        ui.rect(left,b+43,sliderWidth,4,0xff675749);
        ui.rect(left,b+43,knob-left,4,accent);
        ui.disc({knob,b+45},10,ink,ui.logicalScale);
        ui.disc({knob,b+45},8,focus?white:accent,ui.logicalScale);
        ui.disc({knob,b+45},3.25f,ink,ui.logicalScale);
    }
    for(int n=0;n<ActionCount;n++){
        int i=controlsOrder[n],row=n%bindRows;
        const Rows column=bindColumn(n/bindRows);
        float a=x+column.x,b=y+bindTop+bindPitch*row;
        bool capture=binding==i,on=capture||g.row==n;
        U fill=capture?mint:on?accent:row%2?stripe:tile;
        ui.rect(a,b,column.w,25.5f,fill);
        ui.text(i==Jump?"Jump / Fly":i==Hover?"Hover while flying":actionName(i),a+16,b+19.5f,17,on?ink:white,0);
        if(capture){
            ui.text("Press a key...",a+510,b+19,16,ink,1,2);
            continue;
        }
        ui.rect(a+403,b+2.5f,119,21.5f,on?ink:keyFill);
        ui.text(g.key(i),a+462.5f,b+18.5f,15,on?accent:white,1,1);
        if(i==Primary||i==Secondary)
            ui.text(i==Primary?"Left click":"Right click",a+387,b+18.5f,15,on?ink:quiet,0,2);
    }
    if(g.front&&binding<0){
        float l=x+cycleLink.x,t=y+bindTop+14*bindPitch;
        ui.rect(l,t,cycleLink.w,25.5f,keyFill);
        ui.text("Survival settings",l+16,t+19,16,white);
        ui.text("Day, afternoon and night",l+180,t+19,15,soft,0);
        ui.text("F6",l+477,t+19,15,accent,1,2);
        chevron(ui,l+505,t+13,5,1,accent);
    }
    if(binding==-1){
        ui.fill(x,y,resetKeys,tile);
        keycap(ui,"F1",x+336,y+285);
        ui.text("Reset keys",x+389,y+292,18,white);
    }
    if(g.noticeTime>0)return;
    Hints hint{ui,x-540,y+285};
    if(binding!=-1){
        hint("Esc","Cancel");
        ui.text("Press a key, MMB or a side button. Assigned keys swap.",hint.cursor,hint.y+6,17,mint,0);
    }else if(g.row<0){
        hint("Left / Right","Adjust");
        hint("Tab",g.row<-1?"Next slider":"Graphics");
        hint("Enter","Reset slider");
        hint("Esc","Back");
    }else{
        hint("Arrows","Navigate");
        hint("Enter","Rebind");
        hint("Esc","Back");
    }
}

void GraphicsScreen::key(Game& g,Window* win,int k,int){
    if(g.menuKey(k))return;
    if(const int d=Key::along(k))g.row=(g.row+d+videoRows)%videoRows;
    if(k==Key::Enter||Key::across(k))g.video(win,graphicsOrder[g.row],k==Key::Left?-1:1);
    if(k==Key::Tab)g.change(Cast);
}
void GraphicsScreen::click(Game& g,Window* win,float x,float y){
    if(clickTab(g,x,y))return;
    const int row=videoOptions.at(x,y);
    if(row<0)return;
    g.row=row;
    g.video(win,graphicsOrder[row],x<videoOptions.x+videoOptions.w*.5f?-1:1);
}
void GraphicsScreen::content(UI& ui,Game& g,float x,float y){
    const U accent=ui.accent;
    const int tier=g.r.quality;
    const string fields[videoRows]={
        to_string(g.prefs.width)+" x "+to_string(g.prefs.height),g.fullscreen?"Borderless fullscreen":"Windowed",
        tiers[tier],g.vsync?"On":"Off",g.r.aperture?(tier?"On":"On (inactive)"):"Off",
        g.stats?"On":"Off",g.muted?"Muted":g.sound?"On":"No device",g.run.survival?"Day cycle":lights[g.mode],"Automatic",g.prefs.greenNVG?"Green":"White"
    };
    for(int n=0;n<videoRows;n++){
        int i=graphicsOrder[n];
        float a=x+videoOptions.x,b=y+rowTop+videoPitch*n;
        bool on=g.row==n;
        ui.rect(a,b,videoOptions.w,videoPitch-4,on?accent:tile);
        ui.text(graphicsLabels[i],a+49,b+31,20,on?ink:white,0);
        ui.text(fields[i],a+591,b+31,20,on?ink:accent,1,2);
        if(i!=8)for(int d:{-1,1})chevron(ui,a+videoOptions.w*.5f+d*296,b+24.f,6,d,on?ink:quiet);
    }
    // The actual viewport can differ from the requested size in fullscreen
    // or when a large window has to fit on a smaller desktop.
    const int w=g.r.main.w,h=g.r.main.h;
    float a=x+146;
    ui.text("OUTPUT    /    "+to_string(w)+" x "+to_string(h),a,y-194,15,mint);
    float scale=std::min(138.f/w,88.f/h);
    float rw=scale*w,rh=scale*h;
    ui.rect(a,y-169,152,100,rule);
    ui.rect(a+2,y-167,148,96,stripe);
    ui.rect(a+76-rw*.5f,y-119-rh*.5f,rw,rh,0xff6a5941);
    ui.line(a+76-rw*.5f,y-119+rh*.5f,a+76+rw*.5f,y-119-rh*.5f,1.6f,mint);
    for(int k:{-1,1}){
        float cx=a+76+k*rw*.5f,cy=y-119-k*rh*.5f;
        ui.line(cx,cy,cx-k*9,cy,2,mint);
        ui.line(cx,cy,cx,cy+k*9,2,mint);
    }
    ui.text(tiers[tier],a+180,y-119,29,white,2);
    ui.text(to_string(Runner::ScenePercent(tier))+(Runner::ReducedMemory(tier)?"% reduced memory":"% target scale"),a+180,y-89,19,soft,0);
    ui.rect(a,y-40,394,1,rule);
    ui.text("ACTIVE GPU",a,y-6,15,mint);
    paragraph(ui,g.gpu.empty()?"Unknown renderer":g.gpu,a,y+27,393,3,18,white);
    ui.rect(a,y+106,394,1,rule);
    {
        static constexpr const char* presets[]={
            "3-4 GB VRAM target. Direct lighting and ambient occlusion.",
            "8 GB VRAM target. Native detail with bounced light and reflections.",
            "12-16 GB VRAM target. Supersampling, finer lighting and reflective glass."
        };
        static_assert(std::size(presets)==std::size(tiers));
        const char* help[]={
            "Sets the window size or fullscreen target. Presets scale only the 3D view.",
            "Use a desktop window or fill the screen at desktop resolution.",
            Runner::ReducedMemory(tier)&&tier?(tier==2?
                "12-16 GB target. Smaller lighting and shadow caches on this GPU.":
                "8 GB target. Reduced scale and reflections on this GPU."):presets[tier],
            "Sync frames to the display to reduce tearing in the standalone game.",
            tier?"Soften objects outside the camera's focus range for a miniature effect.":
                 "Performance skips lens blur. Your choice still applies to Balanced and High.",
            "Show recent average FPS, time per frame, output size and preset during play.",
            "Toggle all audio. Open Controls & audio to adjust the soundtrack separately.",
            "Choose full lighting, warm theater lighting or panoramic night vision.",
#ifdef _WIN32
            "Unreal selects the GPU at launch. Set the app preference in Windows graphics settings.",
#else
            "Unreal selects the GPU at launch. Restart the game after changing GPU settings.",
#endif
            "Use white or green night vision. Both filters have the same range."
        };
        static_assert(std::size(help)==videoRows);
        int selected=graphicsOrder[std::clamp(g.row,0,videoRows-1)];
        ui.text(graphicsLabels[selected],a,y+145,21,white);
        paragraph(ui,selected==7&&g.run.survival?"The clock controls the lights. Adjust the NVG phosphor below.":selected==6&&!g.sound?"No audio device detected.":help[selected],a,y+177,393,3,18,soft);
    }
    if(g.noticeTime>0)return;
    Hints hint{ui,x-540,y+285};
    hint("Arrows","Navigate");
    hint("Left / Right","Adjust");
    hint("Enter","Select");
    hint("Esc","Back");
    hint(g.key(CycleQuality),"Cycle preset in play");
}
