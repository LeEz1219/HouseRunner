#version 330 core
uniform float actorScale;
in vec3 P,N,C;
in vec2 UV;
in vec4 irradiance;
flat in float kind;
in float rough;
uniform vec3 eye,modes,feet[6],root;
uniform mat3 basis,body;
uniform sampler2D grain,atlas,shadowMap,desks;
uniform float contact,visibility;
uniform vec4 impact,flare,breaches[8];
layout(location=0) out vec4 scene;
layout(location=1) out vec4 gbuf;
const vec3 gold=vec3(1.,.395,.098),ice=vec3(.45,.741,1.);
const float TAU=6.283185307;
float sq(float a){return a*a;}
float sat(float x){return clamp(x,0.,1.);}
float max3(vec3 p){return max(max(p.r,p.g),p.b);}
float hash(vec2 p){vec3 a=fract(vec3(p.xyx)*.1031);a+=dot(a,a.yzx+33.33);return fract((a.x+a.y)*a.z);}
vec3 encode(vec3 c){c=max(vec3(0.),c);return sqrt(c/(1.+c));}
float lineDist(vec2 p,vec2 a,vec2 b){
 vec2 d=b-a;
 return length((p-a)-d*sat(dot(p-a,d)/max(1e-10,dot(d,d))));
}
float pow5(float x){return sq(sq(x))*x;}
vec3 safeUnit(vec3 v){return v*inversesqrt(max(1e-18,dot(v,v)));}

