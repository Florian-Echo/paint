#!/bin/sh
# Fresh isolated build directories; never touches Paint or clears its caches.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
base=${1:-${TMPDIR:-$root}}
work=$(mktemp -d "$base/paint-reuse.XXXXXX")
report="$work/Paint-prebuilt-reuse.txt"
run() {
    printf '\nCOMMAND'; printf ' %s' "$@"; printf '\n'
    "$@"
}
snapshot() {
    (cd "$1" && cksum libpaint_reuse.a libpaint_reuse.so)
}
cmake_build() {
    run cmake -E time cmake --build "$1" --parallel 1 --verbose
}
probe() {
    echo "PAINT_PREBUILT_REUSE v1"
    echo "ARCH $(uname -m)"
    echo "NOTE same-device ABI; does not prove externally compiled Android compatibility"
    mkdir "$work/full-src" "$work/consumer-src" "$work/prebuilt" "$work/full-build" "$work/consumer-build"
    cp "$root/CMakeLists.txt" "$root/module.cpp" "$root/host.cpp" "$work/full-src/"
    cp "$root/CMakeLists.txt" "$root/host.cpp" "$work/consumer-src/"
    full="$work/full-build"
    consumer="$work/consumer-build"
    libs="$work/prebuilt"
    if command -v cmake >/dev/null 2>&1 && [ "${PAINT_REUSE_DIRECT:-0}" != 1 ]; then
        echo "MODE CMake"
        run cmake --version
        run cmake -S "$work/full-src" -B "$full" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
        echo "=== Full clean build (module + main) ==="
        cmake_build "$full"
        cp "$full/libpaint_reuse.a" "$full/libpaint_reuse.so" "$libs/"
        run "$full/PaintReuseHost" "$full/libpaint_reuse.so" present
        snapshot "$libs" > "$work/before.txt"
        echo "=== Fresh consumer (host.cpp only, no module.cpp) ==="
        test ! -e "$work/consumer-src/module.cpp"
        run cmake -S "$work/consumer-src" -B "$consumer" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release "-DPAINT_PREBUILT_DIR=$libs"
        cmake_build "$consumer"
        run "$consumer/PaintReuseHost" "$libs/libpaint_reuse.so" present
        echo "=== Update host only ==="
        printf '\n// Host-only revision\n' >> "$work/consumer-src/host.cpp"
        cmake_build "$consumer"
    else
        echo "MODE direct compiler (CMake unavailable or explicit desktop fallback)"
        if command -v clang++ >/dev/null 2>&1; then cxx=clang++; else cxx=g++; fi
        if command -v llvm-ar >/dev/null 2>&1; then ar=llvm-ar; else ar=ar; fi
        run "$cxx" --version
        echo "=== Full clean build ==="
        run "$cxx" -std=c++17 -O2 -fPIC -c "$work/full-src/module.cpp" -o "$full/module.o"
        run "$ar" rcs "$full/libpaint_reuse.a" "$full/module.o"
        run "$cxx" -shared "$full/module.o" -o "$full/libpaint_reuse.so"
        run "$cxx" -std=c++17 -O2 "$work/full-src/host.cpp" "$full/libpaint_reuse.a" -ldl -o "$full/PaintReuseHost"
        cp "$full/libpaint_reuse.a" "$full/libpaint_reuse.so" "$libs/"
        run "$full/PaintReuseHost" "$full/libpaint_reuse.so" present
        snapshot "$libs" > "$work/before.txt"
        echo "=== Fresh consumer (host.cpp only, no module.cpp) ==="
        test ! -e "$work/consumer-src/module.cpp"
        run "$cxx" -std=c++17 -O2 "$work/consumer-src/host.cpp" "$libs/libpaint_reuse.a" -ldl -o "$consumer/PaintReuseHost"
        run "$consumer/PaintReuseHost" "$libs/libpaint_reuse.so" present
        printf '\n// Host-only revision\n' >> "$work/consumer-src/host.cpp"
        run "$cxx" -std=c++17 -O2 "$work/consumer-src/host.cpp" "$libs/libpaint_reuse.a" -ldl -o "$consumer/PaintReuseHost"
    fi
    echo "=== Reused binaries unchanged ==="
    snapshot "$libs" > "$work/after.txt"
    cmp "$work/before.txt" "$work/after.txt"
    cat "$work/after.txt"
    echo "ARTIFACT_REUSE PASS"
    run "$consumer/PaintReuseHost" "$libs/libpaint_reuse.so" present
    run "$consumer/PaintReuseHost" "$libs/nonexistent-test-module.so" missing
    echo "PREBUILT_REUSE PASS"
}
# Execute in a separate shell so set -e is not suppressed by if/|| condition.
set +e
( set -e; probe ) > "$report" 2>&1
rc=$?
set -e
cat "$report"
copy="$root/Paint-prebuilt-reuse-$(basename "$work").txt"
if cp "$report" "$copy" 2>/dev/null; then echo "REPORT_COPY $copy"; else echo "REPORT_PATH $report"; fi
echo "RESULT_EXIT=$rc"
exit "$rc"
