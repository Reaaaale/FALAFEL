# Falafel development changelog

## 2026-12-11 — Shared GUI refinement

- Components: shared Home/theme/navigation/router, Settings, Messages, Games/
  Sudoku view/layout; SDL navigation/smoke tests and S3 host tests.
- Features: actual unread badge, clearer Settings rows, larger directional
  bubbles, preserved conversation scroll, Sudoku peers/value highlighting,
  resume/result card, larger popup digits and protected New-game flow.
- Fixes: correct badge overflow drawing; smoke Back input now locates its target
  instead of relying on the old pixel coordinates. Confirmation pauses time,
  preserves progress on cancel and never duplicates start/win statistics.
- Architecture: reuse eager LVGL widgets, pure Sudoku engine and existing FUI2
  async persistence; no sprite, crypto/protocol/relay/delivery changes.
- Verification: full macOS 13/13 normal and ASan/UBSan, S3 host 6/6 in both
  configurations, root 20/20, native Cocoa/Metal flow, snapshots at all three
  sizes, S3 build/size/partitions, diff checks. No physical S3 run or Linux LSan.
- Updated READMEs, architecture/build/Sudoku guides, project status and the new
  [readiness report, inventory and acceptance checklist](gui-release-readiness.md).
  No commit, push or flash. Next: physical board acceptance.

## 2026-12-11 — Larger Sudoku layout

2026-12-11 — Enlarged shared Sudoku: 70% centered grid (336px at 480, previously
307px), 56px cells, 28px digits on 466/480 and 22px on 320. Header/footer are
repositioned around the larger inscribed square; compact footer labels and click
areas preserve input. Rules, popup input, timer, records, persistence and sprite
pipelines are unchanged. Shared geometry and circle/popup tests are updated.
Verified: macOS build and targeted normal/ASan+UBSan tests 4/4 each; S3 host
normal/ASan+UBSan 6/6 each; S3 build/partition/size PASS; snapshots inspected at
320/466/480; git diff --check PASS. Initial snapshot run lacked its output
folder; rerun after creating it passed. No hardware run, flash, commit or push.
New S3 image 3,312,576 B, free app partition 13,399,104 B; static DIRAM remains
81,959 B. S3 Montserrat 28 is now a required font in updated defaults/config.
Files: shared falafel_games.c and falafel_sudoku_layout.c/.h, test_sudoku.c,
S3 host lv_conf.h and sdkconfig.defaults. Existing generated SRAM sdkconfig was
updated locally to enable the font. Next: flash and check physical readability
and touch targets. Details: [Sudoku guide](sudoku.md).


## 2026-12-10 — Hard shared Sudoku 6x6 complete (software verified)

- Replaced 4x4 with 36 cells and 2x3 boxes; 16 verified hard seeds, deterministic
  constraint-preserving symmetries and persisted selection/history. Independent
  Python exhaustively verifies all seeds; C tests validate 512 transformed boards.
- Added popup-only 1..6/erase input, circle-aware placement, broad 480px grid,
  exact correct-cell/error counters, pause/resume timer and a single victory
  panel with elapsed/errors/records and New/Back. Only NOT_STARTED, PLAYING,
  PAUSED and WON exist. Errors never end play; unchanged wrong commits do not
  duplicate errors. Won games are locked until New.
- Added idempotent persistent start/win/error/record/streak statistics; 512-byte
  FUI2 snapshots reuse the existing asynchronous file/NVS backends. Restore
  pauses time and never duplicates wins. Legacy FUI1 brightness and raw record
  survive migration. No messaging/crypto/relay/delivery implementation changed.
- Tests actually executed: macOS 13/13 normal and ASan/UBSan; S3 host 6/6 normal
  and ASan/UBSan; root regressions 20/20. Deterministic engine includes 1,024
  errors then win; pointer UI includes 100 errors. All three responsive sizes,
  popup edges/dismissal, lifecycle, victory/New, migration and process-restart
  records pass. Native Cocoa/Metal flow and visual snapshots inspected.
- S3 build/partition/size PASS: image 3,275,184 B; 13,436,496 B app space free;
  static DIRAM 81,959 B. Sprite/cache/draw-buffer policy unchanged. No physical
  S3 touch/timing/heap/NVS power-cut test, flash, commit or push was performed.
- Next: physical S3 acceptance of popup targets, over-100-error recovery, restart
  records and heap/stack responsiveness. [Full test matrix and files](sudoku.md).


## 2026-12-10 — Shared GUI phase 4 complete (software verified)

- Home dots removed; shared Settings and playable Mini Sudoku are available on
  desktop and the S3 UI demo. Existing five outfits, sprites and swipe/rotation
  remain unchanged. Keyboard S opens Settings; F2 opens Menu. S3 Key3/GPIO18
  short/long release is compiled with verified schematic mapping and debounce.
- Added a portable 64-byte version/CRC preference record, bounded atomic handoff,
  coalesced asynchronous saves, result/error tracking and restart restore.
  Last daily and undated practice progress are independent. Desktop uses an
  independent pthread and atomic file replacement; S3 uses UI-only NVS in the
  unused pre-app region (0x9000/0x6000). App offset/size remain unchanged.
- Desktop local date is real host time; S3 exposes configured system time only.
  RTC/time setup remains pending on S3, so unconfigured hardware uses labeled
  practice. Queued S3 brightness and its preference are implemented; desktop
  hardware brightness, Wi-Fi details/setup and manual relay reconnect are
  unavailable. No invented backend status or new message content.
- Builds PASS: macOS and S3. Tests PASS: desktop 12/12 normal and ASan/UBSan;
  S3 host 5/5 normal and ASan/UBSan; existing root regressions 20/20. Test coverage
  includes 4,383 unique/deterministic daily puzzles, actual LVGL touch solving,
  immutable clues, erase/completion, day rollover, dated/practice isolation,
  brightness fixture, storage errors/retry, corruption and process restart.
  Native macOS Cocoa/Metal startup/shutdown passed; snapshots were inspected.
- Final S3 image: 3,268,336 bytes, 13,443,344 bytes free in the app partition;
  static DIRAM 80,575 bytes. Runtime S3 heap, input, brightness, NVS power-cut
  and timing are not physically verified. macOS cannot run LeakSanitizer.
- No messaging/crypto/protocol/relay implementation changed. No flash, commit
  or push. Earlier phase notes below describe their state at that point.
- [Per-phase file inventory, architecture, commands and remaining work](gui-phase2.md).


2026-12-10 — GUI phase 3 verified: shared Games and Mini Sudoku 4x4, mouse/touch
cell selection, immutable clues, keypad/erase, 2x2 separators, conflict highlighting
and completion. Pure C game engine uses deterministic date-seeded Sudoku
symmetries. All 4,383 Gregorian days in 2024..2035 are tested for identical replay
and exactly one solution, plus invalid dates/clues/erase/completion cases.
No clock is fabricated: the current unconnected date backend uses explicitly
undated practice. RAM progress survives page navigation; restart persistence and
platform dates are phase 4. macOS build/10 tests PASS; expanded navigation and
Sudoku 4/4 PASS; S3 normal/sanitized host 4/4 PASS, including real LVGL pointer
play-through, clue protection, erase and solved state; S3 build PASS. Simulator
Sudoku snapshot inspected at 480px; circular targets tested at 320/466/480.
Files: shared/games/falafel_sudoku.c, falafel_sudoku.h, shared/gui/falafel_games.c,
router/state/backend headers and desktop/S3 CMake; test_sudoku.c, navigation and
S3 host interaction tests. No physical-device result is claimed.


2026-12-10 — GUI phase 2 verified: shared router and five Settings sections,
previous-page/detail Back, SDL S shortcut with held/repeat/window guards, offline
`--ui-only` mode. S3 Key3/GPIO18 mapping checked against Waveshare schematic;
30ms debounce, short release opens Settings, >=700ms release opens Menu. S3
brightness 10..100% uses a queued BSP command outside the GUI thread; persistence
is not yet connected. Desktop hardware fields are unavailable; relay/errors are
observed from existing controller events. S3 radio/messages remain disabled.
Builds: macOS and S3 PASS; existing macOS suite 9/9 plus expanded navigation
320/466/480 3/3 PASS; S3 normal/sanitized host 3/3 each PASS. Settings screenshots
inspected. No hardware run. Games and persistence are next.
Files: shared falafel_router/settings/ui_backend and headers; desktop
ui_platform/menu_button/main/navigation tests and CMake; S3 graphics_platform,
graphics_gui/main, host tests and CMake.


2026-12-10 — GUI phase 1 verified: removed Home navigation markers and their
creation/refresh/layout code on macOS and S3. Absolute Home framing reserves no
marker container or margin; sprite scale, label, envelope and swipe/rotation stay
unchanged. macOS build and 9/9 tests pass, S3 host 3/3 tests pass, S3 build passes;
480px simulator Home snapshot inspected. No physical-device validation.
Files: shared/gui/falafel_home.c; S3 graphics_gui.c/graphics_layout.h and host
layout test; simulator ui_navigation.c. Settings/games/backend work follows.


## 2026-12-10 — Replace Blender sprites and add two personalities

- Imported 120 byte-identical RGBA 466×466 PNGs into `shared/assets/sprites`;
  replaced Taxi/Cuoco/Promemoria and added Parrucchiere/Tabacchino, 24 frames each.
- Updated shared Home enum/limits/markers, both asset generators and CMake paths.
  Removed 100 obsolete PNGs, static descriptors and their unused generator.
- Preserved rotation direction, rear-frame swap, deferred selection, touch,
  transport, crypto and messaging. S3 retains RGB565/LZ4 and one-frame cache;
  moved its title from y=410 to 422 to clear the new crop.
- Added source validation and extended desktop/S3 tests across both new outfits.
  macOS normal and ASan/UBSan 9/9 each; S3 host normal and ASan/UBSan 3/3 each;
  root regression 20/20. Both macOS and S3 builds pass; S3 image 3,225,600 bytes,
  leaving 13,486,080 bytes in the app partition. `git diff --check` passes.
- Verified all source alpha bounds/SHA-256 and inspected five rendered S3 Homes.
  Physical board speed/heap/touch remain unverified; no flash, commit or push.
- Reviewed project docs; updated root/simulator/S3 READMEs, architecture, build
  profiles, status and this changelog. [Complete file/size audit](sprites.md).

## 2026-12-09 — Investigate Linux SDL/backend LSan report

- Captured the complete Ubuntu report: direct 2680/128 bytes and indirect 56/56,
  three identical 2920-byte summaries. Matched Ubuntu SDL 2.30.0 ELF Build ID;
  resolved offsets to OFFSCREEN_GLES_LoadLibrary, GL_CreateRenderer and
  GL_RunCommandQueue/SDL_RenderPresent. Exact top backend modules remain unknown.
- Audited texture/renderer/window, GL context, framebuffer and SDL/LVGL cleanup;
  no missing application-level release identified. Preserved the shutdown fix.
