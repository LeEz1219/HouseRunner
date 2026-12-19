#version 330 core
uniform sampler2D scene,gbuf,glow;
uniform sampler2D zBuf;
uniform vec3 modes;
uniform vec4 projection;
uniform vec2 res;
uniform float clockTime,exposure,aperture,focusZ;
uniform int quality;
uniform bool greenNVG;
in vec2 uv;
out vec4 color;
float sq(float x){return x*x;}
vec3 inv(vec3 rgb){vec3 s=rgb*rgb;return s/max(1.-s,vec3(.032));}
float zAt(vec2 q){return projection.w/(texture(zBuf,q).r-projection.z);}
vec3 pos(vec2 q){return vec3((q*2.-1.)/projection.xy,1.)*zAt(q);}
float rand(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
// The interleaved sequence used for AO forms a visible lattice at NVG
// gain. Scramble each intensifier sample independently instead.
float scintillation(){
 uint n=uint(gl_FragCoord.x)+(uint(gl_FragCoord.y)<<13u);
 n^=uint(floor(clockTime*43.))*0x9e3779b9u;
 n=(n^(n>>16u))*0x7feb352du;
 n=(n^(n>>15u))*0x846ca68bu;
 return float(n^(n>>16u))*(1./4294967296.);
}
vec3 aces(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
// Aperture blur is measured in output pixels, with an in-focus band around the
// character. A separate sharp far image is available via the camera controls.
vec3 readColor(vec2 q,float depth,vec4 nm,float phase){
 vec3 c=texture(scene,q).rgb;
 float falloff=smoothstep(focusZ*1.55,focusZ*6.2,depth);
 float bokeh=falloff*aperture*res.y*.00345*(1.-modes.z*.75);
 if(quality>0&&bokeh>.43&&nm.a<.91){
  vec3 highlight=inv(c);float wt=1.;
  int n=quality==2?16:9;
  for(int j=0;j<16;j++){
   if(j>=n)break;
   float f=(float(j)+.68)/float(n),a=(float(j)*2.399963)+phase;
   vec2 d=vec2(cos(a),sin(a))*sqrt(f)*bokeh/res;
   vec3 val=inv(texture(scene,q+d).rgb);
   float w=1.+.55*max(val.r,max(val.g,val.b))/(1.+max(val.r,max(val.g,val.b)));
   highlight+=val*w;wt+=w;
  }
  return mix(inv(c),highlight/wt,smoothstep(.43,1.42,bokeh));
 }
 vec2 texel=1./res;
 vec3 l=texture(scene,q-vec2(texel.x,0)).rgb,r=texture(scene,q+vec2(texel.x,0)).rgb;
 vec3 t=texture(scene,q+vec2(0,texel.y)).rgb,b=texture(scene,q-vec2(0,texel.y)).rgb;
 float x=length(r-l),y=length(t-b);
 vec3 mean=(l+r+t+b)*.25;
 float hard=smoothstep(.093,.52,x+y);
 vec3 along=mix((l+r)*.5,(t+b)*.5,x/(x+y+.00001));
 vec3 enhanced=clamp(c+(c-mean)*.27,.0,.98);
 c=mix(enhanced,along,hard*.30);
 return inv(c);
}
void main(){
 vec2 screen=uv*2.-1.;
 vec2 q=uv;
 float nv=modes.z;
 if(nv>.001){
  float x=screen.x;
  vec2 fish=vec2(tan(x*1.041)/tan(1.041),screen.y*(.824+.17*x*x));
  q=mix(q,fish*.5+.5,nv);
 }
 float seed=rand(gl_FragCoord.xy);
 vec3 light;
 if(quality==0){
  light=inv(texture(scene,q).rgb);
 }else{
 vec3 center=pos(q);
 vec4 nm=texture(gbuf,q);
 vec3 normal=normalize(nm.xyz*2.-1.);

 float scale=max(.006,min(.108,center.z*.116));
 float spread=clamp(scale*projection.y*res.y*.49/center.z,6.,80.);
 light=readColor(q,center.z,nm,seed*.25);
 float vis=0.;vec3 bleed=vec3(0.);
 int taps=quality==2?15:(quality==1?9:4);
 for(int i=0;i<15;i++){
  if(i>=taps)break;
  float r=(float(i)+seed)/float(taps);
  float a=float(i)*2.399963+seed*6.283;
  vec2 point=q+vec2(cos(a),sin(a))*(1.65+spread*r*r)/res;
  vec3 ray=pos(point)-center;
  float d=length(ray);
  float occ=max(0.,dot(ray,normal)/max(.0000001,d)-.073)*max(0.,1.-d/scale);
  if(quality>0&&occ>.001){
   vec3 neighbor=inv(texture(scene,point).rgb);
   bleed+=min(neighbor,vec3(1.9))*occ;
  }
  vis+=occ;
 }
 float ambient=max(.51,1.-vis*1.64/float(taps));
 light=light*ambient+(light+.065)*bleed*.51/float(taps);
 // Low-roughness screen reflections. Dim the result when the hit lies outside the buffer.
 if(quality>0&&nm.w>.08&&nm.w<.9&&nv<.95){
  vec3 rd=reflect(normalize(center),normal);
  float dst=max(.0018,center.z*.064);
  for(int i=0;i<13;i++){
   vec3 pt=center+rd*dst;
   vec2 a=(pt.xy*projection.xy/pt.z)*.5+.5;
   if(pt.z<=.001||any(lessThan(a,vec2(0.)))||any(greaterThan(a,vec2(1.))))break;
   float diff=pt.z-zAt(a);
   if(diff>0.&&diff<dst*.46+.004){
    float blend=(1.-smoothstep(.34,.5,max(abs(a.x-.5),abs(a.y-.5))))*sq(1.-abs(dot(normalize(center),normal)));
    vec2 d=vec2(.0018,.0037);
    vec3 reflection=inv((texture(scene,a).rgb+texture(scene,a+d).rgb+texture(scene,a-d).rgb)/3.);
    light=mix(light,min(vec3(2.),reflection),blend*nm.w*.36*(1.-smoothstep(.18,.95,center.z)));break;
   }
   dst*=1.48;
  }
 }
 }
 vec3 sheen=texture(glow,q).rgb;
 light+=sheen*sheen*(.59+modes.y*.54);
 float vign=1.-.29*smoothstep(.20,1.92,dot(screen,screen));
 // Shoulder and toe with cool shadow tint and warm practical light highlights.
  light*=exp2(exposure);
 vec3 mapped=aces(light*(1.007+.053*modes.y));
 float value=dot(mapped,vec3(.2126,.7152,.0722));
 mapped=mix(vec3(value),mapped,1.06);
 mapped=max(vec3(0.),mapped*vec3(1.,1.005,1.018)+vec3(.001,.003,.005)*(1.-value));
 mapped+=vec3(.015,.001,-.012)*value*value;
 mapped*=vec3(1.026,1.,.986);
 mapped=mix(vec3(.011,.015,.020),mapped,.99);
 mapped=pow(max(mapped,vec3(0.)),vec3(.461))*vign;
 float noise=rand(gl_FragCoord.xy+vec2(floor(clockTime*29.),-floor(clockTime*19.)));
 mapped+=(noise-.5)*.008;
 if(nv>.001){
  vec2 d=vec2(max(0.,abs(screen.x)-.456)/.628,screen.y/1.087);
  float v=dot(d,d);
  float edge=1.-smoothstep(.962,1.011,v);
  float lobes=min(abs(abs(screen.x)-.21),abs(abs(screen.x)-.686));
  float seam=.94+.06*exp(-sq(lobes/.223));
  vec3 phosphorLight=light;
  float signal=dot(phosphorLight,vec3(.274,.605,.121));
  float gain=clamp(pow(max(0.,signal),.435)*1.015+.049,.01,1.);
  gain=gain*seam*(1.-.202*v)+(scintillation()-.5)*.087+.006*sin(gl_FragCoord.y*2.96);
  // The intensifier response is shared. Change the phosphor downstream
  // of gain and noise so switching filters cannot alter detection or FOV.
  vec3 tint=greenNVG?vec3(.335,1.,.502):vec3(.855,.969,1.);
  vec3 floorColor=greenNVG?vec3(.012,.051,.033):vec3(.021,.040,.055);
  vec3 tube=mix(floorColor,tint,clamp(gain,0.,1.));
  tube+=(1.-tint)*smoothstep(.79,1.12,gain);
  tube=mix(.35*floorColor,tube,edge)+.064*tint*exp(-sq((v-.943)/.008));
  mapped=tube;
 }
 color=vec4(mapped,1.);
}
