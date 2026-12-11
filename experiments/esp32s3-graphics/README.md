# ESP32-S3 UI demo (s3_graphics)

2026-12-11 UI refinement: consistent titles/Back and primary actions, real unread
badge, readable Settings rows, larger desktop message bubbles, Sudoku peer/value
highlighting, resume card, protected New-game flow and clearer victory metrics.
The 336px grid, sprites/swipes and backend protocols remain. Full macOS 13/13
and S3 host 6/6 pass normal and ASan/UBSan; root regressions 20/20 pass; native
Cocoa/Metal flow and S3 build pass. Physical S3 acceptance is pending.
See [current UI, resource results and remaining acceptance](../../docs/gui-release-readiness.md).

Current Sudoku milestone (2026-12-10): shared offline hard 6x6 Sudoku is
implemented with 2x3 blocks, popup-only input, unlimited errors, exact 36-cell
victory, monotonic pause/resume timing, records and versioned file/NVS restore.
Home, five personalities and swipe/rotation are unchanged. macOS tests 13/13
normal and ASan/UBSan; S3 host tests 6/6 normal and ASan/UBSan; root 20/20;
S3 build and native Cocoa/Metal flow pass. Hardware validation remains open.
See [rules, migration, test matrix and commands](../../docs/sudoku.md).



Official build profile: `s3_graphics`; use
`python3 tools/build_profile.py s3_graphics -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python"`
after the prerequisites below. It uses a fresh `build/profiles/s3_graphics`
and its own sdkconfig. The project remains here, with the shared five-personality asset set, unchanged
partitions and default draw-buffer policy. `s3_device` is explicitly unavailable.
See [build foundation verification and host CI](../../docs/build-profiles.md).
The profile does not make current sram-v5 physically verified.

Software verification updated 2026-12-10: five personalities/120 Blender
PNGs are integrated; current normal and ASan/UBSan host tests pass 6/6, and the S3 SRAM
build fits flash. The label top is now y=422 to clear Tabacchino; stage size,
cache, touch and frame timing are unchanged. [Asset replacement audit (before the shared UI milestone)](../../docs/sprites.md).
Hardware traces below describe the older three-personality assets only.

Previous hardware evidence: The user confirms opaque-v3 now works well on the
Waveshare ESP32-S3-Touch-AMOLED-2.16: nine supplied traces report **527–543 ms**,
all with 24 frame steps. The user then requested a larger character and text and
selected +30–35%. The new **large-v4** profile uses approximately **+30% character
size**, 24px personality labels and larger envelope/dots. The user has now run
it on the board: **six large-v4 traces report 778–802 ms, all with 24 steps and
105 flushes**. This meets the software release-to-render budget on this run;
final DMA/scanout and long-term/visual acceptance remain separate checks.
PCB revision remains unrecorded.

The current **sram-v5** experiment preserves the large stage (with the label
clearance adjustment above) and all 24 frame
steps, but requests the two 48,000-byte draw buffers in internal SRAM instead of
PSRAM. Sprite/cache policy stays unchanged. A compiled **psram-control-v5** uses
the same initialization with external draw buffers for comparison. Both are
software-verified, **neither has been flashed or timed by the agent**; the supplied
778–802 ms traces remain large-v4 evidence, not proof of a v5 speedup.

## Hardware and dependency audit

The original repository supplied no selected display/touch board. Hardware was
identified before driver integration from the user's product link/confirmation,
the [manufacturer documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16)
and the [official LVGL example](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16/tree/4608af93877ae11e9609d49efce1d3500a3f4788/examples/esp-idf/02_lvgl_demo_v9).

| Item | Selected profile |
| --- | --- |
| MCU | ESP32-S3R8, 240 MHz |
| Flash | 16 MiB, QIO selection, 80 MHz; IDF auto-detect emits a DIO boot header |
| PSRAM | 8 MiB octal, 80 MHz, boot memory test, integrated with malloc |
| Display | CO5300, 480 × 480, QSPI at 40 MHz, RGB565 |
| Display pins | CS=12, CLK=38, D0=4, D1=5, D2=6, D3=7, reset=39 |
| Touch | CST9220; vendor CST9217-compatible driver, I2C address 0x5A |
| Touch pins | SCL=14, SDA=15, INT=11, reset=40; reset/interrupt active low |
| Orientation | Vendor default: swap XY, mirror Y |
| Brightness | AMOLED command 0x51 via BSP, 60%; no backlight GPIO |
| Console | Native USB Serial/JTAG, GPIO19/20 |

