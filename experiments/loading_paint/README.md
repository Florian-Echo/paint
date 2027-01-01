# Paint 动态加载与动画预览 1（基于 v0.6 / PT3）

独立实验，不覆盖正式版 files/paint/ 或正式作品 Download/paint/ 的保存槽。预览程序放 files/paint-loading/；Android 预览画作仅放 Download/paint/loading-preview/（如果不可写则提示错误）。

## 1. 直接下载到平板 files/

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
for f in CMakeLists.txt paint.cpp hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp hp9.hpp hp13.hpp hp2.cpp hp3.cpp hp4.cpp hp5.cpp hp6.cpp hp7.cpp hp8.cpp hp9.cpp hp10.cpp hp11.cpp hp12.cpp hp13.cpp hp14.cpp hp15.cpp codec_module.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/loading_paint/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```

完整 27 个构建文件，同一层级。task_test.cpp 为桌面回归测试，不要下载至 IDE 工程目录。使用与 v0.6 相同的 CMake/SDL 图形项目方式运行，不要单独编译 paint.cpp 或 codec_module.cpp。

## 2. 测试动态模块和功能

1. 创建画布，画几笔，Files > Save Project，再用 Open Project 打开。在 Files 底部查看 Codec 状态：
   - Dynamic module：本次任务成功加载自行构建的 paint_codec 共享库、验证 ABI 1 和标准 CRC32 自检，并随后关闭句柄。
   - Built-in fallback：本次模块未启用或不能加载，改用原内置 CRC 算法。工程格式及输出功能完全相同。
   - Not loaded yet：尚未启动支持的后台任务。
2. Save PNG / Open PNG、Code > Save image code / Open image code、Copy image / Copy project、Paste code from clipboard 也走后台任务；检查图像和图层与原画一致。复制短码仍在 GUI 线程调用 SDL 剪贴板，过长码仍提示使用文件。
3. 使用 1920×1080 或 2560×1440 的复杂测试画作、多个正常图层，反复保存和打开，观察两个动画随机出现。A+B 是六圈图标逐渐绘成后呼吸，A+C 是绘成后流光。短任务可能来不及看到完整动画，正常；没有人为等待。
4. 操作期间暂时锁定画布编辑，避免后台读写竞态；返回后继续绘画。关闭程序时先等待正在进行的任务完成。不新增画布副本来保存，打开作品仍会使用原本的解码内存。
5. 保存目录必须为 /sdcard/Download/paint/loading-preview/。不覆盖正式版数据。BMP、空闲自动存档暂时保持同步，避免本次同时修改其生命周期及 SDL Surface 操作。
6. 回传运行情况或 Pastebin 编号。重点记录 CMake/clang 报错，以及 SDL 日志 PAINT_CODEC MODULE_OK / BUILTIN_FALLBACK、TASK ... PASS/FAIL、ANIMATION A+B/A+C。即使模块加载失败，应用仍应能正确保存打开。

## 3. 模块无法构建或加载时

CMake 额外构建自身的 libpaint_codec.so（平台后缀由 CMake 确定），使用目标的实际绝对路径。应用仅加载此次源码所配置的模块目标，不搜索 Download，不下载外部模块。Cxxdroid 图形项目构建环境与终端不同；若共享库目标编译或链接失败，可将 CMakeLists.txt 内 option(PAINT_BUILD_CODEC_MODULE ... ON) 的 ON 改成 OFF，并重新配置（若已缓存 ON，使用新的独立 build 目录或通过 -DPAINT_BUILD_CODEC_MODULE=OFF 配置；不删除旧版工程或修改系统权限）。如只是运行时 fallback，无需关闭选项，先回报原因。当前模块是 CRC32 试点，而不是把全部绘画代码动态化，也不保证缩短编译时间。

## 4. 验证状态

GNU C++17 + SDL2 桌面实际分别编译了模块与主程序；模块加载与缺失两条路径、PT3/PNG/图片码一致性、后台任务完成及禁止编辑、两种动画帧变化测试均通过。正式 v0.6 的 core、layers、selection、tiles、ui 回归测试也针对本预览执行。桌面无 CMake 可执行文件，Cxxdroid 图形进程的模块加载、CMake 特殊链接、动画观感及性能需实际平板验证。仍使用 SDL2 渲染，并未引入 GLES 3.2。
