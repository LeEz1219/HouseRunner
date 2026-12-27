#include "game.hpp"
#include <cctype>

namespace {
using std::string;
using std::to_string;

// Hit testing and painting share the same layout in logical pixels.
constexpr float left=-548, top=-242, listWidth=238, pitch=25;
constexpr float view=-290, side=448, detail=182, right=548;
constexpr float buttons=top+side+10, bottom=top+20*pitch;
constexpr float backX=412, backY=-317, backH=43;
// The top row of the wildlife guide: two sheets of species, then a way over
// to the jump scare creatures.
constexpr int perSheet=20;
constexpr float sheetX=-203, sheetStep=146, sheetWidth=140;
constexpr float scareX=102, scareWidth=288;
// The jump scare list: three columns of ten names.
constexpr int perColumn=10;
constexpr float columnStep=370, columnWidth=356, scareTop=-193, scareStep=43, scareHeight=40;
// How long one jump scare lasts, in seconds.
constexpr float scareLength=1.45f;
bool onBack(float x,float y){return x>=backX&&x<right&&y>=backY&&y<backY+backH;}
constexpr const char* clips[]={"Rest","Patrol","Alert","Chase","Attack","Hurt"};
constexpr int nClips=int(std::size(clips));
constexpr float clipWidth=side/nClips;
constexpr U ice=0xffd4f464,white=0xfffafdfb,soft=0xffd6d5c9,muted=0xffb7ab97;
constexpr U base=0xff19130b,card=0xff211a12,tile=0xff30271e,rule=0xff463a2f;

string caps(string s){
    for(char& c:s)c=char(std::toupper((unsigned char)c));
    return s;
}
string indexLabel(int i){return (i<9?"0":"")+to_string(i+1);}
const char* groupLabel(int i){
    if(i==29)return "MYRIAPOD";
    if(i==30||i==31)return "MOLLUSK";
    if(i>=25&&i<=27)return "ARACHNID";
    if(i>=20&&i<=28)return "GROUND INSECT";
    if(airborne(i))return "FLYING INSECT";
    if(i==4)return "MYRIAPOD";
    if(i==5)return "CRUSTACEAN";
    if(i<8)return "GROUND INSECT";
    if(i<11)return "ARACHNID";
    if(i<16)return "FLYING INSECT";
    return i==18?"REPTILE":"MAMMAL";
}

void description(UI& u,const string& copy,float x,float y){
    std::istringstream words(copy);
    string word,line;
    while(words>>word){
        if(!line.empty() && u.length(line+" "+word,18,0)>right-detail){
            u.text(line,x,y,18,soft,0);y+=23;line.clear();
        }
        if(!line.empty())line+=' ';
        line+=word;
    }
    if(!line.empty())u.text(line,x,y,18,soft,0);
}

void beetle(UI& u,float x,float y){
    for(int s:{-1,1}){
        auto stroke=[&](float a,float b,float c,float d,float t=2.4f){
            u.line(x+s*a,y+b,x+s*c,y+d,t,ice);
        };
        stroke(3,-12,9,-19,2);stroke(1,-12,5,-12,4);
        stroke(4,-13,8,-7,4);stroke(0,-7,9,-7,4);
        stroke(3,-2,9,-2,3);stroke(9,-3,10,5,3);
        stroke(10,4,8,11,3);stroke(8,10,2,15,3);stroke(2,15,2,-3,3);
        stroke(10,-5,15,-8);stroke(15,-7,18,-14);
        stroke(10,3,18,3);stroke(17,3,21,7);
        stroke(9,10,15,13);stroke(14,12,16,19);
    }
}
}

void GuideScreen::play(Game& g,int id){
    clip=std::clamp(id,0,nClips-1);g.previewAge=0;
    const int sounds[]={0,0,1,0,2,3};
    g.audio.fauna.play(specimen,sounds[clip],.025f,0,1.4f);
}
void GuideScreen::step(Game& g,int delta){
    specimen=(specimen+delta%speciesCount+speciesCount)%speciesCount;
    play(g,clip);
}
void GuideScreen::enter(Game& g,Page){
    g.audio.guidePreview.store(true);
    g.yaw=.95f;play(g,clip);
}
void GuideScreen::leave(Game& g){g.audio.guidePreview.store(false);}

