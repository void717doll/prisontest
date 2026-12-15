# playing prisontest

see the [controls](../README.md#playing) or type `/help` in chat.
each world keeps its own progress. press Esc to see the current world name.
choose **Singleplayer** to rename or delete a world. confirming deletion
removes the save and its backup.
**Import World** makes a separate copy of a native or Godot `.json` save.
paste its path or drop the file into the window; the original stays unchanged.

## ranks and rewards

use `/rankup` for one rank or `/rankupmax` for every rank you can afford.
ranking up changes the remaining stone and ore in place. your tunnels and
the refill timer stay intact. at rank Z, `/prestige` shows the fee. [automatic purchases](../README.md#playing)
pause in menus, challenge shafts and boss fights.

- `/milestones` tracks blocks, prestiges, contracts, pets hatched, crystals
  and parts identified, shaft floors cleared and bosses defeated. claim each
  tier once. after the listed tiers, each new target doubles and awards more
  points. spend points in the point shop or on mine upgrades.
- `/daily` gives money, tokens, a crystal and points once per UTC day.
  prestige and rebirth increase the payout. consecutive claims add a bonus
  through day 30. miss a day and the streak resets.
- under `/milestones`, **Auto bonuses** shows the next five mining payouts.
  after a million blocks, each doubling pays four more bonuses.
- `/stats` shows lifetime totals, including progress recorded in older saves.
  `/records` shows your fastest prestige, biggest enchant payouts and best
  mining minute. development worlds skip records.

## mining

every 2,500 blocks you break with the pickaxe adds 0.1x to mining money,
tokens, gems and EXP. rampage caps at +100x after 2.5 million blocks. enchants,
bombs and the autominer don't build the streak. the red bar appears above
+0.1x. after 30 seconds idle, the streak drops 5% every 30 seconds until you
resume mining.

mine 250 blocks with your pickaxe to start a 45-second rush. the first
doubles mining money, the second triples tokens and gems, and the third doubles EXP.
the cycle repeats. each rush ends before the next 250 blocks start counting.
check `/boosts` for progress. pausing freezes both rampage and rush timers.
closing the world clears both.

`/shaft` opens after your first prestige. deeper floors pay more points
and refill as needed. every tenth floor pays double. `/contracts` and
`/expeditions` offer larger goals and more points as you finish more jobs.

the autominer countdown shows how long your stored time will last at the
current speed. the scoreboard shows the stored time and blocks per second.
other countdown bars show active multipliers and temporary enchant effects.

you can have four mine bombs active at once. they explode on impact or when
the fuse ends. lucky drops follow total prestige, from tier 1 at P0 and P1
to tier 20 at P20 and above. rebirths keep this progress.

at pickaxe level 1,000, mining can wake a boss above the middle of the mine.
each block you break directly with your pickaxe deals one damage. you have
three minutes. mine anywhere in the quarry. enchant clears and bombs don't count.
a win earns points and a crystal. if your inventory fills up, use
`/boss claim` after making room.

open **More → Quarry Styles** to change the surroundings, paths, lamps,
flowers and banners without refilling the mine. each set unlocks at the
listed total prestige or rebirth. total prestige carries across rebirths.

in **Settings → Display → Seasonal Overlay**, choose **Christmas** for snow
and coloured lights, or **Halloween** for pumpkins, cobwebs and orange and
purple lights. **Off** restores the base scenery.
each world remembers its own overlay.

## equipment and pets

in **Settings → Auto Combine**, turn on **Multipliers** or **Crystals**
for this world. four sell multipliers with the same strength and duration
make one with double the strength (up to 25x) and triple the duration.
four unidentified crystals or dust of the same tier make a crystal one
tier higher. both switches work on inventory items only.

open `/enchant` and choose **Max affordable** to preview a purchase.
check the quantity and cost before pressing **Buy**. the quantity
resets to one after buying or switching enchants.

at pickaxe level 10, buy SapphireGreed for 25,000 tokens. its percentage
increase from that price is 2.5 times Token Greed’s. at level 40,
spend 3 million sapphires on RubyGreed. mine directly to find gems.
the base drop starts at 1 million and gains another million at total prestige
1, 3, 7, 15 and so on. each extra Greed level adds 2% of the base for that
gem. token boosts, Rampage and Token Rush multiply the result.

equip a matching set of parts and use `/parts` to prestige your pickaxe.
prestige consumes the parts and adds a permanent 1% to money, tokens and EXP.

crystal boosts range from 1–10% at tier 1 to 460–700% at tier 10.
crafting can raise them further. matching crystals in unlocked slots stack at their full value.
enable **Crystal tiers** under **Display** to see tiers on your pickaxe.

`/combinecrystals` combines selected crystals and dust four at a time
through as many tiers as possible. preview the result before confirming.
equipped crystals stay in place and unused items keep their rolls.

removing an egg in `/pets` pauses hatching. put it back to resume, even
after reloading. the scoreboard counts ready pets separately. turn off
**Pet Companion** to hide your pet while keeping its boost.

## inventory

`/filter` handles new drops. unlisted items stay in your inventory.
**Void** deletes a drop without paying tokens. for items you already own,
open `/bin`, choose **Trash Selected** and confirm.
