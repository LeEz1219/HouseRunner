# Sound design in HouseRunner

The game synthesizes the hero sounds and music directly at 48 kHz. It loads wildlife and scare samples from the existing banks. All required assets ship with the build.

For the CTest commands below, first [build the Ubuntu test suite](../../06-Build-TheGame-.md#checks-for-maintainers).

## Playable characters

Open Characters, select a hero and use Page Up or Page Down to audition the 12 sounds. They cover a charged primary, secondary, ultimate, jump, double jump, grip, flight, hover, charge buildup, footsteps, quick primary and class trait. Grip release and landing respond to movement during play.

Each eight-second section of the comparison reel follows the same order. The first two seconds cover a charged primary. The secondary, ultimate, trait and flight each follow for 1.5 seconds. The MP3 sampler has a named chapter for each hero and adds 6 dB of gain to the raw comparison WAV. Launching an attack or audition inside the game uses the normal effects level.

| Start | Hero | Sound design |
|---:|---|---|
| 0:00 | Cindercrest | Mineral claws, plasma exhaust and a descending roar |
| 0:08 | Relay | Magnetic boots, twin turbines and a capacitor barrage |
| 0:16 | Mireglass | Alternating legs, paired wings and corrosive spray |
| 0:24 | Kestrel | Leather, feathers and two counter-rotating steel rings |
| 0:32 | Solwing | Ember talons, broad wingbeats and a sustained flame jet |
| 0:40 | Quarry | Steel treads, rotor beats and a hydraulic ram |
| 0:48 | Vesper | Cloth, breath and a collapsing minor chord |
| 0:56 | Axle | Rubber tread, ratcheting wheel and successive road impacts |
| 1:04 | Tidelock | Wet shell contact and widening sonar returns |
| 1:12 | Volta | Static wing ticks and delayed thunder |
| 1:20 | Flux | Height corrections, tuned coils and a sweeping magnetic field |
| 1:28 | Suture | Surgical clicks, detuned blades and a flatlining pulse |
| 1:36 | Ashplume | Burning quills, falling cinders and a rising bell fan |
| 1:44 | Trice | Three snapping jaws, stacked howls and a furnace blast |
| 1:52 | Zephyr | A two-part hoof strike, airy wings and falling stars |
| 2:00 | Bastion | Track links, deep cannon recoil and staggered shell bursts |
| 2:08 | Skimmer | Air cushion, wake bubbles and underwater charges |
| 2:16 | Osprey | Chopped rotor wash, paired launches and a moving bomb run |
| 2:24 | Orryx | Soft suction, inky splashes and a submerged growl |
| 2:32 | Helix | Shell taps, spinning pearls and an accelerating whirlpool |
| 2:40 | Argus | Hovering chord, eye pulses and converging chimes |
| 2:48 | Spindle | Quill chatter, rattling volleys and a bramble crack |
| 2:56 | Auralis | Slow pressure waves, gliding harmonics and a rising aurora |
| 3:04 | Prism | Three crystal taps, diverging pitches and a bright fracture |
| 3:12 | Riftjaw | Grinding plates, a jaw snap and staggered ground ruptures |
| 3:20 | Pall | Dragging links, an airy scythe and overlapping voices |
| 3:28 | Lucerna | A glass lantern, circling wisps and a bell vigil |
| 3:36 | Hollow | Greaves, shield ring and a spectral gallop |
| 3:44 | Jinx | Jangling bells, thrown cards and a crooked music-box phrase |
| 3:52 | Biscuit | Quick nail taps, fetch bounces and emphatic corgi barks |
| 4:00 | Domino | Soft pads, three claw swipes and nine descending paw strikes |
| 4:08 | Taiga | Cold breath, ice shards and two answering howls |
| 4:16 | Mochi | Fast patter, whipping fiber and a bright, curling mew |

To export a WAV comparison and all 396 individual menu sounds, run the following from the game directory. Omit the final directory argument for the reel alone. Use an empty destination for new exports.

```sh
mkdir -p Build/work
g++ -std=c++17 -O3 tools/audio/export_heroes.cpp src/audio.cpp -o Build/work/export_heroes
Build/work/export_heroes Build/work/heroes.wav Build/work/hero-sounds
```

Edit the hero instrument and contact routines in `src/hero_audio.hpp`. The event mixer in `src/audio.cpp` uses separate live and preview voices. Recompile after editing. The score has its own [composition and export notes](score_notes.md). Use `ctest --test-dir Build/Ubuntu --output-on-failure -R 'hero_audio|score'` to test both systems offline.

Each hero has an entry in `HeroAudio::rigs` for resonance, gait, propulsion and level calibration. A compile-time count check guards against adding a roster entry with no calibration. Define the new character's contact, leap, primary, secondary, ultimate, charge and propulsion sounds in the corresponding switches. The trait selects a common class gesture and colors it with the active hero's register. Animal voices use two parallel resonators excited by a periodic pulse and breath noise. The frequency glide is independent of the two vocal resonances.

## Independent levels

| Control | Signal path |
|---|---|
| Music | Main menu, settings, hero themes, ambient and danger music |
| Sound FX | Room ambience and reflections, menu ticks, hero actions, trait activation, creature sounds and their previews |
| Jump scares | In-game apparitions and their gallery previews |

The effects and scare sliders each use a linear gain between silence and the original mix. The first callback reads the saved levels directly. Further changes ramp over at most 288 samples, or 6 ms at 48 kHz. Muting a voice allows its playhead to keep moving. A muted scare leaves the music and menu levels alone. The global mute still silences every path.

## Event sounds and dynamic music

For an individual event, edit the corresponding case of `Audio::cue` in `src/audio.cpp`. The four takes vary oscillator pitch, panning, note contours and noise. `src/event_audio.hpp` owns the shuffle bags, bus ramps and pool of 64 simultaneous layers. All timing uses the 48 kHz sample clock. Add a corresponding `Audio::Cue` entry, debounce policy and trigger in `Audio::batch` when adding a sound. The trigger mask supports up to 32 event IDs. The hero, creature and jump scare banks keep their own voices.

The event sampler runs from the title through menu navigation, confirmation, cancellation, a slider, lighting, starting a run, pursuit, surrounding attackers, low health, breakage, a kill, a refill, escape and defeat. `ctest --test-dir Build/Ubuntu --output-on-failure -R 'soundtrack|event_audio'` renders all 84 variations and exercises gameplay transitions. The [music notes](score_notes.md) give the order and start times for the separate music sampler.

## Creature sounds

The game includes all 190 WAVs. Python is only needed for rebuilding them. The banks use original synthesis with a stable random seed for each species and event. Rebuilding one creature leaves the other sounds alone.

## Rebuild

Run these commands in the game root with Python 3.10 or newer, NumPy and SciPy. The generators were tested with NumPy 2.3.5 and SciPy 1.17.0. Change the output directory to audition a new version without replacing the originals.

```sh
python3 tools/synthesize_fauna.py assets/fauna/wav
python3 tools/audio/scares.py assets/horror/sounds
```

A single-species pass for the black widow and a single-creature pass for the Clockwork Raven use zero-based IDs.

```sh
python3 tools/synthesize_fauna.py assets/fauna/wav --species 27
python3 tools/audio/scares.py assets/horror/sounds --id 25
```

Restart the game to load changed sound files. The mixer preloads the banks before SDL begins playback. A missing or malformed file silences only its own cue.

## Wildlife

Each index in the generator's `NAMES` tuple matches the same zero-based index in `wildlife` and the Blender export. The four mono files per species end in `_motion.wav`, `_alert.wav`, `_attack.wav` and `_hurt.wav`. The mixer follows position, pans relative to the camera, attenuates distant sources and varies pitch on repeated motions. Each source enters the game's room reflections and soft limiter.

Edit the named species in the generator to change the timing and timbre of its steps, calls, wingbeats or strikes. The shared `Clip` class supplies taps, filtered noise, web resonances and pitched vocal contours. For recorded replacements use PCM16 mono, 48 kHz. Keep sounds below 0.85 seconds for the existing trigger cadence and test suite.

## Jump Scare Creatures

The 30 stereo files run from `00.wav` through `29.wav`. Each index matches `scareNames` in the renderer. In `scares.py`, the spectral group includes the Bell Wraith's inharmonic chimes and the Mirror Twins' opposing vocal glides. The undead group uses percussive mechanisms, breath and broken vocal rhythms. The supernatural group includes a ticking escapement for the Clockwork Raven and a five-voice chord for the Eclipse King. Edit the relevant creature branch and use `--id` to audition the result.

Each file is PCM16 stereo, 48 kHz, exactly 69,600 frames. The 1.45-second animation has contacts at 0.435 and 0.9425 seconds. Preserve these timings when replacing a sound or update the game timer, animation, generator and test together. Stereo movement and reverberation are baked into these cues. One dedicated voice keeps the stinger separate from positional wildlife sounds. Pausing freezes its cursor and leaving the run cancels it.

## Validate

Run `ctest --test-dir Build/Ubuntu --output-on-failure -R 'fauna|scare_audio'` from the game root. The audio tests use the game mixer and need no physical sound device. The wildlife test covers motion, panning, range, queue overflow and all 160 events. The stinger test verifies separate stereo channels, duration, unique PCM data, bounded amplitudes, missing files, pause, resume and cancellation.
