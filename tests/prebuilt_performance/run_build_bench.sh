#!/bin/sh
# Paint v1.1 prebuilt-preview build-stage performance harness.
# Portable POSIX sh; see README.md in this directory for scope and schema.
# It never runs the app and never touches user artwork or app data.
set -eu

usage() {
  cat <<'EOF'
Usage: run_build_bench.sh --src DIR --work DIR [options]

Measures terminal build stages of experiments/prebuilt_paint (pinned v1.1)
without running the app or touching user artwork. Each run uses a fresh
copy of --src and a fresh build directory under --work.

Required:
  --src DIR          Read-only pinned source directory (experiments/prebuilt_paint)
  --work DIR         New or empty directory for fresh runs, logs, and report

Options:
  --modes LIST       Comma-separated PCH modes: STDLIB,PROJECT,OFF
                     (default: STDLIB,PROJECT)
  --runs N           Fresh runs per mode (default: 1; use 3 for reported runs)
  --route ROUTE      prebuilt (tablet default, 13 TUs + ARM64 archive)
                     or source (desktop validation, 16 TUs + codec; NOT tablet data)
  --jobs N           Parallel build jobs (default: 2)
  --generator NAME   Makefile generator: Unix Makefiles (default, tablet/Cxxdroid)
                     or MinGW Makefiles (desktop verification only)
  --build-type TYPE  CMAKE_BUILD_TYPE (default: Release)
  --target NAME      Expected executable artifact (default: PaintPrebuiltPreview)
  --source-pin TEXT  Pinned source label recorded in report (e.g. afce836)
  --tag TEXT         Label recorded in report (default: paint-perf)
  --cmake PATH       CMake executable (default: $CMAKE or cmake)
  --cmake-arg ARG    Extra configure argument; repeatable (generator flags rejected)
  --skip-inc-tu      Skip the touch hp15.cpp incremental step
  --skip-inc-hdr     Skip the touch hp2.hpp incremental step
  --skip-sum-check   Skip SHA256SUMS check for the prebuilt route
  -h, --help         Show this help

Outputs under --work:
  report.csv         one row per mode/run; schema in README.md
  session.txt        observed tool/timer/setup metadata
  runs/<mode>-r<N>/  fresh src, bld, logs, configure_args.txt
EOF
}

die() {
  printf 'ERROR: %s\n' "$1" >&2
  exit 1
}

csv_clean() {
  printf '%s' "$1" | tr ',\r\n' ';__'
}

version_line() {
  v=$("$1" --version 2>/dev/null | awk 'NR==1 { print; exit }') || v=""
  [ -n "$v" ] || v="unknown"
  printf '%s\n' "$v"
}

# ---- defaults and argument parsing -----------------------------------------

SRC=""
WORK=""
MODES="STDLIB,PROJECT"
RUNS=1
ROUTE="prebuilt"
JOBS=2
GENERATOR="Unix Makefiles"
BUILD_TYPE="Release"
TARGET="PaintPrebuiltPreview"
PIN="unpinned"
TAG="paint-perf"
CMAKE_BIN="${CMAKE:-cmake}"
SUM_CHECK=1
SKIP_INC_TU=0
SKIP_INC_HDR=0
EXTRA_ARGS_NL=""

while [ $# -gt 0 ]; do
  case "$1" in
    --src)
      [ $# -ge 2 ] || die "--src requires a value"
      SRC=$2
      shift 2
      ;;
    --work)
      [ $# -ge 2 ] || die "--work requires a value"
      WORK=$2
      shift 2
      ;;
    --modes)
      [ $# -ge 2 ] || die "--modes requires a value"
      MODES=$2
      shift 2
      ;;
    --runs)
      [ $# -ge 2 ] || die "--runs requires a value"
      RUNS=$2
      shift 2
      ;;
    --route)
      [ $# -ge 2 ] || die "--route requires a value"
      ROUTE=$2
      shift 2
      ;;
    --jobs)
      [ $# -ge 2 ] || die "--jobs requires a value"
      JOBS=$2
      shift 2
      ;;
    --generator)
      [ $# -ge 2 ] || die "--generator requires a value"
      GENERATOR=$2
      shift 2
      ;;
    --build-type)
      [ $# -ge 2 ] || die "--build-type requires a value"
      BUILD_TYPE=$2
      shift 2
      ;;
    --target)
      [ $# -ge 2 ] || die "--target requires a value"
      TARGET=$2
      shift 2
      ;;
    --source-pin)
      [ $# -ge 2 ] || die "--source-pin requires a value"
      PIN=$2
      shift 2
      ;;
    --tag)
      [ $# -ge 2 ] || die "--tag requires a value"
      TAG=$2
      shift 2
      ;;
    --cmake)
      [ $# -ge 2 ] || die "--cmake requires a value"
      CMAKE_BIN=$2
      shift 2
      ;;
    --cmake-arg)
      [ $# -ge 2 ] || die "--cmake-arg requires a value"
      case "$2" in
        -G*|--generator*|-DCMAKE_GENERATOR=*|-DCMAKE_GENERATOR:*)
          die "--cmake-arg must not override the generator (use --generator with Unix Makefiles or MinGW Makefiles): $2"
          ;;
      esac
      EXTRA_ARGS_NL="${EXTRA_ARGS_NL}${2}
