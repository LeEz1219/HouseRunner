#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

// Eleven scene cues and 33 character themes for 48 kHz stereo. The main thread publishes one word.
// The audio thread alone owns the transport, note envelopes and reflections.
struct Score {
    Score() noexcept {
        // Band-limited cycles. The lead's rounded rectangular wave covers
        // only eight partials to leave room for glass, insects and footsteps.
        constexpr float tau=6.28318530718f;
        for(int i=0;i<waveSize;i++){
            const float t=i*(tau/waveSize);
            const float a=std::sin(t), b=std::sin(2*t), c=std::sin(3*t), d=std::sin(4*t);
            const float e=std::sin(5*t), f=std::sin(6*t), g=std::sin(7*t), h=std::sin(8*t);
            waves[Whistle][i]=.95f*a+.127f*b+.048f*c+.037f*d+.018f*f;
            waves[Baritone][i]=.43f*a+.34f*b+.356f*c+.108f*d+.072f*e+.089f*g;
            waves[Wire][i]=.58f*a+.245f*b-.184f*c+.13f*d+.11f*e-.125f*f+.13f*g-.022f*h;
            waves[Horn][i]=.49f*a+.47f*b+.236f*c+.146f*d+.095f*e+.023f*f+.054f*g+.039f*h;
            waves[Saw][i]=.639f*a-.298f*b+.193f*c-.148f*d+.113f*e-.080f*f+.048f*g-.024f*h;
            waves[Sine][i]=a;
            waves[Felt][i]=.74f*a+.25f*b+.123f*c+.095f*d+.041f*e+.018f*g;
            waves[Pluck][i]=.68f*a+.33f*b+.208f*c+.073f*d+.104f*e+.056f*g+.041f*h;
            waves[Reed][i]=.84f*a+.114f*b+.226f*c+.064f*e+.024f*g;
            waves[Square][i]=.78f*a+.254f*c+.132f*e+.066f*g;
            waves[Pulse][i]=.71f*a+.346f*b-.132f*d-.09f*e+.043f*g+.026f*h;
            waves[Triangle][i]=a-.111f*c+.04f*e-.0204f*g;
            waves[Cello][i]=.65f*a+.276f*b+.181f*c+.122f*d+.081f*e+.057f*f+.038f*g+.022f*h;
        }
        for(unsigned i=0;i<tuning.size();i++)
            tuning[i]=float(440.0/48000*4294967296.)*std::exp2((int(i)-69)/12.f);
    }

    // 0 title A, 1 exploration, 2 day, 3 afternoon, 4 night, 5 settings,
    // 6 run intro, 7 pursuit, 8 surrounded, 9 defeat, 10 title B.
    // The character music follows the stable order of roster.hpp.
    static constexpr int firstTheme=11,themeCount=33,cueCount=firstTheme+themeCount;
    static constexpr int bpm[cueCount]={
        108,114,100,88,76,96,120,144,144,72,120,
        96,132,113,124,104,88,78,128,93,142,119,
        109,116,118,122,100,130,136,70,84,82,126,
        76,112,92,74,91,106,126,134,101,128,108,
    };
    static const char* themeTitle(int id) noexcept {
        return id>=0&&id<themeCount?theme(id).title:"";
    }
    static const char* themeHero(int id) noexcept {
        return id>=0&&id<themeCount?theme(id).hero:"";
    }
    void set(int level,int nextScene) noexcept {
        control.store(unsigned(std::clamp(level,0,100)) |
                      unsigned(std::clamp(nextScene,0,cueCount-1))<<8, std::memory_order_relaxed);
    }

    void sample(float& left,float& right) noexcept {
        const auto ctl=control.load(std::memory_order_relaxed);
        const int request=int(ctl>>8);
        // The danger cues share the tonic and pulse. Change arrangement at
        // the next subdivision, even when the switch falls mid-phrase.
        const bool linked=danger(scene)&&danger(request);
        const float target=(request==scene||linked)?float(ctl&255)/100.f:0.f;
        // Cross zero before a key or tempo change. Keep phase on a mute.
        // A short envelope keeps fast carousel changes responsive. Read
        // the latest request at zero so skipped heroes never queue up.
        const bool hero=scene>=firstTheme || request>=firstTheme;
        gain+=hero?std::clamp(target-gain,-1.f/2016.f,1.f/3840.f):
                   std::clamp(target-gain,-1.f/11040.f,1.f/14400.f);
        if(gain<=0){
            if(request!=scene){
                if(((scene>=1&&scene<=4)||scene>=firstTheme) && (danger(request)||request==5)){
                    bed=scene;
                    resumeBar=bar+(step!=0);
                }
                scene=request;
                bar=scene==bed?resumeBar:0;
                if(scene!=5&&!danger(scene))bed=-1;
                step=wait=0;
                count=0;
                // Do not clear the delay arrays here. A write counter makes
                // old taps inaudible until new material has filled each line.
                fill=0;
                dampL=dampR=0;
            }
            left=right=0;
            return;
        }
        if(!wait){
            if(linked&&scene!=request){
                scene=request;
                play(Tom,scene==8?42:49,.27f,.13f,.33f);
                play(Brush,48,.12f,-.41f,.12f);
            }
            nextStep();
        }
        --wait;
        float l=0,r=0;
        for(int i=0;i<count;){
            Voice& v=voices[i];
            if(v.delay){--v.delay;++i;continue;}
            if(v.remaining<=0){v=voices[--count];continue;}
            const float value=render(v);
            l+=v.left*value;
            r+=v.right*value;
            ++i;
        }
        // A pair of short, cross-fed reflections diffuse the instruments.
        // Time constants are independent of the room used by action sounds.
        const float a=fill>=2939?lineL[(head-2939u)&4095u]:0;
        const float b=fill>=3943?lineR[(head-3943u)&4095u]:0;
        dampL+=.28f*(a-dampL);
        dampR+=.28f*(b-dampR);
        lineL[head]=l+.36f*dampR;
        lineR[head]=r+.39f*dampL;
        head=(head+1)&4095u;
        if(fill<4096)++fill;
        const float volume=gain*.205f;
        left=volume*(l+.286f*dampR+.099f*a);
        right=volume*(r+.286f*dampL+.099f*b);
    }
private:
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    std::atomic<unsigned> control{0};
    int scene=0,wait=0,step=0;
    unsigned bar=0,resumeBar=0;
    int bed=-1;
    static constexpr bool danger(int id) noexcept {return id==7||id==8;}
    float gain=0;
    enum Wave { Sine, Felt, Pluck, Reed, Square, Pulse, Triangle, Cello, Horn, Saw, Whistle, Baritone, Wire, WaveCount };
    static constexpr int waveBits=9,waveSize=1<<waveBits;
    std::array<std::array<float,waveSize>,WaveCount> waves{};
    std::array<float,128> tuning{};
    std::array<float,4096> lineL{},lineR{};
    unsigned head=0,fill=0;
    float dampL=0,dampR=0;
    uint32_t seed=8459341;
    float noise() noexcept {
        seed^=seed<<13;
        seed^=seed>>17;
        seed^=seed<<5;
        return float(seed>>8)*(1.f/8388608.f)-1.f;
    }
    float osc(int wave,uint32_t phase) const noexcept {
        constexpr int shift=32-waveBits;
        unsigned ix=phase>>shift;
        float frac=float((phase>>(shift-10))&1023u)/1024.f;
        const auto& w=waves[wave];
        return w[ix]+(w[(ix+1)&(waveSize-1)]-w[ix])*frac;
    }

