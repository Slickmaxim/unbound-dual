<p align="center">
  <img src="docs/assets/banner-v030.png" alt="Unbound Dual: your adventure above, your team below" width="100%">
</p>

<p align="center">
  <a href="LICENSE"><img alt="License: GPLv3 with attribution" src="https://img.shields.io/badge/license-GPLv3-a98be5?style=flat-square"></a>
  <img alt="Platform: Nintendo 3DS" src="https://img.shields.io/badge/platform-Nintendo_3DS-8be5d0?style=flat-square">
  <img alt="Supported ROMs: English (+Z-A), Spanish, German and Russian" src="https://img.shields.io/badge/Unbound-EN%20%2F%20ES%20%2F%20DE%20%2F%20RU%20%2B%20Z--A-c3a6ff?style=flat-square">
  <img alt="Release v0.3.0" src="https://img.shields.io/badge/release-v0.3.0-e8bf7a?style=flat-square">
</p>

<p align="center">
  <b>Play Pokémon Unbound on the top screen. Keep your team, bag and map within reach below.</b><br>
  Speed through battles with fast forward and return to a saved moment with save states.<br>
  Powered by <a href="https://github.com/bheppe/gpsp-3d">gpSP 3D</a> and the portable companion interface from <a href="https://github.com/lidor30/pokedaisy">PokeDaisy</a>.
</p>

<p align="center">
  <a href="#installation">Installation</a> ·
  <a href="#the-bottom-screen">Features</a> ·
  <a href="#whats-new-in-v030">What’s new</a> ·
  <a href="#saves-and-settings">Saves &amp; settings</a> ·
  <a href="#building">Build</a> ·
  <a href="README_COMPANION_UK.md">Українською</a> ·
  <a href="README_ES.md">Español</a>
</p>

---

## Screenshots

<p align="center">
  <img src="docs/assets/game-top.png" alt="Pokémon Unbound running on the top screen" width="640"><br>
  <img src="docs/assets/companion-bottom.png" alt="PokeDaisy companion dashboard with the map, party and shortcuts on the bottom screen" width="512">
</p>

<p align="center"><sub>Top screen: Pokémon Unbound · Bottom screen: the companion dashboard in Dark theme.<br>Captured on real hardware, December 2026. Game artwork belongs to their respective owners.</sub></p>

## The bottom screen

A companion for **Pokémon Unbound** in English (including the Z-A Megas build), Spanish, German and Russian builds, designed for Nintendo 3DS, including Old 3DS in 2D. The game runs through gpSP's ARM11 JIT; the companion reads game data to display useful information while you play.

| Tab | What you can see |
| --- | --- |
| **PARTY** | Your team, levels, HP, status, moves, PP and Pokémon details. |
| **CUBE** | Inventory pockets, item quantities, names and descriptions. Use supported items from the Cube. The tab reads CUBO or КУБ for the corresponding ROM language. |
| **MAP** | The Borrius map, your position and places. |
| **CARD** | A PokeDaisy trainer card with front/back views. |
| **MENU** | The original gpSP settings, fast forward and save states. |

**Battle Cube.** While the game's battle commands are on screen, open **Cube** on the touch screen, pick an item and tap **Use**. Unbound opens its own item menu and selects that item. For medicine and supported berries, choose the target in the game when prompted. Poké Balls follow the game's normal battle rules. Press a game button to take over during automatic selection.

Choose from four **companion themes — Light, Dark, Hyperspace and Shadow**, set bottom-screen artwork to **Nearest or Smooth**, and adjust gpSP’s display, audio and button settings.

The companion opens on a dashboard with the Borrius map, six party slots, the battery percentage and a 24-hour console clock. Tap a slot for Pokémon details, or open the Pokédex, Cube, full map, settings or trainer card. **Home** returns to the dashboard, and Cube has a **Back** button in its header.

The Pokédex entry shows the Pokémon's types, weaknesses and resistances with multipliers, base stats, height, weight and ability; the list shows type badges for seen species.

The app uses **one HOME Menu CIA**. Choose your ROM once; later launches open it automatically. Prepared ROM data is cached to speed up subsequent starts.

