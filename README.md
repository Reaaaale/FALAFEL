# Falafel Device

2026-12-11 UI refinement: consistent titles/Back and primary actions, real unread
badge, readable Settings rows, larger desktop message bubbles, Sudoku peer/value
highlighting, resume card, protected New-game flow and clearer victory metrics.
The 336px grid, sprites/swipes and backend protocols remain. Full macOS 13/13
and S3 host 6/6 pass normal and ASan/UBSan; root regressions 20/20 pass; native
Cocoa/Metal flow and S3 build pass. Physical S3 acceptance is pending.
See [current UI, resource results and remaining acceptance](docs/gui-release-readiness.md).

Current Sudoku milestone (2026-12-10): shared offline hard 6x6 Sudoku is
implemented with 2x3 blocks, popup-only input, unlimited errors, exact 36-cell
victory, monotonic pause/resume timing, records and versioned file/NVS restore.
Home, five personalities and swipe/rotation are unchanged. macOS tests 13/13
normal and ASan/UBSan; S3 host tests 6/6 normal and ASan/UBSan; root 20/20;
S3 build and native Cocoa/Metal flow pass. Hardware validation remains open.
See [rules, migration, test matrix and commands](docs/sudoku.md).



Falafel is a portable C11 application core plus an LVGL desktop simulator for a
paired-device messaging experiment. Two simulator instances now exchange E2EE
mailbox messages through a self-hosted relay, with offline recovery.
All five personality selections remain local in the encrypted simulator.

The ESP32-C6 lab firmware now integrates the existing E2EE mailbox/link with
Wi-Fi/TCP, explicitly provisioned identities and NVS. Host/SDL integration and
C6 cross-build pass. The user confirms successful real bidirectional
C6 -> Proxmox -> Mac E2EE and reset recovery. Optional mTLS for relay/C6/simulator
is implemented and software-verified; physical mTLS and deployment are pending.
See [mTLS setup, tests, hardware trial and rollback](docs/mtls.md).
See [C6 lab build, provisioning and acceptance test](docs/c6-relay-transport.md).

## Build and test

The five official profiles are `mac_simulator`, `c6_lab`, `c6_mtls_lab`,
`s3_graphics` and the explicitly **unavailable** `s3_device`. Use
`python3 tools/build_profile.py <profile>` to configure/build an available profile.
See [profile commands, CMake boundaries, CI and measured regressions](docs/build-profiles.md).
The S3 graphics demo remains separate; no integrated S3 device firmware exists.

```sh
cmake -S . -B build/tests -G Ninja -DFALAFEL_ENABLE_SANITIZERS=ON
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure

cmake -S simulator -B build/simulator -G Ninja
cmake --build build/simulator
ctest --test-dir build/simulator --output-on-failure
```

The simulator's thirteen CTests include SDL-only and LVGL shutdown/rendering checks.
Headless GUI tests explicitly use dummy/software; local ASan/UBSan suites pass
with two SDL versions. The original Linux offscreen/OpenGL leak remains open;
see [LSan evidence and scoped CI workaround](docs/simulator-lsan.md).

The simulator configure downloads pinned LVGL 9.4.0 and requires SDL2. Core
tests need CMake, a C11 compiler, and Python 3 for relay integration.
The crypto target downloads the pinned official Mbed TLS 3.6.7 release archive
and verifies its SHA-256 hash.

