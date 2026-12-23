# HouseRunner v0.2.0 • Director and navigation

[Compare the builds](Director-study.html) · [Trial data](encounters) · [Survival rules](Survival.md) · [Source guide](../DEVELOPMENT.md)

## Try it in play

Start Survival and move after the opening grace period. Choose a different room, break line of sight and wait. A scout can follow a report around furniture or through a doorway. Backtrack after a corner to make an intercept miss. Moving quietly reduces local hearing. Standing still stops new movement reports, although investigators can still check the last sector.

Press **F2** and run `director on`, then press Esc. Use `director` for current and longest lulls, calls sent without detection and withdrawals. Use `director off` to hide the panel. These commands only observe the simulation. Exploration keeps its original free movement and abilities.

![Cindercrest meets a house mouse under the sofa](Director.jpg)

| Display | Meaning |
|---|---|
| Grace, roam, search, pursuit, relief | Opening protection, ordinary patrol, a report in progress, a live engagement, or a temporary pause in reinforcement |
| Menace | Smoothed estimate of current danger. Multiple nearby animals and a recent hit can make it rise fast. |
| Scouts and chase | Report-following investigators, then animals in chase or attack. An animal in recovery can keep pursuit active. |
| Radio and quiet | Seconds since a successful global search call and since close contact. A dodge can reset quiet time. Hearing by itself cannot. |
| Calls, routes, replans | Global packets delivered, successful path plans and reasons to retry a plan. Several plans may serve one order. |

## What changed

The baseline Director did send reports to monsters outside their senses. Long investigations could expire against a barrier because the local movement solver looked only a short distance ahead. There were also places inside hollow furniture and between wall panels that a player could enter accidentally. Fixing the information flow alone would have left those cases unresolved.

### A movement report gives the pack an area

