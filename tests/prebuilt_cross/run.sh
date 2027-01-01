#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
base=${1:-${TMPDIR:-$root}}
work=$(mktemp -d "$base/paint-cross.XXXXXX")
report="$work/Paint-cross-prebuilt.txt"
run() { printf '\nCOMMAND'; printf ' %s' "$@"; printf '\n'; "$@"; }
probe() {
  echo "PAINT_CROSS_PREBUILT v1"
  echo "ARCH $(uname -m)"
  [ "$(uname -m)" = aarch64 ] || { echo "Wrong CPU architecture"; exit 2; }
  mkdir "$work/host" "$work/lib"
  cp "$root/CMakeLists.txt" "$root/host.cpp" "$work/host/"
  cp "$root/libpaint_reuse.a" "$root/libpaint_reuse.so" "$root/SHA256SUMS" "$work/lib/"
  cd "$work/lib"
  run sha256sum -c SHA256SUMS
  [ ! -e "$work/host/module.cpp" ] && [ ! -e "$work/host/module.c" ]
  echo "MODULE_SOURCE_ABSENT PASS"
  run cmake --version
  run cmake -S "$work/host" -B "$work/build" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release "-DPAINT_PREBUILT_DIR=$work/lib"
  run cmake -E time cmake --build "$work/build" --parallel 1 --verbose
  run "$work/build/PaintCrossProbe" "$work/lib/libpaint_reuse.so" present
  run "$work/build/PaintCrossProbe" "$work/lib/missing-test-module.so" missing
  run sha256sum -c SHA256SUMS
  echo "CROSS_PREBUILT PASS"
}
set +e
( set -e; probe ) > "$report" 2>&1
rc=$?
set -e
cat "$report"
copy="$root/Paint-cross-prebuilt-$(basename "$work").txt"
if cp "$report" "$copy" 2>/dev/null; then echo "REPORT_COPY $copy"; else echo "REPORT_PATH $report"; fi
echo "RESULT_EXIT=$rc"
exit "$rc"