- Prepared explicit dummy/software headless GUI CTests, runtime backend/SDL
  allocation diagnostics and strict exit/shutdown checks. Added an SDL-only
  rendering probe and real flush/allocation-balance lifecycle checks. This is a
  test-environment workaround; the original OpenGL leak is not claimed fixed.
- CI explicitly retains LSan and adds three E2EE repetitions before the full suite.
  No suppression, skipped test or timeout increase; interactive defaults unchanged.
- Executed local ASan/UBSan suites: 9/9 with system SDL 2.32.74 and 9/9 with
  source-built/instrumented SDL 2.30.0; three GUI cases repeated three times in
  each build PASS. SDL 2.30 owned allocations return to zero over both cycles.
  System SDL disables its allocation counter (-1), handled as unavailable.
- macOS explicitly rejects detect_leaks=1. No local Linux/VM/container; corrected
  Ubuntu LSan execution and exact offscreen driver ownership remain pending.
  Local SDL 2.30 uses DFSG sources with Metal disabled, not Ubuntu's binary stack.
- Updated root/simulator READMEs, architecture/status/build docs, diagnosis and
  saved allocation evidence. No firmware/relay/protocol/persistence/asset changes,
  build artifacts or credentials tracked. No commit/push/workflow execution.

## 2026-12-09 — Correct simulator SDL/LVGL shutdown order

- Components: simulator main/lifecycle helper, simulator CMake, focused lifecycle
  test, Python child-exit diagnostics and related project/build/simulator docs.
- Root defect: LVGL 9.4's deinit-triggered SDL display callback quit SDL before
  destroying texture/renderer/window handles. Delete LVGL inputs/displays while
  SDL is alive, then stop SDL/event timer, then deinitialize LVGL. Worker join,
  storage/transport shutdown and signal/window-close semantics are preserved.
- Compared main d8b78c9 with refactor HEAD 96c265b: main/controller/test/config
  sources identical before correction, same LVGL pin; new CI exposed the old bug.
  Inspected Ubuntu normal/ASan job results, including the T0 invalid-PC ASan SEGV
  after HEALTH. Linux ASan did not return a symbolized graphics-library stack.
- Real SDL/LVGL lifecycle test: two windows/inputs, object deletion and two
  initialization cycles. Old order fails invalid_order=1; corrected order passes.
  Local LLDB confirms lv_deinit -> release_disp_cb -> SDL quit, followed by
  release_disp_cb:537 -> SDL_DestroyTexture. No vendor patch or graphics change.
- Executed: three GUI E2EE cases repeated three times per normal/sanitized build;
  full simulator suite 8/8 normal + 8/8 ASan/UBSan PASS. Focused controller
  integration passes with TSan (five Python cases), no reported races. All build
  artifacts/fixture credentials remain temporary and outside the repository.
- Python stop failures now include child logs; no timeout increase, disabled
  tests or ignored crash status. Local Linux/VM/container unavailable; corrected
  Ubuntu execution remains pending.
- No E2EE protocol/message/persistence, shared GUI/assets, firmware, relay or
  partition changes. No commit/push or hosted workflow execution initiated.

## 2026-12-09 — Build-foundation refactoring, milestone 1

- Components: root/simulator/S3-host CMake, IDF persistence source declaration,
  shared CMake modules, profile helper, GitHub Actions and related build/status docs.
- Defined `mac_simulator`, `c6_lab`, `c6_mtls_lab`, `s3_graphics`; `s3_device`
  fails explicitly as unavailable. Existing projects/defaults are reused, with
  build-local sdkconfig, optional external local overlays and external mTLS builds.
- Centralized host Mbed TLS and LVGL archive pins and the five portable persistence
  sources. Kept desktop/S3 LVGL configs, pipelines, platform targets and IDF
  dependencies separate. No runtime, public API, wire/storage format, GUI, assets,
  swipe timing, partition or directory-layout change; no legacy removal.
- CI retains GCC/Clang/core sanitizers, enables asynchronous Noise interop,
  executes all simulator tests plus C6/SDL and mTLS probes on Ubuntu normal/
  sanitized and macOS normal. Adds executable S3-host normal/sanitized and Noise
  jobs; empty CTest selections fail. No unvalidated IDF hosted bootstrap added.
- Baseline executed: root 19/19, optional Noise interop 1/1, simulator 7/7,
  S3 host 2/2. Socket-denied sandbox attempts passed on authorized reruns.
- Final local execution: root 21/21 normal + 21/21 ASan/UBSan including C6/SDL
  and Noise; simulator 7/7 normal (isolated rerun) + 7/7 sanitized; S3 host 2/2
  in both variants; standalone Noise 1/1. No sanitizer diagnostics. One normal
  GUI smoke failed heartbeat under heavy concurrent compilation, then the whole
  isolated suite passed without changes. This timing sensitivity remains recorded.
- IDF 5.5.6: C6 lab, C6 mTLS and S3 builds/partition fit pass. mTLS used external
  disposable credentials and synthetic nonempty settings, with actual network/
  mailbox/TLS symbols verified in ELF. Empty-config optimized build was not
  accepted as full-runtime evidence. Partition binaries and generated host asset
  sources match previous/baseline outputs; compiled source multisets unchanged.
- Profile routing/validation cases and workflow YAML parsing executed; hosted CI,
  Linux jobs and device tests were not run. No flash, serial operation, commit/push.
- Build commands, complete results and open CI/hardware work:
  [build profiles](build-profiles.md). Updated root, simulator, firmware/components,
  S3 and mTLS guides, architecture and project status. Protocol/security/deployment
  documents otherwise retain their existing implementation-specific content.

## 2026-12-09 — Internal SRAM draw-buffer experiment

- Components: isolated S3 startup/display policy, CMake configuration, host GUI
  and buffer-policy tests, heap telemetry and related project/demo docs.
- Added default-ON `FALAFEL_INTERNAL_DRAW_BUFFERS` and a built OFF PSRAM control.
  Public BSP/adapter startup preserves panel/touch settings and adapter ownership;
  two 480×50 RGB565 buffers require 96,000 raw internal bytes in SRAM mode.
- Before LVGL starts, audit both actual buffers for geometry, alignment, distinct
  nonoverlapping storage and first/last-byte memory capabilities. Reject mismatch
  without silent fallback. The audit reads pinned LVGL 9.4 private descriptors;
  review on upgrade. Failed startup requires reset; BSP handles may persist.
- Preserved large-v4 layout, 72 native RGB565/LZ4 sprites, all 24 steps, rear-pose
  personality changes and one-frame cache. Added internal heap minimum/largest
  block telemetry for the physical comparison.
- Verification executed: normal host CTests 2/2 PASS; ASan/UBSan 2/2 PASS, no
  sanitizer diagnostics. Tests cover buffer admission/rejection and panel rounding,
  native pixel hashes, six 24-step turns and layout/input/backpressure behavior.
  Three rendered captures are byte-identical to large-v4. Host memory predicates
  are modeled; actual ESP32 allocation/IRQ/DMA are not exercised by these tests.
- Both S3 builds/size checks PASS: 2,267,648-byte app, 14,444,032 bytes free in the
  unchanged partition. Compile definitions/boot markers, sprite preservation and
  graphics-only ELF symbols checked. No measured v5 speed gain: both variants
  await manual hardware testing against large-v4's supplied 778–802 ms evidence.
- Updated root/demo/simulator READMEs, architecture, project status and this log.
  No automatic flash, serial monitor, commit/push or C6/relay/crypto changes.

## 2026-12-07 — Record large-v4 physical timing evidence

- Preserve the user's boot/run excerpt in the device demo evidence directory.
  Six ROTATION samples validate large-v4 at 778–802 ms (mean 790.3 ms), every
  sample with 24 frame steps, 105 flushes and under_1s=yes. Render time 761–784 ms,
  explicit flush waits 0–3 ms. This is release-to-render submission, not an
  independent final-DMA/scanout measurement.
- Boot identifies 8 MiB PSRAM, QIO, CST9220 chip 0x9220 and 480×480 touch.
  Internal heap drops transiently during warmup, then recovers; final four heap
  snapshots over 30 s are identical (293,275 B internal, 8,117,216 B PSRAM,
  7,995,392 B largest PSRAM block, 8,124,368 B minimum total). No long-run leak
  freedom or endurance claim follows from this short sample.
- Checked warning origins in installed IDF/BSP sources: external CO5300 init
  list, I2C internal-pull-up-disabled advisory, and disabled LVGL gesture engine
  while shared Home uses pointer-based swipes. No driver/config change needed
  on the evidence provided; external pull-ups are not electrically verified.
- Verification: parsed/asserted all six rotations and stable final four heap
  records; documentation consistency/links and git diff --check pass. This is
  an evidence/documentation update; no code change or firmware test/build rerun.
  Updated demo/root/simulator guides, architecture, project status and changelog.
  No agent hardware access, flash, commit/push, C6/relay/crypto changes.
- Remaining: visual/readability/all-outfit approval, final scanout, cold-start,
  peak stack/heap and extended stability acceptance. Next: finish those checks
  on the already running firmware; no further flash is required for these logs.

## 2026-12-07 — Larger S3 character and readable controls

- User accepts opaque-v3 and supplies nine 527–543 ms traces, all with 24 steps
  and 80 flushes. Preserve the supplied evidence; three identical heap samples
  show no drift in that short window, not endurance or final-scanout proof.
- User selected +30–35%. Implement ~30% larger character (428px logical stage
  vs 329), personality text 16→24px, envelope 44×40→56×48 with 22px symbol and
  dots 5→7px. Rebalance stage/envelope/title/dots with space for the chef hat,
  taxi and pencil. Keep palette/type family and all animation semantics.
- Add `main/graphics_layout.h` shared by C placement and Python resampling, with
  build dependencies/generated guards. Native 288×293 opaque RGB565/LZ4 crop at
  (70,43), 192 KiB one-frame cache; no runtime scale/alpha/circular layers.
  Changes are confined to the device demo; simulator/shared behavior is unchanged.
- Verification: actual S3 compile/size PASS, 2,262,832-byte image with 14,448,848
  bytes free; sprite payload 1,571,726 bytes and decoded frame 168,768 bytes.
  Partition is unchanged. Normal/ASan+UBSan host tests 1/1 each PASS for all 72
  decoder hashes, six 24-frame turns, rear swap/bounds/busy policy, instrumentation
  (including emulated slow flush), crop/scale, actual font/control sizes, every
  crop/control/title/dot inside the circle and conservative nonoverlap gaps.
  Host turns use 24 decodes, zero temporary layers, 105 flushes/~4.23 MB payload
  (increased from ~2.55 MB). No S3 speed prediction is reported as measured.
- Inspected real-render captures of all outfits and a before/after comparison.
  ELF links fonts 22/24 and graphics/LZ4, without radio/TLS/Falafel crypto/mailbox/
  relay symbols. No sanitizer diagnostics; existing host duplicate-library warning
  remains. `git diff --check` passes. Demo/root/simulator guides, architecture,
  project status and changelog updated after verification.
