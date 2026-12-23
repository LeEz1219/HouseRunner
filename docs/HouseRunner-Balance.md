# HouseRunner • Survival calibration

This is the historical control benchmark. See [Survival](Survival.md) for the baseline rules and full-session results.

The control [measurements](balance.csv) and [summary](balance-summary.txt) cover 33 heroes, 396 fixed targets and 7,425 tracking duels. The tests start on Medium. They isolate weapon performance without activating traits. The later full-apartment section preserves the earlier Cindercrest baseline. Exploration permits unlimited actions and is excluded.

## Recommendation

Keep the Easy hit counts and use **160 HP on Medium** as the first human playtest setting. Raise difficulty with population, encounter spacing and coordination before increasing health again. An accurate defender could survive three days on Medium, even after a patrol fix. The most useful next experiment is to vary the recovery window between encounters while holding damage constant.

## Full-hit calibration

All 33 heroes share one damage scale against wildlife. A tap deals 20, a full primary deals 60, a secondary deals 30 and the X ultimate deals up to 120. A full charge deals exactly three taps of damage. Partial charging changes attack coverage without giving the full damage bonus. The damage budget applies independently to each target, so several bolts from one cast cannot multiply it on a single animal. A shot at the edge of an area effect can deal as little as 40%. Walls block damage and a successful mosquito bite can restore 7 HP.

| Difficulty | Population | HP | Tap | Full charge | Secondary | Ultimate |
|---|---:|---:|---:|---:|---:|---:|
| Easy | 10 | 120 | 6 | 2 | 4 | 1 |
| Medium | 25 | 160 | 8 | 3 | 6 | 2 |
| Hard | 40 | 200 | 10 | 4 | 7 | 2 |

Use the ceiling of HP divided by damage for each column. Easy meets all three requested breakpoints. Medium leaves 40 HP after a full ultimate and Hard leaves 80. Two or four taps can finish the target and immediately restore the ultimate. A lone missed ultimate costs 20 seconds. A kill with any skill also resets the 100 ms primary cooldown, the one-second secondary cooldown, the trait cooldown and the five-second flight recharge. None of these resets heals the player.

### Time from first input to kill, in seconds

The calibration ran Medium first, then Easy and Hard. Each difficulty used 33 heroes and four input patterns for 132 fixed-target tests per difficulty. The clock starts with the first input, so it includes windup and delayed impacts. A first-frame kill takes zero simulation seconds. These tests freeze the target and exclude healing, misses and incidental kills.

| Difficulty | Repeated taps | Full charges | Secondary only | Ultimate only |
|---|---:|---:|---:|---:|
| Medium | 0.700–1.067 | 2.150–4.100 | 5.000–5.225 | 20.000 |
| Easy | 0.500–0.867 | 1.400–2.775 | 3.000–3.225 | 0.000 |
| Hard | 0.900–1.267 | 2.900–5.425 | 6.000–6.225 | 20.000 |

The base maximum primary cadence is ten taps per second. A fully charged attack takes 0.65–1.22 seconds to prepare, depending on the hero. Accurate rapid taps win a sustained single-target damage race. Charging is most useful before contact, against groups or to interrupt a windup.

## Medium first • tracking a live opponent

The test isolated each member of the seeded roster against each hero under all three lighting conditions. The bot started 13 cm away, reacted after 350 ms and aimed at a position 100 ms old. It fired four taps per second, stood still, and used no other ability. The time limit was ten seconds. The roster seed was 17643.

To prevent repeated hit stun, a monster gains 1.5 seconds of stagger resistance after a flinch. Taps still damage an attacking monster. Interrupting a committed windup requires a heavy hit of at least 60 damage while the target is vulnerable. The monster keeps its skill cooldown.

| Difficulty | Bot wins | Median kill time | 90th percentile | Mean taps | Average HP lost | Ended below 100 HP |
|---|---:|---:|---:|---:|---:|---:|
| Medium | 2,475/2,475 | 2.192 s | 2.958 s | 8.92 | 12.99 | 2,242/2,475 |
| Easy | 990/990 | 1.692 s | 2.442 s | 6.79 | 11.35 | 745/990 |
| Hard | 3,960/3,960 | 2.692 s | 3.717 s | 11.13 | 15.83 | 3,906/3,960 |