ESP-IDF 5.5.6 is activated using the existing isolated wrapper. The S3 Xtensa
toolchain was added alongside the existing C6 tools. `firmware/sdkconfig` is
C6/2 MiB despite the old S3 target in `firmware/sdkconfig.defaults`; neither is
used or modified here. This project has its own config, partition table and build.

Direct dependencies are pinned to LVGL 9.4.0 and Waveshare BSP 2.0.1;
`dependencies.lock` also pins transitive hashes/versions, including CO5300 2.2.0,
touch CST9217 2.0.0 and esp_lvgl_adapter 0.6.4. Managed sources are ignored.
No custom controller driver or guessed GPIO mapping is introduced.

BSP 2.0.1 wraps `esp_lv_adapter_lock()` (an error code) in a boolean return,
turning success into false. The demo uses `esp_lv_adapter_lock(-1)` directly
and checks `ESP_OK`. The BSP's display path does not configure AXP2101 rails;
this follows the official graphics example, with no PMU/charging changes.
Power-up behavior must still be checked on the actual board, initially on USB.

## Reused GUI and behavior

The S3 coordinator preserves the optimized Home adapter and links the same
router, Settings, Games, Sudoku and backend interface as macOS. Pages are created
once; only the selected page is shown. No software circular mask is added.
Home has no navigation dots. The envelope opens an explicit messaging-unavailable
entry; no message cache, controller, transport, TLS or radio is linked into this
UI path. Menu provides Games and Settings using the common LVGL components.

`main/main.c` starts display/touch, initializes UI-only NVS before page creation,
creates views under the LVGL lock and polls `graphics_platform.c` every 20ms.
Key3/GPIO18 is active low with R18 10K pull-up, verified against the
[Waveshare pin table and schematic](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16).
A short release opens Settings; >=700ms opens Menu. Debounce is 30ms; a key held
at boot must first be released. Navigation waits in the platform task for the
LVGL lock, never in an ISR. BOOT/reset and PMU power keys are not repurposed.

The platform task applies queued brightness commands (10..100%) under the adapter
lock and performs NVS commits outside the GUI. A 512-byte FUI2 record stores
brightness, current 6x6 game, statistics and legacy data in namespace `falafel_ui` of
partition `ui_nvs`, offset 0x9000, size 0x6000. The factory app remains at 0x10000
with size 0xFF0000. Default brightness is 60%; the saved preference is restored
at startup. NVS errors are exposed, with no automatic erase or reset.

The system local date is exposed only when its year is 2024..9999. This demo
does not yet synchronize the onboard RTC or establish time over the network;
unconfigured S3 boots still have fully functional offline 6x6 games. Date is
optional selection provenance; active puzzles are never discarded at midnight.
Monotonic elapsed time, error counts, records and game values persist independently
of calendar time. See [the Sudoku guide](../../docs/sudoku.md).
Physical button, brightness, restart/power-cut persistence, touch, heap and timing
validation are outstanding. Host date/brightness fixtures are explicitly test-only.

Display startup retains the BSP CO5300 commands, 40 MHz QSPI, RGB565 byte swap,
touch orientation (swap XY/mirror Y), two 50-row draw buffers and no-TE partial
mode. The 428px sprite stage, one-frame LZ4 cache and all 120 PNG sources remain
unchanged. Heap diagnostics still run every ten seconds and rotation diagnostics
record release-to-render time, frame steps, render/flush time and flush count.
See [current UI architecture and verification](../../docs/gui-phase2.md).

Home is initially Taxi at frame 0. A horizontal drag of at least 50 pixels
starts a full 24-step turn. Left selects the next personality and decrements the
frame index; right selects the previous personality and increments it, modulo
24. Selection is bounded: Taxi → Cuoco → Promemoria. The outfit changes at rear
frame 12; the personality commits once at completion. The current angle is
retained, busy gestures are discarded, and vertical gestures are ignored.
The target remains 280 ms; slow rendering extends playback without dropping
indices. There is no continuous idle animation. Opaque-v3 hardware results are recorded
below, including the subsequent large-v4 run.

