# Paint C++17 跨设备预编译实验 3（Android ARM64）

前两轮已获平板实测通过；第 2 轮的预编译 C ABI 模块无运行库依赖。本轮使用官方 Android NDK r21e (Clang/LLD 9.0.9)、aarch64-linux-android21、C++17。实际模块内部使用 vector/string、sort、动态分配、异常捕获和调用方缓冲区。归档 .a 中保留 C++ 符号，由平板自身 C++ 工具链/运行库链接；.so 私有静态链接 NDK libc++/libc++abi，只依赖 Android 系统 libc/libm/libdl，导出两个 C ABI 函数，避免 STL 对象、内存所有权或异常跨模块边界。两种结果彼此独立；若静态 ABI 不匹配，仍继续测试动态库。

开发端已编译实际 Android ARM64 ELF 并检查了动态依赖/导出符号；同源码 Linux x86_64 原生静态及动态测试通过。不是平板运行证据，不保证所有复杂 C++ ABI 兼容。官方库许可说明见 notices/。

## 平板下载到独立项目
```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cpp-test" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cpp-test" &&
for f in README.md CMakeLists.txt host.cpp run.sh SHA256SUMS libpaint_cpp.a libpaint_cpp.so; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tests/prebuilt_cpp/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```
确认无 FAILED 后：
```sh
sh run.sh
```
只在平板编译 host.cpp，不下载 module.cpp。自动核对哈希、分别构建运行静态/动态两个调用程序，验证排序后的编码、64 次分配/计算、短缓冲区与异常处理、动态库两次打开关闭、预编译文件不变。如果某一条出错，另一条仍会测试。回传 REPORT_COPY / REPORT_PATH 或 Pastebin 编号。STATIC_RESULT PASS + DYNAMIC_RESULT PASS + CPP_PREBUILT PASS、RESULT_EXIT=0 表示当前两个测试均通过。若报错请保留报告，不修改安全设置。不影响正式 Paint。此处测试是终端，下一步才是 Cxxdroid SDL 图形工程内集成。

## 开发端重建
使用 Android NDK r21e 的 toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android21-clang++；本次开发端使用其真实 clang++ --target=aarch64-linux-android21 --sysroot=...，等价配置。编译命令：
```sh
aarch64-linux-android21-clang++ -std=c++17 -O2 -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -c module.cpp -o module.o
ar rcs libpaint_cpp.a module.o
aarch64-linux-android21-clang++ -shared -fuse-ld=lld -static-libstdc++ -Wl,--exclude-libs,ALL,--version-script,exports.map,--no-undefined,--strip-all,-z,max-page-size=16384,-soname,libpaint_cpp.so module.o -o libpaint_cpp.so
sha256sum libpaint_cpp.a libpaint_cpp.so > SHA256SUMS
```
