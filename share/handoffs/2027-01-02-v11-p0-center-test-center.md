# 2027-01-02 · Paint v1.1 P0 development Test Center (source + wiring + first checks)

## Baseline, scope, and runtime evidence
- Baseline `main` at `afce836` (confirmed `git rev-parse --short HEAD`). Started from the two v1.1 handoffs
  (`2027-01-02-v11-baseline-audit.md`, `2027-01-02-v11-performance-protocol.md`) and `share/INDEX`, `CONTEXT`,
  `STATUS`, `COLLABORATION`, `ARCHITECTURE`, `DECISIONS`, `DEVELOPMENT_MODE`, `TESTS`.
- Write scope honored: only `experiments/prebuilt_paint` application files + CMake, plus this one handoff.
  No README, no `SHA256SUMS` / `libpaint_core.a` / `libpaint_codec.so` / `build_prebuilt.sh`, no `src/`, no
  animation edits (`hp15.cpp`/`hp16.cpp` untouched), no external toolchain or Flash-owned path modified, no
  stage/commit/push. Nothing changed on the finalized animation or the production code paths.
- Runtime evidence (observed, not guessed): DSH `model/selection` = `{"provider":"deepseek-account",
  "model":"deepseek-v4-pro"}`. Usage at final-review handoff time (session projection cache): totals
  uncachedInput 156,072 / output 159,725 / cacheRead 15,014,144 / cacheWrite 0. These are session-log token
  counters (cacheRead is context-cache reads, not quota/billing).

## What was implemented (all source-only, gated behind one option)
- New CMake option `PAINT_ENABLE_TEST_CENTER` (default **OFF**). When OFF nothing changes: the production build
  compiles the same 16 TUs, links the same target, and contains no Test Center implementation, entrance, or fixtures.
- New files (SDL-free core + thin SDL UI, all under `experiments/prebuilt_paint/`):
  - `test_center.hpp` / `test_center.cpp` — SDL-free runner and checks calling real production code
    (`hp5` png/unpng/encode/decode/crc/compressionState, `hp8` projectCode/loadProject, `hp16` loader geometry/timing).
  - `test_center_ui.hpp` / `test_center_ui.cpp` — full-screen in-app panel (Run All, per-module rerun Codec/Project/
    Anim, Cancel, Copy report, scroll + tap-a-row detail), running the core on a `std::thread`; SDL render/event calls
    stay on the main thread.
- Entrance: a `Test Center` button in the Code menu (`menu==10` panel), reachable only when the option is ON.
- Headless path: `PaintPrebuiltPreview --test-center` runs the suite before `SDL_Init`, prints the report, and exits
  with the number of failing checks. No automatic testing at app start.
- Final-review fixes (this task): `pt3-checksum-reject` now builds and loads a valid non-empty fixture before
  mutating the checksum, and SKIPs with a causal reason when zlib is unavailable (never PASSes an empty fixture);
  Copy report checks `SDL_SetClipboardText` return and shows success/failure in the panel; the worker thread and
  `runSuite` are wrapped so launch/run exceptions publish a failed result instead of hanging the panel; and the build
  id is an explicit configurable `PAINT_TEST_BUILD_ID` that falls back to git HEAD only when it is a valid hex hash
  (with a `-dirty` suffix for a modified checkout), so reports never claim a clean commit identity for a modified
  integration and never carry machine paths or credentials.

## Checks and evidence (Windows, portable MinGW-w64 GCC 16.2.0 / CMake 3.20.5 / Ninja 1.12.1 / SDL2 2.32.x, C++17)
- Toolchain note: the pinned portable toolchain lives in a path with spaces; MinGW `ld` rejects its own baked-in
  library prefix. Worked around by copying `mingw64` to a temporary path without spaces for this
  machine only (read-only re-use of the MiniMax toolchain; no toolchain files modified). Source stayed in the checkout.
- OFF build: configure reports `Paint: rebuilding modules from source` and `regular per-file compilation`, **no**
  Test Center message; object list = 16 TUs (no `test_center*`). Binary has no `Test Center` / `Run All` strings.
  Normal startup verified: process initializes SDL video and runs its event loop (still alive after 6 s).
- ON build: configure reports `Paint: Test Center enabled (PAINT_ENABLE_TEST_CENTER=ON, build afce836-dirty)`; object
  list = 16 TUs + `test_center.cpp.obj` + `test_center_ui.cpp.obj`. Binary contains `Test Center` / `Run All`. Normal
  startup verified too, with **empty** stdout (no auto-test at start). The `-dirty` suffix is the intended honesty
  signal: this checkout has uncommitted Test Center/review changes, so the build id must not present as a clean `afce836`.
- Headless run `--test-center` (fresh process): **13 pass / 0 fail / 2 skip / 3 not-run, ~18 ms, exit code 0**.
  PASS: crc32-builtin (0xcbf43926), zlib-cold (state 0 before use), png-roundtrip (4721 B, state 0→1, pixels match,
  lazy load confirmed), png-corrupt-reject, im1-roundtrip (pixels+brush), im1-corrupt-reject, pt3-roundtrip (2 layers,
  flattened pixels match), pt3-checksum-reject (valid fixture loads first, then mutated checksum rejected),
  pt3-oversize-reject, anim-path-invariants, anim-frame-timing, anim-rotate-identity, anim-smoke-finite.
  `PAINT_ZLIB LOADED_ON_DEMAND` logged on first use.

## Honest SKIP / NOT RUN (by design)
- `startup/boot-in-process` NOT RUN in console (no window); recorded by the GUI Files panel, not assertable by the core.
- `startup/first-run-external` NOT RUN — click-Run→canvas total requires external IDE/terminal timing (Flash scope).
- `device/physical-touch` SKIP — needs physical multi-touch.
- `device/gpu-visual` SKIP — needs device GPU + human visual inspection.
- `device/codec-module-load` NOT RUN — dynamic module self-check runs in the real save/open task flow (SDL path).

## Limitations and next steps
- Fixtures are small deterministic in-memory images/canvases; no artwork/autosave/favorites/user files are touched.
- The GUI panel compiles/links and the shared core is validated headlessly, but the panel's on-screen interaction was
  not click-tested on this machine (no scripted input); tablet IDE/device runs remain NOT RUN.
- Animation geometry/timing is checked by the committed `hp16` math only; no SDL animation drawing and no new FPS test.
- Next: build `PAINT_ENABLE_TEST_CENTER=ON` on the tablet, open Code → Test Center → Run All, and use Copy report;
  then a separate Flash timing task measures first-Run, and a final release build must keep the option OFF.
