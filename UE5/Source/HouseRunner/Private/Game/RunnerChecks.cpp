#include "../RunnerCharacterFrame.h"
#include "RunnerChecks.hpp"
#include "game.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
constexpr float StepSeconds = 1.f / tickRate;
constexpr unsigned RunSeed = 0x41524941;
static_assert(heroCount == 33 && classCount == 8 && speciesCount == 40);
static_assert(Audio::ScareCount == 30 && PageCount == 12 && tickRate == 120);

struct Checks {
    Game& g;
    Window& win;
    std::string stage;
    unsigned timestamp = 500;
    std::array<bool, PageCount> screens{};

    void require(bool passed, const std::string& reason) const {
        if (!passed) throw std::runtime_error(stage + " / " + reason);
    }

    void screen(Page expected) {
        require(g.page == expected, "expected screen " + std::to_string(expected) +
                ", got " + std::to_string(g.page));
        screens[expected] = true;
    }

    void inject(Event event) {
        event.time = timestamp;
        timestamp += 20;
        g.input(&win, event);
    }

    void button(int code, bool down, float x = 0, float y = 0) {
        Event e{};
        if (code >= Mouse::Base) {
            const float k = std::min(win.width / 1200.f, win.height / 720.f);
            e.type = down ? EventType::ButtonDown : EventType::ButtonUp;
            e.button.id = static_cast<B>(code - Mouse::Base);
            e.button.x = int(win.width * .5f + x * k);
            e.button.y = int(win.height * .5f + y * k);
        } else {
            e.type = down ? EventType::KeyDown : EventType::KeyUp;
            e.key.scan = code;
        }
        inject(e);
    }

    void tap(int code) {
        button(code, true);
        button(code, false);
    }

    void ticks(int count, float forward = 0, bool sprint = false) {
        for (int i = 0; i < count; ++i) g.tick(StepSeconds, forward, 0, sprint);
        timestamp += unsigned(1000 * count / tickRate);
    }

    void audio() {
        // Isolate each loaded sound from ambient, menu, and other cue tails.
        // This runs locally in memory without submitting samples to a device.
        stage = "audio";
        constexpr int frames = 4096;
        std::vector<float> stereo(frames * 2);
        auto peak = [&] {
            float maximum = 0;
            for (float sample : stereo) {
                if (!std::isfinite(sample)) require(false, "nonfinite sample");
                maximum = std::max(maximum, std::abs(sample));
            }
            return maximum;
        };
        require(g.warning.empty(), g.warning);
        auto& mixer = g.audio;
        mixer.update(0, true, 0, 0, true);
        mixer.score.set(0, 0);
        mixer.levels(0, 100);
        for (int i = 0; i < 4; ++i) mixer.render(stereo.data(), frames);
        require(peak() < 1.e-6f, "nonzero muted bus");
        for (int i = 0; i < Audio::ScareCount; ++i) {
            mixer.audition(i);
            mixer.render(stereo.data(), frames);
            const float amplitude = peak();
            require(amplitude > .00001f && amplitude <= 1, "scare " + std::to_string(i));
        }
        mixer.audition(-1);
        mixer.render(stereo.data(), frames);
        require(peak() < 1.e-6f, "scare continued after cancellation");
        for (int i = 0; i < speciesCount; ++i) {
            for (int cue = 0; cue < 4; ++cue) {
                mixer.fauna.render(stereo.data(), 1, true);
                mixer.fauna.play(i, cue, .03f, -.5f);
                mixer.fauna.render(stereo.data(), frames, false);
                require(peak() > 0, "silent wildlife " + std::to_string(i) + "/" + std::to_string(cue));
            }
        }
        mixer.fauna.render(stereo.data(), 1, true);
        spatialAudio();
        studioAudio();
        mixer.score.set(100, 0);
        for (int i = 0; i < 5; ++i) mixer.render(stereo.data(), frames);
        require(peak() > .0001f, "silent title score");
        mixer.score.set(Settings::baseMusic, 0);
        mixer.levels(100, 100);
    }

    void studioAudio() {
        // Exercise the existing soundtrack selector with numerical checks.
        // These buffers stay in memory and never reach a playback device.
        stage="audio scene transitions";
        auto studio=std::make_unique<Audio>();
        studio->update(0,true,0,0,true);
        studio->levels(0,0);
        std::array<float,2048> buffer{};
        auto block=[&](){
            studio->render(buffer.data(),1024);
            float maximum=0;
            for(float value:buffer){
                if(!std::isfinite(value)||std::abs(value)>1.f)require(false,"invalid studio sample");
                maximum=std::max(maximum,std::abs(value));
            }
            return maximum;
        };
        for(int scene=0;scene<Score::cueCount;++scene){
            studio->score.set(100,scene);
            // Include the fade from the preceding selection, then check the
            // next second for signal beyond that transition.
            for(int i=0;i<16;++i)block();
            float peak=0;
            for(int i=0;i<47;++i)peak=std::max(peak,block());
            require(peak>.00001f,"silent scene "+std::to_string(scene));
        }
        studio->score.set(0,0);
        for(int i=0;i<16;++i)block();
        require(block()==0,"score level zero");
        stage="hero sound studio";
        studio->levels(100,0);
        for(int hero=0;hero<heroCount;++hero){
            for(int action=0;action<=HeroAudio::Trait;++action){
                studio->previewHero(hero,action);
                float peak=0;
                // Primary audition fires after its 700 ms windup.
                const int blocks=action==HeroAudio::Primary?39:20;
                for(int i=0;i<blocks;++i){
                    const float sample=block();
                    if(action!=HeroAudio::Primary||i>=33)peak=std::max(sample,peak);
                }
                require(peak>.00001f,"silent hero "+std::to_string(hero)+"/"+std::to_string(action));
                studio->previewHero(-1,0);
                require(block()==0,"preview cancellation");
            }
        }
    }

