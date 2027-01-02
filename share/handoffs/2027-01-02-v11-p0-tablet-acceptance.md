# 2027-01-02 · Paint v1.1 P0 integrated tablet acceptance (candidate package + review)

## Baseline, candidate package, and scope
- **Baseline:** `afce836c49c401a82bbbc987fe6d6ebd33737366` (`afce836`) prebuilt v1.1, original **28-file** manifest. In the delivered local ZIP it is `paint-p0-tablet-preview/baseline-afce836/`, extracted as raw git `afce836` blobs (LF) and byte-identical to the pinned commit; no Test Center code, no prebuilt-library changes.
- **Candidate:** current working-tree integration (`experiments/prebuilt_paint`): 4 modified tracked files (`CMakeLists.txt`, `paint.cpp`, `hp7.cpp`, `hp12.cpp`) + 4 `test_center*` files, no changes to `libpaint_core.a`/`libpaint_codec.so`/`SHA256SUMS`, `src/`, animation, or root README. Repository default `PAINT_ENABLE_TEST_CENTER` remains **OFF**; source defaults/source files were not changed by packaging.
- **Delivered local ZIP (not committed/published):** `paint-p0-tablet-preview.zip`, 246,728 bytes, SHA-256 `A09E70A7354BB1006DFE3B6EE98D3BF354582A3B4402EF0B367DA4C204AACE84`, 63 files. Root folder `paint-p0-tablet-preview/` contains:
  - `baseline-afce836/` — 28 untouched `afce836` files.
  - `candidate-p0-test-center/` — 32 files (baseline 28 + 4 `test_center*`), current candidate content.
  - `tools/run_build_bench.sh` and `tools/README.md` — verified Makefile-only build-stage harness and its docs.
  - `START-HERE.md` — short Chinese extraction/check/one-session/optional-harness guide.
  No desktop executables, build outputs, logs, credentials, private paths, optional dependencies, or existing artwork are included; binaries are only the existing authorized ARM64 `libpaint_core.a` and `libpaint_codec.so`.
- **Packaged-candidate-only adjustments (baseline and repo unchanged):** `CMakeLists.txt` defaults `PAINT_ENABLE_TEST_CENTER=ON` and `PAINT_TEST_BUILD_ID="dev-p0-candidate"`; `hp7.cpp` uses dedicated Android artwork dir `/sdcard/Download/paint/p0-tc-candidate/` (zero `prebuilt-preview` references; desktop pref name `Paint-p0-tc-candidate`); `SHA256SUMS` is LF-normalized (same content as git baseline) so `sha256sum -c` works on Android/Linux. All other 29 candidate files are byte-identical to the current repo working tree.
- **Build IDs:** repo default is still OFF/unset; Pro desktop ON evidence reported `build afce836-dirty` (uncommitted checkout, honest dirty suffix); the packaged candidate is configured to report `build dev-p0-candidate`. Pro final-review evidence (Windows desktop source route, `PAINT_USE_PREBUILT=OFF`, GCC 16.2/CMake 3.20.5/Ninja): OFF has no Test Center objects/strings/normal startup; ON normal startup has empty stdout/no auto-test; headless `--test-center` fresh-process **13 PASS / 0 FAIL / 2 SKIP / 3 NOT RUN, ~18 ms, exit 0**. Those are desktop data, not tablet measurements.

## Prioritized status: blockers, resolved items, follow-ups

### Remaining blockers / prerequisites for acceptance
1. **All real-device checks are NOT RUN.** Packaging ran only source/static/archive checks; no full build or benchmark was repeated. Still pending on Cxxdroid: Android ARM64 prebuilt-route ON build/link/run (`Clang 9/CMake 3.20.3/Unix Makefiles`), Code → Test Center GUI clicks/Run All/Copy report, baseline UI in an isolated profile/device, functional save/open smoke, and any terminal performance or IDE timing. Do not treat desktop evidence or the ZIP validation below as tablet results.
2. **Public README/manifests still omit development-only files.** Both documented 28-file download lists lack the 4 `test_center*` files and the old v1→v1.1 update list omits `paint.cpp`/`hp12.cpp`; only the local ZIP package supplies the 32-file ON-ready candidate. No publish/commit is required for local tablet acceptance; updating public docs/manifests (clearly marking development-only files; default OFF) remains a separate follow-up before public distribution.
3. **Baseline UI isolation remains mandatory.** `baseline-afce836/` still writes/probes `/sdcard/Download/paint/prebuilt-preview/`; run its UI only in an isolated Android user profile or separate device with that path empty/disposable. Candidate package uses only `/sdcard/Download/paint/p0-tc-candidate/`, which cannot target `prebuilt-preview/`. **The baseline terminal harness build does not run Paint**; it only copies/builds/times in fresh temp dirs, so it is safe against artwork.

