# HouseRunner v0.9.0 · Game AI deep dive

[Overview](README.md) · [Windows project](UE5/README.md) · [Player controls](UE5/PLAYER_GUIDE.md) · [Verification](UE5/VERIFICATION.md) · [The UE5 navigation grid](#which-apartment-does-a-hunter-search) · [Reading the Windows checks](#what-the-windows-checks-exercise)

[Survival experiments](05-Balancing-Methods.md) · [Source guide](01-Source-Code-Deep-Dive.md) · [Navigation bake](tools/navigation/README.md)

Follow the Director from a report to an attempted strike in the **Windows UE5 Rebuild**. The game still makes these decisions in C++. The [Director](UE5/Source/HouseRunner/Private/Game/director.cpp), [wildlife controller](UE5/Source/HouseRunner/Private/Game/fauna.cpp) and [climbing code](UE5/Source/HouseRunner/Private/Game/climb.cpp) match their `src/` counterparts at v0.9.0. The same inputs to the assignment rule can produce the same order. Change which side of a chair is open and the hunter may arrive with different evidence. Compare the [movement queries](UE5/Physics.md#movement-and-camera) with the cells visited by the planner. The examples below separate the decision rule from the geometry on which it operates.

A useful test of a hunter is how long it takes to turn a sound behind a wall into a credible threat. In [Hollow's old Medium replay](docs/encounters/replays-baseline.csv), animals spent 528.867 seconds of the second ten-minute cycle searching on radio reports. They recorded zero seconds of sight. The Director could create search work faster than the animals could reach it. That failure motivates the architecture of the release Director.

The simulation combines a global encounter controller, local perception, a finite-state machine per species, graph search, and geometric checks on actual movement and damage. It has no trained policy. This chapter derives guarantees for the components, gives counterexamples to stronger claims and examines the Windows fixtures. The replay files, timings and Ubuntu experiments are **SDL2 and CMake measurements**. The three search priorities were compared on that earlier geometry.

[Perception](#2-evidence-uncertainty-and-loss-of-contact) · [Orders](#3-from-a-movement-report-to-a-search-party) · [Pacing](#4-feedback-control-and-withdrawal) · [40 species](#species-policy-ledger) · [Graph search](#graph-search-and-failure-semantics) · [Latency tests](#release-preparation-benchmark) · [Validation](#8-validation-and-research-directions)

## 1. Follow one step through the simulation

World units are metres and seconds. IDs below are zero-based indices into [the UE5 wildlife table](UE5/Source/HouseRunner/Private/Game/fauna.hpp). Do not reorder the array without migrating the banks, behavior switches, audio and test fixtures. The first column of links below follows the rebuild. The adjacent links follow the [v0.2.0 wildlife table](src/fauna.hpp) and CMake implementation.

| Stage | UE5 Rebuild | SDL2 v0.2.0 | What changes |
|---|---|---|---|
| Start | [World::start](UE5/Source/HouseRunner/Private/Game/world.cpp), [Fauna::reset](UE5/Source/HouseRunner/Private/Game/fauna.cpp) | [World](src/world.cpp), [Fauna](src/fauna.cpp) | Snapshot clock, repair room, place player, choose roster, reset orders. Survival calls `morning` to prepare navigation and protection. |
| Tick | [World::step](UE5/Source/HouseRunner/Private/Game/world.cpp) | [World](src/world.cpp) | Advance session, scares and light, process dawn, move player, resolve delayed weapon hits and kill rewards. |
| Observe | [Fauna::step](UE5/Source/HouseRunner/Private/Game/fauna.cpp) | [Fauna](src/fauna.cpp) | Filter player velocity, replenish a single navigation request, run strategic logic before individual brains. |
| Coordinate | [direct, assess, pressureWave, broadcast](UE5/Source/HouseRunner/Private/Game/director.cpp) | [Director](src/director.cpp) | Read cached actor evidence, update danger, service periodic sweeps, sample steps and send eligible movement reports. |
| Decide | [think, sense, enter](UE5/Source/HouseRunner/Private/Game/fauna.cpp) | [Fauna](src/fauna.cpp) | Update gravity or climb, sensory memory, the state machine and animation phase. An individual can also alert the local pack. |
| Move | [investigate](UE5/Source/HouseRunner/Private/Game/director.cpp), [Navigation::plan](UE5/Source/HouseRunner/Private/Game/navigation.cpp), [beginClimb](UE5/Source/HouseRunner/Private/Game/climb.cpp), `steer` | [Director](src/director.cpp), [planner](src/navigation.cpp), [climb](src/climb.cpp) | Turn a search clue into waypoints and test actual mesh contacts. Chase uses short-range steering. |
| Resolve | [strike](UE5/Source/HouseRunner/Private/Game/fauna.cpp), [World::tickTrait](UE5/Source/HouseRunner/Private/Game/traits.cpp) | [Traits](src/traits.cpp) | Evaluate committed contacts, process defense, then expire player effects and check defeat. |

At 120 Hz a nominal tick has 8.333 ms of simulated time. Actors within 0.55 m and dying actors think each step. Others accumulate time in `bank` until it reaches 0.1 s. Their next `think` consumes that whole interval. Cooldown, poise, retreat from assignment (`excluded`, `withdraw`) and report lifetime are updated in `step` on the finer clock. Memory, sense timer and state age advance in `think`. Distant agents can therefore see a report expire between decisions. Timers use floats in the actor layer. Treat a threshold as the first update at or past the deadline.

This ordering matters. A Director call counted as `unsensed` sees the last stored `visible` and `heard` flags of living animals. The first animal can acquire sight later in the **same tick**. A local alert emitted by one animal can reach another before its turn in the loop. Traversal order is stable by ID. No round-robin fairness guarantee protects an investigator waiting for the single navigation request.

**Do not time a decision by watching the wings.** A third clock controls the [Unreal mesh update](UE5/Source/HouseRunner/Private/RunnerCharacters.cpp). On Performance a distant visible patrol can share uploads across two frames. For a hidden animal the interval can reach 16 frames. A change of clip, a nearby actor or a changed attack pose can bring the upload forward. The actor still receives its world transform. To diagnose a missed intercept, record the step of the state change and the step of the hit before comparing the rendered frames.

### Spawn and patrol

`Fauna::random` applies 32-bit xorshift operations with shifts 13, 17 and 5 and returns the high 24 bits divided by $2^{24}$. A zero seed passed to `Fauna::start` becomes 1833. The session and bot have independent random streams. A different decision can consume a different number of random draws, so matching seeds pairs initial conditions without locking trajectories. In the rebuild each draw has its own statement, because C++ does not fix the order of two draws inside one overloaded expression. See [the same tick on every compiler](01-Source-Code-Deep-Dive.md#the-same-tick-on-every-compiler).

An incremental shuffle visits all 40 IDs. Select a living-room flyer first, then cover each of the other eight travel regions, then fill the wing quota of at least one fifth of the population and the remaining tier slots. Spawned animals start at authored homes. A downward ray corrects an unsupported ground nest after furniture damage. There is one active slot per selected species. Spawns reset the whole actor, including path state.

Patrol draws a local goal at 40–100% of a species-dependent radius. Ants use 7.2 cm, ambushers 4.8 cm, flyers 16.2 cm, the larger rodents and shrew 26 cm, most others 13.8 cm. Several species take authored longer legs every third patrol. Flyers also try `crossRoom` after a staggered 14–44 s delay. Choose a feeding site at least 35 cm away horizontally, test a rise to 1.36 m, a traverse and a descent. If the support below an elevated destination has moved down by over 7.2 cm, lower the destination to 3.9 cm above the new surface. The 65 s timeout limits commitment. These visits require no player location query. A fresh alert can interrupt them.

## 2. Evidence, uncertainty and loss of contact

Let $x$ denote player center, $c_i$ the animal center, $r=\lVert x-c_i\rVert_2$, $s_i,h_i$ its species sight and hearing, and $k$ the tier sense factor (0.97, 1.00, 1.10). Center includes body height and hop, with a pitch correction when climbing. Write $u$ for progress through daylight clamped to $[0,1]$, held at one in Afternoon.

$$
(L_v,L_h)=
\begin{cases}
(1.36-0.36u,\ 0.64+0.36u)&\text{Day or Afternoon}\\
(0.68,\ 1.55)&\text{Night}.
\end{cases}
$$

At a sample (`sense`), let $M$ mean `seen > 0`, $q$ be charge fraction, and $I$ an indicator. Then

$$
R_v=(s_i+0.285q I_{i\in\lbrace 14,36\rbrace})\cdot kL_v(1+0.32 I_M),\qquad R_h=h_i k L_h.
$$

- Sample again after 40 ms within 19 cm, 87 ms out to 60 cm and 230 ms farther away. A coarse `think` can delay sampling. Active climbs, falls and Dread can defer it further.
- The initial sight gate requires $r<R_v$ and at least one of a horizontal facing dot product above −0.35, memory, ambush status or range below $0.4R_v$. The default facing cone has half-angle $\arccos(-0.35)\approx110.5^\circ$.
- A stationary unremembered target charging at most 10% must also be within $0.52R_v$. For IDs 9, 18 and 28 in that condition the initial gate is replaced with $r<0.6\cdot \mathrm{reach}_i$ before applying the 52% test. Grace and a blocking ray still veto sight. NVG color never enters these computations.
- Physical movement requires $0.011<\lVert x_t-x_{t-1}\rVert/\Delta t<2$. While moving, sound strength is 1.17 in flight or `clamp(pose.speed / .305, 0, 1.1)` otherwise. IDs 9, 10 and 27 multiply this by 1.55 on the ground and receive no footstep signal aloft. Normal hearing requires $r<R_h$ times that strength. A weapon alarm lasts 0.36 s and is audible within $2.05R_h$ of the alarm. Hearing crosses solid cover.
- Sight writes the exact position at sample time, filtered velocity and full species memory. Hearing alone writes the noise source or player position plus a random **horizontal** offset of radius `clamp(0.17 × range, .004, .04)`, a short track along the Director heading and at least 67% memory. On local evidence a radio scout clears the assignment and report. A radio search also clears path history and resets its age on this handoff.
- Off-screen blast damage records the **impact** as a disturbance and grants memory. Thus `seen` is a confidence timer shared by several cues. Only `visible` records the last visual sample. A hit does not itself supply a live lock.

**Worked example.** A Medium housefly (ID 11) starts Day with $0.193(1.36)=0.26248$ m of raw sight and $0.175(0.64)=0.112$ m of hearing. At night those become 0.13124 m and 0.27125 m. At 20 cm through a wall a runner producing strength 1 is audible at night. With no alarm that runner is outside opening hearing range. In either light, the wall prevents a sight sample. These differences make a quiet retreat and a loud counterattack meaningful.

### Scent and heading

Every eligible displacement exceeding 2.6 cm after the 0.14 s tread timer draws a mark displaced horizontally by 6–15 mm. For a horizontal step longer than 1 cm with unit direction $v$, old heading $h$ and habit $a$,

$$
a'=\mathrm{clip}_{[0,1]}(0.78a+0.22\cdot v^\top h),\qquad
h'=\mathrm{unit}(0.39h+0.61v).
$$

Under a constant aligned heading, $1-a_n=0.78^n(1-a_0)$ in exact arithmetic. This is a short directional persistence filter. A reversal reduces confidence immediately. It has no map of learned player habits. Heading uses these perturbed movement samples, which convey information in addition to the quantized sector.

Only grounded, nonflying movement inserts marks in the 28-slot ring. A ground searcher without a radio order with memory and no current sight or hearing can examine up to 28 marks newest first. A mark must be newer than its own `scentTime`, at most 2.6 s old, unoccluded and within 7.8 cm, or 13.3 cm for IDs 16, 17, 19, 20 and 38. Acceptance sets memory to at least $1.24-0.4\cdot \mathrm{age}$ and advances `scentTime`. **Termination argument.** Each acceptance increases the timestamp strictly. With no fresh marks, expiry and a finite ring preclude infinite memory renewal by revisiting one footprint.

[Veil](src/traits.cpp) clears the trail, heading, habit, sector validity and actor evidence, returns searching or fighting actors and mutes fresh dispatch. During concealment `assess` still advances the continuous gap and pressure decays. The within-day quiet clock pauses because `pressureWave` does not run. Movement history used for velocity still advances in `step`. Firing ends Veil. Dawn clears pursuit, trail and sector validity, resets habit and pressure, and grants protection. Some state persists, including cumulative statistics and the heading vector. A new run performs the broader reset.

## 3. From a movement report to a search party

### Read the counters in a Windows run

Start Survival and open the HouseRunner console with **F2**. Enter `director on`, resume with **Esc**, move through cover, then reopen the console and enter `director`. The [command](UE5/Source/HouseRunner/Private/Game/game.cpp) prints a snapshot. Take the difference between two readings from the same run. The console stops the simulation.

* **Radio** counts remote calls that placed at least one order. **Orders** counts the assignments in those calls. **No detection** counts the subset of calls that saw no cached detection. Thus `No detection ≤ Radio ≤ Orders`. A movement pulse can find no eligible animal. A sweep can also issue orders. A pulse counter and a call counter answer different questions.
* **Routes** increases when `investigate` obtains a plan. A short final approach can be steered locally. A long route can end short of its goal. For a stalled search inspect **Replans** for a stale room revision and **Reassignments** for a failed assignment released to another investigator.
* Compare **Chases** and the current and longest lulls with those counts. More orders and a longer lull can coexist. Repeat with the same support intact and missing. Record the last point reached, the remaining distance, the first clear ray and any actual contact. A cumulative order count alone cannot tell you which obstacle mattered.

### Two radio channels

**Local dispatch.** When an idle, patrolling or returning animal detects a cue, it may recruit one neighbor (two on Hard). Survival requires the local radio timer to be ready, pressure below 0.45, and a draw below `pace.join × pace.wake`. The clue has an additional 8–14.7 cm horizontal error and a height rounded in 6 cm bands plus 2.9 cm. The 1.2 m search radius, 11.3 cm nonflight height limit, 28 cm ambusher tether and 22 s nominal ETA limit filter candidates. The rank is ETA times a draw in $[0.88,1.12)$ plus 0.17 for air. The first responder checks the clue, the second leads and offsets laterally. Contact calls set a $5.5-d$ second local cooldown and delay the next movement pulse to at least 3 s. Death cries share this budget, with pressure below 0.66, a $4-d$ cooldown, 4.8–9.3 cm error about the fallen animal and wake-scaled radius. Here $d=0,1,2$ indexes difficulty. Local dispatch sets `report` without setting global `assigned`.

**Global broadcast.** During Survival the Director may know the player is moving even in silence behind cover. It sends a cell center, roles and a finite time allowance. The planner accepts only `Room`, start, destination, mobility and path state. The main simulation still uses exact range to schedule thinking, test eligibility for attacks and evaluate contact. The architectural boundary limits the planner's inputs. Other systems retain side information about the player.

| Tier | Horizontal side $w$ | Cooldown at progress 0 → 1 | Base request | Quiet threshold | Nominal Day / Afternoon / Night sweep | Initial night group |
|---|---:|---:|---:|---:|---:|---:|
| Easy | 0.210 m | 3 → 3 s | 1 | 20 s | 54 / 34 / 17 s | 3 |
| Medium | 0.165 m | 5 → 1.8 s | 2 | 18 s | 58 / 30 / 15 s | 4 |
| Hard | 0.120 m | 7 → 1 s | 3 | 15 s | 45 / 30 / 15 s | 4 |

For each horizontal coordinate $p$ use $Q_w(p)=w(\lfloor p/w\rfloor+1/2)$. Height becomes $0.09\lfloor z/0.09\rfloor+0.038$. Floor also handles negative coordinates. At $(0.346,-0.184,0.483)$ on Medium the raw packet is $(0.4125,-0.2475,0.488)$ m.

**Bound.** Subtract the cell's lower corner. Both horizontal residuals from center have magnitude at most $w/2$. The vertical residual relative to the lower corner lies in $[0,0.09)$, hence the reported height misses by at most 0.052 m. The raw three-dimensional error is bounded by $\sqrt{w^2/2+0.052^2}$, approximately 15.7, 12.8 and 10.0 cm by tier. This concerns the instant of quantization. Role offsets, movement, flight adjustments and snapping change the eventual waypoint. Identical positions inside a cell generate the same raw report, so averaging repeats in that cell cannot shrink its width under a uniform prior with no side information. Boundary crossings, heading and sensor observations break that assumption.

On day one the interpolation fraction is $p=\min(1,t/\min(240,0.8D))$ with daylight duration $D$. The interval is $(1-p)I_0+pI_1$, doubled during relaxation. Later days use $p=1$. The first pulse timer starts at grace, so the values at zero are parameters of a curve. With standard Medium and no other blockers, a pulse at $t=30$ s sets a cooldown of **4.6 s**. A stationary player generates no new movement pulse. Pressure above 0.62, two engagements, relief, grace, death or a positive pulse timer suppress one. A movement pulse can still fail to find an eligible actor.

### Sweeps, replacement and replenishment

`pressureWave` accounts quiet time before most gates. Pressure above 0.63, two engagements, relief, grace or death block the request. After the lead deadline, a scheduled wave or sufficient quiet can send another packet. A retry can bypass that deadline when a sector exists, the replacement timer expires and quiet exceeds 4 s. The clue is the last stored sector or a quantized movement anchor when none exists. That anchor updates after displacement above 19 cm. There is no requirement for the player to keep making noise.

For current group $G$, waves request $\lceil G/3\rceil,\lceil G/2\rceil,G$ by phase. A wave reschedules with the phase interval multiplied by daily tempo and a draw in $[0.94,1.06)$. Afternoon and Night changes move the wave deadline to 7 and 3 seconds after entry. A quiet-only check starts with one request. Next lead delay is $\max(3,0.45\cdot q\cdot \mathrm{tempo})$ for base quiet threshold $q$. A sweep enforces at least 0.68 s before a movement pulse.

Only scheduled waves attempt nest refills. From a random position in the roster scan at most once, respawning at most twice the requested count. Skip unselected species, survivors and incomplete death clips. Find where each nest would land if its support is gone. Skip landing points closer than 48 cm and those whose foot or head is unobstructed with view dot product above 0.46. This cone, 62.6° from the centre, covers the corners of a 3440 × 1440 view at night, the widest in the menu. It stays the same for every window so that a seed replays alike on any display. Dawn marks every defeated roster slot for return and applies the same checks through `Fauna::refill`. Slots that fail wait and are checked ten times a second. Neither operation relocates a living investigator.

### Greedy assignment

Let $Q$ mean quiet at least $q\cdot \mathrm{tempo}$ and $n$ the request. The nominal slots and order threshold are

$$
S=\min\left(8,\max\left(n,1+I_{t\ge R}+d+I_{\rm night}+I_Q(1+I_{\rm quiet>45})\right)\right),
\qquad C=\min(S,n+2I_Q).
$$

During relaxation replace $S$ by $\max(1,\lfloor S/2\rfloor)$ before computing $C$. $R$ is the current day's ramp. A pass counts occupied live global assignments, skips dead, falling, frightened, locally informed, excluded or climbing actors, and accepts Rest, Patrol, Return or an existing radio search. IDs 9, 10, 21 and 27 remain within 34 cm of a clue for global selection. Local eligibility uses a different ambusher set.

For role $j$, animal $i$, common sector $A$, feet $p_i$, profile-adjusted speed $v_i$, and failure count $f_i$, set $b_i=0$ in flight and $b_i=\max(0,|A_z-p_{i,z}|-0.075)$ on the ground. The first two roles reject ground candidates with $b_i$ above their climb limit plus 12 cm.

$$
J_i=\frac{\lVert A-p_i\rVert}{v_i}+14 b_i+2.4 f_i.
$$

For a quiet first responder multiply a flyer's score by 0.35. For an existing assignment use $0.83J_i-0.45$, subtracting another 0.33 for the same role. For roles 1 and 2 subtract 0.68 times the dot product of the outward horizontal direction from the clue with the heading or its left normal respectively. Select the lowest remaining score, breaking exact ties by array order. New responders require both `occupied < slots` and `orders < cap`. Existing jobs can be refreshed after the new-order threshold, and a smaller nominal quota does not recall existing jobs. Each recipient can be chosen at most once per packet.

Write $h$ for the unit heading, $s=\hat z\times h$, $a$ for habit and $r=0.042$ in quiet or $0.072$ otherwise. Let $e(\theta)=(\cos\theta,\sin\theta,0)$. A missing heading falls back to the revision-dependent bearing.

| Role | Offset from common sector |
|---|---|
| 0 · check | $0.43r\cdot e(2.4\cdot \mathrm{revision})$ |
| 1 · intercept | $(r+0.14a)h+0.043s$ |
| 2 · flank | $-1.42rs$ |
| 3 · behind | $-(r+0.05)h$ |
| 4–7 · perimeter | $(0.13+0.025j)e(2.4j)$ |

Flyers add 1.2 cm in height and clamp to 2.8–211 cm. Each order expires after `clamp(3.1 + 1.43 × ETA_to_offset, 4.4, 29)` seconds unless refreshed. Nominal ETA ignores obstacles, the search pace and night bonus, so it ranks candidates without certifying arrival. Refresh preserves failure history. A packet stores the sector even with no recipient. Successful packets use a 2 s retry timer, unsuccessful ones 1.2 s.

**Two claims and a limitation.** Starting from zero jobs, a new global assignment increments occupancy only below $S\le8$, while refresh leaves occupancy unchanged. Induction gives at most eight live, unexpired global jobs. Local jobs and engaged animals can raise the screen count above eight. With $N$ slots in the species array the method costs $O(N+SN)$, with a fixed maximum of eight selection scans. An unrestricted comparison-based search for the minimum of $N$ unindexed scores needs $N-1$ comparisons in the worst case, since every nonminimum must lose at least once. This supports a linear scan for a single role. It gives no joint assignment optimum. For a generic two-role cost matrix with rows $(1,1.1)$ and $(1.2,2)$, greedy spends 3, while exchanging the roles spends 2.3. A more severe case arises when the first two roles cannot find a candidate and `break` prevents trying easier roles.

## 4. Feedback control and withdrawal

`engaged` counts Attack, Chase and Recover. `contact` means any Attack or an Alert or Chase with sight and feet within 38 cm. A missed windup resets quiet time. Hearing alone does not. Define $E$ as engaged count and $H$ as the indicator that the six-second hit timer is positive. At each ordinary step the quick pressure filter uses

$$
D=\min(1,0.44E+0.56H),\qquad
P'=P+\mathrm{clip}_{[0,1]}(\Delta t\cdot k)(D-P),\quad
k=\begin{cases}
2.3&D>P\\
0.31&D\le P.
\end{cases}
$$

An old radio search can abandon its clue at pressure above 0.89 once older than 0.75 s. This gate and the local call gates remain separate from the slower menace controller.

About every 0.2 s, let $B$ be the count of visible animals with feet closer than 24 cm, $A$ the number attacking, and $L$ the low-health indicator (at most 30 HP). Outside grace the target and update are

$$
T=\min(100,17E+21B+18A+34H+13LH),\qquad
M'=M+\alpha(T-M),\quad
\alpha=\begin{cases}
0.57&T>M\\
0.15&T\le M.
\end{cases}
$$

Grace forces $T=0$. Overlapping terms are intentional. A close visible attacker immediately after a hit contributes to all of $E,B,A,H$. Purely remote search adds nothing. At $M\ge76$ the Director enters `backstage`, holds for 4, 3 or 2 seconds, and releases radio searchers without local evidence or active climbs. This can include a local pack search. A withdrawn animal returns, waits 3.5–5.5 seconds in `withdraw` and remains excluded one extra second. Committed attackers keep their state. Reopening requires both hold expiry and $M\le26$, followed by 8, 6 or 4 seconds of reduced reinforcement and at least 1.4 s on the pulse clock.

**Stability proof for each filter with frozen inputs.** Every update is a convex combination of current and target values. Induction bounds pressure in $[0,1]$ and menace in $[0,100]$. For constant $T$ the residual is $(1-\alpha)^j(M_0-T)$ after $j$ samples, since no overshoot occurs and the coefficient stays on the same branch. From zero under a target of 100, menace reaches 57 and then 81.51. From 100 with target zero it falls below 26 after nine samples. The hold can outlast that decay. Separated thresholds and a minimum hold prevent immediate switching back. Actual arrivals, hits and player decisions change $T$, so the coupled game need not converge to any constant level.

Use the F2 console command `director on` and return to play. Display priority is Grace, Relief, Pursuit, Search, then Roam. The displayed state aggregates the pack. An attacking animal can coexist with Relief.

## 5. The ten-state animal controller

[`Critter`](src/fauna.hpp) stores evidence, pose, action timers, current order, a `PathPlan`, a `Climb` trajectory and the recent per-volley contact ledger. [`enter`](src/fauna.cpp) clears climb, assignment, report and route on transitions to any state except Search. It resets state age, animation phase, hop, waypoint and blocked time. Cooldown and poise persist independently.

| State | Behavior and important exits |
|---|---|
| Rest | Perch or wait for the delay, then Patrol. Fresh evidence can trigger Alert. |
| Patrol | Visit local or authored goals. A failed steering fan for 0.26 s can end the leg. Flyers may perch. Ambushers return home. |
| Alert | Turn toward last evidence and telegraph. Base delay is 0.19 s, 0.34 for IDs 1 and 8, 0.59 for 17, with up to 0.11 s jitter. Enter Chase on sight, Search otherwise. |
| Search | Follow a report, remembered disturbance or scent. With sight enter Chase. Without a report, return on memory expiry or age beyond species memory plus one second. Near a clue, scatter a new goal no more frequently than every 0.19 s. |
| Chase | Steer toward the last perceived center with species tactics. Lost sight or memory returns to Search. Commit if within reach, unblocked, off cooldown and out of grace. In Survival, 1.2 s without getting closer to a player who stays put switches to a route or climb. After 4 s without a route, or 12 s with one, return, pass the sighting on and ignore that spot for 7–11 s. Moving more than 5 cm from the spot or becoming visible within strike range clears that delay. |
| Attack | Fix aim at entry, move only along the permitted closing path, resolve a contact at windup and a possible shrew follow-up, then Recover. |
| Recover | Recoil or climb away for the first 0.32 s. At cooldown zero choose Chase, Search or Return by evidence. |
| Hurt | Flinch for 0.19 s, 0.46 for house mouse or 0.38 for field mouse. Mice retreat. Then Chase on sight or Search. Dread has a separate freeze timer and returns to home behavior on expiry. |
| Return | Move toward home at 51% of base speed. Rest within 8 mm or after 4.5 s, even if home is unreachable. Can be recruited again. |
| Down | Animate for 0.32 s and stop interacting. Only a valid roster refill or reset can respawn it. |

A ground actor without floor accelerates downward at 5.8 m/s² up to 1.7 m/s. Landing changes its home and sets Rest. Falling below −9 cm sends it Down without crediting a player kill. During a climb, trajectory advancement takes priority over ordinary sensing and state transitions.

### Species policy ledger

The table combines the values in `wildlife` with the 40 branches of `think`. **V/H** are baseline radii in cm before light, wake-related behavior and tier modifiers. **Speed** is base cm/s. **W/R/M** are windup, recovery and memory in seconds. **D** is raw damage before scaling. **+R** adds millimetres to the common attack entry radius $0.48\cdot \mathrm{length}+\mathrm{playerRadius}+0.002$ m. The strike types are direct (D), lunge (L) and fixed lane (F). `Amb` indicates the long-rest and facing exception. Movement codes are air, wall (80 cm), hop (10.5 or 6.5 cm) and step (4.5 cm). IDs 10 and 27 enter Alert from idle behavior only inside 18 cm. In Chase they return if they move beyond 10.5 cm of home while the player is more than 4.8 cm away.

Most lateral and predictive terms shrink by $b=\mathrm{clip}_{[0,1]}((r-\mathrm{reach})/0.083)$, letting a flank close on its target. Lateral means the signed perpendicular to the last target bearing. Timed oscillations use either state age or simulation time plus $1.27i$. A lead in seconds multiplies the last sampled velocity.

| ID and species | Motion | V/H | Speed | W/R/M | D | Type, +R | Chase and contact behavior |
|---|---|---:|---:|---|---:|---|---|
| 0 · Carpenter ant | Wall | 13.2/19 | 11.9 | 0.26/0.75/2.4 | 9 | D, 0 | Noise accelerates pursuit by 35%. |
| 1 · German cockroach | Wall | 14.5/24 | 24 | 0.21/0.82/2.2 | 11 | D, 0 | Bright Alert scatters. Flank up to 6.3 cm, decaying over one second. |
| 2 · Silverfish | Wall | 14/15.5 | 16 | 0.28/0.85/1.7 | 8 | D, 0 | Weave 3.3 cm. Day speed 0.79×, otherwise 1.17×. Give up a distant Day chase after 1.12 s. |
| 3 · Earwig | Step | 14.3/15 | 14.2 | 0.34/1.15/2.3 | 14 | D, 0 | Offset 4.6 cm, trail by 76 ms, turn tail at windup. |
| 4 · House centipede | Wall | 23.1/25 | 32.2 | 0.27/1.35/3.2 | 16 | D, 0 | Accelerate 0.43→1.08×, lead by 240 ms, slow for 0.82 s. |
| 5 · Pill bug | Step | 10.5/21 | 11.2 | 0.48/1.28/1.9 | 13 | L, 32 | Brace and close at 0.64× before ramming. |
| 6 · Carpet beetle | Step | 10.7/14.2 | 14 | 0.31/0.96/2.1 | 10 | D, 0 | Alternate 0.30 s at 1.58× with 0.18 s at 0.055×. |
| 7 · House cricket | Hop 10.5 | 19.5/29 | 19.2 | 0.36/1.02/2.6 | 13 | L, 43 | Hop up to 1.6 cm, switch between 1.6× and 0.68×. |
| 8 · Jumping spider | Wall · Amb | 18/8.9 | 16.9 | 0.4/1.24/2.4 | 17 | L, 51 | Freeze 0.15 s, then sprint at 1.37× and pounce. |
| 9 · Cellar spider | Wall · Amb | 9.3/23.8 | 11.4 | 0.55/1.6/1.8 | 10 | F, 54 | Approach at 0.58×, sense vibration, cast a 1.42 s slow. |
| 10 · Cobweb spider | Wall · Amb | 14.6/19 | 14.4 | 0.37/1.23/2.6 | 15 | D, 0 | Run at 1.62× inside 3.5 cm from home, otherwise 0.84×. Tether and slow 1.06 s. |
| 11 · Housefly | Air | 19.3/17.5 | 20.4 | 0.27/0.98/1.9 | 8 | D, 0 | Gain up to 4.7 cm and weave 4.6 cm before the dive. |
| 12 · Mosquito | Air | 17.9/12 | 16.7 | 0.26/0.92/3.4 | 9 | D, 0 | Track 3.1 cm high, pulse speed around 0.85×, regain 7 HP on damage. |
| 13 · Yellowjacket | Air | 22.5/25 | 32.7 | 0.34/1.48/3.3 | 19 | L, 36 | Lead 120 ms, accelerate after 0.21 s, overshoot in recovery. |
| 14 · Clothes moth | Air | 13.7/10.8 | 13.9 | 0.4/1.1/2.3 | 11 | D, 9 | Sweep laterally 7.2 cm. Player charge boosts speed up to 62% and extends sight. |
| 15 · Fruit fly | Air | 13.6/9.4 | 17 | 0.19/0.7/1.5 | 6 | D, 0 | Orbit 4.3 cm with 1.4 cm vertical oscillation. |
| 16 · House mouse | Hop 6.5 | 25.3/39.5 | 25.5 | 0.43/1.22/3.9 | 19 | D, 0 | Flank up to 10.3 cm for one second, backpedal on hurt. |
| 17 · Brown rat | Hop 6.5 | 28.7/46.2 | 29.6 | 0.61/1.66/4.6 | 29 | L, 58 | Lead horizontally by 75 ms, accelerate from 0.28×, turn at 6 rad/s. |
| 18 · House gecko | Wall · Amb | 27.6/9.3 | 23 | 0.48/1.29/2.85 | 17 | F, 74 | Pause at 0.02× for 0.28 s, then 1.22× and a tongue flick. |
| 19 · Common house shrew | Hop 6.5 | 17.8/33.3 | 27.8 | 0.24/1.35/3.6 | 13 | D, 0 | Weave 1.9 cm. Attempt a second bite 155 ms after windup. |
| 20 · Fire ant | Wall | 12.5/20.4 | 17.6 | 0.22/0.74/2.7 | 10 | D, 0 | Lead by 160 ms, cut inward 1.5 cm, +27% speed after recent scent. |
| 21 · Bed bug | Step · Amb | 14.5/18 | 13 | 0.29/0.98/3.4 | 8 | D, 0 | Stalk at 0.66× then sprint at 1.74× within 4.6 cm. |
| 22 · Cat flea | Hop 10.5 | 17/21 | 21.8 | 0.31/1.04/2.3 | 11 | L, 44 | Positive half-wave hops up to 1.3 cm. Speed ranges from 0.14× to 2.54×. |
| 23 · Termite soldier | Wall | 12.2/25.2 | 13.5 | 0.32/1.25/2.2 | 13 | D, 0 | Alternate a 2.3 cm lateral offset every 0.265 s. |
| 24 · Stink bug | Step | 15.9/15.2 | 10.9 | 0.55/1.5/2.4 | 9 | F, 43 | Offset 3.4 cm, pulse speed from 0.6× to 1.05×, slow for 0.83 s. |
| 25 · Scorpion | Step · Amb | 17.4/24.6 | 17.6 | 0.52/1.76/3.4 | 22 | D, 26 | Decay a 6.7 cm flank over one second at 0.86×, slow for 0.83 s. |
| 26 · Wolf spider | Wall | 22.1/16.7 | 31.3 | 0.31/1.29/2.85 | 16 | L, 52 | Lead 180 ms, speed rises by up to 36% with target speed. |
| 27 · Black widow | Wall · Amb | 11.6/24.2 | 13.7 | 0.42/1.52/2.35 | 18 | D, 0 | Spiral 2.7 cm, initial 1.56× burst, tether, slow for 1.25 s. |
| 28 · Green mantis | Wall · Amb | 27.8/13.7 | 20.4 | 0.48/1.46/3.1 | 20 | F, 43 | Freeze at 0.01× for 0.31 s, then 1.33× with 80 ms lead. |
| 29 · Millipede | Step | 14/21.8 | 12.4 | 0.44/1.22/2.4 | 12 | L, 23 | Weave 1.4 cm, cycle speed about 1.09× by ±0.39×. |
| 30 · House slug | Wall | 16.4/21 | 7.8 | 0.57/1.43/2.95 | 9 | F, 49 | Pulse speed about 0.84× by ±0.34×, slow for 0.83 s. |
| 31 · Garden snail | Wall | 12.7/14.6 | 8.2 | 0.47/1.4/2.6 | 11 | L, 18 | Stay at 0.02× for 0.35 s of each 1.15 s period, then 1.26×. |
| 32 · Ladybird | Air | 18/13.1 | 19.8 | 0.35/1.03/2 | 10 | L, 30 | Corkscrew 3.5 cm around a point 3.9 cm above target. |
| 33 · Lacewing | Air | 20.7/16.8 | 19 | 0.26/0.97/2.4 | 9 | D, 0 | Figure eight with 5 cm lateral and 2.5 cm vertical amplitudes. |
| 34 · Honey bee | Air | 18/22.4 | 25.9 | 0.33/1.31/2.7 | 14 | L, 37 | Hook 7.9 cm sideways and 2.8 cm upward, decaying by 1.2 s. |
| 35 · Drain fly | Air | 12.9/15.6 | 16.3 | 0.22/0.82/2.1 | 7 | D, 0 | Rise in bursts up to 2.4 cm, speed 0.44–1.26×. |
| 36 · Pantry moth | Air | 16.5/13.6 | 16 | 0.41/1.24/2.8 | 10 | D, 14 | Fly 3.8 cm high, gain up to 86% speed with charge, slow for 0.83 s. |
| 37 · Paper wasp | Air | 24.8/24.6 | 36.4 | 0.32/1.54/3.65 | 18 | L, 47 | Lead 210 ms, flank 2.1 cm, accelerate to 1.36×, overshoot. |
| 38 · Field mouse | Hop 6.5 | 22.5/39.2 | 27.7 | 0.38/1.25/4.1 | 17 | D, 0 | Weave 9 cm, speed up at 0.33 s, retreat diagonally on hurt. |
| 39 · Dwarf hamster | Hop 6.5 | 22/35.4 | 25 | 0.47/1.43/3.7 | 21 | L, 38 | Accelerate in three stages, 0.17×, 0.75× and 1.25× at 0, 0.16 and 0.4 s. |

### Attack entry, commitment and contact

When Chase accepts a target, `enter(Attack)` records an origin and aim. In Survival with a visual sample the aim is the current player center plus $0.92W\cdot v_{\rm track}$ limited to 7.5 cm in magnitude. Player velocity follows a first-order filter with gain $\min(1,19\Delta t)$. Ground actors use a horizontal forward vector. This is predictive aiming with a finite lead. A player can reverse course while the animation runs.

Let $f$ be elapsed time divided by windup. Direct Survival attacks can close at $1.6v_i$ for $0.36<f\le1$. Lunges move at $3\cdot \mathrm{reach}/W$ over $0.48<f\le1.1$, with an optional 2.1 cm sinusoidal hop. Both stop short of the fixed aim and use committed steering, which tries only the direct bearing. At $f\ge1$ the first contact test runs exactly once. The shrew can try again after $W+0.155$ s. A normal attack's contact pose is at 56% animation phase. The shrew uses 43% and 85%.

`strike` rejects cloak, grace, defeat and a blocked ray from current body center to current player center. Ordinary range is entry reach plus 1.5 mm. A lunge must have closed to player radius plus $0.53$ body lengths plus 4 mm. For a fixed lane, with unit vector $\ell$ along the stored cast from its original center and current displacement $d$,

$$
\ell^\top d\ge0,\qquad \lVert \ell\times d\rVert\le R_{\rm player}+0.008.
$$

The cross product gives perpendicular distance because $\ell$ has unit length. Other strikes reject a target behind a forward dot of −0.2 unless the bodies are already within player radius plus `size(i)`. A guard records prevented damage and stops resolution before damage, slow or mosquito healing. Defense does not erase the windup counted in the statistics. A successful unguarded hit records actual HP loss, capped at remaining health.

Cooldown at entry is $W+R+0.13$ s or $W+R+0.27$ for the shrew. A heavy hit of at least 60 applied damage can interrupt a vulnerable windup. Flinch grants 1.5 s of poise, and the cooldown continues during Hurt. **Evidence invariant for ordinary AI transitions.** A report enters Search and supplies neither sight nor a strike. Search, Alert, Hurt and Recover each require `visible` to transition into Chase, and Attack is entered by Chase after a fresh obstruction check. Induction on those transitions excludes a radio-only attack. This is a guarantee about the normal state machine. Test fixtures can force states directly, and a stored sight flag can be older than one simulation tick.

## 6. Destructible-space navigation

### Which apartment does a hunter search?

The [Windows bank](UE5/Content/RunnerData/assets/apartment.nav) and the [original bake](assets/apartment.nav) are byte-identical in this revision. Each has 5,601,840 bytes. Yet the search can see different solids. Follow one cell that used to contain both a garment and a seat.

1. [Renderer::init](UE5/Source/HouseRunner/Private/Game/render.cpp) reads `room.d3`. [LoadRunnerContacts](UE5/Source/HouseRunner/Private/RunnerContacts.cpp) keeps the original survey while installing replacement surfaces. The piece numbers must survive. The [loader](UE5/Source/HouseRunner/Private/Game/navgrid.hpp) validates the file against that survey, including the layout tag, length, checksum and record order.
2. Only after validation does it remove records for [retired pieces](UE5/Source/HouseRunner/Private/Game/common.hpp). Removing every record at a retired garment's cell would also remove an intact seat. Filtering by piece preserves the seat. Repair clears battle damage. The obsolete garment stays retired.
3. [updateSculpted](UE5/Source/HouseRunner/Private/Game/RunnerGrid.cpp) compares the first index of each piece with the survey. It removes the old contributions of changed pieces and clips replacement triangles to each column's vertical prism. The resulting height interval marks occupied cells. An upward face with `normal.z ≥ 0.65 × length(normal)` can supply a walking height at the column centre. Paired downward and upward crossings fill interiors. Records are sorted again by cell and piece.
4. [Grid::sync](UE5/Source/HouseRunner/Private/Game/navigation.cpp) handles later destruction and repair. It revisits the affected cells on a revision change. A hunter with a valid plan from an earlier revision clears it in [investigate](UE5/Source/HouseRunner/Private/Game/director.cpp). The next plan still competes for the single request available on that step.

**A counterexample to testing only the empty space.** The [garment survey](UE5/Source/HouseRunner/Private/Game/RunnerChecks.cpp) expects the point `(1.74, −0.77, 0.68)` m to be open. At the same horizontal position the cell at 0.44 m must be occupied. A downward ray must find piece 2317 at 0.4555 m within 0.1 mm. A grid that simply deletes the whole column passes the first observation and fails the other occupancy test. A collision mesh left at the old height can still fail the ray test. The fixture runs on both sides of a movement and repair exercise.

### Constructing the graph

The following counts and bake algorithm describe the **original room survey** shared by the two loaders. Apply the replacement and retirement steps above before using any of these counts to reason about the live Unreal room.

The apartment's high-detail stream has 4,838 pieces, 3,265,813 vertices and 3,768,084 collision triangles. [The baker](tools/navigation/bake.cpp) writes [`apartment.nav`](assets/apartment.nav), a 48-byte header followed by 466,816 records of 12 bytes each. These represent 318,759 occupied cells. A cell can have several contributing pieces. A record count does not measure navigable volume.

The file grid is $189\times109\times80$ with lower corner $(-1.40,-1.55,-0.10)$ m and spacing $s=0.04$ m. The flattening map is $i+189j+20601k$. Coordinates on shared planes belong to the upper cell, with rounding corrections in [`axis`](src/navgrid.hpp). Searches indoors truncate to 55 layers (1,133,055 slots). Flyers get 64 when the start or goal lies above 2.15 m. The search then clips an irregular indoor footprint and the lower boundary. A column fits into one 64-bit word for solids and another for support flags.

1. Iterate the cell bounding box of each triangle. Box-axis projections are covered by the iteration range. Test the triangle normal and each edge crossed with each of the three coordinate axes. For a candidate axis $a$, the centered box projects to $[-e,e]$ where $e=(s/2+0.000002)\lVert a\rVert_1$. If all three centered vertex projections lie strictly on one side of that interval, discard the pair. Touching faces are deliberately conservative.
2. Intersect each column centerline with the triangle using double-precision horizontal barycentric coordinates. Up-facing normals with $n_z\ge0.65\lVert n\rVert$ and $n_z>0$ provide the highest eligible local support. Opposing crossings of the **same piece** seal slab interiors. This preserves the gap between a desk and the real floor.
3. Sort by cell and piece. Validate file length, grid specification, layout fingerprint, record checksum, flags, ordering and support heights at load. The layout fingerprint uses bounds, flags, group and count. A vertex edit can leave those unchanged. Rebuild and compare the bake after geometry changes.
4. Grid construction builds per-piece affected-cell lists and a prefix index into sorted per-cell records. On a changed room revision, `sync` scans piece flags and reevaluates every contribution to each changed cell. An indoor $4^3$ block counter records how many cells are solid below the roof. The corresponding air shortcut is available only when this count is zero.

**Overlap invariant.** After reevaluation, a solid bit is the OR of all surviving contributors. The walk height is the maximum of their surviving support heights. `update` clears the old result and folds over the complete contributor list, which proves these identities directly. A block counter changes only on a truth-value change of its cell. Thus two independent pieces in a voxel can be destroyed and restored in either order with the same final occupancy. Every real geometry edit has to increment `Room::revision` for this argument to apply.

The bake's separate six-connected indoor flood starts near the living room and checks the nine travel points and 40 nests. The recorded connected component has 630,304 air cells and 18,942 exposed supports. These counts characterize the bake's flood envelope. Runtime species also have footprint, reach and collision constraints.

### Graph search and failure semantics

[`Grid::snap`](src/navigation.cpp) checks expanding horizontal rings to radius three for a start or five for a destination. Air samples nearby vertical cells. Ground enumerates set support bits and requires a free cell above, support above −1 cm, and at the start no more than 1.7 cm of vertical error. Vertical error is multiplied by 3 for a ground start or 1.2 for a goal before squared-distance comparison. A distance-based early exit reduces work. A search can fail at either snap.

| Mode | Candidate edges | Cost |
|---|---|---|
| Flight | Six axial directions, also four-cell axial shortcuts through empty blocks, checking footprint and avoided cell | 10 per unit step, 40 per shortcut |
| Ground | Four adjacent horizontal columns, all standing supports within the species rise limit | $10+a\lvert\Delta k\rvert+bI_{\rm rise>0.005}$, with $(a,b)=(27,55)$ for spring species and $(15,12)$ otherwise |

Above an 8.1 cm rise, a ground edge additionally needs a clear low-side shaft and a solid high-side face through the intervening heights. No diagonal shortcut jumps a corner. For indoor travel from below $x=3.56$ to above $x=3.72$ or vice versa, try a route through the gate at $(3.62,0.63)$, at 4.7 cm for ground or the mean endpoint height clamped to 20–138 cm for air. The first leg must end within 9 cm of the gate. If the attempt fails, retry the undivided search. One indoor request therefore calls `solve` **up to three times**.

The binary heap prefers smaller $g+13d_1$, breaking ties in favor of larger $g$ and then smaller cell ID. $d_1$ is the Manhattan cell distance to the snapped goal. Start cost is 1 so zero denotes unseen. A strictly cheaper route updates parent and cost and inserts a new heap record. A stale record is skipped on removal. Only touched costs are zeroed on the next solve.

The predecrement loop permits at most **4,607 air or 2,399 ground heap removals per solve**, counting stale entries. It tracks the popped node with smallest $d_1$. A goal succeeds. If the goal was never popped, an approach succeeds only when it improves the start distance by at least two cells. Reconstruct parents and compress repeated straight strides, preserving ground height changes. `PathPlan::valid` thus means a useful route exists. Always measure terminal distance separately.

### Roof crossings and ranking

Player collision, animal steering and the navigation grid share the stepped apartment bounds. A clear column through layers 53–58 identifies a breach when the grid loads or updates. For travel between indoors and the roof, the planner tries up to three openings at least 25 cm apart. The first leg must end in the shaft. The planner then joins it to a route on the other side. Flights wholly above the slab skip the kitchen doorway.

A searcher can use a partial path. Ranking requires a complete route from the living room to the projected roof cell within 8 cm of the player, with an unobstructed final segment through the current mesh. The test estimates whether the area is accessible. It cannot guarantee that a specific animal will land a hit.

### Which claims can be proved?

**Parent chains terminate.** Every relaxation stores a parent with strictly lower cost because edge costs are positive. Later cost decreases preserve this inequality either by decreasing the parent cost or by assigning a new lower-cost parent. A loop would require a strict decrease back to the same value. Reconstruction on this finite graph must end.

**A conditional 1.3 bound.** Consider one static solve between snapped endpoints, with the avoided node policy fixed and no integer overflow. Measure only graph costs, subtracting the common initial 1. For a legal edge of Manhattan displacement $d$, cost is at least $10d$. The triangle inequality then gives $h(u)=10d_1(u,\mathrm{goal})\le c(u,v)+h(v)$, so $h$ is consistent and admissible. The priority is $g+1.3h$. Whenever the optimal path has not been fully processed, some frontier vertex $u$ of that path has its optimal prefix label. This follows from initializing the start optimally and relaxing its successors on each valid expansion, with reopening allowed on improvement. If the goal is removed as a current heap minimum, then

$$
g(\mathrm{goal})\le g^{\ast}(u)+1.3h(u)
\le g^{\ast}(u)+1.3(C^{\ast}-g^{\ast}(u))\le1.3C^{\ast}.
$$

This covers a goal actually popped by an individual solve. A budget-limited partial result lacks that hypothesis. Forced routing through a doorway can be arbitrarily worse than a direct optimal path in a different map. Neither snap, compression, modelled edge cost, physical collision nor a moving target gives a bound on continuous travel time. The weight also breaks consistency of the *weighted* heuristic on a 10-cost step that decreases $d_1$ by one. Reopening and stale entries matter.

**Why there is no universal fastest planner.** A clear straight run can need just a single direct visibility test. A voxel queue pays for snap and heap operations even there. A narrow route below four centimetres can disappear in the graph entirely. An algorithm using finer geometry could succeed where this one fails. The measurable objective here is reaching useful endpoints at low latency on this particular room and movement model.

### Physical path following

`investigate` uses 86% of base speed on a report and 72% on local search. Search and Chase are multiplied by the current hunt speed and another 1.18 at night. With an intact plan, revision changes clear it immediately. Once a 0.40 s reconsideration delay has passed, target movement beyond 13.5 cm can also invalidate it. Short unobstructed goals typically stay local, below 11.5 cm for flyers or below 9.5 cm horizontal and 7.2 cm vertical for ground. Previous failures can force a plan even there.

Waypoints are consumed within 1.9 cm in air or 9 mm on ground. A ground ledge or height transition within 8 cm invokes the traversal solver. A planned approach ending more than 19 cm away while the clue stayed within 7 cm of the planned target counts as a stall. Normal completion clears failure history and waits 0.58 s. A lack of progress for more than 1 s also stalls. Progress means improving the best distance by over 3 mm or being within 1.6 cm. Ground progress uses horizontal distance.

`stalled` can mark the next waypoint for exclusion for 3 s of investigation updates and delay reconsideration by 0.19 s. A rejected plan raises the delay to at least 0.72 s. At three failures a globally assigned scout without evidence returns, is excluded for 7–11 s and asks the Director to retry in at most 0.4 s subject to the sweep gates. Others retain the evidence, reset their failure count and wait 1.1 s. A route refresh must not erase this history. Otherwise a blocked scout may hold a slot forever.

`steer` samples a fan at offsets $0,\pm0.68,\pm1.26,\pm1.74$ radians with side order determined by the actor's turn sign. The last pair also probes vertical alternatives in flight. A committed strike tries only zero. Steps are bounded by the smaller of speed times elapsed time and remaining distance. Short horizon rays test forward clearance and either flyer underside or ground support with normal $z\ge0.65$. A successful detour persists for 105 ms. Local rays use the [collision hierarchy](src/motion.cpp) with a top-level piece tree, lazily built triangle trees and a 1,024-entry cache for short probes. Every query rechecks destruction state.

[`beginClimb`](src/climb.cpp) validates support at both ends, horizontal run from 0.6 to 81 mm and the species rise limit. It tries a supported ramp first, with 12 nominal samples, recursive subdivision to depth five at convex edges and at most 20 segments. A wall requires at least three grip probes, spacing at most 9 mm, a face normal dot no greater than −0.68 and grip-distance spread within 3.5 mm. Feet, headroom and both shoulder paths are tested. Wall motion uses 88% of species base speed and stops exactly on the lip for a pose before moving over it.

For a hop over a lip, with endpoints $a,b$, lift $L$ and unit vertical $\hat z$,

$$
p(u)=(1-u)a+ub+4Lu(1-u)\hat z,\qquad
u=t/T,\qquad T=\sqrt{8L/5.8}.
$$

Differentiating twice gives vertical acceleration $-8L/T^2=-5.8$ m/s². This holds for the reference parabola. The game follows 12 sampled chords. Their maximum vertical deviation from the parabola is $L/144$, from the midpoint error of a quadratic on an interval of width $1/12$. Start with $L=\max(0.009,0.58\cdot \mathrm{rise})$ and increase by 35% on a blocked attempt until the limit. A changed room revision rechecks the trajectory and landing, plus grip for a wall. Loss of support releases the actor to gravity. These finite ray tests leave possible gaps between probes.

## 7. Cost model and measured latency

The table bounds the original C++ search and bake. For the rebuild, count the records **after** replacement when bounding the runtime index. Add the load-time prism clips, per-piece column sorts and final record sort separately. A timing of an already prepared `plan` call excludes this work, the [native pawn's sweeps](UE5/Source/HouseRunner/Private/RunnerPawn.cpp) and the cost of drawing the animal.

Use $N$ for roster slots, $S$ for roles, $P$ for room pieces, $F$ for triangles, $V$ for runtime grid slots, $R$ for records, $B$ for the heap-removal budget and $H\le55$ for the maximum supports examined in one column.

| Work | Time or space bound | Why |
|---|---|---|
| Basic actor and Director accounting | $O(N)$ each tick plus active behavior | The arrays are scanned even when some actors think less often. |
| One global allocation | $O(NS)$ time and $O(N)$ scratch | One eligibility scan plus at most eight minimum scans. |
| Scent | Up to 28 mark checks per qualifying sample | Each candidate in range can add a collision query. |
| Grid load | $O(V+R+P)$ time and space | Prefix counts, contributor lists, flags and dense cost arrays. |
| Geometry sync | $O(1)$ when unchanged, otherwise $O(189 \cdot 109+P+\sum_{c\in A}r_c)$ | $A$ lists affected cells with repetitions for changed contributors. $r_c$ counts all records in that cell. |
| Search | $O(BD\log(2+BD))$ time plus snap, prior touched reset and reconstruction | $D\le12$ in air or $4H$ on ground. A pop tries at most $D$ edges. Heap growth is bounded by one push per successful edge relaxation plus the start. |
| Search storage | $O(V+BD)$ beyond contributor records | Dense labels and parents plus pending heap entries and touched list. Each retained actor path costs its own waypoint count. |
| One ordinary collision query | Worst-case $O(P+F)$ after tree creation | Bounding boxes can overlap adversarially. Lazy first-use tree construction has an additional build cost. |
| Offline bake | $O(F+K+\sum_p C_p\log(2+C_p)+J+R\log(2+R))$ plus grid initialization and validation | $K$ is total triangle box work including column probes, $C_p$ crossings per piece, $J$ interior fill visits. Narrow triangles can still have large boxes. |

A snap scans bounded rings and height candidates. In parameterized form its candidates are $O((2r+1)^2(2r+1))$ for air or $O((2r+1)^2H)$ for ground. Repeated square loops also cost $O((r+1)^3)$ in ring filtering. An indoor request can use three solves, up to 13,821 air or 7,197 ground heap removals. A roof crossing can try three openings, each with one indoor leg of up to three solves and one outdoor solve. The separate twice-per-second ranking check can also plan a route. It leaves variable ray costs, climb checks, asset loading and rendering outside the bound.

### Release preparation benchmark

**CMake benchmark for v0.2.0** · “Shipped” in this table denotes the original CMake planner. The Windows checks below supply no replacement latency distribution.

A local benchmark on Ubuntu 26.04 x86-64, Intel Core i9-13900H, GCC 15.2, compared the shipping rank with two temporary rank-only variants. The room was already loaded, navigation prepared and geometry unchanged. We warmed each route once, then timed 20 repeats of every directed travel pair using `steady_clock` around `plan` alone. Ground excludes the desk and coffee table and uses a 4 cm climb allowance. A success in this table means the endpoint is within 6.1 cm. The three coefficient runs used the same budgets and doorway policy.

| Coefficient multiplying Manhattan distance | Mode | Close endpoints / attempts | Median µs | p95 µs | p99 µs |
|---|---|---:|---:|---:|---:|
| 13 · shipped | Air | 1,440 / 1,440 | 26.65 | 200.52 | 330.22 |
| 10 · unweighted heuristic | Air | 1,380 / 1,440 | 30.20 | 920.24 | 1,655.75 |
| 0 · uniform cost priority | Air | 100 / 1,440 | 2,604.02 | 5,443.30 | 5,941.30 |
| 13 · shipped | Ground | 840 / 840 | 17.04 | 34.19 | 41.14 |
| 10 · unweighted heuristic | Ground | 840 / 840 | 21.93 | 339.53 | 396.78 |
| 0 · uniform cost priority | Ground | 300 / 840 | 469.40 | 990.62 | 1,513.41 |

All remaining calls returned an approach outside tolerance. The shipping rank had the lowest observed median and p95 in both groups and reached every tested endpoint. Repeats quantify timing variation over **72 distinct air and 42 distinct ground pairs**. They provide no extra independent maps. The machine was shared, process order fixed, and no CPU affinity or thermal controls were applied. These measurements say nothing about final route cost, actual pursuit time, frame rate, other CPUs or every possible weight.

#### Reproduce the benchmark on Ubuntu

Build the game first to prepare the room. Save this code as `Build/Ubuntu/nav-times.cpp`. It borrows the exact spawn coordinates from the regression fixture.

```cpp
#define main unused_navigation_test_main
#include "tests/navigation_test.cpp"
#undef main
#include <chrono>
#include <algorithm>
int main(){
 using Clock=std::chrono::steady_clock;
 Room room=loadRoom(); Navigation nav; nav.prepare(room);
 for(bool air:{true,false}){
   std::vector<double> samples; int good=0,partial=0,fail=0;
   for(int run=0;run<=20;++run)
    for(int i=0;i<9;++i)for(int j=0;j<9;++j){
     if(i==j||(!air&&(i==1||i==4||j==1||j==4)))continue;
     PathPlan route;
     auto begin=Clock::now();
     bool ok=nav.plan(room,spawn[i],spawn[j],air,.04f,route);
     auto elapsed=Clock::now()-begin;
     if(!run)continue;
     if(!ok)++fail;
     else if(len(route.points.back()-spawn[j])>=.061f)++partial;
     else ++good;
     samples.push_back(std::chrono::duration<double,std::micro>(elapsed).count());
    }
   std::sort(samples.begin(),samples.end());
   std::cout<<(air?"air":"ground")<<" "<<good<<"/"<<partial<<"/"<<fail;
   for(int p:{50,95,99,100})
    std::cout<<" "<<samples[(samples.size()*p+99)/100-1];
   std::cout<<"\n";
 }
}
```

Run from the repository root. The two alternate sources are temporary copies. Confirm the replacement matched the ranking expression before interpreting results.

```sh
for weight in 13 10 0
do
    sed "s/cost+13\\*distance(n)/cost+$weight*distance(n)/" src/navigation.cpp > Build/Ubuntu/variant.cpp
    grep -F "cost+$weight*distance(n)" Build/Ubuntu/variant.cpp || exit 1
    g++ -std=c++17 -O3 -DNDEBUG -fno-math-errno -I. -Isrc \
        Build/Ubuntu/nav-times.cpp Build/Ubuntu/variant.cpp -o Build/Ubuntu/nav-times || exit 1
    Build/Ubuntu/nav-times
done
```

Each line prints close / partial / failed counts followed by median, p95, p99 and maximum microseconds using nearest ranks. Use the regular navigation regression for waypoint legality. This timer only checks endpoint proximity.


## 8. Validation and research directions

### What the Windows checks exercise

Run the [staged Win64 checks](UE5/VERIFICATION.md#repeat-the-checks) on a disposable copy. In [RunnerChecks](UE5/Source/HouseRunner/Private/Game/RunnerChecks.cpp) separate five quite different propositions.

| Fixture | Intervention and assertion | Limit of the inference |
|---|---|---|
| `travel` | Land at all nine map points. Plan nine successive flights, closing the circuit, and one ground trip from 0 to 7. Require the current revision and an endpoint less than 6.1 cm from the target. | A circuit covers only nine of the 72 directed flights between distinct points. |
| `motion` | Break the ceiling above the gripped hero. Check that the ray clears and the grid sees an opening. Restore with **T** and check that the opening disappears. | An opening alone cannot establish a complete pursuit route. |
| Director | Set the Hard clock to 40 s, clear the pulse timer and advance 36 steps with forward input. Require a pulse, a remote call and an order. | The assertion permits prior detection. It does not require a strike. |
| Live hunt | Use Hard seed 123456, set the clock to 32 s and advance for up to 30 s. Require a hunt, attack, hit, lethal result and identified slayer. | This is a separate start. It cannot attribute the kill to the previous order. |
| Roof | Place the hero at `(0.5, 0.3, 2.2)` m. Check the warning, eligibility at 1,199 accumulated steps out of reach and loss at 1,200. | The fixture tests a ranking boundary. A particular flier's attack is a separate question. |

The [release record](UE5/VERIFICATION.md#current-windows-build) reports a pass with rendering disabled. The **72 routes** in the other Windows log are [dog-bed movement checks](UE5/Source/HouseRunner/Private/Game/RunnerBedChecks.cpp) with a live pawn. They would be the wrong denominator for a hunter success rate. For the continuous day and the 18 shorter starts see [Balancing methods](05-Balancing-Methods.md#the-windows-replays).

### CMake validation on Ubuntu for v0.2.0

From the project root on Ubuntu, with the build dependencies in [the build guide](06-Build-TheGame-.md), run

```sh
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release -DHR_FULL_TESTS=ON
cmake --build Build/Ubuntu --parallel 4
ctest --test-dir Build/Ubuntu --output-on-failure -R 'fauna|combat|nav|director|climb|pacing|deterministic|encounter'
./tools/director_trace.sh 27 31 > Build/Ubuntu/replayed.csv
python3 -B tools/encounter_study.py --baseline docs/lab --current docs/encounters --html Build/Ubuntu/comparison.html
```

| Fixture | Evidence to inspect |
|---|---|
| [Fauna](tests/fauna_test.cpp) | All species, cover and hearing, attack and escape, interrupts, expiry, day/night ordering, scent reuse, pack separation, patrol and travel. Some tests use the non-Survival dispatch path. |
| [Grid](tests/navigation_test.cpp) | 72 directed flights sampled at quarter-cell spacing, 42 floor pairs, threshold, inaccessible desk, overlapping destruction and repair. |
| [Climbing](tests/climb_test.cpp) | Ascending and descending, a real 27.4 cm face, clearance and collapse, destroyed landing, pitch and progression under coarse ticks. |
| [Director](tests/director_test.cpp) | Isolated report without detection on each tier, stationary silence, protected or cloaked movement, failure handoff, priority of evidence, withdrawal, recovery, overlay and reset. |
| [Pacing](tests/pacing_test.cpp) | Short cycle, combat attribution, multi-kill refresh, grace, safe nest refill, injured survivors, late scaling and no leakage into Exploration. |
| [Analysis](tests/encounter_study_test.py) | Reject malformed cohorts, unequal horizons, invalid telemetry and overwrites. Check inclusive thresholds, equal exposure and first-day matching. |

The full cross-room fixture begins behind solid cover at Medium seed 211, after protection. A single 1 mm step triggers one unsensed movement report. The player then stands still. The housefly and fruit fly visit nine destinations each and the mouse seven floor destinations. Each case must record a route, then local sight before a hunt or attack, then a hit within 45 s. Repeated sweeps are allowed. The [Director report](docs/Director.md) records 25 passes and a longest time of 29.63 s. That tests the whole chain under controlled conditions. A mobile player can escape indefinitely.

For a usage check, the [Medium archive](docs/encounters/medium.csv) has 40,749 successful remote calls, 34,953 without current detection, 103,440 orders, 139,659 successful plan calls including approaches, 58,721 counted replans and 5,060 failed-assignment releases. The replan counter records stalls and generation invalidations. Some destination changes bypass it. Search occupied 80.1% of observed time and close contact 9.4%. Both clocks can run together for different animals. In [Hollow's newer first day](docs/encounters/replays-release.csv), 529.342 seconds of radio search accompanied 69.950 seconds of sight, 121 Chase entries, 54 committed attacks and five hits. Compare against 520.967 seconds of search but only 0.758 seconds of sight on the old first day. Trace rows sample after the actor loop, while Director telemetry samples before it.

Three experiments could improve the next revision.

1. **Planner starvation.** Log request age by species and retry reason. Compare the current fixed order with a round-robin cursor under identical seeds. Report the maximum and 99th percentile wait, endpoint misses and actual time to sight.
2. **Unreachable sectors.** Reproduce Domino on Easy seed 320573, Orryx on Medium seed 748199 and Tidelock on Hard seed 146355. Their continuous quiet maxima were 619.3, 404.8 and 250.0 seconds. Capture snap failures, path endpoints, remaining support, Veil and doors before attributing a gap to AI.
3. **Pareto comparison.** Hold the map and target movements fixed. Vary heuristic weight, resolution and portal use. Evaluate latency, path cost relative to an unrestricted exact search on the same graph, collision rejections and fraction of agents achieving local sight. Include damaged rooms and targets near cell boundaries. Only then test the candidate against human escape and suspense ratings described in [Balancing methods](05-Balancing-Methods.md).
