# economy simulation · 0.1.117

run from the client directory after configuring cmake. the last argument sets the number of rebirths per profile.

```sh
cmake --build build --target economy_sim
build/economy_sim . 10 > economy.csv
```

each row covers one lifetime prestige. seconds includes the wait at rank Z. cycle_seconds resets after each rebirth. total_seconds accumulates across cycles. automine_seconds_spent is the time balance required at the selected speed.

## findings

the first climb runs through A–Z. from P1 onward the mine stays at Z. each prestige subtracts one combined price including all 25 rank purchases and the fee of twice the Z price. unspent money carries over. older saves get credit for ranks already purchased. after the first climb, z_seconds covers the entire prestige.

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
| 2 | 183.26 | 68.87 | 26691.94 | 435.86 | 13.93 | 32.59 |
| 3 | 218.69 | 82.18 | 31708.89 | 521.69 | 8.96 | 35.69 |
| 4 | 248.97 | 93.53 | 35963.06 | 596.76 | 7.04 | 26.85 |
| 5 | 271.93 | 102.11 | 39446.67 | 644.76 | 6.41 | 16.56 |
| 6 | 292.46 | 109.85 | 42374.72 | 693.71 | 6.68 | 16.84 |
| 7 | 310.21 | 116.53 | 44926.94 | 735.95 | 6.87 | 14.70 |
| 8 | 325.54 | 122.29 | 47141.67 | 772.56 | 6.83 | 11.55 |
| 9 | 338.55 | 127.16 | 49010.83 | 803.84 | 6.48 | 13.77 |
| 10 | 349.64 | 131.35 | 50621.11 | 830.56 | 5.44 | 12.47 |

## assumptions and limits

- numbers are modeled mining time. no player telemetry was used. the simulator visits every rank, uses client prices, purchases, proc chances, multipliers and prestige transitions, and batches expected block yields. it assumes 70% of a layer or blast remains available.
- each profile reinvests in efficiency where applicable, token greed, fortune, sapphire greed, experienced, jackhammer and greed when unlocked. purchases use up to 45% of the remaining relevant wallet per enchant per batch, except efficiency. all prestige points and perks go into money.
- manual rates are hit ceilings. auto assumes unlimited paid time, no direct-only effects and no manual setup. it measures an extreme case. sessions and mixed apply 15 minutes of idle decay every 30 mining minutes, excluding breaks from totals.
- sell crystals assumes every milestone crystal rolls sell at the midpoint. only mixed collects golden blocks, assuming 50% success and averaging frenzy uptime. mixed also buys explosive and rotates token, sell and xp rolls. these are sensitivity checks. individual drops, movement, menu time, resets, queue delays, temporary boosts, pets, robots, other enchants and side activities can change real times.
- concentrated sell rolls can still compress later cycles sharply. breaks without gear also remain costly. compare actual prestige records across play styles before increasing permanent multipliers.
