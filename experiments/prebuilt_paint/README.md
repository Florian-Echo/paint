# Paint 预编译独立预览 1（Android ARM64 / C++17）

基于 main 提交 898baf6 的 loading_paint。正式 v0.6 与既有动画预览都不修改，独立作品目录 /sdcard/Download/paint/prebuilt-preview/。动画路径/参数/渲染器原样保留。

## 下载安装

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

等待两项哈希 OK 和 PAINT PREBUILT DOWNLOAD OK。打开 files/paint-prebuilt 内的 **CMake/SDL 图形工程**，运行 CMakeLists.txt 对应目标 PaintPrebuiltPreview，而非单独编译 paint.cpp。无需下载模块源码 hp5.cpp、hp8.cpp、hp16.cpp、codec_module.cpp；CMake 导入现成产物，不会编译它们。保留构建缓存。PCH 缓存机制与旧预览相同。

## 真机测试

1. 第一次点击 Run 到画布出现的秒数，再次 Run 的秒数。记录 Files 面板 Boot 毫秒和 Zlib 状态。
2. 画一笔，保存 PNG、打开 PNG；保存 PT3、重新打开；复制/导入 IM1 图片码（使用小画布）。确认画作一致、第一次压缩任务后 Zlib Ready。
3. Code → Animation Preview 简单确认 A+B / A+C 仍可显示（不重做动画方案或帧率基准）。若报错直接回传日志，尤其链接 undefined reference、cannot load library 或保存错误。CRC 动态库加载失败时已有内置 CRC 回退；它不是 PNG/PT3/IM1 全部功能的动态库。
4. 不清理正式版缓存或删除作品。首次构建与旧预览的对比仅在相同设备、同等空缓存条件下有意义。

## 模块分工

- libpaint_core.a：hp5.cpp（PNG/IM1、延迟加载 zlib）、hp8.cpp（PT3 工程编解码）、hp16.cpp（定稿动画几何与时间计算）。静态链接，C++ 对象由主进程运行库管理；不是运行时按需装载的 .so。hp5.hpp 将原内联 Zlib 构造函数移至实现文件，使 SDL/非 SDL 构建的类定义一致；预编译实现使用 Android dlopen/dlsym 访问 zlib，不在程序启动时加载。
- libpaint_codec.so：现有 CRC C ABI 模块预编译，运行时按任务打开/关闭；CMake 在配置时拷贝到构建目录，不从用户画作目录加载。载入失败仍有原有内置 CRC 回退。
- hp15.cpp（SDL 绘制）仍由平板编译；没有改六束光同步路径、65%亮度或缓存实现。剩余主程序独立翻译单元仍需编译。
- 工具链：Android NDK r21e / Clang 9.0.9，aarch64-linux-android21，C++17，-O2。静态库由宿主链接其自身 C++ 运行库；动态库私有静态链接运行库。许可参考 ../../tests/prebuilt_cpp/notices/。
- 开发端实际 ARM64 两个库已生成、ELF/归档已检查，实际 ARM64 归档链接测试成功。同源码 Linux 原生静态库集成测试验证了 PNG/IM1/PT3 往返、错误校验、动画几何与延迟压缩。尚未在平板 SDL 图形工程中验证或测量首次编译时间。

## 开发者重建（不在平板执行）

```sh
NDK_TOOLCHAIN=/path/to/android-ndk-r21e/toolchains/llvm/prebuilt/linux-x86_64 sh build_prebuilt.sh
```

若使用 SDL 桌面宿主或需要源码对照构建，下载本目录所有源码，以 `-DPAINT_USE_PREBUILT=OFF` 构建；原动画预览未改变。ARM64 模式下不使用这个选项。模块源码或其 ABI 相关头文件更新时，必须同步重新构建并更新 SHA256SUMS。

