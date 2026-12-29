#include "fauna.hpp"

//        Healing   Bite   Senses  Speed   Join   Quiet  Day Night Group
//       kill dawn                                  (seconds)
const balance::Profile balance::levels[3]={
    {1,20,1.55f,.97f,1.44f,.40f,20,54,17,3},
    {1,15,1.90f,1.f,1.49f,.60f,18,58,15,4},
    {0,15,2.15f,1.10f,1.58f,.75f,15,45,15,4}
};


namespace {
using C=Critter;
constexpr V up{0,0,1};
constexpr float tau=6.2831853f;
V flat(V v){v.z=0;return v;}
V bearing(float a){return {steady::cos(a),steady::sin(a),0};}
bool ambush(int i){return i==8||i==9||i==10||i==18||i==21||i==25||i==27||i==28;}
bool lunges(int i){return i==5||i==7||i==8||i==13||i==17||i==22||i==26||i==29||i==31||i==32||i==34||i==37||i==39;}
float turn(float a,float dest,float max){
    return a+clamp(std::remainder(dest-a,tau),-max,max);
}
float height(int i){
    constexpr float factors[]={.22f,.16f,.13f,.14f,.086f,.24f,.24f,.26f,.28f,.41f,.27f,
       .26f,.32f,.23f,.21f,.26f,.245f,.235f,.15f,.23f,
       .22f,.18f,.31f,.21f,.24f,.15f,.26f,.29f,.24f,.106f,.16f,.32f,
       .26f,.25f,.23f,.26f,.24f,.25f,.24f,.27f};
    static_assert(std::size(factors)==speciesCount);
    return factors[i]*wildlife[i].length;
}
}
float Fauna::random(){
    rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
    return float(rng>>8)/16777216.f;
}
V Fauna::center(int i)const{
    const auto& a=actors[i];
    if(!a.climb.active)return a.feet+up*(height(i)+a.hop);
    return a.feet+up*(height(i)*steady::cos(a.climb.tilt)+a.hop)-bearing(a.yaw)*(height(i)*steady::sin(a.climb.tilt));
}
float Fauna::size(int i)const{return .32f*wildlife[i].length;}
float Fauna::reach(int i)const{
    const float bite=wildlife[i].length*.48f+m.radius+.002f;
    switch(i){
        case 5: return bite+.032f;
        case 7: return bite+.043f;
        case 8: return bite+.051f;
        case 9: return bite+.054f;
        case 13:return bite+.036f;
        case 14:return bite+.009f;
        case 17:return bite+.058f;
        case 18:return bite+.074f;
        case 22:return bite+.044f;
        case 24:return bite+.043f;
        case 25:return bite+.026f;
        case 26:return bite+.052f;
        case 28:return bite+.043f;
        case 29:return bite+.023f;
        case 30:return bite+.049f;
        case 31:return bite+.018f;
        case 32:return bite+.03f;
        case 34:return bite+.037f;
        case 36:return bite+.014f;
        case 37:return bite+.047f;
        case 39:return bite+.038f;
        default:return bite;
    }
}
void Fauna::start(int tier,uint32_t randomSeed){
    difficulty=std::clamp(tier,0,2);
    seed=randomSeed?randomSeed:1833;
    enabled=true;
    reset();
}

V Fauna::nest(int i){
    V at=wildlife[i].home;
    if(!airborne(i)){
        // If its shelf was destroyed, use the next intact floor below it.
        Hit h=m.ray(at+up*.003f,-up,3.f);
        if(h.piece>=0)at.z=h.point.z+.000036f;
    }
    return at;
}
bool Fauna::secluded(int i,V at){
    // The widest view on offer is 3440 x 1440 at night, 62.4 degrees from the
    // centre to a corner. Use that cone for every window, so the same seed and
    // inputs replay alike whatever the display shape.
    constexpr float viewCone=.46f;
    if(len(at-m.pose.center)<.48f)return false;
    for(V p:{at,at+up*height(i)})
        if(dot(unit(p-m.camera.eye),m.camera.forward)>viewCone&&!blocked(m.camera.eye,p))return false;
    return true;
}
void Fauna::spawn(int i,V at){
    auto& a=actors[i];a={};
    a.spawned=true;
    // Spread departures across the opening minute, with no player query.
    a.nextFlight=time+14.f+float((seed+i*13u)%31u);
    a.feet=a.home=at;a.hp=maxHP;a.yaw=random()*tau;
    a.voice=.4f+random()*2;a.sense=.08f*random();
    a.turn=random()>.5f?1:-1;
    enter(i,ambush(i)||i==0||i==5||i==17?C::Rest:C::Patrol);
    if(i==0){a.yaw=.45f;a.delay=3.6f;}
    a.phase=random();
}

bool Fauna::refill(int i){
    const auto& a=actors[i];
    if(!a.spawned||a.hp>0||a.age<a.delay)return false;
    const V at=nest(i);
    if(!secluded(i,at))return false;
    spawn(i,at);
    return true;
}
void Fauna::returnFallen(){
    // Ten checks a second are enough to notice that the player looked away.
    nextReturn=time+.1f;
    for(int i=0;i<speciesCount;++i)if(actors[i].returning)refill(i);
}