A tracking bot won every isolated fight. These figures measure weapon timing and retaliation once contact starts. Visibility and hearing matter more during approach and escape, which the isolated arena does not measure.

## Effects of class traits

With Titan surge active, the four full-hit values are 30, 90, 45 and 180 HP. A single ultimate can kill a fresh Medium target and refresh the entire kit. Overclock triples weapon recovery and doubles charge progress. Both can lead to rapid kill chains. The other classes trade damage throughput for defense, control, movement or recovery. For a fair comparison, replay identical seeded runs at each location and log damage taken, time spent with the trait active, consecutive kill refreshes and escapes. The current measurements verify intended hit counts and trait behavior. The human survival rates for these classes remain unknown.

## Full apartment • initial one-day baseline

Nine runs per tier used seeds 311–319, each paired with a different starting location. A stationary Cindercrest defender sampled the HUD target at 10 Hz, turned at a limited rate and waited 400 ms before firing. It used Shockwave inside 11 cm and aimed taps at up to 3.33 per second, suspending attacks during scares. The test used the game simulation, including cover, destruction, gravity, healing and the full ten-minute cycle. Starting locations were set by the test harness. Normal runs start at the coffee table.

| Difficulty | Reached dawn | Mean kills | Mean incoming damage before healing | Incoming damage range |
|---|---:|---:|---:|---:|
| Medium | 9/9 | 6.44 | 26.67 | 0–75 |
| Easy | 9/9 | 2.67 | 0.00 | 0–0 |
| Hard | 9/9 | 9.56 | 78.78 | 17–147 |

All 27 defenders healed to full by dawn. For contrast, none of 18 unarmed idle or wandering trials made it through the first day. The three unarmed walkers on Medium lasted 441.7, 307.9 and 118.0 seconds. Three seeds per behavior and tier give a limited baseline.

### Three consecutive Medium days

The same nine starts ran for 1,800 seconds each. Every day-one result matched the corresponding one-day test. The first pass revealed a blind spot at the work desk. Shockwave destroyed the desktop, the player fell to the floor, and visiting flyers still checked the old height. Patrols now check the next intact surface below a damaged feeding site. With initial durability the desk defender on seed 314 scored nine kills and took 36 damage over three days.

| Day | Survivors | Total kills | Damage before healing | Lowest player HP | Scares |
|---|---:|---:|---:|---:|---:|
| 1 | 9 | 58 | 240 | 67 | 91 |
| 2 | 9 | 60 | 171 | 71 | 101 |
| 3 | 9 | 59 | 309 | 55 | 91 |

Across 4.5 simulated hours, these bots scored 177 kills and took 720 damage. Eight finished at 100 HP and one at 82. Precise targeting, free ability resets and six seconds to start regeneration make stationary defense strong. One seed per location confounds spawn choice with roster, and these results cannot estimate human survival odds.

## Next tuning pass

First, play matched Medium seeds with several people using the same hero and the normal spawn. Record survival by dawn, minimum health, time without contact, damage within ten seconds of a previous hit, and how often a kill immediately enables another Shockwave. Compare players who move between rooms with those who defend a cleared position. Preserve the Easy breakpoints and the guaranteed kill refresh.

If camping still dominates, test a 15% reduction in idle intervals between independent flying patrols from day two onward. Keep the existing rule that only movement can generate a director report. Compare that change against the current build using identical seeds. If it increases early unavoidable deaths, restore the interval and test a slower health recovery rate separately. These are proposed experiments. The shipped version retains the tested cooldowns and healing rate.

## Reproduce the measurements

From the extracted game directory, build once. Run each command separately. The three full-apartment targets write CSV data to standard output directly. The archived reports are in the docs directory.

```sh
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release -DHR_FULL_TESTS=ON
cmake --build Build/Ubuntu --parallel 4
Build/Ubuntu/balance_test
Build/Ubuntu/balance_test --csv > balance.csv 2> balance-summary.txt
Build/Ubuntu/survival_trials > survival-trials.csv
Build/Ubuntu/medium_endurance > medium-endurance.csv
Build/Ubuntu/patrol_test > patrol-trials.csv
```

The separate scheduler test in `ctest --test-dir Build/Ubuntu --output-on-failure -R 'session'` exercised 512 half-hour sessions. All 30 scare IDs appeared across 16,219 starts. The longest span over four consecutive intervals was 298.992 seconds. Every rolling five minutes of active play includes at least four starts in either game mode.
