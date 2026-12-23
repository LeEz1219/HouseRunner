# HouseRunner v0.2.0 • Survival

[Director rules](Director.md) · [historical Director study](Director-study.html) · [Raw trials](encounters) · [How to set the clock](../02-Game-Guide.md#choose-the-clock-before-the-difficulty)

## Setting a run

Select **Survival** from the title screen, or open **Controls & audio** and choose **Survival settings** with F6. Each phase takes a value from 30 seconds to 20 minutes in half-minute steps. All three durations are saved. A cycle can last 90 seconds to an hour. The setup panel previews the total and the share of time spent in each phase. Press F1 on this screen to restore the familiar 5/3/2 minute preset.

A new run copies the current settings. The clock and wildlife pause together and retry uses the same durations. The HUD countdown and ring describe the current phase. The defeat screen shows complete cycles plus elapsed time since the last dawn. Only the original preset competes for the existing per-difficulty personal bests. A longer night can make a ten-minute cycle much harder even if the total is unchanged.

Keep normal speed and 100% body and hitbox for a personal best. Actions between movement steps also count. Above the roof, a warning shows how long you can stay where flyers cannot follow. Ten cumulative seconds there end eligibility. The countdown remains visible in flight. A failed write shows **BEST NOT SAVED** and retries every two seconds outside active play. The game keeps the better score per tier when a profile becomes available again.

| During Day | During Night |
| --- | --- |
| ![Solwing during a custom four-minute day](CustomDay.jpg) | ![Solwing in white phosphor at night](CustomNVG.jpg) |

Day interpolates from bright to warm Theater lighting. Afternoon holds that endpoint. At night all room lights turn off and the camera switches to NVG with the selected white or green phosphor. Both filters use identical monster senses. Relative to Theater, sight starts at 1.36× and hearing at 0.64×. At night the factors are 0.68× and 1.55×. The next dawn restores the bright scene and starts a fresh cycle. The jump-scare guarantee still runs on active gameplay seconds.

## What sets the difficulty

An unmodified direct hit deals 20 for a tap, 60 for a full charge, 30 for a secondary and up to 120 for an ultimate. Abilities retain the existing 100 ms, 1 s and 20 s base recovery times. Each kill refreshes those timers, the class trait and flight fuel. An empty tank refills in five seconds at the base rate. Exploration retains unlimited flight and free abilities.

| Tier | Active slots | Initial HP | Taps / charged / secondary / ultimate | HP per kill | HP at dawn |
| --- | ---: | ---: | --- | ---: | ---: |
| Easy | 10 | 120 | 6 / 2 / 4 / 1 | 1 | 20 |
| Medium | 25 | 160 | 8 / 3 / 6 / 2 | 1 | 15 |
| Hard | 40 | 200 | 10 / 4 / 7 / 2 | 0 | 15 |

These counts assume full hits without a class boost, falloff or monster healing. The cap counts distinct active species. A run can produce more kills than this cap.

Passive health regeneration is off in Survival. The player starts with 100 HP. Dread call and Second sun can restore a combined 35 HP between dawns. The fourth ability shows the remaining pool. A heal that restores 3 HP spends 3. Changing characters, stacking kills or retrying a skill during the same run cannot refill it. All the other trait effects still work after the pool is empty. A pilot without the limit showed a single Fantasy Creature recovering 1,750 HP from its trait in under 28 minutes on Hard.

### Hunting and recovery

The first daylight gives up to 30 seconds of protection, capped at 30% of Day. Bite power, pack recruitment and death-cry reach grow from 40% to full strength over the shorter of four minutes or 80% of Day. Later dawns grant up to 35 seconds of respite. Monsters break pursuit at dawn, and injured survivors keep their current HP. A defeated monster can return to an empty roster slot during a sweep, or at dawn.

| Tier | Bite | Sense range | Hunt speed | Join chance | Quiet time | Search intervals in seconds, Day / Afternoon / Night | Night group |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| Easy | 1.55× | 0.97× | 1.44× | 40% | 20 s | 54 / 34 / 17 | 3 |
| Medium | 1.90× | 1.00× | 1.49× | 60% | 18 s | 58 / 30 / 15 | 4 |
| Hard | 2.15× | 1.10× | 1.58× | 75% | 15 s | 45 / 30 / 15 | 4 |

These are starting values against species baselines. Day and Afternoon use smaller groups. Search timers vary by up to 6% and yield to active chases and intense encounters. Long gaps without close contact trigger an investigation of an approximate area. A wall still blocks direct sight and attacks. When a hunter commits to a strike, it aims a short distance ahead using the last observed velocity. A reversal can still evade it. Night increases chase and search speed by a further 18%.

Fallen species can return at their nests after the game checks the final position on surviving supports. It must be at least 48 cm away and outside the view or behind cover, up to two per requested searcher on a scheduled sweep. Living enemies keep their positions. This restores pressure after early clears while preserving the player’s ability to escape. Idle searchers get a coarse area to investigate, with spread and flanking based on the trail.

Each completed cycle adds eight percentage points to the starting damage multiplier’s growth factor and one to the speed factor. The factors stop at 2.5× and 1.15×. Each strike deals at most 42 damage. Search intervals shorten by 5% of their initial duration per day down to 48%, night groups grow every two dawns to seven, and recruitment caps at 95%. Monster maximum HP increases 5% every third dawn, up to 32 increases. Short days bring those increases sooner in real time.

## Current results

See the [historical Director results](Director.md), [paired comparison](Director-study.html) and [per-class estimates](encounters/validation.md). All historical estimates below describe the baseline cohort.

Easy now uses a 1.55× incoming bite multiplier to compensate for more frequent encounters. The archived baseline figures below were measured at 1.68×.

## Historical baseline evidence

[Original interactive study](Baseline-study.html) · [Baseline trials](lab)

**All three estimated medians fall within their target bands.** These are results for a particular input policy on the standard cycle. The full roster contributes three new world seeds per character to each difficulty. The time limit is longer on Easy to give its median a chance to become observable.

| Tier | Goal in days | Median in days | Approximate 95% bounds | Survived the first dawn | Reached trial limit |
| --- | --- | ---: | --- | ---: | ---: |
| Easy | 3–8 | 7.40 | 5.54 to unbounded | 99 / 99 | 40 at 100 min |
| Medium | 1–2.5 | 1.95 | 1.82 to 2.58 | 80 / 99 | 23 at 40 min |
| Hard | 0.4–1.2 | 0.84 | 0.67 to 0.91 | 28 / 99 | 3 at 30 min |

The [primary analysis](lab/validation.md) uses Kaplan–Meier survival with capped runs treated as right-censored. Each tier uses the same 99 unique world seeds starting at 83003 with stride 7919. One complete standard day takes ten minutes. The Easy sample leaves substantial uncertainty about longer runs. The bounds describe run-to-run uncertainty under the tested mix of heroes, starting location and policy. They do not estimate performance across human players.

**A matched comparison** used a separate 33 tuning seeds starting at 31001, with the same bot policy on the [control](lab/medium-control.csv) and the [baseline](lab/medium-paired.csv). All 33 old runs lasted to the 30-minute cap on Medium. In the baseline 15 reached it. The [paired summary](lab/paired.md) tracks the baseline only. The frozen bot can share initial input random state across adjacent seeds, so the spaced validation set is the main evidence. The [control harness](../tools/control/control.cpp) uses a separate output schema.

**Skill and clock diagnostics** use the first 33 validation hero and seed pairs. See [the six diagnostic cohorts](lab/diagnostics.md) for Beginner, Experienced, Expert, Exploit, ordinary without class actions and ordinary with a 90/30/60-second cycle. Compare these to the first 33 Medium validation rows. The 528 baseline sessions comprise 297 primary trials, 33 tuning comparisons and 198 diagnostic trials. The total includes repeated seeds and policies. The 33 historical sessions are additional.

On the matched sample, the ordinary bot reached dawn in 27 of 33 runs. With traits disabled it reached dawn in 13. Median survival shifted from 1.86 to 0.94 days. Only one of 33 Beginner trials survived to dawn on Medium. All 33 Expert trials reached dawn and 28 reached 40 minutes. These comparisons use identical hero and seed pairs, though decisions quickly change the path taken through the room.

### Human playtest priorities

First, check the opening with new players. First-dawn survival exceeded the proposed 85–98% Easy and 50–75% Medium ranges. Hard was within the proposed 20–50% range. Only one Medium and one Hard run ended in the first three minutes. Night damage per minute reached 2.28 times Day on Easy and 2.65 times Day on Medium. On Hard the ratio was 1.04. Many fragile heroes fell before reaching the first night. Compare repeated starts with the same hero before considering a global damage change.

Second, compare Ghost, War Marine and Robot in the same locations. On Medium, eight of twelve Ghost trials and nine of twelve War Marine trials reached the 40-minute limit. All twelve Robot trials ended earlier. Several Ghost runs spent an entire cycle without a close threat. In a replay, the player remained mobile in an enclosed area while nearby hunters lacked a clear approach. Cover and valid Phase walk escapes remain possible. Test whether the resulting hiding places feel fair and whether shields provide too much protection when chained.

The clock regression covers all 64,000 selectable schedules. The graphics regression renders 30 HUD-free frames across short, standard and long schedules, including real filter toggles. Game balance has only been measured on the standard preset with one shorter cycle as a diagnostic. The test environment used software OpenGL. Desktop input feel, physical GPU speed, audio hardware and human difficulty are open playtest questions.

## Reproduce the study

From the extracted game directory on x86-64 Linux, run the following. The first command uses the new simulation mode without an SDL window. Times on the command line use seconds for the clock and minutes for the trial cap.

```sh
sh Build/run.sh --balance medium --runs 33 --minutes 30 --jobs 4 > medium.csv
python3 -B tools/survival_report.py --heroes medium.csv > medium.md
sh Build/run.sh --balance medium --cycle 90,30,60 --runs 12 --jobs 4 --minutes 12 > custom.csv
JOBS=4 ./tools/survival_trials.sh Build/Ubuntu/trials
cp docs/lab/medium-control.csv Build/Ubuntu/trials/
python3 -B tools/survival_dashboard.py Build/Ubuntu/trials Build/Ubuntu/report.html
```

The study script tests Medium first. Use `--balance` as the first option and supply a tier. Set `--character 1..33` for a fixed hero, `--travel 1..9` for the spawn, `--no-traits` to disable class input and `--profile beginner|ordinary|experienced|expert|exploit` to vary the policy. Trial index starts at `--first` and the world seed is `--seed` plus index times `--stride`. Worker count changes throughput. The same seeds produce the same ordered CSV on this build. Without a specified limit, Easy uses ten cycles, Medium four and Hard three, rounded up to whole minutes.

The simulation runs at 120 Hz. The ordinary bot samples enemies at 20 Hz, waits 250 ms to react, aims from a 150 ms history, applies angular error and limits tap input to six per second. Scares interrupt observations and new decisions. The bot uses normal movement, charges, attack handlers, class traits, cover, flight, cooldowns and hit tests. Timing counters for guard and trait activity are sampled before input and can miss the activation tick. These are simulated trials with no rendering overhead or human reactions.

The tuning table lives in `src/fauna.cpp`. Growth, grace and healing limits live in `src/pacing.hpp`. Clock limits and defaults are in `src/clock.hpp`. See [development notes](../DEVELOPMENT.md) for the complete test commands. The [control report](HouseRunner-Balance.md) retains the older fixed-target and defender tests for comparison.
