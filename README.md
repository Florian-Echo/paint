# Paint 0.6 · Cxxdroid 平板正式版

C++17，SDL2，离线多图层绘画。SDL_ttf 可选，无法读取字体时使用内置小字。PNG、工程与分享码在运行时加载系统 zlib。若提示 No zlib，仍可使用 BMP。无需安装独立 APK。

## 快速指南（每次更新先看这里）

当前版本：**v0.6（CMake 独立编译）** · 工程存储版本：**PT3**。
每次发布新版本时同步更新本节的版本号、目录结构、下载文件清单（注明新增或修改项）、安装与测试步骤以及工程格式升级方式。后文保留详细功能说明。

### 最新实验：预编译 Paint（独立测试版 1.1）

正式版 v0.6 不变。新实验将 PNG/IM1/PT3 编解码和动画数学模块预编译为 ARM64 静态库，将现有 CRC 模块预编译为动态库。v1 真机已通过：首次 Run 约25–30秒（体感），再次不足1秒，Boot 约130ms，Zlib 延迟加载正常。v1.1 集成 MiniMax 的头文件精简与可选项目 PCH；预编译库不变，尚待平板对照测试。

在 Cxxdroid 终端执行：

```sh
(
set -e
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-prebuilt"
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-prebuilt"
for f in CMakeLists.txt SHA256SUMS libpaint_core.a libpaint_codec.so paint.cpp hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp hp9.hpp hp13.hpp hp16.hpp hp2.cpp hp3.cpp hp4.cpp hp6.cpp hp7.cpp hp9.cpp hp10.cpp hp11.cpp hp12.cpp hp13.cpp hp14.cpp hp15.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/prebuilt_paint/$f" -o "$f.tmp"
  if cmp -s "$f.tmp" "$f"; then rm "$f.tmp"; else mv "$f.tmp" "$f"; fi
done
sha256sum -c SHA256SUMS
echo "PAINT PREBUILT DOWNLOAD OK"
)
```

确认两项校验 OK 后，打开 `files/paint-prebuilt/` 的 CMake/SDL 图形工程并点击 Run。不要单独编译 paint.cpp。记录首次/再次 Run 时间、Files 的 Boot 和 Zlib；测试 PNG/PT3/IM1 保存打开和动画预览。作品独立存储于 `/sdcard/Download/paint/prebuilt-preview/`。参见 [独立预编译预览说明](experiments/prebuilt_paint/README.md)。

已有 v1 的用户只需更新 8 个文件（不重新下载二进制库）：

```sh
(
set -e
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-prebuilt"
for f in CMakeLists.txt hp1.hpp hp5.hpp hp6.cpp hp7.hpp hp7.cpp hp13.hpp hp15.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/prebuilt_paint/$f" -o "$f.tmp"
  if cmp -s "$f.tmp" "$f"; then rm "$f.tmp"; else mv "$f.tmp" "$f"; fi
done
sha256sum -c SHA256SUMS
echo "PAINT HEADER UPDATE OK"
)
```

先按默认 STDLIB 模式测试，再在 CMake 配置中传入 `-DPAINT_PCH_MODE=PROJECT` 测试扩展 PCH。若 Cxxdroid IDE 不支持传参，可在 CMakeLists.txt 的 `set_property(CACHE PAINT_PCH_MODE PROPERTY STRINGS STDLIB PROJECT)` 后增加一行 `set(PAINT_PCH_MODE "PROJECT")`；切回时删除该行并将缓存设回 STDLIB（或显式设置 STDLIB）。保留正式版和原预览的缓存及作品，只有同等干净构建条件下的首次计时可直接比较。正常更新触发的重编耗时单独记录。

### 1. 获取最新版 README

获取 README 仍可以保存到 Download；下方多文件项目将直接下载到 Cxxdroid 的 files/ 下，免去手动移动。此处从平时能看到 Download 的起始目录执行：

```sh
mkdir -p Download &&
curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/README.md" -o Download/README.md.tmp &&
mv Download/README.md.tmp Download/README.md
```

之后查看下载好的 README.md 即可了解最新版需要下载哪些文件。

### 2. 仓库目录和文件用途

main 是 GitHub 的分支名，src 等是该分支里的目录。

