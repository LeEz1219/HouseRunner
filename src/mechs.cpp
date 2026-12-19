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
    r.rod(a-axis*(size*.7f),a+axis*(size*.73f),size,size,carbon,.36,4,Z);
    r.rod(a+axis*(size*.61f),a+axis*(size*.92f),size*.78f,size*.78f,rim,.28,4,Z);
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
    body+=p(.093*trim,.54,-.089)*thrust;
    r.flightMount=body;
    V head=body+p(-.21*lock,.14+.87*r.climb,2.25-.38*r.climb+.075*std::cos(3*r.t));
    r.oval(hip,p(1.25,.84,.72),carbon,.36,3);
    r.rod(hip,body,.88,.69,joint,.37,4);
    for(int j=0;j<4;++j){
        V a=mix(hip,body,.16f+.165f*j);
        r.oval(a,p(1.13-.045*j,.87,.24),j?pearl:brass,.32,3,-.1);
        r.oval(a-Y*.86,p(.31,.14,.183),carbon,.36,3);
        r.oval(a-Y*.983,p(.17,.048,.085),r.accent,lum,3);
    }
    r.oval(body,p(1.73,1.03,1.29),carbon,.35,3, -.15);
    r.rod(body,head,.5,.49,brass,.27,4);
    r.oval(head,p(1.06,.98,1.05),pearl,.27,3,.06,tilt);
    r.oval(head+p(0,.28,-.29),p(.82,.94,.83),joint,.29,3,-.25,tilt);
    r.oval(head+p(0,.51,.04),p(1.08,.87,.44),carbon,.16,3,.05,tilt);
    r.oval(head+p(0,.6,.055),p(1.085,.84,.128),r.accent,lum,3,.06,tilt);
    r.oval(head-Y*.94,p(.63,.24,.41),brass,.31,3);
    for(int j=-1;j<=1;++j)
        r.oval(head+p(j*.24,-1.17,.015),p(.057,.036,.2),r.accent,lum,3);
    // Dorsal energy cartridge and fan-shaped ceramic heat vanes.
    V pack=body-Y*1.03;
    r.oval(pack,p(.71,.43,1.27),joint,.32,3);
    r.oval(pack-Y*.4,p(.45,.18,1.03),brass,.32,3);
    r.oval(pack-Y*.56,p(.3,.09,.89),carbon,.28,3);
    for(int j=0;j<6;++j)
        r.oval(pack+p(0,-.644,.66-j*.26),p(.2,.064,.071),r.accent,j<3+3*lock?lum:.38,3);
    for(float s:{-1.f,1.f}){
        V out=X*s;
        float swing=step*s, lift=std::max(0.f,s*roll);
        V thigh=hip+out*.79;
        V ankle=p(s*(1.05+.31*fan),s*2.04*step-.35*s*lock-1.02*r.air,
                  .69+lift*1.44+r.air*(.91+.46*s)+1.37*r.climb*std::max(0.f,-swing));
        // The gun-side knee lifts to brace the barrel. The opposite
        // leg trails the jet stream and straightens in a stationary hover.
        ankle+=p(.21*s,-.57+.65*s+.18*s*trim,.39-.21*s)*thrust;
        V knee=mix(thigh,ankle,.49)+p(.22*s,.54+.65*lift+1.17*r.air+.55*r.climb,.1);
        knee+=p(.19*s,-.84+.31*s,-.28)*fly;
        r.rod(thigh,knee,.63,.65,carbon,.37,4);
        r.rod(thigh+out*.12,mix(thigh,knee,.81),.66,.76,pearl,.32,1);
        r.rod(thigh+out*.68,knee+out*.38,.115,.24,brass,.26,3);
        pivot(r,knee,out,.54,brass);
        r.rod(knee,ankle,.41,.42,joint,.32,4);
        r.rod(mix(knee,ankle,.11)+Y*.1,ankle,.59,.66,pearl,.32,1);
        r.rod(knee-Y*.37,ankle-Y*.31,.17,.19,carbon,.28,4);
        r.rod(knee-Y*.53,mix(knee,ankle,.77)-Y*.5,.079,.056,r.accent,lum,3);
        r.oval(ankle+p(0,.33,-.385),p(.54,1.04,.295),carbon,.44,3);
        r.oval(ankle+p(0,.46,-.2),p(.56,.91,.367),pearl,.32,3,-.13);
        r.oval(ankle-Y*.5,p(.432,.19,.265),brass,.27,3);
        for(int j=-1;j<=1;++j) r.foot(ankle+p(0,.33+.67*j,-.68));
        r.oval(body+p(.78*s,.68,.05),p(.91,.54,.92),pearl,.33,3,-.14,s*.26,-s*.21);
        V blade=pack+out*.55;
        for(int j=0;j<3;++j){
            V a=blade+Z*(.54-.47*j);
            V b=a+p(s*(1.25+.45*lock-.16*j),-.13-.32*lock,-.36-.25*j+.59*lock);
            b+=p(s*(.79-.14*j),-.17,.71-.38*j+.17*s*trim)*fly;
            r.rod(a,b,.42,.24,j==1?brass:pearl,.32,5,Z);
            r.rod(a-Y*.238,b-Y*.17,.062,.08,r.accent,lum,1,Z);
        }
        pivot(r,head+out*.963-Y*.13,out,.381,brass);
        V shoulder=body+p(1.93*s,-.14*swing,.33);
        V elbow=shoulder+p(s*(.38+.76*r.air),-.5-1.21*swing+.29*lock+.96*r.climb,-1.97+.61*r.climb+.49*lock);
        elbow+=p(.17*s,-.58+.08*s*trim,.42)*thrust*(1-lock);
        V wrist=elbow+p(-.34*s,1.33+.34*lock,-1.17+.47*r.air+1.61*lock);
        wrist+=p(.95*s,-1.15,-.54+.14*s*trim)*fly*(1-lock);
        wrist=mix(wrist,body+p(2.24*s,3.11-2*swing,.19+.5*swing),r.climb);
        r.rod(shoulder,elbow,.475,.45,joint,.28,4);
        r.oval(shoulder,p(.782,.87,.812),pearl,.33,3,-.06,0,.23*s);
        pivot(r,shoulder+out*.56,out,.52,brass);
        pivot(r,elbow,out,.413,chrome);
        r.rod(elbow,wrist,.55,.51,pearl,.28,4);
        r.rod(elbow+out*.44,wrist+out*.4,.174,.24,brass,.29,3);
        r.oval(wrist,p(.419,.49,.41),carbon,.391,3);
        for(int j=-1;j<=1;++j)
            r.oval(wrist+p(j*.21,.22,-.2),p(.115,.31,.224),chrome,.31,3);
    }
    // Offset shoulder mount, telescoping barrel and three independently splayed rails.
    V mount=body+p(1.87,-.94,.95);
    V breech=mount+p(0,-.73*recoil,.81+.14*lock);
    r.rod(mount-Z*.54,breech,.4,.53,brass,.31,4);
    V direction=unit(p(0,1,.31*(1-lock)+.11*recoil-.17*r.climb));
    r.rod(breech-direction*1.18,breech+direction*1.23,.74,.65,joint,.245,3);
    for(int j=0;j<4;++j){
        V a=breech+direction*(j*.47-.97);
        r.rod(a-direction*.138,a+direction*.138,.746,.69,j%2?pearl:brass,.275,4);
    }
    r.oval(breech-direction*1.17,p(.45,.145,.41),r.accent,lum,3);
    for(int j=-1;j<=1;++j){
        V a=breech+X*(.39*j)+direction*.72;
        V d=unit(direction+X*(j*.365*fan));
        r.rod(a,a+d*3.13,.174,.334,carbon,.26,3);
        r.rod(a+Z*.245,a+d*2.86+Z*.245,.09,.091,r.accent,lum,4);
        r.rod(a+d*2.66,a+d*3.17,.214,.383,brass,.27,4);
        r.rod(a+d*3.14,a+d*(3.25+.73*recoil+.42*fan),.149,.189,r.accent,lum,1);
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
    V hip=p(-.3*kick,-.45,4.47-.26*kick*kick+.12*breathe-.74*r.climb-.41*r.charge);
    hip.z-=.23f*power*std::sin(downbeat-.61f);
    V back=hip+p(.41*kick,.63+r.walk+.81*r.climb+.8*slash,2.82-.91*r.climb-.36*r.walk);
    back+=p(.12*std::sin(4*r.t),1.04,-.52)*power;
    V mask=back+p(.18*std::sin(r.t*1.34f),.75+.47*r.walk+.69*r.climb,
                  2.21+.079*breathe-.32*r.climb-.3*r.charge);
    r.rod(hip,back,.98,.87,ink,.49,4);
    r.oval(hip,p(1.31,.92,.81),quill);
    r.oval(back,p(1.54,1.21,1.59),quill,.36,0,-.4);
    r.rod(back,mask,.85,.75,ink,.47,4);
    r.oval(mask,p(1.04,1.26,1.19),ink,.36);
    // Profile breaks at the beak, then curls down over the chin.
    r.rod(mask+Y*.55+Z*.6,mask+Y*2-Z*.68,.47,.51,brass,.249,6,X);
    r.rod(mask+Y*.57-Z*.28,mask+Y*1.8-Z*.86,.31,.246,copper,.32,1);
    for(int i=-1;i<=1;++i){
        V start=mask+p(i*.334,0,.933);
        V end=mask+p(i*.57,-1.96+.21*std::abs(i),1.56+.34*r.charge-.45*std::abs(i));
        r.rod(start,end,.357,.29,i?copper:bone,.34,5);
        r.rod(start+Z*.22,end,.073,.074,r.accent,lum,1);
    }
    for(float s:{-1.f,1.f}){
        V out=X*s;
        V cheek=mask+p(.59*s,.97,.15);
        r.oval(cheek,p(.61,.32,.78),bone,.32,5,-.25,-s*.53,.34*s);
        r.rod(cheek+p(-s*.42,.41,-.16),cheek+p(s*.45,.013,.33),.2,.22,carbon,.323,5,Z);
        r.rod(cheek+p(-s*.33,.52,-.11),cheek+p(s*.41,.18,.33),.092,.13,r.accent,lum,5,Z);
        r.rod(cheek+Z*.19,mask+p(s*1.62,-.6,1.42),.431,.37,copper,.313,2,Z);
        for(int i=0;i<3;++i)
            r.rod(mask+p(s*.93,.11,.47-.39*i),mask+p(s*(1.38+.086*i),-1.45,.54-.65*i),.37,.29,i?quill:brass,.34,5,Z);
        for(int i=0;i<5;++i){
            V start=mix(hip,back,.19+.2*i)+p(0,.82,.1);
            r.rod(start,start+p(s*(.99+.1*i),-.41,.41),.342,.267,i==1?brass:violet,.39,5,Z);
        }
        float lift=std::max(s*kick,0.f);
        V toe=p(s*1.19,2.39*s*reach-.41-.73*r.air,.28+lift*1.88+.81*r.air+1.71*r.climb*std::max(0.f,reach*s));
        toe+=p(-.24*s,-.52+.16*s,.71+.21*std::sin(downbeat-.84))*power;
        V heel=toe+p(0,-.71,.93), thigh=hip+out*.83;
        V knee=mix(heel,thigh,.56)+p(.31*s,1.37+.65*r.air,.28);
        knee+=p(0,-.42,.14)*fly;
        r.rod(thigh,knee,.74,.81,quill,.36,1);
        r.rod(thigh+out*.53,knee+out*.32,.32,.42,copper,.31,5);
        r.oval(knee,p(.459,.53,.47),violet,.36);
        r.rod(knee,heel,.36,.35,ink,.37,4);
        r.rod(knee+out*.2,heel+out*.2,.154,.319,brass,.32,1);
        r.rod(heel,toe,.244,.25,copper,.39,4);
        for(int i=-1;i<=1;++i){
            V nail=toe+p(.54*i,1.05-.24*std::abs(i),-.268);
            nail+=p(-.17*i,-.41,-.25)*fly;
            r.rod(toe-Y*.2,nail,.158,.16,bone,.31,2,-X);
            r.foot(nail);
        }
        V shoulder=back+p(1.61*s,.081,.48);
        V elbow=shoulder+p(s*(.42+.98*orbit+.81*r.air),-.46-1.46*s*reach+.53*r.climb,-1.72+.92*r.climb+.6*orbit);
        elbow+=p(.32*s,.38,-.14)*power*(1-orbit);
        V hand=elbow+p(-s*.28,1.31,-1.5+1.47*r.charge);
        hand+=p(.44*s,.36,.57)*fly;
        hand=mix(hand,back+p(s*2.07,3.31-2.7*s*reach,.21+.45*s*kick),r.climb);
        hand=mix(hand,back+p(s*.82,4.05,.28),s>0?slash:0);
        hand=mix(hand,back+p(s*3.51,1.33,.31),orbit);
        r.rod(shoulder,elbow,.506,.463,quill,.42,1);
        r.oval(shoulder,p(.747,.713,.688),brass,.29);
        r.rod(elbow,hand,.437,.47,ink,.36,4);
        r.rod(elbow+out*.26,hand+out*.33,.281,.414,violet,.33,5);
        r.oval(hand,p(.381,.44,.463),carbon,.36);
        pivot(r,hand+out*.31,out,.46,copper);
        // Crescent disc leaves the wrist and orbits with its counterweight.
        V radial=p(s*std::cos(spin),s*std::sin(spin),0);
        V bind=mix(hand+out*.78,hip+radial*5+Z*(1.41+.74*std::sin(spin*2)),std::min(1.f,orbit*2));
        V normal=unit(mix(out,Z,std::min(1.f,orbit*2)));
        V along=unit(mix(Y,cross(Z,radial)*s,std::min(1.f,orbit*2)));
        V side=unit(cross(normal,along),X);
        r.rod(bind-normal*.133,bind+normal*.133,.55,.55,brass,.244,4);
        for(float k:{-1.f,1.f}){
            V tip=bind+along*(k*1.57)+side*(.87*k);
            r.rod(bind,tip,.102,.39,chrome,.232,6,normal*k);
            r.rod(bind+normal*.086,tip+normal*.061,.056,.136,r.accent,lum,6,normal*k);
        }
        // Overlapping flight feathers open in sequence, then close into a cloak.
        V root=shoulder-Y*.72;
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
            r.rod(start,tip,.56,.187,i%2?quill:ink,.371,5,unit(cross(Y,tip-start)));
            r.rod(mix(start,tip,.66)-Y*.09,tip-Y*.05,.314,.104,i%2?copper:violet,.33,5,unit(cross(Y,tip-start)));
            r.rod(start-Y*.23,mix(start,tip,.84)-Y*.16,.057,.058,r.accent,lum,1);
            r.rod(start+Z*.44-Y*.11,mix(start,tip,.44)-Y*.33,.486,.284,i%3? violet:brass,.336,5,unit(cross(Y,tip-start)));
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
    cab+=p(.14*servo,.32,.16*std::cos(6*r.t))*thrust;
    r.flightMount=cab;
    V head=cab+p(0,.47,.12*roll+2.81-.25*r.climb);
    r.oval(base,p(2.09,1.54,.83),navy,.42,3);
    r.rod(base,cab,1.46,1.24,joint,.34,4);
    r.oval(mix(base,cab,.37),p(1.65,1.45,.273),stripe,.35,3);
    r.oval(cab,p(2.3,1.84,1.88),navy,.36,3);
    r.oval(cab+Y*1.19,p(2.04,.93,1.3),paint,.338,3,.19);
    r.oval(cab+Y*2.067,p(.84,.13,.93),carbon,.31,3,.19);
    r.oval(cab-Y*1.67,p(1.62,.63,1.56),paint,.33,3);
    r.oval(cab-Y*2.214,p(1.27,.24,1.26),carbon,.39,3);
    for(int i=-2;i<=2;++i){
        r.oval(cab+p(0,2.21-.067*i,.323*i),p(.718,.093,.07),chrome,.26,3);
        r.oval(cab+p(0,-2.443,.42*i),p(1.11,.12,.125),i==2?r.accent:joint,i==2?lum:.322,3,.21);
    }
    // Low panoramic canopy with a floating work lamp and a protective overhang.
    r.rod(cab,head,.85,.83,joint,.31,4);
    r.oval(head,p(1.48,1.28,1.09),paint,.314,3);
    r.oval(head+Y*.42,p(1.522,1.14,.679),carbon,.18,3);
    r.oval(head+Y*.51,p(1.551,1.14,.302),r.accent,lum,3);
    r.oval(head+p(0,.21,.84),p(1.66,1.54,.347),stripe,.31,3,-.13);
    r.oval(head-Z*.14-Y*1.177,p(.93,.26,.35),navy,.31,3);
    r.oval(head-Z*.14-Y*1.433,p(.68,.071,.125),r.accent,lum,3);
    for(float s:{-1.f,1.f}){
        V out=X*s;
        V track=p(1.658*s,-.14*sway*s-.45*r.air,1.315+.69*r.air+.48*r.climb*std::max(0.f,s*sway));
        // Retract the track assemblies and level the cab by differential
        // extension of the independent hydraulic struts.
        track+=p(s*.49,-.49,.32+.14*s*servo)*fly;
        V spring=base+out*1.158;
        r.rod(spring,track,.58,.54,chrome,.26,4);
        r.rod(spring,mix(spring,track,.69),.737,.734,stripe,.311,4);
        r.oval(track,p(.896,2.27,1.121),carbon,.55,3);
        r.oval(track+out*.78,p(.218,2.14,.884),navy,.34,3);
        for(int j=-1;j<=1;++j){
            V bearing=track+p(s*.89,j*1.26,j?.12:-.33);
            pivot(r,bearing,out,j?.69:.48,paint);
            r.foot(track+p(0,j*1.19,-1.314));
        }
        // Parameterize the two straights and semicircular ends by arc length.
        constexpr float radius=1.152, half=2.34f+pi*radius;
        for(int i=0;i<22;++i){
            float u=std::fmod(i+r.phase*(22/(2*pi)),22.f)*half/11;
            float a=u<half?0:pi;
            u=std::fmod(u,half);
            float b=std::max(0.f,(u-2.34f)/radius);
            V offset=p(0,std::min(u,2.34f)-1.17+radius*std::sin(b),radius*std::cos(b));
            r.oval(track+rotate(offset,X,-a),p(1.07,.26,.162),i%5?joint:chrome,.46,3,-a-b);
        }
        r.oval(track+Z*1.53,p(1.13,2.26,.302),paint,.322,3);
        r.oval(track+p(0,-2.12,1.49),p(.79,.214,.216),carbon,.35,3);
        for(int i=-1;i<=1;++i)
            r.oval(track+p(.476*i,-2.318,1.495),p(.136,.045,.165),stripe,.34,3,0,0,-.42);
        // Exhaust manifolds beneath the guard rails.
        V stack=cab+p(1.87*s,-1.47,1.65);
        r.rod(stack-Z*2.37,stack+Z*1.62,.391,.356,chrome,.251,4);
        r.rod(stack-Z*2.21,stack+Z*.42,.46,.451,navy,.353,4);
        for(int i=0;i<3;++i){
            V vent=stack+Z*(.78+.29*i);
            r.rod(vent,vent+Z*.153,.442,.438,carbon,.37,4);
        }
        r.rod(stack+Z*1.53,stack+Z*1.688,.298,.286,carbon,.41,4);
        r.oval(cab+p(s*1.471,2.01,.45),p(.389,.239,.29),r.accent,lum,3);
        r.oval(head+p(s*1.11,-.73,1.19),p(.24,.243,.296),r.accent,lum,4);
        V shoulder=cab+p(s*2.41,.047,.693);
        float extend=s>0?drill:0;
        V elbow=shoulder+p(s*(.81+.39*r.air),-.53-.32*s*sway+1.68*extend+.57*r.climb,
                              -1.83+.38*r.air+.68*r.charge+1.44*extend-.12*strike);
        float brace=fly*(1-extend)*(1-strike)*(1-r.charge);
        elbow+=p(.38*s,.42,.58+.17*s*servo)*brace;
        V fist=elbow+p(-.025*s,1.85+.29*r.air+.45*r.charge+1.97*extend,-.71+.71*r.charge+.95*extend);
        fist+=p(-.84*s,-.41,1.39)*brace;
        fist=mix(fist,cab+p(s*2.91,3.41-1.12*s*sway,-.073),r.climb*(1-extend));
        fist=mix(fist,p(2.99*s,3.74,1.24),strike);
        r.rod(shoulder,elbow,.74,.73,navy,.355,3);
        r.oval(shoulder,p(1.12,1.41,1.082),paint,.344,3);
        pivot(r,shoulder+out*.862,out,.73,chrome);
        for(int i=-1;i<=1;++i)
            r.oval(shoulder+p(.46*i,-1.355,.03),p(.129,.103,.52),carbon,.36,3,0,0,-.45*s);
        pivot(r,elbow,out,.745,paint);
        r.rod(elbow,fist,.615,.645,chrome,.257,4);
        r.rod(elbow+out*.445,mix(elbow,fist,.77)+out*.52,.234,.317,stripe,.31,4);
        r.rod(elbow+out*.52,fist+out*.5,.142,.142,chrome,.21,4);
        V d=unit(mix(Y-Z*.226,Y,extend)+Z*(.39f*brace)), top=cross(X,d);
        r.rod(fist-d*.86,fist+d*.82,1.014,1.043,paint,.318,3);
        r.rod(fist+d*.49,fist+d*.99,.91,.933,navy,.34,4);
        if(s>0){
            float theta=r.t*3+6*r.charge-7*pi*r.attack;
            V end=fist+d*(2.63+.97*extend);
            r.rod(fist+d*.69,end,.738,.735,chrome,.223,1);
            // Conical helix. The teeth follow the screw as the shaft extends.
            for(int i=0;i<19;++i){
                float u=i/19.f,a=theta+u*4*pi;
                V cutter=mix(fist+d*.897,end,u)+(X*std::cos(a)+top*std::sin(a))*(.765-.66*u);
                r.oval(cutter,p(.233-.102*u,.212,.234-.102*u),i%3?joint:r.accent,i%3?.29:lum,3,0,0,-a);
            }
        } else {
            for(int j=-1;j<=1;++j){
                V tooth=fist+p(.48*j,.83,.35);
                r.rod(tooth,tooth+p(0,.98,-.81),.231,.323,chrome,.26,2);
                r.rod(tooth-Z*.95,tooth+p(0,.85,-.62+.29*r.charge),.214,.236,joint,.287,1);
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
