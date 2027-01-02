# 2027-01-02 · Paint v1.1 tablet first-Run / PCH comparison protocol

## Purpose, baseline, and status
- Reproducible one-session protocol for the actual Cxxdroid target: compare `STDLIB` vs `PROJECT` PCH (optional `OFF` only if a fallback/reference is needed), separate terminal build stages from IDE cold/repeat Run, and do one small functional smoke pass.
- Pinned source: `main` commit `afce836c49c401a82bbbc987fe6d6ebd33737366`. Same Android ARM64 assets `libpaint_core.a` and `libpaint_codec.so`; never rebuild or replace them for this test.
- Target constraints: Cxxdroid 5.6, Clang 9.0.1, CMake 3.20.3, GNU Make, ARM64 / 4 GB RAM. Same device, same charger/thermal conditions, same parallelism (`--parallel 2`).
- Status: prepared from prior source/doc audit and MiniMax's original PCH report; **no command in this protocol was executed by this worker; all real-device runs and comparisons are NOT RUN**. `cmake -E time`, `sha256sum -c`, `cmake --build --parallel`, `find`, `grep`, `touch` and the download loop pattern are supported by prior tablet/repo evidence; they are still unexecuted for this protocol.
- No repository source, README, prebuilt artifact, user file, or cache is modified by this protocol. Only final recording rows belong in the handoff reports. Terminal timing does modify its own throwaway test copies: `touch` changes `hp15.cpp`/`hp2.hpp` timestamps and the relink step deletes/replaces the test executable in that build directory; do not call those copies unmodified or reuse them for a clean comparison.

## Original PCH report boundary (confirmed)
The original MiniMax report settles the earlier factorial ambiguity: it tested 6 configs = `{base, A}` (header hygiene) × `{OFF, STDLIB, PROJECT}` with 3 fresh-build runs each, MinGW-w64 GCC 16.2.0 / CMake 3.20.5 / **Ninja** / `-j2`, SDL2 2.32.10 / SDL_ttf 2.24.0. It timed a 13-TU OBJECT library (configure + object compile; **no link**). Medians: base-STDLIB 8.05 s, A-STDLIB 7.58 s, base-PROJECT 7.11 s, A-PROJECT 6.74 s; PCH 58.3 MiB STDLIB vs 98.3–98.4 MiB PROJECT; `hp15.cpp` touch incremental improved 1.14 → 0.77 s, `hp2.hpp` touch incremental worsened ~6%. Those are Windows GCC relative compile-only numbers, not tablet values and not first-Run totals. The earlier local report text labeled the generator `MinGW Makefiles`, but the sampled CMakeCache files (`base-STDLIB-run1`, `A-PROJECT-run3`) explicitly record `CMAKE_GENERATOR:INTERNAL=Ninja`, and the reply-to-chatgpt report confirms MinGW-w64 GCC 16.2.0 / Ninja for the same values; the caches and reply supersede that conflicting label.

## Safety and isolation (read before running anything)
**Copied source/build folders do NOT redirect artwork.** On `__ANDROID__`, `experiments/prebuilt_paint/hp7.cpp` hardcodes the app data directory as `/sdcard/Download/paint/prebuilt-preview/`. `App::init(true)` probes it by creating/removing `.paint-check-*`, reads `Paint-auto.paint`/`Paint-colors.txt`, and all saves/autosave/favorites use that directory. Therefore every copied test folder and the existing preview share the same app data path. Do not assume `/storage/emulated/0` on a secondary profile.
- **Robust no-source-change approach:** run all IDE/Run/Boot/smoke tests in a separate Android user profile (secondary user / private space / work profile) or a separate device where Cxxdroid is installed. In that active profile, verify `/sdcard` resolves to this profile's storage and that `/sdcard/Download/paint/prebuilt-preview/` is absent/empty and disposable before starting; do not assume `/storage/emulated/0`. Use the active profile's verified Cxxdroid `files/` directory for all protocol downloads/builds; never silently create a different parent directory. Check that the app log `Paint directory:` line (or the directory shown in the Files panel) reports `/sdcard/Download/paint/prebuilt-preview/`. Do not touch the primary profile's artwork, caches, or preview directory.
- **If no isolated profile/device is available:** run only the terminal build timing section (it writes only inside new test folders after setup verifies the active-profile files directory) and defer IDE cold/repeat Run, Boot, functional smoke, and animation; mark them NOT RUN. Do not temporarily rename/delete the existing preview directory and do not use the primary profile's preview artwork as throwaway data.
- Never clear app caches, never overwrite/delete formal `files/paint/` or existing preview folders, and never create test folders with names that already exist. Commands below guard against overwrites and fail fast rather than cascading from a wrong directory.