    enum Part { Piano, Pizz, Clarinet, Chip, Chime, Strings, Bass, Tap, Brush, Mallet, Brass, Bow, Bite, Tom, Snare,
                Flute, Harp, Vox, Organ, Bit, Clav, Fiddle, Lute, Bari, Bassoon, Celeste, Marimba, PartCount };
    // Seconds for attack, exponential decay and release, then tint of the
    // secondary oscillator, partial frequency ratio and vibrato excursion.
    struct Color { int wave; float onset,loss,tail,tint,ratio,vibrato; };
    static constexpr Color palette[PartCount]={
        {Felt,.004f,3.0f,.158f,.210f,2.006f,0},
        {Pluck,.002f,9.3f,.088f,.245f,3.014f,0},
        {Reed,.025f,.40f,.081f,.180f,1.998f,.0028f},
        {Pulse,.004f,1.4f,.046f,.096f,2.001f,0},
        {Sine,.003f,2.7f,.320f,.365f,2.997f,0},
        {Cello,.132f,.31f,.315f,.477f,1.004f,.0019f},
        {Triangle,.006f,2.9f,.127f,.120f,1.99f,0},
        {Sine,.002f,22.f,.051f,.1f,1.f,0},
        {Sine,.001f,46.f,.025f,.1f,1.f,0},
        {Sine,.002f,5.4f,.125f,.54f,3.994f,0},
        {Horn,.016f,.92f,.079f,.285f,1.004f,.0013f},
        {Cello,.008f,6.0f,.049f,.30f,.994f,.0018f},
        {Saw,.002f,1.62f,.034f,.34f,1.007f,0},
        {Sine,.002f,10.f,.095f,.182f,1.58f,0},
        {Triangle,.001f,18.f,.046f,.22f,1.58f,0},
        // Theme instruments. The second partial can also be a detuned
        // unison. Marimba and celesta use inharmonic attacks.
        {Whistle,.022f,.58f,.087f,.096f,2.003f,.0032f},
        {Pluck,.003f,3.73f,.225f,.246f,2.007f,0},
        {Whistle,.074f,.28f,.238f,.453f,.994f,.0027f},
        {Reed,.014f,.46f,.108f,.38f,.5005f,.0008f},
        {Square,.002f,2.17f,.025f,.10f,2.001f,0},
        {Wire,.001f,7.16f,.047f,.271f,2.014f,0},
        {Saw,.023f,.48f,.115f,.31f,1.006f,.0037f},
        {Wire,.003f,5.78f,.104f,.177f,1.012f,0},
        {Baritone,.012f,1.33f,.079f,.37f,.501f,.0017f},
        {Baritone,.014f,1.14f,.095f,.137f,2.992f,.0026f},
        {Sine,.002f,2.85f,.291f,.363f,2.741f,0},
        {Triangle,.0025f,6.39f,.151f,.47f,4.013f,0}
    };
    struct Voice {
        int wave,part,remaining,tail,delay;
        uint32_t phase,overtone,vibrato;
        float increment,tintSpeed,wobble,glide;
        float level,decay,attack,rise,release,left,right,tint,filter;
    };
    std::array<Voice,32> voices{};
    int count=0;

    void play(int part,int midi,float amp,float pan,float seconds,int delay=0) noexcept {
        if(count>=int(voices.size()) || amp<=0)return;
        Voice& v=voices[count++];
        const auto& c=palette[part];
        v.part=part;
        v.wave=part==Chip && (scene==1||scene==4)?Square:c.wave;
        v.delay=delay;
        v.remaining=int(48000*seconds);
        v.tail=std::min(v.remaining,int(c.tail*48000));
        v.phase=v.overtone=0;
        v.vibrato=seed;
        v.increment=tuning[std::clamp(midi,24,98)];
        v.tintSpeed=v.increment*c.ratio;
        v.wobble=v.increment*c.vibrato;
        v.glide=part==Tap?2.f:part==Pizz?.02f:part==Tom?.46f:part==Snare?.31f:0.f;
        v.level=amp*(1.f+.038f*noise());
        v.decay=std::exp(-c.loss/48000.f);
        v.attack=0;
        v.rise=1.f/(c.onset*48000.f);
        v.release=1.f/v.tail;
        v.left=std::sqrt(1.f-pan);
        v.right=std::sqrt(1.f+pan);
        v.tint=c.tint;
        v.filter=0;
    }
    float render(Voice& v) noexcept {
        v.attack=std::min(1.f,v.attack+v.rise);
        float env=v.attack*v.level;
        if(v.remaining<v.tail)env*=v.remaining*v.release;
        --v.remaining;
        v.level*=v.decay;
        if(v.part==Brush){
            float n=noise();
            v.filter+=.58f*(n-v.filter);
            return (n-v.filter)*env;
        }
        float rate=v.increment;
        if(v.wobble){
            v.vibrato+=435282u;
            rate+=v.wobble*osc(Sine,v.vibrato);
        }
        if(v.glide>0){
            rate+=v.increment*v.glide;
            v.glide*=.997f;
        }
        v.phase+=uint32_t(rate);
        v.overtone+=uint32_t(v.tintSpeed);
        float x=osc(v.wave,v.phase)+v.tint*osc(Sine,v.overtone);
        if(v.part==Snare){
            float n=noise();
            v.filter+=.301f*(n-v.filter);
            x=.46f*x+.77f*(n-v.filter);
        }
        if(v.part==Pizz||v.part==Piano||v.part==Chime||v.part==Mallet||v.part==Marimba||v.part==Celeste||v.part==Clav)v.tint*=.99976f;
        return env*x;
    }

