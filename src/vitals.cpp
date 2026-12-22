#include "instruments.hpp"
#include "skill_icons.hpp"

namespace {
using namespace hud;
void player(instruments& d,Game& g,const string& area){
 auto& u=d.u;
 const auto& s=g.run.skills;
 const auto& f=g.fauna;
 const float cx=72,cy=72,level=float(s.fuel)/s.capacity;
 const bool unlimited=!g.run.survival||g.activeTrait(FantasyClass);
 const U fuel=s.depleted?amber:level<.2f?flare:aqua;
 const U hp=f.health<=30?flare:f.health<=50?amber:mint;
 const float pulse=.5f+.5f*std::sin(g.age*7);
 d.plate(cx,35,323,109,16);
 d.edge(cx,35,315,u.accent,alpha(u.accent,0),2);
 // The zone and current health have different type sizes, so the
 // navigation line remains legible even with a long place name.
 d.label(area,126,61,26,178,paper,2);
 if(f.stun>0&&f.enabled&&f.health<=30){
  d.plate(328,67,413,92,6);
  u.text("SLOWED",370,85,13,amber,1,1);
 }
 u.rect(127,71,14,5,hp);u.rect(131.5f,66.5f,5,14,hp);
 u.text(std::to_string(f.health)+" HP",148,80,16,hp);
 if(f.health<=30)d.label("CRITICAL",303,80,13,85,flare,1,2);
 else if(f.stun>0&&f.enabled)u.text("SLOWED",303,80,13,amber,1,2);
 else d.label(caps(roster[g.prefs.model].name),303,80,13,85,blend(u.accent,paper,.26f),1,2);
 d.meter(124,87,178,11,10,.01f*f.health,hp,2.5f);
 // Jet dial. Preserve the linear fraction in all 16 divisions and
 // drive the warning, refill time and jets from actual flight state.
 d.halo(cx,cy,60,0x9b080400);
 d.orb(cx,cy,47,0xff584233,ink);
 d.orb(cx,cy,45.5f,ink,ink);
 d.orb(cx,cy,35,blend(ink,fuel,.20f),ink);
 d.arc(cx,cy,35,1,0,360,alpha(fuel,100));
 for(int i=0;i<16;++i){
  float at=216+i*18.f;
  d.arc(cx,cy,40,6,at,15.6f,steel);
  d.arc(cx,cy,40,6,at,15.6f*clamp(level*16-i,0,1),fuel);
 }
 if(g.m.flying||s.depleted){
  d.arc(cx,cy,47,2,216,286,alpha(fuel,80+int(150*pulse)));
  d.halo(cx,cy-10,32,alpha(fuel,80));
 }
 d.jet(cx,cy-15,fuel,g.m.flying?pulse:0);
 if(unlimited)d.infinity(cx,cy+9,14,paper);
 else{
  char value[24];
  if(s.depleted)snprintf(value,sizeof value,"%.1fs",std::ceil((s.capacity-s.fuel)*10.f/(s.recharge*tickRate))*.1);
  else snprintf(value,sizeof value,"%d%%",int(level*100));
  u.text(value,cx,cy+17,23,s.depleted?amber:paper,2,1);
 }
 u.text(s.depleted?"FILL":"JET",cx,cy+36,13,fuel,1,1);
}
void clockFace(instruments& d,Game& g){
 auto& u=d.u;
 const auto& run=g.run;
 const auto& f=g.fauna;
 float bx=u.w-68,by=72;
 const int phase=g.mode;
 const U tint=phase==0?amber:phase==1?0xff619bff:g.prefs.greenNVG?mint:aqua;
 const float left=bx-(run.survival?208:169);
 const string light=phase==2?(g.prefs.greenNVG?"NVG   GREEN":"NVG   WHITE"):caps(lights[phase]);
 if(run.survival){
  char time[24];
  int t=run.remaining();
  snprintf(time,sizeof time,"%02d:%02d",t/60,t%60);
  d.plate(left,35,bx,109,16);
  d.edge(left+18,35,bx,alpha(tint,0),tint,2);
  u.text("DAY "+std::to_string(run.days()+1),left+17,57,16,paper);
  u.text(caps(difficultyNames[run.difficulty]),bx-52,57,13,u.accent,1,2);
  u.text(time,left+16,84,29,paper,2);
  d.label(phase==2?light:phaseNames[phase],bx-51,81,14,bx-132-left,tint,1,2);
  int alive=0;for(const auto& a:f.actors)alive+=a.hp>0;
  u.text(std::to_string(f.kills)+(f.kills==1?" KILL":" KILLS"),left+17,101,13,pale);
  u.text(std::to_string(alive)+" ACTIVE",bx-51,101,13,pale,1,2);
 }else{
  d.plate(left,45,bx,99,14);
  u.text("EXPLORATION",left+17,67,15,paper);
  u.text(light,left+17,87,14,tint);
 }
 const float radius=run.survival?39.f:32.f;
 d.orb(bx,by,radius+3,0xff5a4838,ink);
 d.orb(bx,by,radius+1,ink,ink);
 d.halo(bx,by,radius,alpha(tint,60));
 d.arc(bx,by,radius-4,4,0,360,steel);
 if(run.survival){
  d.arc(bx,by,radius-4,4,0,360*run.remainingFraction(),tint);
  for(int i=0;i<12;i++)d.stroke(bx,by,26,29,i*30,i%3?1:2,i%3?steel:paper);
 }else for(int i=0;i<3;i++)d.arc(bx,by,radius-4,4,i*120+3,114,i==phase?tint:steel);
 d.sun(bx,by,phase,tint);
}
// The optional Director panel is read-only. Report age reflects a global
// radio message, even if nobody on the receiving end heard a footstep.
constexpr float directorWidth=250, directorTop=126, directorHeight=180;
void directorPanel(instruments& d,const Fauna& f){
 auto& u=d.u;
 const auto& ai=f.director;
 const auto& totals=f.pace.stats;
 const float r=u.w-26,l=r-directorWidth,t=directorTop,b=t+directorHeight;
 const float left=l+14,right=r-14,mid=(l+r)*.5f;
 constexpr const char* stages[]={"GRACE","ROAM","SEARCH","PURSUIT","RELIEF"};
 constexpr U colors[]={mint,pale,aqua,flare,amber};
 const int phase=std::clamp(ai.stage,0,4);
 const U tint=colors[phase];
 const float risk=clamp(ai.menace*.01f,0,1);
 const U heat=risk<.5f?blend(aqua,amber,risk*2):blend(amber,flare,risk*2-1);
 int scouts=0,chasing=0;
 for(const auto& a:f.actors)if(a.hp>0){
  if(a.report>0&&a.state==Critter::Search)++scouts;
  if(a.state==Critter::Chase||a.state==Critter::Attack)++chasing;
 }
 d.plate(l,t,r,b,12);
 d.edge(l+12,t,r,alpha(tint,0),tint,2);
 // Brief radio flash when a fresh report is actually broadcast.
 const float x=left+9,y=t+20;
 if(ai.reportAge>=0&&ai.reportAge<1)
  d.halo(x,y,19,alpha(aqua,int(210*(1-ai.reportAge))));
 d.orb(x,y,2.3f,tint,tint);
 for(float a:{90.f,270.f})for(float rad:{6.f,10.f})
  d.arc(x,y,rad,1.7f,a-45,90,tint);
 u.text("DIRECTOR",left+27,t+26,20,paper,2);
 d.label(stages[phase],right,t+26,17,89,tint,1,2);
 u.text("MENACE",left,t+49,15,pale);
 u.text(std::to_string(int(std::lround(risk*100)))+"%",right,t+49,17,heat,1,2);
 d.meter(left,t+56,right-left,8,20,risk,heat,2);
 auto pair=[&](float h,const string& a,const string& av,const string& c,const string& cv,U color){
  d.label(a,left,h,14,58,pale);
  d.label(av,mid-10,h,17,38,color,1,2);
  d.label(c,mid+10,h,14,58,pale);
  d.label(cv,right,h,17,38,color,1,2);
 };
 pair(t+89,"SCOUTS",std::to_string(scouts),"CHASE",std::to_string(chasing),paper);
 auto since=[](double seconds){
  if(seconds<0)return string("--");
  char buf[32];
  if(seconds<10)snprintf(buf,sizeof buf,"%.1fs",seconds);
  else if(seconds<1000)snprintf(buf,sizeof buf,"%.0fs",seconds);
  else snprintf(buf,sizeof buf,"%.0fm",seconds/60);
  return string(buf);
 };
 pair(t+112,"RADIO",since(ai.reportAge),"QUIET",since(f.pace.sinceContact),aqua);
 d.edge(left,t+124,right,steel,steel);
 // Run totals are separate from the live counters and timers above.
 auto total=[&](float x,const char* label,int n){
  d.label(label,x,t+144,14,71,pale,1,1);
  d.label(std::to_string(n),x,t+167,18,71,paper,1,1);
 };
 total(mid-78,"CALLS",totals.remoteCalls);
 total(mid,"ROUTES",totals.routes);
 total(mid+78,"REPLANS",totals.replans);
 for(float dx:{-39.f,39.f})d.line(mid+dx,t+135,mid+dx,t+168,1,steel);
}
float cast(const Critter& a,int i){
 const auto& spec=wildlife[i];
 const float cycle=spec.windup+spec.recovery+(i==19?.27f:.13f);
 return a.state==Critter::Attack?clamp(a.age/spec.windup,0,1):1-clamp(a.cooldown/cycle,0,1);
}
void threat(instruments& d,Game& g,float x,float y,int id){
 const auto& f=g.fauna;
 const auto& a=f.actors[id];const auto& spec=wildlife[id];
 const bool attack=a.state==Critter::Attack;
 const bool active=attack||a.state==Critter::Chase||a.state==Critter::Alert;
 const U tint=!a.hp?mint:attack?flare:active?amber:pale;
 const float top=g.stats?55:31;
 const float cx=x-152,cy=top+36,l=x-106,r=x+172;
 d.plate(cx,top,x+190,top+72,13,0xf433211e,0xee1a1011);
 d.edge(l-5,top,r+16,alpha(tint,0),tint,2);
 d.orb(cx,cy,39,0xff695056,ink);
 d.orb(cx,cy,37,ink,ink);
 d.arc(cx,cy,32,4,0,360,steel);
 d.arc(cx,cy,32,4,0,360*cast(a,id),attack?flare:a.cooldown>0?aqua:tint);
 d.halo(cx,cy,32,alpha(tint,attack?155:62));
 if(attack)d.arc(cx,cy,40,3,0,360,alpha(flare,125+int(120*std::sin(g.age*18))));
 d.creature(cx,cy,id,tint);
 d.label(caps(spec.name),l,top+25,22,174,paper,2);
 d.label(std::to_string(std::max(0,a.hp))+" / "+std::to_string(f.maxHP),r,top+24,16,98,paper,1,2);
 d.meter(l,top+33,r-l,10,f.maxHP/20,float(a.hp)/f.maxHP,flare,3);
 string status=a.hp<=0?"Defeated":a.dread>0?"Dazed":attack?spec.strike:behaviorNames[a.state];
 d.label(caps(status),l,top+62,14,126,tint);
 if(a.hp>0){
  char cd[48];
  if(a.dread>0)snprintf(cd,sizeof cd,"STUN   %.1fs",a.dread);
  else if(attack)snprintf(cd,sizeof cd,"STRIKE   %.2fs",std::max(0.f,spec.windup-a.age));
  else if(a.cooldown>0)snprintf(cd,sizeof cd,"RECOVERY   %.1fs",a.cooldown);
  else snprintf(cd,sizeof cd,"SKILL READY");
  d.label(cd,r,top+62,14,149,attack?flare:aqua,1,2);
 }
 if(active){
  V dir=unit(f.center(id)-g.m.pose.center);
  auto& c=g.m.camera;
  float dx=dot(dir,c.right),dy=-dot(dir,c.up);
  if(dot(dir,c.forward)<0)dy=std::max(.45f,dy);
  float norm=std::hypot(dx,dy);
  if(norm>.075f){
   dx/=norm;dy/=norm;
   for(int sign:{-1,1})for(int i:{0,1})
    d.line(x+dx*42,y+dy*42,x+dx*34+dy*sign*6,y+dy*34-dx*sign*6,i?3.f:5.f,i?tint:ink);
  }
 }
}
}
void UI::vitals(Game& g,float x,float y,const std::string& area){
 using namespace hud;
 instruments d{*this};
 player(d,g,area);clockFace(d,g);
 const auto& f=g.fauna;
 const auto& hit=g.d.structure;
 if(hit.piece>=0&&hit.time>0&&f.hitMarker<=0){
  float fraction=float(hit.hp)/Damage::structureHP;
  d.plate(x-85,y+58,x+85,y+98,9);
  text(hit.hp?"INTEGRITY":"BROKEN",x-70,y+78,14,paper);
  text(std::to_string(int(std::lround(100*fraction)))+"%",x+70,y+78,14,hit.hp?amber:flare,1,2);
  d.meter(x-69,y+84,138,6,12,fraction,amber);
 }
 if(!f.enabled)return;
 const bool monitor=g.run.survival&&g.directorHud;
 if(f.flash>0){
  U color=alpha(flare,int(185*f.flash/.36f));
  for(int i=0;i<2;i++){
   float a=i?w:0,b=i?w-82:82;
   quad(pt(a,0,color),pt(b,0,alpha(flare,0)),pt(b,h,alpha(flare,0)),pt(a,h,color));
  }
 }
 int id=f.hitMarker>0?f.hitId:f.focus;
 if(f.hitMarker>0)for(int l:{-1,1})for(int s:{-1,1})
  d.line(x+11*l,y+11*s,x+18*l,y+18*s,2.1f,paper);
 if(g.danger){
  const bool surrounded=g.danger==2;
  const U c=surrounded?flare:amber;
  float t=(g.stats?55:31)+(id>=0?77:0);
  float half=surrounded?90:74;
  d.plate(x-half,t,x+half,t+25,8,blend(ink,c,.25f),ink);
  for(int s:{-1,1})for(int i:{0,1})for(int j:{-1,1}){
   float px=x+(half-12-6*i)*s;
   d.line(px,t+12,px+4*s,t+12+j*5,2,c);
  }
  text(surrounded?"SURROUNDED":"CHASED",x,t+18,14,c,1,1);
 }
    // Additional, visible opponents get compact meters only while engaged
    // or wounded. Project onto the letterboxed image, including the inverse
    // of the night-vision lens warp in post.frag. Never mark through cover.
    const auto& cam=g.m.camera;
    const float fit=std::min(w/g.r.main.w,h/g.r.main.h);
    for(int i=0;i<speciesCount;++i){
        const auto& target=f.actors[i];
        if(!target.hp||id==i)continue;
        if(target.hp==f.maxHP&&target.state!=Critter::Chase&&target.state!=Critter::Attack&&
           target.state!=Critter::Recover&&target.state!=Critter::Alert)continue;
        const V offset=f.center(i)-cam.eye;
        const float depth=dot(offset,cam.forward);
        if(depth<=.006f||depth>.39f)continue;
        float rx=dot(offset,cam.right)*g.r.proj.xyz.x/depth;
        float ry=dot(offset,cam.up)*g.r.proj.xyz.y/depth;
        if(g.mode==2){
            rx=std::atan(rx*std::tan(1.041f))/1.041f;
            ry/=.824f+.17f*rx*rx;
        }
        float ax=x+rx*.5f*fit*g.r.main.w,ay=y-ry*.5f*fit*g.r.main.h;
        ay-=clamp(f.size(i)*fit*g.r.main.h/depth,9.f,72.f)+8;
        if(ax<39||ax>w-39||ay<168||ay>h-124||std::abs(rx)>.97f||std::abs(ry)>.98f||
           (std::abs(ax-x)<60&&std::abs(ay-y)<25)||g.fauna.blocked(cam.eye,f.center(i)))continue;
        if(monitor&&ax+34>w-26-directorWidth&&ay+8>directorTop&&ay-28<directorTop+directorHeight)continue;
        bool attacking=target.state==Critter::Attack;
        const U c=attacking?flare:amber;
        d.plate(ax-33,ay-7,ax+33,ay+7,5,0xea20150e,0xe515110c);
        d.meter(ax-28,ay-4,56,5,4,float(target.hp)/f.maxHP,c);
        d.edge(ax-28,ay+2,ax-28+56*cast(target,i),attacking?flare:aqua,paper,2);
        if(attacking)text("!",ax,ay-12,18,flare,1,1,true);
    }
 if(id>=0)threat(d,g,x,y,id);
 if(monitor)directorPanel(d,f);
}

