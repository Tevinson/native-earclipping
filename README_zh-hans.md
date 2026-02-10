# EarClipping 多边形三角化

[English](./README.md) / 简体中文

本仓库实现了 **Ear Clipping（剪耳法）** 对 **简单多边形（simple polygon）** 进行三角化，并提供：

- 纯命令行工具（读取数据集、输出三角形索引）
- 基准测试工具（时间复杂度实验 / 面积误差 / 异常分类统计，使用 CSV 格式输出，便于画统计图）
- SFML 3.0.2 可视化演示（交互式单步/自动播放）
- 仓库内代码注释使用**简体中文**书写。

<div align="center">    
<img src="./ECVisualizer.gif" width="480px" />
</div>

> 说明：本项目面向学习和教学，重点在“正确性、健壮性、可复现的实验输出、可视化展示”。

## 快速开始

编译并运行 CLI（默认读取 `./data/triangulate.txt`，以 Linux/macOS 命令为例）：

- 编译：`g++ -std=c++17 src/cli.cpp src/alg/geometry.cpp src/alg/polygon.cpp src/alg/ear-clipping.cpp src/util/dataset_io.cpp -o build/cli`
- 运行：`./build/cli`

---

## 目录结构

核心目录：`src/alg/`（算法） / `src/util/`（数据集工具） / `src/main.cpp`（可视化） / `src/benchmark.cpp`（测试）。

- `src/alg/`：几何与算法核心实现
  - `vec2.hpp`：二维向量/点与基础运算
  - `geometry.hpp/.cpp`：几何判定（方向、相交、点在三角形内等）
  - `polygon.hpp/.cpp`：多边形工具（有向面积、点方向统一、去重、简单多边形判定）
  - `ear-clipping.hpp/.cpp`：Ear Clipping 主流程
- `src/util/`：数据集读写与生成
  - `dataset_io.hpp/.cpp`：读取/保存数据集用例
  - `dataset_gen.cpp`：数据集生成器（可独立编译执行）
- `src/cli.cpp`：命令行算法 runner（可批量处理数据集）
- `src/benchmark.cpp`：基准测试（time/area/exceptions），输出 CSV 格式的测试结果
- `src/main.cpp`：SFML 可视化主程序（交互式演示剪耳过程）
- `data/`：示例数据集（txt 文本格式）
- `test/`：仓库代码单元测试与集成测试
- `.vscode/tasks.json`：VSCode 一键编译任务文件

---

## 环境与依赖

本项目使用 **C++17** 标准，下面列出本仓库编译部署的推荐方案，仅供参考。

### Windows 64-bit

- MinGW-w64（`g++` 支持 C++17）
- （可选）VSCode：本仓库提供 `.vscode/tasks.json` 便于一键编译

### Linux

- `g++` 或 `clang++`（支持 C++17）

### macOS

- Xcode Command Line Tools（提供 `clang++`）
  - 安装：`xcode-select --install`

### 可视化（可选）

可视化程序依赖 **SFML 3.0.2**：
https://www.sfml-dev.org/download/sfml/3.0.2/

> 说明：SFML 3.x 大幅调整了库调用写法，不再完美兼容 SFML 2.x，故请**确保 SFML 版本不低于 3.0.2**。

本仓库**不**提供 SFML 库文件，请自行编译或下载 SFML 官方预编译包，并按以下目录结构存放库文件：

```
EarClipping/
  sfml/
    include/
    lib/
    bin/
```

---

## 构建与运行


以下命令在仓库根目录执行（以 Linux / MacOS 命令为例）。

### 1) CLI（三角化批处理）

编译：

```bash
g++ -std=c++17 \
  src/cli.cpp \
  src/alg/geometry.cpp src/alg/polygon.cpp src/alg/ear-clipping.cpp \
  src/util/dataset_io.cpp \
  -o build/cli
```

运行：

```bash
./build/cli
# 或指定数据集路径
./build/cli ./data/triangulate.txt
```

### 2) benchmark（基准测试）

编译：

```bash
g++ -std=c++17 \
  src/benchmark.cpp \
  src/alg/geometry.cpp src/alg/polygon.cpp src/alg/ear-clipping.cpp \
  src/util/dataset_io.cpp \
  -o build/benchmark
```

运行（示例，具体可用参数请使用 `--help` 选项查看）：

```bash
# 只跑 time 测试：必须显式输入 --time-dataset
./build/benchmark --exp time --time-dataset ./data/set_01.txt --time-reps 5
```

### 3) dataset_gen（生成数据集）

编译：

```bash
g++ -std=c++17 \
  src/util/dataset_gen.cpp src/util/dataset_io.cpp \
  -o build/dataset_gen
```

运行（示例，具体可用参数请使用 `--help` 选项查看）：

```bash
./build/dataset_gen --help
```

---

## 构建与运行（SFML 可视化，可选）

以下命令在仓库根目录执行（以 Linux / MacOS 命令为例）。

编译：

```bash
g++ -std=c++17 \
  src/main.cpp \
  src/alg/geometry.cpp src/alg/polygon.cpp src/alg/ear-clipping.cpp \
  src/util/dataset_io.cpp \
  -o build/main \
  -Isfml/include -Lsfml/lib \
  -lsfml-graphics -lsfml-window -lsfml-system
```

运行：

```bash
./build/main
```

键盘交互：

- `Left / PageUp`：上一个用例
- `Right / PageDown`：下一个用例
- `R`：重置当前用例
- `N / P`：移动候选顶点（只扫描，不剪耳）
- `C`：若当前候选是耳，则剪一次（单步剪耳）
- `Space`：单步演示（寻找/展示/剪耳）
- `A`：自动播放开关
- `Esc`：退出

---

## 输入

txt 纯文本格式（`data/*.txt`），支持注释与空行：

- 注释行以 `#` 开头
- 每个用例：一行正整数 `n`，后跟 `n` 行点坐标
- 点坐标格式支持：`x, y` / `x,y` / `x y`

---

## 输出

算法输出为一组三元组 `(i, j, k)`，表示使用**原始输入顶点索引**组成的三角形。

- 预处理可能会执行“去重/方向统一/合法性检查”，但输出索引仍会映射回原始输入。
- 非法输入（如非简单多边形）一般情况下抛 `std::invalid_argument` 异常
- 无法完成三角化（保护机制触发）抛 `std::runtime_error` 异常

---

## 输入约束与已知限制

- 仅保证对**简单多边形**的有效处理；自交输入会被判为非法并抛异常。
- 浮点计算存在数值误差，判定统一使用 `eps`（默认 `1e-9`）；对极端退化（大量共线/几乎重合）输入，可能出现更严格的“非法/无法三角化”判定。
- 本项目实现偏朴素（用于学习/实验），不同数据集形态会影响 benchmark 结果的统计曲线形态。

---

## License

本项目代码采用 MIT License，见 [LICENSE](./LICENSE)。

可视化依赖 SFML，适用其自身许可证（见 https://www.sfml-dev.org/license.php ）。