    // Every line is a notated bar. Digits are scale degrees counting from
    // the tonic (a = 10), a dash ties a note and a dot leaves a rest.
    struct Measure {
        int root;
        char tune[17];
        template<unsigned N> constexpr Measure(int chord,const char (&s)[N]) : root(chord),tune{} {
            static_assert(N==17,"Each bar needs sixteen subdivisions");
            for(unsigned i=0;i<16;i++)tune[i]=s[i];
        }
    };
    static constexpr int key[firstTheme]={60,62,65,58,57,63,62,64,64,55,57};
    static constexpr int swing[firstTheme]={9,3,7,12,0,15,0,0,0,0,7};
    static constexpr int mode[firstTheme]={0,0,0,0,1,0,0,2,3,1,0};
    static constexpr int scale[][7]={
        {0,2,4,5,7,9,11}, // major
        {0,2,3,5,7,8,10}, // natural minor
        {0,2,3,5,7,9,10}, // Dorian
        {0,1,3,5,7,8,10}, // Phrygian
        {0,2,4,6,7,9,11}, // Lydian
        {0,2,4,5,7,9,10}, // Mixolydian
        {0,2,3,5,7,8,11}  // harmonic minor
    };
    int pitch(int degree) const noexcept {
        int n=degree+28;
        return key[scene]+scale[mode[scene]][n%7]+12*(n/7-4);
    }
    static const Measure& phrase(int track,int i) noexcept {
        static constexpr Measure bars[][16]={
            { // Clockwork Welcome
                {0,"4-.24---7--65-4-"},
                {5,"2-----.02-4-5---"},
                {1,"3-.13---5--43-1-"},
                {4,"4-----....1-2-3-"},
                {2,"4-.24---8--76-4-"},
                {5,"5-----.24-5-7---"},
                {1,"5--31---3-5-4-3-"},
                {4,"1---2-1-6-------"},
                {3,"7---.5-.7-5-3---"},
                {2,"6---.4-.6-4-2---"},
                {1,"5---.3-.5--31-3-"},
                {0,"2-----.02-4-7---"},
                {5,"9---8-7-5---..7-"},
                {1,"8---7-5-3---1-3-"},
                {4,"4--68---6--41-.6"},
                {0,"7-------........"},
            },
            { // Paper Satellites
                {0,"2--45-4-.2-.1-0-"},
                {3,"3---5-.7----..5-"},
                {0,"4--78-7-.4-.2-1-"},
                {4,"1---4---6--.4-.6"},
                {5,"7--24-5-.7--9-8-"},
                {2,"6---4-.2----..4-"},
                {3,"5--35-7-5--32-1-"},
                {4,"4-----....1-2-1-"},
                {1,"3-.5----.7-.5-3-"},
                {4,"4-.6----.8-.6-4-"},
                {2,"6-.8----.9-.8-6-"},
                {5,"7---5-4-2---0-2-"},
                {3,"3-.5----.7-.8-9-"},
                {0,"7--42---.4-.5-4-"},
                {4,"1-.46-.8--6-4-1-"},
                {0,"2---0-----......"},
            },
            { // Sunlit Threads
                {0,"..2-4--.2-1-0---"},
                {2,"..2-6--.4-2-1---"},
                {5,"..0-2-4-5--42-.0"},
                {3,"3-------....3-5-"},
                {1,"8---.7--5-.31---"},
                {2,"6---.4--2-.46---"},
                {3,"7--53--.2-3-5-.7"},
                {4,"6---4-----......"},
                {5,"5-7-9---7--54-2-"},
                {3,"3-5-7---5--32-0-"},
                {1,"1-3-5---3--12-3-"},
                {4,"4---1---......4-"},
                {0,"7--.4-2-0---2-4-"},
                {3,"5--.3-0-3---5-7-"},
                {4,"8---6--41--23-1-"},
                {0,"0-------........"},
            },
            { // Honey on the Sill
                {3,"7-------5--.3-2-"},
                {0,"4---.2-.0---...."},
                {5,"..2-5--.7---5-4-"},
                {2,"2-------..4-6---"},
                {1,"5---.3--1---..3-"},
                {4,"4---.1--6---.4-."},
                {0,"7---4-2-.0--2-1-"},
                {0,"0-------........"},
                {3,"..3-5-7-a---.9-."},
                {2,"8---6-4-2---..4-"},
                {1,"5---.3--1---3-5-"},
                {5,"7-------..5-4-2-"},
                {3,"3---.5--7---..5-"},
                {1,"8---.7--5---..3-"},
                {4,"4---6--41---2-1-"},
                {0,"2-----0-----...."},
            },
            { // The Floorboards Listen
                {0,"4-------......5-"},
                {0,"4---......2-1---"},
                {5,"0-------........"},
                {3,"....3---5---..7-"},
                {0,"4-------..2-4---"},
                {6,"3---.1------...."},
                {5,"..5-7-------..5-"},
                {4,"4-------........"},
                {3,"5-------..3-2---"},
                {5,"0---..........2-"},
                {6,"3-------1---..3-"},
                {0,"4-------........"},
                {5,"7-------5---4---"},
                {3,"3---5---.7--5---"},
                {4,"..4-1-----...2-1"},
                {0,"0-----------...."},
            },
            { // Little Brass Dials
                {0,"2--..4-.7-6-4--2"},
                {1,"3---1-.3--..5-3-"},
                {4,"4--..6-.8-7-6--4"},
                {0,"7---.2--4---..1-"},
                {5,"2--..5-.9-8-7--5"},
                {3,"7---5-.3--..2-3-"},
                {1,"5-.31--.3-.57--8"},
                {4,"6---4--1----...."},
                {3,"..5-7---5-.7a-7-"},
                {2,"8---.6-.4-..2-4-"},
                {1,"..3-5---3-.58-5-"},
                {0,"7---.4-.2-..1-2-"},
                {5,"0-.25-7-9--87-5-"},
                {3,"3--57---..5-3-2-"},
                {4,"1-.46-.8--6-4-1-"},
                {0,"0---.4-.7---...."},
            },
            { // Keys in Flight
                {0,"0-247---.4-24-7-"},
                {3,"5--35-7-a-9-7-5-"},
                {4,"4-.68---6-486-1-"},
                {0,"7-----------...."},
                {0,"2-479---7-4-2-4-"},
                {5,"5-7-9--87-5-4-2-"},
                {4,"1-.46--86--42-1-"},
                {0,"0-----------...."},
                {3,"3-57a---.9-75-3-"},
                {2,"4--68-9-8-6-4-2-"},
                {1,"1-.35---3-153-1-"},
                {4,"4-----------...."},
                {5,"2-579---.7-54-2-"},
                {3,"3-5-7--53-2-1-3-"},
                {4,"4-.68---6-486-1-"},
                {0,"7-----------...."},
            },
            { // Bolt for the Bookshelf
                {0,"4-.47-64.2-4--10"},
                {6,"1-.16-53.1-3--21"},
                {3,"3-.35-73.5-7--54"},
                {0,"2--40---.0-24-6-"},
                {0,"7-.79-87.4-7--64"},
                {6,"6-.68-76.3-6--43"},
                {3,"5-.35-.75-43.1-3"},
                {4,"4--68-6-4---..1-"},
                {2,"2-4-6--48-6-4--2"},
                {1,"1-3-5--37-5-3--1"},
                {0,"0-2-4--27-4-2--0"},
                {4,"1-.46-8-6---.4-6"},
                {3,"7-.53-57.a-9--75"},
                {6,"6-.31-36.8-7--63"},
                {4,"4-.68-64.6-41-34"},
                {0,"0---.0-24-679-74"},
            },
            { // Teeth in the Walls
                {0,"7-4.7-87.4-.2-10"},
                {1,"1-.58--5.3-.1-35"},
                {0,"7-4.7-87.4-.2-10"},
                {6,"6--31-.36-43.1-3"},
                {0,"0-2.4-54.7-.8-97"},
                {1,"8-.53--1.3-.5-78"},
                {3,"a-.75--37-53.2-3"},
                {1,"1---.1-35-875-31"},
                {5,"5-.57-9-.7-.5-42"},
                {3,"3-.35-7-.5-.3-21"},
                {0,"0-4.7-9-.7-4--20"},
                {1,"1-5.8-5-.3-1--35"},
                {0,"4-747-874-742-10"},
                {6,"3-636-763-631-36"},
                {1,"8-531-358-531-35"},
                {0,"7---.7-42-10.1-4"},
            },
            { // After the Last Step
                {0,"7---.4--2---1-0-"},
                {5,"2-------..0-...."},
                {3,"3---..2-0---...."},
                {4,"1-------........"},
                {5,"5---.4--2---..0-"},
                {6,"3---1---......3-"},
                {0,"2---.1--0---...."},
                {0,"................"},
                {3,"5---.7--a---9-7-"},
                {6,"8-------..6-3---"},
                {2,"4---.6--8---6-4-"},
                {5,"5-------......4-"},
                {1,"3---.1--......3-"},
                {4,"4---.1--2---..1-"},
                {0,"0-----------...."},
                {0,"................"},
            },
            { // Brass Key Carousel
                {0,"0-24.7--4-2.1-2-"},
                {3,"3-.57--.5-3.2-3-"},
                {0,"4-27.9--7-4.2-4-"},
                {4,"6--41---.1-24-6-"},
                {5,"7-59.7--5-4.2-0-"},
                {1,"1-.35--.8-5.3-1-"},
                {4,"4--68-6-4-.12-1-"},
                {0,"0---..2-4-5-7---"},
                {3,"a-.97---5--35-7-"},
                {2,"8-.76---4--24-6-"},
                {1,"8-53.1--3-5.7-5-"},
                {0,"4--20---....2-4-"},
                {5,"5-79.8--7-5.4-2-"},
                {3,"3-57.5--3-2.1-3-"},
                {4,"4--68-4-6-8.6-4-"},
                {0,"7---4--20---...."},
            }
        };
        static_assert(sizeof bars / sizeof bars[0]==firstTheme);
        return bars[track][i];
    }