void GuideScreen::key(Game& g,Window*,int k,int){
    if(k==Key::Escape){g.change(g.front?Title:Pause);return;}
    if(k==Key::Tab){g.change(ScareGuide);return;}
    if(k==Key::PageUp||k==Key::PageDown)step(g,k==Key::PageDown?perSheet:-perSheet);
    if(const int d=Key::along(k))step(g,d);
    if(const int d=Key::across(k))g.yaw+=d*.22f;
    if(k==Key::Space)play(g,(clip+1)%nClips);
    if(k>=Key::One&&k<Key::One+nClips)play(g,k-Key::One);
}
void GuideScreen::click(Game& g,Window*,float x,float y){
    const bool topRow=y>=backY&&y<backY+backH;
    if(topRow&&x>=scareX&&x<scareX+scareWidth){
        g.change(ScareGuide);
    }else if(topRow&&x>=sheetX&&x<sheetX+2*sheetStep){
        const int sheet=x<sheetX+sheetStep?0:1;
        step(g,sheet*perSheet+specimen%perSheet-specimen);
    }else if(onBack(x,y)){
        g.change(g.front?Title:Pause);
    }else if(x>=left && x<left+listWidth && y>=top && y<bottom){
        step(g,int((y-top)/pitch)-specimen%perSheet);
    }else if(x>=view && x<view+side){
        if(y>=top && y<top+side)g.dragging=true;
        if(y>=buttons && y<bottom)play(g,std::min(nClips-1,int((x-view)/clipWidth)));
    }
}
void GuideScreen::motion(Game& g,Window*,const Event& e){if(g.dragging)g.yaw-=e.motion.dx*.012f;}
void GuideScreen::wheel(Game& g,int turn){if(turn)step(g,turn>0?-1:1);}
void GuideScreen::scene(Game& g,float dt,int width,int height){
    g.previewAge+=dt;
    constexpr float periods[]={2.1f,1.09f,1.22f,.70f,1.10f,1.05f};
    float phase=std::fmod(g.previewAge/periods[clip],1.f);
    g.r.specimen(specimen,clip,phase,g.yaw,width,height);
}

void GuideScreen::draw(UI& ui,Game& g,float x,float y){
    ui.rect(0,0,ui.w,ui.h,base);
    ui.rect(x-574,y-340,1148,680,card);
    beetle(ui,x+left+22,y-296);
    float titleEnd=ui.text("FIELD ",x+left+61,y-278,52,white,2);
    ui.text("GUIDE",titleEnd,y-278,52,ice,2);
    ui.rect(x+backX,y+backY,right-backX,backH,tile);
    ui.line(x+backX+19,y-296,x+backX+27,y-304,2,ice);
    ui.line(x+backX+19,y-296,x+backX+27,y-288,2,ice);
    ui.text("Back",x+backX+40,y-289,18,white);
    ui.text("Esc",x+right-15,y-290,15,soft,1,2);
    for(float dy:{-256.f,272.f})ui.rect(x+left,y+dy,right-left,1,rule);

    ui.rect(x+scareX,y+backY,scareWidth,backH,tile);
    ui.text("Jump scare creatures",x+scareX+17,y-289,18,white);
    ui.text("Tab",x+scareX+scareWidth-19,y-290,15,ice,1,2);
    const int sheet=specimen/perSheet;
    for(int j=0;j<2;++j){
        const float at=x+sheetX+j*sheetStep;
        ui.rect(at,y+backY,sheetWidth,backH,j==sheet?ice:tile);
        ui.text(j?"21 - 40":"01 - 20",at+sheetWidth*.5f,y-289,18,j==sheet?base:white,1,1);
    }
    for(int i=sheet*perSheet;i<(sheet+1)*perSheet;++i){
        float l=x+left,t=y+top+(i%perSheet)*pitch;
        bool active=i==specimen;
        if(active)ui.rect(l,t,listWidth,pitch,ice);
        ui.text(indexLabel(i),l+19,t+18,14,active?base:muted,1,1);
        ui.text(wildlife[i].name,l+40,t+18,17,active?base:white,1);
    }

    const float a=x+view,b=y+top,e=a+side,f=b+side;
    ui.quad({a,b,2,1,0xffffffff},{e,b,3,1,0xffffffff},
         {e,f,3,0,0xffffffff},{a,f,2,0,0xffffffff});
    for(int i:{-1,1})for(int j:{-1,1}){
        const float cx=i>0?a:e,cy=j>0?b:f;
        ui.line(cx,cy,cx+i*15,cy,2,ice);ui.line(cx,cy,cx,cy+j*15,2,ice);
    }
    for(int i=0;i<nClips;i++){
        bool on=clip==i;
        const float l=a+clipWidth*i,t=y+buttons;
        ui.rect(l,t,clipWidth-2,bottom-buttons,on?ice:tile);
        ui.text(clips[i],l+clipWidth*.5f-1,t+27,16,on?base:white,1,1);
    }

    const auto& entry=wildlife[specimen];
    const float l=x+detail;
    ui.text(groupLabel(specimen),l,y-223,15,ice);
    ui.text(indexLabel(specimen)+"  /  "+to_string(speciesCount),x+right,y-223,15,muted,1,2);
    const string name=caps(entry.name);
    float size=std::min(50.f,50.f*(right-detail)/std::max(1.f,ui.length(name,50,2)));
    ui.text(name,l-1,y-166,size,white,2);
    ui.ring(l+9,y-136,7,2,ice);ui.ring(l+9,y-136,1.5f,2,ice);
    ui.line(l+3,y-132,l+9,y-123,2,ice);ui.line(l+15,y-132,l+9,y-123,2,ice);
    ui.text(places[entry.location],l+29,y-125,20,soft);
    for(float dy:{-102.f,-15.f})ui.rect(l,y+dy,right-detail,1,rule);
    auto stat=[&](float dx,const char* label,const string& value){
        ui.text(label,l+dx,y-76,14,muted);
        ui.text(value,l+dx,y-40,30,white);
    };
    char mm[32];std::snprintf(mm,sizeof mm,"%g mm",std::round(entry.length*10000.)*.1);
    stat(0,"LENGTH",mm);stat(145,g.run.difficulty==0?"EASY HP":g.run.difficulty==1?"MEDIUM HP":"HARD HP",to_string(Fauna::tierHP(g.run.difficulty)));
    stat(273,"DAMAGE",to_string(entry.damage));
    ui.text("ATTACK",l,y+18,15,ice);
    ui.text(entry.strike,l+87,y+19,20,white);
    ui.text("BEHAVIOR",l,y+63,15,ice);
    description(ui,entry.tactic,l,y+90);
    ui.text("COUNTERPLAY",l,y+173,15,ice);
    description(ui,entry.counter,l,y+200);

    auto control=[&](float pos,const char* key,const char* action){
        float k=ui.length(key,15,1)+22;
        ui.rect(pos,y+292,k,28,tile);
        ui.text(key,pos+k*.5f,y+311,15,white,1,1);
        ui.text(action,pos+k+11,y+312,17,soft,0);
    };
    control(x+left,"Up / Down","or wheel to select a species");
    control(x-173,"Left / Right","or drag to rotate");
    control(x+130,"1 - 6","Play clip");
    control(x+right-33-ui.length("Space",15,1)-ui.length("Next animation",17,0),"Space","Next animation");
}

