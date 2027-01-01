# Paint 动态加载与动画预览 2（基于 v0.6 / PT3，定稿六重同步动画）

独立实验，不覆盖正式版 files/paint/ 或正式作品 Download/paint/ 的保存槽。预览程序放 files/paint-loading/；Android 预览画作仅放 Download/paint/loading-preview/（如果不可写则提示错误）。

## 1. 直接下载到平板 files/

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
for f in CMakeLists.txt paint.cpp hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp hp9.hpp hp13.hpp hp16.hpp hp2.cpp hp3.cpp hp4.cpp hp5.cpp hp6.cpp hp7.cpp hp8.cpp hp9.cpp hp10.cpp hp11.cpp hp12.cpp hp13.cpp hp14.cpp hp15.cpp hp16.cpp codec_module.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/loading_paint/$f" -o "$f.tmp" || { echo "FAILED: $f"; break; }
  if cmp -s "$f.tmp" "$f"; then
    rm -f "$f.tmp"
  else
    mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
  fi
done
```

完整 29 个构建文件，同一层级。task_test.cpp、animation_test.cpp、flow_benchmark.cpp、startup_test.cpp 为桌面回归/性能测试，不要下载至 IDE 工程目录。使用与 v0.6 相同的 CMake/SDL 图形项目方式运行，不要单独编译 paint.cpp 或 codec_module.cpp。

### 已成功运行预览 1 的用户：只更新 10 个构建文件

先退出预览程序，确认原有 27 文件齐全。下面会直接更新 files/paint-loading/，包括新增 hp16.hpp、hp16.cpp；所有下载完成后再打开 CMake 图形项目，不需要重新下载正式 Paint。

```sh
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
for f in CMakeLists.txt paint.cpp hp7.hpp hp7.cpp hp12.cpp hp13.hpp hp14.cpp hp15.cpp hp16.hpp hp16.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/loading_paint/$f" -o "$f.tmp" || { echo "FAILED: $f"; break; }
  if cmp -s "$f.tmp" "$f"; then
    rm -f "$f.tmp"
  else
    mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
  fi
done
```

### 预览 2 已测试用户：抗锯齿及启动诊断小更新，仅 2 文件

```sh
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
for f in hp15.cpp paint.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/loading_paint/$f" -o "$f.tmp" || { echo "FAILED: $f"; break; }
  if cmp -s "$f.tmp" "$f"; then
    rm -f "$f.tmp"
  else
    mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
  fi
done
```

保持原路径、同步时序、亮度和流光速度，只对轮廓与光尾添加渐变边缘抗锯齿，旧 SDL 仍使用有界扫描线回退。下载现在先比较内容，未改变的文件不替换、不改时间戳，尽可能保留已有 CMake 对象缓存（IDE 是否复用尚未确认）。新日志 `PAINT_BOOT_MS` 分别显示 SDL、窗口、画布、渲染器、初始化和首帧的程序内耗时，TOTAL 不包含编译阶段。对比 IDE 从点击运行到界面显示的总时间，即可先判断是重新编译还是运行启动本身慢。无需删除现有构建缓存，也无需重新下载全部 29 个文件。

本次桌面复测：两种渲染路径边缘存在多个灰度级（网格 63、备用扫描线 3 个中间红色通道值），保留 65% 基色；GLES 同后端读回、五项原回归和后台任务测试通过，旧 SDL 2.0.16 头文件回退验证通过。桌面 dummy 首帧总耗时 70.5ms，仅是诊断示例，不是平板耗时；实际平板仍需复测。

### 流光低帧率修复（仅更新 3 文件）

已实测平板走 `SDL span fallback`，原实现 C 阶段每帧重算、排序大量抗锯齿扫描线。现在只在首次进入 C 时准备固定路径和覆盖率缓存，之后仅每帧更新 320×320（约 0.39 MiB）的局部 SDL 流光纹理、一次合成；65% 图标基线、六束光、路径、速度及转弯规则保持原设定。若纹理创建或上传失败，自动回退原扫描线。A/B 和可用 SDL 网格后端不改变。主循环也按实际一帧耗时补足等待时间，避免 VSync 后再额外等待一整帧。

```sh
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
for f in hp14.cpp hp15.cpp paint.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/loading_paint/$f" -o "$f.tmp" || { echo "FAILED: $f"; break; }
  if cmp -s "$f.tmp" "$f"; then
    rm -f "$f.tmp"
  else
    mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
  fi
