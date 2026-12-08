#include "eatstrace/svg_writer.hpp"
#include "eatstrace/tracer.hpp"

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace {

using emscripten::val;

val trace_rgba_to_svg_js(val rgba_u8, int width, int height, val js_opts) {
    const auto t0 = std::chrono::steady_clock::now();

    val out = val::object();
    if (width < 4 || height < 4) {
        out.set("ok", false);
        out.set("error", std::string("Image dimensions must be at least 4x4."));
        return out;
    }

    const std::vector<uint8_t> pixels = emscripten::convertJSArrayToNumberVector<uint8_t>(rgba_u8);
    const size_t expected = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
    if (pixels.size() < expected) {
        out.set("ok", false);
        out.set("error", std::string("RGBA buffer is smaller than width * height * 4."));
        return out;
    }

    eatstrace::TracePreset preset = eatstrace::TracePreset::FlatVector;
    if (!js_opts.isUndefined() && !js_opts.isNull() && !js_opts["preset"].isUndefined()) {
        eatstrace::parse_trace_preset(js_opts["preset"].as<std::string>(), preset);
    }

    eatstrace::TraceOptions opts = eatstrace::make_trace_options(preset);
    eatstrace::SvgWriteOptions svg_opts;

    if (!js_opts.isUndefined() && !js_opts.isNull()) {
        auto has = [&](const char* key) {
            return !js_opts[key].isUndefined() && !js_opts[key].isNull();
        };
        if (has("maxColors"))         opts.max_colors = js_opts["maxColors"].as<int>();
        if (has("maxImageDim"))       opts.max_image_dim = js_opts["maxImageDim"].as<int>();
        if (has("removeBackground"))  opts.remove_background = js_opts["removeBackground"].as<bool>();
        if (has("bgOklabTolerance"))  opts.bg_oklab_tolerance = js_opts["bgOklabTolerance"].as<double>();
        if (has("preFilter")) {
            const std::string f = js_opts["preFilter"].as<std::string>();
            if (f == "none") opts.pre_filter = eatstrace::PreFilterMode::None;
            else if (f == "median") opts.pre_filter = eatstrace::PreFilterMode::Median3x3;
            else if (f == "bilateral") opts.pre_filter = eatstrace::PreFilterMode::Bilateral;
        }
        if (has("curveMode")) {
            const std::string c = js_opts["curveMode"].as<std::string>();
            if (c == "lines" || c == "straight") opts.curve_mode = eatstrace::CurveMode::StraightLines;
            else opts.curve_mode = eatstrace::CurveMode::CubicBezier;
        }
        if (has("preserveCorners"))   opts.preserve_corners = js_opts["preserveCorners"].as<bool>();
        if (has("cornerAngleDeg"))    opts.corner_angle_deg = js_opts["cornerAngleDeg"].as<double>();
        if (has("bezierErrorMm"))     opts.bezier_error_mm = js_opts["bezierErrorMm"].as<double>();
        if (has("simplifyToleranceMm")) opts.simplify_tolerance_mm = js_opts["simplifyToleranceMm"].as<double>();
        if (has("backingSilhouette")) opts.backing_silhouette = js_opts["backingSilhouette"].as<bool>();
        if (has("seamTrapMm"))        opts.seam_trap_mm = js_opts["seamTrapMm"].as<double>();
        if (has("subtractOverlaps"))  opts.subtract_overlaps = js_opts["subtractOverlaps"].as<bool>();
        if (has("minRegionAreaMm2"))  opts.min_region_area_mm2 = js_opts["minRegionAreaMm2"].as<double>();
        if (has("decimals"))          svg_opts.decimal_places = js_opts["decimals"].as<int>();

        if (has("lockedPalette") && js_opts["lockedPalette"].isArray()) {
            const int len = js_opts["lockedPalette"]["length"].as<int>();
            opts.locked_palette.clear();
            for (int i = 0; i < len; ++i) {
                eatstrace::ColorRGBA col{};
                if (eatstrace::parse_hex_color(js_opts["lockedPalette"][i].as<std::string>(), col)) {
                    opts.locked_palette.push_back(col);
                }
            }
        }
    }

    eatstrace::TraceResult res = eatstrace::trace_rgba(pixels.data(), width, height, opts);
    const auto t1 = std::chrono::steady_clock::now();
    const double elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    out.set("ok", res.ok);
    out.set("error", res.error);
    out.set("elapsedMs", elapsed_ms);
    if (!res.ok) {
        return out;
    }

    const std::string svg = eatstrace::trace_result_to_svg(res, svg_opts);
    val palette = val::array();
    for (size_t i = 0; i < res.layers.size(); ++i) {
        palette.set(static_cast<uint32_t>(i), eatstrace::color_to_hex(res.layers[i].color));
    }

    out.set("svg", svg);
    out.set("layerCount", static_cast<int>(res.layers.size()));
    out.set("droppedSpeckles", res.dropped_speckles);
    out.set("tracedWidth", res.traced_width_mm);
    out.set("tracedHeight", res.traced_height_mm);
    out.set("tracedWidthPx", res.traced_width_px);
    out.set("tracedHeightPx", res.traced_height_px);
    out.set("palette", palette);
    return out;
}

} // namespace

EMSCRIPTEN_BINDINGS(eatstrace_module) {
    emscripten::function("traceRgbaToSvg", &trace_rgba_to_svg_js);
}
