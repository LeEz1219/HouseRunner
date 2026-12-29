#include "rig.hpp"

namespace {
// Coordinates are local millimetres. +Y is the direction of travel.
// Keeping head ornaments parented to a common frame allows the jaw, ears,
// eyes and horns to follow an independently animated gaze.
constexpr V p(double x,double y,double z){return {float(x),float(y),float(z)};}
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr V ink=p(.025,.024,.056),white=p(.96,.97,.93);
struct Frame {
    V origin;
    float pitch,yaw;
    V operator()(float x,float y,float z) const {
        return origin+rotate(rotate({x,y,z},X,pitch),Z,yaw);
    }
};
float positive(float x){return std::max(0.f,x);}
float square(float x){return x*x;}

// The mantis uses alternating diagonal footfalls on four support legs.
// Its two raptorial forelimbs are free to slash independently.
void mireglass(Rig3& g){
    constexpr V shell=p(.19,.067,.30),chitin=p(.37,.15,.54),hinge=p(.078,.05,.128);
    constexpr V opal=p(.41,.84,.67),acid=p(.60,1,.05),jade=p(.10,.44,.34);
    float t=g.t,cycle=g.phase,run=g.walk,jump=g.air,aim=g.charge,fire=g.attack,slash=g.alt;
    float beat=sinf(3*t), pulse=.5f+.5f*sinf(6*t), glow=1.4f+.16f*pulse+1.8f*aim+fire;
    const float fly=g.flight, buzz=35.f*t+.31f*sinf(4*t);
    const float upstroke=cosf(buzz), breeze=fly*sinf(5.4f*t);
    float skitter=sinf(cycle)*run;
    float bob=.11f*beat-.16f*cosf(2*cycle)*run-.36f*g.climb+.069f*fly*upstroke;
    V hip=p(-.18*skitter,-.5-.43*fly,3.52+bob+.24*jump+.44*fly);
    V chest=p(.12*skitter,1.06+.59*run+.95*g.climb+.65*fire+.35*fly,5.93+bob-.52*jump-.48*slash-.68*g.climb+.31*fly);
    Frame h{chest+p(.09*sinf(1.8*t),.69+.32*run-.34*aim+1.3*fire,2.49+.07*beat-.15*run+.32*aim-.51*fire),
            -.14f+.053f*beat-.26f*fire,.18f*sinf(t*1.34f)*(1-run)*(1-aim)};
    g.oval(hip,p(1.25,1.72,.98),shell,.22f);
    g.rod(hip-Z*.4f,chest+Z*.53f,.86f,.8f,hinge,.29f,4);
    g.oval(chest,p(1.33,1.02,.99),chitin,.29f);
    g.rod(chest,h.origin,.58f,.55f,shell,.25f,4);
    for(int i=0;i<5;i++){
        V q=mix(hip,chest,.15f+i*.18f);
        g.oval(q,p(1.06,.83,.51),shell,.22f,0,-.4f);
        g.oval(q-Y*.76f,p(.52,.15,.19),acid,glow);
    }

    // Retroflexed abdomen with opalescent toxin chambers. A specular
    // highlight, bright liquid core and dark venation suggest glass.
    float curl=clamp((5.12f-g.clearance)/1.76f,0,1);
    V tail=hip+p(.5*sinf(t*2)+.21*breeze,-3.38+.32*jump+1.66*curl,1+.18*beat+.38*aim+1.07*curl-.81*fly);
    g.rod(hip+Y,tail,pulse*.04f+1.34f,1.1f,shell,.28f,4);
    for(int i=0;i<4;i++){
        V q=mix(hip,tail,.18f+i*.21f);
        g.oval(q,p(1.44-.14*i,1,.98-.115*i),chitin,.23f,0,-.24f);
        g.oval(q+Z*(.9f-i*.109f),p(.34,.57,.16),opal,.27f,0,-.27f);
    }
    for(float s:{-1.f,1.f}){
        V sac=tail+p(s*.83,.47,.15);
        float r=.69f+.05f*beat+.11f*aim-.16f*fire;
        g.oval(sac,p(r,1.31,r*1.33),jade,.11f,0,-.3f);
        g.oval(sac+p(.11*s,-.57,.22),p(r*.86,1,r),acid,glow-.13f,0,-.32f);
        g.oval(sac+p(.38*s,-1.34,.51),p(.094,.18,.19),white,1.8f);
        for(int i=-1;i<=1;i++){
            V q=sac+p(.14*s,i*.51-.32,.07);
            g.rod(q+p(-.6*s,-.18,.79),q+p(.63*s,-.03,-.12),.1f,.138f,hinge,.24f,2);
        }
        g.rod(hip+p(1.12*s,.34,.02),tail+p(1.82*s,-.13,1.1),.33f,.56f,jade,.22f,5);
        g.rod(hip+p(1.44*s,.04,.28),tail+p(1.98*s,-.21,1.17),.13f,.31f,opal,.26f,2);

        // Two pairs of wings unfold from the back. The rear pair reverses
        // a quarter cycle later. Pitch changes at the ends of each stroke.
        if(fly>.015f)for(int pair=0;pair<2;++pair){
            const float phase=buzz-pair*1.46f;
            const float sweep=-1.42f+fly*(1.21f-.50f*pair+.085f*sinf(phase));
            const float bank=.34f+fly*(.49f-.10f*g.hoverBlend)*sinf(phase);
            const V root=chest+p(.68*s,-.52-.67*pair,.31-.24*pair);
            const V horizontal=p(s*cosf(sweep),sinf(sweep),0);
            const V span=horizontal*cosf(bank)+Z*sinf(bank);
            const V chord=rotate(cross(Z,horizontal),span,.76f+.4f*cosf(phase));
            const V normal=cross(span,chord);
            const float length=(6.45f-.56f*pair)*fly,width=(.64f+.11f*pair)*fly;
            V tip=root+span*length;
            g.part(mix(root,tip,.52f),span*(length*.5f),chord*width,normal*(.085f*fly),pair?jade:opal,.14f,0);
            g.rod(root,tip,.078f*fly,.09f*fly,shell,.24f,4,chord);
            for(float face:{-1.f,1.f}){
                V hub=mix(root,tip,.23f)+normal*(.073f*face*fly);
                V spot=mix(root,tip,.78f)+normal*(.078f*face*fly);
                for(float d:{-.78f,.78f}){
                    V edge=mix(root,tip,.6f)+chord*(d*width)+normal*(.044f*face*fly);
                    g.rod(hub,edge,.05f*fly,.05f*fly,jade,.17f,1,chord);
                    g.rod(edge,spot,.038f*fly,.038f*fly,shell,.18f,1,chord);
                }
                g.part(spot,span*(.39f*fly),chord*(.17f*fly),normal*(.044f*fly),acid,glow,0);
            }
        }

        for(float which:{-1.f,1.f}){
            float gait=s*which,step=gait*skitter,lift=positive(gait*cosf(cycle))*run;
            V base=hip+p(.66*s,which*1.11,0);
            V knee=base+p(s*(2.4+.4*jump),which*1.32+step*.52,.58+.72*lift);
            V foot=p(s*(3.09+.6*lift-.66*jump),which*2.58+1.35*step-1.61*jump-.62,.19+1.32*lift+1.31*jump);
            knee+=p(-.61*s,-.39,-.72)*fly;
            foot+=p(-.68*s,-.27-.2*which,.67+.19*sinf(5*t+s*which))*fly;
            V wrist=foot+p(.24*s,-.38,.67);
            g.rod(base,knee,.48f,.44f,shell,.28f,4,Z);
            g.rod(base+Z*.25f,knee+p(s*.51,0,.09),.25f,.36f,jade,.23f,1,Z);
            g.oval(knee,p(.35,.35,.4),hinge);
            g.oval(knee+X*(s*.25f),p(.16,.16,.23),acid,glow);
            g.rod(knee,wrist,.29f,.23f,chitin,.3f,1);
            g.rod(knee+p(s*.05,0,-.38),wrist+p(.1*s,0,.35),.14f,.28f,jade,.25f,5);
            g.rod(wrist,foot,.16f,.21f,hinge,.32f,4);
            g.rod(foot-Y*.19f,foot+Y*.61f-Z*.17f,.17f,.14f,opal,.34f,1);
            g.foot(foot);
        }

        // Wide defensive guard folds in towards a narrow X on the secondary strike.
        float swing=slash*slash*(3-2*slash);
        V shoulder=chest+p(s,0,.15);
        V elbow=shoulder+p(s*(1.43+.44*aim),-.73-.58*run+3.4*swing,-1.18+.61*jump+.19*beat);
        V claw=chest+p(s*(3.27+.66*aim-.95*swing+.125*beat),1.46+3.12*swing,1.69+.19*s*skitter+.82*jump-.37*fire);
        elbow+=p(-s*.34,1.38,-.56)*fly*(1-swing);
        claw+=p(-s*.36,.45,-1.02+.15*sinf(6*t+s))*fly*(1-swing);
        V tip=claw+p(s*(-.97-2.7*swing),2.21-1.87*swing,-3.86+.67*aim);
        g.rod(shoulder,elbow,.4f,.46f,shell,.26f,4);
        g.oval(elbow,p(.47,.53,.52),hinge);
        g.rod(elbow,claw,.63f,.64f,chitin,.24f,4);
        g.rod(elbow+p(s*.46,0,0),claw+p(s*.51,.09,0),.24f,.36f,opal,.21f,5);
        for(int i=0;i<4;i++){
            V q=mix(elbow,claw,.27f+.17f*i);
            g.rod(q,q+p(.47*s,-.9,.34),.14f,.26f,(i%2)?acid:jade,(i%2)?glow:.22f,2);
        }
        g.oval(claw,p(.52,.51,.56),jade,.23f);
        g.rod(claw,tip,.31f,.89f,opal,.16f,6,-X);
        g.rod(claw+Y*.36f,tip+Y*.06f,.27f,.71f,acid,glow,6,-X);
        for(int i=1;i<6;i++){
            float u=i*.125f;
            V q=mix(claw,tip,u)+Y*(2.2f*u*(1-u));
            g.rod(q,q+p(0,-.67*(1-u),-.32),.12f,.16f,shell,.19f,1);
        }
    }
    // Multi-lens eyes and paired prehensile antennae.
    g.oval(h.origin,p(1.57,1.04,.95),shell,.18f);
    g.rod(h(0,.39f,.91f),h(0,1.46f,-.84f),.87f,.42f,jade,.19f,1);
    g.oval(h(0,1.14f,-.61f),p(.4,.32,.21+.26*fire),acid,glow+fire);
    for(float s:{-1.f,1.f}){
        V eye=h(1.36*s,.39f,.25);
        g.oval(eye,p(.71,.85,.81),hinge,.14f);
        g.oval(eye+p(s*.06,.18,.01),p(.61,.8,.72),acid,glow-.12f);
        g.oval(eye+p(s*.23,.93,.09),p(.14,.106,.31),ink,.1f);
        g.oval(eye+p(s*.03,.87,.32),p(.1,.13,.13),white,1.51f);
        g.rod(h(s*.18,.23f,.69f),h(s*2.17,-.93f,.81f),.29f,.59f,chitin,.27f,5,Y);
        g.rod(h(s*1.63,-.63f,.63f),h(s*.21,-1.09f,.11f),.14f,.11f,opal,.19f,5,Z);
        for(int j=0;j<3;j++)
            g.oval(h(s*(.45+.29*j),-1.02+.126*j,-.13+.092*j),p(.093,.118,.071),acid,glow);
        g.rod(h(.95*s,.66f,-.19f),h(s*(.27+.57*fire),1.69f,-1.34f),.28f,.35f,opal,.29f,2);
        V root=h(.68*s,.13f,.78f),joint=h(1.16*s,-.28f,1.99+.08*beat);
        V tip=h(s*(2.16+.39*sinf(t*2+s)),-1.32+.78*aim,2.88+.32*sinf(t*3+s)-.77*fire);
        tip+=p(.22*s*sinf(9*t),-.68,-.39)*fly;
        g.rod(root,joint,.094f,.1f,chitin,.23f,4);
        g.rod(joint,tip,.074f,.075f,jade,.23f,4);
        g.oval(tip,p(.136,.13,.24),acid,glow);
    }
}

// A copper wyvern. Primaries pivot as a fan at the carpus, coverts follow
// the elbow, and the tip of each primary lags behind the wrist on a beat.
void solwing(Rig3& g){
    constexpr V bronze=p(.56,.177,.074),copper=p(.91,.36,.1),wine=p(.32,.057,.086);
    constexpr V coal=p(.157,.043,.061),cream=p(1,.83,.54),gold=p(1,.62,.14);
    constexpr V heat=p(1,.265,.039),coalFire=p(1,.055,.012);
    float t=g.t,run=g.walk,aim=g.charge,jump=g.air,spit=g.attack,gust=g.alt;
    float breath=sinf(2.67f*t),step=sinf(g.phase)*run,stride=cosf(g.phase)*run;
    const float fly=g.flight, stroke=14*t+.17f*sinf(t*3.5f);
    const float liftPower=.69f-.18f*g.hoverBlend;
    float heave=.17f*breath+.28f*run*cosf(g.phase*2)-.24f*fly*sinf(stroke-.52f);
    float furnace=1.45f+.25f*sinf(4*t)+2*aim+2*spit;
    V hip=p(.17*step,-.63,3.92+heave*.62-.38*gust);
    V chest=p(-.19*step,.39+.7*run+.56*g.climb,6.02+heave-.49*run-.46*g.climb-.8*gust);
    V nape=chest+p(0,.12+.71*spit-.21*aim+.75*fly,1.92+.34*aim-.41*spit-.3*fly);
    Frame h{nape+p(.17*sinf(2*t),.99+.73*spit,1.25+.14*breath-.49*spit),
            -.11f+.06f*breath+.19f*aim+.19f*spit,.14f*sinf(1.32f*t)*(1-aim-spit)};
    g.oval(hip,p(1.61,1.85,1.53),wine,.46f);
    g.rod(hip-Z,chest+Z,1.74f,1.53f,bronze,.44f,4);
    g.oval(chest,p(2.09,1.61,1.37),bronze,.32f);
    g.rod(chest-Y*.24f,nape+Z*.95f,1.19f,1.15f,wine,.33f,4);
    g.rod(nape-Z*.8f,h.origin,.98f,1,bronze,.33f,4);
    for(int i=0;i<7;i++){
        V b=i<4?mix(hip,chest,.25f*i):mix(chest,nape,.35f*(i-4));
        float u=(i-3)*.13f,throat=i>=5?.21f*aim:0;
        g.oval(b+p(0,1.31-square(u)*2+throat,.04),p(1.08-2*square(u),.53+throat,.54),
               (i>=5&&aim>.35f)?heat:cream,(i>=5&&aim>.35f)?furnace:.46f,0,-.31f);
        g.rod(b-Y*.72f,b+p(0,-2.21+.24*sinf(i),.93),.26f,.65f,i%2?wine:copper,.38f,2);
    }

    // Curl the rudder around the hip when backed up against furniture.
    float curl=clamp((9-g.clearance)/5.5f,0,1);
    V prev=hip-Y*.7f;
    for(int i=1;i<=11;i++){
        float u=i/11.f;
        V next=hip+p((1.64*sin(2.75*t-3.1*u)+1.38*step)*u+3.55*curl*u*u,
                     -.7-7.33*u+5.34*curl*u*u, -2.53*sin(2.45*u)+(.41*breath+jump+.93*curl)*u);
        next.z+=fly*u*(.98f+.53f*sinf(stroke-3.2f*u));
        float a=1.19f-.97f*u;
        g.rod(prev+(prev-next)*.49f,next+(next-prev)*.43f,a,a,i%2?bronze:wine,.41f,4);
        g.rod(prev+Z*(a*.67f),next+p(0,-.72,a*1.78+.22),.16f,.24f,i%2?gold:heat,i%2?.38f:furnace,2);
        prev=next;
    }
    for(int i=-2;i<=2;i++){
        V tip=prev+p(.54*i+curl*1.56,-(2.21-.23*abs(i))*(1-curl),1.36-.52*abs(i)+.22*sin(6*t+i));
        g.rod(prev+Y*.5f,tip,.39f,.34f,i==0?cream:i%2?heat:copper,i%2?furnace:.32f,2);
    }

    float spread=clamp(jump+.41f*aim+1.54f*gust,0,1);
    float beat=jump*sinf(12*t)*(1-fly)+gust*cosf(gust*7.1f);
    for(float s:{-1.f,1.f}){
        float lift=positive(s*stride);
        V leg=hip+p(1.11*s,.03,.43);
        V knee=leg+p(.52*s,1.56+.65*s*step,.74*lift-1.97+.74*jump);
        V foot=p(1.46*s,.21+1.76*s*step-1.36*jump,.32+1.4*lift+1.46*jump);
        knee+=p(.28*s,-.64,.24)*fly;
        foot+=p(.28*s,-.71+.37*g.hoverBlend,.57+.13*sinf(stroke-.82))*fly;
        V ankle=foot+p(.14*s,-.85,.79-.38*lift);
        g.rod(leg+Z*.59f,knee-Z*.56f,1.02f,1.25f,bronze,.48f,5);
        g.oval(knee,p(.72,.81,.79),copper,.44f);
        g.rod(knee,ankle,.53f,.58f,wine,.38f,4);
        g.rod(ankle+Z*.2f,foot,.44f,.49f,coal,.41f,4);
        g.oval(foot,p(.63,.92,.33),coal,.36f);
        for(int i=-1;i<2;i++){
            V q=foot+p(i*.56,1.01-.17*abs(i),-.06);
            g.rod(foot+X*(.23f*i),q,.28f,.29f,bronze,.49f,4);
            g.rod(q-Y*.23f,q+p(i*.15,.51,-.24),.17f,.17f,cream,.27f,2,-X);
        }
        g.foot(foot);

        V root=chest+p(s*1.33,0,.14);
        V elbow=root+p(s*(1.16+.83*spread),-1.37+.58*spread,.99+.41*beat);
        V wrist=elbow+p(s*(.74+1.73*spread),.76+1.12*gust,1.75+.25*breath+1.36*beat-1.49*spread);
        // Lift from the shoulder first. The wrist trails the elbow and
        // folds on recovery. Later offsets keep the primary quills flexible.
        const float drive=fly*(1-.68f*gust);
        const float arm=.21f+.82f*liftPower*sinf(stroke);
        const float hand=.12f+liftPower*sinf(stroke-.47f);
        const float fold=.74f*positive(cosf(stroke));
        const V poweredElbow=root+p(s*2.12*cosf(arm),-.88-.24*fold,2.12*sinf(arm));
        const V poweredWrist=poweredElbow+p(s*(2.39-.43*fold)*cosf(hand),.79+fold,2.39*sinf(hand));
        elbow=mix(elbow,poweredElbow,drive);
        wrist=mix(wrist,poweredWrist,drive);
        g.rod(root,elbow,.58f,.71f,wine,.41f,4,Z);
        g.rod(elbow,wrist,.47f,.42f,copper,.39f,4,Y);
        g.oval(wrist,p(.48,.55,.49),gold,.35f);
        g.rod(wrist,wrist+p(s*.65,.39,1.54),.29f,.37f,cream,.33f,2);
        for(int i=0;i<=10;i++){
            float u=i*.1f;
            V start=mix(wrist,root,.94f*u*u);
            V end=chest+p(s*(5.67-3.88*u+spread*(4.65-4*u)),
                          -2.4-2.29*u+spread*(1.29-u)+gust*2.34,
                          3.82-7.08*u+.24*breath+spread*(-2.43+4.24*u)+(3.06-2.05*u)*beat);
            const float bend=.08f+liftPower*sinf(stroke-.94f-.47f*u);
            const float length=4.63f-3.82f*u;
            V fan=mix(poweredWrist,root,.94f*u*u);
            fan+=p(s*length*cosf(bend),-1.04-3.34*u-fold*1.13,length*sinf(bend)-1.38*u);
            end=mix(end,fan,drive);
            V shade=mix(wine,heat,1-u*.78f);
            g.rod(start,end,.56f,.186f,shade,.41f,5,X);
            V vein=mix(start,end,.42f)-Y*.13f;
            g.rod(vein,end-Y*.15f,.24f,.094f,i%2?heat:gold,i%2?furnace:.37f,2);
            g.rod(start+Y*.13f,mix(start,end,.62f)+Y*.25f,.44f,.19f,i%2?copper:bronze,.29f,5);
            if(i%2==0)g.rod(start-Y*.13f,mix(start,end,.62f)-Y*.27f,.41f,.21f,copper,.33f,5);
        }
    }

    g.oval(h.origin,p(1.3,1.39,1.03),bronze,.42f,0,h.pitch,h.yaw);
    g.rod(h(0,.06f,.26f),h(0,2.35f,-.26f),.93f,.63f,copper,.39f,4);
    float gape=.06f+.28f*aim+1.02f*spit;
    g.rod(h(0,.11f,-.57f),h(0,2.16f,-.61-gape),.78f,.34f,cream,.42f,4);
    g.rod(h(0,.73f,-.48f),h(0,1.98f,-.53-.58*gape),.61f,.29f+.23f*gape,heat,furnace,4);
    for(float s:{-1.f,1.f}){
        g.oval(h(.42*s,2.12f,.076f),p(.16,.17,.11),coal,.29f);
        g.oval(h(.92*s,.91f,.26f),p(.48,.34,.37),coal,.32f);
        g.oval(h(.92*s,1.08f,.28f),p(.39,.27,.24),gold,furnace);
        g.oval(h(.92*s,1.33f,.28f),p(.065,.084,.21),ink,.22f);
        g.rod(h(.33*s,1.32f,.38f),h(1.83*s,-.8f,.95f),.27f,.41f,copper,.25f,5,Z);
        g.rod(h(.81*s,-.29f,.46f),h(1.82*s,-2.64f,2.36f),.43f,.48f,cream,.28f,6,-X);
        for(int i=0;i<3;i++){
            g.rod(h(.57*s,1.13+i*.36,-.29f),h(.58*s,1.15+i*.36,-.93+i*.1),.13f,.15f,cream,.27f,1);
            g.rod(h(s,.21f,.27-.42*i),h(s*(2.27-.26*i),-1.49f,.51-.78*i),.51f,.31f,i%2?gold:copper,.32f,5,Z);
        }
    }
    g.rod(h(0,1.1f,.51f),h(0,-1.54f,1.94f),.31f,.64f,coalFire,furnace,2,-X);
}

} // namespace

void wilds(Rig3& r,int model){
    if(model==2)mireglass(r);
    else if(model==4)solwing(r);
}
