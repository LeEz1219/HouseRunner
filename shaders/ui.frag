#version 330 core
in vec2 uv;
in vec4 ink;
uniform sampler2D font,plan,portrait,apartment;
uniform float time;
out vec4 color;
vec3 titleRoom(vec2 p){
 vec2 q=vec2(p.x,1.-p.y);
 q=(q-.5)*.945+.5+vec2(sin(time*.22)*.009,cos(time*.29)*.005);
 vec3 c=texture(apartment,q).rgb;
 vec2 d=p-vec2(.72,.405);
 float halo=exp(-dot(d*vec2(3.85,3.),d*vec2(3.85,3.)));
 float value=dot(c,vec3(.25,.57,.18));
 c=mix(c,vec3(.64,.93,1.)*value,.43);
 c=c*vec3(.69,.79,.93)+vec3(.015,.034,.067);
 c+=halo*vec3(.068,.14,.166);
 float left=smoothstep(.06,.72,p.x+.14*p.y-.08);
 float bottom=1.-smoothstep(.63,.95,p.y);
 vec3 dark=mix(vec3(.026,.052,.078),vec3(.07,.118,.16),halo);
 return mix(dark,c,(.05+.90*left)*(.11+.89*bottom)*(.56+.44*smoothstep(0.,.17,p.y)));
}
void main(){
 if(uv.x>11.5){
   vec2 p=uv-vec2(12.,0.);
   float d=length(p-.5);
   vec4 shot=texture(portrait,p);
   color=vec4(shot.rgb,1.-smoothstep(.5-fwidth(d),.5,d));
 }
 else if(uv.x>5.5){
   bool glow=uv.x>8.5;
   float radius=length(uv-vec2(glow?10.:7.,0.));
   float aa=max(.0001,fwidth(radius)*.8);
   float coverage=glow?pow(max(0.,1.-radius*radius),2.):1.-smoothstep(1.-aa,1.,radius);
   color=vec4(ink.rgb,ink.a*coverage);
 }
 else if(uv.x>3.5)color=vec4(titleRoom(uv-vec2(4.,0.)),1.);
 else if(uv.x>1.5)color=ink*texture(portrait,vec2(uv.x-2.,uv.y));
 else if(uv.x<0.)color=ink*texture(plan,vec2(-uv.x,uv.y));
 else{
   float a=texture(font,uv).a;
   if(length(fwidth(uv)*vec2(textureSize(font,0)))<1.25)
       a=smoothstep(.16,.84,a);
   color=vec4(ink.rgb,ink.a*a);
 }
}
