# Sudoku 6×6 — implemented and software verified

Last verified: 2026-12-11. This replaces the earlier 4×4 Mini Sudoku, retaining
LVGL routing, platform backends, palette and existing personality/swipe behavior.
Sudoku is the only implemented minigame. No messaging, crypto, protocol, relay or
delivery implementation changed. No commit, push or device flash was performed.
A pre-change source checkpoint is `/tmp/falafel-before-sudoku6.tar.gz` for this
session; earlier uncommitted sprite/UI work was retained.

## Rules and state

The board has 36 cells, six rows/columns, six 2-row × 3-column boxes and digits
1..6. Initial clues are immutable. Every confirmed editable value is compared
with the verified solution, rather than only local row/column conflicts.

There are exactly four game states: `NOT_STARTED`, `PLAYING`, `PAUSED`, `WON`.
There is no loss state, error limit, three-error rule or error-based game over.

- A different wrong nonzero value increments the game's errors and lifetime
  total errors. Opening/dismissing a popup does not count an error. Recommitting
  the same unchanged value does not count again. Clearing a value does not add
  an error. Clearing and later confirming a wrong value is a new attempt.
- Correct-cell count is derived from all 36 current values against the solution,
  including initial clues. Correction and deletion update it without double count.
- A filled incorrect board remains playable. Only exact agreement in all 36
  cells enters `WON`. Editing is locked after victory until a new puzzle starts.
- Error/statistic counters are unsigned 64-bit, saturating at representational
  capacity instead of wrapping; saturation never blocks play or causes a loss.
- “Nuova”/“Nuova partita” asks before replacing a playing/paused game. The
  confirmation pauses time; “Continua partita” preserves the game and resumes
  previously running play, while “Inizia nuova” confirms replacement. An unstarted
  or won game can be replaced immediately. Confirming creates a different puzzle
  and resets that game's values/errors/time. Personal statistics remain. Abandoning a started unfinished
  game resets the completion streak; skipping an unstarted puzzle does not.

Statistics include games actually started, completed games, best time, last win
time/errors, lifetime errors and consecutive completion streak. A persisted
victory marker makes the statistics effect idempotent. Rendering, reopening a
won page, or restoring the same record never increments them again.

## Offline hard puzzle selection and mathematical verification

`falafel_sudoku_puzzles.c` contains 16 offline-produced seed puzzles and their
solutions (9–12 clues). All are exhaustively checked to have exactly one
solution. Each remains unsolved after applying naked singles and hidden singles
to exhaustion, leaving 11–24 empty cells in the seed audit. This is the documented
operational criterion for the “Difficile” label, not a universal human rating.

Runtime selection visits all 16 base layouts before returning to a base. A
persisted sequence and 16-entry recent-ID list survive restart. Each ID selects
one seed and deterministic digit, band, row, stack and column permutations.
These preserve 2×3 boxes and uniqueness; transpose is not used. New IDs vary
symmetries and avoid immediate/frequent base-layout repetition. There is no
random unvalidated grid generation or network dependency.

Normal GUI generation performs only small permutations. The bounded MRV solver
and single-candidate difficulty checker run in host validation/tests, not on the
GUI thread. An independent Python audit exhaustively checks all 16 C seed tables
and agrees with the stored complete solutions. C tests check 512 transformed
puzzles for validity, determinism, unique solution and the difficulty criterion.

The local date seeds the first selection when available and is retained as
provenance. A date change does not discard an active puzzle. Unlike the earlier
4×4 milestone, the new game is not restricted to one puzzle per day. On an S3
without a configured clock, fully functional offline games still work; a clock
or external service is not required for gameplay or monotonic elapsed time.

## Shared LVGL interface

