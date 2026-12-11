# GUI readiness and physical acceptance

Last software verification: 2026-12-11. The shared UI is ready for physical
acceptance of the graphics/Sudoku milestone. This is not a completed connected
S3 product: `s3_graphics` has no messaging controller or radio backend, and
`s3_device` remains a planned/unavailable profile. No commit, push or flash was
performed. A session source checkpoint is `/tmp/falafel-before-ui-polish.tar.gz`.

## Implemented refinement

- Home retains its three direct children, five outfits, 24-frame rotation,
  gesture handling and asset pipelines. The larger personality label is 22px
  on 466/480 and 18px on 320; the S3 adapter retains its 24px label at y=422.
  The existing envelope shows the actual unread count, capped visually at 99+,
  and hides the badge at zero. No navigation dots or new Home buttons.
- Common pages have titles at 12% of the diameter, 18/22px typography and a quiet
  secondary Back at 82%. Menu targets are wider. Primary actions use toasted
  orange with dark text. Sudoku retains its compact header/footer so its 70%
  centered grid remains 336px on the 480px panel.
- Settings uses reusable label/value rows in a vertical scroll viewport. The
  detail title identifies the selected section. Device shows name/version/safe
  ID; technical system information is in Diagnostics. Wi-Fi shows SSID/IP only
  when exposed. Unsupported setup/reconnect/brightness stays explicit; the Mac
  brightness slider is hidden, the S3 slider still uses the real queued BSP
  command and existing persistence. No connectivity values are fabricated.
- Desktop Messages gives the conversation 74% width and 48% height. Bubbles are
  86% of each row, aligned by direction, with 16/18px body text and a separate
  12px delivery/read label. Existing status meanings and the exact preset text
  `Sto arrivando` are preserved. Updates follow the bottom only when the user
  was already there; reading older messages does not jump to a changed row.
  The redundant scope footer was removed; read status still explicitly says
  `Letto su questo dispositivo`. The normal UI still sends the existing preset;
  a new free-text composition flow was not added.
- Games shows `Gioca a Sudoku`, `Riprendi Sudoku` or `Rivedi risultato` from the
  actual session, with progress/time when in progress and real completed/best
  statistics. Returning from Sudoku refreshes it without incrementing stats.
- Sudoku highlights selection, peers and equal values. Givens can be highlighted
  without opening an editor, starting the clock or changing their value. The
  popup uses larger numbers and remains below the header and inside the circle.
  No fixed keypad. Unlimited errors and exact 36-cell victory are unchanged.
- `Nuova` asks before replacing a PLAYING/PAUSED game. The confirmation pauses
  time; `Continua partita` preserves values/errors/stats and resumes a previously
  running game. `Inizia nuova` deliberately replaces it. Unstarted/won games
  can start a different puzzle immediately. Victory emphasizes elapsed time and
  keeps metrics scrollable, with one result panel and no duplicate win effects.
- Notifications size and wrap within the circular display instead of using a
  fixed 280px box. These are presentation changes, not transport changes.

## Architecture and resources

All new shared widgets are created once. No game rules, storage format, identity,
crypto, protocol, relay or delivery implementation changed. Pure Sudoku rules,
catalog/statistics, async file/NVS persistence and platform status/brightness
remain separate from LVGL rendering. Selection/modal state is transient; FUI2
remains 512 bytes and needs no migration for this refinement.

| Current S3 SRAM build | Bytes |
| --- | ---: |
| App binary | 3,315,008 |
| Free factory app partition | 13,396,672 |
| Static DIRAM used / remaining | 82,023 / 259,737 |
| `.data` / `.bss` | 14,156 / 5,512 |
| Flash Data / Flash Code | 2,749,636 / 472,336 |
| Native sprite payload / decoded frame | 2,528,255 / 185,296 (unchanged) |
| Image cache / internal partial draw buffers | 196,608 / 96,000 (unchanged) |

Relative to the larger-grid build, the binary grows 2,432 bytes and static DIRAM
64 bytes. Link-time free bytes are not runtime heap measurements. Extra Settings
rows and the confirmation panel consume bounded LVGL heap: its physical S3
minimum/largest-block and task stack high-water must still be measured. Desktop
message cache is 57,344 bytes on the tested 64-bit host (previously 49,152); its
1,024-row bound remains and it is not linked into S3 graphics.

## Verification actually performed

| Check | Result |
| --- | --- |
| macOS build and full suite | 13/13 PASS |
| macOS ASan/UBSan build and full suite | 13/13 PASS |
| S3 RGB565/LZ4 host build and suite | 6/6 PASS |
| S3 host ASan/UBSan build and suite | 6/6 PASS |
| Root regression suite | 20/20 PASS |
| ESP-IDF 5.5.6 S3 SRAM build, size and partition checks | PASS |
| Native macOS Cocoa/Metal flow, 480px | PASS, clean shutdown; max GUI-loop gap 25ms in this run |
| SDL mouse/navigation, 320/466/480 | PASS, including confirmation cancel/resume/replace and circle containment |
| Snapshots | Home/Menu/Messages/Games/Settings/details/Sudoku/popup/win/confirmation generated at all three sizes and representative images inspected |
| `git diff --check` | PASS |

