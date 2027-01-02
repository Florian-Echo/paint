# Prebuilt Paint v1.1 build-stage performance harness

`run_build_bench.sh` is a small POSIX-shell timing harness for the pinned
`experiments/prebuilt_paint/` CMake project. It replaces the manual terminal
section of the v1.1 performance protocol with one repeatable command and one
machine-readable report. It does not run Paint, open user artwork, or replace
the program-internal Test Center. It is not a second test framework.

## What it measures

For every requested PCH mode (`STDLIB`, `PROJECT`, optional `OFF`) and run it
uses a fresh source copy and fresh build directory under `--work`, then records:

| Stage | Meaning |
|---|---|
| `configure_s` | CMake configure only (fresh build dir) |
| `full_build_s` | Fresh build of the default `all` target, including PCH creation, compiles, codec module, and link |
| `noop_s` | Unchanged rebuild in the same build dir; must perform zero compile/PCH/link work |
| `relink_s` | Remove only the throwaway executable in that build dir, then rebuild; link only |
| `inc_tu_s` | `touch` of the throwaway copy of `hp15.cpp`, then rebuild; exactly one TU compile (hp15), no PCH rebuild |
| `inc_hdr_s` | `touch` of the throwaway copy of `hp2.hpp`, then rebuild; must trigger compile/PCH work (exact count varies by mode) |
| `pch_bytes`, `pch_files` | Total size/count of `*.gch`/`*.pch` artifacts in the fresh build dir |

`cmake -E time` provides the timings. Its high-resolution `(clock)` field is
preferred; if a platform only exposes whole seconds, the `timer` column records
`whole` and the harness prints a warning. Every timed step in an `ok` row must
report the same basis; a missing/unparseable timestamp or a mix of `clock` and
`whole` fails the row (`timer_unknown`/`timer_basis_mixed`, with `timer` set to
`unknown`/`mixed`) instead of hiding mixed resolution under one label. Never
treat a rounded `0 s` as exact; repeat the run, use an external stopwatch, or
use the repeat method from `share/handoffs/2027-01-02-v11-performance-protocol.md`.

The script prints a per-run line, a median table per mode, and (when both
`STDLIB` and `PROJECT` are present) the observed median deltas. It does not set
pass/fail thresholds or claim that a faster time is a device result.

## Claims and route boundaries

- **Tablet/Android target:** Cxxdroid 5.6, Clang 9.0.1, CMake 3.20.3, GNU Make,
  ARM64 / 4 GB, default `--jobs 2`. Use `--route prebuilt` (default): CMake
  compiles 13 TUs and links the pinned ARM64 `libpaint_core.a`; `libpaint_codec.so`
  is copied by CMake. Only terminal build timing is measured here.
- **Desktop verification:** use `--route source` (`PAINT_USE_PREBUILT=OFF`),
  which compiles 16 TUs plus `codec_module.cpp` and links on that desktop
  toolchain. Desktop/source data is **not** tablet data and is not directly
  comparable to tablet/prebuilt data (different compiler, generator, TUs,
  archive vs local objects, and linker).
- **Generators:** the operation parser matches Makefile-generator output only.
  Allowed `--generator` values are `Unix Makefiles` (default, Cxxdroid/Android
  target) and `MinGW Makefiles` (desktop verification). Ninja, Visual Studio,
  Xcode, and platform-default guessing are rejected before any timed
  configure/build; generator flags in `--cmake-arg` are rejected, and the
  effective `CMAKE_GENERATOR` read back from `CMakeCache.txt` must be one of the
  two allowed Makefile generators and match `--generator` before timed builds.
- **Not automated by this harness:** IDE cold/repeat Run, tap-to-first-canvas,
  in-app Boot, zlib/codec states, functional PNG/PT3/IM1/Animation smoke, thermal
  conditions, RAM, and real-device touch/visual checks. Keep those in the
  separate manual protocol and recording tables; mark them `NOT RUN` rather than
  inferring them from terminal timings.

## Pinned baseline and setup

