#version 330 core
in vec3 position,N,local;
in vec4 pigment;
out vec4 paint;
uniform int who;
uniform vec3 hue;
uniform float phase;
float hash(vec3 p){
    p=fract(p*vec3(.1031,.11369,.13787));
    p+=dot(p,p.yzx+19.19);
    return fract((p.x+p.y)*p.z);
}
float noise(vec3 q){
    vec3 i=floor(q),a=fract(q);
    a=a*a*(3.-2.*a);
    vec3 d=vec3(0.,1.,0.);
    return mix(mix(mix(hash(i),hash(i+d.yxx),a.x),
                   mix(hash(i+d.xyx),hash(i+d.yyx),a.x),a.y),
               mix(mix(hash(i+d.xxy),hash(i+d.yxy),a.x),
                   mix(hash(i+d.xyy),hash(i+vec3(1.)),a.x),a.y),a.z);
}
void main(){
    vec3 v=normalize(vec3(0.,-3.13,0.)-position);
    vec3 n=normalize(N);
    if(dot(n,v)<0.)n=-n;
    vec3 p=local+float(who)*.121;
    float stain=noise(p*7.)*.52+noise(p*22.)*.31+noise(p*61.)*.17;
    float pits=noise(p*164.);
    float scars=smoothstep(.52,.83,stain);
    vec3 base=pigment.rgb;
    float level=max(max(base.r,base.g),base.b);
    vec3 l=normalize(vec3(-.48+.29*sin(phase*9.),-.62,.98));
    vec3 h=normalize(v+l);
    float glint=pow(clamp(dot(h,n),0.,1.),38.);
    float wrap=clamp((dot(n,l)+.19)/1.19,0.,1.);
    float fresnel=pow(clamp(1.-dot(n,v),0.,1.),2.3);
    float back=max(0.,dot(n,normalize(vec3(1.,.6,.48))));
    vec3 lit=base*(.088+.98*wrap)*(.55+.55*pits+.23*stain);
    if(who>=10&&who<20){
        // Broken, mottled surfaces, with thin strands of copper rot.
        lit*=mix(vec3(1.),vec3(.47,.21,.15),scars);
        lit+=vec3(.18,.052,.019)*(1.-smoothstep(.003,.023,abs(stain-.54)))*level;
    }else if(who<10){
        lit*=mix(vec3(1.),hue,.29);
        lit*=1.-.38*scars;
        lit*=1.-.23*(1.-smoothstep(.002,.016,abs(stain-.61)));
        lit+=.077*hue*pow(1.-wrap,2.)*stain;
    }
    float edge=back*.62+fresnel*.76;
    lit+=hue*edge*(.24+.35*level)*(.59+.74*stain);
    lit+=glint*(.08+.33*pits)*(.39+.46*level);
    lit+=base*pigment.w*(.93+.15*sin(16.*phase));
    lit=lit/(1.+.31*lit);
    if(who<20)lit*=smoothstep(-2.38,-.78,position.z+.41*(stain-.49));
    paint=vec4(clamp(lit,0.,1.),1.);
}
