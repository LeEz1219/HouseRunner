# HouseRunner Survival trials

297 simulated runs across 3 cohorts. Cohorts separate difficulty, bot policy, trait setting, lighting schedule and spawn.

Each heading lists day, afternoon and night lengths in minutes and seconds. A day is one complete cycle. Runs still alive at their cap are right-censored. The Kaplan–Meier median is the first time estimated survival reaches 50% or less. A dash indicates an unavailable estimate.

The 95% median bounds use binomial order statistics assuming independent samples from the tested mix. Censored lifetimes count at their observed time for the lower bound and at infinity for the upper bound. Bounds are omitted below six trials or when heroes share seeds in one cohort. First-dawn survival uses 95% Wilson bounds when all outcomes at dawn are known and seeds are unique.

Restricted mean survival time (RMST) averages time alive through the shortest cap in each cohort. Compare RMST only at equal horizons. Small groups are exploratory.

## Easy · ordinary · traits on · 05:00 / 03:00 / 02:00 · Coffee table

99 runs, 99 seeds, 33 heroes. 59 deaths and 40 capped runs.

The design target is 3–8 days. Estimated survival at these boundaries is 76.8% and 47.5%.

At least one quarter of runs reached their cap. Tail estimates are uncertain.

| Median days | 95% bounds | RMST through 10.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 7.40 | 5.54 to unbounded | 6.72 days | 0.0% | 0.0% | 100.0% |

First-dawn survival has a 95% interval of 96.3% to 100.0%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **1.0%**.

Most frequent final attackers included Paper wasp (9), Honey bee (8), Yellowjacket (7).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 3392.71 | 3.20 |
| Afternoon | 1980.44 | 4.81 |
| Night | 1277.11 | 7.29 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2.28 | 3.59 | 3.53 | 0.60 | 0.90 | 27 | 600.2 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 64219 | 27730 | 11365 | 1030 | 7077 | 5.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 12 | 11 | 3.48 | 4.60 | 12.5% | 0.0% | 3.2% |
| Cthulhu Creature | 12 | 6 | 8.93 | 7.05 | 16.4% | 0.0% | 3.0% |
| Fantasy Creature | 12 | 7 | 5.71 | 7.20 | 2.8% | 0.0% | 3.3% |
| Ghost | 12 | 2 | Not reached | 9.32 | 3.6% | 3.6% | 5.8% |
| House Pet | 12 | 10 | 5.84 | 6.05 | 22.7% | 0.0% | 3.4% |
| Kaiju | 15 | 9 | 5.54 | 5.72 | 24.8% | 0.0% | 2.7% |
| Robot | 12 | 8 | 8.08 | 7.12 | 24.0% | 0.0% | 3.8% |
| War Marine | 12 | 6 | 6.76 | 6.94 | 19.8% | 19.8% | 2.9% |

## Medium · ordinary · traits on · 05:00 / 03:00 / 02:00 · Coffee table

99 runs, 99 seeds, 33 heroes. 76 deaths and 23 capped runs.

The design target is 1–2.5 days. Estimated survival at these boundaries is 80.8% and 41.4%.

| Median days | 95% bounds | RMST through 4.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1.95 | 1.82 to 2.58 | 2.33 days | 0.0% | 1.0% | 80.8% |

First-dawn survival has a 95% interval of 72.0% to 87.4%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **1.2%**.

Most frequent final attackers included Paper wasp (9), House centipede (8), House mouse (7).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 1242.51 | 6.75 |
| Afternoon | 678.22 | 9.57 |
| Night | 389.22 | 17.92 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2.65 | 6.20 | 6.02 | 0.80 | 0.78 | 27 | 600.2 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 24021 | 21264 | 8999 | 806 | 2435 | 5.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 12 | 11 | 1.79 | 1.96 | 28.3% | 0.0% | 3.4% |
| Cthulhu Creature | 12 | 11 | 1.99 | 2.54 | 29.4% | 0.0% | 4.1% |
| Fantasy Creature | 12 | 12 | 1.86 | 1.75 | 14.3% | 0.0% | 3.6% |
| Ghost | 12 | 4 | Not reached | 3.56 | 9.1% | 9.1% | 4.0% |
| House Pet | 12 | 11 | 1.69 | 1.75 | 25.9% | 0.0% | 3.6% |
| Kaiju | 15 | 12 | 2.59 | 2.47 | 34.1% | 0.0% | 3.0% |
| Robot | 12 | 12 | 1.09 | 1.24 | 37.1% | 0.0% | 3.8% |
| War Marine | 12 | 3 | Not reached | 3.36 | 30.0% | 30.0% | 3.8% |

## Hard · ordinary · traits on · 05:00 / 03:00 / 02:00 · Coffee table

99 runs, 99 seeds, 33 heroes. 96 deaths and 3 capped runs.

The design target is 0.4–1.2 days. Estimated survival at these boundaries is 97.0% and 22.2%.

| Median days | 95% bounds | RMST through 3.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.84 | 0.67 to 0.91 | 0.98 days | 0.0% | 1.0% | 28.3% |

First-dawn survival has a 95% interval of 20.4% to 37.8%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **21.4%**.

Most frequent final attackers included Wolf spider (13), Common house shrew (12), House centipede (9).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 620.69 | 11.89 |
| Afternoon | 245.56 | 10.45 |
| Night | 105.57 | 12.40 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.04 | 6.55 | 1.63 | 1.08 | 0.68 | 14 | 600.2 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 10870 | 13071 | 5377 | 507 | 1016 | 5.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 12 | 12 | 0.63 | 0.72 | 35.4% | 0.0% | 3.5% |
| Cthulhu Creature | 12 | 12 | 0.94 | 1.20 | 28.6% | 0.0% | 3.7% |
| Fantasy Creature | 12 | 12 | 0.59 | 0.60 | 16.7% | 0.0% | 4.2% |
| Ghost | 12 | 9 | 0.93 | 1.53 | 12.8% | 12.8% | 3.9% |
| House Pet | 12 | 12 | 0.62 | 0.81 | 38.9% | 0.0% | 3.9% |
| Kaiju | 15 | 15 | 0.99 | 1.09 | 38.6% | 0.0% | 3.2% |
| Robot | 12 | 12 | 0.51 | 0.55 | 41.1% | 0.0% | 3.7% |
| War Marine | 12 | 12 | 1.26 | 1.33 | 28.6% | 28.6% | 3.6% |

