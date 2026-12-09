#pragma once

#include "eatstrace_standalone.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace eatstrace_app {

enum class ViewMode : uint8_t {
    Split = 0,
    Vector,
    Raster
};

enum class MobileTab : uint8_t {
    Presets = 0,
    Trace,
    Pipeline
};

struct FlattenedSubPath {
    std::vector<float> xy; // interleaved x, y in traced mm coordinates
};

struct FlattenedLayer {
    eatstrace::ColorRGBA color{};
    std::vector<FlattenedSubPath> subpaths;
    float min_x = 0.0f, min_y = 0.0f;
    float max_x = 0.0f, max_y = 0.0f;
};

struct AppState {
    // Loaded source raster (RGBA8)
    std::vector<uint8_t> rgba;
    int image_w = 0;
    int image_h = 0;
    std::string image_name = "demo_emblem.png";
    bool texture_dirty = false;

    // Trace options & latest result
    eatstrace::TraceOptions opts = eatstrace::make_trace_options(eatstrace::TracePreset::FlatVector);
    eatstrace::SvgWriteOptions svg_opts{};
    eatstrace::TraceResult result{};
    std::string svg_text;
    double trace_ms = 0.0;
    bool trace_dirty = true;

    // Cached flattened geometry for fast GL stencil rendering
    std::vector<FlattenedLayer> flat_layers;

    // Viewport state
    ViewMode view_mode = ViewMode::Split;
    bool show_wireframe = false;
    float zoom = 1.0f;
    float pan_x = 0.0f;
    float pan_y = 0.0f;
    float split_ratio = 0.5f;

    // Responsive mobile sheet state
    MobileTab mobile_tab = MobileTab::Trace;
    bool mobile_sheet_collapsed = false;

    // Status toast
    std::string toast_msg;
    double toast_timer = 0.0;

    void show_toast(const std::string& msg, double seconds = 2.6) {
        toast_msg = msg;
        toast_timer = seconds;
    }

    void reset_view() {
        zoom = 1.0f;
        pan_x = 0.0f;
        pan_y = 0.0f;
    }

    void apply_preset(eatstrace::TracePreset preset) {
        opts = eatstrace::make_trace_options(preset);
        trace_dirty = true;
    }

