# economy simulation · 0.1.125

run from the client directory after configuring cmake. the last argument sets the number of rebirths per profile.

```sh
cmake --build build --target economy_sim
build/economy_sim . 3 > economy.csv
```

each row covers one lifetime prestige. seconds includes the wait at rank Z. cycle_seconds resets after each rebirth. total_seconds accumulates across cycles. automine_seconds_spent is the time balance required at the selected speed.

## findings

the first climb runs through A–Z. from P1 onward the mine stays at Z. each prestige subtracts one combined price including all 25 rank purchases and the fee of twice the Z price. unspent money carries over. each rebirth resets prestige to P0. rebirth becomes available at P1000, then P1500, then P2000, increasing by 500 each time. the rebirth purchase counts as another lifetime prestige.

mining money, tokens and pickaxe xp gain 1% per prestige and 10% per rebirth, added across cycles. the rollover purchase counts only as a rebirth. after p100, every 50 levels pays the p100 token grant times the square root of (level / 100).

the price multiplier starts at 26% of the scaled price at P1 and rises linearly to full price at P30. the growth exponent is 2.22 through lifetime prestige 1001, then 2.25.

| first cycle | mixed minutes for this prestige | mixed cumulative hours |
|---|---:|---:|
| 1 | 29.56 | 0.49 |
| 2 | 5.88 | 0.59 |
| 3 | 8.75 | 0.74 |
| 10 | 22.95 | 2.58 |
| 25 | 9.36 | 5.29 |
| 50 | 5.42 | 8.11 |
| 100 | 2.49 | 10.19 |
| 250 | 4.06 | 18.31 |
| 500 | 6.90 | 40.83 |
| 750 | 8.61 | 74.00 |
| 1000 | 11.87 | 117.36 |
| rebirth | 11.32 | 117.55 |

## mining hours per rebirth

| rebirth | manual 6 | manual 15 | auto 10 | sessions 6 | sell crystals 6 | mixed 6 |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 74.87 | 28.22 | 9976.67 | 174.02 | 18.49 | 117.55 |
| 2 | 260.62 | 97.86 | 37774.44 | 615.36 | 16.29 | 45.89 |
| 3 | 556.19 | 208.99 | 80460.28 | 1334.15 | 20.94 | 63.08 |

## assumptions and limits

- numbers are modeled mining time. no player telemetry was used. the simulator visits every rank, uses client prices, purchases, proc chances, multipliers and prestige transitions, and batches expected block yields. it assumes 70% of a layer or blast remains available.
- each profile reinvests in efficiency where applicable, token greed, fortune, sapphire greed, experienced, jackhammer and greed when unlocked. purchases use up to 45% of the remaining relevant wallet per enchant per batch, except efficiency. all prestige points and perks go into money.
- manual rates are hit ceilings. auto assumes unlimited paid time, no direct-only effects and no manual setup. it measures an extreme case. sessions and mixed apply 15 minutes of idle decay every 30 mining minutes, excluding breaks from totals.
- sell crystals assumes every milestone crystal rolls sell at the midpoint. only mixed collects golden blocks, assuming 50% success and averaging frenzy uptime. mixed also buys explosive and rotates token, sell and xp rolls. these are sensitivity checks. individual drops, movement, menu time, resets, queue delays, temporary boosts, pets, robots, other enchants and side activities can change real times.
- concentrated sell rolls can still compress later cycles sharply. breaks without gear also remain costly. compare actual prestige records across play styles before increasing permanent multipliers.