The expanded tests check real unread badge values/zero/cap, bubble direction
and unchanged read/delivery text, preservation of scroll when reading older
messages, given-cell selection without starting play, popup/header containment,
confirmation pause/cancel/replace without duplicate statistics, resume routing,
100 touch-entered errors followed by a win, and the existing five-personality
swipe/24-frame sequence. The pure engine additionally tests 1,024 errors and the
catalog's uniqueness/difficulty independently of rendering. File persistence is
exercised in separate processes, including completed-game replay.

An initial smoke test failed because it clicked the old Back coordinates. It now
locates the actual button; the final full normal/sanitized suites both pass.
The unread badge's parent draw margin was corrected after screenshot inspection.
macOS LeakSanitizer is unavailable; no Linux LSan run was performed here.
Screenshots are session artifacts in `/tmp/falafel-polish-shots/`, not source assets.

## Run and repeat

From the repository root, using the existing configured build trees:

```sh
cmake --build build/simulator -j4
./build/simulator/falafel_simulator --device 41 --peer 42 --ui-only --display-size 480
```

S opens Settings; F2 opens Menu (Fn+F2 where applicable). Giochi opens the Sudoku
card; tap an editable cell for 1–6/Canc, or a given for highlighting. Drag Home
left/right to check all five personalities. Use 320 or 466 for the other sizes.
`--ui-only` deliberately runs without the messaging controller; normal encrypted
messaging runs retain the existing provisioning/CLI requirements.

```sh
ctest --test-dir build/simulator --output-on-failure
ctest --test-dir build/simulator-sage-san --output-on-failure
ctest --test-dir build/s3-graphics-host-large --output-on-failure
ctest --test-dir build/s3-graphics-host-large-san --output-on-failure
ctest --test-dir build/m3c2a-debug --output-on-failure
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-sram build size
```

Create the output directory before running snapshot tests:

```sh
mkdir -p /tmp/falafel-polish-shots
FALAFEL_SCREENSHOTS=/tmp/falafel-polish-shots ctest --test-dir build/simulator -R circular_navigation --output-on-failure
```

See the simulator/S3 READMEs for clean-checkout build prerequisites. The manual
flash command for the user's previously selected port (if still present) is:

```sh
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-sram -p /dev/cu.usbmodem101 flash monitor
```

This flashes the graphics/Sudoku firmware and partition table, not a connected
S3 messaging product. Exit monitor with Ctrl+]. This command was not run here.

## Session file inventory

- Shared rendering/navigation: `shared/gui/falafel_gui.c`,
  `falafel_gui_internal.h`, `falafel_theme.c`, `falafel_navigation.c`,
  `falafel_router.c`, `falafel_home.c`, `falafel_messages.c`, `falafel_settings.c`,
  `falafel_games.c`, `falafel_sudoku_layout.c`.
- Verification: `simulator/src/ui_navigation.c`, `simulator/src/ui_smoke.c`,
  `experiments/esp32s3-graphics/host/test_graphics.c`, `test/test_sudoku.c`.
- Documentation: root/simulator/S3 READMEs; `docs/architecture.md`,
  `build-profiles.md`, `sudoku.md`, historical `gui-phase2.md` cross-reference,
  `PROJECT_STATUS.md`, `CHANGELOG.md`, and this new readiness report.

No files were removed in this session. Earlier uncommitted sprite removals and
other development changes were retained. No source assets, platform transport
implementations, generated asset policy or partition table changed here.

## Remaining physical acceptance and next development

1. On the actual 480px AMOLED check all five outfits and complete left/right
   rotations, Key3 short-release Settings and long-release Menu, and Back paths.
2. Check label contrast, edge targets and popup digits/erase with a finger; tap
   outside, select givens, cancel a New request, then intentionally replace it.
3. Accumulate over 100 errors, correct/erase, solve all 36 cells, verify the clock
   stops and exactly one victory is recorded. Reopen the result and restart.
4. Check brightness and game/record restore after a clean restart; measure the
   possible unsaved interval on immediate reset/power loss. No NVS erase is needed.
5. Record internal/PSRAM free/minimum/largest-block, LVGL task stack high-water,
   repeated navigation stability and warm rotation/touch responsiveness. Resolve
   any actual resource/input issues before calling the UI hardware accepted.

Remaining integration work: real S3 Wi-Fi setup, relay/messaging backend and safe
status exposure belong to the future integrated `s3_device` milestone. RTC/time
configuration and a persistent diagnostic log are not implemented. Current S3
Sudoku works offline without a configured calendar. No other minigame was added.
