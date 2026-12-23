#include "rig.hpp"

// All dimensions are local millimetres. Rigs emit in a stable order, including
// the flight hardware at rest, so a keyed part keeps its identity in Blender.
namespace {
constexpr float pi=3.14159265f,tau=2*pi;
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr V tire{.048f,.066f,.088f},steel{.215f,.259f,.322f},silver{.67f,.77f,.86f};
constexpr V bone{.99f,.912f,.726f},gold{1,.669f,.164f},teal{.14f,.963f,.916f};
constexpr V cherry{.97f,.218f,.165f},blue{.127f,.256f,.48f},lilac{.818f,.465f,1};
V v(float x,float y,float z){return {x,y,z};}
V circle(float a){return {cosf(a),sinf(a),0};}
float snap(float f){return f*(2-f);}
float wave(float f){return sinf(f*pi);}
float power(const Rig3& r){return 1.35f+.2f*sinf(3*r.t)+2.1f*r.charge+1.64f*(r.alt+r.attack);}
float thrust(const Rig3& r){return r.flight*(1-.52f*r.hoverBlend);}

// Turbine cone with a flared collar, a luminous core and two exhaust tongues.
// Cold jets retract fully inside the nozzle instead of disappearing.
void jet(Rig3& r,V p,V dir,float radius,V heat,float impulse){
    V a=unit(dir)*radius;
    r.rod(p-a,p+.3f*a,radius,radius,steel,.23,4);
    r.rod(p+.08f*a,p+.56f*a,radius*1.04,radius*1.04,tire,.28,4);
    r.rod(p+.33f*a,p+.63f*a,radius*.78,radius*.78,heat,power(r),4);
    float plume=impulse*(3.3f+.42f*sinf(35*r.t+4*p.x));
    r.rod(p+.41f*a,p+a*(.63f+plume),radius*.57,radius*.57,heat,2.8,1);
    r.rod(p+.49f*a,p+a*(.66f+.69f*plume),radius*.32,radius*.32,bone,3.7,1);
}
void lens(Rig3& r,V p,float radius,V iris,float shut=0){
    V scale=v(radius,radius*.79,radius*(1-.75*shut));
    r.oval(p,scale,tire,.19);
    r.oval(p+Y*(.30*radius),scale*.83f,iris,power(r));
    r.oval(p+Y*(.73*radius),v(.223*radius,.32*radius,scale.z*.69),tire,.12);
    r.oval(p+v(-.245,.903,.21*scale.z/radius)*radius,scale*.131f,bone,1.65);
}
void bearing(Rig3& r,V p,float s,float radius,V paint){
    V a=X*(s*radius*.31f);
    r.rod(p-a,p+a,radius,radius,tire,.48,4,Z);
    r.rod(p,p+a*1.3f,.772f*radius,.772f*radius,paint,.26,4,Z);
    r.rod(p+.8f*a,p+1.59f*a,.412f*radius,.412f*radius,silver,.18,4,Z);
}
void wheelBot(Rig3& r){
    constexpr V shell{.894f,.243f,.058f},band{.985f,.72f,.136f};
    float slam=wave(r.alt),kick=snap(r.attack),f=thrust(r);
    float bob=.13f*sinf(3.3f*r.t)+.09f*r.walk*sinf(4*r.phase);
    V hub=v(0,0,2.657+.44*r.air+.17*r.flight);
    V body=hub+v(.18*r.walk*cosf(r.phase),.27+r.walk*.55-kick*.84,2.21+bob-.6*slam+.37*r.charge);
    // One broad suspended drive wheel with individually hinged tread blocks.
    r.rod(hub-X*.94,hub+X*.94,2.47,2.47,tire,.66,4,Z);
    for(int j=0;j<24;j++){
        float a=tau*j/24+r.phase;
        V dir=v(0,sinf(a),cosf(a)),tangent=v(0,cosf(a),-sinf(a));
        V pad=hub+dir*2.45;
        r.part(pad,X*.99,tangent*.365,dir*.18,j%6?steel:band,.37,3);
        r.part(pad+dir*.13,X*.82,tangent*.12,dir*.067,tire,.62,3);
    }
    r.rod(hub,body,.69,.83,silver,.31,4);
    r.oval(body,v(2.32,1.62,1.55),shell,.28,3,.12);
    V eye=body+v(0,.38-.22*kick,1.87+.18*bob);
    r.oval(eye,v(1.81,1.29,1.32),steel,.29,3);
    r.oval(eye+Z*.73,v(2,1.48,.72),band,.3,3,-.09);
    r.oval(eye+Y*1.16,v(1.62,.41,.61),tire,.21,3);
    lens(r,eye+v(.29*sinf(2*r.t),1.31,0),.59,teal,.37*slam);
    for(int j=-3;j<=3;j++){
        r.oval(body+v(.356*j,1.53,-.15),v(.107,.18,.495),tire,.4,3);
        r.oval(body+v(.327*j,-1.548,.21),v(.096,.11,.46+.17*cosf(j+r.t*5)),r.accent,power(r),3);
    }
    for(float s:{-1.f,1.f}){
        V out=X*s, mount=body+out*2.08f;
        bearing(r,hub+out*1.01,s,1.52,shell);
        for(int i=0;i<6;i++){
            float a=tau*i/6+r.phase;
            V pin=hub+out*1.635+v(0,cosf(a),sinf(a))*.91;
            r.oval(pin,v(.1,.13,.13),r.accent,power(r));
        }
        r.rod(hub+out*1.37,mount,.36,.51,steel,.27,3);
        r.rod(hub+out*1.63,mount+out*.25,.126,.13,silver,.17,4);
        r.oval(mount,v(.73,1.24,1.18),band,.27,3);
        bearing(r,mount+out*.49,s,.81,shell);
        V point=mount+v(s*(1+slam+.6*f),.85+.9*slam-.68*kick,-1.34+.38*kick+f);
        r.rod(mount,point,.49,.54,steel,.28,4);
        V dir=unit(v(.68*s*slam,1,.17-kick*.29-.21*f));
        r.rod(point-dir,point+dir*1.25,.83,.86,shell,.23,3);
        for(int i=0;i<3;i++){
            V at=point+dir*(.75+i*.36-.24*kick);
            r.rod(at,at+dir*.32,.68-i*.08,.68-i*.08,i==1?band:steel,.29,4);
        }
        r.rod(point+dir*(1.5-.24*kick),point+dir*(1.86+.49*kick),.35,.35,r.accent,power(r),4);
        V thruster=mount+v(.17*s,-.88,-.67);
        jet(r,thruster,v(.27*s,-.89+.53*r.flight,-.71),.59,r.accent,f);
        r.foot(v(.72*s,0,hub.z-2.657));
    }
}

// Flux. A suspended gyroscope counter-rotates inside its field coils. The
// opening of the pole shoes and separating parallel rails drive two attacks.
void magnetic(Rig3& r){
    const V porcelain{.864f,.93f,.96f}, navy{.061f,.121f,.296f};
    float open=wave(r.alt),shunt=snap(r.attack),f=thrust(r);
    float hum=4*r.t+r.phase*.13f;
    V core=v(.24f*sinf(2*r.t),-.43*shunt,4.53+.32*sinf(hum)+.37*r.air);
    r.oval(core,v(1.82,1.71,1.82),navy,.13);
    for(int i=0;i<2;i++){
        float tilt=(i?1:-1)*(.37+.7*open+.28*sinf(2*r.t+i));
        V normal=unit(v(sinf(tilt),.27*cosf(r.t),cosf(tilt)));
        V u=unit(cross(Y,normal)),b=cross(normal,u);
        float radius=2.32f+i*.69f+.53f*open;
        for(int k=0;k<16;k++){
            float a=tau*k/16+(i?1:-1)*r.t*1.5f;
            V d=u*cosf(a)+b*sinf(a),side=cross(normal,d);
            V p=core+d*radius;
            r.part(p,side*(radius*.239),normal*.18,d*.18,k%4?porcelain:r.accent,k%4?.2:power(r),3);
            if(k%2==0)r.part(p+d*.17,side*.28,normal*.102,d*.073,k%4?gold:teal,power(r),3);
        }
    }
    for(float s:{-1.f,1.f}){
        r.oval(core+Z*(1.45*s),v(1.2,1.22,.58),porcelain,.23);
        r.oval(core+Z*(1.86*s),v(.61,.62,.26),r.accent,power(r));
        V a=core+v(1.45*s,0,0),p=core+v((3.82+open)*s,.51,0);
        r.rod(a,p,.38,.37,tire,.23,4,Z);
        bearing(r,p,s,1.12,porcelain);
        for(float z:{-1.f,1.f}){
            V b=p+v(.5*s,.23,z*(1.31+open));
            V end=b+v(-.45*s,1.28+shunt,.5*z);
            r.rod(p,b,.59,.65,navy,.28,3);
            r.rod(b,end,.52,.59,porcelain,.27,4);
            r.rod(mix(b,end,.68),end+Y*.17,.5,.62,z>0?gold:r.accent,power(r),4);
        }
        jet(r,p-Z*.61,v(s*.45,-.4-f,-1),.53,teal,.22+.7*f);
        V n=core+Y*.93+X*(s*(.68+.28*shunt));
        r.rod(n,n+Y*(2.61-.7*shunt),.17,.29,silver,.21,3);
        r.rod(n+Z*.21,n+Y*(2.52-.7*shunt)+Z*.21,.084,.109,r.accent,power(r),4);
        for(int i=-1;i<=1;i++)r.foot(v(s*(1.6-.3*i*i),1.5*i,0));
    }
    lens(r,core+Y*1.35,.79,r.accent,.48*shunt);
    for(int j=0;j<6;j++)r.oval(core+rotate(v(0,-1.57,.78),Y,hum+tau*j/6),v(.15,.16,.17),gold,power(r));
}

// Suture. Opposite knee linkages keep the sterilizer level in a stride.
// The independent upper hands carry scalpels and the lower pair carry clamps.
void surgeon(Rig3& r){
    constexpr V shell{.984f,.977f,.921f},wine{.483f,.044f,.127f};
    float spindle=r.walk*sinf(r.phase),f=thrust(r);
    float cut=wave(r.attack), fan=wave(r.alt);
    V pelvis=v(.21*spindle,0,4.2+.14*cosf(2*r.phase)*r.walk-.42*r.air);
    V chest=pelvis+v(.34*cut,.62*r.walk+.83*cut+.55*r.climb,2.69+.111*sinf(3*r.t)-.4*fan);
    V face=chest+v(0,.34+.31*r.charge,2.23+.11*cosf(2.7*r.t));
    r.oval(pelvis,v(1.28,.84,.81),wine,.24,3);
    r.rod(pelvis,chest,.66,.67,steel,.35,4);
    for(int j=0;j<4;++j)
        r.oval(mix(pelvis,chest,.18+j*.169),v(.92,.71,.224),j%2?r.accent:shell,j%2?1.35:.27,3);
    r.oval(chest,v(1.47,1.01,1.21),shell,.22,3);
    r.rod(chest,face,.52,.49,tire,.3,4);
    r.oval(face,v(1.32,1.18,1.34),shell,.21,3);
    r.oval(face+Y*.53,v(1.329,.94,.685),tire,.137,3);
    r.oval(face+Y*1.431,v(.68,.12,.087),r.accent,power(r),3);
    r.oval(face+Y*1.431,v(.098,.12,.439),r.accent,power(r),3);
    r.oval(face+v(0,.81,-.743),v(.86,.47,.46),wine,.23,3);
    for(int k=-2;k<=2;k++)r.oval(face+v(.22*k,1.24,-.74),v(.055,.085,.238),silver,.2,3);
    for(float s:{-1.f,1.f}){
        V out=X*s;
        bearing(r,face+out*1.21,s,.58,teal);
        V hip=pelvis+out*.82;
        float lift=std::max(0.f,r.walk*s*cosf(r.phase));
        V foot=v(s*(1+.56*fan),s*1.9*spindle-.6*r.air-.81*f,.32+1.27*lift+.94*r.air+.29*s*f);
        V knee=mix(hip,foot,.51)+v(.23*s,1.12+.4*lift,0);
        r.rod(hip,knee,.53,.46,wine,.27,4);
        r.rod(hip,mix(hip,knee,.77),.58,.54,shell,.275,3);
        bearing(r,knee,s,.52,wine);
        r.rod(knee,foot,.31,.33,steel,.21,4);
        r.rod(knee+Y*.27,foot+Y*.18,.48,.369,shell,.28,1);
        r.rod(knee-Y*.26,mix(knee,foot,.78)-Y*.26,.144,.116,r.accent,power(r),4);
        r.oval(foot+Y*.28,v(.46,.88,.32),wine,.31,3);
        for(int k=-1;k<=1;k++)r.foot(foot+v(0,k*.51+.31,-.3));
        V tank=chest+v(.84*s,-.85,.19);
        r.oval(tank,v(.456,.52,1.67),steel,.22,3);
        r.oval(tank-Y*.35,v(.318,.27,1.21),teal,1.2,3);
        for(int j=-1;j<=1;j++)r.oval(tank+Z*(j*.79),v(.49,.69,.085),teal,.3,3);
        jet(r,tank-Z*1.38,v(.47*s,-.44,-1),.49,r.accent,f);
        for(int k=0;k<2;k++){
            float swing=k?fan:cut*(s<0?.5f:1.f);
            V shoulder=chest+v(1.37*s,-.24*k,.1+.56*(1-2*k));
            V elbow=shoulder+v(s*(1.54+.65*r.air+.94*swing),-.4-s*spindle+.5*swing,
                               (k?-1.76:1.07)+.23*sinf(3*r.t+s+2*k));
            V wrist=elbow+v(.24*s+swing*s*(k?.94:-1.41),1.95+1.34*swing+.41*spindle*s,
                            (k?-.37:.03)+(k?1.12:-.82)*swing-.38*f);
            r.oval(shoulder,v(.61,.53,.58),wine,.29);
            r.rod(shoulder,elbow,.32,.39,steel,.24,4);
            r.rod(mix(shoulder,elbow,.13),mix(shoulder,elbow,.79),.414,.48,shell,.28,3);
            bearing(r,elbow,s,.41,wine);
            r.rod(elbow,wrist,.33,.3,shell,.25,4);
            r.rod(elbow-Z*.23,wrist-Z*.23,.102,.106,teal,.14,4);
            r.oval(wrist,v(.41,.5,.414),tire,.24,3);
            for(float j:{-1.f,1.f}){
                V mid=wrist+v((k?.35:.19)*j,.58,(k?.39:-.24));
                V tip=wrist+v(j*(.094+.52*swing),k?1.45:2.18,k?.74:-1.16+1.74*cut);
                r.rod(wrist,mid,.134,.153,silver,.14,4);
                r.rod(mid,tip,.108,k?.158:.27,k?silver:r.accent,k?.17:power(r),2);
            }
        }
    }
}

// Two long bones, overlapping primaries, shorter coverts and a contrasting
// leading edge. Primary feathers follow the wrist with a delayed downbeat.
void pinion(Rig3& r,V root,float s,float span,float angle,float extend,V feather,V edge,V tips){
    V side=X*s;
    V lift=side*cosf(angle)+Z*sinf(angle);
    V elbow=root+(lift+Y*.31)*(.32*span);
    V wrist=elbow+(lift*.84-Z*.21-Y*.67)*(.31*span);
    r.rod(root,elbow,.39,.56,edge,.27,4,Z);
    r.rod(elbow,wrist,.42,.32,edge,.29,4,Z);
    for(int i=0;i<10;i++){
        float u=i/9.f;
        V start=i<5?mix(root,elbow,u*2):mix(elbow,wrist,u*2-1);
        float flex=angle-.31-.18*cosf(8*r.t-u*2)*r.flight;
        V ray=side*cosf(flex)+Z*sinf(flex);
        V end=start+(ray*(.074+.5*u*extend)-Y*(.542-.295*u*extend)-Z*(.25*(1-extend)))*span;
        float width=span*(.063-.018*u);
        r.rod(start,end,width,.144,feather,.32,5,Z);
        r.rod(mix(start,end,.6),end,width*.71,.159,i%3?tips:edge,i%3?.34:1.21,1,Z);
        r.rod(start+Z*.112,mix(start,end,.61)+Z*.106,width*.92,.238,
              i%2?edge:feather,.31,1,Z);
    }
}

void phoenix(Rig3& r){
    constexpr V ember{.714f,.064f,.119f},flame{1,.269f,.046f};
    float soar=thrust(r),flap=sinf(r.t*(8.5f+r.flight*2)),step=r.walk*sinf(r.phase);
    float quill=wave(r.attack),spiral=wave(r.alt);
    V chest=v(.14*step,.33+.73*quill+.53*soar,
              4.68+.19*sinf(3.9*r.t)+.25*step*step+.75*r.air+.34*flap*r.flight-.41*spiral);
    V head=chest+v(.55*spiral,1.86+1.11*quill+.3*r.charge,3.48-1.31*quill-.61*soar);
    r.oval(chest,v(1.58,2.22,2.12),ember,.28,0,.6);
    r.oval(chest+v(0,.87,.27),v(1.42,1.53,1.68),flame,.25,1,.5);
    r.rod(chest+Z*.61,head,.97,1.12,flame,.31,4);
    r.oval(head,v(.97,1.1,1.09),flame,.29);
    V beak=head+v(0,1.94,-.66);
    r.rod(head+Y*.52,beak,.52,.57,gold,.23,2);
    r.rod(head+v(0,.65,-.38),beak-v(0,.29,.13+.61*quill),.38,.26,ember,.3,1);
    for(int i=-2;i<=2;i++){
        V tip=head+v(.59*i,-1.37-.21*cosf(7*r.t+i),2.54-.26*std::abs(i)+.24*r.charge);
        r.rod(head+Z*.39,tip,.29,.462,i%2?gold:ember,i%2?1.14:.28,2);
    }
    for(int j=-3;j<=3;++j){
        V root=chest+v(.23*j,-1,-.78);
        float a=j*.32+spiral*2.71;
        V end=root+v(2*sinf(a)+.63*sinf(r.t*5+j*.4),-6.58+.29*std::abs(j),1.44*cosf(a)+1.19*sinf(r.t*4+j*.31)+.8*soar);
        r.rod(root,end,.53,.41,j%2?ember:flame,.31,2);
        r.rod(mix(root,end,.51),end+v(.14*j,-.94,.16*sinf(j+r.t*7)),.354,.22,j%2?gold:r.accent,power(r),2);
    }
    for(float s:{-1.f,1.f}){
        V eye=head+v(.68*s,.64,.24);
        lens(r,eye,.33,teal);
        r.rod(eye+v(-.24*s,.34,.17),eye+v(.5*s,-.88,.69),.147,.23,gold,.2,1);
        for(int j=0;j<5;j++){
            float f=.19*j+.087;
            V a=mix(chest,head,f)+v(.72*s,.66,0);
            r.rod(a+Z*.32,a+v(.5*s,-.6,-.78),.28,.36,(j%2)?gold:ember,.34,5);
        }
        V haunch=chest+v(.92*s,-.48,-1.2);
        V heel=v(1.01*s,1.24*step*s-.74*r.air,.29+1.01*std::max(0.f,s*r.walk*cosf(r.phase))+1.34*r.air);
        V hock=mix(haunch,heel,.55f)+v(.12*s,-1.1,.26);
        r.rod(haunch,hock,.64,.65,ember,.31,1);
        r.rod(hock,heel,.234,.254,gold,.27,4);
        for(int j=-1;j<=1;j++){
            V toe=heel+v(.51*j,1.15-.31*std::abs(j),-.11);
            r.rod(heel,toe,.121,.167,gold,.31,4);
            r.rod(toe-Y*.14,toe+v(0,.27,-.085),.094,.143,tire,.23,2);
            r.foot(toe-Z*.17);
        }
        float spread=.43+.54*r.flight+.28*spiral;
        float angle=.96-.46*r.flight+.66*flap*r.flight+.1*sinf(r.t*3.4)-quill*.47+s*.3*spiral;
        pinion(r,chest+v(s,-.33,.81),s,7.24,angle,spread,ember,flame,gold);
    }
}

void hound(Rig3& r){
    constexpr V hide{.092f,.081f,.168f},fur{.238f,.142f,.256f},iron{.47f,.21f,.18f};
    float bite=snap(r.attack),howl=wave(r.alt),f=thrust(r),step=r.walk*cosf(r.phase*2);
    V hip=v(0,-1.89,3.8+.16*step+.17*r.air),chest=hip+v(0,3.28,.39+.19*sinf(r.t*3.24)-.34*bite+.73*howl);
    r.oval(hip,v(1.55,1.64,1.49),hide,.64);
    r.rod(hip-Y,chest+Y,1.57,1.38,fur,.69,4);
    r.oval(chest,v(2.21,1.7,1.95),hide,.62);
    for(int i=0;i<5;i++){
        V p=mix(hip,chest,i*.2f)+Z*1.3;
        r.rod(p,p+v(0,-.7,.91+.24*sinf(5*r.t+i)),.24,.46,iron,.29,1);
    }
    for(int i=-1;i<=1;i++){
        float yaw=.38f*i+.097f*sinf(r.t*2.4+i*2);
        float lunge=bite*(.7+.3*sinf(18*r.attack+2*i));
        V ahead=v(sinf(yaw),cosf(yaw),0),side=v(cosf(yaw),-sinf(yaw),0);
        V neck=chest+v(i*.89,.37,1.04);
        V head=chest+v(i*(2.36+.41*howl),2.11-.54*std::abs(i)+1.42*lunge,
                        2.54-.82*std::abs(i)+.17*sinf(3*r.t+2*i)+.78*howl-.63*lunge);
        r.rod(neck-Z*.67,head,1.139,1.07,fur,.61,4);
        r.rod(mix(neck,head,.11),mix(neck,head,.48),1.18,1.12,iron,.34,4);
        r.oval(head,v(1.13,1.27,1.21),hide,.55,0,0,-yaw);
        V muzzle=head+ahead*1.01+Z*(.67*howl-.2);
        r.oval(muzzle,v(.718,1.02,.47),fur,.51,3,.36*howl,-yaw);
        r.oval(muzzle+ahead*.82+Z*(.33*howl+.08),v(.49,.39,.27),tire,.29,3,0,-yaw);
        V jaw=muzzle-Z*(.61+.61*howl+.49*wave(lunge));
        r.rod(head-Z*.46,jaw+ahead*.93,.61,.32,hide,.55,3,side);
        r.rod(muzzle-Z*.28,jaw,.472,.64,r.accent,power(r));
        for(float s:{-1.f,1.f}){
            V ear=head+side*(.69*s)+v(0,-.33,.57);
            r.rod(ear,ear+side*(.48*s)-Y*(.5+.7*bite)+Z*1.61,.43,.47,fur,.53,1);
            V eye=head+ahead*.967+side*(s*.61)+Z*.355;
            r.oval(eye,v(.28,.22,.136),r.accent,power(r),0,0,-yaw,-s*.38);
            r.rod(eye-side*(.27*s)+Z*.11,eye+side*(.5*s)+Z*.31,.16,.163,iron,.3,1);
            V fang=muzzle+side*(.50*s)+ahead*.46;
            r.rod(fang,fang-Z*(.83+.19*howl),.156,.136,bone,.29,5);
            r.rod(ear-Z*.45,ear-Y*1.2+Z*(1+.3*howl),.216,.29,gold,.29,2);
            r.rod(ear-Z*.86,ear-Y*1.35-Z*.54,.24,.53,fur,.41,1);
        }
    }
    for(float s:{-1.f,1.f})for(int front:{0,1}){
        float stride=r.walk*(front?1:-1)*s;
        V upper=(front?chest:hip)+X*(s*1.3);
        V heel=upper+v(.11*s,1.7*stride*sinf(r.phase)-.92*r.air,.0);
        heel.z=.39+std::max(0.f,stride*cosf(r.phase))*1.24+.71*r.air;
        V joint=mix(upper,heel,.57)+v(.14*s,-.8,0);
        r.rod(upper+Z*.41,joint,.77,.863,hide,.61,4);
        r.rod(joint,heel,.48,.5,fur,.61,4);
        r.oval(heel,v(.56,.76,.39),hide,.58);
        r.oval(mix(heel,joint,.31),v(.55,.45,.22),gold,.29,3);
        for(int j=-1;j<=1;j++)r.oval(heel+v(j*.33,.67,-.17),v(.20,.43,.21),iron,.26);
        r.foot(heel-Z*.38);
        V flame=upper+v(.54*s,.13,0);
        for(int j=-1;j<=1;j++)
            r.rod(flame+Z*(.27*j),flame+v(.55*s,-1.63-3*f,.64*j-.91*f+.36*sinf(12*r.t+j)),
                  .233,.36,j?cherry:r.accent,power(r),2);
    }
    V prev=hip-Y;
    for(int j=0;j<9;j++){
        float a=r.t*4+.33*j;
        V next=prev+v(.53*cosf(a),-.45-.24*f,.38+.32*sinf(a));
        r.rod(prev,next,.285-.015*j,.334-.015*j,j%3?fur:iron,.41,4);
        prev=next;
    }
    r.rod(prev-Z*.39,prev+v(0,-.46,.96),.325,.32,r.accent,power(r),2);
}

// Zephyr's gallop uses opposed diagonal pairs, rear hocks and foreleg
// carpi bending in opposite directions. The legs tuck under the breast
// when airborne, then kick forward to discharge the hoof gust.
void pegasus(Rig3& r){
    constexpr V coat{.857f,.926f,.994f},mane{.243f,.367f,.744f},hoof{.145f,.174f,.368f};
    float gust=wave(r.alt),bolt=snap(r.attack),beat=sinf(7*r.t),f=thrust(r);
    V hip=v(.1*sinf(r.phase)*r.walk,-2.1,4.94+.174*r.walk*cosf(r.phase*2)+.56*r.air);
    V chest=hip+v(0,3.86-.34*gust,.25+.14*sinf(3.5*r.t)+1.17*gust-.45*bolt);
    V poll=chest+v(.11*sinf(r.t*2),1.48+1.23*bolt,3.59-.92*bolt-.64*f);
    V muzzle=poll+v(0,2.27+.44*f,-1.48+1.11*bolt+.72*gust);
    r.rod(hip-Y*1.2,chest+Y*1.28,1.45,1.46,coat,.38,4);
    r.oval(hip,v(1.44,1.53,1.46),coat);
    r.oval(chest,v(1.56,1.62,1.79),coat);
    r.rod(chest-Z*.34,poll+Z*.59,1.13,1.48,coat,.34,1);
    r.rod(mix(chest,poll,.17),mix(chest,poll,.36),1.29,1.39,gold,.24,4);
    r.oval(poll,v(.931,1.15,1.12),coat);
    r.rod(poll,muzzle,.778,.826,coat,.4,1);
    r.oval(muzzle,v(.68,.82,.547),silver,.42);
    r.rod(mix(poll,muzzle,.69),mix(poll,muzzle,.79),.748,.726,gold,.25,4);
    for(int j=0;j<8;j++){
        float u=j/7.f;
        V a=mix(poll,chest,u)+Z*.69;
        r.rod(a,a+v(.28*sinf(r.t*4-u*6),-1.96-f,.69-1.42*u),.48,.64,j%3?mane:r.accent,.33,5);
        V t=hip+v(.2*cosf(j),-.88,.4);
        V end=t+v(.15*(j-3)+.58*sinf(3*r.t+j*.17),-2.5-2*f-.25*cosf(j),-4+.46*sinf(j)+2.98*r.air);
        r.rod(t,end,.34,.49,j%3?mane:r.accent,.32,6);
    }
    for(float s:{-1.f,1.f}){
        V ear=poll+v(.53*s,-.24,.53);
        r.rod(ear,ear+v(.41*s,-.33,1.44),.36,.35,coat,.3,1);
        V eye=poll+v(.693*s,.57,.19);
        lens(r,eye,.25,lilac);
        r.oval(muzzle+v(.391*s,.587,.073),v(.172,.184,.116),hoof);
        r.rod(eye+v(.16*s,-.12,-.28),muzzle+v(.53*s,0,.04),.067,.091,gold,.24,4);
        for(int k=0;k<2;k++){
            V joint=(k?chest:hip)+X*(1.02*s);
            float a=r.phase+pi*(k+(s>0));
            float swing=sinf(a)*r.walk,lift=std::max(0.f,cosf(a))*r.walk;
            V foot=joint+v(.166*s,1.58*swing-r.air*(k?.47:1.57)+2.38*gust*k,0);
            foot.z=.34+1.13*lift+(k?2.14:1.11)*r.air+gust*k*2.81;
            V knee=mix(joint,foot,.51)+Y*((k?1:-1)*(.48+.98*lift+r.air));
            r.oval(joint,v(.719,.93,1.25),coat);
            r.rod(joint,knee,.63,.708,coat,.39,1);
            r.oval(knee,v(.364,.384,.44),gold,.26,3);
            r.rod(knee,foot,.282,.292,coat,.4,4);
            r.oval(foot,v(.409,.49,.34),hoof,.25,3);
            r.oval(foot+Z*.32,v(.422,.467,.136),r.accent,power(r),3);
            r.foot(foot-Z*.34);
        }
        float elevation=1.04-.6*r.flight+.72*beat*r.flight-.56*gust+.079*cosf(r.t*2.5);
        pinion(r,mix(chest,hip,.28)+v(s,0,.91),s,7.16,elevation,.43+.57*r.flight,coat,gold,r.accent);
    }
    V crest=poll+Y*.93+Z*.68;
    r.rod(crest,crest+v(0,.87+.56*bolt,1.01+r.charge),.21,.41,gold,.21,2);
}

// A continuous racetrack parameterization prevents the pads from skating
// at the joins between the return run, road wheels and rounded idlers.
void tank(Rig3& r){
    constexpr V green{.247f,.345f,.188f},sand{.658f,.636f,.39f};
    float recoil=snap(r.attack),spray=wave(r.alt),f=thrust(r);
    V hull=v(0,-.22*recoil,2.06+.063*sinf(2*r.phase)*r.walk+.49*r.air);
    r.oval(hull,v(3.59,4.92,1.29),green,.35,3);
    r.oval(hull+Z*.64,v(3.06,4.41,.93),sand,.39,3);
    for(float s:{-1.f,1.f}){
        V belt=v(2.975*s,0,1.325+.5*r.air);
        r.oval(belt,v(.861,4.25,1.15),tire,.59,3);
        for(int j=-2;j<=2;j++){
            V hub=belt+v(.62*s,j*1.45,-.1);
            bearing(r,hub,s,.913,green);
            if(j%2==0)r.foot(hub-Z*1.18);
        }
        constexpr float rad=1.17f,L=3.11f,arc=pi*rad,P=4*L+2*arc;
        for(int i=0;i<32;i++){
            float q=fmodf(i*P/32+r.phase*P/tau,P);
            float a=q<2*L?0:q<2*L+arc?(q-2*L)/rad:q<4*L+arc?pi:pi+(q-4*L-arc)/rad;
            float y=q<2*L?q-L:q<2*L+arc?L:q<4*L+arc?3*L+arc-q:-L;
            V tangent=v(0,cosf(a),-sinf(a)),d=v(0,sinf(a),cosf(a));
            r.part(belt+Y*y+d*rad,X*.862,tangent*.384,d*.155,i%4?steel:tire,.45,3);
        }
        r.oval(hull+v(2.97*s,0,.74),v(1.04,4.55,.416),green,.39,3);
        for(int j=-2;j<=2;j++){
            V plate=hull+v(3.61*s,j*1.58,.29);
            r.oval(plate,v(.29,.797,.704),j%2?green:sand,.45,3);
            r.oval(plate+X*(.29*s),v(.084,.31,.16),j?steel:r.accent,j?.2:power(r),3);
        }
        for(float side:{-1.f,1.f}){
            V at=hull+v(1.6*s,3.43*side,-.16);
            jet(r,at,v(.67*s,.41*side,-1),.563,teal,f);
            r.oval(hull+v(1.65*s,4.52*side,.51),v(.45,.4,.33),side>0?gold:cherry,1.72,3);
        }
    }
    V turret=hull+v(0,-.56,1.72);
    float yaw=.11*sinf(r.t*1.73)*(1-r.attack)+.33*spray;
    V forward=v(sinf(yaw),cosf(yaw),0),right=cross(forward,Z);
    V dir=unit(forward+Z*(.16+.12*r.charge+.21*recoil));
    r.oval(turret-Z*.21,v(2.51,2.55,.74),steel,.29,4);
    r.oval(turret+Z*.49,v(2.361,2.83,1.135),green,.43,3,0,-yaw);
    r.oval(turret-right*.73+Z*1.47,v(1.07,1.08,.42),steel,.29,4);
    for(float s:{-1.f,1.f}){
        V port=turret+right*(s*1.73)+forward*1.342+Z*.51;
        for(int j=0;j<3;++j){
            V t=port+Z*((j-1)*.39);
            V d=dir+right*(s*(.34+.71*spray));
            r.rod(t,t+d*1.26,.233,.261,sand,.35,4);
            r.rod(t+d,t+d*1.4,.156,.18,r.accent,power(r),4);
        }
        for(int j=-1;j<=1;j++){
            V box=turret+right*(s*2.16)+forward*(j*1.15)+Z*.51;
            r.oval(box,v(.37,.58,.52),sand,.35,3,0,-yaw);
        }
        r.oval(turret-forward*2.56+Z*.37+right*s,v(.56,.38,.132),r.accent,power(r),3,0,-yaw);
    }
    V mount=turret+forward*1.79+Z*.48;
    V end=mount+dir*(5.62-1.024*recoil);
    r.rod(mount-dir,mount+dir*1.49,.86,.86,sand,.34,3);
    r.rod(mount,end,.37,.37,steel,.25,4);
    for(int j=0;j<4;j++){
        V a=end-dir*(.42*j);
        r.rod(a-dir*.26,a+dir*.26,.446,.459,j%2?tire:green,.28,4);
    }
    r.rod(end,end+dir*.318,.34,.34,r.accent,power(r),4);
    V aerial=turret+right*1.18-forward*1.52+Z;
    r.rod(aerial,aerial+v(.18,.15*cosf(2*r.t),2.19),.073,.073,tire,.28,4);
}

// Ducted air propellers on the Skimmer, articulated three-blade rotors on
// the Osprey. Both use the same hub with independent blade pitch and sweep.
void rotor(Rig3& r,V hub,V axis,float radius,float spin,int count,V tips){
    V lateral=cross(axis,X);
    r.rod(hub-axis*.48,hub+axis*.36,.39,.39,silver,.24,4);
    r.rod(hub+axis*.27,hub+axis*.478,.23,.23,r.accent,power(r),4);
    for(int i=0;i<count;i++){
        float a=tau*i/count+spin;
        V d=X*cosf(a)+lateral*sinf(a);
        V p=hub+d*.11,e=hub+d*radius+axis*(radius*.053);
        V broad=unit(cross(axis,d)+axis*.39);
        r.rod(p,e,.281,.089,steel,.24,3,broad);
        r.rod(mix(p,e,.81),e,.208,.097,tips,.3,3,broad);
    }
}

void hovercraft(Rig3& r){
    constexpr V deck{.13f,.46f,.427f},navy{.05f,.116f,.22f};
    float fire=snap(r.attack), salvo=wave(r.alt),f=thrust(r);
    V root=v(.13*r.walk*cosf(r.phase),-.62*fire,2.32+.159*sinf(5*r.t)+.53*r.air);
    r.oval(root-Z*.53,v(3.91,5.23,1.128),tire,.55,3);
    r.oval(root+Z*.18,v(3.86,5.03,.83),deck,.36,3);
    r.oval(root+Z*.64,v(3.48,4.68,.73),silver,.29,3);
    for(int i=0;i<30;i++){
        float a=tau*i/30;
        V p=root+v(3.48*sinf(a),4.92*cosf(a),-.69);
        r.oval(p,v(.76,.51,.764),i%5?tire:steel,.53,3,0,-a);
        r.oval(p+Z*.613,v(.481,.44,.077),i%3?navy:r.accent,i%3?.23:1.33,3,0,-a);
    }
    V tower=root+v(0,.41,1.49);
    r.oval(tower,v(1.47,2.04,1.08),deck,.36,3);
    r.oval(tower+v(0,.215,.713),v(1.39,1.83,.726),navy,.14,3,-.15);
    r.oval(tower+Z*1.25,v(1.427,1.73,.33),silver,.23,3);
    for(int j=-1;j<=1;j++)r.rod(tower+v(1.062*j,1.91,.493),tower+v(j,1.33,1.34),.064,.106,silver,.217,4);
    V bow=root+v(0,3.93,.84);
    r.rod(bow-Y*1.42,bow+Y*1.27,.81,.684,navy,.3,4);
    r.rod(bow+Y*.83,bow+Y*(1.62+fire),.47,.41,r.accent,power(r),1);
    for(float s:{-1.f,1.f}){
        V hub=root+v(2.07*s,-3.27,2.94+.65*f);
        r.rod(hub-Z*2.37,hub,.41,.58,navy,.29,3);
        for(int j=0;j<16;++j){
            float a=tau*j/16;
            V d=v(cosf(a),0,sinf(a)),t=cross(Y,d);
            r.part(hub+d*1.814,t*.44,Y*.429,d*.205,j%4?deck:silver,.309,3);
        }
        rotor(r,hub,Y,1.72,s*(r.t*15+.39*sinf(12*r.t)+.71*r.phase),5,gold);
        V rack=root+v(2.38*s,1.67,1.84+.38*salvo);
        r.rod(rack-Z*1.46,rack,.49,.48,navy,.32,4);
        r.oval(rack,v(.922,1.48,.794),deck,.29,3,.21+.31*salvo);
        V d=unit(v(.19*salvo*s,1,.22+.65*salvo));
        for(int i=0;i<4;i++){
            V missile=rack+v((i%2-.5)*.761,0,(i/2-.5)*.66);
            r.rod(missile-d*1.46,missile+d*1.718,.31,.31,steel,.31,4);
            r.rod(missile+d*1.23,missile+d*(2.12+.21*salvo*i),.27,.29,gold,.29,1);
        }
        for(float j:{-1.f,1.f}){
            jet(r,root+v(2.28*s,2.54*j,-1.11),v(.38*s,.41*j,-1),.669,r.accent,.27+.85*f);
            r.foot(v(s*2.48,3.62*j,.02));
        }
    }
}

void tiltrotor(Rig3& r){
    constexpr V armor{.296f,.317f,.389f},paint{.921f,.322f,.09f},glass{.072f,.212f,.291f};
    float f=thrust(r),kick=r.attack*std::abs(sinf(10*r.attack)),rack=wave(r.alt);
    V seat=v(.13*sinf(r.phase)*r.walk,-.41*kick,2.97+.75*r.air+.081*sinf(3.8*r.t));
    V nose=seat+v(0,3.68,-.62),tail=seat+v(0,-6.21,1.06);
    r.rod(seat+Y*2.41,tail,1.39,1.28,armor,.36,1);
    r.oval(seat+Y*1.33,v(1.39,3.18,1.46),armor,.314,3,-.21);
    r.oval(seat+v(0,2.19,.5),v(1.285,2.46,1.213),glass,.135,3,-.36);
    r.rod(seat+Z*1.434,nose+v(0,1.03,.38),.084,.12,steel,.267,4);
    r.oval(nose,v(1.21,1.354,.783),paint,.286,3);
    r.rod(tail-X*2.89,tail+X*2.89,.154,.899,silver,.284,3,Z);
    V chin=nose-Z*.66;
    r.oval(chin,v(.76,.712,.52),steel,.23,3);
    for(int j=-1;j<=1;j++){
        V p=chin+v(.248*j,.383,0);
        r.rod(p,p+Y*(1.92-.53*kick),.114,.134,tire,.256,4);
        r.rod(p+Y*(1.74-.54*kick),p+Y*(2.09-.54*kick),.137,.143,r.accent,power(r),4);
    }
    for(float s:{-1.f,1.f}){
        V out=X*s;
        r.rod(nose+out*1.06,seat+out*.9+Z*1.38,.129,.099,silver,.19,4);
        V fin=tail+out*2.28;
        r.rod(fin-Z*.62,fin+v(.52*s,-1.17,2.41),.207,1.012,armor,.34,3);
        r.rod(fin+Z*.28-Y*.11,fin+v(.51*s,-1.31,2.43),.223,.56,paint,.33,3);
        V wing=seat+Z*.82;
        V engine=wing+v(4.52*s,-.68,.49);
        r.rod(wing-out*.56,engine,.36,1.21,armor,.347,3,Z);
        r.rod(wing+Y*.57,engine+Y*.61,.23,.396,paint,.34,3,Z);
        float pitch=1.24-.59*f+.17*r.hoverBlend-.26*r.walk;
        V axis=v(0,cosf(pitch),sinf(pitch));
        r.rod(engine-axis*1.42,engine+axis*1.64,.87,.72,armor,.32,4);
        r.rod(engine+axis*.74,engine+axis*1.49,.84,.74,paint,.29,4);
        rotor(r,engine+axis*1.73,axis,3.33,s*(r.t*17+.59*sinf(12*r.t)+.84*r.phase),3,r.accent);
        jet(r,engine-axis*1.033,-axis,.681,teal,f);
        V pod=wing+v(2.44*s,.23,-1.2+.32*rack);
        r.rod(pod,pod+Z*1.24,.242,.64,steel,.29,4);
        V dir=unit(v(s*rack*.42,1,-.24*rack));
        r.rod(pod-dir*1.39,pod+dir*1.83,.861,.82,armor,.351,4);
        for(int k=0;k<6;k++){
            float a=tau*k/6;
            V p=pod+v(cosf(a),0,sinf(a))*.51;
            r.rod(p+dir*.93,p+dir*1.82,.23,.23,tire,.32,4);
            r.rod(p+dir*1.59,p+dir*(2.02+.36*rack),.176,.176,gold,.269,1);
        }
        for(float j:{-1.f,1.f}){
            V wheel=v((1.32-.39*r.flight)*s,j*2.27,.489+r.air*1.93);
            r.rod(seat+Y*(j*1.42),wheel,.186,.21,silver,.26,4);
            bearing(r,wheel,s,.481,armor);
            r.foot(wheel-Z*.48);
        }
    }
}

// Orryx swims above ten independently curled arms. Suckers follow the
// inner faces of the tendrils as they plant, trail or lash toward the aim.
void squid(Rig3& r){
    constexpr V skin{.252f,.088f,.356f},fin{.55f,.16f,.62f},golden{1,.81f,.167f};
    const float lash=wave(r.alt),squeeze=snap(r.attack),f=r.flight;
    const float rhythm=3.3f*r.t,drift=.19f*cosf(rhythm);
    V head=v(.15*sinf(2*r.t),-.37*squeeze+.46*lash,4.32+drift+.57*r.air);
    V dome=head+v(0,-.27-.3*f,1.63-.36*squeeze);
    r.oval(dome,v(2.07+.23*squeeze,1.79,2.82),skin,.32,1,.15);
    r.oval(head,v(2.25,1.91,1.49),fin,.38);
    r.oval(head-Z*1.22,v(1.81,1.44,.57),skin,.45,4);
    for(int j=0;j<9;j++){
        V n=circle(tau*j/9);
        V root=dome+n*1.48;
        r.rod(root,dome+n*.73+Z*1.92,.2,.16,j%2?fin:r.accent,j%2?.27:power(r),2,Z);
        r.oval(root+Z*.36,v(.22,.22,.23),golden,.29);
    }
    for(float s:{-1.f,1.f}){
        V pupil=head+v(1.18*s,1.44,.21);
        lens(r,pupil,.665,golden,.29*r.charge);
        r.rod(pupil+v(-.66*s,.45,.33),pupil+v(.91*s,0,.95),.21,.33,skin,.32,1);
        // Sweeping hydrofoils turn down upon acceleration.
        for(int k=0;k<5;k++){
            V a=dome+v(1.36*s,-.35,1.59-.57*k);
            float beat=sinf(rhythm*2+.68*k);
            V b=a+v(s*(1.08+.63*f+.71*sinf(.75*k)), -1.11-.87*f,.71+.65*f*beat-.31*k);
            r.rod(a,b,.61,.25,k%2?fin:skin,.34,5,Z);
            r.rod(mix(a,b,.67),b,.33,.16,r.accent,power(r),1,Z);
        }
    }
    V mouth=head+v(0,1.63,-.59);
    r.rod(mouth-Y*.39,mouth+Y*(.77+.6*squeeze),.48,.54,tire,.28,4);
    r.oval(mouth+Y*(.76+.6*squeeze),v(.29,.18,.33),r.accent,power(r));
    for(int i=0;i<10;i++){
        float a=tau*i/10+pi*.5f,phase=2*a+rhythm;
        V out=circle(a),side=cross(Z,out);
        V prior=head+out*1.2-Z*.88;
        float lift=std::max(0.f,sinf(r.phase+i*pi))*r.walk;
        for(int j=1;j<=7;j++){
            float t=j/7.f,coil=1.12f*sinf(4.7f*t+phase);
            float fan=t*(2.81f-.91f*f)+.43f*sinf(5.3f*t);
            V dest=head+out*(1.21+fan)+side*(t*coil)-Y*(f*t*t*2.05);
            dest.z=(head.z-.88)*(1-t)*(1-t)+.21f+.47f*lift*t+.69f*r.air*t+.35f*wave(t)*f;
            dest+=Z*(.52*t*t*t*(1+cosf(phase+3*t)));
            dest+=(Y*(3.2f*std::max(0.f,out.y)+.95f)+Z*2.26f)*(lash*t);
            const float w=.462f-.327f*t;
            r.rod(prior,dest,w,w,j%2?fin:skin,.28,4,side);
            r.oval(dest,v(w,w,w),j==7?r.accent:skin,j==7?power(r):.38);
            if(j%2)r.oval(mix(prior,dest,.6)+out*(.72*w)+Z*.08,v(.48*w,.48*w,.38*w),j==3?golden:r.accent,power(r));
            prior=dest;
        }
        if(i%2==0)r.foot(prior-Z*.13);
    }
}

// Helix. A pair of raised logarithmic spirals forms the shell. The horns
// unfold into luminous fins and the pearl advances on its own stalk.
void nautilus(Rig3& r){
    constexpr V shell{.91f,.72f,.48f},lapis{.061f,.24f,.33f},amber{1,.545f,.105f};
    float open=wave(r.alt),shot=snap(r.attack),f=r.flight;
    V core=v(.24*sinf(r.phase)*r.walk,-.88-.24*shot,4.46+.24*sinf(3*r.t)+.53*r.air);
    r.oval(core,v(2.67,3.25,3.28),shell,.23);
    // Inlaid stripes sit flush against the outer whorl.
    for(int j=0;j<18;j++){
        float a=tau*j/18+.18*r.walk*cosf(r.phase)+open*.61;
        V n=v(0,cosf(a),sinf(a));
        r.oval(core+n*2.84,v(1.68,.54,.21),j%3?lapis:amber,.23,3,a);
    }
    for(float s:{-1.f,1.f}){
        V side=X*s,base=core+side*2.09;
        r.oval(base,v(.72,2.44,2.45),lapis,.22);
        auto point=[&](float u){
            float a=10.8f*u+open*.97f+.08f*sinf(3*r.t);
            float rad=.16f*std::exp(2.57f*u);
            return base+side*(.73-.32*u*u)+v(0,rad*cosf(a),rad*sinf(a));
        };
        for(int i=0;i<29;i++){
            float u=i/29.f;
            V p=point(u),q=point((i+1)/29.f),over=(q-p)*.21f;
            r.rod(p-over,q+over,.104+.15*u,.112+.13*u,i%4?r.accent:shell,i%4?power(r):.24,4,X);
        }
        r.oval(base+side*.78,v(.31,.42,.42),amber,power(r));
        for(int j=0;j<4;j++){
            V a=core+v(s*1.68,-1.11,.94-.51*j);
            V b=a+v(s*(1.92+1.62*f-.19*j),-2.33-j*.24,.81-.43*j+f*sinf(8*r.t-.46*j));
            r.rod(a,b,.83,.19,j%2?r.accent:lapis,j%2?power(r):.26,5,Z);
        }
    }
    V hood=core+v(0,2.36,-1.47+.29*open);
    r.oval(hood,v(2.18,2.36,1.52),lapis,.28);
    r.oval(hood+Z*.8,v(2.29,2.4,.95),shell,.3,5,-.2);
    for(float s:{-1.f,1.f}){
        V tip=hood+v(s*1.66,1.84,.72+.23*sinf(2*r.t+s));
        r.rod(hood,tip,.38,.46,lapis,.36,1);
        lens(r,tip,.49,amber);
    }
    for(int i=0;i<9;i++){
        float a=(i-4)*.27f,p=3.6f*r.t+i;
        V root=hood+v(1.58*sinf(a),1.19,-.45);
        V mid=root+v(1.28*sinf(a),1.2,-.81+.3*sinf(p));
        V tip=mid+v((.73+1.02*open)*sinf(a),1.53+.49*cosf(p),.72*cosf(2*a)+.65*open+.6*r.air);
        r.rod(root,mid,.36,.32,lapis,.29,4);
        r.rod(mid-Z*.18,tip,.23,.225,r.accent,power(r),2);
    }
    V pearl=hood+v(0,2.37+shot*1.17,.18);
    r.rod(hood,pearl,.51,.52,tire,.34,4);
    float size=.45f+.37f*r.charge;
    r.oval(pearl,v(size,size,size),bone,power(r));
    for(float s:{-1.f,1.f})r.foot(v(s,.63,core.z-4.45));
}

// Argus carries a central eye on a spindle of black glass. The pinions
// display rows of watching eyes, each with its own blink and gaze timing.
void oracle(Rig3& r){
    constexpr V violet{.196f,.094f,.299f},wine{.55f,.074f,.25f},sun{1,.755f,.18f};
    float flare=wave(r.alt),shot=snap(r.attack),f=r.flight;
    V center=v(.19*sinf(3*r.t),-.55*shot,5.21+.25*sinf(3*r.t)+.37*r.air);
    r.oval(center,v(1.76,1.18,2.78),violet,.24,5);
    r.oval(center-Z*1.59,v(1.42,1.25,1.91),wine,.22,1,pi);
    V pupil=center+Y*(.66+.43*shot);
    lens(r,pupil,1.31,r.accent,.43*r.charge);
    for(int i=0;i<16;i++){
        float a=tau*i/16+.35*r.t;
        V n=v(cosf(a),0,sinf(a));
        V p=center+n*1.43+Y*.99;
        r.rod(p,p+n*(.6+.36*flare),.16,.12,sun,.28,1,Y);
    }
    for(float s:{-1.f,1.f}){
        V shoulder=center+X*(s*1.28);
        for(int j=0;j<2;j++){
            float beat=sinf(7*r.t+.85*j);
            V hinge=shoulder+v(s*(1.47+.52*f),-.15,j?-.91:1.46);
            V end=hinge+v(s*(1.59+1.61*f+flare),-.55-.72*f,(j?-1.84:1.96)+(.27+.81*f)*beat);
            r.rod(shoulder,hinge,.53,.49,wine,.22,4);
            r.rod(hinge,end,.44,.52,sun,.22,1,Y);
            for(int i=0;i<5;i++){
                float t=i*.2f;
                V base=mix(hinge,end,t);
                V tip=base+v(s*(2.51-1.07*t+.46*flare),-.74-.22*i,(j?-1.89:-1.32)+.52*t+.6*beat*f);
                r.rod(base,tip,.67,.38,i%2?wine:violet,.25,5,Z);
                r.rod(mix(base,tip,.47),tip+(tip-base)*.08,.19,.12,r.accent,power(r),2,Y);
                if(i%2==0){
                    V eye=mix(base,tip,.38)+Y*.33;
                    float blink=std::pow(std::max(0.f,cosf(2.1f*r.t+2*t+j+s)),18.f);
                    lens(r,eye,.34+.08*t,sun,blink);
                }
            }
        }
    }
    for(int i=0;i<7;i++){
        float a=tau*i/7+1.6*r.t;
        V stem=center+circle(a)*1.05-Z*1.57;
        V p=stem+circle(a+.64)*(1.11+.35*flare)-Z*1.73;
        V tip=p+circle(a+2.1)*1.26-Z*(1.09+.31*cosf(a+2*r.t));
        r.rod(stem,p,.39,.31,violet,.27,4);
        r.rod(p,tip,.24,.19,wine,.31,2);
        r.oval(tip,v(.21,.21,.26),r.accent,power(r));
    }
}
}
void forgeHero(Rig3& r,int id){
    switch(id){
        case 7: wheelBot(r);break;
        case 10: magnetic(r);break;
        case 11: surgeon(r);break;
        case 12: phoenix(r);break;
        case 13: hound(r);break;
        case 14: pegasus(r);break;
        case 15: tank(r);break;
        case 16: hovercraft(r);break;
        case 17: tiltrotor(r);break;
        case 18: squid(r);break;
        case 19: nautilus(r);break;
        case 20: oracle(r);break;
    }
}
