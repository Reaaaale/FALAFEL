# Linux simulator LeakSanitizer investigation

Date: 2026-12-09. Status: allocation paths identified; deterministic headless
CI profile prepared and locally verified. The exact leaking backend component
and corrected Linux LSan execution are **not yet verified**.

## Captured report and conditions

The [sanitized Ubuntu job](https://github.com/Reaaaale/FALAFEL/actions/runs/48280878340/job/148222802585)
for commit `23fd64c` failed all three GUI E2EE cases on exit. The corresponding
normal Ubuntu job passed. The [complete first allocation report](evidence/simulator-linux-lsan-2026-12-09.txt)
contains frames #0–#5 and all remaining frames for each allocation. The job
contains three equivalent summaries, each 2920 bytes in four allocations:

| Kind | Bytes / objects | Earliest frames and interpretation |
| --- | --- | --- |
| Direct | 2680 / 1 | `calloc`; frames #1–#3 in unloaded/unreliably named modules; #4 SDL+0xfc21f, #5 SDL+0xe6302; renderer/library initialization, not flush |
| Direct | 128 / 1 | `realloc`; #1–#2 unknown; #3 libc+0xa1f92; #4–#5 unknown; later SDL+0xfc238; renderer/library initialization |
| Indirect | 56 / 1 | `calloc`; #1 unknown+ending c881, #2–#5 unknown; later SDL+0x76ac3; first rendering/presentation path |
| Indirect | 56 / 1 | `calloc`; #1 unknown+ending c85d, #2–#5 unknown; same rendering/presentation path |

Only the two indirect allocations have `main -> lv_timer_handler ->
lv_display_refr_timer -> draw_buf_flush -> flush_cb` in their stack. The direct
allocations instead reach `lv_sdl_window_create`. The report therefore must not
be summarized as four allocations made by Falafel's flush callback.

Runner: Ubuntu 24.04 amd64. Apt installed SDL `2.30.0+dfsg-1ubuntu3.1`.
The downloaded Ubuntu SDL ELF matches the report's Build ID exactly:
`832936b3309cbf275a4c7cb4f642c4fea4cbf33f`. Symbols obtained from that Build ID's
[Ubuntu debuginfod](https://debuginfod.ubuntu.com/buildid/832936b3309cbf275a4c7cb4f642c4fea4cbf33f/debuginfo)
`.symtab`/`.strtab` sections resolve the addresses as follows:

| ELF offset | Containing function |
| --- | --- |
| 0xfc21f, 0xfc238 | `OFFSCREEN_GLES_LoadLibrary` |
| 0xe6302 | `SDL_GL_LoadLibrary_REAL` |
| 0xe4550 | `SDL_RecreateWindow` |
| 0x780a6 | `GL_CreateRenderer.lto_priv.0` |
| 0x6d70f | `SDL_CreateRenderer_REAL` |
| 0x76ac3 | `GL_RunCommandQueue` |
| 0x69e30 | `FlushRenderCommands.lto_priv.0` |
| 0x73144 | `SDL_RenderPresent_REAL` |

These symbols demonstrate **offscreen video plus the OpenGL renderer/EGL
initialization path**, not Xvfb or the SDL dummy driver. The workflow did not
select a video/renderer backend for E2EE tests; other GUI tests already selected
dummy video. No Mesa version or precise upstream leaking function was captured.
The top modules are often `<unknown module>` and one report labels reused
addresses as `libubsan`; those labels alone are insufficient to attribute the
allocations to UBSan, Mesa or a specific graphics-driver bug after library unload.
No generic suppression or version upgrade is justified by these labels.

## Allocation ownership and teardown audit

The pinned LVGL 9.4 SDL driver uploads an existing framebuffer with
`SDL_UpdateTexture`, clears/copies and calls `SDL_RenderPresent` in its flush
path. Its optional temporary I1 conversion allocation is freed in the same
callback and is not used by this 32-bit simulator. Our callback does not own
opaque allocations internal to a GL/EGL driver.

| Resource | Release path |
| --- | --- |
| LVGL input devices and displays | `simulator_lvgl_shutdown` deletes inputs, then displays |
| SDL texture, renderer and window | LVGL `release_disp_cb` calls the three SDL destroy functions |
| LVGL framebuffer/draw buffers and driver descriptor | The same release callback frees them |
| Renderer commands, vertex storage, textures, GL context | SDL `SDL_DestroyRenderer`, then the selected renderer's destroy callback |
| Window surface and EGL library/display | SDL window/video teardown and `SDL_EGL_UnloadLibrary`, including `eglTerminate` |
| SDL event timer/subsystem | `lv_sdl_quit`, before LVGL timer/allocator deinit |
| Worker, transport, socket and storage | Worker completion/join before graphics shutdown; unchanged |

SDL 2.30 source was inspected for command/vertex freeing, GL context deletion,
window teardown and EGL termination. No missing application-level release was
identified. This does **not** prove the OpenGL driver's own allocations are all
released. Falafel must not try to free opaque backend pointers directly.

Compared with `main` (`d8b78c9`), renderer setup/flush and LVGL pin are unchanged;
branch `23fd64c` fixes the prior invalid deinit order. Main's invalid teardown
can crash before LSan reports leaks, so its lack of a leak report would not prove
absence. There is no fresh Linux main-versus-branch runtime comparison locally.

## Scoped headless test profile

All automated GUI CTests now explicitly select `SDL_VIDEODRIVER=dummy` and
`SDL_RENDER_DRIVER=software`. This is a **test-environment workaround**, not a
fix or certification of the offscreen/OpenGL backend. Selecting software also
ensures dummy tests have a real renderer instead of silently attempting an
unavailable accelerated renderer. Interactive simulator backend defaults,
assets, LVGL layout and protocols are unchanged.

The simulator logs linked SDL version, selected video/renderer, and final video
subsystem/allocation state. E2EE tests assert shutdown state and, in the explicit
headless profile, the actual dummy/software selection. SDL's allocation counter
must be zero when available; SDL builds with counting disabled return -1. This
counter does not cover external GL allocations and does not replace LSan.

`test_sdl_render_lifecycle` is a minimal SDL-only program: no LVGL, worker,
mailbox or transport. It creates a window/renderer/texture, uploads pixels,
clears/copies/presents three frames and destroys everything over two cycles.
`test_simulator_shutdown` now forces real LVGL flushes and checks allocator
balance as well as deletion order. Both are CTests under dummy/software.
The complete simulator suite now contains **nine** CTests.

CI explicitly sets `ASAN_OPTIONS=halt_on_error=1:detect_leaks=1`, repeats all
three GUI E2EE cases three times on the sanitizer job, then runs the full suite.
No sanitizer, exit-code check or test was disabled; no timeout was increased;
no suppression was added. This headless profile still exercises GUI rendering,
input, persistence, offline/restart and replay behavior. Native GPU-driver leak
coverage remains a separate unresolved task.

## Reproduction and follow-up

Use the sanitizer configure flags in [build profiles](build-profiles.md), build,
then run the minimal probe **directly** on Ubuntu with the original backend:

```sh
ASAN_OPTIONS=halt_on_error=1:detect_leaks=1 \
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=opengl \
  build/simulator/test_sdl_render_lifecycle
```

This isolated Linux probe was prepared but has **not** been executed locally.
Its two cycles can change the total allocation count relative to a single
simulator process. Preserve its full report and loaded-library mapping before
claiming which driver component leaks. Compare against dummy/software:

```sh
ASAN_OPTIONS=halt_on_error=1:detect_leaks=1 \
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software \
  build/simulator/test_sdl_render_lifecycle
ctest --test-dir build/simulator -R '^simulator_e2ee_integration$' \
  --repeat until-fail:3 --output-on-failure --no-tests=error
ctest --test-dir build/simulator --output-on-failure --no-tests=error
```

On Linux, retain the sanitizer environment for all commands. CTest deliberately
sets the software profile; direct execution is needed for the offscreen probe.
Next: confirm the new Ubuntu headless suite with LSan, then compare the SDL-only
OpenGL probe and symbolize still-loaded EGL/GL driver modules. Do not mask an
OpenGL leak as an application cleanup fix.

## Executed local verification

macOS 27.2.1 / Apple Clang. Build/output/fixture files stayed in external temporary
directories. Both rows use ASan/UBSan and dummy/software:

| Linked SDL | Three GUI cases repeated | Full suite | SDL-owned allocations after teardown |
| --- | --- | --- | --- |
| System 2.32.74 | 3 repetitions, all PASS | 9/9 PASS | Counter unavailable (-1) |
| Source-built 2.30.0 | 3 repetitions, all PASS | 9/9 PASS | 0 after each cycle; two-window peak 105 |

The second build uses Ubuntu's original DFSG SDL 2.30.0 source archive (MD5
`56437c2bac754e7d310c3ba98aa7fe58`), locally instrumented. Metal was disabled
because the DFSG archive omits its precompiled shader header. This matches the
upstream version, **not** Ubuntu's patched amd64 binary or EGL/driver environment.

Apple ASan explicitly rejects `detect_leaks=1` as unsupported on this platform.
Thus these passes verify rendering/teardown and ASan/UBSan, **not a Linux LSan
fix**. No local Linux, Docker or VM is available. The next hosted Linux run has
not been triggered; the original offscreen leak and its exact backend owner
remain open. Protocols, persistence, firmware, relay and sprites are untouched.
