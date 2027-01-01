#!/bin/sh
# Usage: sh run_terminal.sh [writable executable build parent]
# Creates a fresh run directory and copies ONLY test sources. Never edits Paint.
set -u
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
base=${1:-${TMPDIR:-$PWD}}
[ -d "$base" ] || { echo "Build parent does not exist: $base"; exit 1; }
base=$(CDPATH= cd -- "$base" && pwd) || exit 1
work=$(mktemp -d "$base/paint-env.XXXXXX") || exit 1
report="$work/Paint-env-terminal.txt"
echo "Running bounded offline diagnostics; report: $report"
# Capture the command and its status without a pipeline hiding failures.
run() {
  printf '\nCOMMAND'; printf ' %s' "$@"; printf '\n'
  "$@"; rc=$?
  echo "EXIT=$rc"
  return "$rc"
}
snapshot() {
  # mtimes and sizes; cksum records the object bytes as an extra check.
  for name in main helper; do
    f=$(find "$1" -type f -name "$name.cpp.o" -print | head -n 1)
    [ -n "$f" ] || { echo "MISSING $name"; return 1; }
    info=$(stat -c '%Y %s' "$f" 2>/dev/null) || { echo "STAT_UNAVAILABLE $name"; return 1; }
    sum=$(cksum < "$f") || return 1
    printf '%s %s %s\n' "$name" "$info" "$sum"
  done
}
timed_build() {
  run cmake -E time cmake --build "$1" --parallel "$2" --verbose
}
build_probe() {
  mkdir "$work/build-source" || return 1
  for name in CMakeLists.txt main.cpp helper.cpp; do
    cp "$root/build_test/$name" "$work/build-source/$name" || return 1
  done
  s="$work/build-source"
  b="$work/build-j1"
  b2="$work/build-j2"
  run cmake -S "$s" -B "$b" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release || return 1
  timed_build "$b" 1 || return 1
  if snapshot "$b" > "$work/before.txt"; then
    cat "$work/before.txt"
    sleep 2
    timed_build "$b" 1 || return 1
    if snapshot "$b" > "$work/noop.txt"; then
      cat "$work/noop.txt"
      if cmp -s "$work/before.txt" "$work/noop.txt"; then
        echo "NOOP_OBJECTS PASS unchanged"; else echo "NOOP_OBJECTS FAIL changed"; fi
    else echo "NOOP_OBJECTS UNVERIFIED snapshot unavailable"; fi
    # Separate clean j2 build BEFORE editing input.
    if run cmake -S "$s" -B "$b2" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release; then
      timed_build "$b2" 2 || echo "PARALLEL_BUILD FAIL"
    else echo "PARALLEL_CONFIG FAIL"; fi
    sleep 2
    # Change one source file in a private copy; do not touch the user's sources.
    printf '%s\n' '// Incremental test revision; behavior intentionally unchanged.' >> "$s/helper.cpp"
    timed_build "$b" 1 || return 1
    if snapshot "$b" > "$work/after.txt" && [ -s "$work/noop.txt" ]; then
      cat "$work/after.txt"
      oldmain=$(grep '^main ' "$work/noop.txt")
      newmain=$(grep '^main ' "$work/after.txt")
      oldhelper=$(grep '^helper ' "$work/noop.txt")
      newhelper=$(grep '^helper ' "$work/after.txt")
      if [ -n "$oldmain" ] && [ -n "$oldhelper" ] && [ "$oldmain" = "$newmain" ] && [ "$oldhelper" != "$newhelper" ]; then
        echo "INCREMENTAL_OBJECTS PASS only helper object changed"
      else echo "INCREMENTAL_OBJECTS FAIL or timestamp resolution insufficient"; fi
    else echo "INCREMENTAL_OBJECTS UNVERIFIED snapshot unavailable"; fi
  else
    cat "$work/before.txt"
    echo "OBJECT_TIMESTAMP UNVERIFIED; inspect build logs"
    timed_build "$b" 1 || return 1
    if run cmake -S "$s" -B "$b2" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release; then
      timed_build "$b2" 2 || echo "PARALLEL_BUILD FAIL"
    fi
    sleep 2
    printf '\n// Incremental test revision\n' >> "$s/helper.cpp"
    timed_build "$b" 1 || return 1
  fi
  run "$b/PaintEnvBuild" || echo "BUILD_FIXTURE_EXEC FAIL (check Cxxdroid execution directory/IDE)"
}
module_probe() {
  mkdir "$work/module-source" || return 1
  for name in CMakeLists.txt probe.cpp module_test.cpp; do
    cp "$root/module_test/$name" "$work/module-source/$name" || return 1
  done
  b="$work/module-build"
  run cmake -S "$work/module-source" -B "$b" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release || return 1
  timed_build "$b" 1 || return 1
  run "$b/PaintEnvModule" "$b/libpaint_env_probe.so" || echo "MODULE_EXEC FAIL (check Cxxdroid execution restrictions)"
}
{
  echo "PAINT_ENV_TERMINAL v1"
  echo "DATE $(date)"
  echo "ARCH $(uname -m)"
  echo "NOTE fresh test directory; source Paint unchanged; timings illustrative"
  for tool in cmake make ninja clang++ g++; do
    if command -v "$tool" >/dev/null 2>&1; then
      echo "TOOL $tool $(command -v "$tool")"
      "$tool" --version 2>&1 | head -n 2
    else echo "TOOL $tool NOT_IN_PATH"; fi
  done
  if command -v cmake >/dev/null 2>&1 && command -v make >/dev/null 2>&1; then
    echo "=== BUILD / CPU ==="
    build_probe || echo "BUILD_PROBE FAIL (later module still attempted)"
    echo "=== MODULE ==="
    module_probe || echo "MODULE_PROBE FAIL"
  else
    echo "TERMINAL_BUILD SKIPPED cmake or make not in PATH; use IDE instructions"
  fi
  echo "=== IDE / GPU ==="
  echo "IDE behavior and GPU not tested by this terminal script; see README"
  echo "REPORT_COMPLETE"
} > "$report" 2>&1
cat "$report"
# Copy only our own report to a unique name in the download/source folder.
copy="$root/Paint-env-terminal-$(basename "$work").txt"
if cp "$report" "$copy" 2>/dev/null; then
  echo "REPORT_COPY $copy"
else
  echo "REPORT_PATH $report"
fi
