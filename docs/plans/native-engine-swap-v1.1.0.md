<!-- native-engine-swap-2026-12-28 -->
# Plan: Swap Chrono Duo Core to Native C Decompilation (`v1.1.0`)

## Work preparation
- **Confirmed scope:** Clean replacement of the LakeSnes SNES emulator core with `jeff-strutb/chronotrigger` (`native/ct`, pinned `479a7c73da55`) on `jeff-strutb/nativeshvc` (pinned `b3f38646b75b`, v6.33, AGPL-3.0) inside the existing Chrono Duo SwiftUI shell; US SNES ROM only converted on-device to `game.dat` (defer JP ROM switch & PS1 FMVs); auto-import existing `.srm` battery saves with backup (old LakeSnes `.st` quick-saves reset); bump version to `1.1.0` (build `4`), keeping the `v1.0` release intact for rollback.
- **Plan link:** `local:docs/plans/native-engine-swap-v1.1.0.md`
- **Tracking:** `local:docs/plans/native-engine-swap-v1.1.0.md` (GitHub Issues are disabled on fork `shelbyklein/chrono-duo`)
- **Execution mode:** `linear` — tightly coupled C engine, Metal renderer, Objective-C++ bridge, and XcodeGen build targets share core interfaces and validate cleanest one milestone at a time without conflicting edits.
- **Models:** Executor: current session (Gemini Neon, High effort).
- **Now/later:** Now — Shelby approved full execution ("Do it all", 2026-12-28).
- **Readiness:** pass · 2026-12-28 (R1–R13 pass; R3 uses Mermaid flow diagram + verified screenshots in `docs/screenshots/ios/`; R7 uses `local:` plan tracking because GitHub Issues are disabled on the fork).
- **Remaining blocking questions:** None.

---

## Summary (R1)

Chrono Duo currently runs *Chrono Trigger* through the LakeSnes SNES emulator, using custom WRAM tile-streaming hooks, V-IRQ battle HUD masking, APU clock scaling, and manual per-room outpainted side strips to support widescreen and dual-screen play on the iPhone Duo. Replacing LakeSnes with the 100% bit-exact C decompilation (`jeff-strutb/chronotrigger` + `jeff-strutb/nativeshvc`) turns Chrono Duo into a native 60 FPS Metal port inside our existing dual-screen shell. This unlocks full-game widescreen across all 512 locations, Mode 7 scenes, battles, and menus, eliminates battle slowdown and audio voice dropouts, fixes 180+ original SNES bugs, and lets the Companion read typed C game structs directly.

---

## Problem (R2)

### Current behavior (with evidence)
- **Emulator-bound architecture:** `ios/project.yml` compiles `third_party/lakesnes` and `core/ct_engine.cpp`, running unmodified 65816/SPC700 machine code at SNES hardware limits (battle slowdown, sprite limits, 8 shared audio voices).
- **Incomplete narrow-room & cutscene widescreen:** `core/ct_engine.cpp` can only extend scrolling field/overworld maps via WRAM tile hooks (`wideTile`) and a pre-battle cache (`FieldMapCache`). Narrow single-screen rooms, Mode 7 Epoch flight, Jet Bike race, Lavos final battle, and menus fall back to black pillarboxing unless hand-generated strips exist (currently only Telepod Exhibit in `ios/ChronoDuo/Resources/WideArt/loc_008.png`).
- **Fragile memory & scanline heuristics:** `core/ct_ram.h` reads raw `$7E` WRAM offsets; hiding the battle HUD (`battleBand` in `core/ct_engine.cpp`) relies on V-IRQ scanline interception; fast-forward audio (`setApuClockScale` in `third_party/lakesnes/snes.c` and `dsp.c`) requires inverse SPC700 clock scaling and port handshake windows.

### Desired behavior
- Run `native/ct` directly as native ARM64 C on `nativeshvc` inside Chrono Duo's existing SwiftUI shell, preserving every Duo layout, Companion tab, Metal CRT filter, Touch-to-walk, Auto-Run, Rewind, Fast-Forward, and Launch Resume UX.
- Convert a player's single US Chrono Trigger ROM (`.sfc`/`.smc`) on-device into a cached `game.dat` on first boot (no Mac Builder or JP ROM required).
- Preserve the player's existing progress by backing up `chrono.srm` and automatically migrating its 3 save slots into `native/ct`'s `game1.sav..game3.sav` + `common.sav`, while keeping `.srm` import working in the `•••` menu.

