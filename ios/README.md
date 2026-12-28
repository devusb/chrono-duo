# Chrono Duo — iOS Architecture & Developer Notes

iOS / iPhone Duo edition of Chrono Duo (`v1.1.0+`): runs the bit-exact C decompilation of *Chrono Trigger* ([`third_party/chronotrigger/native/ct`](../third_party/chronotrigger)) natively on ARM64 over the [`third_party/nativeshvc`](../third_party/nativeshvc) Metal runtime—with on-device US-ROM → `game.dat` conversion, automatic SNES `.srm` save migration, full-game native widescreen, Metal CRT post-pass shaders, 1× fast-forward music, native battle HUD hiding, LZ4-compressed Rewind/Quick Saves, and a 5-tab ROM-font companion screen.

**No game content is bundled.** Bring your own legally dumped, unmodified Chrono Trigger (USA) ROM (4 MB `.sfc`/`.smc`, CRC32 `2d206bf7` headerless; a 512-byte copier header is accepted).

## Key Components
- **`third_party/chronotrigger`** (`native/ct/src`, `builder/src/convert`) — Pinned native C decompilation (`479a7c73da55`):
  - **On-device US-only converter (`builder/src/convert`):** Patched so `japanese == NULL` converts a single 4 MB US ROM into cached `Documents/Saves/game.dat` (~24.4 MB, `CTDATA` v2, 527 sections) with live progress callback.
  - **Duo hooks (`core/ct_duo_hooks.h`):** Clean native integration points in `video/view.c` (`duo_get_force_43` clamp + view margin publishing), `btlgfx/screen_frame.c` (`duo_get_hide_battle_hud`), `input/pads.c` (`duo_get_pad_mask`), `field/field_view.c` + `world/frame_interrupt.c` (exact leader/camera coords for widescreen tap-to-walk), and `system/main.c` (`duo_on_game_init/frame`, upstream touch/pause overlays disabled).
  - **4 `STATE_GROUP` buckets (`ios/project.yml`):** Preserves upstream `STATE_GROUP=0/1/2` linker sections so `state_copy()` / `state_take()` snapshot game RAM cleanly for LZ4 Rewind, Quick Slots 1–3, and Launch Resume (`resume.ctstate`).
- **`third_party/nativeshvc`** (`b3f38646b75b`, v6.33, AGPL-3.0) — Embedded Metal/DSP/engine runtime:
  - **`ios/ChronoDuo/Bridge/host_duo.m`:** Custom `host.h` implementation embedded directly inside SwiftUI's `CAMetalLayer` (16 MB game thread stack, safe background parking, 48 kHz stereo float pull directly into `AudioPlayer`).
  - **`third_party/nativeshvc/src/render/metal/rr_metal.m`:** Hardware Metal CRT post-pass (`OFF`/`PVM`/`CRT`/`TV` + Scanlines, Phosphor Mask, Glow/Bloom, Curvature + OLED 2 px orbit shift and dim).
  - **`third_party/nativeshvc/src/engine/loop.c`:** Steps `g_duo_ff_speed` game frames per 1/60s tick while keeping `sound_mix` at authentic `1.0×` tempo & pitch.
  - **`ios/ChronoDuo/Resources/shaders/turned.metal`:** Native Metal fragment shader for Chrono Trigger's Mode 7 / turned surfaces.
- **`core/ct_srm_import.{h,c}`** — Bit-exact 8 KB SNES `.srm` → `native/ct` (`game1.sav..game3.sav` + `common.sav`) migrator & importer, automatically backing up v1.0's `chrono.srm` to `chrono.srm.v1.0-backup` first.
- **`ios/ChronoDuo/Bridge/CTEngineBridge.{h,mm}`** — Objective-C++ bridge reading typed `native/ct` structs (`Game`, `fighters[]`, `gauge_wait_shown`/`gauge_length_shown`, `touch_game()`), managing Apple `libcompression` LZ4 Rewind/Quick Saves, ROM table/font decoding, and tap-to-walk / Auto-Run input.
- **`ios/ChronoDuo/Render/ScreenMetalView.swift`** — Lightweight `CAMetalLayer`-backed `DuoMetalHostView` bound directly to `host_duo.m`.
- **`ios/ChronoDuo/Views/CompanionView.swift` & `RootView.swift`** — 5-tab ROM-font companion (`Party`, `Items`, `Tech`, `Order`, `Save`) and adaptive Duo layouts (Unfolded Portrait, Unfolded Landscape with symmetrical flanks + `Comp` toggle, Closed Portrait `4:3`, Closed Landscape).
- **`ios/ChronoDuo/Input/`** — Direct touch-to-walk (`GameTouchSurface.swift`), containerless floating analog stick + action pads (`TouchControlDeck.swift`), smart Auto-Run, haptics, and MFi/console gamepad support (`GamepadManager.swift`).

## Build Commands

```bash
# 1. Regenerate Xcode project from ios/project.yml
cd ios && xcodegen generate

# 2. Unsigned arm64 Release IPA for sideloading (outputs ios/build/ChronoDuo-v1.1.0.ipa)
ios/tools/build-ipa.sh

# 3. iOS Simulator build (optional ROM path auto-launches into the game)
ios/tools/sim.sh /path/to/ct.smc

# 4. Release install & launch on a connected physical device
DUO_DEVICE_ID=<udid> ios/tools/device.sh
```

Saves and the on-device generated `game.dat` live in `Documents/Saves` (accessible via the iOS Files app). Leaving the app suspends cleanly to `resume.ctstate`; SNES `.srm` saves can be imported anytime via Settings (`…`).