The fixed device profile lives in `main/graphics_layout.h`, read by both the C
adapter and asset converter. Its layout is:

| Element | large-v4 setting | Previous opaque-v3 |
| --- | --- | --- |
| Logical character stage | 428px, centered 24px below screen center | 329px, +32px |
| Personality label | Montserrat 24, top y=422 | Montserrat 16 |
| Envelope | 56×48 at y=32, 22px symbol | 44×40, 18px symbol |
| Personality dots | 7px, 18px center spacing, y=449 | 5px, 14px spacing |

Only the stage grows; original outfit proportions are uniform across all poses.
The resized common crop clears the envelope by at least 8px and the title by
at least 16px in the real renderer tests. Entire image/control/title/dot bounds
fit inside the 480px circular area. The simulator layout is unchanged.

## Assets and memory

`tools/embed_assets.py` in this demo now derives all 120 sprites from the original
`shared/assets/sprites/{taxi,cuoco,promemoria,parrucchiere,tabacchino}/frame_00..23.png`.
Pillow 12.0.0 applies one common Lanczos resize into the native 428 × 428 logical
Home stage, approximately 30% larger than the accepted 329px version. One common
alpha-bounds union across all frames, plus a one-pixel
margin, removes empty borders: the actual images are **296 × 313 at offset
(66,43)** in that same stage. Every pose/outfit keeps the same crop and placement;
body proportions and the hat/car/pencil positions are retained. The demo adapter
applies the generated offset at native scale=256 after shared Home creation.

The converter reads `FALAFEL_COLOR_SAGE` from the shared theme header and composites
alpha onto that flat background before RGB565 quantization. There is **no runtime
alpha blending**. Theme/layout-header dependencies and generated preprocessor guards
prevent a stale background rectangle when colors change. LZ4 4.4.5 creates raw
blocks with LVGL v9's 12-byte compression header. The new source PNGs are kept byte-identical to the export; generated C stays in build output.

LVGL's built-in LZ4/bin decoder is enabled; LodePNG is disabled. A **192 KiB decoded
cache** retains one cropped frame across the 50-line partial draws; a new frame
evicts the previous one. During replacement two decoded buffers may briefly
coexist. Neither all 120 frames nor both full outfits are predecoded. The fixed
flat layout places visible artwork inside the circular area, so disabling the
software circular clip removes temporary ARGB layers without changing framing.
The host regression asserts **zero temporary layer decoder opens** during turns.

| Resource | Current sram-v5 build |
| --- | ---: |
| 120 RGB565/LZ4 sprites, 296 × 313 | 2,528,255 compressed bytes in flash |
| One decoded cropped frame | 185,296 bytes, plus alignment/decoder metadata |
| Cache budget | 196,608 bytes, one frame retained |
| Adapter-owned partial RGB565 buffers | 2 × 480 × 50 × 2 = 96,000 bytes in internal SRAM, verified at startup |
| Factory app partition | 0x10000..0xFFFFFF, 16,711,680 bytes |
| Final `.bin` including shared UI and sprites | 3,315,008 bytes (current SRAM build) |
| Free app partition space | 13,396,672 bytes (80%) |

The initial PNG version had 151 PNG decoder opens per turn and a user-reported
~20-second duration. The alpha/LZ4 version reduced that to 24 sprite decodes but
still opened **151 temporary clipping layers**, with 126 flushes and 5,415,570
transferred bytes per turn in the host reproduction. The opaque/cropped version
retains 24 sprite decodes and removes those layers. The small opaque-v3 used
80 flushes/~2.55 MB per turn and is now user-tested. Large-v4 uses **105 flushes
and ~4.23 MB per turn**, asserted below 5 MiB. This added payload is the cost of
the larger image. Subsequent supplied hardware traces measure 778–802 ms for
release-to-render; the host payload count alone was not a latency guarantee.
Host counts exclude the BSP's two-pixel panel-area rounding and are not physical
bus/frame-rate measurements.

