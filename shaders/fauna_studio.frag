#version 330 core
in vec2 uv;
uniform sampler2D paint,depthMap,keyMap;
uniform vec3 eye,keyEye,accent,centre;
uniform mat3 basis,keyFrame;
uniform vec4 keyProj;
uniform float focal,unitLength;
layout(location=0) out vec4 color;

float grain(vec2 p){
    vec3 v=fract(p.xyx*vec3(.1031,.103,.0973));
    v+=dot(v,v.yzx+33.33);
    return fract((v.x+v.y)*v.z);
}
float keyLight(vec3 p){
    vec3 q=(p-keyEye)*keyFrame;
    vec2 s=.5+.5*q.xy*keyProj.xy/q.z;
    float z=.5+.5*(keyProj.z+keyProj.w/q.z)-.00045;
    if(any(greaterThan(abs(s-.5),vec2(.48))))return 1.;
    float visibility=0.;
    vec2 stepDir=vec2(.001,.001);
    for(int i=0;i<18;++i){
        vec2 f=texture(keyMap,s+stepDir*sqrt(float(i))*1.64).rg;
        visibility+=smoothstep(z-.001,z+.001,dot(f,vec2(1.,1./255.)));
        stepDir=mat2(-.7374,.6755,-.6755,-.7374)*stepDir;
    }
    return visibility/18.;
}
vec3 backdrop(vec2 st){
    vec2 q=st-vec2(.12,.23);
    float falloff=exp(-1.25*dot(q,q));
    vec3 col=vec3(.029,.049,.071)+vec3(.052,.101,.13)*falloff;
    vec3 ray=basis*vec3(st/focal,1.);
    if(ray.z<-.01){
        vec3 p=eye-ray*(eye.z/ray.z);
        vec2 d=(p.xy-centre.xy)/unitLength;
        float pool=exp(-.75*dot(d,d));
        col+=vec3(.11,.125,.16)*pool+.052*accent*pool;
        vec2 a=p.xy/(unitLength*vec2(.53,.268));
        float contact=exp(-dot(a,a));
        col*=1.-.51*contact;
        col*=1.-.68*(1.-keyLight(p))*pool;
    }
    return col;
}
float depth(vec2 p){
    return 37.5/(2.5-2.*texture(depthMap,p).r);
}
void main(){
    float z=depth(uv),noise=grain(gl_FragCoord.xy)-.5;
    vec3 rgb;
    if(z<74.){
        vec2 delta=1./vec2(textureSize(paint,0));
        vec2 dir=vec2(cos(noise),sin(noise));
        float occ=0.;
        for(int j=0;j<10;++j){
            float r=2.+1.93*float(j);
            vec2 offset=dir*delta*r;
            float a=clamp(z-depth(uv+offset),-1.5,1.5);
            float b=clamp(z-depth(uv-offset),-1.5,1.5);
            occ+=smoothstep(.018*r,.09*r,a+b);
            dir=mat2(.362,.932,-.932,.362)*dir;
        }
        rgb=texture(paint,uv).rgb*(1.-.035*occ);
    }else rgb=backdrop(uv*2.-1.);
    color=vec4(rgb+noise*.012,1.);
}
