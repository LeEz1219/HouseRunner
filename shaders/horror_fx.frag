#version 330 core
in vec2 uv;
out vec4 outColor;
uniform sampler2D stage;
uniform vec3 hue;
uniform float aspect,phase;
uniform int who;

float hash(vec2 p){
    vec3 a=fract(p.xyx*vec3(.1031,.103,.0973));
    a+=dot(a,a.yzx+33.33);
    return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
    vec2 a=floor(p),t=fract(p);
    t=t*t*(3.-2.*t);
    return mix(mix(hash(a),hash(a+vec2(1,0)),t.x),
               mix(hash(a+vec2(0,1)),hash(a+vec2(1,1)),t.x),t.y);
}
float streak(float x,float w){
    return 1.-smoothstep(.0,w,abs(x));
}
float sparks(vec2 p,float t){
    vec2 cell=floor(p);
    float seed=hash(cell);
    vec2 dist=fract(p)-vec2(.5+.29*sin(64.*seed+t),.12+.74*seed);
    return smoothstep(.63,.93,seed)*streak(length(dist),.08+.18*seed*seed);
}
void main(){
    float k=float(who);
    float t=phase;
    vec2 ratio=vec2(aspect,1.);
    vec2 p=(uv*2.-1.)*ratio;
    float r=length(p);
    float a=atan(p.y,p.x+.00001);
    float hit=exp(-pow(abs(t-.31)*12.,2.))+.73*exp(-pow(abs(t-.65)*16.,2.));
    float presence=smoothstep(0.,.09,t)*(1.-smoothstep(.77,1.,t));
    float mist=.52*noise(p*2.5+vec2(k,t*2.))+.29*noise(p*6.-t*2.)+
               .19*noise(p*17.+vec2(t,k));
    vec2 distorted=uv;
    float ink=0.;
    float gleam=0.;
    float halo=streak(r-.9,.86);
    float angle=a+sin(13.*t+k)*.058;
    // One visual signature for every cast member. All effects are mixed
    // continuously so the creature can be paused at any point in a clip.
    if(who==0){ // widow's silk
        ink=streak(sin(11.*a+.82*mist),.05)+streak(sin(15.*r+mist*4.-3.*t),.07);
    }else if(who==1){ // bell pressure
        float ripple=sin(26.*r-t*32.);
        distorted+=p*.006*ripple;gleam=streak(ripple,.21);
    }else if(who==2){ // wedding gauze
        ink=streak(sin(36.*p.x+4.*mist+t*5.),.19);
        gleam=sparks(p*6.-vec2(.3,t*6.),t);
    }else if(who==3){ // hoarfrost
        gleam=streak(mist-.55,.03)+sparks(p*11.+t*5.,t);
    }else if(who==4){ // wing scales
        gleam=sparks(p*8./(.22+t)+t*4.,t*5.);
        ink=streak(sin(7.*angle+8.*r),.18);
    }else if(who==5){ // distorted heat and votive flames
        distorted.x+=.018*(mist-.5);
        gleam=sparks(p*13.-vec2(1.,11.*t),t)+smoothstep(.57,.8,mist-p.y*.18);
    }else if(who==6){ // underwater caustics
        distorted+=.005*sin(p.yx*22.+t*21.+mist*2.);
        gleam=streak(sin(33.*mist+5.*t),.2);
    }else if(who==7){ // ash and embers
        gleam=sparks(p*21.-vec2(0.,13.*t),4.*t)+sparks(p*8.-t*3.,t);
        ink=smoothstep(.42,.65,mist);
    }else if(who==8){ // split reflection
        distorted.x+=sign(p.x)*.013*hit;
        gleam=streak(p.x-.016*sin(p.y*33.),.012)+streak(sin(4.*angle+2.*mist),.054);
    }else if(who==9){ // choral waves
        gleam=streak(sin(14.*p.y+3.*cos(8.*p.x+18.*t)),.16);
    }else if(who==10){ // dripping shadows
        ink=smoothstep(.49,.68,noise(vec2(27.*p.x,1.5*p.y+5.*t)));
    }else if(who==11){ // creeping roots
        ink=streak(sin(8.*angle-3.*r-8.*mist),.23);
        gleam=streak(mist-.634,.054);
    }else if(who==12){ // diving glass
        distorted+=p*.015*sin(11.*r+13.*t);
        gleam=streak(r-.94,.022)+sparks(p*11.-t*4.,t);
    }else if(who==13){ // spore storm
        gleam=sparks(p*8.+t*5.,t)+sparks(p*17.-t*8.,2.*t)+sparks(p*4.+t,t);
    }else if(who==14){ // sutures
        vec2 q=vec2(1.2*p.x+.74*p.y,p.y-.8*p.x);
        ink=streak(sin(q.x*4.),.045)+streak(sin(q.x*4.),.42)*streak(sin(q.y*31.),.13);
    }else if(who==15){ // knife cuts
        gleam=streak(sin(3.*p.x+5.*p.y-4.*t),.065);
        ink=streak(sin(3.*p.x+5.*p.y-4.*t+.12),.13);
    }else if(who==16){ // rib shadows
        ink=streak(sin(r*19.+3.*cos(2.*a)-t*8.),.61);
    }else if(who==17){ // furnace grille
        ink=streak(sin(11.*p.x+.48*cos(t*6.)),.28);
        gleam=sparks(p*11.-vec2(4.,13.*t),t*2.);
    }else if(who==18){ // frayed signal
        float wire=hash(vec2(floor(uv.y*39.),floor(t*24.)));
        distorted.x+=(wire-.5)*.044*hit;
        gleam=streak(sin(41.*p.y+3.*sin(11.*p.x+t*9.)),.118);
    }else if(who==19){ // rotating bone saw
        ink=smoothstep(.02,.6,sin(24.*a-r*12.+18.*t));
        gleam=streak(r-.874+.046*sin(24.*angle),.03);
    }else if(who==20){ // nerve net
        gleam=streak(mist+.126*sin(18.*angle)-.51,.031);
        distorted+=p*.011*sin(31.*r+15.*t);
    }else if(who==21){ // branches
        ink=streak(sin(7.*angle+p.y*5.+mist*6.),.18)+streak(mist-.5,.019);
    }else if(who==22){ // taut radial web
        gleam=streak(sin(11.*angle),.061)+streak(sin(r*16.+.49*cos(22.*angle)+t*5.),.113);
    }else if(who==23){ // ring of cinders
        gleam=sparks(p*17.+vec2(t*7.,-t*6.),t)+streak(r-.912+.099*sin(6.*angle+9.*t),.087);
    }else if(who==24){ // sepals
        ink=streak(cos(12.*angle)-2.*r+1.43,.38);
        gleam=sparks(p*12./(.4+t),t);
    }else if(who==25){ // escapement
        gleam=streak(sin(42.*angle+9.*t),.209)*streak(r-.874,.178)+streak(r-1.,.013);
    }else if(who==26){ // closing teeth
        ink=smoothstep(.62,.74,abs(p.y)+.175*cos(14.*p.x)+.22*hit);
    }else if(who==27){ // ink vortex
        distorted+=vec2(p.y,-p.x)*.028*sin(8.*r-6.*t);
        gleam=streak(sin(6.*a+12.*r+6.*t+3.*mist),.17);
    }else if(who==28){ // shattering glass
        float crack=sin(9.*angle+mist*.52);
        distorted+=sign(crack)*.008*hit;
        gleam=streak(crack,.054)+streak(mist-.423,.014);
    }else{ // eclipse
        gleam=streak(r-.867-hit*.11,.041);
        ink=streak(sin(27.*angle+3.*mist),.29);
    }
    vec2 split=p/ratio*(.0016+.005*hit);
    vec4 f=texture(stage,distorted);
    vec3 ghost=vec3(texture(stage,distorted+split).r,f.g,texture(stage,distorted-split).b);
    vec3 streaks=vec3(0.);
    for(int i=1;i<=5;++i){
        vec2 d=.5+(distorted-.5)*(1.-(.008+.006*hit)*float(i));
        streaks+=max(texture(stage,d).rgb-.39,vec3(0.))*.19;
    }
    float dust=hash(floor(gl_FragCoord.xy)+floor(t*36.));
    vec3 fog=hue*halo*(.057+.21*mist*mist)+vec3(.012,.009,.018);
    vec3 colour=mix(fog,ghost,f.a);
    float surround=smoothstep(.36,1.43,r)*(1.-.78*f.a);
    colour+=hue*gleam*surround*.54;
    colour*=1.-.75*surround*clamp(ink,0.,1.);
    colour+=streaks*(.41+.41*hit);
    colour+=.064*(dust-.5)*(.41+mist);
    colour*=1.-.74*smoothstep(.67,2.,r);
    float alpha=mix(.69+.18*hit,.986,f.a);
    outColor=vec4(colour,presence*alpha);
}
