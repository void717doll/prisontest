# game data

the client reads these json files through `src/common.cpp`. the source tables
are stored here in git and included in every client package. use `--assets "$PWD"`
from the repository root to preview edits before rebuilding the client.

| file | contents |
| --- | --- |
| `balance.json` | currency caps, reward rates, fortune limits, prestige scaling, bosses and mine reset rules |
| `ranks.json` | the A-Z rank order and base purchase costs |
| `blocks.json` | legacy block ids and fallback money/EXP rewards; retained for older items and tests |
| `mine.json` | mine bounds, spawn, refill timing and the 26 smooth/ore block pairs with source texture expressions |
| `native_economy.json` | native-only currency labels, enchant price overrides, gem/fuel chances and robot progression |
| `native_content.json` | pet mutation traits and their chances |
| `enchants.json` | enchant order, labels, colors, prices, caps, progression scaling and proc parameters |
| `crystals.json` | the fourteen pickaxe levels that unlock crystal slots |
| `source_systems.json` | pouches, autominer upgrades, pet tiers, milestones, salvage, lucky drops, book eligibility and native progression |
| `help.json` | short help pages, search keywords, command categories, descriptions, syntax, aliases and developer-command visibility |

keep ids stable: saves and equipped item metadata refer to them. changing a
price or boost affects existing worlds when loaded; it does not rewrite their
items. rank order, paired mine blocks, pouch capacities and crystal slot count
also have matching limits in code. changing those structures requires updating
their consumers and migrations, not just editing a number.

`prestige_cost_multiplier` starts the prestige fee at twice the current rank Z
price. `prestige_cost_multiplier_per_level` adds 1.5 for each lifetime prestige,
on top of the existing rank cost growth. the first three prestige fees are about
14.75, 50.29 and 132.09 billion money. fees stay within the currency cap.

Part Finder starts at 6,337 tokens and Crystal Finder at 380. both use the
normal enchant progression and step scaling and unlock at pickaxe level 10.

`source_systems.json` lists achievement tiers as `[target, points]` pairs.
each track reads a saved statistic. claims use `stat:target` keys in
`reward_claims` so the existing numeric mining bonuses still pay automatically.

`source_systems.json` contains native-only `vault` prices: `page_base_cost` is
the second page's price, and `page_cost_multiplier` scales each later purchase.
the first extra page costs 100 trillion money; each subsequent page costs six
times more. all 24 purchases stay below the currency cap without flattening.
vault pages contain 54 slots, capped at 25 pages in the native code. already
purchased pages retain their names and items.

the native-only `discoveries` extension defines per-refill pocket chance, pocket
size/color and one theme name per rank. the renderer reserves one atlas tile for
pocket ore. actual digs drop ordinary unidentified crystals through automatic
item delivery. caves and buried crates are no longer generated.

native progression uses `regions` and `mine_upgrades`. regions specify rebirth
gates, ore offsets/layouts and theme colors. upgrade level arrays define caps,
prices and rebirth gates; ore density adds two percentage points per level and
pockets add one block. ore blocks pay tokens rather than money, so density changes
that mix. prices stay fixed per tier, with no current-prestige multiplier.
owned levels survive price changes.

`part_specializations` retains additive money/token/EXP/egg modifiers for already
owned parts. no forge recipes remain. queued rewards keep their captured bonuses.
on save load, stored forge items return without filtering; full inventory and
vaults retain pending items until room is available. retired materials convert
to points and crate upgrades refund their historical costs once. existing item
metadata, excavations and non-retired upgrades remain intact.

`native_content.json` defines pet mutation traits.

mutations roll once at hatch completion with probability `chance`. saved pet
metadata retains the trait and roll marker; merging inherits a valid parent
trait or rolls once when none exists. only the active pet grants the configured
secondary bonus. robot savings use integer hundredths in `fuel_credit`, so
batching cannot change consumption and empty tanks grant no boost. pending
rewards retain the original paid robot and equipment multipliers.

block/ore contracts and expeditions credit proc mining using the existing
compressed count, spread across queued payouts. manual mining, bomb excavation
and autominer ticks count directly. this limits side rewards without changing
core enchant money/EXP, hatchery or drop formulas.

`balance.json` contains rampage's idle interval, decay ratio, block step and
bonus cap. only direct pickaxe breaks increase the streak and refresh its
30-second idle countdown. each idle interval removes 5% of the streak, rounded
down to whole blocks. each 2,500 raw blocks adds +0.1x mining money, tokens and EXP.
the streak and bonus stop growing at 2,500,000 blocks and +100x. the red bar appears
only above +0.1x. enchant clears, bombs and automining cannot build or refresh
rampage. automining receives no rampage bonus. the streak is session-only;
queued rewards retain their captured bonus across decay and saves.

each completed pickaxe prestige adds 1% to money, token and EXP equipment bonuses.
this permanent bonus is separate from the caps on equipped parts and crystals;
the existing overall multiplier caps still apply. P1 is the unprestiged tool.

`balance.json` also defines `bosses`: manual mining with a level 1000+ pickaxe
has a 1-in-50,000 chance per block to awaken one above the center of the mine. encounters
last 180 seconds, with 1800 seconds between possible spawns. the highest unlocked
variant is used: Stone Titan at total prestige 0, Crystal Colossus at 25 and
Ember Titan at 100. their health is 120/180/240, points are 3/5/8 and crystal
tiers are 1/2/3.

