# Blender sprite integration — 2026-12-10

Current Home update (2026-12-10): navigation dots have been removed on both platforms; sprite framing and swipe behavior remain unchanged. Earlier dot measurements describe the previous layout.

Branch: `sprites/blender-five-personalities`, created before replacing assets.
No commits, push, flash or changes to the external Blender directory.

## Source and structure

Export read from `/Users/alessandro/Blender/falafel_sprites`.
The canonical repository tree is:

```text
shared/assets/sprites/
├── taxi/frame_00.png ... frame_23.png
├── cuoco/frame_00.png ... frame_23.png
├── promemoria/frame_00.png ... frame_23.png
├── parrucchiere/frame_00.png ... frame_23.png
└── tabacchino/frame_00.png ... frame_23.png
```

Exactly 120 RGBA8 PNGs, 466×466, 24 per personality. Every PNG decodes, contains
transparent and opaque pixels and has a strictly transparent canvas border.
All imported files match the external export by SHA-256. Alpha unions below
use exclusive right/bottom coordinates; a border check detects canvas clipping,
but cannot prove that a Blender object was not already cropped before export.
A contact sheet of frames 00/06/12/18 confirms front/right/rear/left continuity;
file order is unchanged, with 15° steps and rear frame 12.

| Personality | Alpha union (left, top, right, bottom) |
| --- | --- |
| Taxi | 79, 81, 387, 363 |
| Cuoco | 124, 48, 342, 338 |
| Promemoria | 81, 135, 385, 340 |
| Parrucchiere | 77, 135, 389, 338 |
| Tabacchino | 74, 135, 392, 385 |

## Integration and reference audit

The GUI order remains Taxi=0, Cuoco=1, Promemoria=2, followed by Parrucchiere=3
and Tabacchino=4. Shared enum, names, next-selection limit and marker centering
were updated. Both generators and the desktop/S3/host CMake targets consume the
same source directory. Swipe direction, angular continuity, full 24-step timing,
rear-only outfit switch, busy-input lock and final callback are unchanged.
The desktop layout is retained; S3's label moves from y=410 to y=422 to leave
at least 16 pixels below the common sprite crop. Five host-rendered front views
were inspected, and host tests check circle containment and control separation.

Desktop embeds original PNG byte arrays as RAW_ALPHA descriptors and decodes
the current frame with LodePNG, without a decoded cache. S3 resizes uniformly
with Lanczos to the existing 428px stage, crops only the common alpha union
(plus one-pixel margin), composites onto the theme background, quantizes to
little-endian RGB565 and uses existing raw LZ4 blocks with LVGL headers.
The new common crop is 296×313 at (66,43); runtime scale remains 256.
Generated C stays in build output. No extra decoded frames are preloaded.

A repository-wide reference audit found no consumers of the old static PNGs,
24-frame legacy rotation, `falafel_assets.c` or its generator outside obsolete
art declarations/documentation and the generator itself. These were removed.
Only historical changelog/audit references remain; no live build path refers
to the old artwork. The 72 previous active sources were replaced by the shared
120-source set, without retaining repository duplicates or touching `.blend`
files or the external originals.

`shared/gui/falafel_messages.c` uses the common “Sto arrivando” action; it does
not select presets by personality. The separate legacy catalogue in
`firmware/components/message_catalogue/message_catalog.{c,h}` has Cuoco/Taxi/
Promemoria and its own differently ordered enum. It is not linked into these
GUI targets and was preserved. Future integration would need explicit enum
mapping and approved text (or empty entries) for the two new personalities.
No content, message semantics, protocol, crypto, relay or messaging code changed.

## Size and memory

| Resource | Before | After |
| --- | ---: | ---: |
| Active source PNGs / desktop embedded payload | 8,125,811 B (72) | 13,209,968 B (120) |
| All repository sprite PNGs including obsolete art | 11,160,066 B (100) | 13,209,968 B (120) |
| S3 RGB565/LZ4 payload including compression headers | 1,571,726 B | 2,528,255 B |
| S3 one decoded frame, excluding metadata/alignment | 168,768 B | 185,296 B |
| S3 decoded cache budget | 196,608 B | 196,608 B |
| S3 internal partial draw buffers | 96,000 B | 96,000 B |
| S3 SRAM-profile binary | 2,267,648 B | 3,225,600 B |
| Free app partition (16,711,680 B) | 14,444,032 B | 13,486,080 B |

