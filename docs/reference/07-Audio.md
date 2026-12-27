# Audio and adaptive music

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[audio.hpp](#audiohpp) · [audio.cpp](#audiocpp) · [creature_sounds.hpp](#creature_soundshpp) · [FaunaAudio.hpp](#faunaaudiohpp) · [event_audio.hpp](#event_audiohpp) · [hero_audio.hpp](#hero_audiohpp) · [score.hpp](#scorehpp) · [soundtrack.cpp](#soundtrackcpp)

## audio.hpp

[Read the file](../../src/audio.hpp)

**[`struct Audio`](../../src/audio.hpp#L17)**

Game-to-SDL bridge combining atomic controls with callback-owned mixing and synthesis.

**[`enum Audio::Cue`](../../src/audio.hpp#L21)**

Bit positions for discrete actions, menu feedback, transitions and encounter events.

## audio.cpp

[Read the file](../../src/audio.cpp)

| Definition | Role |
|---|---|
| [`inline float tone(float& phase, float hz)`](../../src/audio.cpp#L8) | Advance a 48 kHz sinusoid and wrap its phase. |
| [`void Audio::update(float speed, bool grounded, float charge, int mode, bool paused)`](../../src/audio.cpp#L15) | Pack movement, support, charge, lighting and pause state into an atomic snapshot. |
| [`void Audio::event(int id)`](../../src/audio.cpp#L25) | Set a trigger bit without disturbing simultaneous different events. |
| [`void Audio::levels(int sfx,int scares) noexcept`](../../src/audio.cpp#L30) | Publish effects and scare levels in one word. |
| [`void Audio::flight(int model,bool active,bool hover)`](../../src/audio.cpp#L35) | Publish the hero identity with flight and hover flags. |
| [`void Audio::dispatch(int id,int kind,float power)`](../../src/audio.cpp#L43) | Pack a hero action and power for the corresponding callback slot. |
| [`void Audio::attack(int model,bool secondary,float power)`](../../src/audio.cpp#L48) | Select the primary or secondary hero audio route. |
| [`void Audio::jump(int model,bool second)`](../../src/audio.cpp#L51) | Distinguish takeoff from the second airborne impulse. |
| [`void Audio::grip(int model,bool locked)`](../../src/audio.cpp#L54) | Select adhesion or release audio. |
| [`void Audio::ultimate(int model)`](../../src/audio.cpp#L57) | Trigger the equipped hero’s ultimate sound. |
| [`void Audio::trait(int model)`](../../src/audio.cpp#L58) | Trigger the equipped hero’s trait sound. |
| [`void Audio::previewHero(int model,int action) noexcept`](../../src/audio.cpp#L60) | Publish an audition request or cancellation independent of play. |
| [`void Audio::samplePreview(float& left,float& right)`](../../src/audio.cpp#L66) | Drive the studio synthesizer and align its windup with the browser pose. |
| [`float Audio::noiseSample()`](../../src/audio.cpp#L86) | Draw ambient noise from a mixer-local random state. |
| [`void Audio::batch(uint32_t mask,int mode,float charge)`](../../src/audio.cpp#L93) | Resolve simultaneous cues by priority to keep the most informative transitions. |
| [`void Audio::cue(int id,int mode,float power)`](../../src/audio.cpp#L111) | Choose an eligible variation and schedule its instrument layers. |

**[`struct Policy`](../../src/audio.cpp#L114)**

Per-cue routing and retrigger policy used by the event rack.

| Definition | Role |
|---|---|
| [`bool Audio::openScares(const std::string& directory)`](../../src/audio.cpp#L305) | Preload stereo stingers before enabling the callback. |
| [`void Audio::scare(int id) noexcept`](../../src/audio.cpp#L319) | Publish gameplay scare start or cancellation. |
| [`void Audio::audition(int id) noexcept`](../../src/audio.cpp#L324) | Publish a separate gallery playback command. |
| [`void Audio::render(float* stereo, int frames)`](../../src/audio.cpp#L328) | Consume snapshots, mix positional and synthesized voices, apply gain ramps and output interleaved stereo. |

## creature_sounds.hpp

[Read the file](../../src/creature_sounds.hpp)

**[`struct CreatureSounds`](../../src/creature_sounds.hpp#L4)**

What the simulation needs from a wildlife mixer. It runs the same with none attached.

## FaunaAudio.hpp

[Read the file](../../src/FaunaAudio.hpp)

**[`class FaunaAudio`](../../src/FaunaAudio.hpp#L19)**

Single-producer, single-consumer positional mixer with a 128-entry ring and 32 playback voices.

**[`enum FaunaAudio::Event`](../../src/FaunaAudio.hpp#L21)**

Species clip slots for motion, alert, attack and hurt.

| Definition | Role |
|---|---|
| [`bool FaunaAudio::open(const std::string& directory)`](../../src/FaunaAudio.hpp#L27) | Load all four mono cues per species, preserving silence for missing clips. |
| [`void FaunaAudio::track(int species,float metres,float pan) noexcept override`](../../src/FaunaAudio.hpp#L46) | Quantize distance and lateral projection to two 16-bit fields. |
| [`void FaunaAudio::play(int species,int event,float metres,float pan,float gain=1.f) noexcept override`](../../src/FaunaAudio.hpp#L54) | Reject inaudible triggers and enqueue accepted ones when capacity permits. |
| [`void FaunaAudio::render(float* stereo,int frames,bool paused) noexcept`](../../src/FaunaAudio.hpp#L68) | Consume triggers and mix interpolated samples with distance filtering and smooth stereo gains. |

**[`struct FaunaAudio::Trigger`](../../src/FaunaAudio.hpp#L112)**

One queued species, event and gain request.

**[`struct FaunaAudio::Voice`](../../src/FaunaAudio.hpp#L113)**

One active sample cursor, rate, filter and panning state.

| Definition | Role |
|---|---|
| [`static float FaunaAudio::attenuation(float d) noexcept`](../../src/FaunaAudio.hpp#L126) | Apply full gain through 55 mm and taper to silence at 1.5 m. |
| [`void FaunaAudio::start(const Trigger& tr) noexcept`](../../src/FaunaAudio.hpp#L135) | Choose a playback slot and initialize a varied playback rate. |
| [`static bool FaunaAudio::readWav(const std::string& path,std::vector<float>& out,unsigned channels=1)`](../../src/FaunaAudio.hpp#L157) | Validate and decode the bank’s PCM wave representation. |

## event_audio.hpp

[Read the file](../../src/event_audio.hpp)

**[`class EventAudio`](../../src/event_audio.hpp#L10)**

Fixed-capacity rack for interface, transition, world and threat signals.

**[`enum EventAudio::Sound`](../../src/event_audio.hpp#L12)**

Oscillator and filtered-noise recipes.

**[`enum EventAudio::Bus`](../../src/event_audio.hpp#L13)**

Routing categories controlling release policy.

**[`struct EventAudio::Take`](../../src/event_audio.hpp#L17)**

Per-event cooldown deadline, remaining variations and previous selection.

**[`struct EventAudio::Voice`](../../src/event_audio.hpp#L21)**

One scheduled synthesis layer with pitch, pan, envelope and filter state.

| Definition | Role |
|---|---|
| [`static uint32_t EventAudio::random(uint32_t& s)`](../../src/event_audio.hpp#L36) | Advance the variation or noise xorshift generator. |
| [`static float EventAudio::oscillate(float& phase,float hz)`](../../src/event_audio.hpp#L40) | Advance and wrap a periodic phase in radians. |
| [`static void EventAudio::release(Voice& v)`](../../src/event_audio.hpp#L45) | Cancel delayed layers or shorten live tails to at most 384 samples. |
| [`int EventAudio::begin(unsigned event,Bus route,unsigned cooldownMs)`](../../src/event_audio.hpp#L53) | Apply sample-clock debounce and select a fresh take before releasing conflicting cues. |
| [`void EventAudio::duck(unsigned ms)`](../../src/event_audio.hpp#L70) | Extend the interval of reduced music gain. |
| [`bool EventAudio::ducked()const`](../../src/event_audio.hpp#L71) | Check the current output clock against the ducking deadline. |
| [`void EventAudio::layer(Sound color,float start,float end,float volume,float seconds, float delay=0,float pan=0,float attack=.0016f,float travel=0)`](../../src/event_audio.hpp#L72) | Allocate a free or quiet voice and initialize timing, pitch and spatial movement. |
| [`void EventAudio::sample(float& left,float& right,bool paused,float scare)`](../../src/event_audio.hpp#L88) | Synthesize one stereo frame, release paused world sounds and limit peaks. |

## hero_audio.hpp

[Read the file](../../src/hero_audio.hpp)

**[`class HeroAudio`](../../src/hero_audio.hpp#L11)**

Procedural hero sound bank shared by separate gameplay and studio instances.

**[`struct HeroAudio::Voice`](../../src/hero_audio.hpp#L15)**

One roster entry’s characteristic tuning and movement parameters.

**[`enum HeroAudio::Color`](../../src/hero_audio.hpp#L54)**

Oscillator, transient, noise and vocal synthesis choices.

**[`struct HeroAudio::Grain`](../../src/hero_audio.hpp#L55)**

One independently delayed and enveloped layer in the 64-element pool.

| Definition | Role |
|---|---|
| [`static float HeroAudio::sq(float x)`](../../src/hero_audio.hpp#L71) | Square an envelope or control value. |
| [`float HeroAudio::random()`](../../src/hero_audio.hpp#L72) | Generate signed noise from the hero-local random stream. |
| [`static float HeroAudio::advance(float& p,float hz)`](../../src/hero_audio.hpp#L76) | Advance a phase by the requested frequency at the mix rate. |
| [`float HeroAudio::wave(int n,float hz,float offset=0)`](../../src/hero_audio.hpp#L81) | Sample an indexed sine oscillator with optional phase offset. |
| [`void HeroAudio::grain(Color color,float from,float to,float amplitude,float seconds, float pan=0,float delay=0,float rise=.0015f,float ratio=1.99f,float depth=.76f)`](../../src/hero_audio.hpp#L84) | Allocate a free or quieter grain and set its slide, envelope and stereo gains. |
| [`void HeroAudio::noise(float cutoff,float amp,float duration,float pan=0,float delay=0,float rise=.001f)`](../../src/hero_audio.hpp#L103) | Schedule a filtered air texture. |
| [`void HeroAudio::impact(float hz,float amp,float delay=0,float pan=0,float duration=.38f)`](../../src/hero_audio.hpp#L106) | Layer a downward edge tone and a short noise burst. |
| [`void HeroAudio::chime(float hz,float amp,float seconds,float pan=0,float delay=0)`](../../src/hero_audio.hpp#L110) | Schedule a bell with a detuned partial. |
| [`void HeroAudio::bubbles(int n,float hz,float amp,float spread,float delay)`](../../src/hero_audio.hpp#L113) | Scatter small rising pops with varied pitch and position. |
| [`void HeroAudio::shards(int n,float hz,float amp,float spread,float delay)`](../../src/hero_audio.hpp#L120) | Spread randomized chimes across a time window. |
| [`void HeroAudio::replace(int kind)`](../../src/hero_audio.hpp#L125) | Retire pending grains of the same group and shorten active tails. |
| [`void HeroAudio::throat(float from,float to,float open,float front,float amp,float seconds, float pan=0,float at=0,float rise=.012f)`](../../src/hero_audio.hpp#L135) | Excite a voiced pulse with independently tuned formants. |
| [`void HeroAudio::bark(float f,float amp,float pan=0,float at=0)`](../../src/hero_audio.hpp#L140) | Combine vocal, noise and rough layers for a short canine call. |
| [`void HeroAudio::howl(float f,float amp,float pan,float at)`](../../src/hero_audio.hpp#L146) | Extend a canine note into a sustained pitched contour. |
| [`void HeroAudio::mew(float f,float amp,float pan=0,float at=0)`](../../src/hero_audio.hpp#L152) | Shape a bright feline call with sliding harmonics and air. |
| [`void HeroAudio::thruster(float f,float power,float p,float t)`](../../src/hero_audio.hpp#L158) | Layer mechanical noise and pitch descent into a jet burst. |
| [`void HeroAudio::ratchet(int n,float f,float a,float stepTime,float p,float t)`](../../src/hero_audio.hpp#L163) | Sequence short mechanical clicks. |
| [`void HeroAudio::wind(float f,float a,float p,float t,float seconds=.32f)`](../../src/hero_audio.hpp#L170) | Place two overlapping filtered gusts with opposite pan. |
| [`void HeroAudio::rings(int n,float f,float a,float t,float stepTime,float width)`](../../src/hero_audio.hpp#L174) | Schedule successive ringing partials. |
| [`void HeroAudio::trait(int id)`](../../src/hero_audio.hpp#L182) | Build a trait activation from the selected hero’s sound palette. |
| [`void HeroAudio::contact(int id,float level,float pan,float pitch,float offset=0)`](../../src/hero_audio.hpp#L241) | Synthesize model-specific foot contact and landing sounds. |
| [`void HeroAudio::leap(int id,bool second)`](../../src/hero_audio.hpp#L370) | Shape jump and airborne action sounds. |
| [`void HeroAudio::primary(int id,float q)`](../../src/hero_audio.hpp#L416) | Render the hero’s main attack using the supplied power. |
| [`void HeroAudio::secondary(int id)`](../../src/hero_audio.hpp#L618) | Schedule the alternate weapon’s distinct texture. |
| [`void HeroAudio::ultimate(int id)`](../../src/hero_audio.hpp#L834) | Assemble the hero’s ultimate layers. |
| [`void HeroAudio::chargeTone(int id,float amount,float& left,float& right)`](../../src/hero_audio.hpp#L1103) | Generate ongoing windup audio as charge increases. |
| [`void HeroAudio::propulsion(int id,float speed,bool powered,bool hovering,float& left,float& right)`](../../src/hero_audio.hpp#L1155) | Blend continuous flight and hover textures. |

**[`enum HeroAudio::Action`](../../src/hero_audio.hpp#L1268)**

Stable action IDs used by gameplay, the browser and the mixer.

| Definition | Role |
|---|---|
| [`void HeroAudio::trigger(int id,int action,float q=1)`](../../src/hero_audio.hpp#L1269) | Map one discrete action into the appropriate synthesis routine. |
| [`void HeroAudio::sample(int id,float speed,bool grounded,float q,bool flying,bool hovering, float& left,float& right)`](../../src/hero_audio.hpp#L1288) | Advance ongoing controls and active grains, smooth dynamics and mix a stereo frame. |

## score.hpp

[Read the file](../../src/score.hpp)

**[`struct Score`](../../src/score.hpp#L10)**

Sample-driven score with eleven scene cues and one theme per hero.

| Definition | Role |
|---|---|
| [`Score::Score() noexcept`](../../src/score.hpp#L11) | Precompute band-limited waveform cycles and phase increments for equal-tempered tuning. |
| [`static const char* Score::themeTitle(int id) noexcept`](../../src/score.hpp#L47) | Read the displayed title of a valid hero theme. |
| [`static const char* Score::themeHero(int id) noexcept`](../../src/score.hpp#L50) | Read the associated roster name for a valid theme. |
| [`void Score::set(int level,int scene) noexcept`](../../src/score.hpp#L53) | Publish requested volume and cue as one atomic control word. |
| [`void Score::sample(float& left,float& right) noexcept`](../../src/score.hpp#L58) | Resolve transitions, schedule subdivisions, mix notes and advance reflections one frame. |
| [`static constexpr bool Score::danger(int id) noexcept`](../../src/score.hpp#L129) | Identify the pair of rhythmically compatible danger arrangements. |

**[`enum Score::Wave`](../../src/score.hpp#L131)**

Wavetable shapes used by the instrument palette.

| Definition | Role |
|---|---|
| [`float Score::noise() noexcept`](../../src/score.hpp#L139) | Generate music-local random variation. |
| [`float Score::osc(int wave,uint32_t phase) const noexcept`](../../src/score.hpp#L145) | Sample a selected waveform using its phase accumulator. |

**[`enum Score::Part`](../../src/score.hpp#L153)**

Instrument and percussion IDs for score events.

**[`struct Score::Color`](../../src/score.hpp#L157)**

Map an instrument to a waveform, envelope, modulation and partial settings.

**[`struct Score::Voice`](../../src/score.hpp#L189)**

A currently sounding or delayed note.

| Definition | Role |
|---|---|
| [`void Score::play(int part,int midi,float amp,float pan,float seconds,int delay=0) noexcept`](../../src/score.hpp#L198) | Allocate a voice and initialize pitch, gain, pan and timing. |
| [`float Score::render(Voice& v) noexcept`](../../src/score.hpp#L223) | Synthesize one active instrument sample and update its envelope. |

**[`struct Score::Measure`](../../src/score.hpp#L257)**

One authored measure of the scene score.

| Definition | Role |
|---|---|
| [Line 260](../../src/score.hpp#L260) `template<unsigned N> constexpr Score::Measure::Measure(int chord,const char (&s)[N])` | Initialize the bar’s harmony and note pattern. |
| [`int Score::pitch(int degree) const noexcept`](../../src/score.hpp#L277) | Translate a scale degree into the active scene’s pitch. |
| [`static const Measure& Score::phrase(int track,int i) noexcept`](../../src/score.hpp#L281) | Retrieve a measure for an arrangement and phrase position. |

**[`struct Score::Theme`](../../src/score.hpp#L488)**

A character’s named melodic and instrumental specification.

| Definition | Role |
|---|---|
| [`static const Theme& Score::theme(int id) noexcept`](../../src/score.hpp#L495) | Read one hero composition by stable roster index. |
| [`void Score::playTheme(const Theme& song) noexcept`](../../src/score.hpp#L654) | Interpret a hero composition at the current rhythmic subdivision. |
| [`void Score::arrange(const Measure& m,int k,int section,int local,float t,int bass,const int* board) noexcept`](../../src/score.hpp#L748) | Orchestrate the scene’s measure using section and beat position. |
| [`void Score::nextStep() noexcept`](../../src/score.hpp#L891) | Schedule the next subdivision and advance bar and step counters. |

## soundtrack.cpp

[Read the file](../../src/soundtrack.cpp)

| Definition | Role |
|---|---|
| [`int Game::pressure()`](../../src/soundtrack.cpp#L5) | Test nearby unobstructed opponents and separate their bearings in the local walking plane. |
| [`void Game::updateDanger()`](../../src/soundtrack.cpp#L25) | Sample at 20 Hz, escalate immediately and delay downgrades to prevent rapid cue oscillation. |
| [`int Game::musicScene(float dt)`](../../src/soundtrack.cpp#L40) | Select title, browser, defeat, intro, danger or alternating room and hero cues. |
