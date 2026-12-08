// EatsTrace v1.0.0 — Single-File Header (Slim (requires external Clipper2))
// Generated automatically by tools/amalgamate.py — DO NOT EDIT DIRECTLY.
//
// Usage:
//   In ONE .cpp file:
//     #define EATSTRACE_IMPLEMENTATION
//     #include "eatstrace.hpp"
//   In all other files:
//     #include "eatstrace.hpp"
//
//   Requires <clipper2/clipper.h> in your include path and Clipper2 linked.
//   Requires C++20.

#ifndef EATSTRACE_HPP_INCLUDED
#define EATSTRACE_HPP_INCLUDED

// --- eatstrace/types.hpp ---
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace eatstrace {

struct Vec2d {
    double x = 0.0;
    double y = 0.0;
};

struct ColorRGBA {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;
};

struct CubicSegment {
    Vec2d c1{};
    Vec2d c2{};
    Vec2d end{};
    bool is_line = false;
};

struct SubPath {
    Vec2d start{};
    std::vector<CubicSegment> segments;
    bool closed = true;
};

struct VectorPath {
    std::vector<SubPath> subpaths;
};

// Format ColorRGBA as "#rrggbb"
inline std::string color_to_hex(ColorRGBA c) {
    const int r = static_cast<int>(std::clamp(c.r * 255.0f + 0.5f, 0.0f, 255.0f));
    const int g = static_cast<int>(std::clamp(c.g * 255.0f + 0.5f, 0.0f, 255.0f));
    const int b = static_cast<int>(std::clamp(c.b * 255.0f + 0.5f, 0.0f, 255.0f));
    char buf[16];
    std::snprintf(buf, sizeof(buf), "#%02x%02x%02x", r, g, b);
    return std::string(buf);
}

// Parse "#RGB", "#RRGGBB", "RGB", or "RRGGBB" into ColorRGBA
inline bool parse_hex_color(const std::string& s, ColorRGBA& out) noexcept {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '#')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    const size_t len = end - start;
    auto hex_val = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
        if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
        return -1;
    };

    int r = 0, g = 0, b = 0;
    if (len == 3) {
        const int h0 = hex_val(s[start + 0]);
        const int h1 = hex_val(s[start + 1]);
        const int h2 = hex_val(s[start + 2]);
        if (h0 < 0 || h1 < 0 || h2 < 0) return false;
        r = h0 * 17;
        g = h1 * 17;
        b = h2 * 17;
    } else if (len == 6) {
        const int r0 = hex_val(s[start + 0]), r1 = hex_val(s[start + 1]);
        const int g0 = hex_val(s[start + 2]), g1 = hex_val(s[start + 3]);
        const int b0 = hex_val(s[start + 4]), b1 = hex_val(s[start + 5]);
        if (r0 < 0 || r1 < 0 || g0 < 0 || g1 < 0 || b0 < 0 || b1 < 0) return false;
        r = (r0 << 4) | r1;
        g = (g0 << 4) | g1;
        b = (b0 << 4) | b1;
    } else {
        return false;
    }

    out = {
        static_cast<float>(r) / 255.0f,
        static_cast<float>(g) / 255.0f,
        static_cast<float>(b) / 255.0f,
        1.0f
    };
    return true;
}

} // namespace eatstrace

// --- eatstrace/tracer.hpp ---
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

// --- eatstrace/svg_writer.hpp ---
#include <string>

namespace eatstrace {

struct SvgWriteOptions {
    int decimal_places = 2;          // Coordinate precision (1..4)
    bool include_xml_header = false; // Prepend <?xml version="1.0" ...?>
    bool pretty_print = true;        // Newlines and indentation per layer
    double viewbox_padding = 0.0;    // Optional margin around traced bounds
};

// Serializes a successful TraceResult into a clean, self-contained SVG string.
[[nodiscard]] std::string trace_result_to_svg(const TraceResult& result,
                                              const SvgWriteOptions& opts = {});

} // namespace eatstrace

#endif // EATSTRACE_HPP_INCLUDED

#ifdef EATSTRACE_IMPLEMENTATION
#ifndef EATSTRACE_IMPLEMENTATION_INCLUDED
#define EATSTRACE_IMPLEMENTATION_INCLUDED

// --- src/core/tracer.cpp ---
#include <clipper2/clipper.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <limits>
#include <queue>
#include <unordered_map>
#include <utility>
#include <vector>

