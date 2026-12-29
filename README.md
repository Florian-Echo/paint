# Paint 0.5 · Cxxdroid 平板试用版

C++17，SDL2，离线多图层绘画。SDL_ttf 可选，无法读取字体时使用内置小字。PNG、工程与分享码在运行时加载系统 zlib。若提示 No zlib，仍可使用 BMP。无需安装独立 APK。

## 下载和启动

从平时能看到 Download 的终端起始目录运行。更新前请备份自己改动的源码。

```sh
mkdir -p Download/paint && cd Download/paint && for f in paint.cpp hp1.hpp hp2.hpp hp3.hpp hp4.hpp hp5.hpp hp6.hpp hp7.hpp hp8.hpp hp9.hpp; do curl -fL "https://raw.githubusercontent.com/Florian-Echo/paint/main/src/$f" -o "$f" || break; done
```

确认 10 个文件齐全，放在已验证可用的 Cxxdroid 项目目录的同一层。只打开 paint.cpp 编译运行。建议横屏。无需下载 experiments 或 tests。

升级到 0.5 时请一起更新 src 中的 10 个文件。务必关闭运行中的程序再替换。旧工程的转换方式见下文。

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

Files 显示实际目录，Android 优先尝试 /sdcard/Download/，失败时使用 SDL 的应用目录或当前目录。用 + 和 - 选 1 至 99 号槽。例如第 1 槽使用 Paint-1.paint、Paint-1.png、Paint-1.bmp。导入外部图片时放到显示的目录并按槽位命名。不要覆盖已有作品。

- Save Project 保存工程。Open Project 读取。PT3 保存像素图层、可编辑笔画、图层属性、选中层及笔刷设置，不含撤销历史。空闲约五秒尝试写入一份 Paint-auto.paint，启动时若存在可点 Recover autosave。新绘画可能替换自动存档，请手动保存重要作品。
- Save PNG / Open PNG 支持 8 位非隔行 RGB、RGBA，保留透明度，导出只合成可见图层。BMP 导出使用白底。BMP 适用于常规正高度位图。
- Code 菜单的 Copy image 和 Copy project 分别生成 IM1 和 PT3 文本，可用 Paste code from clipboard 恢复。超过 400000 字符时改用 Save image code 和 Open image code（Paint-1.txt 等），工程码则直接分享 .paint 文件。两者使用 PNG、CRC32 和无填充 Base64。只打开可信来源的文件。
- 自动保存和编码为同步操作，复杂画作可能短暂停顿。0.5 新功能仍待平板实测。暂无压感。

## 旧工程与独立转换程序

Paint 0.5 读取 PT3 工程和 IM1 图片码。从 PT1 或 PT2 升级请运行独立工具 tools/paint_upgrade.cpp，它根据文件内的 PT1、PT2、PT3 标识自动识别版本。旧图层作为位图迁移，保留画布尺寸、像素、图层顺序、透明度及锁定状态。

在平板上将工具源码与新版 hp1.hpp 至 hp8.hpp 放在单独的工具项目里，打开 paint_upgrade.cpp 运行，输入旧文件或文件夹路径。文件夹只转换当前目录的 .paint 文件。工具需要 SDL2 和系统 zlib。也可在 Linux 桌面运行：

```sh
g++ -std=c++17 -O2 tools/paint_upgrade.cpp $(pkg-config --cflags --libs sdl2) -o paint_upgrade
./paint_upgrade /path/to/old.paint
```

输出 old.pt3.paint。工具读回并逐层校验，保留原文件，跳过已是 PT3 的工程。要在 Paint 中打开副本，请将它放进 Files 显示的目录，使用空闲的 Paint-N.paint（N 为 1 至 99）。

## 桌面测试

安装 SDL2 和 SDL2_ttf 开发包，仓库根目录执行以下命令。测试会在临时目录创建文件。

```sh
work=$(mktemp -d)
for t in core ui layers tiles selection; do
  g++ -std=c++17 -O2 tests/$t.cpp $(pkg-config --cflags --libs sdl2 SDL2_ttf) -o "$work/$t" || exit 1
  (cd "$work" && SDL_VIDEODRIVER=dummy "./$t") || exit 1
done
```
