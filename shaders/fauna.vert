#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 pigment;
layout(location=3) in float joint;
uniform samplerBuffer animation;
uniform int first,second;
uniform float weight,unitLength,surfaceRoughness;
uniform vec3 eye,origin;
uniform mat3 basis,orientation;
uniform vec4 projection;
out vec3 P,N,C;
out vec2 UV;
out vec4 irradiance;
flat out float kind;
out float rough;

vec3 spin(vec4 q,vec3 p){
    return p+2.*cross(q.xyz,cross(q.xyz,p)+q.w*p);
}
void main(){
    // Align antipodal quaternions before interpolating. The vector part
    // of dual*conjugate(real) is independent of any parallel dual term.
    int a=first+2*int(joint),b=second+2*int(joint);
    vec4 q0=texelFetch(animation,a),q1=texelFetch(animation,b);
    float signB=dot(q0,q1)<0.?-1.:1.;
    vec4 q=mix(q0,signB*q1,weight);
    vec4 d=mix(texelFetch(animation,a+1),signB*texelFetch(animation,b+1),weight);
    float inv=inversesqrt(max(dot(q,q),1.e-8));
    q*=inv;
    d*=inv;
    vec3 translation=2.*(q.w*d.xyz-d.w*q.xyz+cross(q.xyz,d.xyz));
    vec3 local=spin(q,position)+translation;
    P=origin+orientation*(unitLength*local);
    N=orientation*spin(q,normal);
    UV=vec2(position.x+.41*position.y,position.z-.77*position.y)*8.;
    C=pigment;
    rough=mix(.19,surfaceRoughness,smoothstep(.045,.17,max(C.r,max(C.g,C.b))));
    kind=16.;
    irradiance=vec4(.465,.386,.85,.92);
    vec3 t=(P-eye)*basis;
    gl_Position=vec4(t.xy*projection.xy,projection.z*t.z+projection.w,t.z);
}
