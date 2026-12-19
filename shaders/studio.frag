#version 330 core
in vec2 uv;
uniform sampler2D paint,depthMap;
uniform vec3 accent,root,eye,feet[6];
uniform mat3 basis;
uniform float focal,boxRadius;
uniform int floating;
layout(location=0) out vec4 color;

float grain(vec2 p){
    vec3 v=fract(p.xyx*vec3(.1031,.103,.0973));
    v+=dot(v,v.yzx+33.33);
    return fract((v.x+v.y)*v.z);
}
vec3 backdrop(vec2 st){
    float aura=exp(-dot(st,st)*1.49);
    vec3 col=vec3(.034,.05,.079)+vec3(.058,.091,.135)*aura;
    vec2 soft=st-vec2(.38,.21);
    col+=accent*.09*exp(-dot(soft,soft)*2.1);
    vec3 ray=basis*vec3(st/focal,1.);
    if(ray.z<-.01){
        vec3 p=eye+ray*((root.z-eye.z)/ray.z);
        vec2 d=(p.xy-root.xy)*1000.;
        float light=exp(-dot(d,d)*.014);
        float contact=0.;
        for(int i=0;i<6;++i){
            vec3 f=(p-feet[i])*1000.;
            contact+=exp(-dot(f,f)*1.59);
        }
        col+=vec3(.128,.159,.198)*light;
        col+=accent*.045*light;
        col*=1.-.64*exp(-dot(d,d)*.079);
        col*=.22+.78*exp(-1.49*contact);
    }
    return col;
}
float depth(vec2 p){
    return 37.5/(2.5-2.*texture(depthMap,p).r);
}
void main(){
    vec2 delta=1./vec2(textureSize(paint,0));
    float z=depth(uv),noise=grain(gl_FragCoord.xy)-.5;
    vec4 layer=texture(paint,uv);
    bool actor=z<74.;
    vec3 col=actor?layer.rgb:backdrop(uv*2.-1.);
    // Opposing sample pairs cancel the depth slope on smooth, slanted surfaces.
    float glow=0.,occ=0.;
    vec2 dir=vec2(cos(noise),sin(noise));
    for(int i=0;i<8;++i){
        float radius=2.+2.36*float(i);
        vec2 offset=dir*delta*radius;
        glow+=texture(paint,uv+offset).a+texture(paint,uv-offset).a;
        if(actor){
            float a=clamp(z-depth(uv+offset),-1.6,1.6);
            float b=clamp(z-depth(uv-offset),-1.6,1.6);
            occ+=smoothstep(.018*radius,.091*radius,a+b);
        }
        dir=mat2(.362,.932,-.932,.362)*dir;
    }
    col*=1.-.046*occ*(1.-layer.a);
    col+=accent*accent*(glow*.027);
    col+=noise*(actor?.009:.021);
    if(boxRadius>0.){
        // The studio model is normalized to unit size. Trace the contact
        // sphere in that same local frame, including the foot offset.
        vec3 ray=basis*vec3((uv*2.-1.)/focal,1.);
        vec3 center=(root-eye)*1000.+vec3(0.,0.,boxRadius);
        float t=dot(center,ray)/dot(ray,ray);
        vec3 off=t*ray-center;
        float dist=length(off);
        float edge=1.-smoothstep(.015,.057,abs(dist-boxRadius));
        float chord=sqrt(max(0.,boxRadius*boxRadius-dist*dist)/dot(ray,ray));
        float front=t-chord;
        vec3 n=(ray*front-center)/boxRadius;
        float meridian=min(abs(n.x),min(abs(n.y),abs(n.z)));
        float wire=1.-smoothstep(.004,.017,meridian);
        float inside=1.-smoothstep(boxRadius-.016,boxRadius+.016,dist);
        float above=mix(.31,1.,smoothstep(-.04,.04,z-front));
        float a=(.13+.46*wire)*inside*above;
        col=mix(col,mix(accent,vec3(1.),.35),max(.9*edge,a));
    }
    if(floating==1 && !actor)color=vec4(accent*1.25,clamp(glow*.04,0.,.58));
    else color=vec4(col,1.);
}