Baseline for v1.1 evidence: `afce836` (`afce836c49c401a82bbbc987fe6d6ebd33737366`).
The harness never modifies `--src`; it copies the pinned source per run into
fresh directories. To avoid depending on other in-progress changes, stage the
pinned published files (for example by downloading the 28-file set from the
prior protocol, or on a checkout with git:
`git archive --format=tar afce836 experiments/prebuilt_paint | tar -xf - -C <staging>`),
then pass that staging directory as `--src` and record `--source-pin afce836`.

### Tablet terminal command (explicit stage; does not run the app)

Verify the active profile's Cxxdroid `files/` path and safety conditions from
`share/handoffs/2027-01-02-v11-performance-protocol.md` first. Copy
`run_build_bench.sh` to the device (or run it from a checkout), then:

```sh
FILES=/sdcard/Android/data/ru.iiec.cxxdroid/files        # only if verified for ACTIVE profile
SRC=$FILES/paint-v11-src-afce836                          # pinned staging dir; harness copies it per run
WORK=$FILES/paint-perf-$(date +%s)                        # must not exist yet
sh /path/to/run_build_bench.sh \
  --src "$SRC" --work "$WORK" \
  --route prebuilt --modes STDLIB,PROJECT --runs 3 --jobs 2 \
  --generator "Unix Makefiles" \
  --source-pin afce836 --tag tablet-terminal
# optional fallback reference (fresh --work):
#   --modes STDLIB,PROJECT,OFF
```

Run one mode at a time if device thermal/measurement conditions require it:
`--modes STDLIB --runs 3`, then `--modes PROJECT --runs 3` using new `--work`
paths. The harness does not verify IDE selection; keep IDE PROJECT rows NOT RUN
unless the IDE log/cache proves the active mode.

### Desktop verification command shape

Set `PATH`/`CMAKE` so `cmake`, a C++17 compiler, and the generator's make
resolve, and pass any platform include/prefix/toolchain flags with repeatable
`--cmake-arg` (generator flags are rejected):

```sh
sh tests/prebuilt_performance/run_build_bench.sh \
  --src /path/to/pinned/prebuilt_paint \
  --work /path/to/fresh/work-dir \
  --route source --modes STDLIB,PROJECT,OFF --runs 2 --jobs 2 \
  --source-pin afce836 --tag desktop-source \
  --generator "MinGW Makefiles" \
  --cmake-arg "-DCMAKE_PREFIX_PATH=/path/to/SDL2;/path/to/SDL2_ttf"
```

Desktop `--route source` skips the `SHA256SUMS` prebuilt check by design;
`--route prebuilt` verifies it with `sha256sum -c` on a CRLF-normalised local
manifest copy and then expects the pinned ARM64 archive to link.

## Safety and isolation notes

- Never pass or point the harness at artwork or app data directories. It only
  copies `--src` and creates build files under `--work`.
- `--work` must be new or empty; existing contents are refused. Each run
  directory `runs/<mode>-r<N>` must not exist. No cache or prior build is reused.
- `--src` is read-only in practice: `cp` makes a fresh copy per run; `touch`
  and relink deletion apply only to the throwaway copy/build. The harness never
  clears app caches, never deletes artwork, and never runs the app.
- Prebuilt route fails fast unless `libpaint_core.a`, `libpaint_codec.so`, and
  `SHA256SUMS` exist; it requires `sha256sum` unless `--skip-sum-check` is
  explicitly passed. `SHA256SUMS` CRLF is normalised only in `--work/logs`.
- Logs stay under `--work/runs/<mode>-r<N>/logs/`; only short summaries are
  printed. Remove the throwaway `--work` directory yourself after recording
  values (the harness does not auto-delete it).
- On a tablet, terminal timing is safe without running the app, but still run it
  under the verified active-profile location and never in the primary profile's
  artwork/cache paths. IDE cold/repeat Run and the smoke pass require an
  isolated profile/device; see the performance-protocol handoff.

## Output schema

### `--work/report.csv`

One row per mode/run. Fields (comma-separated; user labels have commas, CR, LF
replaced by `;`/`_`, notes use `;` between tokens):

`tag,route,mode,target,generator,jobs,build_type,source_pin,run,status,timer,configure_s,full_build_s,noop_s,relink_s,inc_tu_s,inc_hdr_s,pch_bytes,pch_files,full_ops,noop_ops,relink_ops,inc_tu_ops,inc_hdr_ops,compiler_path,compiler_id,compiler_version,notes`

