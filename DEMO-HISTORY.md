# HouseRunner • demo3.9 archive

This is the historical Linux manual shipped with demo 3.9. For current platforms and controls start with the [release overview](README.md).

[Director and navigation](docs/Director.md) · [Interactive demo3.8 vs demo3.9 study](docs/HouseRunner-demo3.9-Director.html) · [Difficulty and clock settings](docs/Survival.md) · [Test results](docs/validation.txt)

## Open the game

Extract the archive to a folder under the Ubuntu home directory and keep its contents together. Open **HouseRunner** in the extracted folder. If the file manager prompts for a choice, select **Run**. If needed, enable **Allow executing file as program** under the file's Permissions. The bundled x86-64 executable locates its own assets and opens the main menu.

From a terminal in the extracted directory, run `./run.sh` for the main menu or `./run.sh --setup` for Survival settings. If extraction removed the executable bit, use `sh run.sh`. Press Left or Right on the title screen to change heroes. The title, selected row and controls sample a readable accent from the displayed model. The color stays steady while the hero moves. Press Up or Down to select a menu item and Enter to open it.

| Cindercrest | Solwing |
|---|---|
| ![Cindercrest menu](docs/Cindercrest.jpg) | ![Solwing menu](docs/Solwing.jpg) |

## New in demo3.9

**Wildlife can search for you between sightings.** In Survival, movement can send a group of investigators toward your approximate location, even if you are out of sight and earshot. The leader checks the clue while others try to get ahead of you or come around a flank. Break sight and change direction to throw off the intercept. Staying still stops fresh movement reports. The pack can still sweep your last known area.

**Listen for an approach from another room.** Flyers can turn through the kitchen doorway and navigate at different heights. Mice can hop over low lips and some insects climb furniture. Destroying an obstacle can open another route. The Director pulls back support after intense encounters, while nearby hunters can still finish attacks they have already started.

**Watch the Director work.** Start a Survival game, press **F2**, enter `director on` and press Esc. Use `director` for a snapshot or `director off` to hide the panel. You can also start with `./run.sh --survival medium --director`. The panel is optional and never reveals enemy locations.

![Cindercrest and a house mouse under the sofa, with the Director tracking a pursuit](docs/Director.jpg)

## Survival setup