    void spatialAudio() {
        stage = "UE wildlife direct voices and stereo returns";
        struct Probe final : Runner::SpatialOutput {
            Runner::SpatialCue last;
            bool accept=true;
            int calls=0;
            void update(const Runner::AcousticFrame&) override {}
            bool emit(const Runner::SpatialCue& c) override {last=c;++calls;return accept;}
        } probe;
        // Use the same preloaded PCM, game-thread dispatch and audio-thread
        // cursor that feed a live UE voice. No device is required in checks.
        auto& animals=g.audio.fauna;
        struct Reset {FaunaAudio& m; ~Reset(){m.spatial=nullptr;}} reset{animals};
        animals.spatial=&probe;
        constexpr int n=4096;
        std::vector<float> mono(n),dry(2*n),send(2*n);
        auto peak=[&](const std::vector<float>& samples){
            float value=0;
            for(float v:samples){
                require(std::isfinite(v)&&std::abs(v)<=1,"out-of-range spatial sample");
                value=std::max(value,std::abs(v));
            }
            return value;
        };
        Runner::AcousticFrame frame;
        frame.playing=true;frame.sfx=100;
        for(int i=0;i<speciesCount;++i)for(int e=0;e<4;++e){
            animals.render(dry.data(),1,true);
            animals.play(i,e,.03f,-.5f);
            require(probe.calls==4*i+e+1 && probe.last.species==i && probe.last.event==e,"wrong spatial cue");
            animals.render(dry.data(),n,false,send.data());
            require(peak(dry)==0 && peak(send)>0,"duplicated direct voice or silent room send");
            frame.source[i].metres=.03f;
            Runner::SpatialVoice voice(probe.last);
            voice.set(frame);
            Runner::SpatialCursor cursor;
            cursor.render(voice,mono.data(),n);
            require(peak(mono)>0,"silent mono emitter");
            // Invert the direct soft limiter and compare with the original
            // panned stereo room send. Both paths must share pitch and time.
            for(int j=0;j<n;++j){
                const float raw=mono[j]/(1.f-std::abs(mono[j]));
                const float energy=std::hypot(send[2*j],send[2*j+1]);
                if(std::abs(std::abs(raw)-energy)>.00002f)require(false,"direct and wet pitch divergence");
            }
        }
        animals.play(0,0,1.5f,0);
        require(probe.calls==160,"inaudible cue allocated a source");
        animals.render(dry.data(),1,true);
        animals.preview(0,1);
        animals.render(dry.data(),n,false,send.data());
        require(probe.calls==160 && peak(dry)>0 && peak(send)==0,"guide routed to the room");
        animals.render(dry.data(),1,true);
        probe.accept=false;
        animals.play(0,1,.03f,1);
        animals.render(dry.data(),n,false,send.data());
        require(probe.calls==161 && peak(dry)>0 && peak(send)==0,"no stereo fallback");
        animals.render(dry.data(),1,true);
        Runner::SpatialVoice voice(probe.last);
        auto start=[&](float distance,int volume,bool mute,bool playing){
            frame.source[0].metres=distance;
            frame.sfx=volume;frame.muted=mute;frame.playing=playing;
            voice.set(frame);
            Runner::SpatialCursor cursor;
            cursor.render(voice,mono.data(),n);
            return peak(mono);
        };
        const float nearPeak=start(.03f,100,false,true),farPeak=start(.6f,100,false,true);
        require(nearPeak>farPeak&&farPeak>0&&start(1.5f,100,false,true)==0,"distance attenuation");
        require(start(.03f,100,true,true)==0 && start(.03f,100,false,false)==0 &&
                start(.03f,0,false,true)==0,"mute, pause or zero effects level");
        require(start(.03f,50,false,true)<nearPeak,"effects gain");
        Runner::SpatialCursor end;
        for(int i=0;i<28&&!end.finished;++i)end.render(voice,mono.data(),n);
        end.render(voice,mono.data(),n);
        require(end.finished&&peak(mono)==0,"one-shot termination");

        stage = "positioned damage cues";
        probe.accept=true;
        for(auto id:{Audio::Break,Audio::Blast,Audio::Stomp}){
            const int cooldown=48*(id==Audio::Break?107:id==Audio::Blast?83:137);
            std::vector<float> timing(2*cooldown);
            std::array<const void*,4> takes{};
            for(int i=0;i<4;++i){
                const int prior=probe.calls;
                g.audio.impact(id,1.f,-2.f,.5f);
                require(probe.calls==prior+1&&probe.last.species<0&&probe.last.event==id,
                        "damage event missing or unpositioned");
                const auto pos=probe.last.location(frame);
                require(pos.x==1.f&&pos.y==-2.f&&pos.z==.5f&&std::abs(pos.metres-std::sqrt(5.25f))<1.e-5f,
                        "fixed impact drift");
                const auto* clip=probe.last.pcm.get();
                require(std::find(takes.begin(),takes.end(),clip)==takes.end(),"repeated impact take");
                takes[i]=clip;
                Runner::SpatialVoice impact(probe.last);
                impact.set(frame);
                Runner::SpatialCursor cursor;
                cursor.render(impact,mono.data(),n);
                require(peak(mono)>0,"silent impact");
                impact.releasing.store(true);
                cursor.render(impact,mono.data(),n);
                require(cursor.finished,"impact did not release");
                g.audio.render(timing.data(),cooldown-1);
                g.audio.impact(id,0,0,0);
                require(probe.calls==prior+1,"early impact retrigger");
                g.audio.render(timing.data(),1);
            }
        }
    }

