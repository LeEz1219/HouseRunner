#version 330 core
in vec3 P,N,C;
in vec2 UV;
in float rough;
uniform vec3 eye,root,accent,keyEye;
uniform mat3 basis,keyFrame;
uniform vec4 keyProj;
uniform sampler2D keyMap, grain;
uniform int lightPass;
layout(location=0) out vec4 color;

// The first pass stores perspective depth in two UNORM8 channels.
float visibility(vec3 n) {
    vec3 v=(P+n*.000038-keyEye)*keyFrame;
    vec2 pos=.5+.5*v.xy*keyProj.xy/v.z;
    float z=.5+.5*(keyProj.z+keyProj.w/v.z)-.00036;
    vec2 texel=1./vec2(textureSize(keyMap,0));
    float a=0.;
    for(int j=-1;j<=1;++j) for(int i=-1;i<=1;++i){
        vec2 q=texture(keyMap,pos+texel*vec2(i,j)*1.33).rg;
        a+=smoothstep(z-.00052,z+.00052,dot(q,vec2(1.,1./255.)));
    }
    return a/9.;
}
float lobe(vec3 n,vec3 v,vec3 l,float power){
    return pow(max(0.,dot(n,normalize(v+l))),power);
}
void main(){
    if(lightPass!=0){
        float rem=fract(gl_FragCoord.z*255.);
        color=vec4(gl_FragCoord.z-rem/255.,rem,0.,1.);
        return;
    }
    vec3 n=normalize(N), v=normalize(eye-P);
    vec3 l=normalize(keyEye-P);
    vec3 rim=basis*normalize(vec3(.91,.56,.67));
    vec3 fill=basis*normalize(vec3(.66,.22,-.49));
    float nv=max(dot(n,v),0.);
    float glow=rough>1.?clamp(.42+.49*(rough-1.),0.,1.):0.;
    float r=rough>1.?.22:rough;
    float power=mix(176.,22.,smoothstep(.18,.63,r));
    float roughness=texture(grain,UV*.29).b-.5;
    float sun=visibility(n);
    float face=max(0.,dot(n,l)), edge=max(dot(n,rim),0.);
    float fresnel=pow(max(0.,1.-nv),3.);
    vec3 albedo=C*C*(1.+.17*roughness);
    vec3 dye=accent*accent;
    vec3 light=vec3(.16,.21,.3)*(.8+.45*n.z);
    light+=vec3(1.,.9,.79)*face*(.18+1.48*sun);
    light+=vec3(.35,.49,.65)*max(0.,dot(n,fill));
    light+=dye*edge*1.66;
    float gloss=(1.-r)*(.85+.24*roughness);
    vec3 lit=albedo*light;
    lit+=vec3(1.,.94,.85)*gloss*(.19+.81*sun)*(.67*lobe(n,v,l,power)+.116*lobe(n,v,l,14.));
    lit+=vec3(.49,.68,1.)*gloss*.26*lobe(n,v,fill,power*.57);
    lit+=dye*(.55*gloss*lobe(n,v,rim,power*.7)+(.58*edge*edge+1.21*edge*fresnel));
    lit+=vec3(.19,.28,.44)*fresnel*(.43+.57*n.z);
    lit*=mix(.37,1.,smoothstep(0.,.0015,P.z-root.z));
    if(rough>1.)lit+=albedo*(2.1+rough*.82);
    // Soft shoulder on highlights, preserve saturation in the bright rim.
    lit=max(lit,vec3(0.));
    vec3 mapped=lit*(1.04+.18*lit)/(.81+lit);
    color=vec4(sqrt(clamp(mapped,0.,1.)),glow);
}