namespace eatstrace {

namespace {

constexpr double kTraceClipperScale = 1000.0; // 0.001 mm integer precision
constexpr double kPi = 3.14159265358979323846;

struct RGB8 {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
};

struct Oklab {
    float L = 0.0f;
    float a = 0.0f;
    float b = 0.0f;
};

const std::array<float, 256>& srgb_to_linear_lut() noexcept {
    static const std::array<float, 256> kLut = []() {
        std::array<float, 256> t{};
        for (int i = 0; i < 256; ++i) {
            const float c = static_cast<float>(i) / 255.0f;
            t[static_cast<size_t>(i)] = (c <= 0.04045f)
                ? (c / 12.92f)
                : std::pow((c + 0.055f) / 1.055f, 2.4f);
        }
        return t;
    }();
    return kLut;
}

uint8_t linear_to_srgb_u8(float c) noexcept {
    c = std::clamp(c, 0.0f, 1.0f);
    const float s = (c <= 0.0031308f)
        ? (12.92f * c)
        : (1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f);
    return static_cast<uint8_t>(std::clamp(std::lround(s * 255.0f), 0L, 255L));
}

Oklab rgb8_to_oklab(uint8_t r8, uint8_t g8, uint8_t b8) noexcept {
    const auto& lut = srgb_to_linear_lut();
    const float r = lut[r8];
    const float g = lut[g8];
    const float b = lut[b8];

    const float l = 0.4122214708f * r + 0.5363325363f * g + 0.0514459929f * b;
    const float m = 0.2119034982f * r + 0.6806995451f * g + 0.1073969566f * b;
    const float s = 0.0883024619f * r + 0.2817188376f * g + 0.6299787005f * b;

    const float l_ = std::cbrtf(std::max(0.0f, l));
    const float m_ = std::cbrtf(std::max(0.0f, m));
    const float s_ = std::cbrtf(std::max(0.0f, s));

    return {
        0.2104542553f * l_ + 0.7936177850f * m_ - 0.0040720468f * s_,
        1.9779984951f * l_ - 2.4285922050f * m_ + 0.4505937099f * s_,
        0.0259040371f * l_ + 0.7827717662f * m_ - 0.8086757660f * s_
    };
}

RGB8 oklab_to_rgb8(Oklab c) noexcept {
    const float l_ = c.L + 0.3963377774f * c.a + 0.2158037573f * c.b;
    const float m_ = c.L - 0.1055613458f * c.a - 0.0638541728f * c.b;
    const float s_ = c.L - 0.0894841775f * c.a - 1.2914855480f * c.b;

    const float l = l_ * l_ * l_;
    const float m = m_ * m_ * m_;
    const float s = s_ * s_ * s_;

    const float r = +4.0767416621f * l - 3.3077115913f * m + 0.2309699292f * s;
    const float g = -1.2684380046f * l + 2.6097574011f * m - 0.3413193965f * s;
    const float b = -0.0041960863f * l - 0.7034186147f * m + 1.7076147010f * s;

    return {linear_to_srgb_u8(r), linear_to_srgb_u8(g), linear_to_srgb_u8(b)};
}

inline float oklab_dist2(Oklab x, Oklab y) noexcept {
    const float dL = x.L - y.L;
    const float da = x.a - y.a;
    const float db = x.b - y.b;
    return dL * dL + da * da + db * db;
}

RGB8 color_rgba_to_rgb8(ColorRGBA c) noexcept {
    return {
        static_cast<uint8_t>(std::clamp(std::lround(c.r * 255.0f), 0L, 255L)),
        static_cast<uint8_t>(std::clamp(std::lround(c.g * 255.0f), 0L, 255L)),
        static_cast<uint8_t>(std::clamp(std::lround(c.b * 255.0f), 0L, 255L))
    };
}

// Alpha-aware box downscale (avoids darkening foreground edges against transparent pixels).
void downscale_rgba(const uint8_t* src, int sw, int sh, int max_dim,
                    std::vector<uint8_t>& dst, int& dw, int& dh) {
    if (sw <= max_dim && sh <= max_dim) {
        dw = sw;
        dh = sh;
        dst.assign(src, src + static_cast<size_t>(sw) * static_cast<size_t>(sh) * 4);
        return;
    }
    const float scale = static_cast<float>(max_dim) / static_cast<float>(std::max(sw, sh));
    dw = std::max(4, static_cast<int>(std::round(sw * scale)));
    dh = std::max(4, static_cast<int>(std::round(sh * scale)));
    dst.resize(static_cast<size_t>(dw) * static_cast<size_t>(dh) * 4);

    for (int y = 0; y < dh; ++y) {
        const int y0 = (y * sh) / dh;
        const int y1 = std::min(sh, std::max(y0 + 1, ((y + 1) * sh) / dh));
        for (int x = 0; x < dw; ++x) {
            const int x0 = (x * sw) / dw;
            const int x1 = std::min(sw, std::max(x0 + 1, ((x + 1) * sw) / dw));
            uint64_t sr = 0, sg = 0, sb = 0, sw_a = 0;
            uint32_t sa = 0, cnt = 0;
            for (int sy = y0; sy < y1; ++sy) {
                for (int sx = x0; sx < x1; ++sx) {
                    const uint8_t* p = src + (static_cast<size_t>(sy) * sw + sx) * 4;
                    const uint32_t a = p[3];
                    sa += a;
                    ++cnt;
                    if (a >= 16) {
                        sr += static_cast<uint64_t>(p[0]) * a;
                        sg += static_cast<uint64_t>(p[1]) * a;
                        sb += static_cast<uint64_t>(p[2]) * a;
                        sw_a += a;
                    }
                }
            }
            uint8_t* out = dst.data() + (static_cast<size_t>(y) * dw + x) * 4;
            if (sw_a > 0) {
                out[0] = static_cast<uint8_t>(sr / sw_a);
                out[1] = static_cast<uint8_t>(sg / sw_a);
                out[2] = static_cast<uint8_t>(sb / sw_a);
            } else {
                out[0] = out[1] = out[2] = 0;
            }
            out[3] = static_cast<uint8_t>(sa / std::max<uint32_t>(1, cnt));
        }
    }
}

// Pre-quantization foreground mask: removes alpha < 128 and optional border-connected backdrop.
std::vector<uint8_t> build_foreground_mask(const std::vector<uint8_t>& img,
                                           int w,
                                           int h,
                                           bool remove_background,
                                           double bg_oklab_tol) {
    const size_t npix = static_cast<size_t>(w) * static_cast<size_t>(h);
    std::vector<uint8_t> fg(npix, 0);
    for (size_t i = 0; i < npix; ++i) {
        if (img[i * 4 + 3] >= 128) fg[i] = 1;
    }
    if (!remove_background) return fg;

    // Coarse 16x16x16 RGB histogram on opaque border pixels to find dominant backdrop color.
    constexpr int kBins = 16;
    std::vector<uint32_t> hist(kBins * kBins * kBins, 0);
    size_t total_border = 0;
    size_t opaque_border = 0;

    auto sample_border = [&](int x, int y) {
        const size_t idx = static_cast<size_t>(y) * w + x;
        ++total_border;
        if (!fg[idx]) return;
        ++opaque_border;
        const int br = img[idx * 4 + 0] >> 4;
        const int bg = img[idx * 4 + 1] >> 4;
        const int bb = img[idx * 4 + 2] >> 4;
        hist[(br * kBins + bg) * kBins + bb]++;
    };
    for (int x = 0; x < w; ++x) { sample_border(x, 0); sample_border(x, h - 1); }
    for (int y = 1; y < h - 1; ++y) { sample_border(0, y); sample_border(w - 1, y); }

    if (opaque_border == 0) return fg;

    int best_bin = -1;
    uint32_t best_cnt = 0;
    for (int i = 0; i < kBins * kBins * kBins; ++i) {
        if (hist[static_cast<size_t>(i)] > best_cnt) {
            best_cnt = hist[static_cast<size_t>(i)];
            best_bin = i;
        }
    }

    // Require dominant border color to cover at least 25% of border pixels.
    if (best_bin < 0 || best_cnt * 4 < total_border) return fg;

    const int mr = (best_bin / (kBins * kBins));
    const int mg = (best_bin / kBins) % kBins;
    const int mb = best_bin % kBins;

    // Average exact Oklab of border pixels within +/-1 bin of mode.
    double sumL = 0.0, suma = 0.0, sumb = 0.0;
    size_t mode_cnt = 0;
    auto accum_mode = [&](int x, int y) {
        const size_t idx = static_cast<size_t>(y) * w + x;
        if (!fg[idx]) return;
        const int br = img[idx * 4 + 0] >> 4;
        const int bg = img[idx * 4 + 1] >> 4;
        const int bb = img[idx * 4 + 2] >> 4;
        if (std::abs(br - mr) <= 1 && std::abs(bg - mg) <= 1 && std::abs(bb - mb) <= 1) {
            const Oklab lab = rgb8_to_oklab(img[idx * 4], img[idx * 4 + 1], img[idx * 4 + 2]);
            sumL += lab.L;
            suma += lab.a;
            sumb += lab.b;
            ++mode_cnt;
        }
    };
    for (int x = 0; x < w; ++x) { accum_mode(x, 0); accum_mode(x, h - 1); }
    for (int y = 1; y < h - 1; ++y) { accum_mode(0, y); accum_mode(w - 1, y); }
    if (mode_cnt == 0) return fg;

    const Oklab bg_lab{
        static_cast<float>(sumL / mode_cnt),
        static_cast<float>(suma / mode_cnt),
        static_cast<float>(sumb / mode_cnt)
    };
    const float tol = static_cast<float>(std::clamp(bg_oklab_tol, 0.01, 0.30));
    const float tol2 = tol * tol;

    std::queue<std::pair<int, int>> q;
    auto try_seed = [&](int x, int y) {
        const size_t idx = static_cast<size_t>(y) * w + x;
        if (!fg[idx]) return;
        const Oklab lab = rgb8_to_oklab(img[idx * 4], img[idx * 4 + 1], img[idx * 4 + 2]);
        if (oklab_dist2(lab, bg_lab) <= tol2) {
            fg[idx] = 0;
            q.push({x, y});
        }
    };
    for (int x = 0; x < w; ++x) { try_seed(x, 0); try_seed(x, h - 1); }
    for (int y = 1; y < h - 1; ++y) { try_seed(0, y); try_seed(w - 1, y); }

    const int dx4[4] = {1, -1, 0, 0};
    const int dy4[4] = {0, 0, 1, -1};
    while (!q.empty()) {
        const auto [cx, cy] = q.front();
        q.pop();
        for (int d = 0; d < 4; ++d) {
            const int nx = cx + dx4[d];
            const int ny = cy + dy4[d];
            if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
            const size_t nidx = static_cast<size_t>(ny) * w + nx;
            if (!fg[nidx]) continue;
            const Oklab lab = rgb8_to_oklab(img[nidx * 4], img[nidx * 4 + 1], img[nidx * 4 + 2]);
            if (oklab_dist2(lab, bg_lab) <= tol2) {
                fg[nidx] = 0;
                q.push({nx, ny});
            }
        }
    }
    return fg;
}

// Foreground-masked 3x3 median filter (kills 1px AA/JPEG ringing while keeping crisp facets).
void apply_median_3x3_fg(const std::vector<uint8_t>& src,
                         const std::vector<uint8_t>& fg,
                         int w,
                         int h,
                         std::vector<uint8_t>& dst) {
    dst = src;
    uint8_t rs[9], gs[9], bs[9];
    for (int y = 0; y < h; ++y) {
        const int y0 = std::max(0, y - 1);
        const int y1 = std::min(h - 1, y + 1);
        for (int x = 0; x < w; ++x) {
            const size_t idx = static_cast<size_t>(y) * w + x;
            if (!fg[idx]) continue;
            const int x0 = std::max(0, x - 1);
            const int x1 = std::min(w - 1, x + 1);
            int n = 0;
            for (int ny = y0; ny <= y1; ++ny) {
                for (int nx = x0; nx <= x1; ++nx) {
                    const size_t nidx = static_cast<size_t>(ny) * w + nx;
                    if (!fg[nidx]) continue;
                    rs[n] = src[nidx * 4 + 0];
                    gs[n] = src[nidx * 4 + 1];
                    bs[n] = src[nidx * 4 + 2];
                    ++n;
                }
            }
            if (n >= 3) {
                const int mid = n / 2;
                std::nth_element(rs, rs + mid, rs + n);
                std::nth_element(gs, gs + mid, gs + n);
                std::nth_element(bs, bs + mid, bs + n);
                dst[idx * 4 + 0] = rs[mid];
                dst[idx * 4 + 1] = gs[mid];
                dst[idx * 4 + 2] = bs[mid];
            }
        }
    }
}

// Foreground-masked edge-preserving bilateral filter using Oklab color distance.
void apply_bilateral_fg(const std::vector<uint8_t>& src,
                        const std::vector<uint8_t>& fg,
                        int w,
                        int h,
                        int radius,
                        double sigma_color,
                        double sigma_space,
                        std::vector<uint8_t>& dst) {
    const int rad = std::clamp(radius, 1, 4);
    const size_t npix = static_cast<size_t>(w) * static_cast<size_t>(h);
    dst = src;

    std::vector<Oklab> lab(npix);
    for (size_t i = 0; i < npix; ++i) {
        if (fg[i]) {
            lab[i] = rgb8_to_oklab(src[i * 4 + 0], src[i * 4 + 1], src[i * 4 + 2]);
        }
    }

    const int ksize = 2 * rad + 1;
    std::vector<float> spatial_w(static_cast<size_t>(ksize * ksize), 1.0f);
    const float inv_2ss2 = 1.0f / static_cast<float>(2.0 * std::max(0.25, sigma_space) * std::max(0.25, sigma_space));
    const float inv_2sc2 = 1.0f / static_cast<float>(2.0 * std::max(0.005, sigma_color) * std::max(0.005, sigma_color));

    for (int dy = -rad; dy <= rad; ++dy) {
        for (int dx = -rad; dx <= rad; ++dx) {
            const float d2 = static_cast<float>(dx * dx + dy * dy);
            spatial_w[static_cast<size_t>((dy + rad) * ksize + (dx + rad))] = std::exp(-d2 * inv_2ss2);
        }
    }

    for (int y = 0; y < h; ++y) {
        const int y0 = std::max(0, y - rad);
        const int y1 = std::min(h - 1, y + rad);
        for (int x = 0; x < w; ++x) {
            const size_t idx = static_cast<size_t>(y) * w + x;
            if (!fg[idx]) continue;
            const Oklab c_lab = lab[idx];
            const int x0 = std::max(0, x - rad);
            const int x1 = std::min(w - 1, x + rad);

            float sr = 0.0f, sg = 0.0f, sb = 0.0f, wsum = 0.0f;
            for (int ny = y0; ny <= y1; ++ny) {
                const int ky = (ny - y + rad) * ksize;
                for (int nx = x0; nx <= x1; ++nx) {
                    const size_t nidx = static_cast<size_t>(ny) * w + nx;
                    if (!fg[nidx]) continue;
                    const float cd2 = oklab_dist2(c_lab, lab[nidx]);
                    const float weight = spatial_w[static_cast<size_t>(ky + (nx - x + rad))] *
                                         std::exp(-cd2 * inv_2sc2);
                    sr += weight * static_cast<float>(src[nidx * 4 + 0]);
                    sg += weight * static_cast<float>(src[nidx * 4 + 1]);
                    sb += weight * static_cast<float>(src[nidx * 4 + 2]);
                    wsum += weight;
                }
            }
            if (wsum > 1e-6f) {
                dst[idx * 4 + 0] = static_cast<uint8_t>(std::clamp(std::lround(sr / wsum), 0L, 255L));
                dst[idx * 4 + 1] = static_cast<uint8_t>(std::clamp(std::lround(sg / wsum), 0L, 255L));
                dst[idx * 4 + 2] = static_cast<uint8_t>(std::clamp(std::lround(sb / wsum), 0L, 255L));
            }
        }
    }
}

uint32_t xorshift32(uint32_t& state) noexcept {
    uint32_t x = state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    state = x;
    return x;
}

// Raster-space binary 3x3 morphological dilation (optionally constrained to clamp_mask).
void morph_dilate_3x3(const std::vector<uint8_t>& src,
                      int w,
                      int h,
                      const std::vector<uint8_t>* clamp_mask,
                      std::vector<uint8_t>& dst) {
    dst.assign(src.size(), 0);
    for (int y = 0; y < h; ++y) {
        const int y0 = std::max(0, y - 1);
        const int y1 = std::min(h - 1, y + 1);
        for (int x = 0; x < w; ++x) {
            const size_t idx = static_cast<size_t>(y) * w + x;
            if (clamp_mask && !(*clamp_mask)[idx]) continue;
            if (src[idx]) {
                dst[idx] = 1;
                continue;
            }
            const int x0 = std::max(0, x - 1);
            const int x1 = std::min(w - 1, x + 1);
            uint8_t hit = 0;
            for (int ny = y0; ny <= y1 && !hit; ++ny) {
                for (int nx = x0; nx <= x1; ++nx) {
                    if (src[static_cast<size_t>(ny) * w + nx]) {
                        hit = 1;
                        break;
                    }
                }
            }
            dst[idx] = hit;
        }
    }
}

void morph_erode_3x3(const std::vector<uint8_t>& src,
                     int w,
                     int h,
                     std::vector<uint8_t>& dst) {
    dst.assign(src.size(), 0);
    for (int y = 1; y < h - 1; ++y) {
        for (int x = 1; x < w - 1; ++x) {
            const size_t idx = static_cast<size_t>(y) * w + x;
            if (!src[idx]) continue;
            uint8_t keep = 1;
            for (int dy = -1; dy <= 1 && keep; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (!src[static_cast<size_t>(y + dy) * w + (x + dx)]) {
                        keep = 0;
                        break;
                    }
                }
            }
            dst[idx] = keep;
        }
    }
}

void morph_close_mask(std::vector<uint8_t>& mask,
                      int w,
                      int h,
                      int passes,
                      const std::vector<uint8_t>* clamp_mask) {
    if (passes <= 0) return;
    std::vector<uint8_t> tmp;
    for (int i = 0; i < passes; ++i) {
        morph_dilate_3x3(mask, w, h, clamp_mask, tmp);
        mask.swap(tmp);
    }
    for (int i = 0; i < passes; ++i) {
        morph_erode_3x3(mask, w, h, tmp);
        mask.swap(tmp);
    }
}

void morph_open_mask(std::vector<uint8_t>& mask, int w, int h, int passes) {
    if (passes <= 0) return;
    size_t orig_cnt = 0;
    for (uint8_t v : mask) orig_cnt += v;
    if (orig_cnt < 16) return;

    std::vector<uint8_t> work = mask;
    std::vector<uint8_t> tmp;
    for (int i = 0; i < passes; ++i) {
        morph_erode_3x3(work, w, h, tmp);
        work.swap(tmp);
    }
    for (int i = 0; i < passes; ++i) {
        morph_dilate_3x3(work, w, h, nullptr, tmp);
        work.swap(tmp);
    }

    size_t after_cnt = 0;
    for (uint8_t v : work) after_cnt += v;
    // Guard against wiping out thin outline/detail masks.
    if (after_cnt * 100 >= orig_cnt * 55) {
        mask.swap(work);
    }
}

// Marching squares using integer half-pixel coordinates (2*x, 2*y) so endpoints stitch exactly.
using GridPt = std::pair<int, int>;

struct GridPtHash {
    size_t operator()(const GridPt& p) const noexcept {
        const uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(p.first)) << 32) |
                             static_cast<uint64_t>(static_cast<uint32_t>(p.second));
        return std::hash<uint64_t>{}(key);
    }
};

