#include "game.hpp"

namespace {
using std::string;
using std::to_string;
constexpr U white=0xfffaffff,ink=0xff171815,soft=0xffc2caca,mint=0xffc2f36a;
constexpr U tile=0xff2d2620,stripe=0xff28221c,quiet=0xffb3a79a,rule=0xff453c34,keyFill=0xff443b32;
constexpr U danger=0xff9f99ff;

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

void pausePage(UI& u,Game& g,float x,float y){
    const U accent=u.accent;
    float l=x-540;
    const auto& actor=roster[g.prefs.model];
    u.rect(l,y-197,5,17,accent);u.rect(l+9,y-197,5,17,accent);
    u.text("PAUSED",l+27,y-182,16,accent);
    float next=u.text("HOUSE ",l-2,y-92,90,white,2);
    u.text("RUNNER",next,y-92,90,accent,2);
    u.rect(l,y-62,545,1,rule);
    u.text("CHARACTER",l,y-23,15,quiet);
    u.text(actor.name,l,y+20,37,white);
    u.text(heroClasses[actor.classId].name,l,y+51,20,soft,0);
    u.text("SIZE",l+320,y-23,15,quiet);
    u.text(to_string(g.prefs.size)+"%",l+320,y+17,29,white);
    u.text("HITBOX",l+440,y-23,15,quiet);
    u.text(to_string(g.prefs.hitbox)+"%",l+440,y+17,29,white);
    u.rect(l,y+84,545,1,rule);
    for(int i=0;i<2;i++){
        float a=l+i*282;
        u.text(i?"SECONDARY":"PRIMARY",a,y+126,15,quiet);
        u.text(i?actor.secondary:actor.primary,a,y+158,22,white);
        float w=keycap(u,g.key(i?Secondary:Primary),a,y+196);
        u.text(i?"or right click":"or hold left click",a+w+13,y+202,17,soft,0);
    }

    u.rect(x-540,y+263,235,44,tile);
    keycap(u,"Bksp",x-528,y+285);u.text("Main menu",x-452,y+292,18,white);
    u.text(g.key(Ultimate)+"   "+actor.ultimate,x-282,y+292,16,mint);
    u.text(g.key(ClassTrait)+"   "+heroClasses[actor.classId].trait,x+232,y+292,16,accent,1,2);
    u.rect(x+259,y+263,281,44,tile);
    keycap(u,"G",x+271,y+285);
    u.text("Field guide",x+321,y+292,19,white);
    chevron(u,x+516,y+285,6,1,mint);
    const char* names[]={"Resume","Characters","Controls & audio","Graphics",g.run.survival?"Apartment map":"Travel map","Quit"};
    for(int i=0;i<6;i++){
        float a=x+86,b=y-205+74*i;
        bool on=g.row==i;
        U mark=on?ink:i==5?danger:accent;
        u.rect(a,b,454,64,on?accent:tile);
        pauseIcon(u,i,a+33,b+32,mark);
        u.text(names[i],a+67,b+40,23,on?ink:white);
        string key;
        if(i==0)key="Esc";
        if(i==1)key=g.key(Characters);
        if(i==4)key=g.key(TravelMap);
        if(i==5)key=g.key(QuitGame);
        if(!key.empty())u.text(key,a+394,b+38,17,on?ink:soft,1,2);
        chevron(u,a+424,b+32,6,1,on?ink:quiet);
    }
}

void bindingsPage(UI& u,Game& g,float x,float y){
    const U accent=u.accent;
    constexpr const char* labels[]={"Mouse speed","Music","Sound FX","Jump scares"};
    for(int i=0;i<4;++i){
        float a=x-540+275*i,b=y+rowTop;
        bool focus=g.row==i-4&&g.binding<0;
        u.rect(a,b,255,63,focus?0xff3a3026:tile);
        if(focus)u.rect(a,b,3,63,accent);
        const float left=x+sliderStart(i),right=left+sliderWidth;
        char value[32];
        if(i)snprintf(value,sizeof value,"%d%%",g.prefs.slider(i));
        else snprintf(value,sizeof value,"%.2fx",g.prefs.sensitivity*.01);
        u.text(labels[i],left,b+25,17,white);
        u.text(value,right,b+25,18,accent,1,2);
        if(i&&g.muted)u.text("OFF",right-61,b+24,12,danger,1,2);
        const float knob=left+sliderWidth*sliderPosition(g.prefs,i);
        u.rect(left,b+43,sliderWidth,4,0xff675749);
        u.rect(left,b+43,knob-left,4,accent);
        u.disc({knob,b+45},10,ink,u.logicalScale);
        u.disc({knob,b+45},8,focus?white:accent,u.logicalScale);
        u.disc({knob,b+45},3.25f,ink,u.logicalScale);
    }
    for(int n=0;n<ActionCount;n++){
        int i=controlsOrder[n],row=n%bindRows;
        float a=x-540+(n/bindRows)*550,b=y+bindTop+bindPitch*row;
        bool capture=g.binding==i,on=capture||g.row==n;
        U fill=capture?mint:on?accent:row%2?stripe:tile;
        u.rect(a,b,530,25.5f,fill);
        u.text(i==Jump?"Jump / Fly":i==Hover?"Hover while flying":actionName(i),a+16,b+19.5f,17,on?ink:white,0);
        if(capture){
            u.text("Press a key...",a+510,b+19,16,ink,1,2);
            continue;
        }
        u.rect(a+403,b+2.5f,119,21.5f,on?ink:keyFill);
        u.text(g.key(i),a+462.5f,b+18.5f,15,on?accent:white,1,1);
        if(i==Primary||i==Secondary)
            u.text(i==Primary?"Left click":"Right click",a+387,b+18.5f,15,on?ink:quiet,0,2);
    }
    
    if(g.front&&g.binding<0){
        float l=x+10,t=y+bindTop+14*bindPitch;
        u.rect(l,t,530,25.5f,keyFill);
        u.text("Survival settings",l+16,t+19,16,white);
        u.text("Day, afternoon and night",l+180,t+19,15,soft,0);
        u.text("F6",l+477,t+19,15,accent,1,2);
        chevron(u,l+505,t+13,5,1,accent);
    }
    if(g.binding==-1){
        u.rect(x+296,y+264,244,42,tile);
        keycap(u,"F1",x+336,y+285);
        u.text("Reset keys",x+389,y+292,18,white);
    }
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

void graphicsPage(UI& u,Game& g,float x,float y){
    const U accent=u.accent;
    const int w=g.prefs.width,h=g.prefs.height;
    const string fields[videoRows]={
        to_string(w)+" x "+to_string(h),g.fullscreen?"Fullscreen":"Windowed",
        tiers[g.r.quality],g.vsync?"On":"Off",g.r.aperture?"On":"Off",
        g.stats?"On":"Off",g.muted?"Muted":g.sound?"On":"No device",g.run.survival?"Day cycle":lights[g.mode],GpuChoice::label(g.prefs.gpu),g.prefs.greenNVG?"Green":"White"
    };
    for(int n=0;n<videoRows;n++){
        int i=graphicsOrder[n];
        float a=x-540,b=y+rowTop+videoPitch*n;
        bool on=g.row==n;
        u.rect(a,b,640,43,on?accent:tile);
        u.text(graphicsLabels[i],a+49,b+31,20,on?ink:white,0);
        u.text(fields[i],a+591,b+31,20,on?ink:accent,1,2);
        for(int d:{-1,1})chevron(u,a+320+d*296,b+24.f,6,d,on?ink:quiet);
    }
    // Scale the diagram to the requested framebuffer, including 4:3 and
    // ultrawide output. The room is fitted to the actual display separately.
    float a=x+146;
    u.text("RENDER TARGET",a,y-194,15,mint);
    float scale=std::min(138.f/w,88.f/h);
    float rw=scale*w,rh=scale*h;
    u.rect(a,y-169,152,100,rule);
    u.rect(a+2,y-167,148,96,stripe);
    u.rect(a+76-rw*.5f,y-119-rh*.5f,rw,rh,0xff6a5941);
    u.line(a+76-rw*.5f,y-119+rh*.5f,a+76+rw*.5f,y-119-rh*.5f,1.6f,mint);
    for(int k:{-1,1}){
        float cx=a+76+k*rw*.5f,cy=y-119-k*rh*.5f;
        u.line(cx,cy,cx-k*9,cy,2,mint);
        u.line(cx,cy,cx,cy+k*9,2,mint);
    }
    char count[32];
    std::snprintf(count,sizeof count,"%.2f MP",double(w)*h/1000000.);
    u.text(count,a+180,y-119,34,white,2);
    u.text(tiers[g.r.quality],a+180,y-89,19,soft,0);
    u.rect(a,y-40,394,1,rule);
    u.text("OPENGL DEVICE",a,y-6,15,mint);
    paragraph(u,g.gpu.empty()?"Unknown renderer":g.gpu,a,y+27,393,3,18,white);
    u.rect(a,y+106,394,1,rule);
    if(g.pendingGpu()){
        paragraph(u,g.front?"Saved for the next launch. Restart now to switch the graphics driver.":"Restarting resets the room and position. The choice is saved for the next launch.",a,y+137,393,2,17,soft);
        u.rect(a,y+183,394,57,accent);
        u.text("F5    Restart and apply",a+197,y+219,20,ink,1,1);
        return;
    }
    static constexpr const char* help[]={
        "Lower the pixel count to improve frame rate. The room keeps its aspect ratio.",
        "Switch between a desktop window and fullscreen display.",
        "Performance reduces surface detail. Balanced and High smooth edges across frames.",
        "Match frame presentation to the display refresh cycle to reduce tearing.",
        "Soften objects outside the camera's focus range for a miniature effect.",
        "Show frame rate, frame time and render resolution during play.",
        "Toggle all audio. Open Controls & audio to adjust the soundtrack separately.",
        "Choose full lighting, warm theater lighting or panoramic night vision.",
#ifdef __linux__
        "Auto prefers NVIDIA. Select NVIDIA, Intel or the system default. Switching GPUs requires a restart.",
#else
        "Your operating system manages the GPU. The active OpenGL device is shown above.",
#endif
        "Switch between white and green phosphor under night vision. Both filters have the same range."
    };
    int selected=graphicsOrder[std::clamp(g.row,0,videoRows-1)];
    u.text(graphicsLabels[selected],a,y+145,21,white);
    paragraph(u,selected==7&&g.run.survival?"The clock controls the lights. Adjust the NVG phosphor below.":selected==6&&!g.sound?"No audio device detected.":help[selected],a,y+177,393,3,18,soft);
}
} // namespace

void UI::panel(Game& g,float x,float y){
    if(g.page==Pause)pausePage(*this,g,x,y);
    else if(g.page==Bindings)bindingsPage(*this,g,x,y);
    else if(g.page==Graphics)graphicsPage(*this,g,x,y);
    else return;
    if(g.noticeTime>0||g.page==Pause)return;
    float cursor=x-540,cy=y+285;
    auto hint=[&](const string& key,const string& label){
        cursor+=keycap(*this,key,cursor,cy)+11;
        cursor=text(label,cursor,cy+6,17,soft,0)+29;
    };
    if(g.page==Bindings&&g.binding!=-1){
        hint("Esc","Cancel");
        text("Press a key, MMB or a side button. Assigned keys swap.",cursor,cy+6,17,mint,0);
    }else if(g.page==Bindings&&g.row<0){
        hint("Left / Right","Adjust");
        hint("Tab",g.row<-1?"Next slider":"Graphics");
        hint("Enter","Reset slider");
        hint("Esc","Back");
    }else{
        hint("Arrows","Navigate");
        if(g.page==Graphics)hint("Left / Right","Adjust");
        hint("Enter",g.page==Bindings?"Rebind":"Select");
        hint("Esc",g.page==Pause?"Resume":"Back");
    }
}
