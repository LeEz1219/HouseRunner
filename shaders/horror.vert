#version 330 core
layout(location=0) in vec3 point;
layout(location=1) in vec3 normal;
layout(location=2) in float joint;
layout(location=3) in vec4 tint;
uniform samplerBuffer poses;
uniform int first,stride;
uniform float aspect,weight;
out vec3 position,N,local;
out vec4 pigment;

vec4 row(int j){
    return mix(texelFetch(poses,j),texelFetch(poses,j+stride),weight);
}
void main(){
    int base=first+3*int(joint+.5);
    vec4 x=row(base),y=row(base+1),z=row(base+2);
    vec4 p=vec4(point,1.);
    position=vec3(dot(x,p),dot(y,p),dot(z,p));
    mat3 m=mat3(x.xyz,y.xyz,z.xyz);
    N=normalize(inverse(m)*normal);
    pigment=tint;
    local=point;
    float depth=3.13+position.y;
    float lens=1.87*min(1.,aspect*.85);
    gl_Position=vec4(lens*position.x/aspect,lens*position.z,1.02*depth-.25,depth);
}