The game page shows “Sudoku”, elapsed time, correct cells `/36`, errors, a large
centered board, “Indietro” and “Nuova”. Board width is 70% of the diameter: 336px and 56px/cell at 480px
(previously 307px and about 51px/cell). Block boundaries are thicker cream separators.
Typography uses the existing Montserrat 14/16/22/28 fonts and sage/cream/orange palette.
The bounded status line uses the smaller font at 320px and scrolls overlong
values inside the central chord; the victory text has a bounded scrollable
viewport so long counters cannot overlap its action buttons.
The other GUI views were subsequently refined; see [current UI](gui-release-readiness.md). The grid digits are
28px at 466/480 (previously 22) and 22px at 320 (previously 16). Title/status
move above the centered square; the two footer buttons move below it, retain
an enlarged click area, and use 14px labels on the 320px prototype. Grid geometry
comes from the shared layout helper, also used to test every popup position.
The 70% square is close to the theoretical 70.7% maximum inside a circle; all
actual grid/control corners are checked for containment. Montserrat 28 is
explicitly enabled in the S3 defaults/host config; existing embedded sdkconfigs
must enable `CONFIG_LV_FONT_MONTSERRAT_28=y` before rebuilding.

There is no permanent number keypad. Selecting an editable cell highlights it
and opens a popup with six number buttons, “Canc” and a close key. Confirming a
choice closes it. Tapping the transparent outside backdrop closes it and consumes
the tap, leaving values/errors unchanged. Given cells can highlight peers/equal values without starting the clock; neither
givens nor won boards can open an editing popup. At 480px number targets are approximately 56×48px.

A small pure-C layout helper considers nearby right/left/below/above placements
and a central fallback. It checks all four popup corners against the circular
screen, not only the rectangular window, and keeps the popup below the header. Tests cover all 36 grid positions at
320, 466 and 480px. Real SDL/LVGL mouse tests also cover popup input/dismissal,
background/foreground lifecycle, victory and New at all three diameters.

Victory uses one eagerly created panel, with “Complimenti!”, elapsed time, error
count, best time, a new-record message when applicable, “Nuova partita” and
“Torna ai giochi”. No statistics are updated in render callbacks. Returning to
a restored won game displays the same result with the grid still locked.

## Timer and suspension

The first editable-cell interaction starts the clock and increments games-started
once. Looking at an unstarted puzzle does not start time. All timing functions in
the engine accept an injected 64-bit monotonic timestamp; tests use exact values
and do not depend on SDL rendering speed.

Leaving Sudoku, including opening Settings/Menu, pauses the game. Returning
resumes a paused game without incrementing games-started. Victory stops elapsed
time permanently for that game. The display uses `MM:SS`, or `HH:MM:SS` when
needed. A 250ms LVGL timer updates only changed status text; it does not sleep,
perform storage I/O or solve puzzles.

Desktop uses `CLOCK_MONOTONIC`, S3 uses `esp_timer_get_time()`. SDL window focus,
minimize and application background/foreground events call a GUI-thread suspend
hook. A missed/unobserved event is handled conservatively: a GUI sampling gap
over two seconds is treated as unresponsive/suspended time and excluded, then
play resumes at the current timestamp. This also excludes long debugger stalls.
The shared suspend hook is available to future S3 power-management integration;
this demo does not itself configure automatic sleep. Physical sleep behavior has
not been tested in this milestone.

Absolute monotonic anchors are not persisted. A running snapshot restores as
`PAUSED`, preserving only accumulated elapsed time. Time while the process is
closed or the device is rebooting is never added.

## Persistence and migration

The existing bounded atomic slot, desktop storage pthread and S3 UI-only NVS
backend are reused. The record is now **512 bytes**, magic/version `FUI2`, with
explicit endian encoding and CRC32:

| Offset | Content |
| --- | --- |
| 0..23 | Version, brightness, game/state/victory flags, puzzle ID, date, next sequence and recent count |
| 24..59 | 36 player values |
| 60..75 | 64-bit game errors and elapsed milliseconds |
| 76..131 | Seven 64-bit statistics |
| 132..195 | 16 recent puzzle IDs |
| 196..259 | Preserved legacy 64-byte `FUI1` record, when migrated |
| 260..507 | Reserved zeros |
| 508..511 | CRC32 |