```text
paint (main)
├── README.md
├── src/                  # v0.6 正式版
│   ├── CMakeLists.txt
│   ├── paint.cpp
│   ├── hp1.hpp … hp9.hpp
│   └── hp2.cpp … hp12.cpp
├── legacy/
│   └── v0.5/              # 旧版单入口源码，亦供升级器使用
├── tools/
│   └── paint_upgrade.cpp
├── tests/
│   ├── core.cpp
│   ├── ui.cpp
│   ├── layers.cpp
│   ├── tiles.cpp
│   ├── selection.cpp
│   └── environment/       # 独立环境检测，不影响正式版
│       ├── README.md
│       ├── run_terminal.sh
│       ├── build_test/
│       ├── module_test/
│       └── gpu_test/
└── experiments/
    ├── multi_cpp/
    │   ├── main.cpp
    │   └── helper.cpp
    ├── cmake_paint/       # 架构预览版，独立 CMake 工程
    └── loading_paint/     # 后台任务、模块加载及动画预览
        ├── CMakeLists.txt
        ├── codec_module.cpp
        ├── paint.cpp、hp*.hpp、hp*.cpp
        ├── task_test.cpp
        └── README.md
```

| 目录 / 文件 | 作用 | 平板正常使用是否需要 |
| --- | --- | --- |
| README.md | 下载、更新、测试及操作手册 | 建议 |
| src/CMakeLists.txt、src/paint.cpp | 构建配置和正式入口 | 必须 |
| src/hp1.hpp 至 hp9.hpp、hp2.cpp 至 hp12.cpp | 独立模块及声明 | 必须，全部放在主文件旁边 |
| legacy/v0.5/ | 旧版归档及独立转换工具的头文件 | 仅回退或升级旧作品时需要 |
| tools/paint_upgrade.cpp | 独立的旧工程升级工具 | 仅升级旧作品时需要 |
| tests/ | 自动化功能回归测试 | 不需要 |
| tests/environment/ | 平板增量编译、动态模块、GPU 和有界性能检测 | 仅本次环境检测需要 |
| experiments/multi_cpp/ | 原来的 Cxxdroid 多文件协作测试 | 不需要 |
| experiments/cmake_paint/ | CMake 独立编译架构预览 | 仅测试预览版需要 |
| experiments/loading_paint/ | 后台任务、动态模块及动画预览 | 仅本次实验需要 |

### 3. 下载、更新与启动正式程序

v0.6 已采用 CMake 独立编译架构，需全部 22 个文件。先退出旧版，备份画作及自改源码；下载至原正式程序所在 files/paint/，不需手动移动，不要混用旧版头文件。

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint" &&
for f in CMakeLists.txt paint.cpp hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp hp9.hpp hp2.cpp hp3.cpp hp4.cpp hp5.cpp hp6.cpp hp7.cpp hp8.cpp hp9.cpp hp10.cpp hp11.cpp hp12.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/src/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```

确认所有 22 个文件齐全，没有 FAILED。打开 Cxxdroid 的 CMake/SDL 图形项目运行，不要只编译 paint.cpp；保留 IDE 的构建缓存。预览版目录 paint-cmake/ 可以保留，不作为正式版安装位置。

**画作存储目录**与源码分离：Android 正式版启动时自动创建 `/sdcard/Download/paint/`，即 `/storage/emulated/0/Download/paint/`。工程、图片、图片码、自动存档与收藏颜色均保存在此处。若无法写入，将显示 Download/paint unavailable 或 Save failed，不会自动改存到源码目录。Files 面板显示目标目录。

旧版 v0.5 的画作可能位于 Download/ 根目录或旧 SDL 偏好目录，架构预览版则存在单独的 Paint-CMake-preview 偏好目录。原文件不会删除或自动移动；如需使用，请复制重要 PT3 画作到 Download/paint/ 的空闲槽（例如 Paint-3.paint），无需格式升级。收藏颜色文件同名时先备份；不要覆盖已有画作。旧版源码可从 legacy/v0.5/ 获取并在独立目录运行。

### 4. 旧画作升级（按需执行）

当前 Paint 只加载 PT3 工程和 IM1 图片码。有 PT1 或 PT2 工程时，使用独立转换工具。

2027-01-01 转换工具链接修复：此前平板出现 SDL_LoadObject、SDL_LoadFunction 的 undefined reference 报错。现已取消转换工具对 SDL 的依赖，直接加载系统 zlib。如果已下载 v0.5 的转换工具，只需在转换工具项目内更新 paint_upgrade.cpp、hp5.hpp、hp6.hpp。v0.6 未改变 PT3，已可用的转换工具无需重新下载。其头文件仍使用旧版 header-only 实现，现已归档至 legacy/v0.5/，不要与 v0.6 模块头文件混用。

已按此路径安装转换工具的用户可在终端直接运行（若之前的转换工具位于其他子目录，先确认其实际路径）：

```sh
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint_upgrade" &&
curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tools/paint_upgrade.cpp" -o paint_upgrade.cpp.tmp &&
mv paint_upgrade.cpp.tmp paint_upgrade.cpp &&
for f in hp5.hpp hp6.hpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/legacy/v0.5/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || break
done
```

首次安装转换工具直接完整下载到独立子目录：

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint_upgrade" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint_upgrade" &&
curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tools/paint_upgrade.cpp" -o paint_upgrade.cpp &&
for f in hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/legacy/v0.5/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || break
done
```

