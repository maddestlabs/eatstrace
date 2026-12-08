#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "eatstrace_standalone.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

void print_usage(const char* prog) {
    std::cout
        << "EatsTrace CLI v1.0 (eatstrace-cli) — Native C++20 Raster-to-SVG Vectorizer\n\n"
        << "Usage:\n"
        << "  " << prog << " <input_file_or_dir>... [-o <output_svg_or_dir>] [options]\n\n"
        << "Options:\n"
        << "  -o, --output <path>       Output .svg file (or directory when input is a directory)\n"
        << "  --preset <name>           Style preset: flat_vector (default), low_poly, badge, embroidery\n"
        << "  --colors <2..32>          Max quantized colors (overrides preset)\n"
        << "  --max-dim <64..2048>      Max image dimension in px before tracing (default: 1024)\n"
        << "  --no-bg-remove            Disable automatic border-connected background removal\n"
        << "  --bg-tol <0.01..0.30>     Oklab tolerance for background flood-fill (default: 0.065)\n"
        << "  --filter <mode>           Pre-filter: none, median, bilateral\n"
        << "  --curves <mode>           Path mode: bezier, lines\n"
        << "  --corner-angle <deg>      Corner angle threshold in degrees (15..140)\n"
        << "  --bezier-error <mm>       Cubic Bezier fitting error tolerance (0.02..1.5)\n"
        << "  --simplify <mm>           Polygon simplification epsilon (0.02..2.0)\n"
        << "  --palette <hex,hex,...>   Locked hex color palette (skips K-means++)\n"
        << "  --no-backing              Disable opaque backing silhouette behind layers\n"
        << "  --backing-color <#hex>    Explicit backing silhouette color (disables auto-darkest)\n"
        << "  --seam-trap <mm>          Silhouette-clipped seam trapping width (0..1.0)\n"
        << "  --subtract-overlaps       Subtract upper layers from lower layers (embroidery)\n"
        << "  --decimals <1..4>         SVG coordinate decimal places (default: 2)\n"
        << "  -q, --quiet               Suppress progress output\n"
        << "  -h, --help                Show this help\n";
}

bool is_supported_image_ext(const fs::path& p) {
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" ||
           ext == ".bmp" || ext == ".tga" || ext == ".gif" || ext == ".psd";
}