The previous binaries remain locally as `build/s3-graphics-png-baseline.bin` and
`build/s3-graphics-lz4-alpha-baseline.bin`; the accepted small opaque image is
`build/s3-graphics-opaque-v3-baseline.bin`. No clock, controller driver or physical
bus timing has been changed. The 280 ms schedule remains; hardware acceptance
requires a visibly complete turn below one second with all 24 frame steps.

There is one software draw unit. LVGL uses libc allocation with large allocations
directed toward PSRAM (16 KiB internal allocation threshold); 64 KiB internal
memory is reserved for internal/DMA needs. Compressed rodata stays in flash.
Adapter staging, tasks and drivers add dynamic memory costs; the device Home
path avoids the previous circular clipping layers.
Large-v4 now has six sub-second release-to-render traces and stable post-warmup
heap samples as described below. Stack margin, full transient allocation behavior,
final scanout and long-run fragmentation still need extended checks. Short stable
samples of either profile do not certify endurance.

The isolated 16 MiB partition table contains one factory app, no OTA or data
partition. It is unchanged by the performance fix; no erase or repartitioning
is required to update an already flashed graphics demo. The C6 storage layout
is not reused, and no existing device-data migration is provided.

## Draw-buffer memory experiment

`FALAFEL_INTERNAL_DRAW_BUFFERS` is a CMake option, default `ON`. The startup
module changes only the display profile's `use_psram` choice compared with the
BSP defaults. The adapter owns/frees the two buffers; the app does not replace
LVGL buffers after initialization or patch managed vendor components. RGB565
partial mode and even-start/odd-end panel rounding are retained.

Before starting the LVGL task, the app audits **both actual buffer descriptors**:
480×50, RGB565, 960-byte stride, 48,000 bytes each, distinct nonoverlapping storage,
4-byte-aligned starts. It checks memory class at each buffer's first and last byte.
SRAM mode requires internal, byte-accessible, DMA-capable memory and rejects any
external pointer. Control mode requires external byte-accessible memory. This
read-only audit uses pinned LVGL 9.4's private display structure because its
public API does not expose both buffers; review it when upgrading LVGL.

Successful SRAM startup must print:

```text
DRAW_BUFFERS verified=internal_dma count=2 rows=50 bytes_each=48000 ...
Home ready: sram-v5 ...
```

This reserves 96,000 bytes of raw internal draw storage instead of the prior
PSRAM storage, plus allocator/header overhead. The 64 KiB SDK internal reserve,
libc/PSRAM allocation threshold and 192 KiB decoded-image cache are unchanged.
Internal free/minimum/largest-block readings must be observed under repeated
swipes. The buffer audit is a runtime gate, **not an already executed hardware
measurement**. There is no silent fallback to PSRAM on allocation/audit failure.
Startup failure stops the attempt and deinitializes adapter-owned objects; BSP
peripheral handles can remain allocated until reset. Startup is once per boot,
not a supported hot retry/reconfiguration path.

The `OFF` control emits `verified=psram_control` and `Home ready: psram-control-v5`.
It uses the same app-level startup/configuration as v5 SRAM, isolating the memory
choice for a hardware comparison. It is also untested on the device. The older
known large-v4 binary is preserved as `build/s3-graphics-large-v4-baseline.bin`.

## Build without a board

Run from the repository root. Install asset tools into an isolated build venv:

```sh
python3 -m venv build/s3-assets-env
build/s3-assets-env/bin/python -m pip install -r experiments/esp32s3-graphics/tools/requirements.txt
```

If the S3 toolchain is missing, add it to the existing isolated IDF environment:

```sh
bash tools/with-idf-5.5.6.sh python .cache/sec002/esp-idf-v5.5.6/tools/idf_tools.py install --targets esp32s3
```

Use a new build **and a new sdkconfig path** to enable the LZ4/bin decoder.
Existing generated configs retain old decoder/font settings when defaults
change. The large layout requires Montserrat 22/24 and rejects stale font
configurations. Use the explicit `ON`/`OFF` option below rather than assuming an
old build directory still represents its original firmware.

```sh
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-sram \
  -DSDKCONFIG="$PWD/build/s3-graphics-sram/sdkconfig" \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python" \
  -DFALAFEL_INTERNAL_DRAW_BUFFERS=ON build
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-sram size
```

