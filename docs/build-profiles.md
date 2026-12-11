# Build foundation and official profiles

2026-12-11 UI refinement: shared pages/Sudoku are polished without changing
profile selection, storage format, partition table or sprite pipelines. Full
macOS 13/13 and S3 host 6/6 pass normal and ASan/UBSan; root 20/20 passes. The
current SRAM image is 3,315,008 bytes. Montserrat 28 remains required in existing
S3 sdkconfigs. [Current UI and physical acceptance](gui-release-readiness.md).

2026-12-10 UI update: `mac_simulator` and `s3_graphics` share Settings, routing
and hard Sudoku 6x6; 120 PNG sources and both sprite pipelines are retained. Current
verification: macOS 13/13 normal and ASan/UBSan; S3 host 6/6 normal and ASan/UBSan;
root regressions 20/20. The preceding enlarged-grid image was 3,312,576 bytes. The app partition is
unchanged; isolated UI NVS occupies 0x9000..0xEFFF. Earlier source-count/size
tables below are historical. See [UI backends, limits and commands](gui-phase2.md).

Milestone 1, 2026-12-09. Profiles select existing projects and defaults; they do
not create new runtime implementations. No directory move, GUI unification,
protocol/API/storage change, partition change or asset/timing change is included.

## Official profiles

| Profile | Status and project | Configuration |
| --- | --- | --- |
| `mac_simulator` | Available: `simulator/`, LVGL/SDL GUI and messaging | Desktop `simulator/config/lv_conf.h`; also host-tested on Linux in CI |
| `c6_lab` | Available: `firmware/`, C6 laboratory network/mailbox runtime | `esp32c6`; storage defaults followed by c6-lab defaults |
| `c6_mtls_lab` | Available: same C6 runtime with mandatory mTLS | Storage + c6-lab + c6-mtls defaults; external build and PEMs required; physical mTLS acceptance pending |
| `s3_graphics` | Available: `experiments/esp32s3-graphics/`, Waveshare graphics-only demo | `esp32s3`; demo's own defaults, component lock and partitions |
| `s3_device` | **Unavailable / planned**: integrated S3 device firmware does not exist | No build target, no fallback to another profile |

S3 physical evidence covers opaque-v3 and large-v4. Current sram-v5 and its
PSRAM control are software-verified experiments; the profile name does not
extend that evidence to untested revisions. It does not integrate messaging.