void UI::meters(Game& g,float x,float y){
 using namespace hud;
 instruments d{*this};
 const auto& run=g.run;
 const auto& skills=run.skills;
 const auto& hero=roster[g.prefs.model];
 // A dark edge under each wing preserves the contrast of the icons over
 // a white worktop. The central pair shows the hero ultimate and class trait.
 const auto& trait=heroClasses[hero.classId];
 const float cy=h-71;
 const U tint=blend(accent,paper,.18f);
 auto slot=[&](int id,const string& keyText,const string& name,int left,int total){
  const bool ult=id>=2,live=id==3&&g.traitLeft>0,ready=live||!left;
  const float cx=x+(id==0?-157:id==1?157:id==2?-58:58);
  const float r=ult?37:31;
  const U c=live?mint:ready?tint:aqua;
  const float fill=live?float(g.traitLeft)/(tickRate*trait.duration):clamp(1-float(left)/std::max(total,1),0,1);
  const int sign=id==0?-1:1;
  if(!ult){
   float l=sign<0?cx-181:cx,rgt=sign<0?cx:cx+181;
   d.plate(l,cy-28,rgt,cy+27,15);
   d.edge(l+16,cy-28,rgt,alpha(c,sign<0?16:235),alpha(c,sign<0?235:16),2);
   float at=cx+sign*105;
   d.label(name,at,cy-5,17,129,paper,1,1);
   d.key(keyText,at-16,cy+12,ready?paper:pale,95);
   if(!run.survival)d.infinity(at+43,cy+12,9,c);
   else if(ready){
    d.line(at+35,cy+12,at+41,cy+17,3,c);
    d.line(at+40,cy+17,at+50,cy+6,3,c);
   }else d.arc(at+44,cy+12,7,2,50,285,pale);
  }else{
   int side=id==2?-1:1;
   for(int j=0;j<2;j++){
    float p=x+side*(101+j*7);
    for(int k:{-1,1}){
     d.line(p,cy,p+side*9,cy+k*(17-j*3),6,ink);
     d.line(p,cy,p+side*9,cy+k*(17-j*3),3,alpha(c,200-55*j));
    }
   }
  }
  const float pulse=.5f+.5f*std::sin(3*g.age);
  d.halo(cx,cy,r+15,0xca0c0602);
  d.orb(cx,cy,r+5,blend(ink,c,.47f),ink);
  d.orb(cx,cy,r+3,ink,ink);
  d.orb(cx,cy,r-4,blend(ink,c,ready?.31f:.09f),ink);
  d.arc(cx,cy,r,ult?5:4,0,360,steel);
  d.arc(cx,cy,r,ult?5:4,0,360*fill,c);
  if(ready){
   d.halo(cx,cy,r+2,alpha(accent,ult?int(38+38*pulse):35));
   d.arc(cx,cy,r-5,1,295,130,alpha(paper,130));
   d.arc(cx,cy,r-5,1,135,90,alpha(c,130));
  }
  skillIcon(*this,g.prefs.model,id,cx,cy,ult?24:21,ready?paper:steel,ready?tint:steel);
  if(ult){
   d.key(keyText,cx,cy+33,ready?c:pale,108);
   float scale=std::min(1.f,108.f/std::max(1.f,length(name,15,1)));
   text(name,cx,h-12,15*scale,paper,1,1,true);
   if(id==3&&g.run.survival&&(hero.classId==FantasyClass||hero.classId==CthulhuClass)){
    const int hp=g.fauna.pace.traitHP;
    const float y=cy-(live?73:51);
    d.plate(cx-46,y-17,cx+46,y+5,6);
    d.label(hp?"POOL  "+std::to_string(hp)+" HP":"AT DAWN",cx,y,13,83,hp?mint:pale,1,1);
   }
   if(live){
    char remain[32];
    snprintf(remain,sizeof remain,"ON  %.1fs",std::ceil(g.traitLeft*10.f/tickRate)/10);
    d.plate(cx-44,cy-68,cx+44,cy-45,6);
    d.label(remain,cx,cy-51,14,81,mint,1,1);
   }
  }
  if(!ready){
   d.orb(cx,cy,r-9,0x690f0805,0x9a0f0805);
   char secs[24];snprintf(secs,sizeof secs,id==0?"%.2f":"%.1f",std::ceil(float(left)*(id==0?100:10)/tickRate)/(id==0?100:10));
   d.label(secs,cx,cy+8,ult?27:24,2*r-13,paper,2,1);
   V p=hand(360*fill);
   disc({cx+p.x*r,cy+p.y*r},3.2f,paper,logicalScale);
  }
  if(id==0&&g.charging)d.arc(cx,cy,r+6,3,0,360*g.m.pose.charge,amber);
 };
 slot(0,"LMB  /  "+g.key(Primary),hero.primary,skills.primary,primaryTicks);
 slot(1,"RMB  /  "+g.key(Secondary),hero.secondary,skills.secondary,secondaryTicks);
 slot(2,g.key(Ultimate),hero.ultimate,skills.ultimate,ultimateTicks);
 slot(3,g.key(ClassTrait),trait.trait,g.traitCooldown,g.traitTotal);
 auto shortcut=[&](int action,const string& label,bool lit,bool left){
  float kw=clamp(length(g.key(action),14,1)+12,24,89);
  float width=length(label,14,1)+kw+27;
  float l=left?32:w-32-width;
  d.plate(l,h-50,l+width,h-19,7);
  d.key(g.key(action),l+6+kw*.5f,h-35,lit?tint:paper,kw);
  text(label,l+kw+15,h-30,14,lit?tint:paper);
 };
 shortcut(Grip,g.m.grip?"GRIP ON":"GRIP",g.m.grip,true);
 shortcut(TravelMap,"MAP",false,false);
 // Pin flight guidance to the dial. Keep hints, kill notices and the
 // crosshair separate from the player's silhouette at minimum FOV.
 if(g.m.flying){
  char value[64];snprintf(value,sizeof value,"%s   %.2f m",g.m.hovering?"HOVER":"FLIGHT",g.m.pose.center.z-g.m.radius);
  d.plate(33,122,327,180,11);
  text(value,48,145,16,aqua);
  d.label("Release "+g.key(Jump)+" to drop",313,145,14,136,pale,1,2);
  d.label((g.m.hovering?"Release "+g.key(Hover)+" to climb":"Hold "+g.key(Hover)+" to hover"),48,168,15,248,paper);
 }
 // Keep the ranking warning visible through flight, landing and pauses.
 // The countdown follows simulation time, independent of transient hints.
 const bool stranded=run.ranked&&run.stranded;
 if(stranded||g.noticeTime>0){
  const int left=(outsideTicks-run.outside+tickRate-1)/tickRate;
  const string& message=stranded?"No hunter can follow here. Unranked in "+std::to_string(left)+" s":g.note;
  const float top=g.m.flying?189.f:122.f;
  float span=std::min(392.f,length(message,15,1));
  d.plate(33,top,65+span,top+29,8,0xdf22180e,0xeb16110b);
  d.label(message,49,top+20,15,392,stranded?amber:paper);
 }else if(!g.m.flying&&g.age<7&&!g.danger&&g.mode!=2){
  d.plate(w-168,h-90,w-32,h-59,7);
  d.key("Esc",w-143,h-75,paper);
  text("SETTINGS",w-115,h-70,14,paper);
 }
 // Hollow centre, crisp dark keyline, separate reload and charge arcs.
 const float radius=g.charging?18:9;
 for(int i=0;i<4;i++){
  d.arc(x,y,radius,3.6f,i*90+12,66,0x9f100b05);
  d.arc(x,y,radius,1.75f,i*90+12,66,paper);
 }
 if(g.charging)d.arc(x,y,radius+3,3,0,360*g.m.pose.charge,tint);
 if(skills.primary)d.arc(x,y,14,2,0,360*(1-float(skills.primary)/primaryTicks),tint);
 disc({x,y},2.7f,ink,logicalScale);disc({x,y},1.65f,paper,logicalScale);
}
