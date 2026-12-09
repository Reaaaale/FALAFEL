# ESP32-S3 graphics-only demo

Software verified 2026-12-07. The user confirms opaque-v3 now works well on the
Waveshare ESP32-S3-Touch-AMOLED-2.16: nine supplied traces report **527–543 ms**,
all with 24 frame steps. The user then requested a larger character and text and
selected +30–35%. The new **large-v4** profile uses approximately **+30% character
size**, 24px personality labels and larger envelope/dots. The user has now run
it on the board: **six large-v4 traces report 778–802 ms, all with 24 steps and
105 flushes**. This meets the software release-to-render budget on this run;
final DMA/scanout and long-term/visual acceptance remain separate checks.
PCB revision remains unrecorded.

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

`shared/gui/falafel_home.c`, `falafel_theme.c`, `falafel_gui_internal.h` and
`shared/include/falafel_gui.h` retain their existing behavior (only the Home
asset-policy comment changed). The S3 adapter alone overrides stage size,
placement and control typography after shared Home creation. It creates only
Home on the physical round panel, without software circular masking, and excludes the desktop coordinator,
message cache, keyboard, menu, SDL adapters, workers and storage. The existing
envelope remains visible but is inert. No physical menu-button feature is added.

`main/main.c` starts the vendor display/touch/LVGL task, creates Home under its
mutex, sets brightness and logs heap statistics every ten seconds. It requires
8 MiB PSRAM. A per-swipe `ROTATION` diagnostic records release-to-render duration,
frame steps, render time, flush-wait time and flush count. No radio, TLS, E2EE,
message processing or NVS initialization occurs.
SDK/BSP transitive libraries are still built; this does not enable their services.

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
| Personality label | Montserrat 24, top y=410 | Montserrat 16 |
| Envelope | 56×48 at y=32, 22px symbol | 44×40, 18px symbol |
| Personality dots | 7px, 18px center spacing, y=449 | 5px, 14px spacing |

Only the stage grows; original outfit proportions are uniform across all poses.
The resized common crop clears the envelope by at least 8px and the title by
at least 16px in the real renderer tests. Entire image/control/title/dot bounds
fit inside the 480px circular area. The simulator layout is unchanged.

## Assets and memory

`tools/embed_assets.py` in this demo now derives all 72 sprites from the original
`simulator/assets/falafel_sprites/falafel_sprites/{taxi,cuoco,promemoria}/frame_00..23.png`.
Pillow 12.0.0 applies one common Lanczos resize into the native 428 × 428 logical
Home stage, approximately 30% larger than the accepted 329px version. One common
alpha-bounds union across all frames, plus a one-pixel
margin, removes empty borders: the actual images are **288 × 293 at offset
(70,43)** in that same stage. Every pose/outfit keeps the same crop and placement;
body proportions and the hat/car/pencil positions are retained. The demo adapter
applies the generated offset at native scale=256 after shared Home creation.

The converter reads `FALAFEL_COLOR_SAGE` from the shared theme header and composites
alpha onto that flat background before RGB565 quantization. There is **no runtime
alpha blending**. Theme/layout-header dependencies and generated preprocessor guards
prevent a stale background rectangle when colors change. LZ4 4.4.5 creates raw
blocks with LVGL v9's 12-byte compression header. Originals and simulator assets
are unchanged; generated C stays in build output.

LVGL's built-in LZ4/bin decoder is enabled; LodePNG is disabled. A **192 KiB decoded
cache** retains one cropped frame across the 50-line partial draws; a new frame
evicts the previous one. During replacement two decoded buffers may briefly
coexist. Neither all 72 frames nor both full outfits are predecoded. The fixed
flat layout places visible artwork inside the circular area, so disabling the
software circular clip removes temporary ARGB layers without changing framing.
The host regression asserts **zero temporary layer decoder opens** during turns.

| Resource | Current large-v4 build |
| --- | ---: |
| 72 RGB565/LZ4 sprites, 288 × 293 | 1,571,726 compressed bytes in flash |
| One decoded cropped frame | 168,768 bytes, plus alignment/decoder metadata |
| Cache budget | 196,608 bytes, one frame retained |
| BSP partial RGB565 draw buffers | 2 × 480 × 50 × 2 = 96,000 bytes in PSRAM |
| Factory app partition | 0x10000..0xFFFFFF, 16,711,680 bytes |
| Final `.bin` including sprites | 2,262,832 bytes |
| Free app partition space | 14,448,848 bytes (86%) |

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
change. Large-v4 adds Montserrat 22/24 and rejects stale font configurations.