- `route`: `prebuilt` or `source`; `mode`: `STDLIB`, `PROJECT`, or `OFF`.
- `target`: expected executable name (default `PaintPrebuiltPreview`); the build
  invokes the default `all` target and verifies this artifact exists (`.exe` is
  accepted on Windows toolchains).
- `generator`: actual `CMAKE_GENERATOR` read back from `CMakeCache.txt`;
  `jobs`: requested `--jobs`; `build_type`: `CMAKE_BUILD_TYPE`.
- `status`: `ok` only after every assertion for that run passes; a failure row
  is written with `status=failed`, a token in `notes`, and the script exits 1.
- `timer`: `clock` (high-resolution field) or `whole` (whole-second fallback),
  uniform across all timed steps of an `ok` row; `NA` for skipped/failed before
  first timed step; `unknown` or `mixed` only on failed rows rejected for
  missing or mixed timing resolution.
- `*_ops`: `c<N>p<N>l<N>` = non-PCH compile steps, PCH steps, link steps parsed
  from the build log; `skip` when the step was not run.
- `compiler_path`, `compiler_id`, `compiler_version`: actual compiler metadata
  read from generated CMake state after successful configure
  (`CMAKE_CXX_COMPILER` in `CMakeCache.txt`; `CMAKE_CXX_COMPILER_ID` and
  `CMAKE_CXX_COMPILER_VERSION` in `CMakeFiles/*/CMakeCXXCompiler.cmake`), not a
  PATH guess. Each field is `unknown` if configure failed or the generated
  state/file/value was unavailable/unparseable.
- `notes`: `;`-separated tokens such as `skip_inc_tu`, `skip_inc_hdr`, or a
  failure token (`configure_failed`, `mode_verify_failed`, `full_build_failed`,
  `generator_unsupported`, `generator_mismatch`, `timer_unknown`,
  `timer_basis_mixed`, `noop_did_work`, `relink_compile_detected`,
  `inc_tu_compile_count`, ...).

### `--work/session.txt`

Key=value observed metadata: date, host string, tag, source pin/src/work, route,
`paint_use_prebuilt`, modes, runs, jobs, requested generator, build type, target,
timer description, checksum result, and the `cmake` command version and `make`
version. Compiler path/ID/version are recorded per run in `report.csv` from
generated CMake state rather than guessed from PATH; `session.txt` records
`compiler_source` to point there.
Per-run exact configure arguments are in `runs/<mode>-r<N>/configure_args.txt`;
logs are in `runs/<mode>-r<N>/logs/`.

## Built-in verification (why a row can be `ok`)

A run stops at the first failed check, writes a failed row, prints the last log
lines, and exits nonzero:

1. Configure succeeds and `CMakeCache.txt` exists; compiler path/ID/version are
   read back from the generated CMake state (or recorded as `unknown`); the
   effective `CMAKE_GENERATOR` is `Unix Makefiles` or `MinGW Makefiles` and
   matches `--generator`; `PAINT_USE_PREBUILT` matches the route; the project's
   prebuilt/source configure message is present.
2. Requested mode is real: `PAINT_ENABLE_PCH`/`PAINT_PCH_MODE` in the cache and
   the project's STDLIB/PROJECT/regular-compilation message must match. A silent
   PCH fallback is reported invalid, never relabelled.
3. Full build produces the executable, compiles at least 13 TUs (prebuilt) or
   16 TUs (source), links at least once, and creates non-empty PCH artifacts for
   STDLIB/PROJECT (and none for OFF).
4. No-op build performs no compile/PCH/link work (`c0p0l0`).
5. Relink deletes only the expected executable inside the fresh build dir,
   recreates it, and performs link only (`c0p0l1`).
6. `hp15.cpp` touch rebuilds exactly that TU without rebuilding PCH, and links.
7. `hp2.hpp` touch triggers compile and/or PCH work and still succeeds; PROJECT
   reporting `p1` here is expected because `hp2.hpp` is in the project PCH.
8. Every timed step in an `ok` row has a parseable timestamp with one consistent
   basis (`clock` or `whole`); unknown or mixed resolution fails the row before
   it can be reported as `ok`.

Unmeasured steps remain `NA`/`NOT RUN`; the harness does not fabricate values.
