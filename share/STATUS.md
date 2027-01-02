# 当前状态

更新：2027-01-02。建立共享区时的源码基线：`2b5cc5bab003219da5d0efc16a97a311827e09d9`（main，MiniMax 头文件精简和可选项目 PCH 集成）。之后以实际 HEAD 为准。

| 线路 | 状态 |
|---|---|
| 正式版 src/ | v0.6，CMake 独立编译，PT3；用户正式作品路径保持不变 |
| experiments/cmake_paint/ | 早期独立编译实验，供历史参考 |
| experiments/loading_paint/ | 独立加载与动画预览；动画定稿、标准库 PCH、zlib 延迟加载 |
| experiments/prebuilt_paint/ | 最新预编译独立预览 v1.1，当前优先测试；不影响正式版或旧预览 |
| tests/ | 桌面回归、Android 环境与预编译复用探针；按需使用 |

## 最近已实现
- `0f702f42`：流光软件回退改为有界流式纹理，真机约 47–49 fps。
- `2e12d4e2`：可选标准库 PCH，独立翻译单元不变。
- `9116d9dc`：延迟加载 zlib、直接上传不透明画布、Files 面板 Boot/Zlib 诊断。
- `d8cee3d6` → `898baf6e`：同机预编译复用、ARM64 C ABI/C++17 跨设备预编译探针。
- `8cf902af`：ARM64 预编译图形预览 v1，静态核心库 + 动态 CRC 模块。
- `2b5cc5ba`：v1.1 集成 MiniMax 改动，缩小共享头依赖，默认 STDLIB PCH，可选 PROJECT PCH；现成库和校验值不变。

## 证据与待确认
- 加载预览阶段用户反馈首次 Run 约 10s、第二次 2–3s、Boot 约 100ms，保存前 Zlib Not loaded、保存后 Ready（具体提交及干净缓存条件未确认）。
- 预编译 v1 真机：首次 Run 体感 25–30s、再次不足 1s、Boot 约 130ms；保存与延迟加载正常（仓库实验 README）。不能将两个阶段的非等条件计时直接当作速度对照。
- v1.1 Windows 编译对象与部分兼容性检查通过；完整 Windows 链接/运行未完成，平板对照待测。详见 [TESTS](TESTS.md)。
- 独立预编译图形预览可用不等于正式版已升级。不自动替换正式版。
- 未确认：v1.1 STDLIB/PROJECT 的真实冷构建表现、缓存/内存/PCH 文件代价，以及旧触控与大型图元问题在当前版本是否复现。

下一步从 v1.1 验证与定位首次 Run 耗时开始，而非再次从零研究 PCH、动态模块或动画。
