# EatsTrace — Roadmap

## v1.0 — Core Library, CLI & Free Web Studio (Current)
- [x] Standalone C++20 `eatstrace::core` library decoupled from EatsDesign DOM/GPU/UI
- [x] 9-stage Oklab + Bilateral/Median + Marching Squares + Clipper2 + Schneider Cubic Bézier pipeline
- [x] 4 style presets (`flat_vector`, `low_poly`, `badge`, `embroidery`) + locked hex palette support
- [x] Clean `.svg` serializer with `viewBox`, hex fills, `fill-rule="evenodd"`, and compact `M/L/C/Z` paths
- [x] Standalone native CLI (`eatstrace`) supporting single files and batch directories
- [x] Emscripten WASM wrapper (`src/wasm/bindings.cpp`) + Web Worker
- [x] Free client-side GitHub Pages studio (`web/`) with drag-and-drop, presets, live controls, zoom/pan, split-wipe preview, and PWA manifest
- [x] GitHub Actions CI workflow (`.github/workflows/deploy-pages.yml`) to compile WASM and deploy GitHub Pages

## v1.1 — Ecosystem Integration
- [ ] Replace duplicated `src/geom/raster_tracer.cpp` in **EatsDesign** with `eatstrace::core` via CMake `FetchContent` / sibling path
- [ ] Optional `EVEC` / `EVECZ` binary vector output flag (`--format evecz`) in `eatstrace` CLI for direct **SolEngine** deck generation
- [ ] Palette extraction & interactive swatch editor in the web app (click to lock, merge, or recolor individual traced layers before export)

## v2.0 — VTracer-Class Shared-Edge Planar Tracing
- [ ] Replace independent per-color marching squares with a **planar boundary graph** (extract each color-to-color shared boundary once, detect corners and fit cubics once, assemble closed region loops from shared edges)
- [ ] Guarantees mathematically watertight, zero-gap, zero-overlap vector regions without needing backing silhouettes or seam-trap inflation
- [ ] Adaptive detail weighting (preserve finer tolerance in high-detail regions like faces/eyes/text)
- [ ] Optional standalone native Windows GUI wrapper (if needed beyond EatsDesign + Web PWA)