std::vector<std::vector<GridPt>> extract_marching_squares_loops(const std::vector<uint8_t>& mask, int w, int h) {
    const int pw = w + 2;
    const int ph = h + 2;
    auto at = [&](int x, int y) -> uint8_t {
        if (x <= 0 || y <= 0 || x > w || y > h) return 0;
        return mask[static_cast<size_t>(y - 1) * w + (x - 1)];
    };

    std::unordered_map<GridPt, std::vector<GridPt>, GridPtHash> adj;
    adj.reserve(static_cast<size_t>(w + h) * 8);

    auto add_seg = [&](GridPt a, GridPt b) {
        adj[a].push_back(b);
    };

    for (int y = 0; y < ph - 1; ++y) {
        for (int x = 0; x < pw - 1; ++x) {
            const int tl = at(x, y) ? 8 : 0;
            const int tr = at(x + 1, y) ? 4 : 0;
            const int br = at(x + 1, y + 1) ? 2 : 0;
            const int bl = at(x, y + 1) ? 1 : 0;
            const int code = tl | tr | br | bl;
            if (code == 0 || code == 15) continue;

            const GridPt top{2 * x + 1, 2 * y};
            const GridPt right{2 * x + 2, 2 * y + 1};
            const GridPt bottom{2 * x + 1, 2 * y + 2};
            const GridPt left{2 * x, 2 * y + 1};

            switch (code) {
                case 1:  add_seg(bottom, left); break;
                case 2:  add_seg(right, bottom); break;
                case 3:  add_seg(right, left); break;
                case 4:  add_seg(top, right); break;
                case 5:  add_seg(top, left); add_seg(bottom, right); break; // saddle
                case 6:  add_seg(top, bottom); break;
                case 7:  add_seg(top, left); break;
                case 8:  add_seg(left, top); break;
                case 9:  add_seg(bottom, top); break;
                case 10: add_seg(left, bottom); add_seg(right, top); break; // saddle
                case 11: add_seg(right, top); break;
                case 12: add_seg(left, right); break;
                case 13: add_seg(bottom, right); break;
                case 14: add_seg(left, bottom); break;
                default: break;
            }
        }
    }

    std::vector<std::vector<GridPt>> loops;
    for (auto& kv : adj) {
        while (!kv.second.empty()) {
            const GridPt start = kv.first;
            GridPt cur = kv.second.back();
            kv.second.pop_back();

            std::vector<GridPt> loop;
            loop.push_back(start);
            size_t guard = 0;
            while (cur != start && guard < 400000) {
                loop.push_back(cur);
                auto it = adj.find(cur);
                if (it == adj.end() || it->second.empty()) break;
                const GridPt next = it->second.back();
                it->second.pop_back();
                cur = next;
                ++guard;
            }
            if (loop.size() >= 3) {
                loops.push_back(std::move(loop));
            }
        }
    }
    return loops;
}

double path_perimeter_mm(const Clipper2Lib::Path64& p) {
    if (p.size() < 2) return 0.0;
    double perim = 0.0;
    for (size_t i = 0; i < p.size(); ++i) {
        const auto& a = p[i];
        const auto& b = p[(i + 1) % p.size()];
        const double dx = static_cast<double>(b.x - a.x) / kTraceClipperScale;
        const double dy = static_cast<double>(b.y - a.y) / kTraceClipperScale;
        perim += std::hypot(dx, dy);
    }
    return perim;
}

// ============================================================================
// Corner-Aware Schneider Least-Squares Cubic Bézier Fitting
// ============================================================================

inline Vec2d v_add(Vec2d a, Vec2d b) noexcept { return {a.x + b.x, a.y + b.y}; }
inline Vec2d v_sub(Vec2d a, Vec2d b) noexcept { return {a.x - b.x, a.y - b.y}; }
inline Vec2d v_scale(Vec2d a, double s) noexcept { return {a.x * s, a.y * s}; }
inline double v_dot(Vec2d a, Vec2d b) noexcept { return a.x * b.x + a.y * b.y; }
inline double v_len2(Vec2d a) noexcept { return a.x * a.x + a.y * a.y; }
inline double v_len(Vec2d a) noexcept { return std::hypot(a.x, a.y); }

inline Vec2d v_norm(Vec2d a) noexcept {
    const double l = v_len(a);
    if (l <= 1e-12) return {1.0, 0.0};
    return {a.x / l, a.y / l};
}

struct FittedCubic {
    Vec2d p0{};
    Vec2d c1{};
    Vec2d c2{};
    Vec2d p3{};
};

inline Vec2d bezier_eval(const FittedCubic& b, double t) noexcept {
    const double u = 1.0 - t;
    const double b0 = u * u * u;
    const double b1 = 3.0 * u * u * t;
    const double b2 = 3.0 * u * t * t;
    const double b3 = t * t * t;
    return {
        b0 * b.p0.x + b1 * b.c1.x + b2 * b.c2.x + b3 * b.p3.x,
        b0 * b.p0.y + b1 * b.c1.y + b2 * b.c2.y + b3 * b.p3.y
    };
}

inline Vec2d bezier_d1(const FittedCubic& b, double t) noexcept {
    const double u = 1.0 - t;
    return {
        3.0 * u * u * (b.c1.x - b.p0.x) + 6.0 * u * t * (b.c2.x - b.c1.x) + 3.0 * t * t * (b.p3.x - b.c2.x),
        3.0 * u * u * (b.c1.y - b.p0.y) + 6.0 * u * t * (b.c2.y - b.c1.y) + 3.0 * t * t * (b.p3.y - b.c2.y)
    };
}

inline Vec2d bezier_d2(const FittedCubic& b, double t) noexcept {
    const double u = 1.0 - t;
    return {
        6.0 * u * (b.c2.x - 2.0 * b.c1.x + b.p0.x) + 6.0 * t * (b.p3.x - 2.0 * b.c2.x + b.c1.x),
        6.0 * u * (b.c2.y - 2.0 * b.c1.y + b.p0.y) + 6.0 * t * (b.p3.y - 2.0 * b.c2.y + b.c1.y)
    };
}