- 转换工具和这 8 个头文件已在独立的 paint_upgrade/ 项目内，同一层级；打开 paint_upgrade.cpp 运行。
- 如果此时出现 dlopen、dlsym 的 undefined reference，给转换工具增加链接参数 -ldl，再重新编译。无需链接 SDL2。
- 按提示输入旧 .paint 文件或其所在文件夹的路径。工具通过文件内部标识识别版本，支持批量升级并保留原件。
- 输出文件为 原名.pt3.paint。将成功转换的副本放进 Paint 的 Files 面板显示的目录，改名为未占用的 Paint-N.paint（N 为 1 至 99），选择对应槽位打开。
- 原有图层保留为位图。新建 Stroke layer 后绘制的新笔画具备独立编辑能力。

| 文件 / 内部标识 | 保存内容 |
| --- | --- |
| .paint / PT1 | 旧版单层位图工程 |
| .paint / PT2 | 旧版多图层位图工程 |
| .paint / PT3 | 当前多图层工程，包括独立笔画 |
| .txt / IM1 | 图片分享码，用于恢复合成图片 |
| .png、.bmp | 普通图片 |
| Paint-auto.paint | 自动保存的工程 |
| Paint-colors.txt | 收藏颜色 |

PT1、PT2、PT3 是文件内部版本标识，工程文件统一使用 .paint 后缀。画作与设置保存在 Files 面板显示的实际目录，与源码目录分开管理。

### 5. 平板功能测试（v0.6）

建议使用新的空白画布和空闲的保存槽进行测试，以免覆盖已有作品。

| 测试项目 | 操作步骤 | 预期结果 |
| --- | --- | --- |
| 启动与绘画 | 运行 CMake/SDL 图形项目，使用 Pen、Eraser、Fill、Pick | 正常启动、绘画、擦除、填充及取色 |
| 缩放与图形 | 双指缩放、平移；拖动较大的 Line、Rect、Oval | 画布正常缩放移动，拖动时流畅显示预览 |
| 撤回性能 | 绘制短笔画、长对角线，再反复 Undo / Redo | 图像正确恢复，短笔画刷新无明显延迟为目标 |
| 调色与笔刷 | 试用 HSV / RGB 和 Brush 的 Round、Soft、Pencil、Marker | 颜色、半径及不透明度设置生效 |
| 图层 | 新增普通层，测试隐藏、锁定、顺序、透明度 | 各图层独立显示与编辑 |
| 完整笔画选择 | Layers → + Stroke layer，画两条交叉线；Select → Rectangle，在 Touch 模式下框住一条线的露出部分 | 选中整条笔画；再次打开 Select → Move 后拖动，另一条线保持完整 |
| 选区与变换 | 测试 Rectangle、Ellipse、Lasso、Rotate、Flip、Scale、Copy、Cut、Paste、Delete，并撤销、重做 | 像素图层仅编辑区域内像素，笔画图层编辑完整笔画 |
| 工程与图片码 | 保存到空槽后重新打开 PT3 工程，再生成 IM1 图片码并恢复 | 工程保留图层与笔画，图片码还原合成图 |
| 旧工程升级（如有） | 用独立工具升级 PT1 / PT2，再打开 PT3 副本 | 原始文件仍在，旧画作及图层信息正确保留 |

