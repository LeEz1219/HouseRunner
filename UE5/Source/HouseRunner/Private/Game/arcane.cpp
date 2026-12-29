#include "rig.hpp"

namespace {
// A right-handed local model frame. Distances are expressed in millimetres.
constexpr V p(double x, double y, double z) {return {float(x),float(y),float(z)};}
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float tau=6.28318530718f;
constexpr V ink=p(.028,.025,.064), bone=p(.92,.821,.64);
constexpr V gold=p(.86,.50,.22), smoke=p(.12,.114,.224), iris=p(.625,.242,1.0);
float pos(float x){return std::max(0.f,x);}
float sq(float x){return x*x;}

// A flared bell, suspension eye, lip and suspended luminous clapper.
// Clappers lag the hand's motion independently from the external shell.
void bell(Rig3& r,V top,float s,float angle,float pulse){
    V down=rotate(-Z,Y,angle);
    V mid=top+down*(.65f*s),lip=top+down*(1.16f*s);
    r.oval(top,p(.22,.18,.24)*s,gold,.28f,0,0,0,angle);
    r.rod(lip+down*(.23f*s),top,.584f*s,.584f*s,ink,.23f,1);
    r.oval(mid,p(.435,.435,.068)*s,gold,.24f,0,0,0,angle);
    r.oval(lip,p(.67,.67,.125)*s,gold,.23f,0,0,0,angle);
    r.oval(lip+down*(.072f*s),p(.563,.563,.112)*s,smoke,.4f,0,0,0,angle);
    r.oval(lip+rotate(-Z,Y,angle*1.8f)*(.252f*s),p(.205,.205,.245)*s,r.accent,pulse);
}
void vesper(Rig3& r){
    const float t=r.t, rush=r.walk, hover=.27f*sinf(3.4f*t);
    const float charge=r.charge, cast=r.attack, wave=r.alt;
    const float fly=r.flight, swirl=fly*(1-.45f*r.hoverBlend), gust=5.3f*t;
    const float pulse=1.5f+.3f*sinf(t*4)+2.6f*charge+2*cast+wave+.38f*swirl;
    const float sway=.16f*sinf(1.8f*t)+.24f*rush*sinf(r.phase)+.22f*swirl*sinf(gust);
    const float elevation=hover+.55f*r.air-.45f*r.climb+.40f*charge+.24f*cast;
    const V chest=p(sway,.7*rush+.45*r.air+.35*cast+1.28*r.climb,6.96+elevation);
    const V hip=p(-.55*sway,-.41*rush,4.29+elevation);
    r.flightMount=hip;
    const V hood=chest+p(-.23*sway,.12+.68*r.climb,1.89-.52*r.climb);
    r.rod(hip-Z,chest+Z,.99f,.82f,ink,.64f,4);
    r.oval(chest,p(1.58,1.1,1.37),smoke,.46f);
    r.oval(hood,p(1.74,1.53,1.85),ink,.5f);
    // A mobile face carved from bone. The arch of the cowl stays put.
    const float yaw=.21f*sinf(t*1.65f)*(1-charge),nod=-.25f*charge+.21f*cast;
    auto face=[&](V q){return hood+Y*.61f+rotate(rotate(q,X,nod),Z,yaw);};
    r.oval(face(p(0,.78,0)),p(1.27,.51,1.48),bone,.39f,0,nod,yaw);
    r.rod(face(p(0,1.17,.19)),face(p(0,1.36,-1.43)),.32f,.205f,bone,.36f,1);
    r.oval(face(p(0,1.25,.7)),p(.18,.15,.39),iris,pulse,0,nod,yaw);
    for(float s:{-1.f,1.f}){
        const V cheek=face(p(s*.6,1.2,.02));
        r.oval(cheek,p(.49,.163,.27),ink,.7f,0,nod,yaw,-s*.31f);
        r.oval(cheek+Y*.15f,p(.10,.07,.183),r.accent,pulse);
        r.rod(face(p(.18*s,1.28,.24)),face(p(1.24*s,.91,.76)),.152f,.23f,bone,.4f,2,Z);
        for(int j=0;j<3;j++){
            float x=s*(.32f+.21f*j);
            r.rod(face(p(x,1.23-.08*j,-.31)),face(p(x*.72,1.07-.05*j,-1.31+.22*j)),.057f,.085f,ink,.6f,1);
        }
        r.rod(hood+p(1.24*s,.17,.40),hood+p(2.16*s,-.74,2.62+charge*.45),.32f,.46f,gold,.27f,6,Y);
    }
    // Broken ornamental aureole, visible as a clock dial on the reverse.
    V disc=hood-p(0,1.43,0);
    // The dial swings like a pendulum. A bounded swing keeps deployment
    // smooth even when the player takes off late in a long session.
    const float dial=fly*.88f*sinf(1.73f*t);
    auto rim=[&](float a,float rad){
        const float phase=a+dial;
        return disc+p(cosf(phase)*rad,0,sinf(phase)*rad)*(1+.13f*fly);
    };
    for(int j=0;j<16;j++){
        float a=(j+.18f*sinf(t)+2.5f*wave)*tau/16;
        r.rod(rim(a,2.35f),rim(a+.38f,2.35f),.11f,.11f,gold,.3f,3);
        if(j%2==0){
            r.rod(rim(a,2.05f),rim(a,2.76f+charge*.52f),.14f,.12f,j%4?bone:r.accent,j%4?.3f:pulse,1);
            r.oval(rim(a,1.50f)-Y*.15f,p(.084,.094,.094),iris,pulse);
        }
    }
    r.oval(disc-Y*.07f,p(1.17,.27,.85),smoke,.3f);
    r.oval(disc-Y*.27f,p(.87,.13,.45),iris,pulse);
    r.oval(disc-Y*.39f,p(.146,.08,.45),ink,.38f);
    // Sleeves, open palm curse and outstretched arm sweep.
    for(float s:{-1.f,1.f}){
        float turn=wave*.95f;
        V shoulder=chest+p(s*1.57,0,.05);
        V elbow=shoulder+p(s*(.59+.74*turn),-.21+.98*cast,-1.44+.91*charge+1.48*turn);
        float spread=fly*(1-turn)*(1-cast);
        elbow+=p(.83*s,-.14,.68+.18*sinf(gust+s))*spread;
        V hand=elbow+p(s*(.50-.91*cast+.38*turn),.96+1.27*cast-1.2*turn,
                        -.52+.12*sinf(t*2.75f+s)+1.46*charge+.98*cast+.64*turn);
        hand+=p(.67*s,-.73,.45+.34*sinf(gust+s-.74f))*spread;
        r.rod(shoulder+Z*.29f,elbow-Z*.37f,.65f,.62f,smoke,.49f,4);
        r.rod(hand,elbow,.67f,.58f,ink,.38f,1);
        r.rod(shoulder-X*(s*.61f),shoulder+p(s*1.53,-.28,.91),.58f,.75f,ink,.27f,2,Z);
        r.rod(shoulder+p(-.35*s,-.52,.03),shoulder+p(s*1.34,-.62,.8),.102f,.11f,gold,.31f,1);
        r.oval(hand,p(.55,.46,.46),gold,.26f);
        for(int j=0;j<4;j++){
            float f=(j-1.5f)*.21f;
            V finger=hand+p(f,.15,0);
            V tip=hand+p(f*1.74,.63+cast*.63,-.77+1.15*charge+.56*cast-.1*j);
            r.rod(finger,tip,.127f,.127f,bone,.5f,2);
        }
        bell(r,hand+p(.25*s,-.24,-.33),.78f,-s*(.14f+.16f*sinf(5*t)+.49f*wave+.39f*swirl*sinf(gust+s-1.3f)),pulse);
    }
    // Flexible train of split plates. An alternate strike sends a twist
    // down the whole train while the face keeps tracking the reticle.
    for(int j=0;j<10;j++){
        float a=tau*j/10+t*.13f;
        auto twist=[&](float u){
            return a+u*(.32f+1.63f*wave+.11f*sinf(3*t+a)+swirl*(.88f+.35f*sinf(gust+a-u*2)));
        };
        auto edge=[&](float u){
            float b=twist(u);
            float radius=.87f+(.87f+.62f*wave)*u+.53f*fly*u*u;
            return mix(chest,hip,u)+p(cosf(b)*radius,sinf(b)*radius*.85-u*u*(.35+1.17*rush+1.28*swirl),
                                         u*(-3.18+.29*sinf(a*3+4*t))+.46*u*wave+.6*fly*u*u);
        };
        V q=edge(.58f);
        r.rod(edge(.03f),q,.67f,.57f,j%2?smoke:ink,.46f,4);
        r.rod(edge(.47f),edge(1),.57f,.43f,j%2?ink:smoke,.33f,2);
        V dir=p(cosf(a),sinf(a),0);
        r.rod(edge(.18f)+dir*.54f,q+dir*.4f,.06f,.089f,r.accent,pulse,1);
        // A fractured script down each banner stays on its moving surface.
        auto mark=[&](float u,float offset){
            float theta=twist(u);
            V d=p(cosf(theta),sinf(theta),0);
            return edge(u)+d*(.52f-.69f*(u-.58f))+cross(Z,d)*offset;
        };
        V m=mark(.65f,.16f),n=mark(.74f,-.07f);
        r.rod(mark(.52f,-.16f),m,.063f,.075f,iris,pulse,3);
        r.rod(m,n,.064f,.07f,r.accent,pulse,3);
        r.rod(n,mark(.91f,.11f),.078f,.09f,iris,pulse,1);
        if(!(j%2))r.oval(mark(.86f,.06f),p(.14,.14,.22),gold,.31f);
    }
}

constexpr V navy=p(.055,.143,.254), reef=p(.93,.207,.161), orange=p(1,.513,.215);
constexpr V teal=p(.13,.62,.68), foam=p(.48,1,.96);

// Tapered hollow crowns embedded in the shell.
void barnacle(Rig3& r,V base,V normal,float size){
    V h=normal*size;
    r.rod(base-h*.45f,base+h*.88f,.73f*size,.73f*size,bone,.63f,4);
    r.rod(base+h*.62f,base+h*1.04f,.52f*size,.52f*size,gold,.54f,4);
    r.rod(base+h*.86f,base+h*1.08f,.34f*size,.34f*size,navy,.47f,4);
}
void tidelock(Rig3& r){
    float t=r.t,land=1-r.air,w=r.walk*land,wind=r.charge;
    const float fly=r.flight, paddle=fly*(1-.48f*r.hoverBlend);
    float snap=r.attack,slam=r.alt,throb=sinf(5*t+snap*19);
    float heat=1.24f+.16f*throb+wind*2.4f+snap*2.1f;
    V body=p(.26*w*sinf(r.phase)+.35*slam,.25*wind+.51*r.climb,
             4.73+.12*sinf(2*t)+.20*w*cosf(2*r.phase)-.61*wind-.71*slam-.76*r.climb);
    r.flightMount=body;
    // Eight independently phased leg chains. The front pair reach farther
    // up a wall. Airborne legs fold inwards under the ventral plates.
    for(float s:{-1.f,1.f})for(int j=0;j<4;j++){
        float u=(j-1.5f)/1.5f,a=r.phase+tau*(.5f*j+.24f*u+(s>0?.5f:0.f));
        float lift=pos(sinf(a))*w;
        V base=body+p(1.94*s,1.65*u,-.54);
        V knee=body+p(s*(3.62-.74*sq(u)-.72*r.air),u*2.72+.26*w*cosf(a),.19+.62*lift-.56*r.air);
        V heel=p(s*(4.31-.79*sq(u)-1.01*r.air),u*3.55+.58*w*cosf(a),2.10+.94*lift+.63*r.air);
        V toe=p(s*(4.01-.94*sq(u)-1.35*r.air),u*(3.96+.38*r.climb)+(.95+.24*r.climb)*w*cosf(a),
                .018+1.48*lift+1.77*r.air);
        // The legs scull from front to rear, folding on the recovery
        // stroke and extending their tips on the downward power stroke.
        float sweep=12.7f*t+1.27f*j+.32f*s;
        float out=paddle*cosf(sweep),up=paddle*sinf(sweep);
        knee+=p(s*(.46*fly+.17*out),-.12*up,.14*up);
        heel+=p(s*(.72*fly+.42*out),-.45*fly+.32*up,.22*fly+.36*up);
        toe+=p(s*(1.07*fly+.76*out),-.87*fly+.41*up,.31*fly+.57*up);
        r.rod(base-X*(.26f*s),knee,.45f,.47f,navy,.38f,4,Z);
        r.oval(knee,p(.55,.49,.56),orange,.29f);
        r.rod(knee,heel,.449f,.49f,reef,.33f,1);
        r.oval(heel,p(.31,.34,.36),navy,.27f);
        r.rod(heel+Z*.16f,toe,.265f,.294f,bone,.31f,2,X*s);
        r.rod(knee,knee+p(.52*s,u*.39,.66),.23f,.21f,reef,.3f,1);
        if(j!=2)r.foot(toe);
    }
    r.oval(body,p(3.24,2.63,1.82),navy,.31f,3);
    r.oval(body+Z*.67f,p(3.5,2.95,1.64),reef,.26f);
    r.oval(body+Z*.95f,p(3.28,2.76,1.56),orange,.32f);
    r.oval(body+Z*1.23f,p(2.99,2.59,1.41),navy,.25f);
    r.oval(body+p(0,.17,1.74),p(1.25,2.57,1.17),teal,.39f);
    for(float s:{-1.f,1.f})for(int j=0;j<3;j++){
        V a=body+p((.72+.14*j)*s,2.796-.25*j,.945+.51*j);
        r.rod(a,a+p(-.69*s,.19,-.33),.122f,.149f,bone,.39f,1);
    }
    for(int j=0;j<4;j++)
        r.oval(body+p(0,2.18-.18*j,.26-.55*j),p(1.63-.16*j,.65,.45),j==0?navy:bone,.34f,3);
    // The reverse doubles as a resonator. Ribbed gills swell in sequence.
    V port=body-Y*2.57f+Z*.32f;
    for(int j=0;j<6;j++){
        float v=(1.57f-.23f*j)*(1+.11f*(snap+wind+.7f*paddle)*cosf(33*t+j));
        r.oval(port-Y*(.12f*j),p(v,.33,v*.884),j%2?foam:navy,j%2?heat:.26f);
    }
    for(float s:{-1.f,1.f}){
        for(int j=0;j<4;j++){
            V q=body+p((2.4-.41*j)*s,-1.75-.2*j,1.12+.33*j);
            V spur=p(s*(1.47-.27*j),-.43,.68+.31*j);
            spur=rotate(spur,Y,s*fly*(.32f+.12f*sinf(7*t+j)));
            r.rod(q,q+spur,.381f,.472f,j%2?orange:reef,.31f,2,Y);
        }
        for(int j=0;j<5;j++){
            float a=2.51f*j;
            V n=unit(p(.48*s+.22*cosf(a),-.15+.4*sinf(a),1));
            barnacle(r,body+p((1.72+.64*cosf(a))*s,.64*sinf(a),2.03-.46*cosf(a)),n,j?.365f:.57f);
        }
        V socket=body+p(1.15*s,1.84,.96);
        V eye=socket+p(s*(.37+.17*sinf(2*t)),.54+.47*snap,2.19-.63*wind-.76*slam+.14*sinf(4*t+s));
        r.rod(socket-Z*.28f,eye,.33f,.35f,reef,.34f,4);
        r.oval(eye,p(.691,.68,.84),orange,.34f);
        r.oval(eye+Y*.26f,p(.631,.697,.733),ink,.17f);
        r.oval(eye+p(.095*s,.85,.031),p(.324,.17,.435),foam,heat);
        r.oval(eye+p(.095*s,1,.031),p(.11,.08,.29),ink,.16f);
        V mouth=body+p(.71*s,2.49,.11);
        r.rod(mouth,mouth+p(-.47*s,.56,-.45-.31*wind+.22*throb*snap),.27f,.27f,reef,.35f,2);
        // Fiddler's major claw intercepts the slam. The minor claw beats
        // in counterpoint to make the ripple attack read from the camera.
        bool big=s>0;
        float k=big?1.f:.67f, hit=big?slam:0.f;
        V elbow=body+p(s*(3.19+.47*wind),1.03+.91*hit,.36-.58*wind-.57*hit);
        V palm=body+p(s*((big?4.02:3.6)-1.34*hit-.51*snap),2.47+2.13*hit+1.59*snap,
                      (big?2.68:1.51)+.36*sinf(t*2.71f+s)+.62*wind+.45*snap*throb*s-4.9*hit);
        float trim=fly*(1-hit)*(1-snap);
        elbow+=p(s*.38,.26,.12*cosf(6*t+s))*trim;
        palm+=p(.51*s,-.41,-.53+.3*sinf(6*t+s))*trim;
        palm.z=std::max(1.96f,palm.z);
        V dir=unit(p(-.21*s,.39+.99*snap+.69*hit,.867-1.04*hit));
        V side=unit(cross(dir,Y))*-s;
        V wrist=mix(elbow,palm,.65f);
        r.rod(body+p(1.97*s,1.55,.21),elbow,.65f,.71f,navy,.32f,4);
        r.oval(elbow,p(.84,.85,.83),orange,.31f);
        r.rod(elbow,palm,.79f*k,.88f*k,reef,.29f,4);
        r.oval(wrist,p(.91,.96,.94)*k,navy,.31f);
        r.oval(palm,p(1.48,1.21,1.74)*k,reef,.25f);
        r.oval(palm-Y*k*.76f,p(1.13,.55,1.22)*k,orange,.27f);
        for(float sign:{-1.f,1.f}){
            V root=palm+(dir*.53f+side*(sign*.73f))*k;
            V hinge=root+(dir*1.89f+side*(sign*(.42f+.47f*wind)))*k;
            V tip=palm+(dir*3.68f+side*(sign*(.39f+.86f*wind+.15f*throb-.29f*snap)))*k;
            r.rod(root-dir*.52f,hinge+dir*.43f,.69f*k,.79f*k,reef,.27f,1);
            r.rod(hinge-dir*.29f,tip,.44f*k,.42f*k,bone,.31f,2,unit(cross(side,dir))*sign);
            r.rod(hinge,hinge-side*(sign*.63f*k),.234f*k,.23f*k,bone,.34f,1);
        }
        if(big)for(int j=0;j<3;j++)barnacle(r,palm+p(-.62+.56*j,-1.21,.3*sinf(j*3.9f)),unit(p(.22,-1,.27)),.397f);
    }
}

constexpr V lagoon=p(.007,.386,.532), cyan=p(.15,.949,1), lemon=p(1,.856,.305);
constexpr V plush=p(.127,.224,.353);
// A wing has its own frame. Both surfaces carry raised veins and ocelli,
// including the mirrored glints visible on the reverse during a bank.
void wing(Rig3& r,V joint,float s,bool upper,float stroke,float bank,float pulse){
    const float yaw=stroke*s;
    const V radial=rotate(X,Z,yaw)*s;
    const V normal=rotate(Y,Z,yaw);
    const V axis=radial*cosf(bank)+Z*sinf(bank);
    const V bar=cross(normal,axis);
    const float h=upper?3.44f:2.5f,w=upper?1.74f:1.51f;
    V hub=joint+axis*(h*.958f);
    auto scale=[&](V center,float breadth,float height,float depth,V color,float gloss){
        r.part(center,bar*breadth,normal*depth,axis*height,color,gloss,0);
    };
    // Nested transparent-looking panes are opaque, allowing the same
    // instancing and depth pass as the body even on integrated GPUs.
    scale(hub,w,h,.134f,ink,.18f);
    scale(hub,w*.897f,h*.94f,.167f,upper?cyan:r.accent,1.25f);
    scale(hub-axis*.18f,w*.81f,h*.816f,.196f,upper?lagoon:teal,.21f);
    scale(hub-axis*(.396f*h),w*.58f,h*.48f,.209f,navy,.31f);
    for(float face:{-1.f,1.f}){
        V lift=normal*face;
        V base=joint+axis*.38f+lift*.106f;
        for(int j=-2;j<=2;j++){
            V vein=hub+axis*(h*(.48f-.12f*std::abs(j)))+bar*(j*w*.407f)+lift*.125f;
            r.rod(base,vein,.049f,.047f,j%2?foam:ink,j%2?1.12f:.31f,1,bar);
            if(j!=0)scale(vein+axis*.18f,.109f,.21f,.056f,lemon,1.19f);
        }
    }
    // A single jewel traverses the thin wing, shared by front and back.
    V jewel=hub+axis*(.32f*h);
    scale(jewel,w*.54f,h*.34f,.215f,ink,.22f);
    scale(jewel,w*.43f,h*.249f,.258f,upper?r.accent:cyan,pulse);
    scale(jewel,w*.319f,h*.183f,.31f,ink,.15f);
    scale(jewel+axis*.11f,w*.109f,h*.083f,.372f,foam,2);
    if(!upper){
        V elbow=hub+axis*(h*.78f)-Z*.35f;
        V tip=elbow+axis*1.03f-Z*(1.52f+.31f*sinf(r.t*5+s));
        tip.z=std::max(.47f,tip.z);
        r.rod(elbow+Z*.43f,tip,.54f,.133f,lagoon,.26f,6,Z);
        r.oval(tip,p(.28,.17,.38),r.accent,pulse);
    }
}
void volta(Rig3& r){
    const float t=r.t,flight=r.air,speed=r.walk,draw=r.charge,flash=r.attack,cage=r.alt;
    const float fly=r.flight, buzz=31.f*t+.19f*sinf(4*t);
    const float lift=fly*(1-.24f*r.hoverBlend);
    float flutter=sinf(16*t+.81f*sinf(2*t));
    flutter+=fly*(sinf(buzz)-flutter);
    float pulse=1.32f+.164f*flutter+2.45f*draw+1.61f*flash+1.4f*cage;
    const float bob=.31f*sinf(t*3.5f)+.11f*flutter+.67f*flight-.86f*r.climb+.41f*cage;
    const float lean=.22f+.35f*speed+.18f*flight+.44f*r.climb+.26f*lift;
    V core=p(.32f*sinf(2*t)+.48f*speed*sinf(r.phase),.11+.54*speed-.83*flash,5.76+bob);
    V head=core+p(0,1.33+lean,1.55-.42*speed+.16*draw);
    r.oval(core,p(1.63,1.76,2.16),plush,.42f,0,-lean);
    // Segmented abdomen curls farther underneath when a wall is close.
    V prev=core;
    for(int j=1;j<=5;j++){
        float u=j*.2f,k=1.22f-.47f*u;
        V q=core+p(.53*u*sinf(4*t-4*u),-std::min(3.84f,r.clearance*.75f)*u,
                   -u*(3.37+.27*sinf(6*t-4*u)-1.35*speed-.66*flight)+.7*cage*u);
        q.z+=u*lift*(1.08f+.21f*sinf(buzz-2.81f*u));
        r.oval(q,p(k,k,1.15*k),j==5?r.accent:navy,j==5?pulse:.34f,0,-lean);
        r.rod(mix(prev,q,.44f),mix(prev,q,.72f),k*1.077f,k*1.077f,j%2?cyan:r.accent,pulse,4);
        prev=q;
    }
    // Collar of overlapping soft scales.
    for(int j=0;j<12;j++){
        float a=tau*j/12;
        V d=p(cosf(a),sinf(a),0);
        V base=core+Z*1.22f+Y*lean+d;
        r.rod(base,base+d*.87f-Z*(.86f+.21f*sinf(t*4+a)),.53f,.49f,j%2?bone:foam,.67f,5,Z);
    }
    r.oval(head,p(1.69,1.44,1.39),plush,.41f);
    r.oval(head+Y*1.18f,p(.62,.47,.67),bone,.38f);
    r.rod(head+p(0,1.41,-.11),head+p(0,1.97+.71*draw,-.89),.25f,.25f,ink,.27f,2);
    for(int i=-1;i<=1;i++){
        V root=head+p(i*.33,1.21,.43);
        r.rod(root,root+p(i*.17,-.27,.94-.31*std::abs(i)),.163f,.176f,r.accent,pulse,5);
    }
    for(float s:{-1.f,1.f}){
        V eye=head+p(.963*s,.78,.14);
        r.oval(eye,p(.88,.84,1.01),ink,.14f,0,0,0,s*.41f);
        r.oval(eye+p(.11*s,.26,.04),p(.77,.733,.93),cyan,1.22f,0,0,0,s*.41f);
        r.oval(eye+p(.07*s,.74,.03),p(.423,.44,.61),navy,.16f);
        r.oval(eye+p(-.05*s,1.11,.31),p(.18,.17,.205),foam,2.61f);
        // Antennae draw together during charge then kick out on discharge.
        V socket=head+p(s*.49,.08,.98);
        V mid=socket+p(s*(.49-.35*draw+.58*flash),.37+.28*draw,1.17+.14*sinf(t*4+s));
        V tip=mid+p(s*(1.32-.65*draw+1.08*cage),.61+.77*draw,.71+.16*flutter-.53*flash);
        tip+=p(.13*s*sinf(7*t+s),-.87,.17)*lift;
        r.rod(socket,mid+Z*.15f,.18f,.18f,navy,.3f,4);
        r.rod(mid,tip,.163f,.16f,ink,.38f,4);
        for(int j=0;j<6;j++){
            V a=mix(mid,tip,.16f*j);
            r.rod(a,a+p(-s*.44,.26,.8-.085*j),.126f,.108f,j%2?r.accent:foam,1.21f,1);
        }
        r.oval(tip,p(.309,.291,.361),r.accent,pulse);
        // Independent forewing and hindwing strokes with lower phase lag.
        for(int j=0;j<2;j++){
            bool up=j==0;
            float beat=sinf(16*t+.81f*sinf(2*t)-.66f*j);
            float stroke=-.3f-.22f*speed-.23f*draw+.63f*flash+(.46f+.28f*flight)*beat;
            float bank=(up?.773f:-.337f)+.14f*beat-(up?.21f:.08f)*flight+.16f*draw+s*.09f*sinf(3*t)+.15f*r.climb;
            // The forewing leads a figure-eight while its smaller partner
            // supplies a second lift pulse before the next stroke.
            float phi=buzz-j*.91f;
            float strokePower=.93f-.23f*r.hoverBlend;
            stroke+=fly*(strokePower*sinf(phi)-(.46f+.28f*flight)*beat-.11f);
            bank+=fly*(.154f*cosf(phi*2)+.082f*cosf(phi)-.14f*beat);
            stroke+=cage*(.84f-.2f*j);
            wing(r,core+p(1.09*s,-.26-.43*j,.52-1.18*j),s,up,stroke,bank,pulse);
        }
        for(int j=0;j<3;j++){
            float a=r.phase+tau*(.5f*j+(s<0?.5f:0));
            float stretch=speed*cosf(a),reach=j==0?draw+flash:0;
            V hip=core+p(.89*s,1.28-1.11*j,.21-.71*j);
            V knee=hip+p(s*(.94+.59*cage),1.18-.69*j+.38*stretch,-1.39+.34*stretch+.67*reach);
            knee+=p(-.24*s,-.51,.14)*lift;
            V foot=knee+p(s*(.45+.43*cage),.84-.83*j+.38*stretch+1.48*reach,
                          -1.52+.18*sinf(t*4+j+s)+.96*reach+.36*flight+.56*r.climb);
            foot+=p(-.18*s,-.71,.29+.17*sinf(7*t+s+j))*lift*(1-reach);
            foot.z=std::max(.53f,foot.z);
            r.rod(hip,knee,.317f,.26f,navy,.31f,4);
            r.oval(knee,p(.29,.26,.254),r.accent,pulse);
            r.rod(knee,foot,.197f,.184f,teal,.29f,1);
            r.rod(foot+Z*.19f,foot+p(-.18*s,.35,-.43),.18f,.155f,bone,.3f,2);
        }
    }
}
} // namespace

void arcane(Rig3& r,int model){
    if(model==6)vesper(r);
    else if(model==8)tidelock(r);
    else if(model==9)volta(r);
}
