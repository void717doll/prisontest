# playing prisontest

see the [controls](../README.md#playing) or type `/help` in chat.
each world keeps its own progress.

## ranks and rewards

use `/rankup` for one rank or `/rankupmax` for every rank you can afford.
at rank Z, `/prestige` shows the fee. [automatic purchases](../README.md#playing)
pause in menus, challenge shafts and boss fights.

- `/milestones` tracks blocks, prestiges, contracts, pets hatched, crystals
  and parts identified, shaft floors cleared and bosses defeated. claim each
  tier once. spend points in the point shop or on mine upgrades.
- `/daily` gives money, tokens, a crystal and points once per UTC day.
  prestige and rebirth increase the payout. consecutive claims add a bonus
  through day 30. miss a day and the streak resets.
- `/rewards` lists the automatic bonuses for mining blocks.
- `/stats` shows lifetime totals, including progress recorded in older saves.
  `/records` shows your fastest prestige, biggest enchant payouts and best
  mining minute. development worlds skip records.

## mining

every 2,500 blocks you break with the pickaxe adds 0.1x to mining money,
tokens and EXP. rampage caps at +100x after 2.5 million blocks. enchants,
bombs and the autominer don't build the streak. the red bar appears above
+0.1x. after 30 seconds idle, the streak drops 5% every 30 seconds until you
resume mining. closing the world clears it.

the autominer countdown shows how long your stored time will last at the
current speed. the scoreboard shows the stored time and blocks per second.
other countdown bars show active multipliers and temporary enchant effects.

you can have four mine bombs active at once. they explode on impact or when
the fuse ends. lucky drops follow total prestige, from tier 1 at P0 and P1
to tier 20 at P20 and above. rebirths keep this progress.

at pickaxe level 1,000, mining can wake a boss. use `/boss` to reach the
entrance and hold left click on the bright spot. you have three minutes.
a win earns points and a crystal. if your inventory fills up, use
`/boss claim` after making room.

`/quarry` changes the surroundings without refilling your mine. prestige
opens more choices for paths, lamps, flowers and banners.

## equipment and pets

equip a matching set of parts and use `/parts` to prestige your pickaxe.
prestige consumes the parts and adds a permanent 1% to money, tokens and EXP.

crystal boosts range from 1–10% at tier 1 to 460–700% at tier 10.
crafting can raise them further. equipped boosts cap at +10,000% per type.
enable **Show Crystal Tiers** in Settings to see tiers on your pickaxe.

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
