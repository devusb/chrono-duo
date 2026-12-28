# Chrono Duo (iOS / iPhone Duo)

[![Latest IPA](https://img.shields.io/github/v/release/shelbyklein/chrono-duo?include_prereleases&label=download%20IPA)](https://github.com/shelbyklein/chrono-duo/releases)
[![License: AGPL-3.0](https://img.shields.io/badge/license-AGPL--3.0-blue.svg)](THIRD_PARTY_NOTICES.md)

A native dual-screen way to play **Chrono Trigger (USA)** on the **iPhone Duo** (and any iPhone or iPad): full-game native 60 FPS Metal widescreen with hardware CRT filters on one screen, and a live 5-tab Chrono Trigger companion rendered in the game's own pixel font on the other.

Forked from [kalenjohnson/chrono-duo](https://github.com/kalenjohnson/chrono-duo) and adapted for iOS. As of **`v1.1.0`**, Chrono Duo runs the bit-exact C decompilation of *Chrono Trigger* ([`jeff-strutb/chronotrigger`](https://github.com/jeff-strutb/chronotrigger) `native/ct`) natively on ARM64 over the [`nativeshvc`](https://github.com/jeff-strutb/nativeshvc) Metal runtime—converting **your own US SNES ROM** on-device into a cached `game.dat` on first launch, and reading Chrono Trigger's typed C game structs directly to power the companion screen, touch-to-walk navigation, native battle HUD hiding, and instant rewind.

> **No game ROMs or Square Enix assets are included.** Bring your own legally dumped, unmodified **Chrono Trigger (USA)** SNES ROM (4 MB `.sfc` / `.smc`, CRC32 `2d206bf7` headerless; a 512-byte copier header is also accepted).

<p align="center">
  <img src="docs/screenshots/ios/duo-overworld-crt.jpg" width="380" alt="Chrono Duo on iPhone Duo with widescreen CRT overworld, native companion, and containerless touch controls">
</p>

## Highlights

### Native 60 FPS Full-Game Widescreen (`v1.1.0`)
- **All 512 locations in native widescreen:** Overworld maps, scrolling dungeons, narrow single-screen interiors (like *Telepod Exhibit* and Crono's House), Mode 7 Epoch flight, the Jet Bike race, battles, and menus render natively to fill the display at 60 FPS with zero sprite limits, zero battle slowdown, and 180+ original SNES bug fixes.
- **On-device single-ROM setup:** Pick your US Chrono Trigger `.sfc`/`.smc` once; Chrono Duo converts it on-device (~4 seconds) into a cached `game.dat` in `Documents/Saves/` with zero external Mac tools required.
- **Closed Portrait 4:3 option:** Defaults to authentic `4:3` on the closed cover screen so the game dominates vertically with a sleek companion below—automatically switching back to full native widescreen when unfolded or rotated to landscape.

### Unobstructed Battles
- Natively suppresses the redundant on-screen `[ Enemy List | Party HP/MP/ATB ]` panel whenever the companion screen is visible, revealing the entire battlefield underneath.
- Keeps the compact **`[ Att. / Tech / Item ]`** command box, **Tech / Item** submenus, and victory/target banners clean over full widescreen.
- Automatically restores the full on-screen battle HUD in **closed landscape** mode (or when the landscape companion is hidden), and can be toggled live via **Hide Battle HUD** in Settings (`…`).

<p align="center">
  <img src="docs/screenshots/ios/battle-widescreen.png" width="360" alt="Unobstructed widescreen battle in Truce Canyon with the redundant battle HUD hidden">
  <img src="docs/screenshots/ios/battle-menu.png" width="360" alt="Compact floating Att./Tech/Item menu over widescreen Truce Canyon battle">
</p>

### 5-Tab Native Chrono Trigger Companion
Rendered on an integer pixel grid using the game's own 8×8 menu font, silver-framed dark stone windows, and item/magic icons read live from your ROM:
- **Party:** Active party HP/MP, equipment with ROM icons, full stats, EXP/NEXT, TP to next tech, and reserve members. In battle, switches automatically to live **ATB turn gauges**, KO status, and enemy roster with **real ROM enemy names** (enemy HP hidden unless **Enemy HP** is enabled).
- **Items:** Full inventory sorted across 6 tabs (`Item`, `Key`, `Wpn`, `Armr`, `Helm`, `Acc`) in the game's `Tonic :14` format.
- **Tech (`1-TEC`, `2-TEC`, `3-TEC`):** Learned Single, Double, and Triple Techs with magic star glyphs, MP costs, and TP to next tech.
- **Order:** Active lineup (`1 LEAD`, `2`, `3`) and reserve roster with a one-tap shortcut to the in-game menu.
- **Save:** One-tap **Quick Save / Load** slots 1–3 plus your live Journey summary (era, location, play time, gold, items, companions).

### Hardware Metal CRT Shaders
Metal CRT post-pass with 4 live presets (`Off`, `PVM`, `Trinitron`, `Curved TV`) plus individual toggles in **Settings (`…`)** for:
- **Scanlines** (luminance-modulated Gaussian beam scanlines)
- **Phosphor Mask** (physical-pixel-aligned aperture grille / slot mask with zero moiré on Retina OLED)
- **Glow / Bloom** (soft phosphor halation)
- **Curvature** (gentle barrel curvature with anti-aliased glass corners)

### 512-Voice Native Audio & Real-Time Fast-Forward Music
- Native DSP mixer gives sound effects their own dedicated channels alongside 8 music voices—zero SNES voice dropouts during busy spells.
- Fast-forwarding (`2×`, `3×`, `4×`, or `6×`) steps multiple native game frames per tick while keeping the audio mixer running at **authentic `1.0×` tempo and pitch**.

### Touch, Rewind, Saves & Controller Support
- **Direct game-screen touch:** Tap anywhere on the field or world map to walk there (with a world-tracked golden target ring), tap near Crono to Talk/Check (`A`), touch & drag to follow your finger, swipe in menus/battles to step cursors, and two-finger tap for Cancel (`B`) / Menu (`X`).
- **Adaptive Duo layouts:** Unfolded Portrait clamshell, Unfolded Landscape handheld with symmetrical dark-stone control flanks + `Comp` toggle, Closed Portrait `4:3`, and Closed Landscape.
- **Smart Permanent Run (`Run` / Auto-Run):** Automatically holds Dash while moving on the field/overworld and releases cleanly in menus, dialogue, and battles so `Back` stays reliable.
- **Rolling Rewind & Quick Saves:** Automatic 10-second rolling LZ4-compressed snapshots (`Rew`), 3 Quick Save slots, and a Launch Resume prompt (`Continue` / `Start New Game`) when returning to the app.
- **Automatic `.srm` Migration:** Upgrading from `v1.0` automatically backs up `chrono.srm` to `chrono.srm.v1.0-backup` and imports all 3 SNES save slots into `native/ct` (`game1.sav..game3.sav` + `common.sav`). Standard `.srm` import also remains available anytime in Settings (`…`).
- **Game Controllers:** Full support for MFi, DualSense, Xbox, Switch Pro, and PlayCase controllers (`R2` holds fast-forward, `L2` cycles companion tabs, right stick scrolls companion lists).

## Install (IPA Sideloading)

1. Download **`ChronoDuo-v1.1.0.ipa`** from the [Releases page](https://github.com/shelbyklein/chrono-duo/releases) *(the previous `v1.0` LakeSnes build also remains available there for rollback)*.
2. Sideload the unsigned IPA onto your iPhone or iPad using **AltStore**, **SideStore**, **Sideloadly**, **LiveContainer**, or **TrollStore**.
3. Launch **Chrono Duo** and select your legally dumped **Chrono Trigger (USA)** SNES ROM (`.sfc` or `.smc`) from the iOS Files picker.

## Build from Source

Requires macOS, Xcode 16+, and [XcodeGen](https://github.com/yonaskolb/XcodeGen) (`brew install xcodegen`).

```bash
# Build an unsigned arm64 Release IPA (outputs ios/build/ChronoDuo-v1.1.0.ipa)
ios/tools/build-ipa.sh

# Build and run in the iOS Simulator (optionally auto-loading a local ROM)
ios/tools/sim.sh /path/to/chrono-trigger.sfc

# Build Release, install, and launch on a connected iOS device
DUO_DEVICE_ID=<udid> ios/tools/device.sh
```

See [ios/README.md](ios/README.md) for architecture notes and native host/renderer details.

*(The upstream Android host for dual-screen Android handhelds remains untouched in `app/` on `main`.)*

## License & Credits

- Chrono Duo's iOS shell and integration code is MIT-licensed; because `v1.1.0` links the AGPL-3.0-licensed [`nativeshvc`](third_party/nativeshvc/LICENSE) runtime, compiled binaries are distributed under **AGPL-3.0**. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for full third-party notices and pinned upstream commits (`jeff-strutb/nativeshvc`, `jeff-strutb/chronotrigger`, `stb`).
- Forked from [kalenjohnson/chrono-duo](https://github.com/kalenjohnson/chrono-duo).
- **Chrono Trigger** is the property of Square Enix. No ROMs, game assets, fonts, or `game.dat` files are distributed with this project—everything is generated at runtime on your device from your own ROM.