- New build `build/s3-graphics-large`, boot marker `large-v4`; accepted small
  binary retained as `build/s3-graphics-opaque-v3-baseline.bin`. No C6/relay/crypto
  changes or agent flash/commit/push. Larger layout physical fit, readability and
  retained sub-second speed are pending. Next: manual app update and fresh logs.

## 2026-12-07 — Opaque S3 sprites and sub-second acceptance diagnostics

- User reports alpha/LZ4 still takes a few seconds and requests <1 s while keeping
  24 frames. Instrumented baseline has 151 temporary layer opens/turn, 126 flushes
  and 5,415,570 transferred bytes despite only 24 sprite decodes.
- Demo tooling now composites original alpha onto the actual shared flat theme
  color at build time, then RGB565/LZ4 encodes one common 223×228 crop at (53,31)
  in the same 329px stage. Scale, body placement and all 72 poses are preserved.
  Theme dependency/guard prevents stale background rectangles. Source PNGs stay
  unchanged; the S3 adapter alone overrides default image fit/position.
- Disable software circular clipping on this fixed-layout device demo, removing
  temporary ARGB layers and runtime alpha blending. Reduce cache to 128 KiB,
  one decoded 101,688-byte frame. No driver/bus clock change or frame skipping.
- Add optional demo observer and per-swipe serial `ROTATION` diagnostics with
  release-to-render time, frame steps, render time, flush-wait time and flushes.
  `under_1s` describes software render submission; final DMA/scanout is excluded.
- Verification: actual S3 build/size PASS, 1,712,000-byte app with 14,999,680 bytes
  free and byte-identical partition table. Sprite payload 1,075,458 bytes.
  Normal/ASan+UBSan host tests 1/1 each PASS: all 72 C-decoder hashes/background
  pixels, crop offsets/native scale, six complete turns with correct rear outfit
  switch/bounds/busy policy, exactly 24 sprite decodes/turn, zero temporary layer
  opens, one-frame cache and ~2.55 MB/80 flushes per turn. Timing test reports
  280 ms with no virtual delay and 1,725 ms with emulated 20 ms flush stalls,
  retaining all 24 steps; these are instrumentation tests, not S3 timings.
- Inspected actual renderer captures for all outfits and compared them with alpha
  captures: placement retained, only small expected color-rounding differences.
  ELF has graphics/LZ4/observer symbols and no radio/TLS/Falafel crypto/mailbox/
  relay/controller symbols. `git diff --check` passes; duplicate-library host
  warnings remain, no sanitizer diagnostics.
- Updated demo/root/simulator guides, architecture, project status and changelog.
  No C6/relay/crypto changes or agent flash/commit/push. New build is
  `build/s3-graphics-opaque`; prior alpha binary preserved in ignored build output.
  Actual <1 s visible completion, heap/stack and panel acceptance remain pending.
  Next: app-only manual update, verify opaque-v3 marker and collect ROTATION logs.

## 2026-12-07 — Fix S3 swipe rendering bottleneck (hardware retest pending)

- User reports initial physical S3 turns take about 20 seconds. Instrumented
  host reproduction found 151 PNG opens per 24-frame turn with cache disabled
  and 50-line partial buffers; the initial software-only checks missed this cost.
- Added demo-local, pinned Pillow/LZ4 asset tooling. All 72 original PNGs remain
  unchanged; one common Lanczos resize produces 329px RGB565 plus 8-bit alpha,
  compressed as LVGL-native LZ4. Native scale=256 removes runtime scaling.
- Retain one decoded frame with a 384 KiB cache across partial draws; decoded
  frames are 324,723 bytes each, with transient replacement memory additional.
  LodePNG is disabled in this demo. Fresh build/config paths avoid stale PNG
  settings; a compile guard rejects incompatible decoder/color configurations.
- Sprites shrink from 8,125,811 to 1,383,640 bytes. S3 image is 2,019,520 bytes,
  with 14,692,160 bytes free in the unchanged partition. Existing installed demo
  can use app-only flash. The slow baseline binary remains in ignored build output.
- Verification: actual S3 build/size/partition checks PASS; normal and ASan/UBSan
  host CTest 1/1 each PASS, including actual LVGL C LZ4 decode/hash checks of all
  72 frames, rendered 24-frame order/rear outfit swap, pointer/busy/bounds, native
  scale and exactly 24 sprite decodes/turn with bounded cache. Rebuilt simulator
  GUI regressions pass 4/4 normal. Visually inspected real renderer captures for
  all three outfits. No sanitizer diagnostics; host
  duplicate-library warnings persist. ELF contains LZ4 and no LodePNG or network/
  Falafel crypto/mailbox/relay/controller symbols. `git diff --check` passes.
- Updated demo/root/simulator guides, architecture, project status and changelog.
  Shared Home has only an asset-policy comment correction; behavior is unchanged.
  No C6/relay/crypto changes or agent flash/commit/push. The optimized build is
  not physically tested: next update it manually and measure timing/heap/stack.

## 2026-12-07 — Waveshare ESP32-S3 graphics demo (software verified)

- Identified the purchased ESP32-S3-Touch-AMOLED-2.16 from the user's link/model
  confirmation, manufacturer pinout and official LVGL example. Added isolated
  `experiments/esp32s3-graphics` with IDF 5.5.6, LVGL 9.4.0, BSP 2.0.1 and locked
  transitive components. Added Xtensa tools to the existing isolated environment.
- Reused unchanged shared Home/theme and 72 original sprites. Graphics-only
  bootstrap excludes message cache/keyboard/menu/workers; the envelope is inert.
  CO5300/touch use vendor drivers and orientation, with no custom GPIO guesses.
  Use the adapter error-code lock API to avoid the BSP boolean conversion issue.
- Configured RGB565 partial PSRAM buffers, libc/PSRAM allocation, one draw unit,
  zero decoded cache and flash-resident compressed assets. Dedicated 16 MiB
  single-app layout fits the 8,790,000-byte image with 7,921,680 bytes free.
  Original PNGs total 8,125,811 bytes; no verified optimized pipeline was present.
- Preserved left/right directions, full 24-frame sequences, rear-frame-12 outfit
  switch, retained pose, bounds and busy/vertical gesture behavior.
- Verification: actual S3 build and size/partition checks PASS; new RGB565
  partial-render/pointer host CTest 1/1 normal + 1/1 ASan/UBSan PASS; existing GUI
  CTests 4/4 normal + 4/4 sanitized PASS. All 72 PNG CRC/header/scanline sizes
  checked, converter executed. ELF inspection confirms graphics/driver symbols
  and excludes Wi-Fi/TLS/Falafel crypto/mailbox/relay/controller symbols.
  No sanitizer diagnostics; existing host linker/sysroot warnings remain.
- Reviewed documentation and updated root/simulator guides, architecture,
  embedded-storage toolchain note, project status, changelog and new demo guide.
  `git diff --check` passes. No C6 firmware, relay or crypto source modifications;
  no flash, serial operation, commit or push. Physical display/touch, PMU boot,
  280 ms timing and runtime memory/stack acceptance remain pending. Next:
  record PCB revision/port and perform the documented manual hardware checks.

## 2026-11-16 — Physical menu-button simulation

- Removed the Home touch Menu control. Shared GUI adds the GUI-task-only
  `falafel_gui_menu_button_pressed()` hook: one debounced physical press opens
  Menu from any page, idempotently, including during rotation. Internal menu
  choices, back controls and envelope remain touch-operated.
- Added SDL F2 adapter and window-title shortcut. An event watch latches atomic
  input without calling LVGL; main-loop delivery suppresses held/repeat events,
  ignores other windows and resets on focus loss. No GPIO assumptions or
  firmware driver: S3 board/button wiring and GUI integration remain pending.
- Expanded real SDL navigation tests at 320/466/480px for absent Home Menu, F2
  press/repeat/held/window/focus behavior and access during rotation/from Settings.
  Existing routes, unread/callback/pose and 100-cycle checks remain.
- Verification: normal and ASan/UBSan builds compile; full simulator suites
  7/7 each pass, including encrypted history/controller/E2EE regressions. Normal
  navigation passes three consecutive runs per size. No sanitizer diagnostics;
  existing vendor CMake/link warnings persist. `git diff --check` passes.
- Reviewed documentation; updated root/simulator/firmware guides, architecture,
  project status and changelog. No hardware run, firmware GUI build or commit.
  Next: board/pin selection and debounced GPIO delivery on the S3 LVGL task.

## 2026-11-16 — Main menu and circular navigation

- Added shared `falafel_navigation.c` page/button/back/entry components and typed
  GUI-local routes. Home now opens Menu → Messaggi/Giochi/Impostazioni; back
  returns to the originating Home/Menu route. Existing message history/preset
  stays functional, while games/settings have explicit unavailable copy.
  The legacy unexposed composer returns to Messages.
- Retained exact palette, Montserrat fonts, assets, three personalities and
  rotation timing/pose/outfit rules. Home Menu clicks obey swipe consumption;
  personality APIs/pointer handling reject hidden-Home input. Existing SDL
  visibility/busy/inertia handling remains unchanged. Message-open callbacks
  run once after the route is visible; entering Menu does not clear unread.
- Circular content uses the smaller display dimension; new shared pages use
  relative geometry. Reference Home framing is retained at 466px and the common
  stage scales for prototypes, with envelope bottom anchored above the chef hat.
  Message geometry adapts without changing worker/storage/protocol behavior.
- Simulator adds `--display-size 320..800`, GUI-only `--ui-navigation-test`, and
  three real SDL navigation CTests (320/466/480). They cover entries/back paths,
  unread/callback/pose preservation, hidden-Home input, swipe over Menu, complete
  hit-target containment within the circle, and 100 repeated route cycles.
- Verification: normal and ASan/UBSan builds pass; complete simulator suites
  7/7 each; navigation repeated three times/size/build passes; sanitized host
  C6/simulator and relay mTLS regression tests 2/2 pass. Existing 24-frame rotation
  checks remain enabled. Inspected snapshots at reference and smaller sizes.
  `git diff --check` passes. Existing vendor CMake deprecation/duplicate-library
  warnings remain; no sanitizer diagnostics.
- Reviewed project documentation; updated root/simulator guides, architecture,
  PROJECT_STATUS and changelog. No firmware, E2EE/TLS/relay, identity or asset
  modifications, commit, push or hardware operations. Next: real games/settings
  content; final display touch targets and S3 memory/performance remain unverified.

## 2026-11-16 — mTLS test portability and synchronization

- Modified `test/test_relay_tls.py` and root CMake/CTest registration. Resolve the
  real C probe via `--probe`, compatible positional path, `FALAFEL_TLS_PROBE`, or
  `build/tests/tls_client_probe`; validate executable availability before tests
  and retain unittest options/selectors. Missing probes fail with build guidance.
- Reproduced the standalone macOS/Python 3.14.6 one failure/four errors caused by
  `PROBE=None`. The pending-slot test raced server consumption of HELLO2 after
  client-side TLS completion; wait for durable frame publication instead of a
  fixed sleep, then verify replay and bidirectional routing. Do not retry rejected
  connections or raise handshake timeouts to hide the race.