Before figures use the previous three-personality SRAM profile documented in the
repository; source totals were measured before removal. Current S3 `idf.py size`:
Flash Data 2,707,344 B, Flash Code 427,656 B, DIRAM 77,535 B used / 264,225 B
remaining (link-time regions), including `.data` 13,812 B and `.bss` 3,472 B.
These are link-time figures, not free runtime heap measurements.

The 8 MiB PSRAM configuration is unchanged. The cache holds one 185,296-byte
frame, leaving 11,312 bytes in its budget for alignment/metadata. During decode
replacement two frames can briefly coexist: 370,592 raw bytes plus overhead,
33,056 bytes above the previous two-frame raw requirement. Host tests verify
one cached frame, 24 sprite decoder opens per turn and zero temporary layers;
there is no memory allocation proportional to all 120 decoded frames. Physical
PSRAM/internal heap minima and fragmentation still require board measurements.
Desktop's full 99.41 MiB decoded set is never allocated; one RGBA frame is
868,624 bytes, plus PNG scratch and display/clipping allocations.

## Verification actually executed

- Source validator: 120/120, 24 each, format/size/alpha/margins PASS; external
  SHA-256 comparison 120/120 PASS.
- macOS simulator compiled; CTest 9/9 PASS, including five-personality rotation,
  navigation at 320/466/480, lifecycle, history and messaging/E2EE integration.
- macOS ASan/UBSan simulator compiled; CTest 9/9 PASS. macOS LeakSanitizer is
  unavailable; no LSan result is claimed.
- S3 host compiled; normal and ASan/UBSan CTest 3/3 each PASS. All 120 frames
  match converter hashes through the real LVGL C LZ4 decoder. Ten complete
  forward/reverse/busy/slow-flush turns preserve all 24 drawn frames.
- Root regression build and CTest 20/20 PASS.
- ESP-IDF 5.5.6 S3 SRAM build and partition check PASS; `idf.py size` executed.
- `git diff --check` PASS, live old-resource reference audit PASS.

Initial sandbox runs rejected local socket creation (PermissionError); complete
simulator and root suites passed when rerun with the required permission. IDF
configuration also required permitted access beyond the sandbox. These were
environment failures, not suppressed test failures. Test outputs were captured
in `/tmp/falafel-*-build.log`, `/tmp/falafel-*-tests.log` and
`/tmp/falafel-s3-size.log` for this session.

No new image was flashed. Physical AMOLED colors, touch response, swipe latency,
heap minima and long-duration behavior remain unverified. Older v3/v4 device
traces refer to the older three-personality assets and are not current performance
evidence. The PSRAM-control variant was not rebuilt in this session. The separate
integrated `s3_device` firmware remains planned. Next step: run the current SRAM
image on the board, inspect all five outfits in both directions and record warm
rotation diagnostics plus internal/PSRAM heap high-water marks.

## Reproduction from repository root

```sh
cmake -S simulator -B build/simulator -DCMAKE_BUILD_TYPE=Debug
cmake --build build/simulator -j4
./build/simulator/falafel_simulator --device 41 --peer 42
```

Drag left four times (at least 50 horizontal pixels per gesture), waiting for
each turn to finish: Taxi → Cuoco → Promemoria → Parrucchiere → Tabacchino.
Drag right four times to return; navigation stops at both ends. Existing
horizontal trackpad gestures also work. No relay or identity is needed to
inspect Home artwork; connected messaging requires the separate simulator setup.

```sh
ctest --test-dir build/simulator --output-on-failure
build/s3-assets-env/bin/python tools/validate_sprites.py \
  --reference /Users/alessandro/Blender/falafel_sprites
cmake -S experiments/esp32s3-graphics/host -B build/s3-graphics-host-large \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python"
cmake --build build/s3-graphics-host-large -j4
ctest --test-dir build/s3-graphics-host-large --output-on-failure
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics \
  -B build/s3-graphics-sram build
bash tools/with-idf-5.5.6.sh idf.py -C experiments/esp32s3-graphics \
  -B build/s3-graphics-sram size
```