    void menus() {
        stage = "front end";
        screen(Title);
        require(!g.persist && g.front && g.hero == 0, "requires an isolated default session");
        tap(Key::Left);
        require(g.candidate == heroCount - 1 && g.hero == g.candidate, "carousel wrap");
        tap(Key::Right);
        require(g.hero == 0 && g.candidate == 0, "carousel return");

        tap(Key::G);
        screen(Guide);
        for (int i = 0; i < speciesCount; ++i) {
            require(g.guide.specimen == i && g.audio.guidePreview.load(), "wildlife preview");
            for (int j = 0; j < 6; ++j) {
                tap(Key::One + j);
                require(g.guide.clip == j, "wildlife clip");
            }
            tap(Key::Down);
        }
        tap(Key::Tab);
        screen(ScareGuide);
        for (int i = 0; i < Audio::ScareCount; ++i) {
            tap(Key::Enter);
            require(g.scareGuide.entry == i && g.scareGuide.age == 0, "preview " + std::to_string(i));
            tap(Key::Escape);
            require(g.scareGuide.age < 0 && g.page == ScareGuide, "preview stop");
            tap(Key::Down);
        }
        tap(Key::Tab);
        screen(Guide);
        tap(Key::Escape);
        screen(Title);

        tap(Key::C);
        screen(Cast);
        tap(Key::Tab);
        screen(Bindings);
        tap(Key::Right);
        require(g.prefs.sensitivity == Settings::baseSensitivity + 1, "sensitivity step");
        tap(Key::Enter);
        tap(Key::Down);
        tap(Key::Enter);
        tap(Key::Left);
        require(g.bindings.binding == Forward, "reserved arrow accepted");
        tap(Key::S);
        require(g.prefs.keys[Forward] == Key::S && g.prefs.keys[Back] == Key::W, "binding swap");
        tap(Key::F1);
        require(g.prefs.keys[Forward] == Key::W && g.prefs.keys[Back] == Key::S, "binding reset");
        tap(Key::Tab);
        screen(Graphics);
        const int quality = g.r.quality;
        for (int i = 0; i < 3; ++i) tap(Key::Down);
        tap(Key::Right);
        require(g.r.quality == (quality + 1) % 3, "detail preset");
        tap(Key::Left);
        tap(Key::Escape);
        screen(Title);
        // Use viewport pixels for the Exploration row, testing pointer scaling.
        button(Mouse::Left, true, -300, menuTop + 15);
        button(Mouse::Left, false, -300, menuTop + 15);
        screen(Play);
        require(!g.run.survival && !g.front && !g.fauna.enabled, "Exploration start");
    }

    void apparitions() {
        stage = "apparition selection and studio framing";
        g.change(ScareGuide);
        for(int i=0;i<Audio::ScareCount;++i){
            g.scareGuide.entry=i;g.scareGuide.age=.41f;
            Runner::CharacterFrame pose;Runner::CaptureCharacterFrame(pose,g);
            require(pose.ScareVisible && pose.Studio.Index==Runner::FirstScare+i && pose.Focal>0,scareNames[i]);
        }
        g.scareGuide.age=-1;
        g.change(Play);
    }

    void garmentSurvey() {
        stage = "chair, sofa and poster collision and navigation";
        const auto& room = g.m.geometry;
        auto& nav = g.fauna.navigation;
        int frames = 0;
        for (int id = 0; id < int(room.pieces.size()); ++id) {
            if (room.pieces[id].wallArt()) {
                ++frames;
                require(!room.pieces[id].present() && g.d.durability(id) == -1, "retired wall art still active");
            }
        }
        require(frames == 99, "unexpected wall art inventory");
        auto wall = [&](V from, V dir, int group) {
            const auto hit = g.m.ray(from, dir, .20f);
            require(hit.piece >= 0 && room.pieces[hit.piece].group == group, "poster ray missed wall");
        };
        for (float y : {-1.01f, -.68f, -.35f}) wall({-1.23f, y, 1.6f}, {-1, 0, 0}, 4);
        wall({1.23f, 1.80f, 1.47f}, {0, 1, 0}, 5);
        for (float x : {1.69f, 1.98f, 2.25f}) wall({x, 2.29f, 1.45f}, {0, 1, 0}, 8);
        wall({1.125f, -1.28f, 1.65f}, {0, -1, 0}, 3);
        wall({1.51f, -1.365f, 1.85f}, {0, -1, 0}, 3);
        // Start close to the walls, inside the line of the light strands.
        wall({-.24f, -1.36f, 1.385f}, {0, -1, 0}, 3);
        for (float x : {1.985f, 2.68f, 3.23f}) wall({x, -1.36f, 1.48f}, {0, -1, 0}, 3);
        for (float x : {-.465f, .18f, .742f}) wall({x, 1.84f, 1.57f}, {0, 1, 0}, 5);
        wall({3.48f, 1.26f, 1.622f}, {1, 0, 0}, 20);
        for (float y : {-.34f, -.559f, -.778f, -.997f})
            for (float z : {1.26f, 1.605f}) wall({3.48f, y, z}, {1, 0, 0}, 19);
        for (int id = 2352; id <= 2394; ++id)
            require(g.d.durability(id) == -1 && !room.pieces[id].gone, "retired garment in damage ledger");

        for (int id = 1085; id <= 1127; ++id)
            require(!room.pieces[id].present() && g.d.durability(id) == -1 && !room.pieces[id].gone,
                    "retired sectional clothing in damage ledger");
        require(nav.passable(room, {.44f,-.70f,.59f}), "retired jacket in navigation grid");
        require(!nav.passable(room, {.44f,-.70f,.42f}), "seat below jacket missing");
        for (int id = 1148; id <= 1151; ++id)
            require(g.d.durability(id) == -1 && !room.pieces[id].gone, "retired scarf in damage ledger");
        const V scarf{-.22f, -1.29f, 1.04f};
        require(nav.passable(room, scarf) && nav.passable(room, {scarf.x, scarf.y, .92f}),
                "phantom scarf in navigation grid");
        require(!nav.passable(room, {scarf.x, scarf.y, .80f}), "missing sofa in shared navigation cell");
        require(g.m.ray(scarf, {0, 0, -1}, .21f).piece < 0, "stale scarf collider");

        // Each start cell was occupied by a different garment. The lower
        // cells include the retained seat surface, even when shared.
        auto checkSeat = [&](V from, int pad) {
            require(nav.passable(room, from), "phantom clothing in navigation grid");
            require(!nav.passable(room, {from.x, from.y, .44f}), "missing seat in navigation grid");
            auto hit = g.m.ray(from, {0, 0, -1}, .3f);
            require(hit.piece == pad && std::abs(hit.point.z - .4555f) < .0001f,
                    "expected unobstructed ray to seat");
        };
        checkSeat({1.74f, -.77f, .68f}, 2317);
        checkSeat({2.34f, .31f, .60f}, 2293);
        checkSeat({2.34f, .23f, .60f}, 2290);
    }

