#version 330 core
uniform float actorScale;
// Low-cost apartment lighting. Keep the same irradiance, print atlas,
// character contact and damage lights. No normal target or reflection march.
in vec3 P,N,C;
in vec2 UV;
in vec4 irradiance;
flat in float kind;
uniform vec3 eye,root,modes;
uniform mat3 body;
uniform vec4 impact,flare,breaches[8];
uniform sampler2D grain,atlas,shadowMap,desks;
layout(location=0) out vec4 scene;
float saturate(float x){return clamp(x,0.,1.);}
float pulse(vec4 p,float r){
 vec3 q=(P-p.xyz)/r;
 float d=dot(q,q);
 return p.w*max(0.,1.-d)/(.1+d);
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
 vec3 v=normalize(eye-P),n=normalize(N);
 if(dot(v,n)<0.)n=-n;
 int k=int(kind+.5);
 vec3 a=abs(n);
 vec2 plane=a.z>max(a.x,a.y)?P.xy:a.x>a.y?P.yz:P.xz;
 vec4 L=irradiance;
 vec3 dye=C;
 float gloss=.04;
 vec3 mat=texture(grain,plane*(k==3?vec2(2.,4.):vec2(8.))).rgb;
 vec3 detail=texture(grain,plane*(k==3?vec2(8.,35.):vec2(45.))).rgb;
 if(n.z>.54){
  if(k==1||k==2){
   L.rgb=texture(shadowMap,(P.xy+vec2(1.45,1.55))/vec2(7.68,4.352)).rgb;
   L.a=L.b*.91;
  }else if(abs(P.z-.755)<.00014||abs(P.z-.480)<.00014){
   bool desk=P.z>.6;
   vec2 q=desk?(P.xy-vec2(2.,-1.4))/vec2(.82,1.32):(P.xy-vec2(-.41,-.26))/vec2(.84,.48);
   if(all(greaterThanEqual(q,vec2(0.)))&&all(lessThanEqual(q,vec2(1.))))
    L=texture(desks,vec2(q.x,q.y*.5+(desk?.5:0.)));
  }
 }
 if(k==3)dye*=1.+(.5-mat.g)*.28+(.5-detail.g)*.24;
 else if(k==14||k==15)dye=texture(atlas,UV).rgb;
 else if(k==6){dye=mix(C,vec3(.68,.84,.94),.4);gloss=.28;}
 else if(k==5||k==13)gloss=.32;
 else dye*=.98+(mat.b-.5)*.2+(detail.r-.5)*.2;
 if(k==4)gloss=.005;
 if(k==10)dye=vec3(.06);
 if(modes.z>0.){
  if(k>=7&&k<=9)dye*=.45;
  if(k==15)dye=vec3(.08);
 }
 vec3 ice=vec3(.45,.741,1.),gold=vec3(1.,.395,.098);
 float nv=saturate(dot(n,v)),z=saturate(n.z*.5+.5);
 float ao=L.z*L.z,day=L.r*L.r*6.,night=L.g*L.g*2.;
 if(breaches[0].w>0.){
  vec3 dp=(P-breaches[0].xyz)/breaches[0].w;
  float open=1.-smoothstep(.3,1.,dot(dp,dp));
  day=max(day,.8*open);night=max(night,.083*open);
 }
 vec3 key=normalize(vec3(P.x>3.5?4.83:1.3,.62,2.045)-P);
 vec3 lamp=normalize(vec3(P.x>3.5?4.07:P.x>.98?1.8:-.72,1.71,1.52)-P);
 vec3 amb=mix(vec3(.44,.25,.15),vec3(.28,.43,.67),z)*(.075+.74*L.a)*(.3+.7*ao);
 vec3 light=modes.x*(amb+vec3(1.,.868,.682)*day*(.58+.14*saturate(dot(n,key)))+.07*ice*ao);
 light+=modes.y*(gold*(.019*L.z+night*(.52+.88*smoothstep(.32,1.23,night)))+ice*(.02+.05*L.a)*(.16+.84*ao));
 light+=modes.z*vec3(.13+.62*ao+.5*nv);
 vec3 refl=reflect(-v,n);
 float spec=pow(saturate(dot(refl,key)),22.)*min(1.,day);
 float warm=pow(saturate(dot(refl,lamp)),32.)*min(1.,night*1.6);
 vec3 lit=dye*dye*light+gloss*(modes.x*(spec+.32*z)+modes.y*gold*(warm+.05));
 if(k==7||k==8)lit+=modes.x*vec3(5.,5.,4.5);
 if(k==9)lit+=gold*(7.5*modes.y+2.26*modes.x);
 if(k==10)lit+=.11*gold*modes.y;
 if(k==15)lit+=dye*dye*(modes.x*.54+modes.y*.064);
 if(impact.w>0.||flare.w>0.)lit+=ice*(pulse(impact,.18)*.5+pulse(flare,.03)*.27);
 vec3 b=(P-root)*body/actorScale;
 if(dot(b,b)<.0016){
  vec3 s=b/vec3(.0035,.005,.0027);
  float shadow=.82*exp(-dot(s,s))+.42*exp(-dot(b.xy,b.xy)/.000025)*smoothstep(-.025,0.,b.z);
  lit*=1.-min(.92,shadow)*saturate(dot(n,body[2]));
 }
 float fog=min(.25,.024*length(eye-P));
 lit=mix(lit,vec3(.316,.491,.621)*modes.x+vec3(.066,.043,.038)*modes.y+vec3(.49)*modes.z,fog);
 scene=vec4(sqrt(lit/(1.+lit)),k==6?.246+.536*pow(1.-nv,5.):1.);
}