FittedCubic generate_bezier(const std::vector<Vec2d>& d,
                            size_t first,
                            size_t last,
                            const std::vector<double>& u,
                            Vec2d t_hat1,
                            Vec2d t_hat2) {
    const size_t n = last - first + 1;
    double C[2][2] = {{0.0, 0.0}, {0.0, 0.0}};
    double X[2] = {0.0, 0.0};

    const Vec2d p0 = d[first];
    const Vec2d p3 = d[last];

    for (size_t i = 0; i < n; ++i) {
        const double t = u[i];
        const double omt = 1.0 - t;
        const double b0 = omt * omt * omt;
        const double b1 = 3.0 * omt * omt * t;
        const double b2 = 3.0 * omt * t * t;
        const double b3 = t * t * t;

        const Vec2d a1 = v_scale(t_hat1, b1);
        const Vec2d a2 = v_scale(t_hat2, b2);

        C[0][0] += v_dot(a1, a1);
        C[0][1] += v_dot(a1, a2);
        C[1][0] = C[0][1];
        C[1][1] += v_dot(a2, a2);

        const Vec2d base{
            p0.x * (b0 + b1) + p3.x * (b2 + b3),
            p0.y * (b0 + b1) + p3.y * (b2 + b3)
        };
        const Vec2d tmp = v_sub(d[first + i], base);
        X[0] += v_dot(a1, tmp);
        X[1] += v_dot(a2, tmp);
    }

    const double det_C0_C1 = C[0][0] * C[1][1] - C[1][0] * C[0][1];
    const double det_C0_X  = C[0][0] * X[1]    - C[1][0] * X[0];
    const double det_X_C1  = X[0]    * C[1][1] - X[1]    * C[0][1];

    double alpha_l = (std::abs(det_C0_C1) > 1e-12) ? (det_X_C1 / det_C0_C1) : 0.0;
    double alpha_r = (std::abs(det_C0_C1) > 1e-12) ? (det_C0_X / det_C0_C1) : 0.0;

    const double seg_len = v_len(v_sub(p3, p0));
    const double eps = 1e-6 * std::max(seg_len, 1e-4);
    // Wu-Barsky heuristic fallback if handles invert or blow up
    if (alpha_l < eps || alpha_r < eps || alpha_l > seg_len * 2.5 || alpha_r > seg_len * 2.5) {
        const double dist = seg_len / 3.0;
        return {p0, v_add(p0, v_scale(t_hat1, dist)), v_add(p3, v_scale(t_hat2, dist)), p3};
    }

    return {
        p0,
        v_add(p0, v_scale(t_hat1, alpha_l)),
        v_add(p3, v_scale(t_hat2, alpha_r)),
        p3
    };
}

double compute_max_error(const std::vector<Vec2d>& d,
                         size_t first,
                         size_t last,
                         const FittedCubic& bez,
                         const std::vector<double>& u,
                         size_t& out_split_idx) {
    double max_d2 = 0.0;
    out_split_idx = (first + last) / 2;
    for (size_t i = first + 1; i < last; ++i) {
        const Vec2d q = bezier_eval(bez, u[i - first]);
        const double d2 = v_len2(v_sub(q, d[i]));
        if (d2 >= max_d2) {
            max_d2 = d2;
            out_split_idx = i;
        }
    }
    return max_d2;
}

void reparameterize_newton(const std::vector<Vec2d>& d,
                           size_t first,
                           size_t last,
                           const FittedCubic& bez,
                           std::vector<double>& u) {
    const size_t n = last - first + 1;
    for (size_t i = 1; i + 1 < n; ++i) {
        const double t = u[i];
        const Vec2d q = bezier_eval(bez, t);
        const Vec2d q1 = bezier_d1(bez, t);
        const Vec2d q2 = bezier_d2(bez, t);
        const Vec2d diff = v_sub(q, d[first + i]);
        const double num = v_dot(diff, q1);
        const double den = v_dot(q1, q1) + v_dot(diff, q2);
        if (std::abs(den) > 1e-12) {
            u[i] = std::clamp(t - num / den, 0.0, 1.0);
        }
    }
}

Vec2d estimate_center_tangent(const std::vector<Vec2d>& d, size_t center) noexcept {
    const Vec2d v1 = v_sub(d[center - 1], d[center]);
    const Vec2d v2 = v_sub(d[center], d[center + 1]);
    Vec2d avg{(v1.x + v2.x) * 0.5, (v1.y + v2.y) * 0.5};
    if (v_len2(avg) <= 1e-12) {
        avg = v_sub(d[center - 1], d[center + 1]);
    }
    return v_norm(avg);
}

void fit_cubic_span_recursive(const std::vector<Vec2d>& d,
                              size_t first,
                              size_t last,
                              Vec2d t_hat1,
                              Vec2d t_hat2,
                              double err_sq,
                              int depth,
                              std::vector<CubicSegment>& out) {
    const size_t n = last - first + 1;
    if (n <= 2) {
        out.push_back({d[first], d[last], d[last], true});
        return;
    }

    // Straight-line shortcut: keep flat edges strictly straight instead of adding noisy cubic handles.
    {
        const Vec2d p0 = d[first];
        const Vec2d p3 = d[last];
        const Vec2d chord = v_sub(p3, p0);
        const double chord_len2 = v_len2(chord);
        double max_line_d2 = 0.0;
        if (chord_len2 > 1e-12) {
            for (size_t i = first + 1; i < last; ++i) {
                const Vec2d rel = v_sub(d[i], p0);
                const double proj = std::clamp(v_dot(rel, chord) / chord_len2, 0.0, 1.0);
                const Vec2d closest = v_add(p0, v_scale(chord, proj));
                max_line_d2 = std::max(max_line_d2, v_len2(v_sub(d[i], closest)));
            }
        } else {
            for (size_t i = first + 1; i < last; ++i) {
                max_line_d2 = std::max(max_line_d2, v_len2(v_sub(d[i], p0)));
            }
        }
        if (max_line_d2 <= err_sq * 0.72) {
            out.push_back({p0, p3, p3, true});
            return;
        }
    }

    // Chord-length parameterization
    std::vector<double> u(n, 0.0);
    for (size_t i = 1; i < n; ++i) {
        u[i] = u[i - 1] + v_len(v_sub(d[first + i], d[first + i - 1]));
    }
    const double total_len = u.back();
    if (total_len <= 1e-9) {
        out.push_back({d[first], d[last], d[last], true});
        return;
    }
    for (size_t i = 1; i < n; ++i) u[i] /= total_len;
    u.back() = 1.0;

    FittedCubic bez = generate_bezier(d, first, last, u, t_hat1, t_hat2);
    size_t split_idx = (first + last) / 2;
    double max_err = compute_max_error(d, first, last, bez, u, split_idx);

    if (max_err <= err_sq) {
        out.push_back({bez.c1, bez.c2, bez.p3, false});
        return;
    }

    // Reparameterization polish when error is within 4x threshold
    if (max_err < err_sq * 4.0) {
        for (int iter = 0; iter < 4; ++iter) {
            reparameterize_newton(d, first, last, bez, u);
            bez = generate_bezier(d, first, last, u, t_hat1, t_hat2);
            max_err = compute_max_error(d, first, last, bez, u, split_idx);
            if (max_err <= err_sq) {
                out.push_back({bez.c1, bez.c2, bez.p3, false});
                return;
            }
        }
    }

    if (depth >= 10 || split_idx <= first || split_idx >= last) {
        out.push_back({bez.c1, bez.c2, bez.p3, false});
        return;
    }

    const Vec2d t_center = estimate_center_tangent(d, split_idx);
    fit_cubic_span_recursive(d, first, split_idx, t_hat1, t_center, err_sq, depth + 1, out);
    fit_cubic_span_recursive(d, split_idx, last, v_scale(t_center, -1.0), t_hat2, err_sq, depth + 1, out);
}