Puzzle ID reconstructs clues and the solution from the versioned verified catalog.
Decode checks length, CRC, reserved fields, enum/ranges, date, sequence/history,
clue immutability and statistics/victory consistency. Changed catalog/ID semantics
require a format version change. Game values, statistics and victory marker are
saved together, preventing a half-updated victory/statistics transaction.

Valid older 64-byte records migrate in memory: brightness is preserved and the
entire original record is archived byte-for-byte in the new record. Old 4×4 cell
values are not invented as 6×6 progress; the new game starts unstarted. The archive
remains available in the new file/blob. Unknown/corrupt formats report an error
and fall back to defaults without automatic erase.

The desktop default remains `.local/ui-<device>.state`; `--ui-state FILE` can
select another path. Files are mode 0600, written/fsynced to a temporary file,
renamed, then the directory is fsynced. The GUI only hands off a bounded snapshot.
Clean shutdown pauses and flushes the latest game after rendering stops. S3 uses
namespace `falafel_ui`, key `state`, in the unchanged `ui_nvs` partition.
No message, key, credential or delivery state is stored in this record.

Saves are coalesced/rate limited to one submission per second; running elapsed
time is checkpointed every five seconds. Write errors remain visible and retry;
each retry gets a distinct ticket so stale acknowledgements cannot mark newer
edits saved. Abrupt termination can lose not-yet-committed edits/time. CRC and
atomic records prevent treating a partial record as a valid completed game;
physical power-cut/NVS endurance and immediate reset timing remain unverified.

## Tests actually executed

| Requirement | Evidence |
| --- | --- |
| Valid 6×6 / one solution / hard | C `sudoku_logic`: 512 deterministic transforms; Python `sudoku_catalog_audit`: all 16 seeds independently |
| Correct win / wrong full board | Engine tests fill a wrong board, then correct the last value; exact solution is required |
| Continue after 3, 10, 100 errors | Engine checks thresholds and plays through 1,024 errors; LVGL pointer test plays through 100 |
| No duplicate error on same value | Engine and pointer popup tests recommit unchanged wrong values |
| Correct-cell count / clear / fixed clues | Pure engine count assertions, protected givens and real pointer erase/solve |
| Popup open/input/close/outside | Real SDL flow at 320/466/480 and LVGL pointer integration |
| Popup edges | Pure geometry: 108 positions; LVGL circle checks on all editable cells at 480 |
| Pause/resume/suspension | Deterministic engine timestamps; SDL lifecycle test; injected long-gap test |
| Restart / personal records | Real desktop backend in independent processes, including completed-game replay |
| Victory exactly once / locked board | Repeated stats effect/render/restore tests; post-win edits rejected |
| Navigation / five personalities | Full circular GUI smoke, responsive menu/settings/game tests and S3 touch/rotation suite |

Final executed results:

- Full functional baseline (2026-12-10): macOS **13/13 normal and 13/13 ASan/UBSan PASS**.
- UI refinement (2026-12-11): macOS rebuilt, full **13/13 normal and 13/13
  ASan/UBSan PASS**, including the refined message view and all three diameters.
  Confirmation cancel/resume/replace and given-cell highlighting are covered.
  Updated snapshots were inspected; native Cocoa/Metal flow passed (25ms maximum
  GUI-loop gap observed in that run).
- S3 host compiled; **6/6 normal and 6/6 ASan/UBSan PASS**.
- Existing root regression suite: **20/20 PASS**.
- Native macOS Cocoa/Metal navigation/Sudoku run PASS: popup, background/foreground,
  victory, New and clean shutdown. Recorded maximum GUI-loop gap: 24ms.
- Popup/victory/board snapshots at 320/466/480 inspected.
- ESP-IDF 5.5.6 S3 build and size/partition checks PASS; `git diff --check` PASS.
- macOS LeakSanitizer is unavailable. No physical S3 flash or validation was run.

## S3 resource results and remaining acceptance