Use Python 3.9+, CMake 3.24+, Ninja and the documented platform prerequisites.
The desktop profile needs SDL2. Embedded profiles use the existing
`tools/with-idf-5.5.6.sh` child-process wrapper: SDK commit
`880a203ae603d08a94d06aa01e0d6761958e5e9e`, Mbed TLS commit
`2b96dd8eebe880f304c69976b3c2fa0c5100cbb6`. See the
[firmware installation](../firmware/README.md#isolated-installation) and
[S3 asset/toolchain prerequisites](../experiments/esp32s3-graphics/README.md).
The wrapper requires an existing isolated installation; it does not install it.

From the repository root:

```sh
python3 tools/build_profile.py mac_simulator
ctest --test-dir build/profiles/mac_simulator --output-on-failure --no-tests=error

python3 tools/build_profile.py c6_lab

python3 tools/build_profile.py s3_graphics \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python"

python3 tools/build_profile.py c6_mtls_lab -B /external/falafel-c6-mtls \
  --defaults /external/c6-network.defaults \
  -DFALAFEL_TLS_CA_FILE=/external/pki/ca.pem \
  -DFALAFEL_TLS_CERT_FILE=/external/pki/c6.pem \
  -DFALAFEL_TLS_KEY_FILE=/external/pki/c6.key.pem
```

Replace `/external/...` with actual private local paths. `-B` selects a build
directory (default `build/profiles/<profile>`); mTLS rejects any build inside
the repository, including symlinks resolving inside it. Each embedded build
owns `<build>/sdkconfig`, so the tracked/legacy project configurations are not
used. Start with a new directory when changing profiles/defaults; existing
sdkconfig values take precedence over defaults. Never reuse a build from a
different profile. Existing manual CMake/idf.py commands remain supported.

`--dry-run` prints commands without executing or creating build files.
`--configure-only` configures without compiling. Repeated `-DKEY=VALUE` passes
CMake cache definitions; target/sdkconfig/default paths belong to the profile
and cannot be replaced with `-D`. Embedded profiles accept repeated
`--defaults /external/local.defaults`, appended after official defaults. They
are local Kconfig overlays, not additional checked-in firmware profiles. Do not
use them to disable a profile's defining options.

C6 defaults leave Wi-Fi/password/relay settings empty. They require a local
overlay or `idf.py ... menuconfig` before runtime use; mTLS additionally requires
a real configured LAN time server. Keep real credentials and the resulting
builds external; see [C6 configuration](c6-relay-transport.md) and
[mTLS configuration](mtls.md). An optimized build with empty configuration can
eliminate unreachable networking code, so it is insufficient evidence of the
full linked runtime. Compilation never provisions E2EE identities.

```sh
python3 tools/build_profile.py s3_device --dry-run
# exits 2: integrated S3 firmware is not implemented
```

The helper only configures/builds. It never runs tests implicitly, flashes,
opens a serial monitor, changes partitions or provisions credentials.

## CMake boundaries

- `cmake/mbedtls_host.cmake`: one host release URL/hash and disabled upstream
  programs/tests, shared by root tests and simulator messaging. Version remains
  3.6.7. ESP-IDF continues to supply its own `mbedtls` component.
- `cmake/lvgl_host.cmake`: one LVGL 9.4.0 host archive URL/hash. Desktop and S3
  host callers still select different `lv_conf.h`, rendering and link options;
  the embedded S3 LVGL dependency remains in its component manifest/lock.
- `cmake/shared_sources.cmake`: the five existing portable crypto, asynchronous
  E2EE, mailbox, mail-link and history files, used by root libraries, simulator
  messaging and the ESP-IDF persistence component. No new library/API boundary.
- Noise already shares its pinned dependency and explicit source list through
  `cmake/noise_c_pinned.cmake` and `experiments/noise-feasibility/noise_sources.cmake`.
  Program-specific targets/options remain separate.

Root test adapters, simulator POSIX/controller sources, IDF NVS/network sources
and the two graphics projects retain their own targets/dependencies. Sharing
Home/theme sources does not make the desktop PNG and S3 RGB565/LZ4 pipelines
interchangeable. No legacy component or experiment was removed.

## Host verification commands

Build the simulator first, then configure the root suite with its path:

```sh
cmake -S . -B build/profiles/core -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DFALAFEL_ASYNC_NOISE_INTEROP=ON \
  -DFALAFEL_C6_SIMULATOR_BUILD="$PWD/build/profiles/mac_simulator"
cmake --build build/profiles/core
ctest --test-dir build/profiles/core --output-on-failure --no-tests=error

cmake -S experiments/esp32s3-graphics/host -B build/profiles/graphics-host -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DFALAFEL_ASSET_PYTHON="$PWD/build/s3-assets-env/bin/python"
cmake --build build/profiles/graphics-host
ctest --test-dir build/profiles/graphics-host --output-on-failure --no-tests=error

cmake -S experiments/noise-feasibility -B build/profiles/noise -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug
cmake --build build/profiles/noise
ctest --test-dir build/profiles/noise --output-on-failure --no-tests=error
```

For ASan/UBSan, use fresh sibling build directories and append these configure
arguments to instrument application and fetched C/C++ dependencies:

```sh
'-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer'
'-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer'
'-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
```

Also set `-DFALAFEL_ENABLE_SANITIZERS=ON` for root, S3 host and Noise projects.
For the simulator, instrumentation is selected through compiler flags; the
existing sanitizer-specific heartbeat threshold is unchanged. Point the
sanitized root suite to the sanitized simulator build. Build and execute CTest
for each directory. CI uses `ASAN_OPTIONS=halt_on_error=1` and
`UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`. Keep timing-sensitive GUI
verification separate from concurrent large compilations.

Local offline verification used the already downloaded Mbed TLS, LVGL and
pinned Noise trees through existing `FETCHCONTENT_SOURCE_DIR_MBEDTLS`,
`FETCHCONTENT_SOURCE_DIR_LVGL` and `NOISE_C_SOURCE_DIR` overrides. Normal fresh
builds retain the same URL/hash checks. A successful local cached build does
not verify fresh downloads or a hosted runner.

## Simulator LSan follow-up (2026-12-09)

The current suite contains **nine** CTests and explicitly selects dummy/software
for headless GUI tests. CI keeps ASan/UBSan, explicitly enables LSan and repeats
E2EE integration three times before the full suite. This scoped profile avoids
automatic offscreen/EGL/OpenGL selection; it is not a fix of that backend's
unresolved 2920-byte report. See [evidence and reproduction](simulator-lsan.md).
Local ASan/UBSan checks pass 9/9 and repeated E2EE cases with system SDL and
source-built SDL 2.30.0. Linux LSan confirmation remains pending; macOS does not
support it. Direct probe execution can select offscreen/OpenGL separately.

## Simulator shutdown follow-up (2026-12-09)

The first hosted Ubuntu normal/sanitized simulator runs failed 6/7 after reaching
HEALTH: all three GUI E2EE cases crashed during SDL teardown. The runtime and
LVGL pin were unchanged from main; executing previously omitted CTests exposed
the defect. The corrected lifecycle and deterministic regression are described
in [the simulator guide](../simulator/README.md#shutdown-lifecycle).

At that milestone the simulator suite had **eight** CTests, including
`simulator_shutdown_lifecycle`. Local fresh normal and ASan/UBSan builds pass
8/8; GUI E2EE integration passes three repetitions per build, and the focused
controller integration passes with TSan. No timeouts or exit expectations were
relaxed. Corrected Ubuntu execution is pending, not claimed by local results.
The existing workflow already executes the new CTest via the full suite.

## Executed baseline and regression results

macOS/Apple Clang, Python 3.14.6; clean baseline and after-build directories under
ignored `build/foundation-{baseline,after}`. These are execution results:

| Suite | Before refactor | After, normal | After, ASan/UBSan |
| --- | --- | --- | --- |
| Root core, relay, crypto, persistence and mTLS | 19/19 PASS | 21/21 PASS | 21/21 PASS |
| Optional asynchronous Noise interop | 1/1 PASS, separately enabled | Included above | Included above |
| C6 host/NVS-model to simulator integration | Not enabled in initial baseline | Included above | Included above |
| Simulator: GUI, three navigation sizes, history, controller, E2EE | 7/7 PASS | 7/7 PASS on isolated rerun | 7/7 PASS |
| S3 graphics host and display-buffer policy | 2/2 PASS | 2/2 PASS | 2/2 PASS |
| Standalone Noise feasibility | Not separately run before changes | 1/1 PASS | Not separately run; root interop/reference instrumented |

Initial sandbox network failures were permission errors; authorized reruns with
local sockets passed. One after-refactor normal GUI smoke failed its existing
heartbeat check (273 ms gap) while host/sanitizer/embedded builds and suites ran
concurrently. The subsequent complete isolated suite passed 7/7 without changing
code or thresholds. No persistent regression was found; timing sensitivity
under contention remains an observed limitation, not a proven new GUI defect.

The compiled-source multisets match baseline (176 core, 720 simulator, 584 S3
host compilation units, including dependencies). Both generated asset C files
are byte-identical to baseline. No sanitizer diagnostics appeared in test logs.
The profile helper's four available routes, configure-only/default forwarding,
unavailable S3 rejection, external-mTLS-build requirement and invalid/reserved
argument rejection were exercised. Workflow YAML parses successfully; hosted
Actions and Linux execution have not been run in this session.

ESP-IDF 5.5.6 cross-builds completed, including partition-fit checks:

| Profile | App size | App partition free | Execution |
| --- | --- | --- | --- |
| `c6_lab` | 0xdc400 bytes | 0x13c00 bytes | Build only |
| `c6_mtls_lab` | 0xd6430 bytes | 0x19bd0 bytes | Build only; disposable external PKI and synthetic nonempty LAN settings |
| `s3_graphics` | 0x229a00 bytes | 0xdc6600 bytes | Build only; current default SRAM buffers |

C6 mTLS ELF retains `network_worker`, `falafel_lab_open`, TLS create/handshake and
embedded credential symbols. Its initial empty-config optimized build was not
used as full-runtime evidence. Credentials, sdkconfig and mTLS binaries remain
under private `/tmp` paths and must not be used for deployment. C6 and S3
partition binaries match previous builds; mTLS matches the same C6 partition.
No device execution, flash, serial operation or hardware acceptance was done.

## GitHub Actions coverage and remaining work

`.github/workflows/tests.yml` retains GCC/Clang/core sanitizer jobs, enables
Noise interoperability and executes full CTest. Simulator jobs execute all seven
CTests on Ubuntu 24.04 normal/sanitized and macOS 14 normal, then explicitly build
and run C6/simulator integration and mTLS probes. Separate Ubuntu jobs build and
execute S3 host tests normal/sanitized and standalone Noise. S3 asset tooling
uses the existing pinned Pillow/LZ4 requirements. `--no-tests=error` prevents an
empty selection from appearing successful. Cross-builds are reported only as
builds, never as passed device tests.

No ESP-IDF CI job was added in this milestone: the validated environment is a
local installation, not yet a tested immutable hosted bootstrap. S3 has locked
components, but recreating SDK/toolchain/Python/registry dependencies on hosted
runners still needs verification; mTLS additionally needs disposable external
credentials and representative settings. Preserve existing checks while a
separate pinned cross-build job is prepared in a later authorized milestone.

Next: review this milestone and run hosted Actions when explicitly publishing
the branch. Confirm Linux/macOS jobs and investigate any timing flakes before
starting another refactoring milestone. Shared GUI pages have since been
implemented in the [UI milestone](gui-phase2.md); messaging-service extraction
and integrated `s3_device` networking remain planned.