void Fauna::reset(){
    pace={};rng=seed;time=nextReturn=0;kills=0;day=1;daylightBlend=-1;
    population=tierCount(difficulty);
    maxHP=tierHP(difficulty);
    // Shuffle without replacement. Allocate one per travel region first,
    // then guarantee a few airborne hunters even in a ten-animal run.
    std::array<int,speciesCount> order{};
    std::array<bool,9> occupied{};
    for(int i=0;i<speciesCount;++i){
        order[i]=i;
        std::swap(order[i],order[std::min(i,int(random()*(i+1)))]);
        actors[i]={};
        actors[i].state=C::Down;
    }
    int active=0,wings=0;
    auto add=[&](int i){
        spawn(i);
        occupied[wildlife[i].location]=true;
        active++;wings+=airborne(i);
    };
    // Start with one flyer over the living room, a large open territory.
    for(int i:order)if(airborne(i)&&wildlife[i].location==0){add(i);break;}
    for(int i:order)if(!occupied[wildlife[i].location])add(i);
    for(int i:order)if(airborne(i)&&!actors[i].spawned&&wings<population/5)add(i);
    for(int i:order)if(active<population&&!actors[i].spawned)add(i);
    onTravel();
}

void Fauna::morning(int daySeconds){
    navigation.prepare(m.geometry);
    director.assess=director.menace=director.hold=director.relax=0;
    director.backstage=director.hasSector=director.needsScout=false;
    director.reportAge=-1;director.stage=0;director.habit=0;
    director.anchor=director.previousStep=m.pose.center;
    pace.live=true;
    pace.morning(day,difficulty,daySeconds);
    grace=pace.relief;
    director.pulse=grace;
}
void Fauna::heal(int points,bool trait){
    if(health<=0||points<=0)return;
    // Kills restore all skill timers. The small daily healing pool keeps
    // repeated free casts from erasing a whole night of damage.
    if(trait&&pace.live)points=std::min(points,pace.traitHP);
    const int restored=std::min(100-health,points);
    if(trait&&pace.live)pace.traitHP-=restored;
    health+=restored;
    pace.stats.healing+=restored;
    if(trait)pace.stats.traitHealing+=restored;
}
void Fauna::updatePacing(int phase,float seconds){
    if(!pace.live)return;
    if(phase!=pace.light){
        // Allow the phase to establish itself before its first dispatch.
        pace.nextWave=seconds+(phase==2?3.f:7.f);
    }
    pace.light=phase;pace.age=seconds;
    pace.wake=day==1?.40f+.60f*clamp(seconds/pace.ramp,0,1):1.f;
    grace=std::max(0.f,pace.relief-seconds);
}
int Fauna::biteDamage(int i)const{
    return std::clamp(int(std::lround(wildlife[i].damage*pace.bite*pace.wake)),1,42);
}
void Fauna::dawn(){
    if(pace.live){
        const int old=maxHP;
        maxHP=balance::hp(tierHP(difficulty),day);
        // Keep damage to survivors. Only fresh, fully healed animals grow.
        for(auto& a:actors)if(a.spawned&&a.hp==old)a.hp=maxHP;
        heal(balance::levels[difficulty].dawnHeal);
        director.pressure=0;director.radio=grace;director.trail={};director.next=0;
        for(int i=0;i<speciesCount;++i){
            auto& a=actors[i];
            if(!a.hp)continue;
            a.report=a.seen=0;a.visible=a.heard=false;
            if(a.state!=C::Rest&&a.state!=C::Patrol)enter(i,C::Return);
        }
    }
    for(auto& a:actors)if(a.spawned&&a.hp<=0)a.returning=true;
    returnFallen();
}
void Fauna::onTravel(){
    health=100;slayer=hitId=focus=-1;previous=m.pose.center;
    director={};director.anchor=director.previousStep=m.pose.center;
    director.pulse=8.f-1.5f*difficulty;
    grace=2.8f;velocity={};noise=stun=flash=lastHit=hitMarker=0;
    for(int i=0;i<speciesCount;i++){
        auto& a=actors[i];
        a.visible=a.heard=false;a.seen=0;a.track={};a.report=0;a.scentTime=-1;
        if(a.hp>0&&a.state!=C::Rest&&a.state!=C::Patrol)enter(i,C::Return);
    }
}
void Fauna::emit(int i,int kind,float gain){
    if(!audio)return;
    V d=center(i)-m.pose.center;
    audio->play(i,kind,len(d),dot(unit(d),m.camera.right),gain);
}
void Fauna::enter(int i,C::State state){
    auto& a=actors[i];const auto& s=wildlife[i];
    if(state==C::Chase&&a.state!=state)++pace.stats.hunts;
    if(state==C::Attack)++pace.stats.attacks;
    if(state!=C::Search){
        a.climb={};a.assigned=false;a.report=0;a.path.clear();a.path.failures=0;
    }
    a.waypoint=0;
    a.state=state;a.age=0;a.phase=0;a.hop=0;a.blocked=0;
    a.clip=state==C::Search||state==C::Return?1:state==C::Recover?0:
           state==C::Down?5:int(state);
    a.origin=a.feet;
    switch(state){
    case C::Rest:
        a.delay=(ambush(i)?7.f:1.1f)+(i==5?5.f:2.9f)*random();
        break;
    case C::Patrol:{
        float span=i==0?.072f:ambush(i)?.048f:airborne(i)?.162f:
                   (i==16||i==17||i==19||i>=38)?.26f:.138f;
        // Fix the order of the two draws, here and below. See Director.
        const V heading=bearing(random()*tau);
        a.goal=a.home+heading*(span*(.4f+.6f*random()));
        if(airborne(i))a.goal.z+=.058f*random()-.015f;
        a.delay=2.5f+random()*3.5f;
        // Alternate local foraging and longer crossings over the open floor.
        // Goals are still subject to the same collision and support probes.
        if(++a.legs%3==0){
            int leg=(a.legs/3-1)%3;
            static constexpr V mouse[]={{1.515f,-.084f,0},{.987f,.294f,0},{1.883f,.484f,0}};
            static constexpr V shrew[]={{4.75f,.448f,.04f},{4.63f,-.33f,.04f},{4.94f,.242f,.04f}};
            static constexpr V fly[]={{.388f,-.42f,.592f},{.086f,-.255f,.632f},{.374f,.149f,.551f}};
            static constexpr V field[]={{1.44f,-.17f,0},{.82f,.24f,0},{.55f,-.33f,0}};
            if(i==38){a.goal=field[leg];a.delay=8.f;}
            if(i==16||i==19||(i==11&&!a.visits)){
                a.goal=i==16?mouse[leg]:i==19?shrew[leg]:fly[leg];
                a.delay=8.f;
            }
        }
        break;
    }
    case C::Alert:
        a.delay=(i==1?.34f:i==17?.59f:i==8?.34f:.19f)+.11f*random();
        a.turn=-a.turn;emit(i,1);break;
    case C::Attack:
        a.aim=m.pose.center;
        if(pace.live&&a.visible){
            // Lock a short lead at windup. A reversal or jump still evades.
            V lead=a.track*(s.windup*.92f);
            if(len(lead)>.075f)lead=unit(lead)*.075f;
            a.aim+=lead;
        }
        a.forward=unit(airborne(i)?a.aim-center(i):flat(a.aim-center(i)),bearing(a.yaw));
        a.yaw=steady::atan2(a.forward.y,a.forward.x)+(i==3?tau*.5f:0);
        a.hits=0;a.delay=s.windup;
        a.cooldown=s.windup+(i==19?.27f:.13f)+s.recovery;
        emit(i,2);break;
    case C::Recover:
        a.delay=a.cooldown;break;
    case C::Search:
        a.goal=a.last;
        break;
    case C::Hurt:a.delay=i==16?.46f:i==38?.38f:.19f;break;
    case C::Down:a.delay=.32f;break;
    default: break;
    }
}
bool Fauna::blocked(V a,V b){
    V d=b-a;
    return len(d)>.0002f&&m.ray(a,d,len(d)-.0001f).piece>=0;
}
void Fauna::alarm(V source){
    noise=.36f;noiseAt=source;if(!pace.live)grace=0;
}
// Ray against the body envelope and the *same* intact mesh used by the player.
// Each elongated target is approximated by three spheres along its spine.
Hit Fauna::trace(V origin,V dir,float limit){
    Hit h=m.ray(origin,dir,limit);
    if(!enabled)return h;
    dir=unit(dir);
    for(int i=0;i<speciesCount;i++){
        const auto& a=actors[i];if(a.hp<=0)continue;
        V body=center(i),axis=(a.climb.active?bearing(a.yaw)*steady::cos(a.climb.tilt)+up*steady::sin(a.climb.tilt):bearing(a.yaw))*(.236f*wildlife[i].length);
        float r=.76f*size(i)+.0012f;
        for(V c:{body-axis,body,body+axis}){
            V q=c-origin;
            float t=dot(q,dir),discriminant=r*r-dot(q,q)+t*t;
            if(discriminant<0||t<0)continue;
            float near=std::max(.0001f,t-std::sqrt(discriminant));
            if(near>=h.distance)continue;
            V p=origin+dir*near;h={-1,p,unit(p-c,-dir),near,i};
        }
    }
    return h;
}
void Fauna::blast(V p,float radius,int direct,int power,uint64_t volley){
    if(!enabled||power<=0)return;
    // Clear floor seams only when the lift stays on this side of the ceiling.
    constexpr float lift=.00025f;
    const V sight=m.ray(p,up,lift).piece<0?p+up*lift:p;
    for(int i=0;i<speciesCount;i++){
        auto& a=actors[i];if(a.hp<=0||(!volley&&a.guard>0))continue;
        float d=std::max(0.f,len(center(i)-p)-size(i));
        // Delayed shots only keep the direct-hit bonus if the animal is
        // still in the contact envelope when the stored impact goes off.
        const bool contact=i==direct&&d<=size(i)+.002f;
        if(!contact&&(d>radius||blocked(sight,center(i))))continue;
        // The inner two thirds count as a full hit. At the very edge the
        // splash is still 40%. Repeated bolts can improve an earlier graze,
        // but a cast can never apply more than one full hit to one target.
        const float edge=clamp(3*d/std::max(radius,.0001f)-2,0,1);
        int damage=int(power*(contact?1.f:1.f-.6f*edge)+.5f);
        if(volley){
            C::Contact* match=nullptr;
            for(auto& hit:a.contacts)if(hit.volley==volley){match=&hit;break;}
            if(!match){
                match=&a.contacts[a.nextContact++%a.contacts.size()];
                *match={volley,0};
            }
            if(damage<=match->applied)continue;
            damage-=match->applied;
            match->applied+=damage;
        }else a.guard=.065f;
        a.hp=std::max(0,a.hp-damage);
        a.report=0;
        // An off-screen splash is a disturbance at the impact point.
        // Only the next sight sample may refresh the player's position.
        a.last=p;a.seen=wildlife[i].memory;hitMarker=.27f;hitId=i;
        emit(i,3);
        if(!a.hp){
            ++kills;enter(i,C::Down);
            // A death cry describes the fallen creature, never its killer.
            // Share the local radio budget so one volley cannot summon a map.
            if(pace.live&&grace<=0&&!cloaked&&director.radio<=0&&director.pressure<.66f){
                const V offset=bearing(random()*tau);
                const V cue=center(i)+offset*(.048f+.045f*random());
                dispatch(cue,i,1+(difficulty==2),pace.wake);
                director.radio=4.f-difficulty;
            }
        }
        // A tap still deals damage, but cannot lock all opponents in
        // hit-stun or cancel a telegraphed strike. A heavy hit may interrupt
        // one windup, without resetting the defender's attack cooldown.
        else if(a.poise<=0&&a.state!=C::Recover&&(a.state!=C::Attack||damage>=60)){
            a.poise=1.5f;enter(i,C::Hurt);
        }
    }
}
// The theater profile is the baseline. Daylight changes continuously with
// the room shader. A phosphor change affects the player display only.
float Fauna::sightFactor(int light)const{
    if(light==2)return .68f;
    float warm=daylightBlend>=0?clamp(daylightBlend,0,1):float(light==1);
    return 1.36f-.36f*warm;
}
float Fauna::hearingFactor(int light)const{
    if(light==2)return 1.55f;
    float warm=daylightBlend>=0?clamp(daylightBlend,0,1):float(light==1);
    return .64f+.36f*warm;
}

