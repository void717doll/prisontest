# economy simulation · 0.1.115

run from the client directory after configuring cmake. the last argument sets the number of rebirths per profile.

```sh
cmake --build build --target economy_sim
build/economy_sim . 10 > economy.csv
```

each row covers one lifetime prestige. seconds includes the wait at rank Z. cycle_seconds resets after each rebirth. total_seconds accumulates across cycles. automine_seconds_spent is the time balance required at the selected speed.

## findings

at six direct hits per second the old first rebirth took an estimated 1,001 mining hours. by prestige 101 the fee alone accounted for 98% of that prestige. the old seventh-power rank curve and growing fee compounded each other. the fee now stays at twice rank Z and the rank exponent falls from 3.8 to 2.25 after rebirth one, preserving the price at the transition.

| lifetime prestige | previous minutes | revised minutes |
|---|---:|---:|
| 1 | 29.5 | 29.5 |
| 10 | 25.7 | 7.1 |
| 50 | 236.3 | 2.5 |
| 75 | 729.7 | 2.3 |
| 101 | 3184.7 | 3.2 |

the previous run used the original prices and rewards and approximated experienced above level 1,000. these estimates assume continuous manual mining without equipped gear. with breaks, the first pass still needed 72 minutes for prestige 10 in the mixed profile. opening jackhammer at level 75 and increasing the sapphire cost step brought that to 19 minutes. the new p75 crystal bridges the 51-prestige gap between p50 and rebirth. token grants now recur, growing one step each time the cycle number doubles.

## mining hours per rebirth

| rebirth | manual 6 | manual 15 | auto 10 | sessions 6 | sell crystals 6 | mixed 6 |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 7.09 | 2.73 | 703.03 | 22.24 | 6.10 | 20.99 |
| 2 | 4.35 | 1.68 | 1849.75 | 30.55 | 0.46 | 2.45 |
| 3 | 3.66 | 1.42 | 2149.61 | 35.72 | 0.30 | 2.60 |
| 4 | 3.31 | 1.28 | 2409.31 | 40.12 | 0.32 | 1.91 |
| 5 | 3.12 | 1.20 | 2675.77 | 44.51 | 0.32 | 1.21 |
| 6 | 2.97 | 1.15 | 2930.72 | 48.85 | 0.27 | 1.23 |
| 7 | 2.84 | 1.10 | 3130.03 | 52.26 | 0.26 | 1.08 |
| 8 | 2.72 | 1.05 | 3293.00 | 55.23 | 0.26 | 1.17 |
| 9 | 2.60 | 1.01 | 3440.11 | 57.73 | 0.24 | 1.43 |
| 10 | 2.54 | 0.98 | 3610.42 | 61.12 | 0.20 | 1.75 |

## assumptions and limits

- numbers are modeled mining time. no player telemetry was used. the simulator visits every rank, uses client prices, purchases, proc chances, multipliers and prestige transitions, and batches expected block yields. it assumes 70% of a layer or blast remains available.
- each profile reinvests in efficiency where applicable, token greed, fortune, sapphire greed, experienced, jackhammer and greed when unlocked. purchases use up to 45% of the remaining relevant wallet per enchant per batch, except efficiency. all prestige points and perks go into money.
- manual rates are hit ceilings. auto assumes unlimited paid time, no direct-only effects and no manual setup. it measures an extreme case. sessions and mixed apply 15 minutes of idle decay every 30 mining minutes, excluding breaks from totals.
- sell crystals assumes every milestone crystal rolls sell at the midpoint. mixed also buys explosive and rotates token, sell and xp rolls. these are sensitivity checks. individual drops, movement, menu time, resets, queue delays, temporary boosts, pets, robots, other enchants and side activities can change real times.
- concentrated sell rolls can still compress later cycles sharply. breaks without gear also remain costly. compare actual prestige records across play styles before increasing permanent multipliers.
