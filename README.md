# EatsTrace

**Fast, high-fidelity, zero-dependency C++20 raster-to-SVG vectorization — available as a standalone C++ library, native CLI, and free 100% client-side WebAssembly web app.**

EatsTrace converts AI-generated artwork (Gemini / Nano Banana), illustrations, logos, badges, low-poly portraits, and embroidery graphics into clean, layered, editable SVG paths.

---

## Highlights

- **Perceptual Oklab Quantization** — K-means++ (multi-restart) in Oklab space, plus optional locked-palette snapping for strict art direction.
- **Edge-Preserving Pre-Filtering** — Foreground-masked Oklab bilateral filter (smooth illustrations) and 3×3 median filter (crisp flat-shaded / low-poly art).
- **Corner-Aware Cubic Bézier Fitting** — Windowed turning-angle corner detection paired with Schneider least-squares cubic Bézier fitting (with straight-line shortcuts so flat edges stay strictly flat).
- **Zero-Gap Layering** — Optional opaque backing silhouette, silhouette-clipped seam trapping, and overlap subtraction with tuck compensation for embroidery.
- **Four Built-in Presets** — `flat_vector`, `low_poly`, `badge`, and `embroidery`.
- **100% Private & Free Web App** — Compiles the exact same C++20 core to WebAssembly (Emscripten) and runs locally in the browser on GitHub Pages. Images never leave your device.

---

## Quick Start

### Build (Windows / Linux / macOS)

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

This builds two standalone native executables (both dogfooding `single_include/eatstrace_standalone.hpp`):
- **`build/Release/eatstrace.exe`** (~657 KB) — Native GUI studio (GLFW + OpenGL + Clay + 8×16 bitmap font, live raster/vector split-wipe preview, drag-and-drop, zoom/pan, Copy/Save `.svg`).
- **`build/Release/eatstrace-cli.exe`** (~330 KB) — Zero-dependency console CLI for scripting and batch conversion.

### CLI Usage (`eatstrace-cli`)

```powershell
# Default (flat_vector preset, 12 colors, cubic Bezier curves)
.\build\Release\eatstrace-cli.exe portrait.png -o portrait.svg

# Another World / flat-shaded low-poly style (straight polygons, median pre-filter)
.\build\Release\eatstrace-cli.exe portrait.jpg -o portrait.svg --preset low_poly --colors 13

# Locked palette snapping (hex colors, comma-separated)
.\build\Release\eatstrace-cli.exe portrait.jpg -o portrait.svg --preset low_poly --palette "#1a1733,#2b2742,#8a1824,#c8202a,#e5c947,#ebc0b8,#ecebe2"

# Batch convert a directory or multiple dropped files
.\build\Release\eatstrace-cli.exe .\portraits\ -o .\svg_out\ --preset flat_vector
```

Run `eatstrace-cli --help` for all flags.

---

## Web App (WASM)

The same pure-C++ `eatstrace` GUI app compiles to WebAssembly via Emscripten (`GLFW + WebGL + Clay`, with browser drag-and-drop, file picker, clipboard paste, and `.svg` download via `web/app_shell.html`):

```bash
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release
cmake --build build-wasm
```

This outputs `dist-web/index.html`, `dist-web/index.js`, and `dist-web/index.wasm`. (The legacy HTML/Web Worker Embind target can still be built with `-DEATSTRACE_BUILD_APP=OFF -DEATSTRACE_BUILD_WASM_WORKER=ON`.)

---

## Single-File Headers (`eatsbits`) & C++ Library

EatsTrace provides two `stb`-style single-file headers generated from `include/eatstrace/*` and `src/core/*` via `python tools/amalgamate.py`:

| Header | Size | Clipper2 |
|---|---|---|
| `single_include/eatstrace_standalone.hpp` | ~344 KB | **Bundled** in internal `eatstrace_clipper2` namespace (zero dependencies) |
| `single_include/eatstrace.hpp` | ~81 KB | Bring-your-own `<clipper2/clipper.h>` (for projects already linking Clipper2) |

In **one** `.cpp` file:
```cpp
#define EATSTRACE_IMPLEMENTATION
#include "eatstrace_standalone.hpp" // or "eatstrace.hpp"
```

Or link via CMake (`add_subdirectory` / `FetchContent`):
```cmake
set(EATSTRACE_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(EATSTRACE_BUILD_APP OFF CACHE BOOL "" FORCE)
add_subdirectory(path/to/eatstrace)
target_link_libraries(my_app PRIVATE eatstrace::core)
```

---

## Documentation

- [Architecture & Pipeline](docs/ARCHITECTURE.md) — Deep dive into the 9-stage C++20 tracing pipeline, library/CLI/WASM targets, and design trade-offs.
- [Roadmap](docs/ROADMAP.md) — Planned milestones from v1 (CLI + WASM + EatsDesign integration) to v2 (shared-edge planar boundary tracing, EVECZ export, PWA).
