#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "roster.hpp"

// All hero sounds are procedural. Each instance lives on the audio thread.
// The studio gets an independent instance so scrubbing through its actions
// never releases a shot, changes a control or consumes a jump in the game.
class HeroAudio {
    static constexpr float dt=1.f/48000, tau=6.28318530718f;
    // Resonances in Hz, contact and weapon trims, flight frequency in Hz,
    // step spacing in metres and step trim. Indexed by the roster's stable ID.
    struct Voice {
        float root,contact,shot,charge,lift,beat,stride,tread;
    };
    static constexpr Voice rigs[]={
        { 81,1,1,1.21f,1.02f,7.4f/tau,.026f,1},          // Cindercrest
        {228,1.14f,1,1.39f,1.39f,1.77f,.023f,1.19f},     // Relay
        {381,1.72f,.96f,1.58f,1.54f,35/tau,.017f,1.42f}, // Mireglass
        {536,1.28f,1,1.28f,1.79f,18/tau,.021f,1.53f},    // Kestrel
        { 94,1.1f,.96f,1.26f,1.39f,14/tau,.024f,1.22f},  // Solwing
        { 64,.96f,1.13f,1.29f,1.47f,70/tau,.032f,1.17f}, // Quarry
        {196,1.35f,1,1.14f,1.39f,.61f,.038f,1.74f},      // Vesper
        {108,1.12f,1.04f,1.29f,1.39f,6.73f,.021f,1.24f}, // Axle
        {147,1.10f,.73f,1.12f,1.17f,7.9f,.028f,1.17f},   // Tidelock
        {277,1.58f,1.08f,1.38f,1.57f,31/tau,.016f,1.43f},// Volta
        {311,1.20f,1.04f,1.30f,1.45f,3.14f,.025f,1.31f}, // Flux
        {352,1.48f,1.16f,1.27f,1.49f,8.87f,.018f,1.32f}, // Suture
        {659,1.41f,1.07f,1.26f,1.47f,2.97f,.021f,1.36f}, // Ashplume
        { 91,1.10f,1.04f,1.32f,1.36f,4.17f,.023f,1.23f}, // Trice
        {440,1.22f,1.04f,1.28f,1.52f,2.33f,.025f,1.28f}, // Zephyr
        { 69,1.05f,.93f,1.32f,1.29f,10.1f,.016f,1.08f},  // Bastion
        {151,1.40f,1.10f,1.29f,1.38f,3.31f,.031f,1.43f}, // Skimmer
        {118,1.27f,.95f,1.37f,1.34f,13.7f,.028f,1.17f},  // Osprey
        { 76,1.33f,1.08f,1.40f,1.47f,1.59f,.022f,1.40f}, // Orryx
        {165,1.29f,1.07f,1.36f,1.52f,2.40f,.028f,1.35f}, // Helix
        {523,1.35f,.96f,1.22f,1.54f,2.15f,.037f,1.50f},  // Argus
        {182,1.35f,.99f,1.36f,1.28f,6.83f,.017f,1.33f},  // Spindle
        {247,1.31f,1.02f,1.34f,1.51f,.91f,.039f,1.55f},  // Auralis
        {494,1.45f,1.15f,1.26f,1.50f,2.52f,.026f,1.32f}, // Prism
        { 89,1.21f,1.05f,1.37f,1.35f,5.40f,.024f,1.23f}, // Riftjaw
        {103,1.39f,1.07f,1.29f,1.42f,.42f,.038f,1.58f},  // Pall
        {415,1.28f,1.01f,1.29f,1.49f,.72f,.036f,1.55f},  // Lucerna
        {123,1.11f,.98f,1.28f,1.50f,1.16f,.032f,1.23f},  // Hollow
        {370,1.35f,1.07f,1.36f,1.52f,2.59f,.021f,1.35f}, // Jinx
        {269,1.35f,1.05f,1.34f,1.47f,6.27f,.016f,1.46f}, // Biscuit
        {588,1.53f,1.11f,1.34f,1.61f,3.19f,.020f,1.55f}, // Domino
        {159,1.17f,1.01f,1.35f,1.44f,4.86f,.024f,1.35f}, // Taiga
        {694,1.59f,1.09f,1.32f,1.51f,5.73f,.018f,1.55f}  // Mochi
    };
    static_assert(std::size(rigs)==heroCount,"Add a voice for the new rig.");
    enum Color { Sine, Edge, Bell, Air, Grind, Pop, Throat };
    struct Grain {
        int wait=0,left=0,group=0;
        Color color=Sine;
        float phase=0,partial=0,hz=0,goal=0,slide=0,gain=0,attack=0,rise=0,decay=0;
        float band1=0,band2=0;
        float leftPan=0,rightPan=0,low=0,slow=0,rate=0,ratio=0,depth=0;
    };
    // A bounded set of scheduled attacks and resonances. Rapid retriggers
    // release old tails but keep grip, landing and unrelated skills audible.
    std::array<Grain,64> grains{};
    std::array<float,12> phase{};
    uint32_t rng=0x65bb9e3du;
    int group=0;
    float step=0,foot=-1,airTime=0,charge=0,chargeGain=0,lift=0,hover=0;
    float lowL=0,lowR=0,highL=0,highR=0,peak=0;
    bool charged=false;
    static float sq(float x) {return x*x;}
    float random(){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        return float(rng>>8)*(1.f/8388608.f)-1;
    }
    static float advance(float& p,float hz){
        p+=hz*(tau*dt);
        if(p>=tau)p-=tau;
        return p;
    }
    float wave(int n,float hz,float offset=0){
        return std::sin(advance(phase[n],hz)+offset);
    }
    void grain(Color color,float from,float to,float amplitude,float seconds,
               float pan=0,float delay=0,float rise=.0015f,float ratio=1.99f,float depth=.76f){
        Grain* dst=&grains[0];
        for(auto& v:grains){
            if(!v.left){dst=&v;break;}
            if(v.gain<dst->gain)dst=&v;
        }
        auto& g=*dst;
        g={};
        g.color=color;g.hz=from;g.goal=to;g.group=group;
        g.wait=int(delay*48000+.5f);g.left=int(seconds*48000);
        g.gain=amplitude;g.slide=5.2f*dt/seconds;g.rise=dt/rise;
        // Air beds and growing swells reach their peak later than clicks.
        g.decay=std::exp(-(color==Air?3.8f:5.6f)*dt/seconds);
        g.ratio=ratio;g.depth=depth;
        g.leftPan=std::sqrt(1.f-std::clamp(pan,-1.f,1.f));
        g.rightPan=std::sqrt(1.f+std::clamp(pan,-1.f,1.f));
        g.rate=std::min(.97f,from*tau*dt);
    }
    void noise(float cutoff,float amp,float duration,float pan=0,float delay=0,float rise=.001f){
        grain(Air,cutoff,cutoff,amp,duration,pan,delay,rise);
    }
    void impact(float hz,float amp,float delay=0,float pan=0,float duration=.38f){
        grain(Edge,hz,hz*.26f,amp,duration,pan,delay,.0013f,1.51f,.81f);
        noise(hz*10,amp*.74f,.105f,pan,delay);
    }
    void chime(float hz,float amp,float seconds,float pan=0,float delay=0){
        grain(Bell,hz,hz*.994f,amp,seconds,pan,delay,.001f,2.735f,.43f);
    }
    void bubbles(int n,float hz,float amp,float spread,float delay){
        for(int j=0;j<n;++j){
            float f=hz*(1+.46f*random());
            grain(Pop,f,f*(2+.61f*random()),amp,.056f+.017f*random(),.81f*random(),
                  delay+spread*j/n,.0023f);
        }
    }
    void shards(int n,float hz,float amp,float spread,float delay){
        for(int j=0;j<n;++j)
            chime(hz*(1+.5f*random()),amp*(.81f+.19f*random()),.192f+.09f*random(),
                  .86f*random(),delay+spread*j/n);
    }
    void replace(int kind){
        group=kind;
        for(auto& g:grains)if(g.left&&g.group==kind){
            if(g.wait)g.left=0;
            else g.decay=std::min(g.decay,.993f);
        }
    }
    // Throat uses a periodic glottal pulse and two parallel resonators.
    // Independent pitch movement and vocal-tract formants distinguish a
    // dog's broad open vowel from a cat's bright forward call.
    void throat(float from,float to,float open,float front,float amp,float seconds,
                float pan=0,float at=0,float rise=.012f){
        grain(Throat,from,to,amp,seconds,pan,at,rise,
              2*std::sin(.5f*tau*dt*open),2*std::sin(.5f*tau*dt*front));
    }
    void bark(float f,float amp,float pan=0,float at=0){
        noise(f*7.2f,.48f*amp,.103f,pan,at);
        throat(f*1.7f,f*.78f,f*3.5f,f*6.7f,amp,.238f,pan,at);
        throat(f*1.09f,f*.71f,f*2.2f,f*5.3f,.68f*amp,.251f,pan,at+.046f,.021f);
        grain(Grind,f*1.72f,f*.69f,.33f*amp,.192f,pan,at+.008f);
    }
    void howl(float f,float amp,float pan,float at){
        throat(f*.68f,f*1.12f,570,1270,amp,.84f,pan,at,.095f);
        throat(f*1.13f,f*.81f,460,973,.80f*amp,.72f,pan,at+.23f,.137f);
        grain(Sine,f*1.17f,f*.79f,.35f*amp,.62f,-pan,at+.21f,.125f);
        noise(730,.56f*amp,.62f,pan,at+.05f,.12f);
    }
    void mew(float f,float amp,float pan=0,float at=0){
        throat(.62f*f,1.24f*f,1270,2640,.89f*amp,.35f,pan,at,.055f);
        throat(f*1.25f,.63f*f,910,1780,amp,.46f,pan,at+.119f,.041f);
        grain(Sine,f*1.24f,.63f*f,.24f*amp,.41f,pan,at+.13f,.051f);
        noise(3240,.14f*amp,.24f,pan,at+.21f,.033f);
    }
    void thruster(float f,float power,float p,float t){
        grain(Grind,1.86f*f,.62f*f,power,.41f,p,t,.012f);
        noise(811,1.71f*power,.61f,p,t,.019f);
        grain(Sine,5.1f*f,1.3f*f,.46f*power,.47f,-p,t+.062f,.027f);
    }
    void ratchet(int n,float f,float a,float stepTime,float p,float t){
        for(int i=0;i<n;i++){
            float start=t+i*stepTime;
            grain(Bell,f*(1+.06f*i),f*.48f,a,.079f,p,start);
            noise(f*3,.69f*a,.05f,p,start+.005f);
        }
    }
    void wind(float f,float a,float p,float t,float seconds=.32f){
        noise(f,a,seconds,p,t,.013f);
        noise(f*1.9f,.53f*a,.85f*seconds,-p,t+.11f*seconds,.19f*seconds);
    }
    void rings(int n,float f,float a,float t,float stepTime,float width){
        for(int j=0;j<n;j++){
            float u=float(j)/(n-1);
            float pan=std::sin(tau*u)*.84f;
            float hz=f*(1+u*width);
            grain(Bell,hz,hz*.96f,a,.48f,pan,t+j*stepTime,.009f,1.994f,.29f);
        }
    }
    void trait(int id){
        replace(9);
        const float h=rigs[id].root;
        // A common activation motif for each class is answered in the
        // equipped hero's register, so the meaning survives a roster swap.
        switch(roster[id].classId){
        case 0: // Dorsal plates fan out, then a broad resonant roar.
            for(int j=0;j<4;j++){
                float p=j%2?.48f:-.48f;
                grain(Grind,121+33*j,76,.14f,.83f,p,j*.073f,.027f);
                grain(Edge,h*(2+j*.37f),h*.77f,.106f,.66f,-p,j*.044f);
            }
            noise(933,.44f,.93f,.23f,.09f,.024f);break;
        case 1: // A tritone pulls toward unison.
            for(int s:{-1,1}){
                throat(109+s*22,74,297,953,.234f,.97f,s*.45f,.08f,.072f);
                grain(Sine,h*(2.5f+s*.59f),h*.55f,.132f,.99f,-s*.67f,0,.046f);
            }
            bubbles(7,240,.09f,.49f,.16f);break;
        case 2: // Boot ticks accelerate through three registers.
            for(int j=0;j<7;j++){
                float t=.098f*j-.006f*j*j;
                grain(Edge,h*(1+j*.31f),h*4,.132f,.127f,.7f*std::sin(j*2.f),t);
                chime(781+j*191,.112f,.162f,0,t+.014f);
            }
            impact(226,.32f,.39f);break;
        case 3: // Lydian sunrise.
            rings(8,329.63f,.17f,0,.049f,2);
            grain(Sine,h,h*1.5f,.18f,.91f,0,.072f,.045f);
            wind(1720,.26f,.53f,.13f,.72f);break;
        case 4: // Two plates close, clamps meet and lock.
            for(int j:{-1,1}){
                float t=(j+1)*.065f;
                ratchet(3,751,.14f,.027f,j*.58f,t);
                impact(193,.29f,t+.061f,j*.58f,.41f);
            }
            grain(Bell,h*4,h*3,.19f,.84f,0,.22f);break;
        case 5: // Descending stereo comb folds into a hush.
            for(int j=0;j<6;j++){
                float p=.31f*(j-2.5f);
                grain(Edge,h*(3+.41f*j),67,.104f,.67f,p,.032f*j,.012f,1.37f,1.5f);
            }
            wind(3320,.27f,-.6f,0,.49f);break;
        case 6: // An airy glide with an undertone emerging from the other side.
            for(int j:{-1,1}){
                grain(Sine,h*(1.5f+j*.49f),h*2,.148f,.93f,j*.71f,0,.061f);
                throat(171+j*42,213,432,1167,.157f,1.04f,-j*.63f,.025f,.12f);
            }
            noise(2140,.23f,.91f,0,0,.044f);break;
        case 7: // Four paws skitter down the hall under a rising whistle.
            for(int j=0;j<7;j++)contact(id,.12f,j%2?.48f:-.48f,1.2f+.1f*j,.054f*j);
            grain(Pop,432,1680,.121f,.42f,.22f,0,.018f);
            if(id==29||id==31)bark(h,.27f,.24f,.12f);
            else mew(h,.29f,.25f,.09f);
            break;
        }
    }
    // Dry contact is shared by footsteps, landing, grip and takeoff. Physical
    // materials and contact counts reflect the different rigs.
    void contact(int id,float level,float pan,float pitch,float offset=0){
        level*=rigs[id].contact;
        float h=pitch*(1+.048f*random());
        switch(id){
        case 0: // Cindercrest. Heavy heel, then three mineral claws.
            impact(192*h,level,offset,pan,.24f);
            for(int j=0;j<3;++j)noise(1460+j*603,level*.52f,.046f,pan,offset+.009f*j);
            break;
        case 1: // Relay. Magnetic boot and ratcheting servo.
            grain(Edge,519*h,139*h,level,.086f,pan,offset);
            chime(1610*h,.31f*level,.093f,pan,offset+.009f);
            grain(Grind,390*h,813*h,.42f*level,.094f,pan,offset+.016f);
            break;
        case 2: // Mireglass. Alternating tripod.
            for(int j=0;j<3;++j){
                chime(h*(1580+528*j),.49f*level,.038f,pan,offset+j*.011f);
                noise(4200,.39f*level,.024f,pan,offset+j*.011f);
            }
            break;
        case 3: // Kestrel. Leather and shifting feather tips.
            grain(Sine,330*h,112*h,.62f*level,.078f,pan,offset);
            noise(1680,.86f*level,.127f,pan,offset,.008f);
            noise(3880,.52f*level,.063f,pan,offset+.03f);
            break;
        case 4: // Solwing. Talons scatter embers.
            impact(283*h,.74f*level,offset,pan,.151f);
            for(int j=0;j<4;++j)noise(3070+573*random(),level*.53f,.031f,pan,offset+.016f*j);
            break;
        case 5: // Quarry. Counterweighted steel tread.
            impact(143*h,1.15f*level,offset,pan,.236f);
            chime(441*h,.72f*level,.166f,pan,offset+.024f);
            noise(2030,level,.104f,pan,offset+.034f);
            break;
        case 6: // Vesper. A breath and a hollow fifth as the robe brushes a surface.
            grain(Sine,197*h,293*h,.54f*level,.255f,pan,offset,.031f);
            grain(Sine,295*h,146*h,.37f*level,.276f,-pan,offset+.018f,.037f);
            noise(991,.8f*level,.26f,pan,offset,.025f);
            break;
        case 7: // Axle
            ratchet(3,372*h,level*.73f,.021f,pan,offset);
            grain(Grind,99*h,73*h,level*.64f,.18f,pan,offset);break;
        case 8: // Tidelock. Wet suction with a shell tap.
            grain(Pop,147*h,448*h,.83f*level,.139f,pan,offset);
            grain(Bell,790*h,603*h,.43f*level,.089f,pan,offset+.024f);
            noise(1110,.67f*level,.103f,pan,offset+.019f);
            break;
        case 9: // Volta. Static discharge over soft, powdery footpads.
            noise(4420,.48f*level,.067f,pan,offset);
            for(int j=0;j<3;++j)
                grain(Edge,h*(1210+718*j),302,.43f*level,.032f,pan,offset+.013f*j,.0004f,2.09f,1.6f);
            break;
        case 10: // Flux. A field sensor corrects its height above the surface.
            grain(Sine,748*h,322*h,.83f*level,.196f,pan,offset,.011f);
            chime(1177*h,.46f*level,.16f,-pan,offset+.039f);break;
        case 11: // Suture
            ratchet(2,1540*h,level*.57f,.034f,pan,offset);
            grain(Pop,247*h,89*h,.5f*level,.09f,-pan,offset);break;
        case 12: // Ashplume
            for(int i=0;i<4;i++)noise(1600+931*i,level*.57f,.059f,pan,offset+.009f*i);
            grain(Pop,588*h,1720*h,.36f*level,.19f,-pan,offset);break;
        case 13: // Trice
            impact(219*h,.84f*level,offset,pan,.14f);
            for(int i=0;i<3;i++)noise(2273+641*i,.49f*level,.064f,pan,offset+.017f*i);
            break;
        case 14: // Zephyr. The two lobes of a hoof strike in quick succession.
            grain(Pop,622*h,267*h,.97f*level,.141f,pan,offset);
            grain(Bell,897*h,409*h,.61f*level,.119f,pan,offset+.019f);
            chime(1320*h,.24f*level,.206f,-pan,offset+.043f);break;
        case 15: // Bastion
            impact(147*h,.84f*level,offset,pan,.152f);
            ratchet(2,731*h,.71f*level,.039f,pan,offset+.012f);break;
        case 16: // Skimmer
            wind(2180*h,.89f*level,pan,offset,.19f);
            grain(Sine,170*h,101*h,.57f*level,.25f,-pan,offset,.021f);break;
        case 17: // Osprey
            grain(Grind,166*h,311*h,.55f*level,.224f,pan,offset);
            ratchet(2,526*h,.62f*level,.022f,-pan,offset+.081f);break;
        case 18: // Orryx
            grain(Pop,116*h,726*h,.66f*level,.093f,pan,offset);
            bubbles(4,348*h,.47f*level,.083f,offset+.023f);break;
        case 19: // Helix
            grain(Bell,311*h,173*h,.84f*level,.132f,pan,offset);
            grain(Pop,680*h,121*h,.51f*level,.116f,-pan,offset+.042f);break;
        case 20: // Argus
            for(int k=0;k<3;k++)grain(Sine,(175+132*k)*h,247*h,.43f*level,.26f,pan,offset+.025f*k,.014f);
            break;
        case 21: // Spindle
            ratchet(4,1027*h,level*.54f,.013f,pan,offset);
            noise(1800,.72f*level,.166f,-pan,offset+.01f);break;
        case 22: // Auralis
            grain(Sine,305*h,157*h,.77f*level,.31f,pan,offset,.028f);
            wind(790*h,.83f*level,-pan,offset,.197f);break;
        case 23: // Prism
            for(int k=0;k<3;k++)chime(h*(887+432*k),level*.58f,.162f,pan,offset+.021f*k);
            break;
        case 24: // Riftjaw
            grain(Grind,317*h,81*h,.65f*level,.21f,pan,offset);
            noise(1844,.89f*level,.174f,-pan,offset+.031f);break;
        case 25: // Pall
            noise(913*h,.97f*level,.46f,pan,offset,.046f);
            grain(Sine,83*h,145*h,.61f*level,.387f,-pan,offset,.052f);break;
        case 26: // Lucerna
            chime(776*h,.48f*level,.47f,pan,offset);
            wind(1491*h,.66f*level,-pan,offset,.29f);break;
        case 27: // Hollow
            impact(241*h,.77f*level,offset,pan,.21f);
            chime(331*h,.58f*level,.32f,-pan,offset+.013f);
            chime(1366*h,.37f*level,.16f,pan,offset+.041f);break;
        case 28: // Jinx
            grain(Pop,683*h,225*h,.63f*level,.124f,pan,offset);
            chime(1324*h,.49f*level,.243f,pan,offset+.038f);
            chime(2109*h,.31f*level,.269f,-pan,offset+.067f);break;
        case 29: // Biscuit
            grain(Sine,307*h,121*h,level*.89f,.101f,pan,offset);
            ratchet(2,1334*h,.33f*level,.013f,pan,offset+.012f);
            noise(2467,.58f*level,.067f,pan,offset);break;
        case 30: // Domino
            grain(Sine,242*h,166*h,level*.78f,.154f,pan,offset,.008f);
            noise(1203,.54f*level,.149f,pan,offset,.013f);break;
        case 31: // Taiga
            grain(Pop,231*h,82*h,level*.87f,.132f,pan,offset);
            noise(1880,.91f*level,.183f,pan,offset);
            chime(1155*h,.28f*level,.121f,-pan,offset+.051f);break;
        case 32: // Mochi
            grain(Sine,367*h,167*h,level*.64f,.135f,pan,offset,.005f);
            noise(2020,.6f*level,.125f,pan,offset,.011f);
            chime(2501*h,.22f*level,.15f,-pan,offset+.064f);break;
        }
    }
    void leap(int id,bool second){
        replace(second?5:4);
        float h=rigs[id].root*(second?1.5f:1.f);
        if(!second)contact(id,.14f,0,1.17f);
        // The aerial pulse has no footfall. Its answer travels back across
        // the stereo field and carries the hero's propulsion signature.
        int repeats=second?2:1;
        for(int j=0;j<repeats;++j){
            float t=j*.056f, p=second?(.45f-.9f*j):0, f=h*(1+j*.33f);
            switch(id){
            case 0: grain(Grind,f*.88f,f*2.87f,.17f,.32f,p,t,.006f);noise(930,.21f,.34f,p,t);break;
            case 1: grain(Edge,f,f*3.46f,.11f,.193f,p,t);noise(2850,.15f,.22f,p,t+.01f,.02f);break;
            case 2: grain(Pop,f,f*4.2f,.12f,.112f,p,t);chime(f*3,.064f,.163f,-p,t+.029f);break;
            case 3: noise(2630,.24f,.31f,p,t,.016f);grain(Sine,f*.52f,f*1.32f,.075f,.22f,p,t);break;
            case 4: noise(680,.49f,.43f,p,t,.023f);grain(Grind,f*1.7f,f*.43f,.15f,.321f,-p,t);break;
            case 5: impact(f*2.5f,.212f,t,p);grain(Grind,f*3,f*6,.132f,.32f,-p,t+.042f);break;
            case 6: for(int k=0;k<3;++k)grain(Sine,f*(1+k*.49f),f*2,.08f,.56f,p,t+k*.037f,.033f);break;
            case 7: grain(Grind,f*.65f,f*4,.15f,.27f,p,t);ratchet(3,522,.075f,.031f,-p,t);break;
            case 8: bubbles(6,f*2,.092f,.12f,t);grain(Pop,f,f*3,.15f,.247f,p,t);break;
            case 9: for(int k=0;k<4;++k)grain(Edge,f*(k+1),f*6,.073f,.088f,p,t+k*.013f,.001f,2.39f,1.77f);break;
            case 10: grain(Edge,f*3,f,.126f,.27f,p,t,.008f,1.49f,1.7f);grain(Sine,f,f*3,.09f,.32f,-p,t);break;
            case 11: chime(f*3,.134f,.166f,p,t);chime(f*4,.09f,.19f,-p,t+.042f);break;
            case 12: wind(2601,.25f,p,t);grain(Pop,.72f*f,f*2.6f,.092f,.31f,-p,t);break;
            case 13: throat(f*1.2f,f*2.4f,530,1260,.22f,.39f,p,t);impact(126,.19f,t+.054f,-p);break;
            case 14: wind(1520,.29f,p,t);rings(4,f,.081f,t,.033f,1.5f);break;
            case 15: impact(f*2,.213f,t,p);thruster(f*1.5f,.155f,-p,t+.031f);break;
            case 16: grain(Sine,f*.67f,f*1.61f,.148f,.396f,p,t);wind(1630,.22f,-p,t,.31f);break;
            case 17: for(int k=0;k<4;k++)thruster(f*(1+k*.26f),.076f,k%2?p:-p,t+.039f*k);break;
            case 18: bubbles(7,f*4,.1f,.166f,t);grain(Sine,f,f*2,.146f,.31f,p,t);break;
            case 19: grain(Bell,f,f*3,.169f,.34f,p,t);bubbles(3,f*3,.081f,.076f,t+.094f);break;
            case 20: for(int k=0;k<5;k++)grain(Sine,f*(.48f+k*.21f),f*2,.054f,.49f,p,t+k*.021f,.021f);break;
            case 21: ratchet(4,4*f,.113f,.024f,p,t);grain(Edge,f,f*3.1f,.097f,.19f,-p,t);break;
            case 22: wind(770,.27f,p,t,.43f);grain(Sine,f*.41f,f*1.47f,.14f,.48f,p,t,.031f);break;
            case 23: rings(5,f*.94f,.106f,t,.023f,1.92f);break;
            case 24: impact(f*3,.182f,t,p);ratchet(5,f*8,.078f,.02f,-p,t+.014f);break;
            case 25: grain(Sine,2*f,.73f*f,.14f,.4f,p,t);wind(1070,.2f,-p,t,.45f);break;
            case 26: grain(Sine,f*.49f,f,.11f,.51f,p,t,.027f);chime(f*2.5f,.096f,.43f,-p,t+.04f);break;
            case 27: grain(Bell,2*f,3*f,.13f,.42f,p,t);ratchet(3,4*f,.115f,.027f,-p,t);break;
            case 28: grain(Pop,f*.71f,2*f,.127f,.21f,p,t);rings(3,f,.091f,t,.053f,2.21f);break;
            case 29: throat(f,f*1.44f,971,2150,.216f,.163f,p,t);wind(2811,.116f,-p,t,.14f);break;
            case 30: throat(f*.57f,f,1170,2530,.172f,.23f,p,t);chime(2*f,.064f,.24f,-p,t+.03f);break;
            case 31: throat(f,f*1.71f,620,1390,.188f,.312f,p,t);wind(1171,.19f,-p,t,.27f);break;
            case 32: grain(Pop,f*.74f,f*1.3f,.116f,.21f,p,t);chime(f*3,.081f,.19f,-p,t+.019f);break;
            }
        }
    }
    void primary(int id,float q){
        replace(1);
        float v=(.68f+.41f*q)*rigs[id].shot;
        switch(id){
        case 0: // Cindercrest. Plasma stream under a shearing discharge.
            grain(Grind,264+357*q,62,v*.35f,.52f);
            grain(Edge,1011+1190*q,211,.19f*v,.29f,.22f,0,.002f,1.47f,1.92f);
            noise(1180,.57f*v,.48f,-.22f,0,.013f);
            break;
        case 1: // Relay. The gun fires at the tracer cadence in Damage::attack.
            for(int j=0;j<3+int(3*q);++j){
                float t=j*.076f,p=(j%2?-.23f:.23f);
                grain(Edge,1730,367,.187f*v,.108f,p,t);
                impact(266,.34f*v,t,p,.145f);
                chime(1420+73*j,.06f,.086f,-p,t+.03f);
            }
            break;
        case 2: // Mireglass. Pressure, droplet, an acid hiss and four corrosion ticks.
            grain(Pop,191,829,v*.33f,.176f);
            bubbles(8,530,v*.135f,.148f,.013f);
            noise(4910,.285f*v,.68f,0,.105f,.022f);
            for(int j=0;j<4;++j)bubbles(3,1160-140*j,.14f*v,.041f,.105f+.155f*j);
            break;
        case 3: // Kestrel
            noise(5160,.24f*v,.09f);
            for(int j=0;j<3+int(3*q);++j){
                float t=.075f*j,p=(j%2?-.62f:.62f);
                grain(Bell,1740+145*j,430+211*j,.21f*v,.31f,p,t);
                noise(2560,.2f*v,.076f,p,t);
            }
            break;
        case 4: // Solwing
            grain(Grind,138,49,.27f*v,.789f,0,0,.031f);
            noise(737,.79f*v,.72f,-.31f,0,.028f);
            noise(2230,.57f*v,.49f,.31f,.018f,.04f);
            for(int j=0;j<9;++j)noise(5620,.2f*v,.035f,.77f*random(),.014f*j);
            break;
        case 5: // Quarry
            grain(Grind,89,243,.148f*v,.58f+.5f*q,0,0,.012f);
            for(int j=0;j<4+int(5*q);++j){
                float t=.051f*j,p=(j%2?-.23f:.23f);
                grain(Grind,279+25*j,93,.26f*v,.126f,p,t);
                noise(1900,.33f*v,.082f,p,t+.009f);
            }
            break;
        case 6: // Vesper
            for(int j=0;j<5;++j)
                grain(Sine,195+j*137,587,.125f*v,.625f,.38f*(j-2),.041f*j,.064f);
            noise(1130,.21f,.422f,0,0,.16f);
            impact(203,.47f*v,.36f);
            break;
        case 7: // Axle. Hub cannon fires through the wheel's metallic rim.
            impact(248+81*q,.43f*v,0,.07f,.49f);
            grain(Bell,857,193,.27f*v,.38f,-.24f);
            ratchet(3,673,.128f*v,.043f,.4f,.109f);break;
        case 8: // Tidelock
            for(int j=0;j<3;++j){
                float t=.155f*j;
                grain(Pop,337-47*j,89-j*19,.39f*v,.46f,.21f*(j-1),t);
                bubbles(4,655-137*j,.095f*v,.089f,t+.051f);
            }
            break;
        case 9: // Volta
            for(int j=0;j<4+int(3*q);++j){
                float t=.068f*j,p=.76f*random();
                grain(Edge,2230+932*random(),211,.21f*v,.129f,p,t,.0006f,1.41f,2.44f);
                noise(7340,.25f*v,.052f,p,t);
            }
            break;
        case 10: // Flux. Rail needle, coils snapping left then right.
            for(int j=0;j<4;j++){
                float t=.011f*j,p=j%2?.44f:-.44f;
                grain(Edge,1263+534*j,218,.17f*v,.18f,p,t,.0008f,1.77f,2.26f);
            }
            grain(Sine,721+943*q,244,.23f*v,.39f,0,.029f);
            wind(4540,.24f*v,-.3f,.017f,.132f);break;
        case 11: // Suture. Two close-frequency blades shear apart.
            for(int j:{-1,1}){
                grain(Sine,1442+j*19,572+j*211,.17f*v,.396f,j*.58f);
                noise(6620,.154f*v,.144f,-j*.52f,.041f);
            }
            ratchet(3,1901,.103f*v,.034f,.1f,.11f);break;
        case 12: // Ashplume. A whistle breaks up into falling embers.
            grain(Pop,1772,330,.241f*v,.39f,.21f);
            wind(2490,.414f*v,-.37f,0,.411f);
            for(int j=0;j<7;++j)noise(4780+615*random(),.21f*v,.057f,.69f*random(),.126f+j*.032f);
            break;
        case 13: // Trice
            for(int j=0;j<3;j++){
                float p=(j-1)*.63f,t=j*.081f;
                throat(179+j*27,64,391,830,.262f*v,.21f,p,t);
                impact(327-j*31,.276f*v,t+.016f,p,.149f);
                ratchet(2,1290,.11f*v,.013f,-p,t+.026f);
            }break;
        case 14: // Zephyr
            grain(Edge,1530+521*q,439,.19f*v,.341f,0,0,.004f,2.11f,.73f);
            rings(5,1760,.118f*v,.049f,.036f,-.68f);
            wind(2700,.259f*v,.17f,0,.216f);break;
        case 15: // Bastion
            impact(163,.57f*v,0,0,.84f);
            grain(Grind,223,49,.28f*v,.61f,.22f);
            noise(1671,.57f*v,.32f,-.33f);
            chime(874,.122f*v,.31f,.49f,.193f);
            impact(123,.24f*v,.29f,-.52f,.497f);break;
        case 16: // Skimmer
            grain(Pop,311,61,.342f*v,.49f,-.24f);
            bubbles(7,337,.113f*v,.28f,0);
            thruster(131,.179f*v,.55f,.11f);
            impact(164,.36f*v,.302f,.13f,.49f);break;
        case 17: // Osprey
            for(int j=0;j<4+int(3*q);j++){
                float p=j%2?.48f:-.48f,t=j*.043f;
                impact(352-j*19,.276f*v,t,p,.152f);
                noise(3891,.224f*v,.068f,-p,t);
                grain(Bell,1483,385,.107f*v,.107f,p,t+.006f);
            }break;
        case 18: // Orryx
            grain(Pop,157,861,.36f*v,.209f,-.19f);
            bubbles(10,391,.149f*v,.167f,.028f);
            throat(164,82,423,916,.31f*v,.62f,0,.053f);
            noise(1720,.39f*v,.313f,.37f,.121f);break;
        case 19: // Helix
            grain(Bell,441,126,.291f*v,.74f,0,0,.018f,2.1f,.57f);
            for(int j=0;j<7;j++){
                float p=.81f*std::sin(j*1.51f);
                grain(Pop,867-60*j,271,.13f*v,.119f,p,.051f*j);
                chime(1290+34*j,.078f*v,.148f,-p,.051f*j);
            }break;
        case 20: // Argus
            for(int j:{-1,0,1})grain(Edge,1522+j*192,294+j*38,.173f*v,.451f,.63f*j,0,.008f,1.42f,1.23f);
            noise(3490,.31f*v,.194f,0,.087f);break;
        case 21: // Spindle
            for(int j=0;j<5+int(q*3);j++){
                float p=.74f*std::sin(1.9f*j),t=.039f*j;
                grain(Edge,499+117*j,146,.21f*v,.161f,p,t,.001f,3.07f,.97f);
                noise(3220,.23f*v,.091f,-p,t);
            }break;
        case 22: // Auralis
            grain(Sine,1033,81,.284f*v,.691f,-.27f);
            grain(Sine,1564,124,.192f*v,.562f,.34f,.021f);
            wind(1360,.524f*v,.47f,0,.58f);
            chime(599,.13f*v,.67f,.23f,.18f);break;
        case 23: // Prism
            for(int j:{-1,0,1}){
                float h=939+q*207;
                grain(Bell,h,h*(1.09f+j*.54f),.163f*v,.51f,j*.78f,.009f*(j+1));
                chime((2+j*.54f)*h,.096f*v,.377f,-j*.77f,.051f);
            }
            noise(3800,.181f*v,.131f);break;
        case 24: // Riftjaw
            throat(191,57,463,1061,.311f*v,.449f,-.26f);
            ratchet(3,701,.22f*v,.033f,.58f,.014f);
            grain(Grind,488,101,.27f*v,.28f,.24f);
            noise(2740,.35f*v,.126f);break;
        case 25: // Pall
            grain(Sine,191,361,.211f*v,.498f,-.54f,0,.048f);
            ratchet(6,1061,.137f*v,.029f,.44f,0);
            throat(252,94,539,1783,.329f*v,.64f,.37f,.069f);
            wind(1290,.322f*v,.28f,0,.317f);break;
        case 26: // Lucerna
            grain(Sine,1228,501,.184f*v,.537f,.26f);
            rings(5,622,.134f*v,.027f,.049f,1.68f);
            wind(2130,.23f*v,-.21f,0,.23f);break;
        case 27: // Hollow
            grain(Bell,473,119,.26f*v,.6f,-.25f);
            noise(1810,.41f*v,.39f,.46f,.019f);
            impact(271,.31f*v,.107f,-.13f);
            chime(688,.189f*v,.59f,.29f,.129f);break;
        case 28: // Jinx
            for(int j=0;j<4;++j){
                float t=.059f*j,p=.72f*std::cos(2*j);
                wind(4630,.267f*v,p,t,.113f);
                grain(Bell,2020-196*j,477,.183f*v,.129f,-p,t+.019f);
            }
            grain(Pop,883,248,.153f*v,.214f,0,.205f);break;
        case 29: // Biscuit
            bark(301+53*q,.41f*v);
            impact(241,.255f*v,.019f,-.11f,.218f);
            bark(239,.20f*v,.58f,.126f);break;
        case 30: // Domino
            wind(3430,.424f*v,.67f,0,.166f);
            grain(Pop,851,214,.237f*v,.116f,-.53f,.031f);
            impact(331,.259f*v,.056f,.25f,.182f);
            chime(1615,.081f*v,.186f,-.26f,.064f);break;
        case 31: // Taiga
            bark(173+17*q,.44f*v,-.18f);
            shards(8,1974,.101f*v,.139f,.052f);
            wind(1230,.253f*v,.59f,.023f,.45f);break;
        case 32: // Mochi
            for(int j=0;j<4;j++){
                float t=.082f*j-.004f*j*j;
                grain(Pop,870-127*j,267,.219f*v,.179f,.55f*std::sin(j*2.f),t);
                noise(2670,.193f*v,.121f,0,t+.013f);
            }
            chime(1320,.102f*v,.172f,.27f,.22f);break;
        }
        if(q>=.999f){
            // A short fundamental at full power makes the 3x hit audible.
            grain(Sine,rigs[id].root*1.38f,rigs[id].root*.51f,.178f,.44f);
            noise(4010,.127f,.124f,0,.02f);
        }
    }
    void secondary(int id){
        replace(2);
        switch(id){
        case 0: // Cindercrest
            impact(157,.58f,0,0,.91f);
            noise(580,.79f,.74f);
            for(int j=0;j<12;++j)impact(193+39*j,.093f,.04f+.003f*j*j,.8f*random(),.098f);
            break;
        case 1: // Relay
            impact(321,.42f);
            for(int j=-4;j<=4;++j){
                float p=.217f*j,t=.003f*std::abs(j);
                noise(5310+j*431,.14f,.156f,p,t);
                grain(Edge,2210+271*j,237,.087f,.16f,p,t);
            }
            chime(987,.11f,.24f,.62f,.176f);
            break;
        case 2: // Mireglass
            for(int j=0;j<2;++j){
                float p=j?.6f:-.6f,t=j*.068f;
                noise(3390,.41f,.251f,p,t,.019f);
                grain(Bell,2462,411,.229f,.233f,-p,t+.025f);
            }
            break;
        case 3: // Kestrel
            for(int j=0;j<12;++j){
                float p=std::sin(tau*j/12),t=.0255f*j;
                grain(Bell,1100+511*p,759,.114f,.149f,p,t);
                noise(3221,.156f,.14f,p,t,.012f);
            }
            break;
        case 4: // Solwing
            for(int j=0;j<2;++j){
                float p=j?.64f:-.64f,t=.081f*j;
                noise(513,.81f,.589f,p,t,.023f);
                noise(2931,.38f,.418f,p,t+.033f,.039f);
                grain(Grind,121,47,.198f,.421f,p,t);
            }
            break;
        case 5: // Quarry
            for(int j=0;j<3;++j){
                float t=j*.113f;
                impact(167,.43f,t,0,.306f);
                chime(454,.18f,.16f,.29f,t+.024f);
                noise(3390,.281f,.18f,-.39f,t+.048f);
            }
            break;
        case 6: // Vesper
            for(int j=0;j<12;++j){
                float p=std::cos(1.54f*j);
                grain(Sine,86+j*15,290+43*j,.14f,.62f,p,.036f*j,.039f);
            }
            noise(891,.29f,.837f,0,.021f,.116f);
            break;
        case 7: // Axle
            for(int j=0;j<9;j++){
                float p=.84f*std::cos(j*.391f);
                ratchet(2,425+j*63,.168f,.015f,p,.071f*j-.003f*j*j);
            }
            grain(Grind,79,426,.31f,.651f,0,0,.08f);
            impact(217,.438f,.381f,-.47f);break;
        case 8: // Tidelock
            for(int p:{-1,1})noise(1290,.39f,.179f,p*.71f,0,.046f);
            impact(169,.48f,.105f);
            chime(765,.228f,.314f,-.21f,.106f);
            bubbles(9,472,.126f,.174f,.114f);
            break;
        case 9: // Volta
            for(int j=0;j<8;++j){
                float p=std::sin(tau*j/8);
                grain(Edge,750+j*127,194,.102f,.312f,p,j*.028f,.002f,1.87f,2.24f);
                noise(6530,.153f,.068f,p,.265f+.017f*j);
            }
            grain(Grind,108,52,.239f,.447f,0,.265f);
            break;
        case 10: // Flux
            for(int j:{-1,1}){
                grain(Edge,818+j*390,305,.193f,.658f,j*.69f,0,.032f,1.41f,1.66f);
                grain(Edge,305,818+j*390,.18f,.413f,-j*.69f,.19f,.012f,1.47f,1.13f);
            }
            ratchet(4,1432,.117f,.037f,0,.089f);break;
        case 11: // Suture
            for(int j=-3;j<=3;j++){
                float p=j*.25f,t=.031f*(3+j);
                chime(1527+117*j,.124f,.253f,p,t);
                grain(Pop,1180,642,.155f,.099f,p,t);
                noise(3560,.181f,.067f,-p,t);
            }break;
        case 12: // Ashplume
            for(int j=0;j<11;j++){
                float p=.87f*std::sin(j*1.23f);
                wind(1531+139*j,.193f,p,j*.048f,.23f);
                grain(Grind,239+12*j,81,.098f,.24f,-p,j*.048f);
            }break;
        case 13: // Trice
            for(int j:{-1,0,1})howl(181+31*j,.284f,.61f*j,.047f*(j+1));
            noise(860,.32f,.69f);break;
        case 14: // Zephyr
            for(int s:{-1,1}){
                contact(14,.21f,.43f*s,1.f,.051f*(s+1));
                wind(910,.571f,-s*.58f,.053f*(s+1),.563f);
            }
            grain(Sine,354,89,.25f,.484f,0,.034f);break;
        case 15: // Bastion
            impact(229,.47f,0,0,.48f);
            for(int j=-4;j<=4;++j){
                noise(2337+284*j,.213f,.18f,.195f*j,.009f*std::abs(j));
                grain(Grind,441-39*j,131,.093f,.177f,-.215f*j,.029f+.012f*std::abs(j));
            }break;
        case 16: // Skimmer
            for(int j=0;j<5;j++){
                float p=j%2?.52f:-.52f;
                thruster(184-13*j,.157f,p,.081f*j);
                impact(213,.221f,.205f+.064f*j,-p,.231f);
            }break;
        case 17: // Osprey
            for(int j=0;j<2;j++){
                float p=j?.73f:-.73f;
                ratchet(3,723,.144f,.033f,p,.086f*j);
                thruster(233,.249f,p,.02f+.086f*j);
                impact(189,.331f,.32f+.08f*j,-p,.438f);
            }break;
        case 18: // Orryx
            for(int j=0;j<3;++j){
                float p=.7f*(j-1),t=.083f*j;
                grain(Pop,139,793,.211f,.132f,p,t);
                noise(2221,.41f,.137f,-p,t+.061f);
                impact(268,.23f,t+.081f,p,.213f);
                bubbles(4,553,.083f,.08f,t+.11f);
            }break;
        case 19: // Helix
            rings(14,473,.122f,0,.039f,1.23f);
            for(int j=0;j<7;j++){
                float p=.89f*std::sin(j*1.77f);
                grain(Grind,243+19*j,96,.127f,.371f,p,.074f*j);
            }
            noise(917,.36f,.518f);break;
        case 20: // Argus
            for(int j=0;j<9;j++){
                float p=.78f*std::sin(j*2.09f);
                grain(Sine,294+j*157,522,.136f,.464f,p,.032f*j,.023f);
                chime(1046-j*66,.113f,.282f,-p,.033f*j+.064f);
            }
            throat(228,126,411,1330,.25f,.674f);break;
        case 21: // Spindle
            for(int j=-5;j<=5;j++){
                float p=.167f*j,t=.021f*std::abs(j);
                noise(4910,.196f,.113f,p,t);
                grain(Bell,1393+164*j,333,.116f,.193f,p,t+.016f);
            }
            impact(289,.34f);break;
        case 22: // Auralis
            for(int s:{-1,1}){
                wind(1330,.43f,s*.76f,.039f*(s+1),.63f);
                grain(Edge,244+s*71,757,.214f,.6f,s*.68f,.054f*(1+s),.039f,1.497f,1.16f);
            }
            grain(Sine,410,92,.232f,.63f);break;
        case 23: // Prism
            for(int s:{-1,1}){
                rings(7,s>0?493.88f:1481.64f,.126f,s>0?.086f:0,.041f,s>0?2.f:-.66f);
                chime(741+247*s,.151f,.723f,s*.62f,.28f);
            }break;
        case 24: // Riftjaw
            throat(292,92,531,1394,.39f,.467f,-.3f);
            ratchet(5,596,.183f,.022f,.61f,0);
            impact(189,.53f,.087f,0,.58f);
            noise(1813,.33f,.197f,-.16f,.11f);break;
        case 25: // Pall
            wind(1259,.477f,-.77f,0,.526f);
            grain(Bell,933,271,.262f,.514f,.42f,.023f);
            noise(3993,.31f,.218f,.79f,.078f);
            throat(298,69,677,1293,.263f,.44f,-.07f,.099f);break;
        case 26: // Lucerna
            for(int j=0;j<8;j++){
                float p=.81f*std::sin(j*1.71f),t=j*.057f;
                grain(Sine,416+61*j,415,.17f,.512f,p,t,.027f);
                chime(1245-82*j,.096f,.431f,-p,t+.019f);
            }break;
        case 27: // Hollow
            impact(184,.51f,0,0,.62f);
            chime(253,.24f,.81f,-.29f,.011f);
            chime(729,.21f,.516f,.32f,.025f);
            ratchet(4,731,.146f,.041f,-.29f,.11f);break;
        case 28: // Jinx
            for(int j=0;j<8;++j){
                float p=j%2?-.61f:.61f,t=.091f*j-.005f*j*j;
                grain(Pop,329+84*j,135,.174f,.139f,p,t);
                chime(741+124*j,.116f,.21f,-p,t+.028f);
            }
            impact(283,.36f,.411f);break;
        case 29: // Biscuit
            grain(Sine,1112,371,.164f,.672f,.33f);
            wind(2136,.29f,-.39f,0,.39f);
            for(int j=0;j<4;j++)grain(Pop,321+87*j,113,.24f-.03f*j,.179f,.56f-.27f*j,.169f+.136f*j-.011f*j*j);
            break;
        case 30: // Domino
            for(int j=0;j<3;j++){
                float p=.59f*(j-1);
                noise(3521+518*j,.381f,.146f,p,.056f*j);
                grain(Bell,1913,459,.171f,.176f,-p,.056f*j+.018f);
            }
            noise(2821,.32f,.361f,0,.141f);break;
        case 31: // Taiga
            impact(247,.32f);
            wind(2357,.492f,.51f,0,.447f);
            shards(12,1819,.116f,.311f,.043f);
            bark(133,.21f,-.57f,.21f);break;
        case 32: // Mochi
            wind(4160,.361f,.83f,0,.267f);
            noise(1421,.51f,.16f,-.61f,.053f);
            grain(Pop,459,103,.21f,.188f,-.41f,.087f);
            mew(581,.23f,.15f,.106f);break;
        }
    }
    // Each ultimate develops the material of its own rig. The original
    // shockwave uses 67 ms between the three expanding rings.
    void ultimate(int id){
        replace(3);
        switch(id){
        case 0: // Cindercrest. Dorsal fans ignite and descend into a throat roar.
            for(int j=0;j<3;++j){
                float p=.55f*(j-1);
                grain(Grind,174-24*j,49,.27f,1.21f,p,j*.067f);
                grain(Edge,779+391*j,131,.19f,.73f,-p,j*.067f,.019f,1.51f,1.88f);
                noise(819,.52f,.834f,p,j*.067f,.031f);
            }
            impact(193,.31f);
            break;
        case 1: // Relay. Locked capacitors and an accelerating stereo fusillade.
            for(int j=0;j<12;++j){
                float p=j%2?.63f:-.63f,t=j<3?.067f*j:.134f+.045f*(j-2);
                grain(Edge,2340-143*j,427,.211f,.147f,p,t);
                impact(318-15*j,.28f,t,-p,.192f);
            }
            grain(Sine,991,133,.275f,.53f,0,.55f);
            break;
        case 2: // Mireglass. Corrosive spray punctuated by paired guillotine blows.
            for(int j=0;j<3;++j){
                float t=.067f*j;
                noise(4200,.331f,.67f,.7f*(1-j),t);
                grain(Bell,1180+327*j,221,.191f,.258f,.52f*(j-1),t);
                bubbles(7,770-204*j,.137f,.531f,t);
            }
            impact(213,.33f,.37f);
            break;
        case 3: // Kestrel. Two counter-rotating steel rings, one octave apart.
            for(int j=0;j<15;++j){
                float p=std::sin(j*1.46f),t=.0335f*j;
                chime(1160+490*p,.122f,.343f,p,t);
                grain(Bell,581-190*p,247,.129f,.264f,-p,t);
                noise(1970,.18f,.169f,-p,t);
            }
            impact(271,.36f,.421f);
            break;
        case 4: // Solwing. Low wing pressure with a lingering jet of flame.
            for(int j=0;j<3;++j){
                float t=j*.067f,p=.74f*(j-1);
                noise(516,.69f,1.07f,p,t,.042f);
                grain(Grind,113+34*j,48,.214f,.86f,-p,t);
            }
            for(int j=0;j<23;++j)noise(3200+1610*random(),.24f,.084f,.76f*random(),.029f*j);
            break;
        case 5: // Quarry. Ram, ringing steel, hydraulic vent and settling debris.
            for(int j=0;j<3;++j){
                impact(168-22*j,.43f,j*.067f,0,.57f);
                chime(431+311*j,.164f,.451f,.62f*(1-j),j*.067f);
            }
            grain(Grind,312,68,.23f,.71f,-.32f,.186f);
            noise(2270,.45f,.704f,.33f,.251f,.059f);
            shards(11,1100,.093f,.42f,.221f);
            break;
        case 6: // Vesper. A rising minor chord collapses into the floor.
            for(int j=0;j<6;++j){
                constexpr float ratios[]={1,1.19f,1.5f,2,2.38f,3};
                float p=j%2?-.77f:.77f,t=j*.067f;
                grain(Sine,98*ratios[j],196*ratios[j],.149f,1.19f,p,t,.104f);
                grain(Sine,391*ratios[j],195*ratios[j],.116f,.86f,-p,t,.056f);
            }
            grain(Grind,181,46,.34f,.746f,0,.31f);
            noise(720,.42f,.914f);
            break;
        case 7: // Axle
            for(int j=0;j<5;j++){
                float t=.113f*j,p=.77f*std::sin(j*1.39f);
                impact(219-27*j,.392f,t,p,.55f);
                ratchet(3,892-j*82,.14f,.026f,-p,t+.021f);
            }
            grain(Grind,222,46,.21f,.944f,-.11f,.127f);break;
        case 8: // Tidelock. A deep sonar return with expanding wakes.
            for(int j=0;j<3;++j){
                float p=.68f*(j-1),t=.067f*j;
                grain(Pop,319-63*j,61,.284f,.77f,p,t);
                grain(Sine,871-174*j,651-137*j,.154f,.796f,-p,t,.022f);
                bubbles(9,521-138*j,.146f,.519f,t+.084f);
            }
            noise(830,.49f,.62f,0,.23f,.028f);
            break;
        case 9: // Volta. A moving static front, followed by a low delayed thunderclap.
            for(int j=0;j<18;++j){
                float p=.83f*random(),t=.0335f*j;
                grain(Edge,2310+980*random(),132,.154f,.161f,p,t,.0005f,1.71f,2.47f);
                noise(6900,.221f,.057f,-p,t);
            }
            impact(129,.42f,.134f,0,.93f);
            noise(620,.83f,1.06f,0,.154f);
            break;
        case 10: // Flux
            for(int k=0;k<5;k++){
                float p=.41f*(k-2);
                grain(Edge,367+k*133,109,.149f,1.04f,p,.036f*k,.044f,2.57f,1.94f);
                grain(Sine,183,367+183*k,.13f,.61f,-p,.166f+.041f*k);
                chime(1817-k*123,.11f,.49f,p,.39f+.062f*k);
            }
            impact(181,.43f,.39f);break;
        case 11: // Suture
            for(int k=0;k<9;k++){
                float p=k%2?.69f:-.69f,t=.133f*k-.009f*k*k;
                grain(Sine,893+89*k,807,.194f,.139f,p,t);
                ratchet(2,1223+130*k,.113f,.016f,-p,t+.024f);
            }
            impact(171,.47f,.537f);
            grain(Sine,839,838,.149f,.83f,0,.582f,.021f);break;
        case 12: // Ashplume
            impact(207,.48f);
            wind(663,.71f,.2f,0,1.18f);
            for(int j=0;j<13;j++){
                float p=.83f*std::sin(j*.97f);
                noise(3771+338*random(),.24f,.098f,p,.041f*j);
                grain(Pop,342+28*j,655+137*j,.093f,.27f,-p,.057f*j);
            }
            rings(6,658,.127f,.411f,.06f,1);break;
        case 13: // Trice
            for(int j:{-1,0,1}){
                float p=.69f*j,t=.093f*(j+1);
                bark(123+33*j,.328f,p,t);
                howl(144+39*j,.281f,-p,t+.21f);
                thruster(83+16*j,.132f,p,t+.18f);
            }
            impact(126,.414f,.29f,0,.91f);break;
        case 14: // Zephyr
            rings(10,1760,.157f,0,.036f,-.81f);
            for(int j=0;j<4;j++){
                float p=j%2?.53f:-.53f,t=.21f+.077f*j;
                contact(14,.219f,p,1.14f-.103f*j,t);
                wind(989,.407f,-p,t,.553f);
            }
            impact(164,.487f,.489f,0,.819f);
            chime(439,.238f,.937f,.21f,.543f);break;
        case 15: // Bastion
            for(int j=0;j<5;++j){
                float p=.73f*std::cos(j*1.747f),t=j*.137f;
                impact(146-13*j,.433f,t,p,.883f);
                noise(472+221*j,.531f,.503f,-p,t+.027f);
                grain(Grind,127,43,.146f,.56f,p,t+.039f);
            }break;
        case 16: // Skimmer
            for(int j=0;j<4;++j){
                float p=.78f*std::sin(1.413f*j),t=j*.193f;
                bubbles(7,317+43*j,.124f,.211f,t);
                grain(Pop,249-29*j,47,.291f,.693f,p,t+.077f);
                noise(639,.56f,.56f,-p,t+.083f);
                impact(141,.305f,t+.119f,p,.441f);
            }break;
        case 17: // Osprey
            for(int k=0;k<7;k++){
                float p=.81f-.27f*k,t=k*.081f;
                grain(Edge,938+81*k,147,.11f,.387f,p,t,.037f);
                noise(1340,.31f,.32f,p,t+.057f);
                impact(197-13*k,.32f,t+.243f,-p,.521f);
            }
            wind(742,.63f,.8f,.12f,.89f);break;
        case 18: // Orryx
            throat(127,47,266,741,.43f,1.23f,-.24f,0,.081f);
            for(int j=0;j<5;++j){
                float p=.68f*std::sin(j*2.2f),t=.113f*j;
                grain(Pop,93+j*19,73,.214f,.77f,p,t);
                bubbles(7,317-31*j,.132f,.22f,t+.019f);
                wind(720,.32f,-p,t,.615f);
            }break;
        case 19: // Helix
            for(int k=0;k<16;k++){
                float p=.86f*std::sin(k*1.08f),t=k*.081f-.0028f*k*k;
                grain(Bell,288+72*k,154,.139f,.43f,p,t);
                grain(Grind,141+18*k,57,.128f,.241f,-p,t+.01f);
            }
            impact(178,.43f,.577f);
            bubbles(12,609,.126f,.5f,.56f);break;
        case 20: // Argus
            for(int k=0;k<17;k++){
                float p=.83f*std::sin(k*2.18f);
                grain(Sine,207+k*129,262,.097f,.717f,p,k*.029f,.056f);
                chime(2290-83*k,.079f,.34f,-p,.257f+.031f*k);
            }
            throat(213,71,334,1029,.339f,.91f,0,.289f);break;
        case 21: // Spindle
            for(int j=0;j<14;j++){
                float p=.81f*std::cos(j*1.71f),t=j*.048f;
                ratchet(2,665+92*j,.136f,.013f,p,t);
                noise(3200,.218f,.137f,-p,t+.027f);
                grain(Edge,491-12*j,108,.143f,.23f,p,t);
            }
            impact(228,.42f,.547f);break;
        case 22: // Auralis
            for(int j=0;j<6;j++){
                float p=.84f*std::cos(j*.99f),t=.079f*j;
                grain(Sine,124+41*j,247+j*124,.149f,1.061f,p,t,.079f);
                grain(Sine,378+.9f*j,188,.121f,.974f,-p,t+.047f,.081f);
            }
            wind(1250,.45f,.51f,.055f,.973f);
            impact(194,.33f,.38f);break;
        case 23: // Prism
            rings(16,369,.137f,0,.027f,5);
            shards(17,1922,.131f,.458f,.212f);
            impact(144,.52f,.341f,0,.789f);
            grain(Bell,196,99,.219f,1.08f,-.19f,.361f);
            chime(493,.161f,.89f,.39f,.472f);break;
        case 24: // Riftjaw
            for(int j=0;j<6;j++){
                float p=.77f*std::cos(j*1.671f),t=.115f*j;
                impact(147+36*j,.34f,t,p,.417f);
                ratchet(3,552+183*j,.143f,.031f,-p,t+.04f);
                noise(1167,.34f,.38f,p,t);
            }
            throat(169,59,441,1160,.341f,.71f,.29f,.39f);break;
        case 25: // Pall
            wind(1273,.48f,.68f,0,1.14f);
            for(int j=0;j<6;j++){
                float p=.77f*std::sin(1.11f*j);
                throat(311+74*j,83,443,1190,.193f,.99f,p,.071f*j,.097f);
                grain(Bell,823-107*j,99,.121f,.493f,-p,.044f*j);
            }
            impact(161,.414f,.451f);break;
        case 26: // Lucerna
            for(int j=0;j<6;j++){
                constexpr float tones[]={415,622,740,988,1244,1661};
                float p=.62f*std::cos(j*1.31f);
                chime(tones[j],.18f,.92f,p,j*.089f);
                throat(142+j*19,207,425,1467,.15f,.89f,-p,.081f*j,.051f);
            }
            grain(Sine,165,82,.244f,1.13f,0,.092f,.124f);break;
        case 27: // Hollow
            for(int j=0;j<7;j++){
                float p=j%2?.69f:-.69f,t=.116f*j-.0043f*j*j;
                contact(27,.21f,p,.8f+j*.081f,t);
                wind(1196,.23f,-p,t,.234f);
            }
            throat(173,66,323,1450,.344f,.86f,.26f,.266f);
            impact(177,.473f,.534f);chime(312,.21f,.79f,-.32f,.549f);break;
        case 28: // Jinx
            for(int j=0;j<9;j++){
                constexpr float notes[]={370,440,554,740,698,554,494,466,370};
                float p=.79f*std::cos(j*1.39f),t=.089f*j;
                grain(Pop,notes[j],notes[j]*.95f,.18f,.283f,p,t);
                chime(notes[j]*2,.13f,.36f,-p,t+.023f);
                noise(3110,.17f,.106f,p,t+.061f);
            }
            impact(277,.371f,.721f);break;
        case 29: // Biscuit
            for(int j=0;j<4;j++)bark(211+39*j,.391f,.64f*std::sin(j*2.f),j*.131f);
            bark(163,.41f,0,.63f);
            impact(136,.45f,.66f,0,.73f);break;
        case 30: // Domino
            for(int k=0;k<9;k++){
                float p=.78f*std::sin(k*1.47f),t=k*.072f;
                chime(623+129*k,.137f,.413f,p,t);
                grain(Pop,427+93*k,161,.189f,.183f,-p,t+.012f);
                noise(2421,.24f,.093f,p,t+.026f);
            }
            mew(513,.379f,-.31f,.31f);impact(238,.301f,.562f);break;
        case 31: // Taiga
            howl(286,.49f,-.29f,0);
            howl(213,.39f,.41f,.133f);
            shards(19,2274,.106f,.71f,.029f);
            wind(1587,.41f,.58f,.135f,.91f);
            impact(188,.39f,.51f);break;
        case 32: // Mochi
            for(int j=0;j<14;j++){
                float p=.85f*std::sin(j*.97f),t=j*.053f;
                grain(Pop,131+61*j,377,.149f,.192f,p,t);
                noise(3376,.177f,.194f,-p,t+.032f);
            }
            mew(649,.321f,.44f,.097f);mew(528,.297f,-.55f,.411f);
            chime(1320,.13f,.45f,0,.733f);break;
        }
    }
    void chargeTone(int id,float amount,float& left,float& right){
        // The wind-up tracks actual weapon progress. A single crest sounds
        // at full charge, even if the trigger remains held for many seconds.
        charge+=(amount-charge)*.0027f;
        chargeGain+=((amount>.0001f?1.f:0.f)-chargeGain)*.0031f;
        if(amount>=.9999f&&!charged){
            group=8;
            chime(2*rigs[id].root,.115f,.25f,-.26f);
            chime(3*rigs[id].root,.083f,.288f,.26f,.037f);
        }
        charged=amount>=.9999f;
        if(chargeGain<.0001f)return;
        float h=rigs[id].root*(.76f+1.31f*charge),a=0,b=0;
        float beat=wave(0,3.f+8.f*charge),depth=.5f+.5f*beat;
        switch(id){
        case 0: a=wave(1,h,1.63f*wave(2,1.52f*h));b=.71f*wave(3,2.1f*h)+1.8f*lowR;break;
        case 1: a=wave(1,h)*(.31f+.69f*std::clamp(12.f*(depth-.55f),0.f,1.f));b=.59f*wave(2,3*h+.77f);break;
        case 2: a=wave(1,h*1.5f,.61f*beat)*sq(depth);b=highR+wave(2,h*.46f)*sq(1-depth);break;
        case 3: a=.72f*wave(1,h);b=.64f*wave(2,h*1.48f)+1.41f*highR;break;
        case 4: a=3.31f*lowL+.67f*wave(1,h*(1+.08f*beat));b=3.08f*lowR+1.27f*highR;break;
        case 5: a=wave(1,h,1.61f*wave(2,h*3))*depth;b=.84f*wave(3,h*2.11f)+1.21f*lowR;break;
        case 6: a=.8f*wave(1,h)+.53f*wave(3,294);b=wave(2,h*1.1892f)*(.4f+.49f*depth);break;
        case 7: a=wave(1,h*1.46f,beat)*(.39f+.48f*depth);b=wave(2,h*2.6f)+lowR;break;
        case 8: a=wave(1,h+.41f*h*depth);b=2.33f*lowR+.73f*wave(2,h*.5f);break;
        case 9: a=.78f*wave(1,h,1.73f*wave(2,h*2.67f));b=2.6f*highR*sq(depth);break;
        case 10:a=wave(1,h,.8f*wave(2,h*1.49f));b=.89f*wave(3,h+3+7*depth);break;
        case 11:a=.63f*wave(1,h*2)*sq(depth)+highL;b=.72f*wave(2,h*2.01f)*sq(1-depth)+highR;break;
        case 12:a=.71f*wave(1,h*.66f,.71f*beat)+highL;b=1.77f*highR+2*lowR;break;
        case 13:a=wave(1,h,1.17f*wave(2,h*1.33f));b=.85f*wave(3,h*1.51f)+1.4f*lowR;break;
        case 14:a=.61f*wave(1,h)+.36f*wave(2,h*2);b=.72f*wave(3,h*1.496f)+lowR;break;
        case 15:a=wave(1,h,1.93f*wave(2,h*2.41f))*depth;b=.68f*wave(3,h*1.77f)+1.88f*lowR;break;
        case 16:a=2.97f*lowL+.61f*wave(1,h*.87f);b=highR+.62f*wave(2,h+.19f*h*beat);break;
        case 17:a=wave(1,h*1.6f)*sq(depth)+highL;b=wave(2,h*1.57f)*sq(1-depth)+highR;break;
        case 18:a=.74f*wave(1,h,.81f*beat)+2.1f*lowL;b=.84f*wave(2,h*.71f)+lowR;break;
        case 19:a=.67f*wave(1,h*1.51f)+wave(3,h*.71f)*sq(depth);b=.63f*wave(2,h*.98f)+1.5f*lowR;break;
        case 20:a=.57f*wave(1,h,beat)+.49f*wave(3,h*1.19f);b=wave(2,h*.51f)*depth;break;
        case 21:a=.93f*wave(1,h*1.14f,beat)*depth;b=1.61f*highR+wave(2,h*3)*sq(depth);break;
        case 22:a=.74f*wave(1,h*(1+.03f*beat));b=.71f*wave(2,h*.751f)+1.76f*lowR;break;
        case 23:a=.62f*wave(1,h*1.001f)+.4f*wave(2,h*2.5f);b=.67f*wave(3,h*1.498f);break;
        case 24:a=2.4f*lowL+.73f*wave(1,h,1.9f*beat);b=wave(2,h*2.431f)*depth;break;
        case 25:a=2.66f*lowL+.63f*wave(1,h*1.11f);b=2.18f*lowR+.59f*wave(2,h*1.17f);break;
        case 26:a=.74f*wave(1,h*.501f);b=.72f*wave(2,h+.27f*beat)+.36f*wave(3,h*1.5f);break;
        case 27:a=.68f*wave(1,h*1.76f,beat)+lowL;b=.79f*wave(2,h*1.03f)+1.35f*lowR;break;
        case 28:a=wave(1,h*(1+.069f*beat))*depth;b=.74f*wave(2,h*1.33f,.84f*beat);break;
        case 29:a=.63f*wave(1,h*.66f,beat)+2*lowL;b=.54f*wave(2,h*1.37f)+1.11f*highR;break;
        case 30:a=wave(1,h*.153f,.61f*wave(2,28))*depth;b=2*lowR+.67f*wave(3,h*.31f);break;
        case 31:a=.84f*wave(1,h*.84f,.2f*beat);b=2.21f*lowR+.67f*wave(2,h*1.67f);break;
        case 32:a=.63f*wave(1,h*.29f,.57f*wave(2,35));b=.51f*wave(3,h*.79f)+highR;break;
        }
        float level=(.032f+.033f*charge)*chargeGain*rigs[id].charge;
        left+=level*(a+.42f*b);right+=level*(.72f*a+.82f*b);
    }
    void propulsion(int id,float speed,bool powered,bool hovering,float& left,float& right){
        lift=std::clamp(lift+(powered?dt/.047f:-dt/.084f),0.f,1.f);
        if(lift==0)return;
        hover+=((hovering?1.f:0.f)-hover)*.0017f;
        // The wingbeat and rotor rates follow the animation's oscillators.
        float beat=wave(4,rigs[id].beat*(1-.23f*hover)),stroke=.5f+.5f*beat;
        float power=.82f+.44f*speed-.29f*hover;
        float h=power*(.92f+.08f*lift);
        float a=0,b=0,wind=0;
        switch(id){
        case 0: // Cindercrest. Pulsed plasma exhaust and ribbed vent resonance.
            a=.8f*wave(5,91*h,.73f*wave(6,181*h));b=wave(7,147*h)*(.27f+.36f*stroke);
            wind=2.2f+1.1f*stroke;break;
        case 1: // Relay. Two separate turbines beat against each other.
            a=.57f*wave(5,249*h)+.19f*wave(6,1270*h);
            b=.57f*wave(7,252*h)+.19f*wave(8,1252*h);wind=1.37f;break;
        case 2: // Mireglass. Four light wings reverse in pairs.
            a=wave(5,186*h,1.44f*beat)*(.29f+.63f*stroke);
            b=wave(6,382*h,.31f*beat)*(.72f-.57f*stroke);wind=1.88f*sq(stroke);break;
        case 3: // Kestrel. A feathered sweep with a short return stroke.
            a=lowL*3.4f*sq(stroke);b=lowR*2.94f*sq(stroke);
            wind=2.74f*(sq(stroke)+.33f*sq(1-stroke));break;
        case 4: // Solwing. Slow leather wing pressure and fold.
            a=wave(5,71*h)*sq(stroke)+4.2f*lowL*stroke;
            b=wave(6,106*h)*.55f*stroke+3.71f*lowR*stroke;wind=.53f+1.91f*sq(stroke);break;
        case 5: // Quarry. Counter-rotating fans chop against each other.
            a=wave(5,81*h,.7f*wave(6,321*h))*(.28f+.63f*stroke);
            b=wave(7,85*h,.7f*wave(8,328*h))*(.91f-.62f*stroke);wind=1.32f*stroke;break;
        case 6: // Vesper. Orbiting seal, two independent bands of runes.
            a=wave(5,147*h)*(.75f-.44f*stroke)+.38f*wave(6,221*h);
            b=wave(7,174.61f*h)*(.31f+.44f*stroke)+.38f*wave(8,222*h);wind=.44f;break;
        case 7: // Axle. Flywheel and skirt thrusters.
            a=.74f*wave(5,113*h,1.3f*beat);b=.56f*wave(6,h*(336-27*stroke));wind=1.49f*stroke;break;
        case 8: // Tidelock. Alternating pressurized water jets.
            a=lowL*3.89f+.68f*wave(5,h*(116+92*stroke))*sq(stroke);
            b=lowR*3.89f+.68f*wave(6,h*(208-92*stroke))*sq(1-stroke);wind=2.21f;break;
        case 9: // Volta. Scaled wings punctuated by electrical ticks.
            a=.57f*wave(5,226*h,beat);b=.53f*wave(6,449*h,.72f*beat)*stroke;
            wind=.91f*stroke+2.31f*sq(sq(stroke));break;
        case 10: // Flux. A magnetic beat between almost parallel tones.
            a=.76f*wave(5,281*h);b=.62f*wave(6,285*h,beat)+.28f*wave(7,421*h);wind=.46f;break;
        case 11: // Suture
            a=.56f*wave(5,487*h,.69f*beat);b=.48f*wave(6,973*h)*(1-.59f*stroke);
            wind=.85f+1.27f*sq(stroke);break;
        case 12: // Ashplume
            a=3.8f*lowL*stroke;b=.44f*wave(5,521*h,.49f*beat)+3*lowR*stroke;
            wind=1.18f+1.82f*sq(stroke);break;
        case 13: // Trice
            a=.61f*wave(5,84*h,beat)+.32f*wave(6,109*h);
            b=.56f*wave(7,114*h,-beat)+2.41f*lowR;wind=1.56f;break;
        case 14: // Zephyr
            a=3.5f*lowL*stroke+.37f*wave(5,339*h);b=3.5f*lowR*stroke+.29f*wave(6,510*h);
            wind=.84f+1.76f*sq(stroke);break;
        case 15: // Bastion
            a=.81f*wave(5,73*h,1.34f*wave(6,136*h));b=.67f*wave(7,111*h)*stroke;
            wind=1.21f+1.33f*stroke;break;
        case 16: // Skimmer
            a=.57f*wave(5,166*h)+2.11f*lowL;b=.55f*wave(6,169*h)+2.33f*lowR;wind=1.91f;break;
        case 17: // Osprey
            a=wave(5,101*h,.53f*beat)*(.36f+.57f*stroke);
            b=wave(6,104*h,-.63f*beat)*(.92f-.53f*stroke);
            wind=.59f+2.38f*sq(stroke);break;
        case 18: // Orryx
            a=wave(5,(76+35*stroke)*h)*.72f+1.43f*lowL;
            b=wave(6,(115-37*stroke)*h)*.62f+2.01f*lowR;wind=1.46f*stroke;break;
        case 19: // Helix
            a=.73f*wave(5,171*h,.43f*beat)+1.77f*lowL;
            b=.37f*wave(6,431*h,.77f*beat)+1.93f*lowR;wind=1.13f;break;
        case 20: // Argus
            a=.57f*wave(5,262*h)+.38f*wave(6,522*h)*stroke;
            b=.54f*wave(7,311*h)+.43f*wave(8,393*h)*(1-stroke);wind=.88f*stroke;break;
        case 21: // Spindle
            a=.73f*wave(5,213*h,1.75f*beat);b=wave(6,386*h)*sq(stroke);wind=.97f+1.59f*stroke;break;
        case 22: // Auralis
            a=.71f*wave(5,127*h,.33f*beat)+1.46f*lowL;b=.52f*wave(6,192*h,-beat)+1.56f*lowR;
            wind=1.69f*sq(stroke);break;
        case 23: // Prism
            a=.63f*wave(5,247*h)+.34f*wave(6,491*h)*stroke;
            b=.49f*wave(7,371*h)+.38f*wave(8,743*h);wind=.48f;break;
        case 24: // Riftjaw
            a=.79f*wave(5,96*h,1.3f*wave(6,171*h));
            b=.63f*wave(7,149*h)+1.97f*lowR;wind=.91f+1.39f*stroke;break;
        case 25: // Pall
            a=.68f*wave(5,87*h)+3.28f*lowL;b=.61f*wave(6,91*h,-.61f*beat)+2.12f*lowR;
            wind=1.17f*stroke;break;
        case 26: // Lucerna
            a=.54f*wave(5,207*h)+.31f*wave(6,622*h);b=.57f*wave(7,208*h,.83f*beat)+1.33f*lowR;
            wind=.84f;break;
        case 27: // Hollow
            a=.68f*wave(5,123*h)+1.97f*lowL;b=.48f*wave(6,247*h,.77f*beat)+.37f*wave(7,331*h);
            wind=1.13f+.37f*stroke;break;
        case 28: // Jinx
            a=.71f*wave(5,189*h,.46f*beat);b=.41f*wave(6,376*h)+.33f*wave(7,564*h)*sq(stroke);
            wind=.71f+1.03f*stroke;break;
        case 29: // Biscuit
            a=.64f*wave(5,137*h,.34f*beat)+2.11f*lowL;
            b=.56f*wave(6,141*h)+1.67f*lowR;wind=.89f+1.39f*sq(stroke);break;
        case 30: // Domino
            a=.71f*wave(5,107*h,.68f*wave(6,26*h));
            b=.53f*wave(7,157*h,.57f*wave(8,25*h));wind=1.13f*stroke;break;
        case 31: // Taiga
            a=3.72f*lowL+.48f*wave(5,191*h)*stroke;b=3.77f*lowR+.44f*wave(6,293*h);
            wind=1.45f+.47f*beat;break;
        case 32: // Mochi
            a=.63f*wave(5,126*h,.48f*wave(6,33*h))+1.7f*lowL;
            b=.41f*wave(7,233*h)+.21f*wave(8,668*h)*stroke;wind=1.26f*sq(stroke);break;
        }
        float level=.062f*lift*power*rigs[id].lift*(1+.24f*hover);
        left+=level*(a+.27f*b+wind*highL);
        right+=level*(b+.27f*a+wind*highR);
    }
public:
    static constexpr unsigned count=std::size(rigs);
    enum Action { Primary,Secondary,Ultimate,Jump,DoubleJump,Grip,Flight,Hover,Charge,Walk,Tap,Trait,Release };
    void trigger(int id,int action,float q=1){
        if(unsigned(id)>=count)return;
        switch(action){
        case Primary: primary(id,std::clamp(q,0.f,1.f));break;
        case Tap: primary(id,0);break;
        case Secondary: secondary(id);break;
        case Ultimate: ultimate(id);break;
        case Trait: trait(id);break;
        case Jump: case DoubleJump: leap(id,action==DoubleJump);break;
        case Grip: case Release:{
            replace(6);
            bool lock=action==Grip;
            contact(id,.164f,-.31f,lock?1.13f:1.52f);
            contact(id,.152f,.31f,lock?1.52f:.86f,.043f);
            grain(Edge,rigs[id].root*(lock?1:3),rigs[id].root*(lock?3:1),.083f,.148f,0,.015f);
            break;
        }
        }
    }
    void sample(int id,float speed,bool grounded,float q,bool flying,bool hovering,
                float& left,float& right){
        if(unsigned(id)>=count)return;
        if(grounded){
            if(airTime>.075f){
                group=7;
                contact(id,.151f+std::min(.15f,.15f*airTime),0,.81f);
                step=0;
            }
            airTime=0;
            if(speed>.024f){
                step+=dt*std::min(12.f,speed/rigs[id].stride);
                if(step>=1){
                    group=7;step-=1;foot=-foot;
                    // Soft feet need extra level under the ambient score.
                    contact(id,(.074f+speed*.137f)*rigs[id].tread,.24f*foot,1);
                }
            }else step=.91f;
        }else airTime=std::min(2.f,airTime+dt);
        float l=0,r=0;
        if(q>0||flying||lift>0||chargeGain>.0001f){
            float u=random(),v=random();
            lowL+=.044f*(u-lowL);lowR+=.047f*(v-lowR);
            highL+=.219f*(u-lowL-highL);highR+=.211f*(v-lowR-highR);
        }
        chargeTone(id,q,l,r);
        propulsion(id,speed,flying,hovering,l,r);
        for(auto& g:grains)if(g.left){
            if(g.wait){--g.wait;continue;}
            g.hz+=(g.goal-g.hz)*g.slide;
            float p=advance(g.phase,g.hz),s=0;
            switch(g.color){
            case Sine: s=std::sin(p);break;
            case Edge: s=std::sin(p+g.depth*std::sin(advance(g.partial,g.hz*g.ratio)));break;
            case Bell: s=.75f*std::sin(p)+g.depth*std::sin(advance(g.partial,g.hz*g.ratio));break;
            case Air:
                g.low+=g.rate*(random()-g.low);
                g.slow+=.22f*g.rate*(g.low-g.slow);
                s=(g.low-g.slow)*1.94f;break;
            case Grind:
                g.low+=.15f*(random()-g.low);
                s=.75f*std::sin(p+1.22f*std::sin(advance(g.partial,g.hz*2.47f)))+g.low;break;
            case Pop: s=std::sin(p+.62f*std::sin(2*p));break;
            case Throat:{
                // A band-limited voiced pulse and aspiration excite two
                // fixed resonances. g.hz glides independently of both.
                float x=.5f+.5f*std::cos(p);
                float src=sq(sq(sq(x)))-.19638f+.065f*random();
                g.band1+=g.ratio*(src-g.low-.25f*g.band1);
                g.low+=g.ratio*g.band1;
                g.band2+=g.depth*(src-g.slow-.21f*g.band2);
                g.slow+=g.depth*g.band2;
                s=.64f*src+.58f*g.band1+.35f*g.band2;
                break;
            }
            }
            g.attack=std::min(1.f,g.attack+g.rise);
            s*=g.gain*g.attack*std::min(1.f,g.left/128.f);
            l+=s*g.leftPan;r+=s*g.rightPan;
            g.gain*=g.decay;
            if(--g.left==0||g.gain<1.e-5f)g.left=0;
        }
        // Apply linked stereo compression before the room send. A volley
        // can never steal the ambience, music or a creature's attack cue.
        peak=std::max({std::abs(l),std::abs(r),peak*.99971f});
        float gain=.86f/(1+std::max(0.f,peak-.42f)*1.7f);
        left+=l*gain;right+=r*gain;
    }
};
