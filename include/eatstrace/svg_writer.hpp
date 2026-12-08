#pragma once

#include "eatstrace/tracer.hpp"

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
