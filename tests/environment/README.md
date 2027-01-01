# Paint 环境检测套件（独立实验，v1）

适用：HONOR NDL2-W09 约 4 GB RAM、Cxxdroid 5.6、C++17。本套件位于 `tests/environment/`，不改变 Paint v0.5 / PT3、画作、转换器或用户现有工程。不需要额外下载其他示例、不开联网服务。

## 1. 下载完整套件

直接在 Cxxdroid 终端执行，下载至应用 files/ 下的独立子目录（不需要手动搬运）：

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-environment" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-environment" &&
mkdir -p build_test module_test gpu_test &&
for f in README.md run_terminal.sh build_test/CMakeLists.txt build_test/main.cpp build_test/helper.cpp module_test/CMakeLists.txt module_test/probe.cpp module_test/module_test.cpp gpu_test/CMakeLists.txt gpu_test/gpu_test.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tests/environment/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```

确认这 10 个文件齐全、没有 FAILED 后再继续。如果直接下载到 files/ 时提示权限错误，才使用之前的 Download 目录下载并通过 Cxxdroid 文件管理器复制。不要覆盖以前的 Paint 项目目录。每个子目录是独立的 CMake 工程。

## 2. 终端：构建缓存、动态模块和 CPU 性能

下载完成后，在刚才的 `/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-environment` 目录执行（若以前下载到 Download，也可以继续在原目录执行，无需重复下载）：
```sh
sh run_terminal.sh
```

程序会把 `cmake/make/ninja/clang++/g++` 的可用性和版本、实际编译命令、计时、对象文件时间戳/大小/校验、运行结果写入一份报告。在临时目录创建隔离的 `paint-env.XXXXXX`，只复制三份构建源文件及三份模块源文件，不会修改原文件。默认在终端的 TMPDIR（无则当前目录）下建立实验目录；如果该位置不能运行本地程序，使用 Cxxdroid 已允许编译并执行程序的可写目录作为参数，再运行一次（不是绕过 Android 限制）。示例：
```sh
sh run_terminal.sh "$TMPDIR"
```
仅当 TMPDIR 已设置且适合执行程序时使用。如果仍有 Permission denied、找不到工具或特殊链接报错，请保留报告，勿改变系统安全设置。终端失败不等于 IDE 也不能工作。

测试内容：
- `build_test`：CMake + Unix Makefiles，两份 .cpp 分别编译。记录干净 -j1、无修改再次构建、独立干净 -j2、仅修改私有副本 helper.cpp 后构建的实际日志；对象文件比较验证 main.cpp.o 是否复用、helper.cpp.o 是否更新。计时只是小样例的参考，不能直接推算正式版。
- 同一程序的 CPU_BLEND：四个 1024×1024 RGBA 层与合成缓冲合计约 20 MiB 像素内存，最多 8 轮或约 1 秒检查间隔；输出初始化、合成平均时间及校验和。
- `module_test`：CMake 只构建自己的 libpaint_env_probe.so，通过 dlopen/dlsym 调用，返回 40，dlclose 后再打开一次。成功意味着可重新调用，并非内存映射已立即卸载的证明。不要给它提供第三方 .so 路径。

结束后会输出 `REPORT_COPY ...Paint-env-terminal-*.txt`（优先保存在套件目录）或 `REPORT_PATH ...`。报告末尾 REPORT_COMPLETE 只代表记录结束，不代表测试全部通过。若命令被中断，原临时目录仍可查看。

## 3. IDE：是否重用编译缓存

终端测试不能代替 IDE 测试。若按本指南直接下载到 files/，`paint-environment/build_test/` 已包含三个文件，可直接作为新项目尝试，无需再搬运。若此前下载至 Download，则把 `build_test` 的三个文件作为一个**全新的** Cxxdroid CMake 项目，在平板已验证的应用文件目录 `/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/` 下创建独立子目录 `paint-env-build/`，将三个文件置于同一层。不要覆盖原有 `paint/`。已确认主文件和引用文件同目录时可正常引用，也可以在 files/ 下创建新的子目录；CMake 项目在该位置的 IDE 构建行为仍待测试。用 IDE 的 CMake 构建/运行入口：

1. 首次运行，保存编译输出与耗时、BUILD_FIXTURE/CPU_BLEND。
2. 不改变任何源码，再点一次运行，记录是否重新执行 clang++ -c、是否全部重新链接。
3. 在 IDE 这个副本的 helper.cpp 末尾添加一行注释，再运行。观察 main.cpp.o 与 helper.cpp.o 的编译日志。不要修改原 Paint 工程。
4. 如终端可访问 IDE 项目的实际路径，进入该项目目录后每次构建前后执行以下命令，附上输出（若对象文件不在所见目录，则记录日志即可）：
```sh
find . -type f \( -name 'main.cpp.o' -o -name 'helper.cpp.o' \) -exec stat -c '%Y %s %n' {} \;
```
若 IDE 不支持控制台 CMake 工程或无法保留日志，直接报告错误；不必强求。动态模块以终端真实测试为主，若终端无法执行，只有 IDE 确认允许该 CMake 项目和共享库时再单独试，不把 Cxxdroid 图形项目的共享链接模式误认为自定义模块加载成功。

## 4. IDE：GPU 和纹理/图层性能

若直接下载到 files/，可尝试在 `paint-environment/gpu_test/` 中直接运行 CMake 图形项目；否则把 `gpu_test/CMakeLists.txt` 和 `gpu_test/gpu_test.cpp` 作为另一个新 Cxxdroid CMake **图形**项目，放入 `/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-env-gpu/`（新建，两文件同目录）。如果 IDE 不识别该位置的 CMake 图形项目，请记录报错，或使用之前成功运行 HelloGLES 的项目创建方式新建实验目录，不要覆盖旧项目。用 CMake/SDL 图形运行入口启动（不要作为普通控制台单文件编译）。使用 SDL2 创建 ES 2.0 请求的 GL 上下文，不强制设备创建最高版本，记录实际返回 GL_VERSION、GLSL_VERSION、GL_VENDOR、GL_RENDERER、最大纹理尺寸；测试 2.0 着色器编译/链接、FBO、透明混合像素值及纹理上传后的读回值。最大尺寸只查询，不分配。

有界测试：FBO ≤512×512，上传纹理 ≤1024×1024，各最多 16 轮且每轮之间检查约 1 秒的时间预算和 SDL 退出事件；四层纯色透明四边形是合成能力的合成样例，不是正式画布的真实帧率。glFinish 同步测量，含驱动/CPU 开销；不承诺 GPU 调用本身有硬超时。主机纹理缓冲 ≤4 MiB（另有驱动分配）；不能据此推算最大可靠画布。测试完成自动关闭窗口并清理资源。

报告优先写 `/sdcard/Download/Paint-env-gpu.txt`，若该目录不可写，会使用 SDL 应用数据目录或当前目录；看输出的 GPU_REPORT PATH。如果文件未生成，请记录 SDL_Log/IDE 输出或截图。窗口短暂显示或关闭是正常的，结论看报告。GPU_TEST FAIL 时只表示该路径需进一步排查，不影响原 Paint 的 SDL 后备路线。

## 5. 回传

把这两份文本报告（或 Pastebin 链接）发给我：
1. Paint-env-terminal-*.txt
2. Paint-env-gpu.txt
另外附上 IDE 三次构建的日志或截图、观察到的行为（如有），不需要重新寻找示例源码。只分享检测输出；若发现私有路径或个人信息可先打码。

## 已验证 / 待验证

- 已在 Linux 桌面云端测试：CMake + GNU C++17 实际构建，-j1/-j2、未变更重建及单翻译单元增量检查通过；模块重新调用通过，CPU 有界合成通过。GPU 源码使用 SDL2 和 OpenGL ES 实际运行，Mesa llvmpipe 软件渲染中 shader、FBO、透明混合、纹理上传与读回通过。此结果**不是**安卓平板 GPU 或 IDE 测试。
- 2027-01-01 平板终端实测：CMake 3.20.3 / Make 4.2.1 / Clang 9.0.1；首次编译约 2 秒，无修改重建无编译动作，仅修改 helper.cpp 后只重编该文件，主对象不变。-j2 成功，小样例不用于推算加速比。自定义共享库打开、调用、关闭、再打开均通过（仅终端）。CPU 合成四个 1024×1024 层约 12.548 ms/轮（终端 Release、有界样例）。
- 平板 GPU 实测：Qualcomm Adreno 610、OpenGL ES 3.2、GLSL ES 3.20，着色器/FBO/混合/纹理读回均通过；GL_MAX_TEXTURE_SIZE=16384，仅查询。512×512 合成约 0.891 ms/轮、1024×1024 RGBA 上传约 4.070 ms/轮；GPU/CPU 样例不同，不能直接比较倍数。
- IDE 多文件程序已连续运行两次，结果正确；运行输出无法证明对象是否复用。后续只需补充第 3 节中的编译日志或对象时间戳（已有终端和 GPU 报告无需再次获取）。在 IDE 缓存行为明确前，以终端增量构建为已验证能力。图形进程中的自定义共享库加载仍需在后续开发中验证。
- 正式版 v0.5/PT3 不变。报告来源：用户实际平板检测及 Nive 回交记录。