SubPath fit_closed_contour_to_cubics(const Clipper2Lib::Path64& path,
                                          double pixel_mm,
                                          bool preserve_corners,
                                          double corner_angle_deg,
                                          double bezier_error_mm) {
    SubPath sp;
    sp.closed = true;

    // Very light de-jitter simplification before corner detection & Schneider fitting
    const double dejitter_eps = std::max(0.015, pixel_mm * 0.30) * kTraceClipperScale;
    Clipper2Lib::Path64 clean = Clipper2Lib::SimplifyPath(path, dejitter_eps, true);
    if (clean.size() < 3) clean = path;

    std::vector<Vec2d> pts;
    pts.reserve(clean.size());
    for (const auto& pt : clean) {
        const Vec2d p{
            static_cast<double>(pt.x) / kTraceClipperScale,
            static_cast<double>(pt.y) / kTraceClipperScale
        };
        if (pts.empty() || v_len2(v_sub(p, pts.back())) > 1e-8) {
            pts.push_back(p);
        }
    }
    if (pts.size() >= 2 && v_len2(v_sub(pts.front(), pts.back())) <= 1e-8) {
        pts.pop_back();
    }
    const size_t n = pts.size();
    if (n < 3) return sp;

    // Tiny triangles/quads stay straight lines
    if (n <= 4) {
        sp.start = pts[0];
        for (size_t i = 1; i < n; ++i) {
            sp.segments.push_back({pts[i - 1], pts[i], pts[i], true});
        }
        return sp;
    }

    // Windowed turning-angle corner detection
    struct SplitPt {
        size_t idx = 0;
        bool is_corner = false;
    };
    std::vector<SplitPt> splits;

    if (preserve_corners) {
        const double thresh_rad = std::clamp(corner_angle_deg, 15.0, 140.0) * (kPi / 180.0);
        const double window_mm = std::max(0.45, pixel_mm * 2.2);
        std::vector<double> angles(n, 0.0);

        auto step_back = [&](size_t i) -> Vec2d {
            double acc = 0.0;
            size_t cur = i;
            const size_t max_steps = std::min<size_t>(5, n / 4 + 1);
            for (size_t s = 0; s < max_steps; ++s) {
                const size_t prev = (cur + n - 1) % n;
                acc += v_len(v_sub(pts[cur], pts[prev]));
                cur = prev;
                if (acc >= window_mm) break;
            }
            return v_sub(pts[i], pts[cur]);
        };
        auto step_fwd = [&](size_t i) -> Vec2d {
            double acc = 0.0;
            size_t cur = i;
            const size_t max_steps = std::min<size_t>(5, n / 4 + 1);
            for (size_t s = 0; s < max_steps; ++s) {
                const size_t next = (cur + 1) % n;
                acc += v_len(v_sub(pts[next], pts[cur]));
                cur = next;
                if (acc >= window_mm) break;
            }
            return v_sub(pts[cur], pts[i]);
        };

        for (size_t i = 0; i < n; ++i) {
            const Vec2d vin = v_norm(step_back(i));
            const Vec2d vout = v_norm(step_fwd(i));
            const double c = std::clamp(v_dot(vin, vout), -1.0, 1.0);
            angles[i] = std::acos(c);
        }

        // Keep local maxima exceeding corner threshold
        for (size_t i = 0; i < n; ++i) {
            if (angles[i] < thresh_rad) continue;
            const double a_p1 = angles[(i + n - 1) % n];
            const double a_p2 = angles[(i + n - 2) % n];
            const double a_n1 = angles[(i + 1) % n];
            const double a_n2 = angles[(i + 2) % n];
            if (angles[i] >= a_p1 && angles[i] >= a_p2 && angles[i] > a_n1 && angles[i] >= a_n2) {
                splits.push_back({i, true});
            }
        }
    }

    // Smooth closed loop (0 corners) or teardrop (1 corner): add G1 extremal split points
    if (splits.empty()) {
        size_t i_minx = 0, i_maxx = 0, i_miny = 0, i_maxy = 0;
        for (size_t i = 1; i < n; ++i) {
            if (pts[i].x < pts[i_minx].x) i_minx = i;
            if (pts[i].x > pts[i_maxx].x) i_maxx = i;
            if (pts[i].y < pts[i_miny].y) i_miny = i;
            if (pts[i].y > pts[i_maxy].y) i_maxy = i;
        }
        std::vector<size_t> cand = {i_minx, i_miny, i_maxx, i_maxy};
        std::sort(cand.begin(), cand.end());
        cand.erase(std::unique(cand.begin(), cand.end()), cand.end());
        for (size_t idx : cand) splits.push_back({idx, false});
        if (splits.size() < 2) {
            splits.clear();
            splits.push_back({0, false});
            splits.push_back({n / 2, false});
        }
    } else if (splits.size() == 1) {
        const size_t c0 = splits[0].idx;
        size_t far_idx = (c0 + n / 2) % n;
        double best_d2 = -1.0;
        for (size_t i = 0; i < n; ++i) {
            if (i == c0) continue;
            const double d2 = v_len2(v_sub(pts[i], pts[c0]));
            if (d2 > best_d2) {
                best_d2 = d2;
                far_idx = i;
            }
        }
        splits.push_back({far_idx, false});
        std::sort(splits.begin(), splits.end(), [](const SplitPt& a, const SplitPt& b) {
            return a.idx < b.idx;
        });
    }

    const double err = std::max(0.02, bezier_error_mm);
    const double err_sq = err * err;

    sp.start = pts[splits[0].idx];
    const size_t num_spans = splits.size();
    for (size_t s = 0; s < num_spans; ++s) {
        const SplitPt a = splits[s];
        const SplitPt b = splits[(s + 1) % num_spans];

        std::vector<Vec2d> span;
        size_t cur = a.idx;
        span.push_back(pts[cur]);
        size_t guard = 0;
        while (cur != b.idx && guard <= n) {
            cur = (cur + 1) % n;
            span.push_back(pts[cur]);
            ++guard;
        }
        if (span.size() < 2) continue;

        // Compute endpoint unit tangents (G1 continuous across smooth splits, one-sided at corners)
        Vec2d t_hat1{};
        if (a.is_corner) {
            const size_t k = std::min<size_t>(2, span.size() - 1);
            t_hat1 = v_norm(v_sub(span[k], span[0]));
        } else {
            const Vec2d prev_p = pts[(a.idx + n - 1) % n];
            const Vec2d next_p = pts[(a.idx + 1) % n];
            t_hat1 = v_norm(v_sub(next_p, prev_p));
        }

        Vec2d t_hat2{};
        if (b.is_corner) {
            const size_t k = std::min<size_t>(2, span.size() - 1);
            t_hat2 = v_norm(v_sub(span[span.size() - 1 - k], span.back()));
        } else {
            const Vec2d prev_p = pts[(b.idx + n - 1) % n];
            const Vec2d next_p = pts[(b.idx + 1) % n];
            t_hat2 = v_norm(v_sub(prev_p, next_p));
        }

        fit_cubic_span_recursive(span, 0, span.size() - 1, t_hat1, t_hat2, err_sq, 0, sp.segments);
    }

    return sp;
}

VectorPath paths64_to_vector_path(const Clipper2Lib::Paths64& paths,
                                       CurveMode curve_mode,
                                       double pixel_mm,
                                       bool preserve_corners,
                                       double corner_angle_deg,
                                       double bezier_error_mm) {
    VectorPath vp;
    vp.subpaths.reserve(paths.size());
    for (const auto& path : paths) {
        if (path.size() < 3) continue;
        if (curve_mode == CurveMode::CubicBezier) {
            SubPath sp = fit_closed_contour_to_cubics(
                path, pixel_mm, preserve_corners, corner_angle_deg, bezier_error_mm);
            if (!sp.segments.empty()) {
                vp.subpaths.push_back(std::move(sp));
            }
        } else {
            SubPath sp;
            sp.start = {
                static_cast<double>(path[0].x) / kTraceClipperScale,
                static_cast<double>(path[0].y) / kTraceClipperScale
            };
            sp.closed = true;
            sp.segments.reserve(path.size() - 1);
            Vec2d prev = sp.start;
            for (size_t i = 1; i < path.size(); ++i) {
                const Vec2d curr{
                    static_cast<double>(path[i].x) / kTraceClipperScale,
                    static_cast<double>(path[i].y) / kTraceClipperScale
                };
                sp.segments.push_back({prev, curr, curr, true});
                prev = curr;
            }
            vp.subpaths.push_back(std::move(sp));
        }
    }
    return vp;
}

} // namespace

TraceOptions make_trace_options(TracePreset preset) {
    TraceOptions opts;
    opts.preset = preset;
    switch (preset) {
        case TracePreset::FlatVector:
            opts.max_colors = 12;
            opts.max_image_dim = 1024;
            opts.pre_filter = PreFilterMode::Bilateral;
            opts.bilateral_radius = 2;
            opts.bilateral_sigma_color = 0.08;
            opts.bilateral_sigma_space = 2.0;
            opts.oklab_merge_dist = 0.035;
            opts.morph_close_px = 1;
            opts.morph_open_px = 0;
            opts.min_region_area_mm2 = 0.35;
            opts.satellite_min_mm2 = 0.50;
            opts.curve_mode = CurveMode::CubicBezier;
            opts.preserve_corners = true;
            opts.simplify_tolerance_mm = 0.14;
            opts.corner_angle_deg = 48.0;
            opts.bezier_error_mm = 0.22;
            opts.backing_silhouette = true;
            opts.auto_backing_color = true;
            opts.seam_trap_mm = 0.12;
            opts.subtract_overlaps = false;
            opts.overlap_comp_mm = 0.0;
            break;

        case TracePreset::LowPoly:
            opts.max_colors = 12;
            opts.max_image_dim = 1024;
            opts.pre_filter = PreFilterMode::Median3x3;
            opts.oklab_merge_dist = 0.030;
            opts.morph_close_px = 1;
            opts.morph_open_px = 0;
            opts.min_region_area_mm2 = 0.35;
            opts.satellite_min_mm2 = 0.40;
            opts.curve_mode = CurveMode::StraightLines;
            opts.preserve_corners = true;
            opts.simplify_tolerance_mm = 0.18;
            opts.backing_silhouette = true;
            opts.auto_backing_color = true;
            opts.seam_trap_mm = 0.0;
            opts.subtract_overlaps = false;
            opts.overlap_comp_mm = 0.0;
            break;

        case TracePreset::BadgeSticker:
            opts.max_colors = 10;
            opts.max_image_dim = 1024;
            opts.pre_filter = PreFilterMode::Bilateral;
            opts.bilateral_radius = 2;
            opts.bilateral_sigma_color = 0.085;
            opts.bilateral_sigma_space = 2.0;
            opts.oklab_merge_dist = 0.040;
            opts.morph_close_px = 1;
            opts.morph_open_px = 1;
            opts.min_region_area_mm2 = 0.50;
            opts.satellite_min_mm2 = 0.80;
            opts.curve_mode = CurveMode::CubicBezier;
            opts.preserve_corners = true;
            opts.simplify_tolerance_mm = 0.14;
            opts.corner_angle_deg = 42.0;
            opts.bezier_error_mm = 0.18;
            opts.backing_silhouette = true;
            opts.auto_backing_color = true;
            opts.seam_trap_mm = 0.15;
            opts.subtract_overlaps = false;
            opts.overlap_comp_mm = 0.0;
            break;

        case TracePreset::Embroidery:
            opts.max_colors = 8;
            opts.max_image_dim = 768;
            opts.pre_filter = PreFilterMode::Bilateral;
            opts.bilateral_radius = 2;
            opts.bilateral_sigma_color = 0.095;
            opts.bilateral_sigma_space = 2.2;
            opts.oklab_merge_dist = 0.050;
            opts.morph_close_px = 1;
            opts.morph_open_px = 1;
            opts.min_region_area_mm2 = 1.50;
            opts.satellite_min_mm2 = 2.50;
            opts.curve_mode = CurveMode::CubicBezier;
            opts.preserve_corners = true;
            opts.simplify_tolerance_mm = 0.20;
            opts.corner_angle_deg = 45.0;
            opts.bezier_error_mm = 0.25;
            opts.backing_silhouette = false;
            opts.auto_backing_color = false;
            opts.seam_trap_mm = 0.0;
            opts.subtract_overlaps = true;
            opts.overlap_comp_mm = 0.25;
            break;
    }
    return opts;
}

const char* trace_preset_name(TracePreset preset) noexcept {
    switch (preset) {
        case TracePreset::FlatVector:   return "flat_vector";
        case TracePreset::LowPoly:      return "low_poly";
        case TracePreset::BadgeSticker: return "badge";
        case TracePreset::Embroidery:   return "embroidery";
    }
    return "flat_vector";
}

