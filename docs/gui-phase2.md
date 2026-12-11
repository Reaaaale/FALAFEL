# Shared Falafel GUI — second development milestone

Historical GUI milestone: its 4x4 game and FUI1 record have since been replaced
by [the implemented 6x6 Sudoku and FUI2 migration](sudoku.md). Settings/routing
background remains relevant; the game/format/test-count measurements below
record the earlier milestone, not the current implementation. The later
[GUI refinement and physical acceptance guide](gui-release-readiness.md) describes
current labels, Settings rows, message layout and protected New-game flow.

Software verification: 2026-12-10. This milestone extends the existing five-outfit
GUI in place. No PNG, sprite conversion/loading policy, messaging delivery,
protocol, crypto or relay implementation changed. No commit, push or flash was
performed. A source checkpoint before this work is available for this session at
`/tmp/falafel-gui-phase2-before.tar.gz`; previous uncommitted sprite work remains.

## Completed phases and actual verification

Each phase was implemented, tested and documented before the next implementation.
The interrupted fourth phase was resumed from its existing files.

| Phase | Result | Checks actually run at that phase |
| --- | --- | --- |
| 1 — Home | Removed marker creation, refresh and S3 dot geometry; no hidden marker objects, container or reserved margin remains. Existing artwork/label/envelope framing and swipes retained. | macOS build and 9/9 tests; S3 build and 3/3 host tests; 480px Home snapshot inspected. |
| 2 — Settings | Shared router and five sections, previous-page Back, S shortcut, GPIO18 input, queued S3 brightness, explicit unavailable data. | macOS build/9 tests, then expanded navigation 3/3 at 320/466/480; S3 build; host normal and ASan/UBSan 3/3; Settings/detail snapshots inspected. Persistence was not yet connected at this phase. |
| 3 — Games | Playable shared 4x4 Sudoku, keypad, fixed clues, selection/conflicts, completion and Games Back. Deterministic daily logic with undated practice fallback. | macOS build/10 tests; expanded navigation/Sudoku 4/4; S3 build; host normal and ASan/UBSan 4/4 including actual LVGL touch play-through; 4,383 daily puzzles checked for uniqueness and determinism. Restart persistence was not yet connected at this phase. |
| 4 — Backends/persistence | Real Mac local date; versioned record, async file/NVS save and restore, independent daily/practice slots, persisted S3 brightness, errors/retry. | Final macOS normal and ASan/UBSan 12/12 each; S3 host normal and ASan/UBSan 5/5 each; root regressions 20/20; S3 build/size; native Mac Cocoa/Metal startup/shutdown; source PNG validation/SHA-256; diff checks. |

Initial intermediate failures were corrected: the BSP required `esp_err.h` before
its display header; macOS needed Darwin feature exposure for `O_NOFOLLOW`; an
interaction test initially confused a grid digit with the keypad digit; one
snapshot run lacked its output directory. Final suites use successfully rebuilt
binaries and pass. macOS cannot run LeakSanitizer; local ASan/UBSan is the
sanitizer evidence, not Linux LSan or physical-device evidence.

## Architecture

```mermaid
flowchart LR
    SDL["macOS SDL input: S / F2 / mouse"] --> Router["Shared bounded page router"]
    GPIO["S3 Key3 poll/debounce"] --> Router
    Touch["S3 LVGL touch"] --> Router
    Router --> Home["Home: five outfits, no dots"]
    Router --> Settings["Shared Settings"]
    Router --> Games["Games / Sudoku view"]
    Games --> Logic["Pure C Sudoku engine"]
    Games --> Prefs["Shared preference state + codec"]
    Settings --> API["Platform snapshot / command interface"]
    Settings --> Prefs
    Prefs --> Slot["Bounded atomic 64-byte handoff"]
    Slot --> POSIX["Desktop storage pthread / file"]
    Slot --> NVS["S3 app task / UI-only NVS"]
    API --> Mac["Mac status / date backend"]
    API --> S3["S3 status / date / brightness backend"]
```

