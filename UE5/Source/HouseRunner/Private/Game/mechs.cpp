#include "rig.hpp"

namespace {
// Millimetres. Z is the local contact normal, including when climbing.
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr V carbon{.067f,.087f,.115f}, joint{.18f,.217f,.256f}, chrome{.59f,.69f,.74f};
constexpr V pearl{.93f,.91f,.825f}, brass{.873f,.56f,.243f};
constexpr float pi=3.14159265f;
V p(float x,float y,float z){return {x,y,z};}
float wave(float k){return std::sin(pi*k);}
float pulse(const Rig3& r){
    return 1.41f+.15f*std::sin(r.t*3)+2.5f*r.charge+1.7f*std::max(r.attack,r.alt);
}

// Recessed hinge, bearing race and inset pivot. The axis points outwards.
void pivot(Rig3& r,V a,V axis,float size,V rim){
    r.rod(a-axis*(size*.7f),a+axis*(size*.73f),size,size,carbon,.36f,4,Z);
    r.rod(a+axis*(size*.61f),a+axis*(size*.92f),size*.78f,size*.78f,rim,.28f,4,Z);
    r.rod(a+axis*(size*.78f),a+axis*size,size*.44f,size*.44f,joint,.25,4,Z);
}

void relay(Rig3& r){
    const float lum=pulse(r);
    const float fly=r.flight, thrust=fly*(1-.56f*r.hoverBlend);
    const float trim=std::sin(r.t*5.23f);
    float step=r.walk*std::sin(r.phase), roll=r.walk*std::cos(r.phase);
    // Three snapping slide cycles on the primary fire, split the rails on scatter.
    float recoil=r.attack*std::abs(std::sin(r.attack*pi*3)), fan=wave(r.alt);
    float lock=std::max({r.charge,r.attack,fan});
    float tilt=.08f*step+.085f*std::sin(1.6f*r.t)*(1-r.walk)*(1-lock);
    V hip=p(-.18*roll,-.22*lock,4.94+.08*std::sin(3*r.t)-.21*roll*roll-.48*r.climb-.25*lock);
    V body=hip+p(.22*roll,.19+.56*r.walk+1.27*r.climb-.45*recoil+.27*r.charge,
                  3.05-.98*r.climb-.32*r.air-.16*fan);
    body+=p(.093*trim,.54f,-.089f)*thrust;
    r.flightMount=body;
    V head=body+p(-.21*lock,.14+.87*r.climb,2.25-.38*r.climb+.075*std::cos(3*r.t));
    r.oval(hip,p(1.25,.84f,.72f),carbon,.36f,3);
    r.rod(hip,body,.88f,.69f,joint,.37f,4);
    for(int j=0;j<4;++j){
        V a=mix(hip,body,.16f+.165f*j);
        r.oval(a,p(1.13-.045*j,.87f,.24f),j?pearl:brass,.32f,3,-.1f);
        r.oval(a-Y*.86f,p(.31f,.14f,.183f),carbon,.36f,3);
        r.oval(a-Y*.983f,p(.17f,.048f,.085f),r.accent,lum,3);
    }
    r.oval(body,p(1.73f,1.03f,1.29f),carbon,.35f,3, -.15f);
    r.rod(body,head,.5,.49f,brass,.27f,4);
    r.oval(head,p(1.06f,.98f,1.05f),pearl,.27f,3,.06f,tilt);
    r.oval(head+p(0,.28f,-.29f),p(.82f,.94f,.83f),joint,.29f,3,-.25,tilt);
    r.oval(head+p(0,.51f,.04f),p(1.08f,.87f,.44f),carbon,.16f,3,.05f,tilt);
    r.oval(head+p(0,.6f,.055f),p(1.085f,.84f,.128f),r.accent,lum,3,.06f,tilt);
    r.oval(head-Y*.94f,p(.63f,.24f,.41f),brass,.31f,3);
    for(int j=-1;j<=1;++j)
        r.oval(head+p(j*.24,-1.17f,.015f),p(.057f,.036f,.2f),r.accent,lum,3);
    // Dorsal energy cartridge and fan-shaped ceramic heat vanes.
    V pack=body-Y*1.03f;
    r.oval(pack,p(.71f,.43f,1.27f),joint,.32f,3);
    r.oval(pack-Y*.4f,p(.45f,.18f,1.03f),brass,.32f,3);
    r.oval(pack-Y*.56f,p(.3f,.09f,.89f),carbon,.28f,3);
    for(int j=0;j<6;++j)
        r.oval(pack+p(0,-.644f,.66-j*.26),p(.2f,.064f,.071f),r.accent,j<3+3*lock?lum:.38,3);
    for(float s:{-1.f,1.f}){
        V out=X*s;
        float swing=step*s, lift=std::max(0.f,s*roll);
        V thigh=hip+out*.79f;
        V ankle=p(s*(1.05+.31*fan),s*2.04*step-.35*s*lock-1.02*r.air,
                  .69+lift*1.44+r.air*(.91+.46*s)+1.37*r.climb*std::max(0.f,-swing));
        // The gun-side knee lifts to brace the barrel. The opposite
        // leg trails the jet stream and straightens in a stationary hover.
        ankle+=p(.21*s,-.57+.65*s+.18*s*trim,.39-.21*s)*thrust;
        V knee=mix(thigh,ankle,.49f)+p(.22*s,.54+.65*lift+1.17*r.air+.55*r.climb,.1f);
        knee+=p(.19*s,-.84+.31*s,-.28f)*fly;
        r.rod(thigh,knee,.63f,.65f,carbon,.37f,4);
        r.rod(thigh+out*.12f,mix(thigh,knee,.81f),.66f,.76f,pearl,.32f,1);
        r.rod(thigh+out*.68f,knee+out*.38f,.115f,.24f,brass,.26f,3);
        pivot(r,knee,out,.54f,brass);
        r.rod(knee,ankle,.41f,.42f,joint,.32f,4);
        r.rod(mix(knee,ankle,.11f)+Y*.1f,ankle,.59f,.66f,pearl,.32f,1);
        r.rod(knee-Y*.37f,ankle-Y*.31f,.17f,.19f,carbon,.28f,4);
        r.rod(knee-Y*.53f,mix(knee,ankle,.77f)-Y*.5,.079f,.056f,r.accent,lum,3);
        r.oval(ankle+p(0,.33f,-.385f),p(.54f,1.04f,.295f),carbon,.44f,3);
        r.oval(ankle+p(0,.46f,-.2f),p(.56f,.91f,.367f),pearl,.32f,3,-.13f);
        r.oval(ankle-Y*.5,p(.432f,.19f,.265f),brass,.27f,3);
        for(int j=-1;j<=1;++j) r.foot(ankle+p(0,.33+.67*j,-.68f));
        r.oval(body+p(.78*s,.68f,.05f),p(.91f,.54f,.92f),pearl,.33f,3,-.14f,s*.26,-s*.21);
        V blade=pack+out*.55f;
        for(int j=0;j<3;++j){
            V a=blade+Z*(.54-.47*j);
            V b=a+p(s*(1.25+.45*lock-.16*j),-.13-.32*lock,-.36-.25*j+.59*lock);
            b+=p(s*(.79-.14*j),-.17f,.71-.38*j+.17*s*trim)*fly;
            r.rod(a,b,.42f,.24f,j==1?brass:pearl,.32f,5,Z);
            r.rod(a-Y*.238f,b-Y*.17f,.062f,.08f,r.accent,lum,1,Z);
        }
        pivot(r,head+out*.963f-Y*.13f,out,.381f,brass);
        V shoulder=body+p(1.93*s,-.14*swing,.33f);
        V elbow=shoulder+p(s*(.38+.76*r.air),-.5-1.21*swing+.29*lock+.96*r.climb,-1.97+.61*r.climb+.49*lock);
        elbow+=p(.17*s,-.58+.08*s*trim,.42f)*thrust*(1-lock);
        V wrist=elbow+p(-.34*s,1.33+.34*lock,-1.17+.47*r.air+1.61*lock);
        wrist+=p(.95*s,-1.15f,-.54+.14*s*trim)*fly*(1-lock);
        wrist=mix(wrist,body+p(2.24*s,3.11-2*swing,.19+.5*swing),r.climb);
        r.rod(shoulder,elbow,.475f,.45f,joint,.28f,4);
        r.oval(shoulder,p(.782f,.87f,.812f),pearl,.33f,3,-.06f,0,.23*s);
        pivot(r,shoulder+out*.56f,out,.52f,brass);
        pivot(r,elbow,out,.413f,chrome);
        r.rod(elbow,wrist,.55f,.51f,pearl,.28f,4);
        r.rod(elbow+out*.44f,wrist+out*.4f,.174f,.24f,brass,.29f,3);
        r.oval(wrist,p(.419f,.49f,.41f),carbon,.391f,3);
        for(int j=-1;j<=1;++j)
            r.oval(wrist+p(j*.21,.22f,-.2f),p(.115f,.31f,.224f),chrome,.31f,3);
    }
    // Offset shoulder mount, telescoping barrel and three independently splayed rails.
    V mount=body+p(1.87f,-.94f,.95f);
    V breech=mount+p(0,-.73*recoil,.81+.14*lock);
    r.rod(mount-Z*.54f,breech,.4f,.53f,brass,.31f,4);
    V direction=unit(p(0,1,.31*(1-lock)+.11*recoil-.17*r.climb));
    r.rod(breech-direction*1.18f,breech+direction*1.23f,.74f,.65f,joint,.245f,3);
    for(int j=0;j<4;++j){
        V a=breech+direction*(j*.47-.97);
        r.rod(a-direction*.138f,a+direction*.138f,.746f,.69f,j%2?pearl:brass,.275f,4);
    }
    r.oval(breech-direction*1.17f,p(.45f,.145f,.41f),r.accent,lum,3);
    for(int j=-1;j<=1;++j){
        V a=breech+X*(.39*j)+direction*.72f;
        V d=unit(direction+X*(j*.365*fan));
        r.rod(a,a+d*3.13f,.174f,.334f,carbon,.26f,3);
        r.rod(a+Z*.245f,a+d*2.86f+Z*.245f,.09f,.091f,r.accent,lum,4);
        r.rod(a+d*2.66f,a+d*3.17f,.214f,.383f,brass,.27f,4);
        r.rod(a+d*3.14f,a+d*(3.25+.73*recoil+.42*fan),.149f,.189f,r.accent,lum,1);
    }
}

void kestrel(Rig3& r){
    constexpr V quill{.18f,.14f,.32f}, violet{.352f,.254f,.493f}, ink{.121f,.103f,.174f};
    constexpr V copper{.853f,.365f,.174f}, bone{.93f,.8f,.606f};
    float lum=pulse(r), spin=2*pi*(1-r.alt), slash=wave(r.attack), orbit=wave(r.alt);
    float reach=r.walk*std::cos(r.phase), kick=r.walk*std::sin(r.phase);
    float breathe=std::sin(r.t*2.17f);
    const float fly=r.flight, downbeat=18*r.t+.25f*std::sin(3*r.t);
    const float power=fly*(1-.36f*r.hoverBlend);
    V hip=p(-.3*kick,-.45f,4.47-.26*kick*kick+.12*breathe-.74*r.climb-.41*r.charge);
    hip.z-=.23f*power*std::sin(downbeat-.61f);
    V back=hip+p(.41*kick,.63+r.walk+.81*r.climb+.8*slash,2.82-.91*r.climb-.36*r.walk);
    back+=p(.12*std::sin(4*r.t),1.04f,-.52f)*power;
    V mask=back+p(.18*std::sin(r.t*1.34f),.75+.47*r.walk+.69*r.climb,
                  2.21+.079*breathe-.32*r.climb-.3*r.charge);
    r.rod(hip,back,.98f,.87f,ink,.49f,4);
    r.oval(hip,p(1.31f,.92f,.81f),quill);
    r.oval(back,p(1.54f,1.21f,1.59f),quill,.36f,0,-.4f);
    r.rod(back,mask,.85f,.75,ink,.47f,4);
    r.oval(mask,p(1.04f,1.26f,1.19f),ink,.36f);
    // Profile breaks at the beak, then curls down over the chin.
    r.rod(mask+Y*.55f+Z*.6f,mask+Y*2-Z*.68f,.47f,.51f,brass,.249f,6,X);
    r.rod(mask+Y*.57f-Z*.28f,mask+Y*1.8f-Z*.86f,.31f,.246f,copper,.32f,1);
    for(int i=-1;i<=1;++i){
        V start=mask+p(i*.334,0,.933f);
        V end=mask+p(i*.57,-1.96+.21*std::abs(i),1.56+.34*r.charge-.45*std::abs(i));
        r.rod(start,end,.357f,.29f,i?copper:bone,.34f,5);
        r.rod(start+Z*.22f,end,.073f,.074f,r.accent,lum,1);
    }
    for(float s:{-1.f,1.f}){
        V out=X*s;
        V cheek=mask+p(.59*s,.97f,.15f);
        r.oval(cheek,p(.61f,.32f,.78f),bone,.32f,5,-.25,-s*.53,.34*s);
        r.rod(cheek+p(-s*.42,.41f,-.16f),cheek+p(s*.45,.013f,.33f),.2f,.22f,carbon,.323f,5,Z);
        r.rod(cheek+p(-s*.33,.52f,-.11f),cheek+p(s*.41,.18f,.33f),.092f,.13f,r.accent,lum,5,Z);
        r.rod(cheek+Z*.19f,mask+p(s*1.62,-.6f,1.42f),.431f,.37f,copper,.313f,2,Z);
        for(int i=0;i<3;++i)
            r.rod(mask+p(s*.93,.11f,.47-.39*i),mask+p(s*(1.38+.086*i),-1.45f,.54-.65*i),.37f,.29f,i?quill:brass,.34f,5,Z);
        for(int i=0;i<5;++i){
            V start=mix(hip,back,.19+.2*i)+p(0,.82f,.1f);
            r.rod(start,start+p(s*(.99+.1*i),-.41f,.41f),.342f,.267f,i==1?brass:violet,.39f,5,Z);
        }
        float lift=std::max(s*kick,0.f);
        V toe=p(s*1.19,2.39*s*reach-.41-.73*r.air,.28+lift*1.88+.81*r.air+1.71*r.climb*std::max(0.f,reach*s));
        toe+=p(-.24*s,-.52+.16*s,.71+.21*std::sin(downbeat-.84))*power;
        V heel=toe+p(0,-.71f,.93f), thigh=hip+out*.83f;
        V knee=mix(heel,thigh,.56f)+p(.31*s,1.37+.65*r.air,.28f);
        knee+=p(0,-.42f,.14f)*fly;
        r.rod(thigh,knee,.74f,.81f,quill,.36f,1);
        r.rod(thigh+out*.53f,knee+out*.32f,.32f,.42f,copper,.31f,5);
        r.oval(knee,p(.459f,.53f,.47f),violet,.36f);
        r.rod(knee,heel,.36f,.35f,ink,.37f,4);
        r.rod(knee+out*.2f,heel+out*.2f,.154f,.319f,brass,.32f,1);
        r.rod(heel,toe,.244f,.25,copper,.39f,4);
        for(int i=-1;i<=1;++i){
            V nail=toe+p(.54*i,1.05-.24*std::abs(i),-.268f);
            nail+=p(-.17*i,-.41f,-.25)*fly;
            r.rod(toe-Y*.2f,nail,.158f,.16f,bone,.31f,2,-X);
            r.foot(nail);
        }
        V shoulder=back+p(1.61*s,.081f,.48f);
        V elbow=shoulder+p(s*(.42+.98*orbit+.81*r.air),-.46-1.46*s*reach+.53*r.climb,-1.72+.92*r.climb+.6*orbit);
        elbow+=p(.32*s,.38f,-.14f)*power*(1-orbit);
        V hand=elbow+p(-s*.28,1.31f,-1.5+1.47*r.charge);
        hand+=p(.44*s,.36f,.57f)*fly;
        hand=mix(hand,back+p(s*2.07,3.31-2.7*s*reach,.21+.45*s*kick),r.climb);
        hand=mix(hand,back+p(s*.82,4.05f,.28f),s>0?slash:0);
        hand=mix(hand,back+p(s*3.51,1.33f,.31f),orbit);
        r.rod(shoulder,elbow,.506f,.463f,quill,.42f,1);
        r.oval(shoulder,p(.747f,.713f,.688f),brass,.29f);
        r.rod(elbow,hand,.437f,.47f,ink,.36f,4);
        r.rod(elbow+out*.26f,hand+out*.33f,.281f,.414f,violet,.33f,5);
        r.oval(hand,p(.381f,.44f,.463f),carbon,.36f);
        pivot(r,hand+out*.31f,out,.46f,copper);
        // Crescent disc leaves the wrist and orbits with its counterweight.
        V radial=p(s*std::cos(spin),s*std::sin(spin),0);
        V bind=mix(hand+out*.78f,hip+radial*5+Z*(1.41+.74*std::sin(spin*2)),std::min(1.f,orbit*2));
        V normal=unit(mix(out,Z,std::min(1.f,orbit*2)));
        V along=unit(mix(Y,cross(Z,radial)*s,std::min(1.f,orbit*2)));
        V side=unit(cross(normal,along),X);
        r.rod(bind-normal*.133f,bind+normal*.133f,.55f,.55f,brass,.244f,4);
        for(float k:{-1.f,1.f}){
            V tip=bind+along*(k*1.57)+side*(.87*k);
            r.rod(bind,tip,.102f,.39f,chrome,.232f,6,normal*k);
            r.rod(bind+normal*.086f,tip+normal*.061f,.056f,.136f,r.accent,lum,6,normal*k);
        }
        // Overlapping flight feathers open in sequence, then close into a cloak.
        V root=shoulder-Y*.72f;
        for(int i=0;i<7;++i){
            float u=i/6.f;
            float liftWing=clamp(.15*r.walk+.39*r.charge+.82*r.air+.69*orbit+.23*slash+.04*breathe,0,1);
            float a=.045+.37*u+liftWing*(.51+1.09*u);
            float d=5.83-1.33*u+.21*std::sin(3*r.t+i*.48);
            V start=root+p(s*(1.62*u-1.42),-.58+.28*u,.24*u);
            V tip=start+p(s*d*std::sin(a),-1.34-.71*r.walk-.39*std::sin(r.t*3+i*.33),-d*std::cos(a));
            // Unfurl the cloak into a swept fan. Primaries have extra
            // span and pitch lag, folding back during the recovery stroke.
            float phase=downbeat-.53f*u;
            float bend=.18f+(1.1f*u-.69f)+(.61f-.21f*r.hoverBlend)*std::sin(phase);
            float fold=std::max(0.f,std::cos(phase))*(1-.35f*r.hoverBlend);
            float span=3.87f+1.58f*u-.63f*fold;
            V fan=p(s*span*std::cos(bend),-3.12+2.24*u-.91*fold,span*std::sin(bend));
            fan+=p(s*.5*orbit,.31*slash,.48*r.charge);
            tip=mix(tip,start+fan,fly);
            tip.z=std::max(.34f,tip.z);
            r.rod(start,tip,.56f,.187f,i%2?quill:ink,.371f,5,unit(cross(Y,tip-start)));
            r.rod(mix(start,tip,.66f)-Y*.09f,tip-Y*.05f,.314f,.104f,i%2?copper:violet,.33f,5,unit(cross(Y,tip-start)));
            r.rod(start-Y*.23f,mix(start,tip,.84f)-Y*.16f,.057f,.058f,r.accent,lum,1);
            r.rod(start+Z*.44f-Y*.11f,mix(start,tip,.44f)-Y*.33f,.486f,.284f,i%3? violet:brass,.336f,5,unit(cross(Y,tip-start)));
        }
    }
}

void quarry(Rig3& r){
    constexpr V navy{.085f,.176f,.315f}, paint{.993f,.681f,.094f}, stripe{.94f,.472f,.063f};
    const float lum=pulse(r);
    const float fly=r.flight, thrust=fly*(1-.57f*r.hoverBlend);
    const float servo=std::sin(6*r.t);
    float drill=wave(r.attack), strike=wave(r.alt);
    float sway=r.walk*std::sin(r.phase*2), roll=r.walk*std::cos(r.phase*2);
    float damp=.057*std::sin(r.t*5.4);
    V base=p(.069*sway,0,3.73+.089*roll+.11*r.air-.37*strike);
    V cab=base+p(-.26*drill,.21+.31*r.walk+.76*drill+1.21*r.climb+.66*strike,
                 2.66+damp-.64*r.climb-.58*r.charge-1.24*strike);
    cab+=p(.14*servo,.32f,.16*std::cos(6*r.t))*thrust;
    r.flightMount=cab;
    V head=cab+p(0,.47f,.12*roll+2.81-.25*r.climb);
    r.oval(base,p(2.09f,1.54f,.83f),navy,.42f,3);
    r.rod(base,cab,1.46f,1.24f,joint,.34f,4);
    r.oval(mix(base,cab,.37f),p(1.65f,1.45f,.273f),stripe,.35f,3);
    r.oval(cab,p(2.3f,1.84f,1.88f),navy,.36f,3);
    r.oval(cab+Y*1.19f,p(2.04f,.93f,1.3f),paint,.338f,3,.19f);
    r.oval(cab+Y*2.067f,p(.84f,.13f,.93f),carbon,.31f,3,.19f);
    r.oval(cab-Y*1.67f,p(1.62f,.63f,1.56f),paint,.33f,3);
    r.oval(cab-Y*2.214f,p(1.27f,.24f,1.26f),carbon,.39f,3);
    for(int i=-2;i<=2;++i){
        r.oval(cab+p(0,2.21-.067*i,.323*i),p(.718f,.093f,.07f),chrome,.26f,3);
        r.oval(cab+p(0,-2.443f,.42*i),p(1.11f,.12f,.125),i==2?r.accent:joint,i==2?lum:.322,3,.21f);
    }
    // Low panoramic canopy with a floating work lamp and a protective overhang.
    r.rod(cab,head,.85f,.83f,joint,.31f,4);
    r.oval(head,p(1.48f,1.28f,1.09f),paint,.314f,3);
    r.oval(head+Y*.42f,p(1.522f,1.14f,.679f),carbon,.18f,3);
    r.oval(head+Y*.51f,p(1.551f,1.14f,.302f),r.accent,lum,3);
    r.oval(head+p(0,.21f,.84f),p(1.66f,1.54f,.347f),stripe,.31f,3,-.13f);
    r.oval(head-Z*.14f-Y*1.177f,p(.93f,.26f,.35f),navy,.31f,3);
    r.oval(head-Z*.14f-Y*1.433f,p(.68f,.071f,.125),r.accent,lum,3);
    for(float s:{-1.f,1.f}){
        V out=X*s;
        V track=p(1.658*s,-.14*sway*s-.45*r.air,1.315+.69*r.air+.48*r.climb*std::max(0.f,s*sway));
        // Retract the track assemblies and level the cab by differential
        // extension of the independent hydraulic struts.
        track+=p(s*.49,-.49f,.32+.14*s*servo)*fly;
        V spring=base+out*1.158f;
        r.rod(spring,track,.58f,.54f,chrome,.26f,4);
        r.rod(spring,mix(spring,track,.69f),.737f,.734f,stripe,.311f,4);
        r.oval(track,p(.896f,2.27f,1.121f),carbon,.55f,3);
        r.oval(track+out*.78f,p(.218f,2.14f,.884f),navy,.34f,3);
        for(int j=-1;j<=1;++j){
            V bearing=track+p(s*.89,j*1.26,j?.12:-.33);
            pivot(r,bearing,out,j?.69:.48,paint);
            r.foot(track+p(0,j*1.19,-1.314f));
        }
        // Parameterize the two straights and semicircular ends by arc length.
        constexpr float radius=1.152f, half=2.34f+pi*radius;
        for(int i=0;i<22;++i){
            float u=std::fmod(i+r.phase*(22/(2*pi)),22.f)*half/11;
            float a=u<half?0:pi;
            u=std::fmod(u,half);
            float b=std::max(0.f,(u-2.34f)/radius);
            V offset=p(0,std::min(u,2.34f)-1.17+radius*std::sin(b),radius*std::cos(b));
            r.oval(track+rotate(offset,X,-a),p(1.07f,.26f,.162f),i%5?joint:chrome,.46f,3,-a-b);
        }
        r.oval(track+Z*1.53f,p(1.13f,2.26f,.302f),paint,.322f,3);
        r.oval(track+p(0,-2.12f,1.49f),p(.79f,.214f,.216f),carbon,.35f,3);
        for(int i=-1;i<=1;++i)
            r.oval(track+p(.476*i,-2.318f,1.495f),p(.136f,.045f,.165f),stripe,.34f,3,0,0,-.42f);
        // Exhaust manifolds beneath the guard rails.
        V stack=cab+p(1.87*s,-1.47f,1.65f);
        r.rod(stack-Z*2.37f,stack+Z*1.62f,.391f,.356f,chrome,.251f,4);
        r.rod(stack-Z*2.21f,stack+Z*.42f,.46f,.451f,navy,.353f,4);
        for(int i=0;i<3;++i){
            V vent=stack+Z*(.78+.29*i);
            r.rod(vent,vent+Z*.153f,.442f,.438f,carbon,.37f,4);
        }
        r.rod(stack+Z*1.53f,stack+Z*1.688f,.298f,.286f,carbon,.41f,4);
        r.oval(cab+p(s*1.471,2.01f,.45f),p(.389f,.239f,.29f),r.accent,lum,3);
        r.oval(head+p(s*1.11,-.73f,1.19f),p(.24f,.243f,.296f),r.accent,lum,4);
        V shoulder=cab+p(s*2.41,.047f,.693f);
        float extend=s>0?drill:0;
        V elbow=shoulder+p(s*(.81+.39*r.air),-.53-.32*s*sway+1.68*extend+.57*r.climb,
                              -1.83+.38*r.air+.68*r.charge+1.44*extend-.12*strike);
        float brace=fly*(1-extend)*(1-strike)*(1-r.charge);
        elbow+=p(.38*s,.42f,.58+.17*s*servo)*brace;
        V fist=elbow+p(-.025*s,1.85+.29*r.air+.45*r.charge+1.97*extend,-.71+.71*r.charge+.95*extend);
        fist+=p(-.84*s,-.41f,1.39f)*brace;
        fist=mix(fist,cab+p(s*2.91,3.41-1.12*s*sway,-.073f),r.climb*(1-extend));
        fist=mix(fist,p(2.99*s,3.74f,1.24f),strike);
        r.rod(shoulder,elbow,.74f,.73f,navy,.355f,3);
        r.oval(shoulder,p(1.12f,1.41f,1.082f),paint,.344f,3);
        pivot(r,shoulder+out*.862f,out,.73f,chrome);
        for(int i=-1;i<=1;++i)
            r.oval(shoulder+p(.46*i,-1.355f,.03f),p(.129f,.103f,.52f),carbon,.36f,3,0,0,-.45*s);
        pivot(r,elbow,out,.745f,paint);
        r.rod(elbow,fist,.615f,.645f,chrome,.257f,4);
        r.rod(elbow+out*.445f,mix(elbow,fist,.77f)+out*.52f,.234f,.317f,stripe,.31f,4);
        r.rod(elbow+out*.52f,fist+out*.5,.142f,.142f,chrome,.21f,4);
        V d=unit(mix(Y-Z*.226f,Y,extend)+Z*(.39f*brace)), top=cross(X,d);
        r.rod(fist-d*.86f,fist+d*.82f,1.014f,1.043f,paint,.318f,3);
        r.rod(fist+d*.49f,fist+d*.99f,.91f,.933f,navy,.34f,4);
        if(s>0){
            float theta=r.t*3+6*r.charge-7*pi*r.attack;
            V end=fist+d*(2.63+.97*extend);
            r.rod(fist+d*.69f,end,.738f,.735f,chrome,.223f,1);
            // Conical helix. The teeth follow the screw as the shaft extends.
            for(int i=0;i<19;++i){
                float u=i/19.f,a=theta+u*4*pi;
                V cutter=mix(fist+d*.897f,end,u)+(X*std::cos(a)+top*std::sin(a))*(.765-.66*u);
                r.oval(cutter,p(.233-.102*u,.212f,.234-.102*u),i%3?joint:r.accent,i%3?.29:lum,3,0,0,-a);
            }
        } else {
            for(int j=-1;j<=1;++j){
                V tooth=fist+p(.48*j,.83f,.35f);
                r.rod(tooth,tooth+p(0,.98f,-.81f),.231f,.323f,chrome,.26f,2);
                r.rod(tooth-Z*.95f,tooth+p(0,.85f,-.62+.29*r.charge),.214f,.236f,joint,.287f,1);
            }
        }
    }
}
} // namespace

void mechs(Rig3& r,int model){
    switch(model){
        case 1: relay(r); break;
        case 3: kestrel(r); break;
        case 5: quarry(r); break;
    }
}
