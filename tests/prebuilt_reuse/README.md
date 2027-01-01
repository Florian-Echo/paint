# Paint 预编译模块复用实验 1

这是独立终端测试，不修改 Paint 或现有画作。目标：在同一台设备上先生成 .a 与 .so，复制到独立目录，然后让全新的 CMake 工程在没有 module.cpp 的情况下只编译 host.cpp，链接预编译 .a，并在真正需要时 dlopen 预编译 .so。再次更新主程序后检查两个库的校验值未变。
此测试不是完整 Paint 性能测试，也不证明由其他设备交叉编译的 Android 库兼容。后者需用匹配 NDK/ABI/API 和运行库另做验证。

## 下载到平板
在 Cxxdroid 终端执行：
```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-prebuilt-test" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-prebuilt-test" &&
for f in README.md CMakeLists.txt module.cpp host.cpp run.sh; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tests/prebuilt_reuse/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```
确认无 FAILED 并在同一目录执行：
```sh
sh run.sh
```
默认用 TMPDIR（未设置则当前测试项目）生成独立随机目录；若系统不允许在那里执行，请传入 Cxxdroid 已允许编译执行的目录，例如已设置且可执行的 TMPDIR。不要调整系统安全权限，不清除 Paint 缓存。失败保留报告即可。

## 查看结果
程序自动完成：
1. 完整干净构建：一个模块对象分别生成 libpaint_reuse.a 和 libpaint_reuse.so，再编译/链接 host。
2. 新建 consumer 目录，仅复制 host.cpp/CMakeLists.txt，不包含 module.cpp；链接预编译 .a，运行时按需加载 .so。编译日志应仅出现 host.cpp。
3. 只修改 consumer 内的 host.cpp 注释，再编译一次；比较两份库的 CRC/大小。执行静态库、动态库两次打开调用和缺失动态库回退。
4. 最后有 ARTIFACT_REUSE PASS、STATIC PASS、SHARED PASS、FALLBACK PASS、PREBUILT_REUSE PASS、RESULT_EXIT=0 才算成功。

重点回传终端最后 REPORT_COPY / REPORT_PATH 指向的文本（或 Pastebin 编号）。CMake 每阶段有 cmake -E time 的 Elapsed time；样例很小，计时只供参考，不据此推算 Paint 加速比。若 CMake 不可用会使用直接 C++ 编译器路线；不能据此证明 IDE 的 CMake 导入成功。桌面 GNU C++17 直接编译实验已通过，CMake 路径及 Android 待验证。下一阶段再独立验证其他设备上构建的 Android .so/.a 的 ABI 兼容性，以及 Cxxdroid 图形工程的导入复用。