bool parse_trace_preset(const std::string& name, TracePreset& out) noexcept {
    std::string low;
    low.reserve(name.size());
    for (char c : name) {
        low.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    if (low == "flat_vector" || low == "flat" || low == "vector") {
        out = TracePreset::FlatVector;
        return true;
    }
    if (low == "low_poly" || low == "lowpoly" || low == "poly" || low == "another_world" || low == "geometric") {
        out = TracePreset::LowPoly;
        return true;
    }
    if (low == "badge" || low == "sticker" || low == "badge_sticker" || low == "emblem") {
        out = TracePreset::BadgeSticker;
        return true;
    }
    if (low == "embroidery" || low == "stitch" || low == "patch") {
        out = TracePreset::Embroidery;
        return true;
    }
    return false;
}

TraceResult trace_rgba(const uint8_t* rgba,
                                int width,
                                int height,
                                const TraceOptions& opts) {
    TraceResult result;
    if (!rgba || width < 4 || height < 4) {
        result.error = "Invalid image dimensions for tracing.";
        return result;
    }

    // 1. Alpha-aware downscale (default cap 1024px, clamped 64..2048)
    std::vector<uint8_t> img;
    int w = 0, h = 0;
    result.source_width_px = width;
    result.source_height_px = height;
    downscale_rgba(rgba, width, height, std::clamp(opts.max_image_dim, 64, 2048), img, w, h);
    result.traced_width_px = w;
    result.traced_height_px = h;
    const size_t npix = static_cast<size_t>(w) * static_cast<size_t>(h);

    // 2. Pre-quantization foreground isolation (alpha + border-connected backdrop BFS in Oklab)
    std::vector<uint8_t> fg_mask = build_foreground_mask(
        img, w, h, opts.remove_background, opts.bg_oklab_tolerance);

    size_t fg_count = 0;
    for (uint8_t v : fg_mask) fg_count += v;
    if (fg_count < 4) {
        result.error = "No foreground pixels remained after background removal.";
        return result;
    }

    // 3. Foreground-masked edge-preserving pre-filter
    std::vector<uint8_t> filtered;
    switch (opts.pre_filter) {
        case PreFilterMode::None:
            filtered = img;
            break;
        case PreFilterMode::Median3x3:
            apply_median_3x3_fg(img, fg_mask, w, h, filtered);
            break;
        case PreFilterMode::Bilateral:
            apply_bilateral_fg(img, fg_mask, w, h,
                               opts.bilateral_radius,
                               opts.bilateral_sigma_color,
                               opts.bilateral_sigma_space,
                               filtered);
            break;
    }

    // Convert filtered foreground pixels to Oklab
    std::vector<Oklab> lab_pixels(npix);
    for (size_t i = 0; i < npix; ++i) {
        if (fg_mask[i]) {
            lab_pixels[i] = rgb8_to_oklab(filtered[i * 4 + 0], filtered[i * 4 + 1], filtered[i * 4 + 2]);
        }
    }

    // 4. Oklab palette quantization (locked palette OR K-means++ with 2 restarts)
    const bool has_locked_palette = !opts.locked_palette.empty();
    std::vector<Oklab> centroids;
    std::vector<RGB8> locked_rgb8;
    int K = 0;

    if (has_locked_palette) {
        K = static_cast<int>(std::min<size_t>(opts.locked_palette.size(), 64));
        centroids.reserve(static_cast<size_t>(K));
        locked_rgb8.reserve(static_cast<size_t>(K));
        for (int k = 0; k < K; ++k) {
            const RGB8 rgb = color_rgba_to_rgb8(opts.locked_palette[static_cast<size_t>(k)]);
            locked_rgb8.push_back(rgb);
            centroids.push_back(rgb8_to_oklab(rgb.r, rgb.g, rgb.b));
        }
    } else {
        std::vector<Oklab> samples;
        const size_t stride = std::max<size_t>(1, fg_count / 32768);
        samples.reserve(std::min<size_t>(fg_count, 32768));
        size_t seen = 0;
        for (size_t i = 0; i < npix; ++i) {
            if (!fg_mask[i]) continue;
            if ((seen % stride) == 0) {
                samples.push_back(lab_pixels[i]);
            }
            ++seen;
        }

        const int target_k = std::min<int>(std::clamp(opts.max_colors, 2, 32),
                                           static_cast<int>(samples.size()));

        double best_inertia = std::numeric_limits<double>::max();
        std::vector<Oklab> best_centroids;

        constexpr uint32_t kSeeds[2] = {0xE475717Cu, 0x9E3779B9u};
        for (int restart = 0; restart < 2; ++restart) {
            uint32_t rng = kSeeds[restart];
            std::vector<Oklab> cur;
            cur.reserve(static_cast<size_t>(target_k));
            cur.push_back(samples[xorshift32(rng) % samples.size()]);

            std::vector<float> min_d2(samples.size(), std::numeric_limits<float>::max());
            for (int k = 1; k < target_k; ++k) {
                double total_d2 = 0.0;
                for (size_t i = 0; i < samples.size(); ++i) {
                    const float d2 = oklab_dist2(samples[i], cur.back());
                    if (d2 < min_d2[i]) min_d2[i] = d2;
                    total_d2 += min_d2[i];
                }
                if (total_d2 < 1e-7) break;
                const double r = (static_cast<double>(xorshift32(rng)) / 4294967296.0) * total_d2;
                double acc = 0.0;
                size_t chosen = samples.size() - 1;
                for (size_t i = 0; i < samples.size(); ++i) {
                    acc += min_d2[i];
                    if (acc >= r) { chosen = i; break; }
                }
                cur.push_back(samples[chosen]);
            }

            const int cur_k = static_cast<int>(cur.size());
            double inertia = 0.0;
            for (int iter = 0; iter < 15; ++iter) {
                std::vector<double> sL(cur_k, 0.0), sa(cur_k, 0.0), sb(cur_k, 0.0);
                std::vector<size_t> cnt(cur_k, 0);
                inertia = 0.0;
                for (const auto& s : samples) {
                    int best = 0;
                    float best_d = std::numeric_limits<float>::max();
                    for (int k = 0; k < cur_k; ++k) {
                        const float d = oklab_dist2(s, cur[static_cast<size_t>(k)]);
                        if (d < best_d) { best_d = d; best = k; }
                    }
                    inertia += best_d;
                    sL[static_cast<size_t>(best)] += s.L;
                    sa[static_cast<size_t>(best)] += s.a;
                    sb[static_cast<size_t>(best)] += s.b;
                    cnt[static_cast<size_t>(best)] += 1;
                }
                float max_shift2 = 0.0f;
                for (int k = 0; k < cur_k; ++k) {
                    if (cnt[static_cast<size_t>(k)] > 0) {
                        const Oklab next{
                            static_cast<float>(sL[static_cast<size_t>(k)] / cnt[static_cast<size_t>(k)]),
                            static_cast<float>(sa[static_cast<size_t>(k)] / cnt[static_cast<size_t>(k)]),
                            static_cast<float>(sb[static_cast<size_t>(k)] / cnt[static_cast<size_t>(k)])
                        };
                        max_shift2 = std::max(max_shift2, oklab_dist2(cur[static_cast<size_t>(k)], next));
                        cur[static_cast<size_t>(k)] = next;
                    }
                }
                if (max_shift2 < 1e-8f) break;
            }

            if (inertia < best_inertia) {
                best_inertia = inertia;
                best_centroids = std::move(cur);
            }
        }

        centroids = std::move(best_centroids);
        K = static_cast<int>(centroids.size());
    }

    // Assign all foreground pixels to nearest Oklab centroid (-1 = background)
    std::vector<int16_t> labels(npix, -1);
    for (size_t i = 0; i < npix; ++i) {
        if (!fg_mask[i]) continue;
        const Oklab p = lab_pixels[i];
        int best = 0;
        float best_d = std::numeric_limits<float>::max();
        for (int k = 0; k < K; ++k) {
            const float d = oklab_dist2(p, centroids[static_cast<size_t>(k)]);
            if (d < best_d) { best_d = d; best = k; }
        }
        labels[i] = static_cast<int16_t>(best);
    }

    // 5. Gentle 1-pass foreground-only 3x3 majority cleanup (removes 1px isolated fringe specks
    //    without eroding 2px thin details or deleting foreground into background).
    {
        std::vector<int16_t> tmp_labels = labels;
        std::vector<int> counts(static_cast<size_t>(K), 0);
        for (int y = 1; y < h - 1; ++y) {
            for (int x = 1; x < w - 1; ++x) {
                const size_t idx = static_cast<size_t>(y) * w + x;
                const int16_t cur = labels[idx];
                if (cur < 0) continue;

                int cur_cnt = 0;
                int fg_nb = 0;
                int16_t touched[9];
                int touched_n = 0;
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int16_t nb = labels[static_cast<size_t>(y + dy) * w + (x + dx)];
                        if (nb < 0) continue;
                        ++fg_nb;
                        if (counts[static_cast<size_t>(nb)] == 0) {
                            touched[touched_n++] = nb;
                        }
                        counts[static_cast<size_t>(nb)]++;
                        if (nb == cur) ++cur_cnt;
                    }
                }
                if (cur_cnt <= 2 && fg_nb >= 4) {
                    int16_t best_lbl = cur;
                    int best_c = cur_cnt;
                    for (int t = 0; t < touched_n; ++t) {
                        const int16_t lbl = touched[t];
                        if (counts[static_cast<size_t>(lbl)] > best_c) {
                            best_c = counts[static_cast<size_t>(lbl)];
                            best_lbl = lbl;
                        }
                    }
                    tmp_labels[idx] = best_lbl;
                }
                for (int t = 0; t < touched_n; ++t) {
                    counts[static_cast<size_t>(touched[t])] = 0;
                }
            }
        }
        labels.swap(tmp_labels);
    }

    // 6. Merge clusters that are nearly identical in Oklab (skipped for locked palettes)
    std::vector<int16_t> remap(static_cast<size_t>(K), -1);
    std::vector<RGB8> merged_colors;
    std::vector<Oklab> merged_labs;

    if (has_locked_palette) {
        merged_colors = locked_rgb8;
        merged_labs = centroids;
        for (int k = 0; k < K; ++k) remap[static_cast<size_t>(k)] = static_cast<int16_t>(k);
    } else {
        std::vector<size_t> cluster_counts(static_cast<size_t>(K), 0);
        std::vector<double> sumL(static_cast<size_t>(K), 0.0), suma(static_cast<size_t>(K), 0.0), sumb(static_cast<size_t>(K), 0.0);
        for (size_t i = 0; i < npix; ++i) {
            const int16_t lb = labels[i];
            if (lb >= 0) {
                cluster_counts[static_cast<size_t>(lb)]++;
                sumL[static_cast<size_t>(lb)] += lab_pixels[i].L;
                suma[static_cast<size_t>(lb)] += lab_pixels[i].a;
                sumb[static_cast<size_t>(lb)] += lab_pixels[i].b;
            }
        }

        // Order clusters largest-first so small duplicate fringe clusters merge into dominant ones
        std::vector<int> order(static_cast<size_t>(K));
        for (int k = 0; k < K; ++k) order[static_cast<size_t>(k)] = k;
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            return cluster_counts[static_cast<size_t>(a)] > cluster_counts[static_cast<size_t>(b)];
        });

        const float merge_d = static_cast<float>(std::max(0.0, opts.oklab_merge_dist));
        const float merge_d2 = merge_d * merge_d;

        for (int k : order) {
            const size_t cnt = cluster_counts[static_cast<size_t>(k)];
            if (cnt == 0) continue;
            const Oklab c_lab{
                static_cast<float>(sumL[static_cast<size_t>(k)] / cnt),
                static_cast<float>(suma[static_cast<size_t>(k)] / cnt),
                static_cast<float>(sumb[static_cast<size_t>(k)] / cnt)
            };

            int found = -1;
            float best_d2 = merge_d2;
            for (size_t m = 0; m < merged_labs.size(); ++m) {
                const float d2 = oklab_dist2(c_lab, merged_labs[m]);
                if (d2 < best_d2) {
                    best_d2 = d2;
                    found = static_cast<int>(m);
                }
            }
            if (found >= 0) {
                remap[static_cast<size_t>(k)] = static_cast<int16_t>(found);
            } else {
                remap[static_cast<size_t>(k)] = static_cast<int16_t>(merged_colors.size());
                merged_labs.push_back(c_lab);
                merged_colors.push_back(oklab_to_rgb8(c_lab));
            }
        }
    }

    // Remap labels & compute tight foreground bounding box
    int min_x = w, min_y = h, max_x = -1, max_y = -1;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t idx = static_cast<size_t>(y) * w + x;
            if (labels[idx] >= 0) {
                const int16_t mapped = remap[static_cast<size_t>(labels[idx])];
                labels[idx] = mapped;
                if (mapped >= 0) {
                    min_x = std::min(min_x, x);
                    min_y = std::min(min_y, y);
                    max_x = std::max(max_x, x);
                    max_y = std::max(max_y, y);
                }
            }
        }
    }
    if (max_x < min_x || max_y < min_y) {
        result.error = "No foreground shapes remained after quantization.";
        return result;
    }

    const double fg_w_px = static_cast<double>(max_x - min_x + 1);
    const double fg_h_px = static_cast<double>(max_y - min_y + 1);
    const double target_w = std::max(1.0, opts.target_width_mm);
    const double target_h = std::max(1.0, opts.target_height_mm);
    const double mm_per_px = std::min(target_w / fg_w_px, target_h / fg_h_px);
    const double traced_w_mm = fg_w_px * mm_per_px;
    const double traced_h_mm = fg_h_px * mm_per_px;
    const double origin_x_mm = opts.center_on_canvas
        ? (0.5 * (opts.canvas_width_mm - traced_w_mm))
        : opts.origin_x_mm;
    const double origin_y_mm = opts.center_on_canvas
        ? (0.5 * (opts.canvas_height_mm - traced_h_mm))
        : opts.origin_y_mm;

    result.traced_width_mm = traced_w_mm;
    result.traced_height_mm = traced_h_mm;

    auto loops_to_clipper = [&](const std::vector<std::vector<GridPt>>& loops) -> Clipper2Lib::Paths64 {
        Clipper2Lib::Paths64 out;
        out.reserve(loops.size());
        for (const auto& loop : loops) {
            Clipper2Lib::Path64 p;
            p.reserve(loop.size());
            for (const auto& gp : loop) {
                const double px = 0.5 * static_cast<double>(gp.first) - 1.0;
                const double py = 0.5 * static_cast<double>(gp.second) - 1.0;
                const double x_mm = origin_x_mm + (px - min_x) * mm_per_px;
                const double y_mm = origin_y_mm + (py - min_y) * mm_per_px;
                p.emplace_back(static_cast<int64_t>(std::llround(x_mm * kTraceClipperScale)),
                               static_cast<int64_t>(std::llround(y_mm * kTraceClipperScale)));
            }
            if (p.size() >= 3) out.push_back(std::move(p));
        }
        return out;
    };

    // 7. Per-color binary mask morphology + marching squares + Clipper2 topology cleanup
    struct RawTracedLayer {
        std::string custom_name;
        RGB8 color;
        Clipper2Lib::Paths64 paths;
        double area_mm2 = 0.0;
        double perimeter_mm = 0.0;
    };

    std::vector<RawTracedLayer> raw_layers;
    std::vector<uint8_t> mask(npix, 0);
    const double min_area_mm2 = std::max(0.01, opts.min_region_area_mm2);
    const double min_area_scaled = min_area_mm2 * kTraceClipperScale * kTraceClipperScale;
    const double simplify_eps = std::clamp(opts.simplify_tolerance_mm, 0.02, 2.0) * kTraceClipperScale;
    const int close_passes = std::clamp(opts.morph_close_px, 0, 3);
    const int open_passes = std::clamp(opts.morph_open_px, 0, 3);

    for (size_t c = 0; c < merged_colors.size(); ++c) {
        size_t px_count = 0;
        for (size_t i = 0; i < npix; ++i) {
            const uint8_t hit = (labels[i] == static_cast<int16_t>(c)) ? 1 : 0;
            mask[i] = hit;
            px_count += hit;
        }
        if (px_count < 3) continue;

        if (close_passes > 0) {
            morph_close_mask(mask, w, h, close_passes, &fg_mask);
        }
        if (open_passes > 0) {
            morph_open_mask(mask, w, h, open_passes);
        }

        auto loops = extract_marching_squares_loops(mask, w, h);
        if (loops.empty()) continue;

        Clipper2Lib::Paths64 raw_paths = loops_to_clipper(loops);
        if (raw_paths.empty()) continue;

        Clipper2Lib::Paths64 clean = Clipper2Lib::Union(raw_paths, Clipper2Lib::FillRule::EvenOdd);
        if (clean.empty()) continue;

        // Filter speckles and simplify when in StraightLines mode
        // (CubicBezier mode retains higher-resolution vertices for Schneider fitting).
        Clipper2Lib::Paths64 final_paths;
        double max_outer_area_mm2 = 0.0;
        for (const auto& path : clean) {
            const double signed_a = Clipper2Lib::Area(path);
            const double area_s = std::abs(signed_a);
            if (area_s < min_area_scaled) {
                result.dropped_speckles++;
                continue;
            }
            Clipper2Lib::Path64 working = (opts.curve_mode == CurveMode::StraightLines)
                ? Clipper2Lib::SimplifyPath(path, simplify_eps, true)
                : path;
            if (working.size() < 3) continue;

            const double a_mm2 = std::abs(Clipper2Lib::Area(working)) / (kTraceClipperScale * kTraceClipperScale);
            if (a_mm2 < min_area_mm2) {
                result.dropped_speckles++;
                continue;
            }
            if (Clipper2Lib::Area(working) > 0.0) {
                max_outer_area_mm2 = std::max(max_outer_area_mm2, a_mm2);
            }
            final_paths.push_back(std::move(working));
        }

        // Configurable satellite pruning (much gentler than legacy 3.5 mm^2 so eyes/highlights survive)
        if (opts.satellite_min_mm2 > 1e-4 && max_outer_area_mm2 >= 35.0 && final_paths.size() > 1) {
            const double sat_min = std::max(opts.satellite_min_mm2, min_area_mm2);
            Clipper2Lib::Paths64 pruned;
            pruned.reserve(final_paths.size());
            for (auto& p : final_paths) {
                const double signed_a = Clipper2Lib::Area(p);
                const double a_mm2 = std::abs(signed_a) / (kTraceClipperScale * kTraceClipperScale);
                if (signed_a > 0.0 && a_mm2 < sat_min) {
                    result.dropped_speckles++;
                    continue;
                }
                pruned.push_back(std::move(p));
            }
            if (!pruned.empty()) final_paths = std::move(pruned);
        }

        double total_area = 0.0;
        double total_perim = 0.0;
        for (const auto& p : final_paths) {
            total_area += std::abs(Clipper2Lib::Area(p)) / (kTraceClipperScale * kTraceClipperScale);
            total_perim += path_perimeter_mm(p);
        }

        if (!final_paths.empty()) {
            raw_layers.push_back({{}, merged_colors[c], std::move(final_paths), total_area, total_perim});
        }
    }

    if (raw_layers.empty()) {
        result.error = "All traced regions were smaller than min_region_area_mm2.";
        return result;
    }

    // 8. Sort largest-area-first (base fills first, small details/outlines on top)
    std::sort(raw_layers.begin(), raw_layers.end(), [](const RawTracedLayer& a, const RawTracedLayer& b) {
        return a.area_mm2 > b.area_mm2;
    });

    // 8b. Optional silhouette-clipped internal seam trapping (lightweight; 0 disables)
    if (opts.seam_trap_mm > 1e-4 && raw_layers.size() > 1) {
        Clipper2Lib::Paths64 all_combined;
        for (const auto& lyr : raw_layers) {
            all_combined.insert(all_combined.end(), lyr.paths.begin(), lyr.paths.end());
        }
        const Clipper2Lib::Paths64 total_silhouette =
            Clipper2Lib::Union(all_combined, Clipper2Lib::FillRule::NonZero);

        if (!total_silhouette.empty()) {
            const double trap_s = std::clamp(opts.seam_trap_mm, 0.0, 1.0) * kTraceClipperScale;
            for (size_t i = 0; i + 1 < raw_layers.size(); ++i) {
                Clipper2Lib::Paths64 expanded = Clipper2Lib::InflatePaths(
                    raw_layers[i].paths, trap_s,
                    Clipper2Lib::JoinType::Round, Clipper2Lib::EndType::Polygon, 2.0, 25.0);
                if (!expanded.empty()) {
                    Clipper2Lib::Paths64 clipped = Clipper2Lib::Intersect(
                        expanded, total_silhouette, Clipper2Lib::FillRule::NonZero);
                    if (!clipped.empty()) {
                        raw_layers[i].paths = std::move(clipped);
                    }
                }
            }
        }
    }

    // 8c. Optional overlap subtraction with tuck compensation (for embroidery)
    if (opts.subtract_overlaps && raw_layers.size() > 1) {
        Clipper2Lib::Paths64 upper_union;
        const double inset_scaled = -std::clamp(opts.overlap_comp_mm, 0.0, 1.0) * kTraceClipperScale;
        for (int i = static_cast<int>(raw_layers.size()) - 1; i >= 0; --i) {
            if (!upper_union.empty()) {
                Clipper2Lib::Paths64 cut_mask = (inset_scaled < -1.0)
                    ? Clipper2Lib::InflatePaths(upper_union, inset_scaled,
                                                Clipper2Lib::JoinType::Round,
                                                Clipper2Lib::EndType::Polygon, 2.0, 25.0)
                    : upper_union;
                if (!cut_mask.empty()) {
                    Clipper2Lib::Paths64 diff = Clipper2Lib::Difference(
                        raw_layers[static_cast<size_t>(i)].paths, cut_mask, Clipper2Lib::FillRule::EvenOdd);
                    Clipper2Lib::Paths64 filtered_p;
                    for (const auto& p : diff) {
                        if (std::abs(Clipper2Lib::Area(p)) >= min_area_scaled) {
                            filtered_p.push_back(p);
                        }
                    }
                    if (!filtered_p.empty()) {
                        raw_layers[static_cast<size_t>(i)].paths = std::move(filtered_p);
                    }
                }
            }
            Clipper2Lib::Paths64 next_union = upper_union;
            const auto& cur_paths = raw_layers[static_cast<size_t>(i)].paths;
            next_union.insert(next_union.end(), cur_paths.begin(), cur_paths.end());
            upper_union = Clipper2Lib::Union(next_union, Clipper2Lib::FillRule::NonZero);
        }
    }

    // 8d. Optional opaque backing silhouette behind all layers (eliminates inter-facet white gaps)
    if (opts.backing_silhouette && !opts.subtract_overlaps && raw_layers.size() > 1) {
        std::vector<uint8_t> sil_mask = fg_mask;
        morph_close_mask(sil_mask, w, h, 1, nullptr);
        auto sil_loops = extract_marching_squares_loops(sil_mask, w, h);
        Clipper2Lib::Paths64 sil_raw = loops_to_clipper(sil_loops);
        if (!sil_raw.empty()) {
            Clipper2Lib::Paths64 sil_clean = Clipper2Lib::Union(sil_raw, Clipper2Lib::FillRule::EvenOdd);
            Clipper2Lib::Paths64 sil_outer;
            double sil_area = 0.0;
            double sil_perim = 0.0;
            for (const auto& p : sil_clean) {
                const double signed_a = Clipper2Lib::Area(p);
                if (std::abs(signed_a) < min_area_scaled) continue; // Keep outer shells & real cutouts, drop micro-pinholes
                Clipper2Lib::Path64 working = (opts.curve_mode == CurveMode::StraightLines)
                    ? Clipper2Lib::SimplifyPath(p, simplify_eps, true)
                    : p;
                if (working.size() < 3) continue;
                sil_area += std::abs(Clipper2Lib::Area(working)) / (kTraceClipperScale * kTraceClipperScale);
                sil_perim += path_perimeter_mm(working);
                sil_outer.push_back(std::move(working));
            }
            if (!sil_outer.empty()) {
                RGB8 back_rgb = color_rgba_to_rgb8(opts.backing_color);
                if (opts.auto_backing_color) {
                    float darkest_L = 1.0f;
                    RGB8 darkest_rgb = back_rgb;
                    for (const auto& lyr : raw_layers) {
                        const Oklab lab = rgb8_to_oklab(lyr.color.r, lyr.color.g, lyr.color.b);
                        if (lab.L < darkest_L) {
                            darkest_L = lab.L;
                            darkest_rgb = lyr.color;
                        }
                    }
                    if (darkest_L < 0.35f) {
                        back_rgb = darkest_rgb;
                    }
                }
                raw_layers.insert(raw_layers.begin(),
                                  {"traced_backing_silhouette", back_rgb, std::move(sil_outer), sil_area, sil_perim});
            }
        }
    }

    // 9. Convert to VectorPath (cubic Béziers or crisp straight polygons) + ColorRGBA layers
    result.layers.reserve(raw_layers.size());
    size_t color_layer_idx = 1;
    for (size_t i = 0; i < raw_layers.size(); ++i) {
        const auto& raw = raw_layers[i];
        VectorPath vp = paths64_to_vector_path(
            raw.paths,
            opts.curve_mode,
            mm_per_px,
            opts.preserve_corners,
            opts.corner_angle_deg,
            opts.bezier_error_mm);
        if (vp.subpaths.empty()) continue;

        std::string name = raw.custom_name;
        if (name.empty()) {
            char name_buf[64];
            std::snprintf(name_buf, sizeof(name_buf), "traced_layer_%zu", color_layer_idx++);
            name = name_buf;
        }

        const double approx_w = (raw.perimeter_mm > 1e-3)
            ? ((2.0 * raw.area_mm2) / raw.perimeter_mm)
            : 0.0;

        TracedLayer lyr;
        lyr.name = std::move(name);
        lyr.color = {
            static_cast<float>(raw.color.r) / 255.0f,
            static_cast<float>(raw.color.g) / 255.0f,
            static_cast<float>(raw.color.b) / 255.0f,
            1.0f
        };
        lyr.path = std::move(vp);
        lyr.area_mm2 = raw.area_mm2;
        lyr.approx_width_mm = approx_w;
        lyr.likely_thin_outline = (approx_w > 0.0 && approx_w < 1.8);
        result.layers.push_back(std::move(lyr));
    }

    result.ok = !result.layers.empty();
    if (!result.ok) {
        result.error = "No vector paths could be constructed from traced regions.";
    }
    return result;
}


} // namespace eatstrace