---

## Visual Aids & Flow Architecture (R3)

### Current Duo UI to preserve (existing screenshots)
- Unfolded Duo widescreen + CRT + Companion: [`docs/screenshots/ios/duo-overworld-crt.jpg`](../screenshots/ios/duo-overworld-crt.jpg)
- Unobstructed widescreen battle (HUD hidden): [`docs/screenshots/ios/battle-widescreen.png`](../screenshots/ios/battle-widescreen.png)
- Compact battle command menu over widescreen: [`docs/screenshots/ios/battle-menu.png`](../screenshots/ios/battle-menu.png)

### Target Architecture & Data Flow

```mermaid
flowchart TD
    ROM["User US SNES ROM (.sfc / .smc)"] --> Conv["On-Device C Converter\n(builder/src/convert, US-only patch)"]
    Conv -->|"cached once in Application Support"| GameDat["game.dat\n(512-loc wide scenery, graphics, audio, text)"]

    SRM["Existing chrono.srm (8 KB)"] -->|"backup to chrono.srm.v1.0-backup"| Migrator["SRM -> native/ct Save Importer"]
    Migrator --> SavFiles["game1.sav..game3.sav + common.sav"]

    GameDat --> NativeCT["native/ct (100% C Decomp)\nview.c (dynamic wide / 4:3 clamp)\nparty_panel.c (native HUD hide)\nstate.c (copy/take for Rewind & Resume)\nsound_mix (512 SFX + 8 music @ 1x)"]
    SavFiles --> NativeCT

    NativeCT <-->|"nshvc API"| HostDuo["host_duo.m (Custom nativeshvc Host)\nReplaces host_ios.m"]
    NativeCT -->|"direct C structs:\nGame, fighters[], field coords"| Bridge["CTEngineBridge.mm"]

    HostDuo -->|"Metal render output"| CRTPass["Metal CRT Post-Pass\n(OFF / PVM / CRT / TV +\nScanlines / Mask / Glow / Curve)"]
    CRTPass --> TopScreen["SwiftUI Top/Center Game Surface\n(GameTouchSurface tap-to-walk)"]

    Bridge --> Session["EmulatorSession.swift"]
    Session --> Companion["5-Tab ROM-Font Companion\n(PARTY / ITEMS / TECH / ORDER / SAVE)"]
    Session --> Deck["Duo Layouts & Controls\n(Unfolded Portrait, Symmetrical Landscape,\nClosed 4:3, Auto-Run, Rew, FF, •••)"]
    Deck -->|"virtual pad + touch coords"| Bridge
    Bridge -->|"HOST_EV_* / host_pad_read"| HostDuo
    HostDuo -->|"AVAudioSourceNode / RemoteIO"| AudioOut["Real-time 1x Stereo Audio\n(unaffected by 2x-6x FF)"]
```

---

## Success Criteria (R4)

1. **On-device US ROM conversion succeeds without JP ROM or external tools:** Verified by a host C test converting `rom/ct.smc` into a valid `game.dat` (header `CTDATA\0`, version 2, zero errors) and by cold-launching Chrono Duo on the iOS Simulator / Shelby's Duo from the single US ROM with cached reload on second launch.
2. **Existing `.srm` save migration preserves all 3 slots losslessly:** Verified by a host C unit test converting `rom/ct.srm` into `game1.sav..game3.sav` + `common.sav` and asserting party members, HP/MP, levels, gold, play time, inventory, equipment, techs, and location match the SNES SRAM values, plus verifying `chrono.srm.v1.0-backup` exists untouched.
3. **Full native widescreen & 4:3 switching across all Duo postures:** Verified visually via `ios/tools/sim.sh` and on Shelby's physical Duo (`00008160-000C11243440000A`) in Unfolded Portrait, Unfolded Landscape (with `Comp` on/off), Closed Portrait `4:3`, and Closed Landscape `4:3`, showing extended native scenery in narrow rooms (e.g. Telepod Exhibit / Crono's House), scrolling maps, battles, and menus with zero upstream touch/pause overlay bleed-through.
4. **100% Chrono Duo feature parity on the native core:** Verified on Shelby's Duo that live Companion readouts (all 5 tabs + Battle ATB/enemies), native Hide Battle HUD toggle, all 4 Metal CRT presets + 4 individual toggles, Tap-to-walk + Analog stick + Auto-Run, Fast-Forward (`2×`–`6×`) with authentic 1× audio, 10-second rolling Rewind, Quick Save slots 1–3, and Launch Resume prompt all work cleanly with zero crashes or audio dropouts.
5. **Clean, versioned `v1.1.0` IPA ready for release:** Verified via `ios/tools/build-ipa.sh` producing `ios/build/ChronoDuo-v1.1.0.ipa` (`MARKETING_VERSION=1.1.0`, `CURRENT_PROJECT_VERSION=4`) and `unzip -l` confirming zero `.smc`/`.sfc`/`.srm`/`.st`/`game.dat` files bundled inside the IPA.

