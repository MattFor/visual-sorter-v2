# Visual Sorter v2

[![CI](https://github.com/MattFor/visual-sorter-v2/actions/workflows/ci.yml/badge.svg)](https://github.com/MattFor/visual-sorter-v2/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/MattFor/visual-sorter-v2)](https://github.com/MattFor/visual-sorter-v2/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Sorting algorithm visualiser made for a university project, with twelve algorithms drawn one comparison at a time with OpenGL.

![Three runs of the visualiser on 120 values, Quicksort partitioning, Radix LSD copying a bucket pass back in red and Cocktail Sort with both ends sorted, next to the performance mode's plot of every algorithm on reverse sorted data](docs/images/showcase.png)

## Usage

The program asks its questions on the console before opening the window; press Enter on any prompt to take the default.

| Key     | Action                                  |
|---------|-----------------------------------------|
| `1`     | Reopen the settings menu on the console |
| `Z`     | Reshuffle the array and start over      |
| `P`     | Print the current values to the console |
| `Enter` | Advance one step (manual mode only)     |
| `Esc`   | Quit                                    |

### Performance measurement mode

It times every algorithm (except bogo sort, slow bastard) over five data sets: mixed, all positive, all negative,
already sorted and reverse sorted. Results are written as CSV to
`results/` with an option to display them instantly.

```sh
python3 -m pip install pandas matplotlib
python3 plot_results.py results/performance_results_multi.txt
```

Graphs are written to `results/plots/multi` for a multi-size run and
`results/plots/single` otherwise.

### Algorithms

| #  | Algorithm               | Complexity                      |
|----|-------------------------|---------------------------------|
| 1  | Bubble Sort             | O(n²)                           |
| 2  | Insertion Sort          | O(n²) worst, O(n) best          |
| 3  | Selection Sort          | O(n²)                           |
| 4  | Quicksort               | O(n log n) average, O(n²) worst |
| 5  | Shell Sort              | O(n log² n)                     |
| 6  | Heap Sort               | O(n log n)                      |
| 7  | Radix LSD Bucket Sort   | O(nk)                           |
| 8  | Cocktail Sort           | O(n²)                           |
| 9  | Bogo Sort               | O(n!)                           |
| 10 | Timsort (simplified)    | O(n) best, O(n log n) average   |
| 11 | Gnome Sort              | O(n²) worst, O(n) best          |
| 12 | Spreadsort (simplified) | near-linear                     |

Radix sort keys on the integer part of each value, shifted so the smallest one becomes zero, which is what lets it
handle negative input.

Each algorithm is written as a _step_ function that advances the sort by one visible comparison and returns `true` when
it is done, keeping its progress in function-local statics.

## Building

Requirements: C++20 compiler, CMake 3.20+ and OpenGL. GLFW, SDL3 and ImGui are automatically downloaded if missing.

```sh
git clone --recurse-submodules https://github.com/MattFor/visual-sorter-v2
cd visual-sorter-v2
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/VisualSorterProjectV2
```

On Debian/Ubuntu building GLFW from source additionally needs:

```sh
sudo apt-get install libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxkbcommon-dev libwayland-dev wayland-protocols libasound2-dev libpulse-dev
```

### Build options

| Option                      | Default | Effect                                                               |
|-----------------------------|---------|----------------------------------------------------------------------|
| `VISUAL_SORTER_WITH_AUDIO`  | `ON`    | Build the SDL3 tone generator. With `OFF` visualiser runs silently.  |
| `VISUAL_SORTER_FETCH_DEPS`  | `ON`    | Download missing dependencies. Set to `OFF` to not use the internet. |
| `VISUAL_SORTER_BUILD_TESTS` | `ON`    | Build the correctness tests.                                         |

### Tests

```sh
ctest --test-dir build --output-on-failure
```

## License

MIT, see [LICENSE](LICENSE). By [MattFor](https://github.com/MattFor).