- Read plaintext rejection through EOF/reset. Permit only a complete fatal TLS
  alert, reject other bytes/partial records/open connections, and check no cache
  creation followed by healthy authenticated routing. Add a malformed-handshake
  fixture to cover the alert path across OpenSSL behaviors.
- Verification: both host builds compile; normal CTest 19/19 and ASan/UBSan CTest
  20/20 pass, including configured C6/simulator integration. Ten consecutive
  17-case mTLS suite runs pass in each build, with no sanitizer reports. Probe default,
  explicit, positional, environment, missing and non-executable cases pass.
  Python compilation and `git diff --check` pass; added-diff key/token scan finds
  no private keys or common credential signatures. Ubuntu/Python 3.14 CI still
  needs execution; no Ubuntu run or physical mTLS acceptance is claimed.
- Architectural decision: correct test assumptions; retain production certificate
  verification, pending/total limits and all mTLS protections without changes.
  No GUI, sprites, firmware or E2EE identity changes, commit or push.
- Reviewed project documentation and updated root/relay guides, `docs/mtls.md`,
  this changelog and PROJECT_STATUS. Existing architecture/protocol diagrams and
  hardware roadmap remain applicable.

## 2026-11-16 — Outfit switching at the rear pose

- Integrated the 72 supplied PNGs at
  `simulator/assets/falafel_sprites/falafel_sprites/{taxi,cuoco,promemoria}/frame_00..23.png`.
  Simulator CMake and `tools/embed_simulator_asset.py` now embed a personality ×
  angle descriptor table, reading actual common RGBA8 canvas dimensions instead
  of requiring 466px. Old still/rotation PNGs remain in the repository but are
  not linked. Compressed data totals 8,125,811 bytes (7.75 MiB); one decoded frame,
  disabled decoded cache and the existing 8 MiB LVGL heap remain unchanged.
- `shared/gui/falafel_home.c` reuses the 24-step timer: starts in the current
  outfit, swaps at rear frame 12 without changing angle, then commits application
  personality and one callback only at completion. A displayed-outfit latch
  survives index wraparound. Remote cancellation keeps the angle and restores
  the remote outfit, including unchanged remote selections after the rear swap.
  Left -1/right +1, bounded order, 280 ms target and busy-swipe policy are retained.
- All outfits use the same scale and 320px stage, lowered 28px so the chef hat
  clears the existing envelope and the Taxi car clears the label. Palette,
  source PNGs and body proportions are preserved. Final circular hardware model
  and resolution remain undecided; no firmware/relay/E2EE/mTLS modifications.
- Extended SDL/LVGL smoke to check actual drawn outfit/angle before and after
  the rear pose, unchanged application state during playback, all four adjacent
  transitions, consecutive turns, round trips and cancellation/resumption.
  Eleven committed transitions are checked, retaining busy/held/inertial input,
  message availability, callback counts, timing and heartbeat assertions.
- Verification: normal and ASan/UBSan builds pass; all four tests in each simulator
  suite pass (GUI smoke, encrypted history, controller and SDL E2EE integration).
  Final normal integration tests initially failed because the sandbox denied
  localhost socket bind; both passed on the authorized rerun. No sanitizer reports.
  Final normal timed turns 280–281 ms; sanitized visible turns ~0.53–0.60 s.
  GUI heartbeat maxima 24/44 ms; LVGL heap peak 3,936,064 bytes. Checked alpha
  bounds of all 72 PNGs and inspected contact sheets/rendered framing. Synthetic
  20 × 30 canvases embed successfully; mixed canvas dimensions are rejected.
  `git diff --check` passes. Updated root/simulator guides, architecture and
  PROJECT_STATUS. No commit, device flash or server actions.
- Next: manual trackpad review, then target-specific framing/performance/memory
  checks once circular display hardware is selected.


## 2026-11-13 — 280 ms rotation with all 24 frames

- Added the 280 ms duration constant in `falafel_gui_internal.h`; updated
  `falafel_home.c` to schedule 24 absolute deadlines at 11/12 ms intervals.
  Wait for each visible frame's draw before advancing; never catch up by
  skipping. Navigation, left -1/right +1, current pose, cancellation and the
  existing busy-gesture policy are unchanged.
- Set simulator refresh to 5 ms and compile LVGL with `-O2` on Clang/GCC, retaining
  symbols/assertions/sanitizers. Timer reduction alone still took ~800 ms with
  the unoptimized renderer; optimization is needed for the actual target.
  No asset regeneration, dependency, decoded-frame cache or extra image buffers.
  Application/transport flags and firmware/relay/E2EE/TLS/storage are unchanged.
- Updated duration-dependent smoke phases, including early busy checks and
  held/inertial gestures. Retain all 24 actual draw/order and callback/pose
  assertions. Added direct full-turn measurements and normal timing bounds;
  sanitizer builds retain liveness/memory checks without release-speed claims.
- Builds and complete simulator suites PASS: 4/4 normal, 4/4 ASan/UBSan.
  Normal full turns measured 280–281 ms; final snapshot run 280/280/280 ms.
  Instrumented visible turns ~0.55–0.60 s. Heartbeat maxima 24/89 ms, LVGL heap
  ~3.75 MiB. Initial/round-trip pixels match each other and the pre-optimization
  GUI snapshot. `git diff --check` PASS. Updated root/simulator guides,
  architecture and PROJECT_STATUS. No commit, device or server actions.
- Next: manual visual review with the existing simulator launch command;
  slower hardware/display paths may extend playback to retain all frames.


## 2026-11-13 — Reverse animation direction, preserve personality navigation

- Changed only the animation signs in `falafel_home.c`: left/next uses -1,
  right/previous +1 modulo 24. Personality destinations, frame state, timer,
  cancellation and busy-swipe handling are unchanged.
- Inverted the rendered-frame expectations in `ui_smoke.c`, including flipped
  wheel and nonzero-pose resumption; updated the public GUI comment and current
  simulator/architecture/status documentation. The earlier entry below records
  the original mapping, superseded by this inversion.
- Normal and ASan/UBSan simulator builds PASS; circular_gui_smoke 1/1 PASS in
  each configuration (14.85 s / 28.38 s). Existing assertions still verify one
  personality callback, retained pose, round trip, repeated/held swipes and tails.
  `git diff --check` PASS. No assets, input policy, E2EE, TLS, firmware or relay
  changes, no commit. Next: manual visual review with the existing launch command.


## 2026-11-13 — Bidirectional Falafel GUI rotation

- Fixed `shared/gui/falafel_home.c`: next/left advances the existing 24 PNG
  descriptors; previous/right traverses them backwards, modulo 24. One LVGL
  timer performs a full cycle and commits one selection/callback. Retain the
  frame on completion/cancellation and start subsequent turns there; no forced
  frame-zero/static restore. Added a GUI busy-state query for input adapters.
- Updated `simulator/src/trackpad_navigation.c`: busy/subthreshold bursts and
  inertial tails remain consumed until the 220 ms quiet boundary. Publish busy/
  visibility atomically from the GUI thread, keeping LVGL object access out of
  the SDL watch. Existing pointer press-time lock also covers held drags.
- Expanded `ui_smoke.c` to verify actual opposite draw order, nine completions,
  left/right return, repeated busy swipes, press held past completion, flipped
  wheel, inertial tail, nonzero-pose cancellation/resume and single callbacks.
  The direction-order assertion fails on the original code. CTest uses SDL dummy
  to isolate automation from physical input; visible direct launch is documented.
- Normal simulator suite 4/4 PASS; all four ASan/UBSan checks PASS after GUI retry.
  Instrumented PNG decoding exceeded the old 200 ms heartbeat budget without
  sanitizer findings; CMake sanitizer builds use a test-only 600 ms budget,
  normal stays 200 ms. Normal smoke repeated three times PASS (89/70/74 ms
  maximum gaps); sanitizer smoke PASS (260 ms). Peak LVGL heap remains ~3.75 MiB.
  Initial/left-right return snapshots have identical pixels; normal/reverse
  images inspected and native macOS startup exercised. Local host C6/simulator
  E2EE and relay mTLS regression entries 2/2 PASS. `git diff --check` PASS.
- Updated root/simulator guides, architecture and PROJECT_STATUS. Assets, GUI
  styling, personality set/order, firmware, relay, crypto/TLS and persisted data
  are unchanged. No real-store access/provisioning, flash, deployment or commit.
  Physical trackpad/momentum and S3 rendering performance remain manual work.


## 2026-11-12 — Optional mTLS for relay, C6 and simulator

- Added standard-library SSLContext/CERT_REQUIRED relay mode with nonblocking
  selector handshake/I/O, TLS >=1.2, leaf SHA-256 fingerprint authorization of
  routing IDs, combined TLS/HELLO deadlines, connection bounds and SSL pending
  record draining. Invalid certificates/ID claims cannot evict the existing
  owner; valid same-ID reset replacement remains supported. No TCP downgrade.
- Added shared Mbed TLS client verifier/I/O and integrated it below existing
  C6 and simulator stream framing. C6 uses explicit external PEM app embedding,
  private off-repository builds, CA/name/date checks and trusted-LAN SNTP;
  no NVS/partition or E2EE identity/protocol/receipt changes. The TLS overlay
  selects size optimization/client-only TLS and disables mailbox creation.
- Added external-only P-256 CA/server/C6/Mac PKI generator, server SANs,
  clientAuth/serverAuth separation, private output permissions, overwrite refusal
  and ignore guards. Simulator accepts external PEM/name options and rejects
  partial/empty settings without falling back. GUI rendering is unchanged.
- Verification: normal/sanitized host 20/20 each, normal/sanitized simulator 4/4
  each PASS; 17-case TLS suite passes, including actual C verifier rejection
  cases. C6/SDL integration runs both TCP and genuine bidirectional E2EE over
  mTLS with partial I/O, disconnect/reopen and unchanged deduplication. Relevant
  tests rerun after final CLI/validation changes. C6 IDF 5.5.6 TCP build PASS;
  optimized mTLS image 877,600 B, app margin 105,440 B; static DIRAM used
  158,640 B, not runtime heap. No sanitizer instrumentation of Python.
- Updated guides/status/protocol/architecture and added `docs/mtls.md` with exact
  separate LXC 100 sidecar staging, SSH forwarding, manual app-only hardware
  trial, backups/rollback and residual risks. Existing TCP/E2EE/reset milestone
  is user-confirmed. No server access/deployment, systemd/firewall/router edits,
  hardware flash, real credential import, existing-store modifications or commits.
- Physical mTLS, heap/stack/time validation, protected keys, production
  enrollment, automated renewal/revocation and NVS power-cut/GC remain pending.


## 2026-11-11 — Relay reconnect after C6 hardware reset

- Fixed `relay/falafel_relay.py`: validated same-ID/peer/version registration
  closes the old transport before taking ownership. Lost FIN/RST no longer
  causes permanent duplicate-ID rejection. Existing cleanup/event guards retain
  the new owner. No protocol, E2EE, identity or persistence-format changes.