Rendering and routing stay in `shared/gui`; Sudoku rules, generation and validation
are in `shared/games`, without LVGL or platform dependencies. `shared/ui` owns the
preference codec/state and bounded single-producer/single-consumer storage slot.
SDL, files, POSIX threads, GPIO, panel commands and NVS live in platform backends.
Pages/widgets are created once. Sudoku uses fixed arrays and bounded recursion
only in its validation solver, not during GUI playback. Normal generation applies
small permutations without running an exhaustive search on the GUI thread.
Unchanged daily puzzles do not trigger once-per-second grid label reallocations.

The desktop retains its original messaging view/cache/controller. The S3 UI
coordinator links the shared pages without a messaging worker/cache; its envelope
opens an explicit unavailable entry. This remains the `s3_graphics` profile, not
the planned integrated `s3_device` profile. The existing radio/security boundary
is preserved. The sole controller integration is read-only status/error observation
in the simulator coordinator; message commands, crypto and delivery stay unchanged.

## Navigation and device controls

- Home: horizontal swipe/mouse drag changes personality exactly as before. No
  dot objects or additional Home navigation/Settings buttons are created.
- Mac: **S** opens Settings; **F2** opens Menu (Fn+F2 on media-key keyboards).
  Repeat/held keys and events from other windows are rejected. Focus loss clears
  held state. S with Ctrl/Alt/Command modifiers is not treated as this shortcut.
- S3: **Key3 on GPIO18**, active low, R18 10K pull-up. Press/release shorter than
  700ms opens Settings; release after at least 700ms opens Menu. Debounce is 30ms.
  A key held at boot must first be released. The platform task acquires the LVGL
  lock; no ISR calls LVGL, and a pending route request survives lock contention.
- Menu: Messaggi, Giochi, Impostazioni. Games contains **Mini Sudoku**.
- Settings Back: detail → section list → the page that opened Settings. This also
  works when Settings was opened from Sudoku. Sudoku Back returns to Games.

GPIO mapping was checked against the manufacturer's
[pin table](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16) and
[schematic, page 1](https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-2.16/ESP32-S3-Touch-AMOLED-2.16-Schematic.pdf).
BOOT/reset and PMU power keys are not repurposed. The actual board revision and
physical key response are still to be checked on the user's unit.

## Settings: actual backend support

| Section | macOS | S3 UI demo |
| --- | --- | --- |
| Wi-Fi | OS Wi-Fi/SSID/IP are not exposed; shows unavailable. | Radio is disabled; SSID/IP unavailable. |
| Network setup | Explicitly disabled “Configura rete” entry; no fake setup flow. | Same. |
| Relay | Actual connection events and last controller error when the messaging controller is active; UI-only has no connection data. Manual reconnect is unavailable. | Explicitly disabled in this firmware. |
| Display | Hardware brightness is unavailable and its slider is hidden. | Real BSP brightness command, 10..100%, queued outside GUI. Default 60%; preference survives restart when NVS is available. |
| Device | Product name, GUI version, logical `--device` ID and desktop system description. | Product name, real app descriptor version, GUI version, real internal/PSRAM free-byte snapshot; device ID unavailable rather than exposing a MAC/key. |
| Diagnostics | Existing controller error and file-backend error/status. | Display/NVS error/status; initialized display/LVGL/touch registration and button configuration. Registration is not a physical touch test. |

The status snapshot starts unknown/empty. Unexposed values remain unavailable;
no SSID, IP, relay health, device identifier, clock or error history is fabricated.
Only the latest available error is retained, not a persistent diagnostic log.
Backend callbacks copy snapshots/commands and do not wait for disk, radio or flash.
Brightness success means the backend accepted a queued request; subsequent status
shows the applied BSP reading and any error. Preference status distinguishes
pending, saved, failed/retrying and unsupported storage.

## Mini Sudoku and local day