    // Eight measures per theme. The three parallel one-bar lines contain
    // bass scale offsets, arpeggio positions and percussion respectively.
    struct Theme {
        const char *hero,*title;
        int tonic,scaleIndex,swingPct;
        Part lead,answer,figure,pad;
        char low[17],pattern[17],drums[17];
        Measure melody[8];
    };
    static const Theme& theme(int id) noexcept {
        static constexpr Theme songs[]={
            {"Cindercrest","Footprints in Basalt",58,2,0,Brass,Bow,Bari,Strings,
             "0-----0-4--.0---","0...1.0.2...1.0.","D..T..H.D..TS...",
             {{0,"0---4-.20--.4-5-"},{6,"6--43--13---.6-4"},{3,"3-.57---..5-3-2-"},{0,"4--20-------..0-"},
              {2,"2---6-.42--.4-6-"},{3,"7--53--03-5-7---"},{6,"6---3-.13--64-3-"},{0,"4-2-0-------...."}}},
            {"Relay","Burst Packet",61,1,0,Bit,Bite,Chip,Fiddle,
             "0-0...7.0-0.4..7","0.2.3..20..32.1.","K.H.S.HK.KH.S..H",
             {{0,"424...7-424.1-2-"},{5,"520...5-790.5-4-"},{6,"361...3-686.4-3-"},{4,"144.6-4-1---..12"},
              {0,"747..2-.424.2-1-"},{2,"648..4-.646.4-2-"},{5,"975.7-5-420.2-4-"},{0,"747.2-1-0---...."}}},
            {"Mireglass","The Hidden Blade",59,3,4,Lute,Clarinet,Pizz,Vox,
             "0--..4...7-.0-..",".10...2..01...2.","T...r..H..T..x.H",
             {{0,"0.10--4.5-4..10."},{1,"1.31--5.8-5..31."},{6,"6.43.1-..31.3-6-"},{0,"7-.42.10----...."},
              {3,"3.53--7.a-7..53."},{1,"5.31.3--5.8..53."},{6,"6-3.1-3..643.10."},{0,"4-210---..0....."}}},
            {"Kestrel","Bank Shot",62,2,6,Flute,Pizz,Lute,Strings,
             "0--.4.7...4-2...","..X.20...3.2..0.","K..H.rH..K..S.H.",
             {{0,"7-42..4-2-.02-4-"},{3,"5-73..5-3-.23-5-"},{1,"8-53..5-3-.13-5-"},{4,"6--41-4-..6-8-9-"},
              {2,"8-64..6-4-.24-6-"},{3,"7-a5..7-5-.32-0-"},{6,"1-36--3-6--43-1-"},{0,"2-.47---..4-0---"}}},
            {"Solwing","The Sky Opens",60,4,0,Fiddle,Brass,Harp,Strings,
             "0-------4---7---","012.321.012.34..","K.....x.T.....x.",
             {{0,"2---4-5-7-----.4"},{1,"8-----.75--31---"},{3,"3--57--.a-9-7-5-"},{4,"6---4-------..6-"},
              {5,"7---9--.7--54-2-"},{2,"4-6-8---.6--4-2-"},{1,"3-5-8---.7--6-4-"},{0,"7-----------...."}}},
            {"Quarry","Steel and Shale",55,1,3,Bari,Brass,Bite,Organ,
             "0-.0..0.4-.4..2.","00..1.1022..1.10","D.r.S..DD.r.S.T.",
             {{0,"0-0..4-2--0.1.2."},{0,"0-0..7-4--2.1.0."},{5,"5-5..7-9--7.5.4."},{4,"4-4.1-4---....4."},
              {3,"3-3..7-5--3.2.0."},{5,"2-2..5-7--9.7.5."},{4,"4-1.6-4.1--24-1-"},{0,"0---..0.0---...."}}},
            {"Vesper","Lavender Veil",60,6,0,Vox,Chime,Harp,Organ,
             "0-------..4---..",".0..1..2..3.2...","T.........x.....",
             {{0,"7------6.4--2---"},{5,"..5-7---.9--7-5-"},{4,"4---..6-8---6-4-"},{0,"2-----1-0---...."},
              {3,"5---.7--a---9-7-"},{1,"8-------.5--3-1-"},{4,"..4-6-8-6---.4-6"},{0,"7-------..0-...."}}},
            {"Axle","Freewheel",58,5,7,Chip,Mallet,Clav,Fiddle,
             "0..4.7..0..4.2..","0123210.01232...","K.H.r.K.K.H.S.H.",
             {{0,"02474-2.0-247---"},{6,"13686-3.1-368---"},{3,"03575-3.0-357-5-"},{4,"14684-1.4---..1-"},
              {0,"24797-4.2-479---"},{5,"25795-2.5-797---"},{3,"a7535-7.5-321-3-"},{0,"74202-4.0---...."}}},
            {"Tidelock","Reef at High Water",57,2,14,Marimba,Flute,Harp,Vox,
             "0---..4..7--..4.","..12.3....21.0..","T..x..H..T....x.",
             {{0,"0--24--57---..5-"},{3,"3--57--a7-5-3---"},{6,"1--36--86-4-3-1-"},{0,"2---.4--0---...."},
              {5,"5--79--75---..2-"},{3,"3--57--53--21-0-"},{1,"1--35--86-4-3-1-"},{0,"0---.2--4---0---"}}},
            {"Volta","Static Wings",65,4,0,Bite,Bit,Chime,Chip,
             "0.7..4..0.7..4.2",".02..13..24..13.","K.xHS.x.K.xHS.xx",
             {{0,"47424-.797947-.2"},{1,"58535-.8a8a58-.3"},{2,"64628-.686424-.6"},{4,"81846-.41---..46"},
              {5,"79759-.797525-.7"},{3,"a7a57-.375735-.7"},{1,"85835-.135314-.6"},{0,"74724-.70---...."}}},
            {"Flux","Pole Reversal",64,2,0,Celeste,Bite,Bit,Organ,
             "0.7.0.7.4.2.4.2.","30.3.0..21.2.1..","K..HS..xK..Hr..x",
             {{0,"0.7.2.4.4-2-7-0-"},{3,"3.a.5.7.7-5-a-3-"},{6,"1.8.3.6.6-3-8-1-"},{0,"7.0.4.2.0---..2-"},
              {2,"2.9.4.6.6-4-9-2-"},{5,"2.9.5.7.7-5-9-2-"},{1,"8.1.5.3.5-4-3-1-"},{0,"0.7.4.2.7---...."}}},
            {"Suture","Needlepoint",61,4,0,Clav,Celeste,Mallet,Vox,
             "0---.2..4---.7..","0..1..2.3..1..2.","r.xxr.xxr.xxr.H.",
             {{0,"2.2.24-...7.4--2"},{1,"3.3.35-...8.5--3"},{2,"4.4.46-...8.6--4"},{0,"2.2.21-...0....."},
              {3,"5.5.57-...a.7--5"},{2,"4.4.48-...9.8--4"},{4,"6.6.68-.6-4.1--2"},{0,"4.4.42-...0....."}}},
            {"Ashplume","Second Sunrise",63,0,2,Fiddle,Chime,Lute,Brass,
             "0---..2.4-.7--..","3.2.10..0.1.23..","K...S..H..K.S.H.",
             {{5,"9-.75-.20---.2-5"},{3,"7-.53-.07---.5-3"},{0,"2-4-7-9-7-----2-"},{4,"1-4-6-8-6---4-1-"},
              {5,"2-.57-.95---.7-9"},{3,"a-.75-.30---.3-5"},{4,"4-6-8--64--21-6-"},{0,"7-------4-2-0---"}}},
            {"Trice","Three at the Gate",57,6,0,Bassoon,Brass,Bow,Organ,
             "0-.0-.0-...4-.7.","0..0..0..2..1..2","D..D..D.S..H..T.",
             {{0,"0-.0-.0.4---.2-1"},{3,"3-.3-.3.7---.5-3"},{5,"5-.5-.5.9---.7-5"},{4,"4-.4-.4.6-8-6-4-"},
              {0,"7-.4-.2.0---.4-2"},{5,"9-.7-.5.2---.5-7"},{4,"8-.6-.4.1-.4-.6."},{0,"7-.7-.7.0---...."}}},
            {"Zephyr","Past the Cloudline",62,0,8,Flute,Harp,Pizz,Fiddle,
             "0-.47-.40-.47-.4","0.12..1.0.12..3.","T.xxT.xxT.xxT.H.",
             {{0,"4--27---..4-2--4"},{5,"5--29---..7-5--7"},{3,"a--97--53---.5-7"},{4,"8--64--14---..1-"},
              {2,"2--48---..6-4--6"},{3,"7--5a---..9-7--5"},{4,"6--48--64--21--6"},{0,"7---.4--7---...."}}},
            {"Bastion","Treads at Dawn",58,1,0,Brass,Bassoon,Bow,Bari,
             "0---0-.04---4-.4","0..0X...2..2X...","D..rS.rrD..rS.Sr",
             {{0,"0--04---4--42---"},{5,"2--25---5--57---"},{6,"6--63-1-3--36-8-"},{0,"7---4---0---..0."},
              {3,"3--37---7--75---"},{5,"5--59---9--97---"},{4,"6--64-1-4--46-4-"},{0,"2---1---0---...."}}},
            {"Skimmer","Whitecaps",60,5,11,Chip,Flute,Marimba,Harp,
             "0..4--.7..4..2--","..10.23...12.30.","K..H.r.K..H..r.H",
             {{0,".2-4--.74-.24--0"},{6,".1-3--.63-.13--6"},{3,".5-7--.a7-.53--2"},{0,".0-4--.20---...."},
              {5,".2-5--.97-.54--2"},{3,".3-5--.75-.32--0"},{6,".1-3--.63-.14--2"},{0,".4-7--.42--0...."}}},
            {"Osprey","Spinning Horizon",64,2,0,Bite,Brass,Clav,Strings,
             "0.4.0.4.7.4.0.4.","0202.1212323.121","K.xHr.xHT.xHS.xH",
             {{0,"4-047-479---7-4-"},{3,"5-357-57a---7-5-"},{6,"3-136-368--63-1-"},{4,"1-414-648---.6-4"},
              {2,"4-246-468---6-4-"},{5,"5-257-579---7-5-"},{6,"6-368-686--43-1-"},{0,"0-407-470---...."}}},
            {"Orryx","Midnight Trench",54,3,0,Organ,Vox,Bari,Strings,
             "0----------4---2","0......1.....2..","D..........x....",
             {{0,"0------10---..4-"},{1,"5---.3----1-...."},{0,"2---1---0---..7-"},{6,"6-------.3--...."},
              {3,"3------57---..5-"},{1,"8---.5----3-1---"},{6,"6---3---..1-0-1-"},{0,"0-----------...."}}},
            {"Helix","Shell Staircase",60,2,6,Harp,Clarinet,Celeste,Strings,
             "0---.2--.4--.7--","01234.3210.12.3.","T....x...T...x..",
             {{0,"0-2-4--79--74-2-"},{1,"1-3-5--8a--85-3-"},{2,"2-4-6--89--86-4-"},{3,"3-5-7--a7---.5-3"},
              {5,"9-7-5--20--25-7-"},{6,"8-6-3--13--68-6-"},{4,"6-4-1--46--84-1-"},{0,"2-4-7---0---...."}}},
            {"Argus","The Watchful Choir",58,6,0,Vox,Organ,Chime,Fiddle,
             "0------7---4---7","...21......31...","T.....x......r..",
             {{0,"2--.1-2-4-----.6"},{0,"7--.6-7-4---...."},{5,"5--.4-5-7-----.9"},{4,"8--.6-8-4---...."},
              {3,"a--.9-a-7---..5-"},{1,"3--.1-3-5---..8-"},{4,"6--.4-6-8---6-4-"},{0,"7-------....2-0-"}}},
            {"Spindle","Needle Rain",62,3,2,Pizz,Bit,Clav,Fiddle,
             "0..7.4....0..2.4",".0.21..0.2.10..2","K..r.H.r..K.r..H",
             {{0,"042.107..42.1.0."},{1,"153.318..53.1.3."},{3,"375.537..75.3.1."},{0,"042.1.0.4---..10"},
              {5,"597.725..97.5.2."},{3,"375.730..57.3.1."},{1,"153.853..13.5.1."},{0,"042.107.0---...."}}},
            {"Auralis","The Space Between Tides",59,4,3,Flute,Vox,Celeste,Organ,
             "0-------7---..4-","0..2...3....1..2",".....x..T.......",
             {{0,"4-------..3-4-7-"},{1,"8-------.5--3---"},{2,"6---.8--9-----.6"},{0,"7-------....4---"},
              {3,"5---..7-a-------"},{1,"8---.5--3---..1-"},{4,"4---..6-8---6-4-"},{0,"2-------0---...."}}},
            {"Prism","Scatterlight",63,4,0,Celeste,Harp,Chime,Vox,
             "0---.4..7---.2..","0..2..4.3..1..0.","x..H..x.H..x..H.",
             {{0,"2..4..7.9--74--2"},{1,"3..5..8.a--85--3"},{2,"4..6..8.9--86--4"},{4,"6..8..4.1---..1."},
              {3,"a..7..5.7--53--0"},{5,"9..7..5.7--54--2"},{1,"8..5..3.5--31--3"},{0,"7..4..2.0---...."}}},
            {"Riftjaw","Below the Tile",55,3,0,Bari,Bite,Bassoon,Brass,
             "0---.0.10---.4.1","00...10.22...10.","DD...T.HD....ST.",
             {{0,"0---.1-04.2.1-0-"},{1,"1---.3-15.3.1-3-"},{0,"0---.1-07.4.2-1-"},{6,"6--31---..3-.1-0"},
              {5,"5---.7-59.7.5-4-"},{3,"3---.5-37.5.3-2-"},{1,"1---.3-18.5.3-1-"},{0,"0--10---..0....."}}},
            {"Pall","Quiet Harvest",61,6,0,Bassoon,Organ,Lute,Vox,
             "0-----4---7-----","0.....2...1...0.","D.....r.......r.",
             {{0,"7---.6--4-----2-"},{5,"5---.4--2---...."},{3,"3---.2--0-----3-"},{4,"4---.1--6---...."},
              {1,"8---.5--3-----1-"},{3,"5---.3--0---..3-"},{4,"4-6-8---6---4-6-"},{0,"7---.4--0---...."}}},
            {"Lucerna","Wick and Window",65,0,10,Chime,Flute,Harp,Vox,
             "0---..7-..4-....",".0..12...3..21..","...x..H....x..H.",
             {{0,".4-2.4----7-4-2-"},{3,".5-3.5----7-5-3-"},{5,".7-5.7----9-7-5-"},{2,".6-4.2------...."},
              {1,".3-1.3----5-7-8-"},{3,".7-5.3----0-3-5-"},{4,".6-4.6----8-6-4-"},{0,".7-4.2----0-...."}}},
            {"Hollow","Rider Without a Shadow",57,1,4,Bow,Brass,Lute,Organ,
             "0.04..0.0.74..4.","0..X..102..X..21","T.rr..D.T.rr..D.",
             {{0,"0.04--2.0.04--7."},{5,"5.57--9.7.75--2."},{6,"6.63--1.3.36--8."},{4,"4.46--8.4---.1.4"},
              {3,"3.35--7.5.53--0."},{5,"2.25--7.9.97--5."},{4,"4.41--4.6.68--6."},{0,"7.74--2.0---...."}}},
            {"Jinx","Joker at the Hinge",60,6,18,Clav,Bassoon,Pizz,Organ,
             "0.4..7.20.4..2.7","..X..1.X..X..2.X","K.r..H.rT.r..H.S",
             {{0,"0.4..2.76-7.4.2."},{4,"1.6..4.87-6.4.1."},{0,"2.7..4.98-7.4.2."},{5,"5.9..7.52---..0."},
              {3,"3.7..5.a9-a.7.5."},{1,"1.5..3.87-5.3.1."},{4,"6.4..1.68-6.4.1."},{0,"0.2..4.70---...."}}},
            {"Biscuit","Short Legs, Long Way",62,0,13,Clarinet,Pizz,Mallet,Lute,
             "0.4.7..40.2.4..7",".0.1..X..2.1..X.","K.xH.r.HK.xx.r.H",
             {{0,"0-2.4..47-4.2..0"},{3,"3-5.7..7a-7.5..3"},{0,"2-4.7..74-2.1..2"},{4,"1-4.6..64---..1."},
              {5,"2-5.7..79-7.5..2"},{1,"1-3.5..58-5.3..1"},{4,"4-6.8..86-4.2..1"},{0,"0-2.4..70---...."}}},
            {"Domino","White Gloves at Midnight",58,2,21,Piano,Clarinet,Bassoon,Pizz,
             "0---2---4---5-6-","..X....1..X..0..","x..Hr.Hxx..Hr..H",
             {{0,"..2-.4.5--7..4-2"},{3,"3---..5..7-.5-3-"},{1,"..1-.3.5--8..5-3"},{4,"4---..1..6--...."},
              {2,"..2-.4.6--8..6-4"},{5,"5---..7..9-.7-5-"},{1,"..5-.3.1--3..5-4"},{0,"2---..0..7--...."}}},
            {"Taiga","Snowbound Sprint",60,2,2,Fiddle,Flute,Bow,Harp,
             "0-047-040-047-04","0.102.103.212.10","K.xxT.HxK.xxS.Hx",
             {{0,"0-47----4-247-9-"},{6,"8-63----1-368-6-"},{3,"5-37----5-357-a-"},{0,"9-74----2-10----"},
              {2,"2-46----4-689-8-"},{3,"7-53----0-357-5-"},{4,"4-68--6-4-214-6-"},{0,"7-42----0---...."}}},
            {"Mochi","One More Loop",65,5,16,Marimba,Bit,Pizz,Harp,
             "0---.7.4..0-.2.4","..12.3.2..10.X..","T..x.r.H..K..r.x",
             {{0,"2-4.7-42.0-24--."},{3,"3-5.7-53.0-35--."},{6,"1-3.6-31.1-36--."},{0,"7-4.2-10----...."},
              {1,"3-5.8-53.1-35--."},{5,"5-7.9-75.2-57--."},{3,"7-a.7-53.5-32-1."},{0,"0-2.4-20----...."}}},
        };
        static_assert(sizeof songs/sizeof songs[0]==themeCount);
        // Fail at compile time if an edit creates an invalid pitch offset
        // or drops a step from one of the three parallel rhythm lines.
        static_assert([] {
            auto allowed=[](char symbol,const char* alphabet){
                for(;*alphabet;++alphabet)if(symbol==*alphabet)return true;
                return false;
            };
            for(const Theme& t:songs){
                if(t.scaleIndex<0||t.scaleIndex>=7||t.swingPct<0||t.swingPct>40)return false;
                for(int i=0;i<16;++i){
                    if(!allowed(t.low[i],"01234567.-")||!allowed(t.pattern[i],"01234.X")||
                       !allowed(t.drums[i],"DKSTHxr."))return false;
                    for(const Measure& m:t.melody)
                        if(m.root<0||m.root>6||!allowed(m.tune[i],"0123456789a.-"))return false;
                }
            }
            return true;
        }(),"Invalid theme notation");
        return songs[id];
    }