```sh
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-large \
  -DSDKCONFIG="$PWD/build/s3-graphics-large/sdkconfig" \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python" build
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-large size
```

Outputs: `build/s3-graphics-large/falafel_s3_graphics.{elf,bin,map}`, bootloader and
partition table. IDF checks bootloader/app partition fit as part of the build.
On restricted macOS environments the Component Manager may need process-list
access during configuration. No serial port is opened by these commands.

Host integration tests use LVGL 9.4.0, real LZ4 decoding, RGB565 partial buffers
and a simulated LVGL pointer. SDL, radio and messaging are unnecessary:

```sh
cmake -S experiments/esp32s3-graphics/host -B build/s3-graphics-host-large -G Ninja \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python"
cmake --build build/s3-graphics-host-large -j4
ctest --test-dir build/s3-graphics-host-large --output-on-failure

cmake -S experiments/esp32s3-graphics/host -B build/s3-graphics-host-large-san -G Ninja \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python" -DFALAFEL_ENABLE_SANITIZERS=ON
cmake --build build/s3-graphics-host-large-san -j4
ctest --test-dir build/s3-graphics-host-large-san --output-on-failure
```

For offline reuse of an already fetched source, append
`-DFETCHCONTENT_SOURCE_DIR_LVGL="$PWD/build/simulator/_deps/lvgl-src"` to configure.

Executed correction checks: S3 build/size PASS; host test 1/1 normal and 1/1
ASan/UBSan PASS. All 72 generated frames decode through the actual LVGL C decoder
and match the converter's uncompressed-pixel hashes. Tests check flat background
color, larger common crop/stage placement, native scale=256, actual 24-frame draw order,
rear outfit switching, pointer/busy/bounds, one sprite decode per frame, one-frame
cache, larger font/button/dot sizes, circular containment, nonoverlap, zero layer
opens and less than 5 MiB of flush payload per turn. Diagnostics report 280 ms
with simulated no-delay ticks and 2,225 ms with an emulated 20 ms
flush delay; these verify measurement behavior, not physical S3 throughput.
All 24 steps remain drawn even under that emulated backpressure.
Rendered Taxi/Cuoco/Promemoria captures and a small/large comparison were inspected;
car, hat, pencil and larger text fit without overlaps. Preview artifacts are
`build/s3-graphics-large/layout-preview.png` and `layout-comparison.png`.
No sanitizer diagnostics; host duplicate-library linker warnings remain. ELF
inspection found LZ4 and graphics/driver symbols, with no LodePNG, Wi-Fi/TLS,
Falafel crypto/mailbox, relay or messaging-controller symbols.

The unchanged desktop path was rebuilt and its graphical CTests pass 4/4 normal
(smoke plus navigation at 320/466/480). Original preparation also passed 4/4
sanitized simulator tests, and all 72 source
PNGs passed CRC/header/scanline validation. The simulator still uses its original
PNG pipeline; this correction changes only a comment in shared Home.

For optional actual-render captures, set `FALAFEL_GRAPHICS_CAPTURE=/tmp/falafel`
when running `build/s3-graphics-host-large/graphics_test`. It writes PPM snapshots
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

For the already installed graphics demo, update only the app using the
same S3 USB port. The partition table is byte-identical; no erase is needed:

```sh
FALAFEL_PORT=/dev/cu.REPLACE_WITH_BOARD_PORT
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics -B build/s3-graphics-large -p "$FALAFEL_PORT" app-flash monitor
```

For a first installation on a factory board, use `flash monitor` instead of
`app-flash monitor`; this writes the demo bootloader, partition table and app.
Do not use the C6 port/build. The agent has performed no flash, erase, serial
monitor, commit or push; the user reports running initial, alpha/LZ4, small opaque-v3 and large-v4 builds.

Check USB boot and the 8 MiB PSRAM memory-test result, upright Home/color order,
all three complete outfits and circular clipping. Swipe left twice/right twice,
try boundary/vertical/busy gestures, and confirm correct touch axes. Record turn
durations, heap minima/largest PSRAM blocks over repeated swipes, stack margin,
display tearing and cold USB power-cycle behavior. The 280 ms target, panel/touch
operation and power stability require this physical acceptance. Further decoder/render
changes should follow measurements of the optimized build if needed.

The boot log must identify `large-v4`. After each accepted swipe, copy the line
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