The board has 16 cells, four 2x2 boxes and digits 1..4. Six initial clues cannot
be edited. All cells can be selected; entered conflicts are highlighted, and
“Canc” erases editable cells. Completion is derived by validating all rows,
columns and boxes. Tests solve the UI using the real LVGL pointer/keypad path.
At 480px each grid cell is approximately 55px square; keypad and Back stay inside
the round display. Responsive mouse navigation is also tested at 320/466px.

A checked six-clue seed with one solution is transformed by date-seeded digit,
band/stack, row/column and transpose symmetries. Each operation preserves Sudoku
constraints and uniqueness. Tests check all 4,383 dates from 2024 through 2035
and reject invalid calendar dates, altered clues and invalid cell values.
The same Gregorian YYYYMMDD always gives the same puzzle in this version;
different days can share a layout because the family is finite. There is no
external service or session-random puzzle choice.

Mac uses the real local host date/timezone, cached by its platform worker. S3
uses its system local time only if the year is 2024..9999. The demo currently
sets neither RTC nor network time, so a normal unconfigured S3 boot stays in
**Allenamento (senza data)**. It does not interpret the boot epoch as today's
puzzle. The onboard RTC/time-setting integration remains planned. A valid date
change is noticed on opening Sudoku or on the shared one-second timer; saved
progress is restored only for the matching date. The last dated puzzle and
undated practice are stored independently, so loss of a clock does not overwrite
dated progress. Only one dated puzzle is retained, not an archive of past days.

## Persistence and memory

The UI record is **64 bytes**: magic/version `FUI1`, brightness, validity bits,
big-endian local day, 16 daily cell values, 16 practice values, reserved zeros
and CRC32. No native struct layout is written. Decode validates length, checksum,
ranges, date and immutable clues before use. Conflicting user entries remain
valid unfinished progress. Completion is recomputed; selection is transient.
The puzzle algorithm and `FUI1` mapping must be versioned together if changed.
This record contains UI preferences/game values only, not messages or credentials.

GUI writes copy into a fixed atomic handoff, with no GUI mutex/spin or unbounded
queue. Changes are coalesced and submissions are rate limited to one per second.
In-flight edits remain dirty until the relevant result is acknowledged; failure
is reported and retried. The status timer only polls memory. Backend work:

- Desktop: `src/ui_platform.c` loads before GUI creation and owns an independent
  pthread. A 0600 temporary file is fully written/fsynced, renamed atomically,
  then its directory is fsynced. Bad/trailing records fall back to defaults and
  produce diagnostics; they are not automatically deleted. On clean shutdown,
  after the rendering loop ends, the latest edit is flushed even inside the
  coalescing interval. Abrupt process termination may lose not-yet-saved edits.
- S3: `graphics_platform.c` initializes only `ui_nvs`, opens namespace
  `falafel_ui`, key `state`, and commits in the app task outside LVGL. NVS init,
  read and commit errors are reported. There is no automatic flash erase.
  Physical restart/power-cut behavior has not been tested in this milestone.

Desktop default path is `.local/ui-<device>.state`, covered by the existing
`.local/` ignore rule. `--ui-state FILE` selects another path; its parent must
exist. The default `.local` directory is created if needed. Different simulator
IDs get different files; concurrent writers to the same file are not supported.

S3 adds a **24 KiB** NVS partition at 0x9000..0xEFFF, previously unused. Factory
app offset 0x10000 and size 0xFF0000 are unchanged. Existing C6 storage and all
other project partition tables are untouched. The updated table must be flashed
with the application; flashing only the app cannot create an absent partition.

| Final S3 SRAM build resource | Actual value |
| --- | ---: |
| App binary | 3,268,336 bytes |
| Free factory app partition | 13,443,344 bytes |
| Static DIRAM used / remaining | 80,575 / 261,185 bytes |
| Flash Data / Flash Code | 2,710,900 / 464,396 bytes |
| Native sprite payload | Unchanged: 2,528,255 bytes |
| One decoded frame / cache budget | Unchanged: 185,296 / 196,608 bytes |
| Internal draw buffers | Unchanged: 2 × 48,000 bytes |

