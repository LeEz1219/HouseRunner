# HouseRunner Survival trials

198 simulated runs across 6 cohorts. Cohorts separate difficulty, bot policy, trait setting, lighting schedule and spawn.

Each heading lists day, afternoon and night lengths in minutes and seconds. A day is one complete cycle. Runs still alive at their cap are right-censored. The Kaplan–Meier median is the first time estimated survival reaches 50% or less. A dash indicates an unavailable estimate.

The 95% median bounds use binomial order statistics assuming independent samples from the tested mix. Censored lifetimes count at their observed time for the lower bound and at infinity for the upper bound. Bounds are omitted below six trials or when heroes share seeds in one cohort. First-dawn survival uses 95% Wilson bounds when all outcomes at dawn are known and seeds are unique.

Restricted mean survival time (RMST) averages time alive through the shortest cap in each cohort. Compare RMST only at equal horizons. Small groups are exploratory.

## Medium · beginner · traits on · 05:00 / 03:00 / 02:00 · Coffee table

33 runs, 33 seeds, 33 heroes. 32 deaths and 1 capped run.

| Median days | 95% bounds | RMST through 4.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.42 | 0.29 to 0.50 | 0.53 days | 0.0% | 33.3% | 3.0% |

First-dawn survival has a 95% interval of 0.5% to 15.3%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **0.0%**.

Most frequent final attackers included Common house shrew (6), Yellowjacket (4), House mouse (3).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 142.63 | 24.26 |
| Afternoon | 24.16 | 14.49 |
| Night | 8.02 | 0.87 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0.04 | 2.92 | 3.53 | 1.48 | 0.52 | 8 | 600.2 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1768 | 969 | 613 | 219 | 175 | 5.0 s | 0.9 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 4 | 4 | 0.52 | 0.52 | 11.3% | 0.0% | 0.6% |
| Cthulhu Creature | 4 | 4 | 0.26 | 0.39 | 14.2% | 0.0% | 0.3% |
| Fantasy Creature | 4 | 4 | 0.41 | 0.44 | 14.3% | 0.0% | 0.1% |
| Ghost | 4 | 3 | 0.27 | 1.30 | 2.8% | 2.8% | 0.5% |
| House Pet | 4 | 4 | 0.41 | 0.36 | 14.6% | 0.0% | 0.2% |
| Kaiju | 5 | 5 | 0.31 | 0.40 | 26.3% | 0.0% | 0.2% |
| Robot | 4 | 4 | 0.28 | 0.31 | 30.8% | 0.0% | 0.5% |
| War Marine | 4 | 4 | 0.46 | 0.55 | 12.9% | 12.9% | 0.3% |

## Medium · experienced · traits on · 05:00 / 03:00 / 02:00 · Coffee table

33 runs, 33 seeds, 33 heroes. 14 deaths and 19 capped runs.

Follow-up ended before the estimated median. The capped runs give lower bounds on lifetime.

| Median days | 95% bounds | RMST through 4.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| Not reached | 2.90 to unbounded | 3.28 days | 0.0% | 0.0% | 97.0% |

First-dawn survival has a 95% interval of 84.7% to 99.5%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **0.0%**.

Most frequent final attackers included Field mouse (2), Common house shrew (2), House centipede (2).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 555.99 | 4.08 |
| Afternoon | 323.23 | 6.80 |
| Night | 203.75 | 14.53 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3.56 | 7.59 | 5.36 | 0.82 | 0.65 | 28 | 600.2 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 11117 | 10727 | 3254 | 260 | 1146 | 5.0 s | 1.5 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 4 | 4 | 2.00 | 2.09 | 26.3% | 0.0% | 3.7% |
| Cthulhu Creature | 4 | 1 | Not reached | 3.73 | 23.9% | 0.0% | 3.3% |
| Fantasy Creature | 4 | 3 | 2.89 | 2.88 | 9.2% | 0.0% | 3.6% |
| Ghost | 4 | 0 | Not reached | 4.00 | 11.9% | 11.9% | 3.6% |
| House Pet | 4 | 2 | 1.89 | 2.89 | 28.4% | 0.0% | 4.3% |
| Kaiju | 5 | 0 | Not reached | 4.00 | 32.3% | 0.0% | 2.3% |
| Robot | 4 | 4 | 1.78 | 2.49 | 36.7% | 0.0% | 3.7% |
| War Marine | 4 | 0 | Not reached | 4.00 | 20.5% | 20.5% | 2.8% |