done
```

进入 Code → Animation Preview → A+C，等待绘制结束后再观察两个循环。底部如果显示 `SDL span fallback + cached C`，则说明优化路径正在使用；右侧/末尾 FPS 是实际预览帧率（首次进入或切换后需约一秒统计），不要只看初始缓存的一帧。日志 PAINT_FLOW_CACHE 记录一次性准备耗时。桌面同画面、180 帧暖机后的渲染+Present（不含 UI、读回）：软件回退约 16.51 → 3.28 ms/帧，Mesa 软件 GL 的 SDL opengles2 回退约 66.20 → 10.76 ms/帧；约 5～6 倍改善，**不是平板实测 FPS**（桌面复现入口 flow_benchmark.cpp）。SDL 2.0.8 头文件回退构建、缓存重建与动态模块测试通过。请实际复测流畅度、抗锯齿与 FPS；不需要重下其他文件或重跑其他环境检测。

### 编译加速试验（只更新 CMakeLists.txt）

在独立预览版中启用 PCH（precompiled header，预编译头）：只预编译多数 cpp 重复包含的 C++ 标准库头，不把 Paint 或 SDL 专用头变成共同依赖，不合并翻译单元，不改变原来的 Release -O2，也不改动画、绘画和 PT3 运行代码。

桌面同一项目、GNU C++17、CMake 3.20.5、Make -j2 对照实测（首次完整构建均从空 build 目录开始，计时包括 PCH 的创建）：

| 构建情形 | 常规 OFF | PCH ON |
| --- | ---: | ---: |
| 首次完整构建 | 33.459 s | 23.089 s（约少 31%） |
| 未修改直接重建 | 0.231 s | 0.169 s（两者对象均未改动） |
| 仅修改副本 hp15.cpp | 3.201 s | 2.491 s（约少 22%，两者均仅重编此对象） |

构建时间最慢的常规翻译单元是 hp7.cpp、hp11.cpp、hp10.cpp；PCH 缓存约 54 MiB（桌面值，Clang/平板可能不同）。这是桌面实际测量，不是平板耗时。Cxxdroid 已看到 CMake 3.20.3、Clang 9.0.1 和 -j2 支持，但尚未验证其特殊图形构建能否生成/复用 PCH。

```sh
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/loading_paint/CMakeLists.txt" -o CMakeLists.txt.tmp &&
if cmp -s CMakeLists.txt.tmp CMakeLists.txt; then
  rm -f CMakeLists.txt.tmp
else
  mv CMakeLists.txt.tmp CMakeLists.txt
fi
```

第一次更新 CMakeLists.txt 后需要重新配置、生成 PCH 并构建一次；之后保留原 build 缓存，正常运行即可。观察 IDE 输出 Paint: standard-library PCH enabled 或 Building CXX object ... cmake_pch.hxx(.pch/.gch)，若能看到 PCH 生成而后续未修改不重新生成，即说明复用成功。不必重下其他源码。不支持 PCH 或出现兼容性问题时，可配置 `-DPAINT_ENABLE_PCH=OFF`；若使用 IDE 无法传入配置参数，将 CMakeLists.txt 的 `option(PAINT_ENABLE_PCH "Precompile shared C++ standard library headers" ON)` 改为 `set(PAINT_ENABLE_PCH OFF)` 再重新运行，即可按原独立 cpp 方式编译。不要清空画作目录或删除现有缓存；正式版 v0.6 不受本实验影响。

### 首次启动与按需压缩库（更新 6 文件）

启动时不再加载 zlib；第一次实际压缩/解压 PNG、PT3 的栅格层或 IM1 图片码时，通过 C++17 线程安全的局部静态对象加载系统 zlib，此后复用至进程退出。BMP、画图、动画预览无需 zlib；若库不可用，在相关操作中提示使用 BMP，不改变数据格式。原可选 CRC32 独立共享模块仍按任务加载/关闭。本次是实际按需加载的一步，不等于所有编解码源码都已移出主程序。

首次画布（以及任何完全不透明的顶层脏区）如果顶层全不透明且图层不透明度为 255，直接上传原像素行：无需再合成下方图层、棋盘格或分配整幅中间显示缓冲。混合透明像素仍采用旧合成逻辑；未改变画作、图层与 PT3 格式。

```sh
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-loading" &&
for f in hp5.hpp hp5.cpp hp7.hpp hp7.cpp hp13.cpp paint.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/loading_paint/$f" -o "$f.tmp" || { echo "FAILED: $f"; break; }
  if cmp -s "$f.tmp" "$f"; then
    rm -f "$f.tmp"
  else
    mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
  fi
