#version 330 core
uniform vec3 modes;
in float edge,coverage,glint;
out vec4 paint;
#ifdef HR_FRAGMENT_DEPTH
uniform vec4 projection;
#endif
void main(){
#ifdef HR_FRAGMENT_DEPTH
 // Core 3.3 fallback. Compute reversed depth before the conventional
 // viewport mapping can round adjacent layers to the same value.
 gl_FragDepth=projection.z+projection.w*gl_FragCoord.w;
#endif
    float w=1.-smoothstep(.25,1.,abs(edge));
    vec3 silk=vec3(.81,.9,.98)*modes.x+vec3(.77,.62,.47)*modes.y+vec3(.93)*modes.z;
    paint=vec4(silk,w*sqrt(coverage)*(.43+.5*glint));
}