---

## Deliverables (R5)

| Deliverable | Target End State |
|---|---|
| Vendored `third_party/nativeshvc` (`b3f38646b75b`), `third_party/chronotrigger/native/ct` & `builder/src/convert` (`479a7c73da55`), removal of `third_party/lakesnes`, `core/ct_engine.*`, and `WideArt/loc_008.png` | Committed on `chrono-duo` |
| US-only on-device converter (`ct_convert`) + `.srm`→`native/ct` save migrator (`ct_srm_import`) + host C verification tests | Committed & passing locally |
| Custom Duo host (`ios/ChronoDuo/Bridge/host_duo.m`), `rr_metal.m` CRT post-pass integration, `native/ct` Duo hooks (`view.c`, `party_panel.c`, `main.c`), and rewritten `CTEngineBridge.mm` | Committed & built |
| Updated `EmulatorSession.swift`, `RootView.swift`, `ScreenMetalView.swift`, `ios/project.yml` (`1.1.0` / build `4`), regenerated `ios/ChronoDuo.xcodeproj` | Committed, built & simulator-verified |
| Updated `LICENSE` / `THIRD_PARTY_NOTICES.md` (AGPL-3.0 notice for `nativeshvc`, CC0/preservation notice for `chronotrigger`) and `README.md` / `ios/README.md` | Committed on `chrono-duo` |
| Signed Release app on Shelby's Duo (`00008160-000C11243440000A`) | Installed & verified (after T9) |
| Unsigned `ios/build/ChronoDuo-v1.1.0.ipa`, git push to `origin/chrono-duo`, and GitHub Release `v1.1.0` | Built locally; push & GitHub Release awaiting Shelby's go-ahead gate |

---

## Workflow (R6) & Checklist (R7)

### Tasks

