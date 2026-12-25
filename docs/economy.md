# economy simulation · 0.1.119

run from the client directory after configuring cmake. the last argument sets the number of rebirths per profile.

```sh
cmake --build build --target economy_sim
build/economy_sim . 10 > economy.csv
```

each row covers one lifetime prestige. seconds includes the wait at rank Z. cycle_seconds resets after each rebirth. total_seconds accumulates across cycles. automine_seconds_spent is the time balance required at the selected speed.

## findings

the first climb runs through A–Z. from P1 onward the mine stays at Z. each prestige subtracts one combined price including all 25 rank purchases and the fee of twice the Z price. unspent money carries over. each rebirth resets the visible prestige to p0 and adds 25 to the next target. reaching p100, p125 or p150 unlocks the corresponding paid rebirth step. older saves get credit for ranks already purchased. after the first climb, z_seconds covers the entire prestige.

the opening cost exponent is 5.2 through the first 101 prestiges, then 2.25. raising the opening exponent to 6.5 in a trial without golden events pushed the mixed profile above 1,100 hours. the selected curve aims for roughly 100 mining hours in the mixed profile. the previous 101x rampage cap yielded a 7.5 hour first cycle at 15 hits per second. the 3x cap raises that to 22.7 hours. golden blocks now use a 5–15 minute active mining timer, with a mean wait of 10 minutes before the next eligible break.

| first cycle | mixed minutes for this prestige | mixed cumulative hours |
|---|---:|---:|
| 1 | 29.6 | 0.5 |
| 10 | 25.2 | 5.1 |
| 25 | 28.2 | 11.7 |
| 50 | 65.3 | 31.1 |
| 75 | 101.9 | 58.3 |
| 101 | 170.6 | 112.8 |

## mining hours per rebirth

| rebirth | manual 6 | manual 15 | auto 10 | sessions 6 | sell crystals 6 | mixed 6 |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 60.60 | 22.73 | 6980.36 | 138.99 | 33.39 | 112.82 |
| 2 | 238.14 | 89.48 | 34665.56 | 565.73 | 17.30 | 43.13 |
| 3 | 364.81 | 137.16 | 52788.89 | 873.90 | 14.49 | 52.74 |
| 4 | 516.48 | 193.95 | 74898.61 | 1223.96 | 14.59 | 55.81 |
| 5 | 696.21 | 261.52 | 100825.00 | 1651.90 | 15.60 | 42.60 |
| 6 | 900.52 | 338.29 | 130387.22 | 2138.09 | 19.50 | 46.89 |
| 7 | 1125.02 | 422.61 | 162885.56 | 2671.93 | 24.04 | 53.63 |
| 8 | 1384.97 | 521.17 | 199312.78 | 3290.31 | 28.57 | 49.86 |
| 9 | 1778.87 | 670.42 | 253949.17 | 4227.31 | 32.94 | 65.47 |
| 10 | 2253.85 | 849.43 | 321758.33 | 5355.75 | 36.48 | 87.60 |

## assumptions and limits

- numbers are modeled mining time. no player telemetry was used. the simulator visits every rank, uses client prices, purchases, proc chances, multipliers and prestige transitions, and batches expected block yields. it assumes 70% of a layer or blast remains available.
- each profile reinvests in efficiency where applicable, token greed, fortune, sapphire greed, experienced, jackhammer and greed when unlocked. purchases use up to 45% of the remaining relevant wallet per enchant per batch, except efficiency. all prestige points and perks go into money.
- manual rates are hit ceilings. auto assumes unlimited paid time, no direct-only effects and no manual setup. it measures an extreme case. sessions and mixed apply 15 minutes of idle decay every 30 mining minutes, excluding breaks from totals.
- sell crystals assumes every milestone crystal rolls sell at the midpoint. only mixed collects golden blocks, assuming 50% success and averaging frenzy uptime. mixed also buys explosive and rotates token, sell and xp rolls. these are sensitivity checks. individual drops, movement, menu time, resets, queue delays, temporary boosts, pets, robots, other enchants and side activities can change real times.
- concentrated sell rolls can still compress later cycles sharply. breaks without gear also remain costly. compare actual prestige records across play styles before increasing permanent multipliers.