// --- src/core/svg_writer.cpp ---
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace eatstrace {

namespace {

void append_num(std::string& out, double v, int decimals) {
    if (std::abs(v) < 1e-6) v = 0.0;
    char buf[48];
    const int n = std::snprintf(buf, sizeof(buf), "%.*f", decimals, v);
    if (n <= 0) return;

    // Strip trailing zeros after decimal point for compact SVG paths
    int len = n;
    if (decimals > 0) {
        while (len > 0 && buf[len - 1] == '0') --len;
        if (len > 0 && buf[len - 1] == '.') --len;
    }
    if (len == 2 && buf[0] == '-' && buf[1] == '0') {
        out.push_back('0');
        return;
    }
    out.append(buf, static_cast<size_t>(len));
}

void append_pt(std::string& out, double x, double y, int decimals) {
    append_num(out, x, decimals);
    out.push_back(',');
    append_num(out, y, decimals);
}

std::string xml_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&':  out += "&amp;"; break;
            case '<':  out += "&lt;"; break;
            case '>':  out += "&gt;"; break;
            case '"':  out += "&quot;"; break;
            default:   out.push_back(c); break;
        }
    }
    return out;
}

} // namespace

std::string trace_result_to_svg(const TraceResult& result, const SvgWriteOptions& opts) {
    if (!result.ok || result.layers.empty()) {
        return {};
    }

    const int dec = std::clamp(opts.decimal_places, 1, 4);
    const double pad = std::max(0.0, opts.viewbox_padding);

    // Compute exact viewBox from traced bounds
    const double vb_x = -pad;
    const double vb_y = -pad;
    const double vb_w = std::max(1.0, result.traced_width_mm) + 2.0 * pad;
    const double vb_h = std::max(1.0, result.traced_height_mm) + 2.0 * pad;

    std::string svg;
    svg.reserve(result.layers.size() * 4096);

    if (opts.include_xml_header) {
        svg += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    }

    svg += "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"";
    append_num(svg, vb_x, dec);
    svg.push_back(' ');
    append_num(svg, vb_y, dec);
    svg.push_back(' ');
    append_num(svg, vb_w, dec);
    svg.push_back(' ');
    append_num(svg, vb_h, dec);
    svg += "\" width=\"";
    append_num(svg, vb_w, dec);
    svg += "\" height=\"";
    append_num(svg, vb_h, dec);
    svg += "\">";
    if (opts.pretty_print) svg.push_back('\n');

    for (const auto& layer : result.layers) {
        if (layer.path.subpaths.empty()) continue;

        if (opts.pretty_print) svg += "  ";
        svg += "<path id=\"";
        svg += xml_escape(layer.name);
        svg += "\" fill=\"";
        svg += color_to_hex(layer.color);
        svg += "\" fill-rule=\"evenodd\" d=\"";

        bool first_sp = true;
        for (const auto& sp : layer.path.subpaths) {
            if (sp.segments.empty()) continue;
            if (!first_sp) svg.push_back(' ');
            first_sp = false;

            svg.push_back('M');
            append_pt(svg, sp.start.x, sp.start.y, dec);

            char last_cmd = 'M';
            for (const auto& seg : sp.segments) {
                if (seg.is_line) {
                    if (last_cmd != 'L') {
                        svg.push_back('L');
                        last_cmd = 'L';
                    } else {
                        svg.push_back(' ');
                    }
                    append_pt(svg, seg.end.x, seg.end.y, dec);
                } else {
                    if (last_cmd != 'C') {
                        svg.push_back('C');
                        last_cmd = 'C';
                    } else {
                        svg.push_back(' ');
                    }
                    append_pt(svg, seg.c1.x, seg.c1.y, dec);
                    svg.push_back(' ');
                    append_pt(svg, seg.c2.x, seg.c2.y, dec);
                    svg.push_back(' ');
                    append_pt(svg, seg.end.x, seg.end.y, dec);
                }
            }
            if (sp.closed) {
                svg.push_back('Z');
            }
        }

        svg += "\"/>";
        if (opts.pretty_print) svg.push_back('\n');
    }

    svg += "</svg>\n";
    return svg;
}

} // namespace eatstrace

#endif // EATSTRACE_IMPLEMENTATION_INCLUDED
#endif // EATSTRACE_IMPLEMENTATION