- Added five real-TCP regression cases in `test/test_relay.py`; updated the
  existing firmware TCP adapter integration expectation in
  `test/test_embedded_relay_tcp.py`. Lost-FIN test fails before the fix.
  Tests also cover FIN/RST, repeated reconnects, partial replay, invalid/version
  mismatch registration and unchanged persisted cache. Firmware cleanup audited;
  no firmware modification or new firmware build required.
- Host normal/sanitized builds pass. All 19 CTest checks per configuration pass
  after new test synchronization corrections; relay suite (15 cases) repeated
  five times per configuration passes. Sanitizers cover C adapters, not Python.
- User reports real bidirectional C6/Proxmox/Mac E2EE success. Updated root,
  firmware and relay guides, C6 lab guide, protocol, architecture and project
  status; supplied manual LXC 100 deployment/rollback. No server access, deployment,
  physical RESET/EN acceptance, identity/store changes or commits in this session.


## 2026-11-08 — C6 E2EE lab runtime (hardware acceptance pending)

- Firmware lab worker reuses unchanged mailbox/link/provider/NVS as sole delivery
  authority; adds strict bounded v2 stream parsing, partial writes, retry/reconnect,
  provisioned identity, one preset/store and persistent incoming consumption.
  Only an authenticated receipt plus successful durable commit emits delivery.
  No Message Manager, mTLS, embedded GUI, relay or wire-format changes.
- Added external-only identity NVS image preparer; binding/checksum and routing
  IDs, no keys in source/arguments/logs. Initial image flashing replaces the lab
  data partition; no flash or automatic erase performed. Eight lifetime IDs per
  direction intentionally retained; full history/retirement is not ported.
- Verification: host normal and ASan/UBSan 19/19 each PASS. New core tests include
  forged/duplicate receipts, injected NVS failure before completion, reopen/exact
  ciphertext, reverse DATA, FULL and wrong identity. Real local relay + SDL test
  runs actual C6 lab/stream sources with NVS model, 3-byte I/O, upload interruption,
  reconnect/reopen and one UI receive/delivery. Temporary-only provisioner tests
  check private NVS image, checksum, unchanged input and overwrite refusal.
- Fresh IDF 5.5.6 C6 build PASS: 902,000-byte binary, 81,040-byte app margin;
  286,742-byte unallocated static DIRAM, not measured runtime heap. Runtime logs
  heap/minimum/largest block/stack. RF-disabled diagnostic unchanged.
- Proxmox addresses supplied, direct TCP not reachable in Mac probes; proposed
  LAN host socket proxy documented, never installed. No firewall/router changes,
  existing simulator data changes, real credentials, USB, flash or physical E2EE.
  The required C6 -> Proxmox -> Mac milestone remains NOT COMPLETE.
- Updated firmware/root/component guides, protocol/design/persistence cross-links,
  architecture/status and exact provisioning/build/flash/monitor/acceptance guide.

## 2026-11-06 — C6 Wi-Fi/TCP registration preparation

- Components: firmware main, new Kconfig and Wi-Fi/TCP modules, root CMake and
  host transport probe/tests. Documentation: root/firmware/component READMEs,
  architecture, embedded storage, project status and new C6 transport guide.
- Reproduced desktop encrypted v2 exchange through the unchanged Python relay.
  Added optional WPA2 Wi-Fi, DHCP, FreeRTOS socket ownership, bounded five-second
  connect/HELLO2 deadline, partial writes and retry after disconnect. Network is
  disabled by default; local sdkconfig holds configuration, never source defaults.
- Missing application storage no longer exits before optional networking. Standard
  Wi-Fi NVS stays separate from falafel_data, uses RAM credential configuration
  and is never automatically erased. No embedded identity/provisioning, mailbox
  messaging, DATA, receipt or crypto runtime added. Received bytes are discarded
  without ACK; HELLO2 write is explicitly not confirmed relay acceptance.
- Relay, event-v1/v2 formats and RF-disabled crypto diagnostic remain unchanged.
  Proxmox endpoint was not available; no remote compatibility/reachability claim.
  Tests ran temporary loopback relays only, with no Internet exposure.
- Verification: host/simulator builds PASS; baseline host 16/16, then host 17/17
  normal and 17/17 ASan/UBSan including three new adapter test cases; simulator
  4/4 PASS (real encrypted endpoint/receipt/history integration). Fresh C6 IDF
  5.5.6 builds PASS: network off 189,472 B; on 882,640 B, app partition 983,040 B.
  Enabled image leaves 100,400 B; revisit capacity before adding messaging.
  IDF initially hit sandbox sysctl restrictions; approved outside-sandbox reruns
  succeeded. No real credentials, hardware/flash, commits or remote changes.
- Hardware Wi-Fi/reconnect and Proxmox remain NOT TESTED. Next: select/validate
  LAN relay and run configured C6 transport, then separately implement temporary
  paired identity/mailbox/link for the first encrypted DATA and authenticated ACK.

## 2026-11-03 — CI encrypted retry comparison and C11 history portability

- Changed only `test/test_mail_link.py`, `test/test_history.c` and relevant test
  documentation/status. Existing relay-fix working-tree changes were preserved.
- `envelopes()` reads saved ciphertext; it does not generate random ciphertext.
  The failed CI comparison incorrectly required relay arrival order to match
  mailbox slot order, which round-robin retry after a partial disconnect need
  not preserve. Snapshot ciphertext before networking, compare exact frames by
  ID with multiplicity checks, inspect complete/partial proxy upload attempts,
  and require unchanged mailbox envelopes through restart/duplicate receipts.
- Replace nonstandard `memmem` with a bounded binary `memcmp` scan over every
  valid offset. Keep the same sensitive marker and plaintext-absence assertion;
  no feature-macro workaround or protocol/crypto/framing/persistence change.
- Local Apple Clang 21: host Debug ASan/UBSan CTest 17/17 (including Noise interop)
  and simulator Debug CTest 4/4 with SDL dummy video PASS. Direct E2EE suite
  5/5 PASS; CTest E2EE repeated three times PASS. Fresh history build with
  ASan/UBSan across test/runtime/Mbed TLS: 1/1 PASS. C11 `-pedantic -Wall
  -Wextra -Werror -Werror=implicit-function-declaration` syntax check, Python
  compile and `git diff --check` PASS. The original targeted test passed once
  locally; the Linux CI failure was not reproduced on this macOS scheduler.
- GNU GCC and a Linux/container runtime are not installed; `/usr/bin/gcc` is
  Apple Clang. GCC/Linux CI rerun remains pending, not claimed PASS. Socket
  tests ran with approval outside the sandbox using disposable temporary fixture
  identities; no hardware, permanent identity, dependencies, commit or push.

## 2026-11-03 — Relay P1 incremental replay and backpressure

- Components: `relay/falafel_relay.py`, `test/test_relay.py`, relay/protocol and
  relevant architecture, status, persistence, simulator and main documentation.
- Fixed registration replay disconnecting recipients at 226 maximum v2 DATA
  frames (65,540 framed bytes versus the 65,536-byte output limit). Ordered,
  coalesced per-client keys defer cached deliveries until complete frames fit;
  successful partial writes refill output. Live cached delivery shares this path.
  Reconnect rebuilds from durable state; retired legacy records are skipped.
- No protocol, ACK, JSON format, crypto, firmware or cache-retention/GC change.
  Direct transient legacy ACK overflow retains its prior disconnect policy.
- Red/green verification: deterministic socket-pair and real TCP slow-reader
  226-frame tests both failed on the original relay, then passed. Full relay
  suite: 10/10 PASS (six existing, four new), including blocked/interrupted and
  37-byte partial writes, broken pipe/reconnect, 512 cached/live frames and
  waiting retry coalescing, legacy ACK retirement and drained selector interest.
- `python3 -X dev test/test_relay.py` PASS; selected `relay_integration` and
  `transport_end_to_end` CTest entries 2/2 PASS using the existing ASan/UBSan host
  transport executable. Python compile checks and `git diff --check` PASS.
  Socket tests required execution outside the sandbox after bind was denied.
  No dependencies installed, identity provisioning, hardware, commit or push.

## 2026-11-03 — SEC-003 preparation revalidation; hardware still OPEN

- Found and reused the existing SEC-003 experiment, suite, probe and log tools;
  preserved all unrelated uncommitted changes. No production provider, protocol,
  EMB-001/002, SDK, permanent identity or device changes.
- Extended tools/verify-sec003.py with --build-root for retained, independent
  build sets, explicit safety configuration and exercised provider-symbol checks.
- Fresh isolated ESP-IDF 5.5.6 C6 build PASS (248,208 bytes), native 3/3 and
  vendor-inclusive ASan/UBSan 3/3 PASS, including 14 synthetic parser tests.
  Offline source/configuration/link verifier and git diff --check PASS.
  Initial sandbox psutil/sysctl failure resolved by approved external build.
- New artifact/evidence root: build/sec003-20261103; all earlier builds retained.
  Updated SEC-003 report/hashes/commands, experiment and firmware guides,
  project status and this changelog. Hardware execution remains NOT RUN;
  GO for disposable physical tests, NO-GO for permanent identities. Next gate:
  operator logs from five warm and five cold runs, followed by review.

## 2026-11-02 — SEC-003 software preparation; hardware validation OPEN

- Reused experiments/esp32c6-crypto with the actual unchanged production provider.
  Added portable known-answer/ephemeral/tamper/error/cleanup tests, observed
  automatic reseed, experiment-only entropy failure injection and hardware-poll
  counting. No secret/random samples are logged; reboot labels hash public keys.
- Added isolated safety SDKCONFIG overlay, a 10-second capture delay, no-reset
  flash behavior, per-case/resource logs and saved-log analyzer with ELF binding.
  No persistent identities, production RNG changes or new protocol/dependency.
- Clean ESP-IDF 5.5.6/Mbed TLS 3.6.7 C6 build PASS, 248,208-byte binary in
  build/sec003/crypto-c6-ready; previous configs/builds retained. Read-only
  verifier confirms compiled/linked callback routes, ECC fix and configuration.
- Focused native normal 3/3 and ASan/UBSan 3/3 PASS: 13 portable cases, existing
  raw provider regression, 14 synthetic parser tests. git diff --check PASS.
  These do not execute hardware or prove entropy. EMB-001/002 edits untouched.
- Documented RNG/RF/SAR/ADC/power-state limits and exact manual UART/flash/reboot
  protocol in docs/security/SEC-003.md; aligned firmware/experiment/main guides,
  architecture and project status. No flash/monitor/eFuse/provisioning performed.
- Software readiness GO; SEC-003 remains OPEN pending physical five warm/five
  cold runs and review. Permanent identities remain NO-GO on C6/S3.


## 2026-11-02 — SEC-002 isolated ESP-IDF 5.5.6 development baseline

- Installed complete official v5.5.6 SDK and recursive submodules in
  .cache/sec002/esp-idf-v5.5.6, separate tools and Python venv under
  .cache/sec002/tools, without changing/removing SDK 5.5.2 or shell profiles.