// A radio dispatch authorizes a search of an area and nothing more. In
// particular, no recipient gets the origin, a scent refresh, or a strike.
// An independently sensed contact takes priority even during a sweep.
void Fauna::dispatch(V hint,int sender,int count,float radius){
    auto& d=director;
    if(pace.live&&d.backstage)return;
    for(int role=0;role<count;++role){
        float best=1e6f;
        int id=-1;
        for(int i=0;i<speciesCount;i++){
            const auto& a=actors[i];
            if(a.withdraw>0||a.excluded>0||i==sender||!a.hp||a.drop>0||a.visible||a.heard||a.seen>0||a.report>0)continue;
            if(a.state!=C::Rest&&a.state!=C::Patrol&&a.state!=C::Return)continue;
            const V offset=hint-a.feet;
            const float range=len(offset);
            if(range>radius||(!airborne(i)&&std::abs(offset.z)>.113f))continue;
            if(ambush(i)&&range>.28f)continue;
            // Use travel time, with a mild random tie break. A mob of
            // nearest neighbors shouldn't always answer every dispatch.
            float eta=range/wildlife[i].speed;
            if(eta>22.f)continue;
            float score=eta*(.88f+.24f*random())+(airborne(i)?.17f:0);
            if(score<best){best=score;id=i;}
        }
        if(id<0)break;
        auto& a=actors[id];
        // Leader checks the clue, the second hunter cuts ahead of a
        // repeated heading, third takes the opposite side of the trail.
        V lead=unit(d.heading,bearing(a.yaw));
        V wing=cross(up,lead);
        a.role=role;
        a.report=clamp(2.7f+1.38f*best,3.5f,24.f);
        a.sweep=0;
        enter(id,C::Search);
        a.clue=hint;
        if(role==1)a.clue+=lead*(.067f+.14f*d.habit)+wing*.073f;
        if(role==2)a.clue-=wing*.116f;
        if(role>=3)a.clue+=bearing(role*2.4f)*.13f;
        if(role==0)++pace.stats.dispatches;
        a.goal=a.clue;
        ++d.alerts;
    }
}