// Thin films and wet materials use a GGX distribution with height-correlated
// Smith visibility. Roughness includes the solid angle of the light source.
vec3 spec(vec3 n,vec3 v,vec3 l,vec3 f0,float r,float size){
 vec3 h=safeUnit(v+l);
 float nh=sat(dot(n,h)),nv=max(.005,dot(n,v)),nl=sat(dot(n,l)),vh=sat(dot(v,h));
 float a=clamp(sq(r)+size,.04,1.),a2=sq(a);
 float d=a2/(3.14159265*sq(1.+(a2-1.)*nh*nh));
 float mask=.5/max(.0001,nl*(nv*(1.-a)+a)+nv*(nl*(1.-a)+a));
 vec3 f=f0+(1.-f0)*pow5(1.-vh);
 return f*min(120.,d*mask*nl);
}
// A soft studio of reflected practicals in reflection space. Different
// angular extents keep long soffit lights legible in brushed surfaces.
float strip(vec3 q,vec3 u,vec3 v,float width,float height,float blur){
 vec2 rect=abs(vec2(dot(q,u),dot(q,v)))-vec2(width,height);
 float d=max(rect.x,rect.y);
 return (1.-smoothstep(-blur,blur,d))*min(1.,width/blur)*min(1.,height/blur);
}
vec3 reflections(vec3 q,float r,float ao,float key,vec3 p){
 float zn=sat(.53+.62*q.z),blur=.014+.55*r*r;
 vec3 sky=mix(vec3(.222,.135,.085),vec3(.51,.668,.875),zn);
 float ceiling=strip(q,vec3(.991,0.,-.133),vec3(0.,1.,0.),.084,.64,blur)*smoothstep(.28,.86,q.z);
 float lightBank=strip(q,vec3(.49,.871,0.),vec3(.114,-.063,.991),.248,.594,blur);
 lightBank*=smoothstep(.2,.67,-.87*q.x+.49*q.y);
 float mullion=(1.-smoothstep(.028,.04+blur,abs(dot(q,vec3(.49,.871,0.))))) * (.83-r*.74);
 float shelves=lightBank*(1.-mullion)*(.75+.25*(1.-r)*cos(q.z*20.));
 float side=strip(q,vec3(-.52,.854,0.),vec3(0.,0.,1.),.043,.41,blur)*smoothstep(.44,.74,q.x);
 float wash=exp(-sq((q.z-.062)/(.059+blur)));
 float wall=.68+.32*sin(q.x*8.23+q.y*7.54+p.z*3.);
 vec3 bright=sky*(.46+.68*wall)+vec3(1.,.815,.603)*ceiling*5.3;
 bright+=ice*shelves*5.8+vec3(1.,.68,.38)*(wash*.32*wall+side*4.6);
 vec3 theater=ice*(.012+.035*zn)+gold*(.045*wall+.075*zn+.145*wash+side*2.8+1.49*shelves);
 // NVG uses only ambient IR, with no reflected overhead fixture.
 return (modes.x*bright*(.36+.64*key)+modes.y*theater+modes.z*vec3(.28))*(.28+.72*ao)*(1.-.64*r);
}
// Continuous surface-gradient bump mapping, independent of authored UV scale.
vec3 perturb(vec3 n,vec3 dx,vec3 dy,float h,float limit){
 vec3 x=cross(dy,n),y=cross(n,dx);
 float determinant=dot(dx,x);
 vec3 d=dFdx(h)*x+dFdy(h)*y;
 float slope=length(d);
 float magnitude=abs(determinant);
 float weight=1.-smoothstep(limit*1.6,limit*4.,slope/max(1e-15,magnitude));
 return safeUnit(n-d*(weight*sign(determinant)/max(max(1e-15,magnitude),slope/limit)));
}
vec3 pulse(vec4 source,float radius,vec3 n,vec3 v,vec3 base,vec3 f0,float r){
 vec3 d=source.xyz-P;
 float d2=dot(d,d)/sq(radius);
 if(d2>=1.||source.w<=.00001)return vec3(0.);
 vec3 l=safeUnit(d);
 float attenuation=sq(1.-d2)/(.067+d2);
 vec3 response=(sat(dot(l,n))+.17)*base+.043+.79*spec(n,v,l,f0,r,.078);
 return vec3(.042,.9,1.)*response*source.w*attenuation;
}
#ifdef HR_FRAGMENT_DEPTH
uniform vec4 projection;
#endif
void main(){
#ifdef HR_FRAGMENT_DEPTH
 // Core 3.3 fallback. Compute reversed depth before the conventional
 // viewport mapping can round adjacent layers to the same value.
 gl_FragDepth=projection.z+projection.w*gl_FragCoord.w;
#endif
#ifdef HR_GLASS
 const int k=6; // The compiler drops every other material.
#else
 int k=int(kind+.5);
#endif
 vec3 V=safeUnit(eye-P);
 float dist=length(eye-P);
 vec3 dx=dFdx(P),dy=dFdy(P);
 vec3 face=safeUnit(cross(dx,dy));
 vec3 n=safeUnit(N);
 if(dot(n,n)<.75)n=face;
 if(dot(n,face)<0.)n=-n;
 vec3 a=abs(n);
 vec2 plane=(a.z>max(a.x,a.y))?P.xy:(a.y>a.x?P.xz:P.yz);
 vec2 du=dFdx(plane),dv=dFdy(plane);
 float footprint=max(length(du),length(dv));
 float closeup=1.-smoothstep(.00015,.00127,footprint);
 vec3 pattern=texture(grain,plane*1.86).rgb;
 vec3 grit=texture(grain,plane*12.419).rgb;
 vec3 dust=texture(grain,plane*48.08).rgb;
 vec3 dye=C;
 float r=.425,metal=0.,wet=.058,relief=0.,slope=.17;
 float height=0.,grainSpec=0.,water=0.;
 vec3 emission=vec3(0.);
 vec4 light=irradiance;
 if(n.z>.85){
  bool desk=abs(P.z-.755)<.00014;
  if(desk || abs(P.z-.480)<.00014){
   vec2 q=desk?(P.xy-vec2(2.,-1.4))/vec2(.82,1.32):(P.xy-vec2(-.41,-.26))/vec2(.84,.48);
   if(all(greaterThanEqual(q,vec2(0.)))&&all(lessThanEqual(q,vec2(1.))))
    light=texture(desks,vec2(q.x,q.y*.5+(desk?.5:0.)));
  }
 }
 if(k==1||k==2){
  if(n.z>.54){
   vec3 baked=texture(shadowMap,(P.xy+vec2(1.45,1.55))/vec2(7.68,4.352)).rgb;
   light=vec4(baked,baked.b*.906);
  }
  // Scuffed vinyl and slightly porous red tiles. Lighter exposed aggregate,
  // dark hairline joints and grit interrupt the wax reflection.
  float wax=pattern.b*.46+grit.r*.44+dust.r*.10;
  float fleck=smoothstep(.714,.92,.56*dust.b+.44*grit.b);
  float mineral=smoothstep(.65,.951,.56*grit.r+.44*pattern.r);
  if(k==1){
   vec2 cells=floor(P.xy/.3048);
   vec2 tx=plane*vec2(1.084,1.386)+.544*hash(cells);
   vec3 mott=textureGrad(grain,tx,du*1.2,dv*1.2).rgb;
   float vein=smoothstep(.65,.93,mott.r+.29*grit.b-.118);
   dye*=.943+.161*(.5-mott.r)+.174*(grit.b-.5)+.097*(dust.b-.5);
   dye*=1.-vec3(.243,.33,.419)*vein-vec3(.12,.176,.227)*mineral;
   dye*=1.-vec3(.33,.41,.55)*fleck;
   vec2 seam=abs(fract(P.xy/.3048+.5)-.5)*.3048;
   float joint=min(seam.x,seam.y);
   float border=1.-smoothstep(.0001,.00055+footprint*.46,joint);
   dye*=1.-.32*border;
   r=.29+.224*wax+.21*fleck+.08*vein;wet=.49;
   height=-border*94.-fleck*19.+vein*54.+(wax-.5)*33.;
  }else{
   dye*=.88+.152*pattern.b+.23*(grit.r-.5)+.124*(dust.b-.5);
   dye*=1.-vec3(.126,.17,.24)*mineral-.38*fleck;
   r=.399+.192*pattern.g+.13*mineral;wet=.252;
   height=(wax-.5)*63.-fleck*42.+mineral*115.;
  }
  relief=.023;
 }else if(k==3){
  bool cork=abs(C.r-.733)<.004;
  // Warp the cross-grain sample coherently before filtering the finer fibres.
  vec2 u=(a.z<.65)?plane:plane.yx;
  vec2 sx=(a.z<.65)?du:du.yx,sy=(a.z<.65)?dv:dv.yx;
  vec2 st=vec2(u.x+sin(u.y*26.+u.x*34.)*.0017+(pattern.r-.5)*.0022,u.y);
  vec2 freq=vec2(3.55,1.8);
  float wood=textureGrad(grain,st*freq,sx*freq,sy*freq).g;
  freq=vec2(18.2,5.9);
  float band=textureGrad(grain,st*freq,sx*freq,sy*freq).g;
  freq=vec2(56.4,11.);
  float pore=textureGrad(grain,st*freq,sx*freq,sy*freq).g;
  float dark=smoothstep(.6,.92,.38*wood+.44*band+.18*pore);
  float figure=(wood-.5)*.307+(band-.5)*.22+(pore-.5)*.205;
  float resin=smoothstep(.71,.99,.75*pore+.25*band)*closeup;
  dye*=.945-vec3(.78,1.,1.17)*figure-vec3(.123,.173,.219)*(dark+resin);
  r=.389-.086*wood+.116*grit.g+.17*resin;
  wet=.284;grainSpec=figure*.65;relief=.012;
  height=figure*77.-resin*14.+(dust.b-.5)*2.8;
  if(cork){
   float pit=smoothstep(.62,.94,.7*grit.b+.3*dust.r);
   dye=C*(.898+.23*(pattern.r-.5)+.49*(grit.r-.5)+.34*(dust.b-.5)-.32*pit);
   r=.85;wet=.012;relief=.16;
   height=(grit.b-.5)*128.-pit*289.+(dust.g-.5)*126.;
  }
 }else if(k==4){
  // A crossing of two elliptical threads with staggered over/under order.
  float fade=1.-smoothstep(.00014,.00075,footprint);
  vec2 t=plane*vec2(944.,1018.)+.121*grit.rb;
  vec2 ridges=.5+.5*cos(t*TAU);
  vec2 overpass=cos(t*3.14159265);
  float crossweave=.5+.5*overpass.x*overpass.y;
  float yarn=max(ridges.x*(.51+.49*crossweave),ridges.y*(1.-.49*crossweave));
  float fabric=(yarn-.586)*fade;
  dye*=.917+.283*(grit.b-.5)+.473*fabric+.275*(dust.b-.5);
  r=.87;relief=.18;slope=.48;
  height=143.*fabric+58.*(dust.g-.5)+92.*(grit.b-.5);
 }else if(k==5){
  vec2 m=vec2(1.65,71.);
  float brush=textureGrad(grain,plane*m,du*m,dv*m).b;
  r=.202+.18*(pattern.g-.4)+.089*brush;
  metal=.91;wet=.493;relief=.013;
  dye=mix(dye,vec3(.891,.904,.918),.22)+.14*(brush-.5);
  height=(brush-.5)*9.6;grainSpec=.28*(brush-.5);
 }else if(k==6){
  r=.132;relief=.004;wet=.67;
  dye=mix(dye,vec3(.64,.861,.945),.40);
  if(P.z>.491&&P.z<.661&&P.x<.239&&P.x>-.17&&P.y>-.109&&P.y<-.01){
   // Condensation on the two iced drink cups. Retain larger beads at distance.
   vec2 center=vec2(P.x>.13?.19:-.12,-.06);
   vec2 rpos=P.xy-center;
   vec2 grid=vec2(atan(rpos.y,rpos.x)*.041,P.z)*177.;
   vec2 cell=floor(grid);
   float seed=hash(cell);
   vec2 d=fract(grid)-.5+vec2(hash(cell+23.),hash(cell+7.))*.56-.28;
   d.x*=1.28;
   float rad=.022+.166*seed*seed;
   float td=length(d)/rad;
   float bead=1.-smoothstep(.68,1.08,td);
   water=bead*closeup;
   height=water*(1.-td*.55)*369.;slope=.65;
   r+=.054*grit.b;
  }
 }else if(k==7){
  emission=vec3(1.,.953,.824)*5.9*modes.x;
 }else if(k==8){
  emission=vec3(.691,.901,1.)*6.8*modes.x;
 }else if(k==9){
  emission=vec3(1.,.364,.053)*(7.5*modes.y+2.26*modes.x);
 }else if(k==10){
  vec2 panel=(P.xz-vec2(.035,1.024))/vec2(.928,.53);
  float shimmer=pow(max(0.,1.-length(panel*vec2(1.,1.42))),1.6);
  emission=modes.y*vec3(1.,.331,.103)*(.052+.65*shimmer);
  wet=.78;r=.132;dye=vec3(.055,.063,.07);
 }else if(k==11){
  r=.492;relief=.071;
  dye*=.78+.415*pattern.b+.14*(grit.b-.5);
  height=(grit.r-.5)*25.;
 }else if(k==12){
  r=.839;relief=.043;
  dye*=.91+.133*grit.b+.085*(dust.r-.5)+.117*(pattern.r-.5);
  height=(grit.r-.5)*71.+(dust.b-.5)*13.;
  if(max3(C)<.45){height*=2.;relief=.087;}
 }else if(k==13){
  r=.161;wet=.51;
 }else if(k==14||k==15){
  dye=texture(atlas,UV).rgb;r=.637;relief=.016;
  if(k==15){emission=dye*dye*(modes.x*.54+modes.y*.064);r=.228;}
 }else if(k==16){
  vec3 scale=texture(grain,UV*.35).rgb;
  float cell=smoothstep(.39,.77,scale.r*.69+scale.b*.31);
  dye*=.942+.106*cell+.06*(scale.b-.5);
  height=(cell-.5)*8.4;
  relief=.046;r=rough;wet=.19;
  if(rough>1.){r=.32;emission=dye*dye*(rough-.85)*mix(1.,.16,modes.z);}
 }else{
  r=.36+.087*grit.b;wet=.14;relief=.019;
  if(max3(C)<.22){r=.54;wet=.075;}
  if(C.r>.88){r=.26+.074*pattern.g;wet=.32;}
  if(distance(C,vec3(.259,.125,.102))<.016){
   float steep=smoothstep(.496,.575,P.z);
   dye=mix(vec3(.451,.161,.047),vec3(.229,.091,.053),steep)*(.82+.32*pattern.b);
   r=.123;wet=.491;
  }
 }
 // A powered-down monitor reflects its black screen, not the display
 // artwork. Unlit diffusers return much less IR than their lit pigment.
 if(modes.z>0.){
  if(k>=7&&k<=9)dye*=.45;
  if(k==15)dye=vec3(.08);
 }
 // Height is in micrometres. The high-frequency component fades out naturally
 // with the mipped texture; no screen-space noise is added to specular lobes.
 n=perturb(n,dx,dy,height*1e-6,slope);
 n=safeUnit(n+relief*vec3(dust.r-grit.g,dust.g-grit.r,grit.b-dust.b));

 float nv=sat(dot(n,V)),fres=pow5(1.-nv);
 vec3 R=reflect(-V,n);
 // Relight a bounded neighborhood of each destroyed object. Only the
 // occluded fraction changes; clear surfaces keep their previous exposure.
 float opened=0.;
 if(k!=16&&breaches[0].w>0.){
  for(int i=0;i<8;i++){
   vec4 cut=breaches[i];
   if(cut.w>0.){
    vec3 d=(P-cut.xyz)/max(.0001,cut.w);
    d.z*=.79;
    opened=max(opened,1.-smoothstep(.19,1.,dot(d,d)));
   }
  }
 }
 float ao=mix(light.z,max(.88,light.z),opened*.871);
 float gi=mix(light.w,max(.72,light.w),opened*.811);
 float day=max(6.*sq(light.r),.786*opened);
 float night=max(2.*sq(light.g),.091*opened);
 float occ=.143+.857*ao*ao;
 vec3 ceiling=mix(vec3(1.3,.62,2.045),vec3(2.91,-.55,2.045),smoothstep(1.78,2.49,P.x));
 if(P.x>3.605)ceiling=vec3(4.8,P.y>.36?.99:-.52,2.04);
 vec3 L=safeUnit(ceiling-P);
 vec3 lamp=P.x>3.61?vec3(4.09,1.32,1.25):P.x>.98?vec3(1.8,1.71,1.412):vec3(-.7,1.743,1.743);
 vec3 T=safeUnit(lamp-P);
 vec3 side=safeUnit(vec3(-.92,.46,.563));
 float facing=sat(n.z*.5+.5),edge=sat(dot(n,side));
 vec3 albedo=pow(clamp(dye,0.,1.),vec3(2.18));
 vec3 wallBounce=mix(vec3(.479,.247,.151),vec3(.281,.432,.67),facing);
 vec3 daylight=wallBounce*(.067+.741*gi)*(.22+.78*occ);
 daylight+=vec3(1.,.868,.682)*day*(.581+.144*sat(dot(n,L)));
 daylight+=ice*edge*edge*(.21+.43*gi)*occ;
 vec3 dark=ice*(.019+.048*gi)*(.164+.836*occ)+gold*(.019*ao+night*(.524+.88*smoothstep(.32,1.23,night)));
 vec3 ir=vec3((.147+.42*ao+.38*nv+.67/(1.+sq(2.15*dist)))*(.519+.481*ao));
 if(k==16){
  daylight=ice*(.29+.62*edge)+vec3(1.,.837,.625)*(.166+1.42*sat(dot(n,L))+.3*sat(n.z));
  dark=ice*(.15+.23*edge)+gold*(.14+sat(dot(n,T))*.811);
  ir=vec3(.84+.41*nv);
 }
 vec3 diffuse=daylight*modes.x+dark*modes.y+ir*modes.z;
 vec3 F=mix(vec3(.037),albedo,metal);
 vec3 skyF=F+(max(vec3(1.-r),F)-F)*fres;
 vec3 lightColor=vec3(1.,.881,.714);
 vec3 direct=lightColor*spec(n,V,L,F,r,.071)*(.077+min(day,1.54))*modes.x;
 direct+=gold*spec(n,V,T,F,r,.04)*(.05+min(night*1.68,1.61))*modes.y;
 direct+=ice*spec(n,V,side,F,r,.117)*(.38*occ*modes.x+.059*modes.y);
 vec3 env=reflections(R,r,occ,sat(day),P);
 vec3 lit=albedo*diffuse*(1.-metal*.884)*(1.-.24*fres)+direct+env*skyF*(1.+grainSpec);
 if(k==4)lit+=vec3(.225,.23,.245)*fres*diffuse;
 if(k==11)lit+=vec3(.186,.259,.043)*diffuse*sat(-dot(L,n));
 if(k==16){
  float rim=pow(sat(dot(R,safeUnit(vec3(.66,.52,.66)))),14.);
  float band=exp(-sq((R.z-.74)*13.))*smoothstep(.24,.65,R.y+.6);
  lit+=vec3(1.,.551,.211)*(.003+rim*.198+band*.112+fres*.097)*(.96-.216*modes.y);
  lit+=ice*fres*(.104+.297*edge);
 }
 if(k==6)lit+=env*(.161+.24*water);
 if(impact.w>0.)lit+=pulse(impact,.18,n,V,albedo,F,r)*.77;
 if(flare.w>0.)lit+=pulse(flare,.03,n,V,albedo,F,r)*(k==16?.078:.446);
 // Projected primary-light shadow, tail penumbra, and six articulated toe contacts.
 if(k!=16&&distance(P,root)/actorScale<(contact>.001?.024:.046)){
  vec3 b=(P-root)*body/actorScale;
  vec3 l=(modes.x*L+modes.y*T+modes.z*V)*body;
  vec2 offset=-l.xy/max(.495,abs(l.z));
  vec2 hip=offset*.0032+vec2(0.,-.00041);
  vec2 jaw=offset*.0085+vec2(0.,.00142);
  float waist=exp(-sq(b.x/.00325)-sq((b.y+.00065)/.0041));
  float bodyPenumbra=exp(-sq(lineDist(b.xy,hip,jaw)/.00315));
  float headPenumbra=exp(-sq(length(b.xy-jaw)/.00277));
  float tail=exp(-sq(lineDist(b.xy,offset*.0017+vec2(0.,-.0017),offset*.0012+vec2(0.,-.0093))/.00151));
  float oc=.376*waist+.504*bodyPenumbra+.075*headPenumbra+.308*tail;
  for(int i=0;i<6;i++){
   vec3 h=(feet[i]-root)*body/actorScale;
   float grounded=exp(-sq(h.z/.00139));
   oc+=.335*grounded*exp(-sq(lineDist(b.xy,h.xy-vec2(0.,.00143),h.xy+vec2(0.,.00049))/.00074));
   oc+=.445*grounded*exp(-sq(length(b.xy-h.xy)/.000591));
  }
  float shadow=min(.955,oc)*exp(-sq(b.z/.00274));
  if(contact<.001&&b.z<0.){
   // Preserve a projected landing cue while the orbit stays at take-off height.
   // Broaden the penumbra and slide it away from the key as the player rises.
   float gap=-b.z;
   vec2 spot=offset*(.0044+gap*.58);
   float wide=.00368+gap*.133;
   float bodyShadow=exp(-sq(length(b.xy-spot)/wide));
   float footShadow=exp(-sq(length(b.xy+vec2(0.,.00116))/(wide*1.12)));
   float projected=(.59*bodyShadow+.269*footShadow)*(1.-smoothstep(.003,.029,gap));
   shadow=mix(shadow,projected,smoothstep(0.,.004,gap));
  }
  lit*=1.-shadow*smoothstep(.02,.49,dot(face,body[2]));
 }
 if(k==17&&rough>1.)emission=albedo*rough*2.;
 lit+=emission;
 float fog=1.-exp(-.026*dist);
 lit=mix(lit,vec3(.316,.491,.621)*modes.x+vec3(.066,.043,.038)*modes.y+vec3(.49)*modes.z,fog);
 float alpha=k==6?.246+.536*fres+.172*water:1.;
 scene=vec4(encode(lit),alpha);
 gbuf=vec4((n*basis)*.5+.5,k==16?.93:wet);
}
