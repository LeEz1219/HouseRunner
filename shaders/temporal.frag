#version 330 core
uniform sampler2D zBuf;
uniform sampler2D currentFrame,history;
uniform vec4 projection,prevProj;
uniform vec2 delta,jitter;
uniform mat3 rays,previous;
uniform vec3 motion;
uniform float keep;
in vec2 uv;
out vec4 result;
float depth(vec2 q){return projection.w/(texture(zBuf,q).r-projection.z);}
void main(){
 vec2 q=uv-jitter;
 float d=depth(uv);
 vec3 view=vec3((q*2.-1.)/projection.xy,1.)*d;
 vec3 last=(rays*view+motion)*previous;
 vec2 at=.5+.5*last.xy*prevProj.xy/max(last.z,.0001);
 vec4 old=texture(history,at);
 vec3 c=texture(currentFrame,uv).rgb;
 vec3 l=texture(currentFrame,uv-vec2(delta.x,0)).rgb;
 vec3 r=texture(currentFrame,uv+vec2(delta.x,0)).rgb;
 vec3 t=texture(currentFrame,uv-vec2(0,delta.y)).rgb;
 vec3 b=texture(currentFrame,uv+vec2(0,delta.y)).rgb;
 vec3 lo=min(c,min(min(l,r),min(t,b))),hi=max(c,max(max(l,r),max(t,b)));
 vec3 mean=(c*2.+l+r+t+b)/6.;
 vec3 e=(hi-lo)*.09+.009;
 vec3 clipped=clamp(old.rgb,lo-e,hi+e);
 float deviation=abs(log2(max(.0001,last.z))*.0625+.7-old.a);
 float valid=(min(at.x,at.y)>.0&&max(at.x,at.y)<1.&&last.z>0.)?1.:0.;
 float reject=smoothstep(.003,.017,deviation);
 float speed=length((at-q)/delta);
 float trust=keep*valid*(1.-.84*reject)*(1.-.53*smoothstep(2.,16.,speed));
 trust*=1.-.52*smoothstep(.06,.53,length(old.rgb-c));
 vec3 finalColor=mix(c,clipped,trust);
 finalColor=clamp(finalColor+(c-mean)*.06,0.,1.);
 result=vec4(finalColor,clamp(log2(d)*.0625+.7,0.,1.));
}
