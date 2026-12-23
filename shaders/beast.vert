#version 330 core
uniform float actorScale;
layout(location=0) in vec3 pos;
layout(location=1) in vec3 center;
layout(location=2) in vec3 ax;
layout(location=3) in vec3 ay;
layout(location=4) in vec3 az;
layout(location=5) in vec4 coat;
uniform vec3 eye,root;
uniform mat3 basis,body;
uniform vec4 projection;
out vec3 P,N,C;
out vec2 UV;
out vec4 irradiance;
flat out float kind;
out float rough;

void main(){
 // One shared UV topology. Each joint selects its surface profile with the
 // high bits of the material channel. Apply inverse transpose of both
 // the profile deformation and the world transform to the surface normal.
 int profile=int(floor(coat.w*.125));
 rough=coat.w-8.*float(profile);
 vec3 q=pos, norm=pos;
 float z=pos.z;
 if(profile==3){
  q=pos*(1.275-.275*pos*pos);
  norm=pos/(1.275-.825*pos*pos);
 }else if(profile!=0){
  float taper=profile==1?.54:profile==4?.126:profile==5?.34:.80;
  float bow=profile==2?.48:profile==5?.245:profile==6?.96:0.;
  float bulge=profile==4?.55:0.;
  float flatness=profile==4?.44:0.;
  float radius=(1.-taper*z)*(1.+bulge*z*z);
  float dr=-taper+bulge*z*(2.-3.*taper*z);
  q.xy=pos.xy*radius+vec2(0.,bow*(1.-z*z));
  q.z=z*(1.+flatness*(1.-z*z));
  norm.z=(z*radius-dot(pos.xy,dr*pos.xy-vec2(0.,2.*bow*z)))/(1.+flatness*(1.-3.*z*z));
 }
 P=center+mat3(ax,ay,az)*q;
 N=normalize(ax*(norm.x/dot(ax,ax))+ay*(norm.y/dot(ay,ay))+az*(norm.z/dot(az,az)));
 vec3 local=((P-root)*body/actorScale)*1000.;
 UV=vec2(local.x+.57*local.y,local.z-.51*local.y);
 // Darken recessed roots and carry a pale edge along the living keratin.
 float opening=profile==2||profile==6?smoothstep(-.56,.67,z):.42;
 float sculpt=clamp(.82+.24*dot(N,body[2])+.2*opening,.56,1.13);
 C=rough>1.?coat.rgb:coat.rgb*sculpt+opening*opening*vec3(.04,.065,.051);
 kind=16.;irradiance=vec4(.465,.386,.85,.92);
 vec3 t=(P-eye)*basis;
 gl_Position=vec4(t.xy*projection.xy,projection.z*t.z+projection.w,t.z);
}