    void travel() {
        const auto& room = g.m.geometry;
        auto& nav = g.fauna.navigation;
        stage = "apartment";
        require(room.pos.size() > 3265813 && room.survey.size()==4838 && room.pieces.size()==4838 &&
            room.sculpted >= 726 && room.pieces[3701].count > room.survey[3701].count &&
            room.pieces[2628].count > room.survey[2628].count &&
            room.pieces[2741].count > room.survey[2741].count &&
            room.pieces[4246].first!=room.survey[4246].first &&
            room.pieces[4757].first!=room.survey[4757].first &&
            room.pieces[4768].first!=room.survey[4768].first &&
            std::abs(room.pieces[4768].lo.z-1.23002f)<.0005f &&
            room.pieces[3701].lo.z > 1.68f && room.pieces[3701].hi.z < 1.82f,
            "missing or stale apartment contact overlay");
        require(nav.ready(), "navigation data unavailable");
        std::array<V, 9> feet{};
        for (int i = 0; i < 9; ++i) {
            stage = places[i];
            tap(Key::M);
            screen(Map);
            tap(Key::One + i);
            screen(Play);
            ticks(15);
            auto p = g.m.pose.center;
            require(g.m.location == i && g.m.pose.grounded &&
                    std::hypot(p.x - mapSpots[i].x, p.y - mapSpots[i].y) < .002f, "failed map landing");
            auto floor = g.m.ray(p, {0, 0, -1}, .01f);
            require(floor.piece >= 0 && std::abs(floor.distance - g.m.radius) < .0005f, "missing support");
            feet[i] = floor.point;
        }
        // Exercise a complete circuit of the apartment with the live flight
        // planner, then a floor route across the threshold into the kitchen.
        auto route = [&](int a, int b, bool flying) {
            stage = std::string(places[a]) + " to " + places[b];
            PathPlan path;
            require(nav.plan(room, feet[a], feet[b], flying, .04f, path) && path.valid &&
                    !path.points.empty() && path.generation == room.revision, "path not found");
            require(len(path.points.back() - feet[b]) < .061f, "route ended early");
        };
        for (int i = 0; i < 9; ++i) route(i, (i + 1) % 9, true);
        route(0, 7, false);
        tap(Key::Keypad1 + 1);
        require(g.m.location == 1, "keypad travel");
    }