"
      shift 2
      ;;
    --skip-inc-tu)
      SKIP_INC_TU=1
      shift
      ;;
    --skip-inc-hdr)
      SKIP_INC_HDR=1
      shift
      ;;
    --skip-sum-check)
      SUM_CHECK=0
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      die "unknown option: $1 (use --help)"
      ;;
  esac
done

[ -n "$SRC" ] || die "--src is required"
[ -n "$WORK" ] || die "--work is required"
case "$ROUTE" in
  prebuilt|source) ;;
  *) die "--route must be prebuilt or source" ;;
esac
case "$RUNS" in
  ''|*[!0-9]*) die "--runs must be a positive integer" ;;
esac
[ "$RUNS" -ge 1 ] || die "--runs must be >= 1"
case "$JOBS" in
  ''|*[!0-9]*) die "--jobs must be a positive integer" ;;
esac
[ "$JOBS" -ge 1 ] || die "--jobs must be >= 1"
case "$GENERATOR" in
  Unix\ Makefiles|MinGW\ Makefiles) ;;
  *) die "unsupported generator '$GENERATOR' (allowed: Unix Makefiles, MinGW Makefiles; Makefile-output parser only)" ;;
esac
[ -n "$TARGET" ] || die "--target must not be empty"
[ -n "$BUILD_TYPE" ] || die "--build-type must not be empty"
[ "$BUILD_TYPE" = "$(printf '%s' "$BUILD_TYPE" | tr -d ',')" ] || die "--build-type must not contain a comma"
[ -n "$("$CMAKE_BIN" --version 2>/dev/null | awk 'NR==1 { print; exit }')" ] || die "CMake executable not usable: $CMAKE_BIN"

while [ "${WORK%/}" != "$WORK" ] && [ "$WORK" != "/" ]; do WORK=${WORK%/}; done
while [ "${SRC%/}" != "$SRC" ] && [ "$SRC" != "/" ]; do SRC=${SRC%/}; done

# Validate and normalise modes without leaving IFS changed.
MODES_SEEN=" "
MODES_NORM=""
OLD_IFS=$IFS
IFS=,
for m in $MODES; do
  case "$m" in
    STDLIB|PROJECT|OFF) ;;
    *)
      IFS=$OLD_IFS
      die "invalid mode '$m' (expected STDLIB, PROJECT, or OFF)"
      ;;
  esac
  case "$MODES_SEEN" in
    *" $m "*)
      IFS=$OLD_IFS
      die "duplicate mode '$m'"
      ;;
  esac
  MODES_SEEN="${MODES_SEEN}${m} "
  if [ -n "$MODES_NORM" ]; then
    MODES_NORM="${MODES_NORM},${m}"
  else
    MODES_NORM=$m
  fi
done
IFS=$OLD_IFS
[ -n "$MODES_NORM" ] || die "--modes must not be empty"
MODES=$MODES_NORM

[ -d "$SRC" ] || die "--src directory not found: $SRC"
[ -f "$SRC/CMakeLists.txt" ] || die "--src is missing CMakeLists.txt: $SRC"
if [ "$ROUTE" = "prebuilt" ]; then
  [ -f "$SRC/libpaint_core.a" ] || die "--src missing libpaint_core.a for --route prebuilt: $SRC"
  [ -f "$SRC/libpaint_codec.so" ] || die "--src missing libpaint_codec.so for --route prebuilt: $SRC"
  if [ "$SUM_CHECK" -eq 1 ]; then
    [ -f "$SRC/SHA256SUMS" ] || die "--src missing SHA256SUMS for --route prebuilt: $SRC"
    command -v sha256sum >/dev/null 2>&1 || die "sha256sum not found; needed for SHA256SUMS check (use --skip-sum-check only if intentional)"
  fi
else
  for f in hp5.cpp hp8.cpp hp16.cpp codec_module.cpp; do
    [ -f "$SRC/$f" ] || die "--src missing $f for --route source: $SRC"
  done
fi

# ---- fresh work tree -------------------------------------------------------

if [ -e "$WORK" ]; then
  [ -d "$WORK" ] || die "--work exists and is not a directory: $WORK"
  if [ -n "$(ls -A "$WORK" 2>/dev/null || true)" ]; then
    die "--work must be a new or empty directory (refusing to overwrite): $WORK"
  fi
  mkdir -p "$WORK/runs" "$WORK/logs" || die "cannot create subdirectories under --work: $WORK"
else
  mkdir -p "$WORK/runs" "$WORK/logs" || die "cannot create --work: $WORK"
fi

: > "$WORK/cmake_args.txt" || die "cannot write $WORK/cmake_args.txt"
printf '%s' "$EXTRA_ARGS_NL" > "$WORK/cmake_args.txt"

REPORT="$WORK/report.csv"
HEADER='tag,route,mode,target,generator,jobs,build_type,source_pin,run,status,timer,configure_s,full_build_s,noop_s,relink_s,inc_tu_s,inc_hdr_s,pch_bytes,pch_files,full_ops,noop_ops,relink_ops,inc_tu_ops,inc_hdr_ops,compiler_path,compiler_id,compiler_version,notes'
printf '%s\n' "$HEADER" > "$REPORT" || die "cannot write $REPORT"

if [ "$ROUTE" = "prebuilt" ]; then
  ROUTE_PREBUILT_FLAG=ON
else
  ROUTE_PREBUILT_FLAG=OFF
fi

# ---- session metadata ------------------------------------------------------

