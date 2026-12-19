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
constexpr const char* clips[]={"Rest","Patrol","Alert","Chase","Attack","Hurt"};
constexpr int nClips=int(std::size(clips));
constexpr float step=side/nClips;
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

void Game::guideStep(int delta){
    specimenId=(specimenId+delta%speciesCount+speciesCount)%speciesCount;
    guideClip(clip);
}

void Game::guideClick(float x,float y){
    if(x>=102&&x<390&&y>=backY&&y<backY+backH){
        change(ScareGuide);
    }else if(x>=-203&&x<89&&y>=backY&&y<backY+backH){
        int pageId=x< -57?0:1;
        guideStep(pageId*20+specimenId%20-specimenId);
    }else if(x>=backX && x<right && y>=backY && y<backY+backH){
        change(front?Title:Pause);
    }else if(x>=left && x<left+listWidth && y>=top && y<bottom){
        guideStep(int((y-top)/pitch)-specimenId%20);
    }else if(x>=view && x<view+side){
        if(y>=top && y<top+side)dragging=true;
        if(y>=buttons && y<bottom)guideClip(std::min(nClips-1,int((x-view)/step)));
    }
}

void UI::guide(Game& g,float x,float y){
    rect(0,0,w,h,base);
    rect(x-574,y-340,1148,680,card);
    beetle(*this,x+left+22,y-296);
    float titleEnd=text("FIELD ",x+left+61,y-278,52,white,2);
    text("GUIDE",titleEnd,y-278,52,ice,2);
    rect(x+backX,y+backY,right-backX,backH,tile);
    line(x+backX+19,y-296,x+backX+27,y-304,2,ice);
    line(x+backX+19,y-296,x+backX+27,y-288,2,ice);
    text("Back",x+backX+40,y-289,18,white);
    text("Esc",x+right-15,y-290,15,soft,1,2);
    for(float dy:{-256.f,272.f})rect(x+left,y+dy,right-left,1,rule);

    rect(x+102,y+backY,288,backH,tile);
    text("Jump scare creatures",x+119,y-289,18,white);
    text("Tab",x+371,y-290,15,ice,1,2);
    const int sheet=g.specimenId/20;
    for(int j=0;j<2;++j){
        const float at=x-203+j*146;
        rect(at,y+backY,140,backH,j==sheet?ice:tile);
        text(j?"21 - 40":"01 - 20",at+70,y-289,18,j==sheet?base:white,1,1);
    }
    for(int i=sheet*20;i<(sheet+1)*20;++i){
        float l=x+left,t=y+top+(i%20)*pitch;
        bool active=i==g.specimenId;
        if(active)rect(l,t,listWidth,pitch,ice);
        text(indexLabel(i),l+19,t+18,14,active?base:muted,1,1);
        text(wildlife[i].name,l+40,t+18,17,active?base:white,1);
    }

    const float a=x+view,b=y+top,e=a+side,f=b+side;
    quad({a,b,2,1,0xffffffff},{e,b,3,1,0xffffffff},
         {e,f,3,0,0xffffffff},{a,f,2,0,0xffffffff});
    for(int i:{-1,1})for(int j:{-1,1}){
        const float cx=i>0?a:e,cy=j>0?b:f;
        line(cx,cy,cx+i*15,cy,2,ice);line(cx,cy,cx,cy+j*15,2,ice);
    }
    for(int i=0;i<nClips;i++){
        bool on=g.clip==i;
        const float l=a+step*i,t=y+buttons;
        rect(l,t,step-2,bottom-buttons,on?ice:tile);
        text(clips[i],l+step*.5f-1,t+27,16,on?base:white,1,1);
    }

    const auto& entry=wildlife[g.specimenId];
    const float l=x+detail;
    text(groupLabel(g.specimenId),l,y-223,15,ice);
    text(indexLabel(g.specimenId)+"  /  "+to_string(speciesCount),x+right,y-223,15,muted,1,2);
    const string name=caps(entry.name);
    float size=std::min(50.f,50.f*(right-detail)/std::max(1.f,length(name,50,2)));
    text(name,l-1,y-166,size,white,2);
    ring(l+9,y-136,7,2,ice);ring(l+9,y-136,1.5f,2,ice);
    line(l+3,y-132,l+9,y-123,2,ice);line(l+15,y-132,l+9,y-123,2,ice);
    text(places[entry.location],l+29,y-125,20,soft);
    for(float dy:{-102.f,-15.f})rect(l,y+dy,right-detail,1,rule);
    auto stat=[&](float dx,const char* label,const string& value){
        text(label,l+dx,y-76,14,muted);
        text(value,l+dx,y-40,30,white);
    };
    char mm[32];std::snprintf(mm,sizeof mm,"%g mm",std::round(entry.length*10000.)*.1);
    stat(0,"LENGTH",mm);stat(145,g.run.difficulty==0?"EASY HP":g.run.difficulty==1?"MEDIUM HP":"HARD HP",to_string(Fauna::tierHP(g.run.difficulty)));
    stat(273,"DAMAGE",to_string(entry.damage));
    text("ATTACK",l,y+18,15,ice);
    text(entry.strike,l+87,y+19,20,white);
    text("BEHAVIOR",l,y+63,15,ice);
    description(*this,entry.tactic,l,y+90);
    text("COUNTERPLAY",l,y+173,15,ice);
    description(*this,entry.counter,l,y+200);

    auto control=[&](float pos,const char* key,const char* action){
        float k=length(key,15,1)+22;
        rect(pos,y+292,k,28,tile);
        text(key,pos+k*.5f,y+311,15,white,1,1);
        text(action,pos+k+11,y+312,17,soft,0);
    };
    control(x+left,"Up / Down","or wheel to select a species");
    control(x-173,"Left / Right","or drag to rotate");
    control(x+130,"1 - 6","Play clip");
    control(x+right-33-length("Space",15,1)-length("Next animation",17,0),"Space","Next animation");
}