### Resolved in the current candidate / package (previously listed follow-ups)
4. `project/pt3-checksum-reject` no longer false-PASSes on an empty fixture: it first builds/loads a valid non-empty PT3 fixture and SKIPs with a causal reason when zlib/fixture is unavailable; it fails if the valid baseline load fails before checksum mutation.
5. Copy-report checks `SDL_SetClipboardText` return and surfaces success/failure; worker/runSuite/thread-launch exceptions become FAIL result rows rather than hanging/terminating; build id is an explicit configurable `PAINT_TEST_BUILD_ID` (or git short hash only when clean valid hex, with `-dirty` for modified trees), never paths/credentials.

### Follow-ups / limits to record honestly on device
6. **Run All loads zlib (0→1) and uses in-memory fixtures.** Record clean Files `Boot` ms, `Zlib: Not loaded`, and `Codec: Not loaded yet` **before** Run All; confirm log/Files `Paint directory` is `/sdcard/Download/paint/p0-tc-candidate/`. Test fixtures do not read/write artwork, autosave, favorites, or user files; Copy report is user-triggered clipboard only. Candidate's dedicated data dir avoids existing `prebuilt-preview/`; `START-HERE.md` gives a verified existence-checked fresh-run copy procedure if a new dedicated directory is needed (do not delete/overwrite existing artwork).
7. **Fresh-process vs in-app counts differ by design.** Only `--test-center` runs with `freshProcess=true`; the panel runs `freshProcess=false`, so `codec/zlib-cold` is SKIP in-app. Expect **12 PASS / 0 FAIL / 3 SKIP / 3 NOT RUN** in-app when zlib works (expected; not yet device-observed), versus Pro's actual fresh-process console **13/0/2/3**. `startup/boot-in-process` and `startup/first-run-external` are NOT RUN; `device/physical-touch` and `device/gpu-visual` are SKIP; `device/codec-module-load` is NOT RUN in the panel and must be proven by actual save/open smoke (`PAINT_CODEC`/`PAINT_ZLIB` logs). Never count SKIP/NOT RUN as PASS; exit 0 means only 0 FAIL.
8. **SDL thread ownership / UI boundary.** All SDL render/event/clipboard calls remain on the main thread; the worker runs the SDL-free core and publishes locked snapshots. On the tablet prebuilt route `hp5.o` was compiled `-DPAINT_CONSOLE_ONLY` (`dlopen`/`dlsym`, no SDL from worker); on the desktop source route `hp5.cpp`'s lazy zlib path calls `SDL_LoadObject`/`SDL_Log`, which an in-app cold Run All would invoke from the worker (not exercised by Pro's startup-only ON check). Keep tablet acceptance on the prebuilt route. Minor UI notes: Close/ESC hides the panel without cancelling/joining an in-flight run; Cancel is polled between millisecond-scale checks, so on a fast device it may be unobservable — record NOT RUN rather than inventing a pass.
9. **Order/thermal limitations.** Fixed order (baseline before candidate; all STDLIB before PROJECT) is order/thermal-confounded. For comparable runs, alternate fresh-work invocations (e.g., baseline-STDLIB, candidate-STDLIB, baseline-PROJECT, candidate-PROJECT, then reverse order) or record the fixed order, charging/battery/thermal state, and interruptions; make no strong claim from small deltas. Keep terminal build stages and IDE tap-to-canvas/Boot separate and never subtract unrelated timings.

## Tablet procedure using the delivered ZIP
Extract the ZIP into a verified fresh folder under the active-profile Cxxdroid `files/` directory (no existing directory overwrite; confirm `/sdcard` resolves to that profile). Set `FILES` to that verified path and `PKG=$FILES/paint-p0-tablet-preview`; use `$PKG/candidate-p0-test-center/` for candidate and `$PKG/baseline-afce836/` untouched for baseline. Verify:
- file counts 28/32; `sha256sum -c SHA256SUMS` in both dirs prints `libpaint_core.a: OK` and `libpaint_codec.so: OK`;
- candidate wiring: CMake ON line, `PAINT_TEST_BUILD_ID "dev-p0-candidate"`, Android `dir="/sdcard/Download/paint/p0-tc-candidate/"` and zero `prebuilt-preview` in candidate `hp7.cpp`.