SUM_RESULT="skipped(route=$ROUTE)"
if [ "$ROUTE" = "prebuilt" ] && [ "$SUM_CHECK" -eq 1 ]; then
  SUM_LOG="$WORK/logs/source_sums.log"
  SUM_MANIFEST="$WORK/logs/SHA256SUMS.lf"
  # Normalise CRLF manifests (for example Windows Git checkouts) into a local
  # work copy; --src is never modified.
  tr -d '\r' < "$SRC/SHA256SUMS" > "$SUM_MANIFEST" || die "could not prepare checksum manifest from $SRC/SHA256SUMS"
  if (cd "$SRC" && sha256sum -c "$SUM_MANIFEST") > "$SUM_LOG" 2>&1; then
    SUM_OK=$(awk '/: OK$/ { n++ } END { print n + 0 }' "$SUM_LOG")
    [ "$SUM_OK" -ge 2 ] || die "SHA256SUMS verification returned fewer than 2 OK entries (see $SUM_LOG)"
    SUM_RESULT="ok(${SUM_OK} files)"
  else
    tail -n 25 "$SUM_LOG" >&2 || true
    die "SHA256SUMS verification failed for --src: $SRC"
  fi
fi

if command -v make >/dev/null 2>&1; then
  MAKE_VER=$(version_line make)
elif command -v mingw32-make >/dev/null 2>&1; then
  MAKE_VER=$(version_line mingw32-make)
else
  MAKE_VER="not-found"
fi
HOST_ID=$(uname -srm 2>/dev/null) || HOST_ID="unknown"

{
  printf 'date=%s\n' "$(date 2>/dev/null || echo unknown)"
  printf 'host=%s\n' "$HOST_ID"
  printf 'tag=%s\n' "$(csv_clean "$TAG")"
  printf 'source_pin=%s\n' "$(csv_clean "$PIN")"
  printf 'src=%s\n' "$SRC"
  printf 'work=%s\n' "$WORK"
  printf 'route=%s\n' "$ROUTE"
  printf 'paint_use_prebuilt=%s\n' "$ROUTE_PREBUILT_FLAG"
  printf 'modes=%s\n' "$MODES"
  printf 'runs=%s\n' "$RUNS"
  printf 'jobs=%s\n' "$JOBS"
  printf 'generator_requested=%s\n' "$GENERATOR"
  printf 'build_type=%s\n' "$BUILD_TYPE"
  printf 'target=%s\n' "$TARGET"
  printf 'timer=cmake -E time; each timed step in an ok row must share one basis (clock preferred, whole-second fallback); unknown or mixed bases fail the row\n'
  printf 'sum_check=%s\n' "$SUM_RESULT"
  printf 'cmake=%s\n' "$(version_line "$CMAKE_BIN")"
  printf 'compiler_source=per-run generated CMake state after successful configure (report.csv compiler_path, compiler_id, compiler_version; unknown if unavailable)\n'
  printf 'make=%s\n' "$MAKE_VER"
} > "$WORK/session.txt" || die "cannot write $WORK/session.txt"

# ---- helpers ---------------------------------------------------------------

cache_get() {
  awk -v key="$1" 'index($0, key ":") == 1 { eq = index($0, "="); if (eq > 0) { print substr($0, eq + 1); exit } }' "$2"
}

compiler_state_var() {
  awk -v var="$2" '
    index($0, "set(" var " \"") == 1 {
      s = substr($0, length("set(" var " \"") + 1)
      q = index(s, "\"")
      if (q > 0) { print substr(s, 1, q - 1); exit }
    }
  ' "$1"
}