- Verified release/submodule pins, advisory fix ancestry, fixed source SHA256,
  actual compilation paths/macros and the corrected Curve25519 reduction call
  in the C6 experiment ELF. Mbed TLS 3.6.7 and GCC esp-14.2.0_20260121; official
  downloaded tool archive hashes verified. No crypto implementation changes.
- Added child-process environment wrapper and read-only evidence verifier.
  Fresh embedded configs/builds and host builds use build/sec002; host Mbed TLS
  sources come directly from the candidate SDK, with its isolated Python.
- Clean firmware and crypto C6 builds PASS (0x2e390 / 0x3b810 bytes); root normal
  and ASan/UBSan suites 16/16 each, including vendor sanitizer instrumentation;
  simulator/history/controller/E2EE suites 4/4. No crypto warnings/regressions;
  existing duplicate-LVGL-library linker warning remains. git diff --check PASS.
- EMB-002 connection/reconnect sources/tests excluded and untouched; concurrent
  connection-source changes preserved. No protocol, pairing, persistent format,
  flash, commits or pushes. SDK/configuration/compiled-code evidence is recorded
  in docs/security/SEC-002.md and build/sec002/evidence.json.
- GO for C6 development baseline; NO-GO for permanent identities until physical
  entropy lifecycle and protected-key validation. S3/hardware and storage
  power-cut/GC tests remain pending. Updated relevant guides/status/architecture.

## 2026-11-02 — SEC-001 embedded crypto assessment: NO-GO

- Verified installed ESP-IDF 5.5.2 and Mbed TLS 3.6.5-11-gffb280bb63, all eleven
  Espressif patches, effective preprocessed C6 flags and linked experiment code.
  Confirmed CVE-2026-54435 applies to the X25519 public-derivation path; source
  and ancestry checks independently show the ECC correction is absent.
- Checked related ECC/PSA/entropy/compiler advisories for actual applicability.
  Confirmed official IDF 5.5.6 points to corrected Mbed TLS 3.6.7; SDK/toolchain
  upgrade is proposed, not installed or security-approved. No speculative
  submodule swap/backport, crypto-library alternative or provider change.
- Corrected entropy-source ownership in the isolated C6 crypto test only, using
  existing bootloader_support APIs before seed through cleanup. Added embedded
  public-derivation/low-order checks and host low-order/short-output regressions.
  Clarified provider entropy/reseed/cloning contract. No permanent real identity,
  protocol/format/pairing or falafel_reconnect implementation change.
- Normal and ASan/UBSan host suites 16/16 PASS each, including encrypted TCP/E2EE;
  C6 firmware and revised crypto experiment builds PASS (0x2d660 / 0x3a870).
  No flash/hardware execution or S3 build. git diff --check PASS.
- Added docs/security/SEC-001.md; updated README, firmware/crypto experiment
  guides, storage warning, architecture and project status. Analysis complete;
  remediation partial. Decision remains NO-GO for permanent identities pending
  corrected SDK validation, production entropy lifecycle and key protection.

## 2026-11-01 — ESP-IDF persistent storage backend

- Added separate falafel_storage and falafel_persistence firmware components.
  Dedicated NVS partition stores existing FMBX/FHI1/FHR1 bytes unchanged; full
  direction/ID mapping uses numbered slots, no truncated keys or extra data
  format. Exclusive ownership, explicit namespace creation, scan/orphan recovery,
  error poisoning and reopen; no auto erase/reset, history eviction or key store.
- Added isolated C6 storage defaults/partition table and existing-namespace boot
  probe without changing local sdkconfig or integrating GUI/network/pairing.
- Added actual-adapter host tests against a clearly labeled NVS API model with
  ephemeral in-RAM identities: 100 encrypted receive/reopen cycles, exact duplicate
  ACKs, 30 interrupted/error outcomes, corruption, init failures, ENOSPC and all
  1024 IDs. Model does not verify flash page recovery, power-cut, GC or wear.
- Verification: root normal and ASan/UBSan suites 16/16 each; C6 IDF 5.5.2 build
  succeeds (0x2d660-byte binary). Initial sandbox socket/process-list failures
  resolved by authorized reruns. No hardware flash/run or S3 build performed;
  S3 toolchain not installed. git diff --check passes.
- Decision: use built-in NVS for the bounded first archive; document LittleFS,
  SPIFFS/FAT/raw-journal tradeoffs, flash headroom, wear and physical acceptance.
  Embedded Mbed TLS limitation remains open: no real identities/data approved.
- Updated firmware guide, storage/architecture/persistence docs, README and
  project status; next step is corrected SDK plus disposable C6 power-cut tests.

## 2026-10-31 — Persistent encrypted history and safe mailbox slot reuse

- Added portable shared/storage/falafel_history.c and POSIX adapter with public
  headers: AES-256-GCM records/manifest, provider HKDF domain separation from local
  identity, random nonces, authenticated archive UUID, monotonic ID-based updates,
  manifest/orphan recovery and fail-closed corruption handling. No plaintext
  history or separate raw local AES-key file; fixture key protection is explicit.
- Extended mailbox/link with opt-in durable retirement callbacks, archived exact
  DATA/ACK lookup, authenticated late ACK checks, idempotent retired consume,
  fair bounded archived-ACK scheduling and safe active-slot reuse. Eight active
  slots/direction remain; current archive capacity is 1024 total IDs/device,
  with FULL/no eviction. Default unupgraded v1 behavior remains for legacy tests.
- Added explicit local FMBX v1 -> v2 migration (8376 -> 8392 bytes) with archive
  UUID binding. Missing/corrupt/wrong archives cannot be recreated for v2 even by
  --init-history. Network HELLO2/DATA/RECEIPT, Noise K provider and relay unchanged.
  Legacy unsaved outgoing text is marked unavailable; original ciphertext/IDs and
  ACK/status processing survive. No unsafe downgrade is offered.
- Controller now persists outgoing intents before enqueue, binds existing exact
  wire bytes after restart, saves incoming effects before consume, and archives
  before clear. CLI adds --history/--init-history. Local reads persist through
  worker commands; GUI upserts restore sent/received text and status by ID, without
  changing character, palette, screen/control positions or rotation assets.
- Fixed TCP input batching to parse a full 4096-byte batch instead of disconnecting
  on valid large replay. Updated CMake targets, probe and integration tests.
- Added test_history: 100 sequential messages each direction, 41 real process-
  death boundaries including migration and retirement, active/archive FULL,
  exact saved receipts, late ACKs, read state, ID conflicts, wrong keys/archive
  UUID and corruption. SDL tests send 100/direction and restore 200 rows/device,
  delivery/read states, relay offline/restart/replay and no duplicate rows.
- Final normal and ASan/UBSan simulator suites passed 4/4; root suites passed
  15/15 each. Builds, snapshots and git diff --check passed. Intermediate test
  assertions for separately generated receipts/pre-migration snapshots were
  corrected; no final test failures. Actual power-cut/hardware tests not run.
- Measured history context 55,520 bytes; controller/history 93,376; GUI cache
  49,152; 200-record history 163,460 disk bytes plus 8,392-byte mailbox. LVGL
  peak with 200 rows 3,067,008 bytes; loop gaps 24 ms normal/63 ms instrumented.
  Allocator/OS/crypto stacks/filesystem overhead extra; no ESP32-S3 budget claimed.
- Added docs/application-persistence.md; updated README, simulator guide,
  architecture, protocol runtime/local-format notes, E2EE design, project status,
  headless and relay documentation. Production secure keys/rotation/backup,
  anti-rollback, flash wear, larger relay retention/replay and ESP32-S3 adapters
  remain pending. Existing build warnings remain. No commit or push.

## 2026-10-31 — E2EE LVGL messaging integration increment

- Added simulator/src/messaging_controller.{c,h}: one pthread owns existing
  identity/crypto/mailbox/link/TCP operations; 8-command and 32-event SPSC atomic
  queues copy data to/from LVGL, whose loop handles at most four events per turn.
  No LVGL calls from worker, no legacy message fallback, no new protocol.
- Replaced simulator main's legacy event queue/state callbacks with strict v2
  controller dispatch and required --identity/--mailbox paths. Missing, corrupt,
  mismatched or locked stores fail closed; no automatic enrollment/reset. Existing
  explicit random fixture identities are supported through a trusted-file adapter.
  SDL close/quit, SIGINT and SIGTERM request worker shutdown while LVGL continues;
  accepted commands drain when storage works, and persistent outbox recovers.
  A separate terminal-failure flag preserves nonzero exit status even when
  shutdown releases a saturated event queue.
- Added cmake/simulator_messaging.cmake and updated simulator build/config to reuse
  the existing pinned Mbed TLS provider and mailbox runtime. v1 helper code remains
  a transport link dependency only. Crypto, relay implementation, protocols and
  mailbox format unchanged; supplied PNGs and rotation unchanged.
- Updated shared GUI to remove demo data, show empty/available mailbox content,
  send the 'Sto arrivando' preset, distinguish asynchronous send phases, and color
  the envelope for unread data. Composer callback semantics no longer claim
  immediate durable send. Personality changes are local/session-only.
- Incoming messages are projected once per retained slot/process without consume;
  available ciphertext reconstructs on restart. Outgoing rows/read state remain
  session-only and the view says so. Durable protected application history and
  idempotent effect-before-consume are explicitly pending, not implemented.
- Added test/messaging_probe.c and test/test_simulator_messaging.py, fixture and
  probe targets, and controller/SDL integration CTests. Normal and ASan/UBSan
  simulator suites passed 3/3 (rotation smoke, four controller cases, two SDL
  cases). Covered two independent simulator identities/mailboxes, bidirectional
  E2EE, recipient offline, sender restart, saved ACK with recipient offline,
  relay restart/live reconnect, no duplicate rows/events, window close, queue
  saturation/full-queue stop, bad inputs and runtime storage failure. Retained
  inbox state and absence of plaintext in relay/mailbox files verified.
- Measured maximum E2EE LVGL loop gaps: 24 ms normal, 71 ms instrumented. Existing
  root Debug suite passed 15/15. Snapshots inspected; git diff --check passed.
  Existing linker duplicate-library and upstream CMake deprecation warnings
  remain; hardware/physical trackpad, production enrollment/history unverified.
- Updated README, simulator guide, architecture, protocol runtime attribution,
  E2EE design, project status and headless/relay guides. No commit or push.

## 2026-10-31 — Prerendered personality rotation

- Modified shared/gui/falafel_home.c and falafel_gui_internal.h to play the 24
  supplied RGBA PNGs in order on accepted horizontal swipes, using a 30 ms LVGL
  timer (nominal 720 ms). Selection and callbacks commit after the last frame;
  repeated swipes are discarded, remote selection cancels pending local state,
  and the static PNG returns. No protocol or application-core changes.
- Extended tools/embed_simulator_asset.py and simulator/CMakeLists.txt to embed
  validated frame_000.png through frame_023.png as compressed const descriptors.
  Explicitly disabled decoded cache and set 15 ms refresh in config/lv_conf.h.
  Documented asynchronous selection semantics in shared/include/falafel_gui.h.
  Kept current circular sage layout, original PNGs, notifications and messages.
