#version 330 core
layout(location=0) in vec3 endPoint;
layout(location=1) in vec3 tangent;
layout(location=2) in float signSide;
uniform vec3 eye,origin;
uniform mat3 basis,orientation;
uniform vec4 projection;
uniform float unitLength,screenHeight;
out float edge,coverage,glint;
void main(){
    vec3 p=origin+orientation*(endPoint*unitLength);
    vec3 t=(p-eye)*basis;
    vec3 side=cross((orientation*tangent)*basis,t);
    side*=inversesqrt(max(dot(side,side),1.e-20));
    float pixel=max(0.,t.z)*2./(screenHeight*projection.y);
    float radius=unitLength*.0021;
    float halfWidth=max(pixel*.99,radius);
    t+=side*signSide*halfWidth;
    coverage=clamp(radius/max(halfWidth,.0000001),.0,1.);
    edge=signSide;
    glint=.5+.5*sin(endPoint.x*53.+endPoint.y*11.);
    gl_Position=vec4(t.xy*projection.xy,projection.z*t.z+projection.w,t.z);
}