void Fauna::followScent(int i){
    if(cloaked)return;
    auto& a=actors[i];
    if(a.visible||a.heard||a.report>0||a.seen<=0||airborne(i))return;
    // Short-lived, spatial evidence only. An enemy cannot park on one mark
    // and keep renewing it, or smell a new trail through solid furniture.
    const auto& d=director;
    for(int n=0;n<int(d.trail.size());++n){
        int j=(d.next+int(d.trail.size())-n-1)%int(d.trail.size());
        const auto& mark=d.trail[j];
        if(mark.time<=a.scentTime||time-mark.time>2.6f)break;
        float range=(i==20||i==16||i==17||i==19||i==38)?.133f:.078f;
        if(len(mark.area-center(i))>range||blocked(center(i),mark.area))continue;
        a.scentTime=mark.time;a.goal=a.last=mark.area;
        a.seen=std::max(a.seen,1.24f-.4f*(time-mark.time));
        break;
    }
}

void Fauna::sense(int i,int light){
    if(cloaked){actors[i].visible=actors[i].heard=false;return;}
    auto& a=actors[i];const auto& s=wildlife[i];
    V from=center(i),d=m.pose.center-from;
    float dist=len(d);
    bool hunting=a.seen>0;
    float sight=(s.sight+(i==14||i==36?.285f*m.pose.charge:0))*
        pace.senses*sightFactor(light)*(hunting?1.32f:1.f);
    bool movement=director.moving||m.pose.charge>.1f;
    float sound=director.moving?(m.flying?1.17f:clamp(m.pose.speed/.305f,0,1.1f)):0.f;
    if(i==9||i==10||i==27)sound=m.pose.grounded?sound*1.55f:0.f;
    bool facing=dot(bearing(a.yaw),unit(flat(d)))>-.35f;
    bool look=dist<sight&&(facing||hunting||ambush(i)||dist<sight*.4f);
    if((i==18||i==9||i==28)&&!movement&&!hunting)look=dist<.6f*reach(i);
    if(!movement&&!hunting&&dist>sight*.52f)look=false;
    a.visible=grace<=0&&look&&!blocked(from,m.pose.center);
    float hearing=s.hearing*pace.senses*hearingFactor(light);
    bool shot=noise>0&&len(noiseAt-from)<hearing*2.05f;
    a.heard=grace<=0&&(shot||dist<hearing*sound);
    if(a.visible||a.heard){
        if(a.report>0&&a.state==C::Search){
            // Fresh local evidence gets a full memory interval even if
            // this animal has already spent a long time following a cue.
            a.age=0;a.path.clear();a.path.reconsider=0;a.path.failures=0;
        }
        a.assigned=false;a.report=0;
        if(a.visible){
            a.last=m.pose.center;a.track=velocity;a.seen=s.memory;
        }else{
            V at=shot?noiseAt:m.pose.center;
            a.last=at+bearing(random()*tau)*clamp(len(at-from)*.17f,.004f,.04f);
            a.track=director.heading*(.095f*director.habit);
            a.seen=std::max(a.seen,s.memory*.67f);
        }
        // Dropping off a low wall can put the player in biting range
        // without moving far enough to count as a new search area.
        if(a.foiled>0&&((a.visible&&dist<reach(i))||len(m.pose.center-a.quarry)>.05f))a.foiled=0;
        if(a.foiled<=0&&(a.state==C::Rest||a.state==C::Patrol||a.state==C::Return)){
            if((i!=10&&i!=27)||dist<.18f)enter(i,C::Alert);
            if( (pace.live||director.moving)&&director.radio<=0&&director.pressure<.45f&&
                (!pace.live||random()<pace.join*pace.wake)){
                const V offset=bearing(random()*tau);
                V hint=a.last+offset*(.08f+.067f*random());
                hint.z=std::round(hint.z/.06f)*.06f+.029f;
                dispatch(hint,i,1+(difficulty==2),pace.live?1.2f:100.f);
                director.radio=5.5f-difficulty;
                director.pulse=std::max(director.pulse,3.f);
            }
        }
    }else if(a.state==C::Search)followScent(i);
}