    void motion() {
        stage = "movement";
        const V start = g.m.pose.center;
        button(Key::W, true);
        for (int i = 0; i < 8; ++i) g.advance(1.f / 60);
        button(Key::W, false);
        require(len(g.m.pose.center - start) > .004f, "held forward input");
        const V view = g.m.camera.forward;
        Event motionEvent{};
        motionEvent.type = EventType::Motion;
        motionEvent.motion.dx = 75;
        motionEvent.motion.dy = 18;
        inject(motionEvent);
        require(len(view - g.m.camera.forward) > .02f, "relative mouse look");
        Event wheel{};
        wheel.type = EventType::Wheel;
        wheel.wheel.y = 1;
        const float distance = g.m.arm;
        inject(wheel);
        require(g.m.arm < distance, "camera zoom");
        wheel.wheel.y = -1;
        inject(wheel);

        tap(Key::R);
        tap(Key::Space);
        ticks(10);
        require(!g.m.pose.grounded && g.m.pose.center.z > start.z + .005f, "jump");
        button(Key::Space, true);
        ticks(40);
        require(g.m.flying && g.m.pose.center.z > start.z + .04f, "double tap into flight");
        button(Key::LeftCtrl, true);
        ticks(3);
        const float height = g.m.pose.center.z;
        ticks(48, 1);
        require(g.m.hovering && std::abs(g.m.pose.center.z - height) < .0001f, "level hover");
        button(Key::LeftCtrl, false);
        button(Key::Space, false);
        ticks(2);
        require(!g.m.flying && g.m.pose.center.z < height, "release to descend");

        stage = "wall and ceiling";
        // South wall by the plant cart, clear of the mounted furniture.
        g.travel(0);
        g.m.look(3.14159265f + 2.44f, 0);
        g.m.teleport({1.425f, -1.29f, g.m.radius + .00005f});
        ticks(30);
        tap(Key::E);
        ticks(160, 1, true);
        require(g.m.grip && g.m.pose.up.y > .98f, "wall grip");
        ticks(800, 1, true);
        require(g.m.pose.up.z < -.98f && g.m.pose.center.z > 2, "ceiling transition");
        auto slab = g.m.ray(g.m.pose.center, {0, 0, 1}, .02f);
        require(slab.piece >= 0 && g.d.durability(slab.piece) > 0, "ceiling contact");
        const V roof = {slab.point.x, slab.point.y, 2.22f};
        require(!g.fauna.navigation.overhead(g.m.geometry, roof), "route through intact roof");
        auto revision = g.m.geometry.revision;
        g.d.fire(slab, .09f, false);
        require(g.m.geometry.revision > revision && g.d.removed > 0 &&
                g.m.geometry.pieces[slab.piece].gone && !g.d.parts.empty(), "fracture");
        require(g.m.ray(g.m.pose.center, {0, 0, 1}, .02f).piece < 0, "stale ceiling collider");
        require(g.fauna.navigation.overhead(g.m.geometry, roof), "grid missed new breach");
        ticks(100);
        require(g.m.pose.center.z < 1.9f, "did not detach from broken ceiling");
        tap(Key::T);
        require(!g.m.geometry.pieces[slab.piece].gone && g.d.removed == 0 && g.d.parts.empty(),
                "repair did not rebuild the room");
        require(!g.fauna.navigation.overhead(g.m.geometry, roof), "grid retained repaired breach");
        for (int id=3700; id<=3706; id+=2) {
            const auto& rail = g.m.geometry.pieces[id];
            const auto& glass = g.m.geometry.pieces[id+1];
            // This bowl cell belongs only to the hanging glass. Its rim
            // shares voxels with the row below so a rim test is ambiguous.
            V bowl = (glass.hi+glass.lo)*.5f;
            bowl.x+=.038f;
            bowl.z=glass.lo.z+.039f;
            require(!g.fauna.navigation.passable(g.m.geometry,bowl), "missing glass cell");
            g.d.fire(Hit{id+1,bowl,{1,0,0},0},.002f,false);
            require(glass.gone && !rail.gone, "glass broke its own mounted support");
            require(g.fauna.navigation.passable(g.m.geometry,bowl), "grid retained glass cell");
            g.d.repair();
            const V strike{rail.hi.x-.001f,rail.hi.y-.001f,rail.hi.z};
            g.d.fire(Hit{id,strike,{0,0,1},0},.002f,false);
            require(rail.gone && g.m.geometry.pieces[id+1].gone, "hanging glass retained after rack failure");
            g.d.repair();
            require(!rail.gone && !g.m.geometry.pieces[id+1].gone, "rack repair did not restore glass");
            require(!g.fauna.navigation.passable(g.m.geometry,bowl), "repair missed glass cell");
        }
        for (int id : {1655,1661,1772,1773,1776,1777,4358,4495,4734,4740,4757}) {
            const auto& base = g.m.geometry.pieces[id];
            V strike=(base.lo+base.hi)*.5f;
            strike.x=base.lo.x+.0005f;
            strike.z=base.lo.z+.008f;
            g.d.fire(Hit{id,strike,{-1,0,0},0},.001f,false);
            auto gone=[&](int first,int last){
                for(int i=first;i<=last;++i)if(!g.m.geometry.pieces[i].gone)return false;
                return true;
            };
            if(id==1655)require(gone(1693,1698) && gone(4246,4248), "unsupported books and cases");
            if(id==1661)require(gone(1699,1700), "unsupported right books");
            if(id==1772)require(gone(1361,1362), "unsupported items in left cabinet");
            if(id==1773)require(gone(1780,1781), "caps retained after losing left panel");
            if(id==1776)require(gone(1363,1363), "unsupported item in right cabinet");
            if(id==1777)require(gone(1782,1783), "caps retained after losing right panel");
            if(id==4358)require(gone(4358,4367), "unsupported pens");
            if(id==4495)require(gone(4768,4768), "unsupported shelf packet");
            if(id==4734)require(gone(4734,4739) && !g.m.geometry.pieces[4740].gone, "nested plates");
            if(id==4740)require(gone(4740,4747) && gone(3867,3869), "unsupported nested silverware");
            if(id==4757)require(gone(4757,4759) && gone(4765,4767), "unsupported packet and plate stack");
            g.d.repair();
            require(!base.gone && !g.d.removed, "container repair");
        }
        g.travel(1);
    }

