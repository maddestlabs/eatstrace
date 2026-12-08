#pragma once

#include "eatstrace/types.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace eatstrace {

enum class TracePreset : uint8_t {
    FlatVector = 0,
    LowPoly,
    BadgeSticker,
    Embroidery
};

enum class PreFilterMode : uint8_t {
    None = 0,
    Median3x3,
    Bilateral
};

enum class CurveMode : uint8_t {
    StraightLines = 0,
    CubicBezier
};

struct TraceOptions {
    TracePreset preset = TracePreset::FlatVector;

    double target_width_mm = 100.0;        // Max traced artwork width in coordinate units (mm)
    double target_height_mm = 100.0;       // Max traced artwork height in coordinate units (mm)
    double canvas_width_mm = 100.0;        // Target canvas width when center_on_canvas is true
    double canvas_height_mm = 100.0;       // Target canvas height when center_on_canvas is true
    double origin_x_mm = 0.0;              // Explicit origin X when center_on_canvas is false
    double origin_y_mm = 0.0;              // Explicit origin Y when center_on_canvas is false
    bool center_on_canvas = false;         // Tightly originate at (0,0) by default for standalone SVG

    int max_colors = 12;                   // 2..32 quantized solid colors (ignored when locked_palette is non-empty)
    int max_image_dim = 1024;              // Downscale cap (clamped 64..2048)
    bool remove_background = true;         // Flood-fill border-connected backdrop before quantization
    double bg_oklab_tolerance = 0.065;     // Oklab distance threshold for border backdrop flood-fill

    PreFilterMode pre_filter = PreFilterMode::Bilateral;
    int bilateral_radius = 2;              // Spatial window radius in pixels (2 => 5x5)
    double bilateral_sigma_color = 0.08;   // Oklab color range sigma
    double bilateral_sigma_space = 2.0;    // Spatial pixel sigma

    std::vector<ColorRGBA> locked_palette; // Optional fixed palette (snaps pixels in Oklab, skipping K-means++)
    double oklab_merge_dist = 0.035;       // Perceptual Oklab distance threshold for merging near-identical clusters

    int morph_close_px = 1;                // Binary pixel-mask morphological close passes per color
    int morph_open_px = 0;                 // Binary pixel-mask morphological open passes per color

    double min_region_area_mm2 = 0.35;     // Drop tiny speckle regions
    double satellite_min_mm2 = 0.50;       // Drop tiny detached outer specks when a large fill exists (0 = off)

    CurveMode curve_mode = CurveMode::CubicBezier;
    bool preserve_corners = true;          // Keep sharp corners crisp (both polygon and corner-aware cubic modes)
    double simplify_tolerance_mm = 0.16;   // Simplification epsilon in mm (StraightLines & backing silhouette)
    double corner_angle_deg = 45.0;        // Turning-angle corner threshold (degrees) for CubicBezier mode
    double bezier_error_mm = 0.20;         // Max fitting error (mm) for Schneider least-squares cubic fitting

    bool backing_silhouette = true;        // Emit opaque base silhouette behind all layers to prevent white seams
    bool auto_backing_color = true;        // Use darkest foreground cluster if dark enough, else backing_color
    ColorRGBA backing_color{0.118f, 0.133f, 0.165f, 1.0f}; // Fallback backing color (#1E222A)

    double seam_trap_mm = 0.12;            // Optional silhouette-clipped internal seam trapping (mm; 0 = off)
    bool subtract_overlaps = false;        // Cut upper layers out of lower layers (for embroidery; false = vector stacking)
    double overlap_comp_mm = 0.0;          // Optional tuck under upper layers when subtract_overlaps is true
};

// Returns tuned TraceOptions defaults for a named style preset.
[[nodiscard]] TraceOptions make_trace_options(TracePreset preset);
[[nodiscard]] const char* trace_preset_name(TracePreset preset) noexcept;
[[nodiscard]] bool parse_trace_preset(const std::string& name, TracePreset& out) noexcept;

struct TracedLayer {
    std::string name;
    ColorRGBA color{0.0f, 0.0f, 0.0f, 1.0f};
    VectorPath path;
    double area_mm2 = 0.0;
    double approx_width_mm = 0.0;
    bool likely_thin_outline = false;
};

struct TraceResult {
    bool ok = false;
    std::string error;
    std::vector<TracedLayer> layers; // Ordered largest-area-first (backing silhouette first if enabled)
    int dropped_speckles = 0;
    double traced_width_mm = 0.0;
    double traced_height_mm = 0.0;
    int source_width_px = 0;
    int source_height_px = 0;
    int traced_width_px = 0;
    int traced_height_px = 0;
};

// Traces raw 8-bit RGBA pixels (row-major, width * height * 4 bytes) into clean
// vector layers using Oklab quantization, edge-preserving pre-filtering, marching squares,
// Clipper2 topology cleanup, and corner-aware Schneider cubic Bezier fitting.
TraceResult trace_rgba(const uint8_t* rgba,
                       int width,
                       int height,
                       const TraceOptions& opts = {});

} // namespace eatstrace
