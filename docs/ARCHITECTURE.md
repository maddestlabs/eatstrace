# EatsTrace — Architecture & Tracing Pipeline

## Repository Structure

```text
eatstrace/
├── CMakeLists.txt             # Builds eatstrace_core, eatstrace CLI, and eatstrace_wasm
├── include/eatstrace/
│   ├── types.hpp              # Vec2d, ColorRGBA, CubicSegment, SubPath, VectorPath
│   ├── tracer.hpp             # TraceOptions, TracePreset, TracedLayer, TraceResult, trace_rgba()
│   └── svg_writer.hpp         # Clean SVG serializer (viewBox, hex fills, evenodd, M/L/C/Z)
├── src/
│   ├── core/
│   │   ├── tracer.cpp         # 9-stage C++20 raster-to-vector engine (UI- & DOM-agnostic)
│   │   └── svg_writer.cpp     # Compact, deterministic SVG serializer
│   ├── cli/
│   │   └── main.cpp           # Standalone CLI (single-file & batch directory support)
│   └── wasm/
│       └── bindings.cpp       # Emscripten Embind wrapper for browser Web Worker
├── web/                       # Static GitHub Pages frontend (HTML/CSS/JS + Web Worker + PWA)
├── third_party/
│   ├── clipper2/              # Vendored Clipper2 (polygon union, simplification, offsetting)
│   └── stb/stb_image.h        # Header-only image loader (CLI only)
└── .github/workflows/
    └── deploy-pages.yml       # Emscripten WASM build + GitHub Pages deployment
```

---

## The 9-Stage Tracing Pipeline (`src/core/tracer.cpp`)

1. **Alpha-Aware Downscale**
   - Caps the longest dimension at `max_image_dim` (default `1024px`, clamped `64..2048`) using alpha-weighted box averaging so semi-transparent foreground edges do not darken against transparent borders.
2. **Pre-Quantization Foreground Isolation**
   - Marks `alpha < 128` as background.
   - When `remove_background` is enabled, computes a 16×16×16 RGB mode histogram along the image perimeter, refines the exact Oklab mean of the dominant border color, and runs a 4-connected Oklab flood-fill (`bg_oklab_tolerance`) from all borders.
   - Running backdrop removal *before* quantization prevents background pixels from stealing K-means color slots.
3. **Foreground-Masked Edge-Preserving Pre-Filter**
   - `Median3x3` (ideal for `low_poly`): kills 1px JPEG/AA ringing while preserving crisp straight facet boundaries.
   - `Bilateral` (ideal for `flat_vector`, `badge`, `embroidery`): smooths flat interiors in Oklab space while keeping high-contrast color edges sharp.
   - Masked strictly to foreground pixels so background colors never bleed across the silhouette.
4. **Perceptual Oklab Palette Quantization**
   - Converts filtered foreground pixels to **Oklab** (perceptually uniform lightness/chroma space).
   - Either snaps directly to a caller-supplied `locked_palette` or runs **K-means++ with 2 deterministic restarts** (up to 32,768 samples, 15 Lloyd iterations, keeping lowest inertia).
5. **Foreground-Only Majority Cleanup**
   - Single gentle 3×3 foreground-only majority pass removes isolated 1px anti-alias fringe specks without eroding 2px thin details or eating foreground into background.
6. **Perceptual Cluster Merging**
   - Orders clusters largest-first and merges near-duplicate fringe clusters within `oklab_merge_dist` (skipped when using a locked palette).
7. **Per-Color Binary Mask Morphology + Marching Squares + Clipper2 Topology**
   - Applies optional binary 3×3 morphological `close` (clamped to foreground mask) and guarded `open` passes per color.
   - Extracts exact half-pixel stitched contour loops via **Marching Squares**.
   - Runs `Clipper2Lib::Union(..., FillRule::EvenOdd)` to resolve nested holes/islands cleanly and filters tiny speckles (`min_region_area_mm2` and gentle `satellite_min_mm2`).
8. **Layer Ordering, Seam Control & Backing Silhouette**
   - Sorts color layers largest-area-first (base fills → fine details).
   - Supports three complementary seam strategies:
     - **Backing Silhouette** (`backing_silhouette`): emits an opaque foreground silhouette behind all layers (auto-picking the darkest foreground color if `L < 0.35`, else fallback `#1E222A`), preventing hairline white gaps between adjacent facets.
     - **Seam Trapping** (`seam_trap_mm`): silhouette-clipped slight expansion of lower layers under upper layers.
     - **Overlap Subtraction** (`subtract_overlaps` + `overlap_comp_mm`): subtracts upper layers from lower layers with optional tuck inset for machine embroidery.
9. **Path Conversion & Corner-Aware Cubic Bézier Fitting**
   - `StraightLines` mode: Douglas-Peucker simplification via `Clipper2Lib::SimplifyPath` for crisp faceted geometry.
   - `CubicBezier` mode: light de-jitter simplification → windowed turning-angle corner detection (`corner_angle_deg`) → **Schneider least-squares cubic Bézier fitting** with Newton-Raphson reparameterization and a straight-line shortcut so flat segments emit clean `L` commands instead of noisy curves.

---

## Target Separation

| Target | Dependencies | Purpose |
|---|---|---|
| `eatstrace::core` | C++20 + Clipper2 | Headless static library embeddable in EatsDesign, SolEngine, CLI, and WASM |
| `eatstrace` (CLI) | `eatstrace::core` + `stb_image.h` | Native standalone executable for single-file and batch raster→SVG conversion |
| `eatstrace_wasm` | `eatstrace::core` + Emscripten | Browser WebAssembly module invoked inside a Web Worker for GitHub Pages |

### Why Web Worker for WASM?
Tracing a 1024×1024 image with bilateral filtering and Schneider curve fitting takes ~150–600ms in WASM. Running `eatstrace_wasm` inside `web/worker.js` keeps pan/zoom, slider dragging, and split-wipe previews completely responsive at 60fps.
