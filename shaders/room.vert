#version 330 core
layout(location=0) in vec3 pos;
layout(location=1) in vec3 norm;
layout(location=2) in vec3 rgb;
layout(location=3) in float type;
layout(location=4) in vec2 tex;
layout(location=5) in vec4 energy;
uniform vec3 eye;
uniform mat3 basis;
uniform vec4 projection;
out vec3 P,N,C;
out vec2 UV;
out vec4 irradiance;
flat out float kind;
out float rough;
// The depth pre-pass and the surface shaders must agree to the last bit.
invariant gl_Position;
void main(){
 P=pos;N=norm;C=rgb;UV=tex;kind=type;rough=.5;irradiance=energy;
 vec3 t=(P-eye)*basis;
 gl_Position=vec4(t.xy*projection.xy,projection.z*t.z+projection.w,t.z);
}
