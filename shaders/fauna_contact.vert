#version 330 core
uniform vec3 eye,origin;
uniform mat3 basis,orientation;
uniform float unitLength;
uniform vec4 projection;
out vec3 local;
void main(){
    const vec2 corners[6]=vec2[6](vec2(-1,-1),vec2(1,-1),vec2(-1,1),
                                     vec2(1,-1),vec2(1,1),vec2(-1,1));
    local=vec3(corners[gl_VertexID]*1.55,0.);
    vec3 p=origin+orientation*(local*unitLength);
    vec3 t=(p-eye)*basis;
    gl_Position=vec4(t.xy*projection.xy,projection.z*t.z+projection.w,t.z);
}