read_cmake_compiler_metadata() {
  COMPILER_FILE=""
  for f in "$BLD"/CMakeFiles/*/CMakeCXXCompiler.cmake; do
    if [ -f "$f" ]; then COMPILER_FILE=$f; break; fi
  done
  ROW_COMPILER_PATH=""
  if [ -f "$BLD/CMakeCache.txt" ]; then
    ROW_COMPILER_PATH=$(cache_get CMAKE_CXX_COMPILER "$BLD/CMakeCache.txt")
  fi
  if [ -z "$ROW_COMPILER_PATH" ] && [ -n "$COMPILER_FILE" ]; then
    ROW_COMPILER_PATH=$(compiler_state_var "$COMPILER_FILE" CMAKE_CXX_COMPILER)
  fi
  [ -n "$ROW_COMPILER_PATH" ] || ROW_COMPILER_PATH="unknown"
  ROW_COMPILER_ID="unknown"
  ROW_COMPILER_VERSION="unknown"
  if [ -n "$COMPILER_FILE" ]; then
    ROW_COMPILER_ID=$(compiler_state_var "$COMPILER_FILE" CMAKE_CXX_COMPILER_ID)
    ROW_COMPILER_VERSION=$(compiler_state_var "$COMPILER_FILE" CMAKE_CXX_COMPILER_VERSION)
    [ -n "$ROW_COMPILER_ID" ] || ROW_COMPILER_ID="unknown"
    [ -n "$ROW_COMPILER_VERSION" ] || ROW_COMPILER_VERSION="unknown"
  fi
}

find_target() {
  find "$1" -type f \( -name "$TARGET" -o -name "$TARGET.exe" \) -print 2>/dev/null | awk 'NR==1 { print; exit }'
}

pch_stats() {
  pch_list="$1/pch_files.txt"
  find "$2" -type f \( -name '*.gch' -o -name '*.pch' \) -print > "$pch_list"
  PCH_FILES=$(awk 'END { print NR + 0 }' "$pch_list")
  PCH_BYTES=0
  while IFS= read -r f; do
    [ -n "$f" ] || continue
    b=$(wc -c < "$f" | tr -d ' ')
    PCH_BYTES=$((PCH_BYTES + b))
  done < "$pch_list"
}

analyze_log() {
  ANALYSIS=$(awk '
    /Building (CXX|C) object/ {
      if ($0 ~ /cmake_pch|\.gch|\.pch/) {
        pch++
      } else {
        c++
        if ($0 ~ /hp15\.cpp/) hp15++
      }
      next
    }
    /Linking (CXX |C )?(executable|shared library|static library)/ { l++ }
    END { printf "%d %d %d %d\n", c + 0, pch + 0, l + 0, hp15 + 0 }
  ' "$1")
  set -- $ANALYSIS
  OP_C=${1:-0}
  OP_P=${2:-0}
  OP_L=${3:-0}
  OP_HP15=${4:-0}
  OPS="c${OP_C}p${OP_P}l${OP_L}"
}

run_timed() {
  TIMED_LOG=$1
  shift
  TIMED_RC=0
  TIMED_OUT=$("$CMAKE_BIN" -E time "$@" 2>&1) && TIMED_RC=0 || TIMED_RC=$?
  printf '%s\n' "$TIMED_OUT" > "$TIMED_LOG"
  TIMED_LINE=$(printf '%s\n' "$TIMED_OUT" | awk '/Elapsed time:/ { line = $0 } END { print line }')
  TIMED_SEC="NA"
  TIMED_BASIS="NA"
  if [ -n "$TIMED_LINE" ]; then
    TIMED_SEC=$(printf '%s\n' "$TIMED_LINE" | sed -n \
      -e 's/.*(time), *\([0-9][0-9]*\.[0-9][0-9]*\) *s\. *(clock).*/\1/p' \
      -e 's/.*(time), *\([0-9][0-9]*\) *s\. *(clock).*/\1/p')
    if [ -n "$TIMED_SEC" ]; then
      TIMED_BASIS="clock"
    else
      TIMED_SEC=$(printf '%s\n' "$TIMED_LINE" | sed -n \
        -e 's/.*Elapsed time: *\([0-9][0-9]*\.[0-9][0-9]*\) *s\..*/\1/p' \
        -e 's/.*Elapsed time: *\([0-9][0-9]*\) *s\..*/\1/p')
      if [ -n "$TIMED_SEC" ]; then
        TIMED_BASIS="whole"
      else
        TIMED_SEC="NA"
      fi
    fi
  fi
}

record_timer_basis() {
  if [ "$TIMED_BASIS" != "clock" ] && [ "$TIMED_BASIS" != "whole" ]; then
    ROW_TIMER="unknown"
    LAST_LOG=$TIMED_LOG
    fail_run timer_unknown "$1 timing resolution is unknown (no parseable elapsed time)"
  fi
  if [ "$ROW_TIMER" = "NA" ]; then
    ROW_TIMER=$TIMED_BASIS
  elif [ "$ROW_TIMER" != "$TIMED_BASIS" ]; then
    PREV_TIMER=$ROW_TIMER
    ROW_TIMER="mixed"
    LAST_LOG=$TIMED_LOG
    fail_run timer_basis_mixed "$1 timer basis '$TIMED_BASIS' differs from previous row basis '$PREV_TIMER'"
  fi
}

# Row state shared by append_row/fail_run; initialised in the loop.
MODE=""
RUN=""
SRC_COPY=""
BLD=""
RUN_DIR=""
ROW_GENERATOR="unknown"
ROW_STATUS="ok"
ROW_TIMER="NA"
ROW_CFG="NA"
ROW_FULL="NA"
ROW_NOOP="NA"
ROW_RELINK="NA"
ROW_INCTU="NA"
ROW_INCHDR="NA"
ROW_PCH_BYTES="0"
ROW_PCH_FILES="0"
ROW_FULL_OPS="skip"
ROW_NOOP_OPS="skip"
ROW_RELINK_OPS="skip"
ROW_INCTU_OPS="skip"
ROW_INCHDR_OPS="skip"
ROW_COMPILER_PATH="unknown"
ROW_COMPILER_ID="unknown"
ROW_COMPILER_VERSION="unknown"
ROW_NOTES=""
LAST_LOG=""

add_note() {
  if [ -n "$ROW_NOTES" ]; then
    ROW_NOTES="${ROW_NOTES};${1}"
  else
    ROW_NOTES=$1
  fi
}

append_row() {
  printf '%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n' \
    "$(csv_clean "$TAG")" "$ROUTE" "$MODE" "$(csv_clean "$TARGET")" \
    "$(csv_clean "$ROW_GENERATOR")" "$JOBS" "$(csv_clean "$BUILD_TYPE")" \
    "$(csv_clean "$PIN")" "$RUN" "$ROW_STATUS" "$ROW_TIMER" \
    "$ROW_CFG" "$ROW_FULL" "$ROW_NOOP" "$ROW_RELINK" "$ROW_INCTU" "$ROW_INCHDR" \
    "$ROW_PCH_BYTES" "$ROW_PCH_FILES" "$ROW_FULL_OPS" "$ROW_NOOP_OPS" \
    "$ROW_RELINK_OPS" "$ROW_INCTU_OPS" "$ROW_INCHDR_OPS" \
    "$(csv_clean "$ROW_COMPILER_PATH")" "$(csv_clean "$ROW_COMPILER_ID")" \
    "$(csv_clean "$ROW_COMPILER_VERSION")" "$(csv_clean "$ROW_NOTES")" \
    >> "$REPORT"
}