    // The lead and response exchange roles, then the percussion thins for
    // a smaller trio before the closing tutti. All four passes fit 32 bars.
    void playTheme(const Theme& song) noexcept {
        const int k=step,part=(bar/8)%4,measure=bar%8;
        const Measure& line=song.melody[measure];
        const int root=line.root;
        const bool trio=part==2,finale=part==3;
        const float hand=(measure/2)%2?1.f:-1.f;
        const float beat=15.f/bpm[scene];
        wait=int(beat*48000.f*(1.f+(k%2?-1:1)*.01f*song.swingPct)+.5f);
        auto degree=[&](int d){
            return song.tonic+scale[song.scaleIndex][d%7]+12*(d/7);
        };
        auto ticks=[&](const char* pattern){
            int j=k+1;
            while(j<16&&pattern[j]=='-')++j;
            return j-k;
        };
        auto keyAt=[&](int position){
            int base=degree(root);
            if(base>65)base-=12;
            return base+degree(root+2*(position%3))-degree(root)+12*(position/3);
        };
        const char note=line.tune[k];
        if(note!='.' && note!='-'){
            const int n=ticks(line.tune);
            const int p=degree(note=='a'?10:note-'0');
            const bool reply=part==1 || (trio && measure%2) ||
                (part==0 && (measure==3 || measure==6));
            const Part lead=reply?song.answer:song.lead;
            // Plucked voices need space to ring past their nominal value.
            float amp=.397f,tail=.017f;
            switch(lead){
            case Lute:case Clav:case Pizz:case Bow:case Marimba:case Mallet:
                amp=.569f;tail=.143f;break;
            case Chime:case Celeste:case Harp:case Piano:
                amp=.49f;tail=.224f;break;
            case Vox:case Organ:amp=.331f;tail=.079f;break;
            case Fiddle:case Bassoon:amp=.443f;tail=.057f;break;
            default:break;
            }
            const float duration=n*beat*(trio?.96f:.89f);
            play(lead,p,amp*(k%4?.914f:1.f),hand*(reply?-.29f:.19f),duration+tail);
            // Delayed echoes answer longer intervals on the other side.
            // At the cadence the responses become octave doublings.
            if(n>=3&&!trio){
                const int octave=finale&&p<74?12:0;
                play(reply?song.lead:song.answer,p+octave,finale?.165f:.125f,
                     -.63f*hand,duration+.080f,finale?270:int(beat*48000*1.5f));
            }
        }
        const char low=song.low[k];
        if(low!='.'&&low!='-'){
            int bass=degree(root)-24;
            if(bass<34)bass+=12;
            if(bass>47)bass-=12;
            const int offset=degree(root+low-'0')-degree(root);
            play(Bass,bass+offset,k==0?.433f:trio?.213f:.298f,.02f,
                 beat*(ticks(song.low)+.31f));
        }
        if(k==0&&!trio){
            const float volume=song.pad==Strings||song.pad==Vox||song.pad==Organ?.091f:.122f;
            for(int i=0;i<3;++i)
                play(song.pad,keyAt(i),volume,(i-1)*.72f,beat*15.9f,306*i);
        }
        const char figure=song.pattern[k];
        if(figure=='X'){
            for(int j=0;j<3;++j)play(song.figure,keyAt(j),.137f,(j-1)*.68f,beat*2.21f,172*j);
        }else if(figure!='.'){
            int i=figure-'0';
            if(part==1 && i<3)i=2-i;
            const float pan=.57f*hand*(i%2?1.f:-1.f);
            play(song.figure,keyAt(i),trio?.277f:.182f,pan,beat*1.74f+.045f,103);
        }
        if(trio){
            if((k==6||k==14)&&measure%2==0)
                play(song.pad,keyAt(1)+(k==14?12:0),.102f,hand*.49f,beat*4);
            return;
        }
        switch(song.drums[k]){
        case 'D':play(Tom,36,.341f,-.14f,.421f);break;
        case 'T':play(Tom,46,.232f,.31f,.25f);break;
        case 'K':play(Tap,36,.302f,.022f,.22f);break;
        case 'S':play(Snare,52,.173f,.24f,.154f);break;
        case 'H':play(Brush,48,.132f,.45f,.097f);break;
        case 'x':play(Brush,48,.073f,-.35f,.065f);break;
        case 'r':play(Mallet,81,.092f,-.29f,.056f);break;
        }
        if(measure%4==3&&finale&&k>=13)
            play(Tom,51-3*(k-13),.156f,.28f*(k-14),.19f);
        if(part==1 && k==15 && measure%2==0)
            play(Brush,48,.094f,-.58f,.073f);
    }

