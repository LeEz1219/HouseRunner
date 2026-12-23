#version 330 core
layout(location=0) in vec3 pos;
layout(location=1) in vec3 center;
layout(location=2) in vec3 ax;
layout(location=3) in vec3 ay;
layout(location=4) in vec3 az;
layout(location=5) in vec4 coat;
uniform vec3 eye;
uniform mat3 basis;
uniform vec4 projection;
out vec3 P,N,C;
out vec2 UV;
out vec4 irradiance;
flat out float kind;
out float rough;
void main(){
 P=center+mat3(ax,ay,az)*pos;
 N=vec3(0.);C=coat.rgb;UV=pos.xy;kind=17.;rough=coat.a;irradiance=vec4(.39,.33,.7,.73);
 vec3 t=(P-eye)*basis;
 gl_Position=vec4(t.xy*projection.xy,projection.z*t.z+projection.w,t.z);
}