bool trace_single_file(const fs::path& in_path,
                       const fs::path& out_path,
                       const eatstrace::TraceOptions& opts,
                       const eatstrace::SvgWriteOptions& svg_opts,
                       bool quiet) {
    const auto t0 = std::chrono::steady_clock::now();

    int w = 0, h = 0, comp = 0;
    unsigned char* pixels = stbi_load(in_path.string().c_str(), &w, &h, &comp, 4);
    if (!pixels) {
        std::cerr << "[eatstrace] Error: failed to load image '" << in_path.string()
                  << "': " << (stbi_failure_reason() ? stbi_failure_reason() : "unknown") << "\n";
        return false;
    }

    eatstrace::TraceResult res = eatstrace::trace_rgba(pixels, w, h, opts);
    stbi_image_free(pixels);

    if (!res.ok) {
        std::cerr << "[eatstrace] Error tracing '" << in_path.string() << "': " << res.error << "\n";
        return false;
    }

    const std::string svg = eatstrace::trace_result_to_svg(res, svg_opts);
    if (out_path.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(out_path.parent_path(), ec);
    }

    std::ofstream ofs(out_path, std::ios::binary);
    if (!ofs) {
        std::cerr << "[eatstrace] Error: could not write '" << out_path.string() << "'\n";
        return false;
    }
    ofs.write(svg.data(), static_cast<std::streamsize>(svg.size()));
    ofs.close();

    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    if (!quiet) {
        std::cout << "[eatstrace] " << in_path.filename().string()
                  << " (" << res.source_width_px << "x" << res.source_height_px
                  << " -> " << res.traced_width_px << "x" << res.traced_height_px << ") -> "
                  << out_path.string() << " | "
                  << res.layers.size() << " layers, "
                  << svg.size() << " B, "
                  << static_cast<int>(ms + 0.5) << " ms\n";
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    std::vector<std::string> input_paths;
    std::string output_str;
    eatstrace::TracePreset preset = eatstrace::TracePreset::FlatVector;
    bool has_preset = false;

    // First pass: check --help and --preset so preset defaults apply before explicit overrides
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        }
        if (arg == "--preset" && i + 1 < argc) {
            const std::string val = argv[++i];
            if (!eatstrace::parse_trace_preset(val, preset)) {
                std::cerr << "Error: unknown preset '" << val
                          << "' (expected flat_vector, low_poly, badge, or embroidery).\n";
                return 1;
            }
            has_preset = true;
        }
    }

    eatstrace::TraceOptions opts = eatstrace::make_trace_options(has_preset ? preset : eatstrace::TracePreset::FlatVector);
    eatstrace::SvgWriteOptions svg_opts;
    bool quiet = false;

    auto require_val = [&](int& idx, const std::string& flag) -> const char* {
        if (idx + 1 >= argc) {
            std::cerr << "Error: missing value after " << flag << "\n";
            std::exit(1);
        }
        return argv[++idx];
    };

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-o" || arg == "--output") {
            output_str = require_val(i, arg);
        } else if (arg == "--preset") {
            ++i; // already handled
        } else if (arg == "--colors") {
            opts.max_colors = std::atoi(require_val(i, arg));
        } else if (arg == "--max-dim") {
            opts.max_image_dim = std::atoi(require_val(i, arg));
        } else if (arg == "--no-bg-remove") {
            opts.remove_background = false;
        } else if (arg == "--bg-tol") {
            opts.bg_oklab_tolerance = std::atof(require_val(i, arg));
        } else if (arg == "--filter") {
            const std::string v = require_val(i, arg);
            if (v == "none") opts.pre_filter = eatstrace::PreFilterMode::None;
            else if (v == "median") opts.pre_filter = eatstrace::PreFilterMode::Median3x3;
            else if (v == "bilateral") opts.pre_filter = eatstrace::PreFilterMode::Bilateral;
            else {
                std::cerr << "Error: unknown filter '" << v << "' (expected none, median, bilateral).\n";
                return 1;
            }
        } else if (arg == "--curves") {
            const std::string v = require_val(i, arg);
            if (v == "bezier" || v == "cubic") opts.curve_mode = eatstrace::CurveMode::CubicBezier;
            else if (v == "lines" || v == "poly" || v == "straight") opts.curve_mode = eatstrace::CurveMode::StraightLines;
            else {
                std::cerr << "Error: unknown curves mode '" << v << "' (expected bezier or lines).\n";
                return 1;
            }
        } else if (arg == "--corner-angle") {
            opts.corner_angle_deg = std::atof(require_val(i, arg));
        } else if (arg == "--bezier-error") {
            opts.bezier_error_mm = std::atof(require_val(i, arg));
        } else if (arg == "--simplify") {
            opts.simplify_tolerance_mm = std::atof(require_val(i, arg));
        } else if (arg == "--palette") {
            const std::string pal_str = require_val(i, arg);
            opts.locked_palette.clear();
            std::stringstream ss(pal_str);
            std::string item;
            while (std::getline(ss, item, ',')) {
                eatstrace::ColorRGBA col{};
                if (!eatstrace::parse_hex_color(item, col)) {
                    std::cerr << "Error: invalid hex color in --palette: '" << item << "'\n";
                    return 1;
                }
                opts.locked_palette.push_back(col);
            }
        } else if (arg == "--no-backing") {
            opts.backing_silhouette = false;
        } else if (arg == "--backing-color") {
            eatstrace::ColorRGBA col{};
            const std::string hex = require_val(i, arg);
            if (!eatstrace::parse_hex_color(hex, col)) {
                std::cerr << "Error: invalid hex color for --backing-color: '" << hex << "'\n";
                return 1;
            }
            opts.backing_silhouette = true;
            opts.auto_backing_color = false;
            opts.backing_color = col;
        } else if (arg == "--seam-trap") {
            opts.seam_trap_mm = std::atof(require_val(i, arg));
        } else if (arg == "--subtract-overlaps") {
            opts.subtract_overlaps = true;
        } else if (arg == "--decimals") {
            svg_opts.decimal_places = std::atoi(require_val(i, arg));
        } else if (arg == "-q" || arg == "--quiet") {
            quiet = true;
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Error: unknown option '" << arg << "'\n";
            return 1;
        } else {
            input_paths.push_back(arg);
        }
    }

    if (input_paths.empty()) {
        std::cerr << "Error: missing input image or directory.\n";
        print_usage(argv[0]);
        return 1;
    }

    if (input_paths.size() == 1) {
        const fs::path in_path(input_paths[0]);
        if (!fs::exists(in_path)) {
            std::cerr << "Error: input path does not exist: " << in_path.string() << "\n";
            return 1;
        }

        if (fs::is_directory(in_path)) {
            const fs::path out_dir = output_str.empty() ? (in_path / "svg_out") : fs::path(output_str);
            int ok_count = 0;
            int fail_count = 0;
            for (const auto& entry : fs::directory_iterator(in_path)) {
                if (!entry.is_regular_file()) continue;
                if (!is_supported_image_ext(entry.path())) continue;
                fs::path target = out_dir / entry.path().stem();
                target.replace_extension(".svg");
                if (trace_single_file(entry.path(), target, opts, svg_opts, quiet)) {
                    ++ok_count;
                } else {
                    ++fail_count;
                }
            }
            if (!quiet) {
                std::cout << "[eatstrace] Batch complete: " << ok_count << " succeeded, "
                          << fail_count << " failed.\n";
            }
            return (fail_count == 0 && ok_count > 0) ? 0 : 1;
        }

        fs::path out_path = output_str.empty() ? in_path : fs::path(output_str);
        if (output_str.empty()) {
            out_path.replace_extension(".svg");
        }
        return trace_single_file(in_path, out_path, opts, svg_opts, quiet) ? 0 : 1;
    }

    // Multiple positional inputs (e.g. multi-file CLI glob or Explorer drag-and-drop)
    int ok_count = 0;
    int fail_count = 0;
    const bool has_out_dir = !output_str.empty();
    const fs::path out_dir = has_out_dir ? fs::path(output_str) : fs::path{};

    for (const auto& s : input_paths) {
        const fs::path in_path(s);
        if (!fs::exists(in_path)) {
            std::cerr << "Error: input path does not exist: " << in_path.string() << "\n";
            ++fail_count;
            continue;
        }
        if (fs::is_directory(in_path)) {
            const fs::path dir_out = has_out_dir ? out_dir : (in_path / "svg_out");
            for (const auto& entry : fs::directory_iterator(in_path)) {
                if (!entry.is_regular_file() || !is_supported_image_ext(entry.path())) continue;
                fs::path target = dir_out / entry.path().stem();
                target.replace_extension(".svg");
                if (trace_single_file(entry.path(), target, opts, svg_opts, quiet)) ++ok_count;
                else ++fail_count;
            }
        } else {
            fs::path target = has_out_dir ? (out_dir / in_path.stem()) : in_path;
            target.replace_extension(".svg");
            if (trace_single_file(in_path, target, opts, svg_opts, quiet)) ++ok_count;
            else ++fail_count;
        }
    }
    if (!quiet) {
        std::cout << "[eatstrace] Batch complete: " << ok_count << " succeeded, "
                  << fail_count << " failed.\n";
    }
    return (fail_count == 0 && ok_count > 0) ? 0 : 1;
}