**Set your own Survival clock.** Open **Survival** or select **Survival settings** in the main menu’s **Controls & audio** page. Adjust Day, Afternoon and Night independently before picking a difficulty. The panel shows the total time and each phase’s share of the cycle. [See the controls and record rules](#set-the-survival-clock).

**Survive until dawn.** Dawn restores some health and gives you time to regroup. Waiting in a safe spot no longer regenerates health. Wildlife searches intensify at night and over successive days. The [Survival notes](docs/Survival.md) explain the changes, the test results and how to run the balance lab.

## Characters and class traits

**Press C to browse 33 playable characters across eight classes.** Use 1–8 or Left and Right to change class, then Up and Down or the mouse wheel to browse its members. Drag to rotate, click any of the four skill cards to preview its animation and sound, and press Enter to equip. Each hero has a theme, movement sounds, two attacks and an ultimate. The fourth ability belongs to the class.

| Choose a character | Use a class trait |
|---|---|
| ![Biscuit, House Pet](docs/Biscuit.jpg) | ![Jinx using Phase walk in Survival](docs/Ghost.jpg) |

Press the **middle mouse button** to use the trait. Rebind **Class trait** in Controls & audio. The inner right ring turns green and counts down active time. In Survival the cooldown starts on activation. A kill immediately readies the trait again, even if the effect is still active. Changing heroes ends the active benefit and preserves the remaining cooldown. In Exploration you can repeat the ability immediately.

| Key | Class | Trait | Active | Survival cooldown | Effect |
|---|---|---|---:|---:|---|
| 1 | Kaiju | Titan surge | 6 s | 18 s | Widen attacks and extend range by 45%. Deal 50% more damage to monsters. |
| 2 | Cthulhu Creature | Dread call | 4 s | 21 s | Stun visible targets within 32 cm at standard size. Regain up to 10 HP per target. |
| 3 | Robot | Overclock | 7 s | 20 s | Charge twice as fast. Recharge weapons and flight at triple speed. |
| 4 | Fantasy Creature | Second sun | 8 s | 24 s | Restore up to 35 HP and a full tank. Fly or hover without consuming fuel. |
| 5 | War Marine | Bulwark | 5 s | 20 s | Raise a shield that absorbs every incoming hit. |
| 6 | Aliens | Veil | 7 s | 19 s | Vanish from sight, mask your scent and move silently. Attacks break stealth. |
| 7 | Ghost | Phase walk | 4 s | 16 s | Cross wildlife and interior obstacles. If the exit is blocked or sealed, return to a clear position. The outer shell stays solid. |
| 8 | House Pet | Zoomies | 8 s | 18 s | Sprint at double speed, shake off slows and jump higher. |

**Survival trait healing.** Dread call and Second sun share a daily allowance of **35 HP** across all heroes. Only health actually restored counts. If Dread call restores 10 HP, Second sun can restore up to 25 HP before dawn. Changing heroes or scoring a kill leaves the remaining allowance unchanged. The trait icon shows how much healing remains and reads **AT DAWN** when empty. Stuns and flight effects still work. Dawn renews the allowance. Exploration has no daily limit.

**Mix the game in Controls & audio.** Music controls the title, menus, hero themes and game score. Sound FX controls movement, weapons, wildlife, impacts and interface cues. Jump scares controls the horror stingers during play and in the field guide. All three sliders run from 0 to 100% and save separately. Muting stingers leaves the visuals and encounter schedule intact.

[See all 33 characters](docs/Roster.jpg) or open the [editable Blender workshop](tools/heroes/README.md). The [character table](#playable-characters) lists every loadout, theme and command-line ID.

## Reading the HUD and soundtrack

**Follow the action by ear.** The main menu alternates two themes. Opening settings brings in a quieter mallet arrangement. A new run starts with an eight-second fanfare, which ends early if you open a menu or a monster closes in. The pursuit track intensifies when attackers approach from different sides. Once you get clear, the room music returns. Defeat has its own music and a portrait of the creature that landed the final hit.

**Read a fight at a glance.** Your health and jet dial sit at the top left. The jet dial shows fuel during a flight, seconds remaining during a forced refill and an infinity symbol in Exploration. The top right clock counts down to the next lighting phase. The icon in the clock changes with the light.

| Opponents on different sides | Hovering with two skills cooling down |
|---|---|
| ![The surrounded alert and a housefly about to strike](docs/Surrounded.jpg) | ![Ashplume at reduced fuel](docs/Hover.jpg) |
| **Low health and a committed strike** | **Defeat and the final attack** |
| ![The ant has 80 of 200 HP left](docs/Chase.jpg) | ![Termite soldier defeat summary](docs/Defeat.jpg) |

The target panel shows current and maximum HP, behavior and attack timing. A red sweep warns of a committed strike. A blue sweep shows recovery. Small meters mark other visible opponents in the fight. The four ability icons use your hero’s accent and show your actual bindings. The inner rings track your ultimate and class trait. Numbers on darkened skills indicate seconds until the next cast.

**Wall pictures.** The artwork now stays in front of its backing as you move across the room. The frames still break and can be restored with the rest of the apartment. In the [moving camera comparison](docs/Wall-prints.jpg), the top row shows demo3.5 and the bottom row shows demo3.6.

## Exploration and controls

**Exploration has unlimited flight, hover and attacks.** Double-tap and hold Space to fly. Add Left Ctrl to stay at the same height. Release Space to drop. All four abilities are available immediately after every use. Holding the primary still builds a stronger shot. Survival uses cooldowns and a limited fuel tank.

**Controls & audio** is available from the title and pause menus. Mouse sensitivity starts at **0.50×** the previous default. Click or drag any slider to adjust it live. Left and Right make fine adjustments. Enter resets the selected slider. Tab cycles through the four sliders. Down moves into the bindings below the slider. Set music to 0% for effects only. The J shortcut during gameplay mutes all sound.

| Controls and audio | Preview a hero |
|---|---|
| ![Mouse speed and three independent audio sliders](docs/Controls.jpg) | ![Solwing and sound browser](docs/Sound-preview.jpg) |

**Characters** includes individual sound previews. Select a character, then use the small arrows above the confirmation button or Page Up and Page Down. Click the center to replay a sound. Clicking an attack demonstrates its pose and sound. Press X to preview the ultimate. All previews are isolated from the active run.

The 11 scene cues and 33 character themes mix chip leads with felt piano, plucked strings, reeds and cello. The ambient arrangements change between Exploration, Survival day, afternoon and night. In calm play, 16 bars of room music alternate with eight bars from the equipped hero. The full theme plays in the character browser. Each of the 21 event cues has four shuffled variations. Jump scares and previews lower the score temporarily. See the [music notes](tools/audio/score_notes.md) and the [sound editing guide](tools/audio/README.md) for arrangements and export instructions.

### Navigation and destruction

The lower-left Exploration map is north-up. Its colored arrow follows your position and camera heading. A one-metre scale and compass help with long flights. The numbered landmarks match the full map. At small resolutions the markers become dots. H hides the HUD and M opens the full map. Survival keeps the full map available from pause.

Destructible objects have 240 integrity. Small props share damage across their parts. Larger structures can break in sections. The integrity readout appears briefly after a hit. A single attack can affect several surfaces, and each surface receives at most one hit per cast. A prop can also fall when it loses all supports.

| Attack | Damage to a section | Hits to break a fresh section |
|---|---:|---:|
| Primary tap | 20 | 12 |
| Fully charged primary | 60 | 4 |
| Secondary | 30 | 8 |
| Ultimate | 120 | 2 |

Try X twice on the coffee table, then press T in Exploration to restore the apartment. The outer boundary and permanent floors remain protected. Console blasts bypass the integrity rule for debugging.

| First Shockwave | Second Shockwave |
|---|---|
| ![The tabletop has half its integrity remaining](docs/First-wave.jpg) | ![The second cast breaks the section and the player falls](docs/Second-wave.jpg) |

## Choose a mode

**Exploration** keeps the free roam from demo3.2. Break objects, change lighting, try all 33 characters and travel to any of nine locations. Hostile wildlife starts disabled. Harmless jump scares are active in both modes. Pause with Esc and choose Main menu or press Backspace to leave a session. Returning to the title ends the current run.

**Survival** starts on the coffee table by default. Survive as many dawns as possible against 10 opponents on Easy, 25 on Medium or all 40 on Hard. Medium is the default. The full map stays available for orientation. The clock controls room lighting. Manual travel, repair and respawn are disabled.

| Exploration | Survival setup |
|---|---|
| ![Exploration](docs/Exploration.jpg) | ![Set three phase durations, choose an NVG filter and select a difficulty](docs/Survival.jpg) |

### Set the Survival clock

1. Open **Survival** on the main menu. You can also open **Controls & audio** from the main menu and click **Survival settings** or press **F6**.
2. Drag the **Day**, **Afternoon** and **Night** sliders. Each ranges from **00:30 to 20:00** in 30-second steps. Use the minus and plus buttons or the mouse wheel over a row for small changes. The total updates as you adjust each phase.
3. For keyboard control, press **Tab** to move between difficulty and the sliders. Use **Up** and **Down** to select a row and **Left** and **Right** to change the duration. **Enter** on a slider returns to the selected difficulty. **F1** or **Reset** restores all three standard durations.
4. Click **NVG phosphor** to switch between white and green. With a difficulty highlighted, **Left** and **Right** also switch phosphor. Choose a difficulty with **Up** and **Down**, then press **Enter**. Clicking a difficulty starts the run immediately.

The game saves your choices for future runs. Durations stay fixed once you start. To change them, finish the run or return to the main menu. Menus pause the clock.

| Phase | Lighting | Monster senses |
|---|---|---|
| Day | Bright light gradually dims and warms to Theater over your chosen duration | Stronger sight and weaker hearing gradually return to normal |
| Afternoon | Theater lighting stays steady | Balanced sight and hearing |
| Night | House lights turn off and the camera automatically enters night vision | Shorter sight and stronger hearing |

Press **3** during Survival to change phosphor, or set it in Graphics. The filter only changes your camera. The HUD counts down to the next phase. Completing Night adds one day to your run and starts a new Day.

**Personal bests** are saved separately for each difficulty on the standard schedule of 05:00 Day, 03:00 Afternoon and 02:00 Night. Changing any one duration switches the panel to **Custom cycle / Records off**, even if the total is still ten minutes. Custom runs keep your existing records intact and still report days survived, time in the final day, kills and the last attacker. **Try again** keeps your difficulty and schedule and rolls a fresh encounter.

| Day | Afternoon |
|---|---|
| ![Bright coffee table](docs/Coffee-table.jpg) | ![Warm Theater lighting](docs/Afternoon.jpg) |
| **White phosphor** | **Green phosphor** |
| ![White NVG](docs/White.jpg) | ![Green NVG](docs/Green.jpg) |

### Survival combat

You start with 100 HP. Recover health at dawn or use the [shared daily healing allowance](#characters-and-class-traits) for Dread call and Second sun. Kills restore a little health on Easy and Medium. Hard gives no health for kills. A red sweep on the target panel warns of a committed attack. Step sideways to dodge it. A heavy blow can interrupt a windup, but monsters briefly resist further stagger after flinching.

| Attack | Default input | Full damage per monster | Cooldown |
|---|---|---|---|
| Primary | Tap left mouse or Q | 20 | 100 ms |
| Fully charged primary | Hold left mouse or Q until the reticle fills, then release | 60 | 100 ms after release |
| Secondary | Right mouse or Z | 30 | 1 second |
| Ultimate | X | 120 | 20 seconds |
| Class trait | Middle mouse | Varies by class | 16–24 seconds |

Every kill immediately readies your three attacks and class trait and refills flight on all difficulties. Aim according to the hero’s attack pattern. Cindercrest radiates a Shockwave from its body, while Relay fires a barrage ahead. Edge hits deal less and solid surfaces block attacks. A multi-projectile cast cannot stack damage on the same target.

Defeated wildlife can return at distant nests during a search. At dawn, remaining defeated opponents return to their territories and hunters break off pursuit. Wounded survivors keep their damage. Room damage and kills carry over. Later days bring tougher opponents, so check the target’s current and maximum HP before spending your ultimate. See the [Survival notes](docs/Survival.md) for details.

## Field guide and jump scare creatures

Press **G** at the title or while paused. Browse the wildlife with Up, Down or the wheel. Page Up and Page Down switch between the two sets of 20. Drag to turn a model or use Left and Right. Click a clip or press 1–6 to inspect Rest, Patrol, Alert, Chase, Attack and Hurt. Space cycles animations. Each entry gives a tactic and a counter.

Press **Tab** in the guide or click **Jump scare creatures** to open the second collection. Click a name or use the arrows and Enter to play a 1.45-second preview with effects and sound. Esc skips it. Tab returns to wildlife. Previewing leaves the current run paused.

| Wildlife | Jump scare creatures |
|---|---|
| ![Black widow attack preview](docs/Field-guide.jpg) | ![Scare catalog](docs/Jump-scare-creatures.jpg) |

The game picks from ten specters, ten undead and ten supernatural beasts at random, with repeats possible. Each rolling five minutes of active play contains at least four scares. Menus stop the clock. A scare has no hitbox and deals zero damage. The apartment keeps running during the effect, so nearby wildlife can still attack.

## Where monsters start

The population is drawn without replacement, with every territory represented. Hard includes the full list. Patrols, flights, investigations and hunts can take monsters beyond their starting areas.

| Map | Territory | Possible residents |
|---|---|---|
| 1 | Living room | House cricket, House mouse, Wolf spider, Ladybird, Paper wasp |
| 2 | Coffee table | Carpenter ant, Housefly, Termite soldier |
| 3 | Sofa passage | House centipede, Carpet beetle, Bed bug, Cat flea, Field mouse |
| 4 | Plant cart | Earwig, Pill bug, Mosquito, Green mantis, Garden snail, Lacewing |
| 5 | Work desk | Jumping spider, Clothes moth, Stink bug |
| 6 | TV console | Silverfish, Cellar spider, Scorpion, Millipede |
| 7 | Espresso bar | Yellowjacket, House gecko, House slug, Honey bee |
| 8 | Kitchen | German cockroach, Fruit fly, Common house shrew, Fire ant, Drain fly |
| 9 | Pantry | Cobweb spider, Brown rat, Black widow, Pantry moth, Dwarf hamster |

Walking, sprinting, flight and shots leave different clues. A hunter with direct sight can track your movement. An animal following noise or a pack report searches the surrounding area. Put a solid object between you and your pursuer and go quiet to lose it. Watch for slowing silk, venom and the mosquito's healing bite. Low furniture can slow rodents. A climbing insect needs a continuous face to scale a high edge. Flying hunters can approach over the top.

## Edit the heroes and creatures

The [hero workshop](tools/heroes/Players.blend) includes 33 scenes. Each scene has nine marked animation sections. The game combines procedural articulation with custom Blender tracks for ultimates and traits. The [export guide](tools/heroes/README.md) explains which changes carry into the game, how to preview your edits and how to update the runtime bank.

The game includes the editable [wildlife project](tools/fauna/Fauna.blend) and [jump scare project](tools/horror/JumpScares.blend), plus galleries of [all 40 species](docs/HouseRunner-Fauna.png) and [all 30 apparitions](tools/horror/JumpScares.jpg). The [wildlife exporter](tools/fauna/README.md), [jump scare exporter](tools/horror/README.md) and [audio workflow](tools/audio/README.md) explain editing, regeneration and previewing. Blender 4.3.2 was used for the source projects. Playing or compiling the game does not require Blender.

## Pick a graphics processor

Open **Graphics → Graphics processor**. Click the arrows until the desired mode appears. The selection is saved immediately. Choose **Restart and apply** or press **F5** to reload the game on that GPU. A restart resets the current location and room damage. To finish a session first, leave the setting saved for the next launch.

| Mode | Selection |
|---|---|
| Auto | Prefers an available NVIDIA driver and respects existing graphics overrides. |
| NVIDIA | Requests the discrete NVIDIA GPU through PRIME. This is the choice for the RTX 3050 laptop. |
| Intel | Requests the Intel graphics device using Mesa and its PCI address when available. |
| System default | Leaves driver selection to the desktop environment. |

Check **OpenGL device** on the right side of Graphics for the actual renderer. The main menu also shows its name. On the target laptop the NVIDIA renderer should include **GeForce RTX 3050 Laptop GPU**. If the requested graphics device fails to initialize or OpenGL selects the wrong GPU, the game retries once with system graphics and shows a warning. Select a working mode in Graphics to change the saved choice. Every change is local to the game. The switch starts a fresh OpenGL process and does not change desktop-wide GPU settings.

## Jump, fly and hover

| Action | Default input |
|---|---|
| Jump or push off a wall | Tap Space once |
| Double jump | Tap Space twice and release the second press quickly |
| Take off and climb | Tap Space, release it, then press and hold Space |
| Hover | Keep Space held and hold Left Ctrl |
| Steer or accelerate | Use WASD. Hold Shift for faster movement |
| Resume climbing | Release Left Ctrl while holding Space |
| Drop | Release Space, even while hovering |

The second press must begin within 320 ms of the first press. Holding that second press for 140 ms starts powered flight. Holding a single press or keyboard auto-repeat cannot trigger flight. A fresh double-tap and hold during a fall recovers flight. The same gestures work after remapping **Jump / Fly** and **Hover while flying** in Controls.

To reach the coffee table from the floor, take off beside it. When the height indicator passes 0.50 m, hold Left Ctrl, steer over the surface, then release Space. The readout measures foot height above the living-room floor. Standard climb speed is 0.56 m/s and sprint climb reaches 0.98 m/s.

Exploration never consumes fuel. In Survival, a full tank gives four seconds of normal ascent or hovering, enough for one floor-to-ceiling flight. Sprint ascent consumes fuel proportionally faster. Releasing thrust recharges an empty tank in five seconds. After running dry, wait for full power and double-tap and hold again. Solid shelves and ceilings block ascent. Move around obstructions or fly through an opening in a broken roof panel. The physical room ceiling is about 2.12 m above the living-room floor. The camera keeps its level horizon through jumps and follows sustained ascent and descent. In tight spaces the camera may temporarily hide the character to avoid obstructing the view.

## Menus and settings

Press **Esc** to pause, release the mouse and select a page. Click a row or navigate with the arrows and Enter. Esc returns to the main menu during setup or to play during a session. In Exploration, try **M** followed by **8** for the kitchen or **5** for the work desk.

**Controls & audio** lets you reassign 29 actions. Select a row and press the new key, middle mouse button or side button 4 or 5. An occupied key swaps assignments. Esc cancels capture. F1 resets all bindings when the menu is not listening for a key. The game always keeps Esc, F11, backquote, camera arrows, keypad travel, wheel zoom, and left and right click as fixed shortcuts. The primary and secondary attacks also have remappable keyboard bindings. Main menu navigation uses fixed keyboard controls while the menus are open.

**Graphics** offers 19 resolutions from 640 × 360 through 3840 × 2160, including 16:10, 4:3 and ultrawide. Click the left or right half of a row or use Left and Right to step through the choices. The room renders at the selected pixel dimensions on all quality presets. A window is sized to fit the usable desktop. In fullscreen or a manually resized window, the output fits the display with bars where needed to preserve aspect ratio. Menus and the HUD use the actual display area. The menu also controls detail level, vertical sync, lens blur, FPS display, sound, room lighting and NVG phosphor.

**Characters** opens directly with C. Use 1–8 or Left and Right for the class, then Up and Down, the wheel or the member list for a hero. Drag the model to rotate. Click an attack name to try its animation without damaging the apartment. Use the on-screen minus and plus controls or brackets for body size and minus and equals for hitbox size. H toggles the actual spherical collision envelope and a millimetre scale. The model stays framed for inspection. Space toggles a live flight pose. Enter or the large confirmation button applies the selection. Esc discards pending changes.

Body scale ranges from 50% to 200% in 10-point steps. The spherical hitbox multiplier ranges from 75% to 125% in five-point steps. Its diameter is 6.90 mm × body scale × hitbox multiplier. The sphere is anchored at the contact point. Wings, tails and horns can extend outside it. If growing would overlap nearby geometry, the game keeps the previous size and asks you to move into open space. Camera distance, jump height and stride adapt to body scale. Travel and respawn keep the new dimensions.

**Existing players** can keep their demo3.1 through demo3.8 preferences. Older profiles start with the standard Survival schedule and retain their saved records. The next save writes the version 6 configuration. A profile using the retired stag loads Cindercrest. Axle keeps slot 8 in demo3.7 and later profiles. Very old profiles move the former X secondary binding to Z when available and assign X to the ultimate. If another action already uses X or Left Ctrl, check Controls & audio for the alternate ultimate or hover binding.

The game saves phase durations, NVG phosphor, Survival records, mouse sensitivity, volume and mute, controls, GPU selection, display settings, model, size and hitbox to `$XDG_CONFIG_HOME/houserunner/demo3.conf` or `~/.config/houserunner/demo3.conf`. Command-line options take precedence on launch. Settings changes save the active choices. Current phase progress, Exploration lighting, camera zoom, room damage and location last only for the session.

## Playable characters

Hold **Q** or **left click** and release to fire a charged primary. Tap for the quick attack. **Z** or **right click** triggers the secondary. **X** uses the hero’s ultimate. Click the mouse wheel for the shared class trait. In the character browser the numbers select classes. The ID column below is for the command-line option `--character`.

### Kaiju · Titan surge

| ID | Hero | Primary | Secondary | Ultimate | Theme |
|---:|---|---|---|---|---|
| 1 | Cindercrest · crested titan | Plasma breath | Seismic stomp | Shockwave | Footprints in Basalt |
| 3 | Mireglass · venom mantis | Acid spit | Scythe cross | Venom bloom | The Hidden Blade |
| 4 | Kestrel · masked hunter | Ricochet | Blade orbit | Razor tempest | Bank Shot |
| 9 | Tidelock · reef guardian | Sonic ripple | Pincer slam | Tidal crash | Reef at High Water |
| 10 | Volta · storm moth | Chain bolt | Tesla cage | Storm front | Static Wings |

### Cthulhu Creature · Dread call

| ID | Hero | Primary | Secondary | Ultimate | Theme |
|---:|---|---|---|---|---|
| 7 | Vesper · spectral warden | Hex seal | Soul spiral | Eclipse | Lavender Veil |
| 19 | Orryx · abyssal squid | Ink bolt | Tentacle lash | Black tide | Midnight Trench |
| 20 | Helix · ancient nautilus | Pearl drill | Shell spiral | Maelstrom | Shell Staircase |
| 21 | Argus · many-eyed oracle | Eye ray | Gaze web | Thousand eyes | The Watchful Choir |

### Robot · Overclock

| ID | Hero | Primary | Secondary | Ultimate | Theme |
|---:|---|---|---|---|---|
| 2 | Relay · cybernetic marksman | Pulse burst | Scatter fan | Ion barrage | Burst Packet |
| 8 | Axle · wheel sentinel | Hub cannon | Wheel rush | Roadbreaker | Freewheel |
| 11 | Flux · magnetic drone | Rail needle | Polarity net | Magnetic storm | Pole Reversal |
| 12 | Suture · surgical automaton | Laser scalpel | Suture fan | Redline | Needlepoint |

### Fantasy Creature · Second sun

| ID | Hero | Primary | Secondary | Ultimate | Theme |
|---:|---|---|---|---|---|
| 5 | Solwing · sunfire drake | Flame cone | Wing gust | Solar flare | The Sky Opens |
| 13 | Ashplume · phoenix | Ember quill | Ash spiral | Rebirth | Second Sunrise |
| 14 | Trice · three-headed hound | Triple bite | Howl cone | Hellgate | Three at the Gate |
| 15 | Zephyr · winged horse | Star lance | Hoof gust | Skyfall | Past the Cloudline |

### War Marine · Bulwark

| ID | Hero | Primary | Secondary | Ultimate | Theme |
|---:|---|---|---|---|---|
| 6 | Quarry · excavation mech | Core drill | Pile driver | Fault line | Steel and Shale |
| 16 | Bastion · tracked tank | Siege shell | Canister | Rolling thunder | Treads at Dawn |
| 17 | Skimmer · missile hovercraft | Wake torpedo | Missile rack | Depth charges | Whitecaps |
| 18 | Osprey · tiltrotor gunship | Tracer burst | Rocket pods | Air strike | Spinning Horizon |

### Aliens · Veil

| ID | Hero | Primary | Secondary | Ultimate | Theme |
|---:|---|---|---|---|---|
| 22 | Spindle · quilled stalker | Spine volley | Barb spray | Briar field | Needle Rain |
| 23 | Auralis · void manta | Comet tail | Plasma wings | Aurora | The Space Between Tides |
| 24 | Prism · crystal tripod | Split beam | Refraction | Supernova | Scatterlight |
| 25 | Riftjaw · burrowing wyrm | Fang shot | Jaw crush | Rift cascade | Below the Tile |

### Ghost · Phase walk

| ID | Hero | Primary | Secondary | Ultimate | Theme |
|---:|---|---|---|---|---|
| 26 | Pall · hooded reaper | Soul hook | Scythe sweep | Last harvest | Quiet Harvest |
| 27 | Lucerna · lantern spirit | Wisp light | Lantern orbit | Blue vigil | Wick and Window |
| 28 | Hollow · headless knight | Spectral lance | Shield bash | Phantom charge | Rider Without a Shadow |
| 29 | Jinx · haunted jester | Razor cards | Jack cascade | Final encore | Joker at the Hinge |

### House Pet · Zoomies

| ID | Hero | Primary | Secondary | Ultimate | Theme |
|---:|---|---|---|---|---|
| 30 | Biscuit · welsh corgi | Bark burst | Fetch toss | Big yap | Short Legs, Long Way |
| 31 | Domino · tuxedo cat | Paw flick | Claw rake | Nine lives | White Gloves at Midnight |
| 32 | Taiga · siberian husky | Frost bark | Snow kick | Polar howl | Snowbound Sprint |
| 33 | Mochi · calico cat | Yarn shot | Tail whip | Yarn storm | One More Loop |

Try a series of charged drill strikes on the tabletop or a chain bolt between the glasses. In Exploration, T rebuilds the room and clears debris and delayed attacks. Damage persists when you switch models or travel. Permanent floor and perimeter geometry remain protected.

## Default controls

| Input | Action |
|---|---|
| WASD and Shift | Move and sprint |
| Mouse or arrows | Aim independently of the character |
| Wheel | Zoom between 24 and 96 mm at normal size |
| Space | Jump, double jump or hold the second press to fly |
| Left Ctrl | Hold altitude during flight |
| E | Toggle grip, then walk into a wall to climb |
| Q or left mouse | Hold, then release the primary attack |
| Z or right mouse | Secondary attack |
| X | Hero ultimate |
| Middle mouse | Class trait |
| C | Change character, size and collision |
| 1, 2, 3 | Exploration lighting presets. In Survival, 3 switches NVG phosphor |
| M | Apartment map. In Exploration, choose a pin, row, number 1–9 or Up and Down followed by Enter |
| Keypad 1–9 | Travel directly in Exploration |
| R and T | Respawn or restore the room in Exploration |
| H | Toggle HUD |
| F or F11 | Toggle fullscreen |
| Esc or P | Pause |
| F2 or backquote | Open the console |
| F3 and F4 | Show statistics or cycle graphics quality |
| F6 in the main menu’s Controls & audio page | Open Survival settings before a run |
| V, B, J | Toggle VSync, lens blur or sound |
| G at the title or while paused | Open the wildlife field guide. Press Tab to switch collections |
| K while paused | Quit. You can also click Quit |

If mouse capture is unavailable, tap the middle button to cast, drag with it to aim or use the arrows. The camera holds its takeoff height through ordinary jumps and keeps a world-up horizon on walls. The camera can move to avoid geometry or follow sustained height changes.

## Build and diagnostic commands

The executable targets x86-64 Linux with glibc 2.35+, libstdc++ with GLIBCXX_3.4.32 and CXXABI_1.3.9, SDL2 and desktop OpenGL 3.3 core. It was built with GCC 14 on Debian. Testing used SDL offscreen and Mesa software rendering. Physical Ubuntu display switching, sound output and RTX frame rates require a local check.

If libraries are missing, run the following commands.

    sudo apt update
    sudo apt install libsdl2-2.0-0 libgl1

For a local rebuild, install build-essential and run make. The launcher can rebuild automatically if the bundled executable is missing or incompatible.

    sudo apt install build-essential
    make clean
    make -j4
    ./run.sh

To open a specific screen or compare rendering presets, try these commands. On the command line, character 10 selects Volta.

    ./run.sh --help
    ./run.sh --play
    ./run.sh --setup --cycle 90,60,30
    ./run.sh --survival medium --seed 311
    ./run.sh --survival medium --cycle 90,60,30 --start-at 165 --phosphor green --capture night.ppm
    ./run.sh --guide 28 --clip 5
    ./run.sh --scare-guide
    ./run.sh --scare 10
    ./run.sh --roster --character 30
    ./run.sh --character 5 --flight-preview --show-hitbox
    ./run.sh --windowed --size 1600x900 --graphics
    ./run.sh --gpu nvidia --size 1920x1080 --quality balanced --benchmark 785

**Survival options.** Use `--setup` to open the sliders or `--survival easy|medium|hard` to start directly. `--cycle DAY,AFTERNOON,NIGHT` takes three comma-separated durations in seconds, each a multiple of 30 from 30 through 1200. For captures and benchmarks, `--start-at` sets the clock to a whole second from zero up to one second before the configured cycle ends. It skips earlier gameplay. The example captures green night vision 15 seconds into Night. See the [Survival notes](docs/Survival.md) for the headless `--balance` command and test reports.

**Display options.** Explicit terminal selections `--gpu nvidia` and `--gpu intel` are strict diagnostic modes. They stop if the actual renderer does not match. Options `--gpu auto` and `--gpu system` are also available. The `--play` flag starts Exploration. The executable sets its working directory to the extracted folder, so relative capture paths are resolved there.

The benchmark warms up for eight frames and then sweeps camera yaw. It requests swap interval zero and reports average FPS, mean frame time and the 95th percentile time for CPU submission plus swap. Driver stalls can affect the latter. Benchmark, test and capture runs use clean settings and leave your preferences alone.

Performance simplifies materials and meshes and skips temporal filtering, screen reflections, lens blur and screen-space occlusion. Balanced and High add temporal reprojection, bloom and richer materials. High retains finer geometry farther from the camera. Movement and full-resolution collision run at 120 Hz across all presets.

The optional tests below exercise the actual room, all character powers, menu and control changes, resizing, lighting, shader compilation and camera behavior. The automated OpenGL checks require an SDL2 build with offscreen support. Install Python 3 and NumPy for the asset tests. **make check** also runs settings migration, collision, flight, driver selection and a separate startup test that simulates a mismatched device and verifies restart recovery. The simulated device name only appears in the test executable. A single still image can be captured for debugging.

    ./run.sh --test --size 640x360
    ./run.sh --play --capture view.ppm --travel 2 --light 1 --no-hud
    make check
    make check-pacing
    make check-lighting
    make check-audio
    make check-soundtrack
    make check-prints
    make check-classes
    make check-map
    make check-durability
    make balance
    make patrol
    make check-navigation
    make trials
    make endurance
    make abi

## Console

Enter executes a line. Up and Down browse history. Esc returns to gameplay. The console accepts a fixed command vocabulary.

```text
help
director
director on
director off
fauna
fauna off
fauna on
fauna reset
guide 9
scare 10
phosphor
status
locations
goto coffee table
HRTravel 8
light theater
light nvg
HRLight 1
exposure -0.5
quality performance
fps on
sensitivity 0.5
music 40
sfx 80
scares 35
timescale 0.5
blast 0.18
HRBlast 180
respawn
repair
hud off
clear
resume
quit
```

The fauna command prints player health, the number defeated and nearby actors within 550 mm. Use fauna on, off or reset in Exploration to test live wildlife. The fauna reset command restores the room and population. Survival locks population changes. Guide numbers run from 1 through 40. Scare numbers run from 1 through 30.

The native blast command takes metres. The HRBlast alias takes millimetres. Both examples above use a 180 mm radius. HRHelp, HRStatus, HRExposure, HRRepair and HRHudMode also work.

## Source and assets

The gameplay and renderer are native C++17. The platform header declares the Linux ABI subset used to link the installed SDL2 and OpenGL runtime libraries. The src directory contains the runtime, and shaders contains GLSL 330 core programs. The main executable and all required textures, UI and mesh data are included. Fonts and their OFL notices are in fonts.

The room uses the latest HRM3 geometry, print UVs and fracture groups. UE YXZ millimetre coordinates are converted to right-handed XYZ metres. Full geometry has 3,768,084 triangles in 4,838 pieces. The 1,102 damageable assemblies and 16 protected floor and boundary assemblies share the same visibility and collision flags. The renderer uses per-piece frustum rejection, three distance tiers, indexed multi-draw batches and 33 instanced animated character rigs. A two-level bounding volume hierarchy accelerates movement, camera and blast queries.

Lighting combines baked direct visibility and ambient occlusion with floor and tabletop lightmaps, shader-based surface response, dynamic contact shadows and attack lights. Night vision is simulated. Baked shadows can remain after damage. Fracture is approximate. Pre-cut regions disappear, unsupported groups can fall away, and lightweight box debris is cosmetic and expires after 12 seconds. Level transitions can change distant silhouettes. Thin items and close camera angles may show clipping.

The optional tools directory contains self-contained creature and sound workflows plus a separate legacy apartment pipeline. Regenerating the apartment requires the earlier HRM3 Art directory, the earlier room texture inputs, Embree 4, OpenMP, Python, NumPy and Pillow. These inputs and tools are unnecessary for a game rebuild. From this directory, with ART pointing to the source Art folder and TEXTURES to the earlier game assets folder, the conversion commands are as follows.

```sh
g++ -std=c++17 -O3 -fopenmp tools/bake.cpp -l:libembree4.so.4 -o bake
./bake "$ART/Apartment.hrm" assets/shade.bin assets/desks.rgba
python3 tools/prepare.py "$ART" "$TEXTURES"
```

The package contains a detailed reconstruction and selected photo textures of a private home. Consider that before distributing copies.
