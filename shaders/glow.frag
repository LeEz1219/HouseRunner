#version 330 core
in vec2 uv;
out vec4 result;
uniform sampler2D scene;
uniform vec2 delta;
uniform int pass;
void main(){
 vec3 sum=vec3(0);float wt=0.;
 for(int i=-7;i<=7;i++){
  float a=float(i);float w=exp(-a*a*.074);
  vec3 c=texture(scene,uv+a*delta).rgb;
  if(pass==0){
   float m=max(max(c.r,c.g),c.b);
   c*=smoothstep(.63,.91,m);
  }
  wt+=w;sum+=c*w;
 }
 result=vec4(sum/wt,1.);
}
