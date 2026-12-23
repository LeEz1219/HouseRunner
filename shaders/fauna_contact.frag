#version 330 core
uniform sampler2D floorDepth;
uniform vec4 projection;
uniform vec3 toes[8];
uniform float width,unitLength;
in vec3 local;
out vec4 paint;

float soft(vec2 d){return exp(-dot(d,d));}
void main(){
    // Reject a projection where the support surface has been destroyed or
    // occluded. gl_FragCoord.w is the reciprocal depth of the shadow quad.
    float z=texelFetch(floorDepth,ivec2(gl_FragCoord.xy),0).r;
    float depth=projection.w/(z-projection.z);
    float gap=abs(depth-1./gl_FragCoord.w)/unitLength;
    if(gap>.22)discard;
    vec2 p=local.xy;
    float broad=soft((p-vec2(-.047,.026))/vec2(.485,width*1.5));
    float centre=soft(p/vec2(.345,width));
    float feet=0.;
    for(int j=0;j<8;j++){
        vec3 v=toes[j];
        float touch=1.-smoothstep(.014,.087,max(0.,v.z));
        feet+=touch*soft((p-v.xy)/.069);
    }
    float shade=.29*broad+.39*centre+.36*feet;
    paint=vec4(.009,.008,.016,min(.79,shade)*(1.-smoothstep(.02,.22,gap)));
}
