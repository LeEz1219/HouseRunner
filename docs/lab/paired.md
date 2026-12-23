# HouseRunner Survival trials

33 simulated runs across 1 cohort. Cohorts separate difficulty, bot policy, trait setting, lighting schedule and spawn.

Each heading lists day, afternoon and night lengths in minutes and seconds. A day is one complete cycle. Runs still alive at their cap are right-censored. The Kaplan–Meier median is the first time estimated survival reaches 50% or less. A dash indicates an unavailable estimate.

The 95% median bounds use binomial order statistics assuming independent samples from the tested mix. Censored lifetimes count at their observed time for the lower bound and at infinity for the upper bound. Bounds are omitted below six trials or when heroes share seeds in one cohort. First-dawn survival uses 95% Wilson bounds when all outcomes at dawn are known and seeds are unique.

Restricted mean survival time (RMST) averages time alive through the shortest cap in each cohort. Compare RMST only at equal horizons. Small groups are exploratory.

## Medium · ordinary · traits on · 05:00 / 03:00 / 02:00 · Coffee table

33 runs, 33 seeds, 33 heroes. 18 deaths and 15 capped runs.

The design target is 1–2.5 days. Estimated survival at these boundaries is 75.8% and 48.5%.

At least one quarter of runs reached their cap. Tail estimates are uncertain.

| Median days | 95% bounds | RMST through 3.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1.94 | 1.27 to unbounded | 2.06 days | 0.0% | 0.0% | 75.8% |

First-dawn survival has a 95% interval of 59.0% to 87.2%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **8.0%**.

Most frequent final attackers included House centipede (3), Paper wasp (3), Yellowjacket (2).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 361.03 | 6.01 |
| Afternoon | 198.80 | 8.98 |
| Night | 121.50 | 15.55 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2.59 | 5.82 | 5.53 | 0.92 | 0.80 | 26 | 600.2 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 7346 | 5759 | 2413 | 213 | 716 | 5.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 4 | 4 | 1.50 | 1.77 | 17.4% | 0.0% | 3.6% |
| Cthulhu Creature | 4 | 3 | 1.52 | 1.90 | 28.7% | 0.0% | 4.4% |
| Fantasy Creature | 4 | 2 | 1.71 | 2.23 | 10.5% | 0.0% | 3.8% |
| Ghost | 4 | 0 | Not reached | 3.00 | 3.1% | 3.1% | 4.1% |
| House Pet | 4 | 4 | 0.97 | 1.17 | 34.9% | 0.0% | 3.7% |
| Kaiju | 5 | 1 | Not reached | 2.59 | 33.7% | 0.0% | 3.0% |
| Robot | 4 | 4 | 0.62 | 0.72 | 31.9% | 0.0% | 3.4% |
| War Marine | 4 | 0 | Not reached | 3.00 | 24.5% | 24.5% | 4.6% |