    void rosterAndCombat() {
        stage = "body settings";
        tap(Key::C);
        tap(Key::RightBracket);
        tap(Key::Minus);
        tap(Key::Enter);
        screen(Play);
        require(g.bodySize == 110 && g.hitbox == 95 && !g.standardBody(), "apply scale and hitbox");
        require(!g.equip(0, 49, 100) && !g.equip(0, 100, 126) && g.bodySize == 110, "out of range size");
        require(g.equip(0, 100, 100), "restore size");
        std::array<bool, heroCount> visited{};
        for (int cls = 0; cls < classCount; ++cls) {
            for (int row = 0; row < classSize(cls); ++row) {
                const int id = classMember(cls, row);
                stage = roster[id].name;
                require(!visited[id] && roster[id].classId == cls, "duplicate or misplaced hero");
                visited[id] = true;
                g.repair();
                tap(Key::C);
                tap(Key::One + cls);
                for (int i = 0; i < classSize(cls) && g.candidate != id; ++i) tap(Key::Down);
                require(g.candidate == id && g.musicScene(0) == Score::firstTheme + id &&
                        std::strcmp(Score::themeHero(id), roster[id].name) == 0, "roster preview and score");
                g.posePreview(1.f / 60);
                require(!g.preview.parts.empty(), "empty portrait rig");
                tap(Key::Enter);
                require(g.page == Play && g.hero == id && g.beast.model == id, "equip hero");
                tap(Mouse::Middle);
                require(g.activeTrait(cls) && g.traitLeft == heroClasses[cls].duration * tickRate &&
                        !g.traitCooldown, "trait activation");
                require(g.d.empowered == (cls == KaijuClass) && g.fauna.cloaked == (cls == AlienClass) &&
                        g.m.zoomies == (cls == PetClass) && g.m.phasing == (cls == GhostClass) &&
                        g.fauna.guarded == (cls == MarineClass || cls == GhostClass), "class effects");
                button(Mouse::Left, true);
                ticks(3);
                require(g.charging && g.m.pose.charge > 0 && g.windTicks == (cls == RobotClass ? 6 : 3),
                        "primary wind-up");
                button(Key::Q, true);
                button(Mouse::Left, false);
                require(g.charging, "alternate primary released early");
                button(Key::Q, false);
                require(!g.charging && !g.heavy && g.m.pose.attack > 0 && !g.fauna.cloaked, "primary release");
                tap(Mouse::Right);
                require(g.heavy && !g.run.skills.secondary, "secondary");
                const int contacts = g.d.impactCount;
                tap(Key::X);
                require(g.ultimatePose == tickRate && !g.run.skills.ultimate &&
                        g.d.impactCount > contacts && !g.d.parts.empty(), "ultimate hit");
                ticks(4);
                g.animate(1.f / 60);
                require(!g.beast.parts.empty(), "empty action rig");
                for (const auto& part : g.beast.parts)
                    require(std::isfinite(len(part.center) + len(part.ax) + len(part.ay) +
                            len(part.az) + len(part.color) + part.coat), "invalid rig transform");
            }
        }
        require(std::all_of(visited.begin(), visited.end(), [](bool b) {return b;}), "incomplete roster");
        g.repair();
        require(g.equip(0, 100, 100), "default hero");
    }

    void overlays() {
        stage = "overlays";
        tap(Key::Three);
        require(g.mode == 2, "night vision");
        tap(Key::Two);
        require(g.mode == 1, "theater light");
        tap(Key::One);
        require(g.mode == 0, "bright light");
        tap(Key::F2);
        screen(Console);
        Event text{};
        text.type = EventType::Text;
        constexpr char command[] = "director on";
        std::memcpy(text.text, command, sizeof(command));
        inject(text);
        tap(Key::Enter);
        tap(Key::Up);
        require(g.directorHud && g.console.line == command, "console command / history");
        tap(Key::Escape);
        screen(Play);
        g.run.scares.until = 1;
        ticks(1);
        require(g.run.scares.id >= 0 && g.run.scares.id < Audio::ScareCount, "scare schedule");
        button(Mouse::Left, true);
        button(Key::W, true);
        Event focus{};
        focus.type = EventType::WindowChange;
        focus.win.id = WindowChange::FocusLost;
        inject(focus);
        screen(Pause);
        auto before = g.run.ticks;
        g.advance(1.f / 30);
        require(g.run.ticks == before && g.run.scares.remaining == ScareTrack::duration &&
                !g.charging && !g.heldButtons && !g.heldKeys[Key::W], "lost focus did not freeze/reset controls");
        tap(Key::Escape);
        screen(Play);
        ticks(ScareTrack::duration);
        require(g.run.scares.id == -1 && g.fauna.health == 100, "scare interrupted gameplay");
        g.fauna.health = 0;
        ticks(1);
        require(!g.over && g.fauna.health == 100 && g.page == Play, "Exploration respawn");
        tap(Key::Escape);
        tap(Key::Backspace);
        screen(Title);
    }

    // Optional continuous Survival soak. Use the standard clock and hero
    // controls without editing the clock, health, enemies or recharge timers.
    bool dayAttempt(int hero,int pattern) {
        require(g.equip(hero,100,100),"day hero");
        g.beginRun(true,0,RunSeed);
        require(g.run.ranked && g.run.dayTicks()==72000 && g.fauna.enabled,"standard day");
        int phases=0, scares=0;
        float nearest=2;
        for(int i=0;i<72000;i++){
            if(i%12==0){
                // Aim through the same relative mouse path as a player.
                float best=1.5f;
                V target{};
                for(int j=0;j<speciesCount;++j)if(g.fauna.actors[j].hp){
                    const auto to=g.fauna.center(j)-g.m.pose.center;
                    const float distance=len(to);
                    if(distance<best&&distance>.0001f&&!g.fauna.blocked(g.m.pose.center,g.fauna.center(j))){
                        best=distance;
                        target=to;
                    }
                }
                nearest=best;
                if(best<1.5f){
                    const auto f=g.m.camera.forward;
                    const float yaw=steady::atan2(f.y*target.x-f.x*target.y,f.x*target.x+f.y*target.y);
                    const float pitch=steady::atan2(target.z,steady::hypot(target.x,target.y));
                    const float scale=.00242f*g.prefs.sensitivity*.01f;
                    Event aim{};
                    aim.type=EventType::Motion;
                    aim.motion.buttons=Mouse::bit(Mouse::Middle);
                    aim.motion.dx=int(std::lround(yaw/scale));
                    aim.motion.dy=int(std::lround((steady::atan2(f.z,steady::hypot(f.x,f.y))-pitch)/scale));
                    inject(aim);
                }
            }
            if(i%30==0){
                if(!g.traitCooldown && (roster[hero].classId==FantasyClass?g.fauna.health<=80:nearest<.21f))tap(Mouse::Middle);
                if(nearest<.3f&&!g.run.skills.ultimate)tap(Key::X);
                if(nearest<.23f&&!g.run.skills.secondary)tap(Mouse::Right);
                if(i%120==0 && nearest<.65f)button(Key::Q,true);
                if(i%120==90)button(Key::Q,false);
                if(pattern && i%1200==0){tap(Key::Space);button(Key::Space,true);}
                if(pattern && i%1200==180)button(Key::Space,false);
                if(pattern && i%1200==600)tap(Key::Space);
            }
            const float walk=pattern?(nearest<.3f?-.72f:.8f):0.f;
            const float side=pattern?(i%420<210?.64f:-.64f):0.f;
            g.tick(StepSeconds,walk,side,pattern==2);
            timestamp+=8;
            phases|=1<<g.run.phase();
            scares+=g.run.scares.remaining==ScareTrack::duration;
            if(g.page==GameOver && g.over && g.fauna.health<=0 && g.run.ranked){
                stage+=" / "+std::string(roster[hero].name)+" defeated at "+std::to_string(i+1);
                g.returnToTitle();
                return false;
            }
            if(g.page!=Play||g.run.ticks!=i+1||!g.run.ranked)
                require(false,"stopped at tick "+std::to_string(i+1)+", hp "+std::to_string(g.fauna.health)+", kills "+std::to_string(g.fauna.kills));
        }
        require(phases==7 && scares>=8 && g.fauna.day==2 && g.mode==0 && g.run.days()==1 &&
                g.fauna.health>0 && g.fauna.enabled && !g.persist,"incomplete day");
        stage+=" / "+std::string(roster[hero].name)+" reached dawn with "+std::to_string(g.fauna.health)+
            " hp, "+std::to_string(g.fauna.kills)+" kills, "+std::to_string(scares)+" scares";
        g.returnToTitle();
        return true;
    }