## Medium · expert · traits on · 05:00 / 03:00 / 02:00 · Coffee table

33 runs, 33 seeds, 33 heroes. 5 deaths and 28 capped runs.

Follow-up ended before the estimated median. The capped runs give lower bounds on lifetime.

| Median days | 95% bounds | RMST through 4.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| Not reached | 4.00 to unbounded | 3.71 days | 0.0% | 0.0% | 100.0% |

First-dawn survival has a 95% interval of 89.6% to 100.0%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **0.0%**.

Most frequent final attackers included Scorpion (1), House mouse (1), Cat flea (1).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 617.10 | 2.17 |
| Afternoon | 369.00 | 3.96 |
| Night | 239.28 | 6.99 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3.23 | 7.95 | 3.16 | 0.49 | 0.57 | 16 | 600.2 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 13179 | 11945 | 2033 | 152 | 1291 | 5.0 s | 1.8 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 4 | 3 | 2.81 | 2.71 | 14.8% | 0.0% | 4.4% |
| Cthulhu Creature | 4 | 0 | Not reached | 4.00 | 14.8% | 0.0% | 4.1% |
| Fantasy Creature | 4 | 1 | Not reached | 3.45 | 3.8% | 0.0% | 4.4% |
| Ghost | 4 | 1 | Not reached | 3.47 | 11.0% | 11.0% | 4.6% |
| House Pet | 4 | 0 | Not reached | 4.00 | 22.3% | 0.0% | 4.1% |
| Kaiju | 5 | 0 | Not reached | 4.00 | 35.3% | 0.0% | 3.1% |
| Robot | 4 | 0 | Not reached | 4.00 | 32.0% | 0.0% | 4.8% |
| War Marine | 4 | 0 | Not reached | 4.00 | 13.0% | 13.0% | 4.4% |

## Medium · exploit · traits on · 05:00 / 03:00 / 02:00 · Coffee table

33 runs, 33 seeds, 33 heroes. 1 death and 32 capped runs.

Follow-up ended before the estimated median. The capped runs give lower bounds on lifetime.

| Median days | 95% bounds | RMST through 4.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| Not reached | 4.00 to unbounded | 3.93 days | 0.0% | 0.0% | 100.0% |

First-dawn survival has a 95% interval of 89.6% to 100.0%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **0.0%**.

Most frequent final attackers included Honey bee (1).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 650.00 | 1.27 |
| Afternoon | 387.53 | 1.13 |
| Night | 258.00 | 5.61 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 4.43 | 8.21 | 1.89 | 0.37 | 0.50 | 17 | 600.2 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 13051 | 9770 | 1087 | 94 | 1365 | 5.0 s | 2.1 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 4 | 1 | Not reached | 3.39 | 7.6% | 0.0% | 6.6% |
| Cthulhu Creature | 4 | 0 | Not reached | 4.00 | 10.6% | 0.0% | 4.6% |
| Fantasy Creature | 4 | 0 | Not reached | 4.00 | 0.7% | 0.0% | 3.9% |
| Ghost | 4 | 0 | Not reached | 4.00 | 6.8% | 6.8% | 5.7% |
| House Pet | 4 | 0 | Not reached | 4.00 | 15.3% | 0.0% | 4.8% |
| Kaiju | 5 | 0 | Not reached | 4.00 | 27.9% | 0.0% | 4.8% |
| Robot | 4 | 0 | Not reached | 4.00 | 37.7% | 0.0% | 6.0% |
| War Marine | 4 | 0 | Not reached | 4.00 | 11.4% | 11.4% | 4.4% |

