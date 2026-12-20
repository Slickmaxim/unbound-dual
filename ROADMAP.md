# gpSP 3D roadmap

What's been reported, what's done, and what's next. Reports come from
[Issues](../../issues), the Reddit thread and Discord. Status as of v0.3.0 (updated Dec 20, 2026; the Local Unbound Dual work table below is current through v0.3.0, the older sections are the upstream gpSP 3D history).

**Status key:** ✅ done · 🧪 done, needs testing on real hardware · 🔧 next up · 📋 planned · 💤 later / big project

## Local Unbound Dual work

| Requested by | Change | Status |
|---|---|---|
| slickmaxim | Unbound 2.1.1.1 EN read-only PARTY / BAG / MAP; PokeDaisy and gpSP styles, native MENU and original settings; bounded 2 MiB allocations, segmented ROM reads, deferred redraw | ✅ cross-build and host fixtures; O3DS acceptance covered by the later console sessions below (EN title/party/battle, save/load) |

| slickmaxim | v2: ignore hidden snapshot counters for dirty redraw; Display Scaling: Nearest without the linear upscale pass | ✅ host regression; later console sessions report 0.0% skipped frames (see the companion-cost row below) |

| slickmaxim | UI audit preview: consistent message and update dialogs, wrapped localized text, ROM and settings touch bounds, first-frame bottom screen, Places list and Trainer Card navigation | ✅ Host fixtures and package verification; menus/dialogs exercised on console in later sessions (theme switching, update dialogs) |
| slickmaxim | English party types: the 24-type Unbound numbering (Fairy included, 1294-species table) replaces retail's 412-entry fallback | ✅ host test; console verified on Old 3DS (Gardevoir: Psychic / Fairy) |
| slickmaxim | ROM identity cache sampled only the header and the FF padding, which are identical in every Unbound build, so the English ROM was taken for the German one and showed German text. Sample the middle of the file too (stamp version 2) | ✅ host build; console verified on Old 3DS (English names restored) |
| slickmaxim | German Unbound 2.1.1.1 (Port 2.1.0): exact profile, German names, umlauts and ß glyphs, 24-type names ("Fee"), its own patched region-map table and German font CRCs | ✅ host test; console verified on Old 3DS (title, menu, party, KARTE, mapsecs) |
| slickmaxim | German interface language (`i18n/de.json`, Deutsch in Display → Interface language) with umlaut-safe menu and dialog rendering | ✅ host regression; console verified on Old 3DS |
| slickmaxim | Z-A Megas: dedicated profile validation covers its SHA-1, live table pointers, 1314 species, 767 items and the 24-type chart | ✅ host test; console verified on Old 3DS (Thundercap Mt. map label, party, Trainer Card, MENU; `rom-id.bin` keeps the Z-A SHA) |
| slickmaxim | The Z-A and ES name tables repeat "Fight" in type slot 18, which no species or move uses, so the summary listed a phantom `Fight 2x` weakness. Blank every type slot the data never references | ✅ host test; console verified on Old 3DS (Serperior shows only its five real weaknesses) |
| slickmaxim | Battle frame drops: skip the companion snapshot and redraw while a battle animation runs (`PD_BATTLE_BUSY` peek instead of a full snapshot), pack two pixels per iteration when converting the bottom screen to RGB555, and fill a rounded rect's middle band in one rectangle instead of per-row fills with per-row square roots | ✅ host fixtures (busy-skip covered in `companion-fixture-test`; PPM output unchanged); console profile re-measured (see the companion-cost row below: 0.0% skipped) |
| slickmaxim | Game-entry freeze/crash (first GPU frames, dynarec SMC flush): detect Rosalina by probing `svcCustomBackdoor` once when the Luma version query answers (the patched remote Rosalina reports version 0, so detection always fell back to the interrupt-unsafe libctru `svcBackdoor` whose stack a mid-call interrupt corrupts into a `pc=0` return), serialize every direct kernel cache flush through one lock (`flush_cache_locked` in `3ds/3ds_utils.c`, including the dynarec path), submit command-list splits with `GX_CMDLIST_FLUSH`, bound `present_idle` waits, and stop faking GX queue interrupts at startup/relink | ✅ console verified on Old 3DS (multiple launches reach the game; profile log shows `Rosalina backdoor custom`, no new dumps) |
| slickmaxim | Save/state/config writes truncate the live file in place and mark it clean even when the write fails: write to a `<path>.tmp` sibling, verify the write, then rename over the target (`write_file_atomic`/`atomic_tmp_open`/`atomic_commit` in `gpsp3ds/source/write_atomic.c`), and only advance the SRAM hash after a verified write (periodic flush retries after a failure; one profile-log line per failure episode). The emulated cartridge SRAM still changes instantly at the in-game save — only the SD file sync becomes crash-safe | ✅ host test (`atomic-write-test`: size-limit failure keeps the old file, no `.tmp` left); emulator test (scripted in-game save on the gpSP core: SRAM hash flips during `SAVING...`, SD file untouched until the atomic flush, forced flush failure keeps the previous save); console verified on Old 3DS (normal save persists across relaunch; forced flush failure into a nonexistent save dir leaves the previous `.srm` byte-identical) |
| slickmaxim | GPU staging buffer race: the core-2 renderer overwrote `gpu_stage[e]` for the next frame while the previous frame's asynchronous display transfer could still be reading it (present-busy clears at submit, not at GPU completion). Triple-buffer the staging area and publish the ready slot + eye count in one atomic word (`gpu_stage_pub`) after the copies and flushes, so the present thread never reads a half-staged frame and the GPU never reads a buffer being rewritten within its queue-idle lag window | ✅ console verified on Old 3DS (title → field → trainer battle turns and switch screen with no tearing or new dumps; profile shows 0.0% skipped frames) |
| slickmaxim | Dynarec stale cross-cache links and discarded DMA SMC alerts: ROM/BIOS→RAM and RAM→ROM exits were direct branches into the other cache's translations, which a one-sided flush (RAM page drop or ROM flush) leaves pointing at reused offsets executing wrong code — route all cross-region exits through lookup stubs (`generate_ram_exit_stub`) in the source block's cache; HBlank/VBlank `dma_transfer` results were ignored in `update_gba`, so DMA-loaded RAM overlays kept executing pre-DMA translations — flush the noted RAM pages on `CPU_ALERT_SMC` before resuming (dynarec builds only; the interpreter needs no flush) | 🧪 compiles for ARM dynarec + host interpreter regression (scripted in-game save flow unchanged); Azahar cannot validate it (its HLE kernel lacks the Luma svchax cache mapping — guest crashes in the translation cache); ✅ console verified on Old 3DS (116 s session incl. gameplay, 0.0% skipped, no new dumps) |
| slickmaxim | Savestate loading trusted file-claimed lengths: the BSON walker followed unchecked doc/element lengths past the 416 KiB buffer, `bson_read_int32` ignored element types, subsystem validators clobbered their loop index (only DMA/sound channel 0 ever checked) and never verified BIN sizes; loaded index/shift fields (flash bank, EEPROM mode/address/counter, DMA directions, sound sample table/sweep/FIFO indices, timer prescale) were used unchecked. Bound every walk to the state buffer (full structural validation first), type-check reads, fix the loop clobbers, verify BIN sizes and field ranges in the checkers, and guard the writer padding against underflow | ✅ host test (`tests/gba-roms/savestate_test.c`: roundtrip frame-identical; zeroed/huge-length/out-of-range/unknown-type states rejected without crashing); wired into `tests/gba-roms/run.sh` for ARM/qemu; ✅ console verified on Old 3DS (state save/load by the owner, sessions clean, no new dumps) |
| slickmaxim | Dynarec tails: STM with the base register in the list stored its original value instead of the written-back one (except as first register); Thumb PUSH stored LR through the unchecked safe path one word past the SMC-noted final store, and safe-path IO/EXT stores discarded `write_memory32` SMC alerts; LDM^ in the interpreter never restored CPSR from SPSR (and keyed the user-bank switch off the base register instead of PC-in-list); the dynarec ignored the S bit entirely; and a guest jump to an untranslatable PC branched through a NULL/~0 lookup result. Apply STM writeback before the loop when Rn is in the list (not first), store PUSH LR through the checked path, propagate SMC alerts in safe IO/EXT stores, implement the interpreter CPSR restore, decline dynarec translation of S-bit block transfers (scan marks them; interpreter runs them), and guard every `bx r0` after a lookup (indirect stubs, update_gba exits, lookup_pc) with a bad-PC exit to the caller, which runs the frame on the interpreter | ✅ ARM/qemu suite green (`smc.gba` dynarec == interpreter, savestate suite on dynarec); Unbound dynarec save scenario under qemu (hash flips at `SAVING...`, atomic flush matches RAM, no bad-jump exits); DE/RU/Z-A dynarec save scenarios under qemu likewise clean (ES ROM not available locally — the ES/Z-A profile path is covered by the host spanish test on the Z-A build); console sessions since then clean with no new dumps (see the dynarec cross-cache row above) |
| slickmaxim | Companion redraw/snapshot cost: enable the party-screen pixel cache in `draw_cards` (key now also covers the cards flag and dark mode; identical pixels, verified by the golden screenshot hashes), read only the snapshot sections the current tab displays (`pd_snapshot_read_masked` + per-tab masks in `companion_update`, skipped sections restored from the previous snapshot, forced full read on tab switch and first load; the map-layout ROM reads now happen only on the MAP tab), and let `companion_feedback` recover the poll interval toward 200 ms after sustained fast updates instead of rising once per session | 🧪 host suite green incl. golden shots and ES(Z-A)/RU/DE ROM tests; console battle re-measure (36 s session, 0.0% skipped, no dumps): work settled ~16.2 ms with no 47 ms spikes seen in the earlier baseline session, but the interval stayed 1000 ms. Split timing then showed snapshot ~0.03–1.0 ms, draw ~11.4 ms, present ~5.5–9.7 ms, and the bottom present now defers one round when GSP is still presenting the previous frame (`gspIsPresentPending` gate in `ui_present`/`ui_present_region`, completed on the next present): console re-run in the same battle gave snap ~0.03–0.7 ms, draw ~11.3–12.5 ms (dominant), present ~2.6–2.9 ms typical (one ~19 ms completing present), 0.0% skipped, no new dumps; the interval still stays 1000 ms because snap+draw alone exceeds the 3 ms recovery threshold. Dashboard and map draws are now cached like the party screen (`cp_dashboard_draw` keeps the last frame keyed by party/map-tile/game/language and repaints only the battery mark, clock tile, slot HP bars and pressed buttons over the copy, restoring the registered hits; `draw_page` keeps the scaled map page keyed by art/crop/view plus the ROM load id): host suite green incl. golden shots and ES(Z-A)/RU/DE ROM tests, ASan clean (it caught the first cut caching into a tracked malloc the companion frees on close — static buffer + load id in the key now), Azahar boots to the known dynarec-HLE translation-cache crash (unchanged), console verified visually — map taps redraw over the cached page, the dashboard HP bar shrinks after an enemy hit, the clock advances — with draw ~11.4 → ~9.3 ms typical for an HP-change redraw and the interval still 1000 ms (the frame copy + RGB565 pack remain above the 3 ms threshold) |
| slickmaxim | Companion theme switch and battery indicator: the menu's Companion theme toggle was wired end to end (`companion_options` → `pd_look_apply`, applied at load from `cp_dark_mode`), but the dashboard, Pokédex and Cube header are painted from hardcoded dark-navy literals in `dashboard.c`, so the default screen never changed; and the battery bar read ptm:u's 0–5 level (which sits at 5 on this console while HOME shows ~65%), scaled `level*3` of 18 px so it could never look full, with no charge state. Give `dashboard.c` a real dark/light palette (`cp_dashboard_palette`, applied in `cp_ui_draw`; dark values unchanged, light mirrors the Bag's light palette, and the nav strip follows it on every tab), show the charge percent in the header from `MCUHWC_GetBatteryLevel` (the same 0–100 number HOME displays, measured 64 vs HOME 64% while ptm:u claimed 5; ptm:u fifths remain the fallback), draw the bar to the true fraction, and add a bolt while `PTMU_GetBatteryChargeState` reports charging | ✅ host suite green incl. golden shots (dashboard/bag/map/party-light/summary regenerated for the themed nav strip, header percent and cube header; dark dashboard/dex goldens preserved) and ES(Z-A)/RU/DE ROM tests, ASan clean; ✅ console verified on Old 3DS in both themes (light dashboard/party summary/Pokédex screenshots; battery reads 62% against HOME 63% the minute before, no bolt while discharging, no new dumps); console config restored byte-identical. Two more dark themes added at the owner's request as cycle steps 2–3 (`companion_dark` 0–3: Light/Dark/Hyperspace/Shadow; Hyperspace is Hoopa violet, Shadow is plum; both use the dark vendor looks, only the dashboard palette differs, and the dashboard cache key now carries the theme): host suite green incl. ES(Z-A)/RU/DE ROM tests with the Light/Dark goldens unchanged; console verified visually in both new themes (no stale frame between them), config restored byte-identical again |
| slickmaxim | Pokédex detail screen: an opened entry showed only icon, category and (caught-only) flavour text. Add the species' type badges, a height · weight · ability line (`pd_dex_measures` + `ability1`), two matchup columns (WEAK TO / RESISTS incl. ×0 immunities, most severe first) computed with `pd_type_multiplier_pct` from the same chart the battle hints use, and a compact base-stats line when it fits; BACK moves to the panel's top-right and the panel grows to y36–206. Caught entries keep 2 description lines above the matchups (flavour beyond that is truncated). The list view also gains right-aligned type badges for seen species (`pd_species_type_pair`) | ✅ host suite green incl. golden shots (fixture dex has no seen rows, so the list golden is unchanged) and ES(Z-A)/RU/DE ROM tests; ✅ console verified on Old 3DS: Alakazam (Psychic; Bug/Ghost/Dark ×2, Fighting/Psychic/Steel ×0.5; full stat line) and caught Pupitar (Rock/Ground; all six ×2/×4 weaknesses and all six resistances visible, ability and measures line correct), no new dumps, console config identical to the original. A per-ROM render probe (Gengar detail on EN(Z-A)/ES/DE/RU, Gardevoir on EN) then found two chart/badge edge cases, fixed and re-verified: the ES chart names two indices «Lucha» (matchup collection dedups by type name), and expansion-type badges (Fairy) could match an empty cell of the Gen-3 tag sheet on EN/ES engine ROMs and draw nothing (`ui_type_badge` now falls back to the drawn badge when the matched cell is blank); full host suite green again |
| slickmaxim (Reddit request) | French Unbound support: requested in a comment on the v0.3.0 r/3dshomebrew post. Several French builds exist (the complete v2.1.1.1 translation posted on r/PokemonUnbound, and gba_translator builds), and support is per exact ROM hash/profile like DE — asked the commenter for the project link + SHA-1 of their patched ROM (hash only, no ROM file) to identify the build | 📋 blocked on build identification (project link + SHA-1 requested 2026-12-20); then a French profile (tables/fonts/dex/measures) + French interface language if glyphs allow |
| slickmaxim | Sleep/wake input: after waking from sleep the game screen and sound work but almost all input stops responding (owner observation, also noted as a known issue in the v0.3.0 release notes); cause not yet reproduced | 📋 known issue, investigating |
| slickmaxim | Cheat engine hardening (deferred by owner decision, 2026-12-16): the gpSP core cheat parser reads past the code array for super codes (`cheats.c` case 5), a failed parse leaves the previous cheat active with half-overwritten codes, a single global `cheat_master_hook` is overwritten by the next cheat (and vblank processing only runs when the hook is `~0`), and cheat writes to code pages only note SMC without flushing dynarec translations. Unreachable today — the 3DS frontend exposes no cheat loading — so fix only together with wiring cheat loading up: bounds-check every access, clear `cheat_active` on parse failure, run `process_cheats` whenever any cheat is active, flush RAM cache after code-patching cheats | 📋 planned, dormant: no cheat UI in this build |

## Released

| Version | Change | Status |
|---|---|---|
| v0.1.0 | First release: per-layer 3D, Smart layers, presets, per-game profiles, GPU display, touch menu | ✅ |
| v0.1.1 | **Crash at launch on New 3DS** fixed (heap too big for the New 3DS memory layout) | ✅ confirmed by New 3DS users (#2, #3, closed) |
| v0.1.1 | **Menu reacts instantly**: the game preview redraws after you stop pressing | ✅ |
| v0.1.1 | **3D → Floor tilt**: bottom of the screen nearer, top further, for single-layer roads | ✅ |
| v0.1.1 | **Gyro sensor** for WarioWare: Twisted, from the 3DS gyroscope | 🧪 needs the game |
| v0.1.1 | **Forwarder support**: a ROM path as the launch argument plays that game directly | ✅ (with Icon Maker) |
| v0.1.1 | Ko-fi / GitHub Sponsors button, README Support section | ✅ |
| v0.1.1 | **Display → Screen effect**: Scanlines, LCD grid | 🧪 |
| v0.1.1 | **HOME Menu icons per game**: `make-forwarders.sh` builds one forwarder CIA per game | 🧪 |
| v0.1.1 | **Auto frame skip** goes down to 1 of 6 frames on very heavy 3D screens (Mario Kart menus), so the game and sound never slow down | ✅ |
| v0.1.2 | **Closing the lid no longer freezes the game** (it waited forever for sound the system had stopped for sleep) | ✅ |
| v0.1.2 | **Faster menus**: the in-game menu looked for state files on the SD card every frame; the game list scrolls faster when held | ✅ |
| v0.1.2 | **Sharp scaling at Fit/Stretch** keeps every pixel the same size | ✅ |
| v0.1.2 | **800px wide mode in 2D** (3D slider down) at Fit / Stretch; not on Old 2DS | 🧪 (#4, closed) |
| v0.1.2 | **OpenLara black screen** fixed: an interrupt during FIQ mode corrupted r8-r12 | 🧪 (#5, closed; reopen if OpenLara still shows a black screen) |
| v0.1.2 | Dynarec: writes over RAM code drop only the pages written to (Mario Golf) | ✅ |
| v0.1.3 | **Icon Maker**: HOME Menu icons for GBA games made on the 3DS, no PC; own or generated icon and banner, a whole folder at once, delete from the app | ✅ |
| v0.1.3 | **Icon Maker: SNES games too**, opened in Snes9x 3D (v1.61-layers6+); SNES cartridge icon, GBA/SNES tags in My icons; GBA + SNES app icon and banner | ✅ |
| v0.1.3 | `make-forwarders.sh`: custom banner per game (`<game>.banner.png`, optional `.banner.wav`) | 🧪 |
| v0.1.3 | Dynarec: old RAM translations reused when the same code comes back, writes drop only the blocks they cover, cheaper patched-routine handling (Mario Golf, Pokémon GS Chronicles) | 🧪 |
| v0.1.3 | Dynarec: code run from VRAM translated instead of interpreted, and it no longer flushes all RAM code (Super Mario Galaxy GBA port) | 🧪 |
| v0.1.3 | Dynarec (ARM): RAM/ROM loads done inline when the flags aren't needed; memory handlers return in a way the CPU can predict | 🧪 |
| v0.1.3 | Render thread: bitmap modes 3-5 copy each row with its line instead of VRAM blocks | 🧪 |
| v0.1.4 | **Fast forward** on Y (hold or toggle), Max / 2x / 3x / 4x | 🧪 |
| v0.1.4 | **Zipped games work** (#6: a .zip was loaded as if it were the ROM, which hung, then crashed): unzipped once to a cache on the SD card | 🧪 (#6, closed) |
| v0.1.4 | **System -> Save file** shows where the current game's save is | 🧪 |
| v0.1.4 | **Guide viewer**: a game's `.txt` guide on the bottom screen while playing (Game -> Show guide); drag or page to scroll, place remembered per game | 🧪 (cabjoy) |
| v0.1.4 | **Own save / state folder and `.sav` saves** (`save_dir`, `state_dir`, `save_ext` in `gpsp3d.cfg`) to share saves with mGBA and open_agb_firm; `.sav` files have the real save size, old saves are still found | 🧪 (michvllni, #7 / #8) |
| v0.1.4 | **Universal-Updater store** with gpSP 3D, Icon Maker and Snes9x 3D ([bheppe.github.io/gpsp-3d](https://bheppe.github.io/gpsp-3d/)); devcontainer, CI builds for every PR, Nightly pre-release from `main`, release workflow | ✅ (michvllni, #9-#12) |

## Next up

**gpSP 3D v0.1.5: fixes and quick wins** (first release through the CI pipeline: test the Nightly, then publish)

| Change | Asked by | Status |
|---|---|---|
| **Freezes on Old 3DS**: the log was written to the SD card while playing; now it's kept in memory and written only when the menu opens or the game closes | miguelcepoi (Discord) | 🧪 waiting on his test |
| **No SD card writes while playing** at all (log, as above; saves were already written only at the menu, sleep and exit) | bheppe | 🧪 |
| **System → Real-time clock**: Auto / On / Off, for Pokémon games whose clock the auto check misses | Individual_Emu673 (Reddit) | 🧪 |
| **System → Startup**: the GBA BIOS intro, when `gba_bios.bin` is in `sdmc:/3ds/gpsp3d/` | Individual_Emu673 (Reddit) | 🧪 |
| **Tilt sensor** for Yoshi Topsy-Turvy and Koro Koro Puzzle Happy Panechu, from the 3DS accelerometer | After-Pop-2000 (Reddit) | 🧪 needs the games |
| **System → Bottom screen**: Simple (a steady screen: the game's name, "Tap the screen for the menu"; the default) / Performance (the stats) / Off after 10 s (backlight off, a tap wakes it) | PJ_MJ (Discord) | 🧪 |
| **Smoother guide scrolling** with flick (from Snes9x 3D) | cabjoy (Discord) | 🧪 |
| **System → Credits**: gpSP's authors and contributors | bheppe | 🧪 |
| **Icon Maker 0.1.4: accented letters** (Pokémon no longer shows "Pok??mon") | PJ_MJ (Discord) | 🧪 |
| **Icon Maker 0.1.4: banner style** (SELECT): 3D (the default), blue background, or no background | PJ_MJ (Discord), bheppe | ✅ |
| **New app icons** ("gp" and "s9x" monograms) so gpSP 3D and Snes9x 3D are easy to tell apart | TheBigMacWhopperGuy (Reddit) | ✅ |
| **3D HOME Menu banners** for gpSP 3D, Icon Maker, Snes9x 3D and every game icon: the icon on a turning, bobbing tile, the name under it, a soft chime | bheppe | ✅ tested on Old 3DS |
| **HOME button froze the 3DS** in v0.1.5 test builds (the bottom backlight kept a system service open) | bheppe | ✅ fixed before release |
| **Profiler no longer writes to the SD card while playing** (it wrote every 5 s with Show stats on) | bheppe | 🧪 |
| `OPT=-O3` test build of the app code (the core is already -O3) | Gaming4LifeDE (Discord) | ✅ measured on Mario Kart: no difference, stays -O2 |

**gpSP 3D v0.1.6: menu fixes, clock adjust, screen effects, overlays, update check, button mapping**

| Change | Asked by | Status |
|---|---|---|
| **Menu touch scrolling** no longer changes the setting the drag starts on: taps act when the finger lifts (sliders still follow the finger) | Gaming4LifeDE (Discord) | ✅ |
| **Speed → Show stats removed**: it only worked with the Performance bottom screen; **System → Bottom screen → Performance** now always shows everything | Gaming4LifeDE (Discord) | ✅ |
| **2DS / New 2DS XL**: the 3D tab is greyed out ("no 3D screen") | Gaming4LifeDE (Discord) | 🧪 needs a 2DS to confirm |
| **Skipped frames** on the Performance screen; the log (`gpsp3d.log`) notes the console, 3D on/off and skipped frames, for compatibility reports | Gaming4LifeDE (Discord) | ✅ |
| **System → Clock adjust**: days and hours added to the 3DS clock for the game's real-time clock, for a console whose clock is wrong | Surge And Finn (Discord) | ✅ |
| **Game report form** on GitHub Issues (asks for console, 3D on/off, skipped frames) | Gaming4LifeDE (Discord) | ✅ |
| **Icon Maker 0.1.5: JPEG pictures, any size, pad or crop** (X on the Games tab) (#17, #18) | michvllni (GitHub) | ✅ |
| **Update check**: at startup (with Wi-Fi) asks GitHub for the latest release and says so at the bottom of the game list and in System -> Version; System -> Check for updates turns it off | DukeOfJelly (Discord) | ✅ |
| **More screen effects**: Light scanlines, Light grid (GBA SP), Dot matrix | King_Hikikomori (Reddit) | ✅ |
| **Overlays**: your own 400x240 PNG over the game (`overlay.png`, or `overlays/<game>.png` per game) | King_Hikikomori (Reddit) | ✅ |
| **Button mapping** (Keys tab): each 3DS button -> any GBA button, Turbo A/B, fast forward or nothing; all games or per game | Strange_Wall_4062, Ferhath2015 (Reddit) | ✅ |

**Snes9x 3D v1.61-layers8: controls** ([snes9x_3ds](https://github.com/bheppe/snes9x_3ds))

| Change | Asked by | Status |
|---|---|---|
| **Hotkey combos** | cabjoy (Discord) | ✅ |
| **True 1:1 integer scale** (No Stretch 1:1) | Finn (Discord) | ✅ |
| **Two depth profiles per game**, switched with a hotkey (e.g. overworld vs battle in EarthBound) | Finn (Discord) | ✅ |
| **Guide viewer** on the bottom screen, like gpSP 3D's | cabjoy (Discord) | ✅ |
| **Mario is Missing!** in the Recommended list | SWChris (Discord) | ✅ |
| **New app icon, 3D banner and a soft chime** (replaces the startup sound) | bheppe | ✅ |
| Donkey Kong Country 2: thin white outline behind characters against the sky | margret (Discord) | 📋 needs investigating |
| Tiny Toon Adventures: Buster Busts Loose in the Recommended list (as Auto) | SWChris (Discord) | 📋 needs its CRC32 |

**v0.1.6, updated Nov 1: Icon Maker 0.1.7 fixes** (gpSP 3D unchanged)

| Change | Asked by | Status |
|---|---|---|
| **Icon Maker 0.1.7: faster previews, covers of any size** (#19, #20) | michvllni (GitHub) | ✅ |
| **Custom banners back**: a game's own `.banner` picture always wins, also with 3D chosen | Surge And Finn (Discord) | ✅ |
| **Chime on flat banners** too (they were silent) | Surge And Finn (Discord) | ✅ |
| **Remaking an icon with the other banner type** failed (C8E083FC): the old icon is now replaced | Surge And Finn (Discord) | ✅ |
| Custom banner sounds (`Game.banner.wav`) in Icon Maker | Surge And Finn (Discord) | 📋 next |

**gpSP 3D v0.1.8: performance**

| Plan | Status |
|---|---|
| **New 3DS: drawing on its own CPU core** instead of sharing core 2 with the system | 📋 |
| **Dynarec register allocation**: Mario Golf, the Super Mario Galaxy port, Golden Sun and WarioWare: Twisted on Old 3DS (#8, #10) | 📋 |

**Icon Maker v0.2: box art** (released with gpSP 3D v0.1.7)

| Plan | Status |
|---|---|
| **Icon Maker: box art download** (L on the Games tab; L on a folder: every game without a picture) from libretro-thumbnails (no account), found in libretro's No-Intro list by file name or CRC32 (a zip's from the zip), other regions tried when its own has none | ✅ Gaming4LifeDE, Surge, Finn (Discord) |
| Ready-to-show copies of the thumbnails (saved at 128 px on the shorter side), so making a whole folder stays fast | 🧪 |
| **Box art folder**: `boxart_dir=` in `iconmaker.cfg` (next to the game by default) | ✅ michvllni (GitHub) |
| **Your own box art libraries** (ROM hacks, translations): `boxart_source=` lines in `iconmaker.cfg`, laid out like libretro-thumbnails with a `list.txt` of CRC32s; tried before libretro | ✅ michvllni (GitHub) |
| Community art repo for original icons and banners (no copies of official box art) | 📋 |

**Later**

| Plan | Status |
|---|---|
| Tilt the layers with the 3DS (parallax from the gyroscope) | 💤 |
| Snes9x 3D: separate depths for high- and low-priority tiles of a layer (Earthworm Jim 2's flipped BG3) | 💤 SWChris (Discord) |
| DS game forwarders in Icon Maker (nds-bootstrap) | 💤 |
| Game library with RomM sync | 💤 Gaming4LifeDE |
| **Genesis 3D** | 💤 next big project |
| Screenshots and 3D GIFs in the READMEs | 📋 |
| Submit to Universal-DB (the main Universal-Updater store) | 📋 later |

## Open

| # | Problem or request | Reported by | Status |
|---|---|---|---|
| 6 | **New 3DS: use the extra CPU cores** for drawing instead of sharing core 2 with the system | — | 📋 v0.1.8 |
| 7 | Need for Speed Underground: ~4 fps on the title screen, then freezes | myownfriend (#2) | 🔧 needs the game to reproduce |
| 8 | Stutter in Mario Golf: Advance Tour, Super Mario Galaxy (GBA port), NFS Underground; WarioWare: Twisted a little choppy on Old 3DS (smooth on New 3DS) | Discord, After-Pop-2000 (Reddit) | 🔧 Mario Golf: much better in v0.1.3 (RAM code rewrites cost about half), still slows down on the course view and the swing on Old 3DS. Galaxy port: 55% -> about 76% speed on Old 3DS; the rest needs a bigger dynarec change (register allocation), on hold. Pokémon GS Chronicles: fine |
| 9 | Classic NES Series: Castlevania doesn't boot | Male_Inkling | 📋 |
| 10 | Golden Sun: big frame drops that then settle (Old 3DS) | ClockIllustrious2077 | 📋 also Camelot: may have the same cause as Mario Golf (#8), try v0.1.3 |
| 11 | Doom II: 11 fps, no depth (one bitmap layer) | Male_Inkling | 📋 depth: try Floor tilt |
| 12 | Faster 3D drawing on Old 3DS (3D pictures refresh ~15-30/s) | bheppe | 📋 |
| 13 | RetroAchievements | MysticFlipFlop (#1, open) | 📋 casual mode first; hardcore needs 6 months of releases |
| 14 | Link cable / wireless adapter multiplayer, e.g. **Pokémon trading with RetroArch's gpSP** on a PC, phone or another 3DS | Han_Solo6712, Shot_Jicama4942 (Reddit), Discord | 📋 after Genesis 3D. The gpSP core already emulates the wireless adapter and link cable (packets over RetroArch netplay); gpSP 3D needs RetroArch's netplay protocol (packet mode) and a host/join menu |
| 15 | In-app About screen crediting gpSP's authors | bheppe | 🧪 System → Credits in v0.1.5 |
| 16 | Per-layer 3D for other emulators (PS1 / PCSX) | _SleepyLark_, LargoLaGrande1, goldaxis | 💤 |
| 17 | Smashing Drive: 60-70% speed on Old 3DS (software 3D) | Advil Lavs (Discord) | 🔧 needs a profile log from a race |
| 18 | Random freezes on Old 3DS after a while | miguelcepoi (Discord) | 🧪 likely the SD log writes, fixed in v0.1.5 |

Tip while waiting for fixes: if the stats panel says **Core 2: off (drawing on main core)**, turn on
**System → Draw on core 2**; drawing on the main core costs a lot of speed.

## Works well (community reports, Old 3DS)

Sonic Advance 1 and 2, Ace Combat Advance, Asterix, Downhill Jam, Pokémon Emerald
(and the ARC hack), Mario Kart Super Circuit, Sword of Mana.

### Local companion build preference

- ✅ slickmaxim requested no further native companion builds. Build and package scripts now include PokeDaisy and the upstream baseline only; historical native files are kept.

### Unbound Dual v3 (slickmaxim)

| Change | Status |
|---|---|
| ROM-keyed versioned art/map cache, corruption fallback, atomic write and preparation stages | 🧪 Host round-trip/error tests; O3DS cold/warm timing pending |
| Light/Dark and independent bottom Nearest/Smooth settings; nearest by default | 🧪 Host theme/scaler tests; console review pending |
| Read-only PokeDaisy trainer card, five-tab footer, bounded lazy workspace | 🧪 host fixtures and CIA metadata verified; Old 3DS visual/save acceptance pending |
| Separate Companion CIA + Pokémon Unbound shortcut, configurable ROM path and one-time settings import | 🧪 Cross-build and CIA metadata/hash checks; install/HOME testing pending |

### Unbound Dual v4 (slickmaxim)

- 🧪 One CIA named Pokémon Unbound, automatic configured-ROM startup without a separate forwarder. Same title ID as the v3 application, CIA micro version 4. Missing ROM opens the picker; START cancels and exits. ROM selection remains available in System/config. Build/package only the single CIA; keep v3 historical artifacts. Console installation/autostart test pending.

- ✅ slickmaxim: clean publication source snapshot, PokeDaisy GPLv3 credit/NOTICE and source-only Git repository.

- ✅ slickmaxim: publication README with original SVG banner, install/save/settings guide and preserved PokeDaisy attribution.

- ✅ slickmaxim: add supplied top/bottom screen captures from 2026-11-16 to the publication README, converted losslessly from BMP to PNG.

- ✅ slickmaxim: embed supplied screen captures in the SVG banner; retain GitHub Actions build logs on failures. Root cause of reported CI failure awaits the failed run log.

- 🧪 slickmaxim: fix Actions missing stb_image header after Icon Maker removal; preserve header and license in gpsp3ds/third_party; trust the mounted checkout inside the build container.

- 🧪 slickmaxim: rename companion to Unbound Dual in docs, banners, HOME Menu metadata, artifact names and releases; CIA 0.0.5 retains Title ID and existing save/config paths.

- 🧪 slickmaxim: exact-hash ES v1.08 support with relocated tables/Z-A forms/stones; independent English/Español interface catalogue, accented fonts, Spanish ROM font validation and optional real-ROM integration check. Hardware Spanish-save validation pending.

- 🧪 Spanish follow-up: exact-hash profiles for v1.08 sinza and ES 2.1.1.1, separate original-size tables/natures and font CRCs. Real-ROM host checks cover all three ES builds with English overworld/battle RAM fixtures and per-ROM warm caches. User confirmed v1.08 and language switching on console; new variants still require hardware/save checks. CIA test version 0.0.7.

- Fixed Spanish party artwork fallback: recover exact-ROM translated small font/status sheets, validate required slot/backdrop resources when reading existing caches, and automatically rebuild incomplete caches. Real-ROM regression checks require the native party renderer and cover valid-but-incomplete cache repair. CIA test version 0.0.8.
- Party art lifecycle: reset owning slot/backdrop/type-sheet pointers before the allocation pool is freed, avoiding stale image frees on ROM reopen; integration checks redraw party/map after cache repair and warm reopen.

- Fast forward: removed Max, default/migrate to 2x while preserving stored 2x/3x/4x values; retained Hold/Toggle. Added an allocation-free per-frame top-right speed badge for CPU/GPU, 400/800px and stereo output, independent of bottom-screen mode and filters. GPU rectangle clipping now follows the current viewport so the 800px badge is not culled. Host checks cover compatibility, cycling and rotated framebuffer badge bounds/removal. CIA test version 0.0.9; console validation pending.

- Fixed-rate Bag presentation (CIA 0.0.11): reverted ce6daba's adaptive scrolling and inventory-row cache, restoring those paths to 135cc49. While Bag is open, force draw/present on a 33333 us timer regardless of input, dirty state, spare time or drawing cost. Other tabs keep original scheduling. No catch-up bursts after stalls; profile actual delivered Bag FPS and mean work cost. Fixed cadence host tests pass; actual console throughput and game-speed impact await validation.

- Bag scroll updates (CIA 0.0.12). Keep the 30 Hz scroll target and redraw only the list and scrollbar for drag frames. Retain the sorted rows and static artwork between full draws, and update the affected rectangle in the bottom framebuffer once both buffers contain the current page. Stationary Bag uses the existing RAM polling and redraws on visible changes. Actual game and scroll performance await console validation.


- Check Unbound Dual stable releases at startup using its own GitHub repository and project version. Show the release in settings, with installation through GitHub Releases. CIA test build 0.0.13.

- Install updates from System. GitHub HTTPS certificate verification is required. The 3DSX installer validates the executable header and keeps a .bak file. The CIA installer validates the installed title ID and requires a higher package version before streaming to Application Manager. Release assets use the names unbound-dual.cia and unbound-dual.3dsx. Console validation requires a newer stable GitHub release.

- Offer Update or Later before the first ROM loads (CIA 0.0.15). The startup check can be skipped with B or a tap. A skipped or failed update allows play to continue, and System retains the installation action.

- Bag item use starts with the ROM preflight in `gpsp3ds/companion/tools/audit_unbound_items.py`. Six native item-use checks match all four supported ROMs. ES 2.1.1.1 has a shorter set of records with the expected medicine callback, and ES v1.08 has a relocated active item table. Gate requests by the live item record and ROM profile. TM01 has no field-use callback in these ROMs, so teaching needs its own native menu path. Next, add a frame-boundary gpSP call path with a bounded return and test it on disposable saves before connecting the existing item picker.

- Bag item preview (CIA 0.1.0). Potion, Oran Berry and Ether passed on captured RAM with each supported ROM. The 3DS companion queues one action and gpSP runs it at a hardware wait in the field. Failed or read-only calls roll back work RAM. TM01's FireRed menu entry passes the CRC checks but reaches a null item-effect pointer during the Unbound test, so the TM button is withheld pending a verified CFRU menu path. Console input, JIT resume and save/reload still need hardware validation.

- TM/HM preview (CIA 0.1.1, test 12). Validate the native party-menu routines and the item's TM pocket. Call the game's party menu initializer directly, since the generic wrapper treats the TM as a medicine record. Start and commit the menu transition together. The game controls teaching and returns to the field. Host tests cover TM01 opening without spending the item and restoring the original callback on rollback. Teaching and field return still need hardware testing.

- Bag request timing (test 13). Execute the one-shot request during the verified Unbound VBlank SWI wait before the next IRQ. The main frame boundary only arms the request and handles timeout. Keep field, item and target checks at the execution point.

- GPU Display is enabled for new configurations and applied once when an older configuration is imported (test 14). Later menu choices and the fallback after a GPU freeze are saved normally.

- GPU startup recovery (test 15). Respect the stored GPU setting and use CPU display when L is held at startup. Fresh configurations default to GPU On, and the existing freeze guard still applies.

- Prepare the Fast forward badge textures in tiled memory on the CPU during startup. GPU Display renders the game and badge normally, with no blocking texture transfer for the badge. Check startup with GPU On on Old 3DS.

- Added an exact profile for the P.E. Russian 2.1.1.1 ROM (test 16). Read Russian names and descriptions from the ROM, keep native Party frames and fonts, and use Cyrillic labels on the Trainer Card. Host checks use the real RU ROM and baseline Unbound RAM fixtures. Console validation is pending.

- Added Русский to Display → Interface language (test 17). The setting persists as `interface_language=ru`. Menus and companion tabs ship with Cyrillic glyphs for every supported ROM language.

- v0.2.1 includes the Test 17 changes. The app reports v0.2.1 and the CIA uses package version 0.1.7, so Test 17 can detect and install the public release. Hardware update installation remains to be tested.

- The inventory tab uses CUBE, CUBO or КУБ according to the ROM. Speed → Show FPS adds an optional top-left emulation FPS overlay, including fast-forward frames, and saves the setting. The FPS counter has CPU and GPU rendering paths. Hardware measurements are pending.

- Added the exact English Unbound Z-A ROM profile with the expanded species, move and item data. The Z-A preview raises the CIA title version to 0.1.8 for in-place installation with the Hoopa icon and retains the existing Title ID.


## Battle Cube preview

- **Cube → Use** opens Unbound’s native battle inventory and selects supported items through normal GBA inputs. The game checks whether each item is allowed, prompts for a target and handles item consumption.
- The shortcut is available from the battle command menu on verified ROM builds. A physical game input, the emulator menu or suspension cancels pending navigation.

## Dashboard redesign

- Added a dark-blue touch dashboard from the shared design with a live Borrius map, party sprites and HP, battery indicator, and shortcuts to the Pokédex, Cube, map, settings and trainer card.
- The Pokédex uses ROM entries and the player's seen/caught save flags. The dashboard has five shortcuts and leaves the concept's tracker position empty.

- The former tracker space displays the 3DS system clock in 24-hour format. The Cube has a matching header, light/dark palettes, and more distinct item selection and Use controls. The scroll-only redraw still updates the existing list rectangle.

- Centered Cube labels, item columns, and descriptions for all ROM languages. Cube uses a Back button in its header and the inventory fills the space below. The clock now shares the dashboard tile styling.
- Vertically centered Cube pockets using the visible glyph bounds, including accented and Cyrillic labels.

- Cube and dashboard UI audit: centered action labels by glyph bounds, centered and enlarged Use, reserved a feedback footer, and made the PP move picker modal with a visible Cancel button. Taps released outside their original control now cancel.

- The gpSP settings screen now uses the dashboard's framed tiles, selectable rows and controls. Drawing and input share tab geometry and slider mapping. A touch Back button resumes the game.