    void continuousDay() {
        stage="continuous ranked day";
        // Each attempt starts a new match. A loss is an allowed game outcome.
        // Require one uninterrupted day, with all assertions active throughout.
        for(int hero:{4,12,16,6,0,14})
            if(dayAttempt(hero,hero==4||hero==16?1:hero==6?0:2))return;
        require(false,"no survivor");
    }

    // Exercise the altered support graph with the larger packs from every
    // landing. The fixture sets the start before launch, never in a match.
    void packStarts() {
        const int home=g.initialLocation;
        int matches=0,steps=0,losses=0;
        for(int tier:{1,2})for(int pad=0;pad<9;pad++){
            g.initialLocation=pad;
            g.beginRun(true,tier,RunSeed+unsigned(tier*9+pad));
            const std::string label=std::string(difficultyNames[tier])+" / "+places[pad];
            require(g.m.location==pad && g.run.ranked && g.run.ticks==0,label+" start");
            int count=0;
            for(const auto& a:g.fauna.actors)if(a.spawned&&a.hp>0)++count;
            require(count==10+15*tier,label+" pack");
            for(int t=0;t<45*tickRate && !g.over;t++){
                if(t%360==0)tap(Key::Space);
                if(t%180==0)tap(Mouse::Right);
                ticks(1,t%600<300?.65f:-.65f);
                ++steps;
                require(std::isfinite(len(g.m.pose.center)) && g.run.ranked,label+" player");
                if(t%60==0)for(const auto& a:g.fauna.actors)if(a.spawned)
                    require(std::isfinite(len(a.feet)+a.yaw+a.phase) && a.clip>=0 && a.clip<6,label+" animation");
            }
            require((g.over && g.fauna.health==0 && g.page==GameOver) ||
                    (!g.over && g.page==Play && g.run.ticks==45*tickRate),label+" end");
            ++matches;
            losses+=g.over;
            g.returnToTitle();
        }
        g.initialLocation=home;
        stage+=" / "+std::to_string(matches)+" Medium and Hard starts, "+std::to_string(steps)+
            " steps, "+std::to_string(losses)+" defeats";
    }