Outputs: `build/s3-graphics-sram/falafel_s3_graphics.{elf,bin,map}`, bootloader and
partition table. IDF checks bootloader/app partition fit as part of the build.
On restricted macOS environments the Component Manager may need process-list
access during configuration. No serial port is opened by these commands.

To build the comparison image or return to PSRAM draw buffers without changing
source/configuration manually:

```sh
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-psram-control \
  -DSDKCONFIG="$PWD/build/s3-graphics-psram-control/sdkconfig" \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python" \
  -DFALAFEL_INTERNAL_DRAW_BUFFERS=OFF build
```

Host integration tests use LVGL 9.4.0, real LZ4 decoding, two RGB565 partial
buffers, the same panel-rounding function and a simulated LVGL pointer. SDL, radio and messaging are unnecessary:

```sh
cmake -S experiments/esp32s3-graphics/host -B build/s3-graphics-host-sram -G Ninja \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python"
cmake --build build/s3-graphics-host-sram -j4
ctest --test-dir build/s3-graphics-host-sram --output-on-failure

cmake -S experiments/esp32s3-graphics/host -B build/s3-graphics-host-sram-san -G Ninja \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python" -DFALAFEL_ENABLE_SANITIZERS=ON
cmake --build build/s3-graphics-host-sram-san -j4
ctest --test-dir build/s3-graphics-host-sram-san --output-on-failure
```

For offline reuse of an already fetched source, append
`-DFETCHCONTENT_SOURCE_DIR_LVGL="$PWD/build/simulator/_deps/lvgl-src"` to configure.

Executed 2026-12-09: SRAM and PSRAM-control S3 builds/size checks PASS; normal
host CTests **2/2** and ASan/UBSan CTests **2/2** PASS. The graphical integration
retains all 120 decoder hashes, ten 24-step turns, busy/bounds/rear-outfit policy,
large-layout fonts/circle/gap checks, one-frame cache and zero temporary layers.
With double buffers and panel rounding, host turns remain at 105 flushes/~4.25 MB
below the 5 MiB guard. Timing tests use synthetic ticks, including delayed flushes;
they do not measure SRAM speed on S3. All three rendered front-pose captures are
byte-identical to the large-v4 host baseline.

The added admission test operates on real host LVGL display/buffer objects and
checks both ends of both buffers using a modeled memory-class predicate. It
rejects a second-buffer fallback, null/single/aliased/short buffers and wrong
color format. Every in-panel single-pixel location is checked for legal CO5300
rounding. These tests do **not** execute ESP32 memory-capability APIs, FreeRTOS,
BSP peripheral initialization, physical IRQs or DMA. Actual SRAM location and
speed need the boot diagnostic and on-board run.

Both compiled CMake definitions and distinct boot markers were verified; images
fit the unchanged partition table and preserve the generated sprite data. ELF
inspection found graphics/startup/audit/LZ4 symbols without LodePNG, radio/TLS,
Falafel crypto/mailbox/relay symbols. No sanitizer diagnostics; existing host
linker warnings remain. Prior large-v4 visual captures were inspected; v5 has
pixel-identical output. `git diff --check` passes.

The unchanged desktop path was rebuilt and its graphical CTests pass 4/4 normal
(smoke plus navigation at 320/466/480). Original preparation also passed 4/4
sanitized simulator tests, and all 72 source
PNGs passed CRC/header/scanline validation. The simulator still uses its original
PNG pipeline; this correction changes only a comment in shared Home.

For optional actual-render captures, set `FALAFEL_GRAPHICS_CAPTURE=/tmp/falafel`
when running `build/s3-graphics-host-sram/graphics_test`. It writes PPM snapshots
for the three final front poses. These are host pixels, not photos of the panel.

## Hardware results and manual acceptance

The supplied [opaque-v3 user log](evidence/opaque-v3-user-run-2026-12-07.txt) records
nine rotations at 527–543 ms, 24 steps, 80 flushes, render time 508–519 ms and
flush-wait time 26–32 ms. The user confirms acceptable visual behavior. Three
memory samples are identical: internal free 293,335 B, PSRAM free 8,186,848 B,
largest PSRAM block 8,126,464 B, minimum total free 8,263,764 B. No drift appears
in this short sample; it does not certify long-term stability or final scanout.
These are **small opaque-v3 results, not large-v4 performance evidence**.