## Prerequisites and setup (tablet terminal)
Run in the Cxxdroid terminal of the active profile. First verify that profile's existing Cxxdroid `files/` directory; do not create it. Prefer the documented `/sdcard` alias only if it exists and resolves to this active profile's storage; otherwise replace `FILES` with the active-profile path verified on the device (from the terminal/Cxxdroid Files panel). Never hard-code `/storage/emulated/0` for a secondary profile:

```sh
# Example only if /sdcard resolves to the ACTIVE profile; otherwise use its verified path.
FILES=/sdcard/Android/data/ru.iiec.cxxdroid/files
[ -d "$FILES" ] && [ -w "$FILES" ] || { echo "STOP: verify active-profile FILES; do not create it"; exit 1; }
cd "$FILES" || { echo "STOP: cd FILES failed"; exit 1; }
echo "ACTIVE FILES: $(pwd)"
```

Now stage the pinned 28-file source set in a new folder. Every failure (`cd`, download, move, remove) stops this block; checksum failure stops setup before any build. Do not continue unless both OK lines and `SETUP OK` appear:

```sh
PIN=afce836c49c401a82bbbc987fe6d6ebd33737366
[ -d "$FILES" ] || { echo "STOP: FILES not verified"; exit 1; }
cd "$FILES" || { echo "STOP: cd FILES failed"; exit 1; }
SRC=$FILES/paint-v11-src-afce836
test ! -e "$SRC" || { echo "STOP: $SRC already exists"; exit 1; }
mkdir "$SRC" || { echo "STOP: mkdir SRC failed"; exit 1; }
cd "$SRC" || { echo "STOP: cd SRC failed"; exit 1; }
for f in CMakeLists.txt SHA256SUMS libpaint_core.a libpaint_codec.so paint.cpp hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp hp9.hpp hp13.hpp hp16.hpp hp2.cpp hp3.cpp hp4.cpp hp6.cpp hp7.cpp hp9.cpp hp10.cpp hp11.cpp hp12.cpp hp13.cpp hp14.cpp hp15.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/$PIN/experiments/prebuilt_paint/$f" -o "$f.tmp" || { echo "STOP: download failed: $f"; exit 1; }
  if [ -e "$f" ] && cmp -s "$f.tmp" "$f"; then
    rm -f "$f.tmp" || { echo "STOP: rm failed: $f.tmp"; exit 1; }
  else
    mv "$f.tmp" "$f" || { echo "STOP: mv failed: $f"; exit 1; }
  fi
done
sha256sum -c SHA256SUMS || { echo "STOP: checksum failed"; exit 1; }
echo "SETUP OK in $(pwd)"
```
Record the checksum output; require `libpaint_core.a: OK` and `libpaint_codec.so: OK`. This verifies the pinned assets; it is not a rebuild/reproducibility test. Record `cmake --version`, `make --version`, and `clang++ --version` (toolchain identity) in the session header.

Create independent fresh source copies for IDE and terminal tests under the verified `$FILES`; do not reuse them after terminal timing modifies timestamps/the executable:

