# 架构与工作边界

## 仓库
- `src/`：正式 v0.6 CMake 图形工程（22 个安装文件，以根 README 清单为准），入口 paint.cpp。
- `legacy/`：旧实现；`tools/`：转换等辅助工具。
- `experiments/loading_paint/`：独立预览，模块拆分、异步编解码、动画与启动试验；不是正式安装包。
- `experiments/prebuilt_paint/`：最新实验，参考本目录 README 和 CMakeLists.txt 确认安装、构建、链接模式。
- `tests/environment/`、`tests/prebuilt_reuse/`、`tests/prebuilt_cross/`、`tests/prebuilt_cpp/`：各自验证不同环境/ABI 能力，不能互相替代。
- `share/`：协作知识，不作为编译输入。

## v1.1 预编译模块
| 组成 | 职责 |
|---|---|
| libpaint_core.a | hp5.cpp（PNG/IM1、zlib 延迟加载）、hp8.cpp（PT3）、hp16.cpp（定稿动画几何与时间） |
| libpaint_codec.so | CRC C ABI 独立模块，按任务 dlopen/dlsym/dlclose，加载失败使用内置 CRC |
| hp15.cpp | SDL 动画绘制，仍由平板编译 |
| 其他 cpp | 独立翻译单元，由宿主构建；不要无依据合并成 unity build |

静态库在链接阶段使用，不是运行时按需装载。CRC 动态库不是全部图像编解码。zlib 在第一次实际需要压缩/解压时加载，复用至退出。

预编译工具链 NDK r21e / Clang 9.0.9 / aarch64-linux-android21 / C++17 / -O2。静态库使用宿主 C++ 运行库，动态库私有静态链接运行库。接口/布局等 ABI 相关头文件或模块实现更新时，必须按 build_prebuilt.sh 重建受影响产物并更新 SHA256SUMS；不要仅手改校验文件。使用源码回退 `PAINT_USE_PREBUILT=OFF` 做桌面对照。v1.1 默认 `PAINT_PCH_MODE=STDLIB`，可选 PROJECT 或 `PAINT_ENABLE_PCH=OFF`；项目头 PCH 可能增加内存和增量重编成本。

## 存储隔离
Cxxdroid 源码根：`/storage/emulated/0/Android/data/ru.iiec.cxxdroid/files/`。
| 线路 | 源码子目录 | Android 作品目录 |
|---|---|---|
| 正式 | paint | /sdcard/Download/paint/ |
| 加载预览 | paint-loading | /sdcard/Download/paint/loading-preview/ |
| 预编译预览 | paint-prebuilt | /sdcard/Download/paint/prebuilt-preview/ |

PT3 保存图层像素、可编辑笔画、图层属性、当前层、笔刷设置，不包含撤销历史。另有 PNG/BMP 及 IM1 图片码。正式版自动存档可能替换旧自动存档，重要作品应手动保存。源码更新用临时文件+cmp，仅在内容改变时替换，尽可能保留构建缓存；禁止误覆盖作品。

更多细节：[正式说明](../README.md)、[加载预览](../experiments/loading_paint/README.md)、[预编译预览](../experiments/prebuilt_paint/README.md)。
