# 扫雷 Minesweeper

用 **C++17 + raylib** 从零实现的扫雷，无第三方框架、无游戏引擎。逻辑层与渲染层分离，程序可直接编译成单文件 exe。

![游戏截图](preview.png)

## 技术栈

| 项 | 说明 |
|---|---|
| 语言 | C++17 |
| 图形库 | [raylib 5.5](https://www.raylib.com/)（官方 win64-mingw 预编译包，静态链接） |
| 编译器 | MinGW-w64 g++ 15.2.0（UCRT） |
| 代码规模 | 504 行，3 个文件 |

依赖只有 raylib 与 C++ 标准库，无 Python、无 CMake、无外部框架参与运行。

## 玩法

- **左键** 翻开格子，**右键** 插旗 / 取消旗
- **首击保护**：第一次点击的 3×3 范围内保证无雷
- 空白格自动递归展开
- 点击顶部笑脸按钮或按 `R` 重开一局
- 顶部显示剩余雷数与用时，踩雷判负、翻开全部非雷格判胜

## 构建

### 1. 准备 raylib

下载 [raylib 5.5 win64 mingw-w64](https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_win64_mingw-w64.zip)，解压到任意目录（本文假定 `D:/InstallBag/raylib-5.5`）。

### 2. 编译

```bash
g++ -std=c++17 -O2 -static main.cpp minesweeper.cpp -o minesweeper.exe \
    -I D:/InstallBag/raylib-5.5/include \
    -L D:/InstallBag/raylib-5.5/lib \
    -lraylib -lopengl32 -lgdi32 -lwinmm
```

`-static` 会把 libstdc++ 与 libgcc 一并链入，生成的 exe 不依赖任何编译器运行时 DLL，可直接拷贝到其他 Windows 机器运行。

### 3. 用 VS Code 构建

仓库已包含 `.vscode/tasks.json` 与 `launch.json`：

- `Ctrl+Shift+B` 构建
- `F5` 调试（会先自动构建）

> 两个文件里的编译器与 raylib 路径是原作者机器的绝对路径，请按自己的安装位置修改
> `command`、`-I`、`-L` 三项。

### 4. 运行

`assets/` 目录必须与 exe 位于同一工作目录，否则贴图加载失败（程序会自动降级为纯色绘制，不会崩溃）。

```bash
./minesweeper.exe
```

## 目录结构

```
.
├── main.cpp          # 渲染与交互：布局、贴图、字体、鼠标键盘输入
├── minesweeper.h     # 逻辑层接口
├── minesweeper.cpp   # 逻辑层实现：布雷、翻开、扩散、插旗、胜负判定
├── assets/
│   ├── cover.png     # 未翻开方格（128×128，透明底）
│   ├── mine.png      # 地雷
│   └── flag.png      # 旗子
├── preview.png       # 运行截图
└── .vscode/          # 构建与调试配置
```

`minesweeper.cpp` 不含任何绘图代码，可脱离 raylib 单独做单元测试。

## 实现要点

- **首击安全**：首次翻开后才布雷，且排除该格及其 8 邻域，剩余格中随机取位。
- **递归展开**：对 `adjacent == 0` 的格做广度优先扩散，已翻开/已插旗的格跳过。
- **高 DPI**：启用 `FLAG_WINDOW_HIGHDPI`。不加此 flag 时，在 150% 缩放的显示器上
  `glViewport` 只覆盖逻辑尺寸，画面会缩在窗口左下角。绘制与鼠标坐标仍使用逻辑坐标，点击不会偏移。
- **中文字形**：raylib 默认字体只含 224 个 ASCII 字形，中文需用 `LoadFontEx` 加载系统字体
  （`Deng.ttf` → `msyh.ttc` → `simhei.ttf` 依次回退），并只传入界面实际用到的 codepoint，
  避免加载整个 CJK 字库拖慢启动。