void Game::previewScare(int id){
    if(id>=0)scareEntry=id;
    auditionAge=id<0?-1.f:0.f;
    audio.audition(id);
}

void Game::scareClick(float x,float y){
    if(auditionAge>=0){previewScare(-1);return;}
    if(x>=backX&&x<right&&y>=backY&&y<backY+backH){change(Guide);return;}
    if(x<left||x>=right||y< -193||y>=237)return;
    const int section=int((x-left)/370);
    if(x-left-section*370>=356)return;
    previewScare(section*10+int((y+193)/43));
}

void UI::showcaseScares(Game& g,float x,float y){
    constexpr U hot=0xff8182ff;
    if(g.auditionAge>=0){
        text(caps(scareNames[g.scareEntry]),x-548,y+306,25,white,2,0,true);
        text("Esc    Stop",x+548,y+306,17,white,1,2,true);
        rect(x-548,y+324,1096*g.auditionAge/1.45f,2,hot);
        return;
    }
    rect(0,0,w,h,base);
    rect(x-574,y-340,1148,680,card);
    const float end=text("JUMP SCARE ",x+left,y-278,52,white,2);
    text("CREATURES",end,y-278,52,hot,2);
    rect(x+backX,y+backY,right-backX,backH,tile);
    text("Back",x+backX+17,y-289,18,white);
    text("Esc",x+right-15,y-290,15,soft,1,2);
    for(float dy:{-256.f,257.f})rect(x+left,y+dy,right-left,1,rule);
    const char* groups[]={"SPECTERS","UNDEAD","SUPERNATURAL BEASTS"};
    for(int j=0;j<3;++j){
        float at=x+left+370*j;
        text(groups[j],at,y-212,16,hot);
        for(int k=0;k<10;++k){
            const int id=j*10+k;
            const bool selected=g.scareEntry==id;
            const float top=y-193+k*43;
            rect(at,top,356,40,selected?hot:tile);
            text(indexLabel(id),at+17,top+26,15,selected?base:muted);
            text(scareNames[id],at+60,top+27,20,selected?base:white);
            for(int dir:{-1,1})line(at+324,top+20+dir*6,at+331,top+20,2,selected?base:soft);
        }
    }
    text("Click a name or press Enter to preview with sound. These creatures deal no damage.",x+left,y+301,17,soft);
    text("Tab    Wildlife",x+right,y+301,17,hot,1,2);
}
