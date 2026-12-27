#include "instruments.hpp"

namespace {
// 0 tries again and 1 returns to the main menu, on the keyboard and here.
constexpr Box button(int i){return {-280.f+288*i,102,272,59};}
void choose(Game& g,int i){if(i)g.returnToTitle();else g.beginRun(true,g.run.difficulty);}
}
void ResultsScreen::enter(Game&,Page){age=0;portrait=false;}
void ResultsScreen::key(Game& g,Window*,int k,int){
 if(k==Key::Escape)g.returnToTitle();
 else if(Key::confirm(k)&&ready())choose(g,g.row);
 else if(Key::arrow(k))g.row=1-g.row;
}
void ResultsScreen::click(Game& g,Window*,float x,float y){
 if(!ready())return;
 for(int i:{0,1})if(button(i).holds(x,y)){choose(g,i);return;}
}
void ResultsScreen::scene(Game& g,float dt,int width,int height){
 age+=dt;
 g.apartment(0,width,height);
 if(g.fauna.slayer>=0&&!portrait){
  // A single strike portrait. Reuse the guide's shadowed studio pass
  // without changing the player's species, animation or sound selection.
  g.r.specimen(g.fauna.slayer,4,.45f,.83f,width,height);
  portrait=true;
 }
}

void ResultsScreen::draw(UI& ui,Game& g,float x,float y){
 using namespace hud;
 instruments d{ui};
 const int id=g.fauna.slayer;
 ui.rect(0,0,ui.w,ui.h,0xbc100a06);
 const U coral=0xff7d6cff;
 d.plate(x-334,y-252,x+334,y+221,27,0xf931241a,0xfb15100b);
 d.edge(x-305,y-252,x+334,coral,alpha(coral,14),3);
 d.halo(x+186,y-128,150,0x334137ff);
 for(int j=0;j<3;j++){
  float p=x-280+12*j;
  ui.line(p,y-194,p+6,y-207,6,alpha(coral,255-j*65));
 }
 ui.text("SURVIVAL    /    "+caps(difficultyNames[g.run.difficulty]),x-232,y-195,16,pale);
 ui.text("RUN OVER",x-282,y-105,87,paper,2);
 ui.text("DEFEATED BY",x-280,y-70,14,coral);
 d.label(id<0?"Wildlife":wildlife[id].name,x-280,y-37,27,335,paper);
 if(id>=0&&portrait){
  float a=x+110,b=y-221,side=175,u=x+197.5f,v=b+side*.5f;
  d.orb(u,v,94,0xff493b35,ink);
  // The studio pass is square. UVs 12..13 select the circular crop.
  ui.quad({a,b,12,1,paper},{a+side,b,13,1,paper},
       {a+side,b+side,13,0,paper},{a,b+side,12,0,paper});
  for(int k=0;k<4;k++)d.arc(u,v,91,2.5f,k*90+5,80,coral);
  for(int k=0;k<4;k++)d.stroke(u,v,90,98,k*90,3,paper);
  d.label(wildlife[id].strike,u,y-20,16,208,coral,1,1);
 }
 d.edge(x-280,y-7,x+280,alpha(coral,185),0x27ffffff);
 int t=g.run.cycle()/tickRate;
 char time[48];snprintf(time,sizeof time,"%02d:%02d",t/60,t%60);
 for(int i=0;i<3;i++){
  float a=x-280+195*i;
  if(i)ui.rect(a-26,y+14,1,64,0x42c6c1b9);
  ui.text(i==0?"DAYS SURVIVED":i==1?"FINAL DAY":"KILLS",a,y+28,14,pale);
  ui.text(i==0?std::to_string(g.run.days()):i==1?string(time):std::to_string(g.fauna.kills),a,y+73,40,paper,2);
 }
 if(g.newRecord&&g.saveFailed&&g.prefs.pendingRecord(g.run.difficulty)){
  // Later attempts continue in the background and restore the usual badge.
  d.plate(x-41,y-214,x+95,y-186,7,0xff413328,0xff2e241a);
  ui.text("BEST NOT SAVED",x+27,y-195,14,coral,1,1);
 }else if(g.newRecord){
  d.plate(x-16,y-214,x+91,y-186,7,0xff29423c,0xff172c29);
  ui.text("NEW BEST",x+37,y-195,14,mint,1,1);
 }else if(!g.run.ranked){
  // Custom clock, timescale or body size at some point in this run, or
  // too long on the roof where no hunter could follow.
  d.plate(x-16,y-214,x+91,y-186,7,0xff413328,0xff2e241a);
  ui.text("UNRANKED",x+37,y-195,14,pale,1,1);
 }
 for(int i=0;i<2;i++){
  const Box b=button(i);
  const float left=x+b.x,top=y+b.y;
  bool on=g.row==i;
  d.plate(left,top,left+b.w,top+b.h,14,on?coral:0xff413328,on?0xff6857fe:0xff2e241a);
  ui.text(i?"Main menu":"Try again",left+b.w*.5f,top+37,21,on?ink:paper,1,1);
 }
 ui.text("Enter   Select      /      Esc   Main menu",x,y+197,15,pale,1,1);
}
