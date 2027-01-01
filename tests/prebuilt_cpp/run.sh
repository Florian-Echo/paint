#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
base=${1:-${TMPDIR:-$root}}
work=$(mktemp -d "$base/paint-cpp.XXXXXX")
report="$work/Paint-cpp-prebuilt.txt"
run() { printf '\nCOMMAND'; printf ' %s' "$@"; printf '\n'; "$@"; }
probe() {
  echo "PAINT_CPP_PREBUILT v1"
  echo "ARCH $(uname -m)"
  [ "$(uname -m)" = aarch64 ] || { echo "Wrong CPU architecture"; exit 2; }
  mkdir "$work/host" "$work/lib"
  cp "$root/CMakeLists.txt" "$root/host.cpp" "$work/host/"
  cp "$root/libpaint_cpp.a" "$root/libpaint_cpp.so" "$root/SHA256SUMS" "$work/lib/"
  cd "$work/lib"
  run sha256sum -c SHA256SUMS
  [ ! -e "$work/host/module.cpp" ]
  echo "MODULE_SOURCE_ABSENT PASS"
  run cmake --version
  run cmake -S "$work/host" -B "$work/build" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release "-DPAINT_PREBUILT_DIR=$work/lib"
  status=0
  echo "=== Static C++ ABI (uses host toolchain C++ runtime) ==="
  if run cmake -E time cmake --build "$work/build" --target PaintCppStatic --parallel 1 --verbose &&
      run "$work/build/PaintCppStatic"; then
    echo "STATIC_RESULT PASS"
  else
    echo "STATIC_RESULT FAIL"; status=1
  fi
  echo "=== Dynamic C ABI (private NDK C++ runtime) ==="
  if run cmake -E time cmake --build "$work/build" --target PaintCppDynamic --parallel 1 --verbose &&
      run "$work/build/PaintCppDynamic" "$work/lib/libpaint_cpp.so"; then
    echo "DYNAMIC_RESULT PASS"
  else
    echo "DYNAMIC_RESULT FAIL"; status=1
  fi
  run sha256sum -c SHA256SUMS
  if [ "$status" = 0 ]; then echo "CPP_PREBUILT PASS"; else echo "CPP_PREBUILT PARTIAL_OR_FAIL"; fi
  return "$status"
}
set +e
( set -e; probe ) > "$report" 2>&1
rc=$?
set -e
cat "$report"
copy="$root/Paint-cpp-prebuilt-$(basename "$work").txt"
if cp "$report" "$copy" 2>/dev/null; then echo "REPORT_COPY $copy"; else echo "REPORT_PATH $report"; fi
echo "RESULT_EXIT=$rc"
exit "$rc"
