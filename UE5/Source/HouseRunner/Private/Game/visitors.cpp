#include "rig.hpp"

// These rigs keep a stable joint order in all poses. Flight appendages
// fold or retract into the body so an exported animation can use the same
// rigid links from rest to full deployment. +Y is forward, local units mm.
namespace {
constexpr V p(double x,double y,double z){return {float(x),float(y),float(z)};}
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr V ink=p(.035,.028,.058),snow=p(.96,.97,1),gold=p(1,.70,.15);
constexpr V jade=p(.21,1,.56),ice=p(.18,.79,1),rose=p(1,.19,.46);
constexpr float pi=3.14159265f;
float sq(float x){return x*x;}
float pos(float x){return std::max(x,0.f);}
struct Frame {
 V at;
 float pitch=0,yaw=0;
 V operator()(float x,float y,float z)const{
  return at+rotate(rotate({x,y,z},X,pitch),Z,yaw);
 }
};
V polar(float angle){return p(cosf(angle),sinf(angle),0);}
void bead(Rig3& r,V a,float size,V c,float gloss=.3f){
 r.oval(a,p(size,size,size),c,gloss);
}
// Bioluminescent plates double as vanes. A power stroke fans them
// sideways while the smaller pair of arms folds in under the breastplate.
void quills(Rig3& r){
 constexpr V shell=p(.23,.19,.46),skin=p(.095,.19,.23),bone=p(.84,.80,.63);
 float t=r.t,f=r.flight,w=r.walk,k=r.phase,stab=r.attack,flare=r.alt;
 float breath=.13f*sinf(3*t),lunge=.56f*stab+.23f*w;
 V hip=p(.25*w*sinf(k),-.24,4.3+.19*w*cosf(2*k)+breath+.5*r.air);
 V chest=hip+p(0,.52+lunge,2.39-.37*stab+.32*flare-.38*r.climb);
 Frame head{chest+p(0,.56+.4*stab,1.92+breath-.16*r.charge),-.12f-.2f*stab,.1f*sinf(t)};
 r.oval(hip,p(1.34,.97,.92),skin);
 r.rod(hip,chest,.89f,.91f,ink,.4f,4);
 for(int i=0;i<5;i++){
  V a=mix(hip,chest,.13f+i*.15f);
  r.oval(a,p(.95+i*.09,.90,.43),i%2?shell:skin,.24f);
  r.oval(a+Y*.84f,p(.25,.08,.15),r.accent,1.25f+r.charge);
 }
 r.oval(chest,p(1.88,1.13,1.36),shell,.22f,1);
 r.rod(chest,head.at,.7f,.66f,skin);
 r.oval(head.at,p(1.28,1.38,1.31),skin,.28f,0,head.pitch);
 r.oval(head(0,.75,-.06f),p(.86,.85,.92),ink,.18f);
 r.rod(head(0,.64f,.42f),head(0,-1.85f,2.8f),.77f,.7f,shell,.17f,2);
 for(float s:{-1.f,1.f}){
  for(int i=0;i<3;i++){
   V eye=head(s*(.41+.225*i),1.50-.19*i,.08+.24*i);
   r.oval(eye,p(.18,.14,.3-.045*i),i==1?gold:r.accent,1.6f+.9f*r.charge,0,0,0,s*.33f);
   r.rod(head(s*(.29+i*.29),.91-.11*i,.65+.045*i),head(s*(.62+.64*i),-1.75-.18*i,2.57-.58*i+.42*flare),.31f,.33f,bone,.28f,2);
  }
  V jaw=head(.72*s,1.07f,-.2f);
  r.rod(jaw,head((.37+.66*stab)*s,1.98f,-1.05f),.28f,.26f,bone,.2f,2);
  V shoulder=chest+p(1.92*s,0,.45);
  V elbow=shoulder+p((.48+.75*flare)*s,-.9+1.75*stab,-1.63);
  V fist=elbow+p(s*(.32-1.17*stab+flare),1.28+1.1*stab,-1.21+1.64*stab);
  r.rod(chest,shoulder,.86f,.87f,shell);
  r.oval(shoulder,p(.95,1,.94),shell,.19f);
  r.rod(shoulder,elbow,.58f,.52f,skin,.49f,4);
  r.rod(elbow,fist,.72f,.58f,shell,.21f,5);
  for(int i=-1;i<=1;i++){
   V root=fist+p(i*.29,0,0);
   r.rod(root+p(0,-.23,.25),root+p(i*.23,.76+stab,-1.06+1.55*stab),.14f,.17f,bone,.29f,2);
  }
  V small=chest+p(1.18*s,.47,-.99);
  V claw=small+p(.29*s,1.06+.48*flare,-.86+.86*flare);
  r.rod(small,claw,.3f,.28f,skin,.21f,5);
  for(int i:{-1,1})r.rod(claw,claw+p(.21*i,.84,-.36),.13f,.14f,r.accent,1.3f,1);
  for(int i=0;i<7;i++){
   V a=chest+p(s*(.65+.15*i),-.54,.97-.34*i);
   float fan=f*(1-.22f*r.hoverBlend)+.62f*flare;
   V b=a+p(s*(1.21+.17*i+fan*(3.5-.27*i)),-1.86-.26*i-.28*sinf(t*4+i),3.48-.86*i+f*sinf(t*9-.26*i));
   r.rod(a,b,.37f,.36f,shell,.16f,2);
   r.rod(mix(a,b,.54f),b+(b-a)*.07f,.21f,.23f,i%3?r.accent:jade,1.2f+.83f*r.charge,1);
  }
  float stride=s*w*sinf(k),lift=w*pos(s*cosf(k));
  V thigh=hip+X*(s*.87f),knee=thigh+p(.42*s,1.14+stride,-1.79+.43*r.air);
  V heel=p(1.48*s,-.86+stride,1.36+.54*lift+.67*r.air);
  V toe=p(1.46*s,.21+1.09*stride-f,.29+.65*lift+1.16*r.air);
  r.rod(thigh,knee,.78f,.79f,shell,.24f,4);
  r.rod(knee,heel,.46f,.43f,skin,.32f,4);r.rod(heel,toe,.31f,.31f,shell);
  r.oval(knee,p(.64,.63,.59),shell,.19f);
  for(int j=-1;j<=1;j++){
   V end=toe+p(.43*j,1-.12*j*j,-.17);
   r.rod(toe-X*(j*.04f),end,.23f,.25,bone,.22f,1);r.foot(end);
  }
 }
}
// A ray's wingbeat travels from the leading to the trailing edge. The
// little paired cephalic lobes curl forward when charging its mouth.
void manta(Rig3& r){
 constexpr V navy=p(.085,.145,.36),azure=p(.14,.41,.61),cream=p(.72,.85,.92);
 float t=r.t,f=r.flight,k=r.phase,w=r.walk,shoot=r.attack,spread=r.alt;
 float cycle=2.8f*t+.45f*w*sinf(k)+f*4.f*sinf(2*t);
 V core=p(0,0,4.68+.24*sinf(t*2.1f)+r.air*.28+.19*r.charge);
 r.oval(core,p(2.56,3.23,1.42),navy,.22f);
 r.oval(core+p(0,.23,-.58),p(2.13,3.02,.98),cream);
 r.oval(core+p(0,2.4,-.48),p(1.45,1,.52+.32*shoot),ink);
 for(int i=-3;i<=3;i++)
  r.oval(core+p(.32*i,3.39-.026*i*i,-.54),p(.11,.14,.27+.28*shoot),i%2?jade:r.accent,1.42f+1.1f*r.charge);
 for(float s:{-1.f,1.f}){
  V eye=core+p(2.38*s,1.68,.57);
  bead(r,eye,.58f,navy);bead(r,eye+p(.24*s,.39,.05),.34f,r.accent,1.32f);
  bead(r,eye+p(.35*s,.59,.12),.19f,ink);bead(r,eye+p(.36*s,.71,.22),.07f,snow,1.5f);
  V horn=core+p(1.46*s,2.1,-.46);
  V hook=horn+p(.48*s,1.51+shoot,.23-.78*r.charge);
  r.rod(horn-Y*.65f,hook,.54f,.45f,azure,.32f,5);
  r.rod(hook-Y*.35f,hook+p(-.64*s,.85,.77),.28f,.21f,cream,.3f,2);
  for(int i=0;i<14;i++){
   float u=float(i)/13, v=2*u-1;
   float wave=sinf(cycle-2.05f*u);
   V a=core+p(1.37*s,2.12-4.67*u,.1-.29*v*v);
   V b=a+p(s*(2.4+3.22*(1-v*v)+f+1.03*spread),-1.33-1.73*u,
             wave*(1.72+f*1.17-spread*.45)+.46*spread);
   r.rod(a-X*(.8f*s),b,.585f,.58f,i%3?navy:azure,.18f,5,Y);
   r.rod(mix(a,b,.69f),b+(b-a)*.04f,.206f,.204f,i%4?azure:r.accent,i%4?.28f:1.3f,1,Y);
   if(i%2==0){
    V spot=mix(a,b,.35f)+Z*.57f;
    r.oval(spot,p(.31,.22,.16),i%4?cream:jade,1.39f);
   }
  }
  for(int j=0;j<5;j++){
   V gill=core+p(s*(1.15+.09*j),1.69-.56*j,-1.14);
   r.rod(gill-X*(.48f*s),gill+p(.44*s,-.39,.08),.09f,.08f,navy);
  }
  V fin=core+p(s*.52,-1.8,1.1);
  r.rod(fin+Y,fin+p(.45*s,-1.97,1.5+.22*sinf(t*2)),.25,.83f,azure,.26f,1);
 }
 V last=core-Y*2.34f;
 for(int j=0;j<13;j++){
  float u=j/12.f,curve=.29f*j;
  V q=last+p((.22+.18*w)*sinf(t*3-curve)+spread*.23,-.64+.39*clamp((8-r.clearance)/5,0,1),
                .22*cosf(2*t-curve)+u*.09);
  float radius=.35f-.25f*u;
  r.rod(last+(last-q)*.3f,q+(q-last)*.3f,radius,radius,j%3?navy:r.accent,j%3?.33f:1.2f);
  last=q;
 }
 r.rod(last+Y*.46f,last+p(0,-1.33,.71),.31f,.23f,jade,1.43f,2);
}
// Articulated tripodal walker with a free-spinning diffraction iris and
// three offset leg cycles. In flight the three feet unfold into rotors.
void prism(Rig3& r){
 constexpr V metal=p(.11,.10,.24),amethyst=p(.46,.22,.71),opal=p(.78,.78,.94);
 float t=r.t,f=r.flight,run=r.walk,shoot=r.attack,burst=r.alt;
 V c=p(.12*run*sinf(r.phase),-.3*shoot,6.43+.23*sinf(3*t)+.35*r.air-.42*r.climb);
 r.oval(c,p(1.84,1.68,2),metal,.15f,3);
 r.oval(c+Y*1.43f,p(1.43,.54,1.44),amethyst,.23f,3);
 V iris=c+Y*(1.48f+.19f*sinf(4*t)+.58f*shoot);
 r.oval(iris,p(1.24,.72,1.24),ink,.09f);
 bead(r,iris+Y*.49f,.77f+.31f*r.charge,ice,1.9f+r.charge);
 r.oval(iris+Y*(1.18f+.31f*r.charge),p(.38,.16,.38),snow,1.8f);
 for(int i=0;i<12;i++){
  V axis=rotate(Z,Y,i*pi/6+.54f*t);
  V q=iris+axis*(1.12f+.43f*burst+.16f*r.charge);
  r.rod(q+Y*.18f,q+axis*.84f-Y*.25f,.27f,.32f,i%2?metal:opal,.18f,3,Y);
  bead(r,q+Y*.3f,.12f,r.accent,1.46f);
 }
 for(int i=0;i<7;i++){
  float a=i*2*pi/7+.64f*t;
  V arm=polar(a),root=c+arm*1.37f+Z*1.23f;
  V apex=root+arm*(1.72f+burst*1.76f)+Z*(3.18f+.44f*sinf(3*t+i));
  r.rod(root,apex,.73f,.72f,amethyst,.16f,3,Z);
  r.rod(mix(root,apex,.39f)+arm*.67f,apex+arm*.36f,.17f,.19f,r.accent,1.23f+r.charge,1,Z);
  r.rod(apex-Z*.67f,apex+arm*.25f+Z*.74f,.46f,.44f,opal,.24f,1,Z);
 }
 for(int i=0;i<3;i++){
  float angle=pi*(.19f+i*2/3.f),gait=r.phase+angle;
  V a=polar(angle),perp=cross(Z,a);
  V hip=c+a*1.44f-Z*.8f;
  V knee=hip+a*(2.16f+f*.9f)+Z*(.78f+run*.49f*cosf(gait));
  V ankle=a*(4.51f+f*.94f)+Y*(run*.92f*sinf(gait))+Z*(.96f+run*pos(cosf(gait))+.63f*r.air+2.33f*f);
  r.rod(hip,knee,.61f,.49f,metal,.16f,3,Z);
  r.rod(knee,ankle,.57f,.48f,opal,.22f,1,perp);
  bead(r,knee,.78f,metal);bead(r,knee+.61f*a,.32f,r.accent,1.25f);
  V middle=mix(knee,ankle,.37f);
  r.rod(knee+.46f*a,middle+.59f*a,.16f,.21f,ice,1.45f,3,perp);
  r.rod(middle+.59f*a,ankle+.16f*a,.12f,.14f,amethyst,.11f,3,perp);
  bead(r,ankle,.55f,metal);r.foot(ankle-.89f*Z);
  for(int j=0;j<5;j++){
   V axis=polar(angle+2*pi*j/5+f*t*13);
   r.rod(ankle,ankle+axis*(.69f+.87f*f)-Z*(.88f-.78f*f),.18f,.17f,f>.12f?ice:amethyst,.26f+f,1);
   V q=ankle+axis*(.29f+.86f*f)-Z*(.27f+f*(.75f+.09f*sinf(j+16*t))*(1-.35f*r.hoverBlend));
   bead(r,q,.11f,r.accent,1.61f);
  }
 }
}
// A rolling wave from head to tail drives the wyrm's plated trunk and
// paired walking limbs. Back plates spread into swimming fans on takeoff.
void riftjaw(Rig3& r){
 constexpr V shell=p(.63,.155,.12),bone=p(1,.82,.64),red=p(.35,.064,.138);
 float t=r.t,run=r.walk,f=r.flight,bite=r.alt,spit=r.attack;
 float fold=clamp((6-r.clearance)/4,0,1);
 auto spine=[&](float a){
  float wave=3*t-.51f*a+run*.48f*sinf(r.phase);
  float z=.99f+5.42f*sq(pos(1-.126f*a))+.15f*cosf(wave);
  return p((.27+f*.61)*sinf(wave),(2.6-.79*a)*(1-.35*fold)+1.33*bite*pos(1-.32f*a),z+r.air*.73f+f*.28f*sinf(wave)+spit*.67f*pos(1-.36f*a));
 };
 for(int i=0;i<11;i++){
  V c=spine(i);float size=1.59f-.088f*i;
  r.rod(c,spine(i+1),size*.75f,size*.71f,ink);
  r.oval(c,p(size,1.08,size*.83),i%2?red:shell,.28f,0,.74f*pos(1-.15f*i));
  V ridge=c+p(0,-.54,size*.55f);
  r.rod(ridge,ridge+p(0,-.91,1.15-.06*i),.35f,.28f,i%3?bone:r.accent,.26f,2);
  for(float s:{-1.f,1.f}){
   float beat=sinf(t*10-.84f*i);
   V flank=c+X*(s*size*.75f);
   V wing=flank+p(s*(.61+f*(2.7+.37*beat)),-1.27,.28+f*beat);
   r.rod(flank,wing,.38f,.37f,i%3?shell:gold,.29f,2);
   bead(r,flank+p(.34*s,-.22,.24),.23f,r.accent,1.3f+r.charge);
   if(i>=5&&i<=9){
    float stride=r.phase+i*pi;
    V knee=flank+p(s*.82,.23,.16);
    V foot=knee+p(s*.46,.21+s*run*.45*sinf(stride),-knee.z+.12+r.air*.93+run*.39*pos(s*cosf(stride)));
    r.rod(flank,knee,.22f,.24f,red,.32f,4);
    r.rod(knee,foot,.19f,.21f,bone,.28f,1);r.foot(foot);
   }
  }
 }
 V face=spine(0)+Y*.83f;
 r.oval(face,p(1.81,1.11,1.48),shell,.2f);
 r.oval(face+Y*.74f,p(1.35,.85,1.26),ink,.37f);
 for(int i=0;i<12;i++){
  V arm=rotate(Z,Y,i*pi/6);
  V root=face+Y*1.17f+arm*1.18f;
  r.rod(root,root+Y*.75f-arm*(.55f+.22f*bite),.18f,.18f,bone,.18f,2);
 }
 bead(r,face+Y*1.47f,.39f+.35f*r.charge,r.accent,1.7f);
 for(float s:{-1.f,1.f}){
  V eye=face+p(1.24*s,.21,1.42);
  r.rod(face,eye,.36f,.4f,red);
  bead(r,eye,.55f,ink);bead(r,eye+p(.11*s,.36,.18),.33f,gold,1.55f);
  V base=face+p(1.22*s,.15,-.15),hinge=base+p(s*(1.32+.51*spit-.67*bite),1.66,-.2);
  r.rod(base,hinge,.72f,.8f,red,.25f,4);
  r.rod(hinge-Y*.33f,hinge+p(s*(-1.32+.39*spit-.66*bite),1.48,.69),.54f,.63f,bone,.21f,2);
  for(int j=0;j<3;j++){
   V a=face+p(1.42*s,-.34-.57*j,.67);
   r.rod(a,a+p((1.71+j*.43)*s,-1.6,1.88-.51*j),.27f,.35f,r.accent,.23f,2);
  }
 }
}

// Build a skirt from overlapping, independently lagged flutes. On lift
// the hem trails the hips, then opens again when the player hovers.
void shroud(Rig3& r,V waist,V outer,V inner,V hem,float radius,int count){
 float f=r.flight,trail=f*(1-.57f*r.hoverBlend);
 for(int i=0;i<count;i++){
  float a=i*2*pi/count;
  V axis=polar(a);
  float ripple=sinf(r.t*4+3*a);
  V seam=waist+axis*.76f;
  V tip=axis*(radius+.22f*ripple+f*.45f)+p(0,-.31-trail*1.74-.37*r.walk,.62+.32*ripple+.23*(i%2)+f*.48);
  float width=radius*3.72f/count;
  r.rod(tip,seam+Z*.6f,width*1.25f,.68f,i%2?inner:outer,.46f,1,cross(Z,axis));
  V edge=mix(tip,seam,.18f);
  r.rod(edge+axis*.44f,tip+axis*.25f+Z*(.17f*ripple),width*.84f,.21f,hem,1.12f,1,cross(Z,axis));
 }
}
void flame(Rig3& r,V base,float s,V c,float phase){
 for(int i=0;i<5;i++){
  V d=polar(2*pi*i/5);
  float q=r.t*9+i+phase;
  V root=base+d*(s*.28f);
  V end=base+s*p(.33*sinf(q),.37*cosf(q),1.04+.37*sinf(q*.72));
  r.rod(root-Z*(.16f*s),end,.26f*s,.25f*s,c,1.43f,2);
 }
 r.oval(base+Z*(.32f*s),p(.23*s,.23*s,.48*s),snow,1.9f,1);
}
void reaper(Rig3& r){
 constexpr V velvet=p(.1,.083,.174),lining=p(.27,.15,.33),bone=p(.88,.88,.76);
 float f=r.flight,t=r.t,hook=r.attack,sweep=r.alt,bob=.22f*sinf(t*2.75f);
 V waist=p(.13*r.walk*sinf(r.phase),0,4.7+bob+.43*r.air);
 V chest=waist+p(0,.32+.37*hook,2.1-.48*sweep);
 V hood=chest+p(0,.35,1.99+.09*sinf(t*3));
 shroud(r,waist,velvet,lining,r.accent,2.32f,15);
 r.rod(waist-Z*.96f,chest+Z*.9f,1.47f,1.07f,velvet,.67f,4);
 r.oval(chest,p(2.13,1.32,1.08),lining,.64f);
 r.oval(hood,p(1.68,1.65,2.04),velvet,.64f,1);
 r.rod(hood+Z,hood+p(.15,-1.94,2.84),.88f,.86f,velvet,.65f,2);
 r.oval(hood+Y*1.13f,p(1.35,.73,1.4),ink,.81f);
 for(float s:{-1.f,1.f}){
  r.oval(hood+p(.5*s,1.805,.04),p(.33,.099,.115),r.accent,2.f,0,0,0,-s*.31f);
  V shoulder=chest+p(s*1.67,0,0);
  V elbow=shoulder+p(s*.63,.44+.66*hook,-1.54+.69*hook);
  V grip=elbow+p(s*(.62-1.04*sweep),1.21+.91*hook,.45+.83*sweep);
  r.rod(shoulder-Z*.11f,elbow,.8f,.93f,velvet,.51f,4);
  r.rod(elbow-Z*.19f,grip,.23f,.21f,bone,.36f,4);
  r.rod(mix(elbow,grip,.55f),shoulder+Z*.72f,1.02f,.93f,velvet,.55f,1);
  r.oval(grip,p(.34,.39,.37),bone);
  for(int j=0;j<4;j++){
   V a=grip+p(-.21*s,.18,.37-.213*j);
   r.rod(a-X*(.17f*s),a+p(.41*s,.24,.04),.11f,.11f,bone,.33f,4);
  }
  for(int j=0;j<6;j++){
   V a=chest+p(1.53*s,-.68,.45-.24*j);
   V b=a+p(s*(.43+f*(4.74-.42*j)),-1.13-f*.68,.54-j*.76+f*(1.32+sinf(6*t+.33*j)));
   r.rod(a,b,.55f,.68f,j%2?velvet:lining,.34f,2);
   r.rod(mix(a,b,.66f),b+(b-a)*.11f,.19f,.22f,r.accent,1.11f,2);
  }
  if(s<0){flame(r,grip+Z*.43f,.81f+.63f*r.charge,r.accent,1);continue;}
  V shaft=unit(p(.31-1.27*sweep,-.44*hook,1-.62*sweep)),side=unit(cross(shaft,Y));
  V top=grip+shaft*4.81f;
  r.rod(grip-shaft*4.5f,top,.15f,.15f,p(.49,.36,.24),.27f,3);
  bead(r,top,.36f,gold);bead(r,grip-shaft*4.45f,.28f,r.accent,1.26f);
  for(int i=0;i<9;i++){
   auto blade=[&](float a){return top+side*(5.89f*a)+shaft*(1.82f*a-3.43f*a*a);};
   float u=i/9.f;
   V a=blade(u-.046f),b=blade(u+.15f);
   r.rod(a,b,.11f,.51f-.35f*u,bone,.19f,3,Y);
   r.rod(a-shaft*(.41f-.33f*u),b-shaft*(.41f-.33f*u),.08f,.11f,r.accent,1.44f,3,Y);
  }
 }
 bead(r,chest+Y*1.27f,.39f,gold);
 bead(r,chest+Y*1.52f,.27f,r.accent,1.4f);
}
void lantern(Rig3& r){
 constexpr V silk=p(.54,.61,.8),gown=p(.28,.29,.58),skin=p(.82,.83,.95),shadow=p(.17,.12,.34);
 float t=r.t,f=r.flight,cast=r.attack,orbit=r.alt;
 V waist=p(.18*r.walk*sinf(r.phase),0,4.71+.21*sinf(t*2.4)+.46*r.air);
 V chest=waist+p(0,.28+.51*cast,2.24-.34*r.climb);
 V face=chest+p(0,.42,1.99+.07*sinf(t*3.2));
 shroud(r,waist,gown,silk,r.accent,2.16f,18);
 r.rod(waist-Z,chest+Z*.7f,1.12f,.9f,gown,.49f,4);
 r.oval(waist,p(1.26,1.03,.32),gold,.22f);
 r.oval(chest,p(1.45,.97,.88),silk);
 r.rod(chest,face,.57f,.55f,skin);
 r.oval(face,p(1.12,1.12,1.39),skin,.53f);
 r.oval(face+p(0,-.28,.45),p(1.5,1.47,1.39),snow,.47f);
 for(int i=-7;i<=7;i++){
  float a=i*.235f;V axis=p(sinf(a),-cosf(a),0);
  V root=face+axis*1.21f+Z*.88f;
  V mid=root+axis*.56f+p(0,-.39,-3.9);
  V tip=mid+axis*(.57f+2.64f*f)+p(.48*sinf(2*t+i*.44),-.76-f*1.84,-3.46+(i%2)*.45+f*(1.82+sin(4*t+i)));
  r.rod(root+Z*.42f,mid-Z*.51f,.48f,.45f,i%3?snow:silk,.47f,5);
  r.rod(mid+Z*.75f,tip,.52f,.46f,i%2?snow:silk,.42f,2);
  bead(r,tip,.17f,ice,1.48f);
 }
 for(float s:{-1.f,1.f}){
  r.oval(face+p(s*.45,1.045,.01),p(.28,.094,.39),shadow,.47f);
  r.oval(face+p(s*.45,1.132,.04),p(.11,.055,.23),r.accent,1.75f);
  r.rod(face+p(.17*s,1,.42),face+p(.84*s,.83,.51),.078f,.061f,shadow);
  r.rod(face+p(.26*s,1.11,.89),face+p(1.31*s,.44,-.46),.37f,.38f,snow,.37f,5);
  r.rod(face+p(.81*s,.11,1.21),face+p(1.26*s,.12,2.49),.24f,.26f,gold,.21f,2);
  V shoulder=chest+X*(1.22f*s);
  V hand=shoulder+p(s*(1.48+.96*orbit),1.12+.77*cast,-.71+s*.34+.54*cast+.5*orbit);
  r.rod(shoulder-X*(s*.39f),hand,.53f,.59f,silk,.48f,5);
  r.rod(hand-Z*2.36f,hand+Z*.3f,.59f,.51f,gown,.52f,1);
  bead(r,hand,.32f,skin);
  V light=hand+p(.36*s+.19*sin(3*t),.43,.93+.33*r.charge+.7*cast+.21*sin(t*3+s));
  for(float edge:{-1.f,1.f})r.oval(light+Z*(.89f*edge),p(.68,.68,.16),gold,.14f,3);
  for(int j=0;j<4;j++){
   V a=light+polar(j*pi/2+t)*.61f;
   r.rod(a-Z*.95f,a+Z*.95f,.067f,.069f,shadow,.29f,3);
  }
  flame(r,light-Z*.5f,.86f,r.accent,s*3);
 }
 bead(r,chest+Y,.28f,ice,1.38f);
}
void hollow(Rig3& r){
 constexpr V iron=p(.21,.23,.31),silver=p(.48,.57,.71),wine=p(.57,.07,.133);
 float f=r.flight,t=r.t,k=r.phase,w=r.walk,jab=r.attack,bash=r.alt;
 V hip=p(.14*w*sinf(k),0,4.14+.22*w*sinf(2*k)+.55*r.air);
 V chest=hip+p(0,.44+.85*jab+.39*bash,2.72-.29*jab-.31*r.climb);
 r.oval(hip,p(1.51,1.15,1.07),iron,.19f,3);
 r.rod(hip,chest+Z*1.26f,1.69f,1.17f,iron,.17f,4);
 r.oval(chest,p(1.87,1.36,1.28),silver,.18f,3);
 for(int i=0;i<4;i++)r.oval(hip+p(0,.3,.49+i*.35),p(1.49,1.12,.34),i==0?gold:silver,.23f);
 // Leave the neck open. A flame and a suspended cracked crown identify
 // the lost head without a conventional helmet or face.
 V socket=chest+Z*1.17f;
 r.oval(socket,p(1.09,1.06,.26),gold,.16f);
 r.oval(socket+Z*.12f,p(.88,.88,.23),ink);
 flame(r,socket+Z*.26f,1.3f+.26f*r.charge,r.accent,t);
 for(int i=0;i<9;i++){
  V a=polar(i*2*pi/9+.3f*t);
  V root=socket+a*.83f+Z*(2.14f+.19f*sinf(t*3)+.16f*a.x);
  r.rod(root,root+a*.12f+Z*(.62f+.23f*(i%2)),.33f,.24f,gold,.15f,1);
 }
 for(float s:{-1.f,1.f}){
  float stride=w*s*sinf(k),lift=w*pos(s*cosf(k));
  V knee=hip+p(1.11*s,.49+stride,.48*r.air-1.79);
  V toe=p(s*1.22,.38+1.08*stride-f,.41+.59*lift+.93*r.air);
  r.rod(hip+X*(s*.74f),knee,.69f,.71f,iron,.26f,3);
  r.rod(toe,knee,.69f,.63f,silver,.21f,4);
  r.oval(knee,p(.71,.76,.64),gold,.21f,3);
  r.oval(toe,p(.68,1.16,.43),iron,.27f,3);r.foot(toe-Z*.41f);
  V shoulder=chest+p(2.01*s,0,.21);
  V hand=shoulder+p(.57*s,1.59+(s>0?jab*2.42:bash*1.27),-1.28+.51*jab);
  V elbow=mix(shoulder,hand,.47f)-Z*(1.04f-.74f*jab);
  r.rod(shoulder,elbow,.71f,.68f,iron,.22f,4);
  r.rod(elbow,hand,.63f,.64f,silver,.18f,3);
  bead(r,hand,.62f,iron);
  for(int j=0;j<3;j++)r.oval(shoulder+Z*(.47f-.43f*j),
    p(1.19-j*.07,1.13-j*.06,.54),j==1?gold:silver,.18f,3);
  for(int j=0;j<6;j++){
   V top=shoulder+p(-s*.31*j,-.71,0);
   V tip=top+p(s*(.25+f*(3.74-.51*j)),-1.63-1.49*f,-5.02+.24*sinf(t*3+j)+f*(4.62+sin(6*t+.61*j)));
   r.rod(top,tip,.47f,.34f,j==0?gold:wine,.38f,5);
   bead(r,tip,.16f,r.accent,1.48f);
  }
  if(s>0){
   V axis=unit(p(.73,1,1.08-1.09*jab));
   r.rod(hand-axis*3.17f,hand+axis*4.11f,.17f,.16f,iron,.25f,3);
   for(int j=0;j<5;j++)bead(r,hand+axis*(.6f+.16f*j),.33f,j%2?gold:iron);
   r.rod(hand+axis*3.1f,hand+axis*6.19f,.54f,.61f,silver,.15f,1);
   r.rod(hand+axis*4.8f,hand+axis*6.72f,.26f,.27f,r.accent,1.5f,1);
  }else{
   V shield=hand+Y*.77f+X*.29f;
   r.oval(shield,p(1.85,.36,2.5),gold,.17f,3);
   r.oval(shield+Y*.17f,p(1.62,.33,2.28),iron,.19f,3);
   for(float a:{-.75f,0.f,.75f})
    r.rod(shield+p(a,.49,1.51-std::abs(a)),shield+p(0,.55,-1.39),.21f,.11f,r.accent,1.32f,1);
   for(int i=0;i<12;i++)bead(r,shield+p(1.48*sin(pi*i/6),.48,1.97*cos(pi*i/6)),.103f,i%3?gold:ice);
  }
 }
}
void jinx(Rig3& r){
 constexpr V crimson=p(.84,.09,.23),aubergine=p(.23,.06,.33),ivory=p(.98,.91,.82);
 float t=r.t,w=r.walk,k=r.phase,f=r.flight,toss=r.attack,cascade=r.alt;
 float bounce=.27f*sinf(t*4)+.23f*w*sinf(2*k);
 V hips=p(.27*w*sinf(k),0,4.28+bounce+.49*r.air);
 V chest=hips+p(.37*sin(t*2),.24+.71*toss,2.45-.47*cascade);
 Frame face{chest+p(0,.41,1.73),-.14f*toss,.23f*sinf(t*1.71f)};
 r.rod(hips-Z*.66f,chest+Z*.6f,1.16f,.86f,aubergine,.34f,4);
 r.oval(hips,p(1.52,.91,.79),crimson);
 for(int i=0;i<13;i++){
  V a=polar(2*pi*i/13);
  r.oval(chest+a*1.32f,p(.55,.68,.43),i%2?ivory:gold,.36f,1);
  r.rod(hips+a*.88f,hips+a*1.91f-Z*.88f,.53f,.45f,i%2?ink:crimson,.32f,1);
 }
 r.oval(face.at,p(1.51,1.26,1.64),ivory,.52f);
 r.oval(face(0,-.32f,.78f),p(1.65,1.49,1.03),aubergine);
 bead(r,face(0,1.32f,-.08f),.22f,crimson);
 for(int i=-3;i<=3;i++){
  V at=face(.28f*i,1.14f-i*i*.016f,-.59f+.031f*i*i);
  r.oval(at,p(.186,.125,.146),ink);
  bead(r,at+Y*.109f,.058f,gold);
 }
 for(float s:{-1.f,1.f}){
  V c=s<0?crimson:aubergine;
  r.oval(face(s*.61,1.14f,.21f),p(.27,.21,.53),ink,.27f,0,0,0,-.35f*s);
  bead(r,face(s*.61,1.31f,.17f),.115f,r.accent,1.84f);
  V hat=face(.81*s,-.33f,1.19f);
  V b=hat+p(1.36*s,-.29,1.77+.37*sinf(t*4+s));
  V bell=b+p(1.24*s,.42,-1.76+.42*cosf(4*t+s));
  r.rod(hat-Z*.29f,b+Z*.17f,.86f,.84f,c,.33f,5);
  r.rod(b-X*(.36f*s),bell,.57f,.51f,c,.27f,2);bead(r,bell,.29f,gold);
  V heel=p(1.37*s,s*w*sinf(k),.41+.52*w*pos(s*cosf(k))+.82*r.air);
  V knee=hips+p(s*1.05,.67+.64*s*w*sinf(k),-1.75+.57*r.air);
  r.rod(hips+X*(s*.75f),knee,.66f,.54f,c,.38f,4);
  for(int j=0;j<6;j++)r.rod(mix(heel,knee,j/6.f),mix(heel,knee,(j+1.28f)/6),.39f,.39f,j%2?ink:ivory,.31f,3);
  r.oval(heel,p(.57,1.21,.44),c);r.foot(heel-Z*.4f);
  r.rod(heel+Y*.47f,heel+p(0,1.64,.49),.33f,.37f,c,.27f,2);
  bead(r,heel+p(0,1.64,.49),.22f,gold);
  V shoulder=chest+p(s*1.45,0,-.36);
  V elbow=shoulder+p(1.21*s,.49,-1.32+.86*cascade);
  V hand=elbow+p(s*(.55+.82*cascade),1.27+1.62*toss,.65+.44*sinf(6*t+s));
  r.rod(shoulder,elbow,.65f,.67f,c,.3f,4);
  r.rod(elbow,hand,.51f,.53f,c,.34f,5);
  bead(r,hand,.47f,ivory);
  // A fan of conjured cards unfolds into a pair of airfoils.
  for(int i=-2;i<=2;i++){
   float angle=i*(.26f+.19f*f)+s*(.34f+.65f*f+.26f*cosf(4*t));
   V axis=rotate(Z,Y,angle);
   V card=hand+axis*(1.57f+1.42f*f+.83f*toss)-Y*(f*1.36f+.11f*i);
   r.oval(card,p(.61,.091,.91),ivory,.33f,3,0,0,angle);
   for(float j:{-1.f,1.f})r.oval(card+Y*(j*.086f),p(.24,.071,.25),i%2?r.accent:crimson,1.12f+.73f*r.charge,3,0,0,angle+.79f);
  }
 }
}

// Pets share a diagonal gait and a jaw joint. Length, leg stance, muzzle,
// ear base, coat pattern, tail path and lift mechanism follow the breed.
void petFlight(Rig3& r,V back,int id){
 float f=r.flight,t=r.t;
 V cap=back-Z*(.16f-.39f*f);
 r.oval(cap,p(.99,.83,.41),ink,.31f,3);
 r.oval(cap+Z*.27f,p(.74,.68,.28),r.accent,.24f,3);
 for(float s:{-1.f,1.f}){
  V base=cap+p(.72*s,0,.06);
  r.rod(base,back+p(1.47*s,.2,-1.43),.23f,.24f,ink,.46f,3);
  if(id==29){
   // Rescue dog's twin ducted lift rotors.
   V hub=base+p(s*(.47+2.05*f),-.16,.17+f*.66);
   r.rod(base-X*(s*.38f),hub,.19f,.24f,gold,.23f,3,Y);
   float span=.49f+.83f*f;
   for(int i=0;i<10;i++){
    V a=hub+polar(i*pi/5-.04f)*span,b=hub+polar((i+1)*pi/5+.04f)*span;
    r.rod(a,b,.12f,.16f,ink,.22f,3,Z);
   }
   for(int i=0;i<3;i++){
    V blade=polar(2*pi*i/3+t*(1+32*f)*s);
    r.rod(hub-blade*.11f,hub+blade*span,.12f,.17f,rose,.24f,3,Z);
   }
   bead(r,hub,.24f,gold);
   r.rod(hub-Z*.12f,hub-Z*(.46f+f*(1.26f+.18f*sinf(17*t))),.18f,.18f,ice,1.32f,1);
  }else if(id==30||id==31){
   // Domino's articulated wing feathers and Taiga's fanned ice blades.
   float angle=sinf(t*(id==30?11.f:6.f))*(1-.45f*r.hoverBlend);
   for(int i=0;i<8;i++){
    float u=i/7.f;
    float length=1.32f+f*(id==30?4.2f:3.86f);
    V a=base+p(.21*s,.64-1.31*u,0);
    V b=a+p(length*s*(1-.5*u),-.36-u*1.29,.33+f*(1.03+1.43*angle-1.38*u));
    r.rod(a-X*(s*.61f),b,.39f,.35f,id==30?ink:snow,.26f,id==30?5:3,Y);
    r.rod(mix(a,b,.58f),b+(b-a)*.087f,.24f,.22f,i%3?r.accent:ice,.47f+.69f*f,1,Y);
   }
  }else{
   // A threaded brass spool pays out a winding ribbon of pink yarn.
   V hub=base+p(s*(.64+1.33*f),-.17,.29+.45*f);
   r.rod(base-X*(s*.32f),hub,.22f,.23f,ink,.3f,3,Y);
   r.oval(hub,p(.58,.58,.71),rose,.24f,3);
   for(float j:{-1.f,1.f})r.oval(hub+Z*(.53f*j),p(.69,.69,.13),gold,.28f,3);
   auto yarn=[&](float u){
    return hub+polar(u*10+t*9)*(.56f+.43f*f*u)+p(s*1.17*f*u,-1.95*f*u,.49-u*(1+2*f));
   };
   for(int j=0;j<16;j++)r.rod(yarn(j/16.f-.012f),yarn((j+1)/16.f+.012f),.09f,.09f,r.accent,1.29f,3);
  }
 }
}
void pet(Rig3& r,int id){
 const bool corgi=id==29,tux=id==30,husky=id==31,calico=id==32,cat=tux||calico;
 constexpr V russet=p(.84,.41,.10),cream=p(1,.917,.76),steel=p(.23,.27,.35),charcoal=p(.12,.096,.111);
 V main=corgi?russet:tux?ink:husky?steel:cream;
 V pale=corgi?cream:snow;
 V collar=corgi?rose:tux?jade:husky?ice:p(.78,.17,.46);
 float t=r.t,k=r.phase,run=r.walk,f=r.flight;
 float shoot=r.attack,alt=r.alt,charge=r.charge;
 float wag=sinf((corgi?9.f:husky?6.f:2.5f)*t);
 float stride=corgi?.57f:husky?1.13f:.8f;
 float lift=.13f*sinf(3*t)+.17f*run*sinf(2*k)+.38f*r.air;
 float height=corgi?2.46f:husky?4.19f:3.34f;
 float front=corgi?1.68f:husky?1.96f:1.48f;
 V body=p(.09*run*sinf(k),-.13,height+lift-.28*r.climb);
 V chest=body+p(0,front,.34+.23*charge+.17*shoot);
 V hips=body+p(0,-front,.14+(husky?.54*alt:0));
 float size=calico?1.59f:cat?1.29f:1.46f;
 r.oval(body,p(size,front+1.29,size),main,.65f);
 r.oval(body-Z*.46f,p(size*.94,front+1.05,size*.79),pale,.67f);
 r.oval(hips,p(size,1.26,size),main,.7f);
 r.oval(chest,p(size,1.26,size+.12),main,.68f);
 if(calico){
  r.oval(hips+p(-.3,-.15,.25),p(1.42,1.23,1.42),charcoal,.58f);
  r.oval(body+p(.26,.11,.44),p(1.52,1.48,1.26),russet,.69f);
 }
 for(float s:{-1.f,1.f})for(float z:{-1.f,1.f}){
  bool fore=z>0;
  float wave=s*z,cycle=k+pi*(wave+1)*.5f;
  float raised=run*pos(cosf(cycle));
  V top=(fore?chest:hips)+X*(s*.83f);
  V foot=p(1.04*s,z*front+stride*run*sinf(cycle)+.15,.38+raised*.61+r.air*(.71+.23*wave));
  foot.y+=f*(fore?.94f:-1.34f);
  if(fore&&tux)foot+=p(.5*s*alt,1.86*(s>0?shoot:alt),2.08*(s>0?shoot:alt));
  if(!fore&&husky)foot+=p(0,-1.63*alt,1.29*alt);
  if(fore&&corgi)foot+=p(0,.71*alt,1.46*alt);
  V knee=mix(top,foot,.54f)+p(.09*s,fore?-.27:.46,0);
  V ankle=mix(knee,foot,.57f)+p(0,fore?-.02:-.52,0);
  V limb=calico&&s*z>0?russet:main;
  r.rod(top+Z*.68f,knee-Z*.32f,fore?.54f:.72f,.7f,limb,.63f,1);
  r.rod(knee+Z*.3f,ankle-Z*.19f,.41f,.43f,fore?pale:limb,.66f,4);
  r.rod(ankle+Z*.23f,foot-Z*.08f,.36f,.36f,pale,.68f);
  r.oval(foot,p(.51,.67,.362),pale,.61f);r.foot(foot-Z*.34f);
  for(int n=-1;n<=1;n++){
   V toe=foot+p(n*.26,.43-.08*n*n,-.12);
   r.oval(toe,p(.22,.32,.23),pale,.6f);
   if(tux&&fore)r.rod(toe,toe+p(0,.28+.54*alt,.1),.07f,.08f,cream,.26f,1);
  }
 }
 // Neck and chest ruff under the collar.
 float neckHeight=corgi?1.78f:husky?2.13f:2.17f;
 float pitch=.052f*sinf(t*2.34f)+.16f*charge+.17f*shoot-.21f*alt;
 float yaw=(cat?.183f:.122f)*sinf(t*1.69f)*(1-run)*(1-shoot)+.31f*(calico?alt:0);
 Frame h{chest+p(0,.61+.31*shoot,neckHeight+.11*sin(t*3)-.29*run-.21*alt),pitch,yaw};
 r.rod(chest-Z*.61f,h.at,1.22f,1.21f,pale,.62f);
 for(int i=-3;i<=3;i++){
  V a=chest+p(.32*i,1.05,.85-.086*i*i);
  r.rod(a,a+p(.115*i,.12,-1.7+.095*i*i),.42f,.41f,pale,.59f,2);
 }
 V throat=chest+p(0,.49,neckHeight*.41);
 r.oval(throat,p(1.46,1.37,.32),collar,.36f,3,-.26f);
 V tag=throat+p(0,1.44,-.49);
 r.oval(tag,p(.34,.15,.37),gold,.17f,3);
 bead(r,tag+Y*.15f,.13f,r.accent,1.43f);
 // The tail's base remains anchored while the distal links whip.
 V prev=hips-Y*.67f+Z*.21f;
 int links=corgi?4:14;
 for(int i=0;i<links;i++){
  float u=(i+.5f)/links;
  V next;
  if(corgi)next=prev+p(.24*wag,-.25,.07+.25*u);
  else if(husky)next=prev+p(.11*wag,.54*sin(4.7*u-1.44),.55*cos(4.7*u-1.44));
  else{
   float curl=clamp((6-r.clearance)*.35f,0,1);
   next=prev+p(.19*sin(2.4*t-2.74*u)+.44*alt,-.342*cos(u*2.14+curl),.27+.18*sin(3.1*u+curl)-.26*f);
  }
  float rad=husky?.54f+.17f*sinf(pi*u):calico?.47f:tux?.312f:.53f;
  V color=u>.79f?pale:calico?(i/3%2?russet:charcoal):main;
  r.rod(prev-(next-prev)*.47f,next+(next-prev)*.47f,rad,rad,color,.65f);
  bead(r,next,rad*.99f,color,.65f);
  prev=next;
 }
 petFlight(r,body+Z*size,id);
 // A shared jaw pivot lets the smile, lower muzzle and tongue open
 // together. Cat whiskers remain attached to the cheeks through head turns.
 float mouth=(cat?.08f:.21f)+.43f*shoot+.083f*sinf(t*5);
 r.oval(h.at,p(cat?1.85:1.79,1.47,1.62),main,.68f,0,pitch,yaw);
 if(calico)r.oval(h(.64f,-.17f,.27f),p(1.22,1.34,1.38),charcoal,.64f,0,pitch,yaw);
 r.oval(h(0,1.25,.36f),p(cat?.31:.45,.26,.99),pale,.66f,1,pitch,yaw);
 for(float s:{-1.f,1.f}){
  V mask=calico?(s>0?charcoal:russet):main;
  if(husky)r.oval(h(.81*s,1.02f,.05f),p(.78,.353,.84),snow,.67f,0,pitch,yaw,s*.32f);
  if(calico)r.oval(h(.92*s,.86f,.38f),p(.78,.51,.89),mask,.62f,0,pitch,yaw,-.24f*s);
  V ear=h(s*1.06,-.25,.93f);
  V tip=h(s*(corgi?2.12:cat?1.82:1.59),-.36-f*.51+.14*sinf(t*4+s),corgi?3.14:cat?2.54:2.85);
  r.rod(ear-Z*.51f,tip,corgi?.99f:.79f,.51f,mask,.69f,1);
  r.rod(ear+Y*.39f,mix(ear,tip,.82f)+Y*.2f,corgi?.65f:.5f,.25,p(.93,.48,.46),.61f,1);
  for(int j=0;j<(calico?6:3);j++){
   V base=h(1.31*s,.39f,.06-j*.17);
   r.rod(base,h(s*(1.94+.19*calico-.081*j),.31f,-.46-.22*j),.36f,.56f,j==0?mask:pale,.69f,1);
  }
  V eye=h(.757*s,1.253f,.27f);
  float opening=.94f-.85f*std::pow(pos(cosf(t*1.94f)),92.f);
  V color=husky?ice:tux?jade:calico?gold:p(.55,.28,.08);
  r.oval(eye,p(.376,.191,.464*opening),ink,.15f,0,pitch,yaw);
  r.oval(h(.757*s,1.365f,.27f),p(.295,.124,.365*opening),color,.16f,0,pitch,yaw);
  r.oval(h(.75*s,1.455f,.284f),p(cat?.114:.22,.093,.286*opening),ink,.1f,0,pitch,yaw);
  r.oval(h(.75*s-.092,1.535f,.382f),p(.083,.064,.093*opening),snow,1.27f);
  if(!cat)r.oval(h(.84*s,1.19f,.84f),p(.294,.233,.12),husky?steel:cream,.61f,0,pitch,yaw,.19f*s);
  r.oval(h(.48*s,1.21f,-.49f),p(.71,.53,.62),pale,.59f,0,pitch,yaw);
  if(cat)for(int j=-1;j<=1;j++)r.rod(h(.52*s,1.73f,-.41+.11*j),h(2.38*s,1.61f,-.41+.37*j),.033f,.036f,tux?snow:steel,.54f,1);
 }
 float muzzle=cat?1.53f:husky?1.99f:1.85f;
 r.oval(h(0,muzzle-.12f,-.69f-mouth*.36f),p(.68,.63,.24+mouth*.46),ink,.59f,0,pitch,yaw);
 r.oval(h(0,muzzle-.14f,-.91f-mouth*.54f),p(.68,.56,.31),pale,.57f,0,pitch,yaw);
 r.oval(h(0,muzzle+.39f,-.82f-mouth*.59f),p(.29,.28,.13+mouth*.34),rose,.44f,0,pitch,yaw);
 for(float s:{-1.f,1.f})r.oval(h(.281*s,muzzle,-.41f),p(.51,.51,.42),pale,.65f,0,pitch,yaw);
 r.oval(h(0,muzzle+.44f,-.23f),p(cat?.237:.412,.244,cat?.18:.267),cat?p(.92,.4,.43):ink,.26f,3,pitch,yaw);
}
}
void visitorHero(Rig3& r,int id) {
 switch(id){
 case 21:quills(r);break;
 case 22:manta(r);break;
 case 23:prism(r);break;
 case 24:riftjaw(r);break;
 case 25:reaper(r);break;
 case 26:lantern(r);break;
 case 27:hollow(r);break;
 case 28:jinx(r);break;
 case 29:case 30:case 31:case 32:pet(r,id);break;
 }
}