The subsequent [large-v4 user log](evidence/large-v4-user-run-2026-12-07.txt) records
six rotations at **778–802 ms** (mean 790.3 ms), every one with 24 steps/105 flushes.
Render time is 761–784 ms and explicit flush-wait time 0–3 ms. Boot identifies
large-v4, 8 MiB PSRAM, QIO flash mode, CST9220 chip type `0x9220` and 480×480 touch
resolution. No error-level messages or reboot appear in the supplied excerpt.

The initial heap readings change during warmup; internal free temporarily falls
to 245,647 B and recovers. At 22.299/32.299/42.299/52.299 seconds the readings
are identical: internal free 293,275 B, PSRAM free 8,117,216 B, largest PSRAM block
7,995,392 B, minimum total free 8,124,368 B. This is a stable 30-second observed
window after warmup, not proof of no leaks over long operation.

Source inspection explains the warning messages without changing drivers:
- CO5300 warnings arise while applying the BSP's external panel init sequence.
  The supplied run continues to successful display/touch/task startup.
- IDF prints the I2C pull-up warning whenever internal pull-ups are disabled; it
  does not measure or report the absence of external pull-up resistors.
- LVGL's gesture recognizer is disabled, but shared Home recognizes horizontal
  swipes from the registered single-point pointer events. That warning does not
  disable this demo's swipes.

Large-v4 measured render timing is now evidenced. Readability/all-outfit visual
approval, final panel scanout, repeated cold starts and long-run stability remain
manual acceptance work; no additional firmware update is needed for this log.

Confirm the board marking/revision matches this profile and choose its USB
serial port. The user confirmed the model; the PCB revision and host port are
still unrecorded. Build completion does not validate flash/PSRAM electrically.

For the SRAM experiment, update only the app using the
same S3 USB port. The partition table is byte-identical; no erase is needed:

```sh
FALAFEL_PORT=/dev/cu.REPLACE_WITH_BOARD_PORT
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-sram -p "$FALAFEL_PORT" app-flash monitor
```

For a first installation on a factory board, use `flash monitor` instead of
`app-flash monitor`; this writes the demo bootloader, partition table and app.
Do not use the C6 port/build. The agent has performed no flash, erase, serial
monitor, commit or push; the user reports running initial, alpha/LZ4, small opaque-v3 and large-v4 builds.

Check USB boot and the 8 MiB PSRAM memory-test result, upright Home/color order,
all five complete outfits and circular clipping. Swipe left four times/right four times,
try boundary/vertical/busy gestures, and confirm correct touch axes. Record turn
durations, heap minima/largest PSRAM blocks over repeated swipes, stack margin,
display tearing and cold USB power-cycle behavior. The 280 ms target, panel/touch
operation and power stability require this physical acceptance. Further decoder/render
changes should follow measurements of the optimized build if needed.

The experimental boot log must identify `sram-v5` and the successful
`DRAW_BUFFERS verified=internal_dma` audit. Also capture the new internal-heap
fields. After each accepted swipe, copy the line
beginning `ROTATION release_to_render_ms=... frame_steps=24 ... under_1s=...`.
The duration runs from the accepted touch release to `LV_EVENT_REFR_READY` after
the final frame's render submission. **The final asynchronous DMA transfer and
panel scanout may still be active**: `under_1s=yes` applies to that software
measurement, not independently verified visible completion. `render_ms` includes
some flush waits, so it must not be added to `flush_wait_ms`. Send the trace and
heap lines if rendering still exceeds the budget. Recheck visibly complete turns
below one second in both directions, on repeated swipes and at all personality
boundaries. The supplied six large-v4 traces satisfy the measured software
budget; they do not independently certify the final panel-completion boundary.

Compare at least the same six swipe transitions after warmup against the supplied
large-v4 778–802 ms range, with all 24 steps, unchanged appearance/touch axes and
no deteriorating internal heap. No improvement is claimed until these new device
logs exist. If SRAM startup fails or is slower, the PSRAM-control image is ready;
use the same manual `app-flash monitor` command with
`-B build/s3-graphics-psram-control` to select it. Its marker is
`psram-control-v5`, not the original measured `large-v4`. No flash command above
was executed by the agent.