| Resource | Current result |
| --- | ---: |
| Firmware `.bin` | 3,315,008 bytes |
| Free factory app partition | 13,396,672 bytes |
| Static DIRAM used / remaining | 82,023 / 259,737 bytes |
| `.data` / `.bss` | 14,156 / 5,512 bytes |
| Flash Data / Flash Code | 2,749,636 / 472,336 bytes |
| UI record | 512 bytes, previously 64 |
| Native sprite payload / decoded frame | Unchanged: 2,528,255 / 185,296 bytes |
| Image cache / internal partial draw buffers | Unchanged: 196,608 / 96,000 bytes |

The enlargement added 37,392 flash bytes for Montserrat 28; the subsequent
shared UI refinement adds 2,432 binary bytes and 64 static DIRAM bytes. The LVGL adapter
still uses its default 8KiB task stack. No exhaustive solver runs on that task.
Link-time remaining bytes are not runtime free heap; the additional widgets and
NVS work need actual S3 heap/stack high-water and responsiveness measurements.
The PSRAM-control variant was not rebuilt in this milestone.

Next: flash the SRAM UI image manually, exercise popup targets near the physical
circle, deliberately enter/correct over 100 errors, complete a puzzle, verify
brightness/game/record restart restore, and record heap/stack/latency diagnostics.
No display colors, physical touch precision, NVS power-cut durability or hardware
performance result is inferred from host tests or compilation.

## Run and reproduce

From repository root:

```sh
cmake --build build/simulator -j4
./build/simulator/falafel_simulator --device 41 --peer 42 --ui-only --display-size 480
```

F2 → Giochi → Gioca a Sudoku (or Riprendi Sudoku / Rivedi risultato). Tap an editable cell to enter a digit. S opens Settings and
pauses the game; Back returns and resumes. Existing identity/mailbox/history
arguments still apply when starting the messaging-enabled simulator.

```sh
ctest --test-dir build/simulator --output-on-failure
ctest --test-dir build/simulator-sage-san --output-on-failure
ctest --test-dir build/s3-graphics-host-large --output-on-failure
ctest --test-dir build/s3-graphics-host-large-san --output-on-failure
python3 tools/verify_sudoku_catalog.py
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-sram build size
```

The existing configured trees were rebuilt before those tests. See build-profile
and S3 prerequisite docs for a clean checkout. For the user's previously selected
serial port, after reconnecting and confirming that it is still correct:

```sh
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics \
  -B build/s3-graphics-sram -p /dev/cu.usbmodem101 flash monitor
```

This command is provided for manual testing; the agent did not run it.

## File inventory for this milestone

- Engine/API: `shared/include/falafel_sudoku.h`, `shared/games/falafel_sudoku.c`.
- Added catalog/validation and statistics modules:
  `shared/games/falafel_sudoku_puzzles.c`, `falafel_sudoku_stats.c`.
- Shared view/router: `shared/gui/falafel_games.c`, `falafel_router.c`, internal
  and public GUI headers. Added `falafel_sudoku_layout.c` and its public header.
- Persistence: preferences header/state/codec, backend interface, atomic slot;
  desktop `src/ui_platform.c` and S3 `main/graphics_platform.c`.
- Desktop lifecycle: `src/menu_button.c`, `main.c` (pause on clean shutdown).
- Build lists: simulator and S3 main/host CMake files.
- Tests: `test_sudoku.c`, `test_ui_preferences.c`, `ui_platform_probe.c`,
  `test_ui_platform.py`, simulator navigation and S3 host interaction tests.
- Added independent audit: `tools/verify_sudoku_catalog.py`.
- Documentation: root/simulator/S3 READMEs, architecture, build profiles, status,
  changelog, historical GUI guide note and this guide.

No sprites or other minigames were added/changed. Other screens were later
refined in the [UI acceptance milestone](gui-release-readiness.md), preserving
their backend behavior. The prior 4×4 implementation was replaced in place,
not kept as a second active game.