正式版保留已验证的 CMake 架构预览及 v0.5 的 PT3 格式；桌面已重新编译和执行五项回归测试。请在平板确认正式版的新 Download/paint 目录可写；Cxxdroid IDE 缓存行为仍未确认。若遇到问题，记录功能、操作步骤、报错或卡顿表现即可。桌面开发者测试命令仍见文末。

### 6. 平板环境检测（独立套件 v1，暂不影响正式版）

环境检测现已独立加入 `tests/environment/`。直接下载全部 10 个文件到 Cxxdroid 应用目录中的独立套件：

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-environment" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-environment" &&
mkdir -p build_test module_test gpu_test &&
for f in README.md run_terminal.sh build_test/CMakeLists.txt build_test/main.cpp build_test/helper.cpp module_test/CMakeLists.txt module_test/probe.cpp module_test/module_test.cpp gpu_test/CMakeLists.txt gpu_test/gpu_test.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tests/environment/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```

- 确认下载完整，执行 `sh run_terminal.sh`，生成终端构建、动态模块及 CPU 合成报告。
- 按 [完整环境检测指南](tests/environment/README.md) 在独立的 paint-environment/build_test/、paint-environment/gpu_test/ 中尝试 IDE 测试。已搬到 paint-env-build/、paint-env-gpu/ 的用户可继续使用原有副本，无需重复下载。检测 IDE 缓存、GLES、FBO、纹理上传和图层混合；IDE 对 CMake 项目的支持仍待实测。
- 回传 Paint-env-terminal-*.txt、Paint-env-gpu.txt（或 Pastebin 链接），附 IDE 三次构建的日志或截图；如果工具不在 PATH 或执行权限受限，记录原始报错即可，不修改系统安全设置。
- 已在 Linux 桌面跑通增量构建、动态模块重开、CPU 合成；GPU 在 Mesa 软件渲染中验证通过。**2027-01-01 平板实测：终端增量编译、并行构建、自定义 `.so` 两轮加载调用、CPU 合成及 GPU 检测均已通过。** Adreno 610 实际支持 OpenGL ES 3.2，最大纹理尺寸查询为 16384（不代表产品画布可分配该尺寸）。IDE 多文件程序已运行通过，但 IDE 是否保留编译缓存仍未确认；终端加载共享库不代表 IDE 图形进程已验证。已完成的终端/GPU 检测无需重复。第三次 IDE 运行也通过，但日志缺少编译信息；不再阻塞开发，改用已验证的终端增量构建作为后备。详见检测指南。环境检测本身独立于正式源码，不需要覆盖已有项目。

### 7. CMake 架构与增量构建

CMake 架构预览现已提升为 v0.6 正式版，源码在 src/。历史预览仍在 [experiments/cmake_paint/](experiments/cmake_paint/README.md)，旧单入口正式版在 legacy/v0.5/。本次没有引入 GLES 渲染、动态模块和加载动画，仍保留原绘画功能与 PT3 格式。

若需从终端验证正式版的 CMake 构建与独立缓存，使用 Cxxdroid 已验证的私有临时目录（仅构建，不直接执行特殊 GUI 共享对象）：

```sh
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint" &&
test -n "$TMPDIR" &&
cmake -S . -B "$TMPDIR/paint-build" -DCMAKE_BUILD_TYPE=Release &&
cmake --build "$TMPDIR/paint-build" --parallel 2 --verbose
```

随后重复最后一行即可增量构建。不要删除缓存；IDE 和终端缓存可能不同。高频像素操作与模板继续保留内联。SDL2_ttf 由 CMake 检测，缺失时用内置字形。

### 8. 动态加载与动画预览 2（独立实验）

基于 v0.6/PT3。六重交织路径定稿完整移植为 A+B（同步绘制、呼吸）和 A+C（同步绘制、65% 银色基线、六束固定闭环同步流光）。后台手动 PNG/PT3、图片码相关任务仍可选 CRC32 按需共享模块；无法加载则回退；不人为延长加载。正式 src/ 不变，预览程序和数据分别在 files/paint-loading/、Download/paint/loading-preview/。

首次完整下载 29 个构建文件：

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

如果上一版预览 1 已经能运行，**只更新以下 10 个文件（含新增 hp16.hpp、hp16.cpp）**：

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

进入 Code → Animation Preview → A+C，等待绘制结束后再观察两个循环。底部如果显示 `SDL span fallback + cached C`，则说明优化路径正在使用；右侧/末尾 FPS 是实际预览帧率（首次进入或切换后需约一秒统计），不要只看初始缓存的一帧。日志 PAINT_FLOW_CACHE 记录一次性准备耗时。桌面同画面、180 帧暖机后的渲染+Present（不含 UI、读回）：软件回退约 16.51 → 3.28 ms/帧，Mesa 软件 GL 的 SDL opengles2 回退约 66.20 → 10.76 ms/帧；约 5～6 倍改善，**不是平板实测 FPS**。请实际复测流畅度、抗锯齿与 FPS；不需要重下其他文件或重跑其他环境检测。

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

使用 CMake/SDL 图形项目方式运行。Code → Animation Preview 可以选择 A+B/A+C、重播、关闭并切换强制 Fallback；不涉及真实磁盘任务。底部显示实际 SDL 后端（SDL mesh / opengles2 / accelerated 或 SDL span fallback 等）。新动画的几何、同步、画布隔离、桌面 GLES 同后端 readback、动态模块与五项原回归通过；**平板实际后端及动画观感待测试**。不会覆盖正式版画作。完整步骤见 [加载预览测试指南](experiments/loading_paint/README.md)。

### 9. 预编译模块复用实验（独立终端测试）

验证在同一设备先构建 .a / .so 后，全新的工程仅编译主程序即可链接静态库并按需打开动态库，更新主程序时复用两份库。独立测试不修改正式版、加载预览或任何画作。

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-prebuilt-test" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-prebuilt-test" &&
for f in README.md CMakeLists.txt module.cpp host.cpp run.sh; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tests/prebuilt_reuse/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```

