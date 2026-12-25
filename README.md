# prisontest

**multiplayer in development** · `multiplayer-wip`

mine stone for money and ore for tokens.
spend tokens on your pickaxe and money on ranks. reach rank Z to prestige
and start again with your gear.

[download a release](https://github.com/void717doll/prisontest/releases)
for windows, macos or linux, or [build this branch](#build) to test multiplayer.

## multiplayer

1. open **Multiplayer** and enter the server address and port. for a test
   server running on your computer, use `127.0.0.1` and port `8787`.
2. register or log in on that server. the client and server must use the
   same protocol version.
3. type `/mine` to enter your mine or `/spawn` to return to the hub.

to mine together, invite a friend with `/mine invite <player>`. they can
join with `/mine go <your name>`. broken blocks and resets are shared.
each player keeps their own rewards and rank.

use `/mine add <player>` for ongoing access and `/mine kick <player>` to
revoke it. type `[item]` or `[inv]` in chat to share your held item or
inventory. open `/cosmetics` to equip skins, wings, capes, effects and tags.

### additional builds

- linux x64 — choose the deb for ubuntu 22.04, 24.04 or 26.04 lts or debian 12 or 13. for fedora 44 or 45, choose the matching rpm.
- arch linux x64 — install the downloaded `.pkg.tar.zst` with `sudo pacman -U` or run `cd packaging && makepkg -si` from the checkout.
- chromeos — enable the linux development environment and install the matching debian package. use x64 for intel or amd and arm64 for arm chromebooks.
- freebsd 15.2 amd64 — install `sdl2 libglvnd freetype2 png jsoncpp curl` with `pkg install`.
- openbsd 8.0 amd64 — install `sdl2 png jsoncpp curl` with `pkg_add`.

on bsd, extract the archive and run `./bin/prisontest` from the extracted directory. keep `share` next to `bin`.

## playing

for solo play, choose **Singleplayer** and create a world. the tutorial walks you through
your first pickaxe upgrade and rank.

| control | action |
| --- | --- |
| WASD and space | move and jump |
| left click | mine |
| right click | use an item |
| 1–9 or mouse wheel | select a hotbar slot |
| E | open inventory |
| M | open your pickaxe |
| T or / | open chat |
| Right Shift or F8 | edit the HUD |
| Esc | go back or pause |

press **M**, then choose **More** to find the point shop, contracts and
milestones. type `/milestones claim` to collect earned points or `/help` to
look up a command.

under **Settings → Gameplay**, **Auto Rank Up** buys all affordable ranks.
**Auto Prestige** spends your entire cash balance once you can afford the
fee at rank Z. it also triggers rebirths. both switches start off in each world.

see the [player guide](docs/PLAYING.md) for mining streaks, equipment,
pets, bosses and rewards.

## assets and saves

| system | save and settings folder |
| --- | --- |
| linux | `$XDG_DATA_HOME/prisoncpp/` or `~/.local/share/prisoncpp/` |
| macos | `~/Library/Application Support/prisoncpp/` |
| windows | `%LOCALAPPDATA%/prisoncpp/` |

use `--save-dir PATH` to choose a save folder. settings live in its parent
folder. each build includes
the [listed assets](resources.txt). use `--assets "$PWD"` from the project
root to test local changes.

## build

the client uses C++17, CMake 3.21+, SDL2, OpenGL, FreeType, libpng, JsonCpp
and libcurl 7.62+. see [desktop builds](docs/PACKAGING.md) for windows,
macos and release packages.

on debian or ubuntu, install the dependencies and run `./run.sh`.

```sh
sudo apt install build-essential cmake pkg-config libsdl2-dev libgl-dev \
  libfreetype-dev libpng-dev libjsoncpp-dev libcurl4-openssl-dev
./run.sh
```

## development

these commands build the game and run the checks without launching it.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 2
python3 tools/check_data.py .
ctest --test-dir build --output-on-failure
```

the linux executable is `build/prisontest`. see [game data](data/README.md)
for balance tables and [game assets](docs/ASSETS.md) for artwork and packaging.

<details>
<summary>sync the companion site and assets</summary>

if the checkout has sibling `site/` and `assets/` repositories, edit
`data/help.json` alongside gameplay changes. `./run.sh` syncs the client
files before building. you can also sync and check the site separately.

```sh
python3 tools/sync_workspace.py
python3 tools/sync_workspace.py --check
```

`python3 tools/sync_workspace.py --install-hooks` installs local pre-commit
checks in the workspace repositories.

</details>

## credits and license

- Pramsing — game direction inspired by VexedMC.
- void717doll — adaptation of the original concept.
- themightyglider — [breaking rock](https://opengameart.org/content/breaking-rock) (CC0).
- Mojang Studios — player movement and first-person animation references.
- Luanti contributors — multiplayer direction.
- [Cookie Clicker (Steam)](https://store.steampowered.com/app/1454400/Cookie_Clicker/) — inspired golden blocks and reward pacing.
- Codex — code assistance.

source is licensed under [GPL-3.0](LICENSE). textures, fonts and sounds have their own
[credits and licenses](ASSET_CREDITS.md).