```sh
[ -d "$FILES" ] || { echo "STOP: FILES not verified"; exit 1; }
mkcopy() {
  test ! -e "$1" || { echo "STOP: $1 exists"; return 1; }
  mkdir "$1" || { echo "STOP: mkdir failed: $1"; return 1; }
  cp "$SRC"/* "$1"/ || { echo "STOP: cp failed: $1"; return 1; }
  echo "COPY OK: $1"
}
mkcopy "$FILES/paint-v11-ide-stdlib" || { echo "STOP: copy failed"; exit 1; }
mkcopy "$FILES/paint-v11-ide-project" || { echo "STOP: copy failed"; exit 1; }
mkcopy "$FILES/paint-v11-term-stdlib" || { echo "STOP: copy failed"; exit 1; }
mkcopy "$FILES/paint-v11-term-project" || { echo "STOP: copy failed"; exit 1; }
```
All four must print `COPY OK`; otherwise stop. Optional `OFF` mode, only if needed: create `paint-v11-term-off` with the same `mkcopy` and configure with `-DPAINT_ENABLE_PCH=OFF`. `$SRC` is the staging copy; only terminal test copies are touched by `touch`/relink.

## A. Terminal build timing (safe without running the app)
Run one mode at a time with the fail-fast function below; it checks the active `$FILES`, `SRC` and fresh `BLD`, and returns immediately if configure or any build fails so later steps cannot run from a wrong directory. **Do not run the second mode until the first prints `DONE` and its values are recorded.** Always use new empty build directories. `--parallel 2` matches the target environment.

`cmake -E time` may report only whole seconds on Cxxdroid. If its resolution is coarser than needed for short steps (configure, no-op, relink, small increments), use an external stopwatch (0.1 s) around each command, or repeat the step N times (e.g., 5 consecutive no-op builds, or 5 delete-output-and-relink cycles) with a stopwatch and report `total/N` with N stated; never report a rounded `0 s` as exact. Relink time always includes Make/CMake invocation overhead, not just the linker.

```sh
run_term() {
  MODE=$1; SRC=$2; BLD=$3
  echo "=== MODE=$MODE ==="
  [ -d "$FILES" ] || { echo "STOP: FILES not verified"; return 1; }
  cd "$FILES" || { echo "STOP: cd FILES failed"; return 1; }
  [ -d "$SRC" ] || { echo "STOP: SRC missing: $SRC"; return 1; }
  [ ! -e "$BLD" ] || { echo "STOP: BLD already exists: $BLD"; return 1; }

  echo "--- configure (measured) ---"
  cmake -E time cmake -S "$SRC" -B "$BLD" -DCMAKE_BUILD_TYPE=Release -DPAINT_PCH_MODE="$MODE" || { echo "STOP: configure failed"; return 1; }
  [ -f "$BLD/CMakeCache.txt" ] || { echo "STOP: CMakeCache missing"; return 1; }
  grep -E 'PAINT_(PCH_MODE|ENABLE_PCH|USE_PREBUILT)' "$BLD/CMakeCache.txt" || { echo "STOP: PCH cache check failed"; return 1; }

  echo "--- full build including PCH creation and link (measured) ---"
  cmake -E time cmake --build "$BLD" --parallel 2 || { echo "STOP: full build failed"; return 1; }
  [ -x "$BLD/PaintPrebuiltPreview" ] || { echo "STOP: PaintPrebuiltPreview missing after full build"; return 1; }
  find "$BLD" -type f \( -name '*.pch' -o -name '*.gch' \) -exec ls -l {} \;

  echo "--- no-op build (measured) ---"
  cmake -E time cmake --build "$BLD" --parallel 2 || { echo "STOP: no-op build failed"; return 1; }

  echo "--- elapsed incremental build with relink, including Make/CMake overhead (measured) ---"
  rm -f "$BLD/PaintPrebuiltPreview" || { echo "STOP: remove test executable failed"; return 1; }
  cmake -E time cmake --build "$BLD" --parallel 2 || { echo "STOP: relink build failed"; return 1; }
  [ -x "$BLD/PaintPrebuiltPreview" ] || { echo "STOP: PaintPrebuiltPreview missing after relink"; return 1; }

  echo "--- incremental build after touch hp15.cpp (measured) ---"
  touch "$SRC/hp15.cpp" || { echo "STOP: touch hp15.cpp failed"; return 1; }
  cmake -E time cmake --build "$BLD" --parallel 2 || { echo "STOP: hp15 incremental build failed"; return 1; }

  echo "--- incremental build after touch hp2.hpp (measured; optional if time-limited) ---"
  touch "$SRC/hp2.hpp" || { echo "STOP: touch hp2.hpp failed"; return 1; }
  cmake -E time cmake --build "$BLD" --parallel 2 || { echo "STOP: hp2 incremental build failed"; return 1; }

  echo "DONE MODE=$MODE (this function modified throwaway SRC timestamps and replaced test executables; use fresh folders for repeats)"
}

# Run STDLIB first; only after DONE and recording, run PROJECT:
run_term STDLIB "$FILES/paint-v11-term-stdlib" "$FILES/paint-v11-bld-stdlib"
# run_term PROJECT "$FILES/paint-v11-term-project" "$FILES/paint-v11-bld-project"
```