    // Additional orchestrations. In pursuit both percussion patterns
    // land on the same quarter-note clock, even as their accents change.
    void arrange(const Measure& m,int k,int section,int local,float t,int bass,const int* board) noexcept {
        const int root=m.root;
        const int fifth=pitch(root+4)-pitch(root);
        const float hand=(section&1)?1.f:-1.f;
        const bool bridge=(section==3 || section==6) && local<6;
        auto chord=[&](int instrument,float volume,float beats,int spread=115){
            for(int i=0;i<3;++i)
                play(instrument,board[i],volume,hand*(i-1)*.73f,t*beats,spread*i);
        };
        auto tune=[&](int instrument,float volume,float duration,float pan,int octave=0){
            const char symbol=m.tune[k];
            if(symbol=='.'||symbol=='-')return;
            const int degree=symbol=='a'?10:symbol-'0';
            int stop=k+1;
            while(stop<16 && m.tune[stop]=='-')++stop;
            const float release=instrument==Chime||instrument==Piano?.32f:
                                instrument==Mallet?.15f:.016f;
            play(instrument,pitch(degree)+octave,k%4?.91f*volume:volume,pan,
                 duration*(stop-k)*t+release);
        };
        if(scene==5){
            // Swung wooden keys, high bell answers and quiet offbeat pizzicato.
            const int leads[]={Mallet,Chip,Piano,Chime,Clarinet,Mallet,Pizz,Piano};
            if(!bridge)tune(leads[section],section==1?.34f:.488f,.91f,-.21f*hand);
            if(k==0||k==10){
                play(Bass,bass+(k==0?0:fifth),k==0?.361f:.256f,.04f,t*5.5f);
                if(k==0)chord(Piano,.126f,8,459);
            }
            if(k==4||k==12){
                play(Pizz,board[(k==4)?1:2],.301f,hand*.57f,.32f);
                play(Brush,48,.082f,-.39f,.079f);
            }
            if((k==6||k==14)&&(bridge||local%2==1))
                play(Chime,board[k==6?1:0]+12,bridge?.211f:.101f,.64f*hand,.52f);
            if(bridge&&k%2==0){
                static constexpr int shape[]={0,1,2,1,2,0,1,2};
                const int i=shape[k/2];
                play(Mallet,board[i]+(k==8?12:0),.278f,.41f*(i-1),t*4);
            }
        }else if(scene==6){
            // Rising four-bar brass call. The fourth downbeat is the
            // resolution. No fresh attacks during the last seven ticks.
            const bool close=local%4==3;
            tune(Brass,.366f,.93f,-.19f);
            if(k==0||k==8||(!close&&(k==3||k==14))){
                play(Tom,k?45:38,k?.183f:.329f,k?.42f:-.28f,.35f);
                if(k==0||!close)play(Bass,bass+(k==8&&!close?fifth:0),.474f,0,t*(close?14:6));
            }
            if(k==0){
                chord(Strings,close?.183f:.116f,close?15:13);
                if(close)chord(Piano,.219f,12,308);
                play(Brush,40,.217f,.51f,.14f);
            }
            if(!close&&k%2==0){
                static constexpr int run[]={0,1,2,0,1,2,0,1};
                const int i=run[k/2];
                play(Chip,board[i]+(k>=12?12:0),.169f,.61f*hand,t*1.54f);
                if(k==4||k==12)play(Snare,50,.20f,-.27f,.146f);
                if(local%4==2&&k>=10)
                    play(Snare,52,.123f+.007f*(k-10),.33f,.108f,361);
            }
            if(close&&(k==0||k==2||k==4||k==6))
                play(Chime,pitch(root+k%6)+(k==6?12:0),.215f,.29f*(k/2-1),.82f);
        }else if(danger(scene)){
            const bool surrounded=scene==8;
            const bool drumFill=local%4==3;
            const bool accent=surrounded?(k==0||k==3||k==6||k==10||k==12):
                                         (k==0||k==6||k==12);
            const bool breakBeat=bridge&&local%4==2;
            const int leads[]={Bite,Chip,Brass,Bow,Chip,Brass,Pizz,Bite};
            int lead=leads[(section+(surrounded?2:0))%8];
            if(!breakBeat)tune(lead,lead==Brass?.314f:.372f,.82f,.245f*hand);
            if(k==0||k==6||k==8||k==14){
                const int interval=k==8?fifth:k==6?12:0;
                play(Bass,bass+interval,k==0?.516f:.338f,.04f,k==0?5*t:2.6f*t);
            }
            if(k==0&&!bridge)chord(Strings,surrounded?.11f:.071f,16);
            if(accent){
                play(Tom,k==0?37:44,surrounded?.356f:.263f,k==0?-.04f:hand*.326f,.281f);
                play(Bow,pitch(root-7),.299f,-.50f*hand,t*2.84f);
                if(surrounded)play(Bite,board[1],.129f,.72f*hand,t*1.55f);
            }
            if(!breakBeat){
                if(k%2==0){
                    static constexpr int bow[]={0,2,1,0,2,1,0,2};
                    int i=bow[k/2];
                    play(Bow,board[i],accent?.21f:.154f,hand*(i-1)*.63f,t*1.71f);
                }
                if(k==4||k==12||(drumFill&&k==15)||(surrounded&&k==9))
                    play(Snare,k==9?53:51,k==4||k==12?.245f:.15f,.243f,.158f);
                if((k%4==2)||(surrounded&&k%2==1))
                    play(Brush,44,k%4==2?.133f:.075f,-.48f,.064f);
                if(drumFill&&k>=12)
                    play(Tom,53-(k-12)*3,.188f,(k-13)*.31f,.177f);
            }
            if(surrounded&&(k==0||k==8||k==13)){
                // Phrygian second on the offbeat before a return to E.
                if(k==13)play(Brass,pitch(1),.177f,.58f*hand,t*2.82f);
                else chord(Brass,.126f,2.76f);
            }else if(!surrounded&&k==10){
                play(Pizz,pitch(root+4),.184f,-.67f*hand,t*2.5f);
            }
        }else if(scene==9){
            // Descending music-box phrase over a low string chorale.
            if(!bridge)tune((section&1)?Piano:Chime,.429f,.95f,-.206f);
            if(k==0){
                play(Bass,bass,.357f,-.031f,t*10);
                chord(Strings,.126f,16.2f,368);
                play(Piano,pitch(root-7),.306f,.369f,1.74f);
                if(local==0)play(Tom,36,.233f,.06f,.50f);
            }
            if(k==6||k==10||k==14){
                int i=k==6?1:k==10?2:0;
                play(Piano,board[i],k==6?.239f:.199f,.58f*hand,.96f);
                if(bridge||local==7)
                    play(Chime,board[i]+12,.163f,-.64f*hand,.93f,527);
            }
        }else{
            // Title B. A syncopated brass melody trades bars with bright
            // chip responses and a walking triangle-wave bass.
            const int leads[]={Brass,Chip,Clarinet,Mallet,Piano,Brass,Chip,Clarinet};
            if(!bridge)tune((local&1)?leads[(section+1)%8]:leads[section],.403f,.88f,.22f*hand);
            if(k%4==0){
                const int notes[]={0,fifth,12,fifth};
                play(Bass,bass+notes[k/4],k==0?.469f:.305f,.036f,t*3.16f);
                if(k==0||k==8)play(Tap,36,.217f,0,.253f);
                else play(Snare,52,.116f,-.319f,.128f);
            }
            if(k==2||k==10)chord(Pizz,.192f,2.53f,160);
            if(k==6||k==14){
                play(Mallet,board[(k/4)%3]+12,.189f,-.59f*hand,.26f);
                play(Brush,44,.105f,.35f,.061f);
            }
            if(bridge||local%4==3){
                static constexpr int walk[]={0,1,2,0,2,1,0,1};
                if(k%2==0){
                    int i=walk[k/2];
                    play(bridge?Chip:Piano,board[i]+(k==6?12:0),bridge?.274f:.183f,.47f*(i-1),t*2.1f);
                }
            }
        }
    }

