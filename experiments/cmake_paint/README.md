# Paint CMake 架构预览 1（v0.5 / PT3）

这是独立的编译架构实验，不替换 src/ 中的稳定版。画布、笔刷、调色、图层、选区、撤销和 PT3/IM1 格式沿用 v0.5。尚未引入 GLES 或自定义动态模块；同步保存行为没有改变。高频像素操作和模板保留内联。字体由 CMake 检测 SDL2_ttf；未找到可链接库时用内置字形。

## 下载（Cxxdroid 终端）

```sh
mkdir -p "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cmake" &&
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cmake" &&
for f in CMakeLists.txt paint.cpp hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp hp9.hpp hp2.cpp hp3.cpp hp4.cpp hp5.cpp hp6.cpp hp7.cpp hp8.cpp hp9.cpp hp10.cpp hp11.cpp hp12.cpp; do
  curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/experiments/cmake_paint/$f" -o "$f.tmp" &&
  mv "$f.tmp" "$f" || { echo "FAILED: $f"; break; }
done
```

22 个文件必须全部下载成功，放在同一层。不要下载到旧 paint/ 目录；不要将 .cpp 当头文件 include。README 单文件无需放入工程。

## IDE 图形运行

1. 打开 files/paint-cmake/ 的 CMake 项目，按已通过的 OpenGL ES 示例使用 CMake/SDL 图形项目入口构建运行，而非普通单文件编译。
2. 出现 Paint - CMake Preview 窗口后，验证画笔、Undo/Redo、图层、选区、调色、放大缩小以及新建/保存/打开 PT3 测试画作。
3. 预览版使用独立的 SDL 偏好目录 Paint-CMake-preview（Files 菜单显示实际路径），不再自动使用稳定版 /sdcard/Download/ 中的自动存档、收藏颜色及保存槽。仅使用测试图；若要试旧画作，手动复制一份 PT3 到预览目录的空闲槽。原稳定版和升级器无需重新下载。
4. 不修改源码再次构建，查看是否省去编译动作。仅修改 hp11.cpp 末尾注释后再构建，若缓存保留，应只重新编译该文件及链接。若 IDE 无法显示日志，不需要重复已通过的环境检测。

## 终端增量构建（只验证编译与链接）

Cxxdroid 终端使用已验证的私有临时目录，保留 build 子目录：
```sh
cd "/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/paint-cmake" &&
test -n "$TMPDIR" &&
cmake -S . -B "$TMPDIR/paint-cmake-build" -DCMAKE_BUILD_TYPE=Release &&
cmake --build "$TMPDIR/paint-cmake-build" --parallel 2 --verbose
```
之后单独重复最后一行即可增量构建。先限制为 2 个并行任务，以照顾 4GB RAM。如果链接失败或终端不能构建 SDL 图形目标，提供报错；IDE 仍按其图形运行方式尝试。不要直接执行 Cxxdroid 特殊链接产生的共享对象；IDE 与终端缓存可能不同，不保证 IDE 会复用终端的目标文件。

## 文件分工
- hp1.hpp：共用类型及基本约束。
- hp2.cpp/hpp：画布、图层、局部刷新；高频像素操作留在头文件。
- hp3.cpp/hpp：画笔、形状、填充及笔画重绘（模板留在头文件）。
- hp4.cpp/hpp：历史记录与撤销。
- hp5.cpp/hpp、hp6.cpp/hpp：图片编码、zlib、文件与 BMP。
- hp8.cpp/hpp：PT3 序列化。
- hp9.cpp/hpp：选区算法。
- hp7.hpp：App 状态与函数声明；hp7.cpp：初始化、画布界面、主菜单与通用绘制。
- hp10.cpp：选区、笔画和图层操作；hp11.cpp：调色及按钮；hp12.cpp：输入。
- paint.cpp：入口与事件循环。
- CMakeLists.txt：明确的 12 个编译单元，支持可选 SDL2_ttf，默认 Release，建议并行度 2。

## 验证状态
桌面使用 GNU C++17、SDL 2.0.10 官方头文件及本机 SDL2 运行库进行逐文件编译、链接；原 core、layers、selection、tiles、ui 五项回归测试重新针对本预览版编译并全部通过（不含 SDL_ttf）。使用独立 Make 依赖构建验证无修改时无编译动作、只修改 hp11.cpp 后仅重编该文件并链接。本环境没有 CMake 可执行文件，CMake 配置及 Cxxdroid SDL 特殊链接尚需平板实际验证。未承诺编译时间、IDE 缓存复用或 GPU 性能提升。