确认无 FAILED 后，在同一目录执行 `sh run.sh`。测试自动创建隔离目录、比较完整构建与预编译复用构建，并验证动态加载及缺库回退。回传 REPORT_COPY / REPORT_PATH 的报告或 Pastebin 编号；最后应显示 PREBUILT_REUSE PASS 和 RESULT_EXIT=0。详情见 [预编译复用测试指南](tests/prebuilt_reuse/README.md)。桌面 GNU C++17 直接编译实验已通过，平板 CMake 及跨设备 Android 预编译兼容性仍待验证。

### 10. 跨设备 Android ARM64 预编译库（独立终端测试）

第 9 项同设备预编译复用已获平板验证，完整构建约 2s，复用构建约 1s（整秒计时，仅小样例）。本项从开发端直接提供以 Clang/LLD 19.1.7 交叉编译的 aarch64-linux-android21 .a/.so（自有无运行库依赖 C ABI）。平板只构建 host.cpp，不下载或重新编译 module.c。该实验不代表完整 C++ / NDK 库兼容。

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cross-test" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cross-test" &&
for f in README.md CMakeLists.txt host.cpp run.sh SHA256SUMS libpaint_reuse.a libpaint_reuse.so; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tests/prebuilt_cross/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```

确认无 FAILED 后在同目录执行 `sh run.sh`。回传 REPORT_COPY / REPORT_PATH 中的报告或 Pastebin 编号。成功结果 CROSS_PREBUILT PASS / RESULT_EXIT=0。详情见 [跨设备预编译测试指南](tests/prebuilt_cross/README.md)。不影响正式版或动画预览。

### 11. 跨设备 C++17 预编译库（独立终端测试）

第 10 项外部无运行库依赖模块已通过平板实测（CROSS_PREBUILT PASS）。本项采用官方 NDK r21e Clang/LLD 9.0.9 生成 Android ARM64/API21 C++17 模块，内部使用 vector、string、排序、异常捕获和动态内存。静态归档使用平板 C++ 运行库链接；共享库内使用私有 NDK C++ 运行库，两条路径独立测试，ABI 只传基本类型及调用方缓冲区。

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cpp-test" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cpp-test" &&
for f in README.md CMakeLists.txt host.cpp run.sh SHA256SUMS libpaint_cpp.a libpaint_cpp.so; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/tests/prebuilt_cpp/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```