    void nextStep() noexcept {
        if(scene>=firstTheme){
            playTheme(theme(scene-firstTheme));
            if(++step==16){step=0;++bar;}
            return;
        }
        const int section=(bar/8)%8, local=bar%8;
        const auto& m=phrase(scene,bar%16);
        const bool quiet=section==3||section==6;
        const bool night=scene==4, dusk=scene==3;
        const int k=step;
        // Unlike notes in the synth, tempo ticks swing in opposite pairs,
        // so changing the amount never changes the length of the bar.
        const float tick=15.f/bpm[scene];
        wait=int(tick*48000.f*(1.f+(k%2?-1:1)*.01f*swing[scene])+.5f);
        const int root=m.root;
        int bass=pitch(root-14);
        if(bass<35)bass+=12;
        int board[4]={pitch(root),pitch(root+2),pitch(root+4),pitch(root+6)};
        for(int& p:board)if(p>69)p-=12;
        std::sort(board,board+3);
        if(scene>=5){
            arrange(m,k,section,local,tick,bass,board);
            if(++step==16){step=0;++bar;}
            return;
        }
        const float width=night?.82f:.74f;
        const float direction=(section%2)?1.f:-1.f;
        const bool end=local==7;
        if(k==0){
            play(Bass,bass,night?.42f:.52f,-.012f,tick*(night?12:7));
            if(dusk || night || quiet || (section%2 && local<6)){
                for(int i=0;i<3;++i)
                    play(Strings,board[i],night?.134f:.093f,(i-1)*width,tick*16.2f,211*i);
            }
            if(!night && !quiet)play(Tap,35,.302f,0,.24f);
        }
        if(!night&&k==8 && (!quiet||!end)){
            bool fifth=((bar+section)%3)!=0;
            play(Bass,bass+(fifth?pitch(root+4)-pitch(root):0),.33f,.035f,tick*5);
            if(!quiet&&!dusk&&bar%2)play(Tap,36,.170f,-.09f,.20f);
        }
        if(k==14&&!night&&!end&&local%2&&!quiet){
            int next=pitch(phrase(scene,(bar+1)%16).root-14);
            if(next<35)next+=12;
            play(Bass,next+(bass<next?-2:2),.204f,.018f,tick*2);
        }
        // The melody moves between pulse, reed, piano and celesta at
        // phrase boundaries. Two interludes give the tune room to breathe.
        static constexpr int leads[5][8]={
            {Chip,Clarinet,Piano,Chime,Clarinet,Chip,Pizz,Clarinet},
            {Chip,Piano,Clarinet,Chime,Piano,Chip,Chime,Clarinet},
            {Clarinet,Chip,Piano,Chime,Chip,Clarinet,Chime,Piano},
            {Piano,Clarinet,Chip,Pizz,Clarinet,Piano,Chime,Chip},
            {Chime,Piano,Clarinet,Chime,Piano,Chip,Chime,Clarinet}
        };
        const int lead=leads[scene][section];
        const char note=m.tune[k];
        if(note!='.'&&note!='-'&&(!quiet||(local>=6&&section==3))){
            const int degree=note=='a'?10:note-'0';
            int length=1;
            while(k+length<16&&m.tune[k+length]=='-')++length;
            const int p=pitch(degree);
            float strength=lead==Chip?.437f:lead==Clarinet?.50f:.59f;
            if(night)strength*=.66f;
            if(k%4)strength*=.88f;
            float hold=lead==Piano || lead==Chime?.27f:.019f;
            play(lead,p,strength,.20f*direction,length*tick*.94f+hold, k%4?135:0);
            if(section==5 && length>=3 && !night)
                play(Chime,p+12,.119f,-.48f*direction,tick*length+.2f,475);
        }
        // Accompany with walking pizzicato, offbeat chord stabs, or
        // keyboard broken chords. The night cue keeps more open space.
        if(night){
            if(k==0 || k==10 || (k==6&&local%2)){
                const int degree=k==0?0:k==6?2:4;
                play(Piano,pitch(root+degree-7),.33f,k==10?.43f:-.35f,1.56f);
            }
            if(k==12 && local%2==0)
                play(Chime,pitch(root+4+7),.109f,.71f,1.55f);
        }else if(quiet||dusk||section==2||section==7){
            static constexpr int patterns[3][8]={
                {0,1,2,1,0,1,2,1},{0,2,1,2,3,2,1,2},{0,1,2,3,2,1,2,1}
            };
            if(k%2==0&&(!end||k<12)){
                int fig=patterns[(bar/2+section)%3][k/2];
                int octave=fig==3?12:0;
                int p=board[fig%3]+octave;
                play(quiet?Piano:(k%4?Pizz:Piano),p,quiet?.35f:k%4?.171f:.230f,
                     direction*(fig-1.5f)*.37f,tick*(quiet?5:3.1f),101);
                if(quiet && k==6 && local%2==0)
                    play(Chime,pitch(root+7),.194f,.52f*direction,.91f);
            }
        }else{
            if(k==0||k==8){
                for(int i=0;i<3;++i)
                    play(Piano,board[i],k==0?.181f:.125f,(i-1)*width,tick*6.5f,264*i);
            }
            if(k==4||k==12){
                const int hi=(local+k/4)%3;
                play(Pizz,board[hi]+12,.209f,direction*.45f,.26f);
                play(Pizz,board[(hi+1)%3],.253f,-direction*.34f,.31f,185);
                play(Brush,48,.19f,.21f,.12f);
            }
            if(k==2 || k==10 || (k==14&&!end))
                play(Brush,48,.094f,-.37f,.082f);
            if(k==6&&!end)
                play(Pizz,board[0],.163f,.26f,.22f,132);
        }
        if(++step==16){step=0;++bar;}
    }
};
