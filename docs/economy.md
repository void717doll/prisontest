# economy simulation · 0.1.122

run from the client directory after configuring cmake. the last argument sets the number of rebirths per profile.

```sh
cmake --build build --target economy_sim
build/economy_sim . 3 > economy.csv
```

each row covers one lifetime prestige. seconds includes the wait at rank Z. cycle_seconds resets after each rebirth. total_seconds accumulates across cycles. automine_seconds_spent is the time balance required at the selected speed.

## findings

the first climb runs through A–Z. from P1 onward the mine stays at Z. each prestige subtracts one combined price including all 25 rank purchases and the fee of twice the Z price. unspent money carries over. each rebirth resets prestige to P0. rebirth becomes available at P1000, then P1500, then P2000, increasing by 500 each time. the rebirth purchase counts as another lifetime prestige.

the price multiplier starts at 27% of the scaled price at P1 and rises linearly to full price at P30. the growth exponent is 2.8 through lifetime prestige 1001, then 2.25.

| first cycle | mixed minutes for this prestige | mixed cumulative hours |
|---|---:|---:|
| 1 | 29.56 | 0.49 |
| 2 | 5.92 | 0.59 |
| 3 | 8.52 | 0.73 |
| 10 | 20.53 | 2.34 |
| 25 | 5.09 | 3.80 |
| 50 | 2.05 | 5.18 |
| 100 | 1.33 | 6.24 |
| 250 | 2.93 | 11.28 |
| 500 | 5.87 | 28.27 |
| 750 | 8.52 | 58.63 |
| 1000 | 12.86 | 104.90 |
| rebirth | 12.19 | 105.11 |

## mining hours per rebirth

| rebirth | manual 6 | manual 15 | auto 10 | sessions 6 | sell crystals 6 | mixed 6 |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 67.70 | 25.50 | 9085.00 | 156.65 | 15.93 | 105.11 |
| 2 | 273.20 | 102.55 | 39668.61 | 649.14 | 16.91 | 48.37 |
| 3 | 549.58 | 206.45 | 79586.94 | 1305.90 | 21.72 | 62.39 |

## assumptions and limits

- numbers are modeled mining time. no player telemetry was used. the simulator visits every rank, uses client prices, purchases, proc chances, multipliers and prestige transitions, and batches expected block yields. it assumes 70% of a layer or blast remains available.
- each profile reinvests in efficiency where applicable, token greed, fortune, sapphire greed, experienced, jackhammer and greed when unlocked. purchases use up to 45% of the remaining relevant wallet per enchant per batch, except efficiency. all prestige points and perks go into money.
- manual rates are hit ceilings. auto assumes unlimited paid time, no direct-only effects and no manual setup. it measures an extreme case. sessions and mixed apply 15 minutes of idle decay every 30 mining minutes, excluding breaks from totals.
- sell crystals assumes every milestone crystal rolls sell at the midpoint. only mixed collects golden blocks, assuming 50% success and averaging frenzy uptime. mixed also buys explosive and rotates token, sell and xp rolls. these are sensitivity checks. individual drops, movement, menu time, resets, queue delays, temporary boosts, pets, robots, other enchants and side activities can change real times.
- concentrated sell rolls can still compress later cycles sharply. breaks without gear also remain costly. compare actual prestige records across play styles before increasing permanent multipliers.
