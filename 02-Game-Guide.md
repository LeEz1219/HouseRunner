# HouseRunner v0.9.0 • Player guide

[Windows UE5 Rebuild](README.md) · [Launch and build](06-Build-TheGame-.md) · [Source project](UE5/README.md) · [Quick controls](UE5/PLAYER_GUIDE.md) · [Windows checks](UE5/VERIFICATION.md)

You are a few millimetres tall. A coffee table is a cliff, a housefly can dive on you from above and the table itself can give way under your feet. **Exploration** gives you a room to dismantle and rebuild. **Survival** asks how many times you can see the sun come up.

**Before you press Play** · The apartment contains lingerie and pin-up art. Both modes feature sudden full-screen creatures, flashes and sharp sounds. Set **Controls & audio → Jump scares** to 0% to silence the stingers. Visual scares still appear. They deal zero damage. A live opponent can still hit you during one.

[First run](#your-first-run) · [Controls](#controls) · [Movement](#movement) · [Survival](#survival) · [Combat](#combat) · [Class skills](#class-skills) · [All 33 heroes](#all-33-heroes) · [Hunting](#how-to-lose-a-hunter) · [All 40 monsters](#all-40-monsters) · [Jump scares](#jump-scares) · [Settings](#settings) · [Console](#console) · [Troubleshooting](#troubleshooting)

## Your first run

Extract the whole [Win64 Development package](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.9.0) to a writable folder. Run **HouseRunner.exe** beside **Engine** and **HouseRunner**. Leave the files in `HouseRunner/Content/RunnerData` together. For a temporary 1920 × 1200 window, use **Play-1920x1200.cmd** instead. A new profile starts on **Balanced**. On a 4 GB graphics card choose **Graphics → Detail preset → Performance** before starting.

[![The coffee table between the plant cart, the sofa and the tall rack](docs/ue5/apartment.png)](docs/ue5/apartment.png)

*The living room from above. Use the plant cart at the left of the sofa to get your bearings. This is a [reduced-setting editor view](UE5/VERIFICATION.md#screenshot-provenance). Your camera follows a much smaller traveller.*

1. On the title screen, use **Left / Right** to cycle heroes. Choose **Cindercrest** for a straightforward beam and a blast that reaches behind you. Use **Up / Down** and **Enter** to open **Exploration**.
2. Find the coffee table with **M**, then **2**. Look down and tap **X** twice from the same place. The first Shockwave takes a fresh breakable section to half integrity. If both casts catch it, the second can drop you through. **T** rebuilds the room and returns you to the current landmark.
3. Jump off an edge. Tap **Space**, release, immediately press it again and **keep holding**. When you are above the table, hold **Left Ctrl** as well. Steer with **WASD** and release Space over a solid patch. Every hero can fly, even the tank.
4. Press **C**. Select **4 → Solwing** and **Enter**. Click the wheel to try **Second sun**. On a trackpad, set a keyboard key for **Class trait** in **Controls & audio** first.
5. Use **Esc → Backspace** to end that session. Open **Survival**, press **F1** for the standard clock and choose **Easy**. During the opening respite, identify two possible exits and a landing place. Leave one piece of cover intact.
6. Spend a fully charged shot on the first clean target, then try a second. On Easy, two full hits usually settle a fresh fight. If a red attack warning appears, move across the attack line first. After a kill you have a full jet tank again. Use it to change position.

For installation or launch problems see [Build and run](06-Build-TheGame-.md). This guide uses the default bindings. The symbols at the bottom of the screen follow your saved controls.

**Try the same crossing twice.** In Exploration fly from the coffee table toward the plant cart. Release Space, land beside a solid face, then toggle **E** and walk into it. Look back at the table. Press **R** to return to your landmark. Break a section away from the landing and press **R** again. The hole stays. **T** brings the support back as well. In Survival you have to find your own way back. Neither key will rescue you.

## Controls

| While playing | Default input |
|---|---|
| Move, run | **W A S D**, hold **Left Shift** to sprint |
| Look, zoom | Mouse or arrow keys, scroll the wheel |
| Jump or push off a wall | **Space** |
| Double jump | Tap **Space** twice quickly |
| Climb under power | Tap **Space**, then hold the second press |
| Hover, rise, drop | Add **Left Ctrl** to hover, release Ctrl to rise, release Space to drop |
| Toggle wall grip | **E** |
| Primary, charged primary | Tap left click or **Q**, or hold and release |
| Secondary, ultimate, class trait | Right click or **Z**, **X**, middle click |
| Choose a hero, inspect size | **C** |
| Map, hide or restore HUD | **M**, **H** |
| Bright, Theater, night vision | **1 / 2 / 3** in Exploration. **3** switches phosphor in Survival |
| Return to current landmark, repair apartment | **R**, **T** in Exploration |
| Travel directly | Keypad **1–9** in Exploration |
| Pause | **Esc** or **P** |
| Fullscreen, timing display, cycle detail | **F** or **F11**, **F3**, **F4** |
| Vertical sync, lens blur, mute all audio | **V**, **B**, **J** |
| Command console | **F2** or the backquote key |

**Menu shortcuts.** Use arrows and Enter or click a row. From title or pause, **G** opens the Field guide. From pause, **Tab** opens Characters, **Backspace** ends the run and **K** quits the game. **Esc** backs out. On compact keyboards, use the laptop's function-key modifier if your first press adjusts brightness or sound. There is a mouse route to the setup controls too.

**Pause before changing settings.** A map, menu or console stops the simulation, including enemy attacks, fuel recovery and the scare clock. Leaving play also clears a held charge and the flight gesture. After unpausing, start a fresh charge or tap-and-hold again. During play you can press early. Hold primary through its recovery to begin the next charge at once, or press secondary just before it is ready. Music can continue while the simulation is paused.

**If the game loses focus**, look for the pause screen when you return. Resume and start the gesture again. If you are running in Unreal Editor, click the viewport first. Use **P** to pause there and **Shift+F1** to release the pointer. The editor can take **Esc** for itself.

## Movement

### Taking off in a tight spot

The second Space press must **start within 0.32 seconds** of the first. Hold that second press for **0.14 seconds** to engage thrust. Release it sooner for a double jump. Holding Space once or relying on keyboard repeat will leave you on the ground. A fresh double tap and hold can catch a fall.

- **Rise beside the furniture.** The jet pushes straight up even if you start on a wall. A shelf above your head stops the climb. Sidestep until there is open air and watch the height readout. It measures your feet above the living-room floor. Above **0.50 m**, you can usually cross the coffee tabletop.
- **Save the landing.** Hold Ctrl while Space stays down. The camera keeps a level horizon. It may move closer or hide your model to see around a solid surface. Releasing Space stops thrust. Check what is underneath first.
- **Climb a face.** Toggle grip with **E** before walking into a wall. Steer along it, jump away or toggle grip off. Flight disengages grip. A Ghost in Phase walk cannot grip or make ordinary jumps.
- **Watch the tank.** In Survival, normal ascent or hover uses a full tank in 4 seconds. Sprint ascent spends it in about 2.29 seconds. Normal and sprint climb top out around 0.56 and 0.98 metres per second. Sprinting horizontally while hovering keeps the regular hover fuel cost.
- **Leave a little in reserve.** Without thrust you recharge, taking five seconds from empty at the base rate. At zero, the jet locks until full. A kill or Second sun can restore the tank immediately. Trigger a fresh double tap after a lockout. Exploration has unlimited fuel.

### Finding the nine landmarks

In Exploration the little map stays north-up. The colored arrow tracks you and your camera heading. Use the one-metre scale to plan a crossing. At lower resolutions the numbers can turn into dots. **M** opens the large map. In Exploration click a pin, choose its number or move the selector and press Enter. In Survival the map is for orientation only.

| Pin | Landmark | What to practice |
|---|---|---|
| 1 | Living room | A long flight across open space. Scan above you for a flier. |
| 2 | Coffee table | First landing, first fracture, first emergency takeoff. |
| 3 | Sofa passage | Turning in tight cover and backing out without a clear view overhead. |
| 4 | Plant cart | Climbing a vertical face and finding a ledge that breaks line of sight. |
| 5 | Work desk | Hovering above an edge. Look for a jumping spider before landing. |
| 6 | TV console | Moving sideways across silk and sting attacks. |
| 7 | Espresso bar | Dodging a fast flyby and a ground attack at different heights. |
| 8 | Kitchen | Crossing a doorway, then reversing to avoid an intercept. |
| 9 | Pantry | Picking one threat before entering a confined space. |

In Exploration, **R** returns you to your current travel destination. Travel preserves room damage. **T** repairs the room, resets its population and clears pending blasts and debris. Emergency travel and repairs are disabled in Survival. Returning to the title ends a run. There is no checkpoint to reload.

## Survival

### Choose the clock before the difficulty

Open **Survival** from the main menu. You can also open **Controls & audio** at the title and press **F6**. For a record attempt, use **F1** or **Reset**. To try a quick night, set all three sliders to 30 seconds first.

![Survival setup with the three phase sliders and difficulty choices](docs/Survival.jpg)

*Survival setup in v0.2.0. In the UE5 Rebuild use **Tab** to reach the three clock rows.*

| Phase | Standard | What changes |
|---|---|---|
| Day | 5 minutes | Bright light gradually warms and darkens. At first, sight reaches about 36% farther and hearing about 36% less far than in Theater light. |
| Afternoon | 3 minutes | Steady Theater light, with normal sight and hearing. Plan a quiet route before Night. |
| Night | 2 minutes | Automatic night vision. Sight drops to 68% of normal range, hearing reaches 155% and searches come more often. Use **3** to switch green and white phosphor. Both give the same enemy senses. |

- Each slider ranges from **00:30 to 20:00** in 30-second steps. Drag it, click minus or plus, or scroll over it. The shortest complete cycle takes 90 seconds, the longest an hour.
- **Tab** moves between difficulty and time controls. Use Up and Down for a row, Left and Right to change its value and Enter on a slider to return to difficulty. With a difficulty highlighted, Left and Right change the night-vision tint.
- Clicking a difficulty, pressing Enter on it, or pressing **1**, **2** or **3** on this screen starts a fresh Easy, Medium or Hard game immediately. Settings carry forward to subsequent attempts. The clock stays fixed during a run.
- **Personal bests** count whole seconds on defeat, separately for each difficulty. Use the 5 / 3 / 2 split, normal speed, 100% body size and 100% hitbox. A different clock shows **Records off**. Custom play or an ability used with a different body or hitbox makes the run **UNRANKED** even if you switch back immediately. You can preview changes and undo them while paused.

**Watch the roof countdown.** Flyers can follow a breach, even at the kitchen edge. If a gap is too narrow or your perch is unreachable, the HUD shows the seconds left, including while hovering. Return within reach to pause the countdown. Ten seconds out of reach across the whole run ends record eligibility. You can keep playing.

**If you see BEST NOT SAVED**, stay on the results screen while the game retries every two seconds. Restore access to your settings folder before quitting. The game makes a final attempt on exit. When a profile returns, the game keeps the higher time for each difficulty.

### Surviving a full day

You begin with **100 health points (HP)** and usually start on the coffee table. The aim is to reach as many dawns as possible. The number of enemies can fall during a run, then rise again.

| Difficulty | Starting opponents | Each starts at | HP per kill | HP at dawn | Full hits to defeat one, tap / charged / secondary / ultimate |
|---|---:|---:|---:|---:|---|
| Easy | 10 | 120 HP | 1 | 20 | 6 / 2 / 4 / 1 |
| Medium | 25 | 160 HP | 1 | 15 | 8 / 3 / 6 / 2 |
| Hard | 40 | 200 HP | 0 | 15 | 10 / 4 / 7 / 2 |

Those hit counts assume a fresh, unboosted fight, full damage and no enemy healing. All nine territories have residents. Easy and Medium choose different subsets each run with no duplicate species at the start. Hard includes all 40.

**The opening.** On the standard clock you get 30 seconds of protection. Later dawns give 35 seconds. Protection never lasts longer than 30% of the Day slider. A 30-second day gives only nine seconds. First-day attack strength builds from 40% of normal over the shorter of four minutes and 80% of Day.

**Between dawns.** Resting alone restores no health. Kill healing, two healing traits and dawn are your recovery tools. Every kill, even on Hard, refreshes the three attacks, class trait and jet. A distant defeated creature can return to its nest during a scheduled search when its home is outside your view or behind cover. Your kill count can exceed the initial population.

**At dawn.** Pursuit breaks off, the health reward applies and the shared healing allowance resets. Fallen members reappear at nests you cannot see. The rest wait until you look away or move off. Wounded survivors keep their current HP. Damage to the apartment, your kill count and normal ability timers carry over. Enemy attacks grow stronger and searches tighten over successive dawns. Every third completed day raises the enemy HP ceiling by about 5% until the cap. Check the live HP bar before repeating yesterday's combo.

**Defeat.** Read the killer, last attack, completed days, time in the final day and kills. Two days plus 01:30 on the standard clock is 21 minutes 30 seconds. **Try again** keeps the difficulty and schedule with a fresh encounter. Esc returns to the title. The card ignores Enter, Space and clicks for its first 0.6 seconds, so a last jump or shot cannot skip it.

## Combat

### Reading the screen and listening for danger

| Cue | What it means | What to do |
|---|---|---|
| Upper left | Health, jet, current place, and slow or critical status | At 30 HP or less, look for a safe exit or a heal. **FILL** means the jet is locked while recharging. |
| Upper right | Day, phase countdown, difficulty, active wildlife and kills | The countdown ends at the next lighting change. Dawn follows Night. |
| Center aiming circle | A primary charge fills the outer arc | Release at full charge for triple tap damage. |
| Target panel | Current / maximum HP, behavior, strike or recovery | Move across a red windup. Blue recovery is a chance to counter. Check smaller bars for the next opponent. |
| **CHASED** | A close, unobstructed opponent is pursuing, striking or recovering | Step behind cover, move off your last line and look for another route. |
| **SURROUNDED** | Nearby threats approach from substantially different directions | A body-centered blast, shield or vertical escape can be safer than aiming at one target. |
| Four skill icons | Your bindings, charge and remaining cooldowns | The class ring turns green during the active effect. The heal readout shows how much of today's allowance is left. |
| Integrity percentage | A breakable section took damage | A red or low-health foothold can disappear with your next attack. |

The opening fanfare can cut short if danger reaches you. Calm music alternates 16 bars of room music with eight bars from your hero. A single doorway full of attackers can still sound like one chase. A more urgent arrangement warns about threats on different bearings. The danger cue can linger briefly while line of sight breaks.

### Making a cast count

| Action | Default | Full damage | Standard Survival cooldown |
|---|---|---:|---:|
| Quick primary | Tap left click or Q | 20 | 0.10 s |
| Charged primary | Hold the same button until full and release | 60 | 0.10 s after release |
| Secondary | Right click or Z | 30 | 1 s |
| Ultimate | X | 120 | 20 s |
| Trait | Middle click | Class-specific | 16–24 s |

**Aim for the center.** A partly filled charge can enlarge an attack, but the big damage jump requires a full charge. A glancing splash can deal only 40% at the outer edge. A spray, spiral or barrage can hit several enemies. On one enemy a stronger contact can improve a graze from the same cast, up to that cast's normal full hit. Nine projectiles do not mean nine full hits. Solid obstacles can block a shot. Delayed waves can continue after you move or change character.

**Use cover between hits.** A delayed pulse checks the wall when it lands. Break that wall first and the next pulse can get through. Volta’s Chain bolt can jump to another visible object. An intact wall blocks the jump. A fresh secondary consumes any waiting secondary input, and activating Veil cancels a waiting shot.

**Decide whether to dodge or interrupt.** A hit dealing at least 60 actual damage can interrupt a committed strike if the target can still stagger. After flinching, it resists another stagger for about 1.5 seconds. A grazing charge may fall short. Make sideways movement your default defense.

**Plan for the reset.** On Medium, a full ultimate plus a charged primary totals 180 against 160 HP. On Hard, the same pair leaves a fresh target at 20 HP. Add one direct tap. If the target has healed or a shot grazed, read the bar first. Killing a weakened opponent with your secondary can instantly bring back a spent ultimate. Firing a secondary or ultimate cancels a held primary.

### Breaking the apartment

A fresh destructible section has **240 integrity**. Twelve taps, four full charges, eight secondaries or two ultimates can break the same section. Small props share integrity across pieces. Larger ones break in patches. A single cast can reach several patches, with at most one damage application per patch. Taking out all supports can bring down a prop early.

A hole can open a new route for you and a hunter. Broken objects stay broken through travel, a hero swap and dawn. Outer boundaries and permanent floors stay solid. If the table is your escape route, fire away from your feet.

**Watch the support, then the pieces.** A hanging glass can break while its rack stays up. Remove the support and the glass can come down with it. In the UE5 apartment the loose pieces tumble against the room. You can move through them. They clear within 12 seconds of play and pausing stops their clock. Waiting for them to clear will never rebuild the rack. In Exploration use **T** for that. See [destruction and repair](UE5/Physics.md#destruction-and-repair).

*OpenGL in v0.2.0* · In this build some pieces simply vanish, cosmetic debris clears after about 12 seconds and a baked shadow can outlive the object.

## Class skills

**All 33 heroes and all four skills are available from the start.** There is no XP, point spending, branching skill tree or permanent upgrade ladder. Choose a class for the fourth skill and a hero within it for three attack patterns. You can switch during a run.

![Biscuit in Characters, with classes to the left and ability cards to the right](docs/Biscuit.jpg)

*Characters in v0.2.0. In the Unreal portrait, **H** draws a circle over the model. Compare that circle with the ruler before trying to squeeze through a gap.*

1. Press **C**. Use **1–8** or Left and Right to choose a class. Move Up and Down, scroll or click a name to select a hero.
2. Drag the model to turn it. Space toggles flight preview. Click a skill card to preview its motion and sound. Page Up and Page Down browse the 12 sound examples. Click the center of the sound strip to replay one.
3. Press **H** to see the contact sphere and ruler. Brackets change body size from 50% to 200% in steps of 10. Minus and equals adjust the hitbox from 75% to 125% in steps of 5. The reset button returns both to 100%.
4. Press **Enter** or the large confirmation button to equip. Esc discards a pending choice. If you cannot grow in a tight space, move clear first. Trying a move in the browser never attacks the room.

At the default settings the hitbox measures **6.90 mm** across. Multiply that by both controls as fractions. A 150% hero with an 80% hitbox measures 8.28 mm across. Wings, tails and horns can stick out. Body size changes the camera, jump and some attack dimensions. Changing the box alone changes clearance. Smaller heroes still travel across the room at the same flight speed.

| Class key | Class and trait | Active / reuse | Best moment to use it |
|---|---|---|---|
| 1 | Kaiju · **Titan surge** | 6 / 18 s | Before a cluster enters range. Attacks widen and reach 45% farther, with 50% more monster damage. A full ultimate can deal 180. The monster bonus does not reduce furniture integrity faster. |
| 2 | Cthulhu Creature · **Dread call** | 4 / 21 s | When several nearby enemies have a clear line to you. Daze them and recover up to 10 HP each. The radius is 32 cm at normal body size, scaling with size. Walls block it. |
| 3 | Robot · **Overclock** | 7 / 20 s | Just after spending the ultimate or jet. Charge twice as fast. Weapons and passive jet refill run at triple speed. The trait's own timer stays normal. |
| 4 | Fantasy Creature · **Second sun** | 8 / 24 s | When you need a healing escape. Restore up to 35 HP, refill the jet and fly or hover without spending fuel. |
| 5 | War Marine · **Bulwark** | 5 / 20 s | Just before a sting or lunge. Incoming hits are absorbed while you reposition or attack. Plan where to be when the shield ends. |
| 6 | Aliens · **Veil** | 7 / 19 s | To break pursuit, clear tracking clues and move unseen and silently. Change direction during the effect. Firing an attack ends it. |
| 7 | Ghost · **Phase walk** | 4 / 16 s | To cross a blocked path while protected. Walk through interior solids and enemies. Aim for open space before expiry or you can be returned to a clear spot. The outer shell remains solid. |
| 8 | House Pet · **Zoomies** | 8 / 18 s | To escape a slow, double ground movement speed and jump higher. It also clears renewed slows during the effect. Jet speed stays normal. |

**The timer begins when you activate a trait.** Press the wheel once. You can use other skills while it runs. A kill makes the trait ready again even while the old effect is active. Changing heroes ends the active benefit and keeps the remaining cooldown. Exploration removes cooldowns.

**Dread call and Second sun share 35 HP per day in Survival.** At 92 HP, using Dread call on two targets spends only eight of that allowance. After taking another hit you can still heal up to 27. The **AT DAWN** message means you can still stun or fly but have no healing left from class skills. Swapping classes and scoring kills preserve that limit. The separate dawn and kill rewards do not spend the pool.

## All 33 heroes

The class numbers above are the keys in Characters. The hero numbers below are the IDs for the optional `--character` launch setting. Times are approximate seconds to fully charge a primary without Overclock. Each entry pairs the move's name with its aiming pattern. **Rebirth** and **Nine lives** are attacks. Neither grants an extra life.

### 1 · Kaiju

| Hero | Primary and charge time | Secondary | Ultimate |
|---|---|---|---|
| 01 **Cindercrest** · crested titan | Plasma breath (1.05 s) · Focus a plasma beam on the reticle. | Seismic stomp · Send a double ripple out from your feet. | Shockwave · Shatter a sphere around you. |
| 03 **Mireglass** · venom mantis | Acid spit (0.85 s) · Corrode the impact area in four pulses. | Scythe cross · Cross two sweeping scythes in front of you. | Venom bloom · Open five petals of venom around you. |
| 04 **Kestrel** · masked hunter | Ricochet (0.65 s) · Bank your shot off nearby surfaces. | Blade orbit · Sweep a blade around your body. | Razor tempest · Unfurl a rotating ring of blades. |
| 09 **Tidelock** · reef guardian | Sonic ripple (0.86 s) · Send three sonic waves from the target. | Pincer slam · Crush a point between closing pincers. | Tidal crash · Send a broad wall of water ahead. |
| 10 **Volta** · storm moth | Chain bolt (0.73 s) · Arc between visible nearby objects. | Tesla cage · Raise an electrified octagonal cage. | Storm front · Fork lightning into a forward fan. |

### 2 · Cthulhu Creature

| Hero | Primary and charge time | Secondary | Ultimate |
|---|---|---|---|
| 07 **Vesper** · spectral warden | Hex seal (0.97 s) · Mark a target for a delayed rupture. | Soul spiral · Unwind a spiral of shadow. | Eclipse · Close a ring of darkness on your enemies. |
| 19 **Orryx** · abyssal squid | Ink bolt (1.06 s) · Leave a slowly expanding blot of ink. | Tentacle lash · Whip two tentacles across your path. | Black tide · Extend a comb of writhing tentacles. |
| 20 **Helix** · ancient nautilus | Pearl drill (1.16 s) · Drill into the impact point in three steps. | Shell spiral · Wind a spiral inward like a shell. | Maelstrom · Draw a spiral of foam around you. |
| 21 **Argus** · many-eyed oracle | Eye ray (0.93 s) · Converge three eyes on the target. | Gaze web · Cast a radiating web of sight lines. | Thousand eyes · Focus a circle of twelve eyes. |

### 3 · Robot

| Hero | Primary and charge time | Secondary | Ultimate |
|---|---|---|---|
| 02 **Relay** · cybernetic marksman | Pulse burst (0.72 s) · Fire a timed burst downrange. | Scatter fan · Spread nine tracers across a wide arc. | Ion barrage · Launch a frontal barrage of ion bolts. |
| 08 **Axle** · wheel sentinel | Hub cannon (0.80 s) · Launch a spinning shell that bursts into spokes. | Wheel rush · Roll a widening wheel of force forward. | Roadbreaker · Lay twin tracks of rippling shock. |
| 11 **Flux** · magnetic drone | Rail needle (0.74 s) · Fire a narrow magnetic dart along parallel rails. | Polarity net · Link the corners of a charged square. | Magnetic storm · Magnetize two opposing banks of targets. |
| 12 **Suture** · surgical automaton | Laser scalpel (0.90 s) · Cut a vertical line through the target. | Suture fan · Stitch a zigzag across the ground. | Redline · Draw a cross with four bright cuts. |

### 4 · Fantasy Creature

| Hero | Primary and charge time | Secondary | Ultimate |
|---|---|---|---|
| 05 **Solwing** · sunfire drake | Flame cone (1.16 s) · Breathe fire in a widening cone. | Wing gust · Sweep the area ahead with a wingbeat. | Solar flare · Scatter eight solar prominences. |
| 13 **Ashplume** · phoenix | Ember quill (0.82 s) · Fire an ember that sheds burning feathers. | Ash spiral · Sweep ashes outward in twin spirals. | Rebirth · Raise a crown of ten fiery plumes. |
| 14 **Trice** · three-headed hound | Triple bite (1.08 s) · Snap three sets of jaws in quick succession. | Howl cone · Howl in three widening rows. | Hellgate · Open three gates in a frontal arc. |
| 15 **Zephyr** · winged horse | Star lance (0.86 s) · Drive a lance into a five-pointed star. | Hoof gust · Release two staggered pairs of hoofprints. | Skyfall · Rain stars onto a field ahead. |

### 5 · War Marine

| Hero | Primary and charge time | Secondary | Ultimate |
|---|---|---|---|
| 06 **Quarry** · excavation mech | Core drill (1.20 s) · Bore through successive layers. | Pile driver · Drive both fists into the ground. | Fault line · Split the ground in a straight line. |
| 16 **Bastion** · tracked tank | Siege shell (1.22 s) · Lob a slow, heavy shell for a wide blast. | Canister · Fire a close-range cloud of shrapnel. | Rolling thunder · Blast three fields along the hull axis. |
| 17 **Skimmer** · missile hovercraft | Wake torpedo (0.88 s) · Send a torpedo with two trailing wakes. | Missile rack · Alternate missiles from port and starboard. | Depth charges · Drop a ring of six depth charges. |
| 18 **Osprey** · tiltrotor gunship | Tracer burst (0.68 s) · Sweep machine-gun fire from two hardpoints. | Rocket pods · Bracket the reticle with four rockets. | Air strike · Strafe a wide strip across the reticle. |

### 6 · Aliens

| Hero | Primary and charge time | Secondary | Ultimate |
|---|---|---|---|
| 22 **Spindle** · quilled stalker | Spine volley (0.70 s) · Fan barbs out horizontally from your aim. | Barb spray · Fire a hedgehog of spikes in all directions. | Briar field · Raise two staggered rows of thorns. |
| 23 **Auralis** · void manta | Comet tail (0.82 s) · Sear a trail leading back from the impact. | Plasma wings · Sweep two plasma wings out to the sides. | Aurora · Spread ribbons of plasma across both wings. |
| 24 **Prism** · crystal tripod | Split beam (1.02 s) · Split one beam in three at the contact point. | Refraction · Refract six rays around your line of sight. | Supernova · Explode into a six-pointed crystal star. |
| 25 **Riftjaw** · burrowing wyrm | Fang shot (1.15 s) · Fire a pair of piercing fangs. | Jaw crush · Clamp your jaws around a point ahead. | Rift cascade · Tear open a chain of alternating rifts. |

### 7 · Ghost

| Hero | Primary and charge time | Secondary | Ultimate |
|---|---|---|---|
| 26 **Pall** · hooded reaper | Soul hook (0.95 s) · Send a hooked blade out and back. | Scythe sweep · Reap a broad crescent in front of you. | Last harvest · Carve a semicircle of spectral scythes. |
| 27 **Lucerna** · lantern spirit | Wisp light (0.84 s) · Release three wisps that bloom in sequence. | Lantern orbit · Sweep two lanterns around a glowing circle. | Blue vigil · Light seven lanterns in a protective ring. |
| 28 **Hollow** · headless knight | Spectral lance (1.06 s) · Pierce a narrow lane with a spectral spear. | Shield bash · Slam a shield into the space ahead. | Phantom charge · Ride a lance of light straight ahead. |
| 29 **Jinx** · haunted jester | Razor cards (0.76 s) · Deal three cards in a rising fan. | Jack cascade · Bounce a line of jacks down the floor. | Final encore · Burst into four pairs of dancing stars. |

### 8 · House Pet

| Hero | Primary and charge time | Secondary | Ultimate |
|---|---|---|---|
| 30 **Biscuit** · welsh corgi | Bark burst (0.68 s) · Bark in short, expanding sound waves. | Fetch toss · Throw a ball that bounces twice. | Big yap · Project a deep cone of sound. |
| 31 **Domino** · tuxedo cat | Paw flick (0.74 s) · Flick a pawprint at close range. | Claw rake · Rake three parallel lines across the target. | Nine lives · Stamp a grid of nine pawprints. |
| 32 **Taiga** · siberian husky | Frost bark (0.97 s) · Breathe a short blast of freezing shards. | Snow kick · Kick an arc of snow apart underfoot. | Polar howl · Scatter shards in a six-armed snowflake. |
| 33 **Mochi** · calico cat | Yarn shot (0.79 s) · Unspool a yarn ball that tangles on impact. | Tail whip · Whip your tail in an expanding circle. | Yarn storm · Unravel a looping ring of yarn. |

**Picking by shape.** For a retreat through a narrow lane, turn back with Hollow or Quarry. To hit pursuers on several sides, try Cindercrest or Spindle. To finish one stubborn target while learning the controls, try Relay and fire straight down the lane. To practice a flight escape, use Solwing and hold Second sun in reserve. [The art gallery](03-Character-Art-Gallery.md) shows the complete roster.

## How to lose a hunter

A monster that has seen you can pursue you. One following noise or an approximate location can search a place you have already left. Use that difference.

1. **Break sight first.** Duck behind a solid object. Sprinting in a straight line can put you in a flanker’s path. Remember that an opening you made in the furniture now works both ways.
2. **Change course after cover.** Return along a different edge or change height. The Director can report movement outside a hunter’s own hearing and sight. One investigator can check the reported area while others test an intercept or flank. None of that guarantees a hit.
3. **Go quiet for a moment.** Ground movement can leave a trail. Flying avoids fresh ground traces but movement can still prompt a report. Shooting draws attention to the shot and impact. Charging can attract moths. Standing still stops new movement reports, though quiet periods can still send investigators to a previous clue.
4. **Check a second exit.** A mouse can hop over a low edge, a climber can follow furniture and a flier can route through a doorway. Treat a quiet shelf as a temporary refuge. A fallen creature's death cry can bring nearby help.
5. **Use the lull.** When an encounter gets intense, the Director can send some support home. A monster that already sees you can finish an attack. Watch the swing before you cross.

To see this in Survival, press **F2**, type `director on`, press Enter and then Esc. **GRACE** is opening protection, **ROAM** is the quieter stage, **SEARCH** means an investigation, **PURSUIT** means engagement and **RELIEF** means support has eased off. The menace percentage estimates pressure. It sometimes stays high after a close call. **RELIEF** can begin around 76% and ends only after a minimum pause and a drop to 26% or below. The display gives counts without enemy positions. Use `director off` to hide it. [How hunting works](04-GameAI-Deep-Dive.md) goes deeper into the rules.

A wall grip can buy time. A stalled hunter can try another route or call for help. Dropping straight into its reach lets it pursue you again, even after a short fall.

## All 40 monsters

Use **G** from the title or while paused. Choose a name, scroll or use Up and Down. Page Up and Page Down switch between the two sets of 20. Drag a specimen or use Left and Right to rotate it. Keys **1–6** select Rest, Patrol, Alert, Chase, Attack and Hurt. Space cycles clips. Use **5** to study the preparation before a strike.

![Field guide showing a monster, six animation choices and counterplay](docs/Field-guide.jpg)

*Field guide in v0.2.0. In the UE5 guide compare **3** (Alert) with **5** (Attack). The first sound you hear in the room need not be the start of a strike.*

The ID matches the Field guide. **Pin** is a starting territory, never a guarantee that the animal is still there. **Windup** runs from commitment to the first strike. **Base** is the damage printed in the Field guide. Survival scales that number by difficulty, time and day, with a ceiling of 42 per strike. For example, an ant's 9 becomes about 17 on Medium late on Day 1.

**Movement key** · Wall climbers can follow a continuous face up to 80 cm in a climb. A leap clears a smaller ledge, up to 10.5 cm for crickets and fleas and 6.5 cm for the small vertebrate jumpers. Walkers can handle small steps up to 4.5 cm. Fliers can attack from above. Those are movement limits, separate from attack reach.

| ID and opponent | Pin · movement | Attack · base · windup | Tell and counter |
|---|---|---|---|
| 01 **Carpenter ant** | 2 · wall | Mandible bite · 9 · 0.26 s | Follows a winding food trail. A loud shot draws it straight to the source. Cross its trail quietly or get above the tabletop. |
| 02 **German cockroach** | 8 · wall | Rush bite · 11 · 0.21 s | Scatters from bright light before darting in from one side. In bright light, aim for the turn after its first dash. |
| 03 **Silverfish** | 6 · wall | Tail lash · 8 · 0.28 s | Weaves left and right in the shadows. Avoids long chases in bright light. Back away from its sideways rush in daylight. |
| 04 **Earwig** | 4 · walk | Forceps pinch · 14 · 0.34 s | Circles behind its target, then turns its tail toward the strike. Step away as the pincers turn toward you. |
| 05 **House centipede** | 3 · wall | Venom bite · 16 · 0.27 s | Accelerates along the last direction of travel and cuts across your path. Change direction after it builds speed. Its bite slows you briefly. |
| 06 **Pill bug** | 4 · walk | Armored ram · 13 · 0.48 s | Stops to brace, then rolls straight ahead. Its shell rocks before the charge. Dodge sideways and strike while it recovers. |
| 07 **Carpet beetle** | 3 · walk | Shell bash · 10 · 0.31 s | Pauses between short, quick bursts. Turns slowly once a burst starts. Keep moving across its path. Aim for the pause. |
| 08 **House cricket** | 1 · leap | Spring kick · 13 · 0.36 s | Closes the gap in a series of hops, then springs at the last position. Move off its line during the crouch before a kick. |
| 09 **Jumping spider** | 5 · wall | Pounce · 17 · 0.40 s | Watches from cover, freezes to aim and leaps at a moving target. Break line of sight or sidestep once the leap starts. |
| 10 **Cellar spider** | 6 · wall | Silk cast · 10 · 0.55 s | Waits on silk for vibrations and casts a slowing thread from a distance. Stop moving near its web and dodge the cast sideways. |
| 11 **Cobweb spider** | 9 · wall | Snare bite · 15 · 0.37 s | Guards a small web and charges intruders. A bite tangles your feet. Bait it to the edge of its web, then retreat beyond its tether. |
| 12 **Housefly** | 2 · flier | Dive strike · 8 · 0.27 s | Flies a looping patrol, then banks high and dives at the target. Strafe during the dive and fire as it pulls away. |
| 13 **Mosquito** | 4 · flier | Blood drain · 9 · 0.26 s | Tracks from above. A successful strike restores some of its health. Listen for the whine and climb or drop before it reaches you. |
| 14 **Yellowjacket** | 7 · flier | Sting · 19 · 0.34 s | Lines up a fast sting, overshoots, then returns for another pass. Change altitude during the windup and fire as it passes. |
| 15 **Clothes moth** | 5 · flier | Wing buffet · 11 · 0.40 s | Drifts toward a charging weapon and sweeps through a wide arc. Release your charge early and stay outside its wingspan. |
| 16 **Fruit fly** | 8 · flier | Needle jab · 6 · 0.19 s | Darts in a tight orbit, rushes the center and immediately backs out. Wait for its orbit to narrow before using an area attack. |
| 17 **House mouse** | 1 · leap | Snap bite · 19 · 0.43 s | Follows footsteps, flanks to one side and flees briefly when wounded. Walk instead of sprinting. Use the retreat to charge a shot. |
| 18 **Brown rat** | 9 · leap | Heavy lunge · 29 · 0.61 s | Sniffs out noise, commits to a long straight lunge and needs time to turn. Step across its charge. Keep distance while it turns around. |
| 19 **House gecko** | 7 · wall | Tongue strike · 17 · 0.48 s | Waits for movement and flicks its tongue along a narrow line. Freeze outside close range or dodge sideways as it aims. |
| 20 **Common house shrew** | 8 · leap | Double snap · 13 · 0.24 s | Sweeps the floor for sounds and makes two quick bites before backing off. Fly out of reach or stay clear until both bites finish. |
| 21 **Fire ant** | 8 · wall | Burning sting · 10 · 0.22 s | Tracks a fresh trail, then races down the inside of your last turn. Reverse course suddenly to throw off the intercept. |
| 22 **Bed bug** | 3 · walk | Piercing bite · 8 · 0.29 s | Waits in the sofa passage. Stalks slowly until the last short sprint. Break sight before it closes the final gap. |
| 23 **Cat flea** | 3 · leap | Vault bite · 11 · 0.31 s | Crouches between bounding leaps and launches at your old position. Change direction as it leaves the floor. |
| 24 **Termite soldier** | 2 · wall | Mandible lock · 13 · 0.32 s | Guards wood in a short loop, then closes in a series of angled runs. Wait for the change of direction and slip away. |
| 25 **Stink bug** | 5 · walk | Acrid spray · 9 · 0.55 s | Shuffles sideways and sprays down a narrow lane. The cloud slows movement. Move across the spray line during the windup. |
| 26 **Scorpion** | 6 · walk | Venom barb · 22 · 0.52 s | Waits for movement. Turns in an arc to strike with a slowing barb. Use the long tail curl to leave striking distance. |
| 27 **Wolf spider** | 1 · wall | Running leap · 16 · 0.31 s | Sprints to cut off fast prey and jumps across the remaining gap. Walk quietly, then sidestep when it crouches. |
| 28 **Black widow** | 9 · wall | Venom bite · 18 · 0.42 s | Lies still on silk. Vibrations draw it out in a spiraling rush. Approach in the air or retreat past the web. |
| 29 **Green mantis** | 4 · wall | Scythe clasp · 20 · 0.48 s | Freezes to aim, then sweeps its forelegs across a narrow lane. Slip sideways at the start of the sweep. |
| 30 **Millipede** | 6 · walk | Coil slam · 12 · 0.44 s | Walks a rolling curve, curls tight, then uncoils in a short ram. Circle it when the coil tightens. |
| 31 **House slug** | 7 · wall | Slime jet · 9 · 0.57 s | Glides toward movement in steady waves and fires a slowing jet. Strafe across its aim before the slime lands. |
| 32 **Garden snail** | 4 · wall | Shell shove · 11 · 0.47 s | Peeks out between slow glides and surges with its shell lowered. Back away during its pause. |
| 33 **Ladybird** | 1 · flier | Wingcase ram · 10 · 0.35 s | Climbs in a corkscrew, then folds its wings into a diving ram. Wait for the wings to close before dodging. |
| 34 **Lacewing** | 4 · flier | Scissor bite · 9 · 0.26 s | Banks from side to side in a figure eight before nipping at close range. Aim at the crossing of the loops. |
| 35 **Honey bee** | 7 · flier | Hook sting · 14 · 0.33 s | Checks your flank in a wide hook, dives and climbs back out. Dodge toward the center of its turn. |
| 36 **Drain fly** | 8 · flier | Gnat nip · 7 · 0.22 s | Skims low over the floor and rises in short vertical bursts. Hold aim low for the final approach. |
| 37 **Pantry moth** | 9 · flier | Dust veil · 10 · 0.41 s | Drawn to charged weapons, it drifts overhead and sheds slowing dust. Release the charge and move away from its shadow. |
| 38 **Paper wasp** | 1 · flier | Spear sting · 18 · 0.32 s | Predicts your path, accelerates and follows through beyond its strike. Reverse direction after it commits. |
| 39 **Field mouse** | 3 · leap | Ambush bite · 17 · 0.38 s | Traces wide paths across the floor and doubles back after taking a hit. Listen for its retreat and wait for the return run. |
| 40 **Dwarf hamster** | 9 · leap | Cheek rush · 21 · 0.47 s | Sniffs from cover, builds speed in stages and rushes straight ahead. Move sideways as it commits to the last dash. |

**Watch for follow-ups.** A shrew checks a second bite about 0.155 seconds after its first. A mosquito can recover 7 HP on a successful bite. A house centipede, cellar or cobweb spider, stink bug, scorpion, black widow, house slug or pantry moth can slow you. The cellar spider's slow lasts about 1.42 seconds. Zoomies helps you get moving again.

## Jump scares

The following creatures are brief camera performances. They have no hitbox and cannot be killed. Neither shooting nor a shield removes the picture. You can keep moving during a scare. If you are standing near an edge, pause or keep to your last clear direction until the view opens up.

In the Field guide press **Tab**. Left and Right change column, Up and Down change entry. Enter, Space or a click starts a **1.45-second** preview with its own sound and effects. Esc or a click stops a preview. Tab returns to wildlife. Your run remains paused in the gallery.

| Specters | Undead | Supernatural beasts |
|---|---|---|
| 01 Shroud Widow | 11 Jawless Porter | 21 Choir of Eyes |
| 02 Bell Wraith | 12 Rot Gardener | 22 Antler Shade |
| 03 Hollow Bride | 13 Sewer Diver | 23 Veil Spider |
| 04 Frost Mourner | 14 Spore Host | 24 Wick Centipede |
| 05 Moth Oracle | 15 Stitch Nurse | 25 Maw Flower |
| 06 Candle Saint | 16 Rust Butcher | 26 Clockwork Raven |
| 07 The Drowned | 17 Black Marrow | 27 The Mimic |
| 08 Ash Child | 18 Lantern Eater | 28 Rift Squid |
| 09 Mirror Twins | 19 Wire Grinner | 29 Glass Serpent |
| 10 Whisper Choir | 20 Bone Miller | 30 Eclipse King |

In ordinary play, starts are 22 to 92 seconds apart. The scheduler shortens the next possible gap after several long waits to ensure at least four starts in any five minutes of active play. Repeats are possible. Menus stop that clock. The [illustrated gallery](03-Character-Art-Gallery.md#apparitions) includes static close-ups and links to individual sounds.

## Settings

### Controls and sound

![Controls and audio with the speed, music, effects and jump-scare sliders](docs/Controls.jpg)

*Controls & audio in v0.2.0. The four sliders below also apply to the Windows rebuild.*

**Listen from two places.** Use the Field guide to learn an animal's call. In play the rebuild places wildlife and impacts in the apartment. A preview lets you recognize the sound without having to find its source. Use the target panel and the attack warning as well, especially with effects turned down.

**Mouse speed** ranges from 0.10× to 4.00×, initially 0.50×. **Music** starts at 40% and covers title, menus, themes and the room score. **Sound FX** starts at 100% and covers wildlife, movement, attacks, impact and interface cues. **Jump scares** starts at 100% and affects stingers in play and preview. The three volume sliders run from 0% to 100%. **J** is a separate master mute.

Drag a slider or use Left and Right. Enter resets the selected slider. Tab advances through the sliders and then goes to Graphics. Down moves into the controls. Choose any of the 29 actions, press Enter or click, and then press a key or the middle or either side mouse button. If the key is taken, the two bindings trade places. Esc cancels capture. **F1** on this page restores the bindings when you are outside capture. It has a different purpose on the Survival page.

Esc, backquote, F11, camera arrows, keypad travel, wheel zoom and the two main mouse attacks remain fixed. The keyboard alternatives for attacks can be reassigned. Menus use their own navigation keys. In the Windows rebuild **F12** belongs to Unreal. Use **F2** for HouseRunner commands. In the SDL2 build, if mouse capture fails, try arrow keys for aim. With the default middle button, tap for the trait and drag to aim.

### Graphics

**Windows UE5 Rebuild** · Start with **GPU selection**. The row reads **Automatic**. Check **Active GPU** on the right. If you have two adapters, set your preference in Windows before launching the game.

1. Choose **Target resolution**. Check **Output** after the window settles. Windows may shrink a large window to fit the desktop. **F11** switches to borderless fullscreen at desktop resolution.
2. Use **F3** during play. Read the recent average frame rate, milliseconds per frame, actual output size and preset. The interface uses that output size. The room can be drawn at a different scale.
3. **F4** cycles the presets. A change can stall the game. If the picture stays slow, choose Performance and restart before beginning a record attempt.

| Detail preset | What changes | Usual / reduced 3D target scale |
|---|---|---|
| Performance | Direct light and ambient occlusion. **B** can show lens blur as on but inactive. Start here on a 4 GB card. | 55% / 50% |
| Balanced | Adds indirect light and reflections. Smaller cards get reduced settings. | 100% / 80% |
| High | Adds finer lighting and front-layer reflections on glass. The full setting draws above target resolution. | 125% / 100% |

The [scale](UE5/Source/HouseRunner/Private/RunnerQualitySettings.cpp) applies to each target dimension. For instance, 80% of 1280 × 800 is 1024 × 640 when the target and output agree. The **3–4, 8 and 12–16 GB** figures in Graphics are memory targets. Balanced and High can still exceed the available memory. The Ubuntu and macOS ports [measure that memory differently](UE5/VERIFICATION.md#graphics-memory-on-each-system). [Earlier tests](UE5/VERIFICATION.md#earlier-performance-measurements) include a GPU fault on unrestricted High.

### SDL2 and OpenGL graphics in v0.2.0

The next table applies to the SDL/OpenGL program built with CMake.

Use Left and Right or click either half of a row. Begin with **Balanced** and **1280 × 720**. Press F3 to see timing while moving and F4 to compare presets over the same route.

| Control | What to change |
|---|---|
| Render resolution | Choose from 19 presets from 640 × 360 through 3840 × 2160. For a slow game, lower the resolution first. There are also 4:3, 16:10 and ultrawide choices. |
| Display mode | Windowed fits the available desktop. Fullscreen and resized windows may leave bars to keep the picture in proportion. |
| Detail preset | Performance simplifies surfaces and distant detail and skips several effects including lens blur. Balanced adds temporal filtering, bloom and richer materials. High keeps finer shapes at greater distance. |
| Vertical sync | Turn it on to reduce tearing. Switch it off to compare an uncapped frame rate if the driver allows. |
| Lens blur | Switch it off for clearer focus. The Performance preset already skips it. |
| FPS and timing | Turn it on to compare the same camera path after a change. |
| Sound | Global mute. Check this if the three volume sliders seem unresponsive. |
| Room lighting | Choose Bright, Theater or Night vision in Exploration. Survival follows its clock. |
| NVG phosphor | White or green night-vision display. This is cosmetic. |
| Graphics processor | On supported Ubuntu systems choose Auto, NVIDIA, Intel or System default. Save and restart with **F5** when offered. Windows and macOS use system selection. Read the actual OpenGL device label to see which renderer opened. |

Restarting can end a run and clear room damage. On Ubuntu a saved GPU request that cannot start may fall back to system graphics. Use System default to remove the game's preference.

### What persists

The hero, scale, hitbox, input, sound and display preferences, night-vision tint, clock setup and standard records are saved locally. Map position, current phase, camera zoom and room damage belong to the current session. Leaving a run ends it.

**Windows UE5 Rebuild** · Close the game and back up the **HouseRunner** folder under the game's Unreal **Saved** directory. The [profile](UE5/Source/HouseRunner/Private/HouseRunnerGame.cpp) there is `HouseRunner/demo3.conf`. The temporary 1920 × 1200 launch choice leaves your saved display size alone. For a permanent change use Graphics.

If the game finds a settings file it cannot use (damaged, edited by hand or written by a newer HouseRunner), it starts with default settings, keeps the personal bests it can read from that file and shows a notice. The next time settings are saved, the old file is renamed `demo3.conf.bak` instead of being overwritten.

**SDL2 v0.2.0** · Close the game before copying the entire **houserunner** settings folder. These are its usual locations.

| Platform | Usual location |
|---|---|
| Ubuntu and macOS | `~/.config/houserunner/`, or `$XDG_CONFIG_HOME/houserunner/` when that folder is set to an absolute path |
| Windows | `%APPDATA%\houserunner` |

## Console

Press F2 in play, type a command, then press Enter. Up and Down recall commands. Esc resumes. **Start in Exploration** if you want to experiment. Console previews and live wildlife can be startling.

In the Windows rebuild, `status` counts **intact source triangles** in the apartment. For a slow frame, use **F3**. For a missing shelf, compare the removed piece count before and after `repair`. The console counts the source geometry even when the camera faces away from it.

| Type | Result |
|---|---|
| `help`, `status`, `locations` | Show commands, position and room statistics, or travel names. |
| `fauna` | Report health, defeats and wildlife within 55 cm. |
| `fauna on`, `fauna off`, `fauna reset` | In Exploration only, enable live opponents, hide and pause them, or restore the room and population. If they defeat you in Exploration, you return to your landmark. |
| `director`, `director on`, `director off` | Read the current Survival state or switch its overlay. |
| `guide 28`, `scare 10` | Inspect the black widow, or immediately resume play with Whisper Choir. Use the Field guide instead for a paused preview. |
| `goto 8`, `respawn`, `repair` | In Exploration, travel to the kitchen, return to your landmark or rebuild. |
| `blast 0.18`, `HRBlast 180` | Identical 18 cm debug blasts in Exploration. They bypass normal integrity. The first uses metres and the second millimetres. |
| `light theater`, `light nvg`, `phosphor` | Choose an Exploration light or switch the night filter. |
| `quality performance`, `fps on`, `hud off` | Change detail, display performance or hide interface elements. Use `hud on` to bring them back. |
| `exposure -0.5`, `timescale 0.5` | Adjust exposure from −6 to 6 or the simulation rate from 0.1 to 2. Use `timescale 1` for normal speed. Survival play at any other rate cannot set a personal best. |
| `sensitivity 0.5`, `music 40`, `sfx 80`, `scares 25` | Set and save mouse speed or an individual volume. |
| `clear`, `resume`, `quit` | Clear console text, return to play or close the game. |

## Troubleshooting

| What happened | Try this |
|---|---|
| I extracted the game and it cannot find the apartment. | Check the [complete Windows folder](06-Build-TheGame-.md#play-the-windows-build). The launcher, cooked files and loose data travel together. |
| The window is smaller than the setting I chose. | Compare **Target resolution** with **Output**. Try **F11** to fill the desktop. Changing detail alone changes the room's scale. |
| I can jump but cannot fly. | Check **FILL**, let go of Space, tap once, then hold a second press immediately. Test beside the table with open air above you. |
| The picture went dark and green. | Night began. Press **3** in Survival for white phosphor. In Exploration press **1** for daylight. |
| My hero keeps changing shape but my attack is unavailable. | A switch keeps remaining cooldowns. Check the countdown and use another ready skill. |
| I killed everything here and something came back. | A sweep or dawn can refill defeated slots. Use the lull to reach new cover. |
| My heal fired but I got no HP. | Check your health cap and **AT DAWN**. Dread call also needs an unobstructed living target close enough. |
| I cannot warp, repair or choose Bright. | Those controls belong to Exploration. The Survival map is still useful to plan a route. |
| My best time did not change. | Check the exact three phase durations, difficulty and whether the run ended in defeat. F1 on Survival setup restores the qualifying schedule. If the results card reads **UNRANKED**, check for a custom clock, body size, hitbox or timescale. Ten seconds out of reach across the run also disqualifies it. |
| I resized the window in the scare guide. | The preview and menus follow the new window size. F11 also works while the console is open. |
| My settings reset and a notice said the file was unreadable. | Your records were kept. The previous file becomes `demo3.conf.bak` in the settings folder at the next save. Close the game and rename it back to `demo3.conf` only if it came from this version. |
| Sound is missing. | Check master mute first, then each slider. Compare a character sound, a wildlife clip and a quiet music passage. |

[Character art and sound](03-Character-Art-Gallery.md) · [Difficulty and playtesting](05-Balancing-Methods.md) · [Build and run](06-Build-TheGame-.md)