done
```

更新涉及头文件，这一次可能重新编译多个 cpp（PCH 仍可复用，不应清理 build 目录）。编译完成进入程序后点 **Files**，底部直接显示 Boot x ms 与 Zlib Not loaded/Ready/Unavailable。Boot 是程序入口至首帧，不包含 IDE 编译；若 Boot 很短、点击运行到出现界面却很久，优先优化编译/打包而不是继续拆运行模块。未保存过压缩格式的干净启动应看到 Zlib Not loaded，首次压缩操作成功后显示 Ready。

桌面每种渲染模式旧/新各 6 次、交替启动中位数（非平板数据）：dummy 软件首帧 40.25 → 17.50ms，程序内 Boot 54.75 → 31.90ms；Mesa 软件 GL 的 SDL GLES 首帧 86.85 → 67.90ms，Boot 190.80 → 178.40ms。减少了重复计算，但 SDL/图形驱动初始化也占时间；不等同于解决第一次完整编译。独立 startup_test.cpp 验证首次显示/BMP 不加载 zlib、第一次后台保存才加载、非透明/半透明区域及部分更新像素正确；桌面回归测试需在独立目录执行，不下载该测试到 IDE 工程。

## 2. 先独立预览动画

在主界面点击 **Code → Animation Preview**。A+B / A+C 分别播放绘制+呼吸、绘制+流光；Replay 从头重播；Close 或返回键回到原界面。预览不打开、保存、编码作品，不运行后台任务，不修改画布、笔刷、历史或选择。原本尚未完成的自动保存会在退出预览后按原逻辑继续。

- A：六条交织线路同时从内侧起笔，正常绘制时长约 1.85 秒；B：绘制后柔和呼吸（约 2.5% 缩放幅度）；C：绘制后 0.85 秒平滑交接，六束光沿同一闭合路径的六个 60° 旋转副本完全同步。中心不额外绕步，角点略减速缩短光尾，基线 65% 与峰值 100%。
- 亮/暗主题分别用深蓝灰/深灰背景保持银色光束可辨。正常后台任务仍随机 A+B/A+C；短任务完成便立即恢复使用，不强制播完或另行增加等待。
- 底部显示实际渲染后端，也写入 SDL 日志 `PAINT_ANIMATION_BACKEND`。如果 SDL2 ≥2.0.18 且支持公开的 RenderGeometry，使用 SDL 三角网格；若显示 `SDL mesh / opengles2 / accelerated`，网格由 SDL 自身的 GLES2 后端提交。未直接操作 SDL 的 GL 状态，也未创建额外 context。**这是同一渲染后端的 GLES 试点，不是自定义 GLSL 或全面 GPU 重写。**
- `SDL span fallback` 表示旧 SDL2 或几何接口不可用时自动使用 SDL 批量扫描线。Fallback ON 可强制体验同一套路径的回退渲染；再次点击 OFF 恢复自动选择，不影响真实任务或画布。基础亮度、同步曲线、闭环数据共享；两种后端边缘像素可能略不同。
- 建议先把 A、B、C 各看一遍（C 看 2～3 圈，切换 Fallback ON 对照），然后 Close，确认可继续正常绘画。如有问题给出底部后端文字、错误、观感或录屏。无需特意制造慢磁盘任务。

## 3. 测试动态模块和功能

1. 创建画布，画几笔，Files > Save Project，再用 Open Project 打开。在 Files 底部查看 Codec 状态：
   - Dynamic module：本次任务成功加载自行构建的 paint_codec 共享库、验证 ABI 1 和标准 CRC32 自检，并随后关闭句柄。
   - Built-in fallback：本次模块未启用或不能加载，改用原内置 CRC 算法。工程格式及输出功能完全相同。
   - Not loaded yet：尚未启动支持的后台任务。
2. Save PNG / Open PNG、Code > Save image code / Open image code、Copy image / Copy project、Paste code from clipboard 也走后台任务；检查图像和图层与原画一致。复制短码仍在 GUI 线程调用 SDL 剪贴板，过长码仍提示使用文件。
3. 使用 1920×1080 或 2560×1440 的复杂测试画作、多个正常图层，反复保存和打开，观察两个动画随机出现。A+B 是六条交织轮廓同步绘成后呼吸，A+C 是绘成后六束同步流光。短任务可能来不及看到完整动画，正常；没有人为等待。
4. 操作期间暂时锁定画布编辑，避免后台读写竞态；返回后继续绘画。关闭程序时先等待正在进行的任务完成。不新增画布副本来保存，打开作品仍会使用原本的解码内存。
5. 保存目录必须为 /sdcard/Download/paint/loading-preview/。不覆盖正式版数据。BMP、空闲自动存档暂时保持同步，避免本次同时修改其生命周期及 SDL Surface 操作。
6. 回传运行情况或 Pastebin 编号。重点记录 CMake/clang 报错，以及 SDL 日志 PAINT_CODEC MODULE_OK / BUILTIN_FALLBACK、TASK ... PASS/FAIL、ANIMATION A+B/A+C。即使模块加载失败，应用仍应能正确保存打开。

## 4. 模块无法构建或加载时

CMake 额外构建自身的 libpaint_codec.so（平台后缀由 CMake 确定），使用目标的实际绝对路径。应用仅加载此次源码所配置的模块目标，不搜索 Download，不下载外部模块。Cxxdroid 图形项目构建环境与终端不同；若共享库目标编译或链接失败，可将 CMakeLists.txt 内 option(PAINT_BUILD_CODEC_MODULE ... ON) 的 ON 改成 OFF，并重新配置（若已缓存 ON，使用新的独立 build 目录或通过 -DPAINT_BUILD_CODEC_MODULE=OFF 配置；不删除旧版工程或修改系统权限）。如只是运行时 fallback，无需关闭选项，先回报原因。当前模块是 CRC32 试点，而不是把全部绘画代码动态化，也不保证缩短编译时间。

## 5. 验证状态

桌面 Linux 用 CMake 3.20.5、GNU C++17、SDL2 实际构建；CMake 共享 CRC 模块与内置回退、后台任务、PT3/PNG/图片码一致性及冻结编辑测试，core、layers、selection、tiles、ui 五项回归均通过。新增定稿几何路径、闭环、六重旋转同步、长时间无漂移、65%基线、双路径帧变化、预览控件和画布隔离测试；SDL 软件渲染与强制扫描线均验证。桌面 Mesa 软件 GL 通过 SDL 自身 opengles2 renderer 的网格和回退实际渲染读回。另用 SDL2 2.0.16 头文件构建回退实现并在桌面 SDL runtime 验证（不等于旧版真机执行）。不用新 GL context，也不引入 GLES 3.2 专属接口。

**待平板复测**：新动画的观感、GPU/SDL 真实后端、Cxxdroid CMake 图形链接与 CRC 模块加载能力、触控退出/重播、性能。此前预览 1 已由用户运行通过；新预览 2 需实际平板测试。正式版 v0.6 / PT3 与文件隔离规则不变。
