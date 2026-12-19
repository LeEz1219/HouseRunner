#version 330 core
layout(location=0) in vec2 pos;
layout(location=1) in vec2 tex;
layout(location=2) in vec4 color;
uniform vec2 size;
out vec2 uv;
out vec4 ink;
void main(){
 uv=tex;ink=color;
 gl_Position=vec4(pos/size*vec2(2.,-2.)+vec2(-1.,1.),0.,1.);
}