## Medium · ordinary · traits off · 05:00 / 03:00 / 02:00 · Coffee table

33 runs, 33 seeds, 33 heroes. 33 deaths and 0 capped runs.

| Median days | 95% bounds | RMST through 4.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.94 | 0.83 to 1.17 | 1.25 days | 0.0% | 0.0% | 39.4% |

First-dawn survival has a 95% interval of 24.7% to 56.3%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **23.1%**.

Most frequent final attackers included Wolf spider (7), Paper wasp (4), Dwarf hamster (3).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 244.58 | 9.89 |
| Afternoon | 117.90 | 14.54 |
| Night | 51.25 | 28.86 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2.92 | 6.07 | 5.59 | 0.00 | 0.60 | 8 | 329.1 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3896 | 4331 | 1766 | 240 | 422 | 0.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 4 | 4 | 0.83 | 0.98 | 0.0% | 0.0% | 4.2% |
| Cthulhu Creature | 4 | 4 | 0.81 | 1.05 | 0.0% | 0.0% | 3.6% |
| Fantasy Creature | 4 | 4 | 0.94 | 1.31 | 0.0% | 0.0% | 2.8% |
| Ghost | 4 | 4 | 0.68 | 1.11 | 0.0% | 0.0% | 3.9% |
| House Pet | 4 | 4 | 1.49 | 2.08 | 0.0% | 0.0% | 3.9% |
| Kaiju | 5 | 5 | 0.79 | 0.87 | 0.0% | 0.0% | 3.9% |
| Robot | 4 | 4 | 0.88 | 1.74 | 0.0% | 0.0% | 3.6% |
| War Marine | 4 | 4 | 0.96 | 0.99 | 0.0% | 0.0% | 3.7% |

## Medium · ordinary · traits on · 01:30 / 00:30 / 01:00 · Coffee table

33 runs, 33 seeds, 33 heroes. 17 deaths and 16 capped runs.

At least one quarter of runs reached their cap. Tail estimates are uncertain.

| Median days | 95% bounds | RMST through 4.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 3.92 | 2.76 to unbounded | 3.27 days | 0.0% | 3.0% | 97.0% |

First-dawn survival has a 95% interval of 84.7% to 99.5%.

Among runs reaching the first dawn, estimated mortality in the following 90 seconds was **3.1%**.

Most frequent final attackers included Wolf spider (3), House centipede (3), Paper wasp (2).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 169.34 | 14.23 |
| Afternoon | 52.78 | 13.83 |
| Night | 101.58 | 26.59 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.87 | 8.86 | 11.71 | 2.36 | 0.79 | 17 | 180.0 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3348 | 4252 | 1914 | 192 | 325 | 5.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 4 | 3 | 2.50 | 2.95 | 30.8% | 0.0% | 3.4% |
| Cthulhu Creature | 4 | 2 | 3.72 | 3.43 | 27.9% | 0.0% | 4.5% |
| Fantasy Creature | 4 | 1 | Not reached | 3.36 | 11.9% | 0.0% | 4.3% |
| Ghost | 4 | 1 | Not reached | 3.69 | 26.4% | 26.4% | 4.2% |
| House Pet | 4 | 4 | 2.47 | 2.89 | 37.3% | 0.0% | 4.3% |
| Kaiju | 5 | 2 | Not reached | 3.19 | 34.4% | 0.0% | 3.2% |
| Robot | 4 | 4 | 2.27 | 2.68 | 36.4% | 0.0% | 4.2% |
| War Marine | 4 | 0 | Not reached | 4.00 | 33.1% | 33.1% | 4.3% |