- Extended simulator/src/ui_smoke.c to observe all frame draws and their order,
  check busy rejection, deferred callbacks, message navigation during playback,
  notification timeout, static restore, remote cancellation and timer heartbeat.
- Normal and ASan/UBSan builds and SDL smoke passed. Normal playback measured
  715–739 ms; instrumented playback 840–1329 ms. Heartbeat maximum gaps were
  58 ms normal and 115 ms instrumented. Root Debug regressions passed 15/15.
  Snapshots visually inspected; git diff --check passed. Sanitizer test timing
  now waits for completion; real SDL input can interfere with automation.
- Rotation assets total 2,847,217 compressed bytes; one decoded frame needs
  868,624 bytes. Measured LVGL heap peak including snapshots is about 3.75 MiB,
  within the existing 8 MiB desktop budget. Hardware flash/PSRAM and PNG decode
  timing are unverified; synchronous per-draw decoding can extend playback.
- Updated README, simulator guide, architecture and project status. Existing
  duplicate-library linker warning remains. E2EE, mailbox, relay and protocols
  unchanged; no commit or push.

## 2026-10-31 — Sage circular simulator styling

- Modified only LVGL presentation in shared/gui and simulator/src/ui_smoke.c:
  dark sage #34483E, cream #F3E9D8, toasted-orange #D88A35 and flat sage surfaces.
- Reduced character stage from 350px to 320px, envelope button to 44 × 40 with
  an 18px icon above the head, personality text to 16px and position dots to 5px.
  Preserved the 466 × 466 circular mask and existing navigation/callbacks.
- Updated snapshot assertions for sage masked corners and relocated click;
  extended smoke coverage to notification banner display and automatic timeout.
- CMake/Ninja normal and ASan/UBSan simulator builds and SDL smoke tests passed.
  Root Debug regressions passed 15/15. Home/message/banner snapshots inspected;
  git diff --check passed. GUI/socket tests required execution outside the
  sandbox. Existing duplicate-library linker warning remains; physical trackpad
  and hardware remain untested.
- Updated README, simulator guide, architecture and project status. PNG asset,
  messaging logic, relay and E2EE core unchanged. No commit or push.

## 2026-10-30 — Initial circular Falafel simulator UI

- Changed the macOS SDL2 viewport to fixed 466 × 466 and clipped LVGL content
  to a circle over black, including the notification page.
- Added build-time embedding of the supplied `simulator/assets/falafel.png`,
  using LVGL 9.4 LodePNG and uniform scaling to a 350px stage. Same character
  for all personalities, with Taxi/Cuoco/Promemoria labels and position dots.
- Reused mouse/trackpad horizontal navigation. Added an always-available envelope
  icon, preset local message and return button; initial view omits rectangular
  status/composer chrome. Existing --device/--peer and legacy callbacks retained.
- Added actual SDL input smoke automation and LVGL snapshot checks for PNG
  rendering and circular clipping. CMake/Ninja build and GUI smoke passed;
  home/message snapshots visually inspected. Root Debug regressions passed
  16/16. git diff --check passed. Existing duplicate-library link warning remains.
- Raised desktop-only LVGL heap to 8 MiB for PNG/mask/snapshot buffers. No GUI
  sanitizer, hardware or physical trackpad testing claimed. E2EE, mailbox and
  relay code untouched; no commit or push.
- Updated simulator guide, README, architecture and project status. Next UI work
  remains notification/content refinement and physical input validation.

## 2026-10-30 — Milestone 3C.2C asynchronous encrypted TCP integration

- Added portable v2 frame codec/mailbox coordinator and headless desktop peer.
  Reuses mailbox exact-byte retry/deduplication/authenticated receipt logic and
  the existing TCP adapter rather than layering legacy application ACKs.
- Extended TCP adapter with a frame callback mode, HELLO2, bounded raw-frame send,
  progress/handshake deadlines and deterministic partial-I/O test support.
  Legacy simulator v1 path remains compatible and compiled successfully.
- Extended Python relay with durable opaque v2 data/receipt caching and offline
  redelivery, strict framing and optional --e2ee-only isolation. Relay sends no
  v2 ACKs, has no keys, and retains ciphertext/receipts without automatic eviction.
- Added a minimal idempotent sender/ID/content-hash consumer with durable effect
  before consume; crash recovery verifies the existing effect instead of appending.
  Demo credential provisioning is explicit and separate from production pairing.
- Debug/Release/ASan+UBSan root suites passed 16/16 each, including five subprocess
  E2E cases: offline A/B handoff with relay restart and saved-ACK recovery, reverse
  and duplicate receipts, fragmented mid-frame disconnect, invalid/unpaired
  payloads, false ACKs, full inbox/outbox/relay and consumer crash/restart. Relay
  files/logs checked for plaintext and private-key absence. Pairing/IK regressions
  passed 5/5 in each configuration. Final legacy/encrypted TCP tests repeated in
  all three builds; git diff --check passed. Initial sandbox socket denial was
  rerun with permission and is not counted as a pass.
- Updated protocol, async design, architecture, project status, relay/run docs and
  README. GUI/ESP32-S3, authenticated relay registration/TLS, production credential
  wiring and safe epoch-based compaction remain future work for 3C.3.

## 2026-10-30 — Milestone 3C.2B persistent mailbox and receipts

- Added portable `falafel_mailbox` state and independent 8,376-byte snapshot
  codec; ciphertext-only outbox/inbox, exact-byte retries, retained deduplication,
  durable consumption and eight lifetime records per direction. Full is explicit
  backpressure; no history eviction or plaintext/private-key persistence.
- Added POSIX desktop backend: exclusive lifetime lock, unique 0600 temporary,
  short-write handling, fsync/rename/directory fsync, strict recovery and
  poisoned-handle semantics after an uncertain save failure.
- Reused 3C.2A Noise K for domain-labelled data/ACK payloads. Receipts bind paired
  identities, message ID, durable-acceptance status and SHA256 of the exact data
  envelope. Saved ACK recovery is atomic with inbox acceptance. Legacy relay
  ACKs do not advance this isolated mailbox. No read receipts added.
- Defined at-least-once peek until persistent consume; external effects require
  idempotent consumer transactions. No exactly-once end-to-end claim.
- Debug/Release/ASan+UBSan root suites passed 15/15 each; existing pairing/IK
  regressions passed 5/5 each. Added 28 writer process-crash cases, consumer-ledger
  crash recovery, corruption, unavailable/full storage, failed writes, persistent
  retry/deduplication, forged/duplicate/out-of-order ACK tests. Repeated mailbox
  tests after final additions. `git diff --check` passed.
- Updated design, protocol, architecture, README and project status. Relay TCP,
  LVGL, Wi-Fi and ESP32-S3 integration remain outside this milestone.

## 2026-10-30 — Milestone 3C.2A offline cryptographic module

- Added portable `falafel_async_e2ee` C11 APIs and provider SHA-256 wrapper.
  Uses standard Noise K one-way handshake payloads with paired static identities,
  CSPRNG ephemeral keys, header prologue and a single nonce-zero AES-GCM operation
  per fresh handshake key. No custom DH concatenation construction was adopted.
- Added strict versioned binary envelopes (134-byte overhead, 122-byte plaintext,
  256-byte maximum), identity/size validation, temporary secret erasure and
  fail-closed output handling. No relay, inbox/outbox, ACK or LVGL integration.
- Added offline boundary/negative tests, per-provider-call fault injection, and
  optional bidirectional pinned Noise-C interoperability. Root Debug, Release,
  ASan/UBSan suites passed 14/14 each; pairing/persistence/IK regressions passed
  5/5 each in all three builds. Initial sandbox socket denials passed on rerun
  with localhost access. `git diff --check` passed.
- Accepted probabilistic uniqueness under a reliable CSPRNG, without hardware
  anti-rollback allocation. Documented replay acceptance, recipient compromise,
  KCI, visible metadata, lack of independent audit and untested ESP32-S3 support.
- Updated design, status, architecture, protocol and README to distinguish this
  implemented module from future runtime integration and 3C.2B persistence work.

## 2026-10-29 — 3C.2A design review

- Corrected the candidate design: CSPRNG-generated ephemeral keys and nonces
  give probabilistic collision resistance, not unconditional uniqueness across
  restart, cloned state or rollback. The current provider and pairing store do
  not supply a crash-safe, rollback-resistant allocator. No 3C.2A cryptographic
  implementation or offline delivery is claimed.

## 2026-10-29 — 3C.1 negative-test verification and 3C.2 design

- Strengthened the two-process wrong-identity test to verify that the closed
  session also rejects application payload decryption.
- Documented a candidate asynchronous envelope and its framing, authentication,
  crash recovery, replay, forward-secrecy and rollback limitations; the 3C.2
  implementation remains pending.

## 2026-10-28 — Milestone 3C.1 verification completion

- Extended the desktop process harness to send an IK handshake from a newly
  generated identity and verify rejection against the persisted paired peer.
- Tested the actual Noise cipher nonce and session sequence at `UINT64_MAX - 1`:
  the final valid record succeeds, nonce rewind is refused, and subsequent send
  or receive attempts close the session without nonce reuse. The boundary setup
  exists only in the test build and adds no production nonce-setting API.
- Debug, Release and ASan/UBSan pairing/E2EE suites: 5/5 passed each; existing
  repository regressions: 11/11 passed. `git diff --check` passed.

## 2026-10-28 — Milestone 3C.1 live E2EE prototype

- Added portable Noise IK session with paired static identity verification,
  directional AES-GCM states, authenticated sequence numbers and fail-closed
  session handling; desktop persistence harness now exchanges encrypted data
  between restarted processes twice.
- Debug, Release and ASan/UBSan desktop suites: 5/5 passed each; repository
  regressions: 11/11 passed. Tests cover wrong peer, altered ciphertext,
  replay, out-of-order sequence, reconnection and explicit close.
- This ordered live channel does not define offline store-and-forward E2EE.

## 2026-10-27 — Milestones 3B.1–3B.3 consolidation

### Components modified

- Shared pinned Noise-C CMake declaration and the three 3B build targets.
- Ignore rules and reproducible build/test documentation.

### Changes and verification

- Centralized revision `cfe25410979a87391bb9ac8d4d4bef64e9f268c6` and archive
  SHA-256 verification. Clean builds now fetch under their build directories;
  `NOISE_C_SOURCE_DIR` is only an optional offline override.
- Added explicit ignore patterns for pairing state and atomic temporary files.
- Removed literal private-key test fixtures from the feasibility harness; each
  side now generates its distinct test identity with Noise-C's platform RNG.
- Clean Noise Debug and ASan/UBSan suites: 1/1 passed in each.
- Noise-C upstream `make check` unit and vector suite passed from the fetched
  pinned source tree, including the selected XX/25519/AES-GCM/SHA-256 vector.
- Clean pairing Debug, Release, and ASan/UBSan suites: 4/4 passed in each,
  including Keychain restart/persistence and all negative tests.