void ScareScreen::preview(Game& g,int id){
    if(id>=0)entry=id;
    age=id<0?-1.f:0.f;
    g.audio.audition(id);
}
void ScareScreen::leave(Game& g){preview(g,-1);}

void ScareScreen::key(Game& g,Window*,int k,int){
    if(k==Key::Escape&&age>=0){preview(g,-1);return;}
    if(k==Key::Escape||k==Key::Tab){g.change(Guide);return;}
    if(Key::arrow(k)){
        constexpr int count=Audio::ScareCount;
        preview(g,-1);
        entry=(entry+count+Key::across(k)*perColumn+Key::along(k))%count;
    }
    if(Key::confirm(k))preview(g,entry);
}
void ScareScreen::click(Game& g,Window*,float x,float y){
    if(age>=0){preview(g,-1);return;}
    if(onBack(x,y)){g.change(Guide);return;}
    if(x<left||x>=right||y<scareTop||y>=scareTop+perColumn*scareStep)return;
    const int column=int((x-left)/columnStep);
    if(x-left-column*columnStep>=columnWidth)return;
    preview(g,column*perColumn+int((y-scareTop)/scareStep));
}
void ScareScreen::scene(Game& g,float dt,int width,int height){
    glClearColor(.016f,.027f,.036f,1);glClear(0x4000);
    if(age<0)return;
    age+=dt;
    if(age>=scareLength)preview(g,-1);
    else g.horror.draw(entry,age/scareLength,width,height);
}

void ScareScreen::draw(UI& ui,Game& g,float x,float y){
    constexpr U hot=0xff8182ff;
    if(age>=0){
        ui.text(caps(scareNames[entry]),x-548,y+306,25,white,2,0,true);
        ui.text("Esc    Stop",x+548,y+306,17,white,1,2,true);
        ui.rect(x-548,y+324,1096*age/scareLength,2,hot);
        return;
    }
    ui.rect(0,0,ui.w,ui.h,base);
    ui.rect(x-574,y-340,1148,680,card);
    const float end=ui.text("JUMP SCARE ",x+left,y-278,52,white,2);
    ui.text("CREATURES",end,y-278,52,hot,2);
    ui.rect(x+backX,y+backY,right-backX,backH,tile);
    ui.text("Back",x+backX+17,y-289,18,white);
    ui.text("Esc",x+right-15,y-290,15,soft,1,2);
    for(float dy:{-256.f,257.f})ui.rect(x+left,y+dy,right-left,1,rule);
    const char* groups[]={"SPECTERS","UNDEAD","SUPERNATURAL BEASTS"};
    for(int j=0;j<3;++j){
        float at=x+left+columnStep*j;
        ui.text(groups[j],at,y-212,16,hot);
        for(int k=0;k<perColumn;++k){
            const int id=j*perColumn+k;
            const bool selected=entry==id;
            const float top=y+scareTop+k*scareStep;
            ui.rect(at,top,columnWidth,scareHeight,selected?hot:tile);
            ui.text(indexLabel(id),at+17,top+26,15,selected?base:muted);
            ui.text(scareNames[id],at+60,top+27,20,selected?base:white);
            for(int dir:{-1,1})ui.line(at+324,top+20+dir*6,at+331,top+20,2,selected?base:soft);
        }
    }
    ui.text("Click a name or press Enter to preview with sound. These creatures deal no damage.",x+left,y+301,17,soft);
    ui.text("Tab    Wildlife",x+right,y+301,17,hot,1,2);
}