Check active PCH mode from the recorded configure message and cache:
- Any mode: require configure output `Paint: using prebuilt hp5, hp8, hp16 (Android ARM64)` and cache `PAINT_USE_PREBUILT:BOOL=ON`.
- STDLIB: require `Paint: standard-library PCH enabled (PAINT_PCH_MODE=STDLIB)` and cache `PAINT_PCH_MODE` value `STDLIB` with `PAINT_ENABLE_PCH:BOOL=ON`.
- PROJECT: require `Paint: project PCH enabled (SDL2 + Paint headers + standard library)` and cache `PAINT_PCH_MODE` value `PROJECT` with `PAINT_ENABLE_PCH:BOOL=ON` (the cache type may be `STRING` or `UNINITIALIZED`; check the value).
- If the output says `Paint: regular per-file compilation (PCH disabled or unsupported)` or the cache differs, record the actual mode, stop the mode run, and treat that PCH row as invalid/retry (never label it STDLIB/PROJECT evidence).
- Optional OFF: use fresh `term-off`/`bld-off` paths, configure with `-DPAINT_ENABLE_PCH=OFF` and `-DPAINT_PCH_MODE=STDLIB`; require cache `PAINT_ENABLE_PCH:BOOL=OFF` and the regular per-file compile message. Otherwise use the same guarded steps.

### Stage definitions (terminal)
- `configure`: CMake configure only; no object compile or PCH creation; includes CMake/Make generation overhead.
- `full_build_incl_link`: fresh configure's subsequent build; includes PCH creation + 13 object compiles + executable link.
- `noop_build`: unchanged rebuild in the same directory; expected no compile/link (verify output, do not assume); includes Make/CMake overhead.
- `relink_build` (elapsed incremental build with relink): after deleting only the throwaway test executable in that build directory, the timed rebuild; verify only the relink/link-output step ran; it **includes Make/CMake invocation overhead**, is not a pure linker-time measurement, and must not be subtracted from other runs to estimate a stage.
- `inc_tu`: `touch hp15.cpp` then timed build; verify which object(s)/PCH rebuilt.
- `inc_hdr`: `touch hp2.hpp` then timed build; verify which objects/PCH rebuilt. Optional if the session must be shortened; note omission.
- Keep all logs local; do not paste raw logs into public docs. Use fresh directories/copies for every repeat; record every run (median only with stated N).

