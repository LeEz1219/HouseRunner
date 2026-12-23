# HouseRunner chamber and chip score

HouseRunner has 33 original character themes and the 11 scene cues. The game synthesizes all 44 pieces in real time at 48 kHz stereo. It needs no external music files or decoder.

## Character theme sampler

The sampler follows the order of `src/roster.hpp`. Each excerpt plays the first four bars of the character's piece. The complete arrangement has four eight-bar sections. The lead and answering instrument trade places in the second section. The third strips away the drums and sustained chords. Octave doubling and tom fills bring the ensemble back for the final section.

| Start | Hero | Theme | Key or mode | BPM | Listen for |
|---:|---|---|---|---:|---|
| 0:00.000 | Cindercrest | Footprints in Basalt | B-flat Dorian | 96 | Rising fifths and deep drum pairs mark the weight of each step. |
| 0:10.333 | Relay | Burst Packet | C-sharp minor | 132 | Short square-wave bursts answer a clipped bass pattern. |
| 0:17.939 | Mireglass | The Hidden Blade | B Phrygian | 113 | Curled lute turns sharpen into short offbeat string cuts. |
| 0:26.768 | Kestrel | Bank Shot | D Dorian | 124 | A bright swoop rebounds into a plucked reply in the opposite channel. |
| 0:34.844 | Solwing | The Sky Opens | C Lydian | 104 | A sustained ascending string line clears a bright harp arpeggio. |
| 0:44.408 | Quarry | Steel and Shale | G minor | 88 | Low reeds and hammering snare hits alternate with the drill ostinato. |
| 0:55.650 | Vesper | Lavender Veil | C harmonic minor | 78 | A high wordless lament turns on the raised seventh as soft bells answer. |
| 1:08.291 | Axle | Freewheel | B-flat Mixolydian | 128 | The arpeggio rolls in a circle and skips the last beat before each turn. |
| 1:16.124 | Tidelock | Reef at High Water | A Dorian | 93 | A swaying marimba phrase crests on long flute tones. |
| 1:26.780 | Volta | Static Wings | F Lydian | 142 | Quick high ornaments zigzag across a bright Lydian pulse. |
| 1:33.874 | Flux | Pole Reversal | E Dorian | 119 | Inverted note pairs answer one another over alternating bass octaves. |
| 1:42.275 | Suture | Needlepoint | C-sharp Lydian | 109 | Tiny repeated notes link a high music-box line to a muted mechanical tick. |
| 1:51.415 | Ashplume | Second Sunrise | E-flat major | 116 | Falling sparks gather into a leaping octave and a sustained refrain. |
| 2:00.025 | Trice | Three at the Gate | A harmonic minor | 118 | Three barking low reeds are answered by a held harmonic-minor cry. |
| 2:08.493 | Zephyr | Past the Cloudline | D major | 122 | A light galloping rhythm carries a flute line over descending strings. |
| 2:16.696 | Bastion | Treads at Dawn | B-flat minor | 100 | A dotted march sets short brass salutes against a measured snare roll. |
| 2:26.629 | Skimmer | Whitecaps | C Mixolydian | 130 | A laid-back pulse lead lands just behind the beat over rolling mallets. |
| 2:34.347 | Osprey | Spinning Horizon | E Dorian | 136 | Alternating fifths and sixteenth-note rotor pulses frame a brass ascent. |
| 2:41.739 | Orryx | Midnight Trench | F-sharp Phrygian | 70 | Slow organ semitones and descending bass replies linger over a distant drum. |
| 2:55.787 | Helix | Shell Staircase | C Dorian | 84 | A harp unwinds in stacked thirds as glassy notes circle the lead. |
| 3:07.549 | Argus | The Watchful Choir | B-flat harmonic minor | 82 | Unison voices separate into close neighbors and hover above high bell marks. |
| 3:19.589 | Spindle | Needle Rain | D Phrygian | 126 | Irregular plucked runs leave small gaps for a dry clicking backbeat. |
| 3:27.542 | Auralis | The Space Between Tides | B Lydian | 76 | A weightless flute glides above sustained chords and a raised fourth. |
| 3:40.506 | Prism | Scatterlight | E-flat Lydian | 112 | Three sparkling notes split into high and low reflections. |
| 3:49.411 | Riftjaw | Below the Tile | G Phrygian | 92 | Bass reeds leap into a low saw response as heavy drums interrupt the pulse. |
| 4:00.179 | Pall | Quiet Harvest | C-sharp harmonic minor | 74 | A descending bassoon hangs over a bare fifth and a lone ticking rim. |
| 4:13.486 | Lucerna | Wick and Window | F major | 91 | A music-box flicker calls to a warm flute over softly swung harp figures. |
| 4:24.368 | Hollow | Rider Without a Shadow | A minor | 106 | A bowed gallop carries a low horn answer and sharply spaced hoofbeats. |
| 4:33.758 | Jinx | Joker at the Hinge | C harmonic minor | 126 | A lopsided fairground bounce tips from high wiry keys to low reeds. |
| 4:41.711 | Biscuit | Short Legs, Long Way | D major | 134 | A comic clarinet hop and doubled mallet taps chase a bouncing bass. |
| 4:49.208 | Domino | White Gloves at Midnight | B-flat Dorian | 101 | Piano rests leave room for a swung walking bass. |
| 4:59.046 | Taiga | Snowbound Sprint | C Dorian | 128 | Long open-string notes answer a fast sled rhythm with a high whistle. |
| 5:06.880 | Mochi | One More Loop | F Mixolydian | 108 | A round mallet phrase winds upward and tumbles down in tiny chip replies. |

## Scene cue sampler

The table follows the sampler's playback order. Times are rounded to the nearest millisecond.