- Existing normal and sanitizer regressions: 11/11 passed in each.
- Repository scan found no committed local state, private key, or credential.

## 2026-10-27 — Milestone 3B.3 persistent desktop pairing

### Components modified

- Portable persistent pairing state, validation, and metadata codec.
- macOS Keychain/atomic-file storage backend and restart harness.
- Pairing API peer-key export restricted to bilaterally completed sessions.
- Desktop pairing build, tests, architecture, status, protocol, and README.

### Features implemented and bugs fixed

- Local identities are created before pairing and reused across restarts;
  private keys remain in Keychain and are never written to metadata or logs.
- Verified peer keys are committed only from `COMPLETE`; rejected and
  incomplete sessions cannot export a persistable peer.
- Atomic `0600` metadata replacement uses random same-directory temporary
  files, file/directory `fsync()`, and rename. Corrupt state fails closed and
  explicit unpair supports identity rotation.
- Fault injection exposed and fixed temporary-name collision after an
  interrupted save by replacing PID-derived names with `mkstemp()`.

### Tests performed

- Fresh AppleClang Debug, Release, and ASan/UBSan builds: 4/4 CTest targets
  passed in each configuration.
- Covered codec corruption/truncation/key mismatch, interrupted replacement,
  process restart, peer recognition, incomplete pairing restart, unpair, and
  identity rotation using temporary real macOS Keychain items.
- Existing repository and Noise feasibility regressions: passed.

### Architectural decisions and limits

- Filesystem operations are outside the portable state module. Keychain holds
  the only at-rest copy of the local private key; the file is public metadata.
- CRC32 and atomicity detect corruption/torn writes but cannot prevent replay
  of an older valid metadata file. No anti-rollback guarantee is claimed.

## 2026-10-27 — Milestone 3B.2 desktop Noise XX pairing

### Components modified

- Portable `shared/pairing` API and implementation.
- Standalone macOS pairing build, interactive peer, two-process harness, and
  pairing tests.
- README, architecture, protocol and project-status documentation.

### Features implemented and bugs fixed

- Complete initiator/responder Noise XX exchange with distinct X25519
  identities using the Noise-C revision pinned by 3B.1.
- Domain-separated SHA-256 SAS derivation with 40-bit rejection sampling and a
  zero-padded 12-digit display.
- Explicit state enforcement plus transcript-, SAS-, and role-bound decisions
  authenticated with the Noise `Split()` cipher states; completion requires
  both accepts.
- The corrected ESP32-C6 benchmark completed 100 handshakes with PASS and no
  watchdog warnings.
- Fixed the 3B.2 Release test build by explicitly keeping assertions enabled
  for `test_pairing`; Release optimization and `-Werror` remain enabled, and
  no positive or negative check is compiled out by `NDEBUG`.

### Tests performed

- AppleClang debug build and CTest pairing unit/two-process suite: passed.
- Positive completion and negative SAS mismatch, rejection, altered handshake,
  altered confirmation, missing confirmation, premature confirmation,
  duplicate and terminal-session reuse cases: passed.
- ASan/UBSan pairing unit and two-process tests: 2/2 passed.
- Existing normal and ASan/UBSan repository suites: 11/11 passed in each build;
  the 3B.1 Noise feasibility regression also passed.
- Fresh Debug and Release 3B.2 builds: 2/2 CTest targets passed in each; the
  Release compile flags contain `-DNDEBUG` followed by `-UNDEBUG`, and the
  standalone negative-test executable passed with its assertions active.

### Architectural decisions

- Pairing is a portable module independent of GUI and transport; the desktop
  programs supply length-framed sockets only.
- No GUI, relay, event-v1, 3A provider, persistence, or application E2EE change
  is part of this milestone.

## 2026-10-26 — Milestone 3B.1 Noise feasibility gate

### Components modified

- Isolated host Noise-C experiment and selected-suite build.
- Standalone ESP32-C6 Noise experiment with platform RNG adapter and metrics.
- Project status and experiment documentation.

### Features implemented

- Complete `Noise_XX_25519_AESGCM_SHA256` exchange with distinct static keys,
  handshake-hash agreement, Split transport proof, bidirectional encryption,
  fresh ephemerals, and negative protocol/AEAD/state tests.
- Reproducible Noise-C commit and archive hash pinning without changing the 3A
  provider or application architecture.

### Tests performed

- AppleClang 21 release build: experiment passed; 100-handshake mean 204.22 us.
- AppleClang 21 ASan/UBSan build: passed.
- Noise-C upstream unit and vector suite: passed, including the independent
  Cacophony vector for the selected suite.
- ESP-IDF 5.5.2 / RISC-V GCC 14.2.0 cross-build: passed; binary `0x2af20`,
  total image content 175,796 bytes. Flash and physical execution not run
  because no serial device was visible.

### Architectural decisions

- Decision is NEED FURTHER EVALUATION, not adoption: the state machine is a
  viable candidate, while the stale, dynamically allocated reference backend
  duplicates the existing X25519, AES-GCM, and SHA-256 implementation.
- A provider/Mbed TLS backend experiment and physical C6 measurements are the
  gate before Milestone 3B.2. No custom Noise XX implementation was created.

## 2026-10-26 — ESP32-C6 crypto experiment stack fix

### Components modified

- ESP32-C6 crypto experiment entry point and sdkconfig defaults.
- ESP32-C6 experiment and project-status documentation.

### Bugs fixed

- Removed the 1,536-byte opaque crypto context from the 3,584-byte main-task
  stack and allocated it from internal 8-bit-capable heap instead.
- Preserved the configured main-task stack size rather than hiding the fault
  with an arbitrary stack increase.
- Unified self-test cleanup and final reporting so each boot produces exactly
  one clear `PASS` or `FAIL` result.

### Tests performed

- ESP32-C6 cross-build with ESP-IDF 5.5.2 and GNU RISC-V GCC 14.2.0.
- Disassembly check: 32-byte `app_main()` frame and 336-byte
  `known_vector_tests()` frame after the fix.
- Final physical ESP32-C6-DevKitC-1 run passed all cryptographic self-tests and
  returned normally from `app_main()` with Mbed TLS 3.6.5.
- Final measurements: 651,170 us elapsed; 3,584-byte configured main stack;
  1,952-byte minimum free stack; 460,768/460,296 bytes free heap before/after;
  434,176-byte largest free block; and `0x3a100`-byte application binary.
- All 11 desktop CTest targets normally and under ASan/UBSan, including crypto
  vectors, relay integration and transport end-to-end tests.

### Architectural decisions

- Long-lived opaque cryptographic contexts belong in explicitly managed heap
  storage on ESP-IDF; small fixed known-answer buffers remain local.
- FreeRTOS stack high-watermarks are logged around initialization, vector tests
  and cleanup so later growth is measurable.
- The C6 hardware self-test uses the NIST AES-256-GCM one-block vector because
  ESP-IDF 5.5.2's accelerated backend rejects zero-length input. The desktop
  suite retains coverage of the empty-plaintext vector.
- The shared crypto provider remains unchanged.

The stack correction and the subsequent one-block GCM self-test binary were
both confirmed on hardware. The 1,952-byte minimum free stack gives adequate
headroom for this bounded, one-shot experiment without increasing the task
stack. The 472-byte heap delta is recorded for future repeated-initialization
testing; it does not prevent the current one-shot program from completing.

The ESP-IDF dependency identifies itself as
`mbedtls-3.6.5-11-gffb280bb63`. Its local history does not contain the ECC
side-channel correction released in Mbed TLS 3.6.7, so this result validates
X25519 functionality but does not approve that dependency for production use
with persistent private keys.

## 2026-10-26 — Milestone 3A cryptographic foundation

### Components modified

- Shared portable crypto API and Mbed TLS provider.
- Root CMake, desktop tests and standalone ESP32-C6 experiment.
- Architecture, protocol, status and build documentation.

### Features implemented

- Secure RNG, X25519, HKDF-SHA256 and AES-256-GCM behind a C11 API without
  public Mbed TLS types.
- Constant-time equality, best-effort zeroization and explicit authentication
  failure handling.
- Official vectors, tamper/length/buffer tests and a C6 serial self-test with
  timing and heap measurements but no secret logging.

### Tests performed

- Host crypto and existing portable targets built with AppleClang.
- Crypto, core, protocol and persistence CTests passed.
- ESP32-C6 cross-build passed with ESP-IDF 5.5.2.
- All 11 CTest targets passed normally and under ASan/UBSan, including relay
  fault injection and transport end-to-end tests.

### Architectural decisions

- AES-256-GCM is used because C6/S3 support AES acceleration and ESP-IDF enables
  GCM without optional ChaCha/Poly1305 configuration.
- Desktop Mbed TLS is pinned to official 3.6.7 with archive hash verification.
- Runtime event v1, ACK semantics and GUI remain unchanged.

## 2026-10-26 — GCC CI warning fix

### Components modified

- Event protocol serialization formatting.

### Bugs fixed

- Removed two misleading-indentation diagnostics reported by GCC with
  `-Werror`, preserving the existing serializer and deserializer logic.

### Tests performed

- Complete 10-test host suite.
- Complete 10-test host suite with AddressSanitizer and
  UndefinedBehaviorSanitizer.
- Core and simulator builds with `-Werror -Wmisleading-indentation` under
  AppleClang.
- Full simulator build.

The local macOS environment does not provide GNU GCC or a Linux container, so
the final Ubuntu/GCC confirmation remains the next GitHub Actions run.

## 2026-10-26 — Reliability Hardening

### Components modified

- Portable application core and event validation.
- Desktop transport, argument handling and persistence.
- Python relay persistence and socket output handling.
- Simulator status integration.
- CMake, CI and automated tests.

### Features and fixes

- Made relay acceptance conditional on successful durable persistence.
- Added durable completed-delivery records and sender status recovery.
- Added explicit queue-full backpressure without eviction.
- Added persistent event-ID range reservation.
- Replaced raw C state dumps with versioned, fixed-width, checksummed encoding.
- Added application origin validation and idempotent acknowledgements.
- Added bounded durable received-message and deduplication state.
- Coalesced personality events only before first transport submission and
  preserved submitted or accepted events.
- Made DNS, connect, reads and writes non-blocking on desktop.
- Replaced relay `sendall()` with bounded selector-driven output buffers.
- Corrected the status bar to indicate relay connectivity rather than peer
  presence.

### Tests performed

- 10 CTest targets with AddressSanitizer and UndefinedBehaviorSanitizer.
- Protocol, application, persistence and malformed-state unit tests.
- Relay fault injection, restart, backpressure and fragmented I/O tests.
- C application-to-application integration through both desktop transports and
  the Python relay.
- Desktop simulator build and Python syntax validation.

### Architectural decisions

- Delivery is at-least-once with bounded application deduplication.
- The relay retains pending data until a durable recipient ACK transition.
- Relay-reported final status is accepted as recovery of a previously validated
  peer ACK, not as E2E authentication.
- Unsafe automatic migration from persistence v1 is rejected explicitly.