| ID | Task | Dependencies | Observable Acceptance Check |
|---|---|---|---|
| **T1** | **Vendor pinned upstream sources & update licensing notices:** Add `nativeshvc` (`b3f38646b75b`) and `chronotrigger` (`479a7c73da55`: `native/ct/src`, `native/ct/shaders`, `builder/src/convert`) under `third_party/`, and update `THIRD_PARTY_NOTICES.md` / `LICENSE` for AGPL-3.0 (`nativeshvc`) + CC0 (`chronotrigger` tooling). | None | All required C/Obj-C/MSL source trees exist under `third_party/` with exact commit SHAs recorded in `THIRD_PARTY_NOTICES.md`; `git status` confirms zero ROM/asset files added. |
| **T2** | **Enable US-only on-device ROM→`game.dat` conversion:** Patch `builder/src/convert/convert.c` so passing `japanese == NULL` builds a complete English `game.dat` from a single 4 MB US ROM (stripping optional 512-byte copier header); compile a host CLI test and run it on `rom/ct.smc`. | T1 | Host test command exits `0`, outputs a `game.dat` starting with `CTDATA\0` (format v2) with non-zero section count and `file_size > 10 MB`, taking < 5s on Mac. |
| **T3** | **Build `.srm` → `native/ct` save migrator & verify:** Implement `ct_srm_import.c` converting 8 KB SNES SRAM (3 slots + checksum/NG+ metadata) into `native/ct`'s `SavedGame` (`game1.sav..game3.sav`, FNV-1a checksum) and `SavedCommon` (`common.sav`), backing up `chrono.srm` to `chrono.srm.v1.0-backup` before writing. | T1 | Host unit test on `rom/ct.srm` exits `0` and asserts all 3 slots pass `MenuSaveSum` validation and match party IDs, HP/MP, levels, gold, play time, items, and location byte-for-byte. |
| **T4** | **Build custom `host_duo.m` & integrate Metal CRT post-pass:** Implement `nativeshvc`'s `host.h` contract for Chrono Duo (`host_duo.m`) targeting a SwiftUI-hosted `CAMetalLayer` (no standalone `UIWindow`), wire `rr_metal.m` final window output through our 4 CRT presets + 4 individual toggles (`OFF/PVM/CRT/TV`, Scanlines/Mask/Glow/Curvature), and disable upstream `touch_draw`/`pause_draw`. | T1 | Xcode target compiles cleanly for `iphonesimulator` with `native/ct` + `nativeshvc` + `host_duo.m` linked (no `host_ios.m`, no duplicate symbols), and renders the Chrono Trigger title screen inside Chrono Duo's top pane on simulator. |
| **T5** | **Wire `native/ct` Duo hooks (widescreen/4:3, Hide Battle HUD, Fast-Forward, Rewind, Quick Saves):** Add clean hooks in `view.c` (`duo_force_43`), `btlgfx/menu_draw.c` + `party_panel.c` (`duo_hide_battle_hud`), `loop.c` (`duo_ff_speed` running `K` updates per tick while `sound_mix` stays 1×), and `state.c` (`state_copy`/`state_take` + `STATE_OF_SOUND`) for Quick Slots 1–3, Launch Resume (`resume.ctstate`), and 10-second rolling Rewind. | T4 | Automated/simulator run confirms: (a) toggling `Widescreen`/`CVR 4:3` switches between edge-to-edge native scenery and exact `4:3`; (b) `Fast-Forward` speeds game frames without changing audio pitch/tempo; (c) saving/loading slot 1 and triggering Rewind restore game + audio cleanly. |
| **T6** | **Rewrite `CTEngineBridge.mm` against native C structs & touch/input:** Replace LakeSnes calls in `CTEngineBridge.mm` with direct reads from `Game game`, `fighters[]`, `battle_menu`, and field/world player coordinates (including `field_slide_x`/`field_slide_y` for accurate widescreen tap-to-walk and Auto-Run), wire ROM-font extraction for the Companion, and remove `third_party/lakesnes`, `core/ct_engine.*`, and `WideArt/loc_008.png`. | T2, T3, T5 | `CTEngineBridge.h` public contract compiles cleanly with zero LakeSnes references in `ios/project.yml` or source tree; `EmulatorSession.swift` builds with zero warnings/errors. |
| **T7** | **Adapt SwiftUI shell (`EmulatorSession`, `RootView`, `ScreenMetalView`) & bump to `v1.1.0` (build `4`):** Update `ScreenMetalView` to host `host_duo.m`'s `CAMetalLayer`, show a brief one-time "Preparing game data..." progress state during first-launch ROM conversion, update `ios/project.yml` (`MARKETING_VERSION: "1.1.0"`, `CURRENT_PROJECT_VERSION: "4"`), regenerate `ChronoDuo.xcodeproj`, and update `README.md` / `ios/README.md`. | T6 | `cd ios && xcodegen generate` succeeds; `ios/tools/sim.sh` builds & launches cleanly on simulator; screenshots verify Unfolded Portrait, Unfolded Landscape, Closed Portrait 4:3, Closed Landscape 4:3, Companion 5 tabs, and CRT presets. |
| **T8** | **Install & verify on Shelby's physical Duo (User Gate #1):** Build Release and install via `ios/tools/device.sh 00008160-000C11243440000A`; verify first-launch conversion speed, `.srm` save migration, widescreen narrow rooms & battles, hidden battle HUD, CRT shaders, 1× fast-forward music, Rewind, and touch/analog feel with Shelby on device. | T7 | Release build installs & launches cleanly on `00008160-000C11243440000A`; Shelby confirms live gameplay, audio, save migration, and visuals look good (or flags tweaks before release). |
| **T9** | **Build & audit `ChronoDuo-v1.1.0.ipa`:** Run `ios/tools/build-ipa.sh` to build unsigned arm64 `ios/build/ChronoDuo-v1.1.0.ipa` and audit its contents. | T8 | `ios/build/ChronoDuo-v1.1.0.ipa` builds cleanly; `unzip -l` confirms zero `.smc`/`.sfc`/`.srm`/`.st`/`game.dat` files and `Info.plist` reports `1.1.0 (4)`. |
| **T10** | **Push & publish GitHub Release `v1.1.0` (User Gate #2):** After Shelby's explicit go-ahead, commit final docs/project files, push `chrono-duo` to `origin`, and create new GitHub Release `v1.1.0` attaching `ChronoDuo-v1.1.0.ipa` (leaving `v1.0` untouched). | T9 | `origin/chrono-duo` contains all commits; GitHub Release `v1.1.0` is live with `ChronoDuo-v1.1.0.ipa` attached; `v1.0` release remains intact. |

### Checklist (mirrors GitHub issue)
- [x] **T1:** Vendor pinned `nativeshvc` (`b3f38646b75b`) & `chronotrigger` (`479a7c73da55`) sources and update `THIRD_PARTY_NOTICES.md` / `LICENSE`
- [x] **T2:** Patch `builder/src/convert` for US-only on-device ROM→`game.dat` conversion and verify on `rom/ct.smc`
- [x] **T3:** Implement & unit-test `.srm` → `native/ct` (`game1.sav..game3.sav` + `common.sav`) save migrator with `.v1.0-backup`
- [x] **T4:** Implement custom `host_duo.m` embedded Metal host + CRT post-pass and disable upstream touch/pause overlays
- [x] **T5:** Wire `native/ct` Duo hooks (widescreen/4:3 clamp, native Hide Battle HUD, FF with 1× audio, `state_copy`/`state_take` Rewind/Quick Saves/Resume)
- [x] **T6:** Rewrite `CTEngineBridge.mm` against native C structs & remove LakeSnes + `WideArt/loc_008.png`
- [x] **T7:** Update SwiftUI shell (`ScreenMetalView`, `EmulatorSession`, `RootView`), bump `ios/project.yml` to `1.1.0` (build `4`), regenerate `.xcodeproj`, update READMEs, and verify on simulator
- [ ] **T8:** *(User Gate #1 — waiting on Shelby's Duo to come online)* Signed ARM64 `Release-iphoneos` app compiled cleanly (`5.6 MB` binary); `Shelby's Duo` (`00008160-000C11243440000A`) currently `unavailable` on local network
- [x] **T9:** Build & audit unsigned `ios/build/ChronoDuo-v1.1.0.ipa` (`4.4 MB`, 11 files, `1.1.0` build `4`, `shaders/turned.metal` present, zero ROM/save/`game.dat`/signature files)
- [ ] **T10:** *(User Gate #2)* Push `chrono-duo` and publish GitHub Release `v1.1.0` with `ChronoDuo-v1.1.0.ipa`

---

## Scope Boundaries (R10)

### Explicit exclusions (deferred to follow-ups)
- **Japanese ROM & live EN↔JP language switching:** Deferred; `v1.1.0` converts a single US ROM (`ct.smc`/`ct.sfc`) only.
- **PlayStation 1 `.bin` FMV cutscenes & MetalPerformanceShadersGraph upscaler:** Deferred so app binary/setup stays lightweight and 1-ROM simple.
- **Migrating old LakeSnes quick-save states (`.st` / `resume.st`):** Not possible across different engine architectures; only battery saves (`.srm`) migrate.
- **Redesigning the Companion UI or Duo control layouts:** All 4 Duo layouts, symmetrical landscape flanks, 5 Companion tabs, and pixel-art chrome stay visually identical.
- **App Store / TestFlight distribution:** Excluded (sideloadable unsigned IPA + personal Duo install only; `nativeshvc` is AGPL-3.0).

### Behavior & data that must not change
- Player's existing `chrono.srm` is backed up before migration and never overwritten destructively.
- All ROMs, saves, and generated `game.dat` remain strictly gitignored and excluded from IPAs.
- Existing `v1.0` GitHub Release tag and `ChronoDuo-v1.0.ipa` remain untouched for rollback.
- Every Chrono Duo UX feature remains intact: Unfolded Portrait, Unfolded Landscape (symmetrical flanks + `Comp` toggle), Closed Portrait `4:3`, Closed Landscape `4:3`, 5-tab ROM-font Companion, Metal CRT presets + 4 individual toggles, Tap-to-walk, Analog stick, Auto-Run, Rewind, Fast-Forward with 1× music, Hide Battle HUD, Launch Resume prompt, and physical gamepad support.

---

## Settled Decisions vs. Open Questions (R11)

### Settled Decisions
- **2026-12-28:** Cleanly replace LakeSnes (no dual-engine toggle) and bump version to `1.1.0` (build `4`), keeping `v1.0` release intact.
- **2026-12-28:** US SNES ROM only converted on-device to `game.dat`; defer optional JP ROM switching and PS1 FMV cutscenes.
- **2026-12-28:** Accept AGPL-3.0 for open-source `shelbyklein/chrono-duo` and sideloadable IPAs; auto-import existing `.srm` saves with backup and drop incompatible LakeSnes `.st` quick-saves.

### Measured During Implementation (T2–T7)
- **CRT pass placement:** Encoded directly as the final drawable pass in `rr_metal.m` (`duoCrtVert`/`duoCrtFrag`, `OFF`/`PVM`/`CRT`/`TV` + 4 individual toggles + OLED 2px orbit & dim) — zero extra SwiftUI texture copy.
- **Rewind snapshot footprint:** Measured on ARM64 iOS Simulator at `5,765,062 B` raw → `208,152 B` (~203 KB) with Apple `libcompression` LZ4 (**27.7× compression**), putting 30 rolling 10-second snapshots at only **~6.1 MB RAM** total (well under the 32 MB target).
- **First-launch conversion time:** `3.38 s` in host C test / `~4 s` on iOS Simulator converting `rom/ct.smc` → `25,611,440 B` (24.42 MB) `game.dat` (`CTDATA` v2, 527 sections); physical Duo wall time to be confirmed during T8.

---

## Rollback Plan (R12)

- **Save data backup:** Before T3's migrator runs on launch, `chrono.srm` is copied to `chrono.srm.v1.0-backup` inside the app's save directory (never deleting or modifying `chrono.srm`). Because `native/ct` stores saves in separate files (`game1.sav..game3.sav`, `common.sav`), reverting to `v1.0` immediately resumes the untouched `chrono.srm`.
- **App / release rollback:** GitHub Release `v1.0` (`ChronoDuo-v1.0.ipa`, built from `a8e3680`) remains published and untouched. Re-installing `v1.0` on Shelby's Duo or checking out `bdfd947` / `a8e3680` cleanly restores the LakeSnes build with zero data loss.

---

## Test Plan (R13)

1. **Host C converter test (T2):** Compile `third_party/chronotrigger/builder/src/convert/*.c` + test harness with `clang -O2` and run against `rom/ct.smc`; assert exit 0, valid `CTDATA\0` v2 header, and deterministic MD5 across runs.
2. **Host `.srm` migrator unit test (T3):** Compile `ct_srm_import.c` + `native/ct` `Game` struct definitions and run against `rom/ct.srm`; assert all occupied slots pass `MenuSaveSum` and match expected party, stats, gold, items, and location.
3. **XcodeGen & iOS Simulator build + visual verification (T4–T7):**
   - Run `cd ios && xcodegen generate`
   - Run `ios/tools/sim.sh` and capture rendered screenshots across:
     - Launch Resume / first-launch ROM conversion progress UI
     - Unfolded Portrait (overworld, narrow room like Telepod Exhibit / Crono's House, active battle with HUD hidden, all 5 Companion tabs)
     - Unfolded Landscape (`Comp` ON and `Comp` OFF, symmetrical flanks)
     - Closed Portrait `4:3` and Closed Landscape `4:3` (battle HUD visible when closed landscape)
     - CRT presets (`OFF`, `PVM`, `CRT`, `TV`) + individual toggles
4. **Physical Duo verification (T8):** Run `ios/tools/device.sh 00008160-000C11243440000A`, launch **Chrono Duo** on Shelby's Duo, and verify migrated `.srm` save loads, widescreen scrolling & narrow rooms look seamless, battles run at 60 FPS with hidden HUD and live Companion ATB/enemies, Fast-Forward keeps music at 1×, Rewind steps back 10s cleanly, and touch-to-walk / analog stick / Auto-Run respond accurately.
5. **IPA build & clean-archive audit (T9):** Run `ios/tools/build-ipa.sh`, then `unzip -l ios/build/ChronoDuo-v1.1.0.ipa` verifying zero `.smc`, `.sfc`, `.srm`, `.st`, or `game.dat` files and verifying `Info.plist` version `1.1.0` (`4`).