The S3 commands above reproduce the existing configured local SRAM build;
for a clean checkout use the prerequisites and fresh-config commands in the
[S3 README](../experiments/esp32s3-graphics/README.md).

## File inventory

Added: all 120 files `shared/assets/sprites/{taxi,cuoco,promemoria,parrucchiere,tabacchino}/frame_00.png` through `frame_23.png`;
`tools/validate_sprites.py` and this document.

Modified implementation/build/test files:

- `experiments/esp32s3-graphics/host/CMakeLists.txt`
- `experiments/esp32s3-graphics/host/test_graphics.c`
- `experiments/esp32s3-graphics/main/CMakeLists.txt`
- `experiments/esp32s3-graphics/main/graphics_gui.c`
- `experiments/esp32s3-graphics/main/graphics_layout.h`
- `experiments/esp32s3-graphics/tools/embed_assets.py`
- `shared/gui/falafel_gui_internal.h`
- `shared/gui/falafel_home.c`
- `shared/include/falafel_gui.h`
- `simulator/CMakeLists.txt`
- `simulator/src/ui_smoke.c`
- `tools/embed_simulator_asset.py`

Updated documentation:

- `README.md`
- `docs/CHANGELOG.md`
- `docs/PROJECT_STATUS.md`
- `docs/architecture.md`
- `docs/build-profiles.md`
- `experiments/esp32s3-graphics/README.md`
- `simulator/README.md`

Removed files (102 total):

- `shared/assets/falafel_cook.png`
- `shared/assets/falafel_reminder.png`
- `shared/assets/falafel_taxi.png`
- `shared/gui/falafel_assets.c`
- `simulator/assets/falafel.png`
- `simulator/assets/falafel_rotation/frame_000.png`
- `simulator/assets/falafel_rotation/frame_001.png`
- `simulator/assets/falafel_rotation/frame_002.png`
- `simulator/assets/falafel_rotation/frame_003.png`
- `simulator/assets/falafel_rotation/frame_004.png`
- `simulator/assets/falafel_rotation/frame_005.png`
- `simulator/assets/falafel_rotation/frame_006.png`
- `simulator/assets/falafel_rotation/frame_007.png`
- `simulator/assets/falafel_rotation/frame_008.png`
- `simulator/assets/falafel_rotation/frame_009.png`
- `simulator/assets/falafel_rotation/frame_010.png`
- `simulator/assets/falafel_rotation/frame_011.png`
- `simulator/assets/falafel_rotation/frame_012.png`
- `simulator/assets/falafel_rotation/frame_013.png`
- `simulator/assets/falafel_rotation/frame_014.png`
- `simulator/assets/falafel_rotation/frame_015.png`
- `simulator/assets/falafel_rotation/frame_016.png`
- `simulator/assets/falafel_rotation/frame_017.png`
- `simulator/assets/falafel_rotation/frame_018.png`
- `simulator/assets/falafel_rotation/frame_019.png`
- `simulator/assets/falafel_rotation/frame_020.png`
- `simulator/assets/falafel_rotation/frame_021.png`
- `simulator/assets/falafel_rotation/frame_022.png`
- `simulator/assets/falafel_rotation/frame_023.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_00.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_01.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_02.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_03.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_04.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_05.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_06.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_07.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_08.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_09.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_10.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_11.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_12.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_13.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_14.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_15.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_16.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_17.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_18.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_19.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_20.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_21.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_22.png`
- `simulator/assets/falafel_sprites/falafel_sprites/cuoco/frame_23.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_00.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_01.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_02.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_03.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_04.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_05.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_06.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_07.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_08.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_09.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_10.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_11.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_12.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_13.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_14.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_15.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_16.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_17.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_18.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_19.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_20.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_21.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_22.png`
- `simulator/assets/falafel_sprites/falafel_sprites/promemoria/frame_23.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_00.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_01.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_02.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_03.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_04.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_05.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_06.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_07.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_08.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_09.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_10.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_11.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_12.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_13.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_14.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_15.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_16.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_17.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_18.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_19.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_20.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_21.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_22.png`
- `simulator/assets/falafel_sprites/falafel_sprites/taxi/frame_23.png`
- `tools/embed_gui_assets.py`