> **Experimental build:** hardware behavior and performance depend on the console, game scene and settings. Trainer-card badges are currently unavailable. The banner uses the same game and companion captures shown above.

## What's new in v0.3.0

- **German and Z-A support.** The German Unbound 2.1.1.1 port and the English Z-A Megas build are supported, alongside English, Spanish and Russian. Fairy typing is corrected on every build.
- **Four themes.** Light, Dark, Hyperspace and Shadow (MENU → Display → Companion theme).
- **Smarter Pokédex.** Types, weaknesses/resistances with multipliers, base stats, height, weight and ability in the entry; type badges in the list.
- **Usable Battle Cube.** Use medicines, berries and PP items from the touchscreen in battle, and teach TMs/HMs through the game's native menus.
- **Real battery percent.** The dashboard header shows the same percentage as HOME, with a proportional bar and a charging bolt.
- **Stability.** Fixed the game-entry crash on patched-Rosalina consoles, several dynarec bugs, and saves, save states and config are now written atomically so a failed write can't corrupt your save. Save-state loading validates the file before applying it.

The reported input issue after waking the console from sleep remains open. [Changes since v0.2.1](https://github.com/Slickmaxim/unbound-dual/compare/v0.2.1...v0.3.0)

## Installation

You need a homebrew-enabled Nintendo 3DS and your own copy of a supported **Pokémon Unbound** ROM. See the list below for the exact builds.

1. Get `unbound-dual.cia` or `unbound-dual.3dsx` from [GitHub Releases](https://github.com/Slickmaxim/unbound-dual/releases/latest). Install `unbound-dual.cia` using FBI. For Homebrew Launcher, copy `unbound-dual.3dsx` to your SD card instead.
2. Open **Unbound Dual** and select your ROM on the first launch.
3. Let the initial data preparation finish. The first preparation takes longer; later starts can reuse cached data.
4. Continue your game using **Continue** in Unbound. Automatic ROM startup does not automatically restore a save state.

To choose a different ROM, open **MENU → System → Unbound ROM**. A missing or moved ROM opens the picker again.

<details>
<summary>ROM identity and application details</summary>

| Item | Value |
| --- | --- |
| Application Title ID | `000400000BAC8200` |
| Companion CIA version | `0.3.0` |
| Base emulator | gpSP 3D v0.1.7 |

| Supported ROM | SHA-1 |
| --- | --- |
| Unbound 2.1.1.1 English | `b4776b82a4c7915d0fadeaa27e013523f99dfd94` |
| Unbound Z-A Megas (English) | `5a4354488753896608125d4dbdaa33451b1fbeb7` |
| Unbound ES v1.08 | `d5b312465c0a95bcb6428bd61cc170994a2a65fc` |
| Unbound ES v1.08 sinza | `117449bd7822fad0db293a4f7e364787e4f8543a` |
| Unbound ES 2.1.1.1 | `1104054a3061b35b85b04757fbca5a3686cca60c` |
| Unbound DE 2.1.1.1 (Port 2.1.0) | `24cd4082d89760d02e3563c1c3bc9704b7a80dbf` |
| Unbound RU 2.1.1.1 (P.E.) | `87d1485eaa64e242d39874add766a34f46cd9b32` |

To prepare the Russian ROM, follow the [P.E. patch instructions](https://github.com/PEdeveloper/pokemon-unbound-ru).

To prepare the German ROM, follow the [German fan translation project](https://github.com/pokemon-unbound-de/pokemon-unbound-de) (patch only, no ROMs).

The Z-A Megas build is the exact SHA-1 above. Its species, item and map tables can be regenerated from your own ROM with `python3 gpsp3ds/companion/tools/gen_unbound_es.py path/to/rom.gba`; the generator refuses any other hash.

ROMs, Nintendo's BIOS and saves are not included. The open source BIOS replacement inherited from gpSP is supplied with its source under `bios/`.

</details>

## Saves and settings

**Your saves are managed by gpSP.** Open **MENU → System → Save file** to see the active location of your regular game save. Keep a backup before moving or renaming the ROM.

**Save states.** Open **MENU → Game**, choose a **State slot**, then use **Save state** to capture the current moment or **Load state** to return to it. Use Pokémon Unbound’s own Save menu for your regular game save.

**Fast forward.** The default button is **Y**. Open **MENU → Speed** to select a multiplier and choose whether to hold the button or tap it to toggle.

| Setting | Where to find it |
| --- | --- |
| Show emulation FPS | **MENU → Speed → Show FPS** |
| Interface language | **MENU → Display → Interface language** |
| Companion theme | **MENU → Display → Companion theme** |
| Bottom artwork filtering | **MENU → Display → Companion filtering** |
| Game scaling | **MENU → Display → Scaling** |
| Screen size | **MENU → Display → Screen size** |
| Selected ROM | **MENU → System → Unbound ROM** |

The companion configuration is stored at `sdmc:/3ds/gpsp3d/companion-gpsp3d.cfg`. Cached preparation data lives under `sdmc:/3ds/gpsp3d/companion-cache/`.

For more detail, see the [Ukrainian usage guide](README_COMPANION_UK.md).

## Building

Use Linux or WSL with **Docker**, **Git** and **Python 3**. The Docker daemon must be running and accessible to your user. The first build needs Internet access for the pinned toolchain image and CIA tools.

From the repository root:

```sh
make -C 3ds 3ds
python3 gpsp3ds/companion/test/verify_cia.py gpsp3ds/out
```

Outputs:

```text
gpsp3ds/out/
├── unbound-dual.cia
└── unbound-dual.3dsx
```

The build produces only the PokeDaisy companion. It uses a digest-pinned devkitARM Docker image (see `3ds/Makefile`), plus makerom **0.18.4** and bannertool **1.2.2**, downloaded and SHA-256-verified by `gpsp3ds/tools/companion-cia-tools.py`. Build commands are in [`gpsp3ds/build-companion.sh`](gpsp3ds/build-companion.sh).

The GitHub Actions workflow runs on all branches (build plus host tests) and on release tags. You can also run it manually. It packages the binaries with their licensing notices.

<details>
<summary>Host checks and source layout</summary>

The fixture checks require a separate [PokeDaisy checkout](https://github.com/lidor30/pokedaisy):

```sh
bash gpsp3ds/companion/test/run.sh /path/to/pokedaisy/app/src/test/resources/fixtures
```

These checks cover RAM readers, touch actions, allocation cleanup, caching and bottom scaling, plus hash-checked golden fixture screenshots. Optional real-ROM tests run when provided (`UNBOUND_ES_ROM`, `UNBOUND_RU_ROM`, `UNBOUND_DE_ROM`). They do not emulate 3DS hardware or measure in-game FPS.

| Path | Purpose |
| --- | --- |
| Repository root | gpSP core and rendering code |
| `gpsp3ds/source/` | Nintendo 3DS frontend and emulator menu |
| `gpsp3ds/companion/` | Companion adapter, cache and UI integration |
| `gpsp3ds/companion/vendor/` | Imported and adapted PokeDaisy components |

See [AGENTS.md](AGENTS.md) and [README_AI_UK.md](README_AI_UK.md) for development context.

</details>

## Credits and license

**Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy**

This community fork is maintained by **slickmaxim**. Thanks to **bheppe and the gpSP 3D contributors**, **Exophase and the gpSP contributors**, and **Lidor Itzhari** for the emulator and companion foundations. Thanks also to **NevioCore (u/Perfect-Ant5901)** and the German translation community for the German fan translation.

The combined application is distributed under **GNU GPL version 3**, with PokeDaisy's attribution requirement. Read [LICENSE](LICENSE), [NOTICE](NOTICE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Individual components retain their original licenses, including gpSP's GPL notices, mGBA GPU code under MPL-2.0 and Inter under OFL-1.1.

This is an unofficial fan project, unaffiliated with the original projects, Nintendo, Game Freak or The Pokémon Company. Pokémon names and artwork belong to their respective owners. No game ROMs, extracted game art, saves or crash dumps are included in this repository.