The reference is [MazeRunner’s radio](https://github.com/LeEz1219/MazeRunner/blob/d7f5d938/src/ai/DirectorRadio.cpp) and [encounter pacing](https://github.com/LeEz1219/MazeRunner/blob/d7f5d938/src/ai/EncounterPacing.cpp). The apartment uses continuous 3D movement. It substitutes first-day progress for maze-route progress and sends a limited response from the live roster. An eligible movement sample can trigger the radio with zero listeners in sensory range.

| Tier | Initial interval | At full ramp | Width of reported square | Base movement request |
|---|---:|---:|---:|---:|
| Easy | 3 s | 3 s | 21 cm | 1 scout |
| Medium | 5 s | 1.8 s | 16.5 cm | 2 scouts |
| Hard | 7 s | 1 s | 12 cm | 3 scouts |

These are cooldowns when the Director is free to act. The first cue may arrive when spawn protection ends. The ramp lasts the shorter of four minutes or 80% of the chosen first Day. Later days use full cadence after grace. Height is binned in 9 cm bands. Different roles investigate the clue, take an intercept from recent headings, approach from a flank or check behind it. A successful packet can update an existing assignment without erasing its failure history. Travel time, ability to reach an elevated clue, previous assignments and failed approaches affect selection. More slots are available at night and after sustained quiet. The ceiling is eight simultaneous global investigators. Locally alerted animals make their own decisions.

The Director gives a **search** order. Direct sight is required for the usual transition from investigation to chase. A sound produces an uncertain clue. Contact at the end of an attack checks range and intact line of sight again. Veil clears orders and scent, then suppresses fresh reports while active. Daylight, Theater and night still use different visual and hearing ranges. Phosphor color has no effect on detection.

### The Director gives the player breathing room

Approximately every 200 ms, the Director combines engagement count, close visible enemies, attack windups, recent hits and low health after a hit. Its estimate rises faster than it decays. At 76 out of 100 it suspends reinforcement and recalls searchers without firsthand evidence, leaving committed attacks and local pursuits intact. The hold lasts at least 4, 3 or 2 seconds on Easy, Medium or Hard. Menace must also fall to 26 before reopening. A smaller response and longer cooldown then ease the transition back into a search. Failed assignments and distant orders add no menace on their own.

Quiet-time sweeps revisit the last reported sector, or an approximate starting area if no sector is available. Nest refills are limited to defeated members of the selected roster after their death animation, sufficiently far from the player and outside view or behind cover. A live investigator always travels through the room. The Director never teleports one to the player.

### Routes and movement

The [navigation bake](../tools/navigation/README.md) stores a 4 cm grid derived from the collision mesh. A bounded weighted A* search uses free air cells for flyers and supported columns for ground animals. Open volumes provide longer links. A two-leg route through the kitchen doorway keeps distant searches from converging on a separating wall. The planner can return a partial approach. A route endpoint still has to pass live collision tests.

Hunters share one planning request per 120 Hz step. The separate rooftop ranking check runs twice per second above the roofline. Routes can change when the clue moves, an object breaks or progress stops. A stalled scout penalizes the next bad waypoint for three seconds. Three failures release a radio-only scout for 7–11 seconds and request a replacement. A hunter with its own evidence keeps the clue. Repair restores blockers, including pieces that overlap in a grid cell.

Flyers can use a clear vertical opening in a broken roof. Hunter steering and navigation share the same apartment outline as the player. A pursuer that makes no progress tries a route or climb, then hands off the sighting. A visible target back in strike range immediately clears the delay on pursuing that spot again. A refill uses the resolved nest position after broken supports fall away.

Fifteen species can scale a continuous face up to 80 cm. Crickets and fleas can hop 10.5 cm, rodents and shrews 6.5 cm, and other ground species can negotiate short rises up to 4.5 cm. Physical probes check grip, overhead clearance, feet and shoulders. A destroyed handhold can interrupt a climb. Movement and tilt follow the surface. Perched animals and ambush species still have individual restrictions.

Ghosts check for a swept exit to their point of entry or a travel pad when Phase ends. A winding exit can be missed by this conservative test, in which case the Ghost returns to its last safe entry. Additional collision checks stop powered flight and steep contacts from pushing ordinary characters through shells. At a step in the apartment perimeter, crossing an axis limit can no longer shift the other axis through a wall.

## Evidence

The following comparison uses the historical baseline and Director trials in [encounters](encounters/). Pursuit and movement changed in v0.2.0, so a new replay can diverge.

The [interactive study](Director-study.html) compares 297 matched pairs. Each row has 99 runs per build. The second column counts runs with at least one within-day gap of three minutes or longer. The third column gives median survival in complete 10-minute cycle units. The last column counts successful global calls in the Director trials that went out while no active monster saw or heard the player, as a share of all successful global calls.

| Tier | Runs with a 3-minute lull, baseline → release | Median days, baseline → release | First dawn, baseline → release | Calls without detection |
|---|---:|---:|---:|---:|
| Easy | 47 → 14 | 7.40 → 3.93 | 99 → 89 | 92.2% |
| Medium | 17 → 5 | 1.95 → 1.25 | 80 → 57 | 85.8% |
| Hard | 7 → 1 | 0.84 → 0.68 | 28 → 20 | 80.2% |

Across all three tiers, 71 of 297 earlier runs and 20 of 297 new runs included a within-day lull of at least three minutes. The longest continuous gap in the Director trials was 619 seconds for Domino on Easy, spanning dawn. The longest within-day gap for that run was 554 seconds. On Medium the longest continuous gap was 405 seconds, and on Hard it was 250 seconds. These outliers are useful manual playtest cases.

**Time at risk matters.** More players were caught before dawn, which limits the opportunity for a long lull. For a separate check, we reran all 99 Medium cases in both versions with a ten-minute cap. Among the 47 pairs that survived all 600 seconds in both versions, the median longest lull dropped from 83.5 to 64.7 seconds. Six of those 47 earlier runs and one new run had a three-minute lull. The mean number of committed attacks per day rose from 39.70 to 45.26. That comparison applies to first-day survivors. [Baseline first day](encounters/first-day-baseline.csv) · [Release first day](encounters/first-day-release.csv)

**Hollow and Taiga.** In matched Medium seed 296816, Hollow faced one chase, one attack and no hits on the original first day. The new first day produced 121 chases, 54 committed attacks and five hits. The old run spent 521 seconds in reported searches and less than one second in sight. The new one spent 529 seconds in reported searches and 70 seconds in sight. That difference is why we measured contact in addition to dispatch count. Taiga’s seed 328492 produced a longest quiet stretch of about 74 seconds in the Director trials. The old run had an entire third day with no visual contact. The new run ended on day two.

**Testing in the apartment.** The navigation checks cover 72 directed flight paths among the nine travel points and 42 ground paths among the seven floor spawns. A second test starts one animal behind solid cover in the other room, moves the player once and then stands still. Follow-up sweeps may reuse the area. The housefly, fruit fly and house mouse acquired local sight and landed a physical hit in all 25 eligible cases. The longest took 29.63 seconds. These are controlled fixtures with a stationary target. A moving or concealed player can escape.

**Difficulty.** With the previous 1.68× Easy bite multiplier an intermediate build produced a median of 2.98 days, just under the three-day lower target. Easy now uses 1.55×. Medium and Hard retain 1.90× and 2.15×. The comparison includes changes to movement, collision and pacing together. It cannot isolate a causal effect for each individual change. The populations, player weapons, HP budgets and cooldowns are unchanged. An extra [33 custom-clock runs](encounters/short-cycle.csv) exercise a 90/30/60-second schedule on Medium with a separate seed sequence. They are excluded from the matched sample.

### How to reproduce it

Run these commands from the extracted game directory. The study writes fresh files to a new directory. The interactive chart and tables are self-contained and work offline.

```sh
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release -DHR_FULL_TESTS=ON
cmake --build Build/Ubuntu --parallel 4
ctest --test-dir Build/Ubuntu --output-on-failure -R 'nav|director|climb'
sh Build/run.sh --survival medium --director --seed 296816 --character 28
./tools/director_trace.sh 27 31
python3 -B tools/encounter_study.py --current Build/Ubuntu/repeat --simulate 99 --jobs 4 --html Build/Ubuntu/repeat.html
```

The optional first-day table is included when the input directory contains both `first-day-baseline.csv` and `first-day-release.csv`. Keep the recorded baseline and generate the release CSV from the project root with `./Build/Ubuntu/HouseRunner --balance medium --runs 99 --minutes 10 --seed 83003 --stride 7919 --jobs 4`, redirecting standard output to its file. Regenerate the short schedule check with `./Build/Ubuntu/HouseRunner --balance medium --runs 33 --minutes 12 --seed 1441301 --stride 7919 --jobs 4 --cycle 90,30,60`.

The run command launches interactive play. The trace tool runs the ordinary bot. It accepts zero-based Medium indices rather than one-based character numbers. Use the supplied baseline CSV for comparison. [Earlier observations](encounters/replays-baseline.csv) and [new observations](encounters/replays-release.csv) sample the actor states after each tick and include any partial final day. Search, sight and hearing can overlap. The main telemetry samples encounters at the Director update, so individual transition ticks can differ.

The simulation runs at 120 Hz. The ordinary bot starts on the coffee table, uses traits and cycles through all 33 heroes three times per difficulty. Seeds start at 83003 and increase by 7919. The same schedule and policies run in both versions. Different game decisions lead to different paths. The standard 300/180/120-second schedule was used for comparison. Custom schedules still work. Easy, Medium and Hard runs were capped at 100, 40 and 30 minutes. The median uses Kaplan–Meier estimates and treats survivors as censored. The study reuses development seeds, so it is a regression comparison. Human playtests are still needed to judge how suspense and escape feel.

A close threat means an attack in progress, or an alert or chasing animal with sight within 38 cm. The within-day measure resets at dawn, counts grace, and pauses under Veil. The new continuous timer includes Veil and carries across dawn. Never compare that timer to a baseline within-day maximum. Long quiet intervals can still occur behind intact cover, in narrow spaces below the grid resolution or when a search party lacks a suitable climber. No deadline forces a sighting or a hit.