// Local steering samples a short fan before each advance. Use the current
// triangle mask for the entire step, toe clearance and landing contact, so a
// removed shelf stops carrying its residents without a second navigation mesh.
void Fauna::steer(int i,V target,float speed,float dt,bool commit){
    auto& a=actors[i];const auto& s=wildlife[i];
    const bool flies=airborne(i);
    V d=target-a.feet;
    if(!flies)d.z=0;
    if(a.state==C::Chase||a.state==C::Search)speed*=pace.speed*(pace.live&&pace.light==2?1.18f:1.f);
    float step=std::min(speed*dt,len(d));
    if(step<.000001f)return;
    V direction=unit(d);
    if(!commit&&a.retreat>0)direction=a.course;
    float radius=std::max(.0018f,size(i)*.72f),rise=clamp(.11f*s.length,.0017f,.009f);
    float clearance=std::max(.0011f,height(i)*.8f);
    constexpr float offsets[]={0,.68f,-.68f,1.26f,-1.26f,1.74f,-1.74f};
    for(float offset:offsets){
        if(commit&&offset)break;
        V u=rotate(direction,up,offset*a.turn);
        if(flies&&std::abs(offset)>1.6f)u=unit(flat(u)+up*(offset>0?.85f:-.85f));
        V next=a.feet+u*step;
        if(!apartmentBounds::contains(next))continue;
        V start=a.feet+up*clearance;
        if(m.ray(start,u,step+radius).piece>=0)continue;
        if(flies){
            if(m.ray(next+up*clearance,-up,clearance+.00025f).piece>=0)continue;
        }else{
            auto ground=m.ray(next+up*rise,-up,rise*2.3f);
            if(ground.piece<0||ground.normal.z<.65f)continue;
            next.z=ground.point.z+.000036f;
        }
        if(offset){
            a.course=u;a.retreat=.105f;
        }
        a.yaw=turn(a.yaw,steady::atan2(u.y,u.x),dt*(i==17?6.f:14.f));
        a.feet=next;
        a.blocked=0;
        return;
    }
    a.blocked+=dt;a.retreat=0;
    if(a.blocked>.26f){a.turn=-a.turn;a.blocked=0;
        if(a.state==C::Patrol)enter(i,C::Rest);
    }
}
void Fauna::strike(int i){
    auto& a=actors[i];const auto& s=wildlife[i];
    V from=center(i),d=m.pose.center-from;
    if(cloaked||grace>0||health<=0||blocked(from,m.pose.center))return;
    float range=reach(i)+.0015f;
    if(lunges(i))range=m.radius+.53f*s.length+.004f;
    if(len(d)>range)return;
    if(i==9||i==18||i==24||i==28||i==30){
        // A cast or tongue flick has a narrow lane fixed at the windup.
        V line=unit(a.aim-(a.origin+up*height(i)));
        if(dot(line,d)<0||len(cross(line,d))>m.radius+.008f)return;
    }else if(dot(a.forward,unit(d))<-.2f&&len(d)>m.radius+size(i))return;
    const int damage=biteDamage(i);
    if(guarded){pace.stats.prevented+=damage;return;}
    ++pace.stats.hits;
    pace.stats.damage[pace.light]+=std::min(health,damage);
    health=std::max(0,health-damage);slayer=i;flash=.36f;lastHit=6;
    if(i==9||i==10||i==4)stun=i==9?1.42f:i==10?1.06f:.82f;
    if(i==24||i==25||i==27||i==30||i==36)stun=i==27?1.25f:.83f;
    if(i==12)a.hp=std::min(a.hp+7,maxHP);
}
// Independently visit feeding and landing sites. These are fixed, open
// shafts in the room mesh, not samples of the player's location. Check all
// three segments against the same current surface mask used for steering.
// A fresh sighting or sound can interrupt at any point via enter().
bool Fauna::crossRoom(int i,float dt){
    auto& a=actors[i];
    if(!a.waypoint){
        if(time<a.nextFlight)return false;
        a.nextFlight=time+4.f;
        constexpr V destinations[]={
            {1.57f,.32f,.044f},{.33f,-.166f,.519f},{.69f,-.348f,.043f},
            {1.485f,-.291f,.041f},{2.055f,-.766f,.793f},{-.101f,.66f,.044f},
            {2.54f,.568f,.047f},{4.641f,.111f,.084f},{4.557f,-.47f,.084f}};
        V above=a.feet;above.z=1.36f;
        if(blocked(center(i),above))return false;
        int first=int(random()*std::size(destinations));
        for(unsigned j=0;j<std::size(destinations);++j){
            V dest=destinations[(first+j)%std::size(destinations)];
            if(len(flat(dest-a.feet))<.35f)continue;
            // A broken tabletop can leave a feeding site suspended well
            // above the next surface. Follow the terrain, even in an empty
            // room. No player position is consulted by this patrol.
            if(dest.z>.4f){
                Hit surface=m.ray(dest,-up,1.f);
                if(surface.piece<0)continue;
                if(dest.z-surface.point.z>.072f)dest.z=surface.point.z+.039f;
            }
            V approach=dest;approach.z=above.z;
            if(blocked(above,approach)||blocked(approach,dest))continue;
            a.route={above,approach,dest};a.waypoint=1;
            a.age=0;a.delay=65.f;
            break;
        }
        if(!a.waypoint)return false;
    }
    const V goal=a.route[a.waypoint-1];
    steer(i,goal,wildlife[i].speed*.84f,dt);
    if(!a.waypoint)return true;
    if(a.age>65.f){
        a.nextFlight=time+8.f;enter(i,C::Patrol);
    }else if(len(a.feet-goal)<.012f&&++a.waypoint==4){
        a.home=goal;++a.visits;
        a.nextFlight=time+11.f+random()*17.f+5.f*(2-difficulty);
        enter(i,C::Patrol);
    }
    return true;
}
void Fauna::think(int i,float dt,int light){
    auto& a=actors[i];const auto& s=wildlife[i];
    bool flies=airborne(i);
    float dist=len(m.pose.center-center(i));
    a.age+=dt;a.seen-=dt;a.sense-=dt;a.voice-=dt;a.retreat-=dt;
    if(a.state==C::Down){a.phase=clamp(a.age/a.delay,0,.999f);return;}
    if(a.climb.active){advanceClimb(i,dt);return;}
    if(!flies){
        const float fall=std::min(1.7f,a.drop+dt*5.8f);
        Hit ground=m.ray(a.feet+up*.0008f,-up,.0015f+dt*fall);
        if(ground.piece<0){
            a.drop=fall;a.feet.z-=fall*dt;a.hop=0;
            if(a.feet.z<-.09f){a.hp=0;enter(i,C::Down);}
            return;
        }
        if(a.drop>0){a.home=a.feet;a.home.z=ground.point.z+.000036f;enter(i,C::Rest);}
        a.drop=0;a.feet.z=ground.point.z+.000036f;
    }
    if(a.dread>0){
        a.dread=std::max(0.f,a.dread-dt);
        a.clip=5;a.phase=.18f+.05f*steady::sin(16.f*time);
        if(!a.dread)enter(i,C::Return);
        return;
    }
    if(a.sense<=0){
        sense(i,light);
        a.sense=dist>.6f?.23f:dist>.19f?.087f:.04f;
    }
    if(a.voice<=0&&a.state!=C::Attack&&a.state!=C::Hurt){
        bool still=a.state==C::Rest&&a.clip==0;
        if(dist<.85f)emit(i,0,still?.48f:1.f);
        a.voice=still?3+random()*4:flies?.68f:.38f+.34f*random();
    }
    float t=time+i*1.27f;
    const V goal=a.last-up*height(i);
    const V heading=unit(flat(goal-a.feet),bearing(a.yaw));
    V side=cross(up,heading)*a.turn;
    switch(a.state){
    case C::Rest:
        if(flies){
            // Landing and a short rest are separate from hunting in the air.
            auto floor=m.ray(a.feet+up*.001f,-up,.24f);
            if(floor.piece<0||floor.normal.z<.77f){enter(i,C::Patrol);break;}
            a.feet.z=std::max(floor.point.z+.00035f,a.feet.z-dt*.13f);
            a.clip=a.feet.z>floor.point.z+.0004f?1:0;
        }
        if(a.age>=a.delay)enter(i,C::Patrol);
        break;
    case C::Patrol:{
        if(flies&&crossRoom(i,dt))break;
        V dest=a.goal;
        float speed=.36f*s.speed;
        if(i==0)dest+=side*(.007f*steady::sin(t*7.8f));
        if(i==2||i==4)dest+=side*(.011f*steady::sin(t*10));
        if(i==6&&std::fmod(t,.61f)>.38f)speed=0;
        if(i==7||i==22){float arc=std::max(0.f,steady::sin(10*t));a.hop=.009f*arc;speed*=arc*2.5f;}
        if(flies){
            dest+=bearing(t*(i==15?5.1f:2.7f))*(i==15?.018f:.032f);
            dest.z+=.019f*steady::sin(t*3.18f);
            speed=s.speed*.54f;
        }
        steer(i,dest,speed,dt);
        if(a.age>a.delay||len(a.goal-a.feet)<.007f){
            if(flies&&a.legs%4==0){
                // Perch only when there is a clear surface directly underneath.
                Hit perch=m.ray(a.feet+up*.001f,-up,.23f);
                if(perch.piece>=0&&perch.normal.z>.77f){
                    a.goal=perch.point+up*.00035f;
                    enter(i,C::Rest);
                }else enter(i,C::Patrol);
            }else if(ambush(i))enter(i,C::Return);
            else enter(i,flies||random()<.33f?C::Patrol:C::Rest);
        }
        break;
    }
    case C::Alert:
        a.yaw=turn(a.yaw,steady::atan2(heading.y,heading.x),dt*10);
        if(i==1&&!light&&dist>.024f)steer(i,a.feet-heading*.035f,s.speed*.56f,dt);
        if(i==5&&a.age<.15f)a.hop=.001f*steady::sin(20*a.age);
        if(a.age>a.delay)enter(i,a.visible?C::Chase:C::Search);
        break;
    case C::Search:{
        if(a.visible){enter(i,C::Chase);break;}
        bool radio=a.report>0;
        if(!radio&&(a.seen<=0||a.age>s.memory+1.f)){enter(i,C::Return);break;}
        if(a.heard)a.goal=a.last+a.track*.34f;
        a.sweep-=dt;
        if(a.sweep<=0&&len(flies?a.goal-a.feet:flat(a.goal-a.feet))<.016f){
            const V at=radio?a.clue:a.last;
            const V offset=bearing(tau*random());
            a.goal=at+offset*(.023f+(.046f+.017f*a.role)*random());
            if(flies)a.goal.z+=.027f*random();
            a.sweep=.19f;
        }
        if(radio&&director.pressure>.89f&&a.age>.75f){
            a.report=0;enter(i,C::Return);break;
        }
        if(pace.live&&navigation.ready())investigate(i,dt);
        else steer(i,a.goal,s.speed*(radio?.82f:.64f),dt);
        break;
    }
    case C::Return:
        steer(i,a.home,.51f*s.speed,dt);
        if(len(a.home-a.feet)<.008f||a.age>4.5f)enter(i,C::Rest);
        break;
    case C::Hurt:
        if(i==16)steer(i,a.feet-heading*.03f,s.speed*.76f,dt);
        if(i==38)steer(i,a.feet+side*.041f-heading*.032f,s.speed*.91f,dt);
        if(a.age>a.delay)enter(i,a.visible?C::Chase:C::Search);
        break;
    case C::Chase:{
        if(!a.visible||a.seen<=0){enter(i,C::Search);break;}
        if((i==10||i==27)&&len(a.home-a.feet)>.105f&&dist>.048f){enter(i,C::Return);break;}
        if(i==2&&!light&&a.age>1.12f&&dist>.066f){enter(i,C::Return);break;}
        if(dist<reach(i)&&a.cooldown<=0&&grace<=0&&!blocked(center(i),m.pose.center)){
            enter(i,C::Attack);break;
        }
        if(pace.live&&navigation.ready()&&pursue(i,dist-reach(i),dt))break;
        V dest=goal;
        float speed=s.speed,blend=clamp((dist-reach(i))/.083f,0,1);
        // Tactics operate on the last perceived position and velocity. Shrink
        // flanks and orbits near contact to give every species a closing path.
        switch(i){
        case 0: speed*=noise>0?1.35f:1.f; break;
        case 1: dest+=side*(.063f*blend*std::max(0.f,1.f-a.age));break;
        case 2: dest+=side*(.033f*steady::sin(t*18)*blend);speed*=light?1.17f:.79f;break;
        case 3: dest+=side*(.046f*blend)-flat(a.track)*(.076f*blend);break;
        case 4: speed*=clamp(.43f+2.2f*a.age,.43f,1.08f);dest+=a.track*(.24f*blend);break;
        case 5: speed*=.64f;break;
        case 6: speed*=std::fmod(a.age,.48f)<.3f?1.58f:.055f;break;
        case 7: a.hop=.016f*std::max(0.f,steady::sin(t*14))*blend;speed*=a.hop>0?1.6f:.68f;break;
        case 8: speed*=a.age<.15f?0.f:1.37f;break;
        case 9: speed*=.58f;break;
        case 10:speed*=len(a.home-a.feet)<.035f?1.62f:.84f;break;
        case 11: dest+=up*(.047f*blend)+side*(.046f*steady::sin(t*10)*blend);break;
        case 12: dest+=up*(.031f*blend);speed*=.85f+.21f*steady::sin(t*13);break;
        case 13: dest+=a.track*(.12f*blend);speed*=a.age<.21f?.45f:1.16f;break;
        case 14: dest+=side*(.072f*steady::sin(t*6)*blend);speed*=1+m.pose.charge*.62f;break;
        case 15: dest+=bearing(t*13)*(.043f*blend)+up*(.014f*steady::sin(t*9)*blend);break;
        case 16: dest+=side*(.103f*blend*clamp(1-a.age,0,1));break;
        case 17: dest+=flat(a.track)*(.075f*blend);speed*=clamp(.28f+a.age*1.8f,.28f,1.f);break;
        case 18: speed*=a.age<.28f?.02f:1.22f;break;
        case 19: dest+=side*(.019f*steady::sin(t*16)*blend);break;
        case 20:dest+=flat(a.track)*(.16f*blend)-side*(.015f*blend);speed*=a.scentTime>time-2?1.27f:1;break;
        case 21:speed*=dist<.046f?1.74f:.66f;break;
        case 22:{
            float spring=std::max(0.f,steady::sin(a.age*18.f));
            a.hop=.013f*spring*blend;speed*=.14f+2.4f*spring;break;
        }
        case 23:dest+=side*(.023f*blend*(std::fmod(a.age,.53f)<.265f?1:-1));break;
        case 24:dest+=side*(.034f*blend);speed*=.6f+.45f*std::abs(steady::cos(13.f*t));break;
        case 25:dest+=side*(.067f*blend*(1-clamp(a.age,0,1)));speed*=.86f;break;
        case 26:dest+=flat(a.track)*(.18f*blend);speed*=1+.36f*clamp(len(a.track)*3,0,1);break;
        case 27:dest+=side*(.027f*blend*steady::cos(11*a.age));speed*=a.age<.35f?1.56f:.91f;break;
        case 28:speed*=a.age<.31f?.01f:1.33f;dest+=flat(a.track)*(.08f*blend);break;
        case 29:dest+=side*(.014f*blend*steady::sin(8.f*a.age));speed*=1.09f-.39f*steady::cos(8.f*a.age);break;
        case 30:speed*=.84f+.34f*steady::sin(5.8f*t);break;
        case 31:speed*=std::fmod(a.age,1.15f)<.35f?.02f:1.26f;break;
        case 32:dest+=(bearing(10.f*t)*.035f+up*.039f)*blend;break;
        case 33:dest+=(side*(.05f*steady::sin(8.f*t))+up*(.025f*steady::sin(16.f*t)))*blend;break;
        case 34:dest+=(side*.079f+up*.028f)*(blend*clamp(1.2f-a.age,0,1));break;
        case 35:dest.z+=.012f*blend*(1+steady::sin(19.f*a.age));speed*=.85f+.41f*steady::cos(12.f*t);break;
        case 36:dest+=up*(.038f*blend);speed*=1+.86f*m.pose.charge;break;
        case 37:dest+=a.track*(.21f*blend)+side*(.021f*blend);speed*=clamp(.32f+2.8f*a.age,.32f,1.36f);break;
        case 38:dest+=side*(.09f*blend*steady::sin(4.f*a.age));speed*=a.age<.33f?.87f:1.16f;break;
        case 39:speed*=a.age<.16f?.17f:a.age<.4f?.75f:1.25f;break;
        }
        steer(i,dest,speed,dt);
        break;
    }
    case C::Attack:{
        const float f=a.age/s.windup;
        if(pace.live&&!lunges(i)&&i!=9&&i!=18&&i!=24&&i!=28&&i!=30&&f>.36f&&f<=1.f){
            V end=a.aim-a.forward*(.18f*s.length+.38f*m.radius);
            if(flies)end.z-=height(i);
            if(dot(end-a.feet,a.forward)>0)
                steer(i,end,s.speed*1.6f,dt,true);
        }
        if(lunges(i)&&f>.48f&&f<=1.1f){
            V end=a.aim-a.forward*(.28f*s.length+m.radius*.55f);
            if(flies)end.z-=height(i);
            if(dot(end-a.feet,a.forward)>0)
                steer(i,end,reach(i)*3.f/s.windup,dt,true);
            if(i==7||i==8||i==22||i==26)a.hop=std::max(0.f,steady::sin((f-.48f)*6.04f))*.021f;
        }
        if(f>=1&&!a.hits){a.hop=0;strike(i);a.hits=1;}
        if(i==19&&a.age>s.windup+.155f&&a.hits==1){strike(i);a.hits=2;}
        if(a.age>s.windup+(i==19?.27f:.13f))enter(i,C::Recover);
        break;
    }
    case C::Recover:{
        if(a.age<.32f){
            V end=a.origin-a.forward*(i==19?.033f:.017f);
            if(flies)end=a.origin+up*.049f-a.forward*.024f;
            if(i==13||i==37)end=a.origin+a.forward*.077f+up*.043f;
            steer(i,end,.48f*s.speed,dt);
        }
        if(a.cooldown<=0)enter(i,a.visible?C::Chase:a.seen>0?C::Search:C::Return);
        break;
    }
    case C::Down:break;
    }
    // Time the contact tests to the keyed mandible, jaw and claw poses.
    if(a.state==C::Attack){
        float after=a.age-s.windup;
        if(after<=0)a.phase=(i==19?.43f:.56f)*a.age/s.windup;
        else if(i!=19)a.phase=.56f+.44f*after/.13f;
        else if(after<=.155f)a.phase=.43f+.42f*after/.155f;
        else a.phase=.85f+.15f*(after-.155f)/.115f;
        a.phase=clamp(a.phase,0,.999f);
    }
    else if(a.state==C::Hurt)a.phase=clamp(a.age/a.delay,0,.999f);
    else{
        float hz=a.clip==0?.68f:a.clip==1?1.84f:a.clip==2?1.6f:3.75f;
        if(flies&&a.clip!=0)hz=i==14?3.25f:5.3f;
        a.phase=std::fmod(a.phase+dt*hz*(.91f+.037f*(i%6)),1.f);
    }
}
void Fauna::step(float dt,int light){
    if(!enabled||dt<=0)return;
    if(!pace.live)grace-=dt;
    time+=dt;noise-=dt;flash-=dt;stun-=dt;lastHit-=dt;hitMarker-=dt;
    const V movement=m.pose.center-previous;
    const float speed=len(movement)/dt;
    director.moving=speed>.011f&&speed<2.f;
    velocity=mix(velocity,director.moving?movement/dt:V{},clamp(dt*19,0,1));
    previous=m.pose.center;
    if(!pace.live&&lastHit<=0&&health>0&&health<100){++health;lastHit=.12f;}
    if(time>=nextReturn)returnFallen();
    director.navBudget=1;
    if(!cloaked)direct(dt);
    else if(pace.live){
        // Let pressure subside during Veil without sampling movement.
        assess(dt,0,false);
        director.pressure*=std::max(0.f,1.f-.31f*dt);
    }
    focus=-1;float best=1e4f;
    for(int i=0;i<speciesCount;i++){
        auto& a=actors[i];
        if(a.state==C::Down&&a.age>=a.delay)continue;
        V d=center(i)-m.pose.center;
        float dist=len(d);
        if(audio)audio->track(i,dist,dot(unit(d),m.camera.right));
        a.bank+=dt;a.guard-=dt;
        a.excluded=std::max(0.f,a.excluded-dt);a.withdraw=std::max(0.f,a.withdraw-dt);
        a.foiled=std::max(0.f,a.foiled-dt);
        a.cooldown=std::max(0.f,a.cooldown-dt);
        a.poise=std::max(0.f,a.poise-dt);
        a.report=std::max(0.f,a.report-dt);
        // Nearby actors receive full-frequency updates. Background patrols
        // still cover the same distance in real time, in coarser increments.
        if(dist<.55f||a.bank>=.1f||a.state==C::Down){
            const float elapsed=a.bank;a.bank=0;
            think(i,elapsed,light);
        }
        if(a.hp<=0||dist>.62f)continue;
        bool danger=a.state==C::Attack||a.state==C::Alert||a.state==C::Chase||a.state==C::Recover;
        float priority=dist-(danger?.7f:0)-(a.state==C::Attack?.65f:0);
        if(priority<best&&(danger||dist<.195f)&&!blocked(m.camera.eye,center(i))){
            best=priority;focus=i;
        }
    }
}