fail_run() {
  token=$1
  detail=${2:-$1}
  ROW_STATUS="failed"
  add_note "$token"
  append_row
  printf 'FAILED mode=%s run=%s: %s\n' "$MODE" "$RUN" "$detail" >&2
  if [ -n "$LAST_LOG" ] && [ -f "$LAST_LOG" ]; then
    printf '%s\n' '--- last 25 lines of log ---' >&2
    tail -n 25 "$LAST_LOG" >&2 || true
  fi
  exit 1
}

run_configure() {
  set -- -S "$SRC_COPY" -B "$BLD" -G "$GENERATOR" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DPAINT_USE_PREBUILT="$ROUTE_PREBUILT_FLAG"
  if [ "$MODE" = "OFF" ]; then
    set -- "$@" -DPAINT_ENABLE_PCH=OFF -DPAINT_PCH_MODE=STDLIB
  else
    set -- "$@" -DPAINT_ENABLE_PCH=ON -DPAINT_PCH_MODE="$MODE"
  fi
  while IFS= read -r arg; do
    [ -n "$arg" ] || continue
    set -- "$@" "$arg"
  done < "$WORK/cmake_args.txt"
  printf '%s\n' "$@" > "$RUN_DIR/configure_args.txt"
  run_timed "$RUN_DIR/logs/configure.log" "$CMAKE_BIN" "$@"
}

verify_configure() {
  CFG_LOG="$RUN_DIR/logs/configure.log"
  LAST_LOG=$CFG_LOG
  [ -f "$BLD/CMakeCache.txt" ] || fail_run configure_no_cache "CMakeCache.txt missing after configure"
  ROW_GENERATOR=$(cache_get CMAKE_GENERATOR "$BLD/CMakeCache.txt")
  [ -n "$ROW_GENERATOR" ] || ROW_GENERATOR="unknown"
  case "$ROW_GENERATOR" in
    Unix\ Makefiles|MinGW\ Makefiles) ;;
    *) fail_run generator_unsupported "effective CMAKE_GENERATOR '$ROW_GENERATOR' is unsupported (allowed: Unix Makefiles, MinGW Makefiles)" ;;
  esac
  [ "$ROW_GENERATOR" = "$GENERATOR" ] \
    || fail_run generator_mismatch "requested generator '$GENERATOR' but effective CMAKE_GENERATOR is '$ROW_GENERATOR'"
  ACT_PRE=$(cache_get PAINT_USE_PREBUILT "$BLD/CMakeCache.txt")
  if [ "$ROUTE" = "prebuilt" ]; then
    [ "$ACT_PRE" = "ON" ] || fail_run route_flag_mismatch "expected PAINT_USE_PREBUILT=ON, observed '$ACT_PRE'"
    grep -F 'Paint: using prebuilt hp5, hp8, hp16 (Android ARM64)' "$CFG_LOG" >/dev/null 2>&1 \
      || fail_run route_message_missing "configure output lacks the prebuilt-route message"
  else
    [ "$ACT_PRE" = "OFF" ] || fail_run route_flag_mismatch "expected PAINT_USE_PREBUILT=OFF, observed '$ACT_PRE'"
    grep -F 'Paint: rebuilding modules from source' "$CFG_LOG" >/dev/null 2>&1 \
      || fail_run route_message_missing "configure output lacks the source-route message"
  fi
  ACT_EN=$(cache_get PAINT_ENABLE_PCH "$BLD/CMakeCache.txt")
  ACT_MODE=$(cache_get PAINT_PCH_MODE "$BLD/CMakeCache.txt")
  if [ "$MODE" = "OFF" ]; then
    [ "$ACT_EN" = "OFF" ] || fail_run mode_verify_failed "OFF requested but PAINT_ENABLE_PCH='$ACT_EN'"
    grep -F 'Paint: regular per-file compilation (PCH disabled or unsupported)' "$CFG_LOG" >/dev/null 2>&1 \
      || fail_run mode_verify_failed "OFF requested but configure output lacks the regular-compilation message"
  else
    [ "$ACT_EN" = "ON" ] || fail_run mode_verify_failed "$MODE requested but PAINT_ENABLE_PCH='$ACT_EN'"
    [ "$ACT_MODE" = "$MODE" ] || fail_run mode_verify_failed "$MODE requested but PAINT_PCH_MODE='$ACT_MODE'"
    if [ "$MODE" = "STDLIB" ]; then
      grep -F 'Paint: standard-library PCH enabled (PAINT_PCH_MODE=STDLIB)' "$CFG_LOG" >/dev/null 2>&1 \
        || fail_run mode_verify_failed "STDLIB requested but configure output lacks the standard-library PCH message"
    else
      grep -F 'Paint: project PCH enabled (SDL2 + Paint headers + standard library)' "$CFG_LOG" >/dev/null 2>&1 \
        || fail_run mode_verify_failed "PROJECT requested but configure output lacks the project PCH message"
    fi
  fi
  ACT_BT=$(cache_get CMAKE_BUILD_TYPE "$BLD/CMakeCache.txt")
  [ "$ACT_BT" = "$BUILD_TYPE" ] || fail_run build_type_mismatch "expected CMAKE_BUILD_TYPE=$BUILD_TYPE, observed '$ACT_BT'"
}

