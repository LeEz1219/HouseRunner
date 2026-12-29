# HouseRunner v0.9.0 · Balancing methods

[Windows UE5 Rebuild](README.md) · [Windows replays](#the-windows-replays) · [Release checks](UE5/VERIFICATION.md) · [Windows project](UE5/README.md) · [Quick player guide](UE5/PLAYER_GUIDE.md)

[Game AI](04-GameAI-Deep-Dive.md) · [Run data](docs/encounters/) · [Survival tables](docs/encounters/validation.md) · [Build and test](06-Build-TheGame-.md)

[Damage](#damage-breakpoints-and-the-first-input) · [Progression](#incoming-damage-recovery-and-daily-progression) · [Calibration](#isolated-calibration) · [Player model](#simulated-player) · [Statistics](#5-statistical-methods) · [Reproduction](#6-reproduce-and-audit-the-results) · [Future studies](#7-proposed-next-study)

**Scope of the data.** The Windows release gives us a continuous Survival check and a short exercise at each landing with the two larger packs. The [baseline](docs/lab/) and [Director trials](docs/encounters/) give us individual runs, paired comparisons and censored outcomes. Keep the three sources separate. The CMake commands, bot policies, CSV files and fitted intervals in this chapter belong to the SDL2 build. No comparable v0.9.0 population study accompanies the Windows build.

## What changed, and how much?

### The Windows replays

Suppose a log says that Solwing reached dawn with 66 HP. Before treating that as a measure of difficulty, ask which fight was allowed to count. The [Windows harness](UE5/Source/HouseRunner/Private/Game/RunnerChecks.cpp) asks for **one** uninterrupted qualifying day. Its second exercise asks whether **every** starting position can run through the early encounter or end in a valid defeat. A defeat can satisfy the second check.

| Exercise | Fixed conditions and stopping rule | [Recorded result](UE5/VERIFICATION.md#current-windows-build) |
|---|---|---|
| `continuousDay` | Easy, seed `0x41524941`, standard 300 / 180 / 120 s, 100% body and hitbox. Try hero indices 4, 12, 16, 6, 0 and 14 in order. Stop at the first complete day. | Solwing, index 4, reached dawn after 72,000 consecutive steps with 66 HP, 55 kills and 11 scares. |
| `packStarts` | Medium and Hard, nine landings each. Set the starting location before launch. Use the base seed plus `9 × tier + landing` with tiers 1 and 2 and landings 0 through 8. Stop each run at defeat or 45 s. | 18 starts, 84,520 steps in total, 15 defeats. The other three reached the time limit. |

**These totals belong to the published package.** The current source plays the same seeds out differently and gives [one result on every tested host](UE5/VERIFICATION.md#one-replay-on-every-host). Solwing reaches dawn with 96 HP, 54 kills and 11 scares, and the 18 starts cover 84,779 steps with 15 defeats. No balance value changed. The gap between 66 and 96 HP for one seed shows how little a single run says about difficulty. The worked figures below use the published totals.

**What can we recover from the second line?** At 120 Hz the maximum exposure is $18 \times 45 \times 120 = 97{,}200$ steps. The observed exposure is $84{,}520 / 120 = 704.33$ s. Dividing by 18 gives **39.13 seconds** observed per start, counting a survivor at the 45-second limit. This is the mean of the capped times for these fixtures. For a survival analysis the three survivors are right-censored at 45 s. There is no observation of their next 555 s to dawn. The totals do not say which difficulty or landing accounts for each loss. They cannot supply a Medium median, a Hard survival curve or a human success rate.

A kill also answers two questions. It removes a current threat and it refreshes the kit. In a continuing match a fallen hunter can return. Easy starts with ten hunters, so the 55 kills already rule out interpreting that number as a count of distinct opponents. To estimate sustained pressure collect each return, first contact and removal time.

### Earlier apartment trials

A stationary defender won every recorded isolated tracking duel. In the apartment a later bot could spend a full cycle without a nearby threat. Those findings pointed to different problems. The first measures what happens **after** the opponent is in range. The second measures whether contact happens at all. Improving navigation while leaving full-hit damage alone shortened the ordinary Medium bot's median survival from 1.95 to 1.25 cycles in the matched baseline-to-release comparison. The comparison includes changes to collision and pacing as well. It cannot identify the separate effect of each change.

This chapter separates the inherited experiments, the release verification, and proposed future studies. A “day” in the quantitative results is a complete cycle including Afternoon and Night. One standard cycle is 600 active seconds. All percentage and lifetime estimates here describe scripted play under specified conditions. No representative human survival rates are available.

| Ordinary bot, traits enabled | Target median cycles | Estimated median | Approximate 95% bounds | Reached first dawn | Alive at time limit |
|---|---:|---:|---:|---:|---:|
| [Easy](docs/encounters/easy.csv) | 3–8 | 3.93 | 3.56–4.72 | 89 / 99 | 11 at 100 min |
| [Medium](docs/encounters/medium.csv) | 1–2.5 | 1.25 | 0.99–1.56 | 57 / 99 | 2 at 40 min |
| [Hard](docs/encounters/hard.csv) | 0.4–1.2 | 0.68 | 0.58–0.80 | 20 / 99 | 0 at 30 min |

The point estimates lie inside the historical design bands in [`TARGETS`](tools/survival_report.py). The Medium interval extends below one cycle. Hard's estimated 20.2% first-dawn survival sits close to the lower edge of the proposed 20–50% range. Retain the tuning for the baseline release and prioritize the first Hard afternoon and the class comparisons below for human observation. Neither a median in range nor passing tests establishes an ideal subjective experience.

## 1. Define the design constraints

Balance is a distribution over hero, opponent roster, policy, seed, spawn, clock and platform. The fixed reference experiment uses 33 equally represented heroes at 100% scale and hitbox, coffee table spawn, ordinary player policy, traits enabled, and a 300/180/120 s schedule. That mix weights the five Kaiju more heavily than any four-member class. An equally weighted class population would answer a different question.

The design imposes several distinct conditions.

1. **Legible combat.** Players should be able to predict the result of a clean hit. Test integer damage and overlapping casts before looking at averages.
2. **Escapable pressure.** A monster can investigate from another room. Cover must still block visual acquisition and attacks. Time without contact is as important as the number of calls sent.
3. **Meaningful recovery.** Kills return the kit. A large enough reward can sustain a chain of free casts. Healing and guard occupancy need independent measurements.
4. **Difficulty separation.** Preset median bands and first-dawn probabilities reflect different goals. A tier can hit its median and still have an unacceptable early death spike.
5. **Stable rules.** A hero switch, room breach, custom schedule, controller refresh or frame-rate change should not silently redefine the experiment. Use the same physics and input paths as gameplay.

Exploration enables free abilities and ordinarily disables wildlife. It is useful for learning skills and scenery. Exclude it from the survival curves. Separate clock tests from pacing tests, and keep hardware latency measurements separate from simulation seconds.

## 2. Model the levers before tuning them

### Damage breakpoints and the first input

For v0.9.0 read [Damage::attack and ultimate](UE5/Source/HouseRunner/Private/Game/damage.cpp), [Fauna::blast](UE5/Source/HouseRunner/Private/Game/fauna.cpp), [the starting population and HP](UE5/Source/HouseRunner/Private/Game/fauna.hpp), [the roster](UE5/Source/HouseRunner/Private/Game/roster.hpp) and [the skill clocks](UE5/Source/HouseRunner/Private/Game/session.hpp). The corresponding v0.2.0 sources are [damage](src/damage.cpp), [wildlife](src/fauna.cpp), [roster](src/roster.hpp) and [clocks](src/session.hpp). The next table gives the counts implied by the rules. A script that misses its intended contact will give a different answer.

| Consequence at the start of day one | Easy | Medium | Hard |
|---|---:|---:|---:|
| Maximum selected species | 10 | 25 | 40 |
| Fresh animal HP | 120 | 160 | 200 |
| Tap or partial charge, 20 damage | 6 | 8 | 10 |
| Full charge, 60 damage | 2 | 3 | 4 |
| Secondary, 30 damage | 4 | 6 | 7 |
| Ultimate, 120 damage | 1 | 2 | 2 |
| Full ultimate followed by taps | 0 taps | 2 taps | 4 taps |
| Kill healing / dawn healing | 1 / 20 | 1 / 15 | 0 / 15 |

With constant full damage $a>0$, no healing or other sources, a target of health $H$ needs $n=\lceil H/a\rceil$ contacts because $(n-1)a<H\le na$. An HP change from 120 to 121 therefore doubles the isolated number of unboosted ultimates required. The nonlinear jump is the reason to report actual breakpoints whenever tuning HP. Hard has more HP than Medium but still needs two such ultimates.

For an attack with first windup $W$, subsequent fire interval $C+W$ and equal impact delay $\delta$, the ideal first-input kill time is

$$
T_{\rm kill}=W+(n-1)(C+W)+\delta .
$$

Use actual tick counts for $W$ and $C$. A tap has zero windup and 12 ticks of primary recovery at 120 Hz. On Medium eight immediate taps take at least $7(12)/120=0.7$ s in the fixed, unboosted, single-skill test. The first input occurs at tick zero. For a full charge, $W=\lceil120\cdot \mathrm{wind}\rceil/120$ s. Secondary and ultimate cooldowns are 120 and 2,400 ticks. An early full charge before contact changes the time origin. Multiple timed projectiles can have different delays. The equation is a diagnostic model for the stated conditions.

The result at the edge of a blast is different. Let $r$ be the nonnegative distance to the target envelope, $R$ the splash radius and $A$ the nominal power. A non-direct valid contact inside the radius deals approximately

$$
a(r)=\left\lfloor A\left[1-0.6\mathrm{clip}_{[0,1]}
\left(\frac{3r}{\max(R,0.0001)}-2\right)\right]+0.5\right\rfloor .
$$

The inner two thirds receive full strength. A 60-point blast at the rim gives 24, too little to interrupt a normal windup. A delayed direct hit must still intersect the contact envelope. A tested target behind intact cover receives no splash through the wall. A successful mosquito strike can restore 7 HP to the mosquito.

**One cast versus many visual effects.** An actor keeps a 16-entry ring of recent volley IDs and credited power. For a resident ID with prior credit $m$, another contact of power $a$ applies $\max(0,a-m)$ and leaves credit $\max(m,a)$. Induction gives total damage equal to the maximum valid contact while that ID remains in the ledger, even if a graze arrives before a direct hit. The bound depends on the ID remaining resident. Stress tests for a new long-duration projectile should interleave at least 16 other damaging casts against the same actor before its last echo. Ordinary taps still damage a flinching enemy. Poise prevents repeated flinches for 1.5 s. Interrupting a vulnerable committed attack requires at least 60 **applied** damage.

### Kill resets, class incentives and flight

**Check the order on Windows.** In [World::attack and World::ultimate](UE5/Source/HouseRunner/Private/Game/world.cpp) a successful cast sets its recovery before `refreshOnKill` compares the kill counts. A delayed contact gets a second comparison around `d.step`. For example, spending an ultimate on a fresh Medium opponent leaves 40 HP after a full hit. A clean 60-point primary can pay back both cooldowns. On Hard the same pair leaves 20 HP and pays back neither. If two enemies die to the same cast on Medium, the heal request is two points. At 99 HP only one can be credited. Record requested healing separately from the health actually restored.

[`World::refreshOnKill`](src/world.cpp) heals per credited kill, refreshes all weapon timers and the complete tank, and zeroes the trait cooldown. The active effect can continue. The player receives the cooldown reset even on Hard where the per-kill HP reward is zero. A simultaneous multi-kill pays for each kill with one refresh of the kit. Immediate and delayed weapon paths both check kill counts.

A full tank holds 9,600 integer units. Normal flight and hover cost 20 per powered tick. Sprint without hover costs 35. Emptying from full takes 480 or $\lceil9600/35\rceil=275$ ticks respectively. Passive refill adds 16 units each tick, 600 ticks or 5 s from empty. Depletion prevents powered reuse until full. A kill, active trait or an early stop can change observed uptime.

| Class and effect | Active / recovery, s | Potential balance failure and measurement |
|---|---:|---|
| Kaiju · Titan surge | 6 / 18 | 1.45× attack reach/coverage where applied and 1.5× monster damage. A 180-point ultimate passes the Medium one-cast threshold. Track overkill, cluster size and reset chains. |
| Cthulhu Creature · Dread call | 4 / 21 | Freezes eligible visible opponents in a radius of 0.32 m times scale and requests 10 HP per affected animal. Record target count, actual heal and time for the pack to return. |
| Robot · Overclock | 7 / 20 | Double charge increments, triple weapon cooldown progress and boosted passive fuel recharge when not flying. A bot capped at six input actions per second may waste extra throughput. Measure unused ready time. |
| Fantasy Creature · Second sun | 8 / 24 | Requests 35 HP and restores the tank. Active thrust bypasses fuel expenditure. Record both HP restored and flight extended after pool exhaustion. |
| War Marine · Bulwark | 5 / 20 | Blocks incoming damage. Measure guard duty cycle, longest continuous guard, prevented damage and post-shield exposure. |
| Aliens · Veil | 7 / 19 | Suppresses cues until expiration or attack. Compare quiet time with the continuous gap, which includes cloak. |
| Ghost · Phase walk | 4 / 16 | Guard plus obstacle traversal. Record valid escapes, fallback returns, and whether a protected pocket remains inaccessible after exit. |
| House Pet · Zoomies | 8 / 18 | Enhanced sprint and jumps, immunity to slows while active. Measure distance from the nearest attacker, terrain impacts and escapes per use. |

Recovery starts at activation. Without a reset, repeatedly activating Bulwark at the earliest interval gives a nominal duty fraction $5/20=0.25$ (25%). An active kill policy can exceed it. A rough model with independent Poisson kill rate $\lambda$ gives an expected time to a fresh cooldown of

$$
\mathbb E[\min(T_{\rm kill},C)]=\int_0^C e^{-\lambda t}\ \mathrm{d}t
=\frac{1-e^{-\lambda C}}{\lambda}.
$$

This model deliberately ignores clustering, aim, trait duration, resource choices and the fact that spending the ultimate can itself cause the next kill. For a single instant cast that independently produces a reset with probability $p$, a hypothetical unlimited geometric chain has expected length $1/(1-p)$ including the initial attempt. The sensitivity $1/(1-p)^2$ grows rapidly near one. Neither formula is fitted to the game. They explain why a 20 s nominal cooldown can be a poor predictor of real usage and why reset-chain tails belong in telemetry.

### Incoming damage, recovery and daily progression

In the rebuild [balance::levels](UE5/Source/HouseRunner/Private/Game/fauna.cpp) supplies base tier parameters. [Pacing::morning](UE5/Source/HouseRunner/Private/Game/pacing.hpp) transforms them using completed cycle count $n=\mathrm{day}-1$. Compare the [v0.2.0 level table](src/fauna.cpp) and [morning update](src/pacing.hpp). Both pairs agree at this revision. The [replacement surfaces](04-GameAI-Deep-Dive.md#which-apartment-does-a-hunter-search) can still change the time of first contact.

| Base parameter | Easy | Medium | Hard |
|---|---:|---:|---:|
| Bite multiplier $b$ | 1.55 | 1.90 | 2.15 |
| Sense multiplier | 0.97 | 1.00 | 1.10 |
| Hunt speed $v$ | 1.44 | 1.49 | 1.58 |
| Local recruitment $j$ | 0.40 | 0.60 | 0.75 |
| Quiet threshold in seconds | 20 | 18 | 15 |
| Nominal Day / Afternoon / Night wave interval in seconds | 54 / 34 / 17 | 58 / 30 / 15 | 45 / 30 / 15 |
| Night group $g$ | 3 | 4 | 4 |

$$
\begin{aligned}
B_n &= b\min(2.5,1+0.08n), & V_n &=v\min(1.15,1+0.01n),\\
J_n &= \min(0.95,j(1+0.05n)), & \tau_n &= \max(0.48,1-0.05n),\\
G_n &= \min(7,g+\lfloor n/2\rfloor), &
H_n &= \mathrm{round}(H_0\cdot 1.05^{\min(32,\lfloor n/3\rfloor)}).
\end{aligned}
$$

Here $\tau_n$ scales wave intervals and the quiet threshold. Movement reports have their own clock. Group size is a request subject to eligibility and Director limits. At dawn an uninjured survivor at the old maximum moves to the new maximum. Injured animals retain their remaining HP. Defeated selected species can respawn. Unselected slots stay empty. The first growth step occurs at the start of day four. Easy then reaches 126 HP, changing clean counts to seven taps, three full charges, five secondaries and two ultimates.

For daylight length $D$, the first protection interval is $\min(30,0.3D)$ s and later ones $\min(35,0.3D)$ s. With elapsed time since dawn $t$, the day-one wake factor is

$$
w(t)=0.4+0.6\min(1,t/\min(240,0.8D)).
$$

Later wake is one. The shorter later ramp $\min(55,0.8D)$ still affects early wave scheduling and slot counts. A species with raw damage $a_i$ inflicts `clamp(lround(a_i × B_n × w), 1, 42)` on a successful, unguarded strike before clipping at the player's remaining health. At the end of standard first grace on Medium, $w=0.475$. A 19-point yellowjacket hit then costs 17 HP, rising to 36 at full wake. A 29-point brown rat hit already reaches the 42-point cap at full wake. Raising the multiplier further has no effect on that capped contact. The shrew can resolve two separate contacts. Night also multiplies search and chase speed by 1.18 and changes the sensor profile as detailed in [the AI guide](04-GameAI-Deep-Dive.md).

There is no passive Survival regeneration. Trait healing shares a 35 HP budget per cycle across classes and hero switches. Spending a 35-point heal at 97 HP consumes three points. Ordinary kill healing and dawn recovery use separate limits. For $K$ kills, $n$ completed cycles, tier healing values $h_k,h_d$, and actual trait recovery $R_t$,

$$
R_t\le35(n+1),\qquad
R_{\rm total}\le h_kK+h_dn+35(n+1),\qquad
H_{\rm player}=100+R_{\rm total}-D_{\rm applied}.
$$

The first two bounds follow by summing finite per-cycle allowances and rewards. The equality follows by telescoping the recorded health changes. Overheal is excluded and lethal damage is clipped. `prevented` is nominal damage absorbed by guard and never enters this identity. The lab asserts the identity on every trial. The 297 archive rows also satisfy phase-sum equality and reconstruct a final HP in range with zero exactly on death.

### Destruction, clock and jump scares

**UE5 Rebuild** · Count the revision of the [damage ledger](UE5/Source/HouseRunner/Private/Game/damage.cpp) and the time of lost support. The last moving fragment can disappear much later. Its lifetime measures a [Chaos effect](UE5/Source/HouseRunner/Private/RunnerPawn.cpp). A useful matched observation is the interval between the lost support and a hunter's first successful replan, with the same player motion and starting layout in the control. Also record trials in which no replan is requested.

**CMake checks and shared timer model.** The following CMake fixtures describe the earlier validation. For the Windows definitions see [CycleSettings](UE5/Source/HouseRunner/Private/Game/clock.hpp) and [ScareTrack](UE5/Source/HouseRunner/Private/Game/session.hpp).

A weapon can shorten future routes or remove a support under the player. [Durability checks](tests/durability_test.cpp) use 240-point destructible units, shared compact props, localized partition damage, supported stacks, repair and unaffected permanent geometry. The real apartment test examines the coffee table and a partition after one and two unboosted Shockwaves. Logging only kills hides these changes to the arena. Record geometry revision, failed approaches and unintended falls when comparing a new area attack.

Each phase can take 40 values from 30 through 1,200 s by 30 s. [Session tests](tests/session_test.cpp) check all $40^3=64,000$ schedules for exact phase boundaries, display rounding, snapshot behavior and long integer clocks. This exhaustive check covers timer arithmetic. Balance data cover a much smaller set of schedules. Shorter cycles increase the number of dawn heals, refill opportunities, protection periods and HP stair steps per real minute. Compare survival in seconds alongside cycles.

The scare scheduler [`ScareTrack`](src/session.hpp) draws integer ticks equivalent to a gap of 22 s through $\min(92,299-g_{i-1}-g_{i-2}-g_{i-3})$ s. Missing initial gaps are zero. Since $3\times92=276$, the upper bound is always at least 23 s. Every four successive intervals sum to at most 299 s. A five-minute active-play window beginning immediately after any start therefore contains the next four starts, and the initial window has the same bound. Each scare lasts 174 ticks (1.45 s), uses a separate random stream, and deals no direct damage. It disrupts the bot's decisions. One recorded scheduler test exercised 512 half-hour seeds, all 30 IDs and 16,219 starts, with a maximum four-gap span of 298.992 s. Distribution implementations can vary by toolchain. Treat the inequality as the invariant.

## 3. The test ladder and its limits

### Separate a rule check from a full day

In the Windows [Survival fixture](UE5/Source/HouseRunner/Private/Game/RunnerChecks.cpp), find the assignment to `g.fauna.enabled` before measuring a cooldown. Wildlife is disabled to prevent an accidental kill from clearing a timer. The test then puts a one-HP target at the hero, sets fuel to one unit and fires a ready ultimate. Full fuel and cleared recovery show that the reset happened. The placement supplies no estimate of how often the attack lands.

The clock fixture moves to one step before Afternoon, Night and dawn. At the Medium dawn it sets health to 50 and requires 65 after the transition. The flight fixture empties a normal tank across 480 powered steps after the takeoff hold, then checks the 600-step refill. These operations isolate boundaries cheaply. In `dayAttempt` the clock advances one step at a time. It must visit all three phases, keep the run eligible, count at least eight scares and reach Day 2 alive. Moving a clock directly to the boundary would remove the evidence that the intervening steps work.

### Calibration and regression fixtures in v0.2.0

### Isolated calibration

[`combat_fixture.hpp`](tests/combat_fixture.hpp) creates a protected floor with the normal damage and motion routines. [`balance_test.cpp`](tests/balance_test.cpp) runs Medium first, then Easy and Hard. In the fixed test a carpenter ant is positioned in a full-strength patch of the selected attack. Freeze actor motion, advance delayed weapon impacts at 120 Hz, and check per-cast damage, exact kill count and the expected number of casts. There are $33\times4\times3=396$ conditions.

| First input to kill, seconds across 33 heroes | Taps | Full charges | Secondary | Ultimate |
|---|---:|---:|---:|---:|
| Medium | 0.700–1.067 | 2.150–4.100 | 5.000–5.225 | 20.000 |
| Easy | 0.500–0.867 | 1.400–2.775 | 3.000–3.225 | 0.000 |
| Hard | 0.900–1.267 | 2.900–5.425 | 6.000–6.225 | 20.000 |

The tracking fixture uses seed 17643 to select a roster for each tier. Place one live opponent 13 cm away horizontally with all others disabled. The player stands still, reacts after 350 ms, then fires four taps per second at the center observed 100 ms earlier. No dodges, aiming lead, class effects or secondary attacks are used. Test each hero against each selected animal in three lighting modes for up to ten seconds. This harness starts `Fauna` without `morning`. It uses the isolated combat settings, including base damage, and does not activate the full Survival pacing controller.

| Tier | Kills / trials | Median kill time | p90 among kills | Mean casts | Mean net HP loss | Ended below 100 HP |
|---|---:|---:|---:|---:|---:|---:|
| Medium | 2,475 / 2,475 | 2.192 s | 2.958 s | 8.92 | 12.99 | 2,242 |
| Easy | 990 / 990 | 1.692 s | 2.442 s | 6.79 | 11.35 | 745 |
| Hard | 3,960 / 3,960 | 2.692 s | 3.717 s | 11.13 | 15.83 | 3,906 |

[Raw calibration rows](docs/balance.csv) · [Summary by phase](docs/balance-summary.txt) · [Historical design discussion](docs/HouseRunner-Balance.md)

The fixed test intentionally optimizes aim and attack placement. The live duel gives the bot the opponent center from history even when a human might lose track. A 100% win rate establishes that an accurate isolated defender is strong under this protocol. Whole-run survival also depends on target acquisition, cover, density, player decisions, terrain loss, simultaneous attacks and fatigue.

### Behavioral regression tests

| Check | What a failure would mean |
|---|---|
| [Combat](tests/combat_test.cpp) | Each of 33 heroes must deal the correct damage on taps, 99.9% charge, full charge, secondary and ultimate. Check empowered casts, gestures with different geometry, overlap, stagger, multi-kill counting and cover before tuning effects. |
| [Traits](tests/trait_test.cpp) | Validate all eight class behaviors, pause, activation and expiry, character changes, rebinding, stealth, phase exits, protection and repeated actions across modes. |
| [Pacing](tests/pacing_test.cpp) | Exercise grace, warmup, attribution by phase, multi-kill rewards, daily trait caps, preservation of wounded animals, dawn and safe refill. Day 1,000 and day 100,000 should share capped growth parameters. |
| [Fauna](tests/fauna_test.cpp) and [Director](tests/director_test.cpp) | Verify roster quotas, sensory contrast, interruption, stalled-job handoff, contact gating, withdrawals and cross-room physical hits. |
| [Navigation](tests/navigation_test.cpp) and [climbing](tests/climb_test.cpp) | Detect shortcuts through solids, missing supports, broken doorways, stale blockers, blocked hops and invalid grip after destruction. |
| [Statistics](tests/survival_stats_test.py) and [encounter comparison](tests/encounter_study_test.py) | Validate ties, censoring, landmark uncertainty, exposure, cohort identity and ordering, malformed files, duplicated trials, output safety and matched comparisons. |

### Historical apartment measurements

Earlier reports are useful controls when read with their own rules and output schemas.

- [Idle and wandering trials](docs/patrol-trials.csv) ran three seeds per behavior and tier. None of these 18 historical unarmed sessions reached dawn. The [patrol fixture](tests/patrol_test.cpp) calls the lower-level fauna API, so it cannot substitute for the current Survival experiment.
- [One-day defenders](docs/survival-trials.csv) used stationary Cindercrest, seeds 311–319 paired with nine starts, a 10 Hz HUD check, 400 ms reaction, Shockwave inside 11 cm and at most 3.33 taps/s. All 27 historical runs reached dawn. [Three-day Medium extensions](docs/medium-endurance.csv) recorded 177 kills and 720 incoming damage across 4.5 simulated hours under earlier healing rules. One seed per spawn confounds location with the draw.
- [The old Medium control](docs/lab/medium-control.csv) kept all 33 tuning runs alive to 30 minutes. The [baseline pairing](docs/lab/medium-paired.csv) kept 15. These use adjacent seeds beginning at 31001. The bot's initial random state forces the low bit to one, so some adjacent seeds share a bot stream. The main comparison uses a larger stride.
- [Six baseline diagnostics](docs/lab/diagnostics.md) used 33 Medium runs apiece. Among the corresponding ordinary preset rows 27 reached dawn. Beginner reached it once, Experienced 32 times, Expert and Exploit 33 times each. Disabling ordinary class use reduced first-dawn survival to 13/33 and the estimated median from 1.86 to 0.94 days. The sixth cohort used a short clock. These are **historical** policy sensitivity checks. The 297 preset, 33 tuning and 198 diagnostic runs sum to 528 runs of that generation, with repeated seed identities.
- [The Director report](docs/Director.md) records an intermediate Easy median of 2.98 cycles with the earlier 1.68× bite multiplier. It was reduced to 1.55× as contact became more frequent. The intermediate run-level data are absent, so its median is a recorded observation and cannot establish the isolated treatment effect.


## 4. Full-session experimental design

### What the Windows player can see

Every 12 steps the day script reads the centres of living opponents and tests for an unobstructed line within 1.5 m. It converts the nearest direction into relative mouse input. At 30-step intervals it considers a class action, ultimate, secondary and primary. It can know the target position while an apparition covers the screen. Movement goes directly into `tick`. For Solwing it alternates lateral direction every 210 steps, moves backward inside 0.30 m and considers Second sun at 80 HP or below.

The shorter starts use a different policy. They request a jump every 360 steps, secondary every 180 steps and reverse forward input every 300 steps. They also change the seed with the landing. A comparison of two landings would change two inputs at once. To estimate a location effect, cross each landing with the **same** set of seeds at a fixed tier, hero and policy. Keep the original 18 starts as separate regression cases.

The following player model, cohorts and statistical estimates refer to the **CMake simulation laboratory**. Its reaction delays and scare responses cannot be assigned to the Windows scripts.

### Simulated player

[`survivalLab`](src/lab.cpp) constructs a fresh [`World`](src/world.hpp) per trial against apartment collision data. [`PlayerBot`](tests/player_bot.hpp) owns its random stream, uses the same controls as the game and advances `World::step` at 120 Hz. No renderer, sound or settings exist in the lab. It observes every six ticks, or 20 Hz. A scare clears the target and blocks new observation, aiming, weapon choices and escape initiation. Already-started movement and flight sequences can continue.

| Profile | Reaction, ticks | Aim lag, scans | Minimum cast interval, ticks | Error per axis | Maximum turn, rad/s | Flee below HP | Lift gap, ticks | Escape draw |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Beginner | 54 | 6 | 40 | 5° | 2.6 | 20 | 1,200 | 10% |
| Ordinary | 30 | 3 | 20 | 2° | 4.1 | 35 | 960 | 36% |
| Experienced | 22 | 2 | 18 | 1.2° | 5.6 | 48 | 720 | 61% |
| Expert | 14 | 1 | 14 | 0.5° | 7.4 | 60 | 540 | 82% |
| Exploit | 4 | 0 | 12 | 0° | 11.0 | 75 | 300 | 100% |

The ordinary policy has 250 ms reaction, a 150 ms history lag and a nominal cap of six cast decisions per second. Changing target refills its history with the new observation. Error refreshes every other scan. The bot considers unobstructed animals within 62 cm that are on screen or have a nearby threat cue. It uses a coarse 22.5° bearing for off-screen cues. Priority starts with distance and subtracts 14 cm for aggression, 5.5 cm for the existing target and 7 cm for Attack. The bot reads game state directly for these signals, including the center of a visible animal. Human identification, visibility under filters, panic, input lag and distraction are imperfectly represented.

The policy attempts an ultimate inside 19 cm when several enemies are close, the target is within 9 cm, or skill level is at least Experienced. Otherwise it can use a secondary inside 11.5 cm, release a charge, or tap on alignment. It begins a charge beyond 32 cm. It uses health and class predicates to decide trait activation, waits through Veil, turns while roaming, and considers flight during urgent danger or when stuck. Ordinary and stronger bots can bypass the random escape check when stuck. Even identical initial seeds quickly yield different actions when the game changes. A replay with this policy is a closed-loop experiment.

### Cohorts and controls

For zero-based index $i=0,\ldots,98$, world seed is $83003+7919i$ and the hero is entry $i\bmod33$. Both generations use three passes over the roster on each tier. The coffee table is `--travel 2`. Each tier has 99 unique seed IDs. The same IDs recur across tiers, so the 297 matched pairs are not 297 mutually independent seed draws. Limits are identical within tier and long enough to cover a common 30-minute analysis horizon. Use separate grouped reports for each revision.

An additional [33 short-clock runs](docs/encounters/short-cycle.csv) use Medium, 90/30/60 s, a 12-minute limit, seed 1441301 and stride 7919. All 33 reached the first three-minute dawn, 14 reached the cap, and the estimated median was 3.79 short cycles, about 11.4 minutes. A larger number of short cycles need not imply a longer real-time lifetime. This study uses a distinct seed sequence from the [older short-clock cohort](docs/lab/short-cycle.csv), so direct pairing would be invalid.

### Reading the CSV correctly

| Fields | Interpretation and caveat |
|---|---|
| `difficulty, seed, hero, class, profile, traits_enabled, spawn` | Pair on all design fields and game clock, then check limit. Do not pair by row number after sorting a spreadsheet. |
| `day_s, afternoon_s, night_s, limit_s, seconds, died` | Full schedule, censor time, elapsed time and event indicator. A zero in `died` means the run was alive when observation stopped. |
| `damage, day_damage, afternoon_damage, night_damage, healing, trait_healing, prevented` | Actual loss and restoration. Trait healing is a subset of healing. Prevention is separate. |
| `trait_s, guard_s, max_guard_s, flight_s, max_flight_s, flights, traits` | Sum or longest duration of observed effects, flight entries and trait activations. Guard and trait are sampled before input, flight after the step. |
| `kills, taps, charged, secondaries, ultimates, ult_kills, max_chain` | Bot-side cast counts. Ultimate kills are credited during the immediate action. The chain counts consecutive kill-producing ultimate casts separated by less than nominal cooldown. A miss or a long delay breaks the chain. |
| `hunts, attacks, hits, killer` | Chase entries, committed windups, damaging contacts and final attacker. A repeated sighting can cause another chase. One shrew attack may hit twice. |
| `dispatches, remote_calls, remote_orders, unsensed_calls` | All successful call events, global events alone, global recipients including refreshes, and global events with no stored sight/hearing. A call can produce several orders. |
| `routes, replans, reroutes` | Accepted plans including partial approaches, counted stalls or geometry invalidations, and releases of failed global jobs. A release need not immediately produce a replacement. |
| `quiet_s, long_gap_s` | Largest within-day gap versus continuous gap. Only the latter spans dawn and includes Veil. The within-day timer counts grace. |
| `searches_s, contact_s, relief_s, peak_menace, scares` | Pack-level time with any radio search, qualifying threat, or active reinforcement hold, maximum controller value, and scare starts. Different actors can make these intervals overlap. |

## 5. Statistical methods

### Time to defeat under administrative censoring

Let $T_i$ be time to defeat, $C_i$ the trial limit, $X_i=\min(T_i,C_i)$ and $\delta_i=I(T_i\le C_i)$ the observed death indicator. Throwing away survivors biases duration downward. Counting the cap as a death creates an artificial deadline. [`Curve`](tools/survival_report.py) instead groups observation times, keeps all tied cases in the risk set for deaths and removes censored observations afterward.

At distinct times $t_j$, with $n_j$ still at risk just before and $d_j$ confirmed defeats, estimate

$$
\widehat S(t)=\prod_{t_j\le t}\left(1-\frac{d_j}{n_j}\right),\qquad
\widehat m=\inf\lbrace t:\widehat S(t)\le0.5\rbrace.
$$

This is the product of fitted conditional survival probabilities. With administrative censoring independent of latent duration conditional on the design, each step estimates survival given arrival at that time. For a single cap with no earlier censoring the factors telescope to the ordinary empirical proportion alive. At exactly 50% the software uses the first crossing. If no crossing occurs, report “not reached.” A final positive level does not identify survival beyond observable follow-up.

**Worked tie.** Four runs include a death and a censor at 30 s, then deaths at 50 and 70. At 30 s survival is $3/4$ and two remain at risk. At 50 s it falls to $3/8$. The median is 50 s. The restricted mean through 70 s is $30+20(3/4)+20(3/8)=52.5$ s. These cases are covered by [the statistics tests](tests/survival_stats_test.py).

Restricted mean survival time at horizon $h$ is

$$
\mathrm{RMST}(h)=\int_0^h S(t)\ \mathrm{d}t=\mathbb E[\min(T,h)] .
$$

The identity follows by integrating the indicator $I(T>t)$ from zero to $h$ and exchanging expectation and integration for a nonnegative function. Integrate the step curve exactly. With all limits at least 1,800 s the paired difference in 30-minute RMST is simply the mean of the per-pair truncated duration differences. The [validation tables](docs/encounters/validation.md) also show means through each tier's own cap. Those longer horizons cannot be used to compare tiers directly.

### Intervals and dependence

The report uses a nonparametric median interval. For $n$ independent samples from a continuous common distribution with median $m$, the number below $m$ is binomial with success probability $1/2$. Choose the largest $k$ with $\Pr\lbrace \mathrm{Bin}(n,1/2)<k\rbrace\le0.025$. Then order statistics $k$ and $n-k+1$ bracket $m$ except in the two tails. With 99 observations these are ranks 40 and 60. Substituting each censor time in the lower order statistic and infinity in the upper can only widen the interval because order statistics are coordinatewise nondecreasing. The script omits the interval when seeds repeat within a group or too few observations exist. A fixed hero mix, discrete tick times and reused development seeds qualify the interpretation. Read the numbers as uncertainty diagnostics under a sampling model.

For observed first-dawn outcomes let $\hat p=x/n$, $z=1.95996$. Solving the score inequality $n(\hat p-p)^2\le z^2p(1-p)$ for $p$ gives the Wilson limits

$$
\frac{\hat p+z^2/(2n)\ \pm\ z\sqrt{\hat p(1-\hat p)/n+z^2/(4n^2)}}{1+z^2/n}.
$$

The first-dawn intervals are 82.4–94.4%, 47.7–66.8% and 13.5–29.2% for Easy through Hard. These overlap the [proposed first-dawn bands](docs/Survival.md) of 85–98%, 50–75% and 20–50%. A repeated-seed or early-censored group cannot use this simple analysis without additional assumptions. To estimate mortality during the next 120 s conditional on reaching dawn, use $1-\widehat S(720)/\widehat S(600)$ on the preset. Estimates are 2.2%, 7.0% and 20.0%. Only 20 Hard trials reached that landmark.

### Unequal exposure and paired lulls

A close threat is an Attack in progress or a visible Alert or Chase within 38 cm. Detecting sound alone does not reset quiet time. Count an event when the **within-day** maximum reaches 180 s. The historical float accumulator can slightly exceed one complete cycle. The study validates the excess and clamps it to the shorter of elapsed time and 600 s. It rejects a telemetry overrun above the 0.25 s tolerance. The newer continuous measure is unsuitable for direct comparison against that historical field.

| Matched tier | Runs with ≥180 s lull, baseline → Director | Old only / new only | Median longest within-day gap, s | Mean survival through 30 min, min | Paired change, min |
|---|---:|---:|---:|---:|---:|
| Easy | 47 → 14 | 38 / 5 | 176.8 → 136.8 | 28.22 → 25.58 | −2.64 |
| Medium | 17 → 5 | 17 / 5 | 89.5 → 67.5 | 20.48 → 15.00 | −5.48 |
| Hard | 7 → 1 | 7 / 1 | 55.0 → 44.4 | 9.82 → 7.64 | −2.18 |

The change in the probability of observing a lull equals $(c-b)/n$ for $b$ old-only and $c$ new-only pairs. Medium changed by $-12/99=-12.1$ percentage points even though 22 pairs switched status in either direction. With independent exchangeable directions under a symmetry null, the smaller discordant count has two-sided exact McNemar probability

$$
\min\left(1,2^{1-b-c}\sum_{j=0}^{\min(b,c)}{b+c\choose j}\right).
$$

For Medium that gives about 0.0169. This is an illustrative calculation on reused tuning seeds, across several comparisons and under unequal time at risk. It does not establish a navigation-specific causal effect or independent confirmation. A single joint test pooling all tiers as independent observations would ignore common seed identities.

Across all tiers, the count fell from 71 to 20 of 297. An earlier death leaves less time to exhibit a long gap. Even limiting the comparison to pairs where both lived 180 s only guarantees a minimum observation window. For Medium that restriction keeps 98 pairs and still yields 17 versus 5 lulls. A stronger diagnostic compares [first-day baseline](docs/encounters/first-day-baseline.csv) and [first-day Director trials](docs/encounters/first-day-release.csv). Of 99 Medium pairs, 47 lived the entire 600 s in both. They had identical exposure.

| Metric over the same 47 complete pairs | baseline | Director |
|---|---:|---:|
| Median longest gap | 83.5 s | 64.7 s |
| Runs with a gap ≥180 s | 6 | 1 |
| Mean committed attacks | 39.70 | 45.26 |

For those pairs the median **within-pair change** in gap was −25.62 s and the mean was −37.99 s. The difference of the two marginal medians is −18.8 s. Those statistics answer different questions. Conditioning on survival selects a different population. To study the entire cohort, a future protocol should log time to first long lull with death as a competing event.

### Rates and class comparisons

Divide pooled event counts by pooled observed minutes. For elapsed time $t=qC+r$ with cycle $C$, phase length $\ell$ and phase start $a$, exposure is $q\ell+\min(\ell,\max(0,r-a))$. Sum this exposure over players before dividing phase damage. A five-minute survivor has zero Night exposure on the preset. Treat a zero denominator as missing.

| Per observed minute in the Director trials | Easy | Medium | Hard |
|---|---:|---:|---:|
| Chases | 6.69 | 11.64 | 16.09 |
| Windups | 2.68 | 4.60 | 6.26 |
| Damaging contacts | 0.31 | 0.55 | 0.70 |
| HP lost | 8.26 | 13.68 | 14.68 |
| HP recovered | 6.33 | 7.40 | 1.59 |
| Credited kills | 5.12 | 7.05 | 7.42 |
| Day / Afternoon / Night HP lost | 5.80 / 10.27 / 12.09 | 10.97 / 14.41 / 23.06 | 15.56 / 12.67 / 12.67 |
| Kills per ultimate | 0.85 | 0.66 | 0.56 |
| Longest observed ultimate chain | 27 | 34 | 9 |

The last two rows are per cast and a maximum, respectively. On Hard only 58.86 Night minutes were observed, compared with 527.15 Day minutes. The lower observed Night rate can reflect selection of resilient runs. The hazard faced by a given player at night requires matched exposures or an intervention on light, position and opponents.

A common 30-minute horizon makes the eight classes comparable on the same time scale. The table shows first-dawn counts followed by mean minutes alive through 30. Each class has 12 trials per tier except Kaiju with 15.

| Class | Easy | Medium | Hard |
|---|---:|---:|---:|
| Aliens | 12/12 · 25.08 | 5/12 · 11.43 | 4/12 · 8.84 |
| Cthulhu Creature | 12/12 · 28.85 | 7/12 · 16.02 | 1/12 · 7.33 |
| Fantasy Creature | 11/12 · 28.05 | 5/12 · 14.04 | 1/12 · 6.35 |
| Ghost | 10/12 · 24.40 | 9/12 · 16.20 | 3/12 · 8.07 |
| House Pet | 11/12 · 23.69 | 7/12 · 12.95 | 1/12 · 5.84 |
| Kaiju | 11/15 · 20.63 | 9/15 · 15.94 | 4/15 · 8.85 |
| Robot | 11/12 · 26.93 | 4/12 · 9.01 | 0/12 · 4.53 |
| War Marine | 11/12 · 28.26 | 11/12 · 24.19 | 6/12 · 11.03 |

The Medium War Marine–Robot difference of 15.18 minutes merits targeted review. Different heroes receive different seed sets here. The bot also pays different opportunity costs for a shield and increased firing speed. Before changing base damage, cross each hero with the same seed blocks, vary the bot's input cap, and observe players who actually use Overclock. A class-specific input experiment can distinguish unused throughput from weak weapons.


## 6. Reproduce and audit the results

### Recheck the Windows result

Use the [staged Development client](06-Build-TheGame-.md#check-the-windows-copy) and the [verification commands](UE5/VERIFICATION.md#repeat-the-checks). Keep the `-RunnerChecks -RunnerDay -nullrhi` log. Record the revision, final hero, any earlier defeats in the same line, health, kills, scares, number of starts, steps and losses. A `PASS RunnerChecks` without the day marker does not establish a completed day. A change in one of the totals deserves investigation even if the assertions pass. The harness checks invariants and prints the totals. It has no equality assertion against a kill count. On the current source, compare the line with the [recorded replay](UE5/VERIFICATION.md#one-replay-on-every-host).

For a new comparison retain the outcome and tick of each individual defeat or time limit. Record hero, seed, starting pad, tier, input policy, contact times and room revisions on the same row or in a keyed event log. Keep output apart from `docs/encounters`. The aggregate release message cannot be expanded back into those rows.

### Reproduce the v0.2.0 measurements

**Release preparation check.** On Ubuntu x86-64, the release-candidate simulation reproduced all 7,821 rows of the calibration CSV and the summary byte for byte. Fresh runs also reproduced all 297 ordinary preset session rows, 99 Medium first-day rows and 33 short-cycle rows byte for byte. Those 429 rows include repeated identities at different caps. The baseline was read from the archive. A repeat on another standard library, compiler or processor may diverge after a rounding difference, random distribution draw or tie. Cross-platform testing should also check the invariants, distributions and failure cases independently.

### Run the Ubuntu checks

Start at the repository root. Use a new directory for every candidate. The script below works with a POSIX shell and the [Ubuntu test dependencies](06-Build-TheGame-.md#checks-for-maintainers). `mktemp` keeps results out of the archived data. Run comparisons against the release values only when checking for unchanged behavior.

```sh
set -eu
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release -DHR_FULL_TESTS=ON
cmake --build Build/Ubuntu --parallel 4
ctest --test-dir Build/Ubuntu --output-on-failure
out=$(mktemp -d Build/Ubuntu/balance.XXXXXX)
printf 'Results in %s\n' "$out"

Build/Ubuntu/balance_test --csv > "$out/calibration.csv" 2> "$out/calibration.txt"
cmp docs/balance.csv "$out/calibration.csv"
cmp docs/balance-summary.txt "$out/calibration.txt"

./Build/Ubuntu/HouseRunner --balance medium --runs 99 --minutes 40 --seed 83003 \
  --stride 7919 --jobs 4 > "$out/medium.csv"
./Build/Ubuntu/HouseRunner --balance easy --runs 99 --minutes 100 --seed 83003 \
  --stride 7919 --jobs 4 > "$out/easy.csv"
./Build/Ubuntu/HouseRunner --balance hard --runs 99 --minutes 30 --seed 83003 \
  --stride 7919 --jobs 4 > "$out/hard.csv"
./Build/Ubuntu/HouseRunner --balance medium --runs 99 --minutes 10 --seed 83003 \
  --stride 7919 --jobs 4 > "$out/first-day-release.csv"
./Build/Ubuntu/HouseRunner --balance medium --runs 33 --minutes 12 --seed 1441301 \
  --stride 7919 --jobs 4 --cycle 90,30,60 > "$out/short-cycle.csv"

for file in medium easy hard first-day-release short-cycle
do
    cmp "docs/encounters/$file.csv" "$out/$file.csv"
done

python3 -B tools/survival_report.py --heroes \
  "$out/easy.csv" "$out/medium.csv" "$out/hard.csv" > "$out/by-hero.md"
cp docs/encounters/first-day-baseline.csv "$out/"
python3 -B tools/encounter_study.py --baseline docs/lab --current "$out" \
  --html "$out/comparison.html"
```

The first-day comparison requires both first-day CSVs. Reusing the historical file is valid only with the matching baseline. The generated encounter page identifies the baseline and release cohorts. Relabel experiments with changed rules before sharing results. To inspect the archived data without simulating any play, run

```sh
python3 -B tools/survival_report.py docs/encounters/easy.csv docs/encounters/medium.csv docs/encounters/hard.csv
python3 -B tools/encounter_study.py --baseline docs/lab --current docs/encounters --html comparison.html
```

### Change one condition

`--balance` must be first. Use `--profile beginner|ordinary|experienced|expert|exploit`, `--character 1..33`, `--travel 1..9`, `--no-traits` or `--cycle Day,Afternoon,Night` in seconds. `--minutes` controls the cap in minutes. `--first` advances both the hero index and seed sequence. `--jobs` sets worker count on Unix builds. Windows runs trials serially. Use one job there and compare ordered rows within that build. For example, isolate Hollow at index 27 with seed 296816, then change only the trait policy.

```sh
./Build/Ubuntu/HouseRunner --balance medium --first 27 --runs 1 --seed 83003 --stride 7919 --minutes 10
./Build/Ubuntu/HouseRunner --balance medium --first 27 --runs 1 --seed 83003 --stride 7919 --minutes 10 --no-traits
```

The [extended diagnostics script](tools/survival_trials.sh) runs the larger profile matrix with `JOBS=4 ./tools/survival_trials.sh Build/Ubuntu/diagnostics-new`. Choose an unused destination. Its short-clock batch uses the historical 83003 seed sequence. Use the explicit command above to match the release short-clock study. `Build/Ubuntu/survival_trials`, `Build/Ubuntu/medium_endurance` and `Build/Ubuntu/patrol_test` exercise the older role-specific fixtures against the current code. Keep their outputs separate from `--balance` CSVs because schemas and behavior differ.

### Recompute the paired and class tables

This audit uses only the standard library and the repository's validators. From the repository root run it as Python with `python3 -B`.

```python
from pathlib import Path
from statistics import mean, median
from math import comb
import sys

sys.path.insert(0, "tools")
import encounter_study as study

for tier in ("Easy", "Medium", "Hard"):
    old, new = study.pair(Path("docs/lab"), Path("docs/encounters"), tier)
    b, c = study.shifts(old, new, 180)
    tail = sum(comb(b + c, j) for j in range(min(b, c) + 1))
    exact = min(1, 2 * tail / (2 ** (b + c)))
    change = mean((min(y["seconds"], 1800) - min(x["seconds"], 1800)) / 60
                  for x, y in zip(old, new))
    print(tier, "old only", b, "new only", c, "p", exact, "delta min", change)
    for r in new:
        hp = 100 + r["healing"] - r["damage"]
        assert 0 <= hp <= 100 and (hp == 0) == bool(r["died"])
        assert sum(r[p + "_damage"] for p in ("day", "afternoon", "night")) == r["damage"]
    for name in sorted({r["class"] for r in new}):
        group = [r for r in new if r["class"] == name]
        alive = sum(r["seconds"] > 600 for r in group)
        rmst = mean(min(r["seconds"], 1800) for r in group) / 60
        print(name, alive, len(group), round(rmst, 2))

def first_day(build):
    path = Path("docs/encounters") / f"first-day-{build}.csv"
    with path.open(newline="", encoding="utf-8") as source:
        rows = list(study.read_rows(source))
    index = {(r["seed"], r["hero"]): r for r in rows}
    assert len(index) == len(rows) == 99
    return index

old, new = first_day("baseline"), first_day("release")
assert old.keys() == new.keys()
delta = [new[k]["quiet_s"] - old[k]["quiet_s"] for k in old
         if not old[k]["died"] and not new[k]["died"]]
print("complete pairs", len(delta), "median delta", median(delta), "mean delta", mean(delta))
```

## 7. Proposed next study

This section describes future experiments. The shipping controller does not adapt its tuning from these estimates.

For the UE5 Rebuild begin with a matched run on the unchanged Windows project. Check that the logger itself leaves the day outcome and short-start totals alone. Then change one support at a time and measure elapsed time to the first **reachable** attack, reporting missed contacts as censored observations. Compare scene scale or frame pacing in a separate rendered study. The headless fixture supplies no frame-time or player-response observations.

### Specify what “perfect” would mean

A universal optimum would require a single agreed utility for first-time players, expert runners, players who want suspense and players who prefer exploration. A practical alternative is a constrained optimization with explicit tier goals and a separate preference study. Let $\theta$ collect the tuning parameters. Let $m_d$ be median cycles, $p_d$ first-dawn survival, $q_d$ the incidence of long gaps under a common protocol, $u_{dc}$ class-specific RMST through 30 min, and $a_d$ an early-death measure. For an acceptable interval $[l,h]$, define

$$
B(x;l,h)=\max(l-x,0)^2+\max(x-h,0)^2 .
$$

One candidate loss, with scale factors and weights frozen **before** evaluation, is

$$
\mathcal L(\theta)=
\sum_d\left[
w_m B(m_d;l_d,h_d)+w_p B(p_d;L_d,U_d)
+w_q B(q_d;q_d^-,q_d^+)+w_a\max(0,a_d-a_d^+)^2
+w_c\sum_c \pi_c\left(\frac{u_{dc}-\bar u_d}{30}\right)^2
\right]+w_\theta\lVert D^{-1}(\theta-\theta_0)\rVert_2^2.
$$

Here $\pi_c$ specifies the intended class mixture and $\bar u_d=\sum_c\pi_cu_{dc}$. $D$ contains positive per-parameter scales and $\theta_0$ is the baseline. Use minutes for $u$ and full cycles for $m$. The final penalty limits changes unsupported by evidence. If the median remains censored, replace that term with penalties on $\widehat S(l_d C)$ falling below 0.5 and $\widehat S(h_d C)$ exceeding 0.5, provided both landmarks have follow-up. These curve constraints reflect the intended crossing band up to ties and plateaus.

Keep hard constraints outside the loss. Examples are clean hit counts, no damage through solid cover, player defense and healing accounting, no stale paths after repair and the four-start scare guarantee. Retain difficulty ordering. Guarded ticks and low-contact intervals represent legitimate player agency in some classes. Obtain acceptable gap and unavoidable-damage bands from playtests before setting $q_d^\pm$ and $a_d^+$. Minimizing gap length alone rewards overwhelming the player.

### Efficient experiment sequence

1. **Freeze a baseline and a holdout.** Store commit, compiler, platform, build flags, room and grid hashes, settings, event schema, policy revision and seed schedule. Reserve fresh world seeds and separate human testers for confirmation. Never tune against the confirmation set.
2. **Block and pair.** Use the same hero, seed, spawn, profile and clock in control and treatment. For class comparisons cross heroes with the same seeds. Include the nine spawns and representative clock extremes as separate strata. Keep the preset coffee-table cohort the primary release comparison. Weight the strata explicitly.
3. **Estimate main effects and interactions.** First vary only one of report interval, navigation budget, wave cadence, relief hold or bite scale. Then run a small factorial around promising values. For binary settings $A,B$, compute the interaction $Y_{11}-Y_{10}-Y_{01}+Y_{00}$ within each block. If a faster radio helps only with a larger planning budget, this reveals it.
4. **Respect discontinuities.** Enumerate adjacent integer HP and damage breakpoints explicitly. Use a coarse grid or a surrogate model for continuous parameters. For expensive candidates fit a response surface on development seeds, sample the most uncertain feasible candidates, then simulate finalists directly. Reject any candidate failing a behavioral invariant. A fitted optimum is a proposal, never proof about untested worlds.
5. **Measure both tails.** Report early deaths, time to first non-grace threat, 95th percentile damage in 10 s windows, long lulls and class-specific survival. For a loss $Z$, estimate tail risk with $\min_\eta[\eta+\mathbb E\max(0,Z-\eta)/(1-\alpha)]$ at a chosen $\alpha$. This captures severe frustration cases a mean can hide.
6. **Quantify paired uncertainty.** Resample complete seed blocks with all matched treatments and tiers still together. Use cluster resampling by participant for repeated human trials. Compute paired effects and intervals on each replicate. Predefine the primary metric, correction for multiple secondary outcomes and stopping criteria. Keep a survivor-only analysis labeled as such.
7. **Check sensitivity.** Reweight classes equally and by expected play frequency, compare ordinary and experienced input budgets and vary performance-cost weights. Show the candidates that improve one metric only at a cost to another. A robust choice should remain acceptable across plausible weightings.
8. **Confirm and document.** On hidden seeds repeat the exact frozen protocol once. Report the full distributions, censored counts, counterexamples and uncertainty even for rejected candidates. If confirmation fails, retain the baseline and acquire a new holdout for the next revision.

### Separate death from boredom

The current CSV contains maxima and totals. It cannot reconstruct every within-run interval or the timing of damage bursts. A future event stream could log tick, anonymous run ID, actor ID, reason for state transition, sector revision, sight acquisition, attack start, dodge, damage, healing, trait activation, path failure, dawn and death. Derive burst timing and first long lull from events. For a first-event analysis let $d_{Lj}$ and $d_{Dj}$ be first lulls and deaths before a first lull at time $t_j$ among $n_j$ still alive and lull-free. The cumulative incidence estimate for lulls is

$$
\widehat F_L(t)=\sum_{t_j\le t}\widehat S_0(t_j^-)\frac{d_{Lj}}{n_j},\qquad
\widehat S_0(t)=\prod_{t_j\le t}\left(1-\frac{d_{Lj}+d_{Dj}}{n_j}\right).
$$

Each summand is the probability of being event-free immediately before the time multiplied by the conditional probability of a first lull at that time. Death removes the opportunity for future lulls. Reporting both cumulative incidence curves exposes a “fix” that works only by ending runs earlier.

### Human validation

Start with a tutorial-length Exploration warmup. Counterbalance the order of two builds across participants. Keep assignment hidden when possible, standardize hero and clock for the first pair, and allow a free-choice pair afterward. Capture perceived fairness, ability to identify the attacker, confidence in dodging, longest boring stretch and whether an escape felt earned. Compare those reports with the exact event sequence. Separate new and returning players and allow testers to opt out of jump-scare exposure.

For rough planning, estimating one independent proportion to within five percentage points at 95% confidence under the worst-case normal approximation needs about $\lceil1.96^2/(4\cdot0.05^2)\rceil=385$ independent observations. This calculation illustrates precision for a single sampling model. Paired treatments, repeated participants and clustering require a variance estimate from a pilot. For a paired mean effect of practical size $\Delta$, use $n\approx((z_{1-\alpha/2}+z_{1-\beta})s_\Delta/\Delta)^2$ as an initial approximation with pilot standard deviation $s_\Delta$ of within-pair differences. Revise it for attrition, non-normal endpoint distributions and group structure.

The first useful experiment is a matched Medium comparison of War Marine and Robot with the same world seeds and two input rates. Follow that with Hard first-afternoon observation and a review of the longest no-contact runs. Those checks target specific anomalies while preserving the reproducible release baseline.
