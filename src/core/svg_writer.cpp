#include "eatstrace/svg_writer.hpp"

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