build_step() {
  printf '[%s r%s] %s... ' "$MODE" "$RUN" "$1"
  run_timed "$RUN_DIR/logs/$2" "$CMAKE_BIN" --build "$BLD" --parallel "$JOBS"
  printf '%s s (%s)\n' "$TIMED_SEC" "$TIMED_BASIS"
}

# ---- main loops ------------------------------------------------------------

for m in $(printf '%s' "$MODES" | tr ',' ' '); do
  r=1
  while [ "$r" -le "$RUNS" ]; do
    MODE=$m
    RUN=$r
    RUN_DIR="$WORK/runs/${MODE}-r${RUN}"
    [ ! -e "$RUN_DIR" ] || die "refusing to reuse existing run directory: $RUN_DIR"
    mkdir -p "$RUN_DIR/logs" "$RUN_DIR/src" || die "cannot create run directory: $RUN_DIR"
    SRC_COPY="$RUN_DIR/src"
    BLD="$RUN_DIR/bld"
    cp "$SRC"/* "$SRC_COPY"/ || die "failed to copy --src into fresh run directory ($SRC)"

    ROW_GENERATOR="unknown"
    ROW_STATUS="ok"
    ROW_TIMER="NA"
    ROW_CFG="NA"
    ROW_FULL="NA"
    ROW_NOOP="NA"
    ROW_RELINK="NA"
    ROW_INCTU="NA"
    ROW_INCHDR="NA"
    ROW_PCH_BYTES="0"
    ROW_PCH_FILES="0"
    ROW_FULL_OPS="skip"
    ROW_NOOP_OPS="skip"
    ROW_RELINK_OPS="skip"
    ROW_INCTU_OPS="skip"
    ROW_INCHDR_OPS="skip"
    ROW_COMPILER_PATH="unknown"
    ROW_COMPILER_ID="unknown"
    ROW_COMPILER_VERSION="unknown"
    ROW_NOTES=""
    LAST_LOG=""

    printf '[%s r%s] configure... ' "$MODE" "$RUN"
    run_configure
    if [ "$TIMED_RC" -ne 0 ]; then
      LAST_LOG="$RUN_DIR/logs/configure.log"
      fail_run configure_failed "configure exited $TIMED_RC"
    fi
    record_timer_basis configure
    ROW_CFG=$TIMED_SEC
    printf '%s s (%s)\n' "$TIMED_SEC" "$TIMED_BASIS"
    if [ -f "$BLD/CMakeCache.txt" ]; then
      read_cmake_compiler_metadata
    fi
    verify_configure

    build_step 'full_build' 'full_build.log'
    if [ "$TIMED_RC" -ne 0 ]; then
      LAST_LOG="$RUN_DIR/logs/full_build.log"
      fail_run full_build_failed "full build exited $TIMED_RC"
    fi
    record_timer_basis full_build
    ROW_FULL=$TIMED_SEC
    analyze_log "$RUN_DIR/logs/full_build.log"
    ROW_FULL_OPS=$OPS
    TARGET_FILE=$(find_target "$BLD")
    if [ -z "$TARGET_FILE" ]; then
      LAST_LOG="$RUN_DIR/logs/full_build.log"
      fail_run target_missing "expected executable $TARGET was not produced"
    fi
    pch_stats "$RUN_DIR" "$BLD"
    ROW_PCH_FILES=$PCH_FILES
    ROW_PCH_BYTES=$PCH_BYTES
    if [ "$ROUTE" = "source" ]; then
      MIN_COMPILES=16
    else
      MIN_COMPILES=13
    fi
    [ "$OP_C" -ge "$MIN_COMPILES" ] || {
      LAST_LOG="$RUN_DIR/logs/full_build.log"
      fail_run full_compile_count_low "expected at least $MIN_COMPILES TU compiles, observed $OPS"
    }
    [ "$OP_L" -ge 1 ] || {
      LAST_LOG="$RUN_DIR/logs/full_build.log"
      fail_run full_link_missing "expected at least one link step, observed $OPS"
    }
    if [ "$MODE" = "OFF" ]; then
      if [ "$OP_P" -ne 0 ] || [ "$ROW_PCH_FILES" -ne 0 ] || [ "$ROW_PCH_BYTES" -ne 0 ]; then
        LAST_LOG="$RUN_DIR/logs/full_build.log"
        fail_run pch_unexpected "OFF mode built or left PCH artifacts ($OPS, files=$ROW_PCH_FILES, bytes=$ROW_PCH_BYTES)"
      fi
    else
      [ "$OP_P" -ge 1 ] || {
        LAST_LOG="$RUN_DIR/logs/full_build.log"
        fail_run pch_not_built "expected a PCH build step, observed $OPS"
      }
      [ "$ROW_PCH_FILES" -ge 1 ] || {
        LAST_LOG="$RUN_DIR/logs/full_build.log"
        fail_run pch_file_missing "no .gch/.pch artifact found in build directory"
      }
      [ "$ROW_PCH_BYTES" -gt 0 ] || {
        LAST_LOG="$RUN_DIR/logs/full_build.log"
        fail_run pch_file_empty "PCH artifact size is zero"
      }
    fi

    build_step 'noop_build' 'noop_build.log'
    if [ "$TIMED_RC" -ne 0 ]; then
      LAST_LOG="$RUN_DIR/logs/noop_build.log"
      fail_run noop_failed "no-op build exited $TIMED_RC"
    fi
    record_timer_basis noop_build
    ROW_NOOP=$TIMED_SEC
    analyze_log "$RUN_DIR/logs/noop_build.log"
    ROW_NOOP_OPS=$OPS
    if [ "$OP_C" -ne 0 ] || [ "$OP_P" -ne 0 ] || [ "$OP_L" -ne 0 ]; then
      LAST_LOG="$RUN_DIR/logs/noop_build.log"
      fail_run noop_did_work "no-op build performed work: $OPS"
    fi

    if [ -z "$(find_target "$BLD")" ]; then
      LAST_LOG="$RUN_DIR/logs/noop_build.log"
      fail_run target_disappeared "expected executable $TARGET missing after no-op build"
    fi
    TARGET_FILE=$(find_target "$BLD")
    case "$TARGET_FILE" in
      "$BLD"/*) ;;
      *) fail_run relink_path_safety "refusing to delete unexpected target path: $TARGET_FILE" ;;
    esac
    rm -f "$TARGET_FILE" || {
      LAST_LOG=""
      fail_run relink_delete_failed "could not remove throwaway executable for relink"
    }
    [ ! -e "$TARGET_FILE" ] || fail_run relink_delete_failed "throwaway executable still exists after rm"
    build_step 'relink_build' 'relink_build.log'
    if [ "$TIMED_RC" -ne 0 ]; then
      LAST_LOG="$RUN_DIR/logs/relink_build.log"
      fail_run relink_failed "relink build exited $TIMED_RC"
    fi
    record_timer_basis relink_build
    ROW_RELINK=$TIMED_SEC
    analyze_log "$RUN_DIR/logs/relink_build.log"
    ROW_RELINK_OPS=$OPS
    if [ -z "$(find_target "$BLD")" ]; then
      LAST_LOG="$RUN_DIR/logs/relink_build.log"
      fail_run relink_no_artifact "expected executable not recreated after relink"
    fi
    [ "$OP_C" -eq 0 ] || {
      LAST_LOG="$RUN_DIR/logs/relink_build.log"
      fail_run relink_compile_detected "relink step compiled TUs: $OPS"
    }
    [ "$OP_P" -eq 0 ] || {
      LAST_LOG="$RUN_DIR/logs/relink_build.log"
      fail_run relink_pch_detected "relink step rebuilt PCH: $OPS"
    }
    [ "$OP_L" -ge 1 ] || {
      LAST_LOG="$RUN_DIR/logs/relink_build.log"
      fail_run relink_no_link "relink step did not link: $OPS"
    }

    if [ "$SKIP_INC_TU" -eq 1 ]; then
      ROW_INCTU="NA"
      ROW_INCTU_OPS="skip"
      add_note "skip_inc_tu"
    else
      touch "$SRC_COPY/hp15.cpp" || fail_run touch_failed "could not touch throwaway copy of hp15.cpp"
      build_step 'inc_tu_hp15' 'inc_tu.log'
      if [ "$TIMED_RC" -ne 0 ]; then
        LAST_LOG="$RUN_DIR/logs/inc_tu.log"
        fail_run inc_tu_failed "hp15.cpp incremental build exited $TIMED_RC"
      fi
      record_timer_basis inc_tu_hp15
      ROW_INCTU=$TIMED_SEC
      analyze_log "$RUN_DIR/logs/inc_tu.log"
      ROW_INCTU_OPS=$OPS
      if [ -z "$(find_target "$BLD")" ]; then
        LAST_LOG="$RUN_DIR/logs/inc_tu.log"
        fail_run inc_tu_no_artifact "expected executable missing after hp15.cpp incremental build"
      fi
      [ "$OP_C" -eq 1 ] || {
        LAST_LOG="$RUN_DIR/logs/inc_tu.log"
        fail_run inc_tu_compile_count "expected exactly 1 TU compile after touching hp15.cpp, observed $OPS"
      }
      [ "$OP_HP15" -eq 1 ] || {
        LAST_LOG="$RUN_DIR/logs/inc_tu.log"
        fail_run inc_tu_not_hp15 "hp15.cpp compile was not observed"
      }
      [ "$OP_P" -eq 0 ] || {
        LAST_LOG="$RUN_DIR/logs/inc_tu.log"
        fail_run inc_tu_pch_rebuilt "PCH was rebuilt after touching hp15.cpp: $OPS"
      }
      [ "$OP_L" -ge 1 ] || {
        LAST_LOG="$RUN_DIR/logs/inc_tu.log"
        fail_run inc_tu_no_link "hp15.cpp incremental build did not link: $OPS"
      }
    fi

    if [ "$SKIP_INC_HDR" -eq 1 ]; then
      ROW_INCHDR="NA"
      ROW_INCHDR_OPS="skip"
      add_note "skip_inc_hdr"
    else
      touch "$SRC_COPY/hp2.hpp" || fail_run touch_failed "could not touch throwaway copy of hp2.hpp"
      build_step 'inc_hdr_hp2' 'inc_hdr.log'
      if [ "$TIMED_RC" -ne 0 ]; then
        LAST_LOG="$RUN_DIR/logs/inc_hdr.log"
        fail_run inc_hdr_failed "hp2.hpp incremental build exited $TIMED_RC"
      fi
      record_timer_basis inc_hdr_hp2
      ROW_INCHDR=$TIMED_SEC
      analyze_log "$RUN_DIR/logs/inc_hdr.log"
      ROW_INCHDR_OPS=$OPS
      if [ -z "$(find_target "$BLD")" ]; then
        LAST_LOG="$RUN_DIR/logs/inc_hdr.log"
        fail_run inc_hdr_no_artifact "expected executable missing after hp2.hpp incremental build"
      fi
      if [ "$OP_C" -eq 0 ] && [ "$OP_P" -eq 0 ]; then
        LAST_LOG="$RUN_DIR/logs/inc_hdr.log"
        fail_run inc_hdr_no_work "touching hp2.hpp triggered no compile or PCH step: $OPS"
      fi
    fi

    append_row
    printf 'OK   mode=%s run=%s configure=%ss full=%ss noop=%ss relink=%ss inc_tu=%ss inc_hdr=%ss pch=%sB/%s files ops[full=%s noop=%s relink=%s inc_tu=%s inc_hdr=%s]\n' \
      "$MODE" "$RUN" "$ROW_CFG" "$ROW_FULL" "$ROW_NOOP" "$ROW_RELINK" "$ROW_INCTU" "$ROW_INCHDR" \
      "$ROW_PCH_BYTES" "$ROW_PCH_FILES" "$ROW_FULL_OPS" "$ROW_NOOP_OPS" "$ROW_RELINK_OPS" "$ROW_INCTU_OPS" "$ROW_INCHDR_OPS"
    r=$((r + 1))
  done
done

# ---- concise median summary ------------------------------------------------

median_for() {
  awk -F',' -v m="$1" -v c="$2" 'NR > 1 && $3 == m && $10 == "ok" && $c != "NA" { print $c }' "$REPORT" \
    | sort -n \
    | awk '{ a[NR] = $1 } END { if (NR == 0) { print "NA" } else if (NR % 2 == 1) { printf "%.2f\n", a[(NR + 1) / 2] } else { printf "%.2f\n", (a[NR / 2] + a[NR / 2 + 1]) / 2 } }'
}

printf '\n== summary by mode (medians of ok runs; timer field in CSV) ==\n'
printf 'route=%s target=%s jobs=%s build_type=%s source_pin=%s\n' "$ROUTE" "$TARGET" "$JOBS" "$BUILD_TYPE" "$PIN"
printf '%-8s %-5s %-10s %-12s %-9s %-9s %-10s %-10s %-9s\n' mode runs configure full_build noop relink inc_tu inc_hdr pch_MiB

HAS_STDLIB=0
HAS_PROJECT=0
for m in $(printf '%s' "$MODES" | tr ',' ' '); do
  n=$(awk -F',' -v m="$m" 'NR > 1 && $3 == m && $10 == "ok" { n++ } END { print n + 0 }' "$REPORT")
  cfg=$(median_for "$m" 12)
  full=$(median_for "$m" 13)
  noop=$(median_for "$m" 14)
  relink=$(median_for "$m" 15)
  inctu=$(median_for "$m" 16)
  inchdr=$(median_for "$m" 17)
  pchb=$(median_for "$m" 18)
  if [ "$pchb" = "NA" ]; then
    pchmib="NA"
  else
    pchmib=$(awk -v b="$pchb" 'BEGIN { printf "%.2f", b / 1048576 }')
  fi
  printf '%-8s %-5s %-10s %-12s %-9s %-9s %-10s %-10s %-9s\n' \
    "$m" "$n" "$cfg" "$full" "$noop" "$relink" "$inctu" "$inchdr" "$pchmib"
  if [ "$m" = "STDLIB" ]; then HAS_STDLIB=1; fi
  if [ "$m" = "PROJECT" ]; then HAS_PROJECT=1; fi
done

if [ "$HAS_STDLIB" -eq 1 ] && [ "$HAS_PROJECT" -eq 1 ]; then
  ST_FULL=$(median_for STDLIB 13)
  PR_FULL=$(median_for PROJECT 13)
  ST_PCH=$(median_for STDLIB 18)
  PR_PCH=$(median_for PROJECT 18)
  if [ "$ST_FULL" != "NA" ] && [ "$PR_FULL" != "NA" ]; then
    DELTA=$(awk -v a="$ST_FULL" -v b="$PR_FULL" 'BEGIN { if (a > 0) printf "%+.1f%%", (b - a) / a * 100; else print "NA" }')
    printf 'PROJECT vs STDLIB full_build median: %s (%s s -> %s s)\n' "$DELTA" "$ST_FULL" "$PR_FULL"
  fi
  if [ "$ST_PCH" != "NA" ] && [ "$PR_PCH" != "NA" ]; then
    PCH_DELTA=$(awk -v a="$ST_PCH" -v b="$PR_PCH" 'BEGIN { printf "%+.2f", (b - a) / 1048576 }')
    printf 'PROJECT vs STDLIB PCH median: %.2f MiB -> %.2f MiB (%s MiB)\n' \
      "$(awk -v a="$ST_PCH" 'BEGIN { print a / 1048576 }')" \
      "$(awk -v b="$PR_PCH" 'BEGIN { print b / 1048576 }')" \
      "$PCH_DELTA"
  fi
fi

if awk -F',' 'NR > 1 && $11 == "whole" { found = 1 } END { exit !found }' "$REPORT"; then
  printf '%s\n' 'WARNING: at least one timed step reported only whole seconds (timer=whole); 0/1 values are rounded, not exact. Repeat or use an external stopwatch as documented.'
fi
printf '\nreport=%s\nsession=%s\nscope=route %s on this host/toolchain only; not a tablet/Android claim unless run there\n' \
  "$REPORT" "$WORK/session.txt" "$ROUTE"