## B. IDE cold/repeat Run (only after isolation is guaranteed)
Use the fresh IDE source copies (`paint-v11-ide-stdlib`, `paint-v11-ide-project`) in the isolated Android profile. Do not open the terminal test copies in the IDE; the IDE/build process may create its own build files, and terminal timing must not touch these copies.
1. Close any prior Paint/test app. In Cxxdroid, open the fresh folder as a CMake/SDL graphical project (same workflow as `experiments/prebuilt_paint/README.md`); target is `PaintPrebuiltPreview`; do not compile `paint.cpp` alone.
2. **Mode verification:** STDLIB is the default, but still verify. For PROJECT, if the IDE supports CMake cache/arguments, pass `-DPAINT_PCH_MODE=PROJECT -DPAINT_ENABLE_PCH=ON`; otherwise do not edit source. Verify IDE build output shows `Paint: project PCH enabled (SDL2 + Paint headers + standard library)` and, if reachable, `CMakeCache.txt` has `PAINT_PCH_MODE` value `PROJECT`. If the IDE cannot expose/verify PROJECT selection without source edits, mark **IDE PROJECT NOT RUN / mode unverified**; do not label its timings PROJECT. Fallback: report terminal PROJECT build timing only; do not infer IDE PROJECT from it.
3. **Cold Run (new folder, no prior IDE build cache):** with a stopwatch/phone timer, start timing when tapping Run, stop when the canvas is first visible; record `Run_to_first_canvas` (to 0.1 s). Then open Files and record `Boot` ms, `Zlib` initial state (`Not loaded` on clean start), and `Codec` state (`Not loaded yet` before any task). Also record whether the app log `Paint directory:` line or the directory shown in Files is the isolated preview path. Trusted Boot is the in-process value from Files/`PAINT_BOOT_MS`, not the wall-clock Run total.
4. **Repeat Run:** without changing any source or settings, tap Run again in the same folder after ~5 s; time tap-to-first-canvas; verify build log shows no compile/link; record Files `Boot` and `Zlib` state. If it rebuilds, record actual and mark repeat-cache status appropriately.
5. Record `cold_Run`, `repeat_Run`, and `Boot` separately. `cold_Run` includes IDE configure/build/link/package/launch plus app startup; `Boot` is only in-process entry-to-first-frame. An "unattributed pre-Boot time" (`cold_Run` minus same-run `Boot`) may be recorded and labeled as a residual only, never attributed to configure, compile, link, or packaging from unrelated terminal runs. Never estimate stage durations by subtracting unrelated runs.
6. Repeat the IDE cold/repeat sequence for PROJECT only if its active mode was verified; otherwise leave its IDE rows NOT RUN. Same device state/charging; one mode at a time.

## C. One small functional smoke pass (isolated throwaway profile only)
Perform once after timing (use whichever mode is verified/available; record which). Use a small throwaway canvas/drawing in the isolated profile; no existing artwork is loaded.
1. Clean launch; Files shows `Zlib: Not loaded` and `Codec: Not loaded yet` before any save/open task (record Boot/Zlib/Codec). If an unexpected recovery prompt appears, do not confirm overwrite; use a new canvas in the throwaway profile only. For the smallest preset: **New** → **New canvas** → **1280 x 800** → **Create**.
2. Draw a short stroke. Files → **Save PNG**, then **Open PNG**; verify the blank/stroke image looks restored. Files → **Save Project** (PT3), then **Open Project**; verify it reopens without error and the image/layer is present.
3. Code → **Save image code** (or **Copy image**) to produce an IM1 code, then **Open image code** (or **Paste code from clipboard**); verify reopen succeeds and image is present. Keep the drawing small; if a code is too long, use the 1280 x 800 throwaway canvas rather than large layers.
4. After the first PNG/PT3/IM1 compressed task completes, reopen Files and record `Zlib: Ready` (or Unavailable if genuinely absent) and `Codec: Dynamic module` or `Built-in fallback`. Log equivalents if visible: `PAINT_ZLIB LOADED_ON_DEMAND`, `PAINT_CODEC MODULE_OK / BUILTIN_FALLBACK`. Save/open success is required; record module-vs-fallback as the observed compatibility path rather than silently changing it.
5. Code → **Animation Preview** → **A+C**, wait past draw/handoff and observe flow; switch to **A+B**, observe breathing; close preview. No new FPS benchmark is required. Record PASS/FAIL and backend text if visible (`PAINT_ANIMATION_BACKEND`).
6. Cleanup: only in the dedicated throwaway profile, remove test files/artwork generated by this smoke pass if desired; never delete or alter primary-profile data.

