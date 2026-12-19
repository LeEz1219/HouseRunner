# HouseRunner Survival trials

297 simulated runs across 3 cohorts. Cohorts separate difficulty, bot policy, trait setting, lighting schedule and spawn.

Each heading lists day, afternoon and night lengths in minutes and seconds. A day is one complete cycle. Runs still alive at their cap are right-censored. The Kaplan–Meier median is the first time estimated survival reaches 50% or less. A dash indicates an unavailable estimate.

The 95% median bounds use binomial order statistics assuming independent samples from the tested mix. Censored lifetimes count at their observed time for the lower bound and at infinity for the upper bound. Bounds are omitted below six trials or when heroes share seeds in one cohort. First-dawn survival uses 95% Wilson bounds when all outcomes at dawn are known and seeds are unique.

Restricted mean survival time (RMST) averages time alive through the shortest cap in each cohort. Compare RMST only at equal horizons. Small groups are exploratory.

## Easy · ordinary · traits on · 05:00 / 03:00 / 02:00 · Coffee table

99 runs, 99 seeds, 33 heroes. 88 deaths and 11 capped runs.

The design target is 3–8 days. Estimated survival at these boundaries is 64.6% and 19.2%.

| Median days | 95% bounds | RMST through 10.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 3.93 | 3.56 to 4.72 | 4.67 days | 0.0% | 0.0% | 89.9% |

First-dawn survival has a 95% interval of 82.4% to 94.4%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **2.2%**.

Most frequent final attackers included Paper wasp (23), Yellowjacket (7), House gecko (6).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 2423.37 | 5.80 |
| Afternoon | 1361.56 | 10.27 |
| Night | 840.60 | 12.09 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2.08 | 5.12 | 6.33 | 1.06 | 0.85 | 27 | 553.7 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 99677 | 30932 | 12399 | 1455 | 4918 | 5.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 12 | 11 | 2.86 | 3.98 | 23.7% | 0.0% | 3.1% |
| Cthulhu Creature | 12 | 8 | 5.41 | 6.57 | 27.1% | 0.0% | 3.4% |
| Fantasy Creature | 12 | 11 | 5.24 | 5.82 | 12.2% | 0.0% | 3.1% |
| Ghost | 12 | 11 | 3.81 | 4.48 | 19.6% | 19.6% | 2.9% |
| House Pet | 12 | 11 | 2.73 | 4.00 | 28.2% | 0.0% | 3.3% |
| Kaiju | 15 | 15 | 2.26 | 2.96 | 30.9% | 0.0% | 2.8% |
| Robot | 12 | 12 | 3.62 | 3.67 | 35.1% | 0.0% | 3.0% |
| War Marine | 12 | 9 | 5.49 | 6.32 | 25.8% | 25.8% | 3.1% |

## Medium · ordinary · traits on · 05:00 / 03:00 / 02:00 · Coffee table

99 runs, 99 seeds, 33 heroes. 97 deaths and 2 capped runs.

The design target is 1–2.5 days. Estimated survival at these boundaries is 57.6% and 19.2%.

| Median days | 95% bounds | RMST through 4.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1.25 | 0.99 to 1.56 | 1.56 days | 0.0% | 0.0% | 57.6% |

First-dawn survival has a 95% interval of 47.7% to 66.8%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **7.0%**.

Most frequent final attackers included Paper wasp (12), Common house shrew (11), Wolf spider (11).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 887.27 | 10.97 |
| Afternoon | 437.64 | 14.41 |
| Night | 223.26 | 23.06 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2.10 | 7.05 | 7.40 | 0.99 | 0.66 | 34 | 367.1 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 41958 | 18020 | 7125 | 848 | 1643 | 5.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 12 | 12 | 0.84 | 1.14 | 30.7% | 0.0% | 3.5% |
| Cthulhu Creature | 12 | 12 | 1.12 | 1.71 | 31.2% | 0.0% | 4.2% |
| Fantasy Creature | 12 | 12 | 0.91 | 1.40 | 20.4% | 0.0% | 3.6% |
| Ghost | 12 | 12 | 1.51 | 1.62 | 25.4% | 25.4% | 3.7% |
| House Pet | 12 | 12 | 1.29 | 1.30 | 33.5% | 0.0% | 4.0% |
| Kaiju | 15 | 14 | 1.20 | 1.72 | 41.4% | 0.0% | 2.9% |
| Robot | 12 | 12 | 0.77 | 0.90 | 41.6% | 0.0% | 3.9% |
| War Marine | 12 | 11 | 2.54 | 2.68 | 31.9% | 31.9% | 4.2% |

## Hard · ordinary · traits on · 05:00 / 03:00 / 02:00 · Coffee table

99 runs, 99 seeds, 33 heroes. 99 deaths and 0 capped runs.

The design target is 0.4–1.2 days. Estimated survival at these boundaries is 85.9% and 16.2%.

| Median days | 95% bounds | RMST through 3.00 days | Death by 1 min | Death by 3 min | Survive first dawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.68 | 0.58 to 0.80 | 0.76 days | 0.0% | 7.1% | 20.2% |

First-dawn survival has a 95% interval of 13.5% to 29.2%.

Among runs reaching the first dawn, estimated mortality in the following 120 seconds was **20.0%**.

Most frequent final attackers included Common house shrew (19), Paper wasp (9), Dwarf hamster (6).

| Phase | Observed minutes | HP lost per minute |
| --- | ---: | ---: |
| Day | 527.15 | 15.56 |
| Afternoon | 170.44 | 12.67 |
| Night | 58.86 | 12.67 |

| Night / day damage rate | Kills/min | Healing/min | Trait healing/min | Kills per ultimate | Longest chain | Longest quiet gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0.81 | 7.42 | 1.59 | 1.20 | 0.56 | 9 | 208.7 s |

| Dispatches | Hunts | Strikes | Hits | Scares | Longest guard | Longest flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 23206 | 12171 | 4732 | 527 | 783 | 5.0 s | 1.2 s |

| Class | Runs | Deaths | Median days | RMST days | Trait active | Guarded | In flight |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Aliens | 12 | 12 | 0.63 | 0.88 | 41.6% | 0.0% | 3.5% |
| Cthulhu Creature | 12 | 12 | 0.67 | 0.73 | 32.7% | 0.0% | 4.7% |
| Fantasy Creature | 12 | 12 | 0.56 | 0.63 | 26.7% | 0.0% | 4.4% |
| Ghost | 12 | 12 | 0.77 | 0.81 | 29.4% | 29.4% | 4.3% |
| House Pet | 12 | 12 | 0.50 | 0.58 | 39.4% | 0.0% | 3.7% |
| Kaiju | 15 | 15 | 0.85 | 0.89 | 41.4% | 0.0% | 3.2% |
| Robot | 12 | 12 | 0.40 | 0.45 | 48.9% | 0.0% | 4.2% |
| War Marine | 12 | 12 | 0.99 | 1.10 | 35.3% | 35.3% | 4.5% |

