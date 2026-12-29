# Paint 0.4.1 · Cxxdroid 平板试用版

C++17，SDL2，离线多图层绘画。SDL_ttf 可选，无法读取字体时使用内置小字。PNG、工程与分享码在运行时加载系统 zlib。若提示 No zlib，仍可使用 BMP。无需安装独立 APK。

## 下载和启动

从平时能看到 Download 的终端起始目录运行。更新前请备份自己改动的源码。

```sh
mkdir -p Download/paint && cd Download/paint && for f in paint.cpp hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp; do curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/src/$f" -o "$f" || break; done
```

确认 9 个文件齐全，放在已验证可用的 Cxxdroid 项目目录的同一层。只打开 paint.cpp 编译运行。建议横屏。无需下载 experiments 或 tests。

从 0.4 升级至 0.4.1 仅需替换 paint.cpp、hp2.hpp、hp7.hpp；更早版本请完整更新 src 中的 9 个文件。务必关闭运行中的程序再替换，已有画作文件保持不变。

## 绘画

- 默认 1920 × 1080。New 有三个预设，可旋转和以 64 像素为步长调整，最长边 2560，总量上限 3686400 像素。
- Pen 画笔，Eraser 擦除当前层并露出下层，Fill 连通填充，Pick 取色，Line 直线，Rect 矩形，Oval 椭圆，Move 拖动画布。单指绘画。两指在画布内捏合缩放，双指平移；正在绘制的笔画会在第二根手指按下时取消，松开全部手指后可继续画画。顶部减号、加号调节缩放，Fit 重置视图。百分比相对适配视图计算。直线、矩形和椭圆在拖动时只显示轻量轮廓预览（粗细和透明度以松手后的实际图形为准），松手时一次性绘制到画布并记录撤销。
- 右上角显示当前颜色和十六进制色值。在彩条上左右滑动选色相，在渐变区向右增加饱和度、向上增加亮度。纯黑或纯白时先在渐变区右上方选一个点，再拖动彩条。
- 点 RGB 切换到三通道滑条，每个通道可用加减键微调 1。点 HSV 返回。Radius 调半径（0 为单像素笔），Opacity 调不透明度。Dark / Light 切换主题。
- Base 保留原有 12 色。Recent 显示本次运行最近绘制过的 12 种颜色，自动去重。Saved 页面点 + Save color 收藏当前颜色，选中后点 Remove color 取消收藏，最多 12 个。收藏自动写入 Files 所示目录的 Paint-colors.txt，独立于画作，更新时请保留。
- Undo 和 Redo 共用约 24 MiB 的历史像素预算，最多 100 步。按 32 × 32 方块记录。0.4.1 绘制、撤销和重做只重新合成并上传变化的方块，大面积修改时自动退回整幅刷新。这个预算不含应用其他内存。

## 图层

- 点左上角 Layers 打开面板，点行名选择图层，最上面一行在最前面。On / Off 控制可见性，Free / Locked 控制像素编辑。挑色取自可见合成结果（透明处用白底），填充只处理当前层。
- 新建画布自带白色 Paper。点 + Layer 增加透明层，关闭 Paper 即可看到透明棋盘格。Duplicate 复制当前层，Up / Down 调序，Rename 改名（最多 48 个 UTF-8 字节，字符显示取决于字体）。透明度按 5% 调节。
- Merge down 将当前层与下一层合并，两层都需要可见且未锁定。删除和合并会先确认，执行后清除绘画历史。撤销针对笔画，不撤销图层管理操作。
- 本版按完整像素数组分配图层，按 48 MiB 像素预算最多 8 层，1080p 最多 6 层，2560 × 1440 最多 3 层，包含 Paper。撤销、显示、导入和压缩还会占用额外内存。

## 保存与分享

Files 显示实际目录，Android 优先尝试 /sdcard/Download/，失败时使用 SDL 的应用目录或当前目录。用 + 和 - 选 1 至 99 号槽。例如第 1 槽使用 Paint-1.paint、Paint-1.png、Paint-1.bmp。导入外部图片时放到显示的目录并按槽位命名。不要覆盖已有作品。

- Save Project 保存工程。Open Project 读取。PT2 保存各层像素、层名、层序、可见性、锁定、透明度、选中层及笔色、半径、笔刷不透明度，不含撤销历史。空闲约五秒尝试写入一份 Paint-auto.paint，启动时若存在可点 Recover autosave。新绘画可能替换自动存档，请手动保存重要作品。
- Save PNG / Open PNG 支持 8 位非隔行 RGB、RGBA，保留透明度，导出只合成可见图层。BMP 导出使用白底。BMP 适用于常规正高度位图。
- Code 菜单的 Copy image 和 Copy project 分别生成 IM1 和 PT2 文本，可用 Paste code from clipboard 恢复。超过 400000 字符时改用 Save image code 和 Open image code（Paint-1.txt 等），工程码则直接分享 .paint 文件。两者使用 PNG、CRC32 和无填充 Base64。只打开可信来源的文件。
- 自动保存和编码为同步操作，复杂画作可能短暂停顿。0.2 至 0.4 已通过用户平板功能测试；0.4.1 局部刷新优化已通过桌面测试，仍待平板实测。暂无压感。

## 旧工程与独立转换程序

新版可直接读取 PT1 工程为单层。建议另存到新槽，旧版无法读取 PT2。旧版已经合成的内容不能自动分层。

可选工具 tools/paint_upgrade.cpp 用于单独转换文件或批量转换目录（不递归）。在平板上请把工具源码与 hp1.hpp 至 hp8.hpp 放在单独的工具项目里，打开 paint_upgrade.cpp 运行，输入旧文件或文件夹路径。工具需要 SDL2 和系统 zlib。也可在 Linux 桌面运行：

```sh
g++ -std=c++17 -O2 tools/paint_upgrade.cpp $(pkg-config --cflags --libs sdl2) -o paint_upgrade
./paint_upgrade /path/to/old.paint
```

输出 old.pt2.paint，不覆盖原件或已有输出。工具回读并校验像素、尺寸和笔刷设置。若要在 Paint 打开副本，请将其复制为 Files 目录下空闲的 Paint-N.paint（N 为 1 至 99）。已是 PT2 的工程会跳过。

## 桌面测试

安装 SDL2 和 SDL2_ttf 开发包，仓库根目录执行以下命令。测试会在临时目录创建文件。

```sh
work=$(mktemp -d)
for t in core ui layers tiles; do
  g++ -std=c++17 -O2 tests/$t.cpp $(pkg-config --cflags --libs sdl2 SDL2_ttf) -o "$work/$t" || exit 1
  (cd "$work" && SDL_VIDEODRIVER=dummy "./$t") || exit 1
done
```