## Recording tables (use actual observed values; `N/A`/`NOT RUN` where missing)
### Session header
- Date/time + operator; device/profile used (primary vs isolated throwaway); active-profile `FILES` path verified; Android version; Cxxdroid version; `clang++`/`cmake`/`make` versions; commit `afce836c49c401a82bbbc987fe6d6ebd33737366`; `sha256sum -c` both OK; battery/charging/thermal notes; `Paint directory:` observed; timer method/resolution (including stopwatch or N-repeat method for short steps); free RAM/storage if obtainable; any interruption/failure.

### Terminal build timing (one row per mode/run; fresh build dir)
| Mode | SRC/BLD folder | Active PCH verification (cache + message) | PCH file (bytes or MiB) | configure (s) | full build incl link (s) | no-op (s; incl Make/CMake overhead) | relink incremental build (s; incl Make/CMake overhead) | inc hp15.cpp (s; objects/PCH) | inc hp2.hpp (s; objects/PCH) | notes/errors |
|---|---|---|---:|---:|---:|---:|---:|---|---|---|
| STDLIB | | | | | | | | | | |
| PROJECT | | | | | | | | | | |
| OFF (optional) | | | | | | | | | | |

### IDE cold/repeat Run (isolated profile; one row per mode/run)
| Mode | Fresh IDE folder | Mode verified? (log/cache) | Cold Run tap→canvas (s) | Repeat Run tap→canvas (s) | Boot (ms) from Files/log | Zlib at clean start / after smoke | IDE compile+link on cold? repeat? | Unattributed pre-Boot residual (label only) | notes/errors |
|---|---|---|---:|---:|---:|---|---|---|---|
| STDLIB | | | | | | | | | |
| PROJECT | | | | | | | | | |

### Functional smoke pass (single pass, isolated throwaway data)
| Check | Condition | Expected | Actual | Result |
|---|---|---|---|---|
| Clean startup | isolated, no previous test files | Boot shown; Zlib Not loaded; Codec Not loaded yet | | |
| PNG | save + open small stroke | opens, pixels present; Zlib becomes Ready; Codec module/fallback shown | | |
| PT3 | save + reopen project | opens, layer/stroke preserved | | |
| IM1 | save/copy code + open code | opens, image present | | |
| Delayed zlib/CRC | first compressed op vs startup | load on first task, not startup; Codec state recorded | | |
| Animation | A+C then A+B | both display and hand back; no FPS benchmark | | |

## Acceptance / NOT RUN / next steps
- This protocol is runnable as prepared; **no tablet execution, IDE Run, Boot, smoke, or STDLIB-vs-PROJECT device comparison was run in this task — all NOT RUN**.
- A complete session fills both tables with observed values and verified mode labels; if isolation or IDE PROJECT selection cannot be verified, record the affected rows as NOT RUN and keep the residual gap explicit rather than inferring it.
- Original preparation metadata (observed, not guessed): DSH model/selection record is `deepseek-account` / `deepseek-flash`, matching the preamble. At 10:35:58 +08:00 (~1.7 min into the protocol-preparation task), session-log counters across 9 `assistant/message` records were input 19,952 / output 18,706 / cache-read 1,471,488 / total 1,510,146 token counters; cache-read tokens are context-cache reads, not quota or billing, and the total is their arithmetic sum, not an invoice. Final completion call after that file was written is not included.