    // Generate a crisp built-in demo graphic so the app launches with live vector output immediately.
    void generate_demo_image() {
        const int W = 384;
        const int H = 384;
        rgba.assign(static_cast<size_t>(W) * static_cast<size_t>(H) * 4, 0);
        image_w = W;
        image_h = H;
        image_name = "demo_emblem.png";

        auto set_px = [&](int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
            if (x < 0 || y < 0 || x >= W || y >= H) return;
            const size_t idx = (static_cast<size_t>(y) * W + x) * 4;
            rgba[idx + 0] = r;
            rgba[idx + 1] = g;
            rgba[idx + 2] = b;
            rgba[idx + 3] = a;
        };

        const float cx = W * 0.5f;
        const float cy = H * 0.5f;

        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                const float dx = x - cx;
                const float dy = y - cy;
                const float dist = std::sqrt(dx * dx + dy * dy);

                // Outer cream backdrop (tests border background removal)
                set_px(x, y, 242, 240, 232, 255);

                // Dark navy badge rim
                if (dist < 164.0f) {
                    set_px(x, y, 26, 30, 48, 255);
                }
                // Warm sunset sky fill inside badge
                if (dist < 146.0f) {
                    if (dy < -25.0f) set_px(x, y, 244, 152, 66, 255);
                    else if (dy < 35.0f) set_px(x, y, 232, 92, 68, 255);
                    else set_px(x, y, 42, 74, 114, 255);
                }
                // Sun disc
                const float sdx = x - (cx + 28.0f);
                const float sdy = y - (cy - 44.0f);
                if (dist < 146.0f && (sdx * sdx + sdy * sdy) < 42.0f * 42.0f) {
                    set_px(x, y, 252, 222, 112, 255);
                }
                // Stylized twin mountain facets (low-poly / flat vector test)
                if (dist < 146.0f) {
                    const float m1_y = cy + 62.0f - std::max(0.0f, 112.0f - std::abs(dx + 38.0f) * 1.15f);
                    const float m2_y = cy + 68.0f - std::max(0.0f, 94.0f - std::abs(dx - 44.0f) * 1.2f);
                    if (y >= m1_y && y < cy + 64.0f) {
                        if (dx + 38.0f < 0.0f) set_px(x, y, 58, 92, 134, 255);
                        else set_px(x, y, 36, 56, 92, 255);
                        // Snow cap
                        if (y < m1_y + 24.0f && dy < -14.0f) {
                            set_px(x, y, 240, 244, 250, 255);
                        }
                    } else if (y >= m2_y && y < cy + 64.0f) {
                        if (dx - 44.0f < 0.0f) set_px(x, y, 86, 128, 156, 255);
                        else set_px(x, y, 44, 70, 104, 255);
                    }
                    // Horizon reflection stripe
                    if (y >= cy + 64.0f && y < cy + 76.0f) {
                        set_px(x, y, 248, 198, 94, 255);
                    }
                }
            }
        }

        texture_dirty = true;
        trace_dirty = true;
        reset_view();
    }

    void rebuild_flattened_geometry() {
        flat_layers.clear();
        if (!result.ok) return;

        flat_layers.reserve(result.layers.size());
        constexpr int kCubicSteps = 10;

        for (const auto& layer : result.layers) {
            FlattenedLayer fl;
            fl.color = layer.color;
            bool first_pt = true;

            for (const auto& sp : layer.path.subpaths) {
                if (sp.segments.empty()) continue;
                FlattenedSubPath fsp;
                fsp.xy.reserve((sp.segments.size() * 4 + 2) * 2);

                auto push_pt = [&](double x, double y) {
                    const float fx = static_cast<float>(x);
                    const float fy = static_cast<float>(y);
                    fsp.xy.push_back(fx);
                    fsp.xy.push_back(fy);
                    if (first_pt) {
                        fl.min_x = fl.max_x = fx;
                        fl.min_y = fl.max_y = fy;
                        first_pt = false;
                    } else {
                        if (fx < fl.min_x) fl.min_x = fx;
                        if (fx > fl.max_x) fl.max_x = fx;
                        if (fy < fl.min_y) fl.min_y = fy;
                        if (fy > fl.max_y) fl.max_y = fy;
                    }
                };

                eatstrace::Vec2d cur = sp.start;
                push_pt(cur.x, cur.y);

                for (const auto& seg : sp.segments) {
                    if (seg.is_line) {
                        push_pt(seg.end.x, seg.end.y);
                    } else {
                        for (int s = 1; s <= kCubicSteps; ++s) {
                            const double t = static_cast<double>(s) / kCubicSteps;
                            const double u = 1.0 - t;
                            const double u2 = u * u;
                            const double t2 = t * t;
                            const double x = u2 * u * cur.x
                                           + 3.0 * u2 * t * seg.c1.x
                                           + 3.0 * u * t2 * seg.c2.x
                                           + t2 * t * seg.end.x;
                            const double y = u2 * u * cur.y
                                           + 3.0 * u2 * t * seg.c1.y
                                           + 3.0 * u * t2 * seg.c2.y
                                           + t2 * t * seg.end.y;
                            push_pt(x, y);
                        }
                    }
                    cur = seg.end;
                }

                if (fsp.xy.size() >= 6) {
                    fl.subpaths.push_back(std::move(fsp));
                }
            }

            if (!fl.subpaths.empty()) {
                flat_layers.push_back(std::move(fl));
            }
        }
    }

    void run_trace_if_dirty() {
        if (!trace_dirty || rgba.empty() || image_w <= 0 || image_h <= 0) return;
        trace_dirty = false;

        const auto t0 = std::chrono::steady_clock::now();
        result = eatstrace::trace_rgba(rgba.data(), image_w, image_h, opts);
        if (result.ok) {
            svg_text = eatstrace::trace_result_to_svg(result, svg_opts);
            rebuild_flattened_geometry();
        } else {
            svg_text.clear();
            flat_layers.clear();
            show_toast("TRACE ERROR: " + result.error, 4.0);
        }
        const auto t1 = std::chrono::steady_clock::now();
        trace_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    }
};

} // namespace eatstrace_app
