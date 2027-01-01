#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${NDK_TOOLCHAIN:?Set NDK_TOOLCHAIN to the NDK r21e LLVM prebuilt toolchain}"
CXX="$NDK_TOOLCHAIN/bin/clang++"
AR="${AR:-ar}"
export PATH="$NDK_TOOLCHAIN/bin:$PATH"
mkdir -p .prebuilt-objects
for f in hp5 hp8 hp16 codec_module; do
  "$CXX" --target=aarch64-linux-android21 --sysroot="$NDK_TOOLCHAIN/sysroot" -std=c++17 -O2 -fPIC -DPAINT_CONSOLE_ONLY -c "$f.cpp" -o ".prebuilt-objects/$f.o"
done
"$AR" rcs libpaint_core.a .prebuilt-objects/hp5.o .prebuilt-objects/hp8.o .prebuilt-objects/hp16.o
"$CXX" --target=aarch64-linux-android21 --sysroot="$NDK_TOOLCHAIN/sysroot" -shared -fuse-ld=lld -static-libstdc++ -Wl,--no-undefined,--exclude-libs,ALL,--strip-all,-z,max-page-size=16384,-soname,libpaint_codec.so .prebuilt-objects/codec_module.o -o libpaint_codec.so
sha256sum libpaint_core.a libpaint_codec.so > SHA256SUMS