    void survival() {
        stage = "Survival setup";
        tap(Key::Down);
        tap(Key::Enter);
        screen(SurvivalSetup);
        tap(Key::Tab);
        tap(Key::Left);
        require(g.prefs.cycle.seconds[0] == 270, "day length");
        tap(Key::One);
        screen(Play);
        require(g.run.survival && !g.run.ranked && g.run.clock.total() == 570, "custom clock eligibility");
        const auto origin = g.m.pose.center;
        const auto serial = g.d.serial;
        tap(Key::M);
        tap(Key::Nine);
        tap(Key::T);
        g.command("goto 8");
        require(len(g.m.pose.center - origin) == 0 && g.d.serial == serial, "restricted travel or repair");
        tap(Key::Escape);
        tap(Key::Backspace);
        tap(Key::Down);
        tap(Key::Enter);
        screen(SurvivalSetup);
        tap(Key::F1);
        require(g.prefs.cycle.standard(), "restore standard clock");

        for (int tier = 0; tier < 3; ++tier) {
            stage = difficultyNames[tier];
            g.beginRun(true, tier, RunSeed);
            int population = 0;
            for (const auto& a : g.fauna.actors) if (a.spawned && a.hp == 120 + 40 * tier) ++population;
            require(g.run.ranked && g.run.difficulty == tier && g.fauna.enabled &&
                    population == 10 + 15 * tier && g.fauna.pace.live, "ranked spawn distribution");
        }

        stage = "Survival combat";
        // Isolate recovery timers from the automatic refresh on a kill.
        g.fauna.enabled = false;
        button(Mouse::Left, true);
        ticks(2 * tickRate);
        require(g.m.pose.charge == 1, "full charge");
        button(Mouse::Left, false);
        require(g.run.skills.primary == primaryTicks, "primary cooldown");
        tap(Mouse::Right);
        tap(Key::X);
        require(g.run.skills.secondary == secondaryTicks && g.run.skills.ultimate == ultimateTicks,
                "secondary and ultimate cooldowns");
        tap(Mouse::Middle);
        require(g.traitCooldown == tickRate * heroClasses[KaijuClass].cooldown, "trait cooldown");
        ticks(secondaryTicks - secondaryBuffer);
        tap(Mouse::Right);
        require(g.secondaryQueued, "secondary buffer");
        ticks(secondaryBuffer + 1);
        require(!g.secondaryQueued && g.run.skills.secondary == secondaryTicks - 1, "queued secondary");
        // Move one low-health target into the impact envelope. Keep the live
        // attack and recovery code, including the previously active cooldowns.
        g.fauna.enabled = true;
        auto& victim = g.fauna.actors[0];
        victim.feet = g.m.pose.center;
        victim.hp = 1;
        const int kills = g.fauna.kills;
        g.run.skills.fuel = 1;
        g.run.skills.ultimate = 0;
        tap(Key::X);
        require(!victim.hp && g.fauna.kills > kills && g.run.skills.fuel == Abilities::capacity &&
                !g.run.skills.secondary && !g.run.skills.ultimate && !g.traitCooldown, "kill recharge");

        stage = "flight fuel";
        g.beginRun(true, 1, RunSeed);
        tap(Key::Space);
        button(Key::Space, true);
        ticks(16 + 480);
        require(g.run.skills.depleted && g.run.skills.fuel == 0 && !g.allowThrust, "four-second flight tank");
        button(Key::Space, false);
        ticks(600);
        require(!g.run.skills.depleted && g.run.skills.fuel == Abilities::capacity, "five-second recharge");

        // Jump the clock to each boundary; advance normally across it.
        stage = "Survival clock";
        g.beginRun(true, 1, RunSeed);
        g.run.ticks = g.run.afternoonAt() - 1;
        ticks(1);
        require(g.mode == 1 && g.run.remaining() == 180 && g.r.daylightBlend == 1, "afternoon transition");
        g.run.ticks = g.run.nightAt() - 1;
        ticks(1);
        require(g.mode == 2 && g.run.remaining() == 120, "night transition");
        g.fauna.health = 50;
        g.run.ticks = g.run.dayTicks() - 1;
        ticks(1);
        require(g.mode == 0 && g.fauna.day == 2 && g.run.days() == 1 &&
                g.fauna.health == 65 && g.r.daylightBlend == 0, "dawn recovery");

        stage = "Director";
        g.beginRun(true, 2, RunSeed);
        g.run.ticks = 40 * tickRate;
        g.fauna.director.pulse = 0;
        ticks(36, 1);
        require(g.fauna.pace.stats.remoteCalls > 0 && g.fauna.pace.stats.remoteOrders > 0 &&
                g.fauna.director.pulses > 0, "movement did not dispatch hunters");
        for (const auto& a : g.fauna.actors)
            require(std::isfinite(len(a.feet) + a.yaw + a.phase) && a.clip >= 0 && a.clip < 6,
                    "invalid wildlife animation");

        stage = "live hunt";
        g.beginRun(true, 2, 123456);
        g.run.ticks = 32 * tickRate; // Start immediately after the opening grace period.
        for (int i = 0; i < 30 * tickRate && g.page == Play; ++i) ticks(1);
        auto& stats = g.fauna.pace.stats;
        require(stats.attacks > 0 && stats.hits > 0 && stats.hunts > 0 &&
                g.over && g.fauna.health == 0 && g.fauna.slayer >= 0, "no lethal encounter on Hard");
        screen(GameOver);

        stage = "roof reachability";
        g.beginRun(true, 1, RunSeed);
        g.m.teleport({.5f, .3f, 2.2f});
        g.run.ticks = tickRate / 2 - 1;
        ticks(1);
        require(g.run.stranded && g.run.ranked && g.run.outside == 1, "missing roof warning");
        ticks(outsideTicks - 2);
        require(g.run.ranked && g.run.outside == outsideTicks - 1, "early disqualification");
        ticks(1);
        require(!g.run.ranked, "ten seconds out of reach should disqualify a run");

        stage = "ranking and defeat";
        g.beginRun(true, 0, RunSeed);
        g.rate = .5f;
        ticks(1);
        g.rate = 1;
        ticks(2 * tickRate);
        require(!g.run.ranked, "changing speed should permanently disqualify this run");
        g.fauna.health = 0;
        ticks(1);
        screen(GameOver);
        require(!g.newRecord && !g.prefs.records[0], "unranked best");
        tap(Key::Enter);
        screen(GameOver);
        g.results.age = ResultsScreen::guard;
        tap(Key::Enter);
        screen(Play);
        require(g.run.ranked && !g.over && g.run.ticks == 0, "restart");
        ticks(2 * tickRate);
        g.fauna.health = 0;
        ticks(1);
        screen(GameOver);
        require(g.newRecord && g.prefs.records[0] == 2 && g.musicScene(0) == 9, "ranked best");
        tap(Key::Escape);
        screen(Title);
        require(g.playing && !g.run.survival && !g.over && !g.persist && !g.unsaved, "title cleanup");
        require(std::all_of(screens.begin(), screens.end(), [](bool b) {return b;}), "missing screen coverage");
    }
};
} // namespace

void VerifyRunnerProfile();
std::string RunRunnerChecks(Game& g, Window& win, bool day, std::string* daySummary) {
    Checks tests{g, win, {}};
    try {
        VerifyRunnerProfile();
        tests.audio();
        tests.menus();
        tests.apparitions();
        tests.travel();
        tests.garmentSurvey();
        tests.motion();
        tests.garmentSurvey(); // The preceding test repairs the apartment.
        tests.rosterAndCombat();
        tests.overlays();
        tests.survival();
        if(day){tests.continuousDay();tests.packStarts();}
        if(day && daySummary)*daySummary=tests.stage;
    } catch (const std::exception& error) {
        return error.what();
    }
    return {};
}