确认无 FAILED 后执行 `sh run.sh`。不要下载 module.cpp；平板只编译 host.cpp。回传 REPORT_COPY / REPORT_PATH 的报告或 Pastebin 编号；STATIC_RESULT PASS、DYNAMIC_RESULT PASS 和 CPP_PREBUILT PASS / RESULT_EXIT=0 为成功。静态路径出错仍继续动态测试。详情见 [C++17 预编译测试指南](tests/prebuilt_cpp/README.md)。开发端原生同源码回归通过，Android ARM64 库已编译并静态核验，平板执行仍待验证。

后文保留详细功能说明及原 Download 手动迁移方法；日常下载请优先使用本快速指南中的 files/ 直达命令。

---

## 下载和启动

请优先使用快速指南第 3 节中的 files/paint 直达下载命令。若设备无法直接写入 Cxxdroid 应用 files/ 目录，可先下载全部 22 个文件至其他独立临时目录，再复制到项目目录。CMake 项目包含所有实现文件，不能只编译主 cpp。更新前退出程序并备份画作与自改源码。

## 绘画

- 默认 1920 × 1080。New 有三个预设，可旋转和以 64 像素为步长调整，最长边 2560，总量上限 3686400 像素。
- Pen 画笔，Eraser 擦除当前层并露出下层，Fill 连通填充，Pick 取色，Line 直线，Rect 矩形，Oval 椭圆，Move 拖动画布。单指绘画。两指在画布内捏合缩放，双指平移；正在绘制的笔画会在第二根手指按下时取消，松开全部手指后可继续画画。顶部减号、加号调节缩放，Fit 重置视图。百分比相对适配视图计算。直线、矩形和椭圆在拖动时只显示轻量轮廓预览（粗细和透明度以松手后的实际图形为准），松手时一次性绘制到画布并记录撤销。
- 右上角显示当前颜色和十六进制色值。在彩条上左右滑动选色相，在渐变区向右增加饱和度、向上增加亮度。纯黑或纯白时先在渐变区右上方选一个点，再拖动彩条。
- 点 RGB 切换到三通道滑条，每个通道可用加减键微调 1。点 HSV 返回。Radius 调半径（0 为单像素笔），Opacity 调不透明度。Dark / Light 切换主题。
- Base 保留原有 12 色。Recent 显示本次运行最近绘制过的 12 种颜色，自动去重。Saved 页面点 + Save color 收藏当前颜色，选中后点 Remove color 取消收藏，最多 12 个。收藏自动写入 Files 所示目录的 Paint-colors.txt，独立于画作，更新时请保留。
- Undo 和 Redo 共用约 24 MiB 的历史预算，最多 100 步。按 32 × 32 方块记录。绘制、撤销和重做只重新合成并上传变化的方块，大面积修改时自动退回整幅刷新。这个预算不含应用其他内存。

## 笔刷和选区

- Brush 提供 Round、Soft、Pencil 和 Marker。Pencil 和 Marker 是半径及透明度预设，Soft 使用柔边。面板中的 Radius 和 Opacity 可继续微调。
- Layers → + Stroke layer 添加笔画图层。画笔、直线、矩形和椭圆会记录为独立笔画。填充和橡皮擦用于像素图层。
- Select 可选 Rectangle、Ellipse 或 Lasso。像素图层选中范围内的像素。笔画图层选中整条笔画。Touch 选中框碰到的笔画，Inside 要求可见画布范围内的笔画像素全部进入选区，轻点可选取触及的最上方笔画。
- 选好后再次点 Select，可进行移动、顺时针旋转 90 度、水平或垂直翻转、放大或缩小、复制、剪切、粘贴和删除。Move 要再次在画布上拖动。笔画选区还可用 Apply brush 套用当前颜色、笔尖、半径和不透明度。跨类型粘贴需要先切换到相同类型的图层。
- 像素变换超出画布的内容会裁剪。笔画图层每层最多 2048 条笔画，另有限制点数和重绘工作量；笔画变换会重绘当前层的笔画。

## 图层

