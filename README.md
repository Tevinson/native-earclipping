# EarClipping Polygon Triangulation

English / [简体中文](./README_zh-hans.md)

This repository implements **Ear Clipping** triangulation for **simple polygons**, and provides:

- A CLI tool (read datasets, output triangle indices)
- A benchmark tool (time vs. input size / area error / exception statistics; CSV output for plotting)
- An interactive visualization demo using **SFML 3.0.2** (step-by-step and autoplay)
- Source code comments written in **Simplified Chinese**

<div align="center">    
<img src="./ECVisualizer.gif" width="480px" />
</div>


> Note: This project is intended for learning/teaching, with emphasis on correctness, robustness, reproducible experiments, and visualization.

## Quick Start

Build and run the CLI (reads `./data/triangulate.txt` by default; Linux/macOS example):

- Build: 
  `g++ -std=c++17 src/cli.cpp src/alg/geometry.cpp src/alg/polygon.cpp src/alg/ear-clipping.cpp src/util/dataset_io.cpp -o build/cli`
- Run: 
  `./build/cli`

---

## Directory Layout

Key paths: `src/alg/` (core algorithms) / `src/util/` (dataset utilities) / `src/main.cpp` (visualizer) / `src/benchmark.cpp` (benchmarks).

- `src/alg/`: geometry + algorithm core
  - `vec2.hpp`: 2D vector/point primitives and basic operations
  - `geometry.hpp/.cpp`: geometric predicates (orientation, segment intersection, point-in-triangle, etc.)
  - `polygon.hpp/.cpp`: polygon utilities (signed area, orientation normalization, deduplication, simple-polygon check)
  - `ear-clipping.hpp/.cpp`: Ear Clipping main procedure
- `src/util/`: dataset IO and generators
  - `dataset_io.hpp/.cpp`: load/save dataset cases
  - `dataset_gen.cpp`: dataset generator (standalone executable)
- `src/cli.cpp`: command-line runner (batch process datasets)
- `src/benchmark.cpp`: benchmarks (time/area/exceptions), outputs CSV
- `src/main.cpp`: SFML visualizer (interactive ear clipping playback)
- `data/`: example datasets (plain text)
- `test/`: unit/integration tests
- `.vscode/tasks.json`: VS Code build tasks

---

## Environment & Dependencies

This project targets **C++17**. The setup below is a recommended reference.

### Windows (64-bit)

- MinGW-w64 (`g++` with C++17 support)
- (Optional) VS Code: this repo includes `.vscode/tasks.json` for one-click builds

### Linux

- `g++` or `clang++` (C++17)

### macOS

- Xcode Command Line Tools (provides `clang++`)
  - Install: `xcode-select --install`

### Visualization (Optional)

The visualizer depends on **SFML 3.0.2**: 
https://www.sfml-dev.org/download/sfml/3.0.2/

> SFML 3.x introduces notable API changes and is not fully compatible with SFML 2.x. 
> Please use **SFML >= 3.0.2**.

This repository does **not** ship SFML binaries. Download/build SFML yourself and place it as:

```text
EarClipping/
  sfml/
    include/
    lib/
    bin/
```

---

## Build & Run

Commands below are executed at the repository root (Linux/macOS examples).

### 1) CLI (batch triangulation)

Build:

```bash
g++ -std=c++17 \
  src/cli.cpp \
  src/alg/geometry.cpp src/alg/polygon.cpp src/alg/ear-clipping.cpp \
  src/util/dataset_io.cpp \
  -o build/cli
```

Run:

```bash
./build/cli
# or specify a dataset path
./build/cli ./data/triangulate.txt
```

### 2) Benchmark

Build:

```bash
g++ -std=c++17 \
  src/benchmark.cpp \
  src/alg/geometry.cpp src/alg/polygon.cpp src/alg/ear-clipping.cpp \
  src/util/dataset_io.cpp \
  -o build/benchmark
```

Run (examples; see `--help` for all options):

```bash
# Time experiment: --time-dataset is required
./build/benchmark --exp time --time-dataset ./data/set_01.txt --time-reps 5
```

### 3) Dataset Generator

Build:

```bash
g++ -std=c++17 \
  src/util/dataset_gen.cpp src/util/dataset_io.cpp \
  -o build/dataset_gen
```

Run (examples; see `--help` for all options):

```bash
./build/dataset_gen --help
```

---

## Build & Run (SFML Visualizer, Optional)

Commands below are executed at the repository root (Linux/macOS examples).

Build:

```bash
g++ -std=c++17 \
  src/main.cpp \
  src/alg/geometry.cpp src/alg/polygon.cpp src/alg/ear-clipping.cpp \
  src/util/dataset_io.cpp \
  -o build/main \
  -Isfml/include -Lsfml/lib \
  -lsfml-graphics -lsfml-window -lsfml-system
```

Run:

```bash
./build/main
```

Keyboard controls:

- `Left / PageUp`: previous case
- `Right / PageDown`: next case
- `R`: reset current case
- `N / P`: move candidate vertex (scan only; no clipping)
- `C`: clip once if the current candidate is an ear
- `Space`: single-step demo (scan / show / clip)
- `A`: toggle autoplay
- `Esc`: exit

---

## Input

Plain-text format (`data/*.txt`) with comments and empty lines:

- Comment lines start with `#`
- Each case: one positive integer `n`, followed by `n` lines of point coordinates
- Point formats supported: `x, y` / `x,y` / `x y`

---

## Output

The algorithm outputs a list of index triplets `(i, j, k)`, each representing a triangle using the **original input vertex indices**.

- Preprocessing may perform deduplication / orientation normalization / validity checks, but output indices are mapped back to the original input.
- Invalid inputs (e.g., non-simple polygon) typically throw `std::invalid_argument`.
- Failure to complete triangulation (guard triggers) throws `std::runtime_error`.

---

## Constraints & Known Limitations

- Only **simple polygons** are supported; self-intersecting inputs are rejected with an exception.
- Floating-point computations introduce numerical errors. All predicates use a unified `eps` (default `1e-9`). Highly degenerate inputs (many collinear or nearly overlapping points) may be classified as invalid or non-triangulatable.
- This implementation is intentionally straightforward for learning/experiments; benchmark curves can vary with dataset shapes.

---

## License

This project is licensed under the MIT License. See [LICENSE](./LICENSE).

The visualizer depends on SFML, which is distributed under its own license:
https://www.sfml-dev.org/license.php