**Priority one session (candidate ON; no hand edits/CMake args needed):**
1. Open `$PKG/candidate-p0-test-center/` in Cxxdroid as a CMake/SDL graphical project (target `PaintPrebuiltPreview`, not `paint.cpp` alone) and Run. Require configure `Paint: using prebuilt hp5, hp8, hp16 (Android ARM64)` and `Paint: Test Center enabled (PAINT_ENABLE_TEST_CENTER=ON, build dev-p0-candidate)`. Confirm no automatic test run at startup and record clean Files Boot/Zlib/Codec and dedicated `Paint directory`.
2. Code → Test Center → (Ready) → **Run All**; record actual summary/rows, copy report, and verify report header `build dev-p0-candidate`, `platform: Android/ARM64 Clang ...`, `mode: in-app` (manual capture if clipboard fails). Prioritize this over optional extras.
3. Optional within same session: Cancel observation (or record NOT RUN), scroll/detail/Close, fresh-process console only if terminal can execute the ON binary, small throwaway save/open smoke in the dedicated p0 data dir to check module/fallback and `PAINT_ZLIB`/`PAINT_CODEC`, Animation Preview A+B/A+C; never touch existing artwork.

**Optional terminal performance (packaged tool, fresh dirs, source-only dirs before IDE build):**
```sh
TOOLS=$PKG/tools
WORK_BASE=$FILES/paint-perf-baseline-$(date +%s)
[ ! -e "$WORK_BASE" ] || { echo "STOP: work exists"; exit 1; }
sh "$TOOLS/run_build_bench.sh" --src "$PKG/baseline-afce836" --work "$WORK_BASE" \
  --route prebuilt --modes STDLIB,PROJECT --runs 3 --jobs 2 \
  --generator "Unix Makefiles" --source-pin afce836 --tag baseline-afce836
WORK_CAND=$FILES/paint-perf-candidate-$(date +%s)
[ ! -e "$WORK_CAND" ] || { echo "STOP: work exists"; exit 1; }
sh "$TOOLS/run_build_bench.sh" --src "$PKG/candidate-p0-test-center" --work "$WORK_CAND" \
  --route prebuilt --modes STDLIB,PROJECT --runs 3 --jobs 2 \
  --generator "Unix Makefiles" --source-pin dev-p0-candidate --tag candidate-p0-dev
```
Use fresh `--work` per invocation; never run harness on a source folder containing IDE build outputs (use clean extraction or run before IDE build). Read `report.csv`/`session.txt` for timer basis, operations, and per-run compiler path/ID/version from CMake state; alternate order or record order/thermal limits as above.

**Optional IDE baseline/candidate timing:** baseline UI only in isolated profile/device; candidate uses dedicated `p0-tc-candidate/` data dir. Fresh IDE folders, same charging/thermal conditions; record tap→first canvas, repeat Run, Boot separately; alternate baseline/candidate repeats or record fixed order/thermal limitations; labels `baseline-afce836` vs `candidate-p0-dev` must never be mixed.

## Package validation evidence (no device run)
- ZIP extracted independently: 1 root folder, 3 subdirectories, 63 files (28 baseline + 32 candidate + 2 tools + `START-HERE.md`); no unexpected paths/extensions/assets or private path/credential markers.
- Both included `SHA256SUMS` verified with `sha256sum -c`: `libpaint_core.a: OK`, `libpaint_codec.so: OK`.
- Baseline 28 files matched raw `git afce836` blobs exactly (`git hash-object --no-filters` vs pinned tree), LF SHA256SUMS.
- Candidate 32 files: expected package-only diff vs repo is exactly `CMakeLists.txt` (ON + `dev-p0-candidate`), `hp7.cpp` (dedicated Android dir + desktop pref rename), and `SHA256SUMS` LF normalization; other 29 files byte-identical to repo. `START-HERE.md` UTF-8/LF.
- Fresh-run copy/sed procedure with `test ! -e` existence checks was syntax-executed on a temporary copy; it rewrites both Android path occurrences and leaves the old path/`prebuilt-preview` untouched.
- Device runs and previous desktop builds are not claimed as rerun here; all tablet checks remain **NOT RUN**.
