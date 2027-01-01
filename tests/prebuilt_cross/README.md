# Paint 跨设备预编译库实验 2（Android ARM64）

实验 1 已获平板报告：AArch64、Clang 9.0.1、CMake 3.20.3；完整构建约 2s，预编译复用约 1s，仅更新 host 计时 0s（整秒分辨率），STATIC / SHARED / ARTIFACT_REUSE / FALLBACK 全通过。

本轮在 x86_64 Linux 开发端使用 Clang 19.1.7 + LLD 19.1.7 交叉编译到 aarch64-linux-android21，提供实际 libpaint_reuse.a、libpaint_reuse.so。模块采用自有 C ABI、无 libc / STL / C++ 运行时依赖；这是最小兼容性验证，不代表使用 Android NDK sysroot 的完整 C++ 库已经兼容。静态归档内是 AArch64 ELF64 可重定位对象；共享库是 AArch64 ELF64 DYN，两个导出函数，无 DT_NEEDED 依赖。SHA256SUMS 核对传输。开发端本机原生同源码 CRC 回归通过；ARM 库本身尚未在平板执行。

## 平板下载
```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cross-test" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cross-test" &&
for f in README.md CMakeLists.txt host.cpp run.sh SHA256SUMS libpaint_reuse.a libpaint_reuse.so; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tests/prebuilt_cross/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```
确认下载完整后在同目录执行：
```sh
sh run.sh
```
不要下载 module.c 或在平板重新编译它。本轮只编译 host.cpp。程序复制下载产物到 Cxxdroid 的 TMPDIR（或明确传入的已允许执行的目录），检查 SHA256，CMake 从头配置、导入静态库，运行时延迟打开 .so 两次，再验证缺库回退与哈希不变。结果 CROSS_PREBUILT PASS、RESULT_EXIT=0 表示此最小模块在该设备终端兼容。回传报告路径或 Pastebin 编号。失败时不更改安全设置，直接提供报告。

## 开发端重建记录
需 Clang + LLD + ar（此小模块无需 NDK 头文件或库）。
```sh
clang --target=aarch64-linux-android21 -O2 -ffreestanding -fPIC -fvisibility=hidden -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -c module.c -o module.o
ar rcs libpaint_reuse.a module.o
clang --target=aarch64-linux-android21 -nostdlib -shared -fuse-ld=lld -Wl,--no-undefined,--hash-style=both,-z,max-page-size=16384,-soname,libpaint_reuse.so module.o -o libpaint_reuse.so
sha256sum libpaint_reuse.a libpaint_reuse.so > SHA256SUMS
```
本轮交叉产物仅属测试工程；不覆盖 Paint 源码、加载动画、旧测试或画作。下一阶段若通过，需验证真实 C++ 模块和图形项目的 ABI 与导入位置，以及 NDK/API/运行库配置。