- 点左上角 Layers 打开面板，点行名选择图层，最上面一行在最前面。On / Off 控制可见性，Free / Locked 控制像素编辑。挑色取自可见合成结果（透明处用白底），填充只处理当前层。
- 新建画布自带白色 Paper。点 + Layer 增加透明层，关闭 Paper 即可看到透明棋盘格。Duplicate 复制当前层，Up / Down 调序，Rename 改名（最多 48 个 UTF-8 字节，字符显示取决于字体）。透明度按 5% 调节。
- Merge down 将当前层与下一层合并，两层都需要可见且未锁定。合并后的图层为位图。删除和合并会先确认，执行后清除绘画历史。撤销针对笔画，不撤销图层管理操作。
- 本版按完整像素数组分配图层，按 48 MiB 像素预算最多 8 层，1080p 最多 6 层，2560 × 1440 最多 3 层，包含 Paper。撤销、显示、导入和压缩还会占用额外内存。

## 保存与分享

Files 显示实际目录。Android v0.6 固定使用 /sdcard/Download/paint/，启动自动创建；写入失败则提示错误，不改存到源码目录。其他平台使用 SDL 偏好目录（无法取得时使用当前目录）。用 + 和 - 选 1 至 99 号槽。例如第 1 槽使用 Paint-1.paint、Paint-1.png、Paint-1.bmp。导入外部图片时放到显示的目录并按槽位命名。不要覆盖已有作品。

- Save Project 保存工程。Open Project 读取。PT3 保存像素图层、可编辑笔画、图层属性、选中层及笔刷设置，不含撤销历史。空闲约五秒尝试写入一份 Paint-auto.paint，启动时若存在可点 Recover autosave。新绘画可能替换自动存档，请手动保存重要作品。
- Save PNG / Open PNG 支持 8 位非隔行 RGB、RGBA，保留透明度，导出只合成可见图层。BMP 导出使用白底。BMP 适用于常规正高度位图。
- Code 菜单的 Copy image 和 Copy project 分别生成 IM1 和 PT3 文本，可用 Paste code from clipboard 恢复。超过 400000 字符时改用 Save image code 和 Open image code（Paint-1.txt 等），工程码则直接分享 .paint 文件。两者使用 PNG、CRC32 和无填充 Base64。只打开可信来源的文件。
- 自动保存和编码为同步操作，复杂画作可能短暂停顿。新存储目录需在平板确认可写。暂无压感。

## 旧工程与独立转换程序

Paint 0.6 读取 PT3 工程和 IM1 图片码。从 PT1 或 PT2 升级请运行独立工具 tools/paint_upgrade.cpp，它根据文件内的 PT1、PT2、PT3 标识自动识别版本。旧图层作为位图迁移，保留画布尺寸、像素、图层顺序、透明度及锁定状态。

在平板上将工具源码与 legacy/v0.5/ 中的 hp1.hpp 至 hp8.hpp 放在单独的工具项目里，打开 paint_upgrade.cpp 运行，输入旧文件或文件夹路径。文件夹只转换当前目录的 .paint 文件。工具需要系统 zlib 和 POSIX 动态加载支持，无需 SDL。也可在 Linux 桌面运行：

```sh
g++ -std=c++17 -O2 tools/paint_upgrade.cpp -ldl -o paint_upgrade
./paint_upgrade /path/to/old.paint
```

输出 old.pt3.paint。工具读回并逐层校验，保留原文件，跳过已是 PT3 的工程。要在 Paint 中打开副本，请将它放进 Files 显示的目录，使用空闲的 Paint-N.paint（N 为 1 至 99）。

## 桌面测试

安装 SDL2 和 SDL2_ttf 开发包，仓库根目录执行以下命令。测试会在临时目录创建文件。

```sh
work=$(mktemp -d)
for f in src/hp*.cpp; do
  g++ -std=c++17 -O2 -DPAINT_TTF=1 $(pkg-config --cflags sdl2 SDL2_ttf) -c "$f" -o "$work/$(basename "$f").o" || exit 1
done
for t in core ui layers tiles selection; do
  g++ -std=c++17 -O2 -DPAINT_TTF=1 tests/$t.cpp "$work"/*.o $(pkg-config --cflags --libs sdl2 SDL2_ttf) -o "$work/$t" || exit 1
  (cd "$work" && SDL_VIDEODRIVER=dummy "./$t") || exit 1
done
```