| Scene ID | Game state | Piece | Key or mode | BPM | Sampler start |
|---:|---|---|---|---:|---:|
| 0 | Title A | Clockwork Welcome | C major | 108 | 0:00.000 |
| 10 | Title B | Brass Key Carousel | A major | 120 | 0:18.111 |
| 5 | Settings | Little Brass Dials | E-flat major | 96 | 0:34.444 |
| 6 | Run opening | Keys in Flight | D major | 120 | 0:54.778 |
| 1 | Exploration | Paper Satellites | D major | 114 | 1:03.111 |
| 2 | Survival day | Sunlit Threads | F major | 100 | 1:20.287 |
| 3 | Survival afternoon | Honey on the Sill | B-flat major | 88 | 1:39.820 |
| 4 | Survival night | The Floorboards Listen | A minor | 76 | 2:01.971 |
| 7 | Chased | Bolt for the Bookshelf | E Dorian | 144 | 2:27.568 |
| 8 | Surrounded | Teeth in the Walls | E Phrygian | 144 | 2:41.235 |
| 9 | Defeat | After the Last Step | G minor | 72 | 2:54.901 |

The second title piece trades a syncopated horn line with chip responses over a walking triangle-wave bass. Settings uses swung mallets, pizzicato and bell answers. The four-bar run introduction takes eight seconds and resolves to its final chord at the start of bar four. Defeat slows the same instrumental palette into a descending music-box line over a string chorale.

## Musical transitions

The game chooses the scene in `Game::musicScene` in `src/soundtrack.cpp`. The sound callback receives the scene number and level in one atomic word. The game thread never modifies the oscillator phases or envelopes. Muting fades the output to silence and holds the transport.

A pursuit uses low toms and short bowed notes with accents grouped 3 + 3 + 2 in eighth notes. When the player is surrounded, the upper parts introduce a lowered second, brass chords and a denser drum pattern. Both cues share E as the tonal center and a 144 BPM clock. Escalation and de-escalation switch at the next sixteenth, at most 5,000 frames or 104.17 ms later at 48 kHz. The existing voices decay while the new rhythm takes over. A short tom and brush fill marks the change.

The character selector uses a short fade to avoid clicks. At full volume the old piece takes at most 42 ms to fade out, and the new one takes 80 ms to fade in. The callback samples the latest selection at the transition, so rapidly skipping over a hero cannot leave a backlog of old tunes.

Other key or tempo changes fade to zero before starting the new material. When danger or settings interrupts an ambient piece, the synthesizer remembers the next bar. Returning to the same ambient piece resumes that phrase. A new lighting phase selects its own piece.

## Edit a character theme

Each hero has a `Theme` record in `src/score.hpp`. The music ID is `Score::firstTheme + heroID`. Keep the 33 rows aligned with the zero-based roster. The header supplies `Score::themeTitle(id)` and `Score::themeHero(id)` for names. Use the character ID for those two functions and the music ID for `Score::bpm`.

The first line of a record holds the character name, title, MIDI tonic, scale index, swing percentage and four instruments. They play the main tune, its response, an arpeggio and a sustained chord. The score uses the modes major, natural minor, Dorian, Phrygian, Lydian, Mixolydian and harmonic minor in indices 0 through 6.

The second line contains three parallel rhythm strings. Each covers sixteen sixteenths. In the bass string, digits 0–7 give scale steps above the bass root, a dash sustains and a period rests. In the arpeggio string, digits 0–4 pick the root, third, fifth, upper root and upper third. An X strums the triad. The drum string uses D and T for low and high toms, K for kick, S for snare, H and x for hard and soft brush strokes, and r for a short pitched tap.

The final eight measures carry the chord progression and melody. The syntax follows the scene cues below. The compiler checks all three rhythm strings and every measure in each theme. Rebuild and audition edits with the commands below.

## Edit a scene cue

In `Score::phrase`, each scene cue has two eight-bar themes. A measure stores its chord root followed by sixteen subdivisions of one bar in 4/4. Digits count scale degrees starting at zero. The symbol `a` means degree ten, a dash sustains the preceding note, and a period marks a rest. The compiler checks every bar's length. The first line of Clockwork Welcome, `{0,"4-.24---7--65-4-"}`, opens with the dominant degree over a tonic chord.

Change the tonic, mode, tempo and swing in `key`, `mode`, `bpm` and `swing`. The sampler reads the same tempo table. Keep the danger tempos equal to preserve the common pulse. When changing opening or title tempos, also update the durations the game uses to switch scenes.

The 64-bar arrangement in `nextStep` and `arrange` varies the instrumentation and rhythmic figures across eight sections. The game can leave a piece earlier. Alternating long and short subdivisions add swing while preserving each pair's duration. The synthesizer builds Fourier wavetables once at initialization. A second oscillator, frequency modulation, envelope shaping and two damped stereo reflections give each instrument its timbre and position.

## Reproduce the checks and sampler

Run the following commands from the game's root directory.

```sh
mkdir -p Build/work
g++ -std=c++17 -O3 tests/score_test.cpp -o Build/work/score_test
Build/work/score_test
Build/work/score_test --themes Build/work/HouseRunner-Themes.wav
Build/work/score_test Build/work/HouseRunner-Soundtrack.wav
```

The playback test runs 33 bars per hero and 65 bars per scene cue to include the first repeated bar. It checks character order and title uniqueness, stereo separation, level, DC offset, peak headroom, distinct opening audio, mute, rapid character changes and the exact timing of pursuit transitions.

Both optional samplers export PCM16 stereo with a louder standalone playback level and short fades. The character sampler lasts 5 minutes 16.1 seconds. The scene sampler plays eight bars per cue except for the four-bar opening and lasts 3 minutes 21.9 seconds. Both commands print the cue start times. Regenerate the timestamps after changing tempos.