After building `build/tests`, run `python3 test/test_relay_tls.py -v` for the
mTLS suite alone. Other build trees require `--probe PATH`; see
[probe selection and repeated mTLS checks](docs/mtls.md#local-software-reproduction).

The test suite includes relay fault injection and a headless C
application→transport→relay→transport→application integration test. The simulator
has SDL input/rendering, controller and two-window E2EE integration tests.
A physical-menu-button action (F2 in the simulator) opens Messaggi, Giochi and
Impostazioni, with explicit back paths and isolated Home swipes. Home has no
touch Menu button. S3 Key3/GPIO18 opens Settings or Menu via the platform adapter.
Messaggi retains its working desktop history; Giochi contains Sudoku 6x6 and
Impostazioni exposes available backend data and controls. Navigation is tested at three
prototype diameters; see [simulator navigation and tests](simulator/README.md).

## Cryptographic foundation

Milestone 3A adds a portable Mbed TLS provider for secure random generation,
X25519, HKDF-SHA256, AES-256-GCM, constant-time comparison and secure erasure.
The headless runtime and LVGL simulator use this provider through the existing
Noise K mailbox/link for E2EE messages. The simulator has no event-v1 fallback.
The ESP32-C6 hardware experiment and flash commands are documented in
`experiments/esp32c6-crypto/README.md`; ESP32-S3 remains the final target.

SEC-002 validates the isolated **ESP-IDF 5.5.6 / Mbed TLS 3.6.7 development
baseline for C6**, including corrected ECC source and linked code, clean C6
builds and host/E2EE/sanitizer regressions. Use the child-process wrapper in
[the firmware guide](firmware/README.md); the old global 5.5.2 installation is
retained unchanged. **Permanent real identities remain NO-GO on C6/S3** until
device entropy and key protection are verified. No provider/protocol change.
See [SEC-002 results](docs/security/SEC-002.md) and the historical
[SEC-001 assessment](docs/security/SEC-001.md).

[SEC-003](docs/security/SEC-003.md) prepares the existing C6 experiment for real
hardware: 14 device checks compiled, focused host and ASan/UBSan suites passing,
and an exact manual flash/UART/reboot procedure. **Hardware tests NOT RUN;
SEC-003 remains OPEN and permanent identities NO-GO.** No flash was executed.

Milestone 3B.1 evaluates the exact suite
`Noise_XX_25519_AESGCM_SHA256` in isolated macOS and ESP32-C6 experiments.
Desktop and independent-vector tests and the C6 cross-build pass; physical C6
execution and a backend that reuses the 3A primitives remain required before
adoption. See `experiments/noise-feasibility/README.md`.

Milestone 3B.2 adds a portable desktop pairing state machine and two-process
macOS harness, including a 12-digit SAS and authenticated bilateral approval.
It remains isolated from GUI, relay, event-v1 messaging and persistence. See
`experiments/desktop-pairing/README.md`.

Milestone 3B.3 persists the local identity and verified peer across desktop
restarts. The private X25519 key is stored in macOS Keychain; atomic metadata
contains only public state. Corrupt and interrupted saves fail closed, and
explicit unpair may rotate the identity. The pairing remains outside event-v1
and application E2EE.

## Run two devices

The simulator requires separate existing identity/mailbox files. For local tests,
explicitly provision one random demo pair once into a new trusted directory:

```sh
mkdir -p /tmp/falafel-e2ee-demo
./build/simulator/falafel_mailbox_fixture provision /tmp/falafel-e2ee-demo
```

Then run the relay and the two devices in separate terminals:

```sh
python3 relay/falafel_relay.py --e2ee-only --pair 1:2 --port 7777 \
  --data /tmp/falafel-e2ee-demo/relay.json
./build/simulator/falafel_simulator --device 1 --peer 2 \
  --identity /tmp/falafel-e2ee-demo/1.identity --mailbox /tmp/falafel-e2ee-demo/1.mail --init-history
./build/simulator/falafel_simulator --device 2 --peer 1 \
  --identity /tmp/falafel-e2ee-demo/2.identity --mailbox /tmp/falafel-e2ee-demo/2.mail --init-history
```

Open the envelope and choose “Invia: Sto arrivando”. Missing/corrupt credentials
or mailbox stop startup; the simulator never provisions or resets them and
rejects legacy `--data`. `--init-history` explicitly creates the application archive and migrates local
mailbox v1 to archive-bound v2 before slot reuse. Later starts can omit it; a
missing/wrong upgraded archive is never reset. `--history DIR` overrides the
default `<mailbox>.history`. Keep identity, mailbox and archive together.
The fixture bypasses SAS pairing and stores private
keys in local 0600 files; it is explicitly test/demo enrollment. Keychain loading
is not integrated. The relay receives no private keys. See
[the simulator guide](simulator/README.md) for flags, shutdown, architecture and
limits. Stop/restart either device or the relay to exercise offline recovery.

## Reliability guarantees

- GUI commands are volatile requests; STORED confirms a durable history intent.
  Active-outbox enqueue follows. Authenticated peer receipts mean durable inbox
  acceptance, never remote reading.
- Exact ciphertext retry, reconnect and saved receipts recover pending delivery.
- Relay cached replay/live delivery waits for space in its 65,536-byte output
  buffer; slow readers do not need the backlog to fit at once. Cache GC remains
  unimplemented. See [relay regression coverage](relay/README.md).
- A dedicated worker owns crypto, network and storage. Bounded atomic queues let
  LVGL process events without waiting for those operations.
- AES-GCM application history restores sent/received text, delivery and local read
  states; ID-based GUI upserts suppress duplicates after replay/restart.
- Receive consumption follows durable idempotent history commit. Active slots are
  freed only after archiving exact ciphertext/receipts; archived IDs are retained.
- Eight active records per direction are reusable. The current archive limit is
  1024 total IDs/device; history/relay FULL gives explicit backpressure, no eviction.
- Local snapshot v1 migrates explicitly to archive-bound v2 (8376 -> 8392 bytes).
  Old outgoing text not previously persisted is marked unavailable during import.

See `docs/architecture.md` for the state machine and limits and
`docs/protocol.md` for the wire format.

## MVP boundaries

The simulator and headless runtime protect mailbox message content end to end,
but remain local development prototypes. Plain TCP routing is unauthenticated;
optional mTLS authenticates certificates and authorized routing IDs. Production
identity enrollment, protected keys, networking/display adapters and rollback protection are
not supplied. The encrypted local history key derives from the existing private
identity; fixture key-file compromise exposes history. See
[the persistence/key-management design](docs/application-persistence.md). The legacy core
and mixed relay mode remain available for existing tests; the GUI does not use
them as a messaging fallback. Noise-C pairing/live-IK experiments remain separate.

A separate [graphics-only S3 demo](experiments/esp32s3-graphics/README.md) now
cross-builds for the user-confirmed Waveshare ESP32-S3-Touch-AMOLED-2.16
(CO5300 480 × 480, CST9220 touch, 16 MiB flash/8 MiB PSRAM). It reuses Home,
120 sprites across Taxi, Cuoco, Promemoria, Parrucchiere and Tabacchino, with swipe rotation without networking or messaging. After the user's
first hardware runs were too slow, the opaque-v3 demo reached user-reported
527–543 ms turns with all 24 frame steps and acceptable visuals. The new
`build/s3-graphics-large` profile enlarges Falafel about 30%, labels from 16 to
24px, and the envelope/dots. Native opaque RGB565/LZ4 sprites, one-frame cache
and zero temporary layers are retained; source/simulator assets are unchanged.
The 2,262,832-byte image and normal/sanitized layout/decoder/input tests pass.
Six user-supplied large-v4 hardware traces now report 778–802 ms, all with 24
steps/105 flushes; warm post-run heap readings stabilize. Final panel scanout,
visual/readability approval and endurance remain open; see the linked evidence. No agent flash occurred, and C6 firmware is unchanged.
The current `build/s3-graphics-sram` experiment preserves that layout while
moving two draw buffers (96,000 bytes) to internal DMA-capable SRAM, audited at
startup. SRAM and OFF PSRAM-control builds pass; both are 2,267,648 bytes.
Host tests pass 2/2 normally and 2/2 with ASan/UBSan, with identical rendered
pixels. Neither v5 variant has device timing yet; improvement is unverified.

An experimental ESP-IDF NVS backend implements existing mailbox/history callbacks
without format changes. C6 cross-build and normal/sanitized host recovery tests
pass; physical power-cut/GC and S3 verification remain pending. No worker or
identity provisioning is added; the embedded Mbed TLS issue still excludes real
data/identities. See [firmware commands](firmware/README.md) and
[storage guarantees and limits](docs/embedded-storage.md).

The isolated Milestone 3C.2A offline encryption module now provides authenticated
Noise K envelopes using the shared provider and persisted pairing identities.
It supports up to 122 plaintext bytes within 256-byte envelopes. It is connected to the headless 3C.2C runtime through the mailbox. See [the design and test commands](docs/async-e2ee-design.md)
for its API, optional Noise-C interoperability suite and security limitations.

Milestone 3C.2B adds an isolated persistent mailbox with a portable storage API,
a POSIX atomic-file backend, eight legacy lifetime records per direction, exact-byte
retries and authenticated durable-acceptance receipts. Its typed data payload
allows 117 application bytes. Application consumption uses an explicit
peek/consume contract requiring idempotent effects after crashes. Root CTest
includes `mailbox_persistence`, with process-crash and storage-failure tests.
The headless runtime integration is provided by 3C.2C; see the same design document.


Milestone 3C.2C integrates encrypted mailbox data and authenticated peer receipts
with the existing nonblocking TCP adapter and durable Python relay, using explicit
transport v2 while retaining v1 compatibility. Start the relay with `--e2ee-only`
for this path. The headless peer includes an idempotent durable hash-index
consumer. LVGL now reuses the same mailbox/link in a separate worker, committing
encrypted application history before consumption and archiving IDs/receipts
before active-slot reuse. See [run commands and fixture provisioning](experiments/desktop-mailbox/README.md).
`encrypted_tcp_end_to_end` tests separate A/B/relay processes, offline handoff,
relay restart, recovered receipts, partial I/O, forged payloads and capacity.


The first circular Falafel UI now runs in a 466 × 466 SDL window: the supplied
PNGs are scaled to a 320px stage on dark sage with cream text and toasted-orange
accents; swipes select Taxi/Cuoco/Promemoria, and the smaller envelope
opens the real mailbox view, with preset sending and a return button. Three Blender outfits supply 24 frames each; the outfit switches at rear-view
frame 12 without changing the angle. Left/right swipes traverse the rotation in
opposite directions with a 280 ms full-turn target before committing one selection.
The displayed pose is
retained across turns/cancellation, and busy gestures are discarded without
queuing. Decoded-image caching remains disabled. Build/run commands,
memory estimates and the GUI smoke test are in
[the simulator guide](simulator/README.md). Messaging uses the E2EE worker;
protocol, relay implementation and cryptography are unchanged. The converter reads
the shared PNG canvas dimensions; 466 × 466 is the current simulator size, not
the selected 480 × 480 S3 demo display resolution.

Current Blender sources, memory figures, verification and file inventory: [sprite integration](docs/sprites.md).