each direct pickaxe break anywhere in the mine deals one damage. enchant clears
and mine bombs do not count. changing regions, entering a shaft or starting the autominer
ends the encounter. health, remaining time and cooldown save with the world;
offline time does not advance them. a victory credits points and the statistic
once. if inventory is full, the saved crystal waits for `/boss claim` and prevents
another spawn until collected. `/test boss` summons the unlocked variant in a
development world.

each doubling of shaft depth adds 150 blocks, 0.1 to the dig scale and
one point. every tenth floor doubles the payout. floors refill as needed.
the save holds the active floor, its terms and the mine to return to.

contracts and expeditions increase targets and points after 5, 15, 35, 75
and subsequent completions on the same curve. each counts its own completions.
contracts also gain one stage per rebirth through ten, then at 11, 13, 17
and so on. accepted terms stay in the save. expeditions use the unlocked
species route or the quarry. pet levels reduce targets by 0.2% each through
level 75. food and egg quantities stay fixed.

each achievement track continues by doubling the last target and adding
the last fixed point award to each successive payout. `reward_milestones`
sets automatic bonuses through one million blocks. each doubling adds four
evenly spaced payouts. tokens scale with the block ratio to the power 1.5.

mine upgrades are available before rebirth: ore density costs 500b/10 points,
2.5t/25 points and 10t/50 points for its first three levels. the last two cost
50t/100 points at rebirth 1 and 250t/250 points at rebirth 2. ore pockets cost
2.5t/25 points, then 25t/100 points at rebirth 1. owned levels stay unchanged.

`daily_rewards.milestones` sets money, tokens, points and crystal tier at total
prestige 0, 1, 5, 10, 25, 50 and 100. claims use utc calendar days from the device
clock. consecutive claims add 10% per day through day 30; missing a day resets
the streak. rebirth adds 50% per level, capped at 100. crystal tier gains one at
streak days 7 and 14 and each of the first two rebirths, capped at T10; quantity
stays at one. the world saves the last claim day, streak and best streak.
full inventory prevents the entire claim; claims bypass automatic filters.

run the static audit after editing:

```sh
python3 tools/check_data.py .
ctest --test-dir build --output-on-failure
```

the audit rejects duplicate keys/ids, non-finite numbers, broken rank/block
pairing, invalid costs/colors/unlocks, missing terrain textures and malformed
help entries. it checks the current structure; gameplay formula and transfer
behavior remain covered by the local C++ tests. the github workflow only builds
and packages the client.

the bundled `help.json` works offline. the optional help API can update articles
and descriptions only. the native client retains local command categories, syntax, aliases
and developer visibility, including when an API response omits some commands.
the help API cannot change balance, item stats or command implementations.
the three native progression/economy tables require `data_revision: 2` together.
older or mixed packs are rejected. gameplay tables are updated with the client
package; see [game assets](../docs/ASSETS.md).

## native gem economy

only the native loader reads `native_economy.json`. it merges `defs` into the
base enchant definitions, appends `order`, adds `effects`, and exposes
`currencies`/`robots`/`endgame` through the existing systems table. new gem wallets default to zero; existing enchant levels survive.

SapphireGreed starts at 25,000 tokens. apply 2.5 times Token Greed's
percentage growth from level one, then round each price up before summing.
other native prices use `ceil((base_cost + current_level * step) * late_scale)` per
level. `late_cost_scaling` applies to both native and ordinary enchants; its
multiplier is 1 below its start level. gem enchants start scaling at level 100
with power 0.5. Time Finder starts at 10 because its cap is 100.
SapphireGreed costs tokens, RubyGreed costs sapphires. direct pickaxe blocks
roll sapphires at up to 2.5% and rubies at up to 0.5%. multiply the configured
amount by `1 + floor(log2(1 + total prestige))` and `1 + 0.02 * (level - 1)`
for the matching Greed enchant. apply token boosts, specialization, robots,
Hyper Surge, Rampage and Token Rush, then round to whole gems. token ore
pace and fortune rolls only affect ore. robot upgrades use their own
`upgrade_cost_multiplier`.

on load, saves without `gem_currency_version: 1` convert existing gem balances
at 1:1m, then record that version. both wallets use the ordinary currency cap
instead of the smaller progression-counter cap. purchased levels and other
currencies do not change.
FuelFinder and robot discovery also use manual blocks only. fuel items
supply 250 units. loaded fuel stays unchanged.

`currencies.*.color` supplies scoreboard values, chat amounts and menu costs.
tokens use gold (`#ffcc44`); Token Greed lore and TokenBoost robots use the same
palette entry. item tiers, rename tokens and custom enchant colours remain separate.

legacy vaults without `vault_page_size` use 27-slot page boundaries. the native
loader expands each page to 54 slots, preserving page names and item metadata,
and writes `vault_page_size: 54` to avoid expanding again on later loads.

`endgame` lists the native enchants with manual-only rare rolls and saved
remaining timers. their effects define chances, cooldowns, durations and bounded
boost factors. Jackpot uses this path too. Energizer's allowlist deliberately
excludes itself, Rewind, Jackpot and Credit Finder; changes cannot enable loops.
Rewind's eight-second income window is temporary and never records its own bonus.