Link-time remaining bytes are not runtime free heap. Additional widgets and NVS
allocations need physical heap/minimum/largest-block measurements on S3. The
RGB565/LZ4 pipeline still decodes 24 frames per turn and opens zero temporary
image layers in host tests. No runtime frame skipping/scaling policy changed.
The comparison PSRAM-control image was not rebuilt in this GUI milestone.

## Commands from repository root

```sh
cmake -S simulator -B build/simulator -DCMAKE_BUILD_TYPE=Debug
cmake --build build/simulator -j4
./build/simulator/falafel_simulator --device 41 --peer 42 --ui-only --display-size 480
```

Use S for Settings, F2 → Giochi → Mini Sudoku for the game. Existing messaging
runs still need their separate identity/mailbox/history arguments; `--ui-only`
never starts that controller or provisions messaging state.

```sh
ctest --test-dir build/simulator --output-on-failure
ctest --test-dir build/simulator-sage-san --output-on-failure
ctest --test-dir build/s3-graphics-host-large --output-on-failure
ctest --test-dir build/s3-graphics-host-large-san --output-on-failure
ctest --test-dir build/m3c2a-debug --output-on-failure
```

The existing sanitized and host trees above were built before their tests.
For clean host prerequisites/configuration, see the simulator/S3 READMEs.

```sh
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-sram \
  -DSDKCONFIG="$PWD/build/s3-graphics-sram/sdkconfig" \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python" \
  -DFALAFEL_INTERNAL_DRAW_BUFFERS=ON build size
```

No flash was performed. For the user's previously identified serial port, once
the board is connected and that port still exists, the manual next step is:

```sh
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics \
  -B build/s3-graphics-sram -p /dev/cu.usbmodem101 flash monitor
```

This writes the current partition table and UI firmware. Exit monitor with Ctrl+].
Then check Key3 short/long presses, five Home swipes in both directions, Settings,
brightness/restart, Sudoku edit/restart and clock-unavailable practice labeling.
Collect startup/error output, internal/PSRAM minima and warm rotation diagnostics.
No physical input, NVS durability, AMOLED brightness or performance result is
claimed from compilation or host fixtures.

## Files involved by phase

| Phase | Implementation/build/test files |
| --- | --- |
| 1 | `shared/gui/falafel_home.c`; `simulator/src/ui_navigation.c`; `experiments/esp32s3-graphics/main/graphics_gui.c`, `graphics_layout.h`; S3 `host/test_graphics.c`. |
| 2 | Added `shared/gui/falafel_router.c`, `falafel_settings.c`, `falafel_ui_backend.c`, `shared/include/falafel_ui_backend.h`; changed shared `falafel_gui.c`, internal/public headers. Added desktop `src/ui_platform.{c,h}`, changed `src/menu_button.c`, `main.c`, `ui_navigation.c`, simulator CMake. Added S3 `main/graphics_platform.{c,h}`, changed `graphics_gui.c`, `main.c`, main/host CMake and host interaction tests. |
| 3 | Added `shared/games/falafel_sudoku.c`, `shared/include/falafel_sudoku.h`, `shared/gui/falafel_games.c`, `test/test_sudoku.c`; extended router/state/backend headers, desktop/S3 coordinators/CMake and navigation/touch tests. |
| 4 | Added `shared/ui/falafel_preferences.c`, `falafel_preferences_codec.c`, `falafel_ui_storage_slot.c` and public preference/slot headers; completed both platform backends, shared settings/game lifecycle and source lists. Added `test/test_ui_preferences.c`, `test/ui_platform_probe.c`, `test/test_ui_platform.py`; extended S3 host fixtures and `partitions.csv`. |

Documentation reviewed/updated: root, simulator, S3 and firmware READMEs;
`docs/architecture.md`, `docs/build-profiles.md`, `docs/PROJECT_STATUS.md`,
`docs/CHANGELOG.md` and this document. The earlier sprite replacement audit
remains a record of that milestone, including its pre-GUI memory numbers.
No source asset was changed or removed during these GUI phases.
