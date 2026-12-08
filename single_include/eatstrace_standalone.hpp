// EatsTrace v1.0.0 — Single-File Header (Standalone (bundled Clipper2))
// Generated automatically by tools/amalgamate.py — DO NOT EDIT DIRECTLY.
//
// Usage:
//   In ONE .cpp file:
//     #define EATSTRACE_IMPLEMENTATION
//     #include "eatstrace_standalone.hpp"
//   In all other files:
//     #include "eatstrace_standalone.hpp"
//
//   Zero external dependencies (Clipper2 is bundled in an internal namespace).
//   Requires C++20.

#ifndef EATSTRACE_STANDALONE_HPP_INCLUDED
#define EATSTRACE_STANDALONE_HPP_INCLUDED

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

#endif // EATSTRACE_STANDALONE_HPP_INCLUDED

#ifdef EATSTRACE_IMPLEMENTATION
#ifndef EATSTRACE_IMPLEMENTATION_INCLUDED
#define EATSTRACE_IMPLEMENTATION_INCLUDED

// =============================================================================

// Bundled Clipper2 (Boost Software License 1.0, Copyright Angus Johnson)

// Isolated in namespace eatstrace_clipper2 to avoid collisions with external Clipper2.

// =============================================================================

// --- third_party/clipper2/include/clipper2/clipper.version.h ---
#ifndef EATSTRACE_INTERNAL_CLIPPER_VERSION_H
#define EATSTRACE_INTERNAL_CLIPPER_VERSION_H

constexpr auto CLIPPER2_VERSION = "2.0.1";

#endif  // EATSTRACE_INTERNAL_CLIPPER_VERSION_H

// --- third_party/clipper2/include/clipper2/clipper.core.h ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  12 October 2025                                                 *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2025                                         *
* Purpose   :  Core Clipper Library structures and functions                   *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/

#ifndef EATSTRACE_INTERNAL_CLIPPER_CORE_H
#define EATSTRACE_INTERNAL_CLIPPER_CORE_H

#include <cstdint>
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <iterator>
#include <numeric>
#include <cmath>

namespace eatstrace_clipper2
{

#if (defined(__cpp_exceptions) && __cpp_exceptions) || (defined(__EXCEPTIONS) && __EXCEPTIONS)

  class Clipper2Exception : public std::exception {
  public:
    explicit Clipper2Exception(const char* description) :
      m_descr(description) {}
    virtual const char* what() const noexcept override { return m_descr.c_str(); }
  private:
    std::string m_descr;
  };

  static const char* precision_error =
    "Precision exceeds the permitted range";
  static const char* range_error =
    "Values exceed permitted range";
  static const char* scale_error =
    "Invalid scale (either 0 or too large)";
  static const char* non_pair_error =
    "There must be 2 values for each coordinate";
  static const char* undefined_error =
    "There is an undefined error in Clipper2";
#endif

  // error codes (2^n)
  const int precision_error_i   = 1;  // non-fatal
  const int scale_error_i       = 2;  // non-fatal
  const int non_pair_error_i    = 4;  // non-fatal
  const int undefined_error_i   = 32; // fatal
  const int range_error_i       = 64;

#ifndef PI
  static const double PI = 3.141592653589793238;
#endif

#ifdef CLIPPER2_MAX_DECIMAL_PRECISION
  const int CLIPPER2_MAX_DEC_PRECISION = CLIPPER2_MAX_DECIMAL_PRECISION;
#else
  const int CLIPPER2_MAX_DEC_PRECISION = 8; // see Discussions #564
#endif

  static const int64_t MAX_COORD = INT64_MAX >> 2;
  static const int64_t MIN_COORD = -MAX_COORD;
  static const int64_t INVALID = INT64_MAX;
  const double max_coord = static_cast<double>(MAX_COORD);
  const double min_coord = static_cast<double>(MIN_COORD);

  static const double MAX_DBL = (std::numeric_limits<double>::max)();

  static void DoError([[maybe_unused]] int error_code)
  {
#if (defined(__cpp_exceptions) && __cpp_exceptions) || (defined(__EXCEPTIONS) && __EXCEPTIONS)
    switch (error_code)
    {
    case precision_error_i:
      throw Clipper2Exception(precision_error);
    case scale_error_i:
      throw Clipper2Exception(scale_error);
    case non_pair_error_i:
      throw Clipper2Exception(non_pair_error);
    case undefined_error_i:
      throw Clipper2Exception(undefined_error);
    case range_error_i:
      throw Clipper2Exception(range_error);
    // Should never happen, but adding this to stop a compiler warning
    default:
      throw Clipper2Exception("Unknown error");
    }
#else
    ++error_code; // only to stop compiler warning
#endif
  }

  // can we call std::round on T? (default false) (#824)
  template <typename T, typename = void>
  struct is_round_invocable : std::false_type {};

  template <typename T>
  struct is_round_invocable<T, std::void_t<decltype(std::round(std::declval<T>()))>> : std::true_type {};


  //By far the most widely used filling rules for polygons are EvenOdd
  //and NonZero, sometimes called Alternate and Winding respectively.
  //https://en.wikipedia.org/wiki/Nonzero-rule
  enum class FillRule { EvenOdd, NonZero, Positive, Negative };

#ifdef USINGZ
  using z_type = int64_t;
#endif

  // Point ------------------------------------------------------------------------

  template <typename T>
  struct Point {
    T x;
    T y;
#ifdef USINGZ
     z_type z;

    template <typename T2>
    inline void Init(const T2 x_ = 0, const T2 y_ = 0, const z_type z_ = 0)
    {
      if constexpr (std::is_integral_v<T> &&
        is_round_invocable<T2>::value && !std::is_integral_v<T2>)
      {
        x = static_cast<T>(std::round(x_));
        y = static_cast<T>(std::round(y_));
        z = z_;
      }
      else
      {
        x = static_cast<T>(x_);
        y = static_cast<T>(y_);
        z = z_;
      }
    }

    explicit Point() : x(0), y(0), z(0) {}

    template <typename T2>
    Point(const T2 x_, const T2 y_, const z_type z_ = 0)
    {
      Init(x_, y_);
      z = z_;
    }

    template <typename T2>
    explicit Point(const Point<T2>& p)
    {
      Init(p.x, p.y, p.z);
    }

    template <typename T2>
    explicit Point(const Point<T2>& p, z_type z_)
    {
      Init(p.x, p.y, z_);
    }

    Point operator * (const double scale) const
    {
      return Point(x * scale, y * scale, z);
    }

    void SetZ(const z_type z_value) { z = z_value; }

    friend std::ostream& operator<<(std::ostream& os, const Point& point)
    {
      os << point.x << "," << point.y << "," << point.z;
      return os;
    }

#else

    template <typename T2>
    inline void Init(const T2 x_ = 0, const T2 y_ = 0)
    {
      if constexpr (std::is_integral_v<T> &&
        is_round_invocable<T2>::value && !std::is_integral_v<T2>)
      {
        x = static_cast<T>(std::round(x_));
        y = static_cast<T>(std::round(y_));
      }
      else
      {
        x = static_cast<T>(x_);
        y = static_cast<T>(y_);
      }
    }

    explicit Point() : x(0), y(0) {}

    template <typename T2>
    Point(const T2 x_, const T2 y_) { Init(x_, y_); }

    template <typename T2>
    explicit Point(const Point<T2>& p) { Init(p.x, p.y); }

    Point operator * (const double scale) const
    {
      return Point(x * scale, y * scale);
    }

    friend std::ostream& operator<<(std::ostream& os, const Point& point)
    {
      os << point.x << "," << point.y;
      return os;
    }
#endif

    friend bool operator==(const Point& a, const Point& b)
    {
      return a.x == b.x && a.y == b.y;
    }

    friend bool operator!=(const Point& a, const Point& b)
    {
      return !(a == b);
    }

    inline Point<T> operator-() const
    {
      return Point<T>(-x, -y);
    }

    inline Point operator+(const Point& b) const
    {
      return Point(x + b.x, y + b.y);
    }

    inline Point operator-(const Point& b) const
    {
      return Point(x - b.x, y - b.y);
    }

    inline void Negate() { x = -x; y = -y; }

  };

  //nb: using 'using' here (instead of typedef) as they can be used in templates
  using Point64 = Point<int64_t>;
  using PointD = Point<double>;

  template <typename T>
  using Path = std::vector<Point<T>>;
  template <typename T>
  using Paths = std::vector<Path<T>>;

  template <typename T, typename T2=T>
  Path<T>& operator<<(Path<T>& poly, const Point<T2>& p)
  {
    poly.emplace_back(p);
    return poly;
  }

  template <typename T>
  Paths<T>& operator<<(Paths<T>& polys, const Path<T>& p)
  {
    polys.emplace_back(p);
    return polys;
  }

  using Path64 = Path<int64_t>;
  using PathD = Path<double>;
  using Paths64 = std::vector< Path64>;
  using PathsD = std::vector< PathD>;

  static const Point64 InvalidPoint64 = Point64(
    (std::numeric_limits<int64_t>::max)(),
    (std::numeric_limits<int64_t>::max)());
  static const PointD InvalidPointD = PointD(
    (std::numeric_limits<double>::max)(),
    (std::numeric_limits<double>::max)());

  template<typename T>
  static inline Point<T> MidPoint(const Point<T>& p1, const Point<T>& p2)
  {
    Point<T> result;
    result.x = (p1.x + p2.x) / 2;
    result.y = (p1.y + p2.y) / 2;
    return result;
  }

  // Rect ------------------------------------------------------------------------

  template <typename T>
  struct Rect;

  using Rect64 = Rect<int64_t>;
  using RectD = Rect<double>;

  template <typename T>
  struct Rect {
    T left;
    T top;
    T right;
    T bottom;

    Rect(T l, T t, T r, T b) :
      left(l),
      top(t),
      right(r),
      bottom(b) {}

    Rect(bool is_valid = true)
    {
      if (is_valid)
      {
        left = right = top = bottom = 0;
      }
      else
      {
        left = top = (std::numeric_limits<T>::max)();
        right = bottom = std::numeric_limits<T>::lowest();
      }
    }

    static Rect<T> InvalidRect()
    {
      return {
        (std::numeric_limits<T>::max)(),
        (std::numeric_limits<T>::max)(),
        std::numeric_limits<T>::lowest(),
        std::numeric_limits<T>::lowest() };
    }

    bool IsValid() const { return left != (std::numeric_limits<T>::max)(); }

    T Width() const { return right - left; }
    T Height() const { return bottom - top; }
    void Width(T width) { right = left + width; }
    void Height(T height) { bottom = top + height; }

    Point<T> MidPoint() const
    {
      return Point<T>((left + right) / 2, (top + bottom) / 2);
    }

    Path<T> AsPath() const
    {
      Path<T> result;
      result.reserve(4);
      result.emplace_back(left, top);
      result.emplace_back(right, top);
      result.emplace_back(right, bottom);
      result.emplace_back(left, bottom);
      return result;
    }

    bool Contains(const Point<T>& pt) const
    {
      return pt.x > left && pt.x < right&& pt.y > top && pt.y < bottom;
    }

    bool Contains(const Rect<T>& rec) const
    {
      return rec.left >= left && rec.right <= right &&
        rec.top >= top && rec.bottom <= bottom;
    }

    void Scale(double scale) {
      left *= scale;
      top *= scale;
      right *= scale;
      bottom *= scale;
    }

    bool IsEmpty() const { return bottom <= top || right <= left; }

    bool Intersects(const Rect<T>& rec) const
    {
      return ((std::max)(left, rec.left) <= (std::min)(right, rec.right)) &&
        ((std::max)(top, rec.top) <= (std::min)(bottom, rec.bottom));
    }

    bool operator==(const Rect<T>& other) const {
      return left == other.left && right == other.right &&
        top == other.top && bottom == other.bottom;
    }

    Rect<T>& operator+=(const Rect<T>& other)
    {
      left = (std::min)(left, other.left);
      top = (std::min)(top, other.top);
      right = (std::max)(right, other.right);
      bottom = (std::max)(bottom, other.bottom);
      return *this;
    }

    Rect<T> operator+(const Rect<T>& other) const
    {
      Rect<T> result = *this;
      result += other;
      return result;
    }

    friend std::ostream& operator<<(std::ostream& os, const Rect<T>& rect) {
      os << "(" << rect.left << "," << rect.top << "," << rect.right << "," << rect.bottom << ") ";
      return os;
    }
  };

  template <typename T1, typename T2>
  inline Rect<T1> ScaleRect(const Rect<T2>& rect, double scale)
  {
    Rect<T1> result;

    if constexpr (std::is_integral_v<T1> &&
      is_round_invocable<T2>::value && !std::is_integral_v<T2>)
    {
      result.left = static_cast<T1>(std::round(rect.left * scale));
      result.top = static_cast<T1>(std::round(rect.top * scale));
      result.right = static_cast<T1>(std::round(rect.right * scale));
      result.bottom = static_cast<T1>(std::round(rect.bottom * scale));
    }
    else
    {
      result.left = static_cast<T1>(rect.left * scale);
      result.top = static_cast<T1>(rect.top * scale);
      result.right = static_cast<T1>(rect.right * scale);
      result.bottom = static_cast<T1>(rect.bottom * scale);
    }
    return result;
  }

  static const Rect64 InvalidRect64 = Rect64::InvalidRect();
  static const RectD InvalidRectD = RectD::InvalidRect();

  template <typename T>
  Rect<T> GetBounds(const Path<T>& path)
  {
    T xmin = (std::numeric_limits<T>::max)();
    T ymin = (std::numeric_limits<T>::max)();
    T xmax = std::numeric_limits<T>::lowest();
    T ymax = std::numeric_limits<T>::lowest();
    for (const auto& p : path)
    {
      if (p.x < xmin) xmin = p.x;
      if (p.x > xmax) xmax = p.x;
      if (p.y < ymin) ymin = p.y;
      if (p.y > ymax) ymax = p.y;
    }
    return Rect<T>(xmin, ymin, xmax, ymax);
  }

  template <typename T>
  Rect<T> GetBounds(const Paths<T>& paths)
  {
    T xmin = (std::numeric_limits<T>::max)();
    T ymin = (std::numeric_limits<T>::max)();
    T xmax = std::numeric_limits<T>::lowest();
    T ymax = std::numeric_limits<T>::lowest();
    for (const Path<T>& path : paths)
      for (const Point<T>& p : path)
      {
        if (p.x < xmin) xmin = p.x;
        if (p.x > xmax) xmax = p.x;
        if (p.y < ymin) ymin = p.y;
        if (p.y > ymax) ymax = p.y;
      }
    return Rect<T>(xmin, ymin, xmax, ymax);
  }

  template <typename T, typename T2>
  Rect<T> GetBounds(const Path<T2>& path)
  {
    T xmin = (std::numeric_limits<T>::max)();
    T ymin = (std::numeric_limits<T>::max)();
    T xmax = std::numeric_limits<T>::lowest();
    T ymax = std::numeric_limits<T>::lowest();
    for (const auto& p : path)
    {
      if (p.x < xmin) xmin = static_cast<T>(p.x);
      if (p.x > xmax) xmax = static_cast<T>(p.x);
      if (p.y < ymin) ymin = static_cast<T>(p.y);
      if (p.y > ymax) ymax = static_cast<T>(p.y);
    }
    return Rect<T>(xmin, ymin, xmax, ymax);
  }

  template <typename T, typename T2>
  Rect<T> GetBounds(const Paths<T2>& paths)
  {
    T xmin = (std::numeric_limits<T>::max)();
    T ymin = (std::numeric_limits<T>::max)();
    T xmax = std::numeric_limits<T>::lowest();
    T ymax = std::numeric_limits<T>::lowest();
    for (const Path<T2>& path : paths)
      for (const Point<T2>& p : path)
      {
        if (p.x < xmin) xmin = static_cast<T>(p.x);
        if (p.x > xmax) xmax = static_cast<T>(p.x);
        if (p.y < ymin) ymin = static_cast<T>(p.y);
        if (p.y > ymax) ymax = static_cast<T>(p.y);
      }
    return Rect<T>(xmin, ymin, xmax, ymax);
  }

  template <typename T>
  std::ostream& operator << (std::ostream& outstream, const Path<T>& path)
  {
    if (!path.empty())
    {
      auto pt = path.cbegin(), last = path.cend() - 1;
      while (pt != last)
        outstream << *pt++ << ", ";
      outstream << *last << std::endl;
    }
    return outstream;
  }

  template <typename T>
  std::ostream& operator << (std::ostream& outstream, const Paths<T>& paths)
  {
    for (auto p : paths)
      outstream << p;
    return outstream;
  }


  template <typename T1, typename T2>
  inline Path<T1> ScalePath(const Path<T2>& path,
    double scale_x, double scale_y, int& error_code)
  {
    Path<T1> result;
    if (scale_x == 0 || scale_y == 0)
    {
      error_code |= scale_error_i;
      DoError(scale_error_i);
      // if no exception, treat as non-fatal error
      if (scale_x == 0) scale_x = 1.0;
      if (scale_y == 0) scale_y = 1.0;
    }

    result.reserve(path.size());
#ifdef USINGZ
    std::transform(path.begin(), path.end(), back_inserter(result),
      [scale_x, scale_y](const auto& pt)
      { return Point<T1>(pt.x * scale_x, pt.y * scale_y, pt.z); });
#else
    std::transform(path.begin(), path.end(), back_inserter(result),
      [scale_x, scale_y](const auto& pt)
      { return Point<T1>(pt.x * scale_x, pt.y * scale_y); });
#endif
    return result;
  }

  template <typename T1, typename T2>
  inline Path<T1> ScalePath(const Path<T2>& path,
    double scale, int& error_code)
  {
    return ScalePath<T1, T2>(path, scale, scale, error_code);
  }

  template <typename T1, typename T2>
  inline Paths<T1> ScalePaths(const Paths<T2>& paths,
    double scale_x, double scale_y, int& error_code)
  {
    Paths<T1> result;

    if constexpr (std::is_integral_v<T1>)
    {
      RectD r = GetBounds<double, T2>(paths);
      if ((r.left * scale_x) < min_coord ||
        (r.right * scale_x) > max_coord ||
        (r.top * scale_y) < min_coord ||
        (r.bottom * scale_y) > max_coord)
      {
        error_code |= range_error_i;
        DoError(range_error_i);
        return result; // empty path
      }
    }

    result.reserve(paths.size());
    std::transform(paths.begin(), paths.end(), back_inserter(result),
      [=, &error_code](const auto& path)
      { return ScalePath<T1, T2>(path, scale_x, scale_y, error_code); });
    return result;
  }

  template <typename T1, typename T2>
  inline Paths<T1> ScalePaths(const Paths<T2>& paths,
    double scale, int& error_code)
  {
    return ScalePaths<T1, T2>(paths, scale, scale, error_code);
  }

  template <typename T1, typename T2>
  inline Path<T1> TransformPath(const Path<T2>& path)
  {
    Path<T1> result;
    result.reserve(path.size());
    std::transform(path.cbegin(), path.cend(), std::back_inserter(result),
      [](const Point<T2>& pt) {return Point<T1>(pt); });
    return result;
  }

  template <typename T1, typename T2>
  inline Paths<T1> TransformPaths(const Paths<T2>& paths)
  {
    Paths<T1> result;
    std::transform(paths.cbegin(), paths.cend(), std::back_inserter(result),
      [](const Path<T2>& path) {return TransformPath<T1, T2>(path); });
    return result;
  }

  template<typename T>
  inline double Sqr(T val)
  {
    return static_cast<double>(val) * static_cast<double>(val);
  }

  template<typename T>
  inline bool NearEqual(const Point<T>& p1,
    const Point<T>& p2, double max_dist_sqrd)
  {
    return Sqr(p1.x - p2.x) + Sqr(p1.y - p2.y) < max_dist_sqrd;
  }

  template<typename T>
  inline Path<T> StripNearEqual(const Path<T>& path,
    double max_dist_sqrd, bool is_closed_path)
  {
    if (path.size() == 0) return Path<T>();
    Path<T> result;
    result.reserve(path.size());
    typename Path<T>::const_iterator path_iter = path.cbegin();
    Point<T> first_pt = *path_iter++, last_pt = first_pt;
    result.emplace_back(first_pt);
    for (; path_iter != path.cend(); ++path_iter)
    {
      if (!NearEqual(*path_iter, last_pt, max_dist_sqrd))
      {
        last_pt = *path_iter;
        result.emplace_back(last_pt);
      }
    }
    if (!is_closed_path) return result;
    while (result.size() > 1 &&
      NearEqual(result.back(), first_pt, max_dist_sqrd)) result.pop_back();
    return result;
  }

  template<typename T>
  inline Paths<T> StripNearEqual(const Paths<T>& paths,
    double max_dist_sqrd, bool is_closed_path)
  {
    Paths<T> result;
    result.reserve(paths.size());
    for (typename Paths<T>::const_iterator paths_citer = paths.cbegin();
      paths_citer != paths.cend(); ++paths_citer)
    {
      result.emplace_back(std::move(StripNearEqual(*paths_citer, max_dist_sqrd, is_closed_path)));
    }
    return result;
  }

  template<typename T>
  inline void StripDuplicates( Path<T>& path, bool is_closed_path)
  {
    //https://stackoverflow.com/questions/1041620/whats-the-most-efficient-way-to-erase-duplicates-and-sort-a-vector#:~:text=Let%27s%20compare%20three%20approaches%3A
    path.erase(std::unique(path.begin(), path.end()), path.end());
    if (is_closed_path)
      while (path.size() > 1 && path.back() == path.front()) path.pop_back();
  }

  template<typename T>
  inline void StripDuplicates( Paths<T>& paths, bool is_closed_path)
  {
    for (typename Paths<T>::iterator paths_citer = paths.begin();
      paths_citer != paths.end(); ++paths_citer)
    {
      StripDuplicates(*paths_citer, is_closed_path);
    }
  }

  // Miscellaneous ------------------------------------------------------------

  inline void CheckPrecisionRange(int& precision, int& error_code)
  {
    if (precision >= -CLIPPER2_MAX_DEC_PRECISION &&
      precision <= CLIPPER2_MAX_DEC_PRECISION) return;
    error_code |= precision_error_i; // non-fatal error
    DoError(precision_error_i);      // does nothing when exceptions are disabled
    precision = precision > 0 ? CLIPPER2_MAX_DEC_PRECISION : -CLIPPER2_MAX_DEC_PRECISION;
  }

  inline void CheckPrecisionRange(int& precision)
  {
    int error_code = 0;
    CheckPrecisionRange(precision, error_code);
  }

  inline int TriSign(int64_t x) // returns 0, 1 or -1
  {
    return (x > 0) - (x < 0); 
  }

  struct UInt128Struct
  {
    const uint64_t lo = 0;
    const uint64_t hi = 0;

    bool operator==(const UInt128Struct& other) const
    {
      return lo == other.lo && hi == other.hi;
    }

  };

  inline UInt128Struct MultiplyUInt64(uint64_t a, uint64_t b) // #834, #835
  {
    // note to self - lamba expressions follow
    const auto lo = [](uint64_t x) { return x & 0xFFFFFFFF; };
    const auto hi = [](uint64_t x) { return x >> 32; };

    const uint64_t x1 = lo(a) * lo(b);
    const uint64_t x2 = hi(a) * lo(b) + hi(x1);
    const uint64_t x3 = lo(a) * hi(b) + lo(x2);
    return { uint64_t(lo(x3) << 32 | lo(x1)), uint64_t(hi(a) * hi(b) + hi(x2) + hi(x3)) };
  }

  // returns true if (and only if) a * b == c * d
  inline bool ProductsAreEqual(int64_t a, int64_t b, int64_t c, int64_t d)
  {
#if (defined(__clang__) || defined(__GNUC__)) && UINTPTR_MAX >= UINT64_MAX
    const auto ab = static_cast<__int128_t>(a) * static_cast<__int128_t>(b);
    const auto cd = static_cast<__int128_t>(c) * static_cast<__int128_t>(d);
    return ab == cd;
#else
    // nb: unsigned values needed for calculating overflow carry
    const auto abs_a = static_cast<uint64_t>(std::abs(a));
    const auto abs_b = static_cast<uint64_t>(std::abs(b));
    const auto abs_c = static_cast<uint64_t>(std::abs(c));
    const auto abs_d = static_cast<uint64_t>(std::abs(d));

    const auto ab = MultiplyUInt64(abs_a, abs_b);
    const auto cd = MultiplyUInt64(abs_c, abs_d);

    // nb: it's important to differentiate 0 values here from other values
    const auto sign_ab = TriSign(a) * TriSign(b);
    const auto sign_cd = TriSign(c) * TriSign(d);

    return ab == cd && sign_ab == sign_cd;
#endif
  }

  template <typename T>
  inline int CrossProductSign(const Point<T>& pt1, const Point<T>& pt2, const Point<T>& pt3)
  {
    const auto a = pt2.x - pt1.x;
    const auto b = pt3.y - pt2.y;
    const auto c = pt2.y - pt1.y;
    const auto d = pt3.x - pt2.x;

#if (defined(__clang__) || defined(__GNUC__)) && UINTPTR_MAX >= UINT64_MAX
    const auto ab = static_cast<__int128_t>(a) * static_cast<__int128_t>(b);
    const auto cd = static_cast<__int128_t>(c) * static_cast<__int128_t>(d);
    if (ab > cd) return 1;
    else if (ab < cd) return -1;
    else return 0;
#else
    const auto ab = MultiplyUInt64(std::abs(a), std::abs(b));
    const auto cd = MultiplyUInt64(std::abs(c), std::abs(d));

    const auto sign_ab = TriSign(a) * TriSign(b);
    const auto sign_cd = TriSign(c) * TriSign(d);

    if (sign_ab == sign_cd)
    {
      int result;
      if (ab.hi == cd.hi)
      {
        if (ab.lo == cd.lo) return 0;
        result = (ab.lo > cd.lo) ? 1 : -1;
      }
      else result = (ab.hi > cd.hi) ? 1 : -1;
      return (sign_ab > 0) ? result : -result;
    }
    return (sign_ab > sign_cd) ? 1 : -1;
#endif
  }

  template <typename T>
  inline bool IsCollinear(const Point<T>& pt1,
    const Point<T>& sharedPt, const Point<T>& pt2) // #777
  {
    const auto a = sharedPt.x - pt1.x;
    const auto b = pt2.y - sharedPt.y;
    const auto c = sharedPt.y - pt1.y;
    const auto d = pt2.x - sharedPt.x;
    // When checking for collinearity with very large coordinate values
    // then ProductsAreEqual is more accurate than using CrossProduct.
    return ProductsAreEqual(a, b, c, d);
  }


  template <typename T>
  inline double CrossProduct(const Point<T>& pt1, const Point<T>& pt2, const Point<T>& pt3) {
    return (static_cast<double>(pt2.x - pt1.x) * static_cast<double>(pt3.y -
      pt2.y) - static_cast<double>(pt2.y - pt1.y) * static_cast<double>(pt3.x - pt2.x));
  }

  template <typename T>
  inline double CrossProduct(const Point<T>& vec1, const Point<T>& vec2)
  {
    return static_cast<double>(vec1.y * vec2.x) - static_cast<double>(vec2.y * vec1.x);
  }

  template <typename T>
  inline double DotProduct(const Point<T>& pt1, const Point<T>& pt2, const Point<T>& pt3) {
    return (static_cast<double>(pt2.x - pt1.x) * static_cast<double>(pt3.x - pt2.x) +
      static_cast<double>(pt2.y - pt1.y) * static_cast<double>(pt3.y - pt2.y));
  }

  template <typename T>
  inline double DotProduct(const Point<T>& vec1, const Point<T>& vec2)
  {
    return static_cast<double>(vec1.x * vec2.x) + static_cast<double>(vec1.y * vec2.y);
  }

  template <typename T>
  inline double DistanceSqr(const Point<T> pt1, const Point<T> pt2)
  {
    return Sqr(pt1.x - pt2.x) + Sqr(pt1.y - pt2.y);
  }

  template <typename T>
  inline double PerpendicDistFromLineSqrd(const Point<T>& pt,
    const Point<T>& line1, const Point<T>& line2)
  {
    //perpendicular distance of point (x³,y³) = (Ax³ + By³ + C)/Sqrt(A² + B²)
    //see https://en.wikipedia.org/wiki/Perpendicular_distance
    double a = static_cast<double>(pt.x - line1.x);
    double b = static_cast<double>(pt.y - line1.y);
    double c = static_cast<double>(line2.x - line1.x);
    double d = static_cast<double>(line2.y - line1.y);
    if (c == 0 && d == 0) return 0;
    return Sqr(a * d - c * b) / (c * c + d * d);
  }

  template <typename T>
  inline double Area(const Path<T>& path)
  {
    size_t cnt = path.size();
    if (cnt < 3) return 0.0;
    double a = 0.0;
    typename Path<T>::const_iterator it1, it2 = path.cend() - 1, stop = it2;
    if (!(cnt & 1)) ++stop;
    for (it1 = path.cbegin(); it1 != stop;)
    {
      a += static_cast<double>(it2->y + it1->y) * (it2->x - it1->x);
      it2 = it1 + 1;
      a += static_cast<double>(it1->y + it2->y) * (it1->x - it2->x);
      it1 += 2;
    }
    if (cnt & 1)
      a += static_cast<double>(it2->y + it1->y) * (it2->x - it1->x);
    return (a * 0.5);
  }

  template <typename T>
  inline double Area(const Paths<T>& paths)
  {
    double a = 0.0;
    for (typename Paths<T>::const_iterator paths_iter = paths.cbegin();
      paths_iter != paths.cend(); ++paths_iter)
    {
      a += Area<T>(*paths_iter);
    }
    return a;
  }

  template <typename T>
  inline bool IsPositive(const Path<T>& poly)
  {
    // A curve has positive orientation [and area] if a region 'R'
    // is on the left when traveling around the outside of 'R'.
    //https://mathworld.wolfram.com/CurveOrientation.html
    //nb: This statement is premised on using Cartesian coordinates
    return Area<T>(poly) >= 0;
  }

  // GetLineIntersectPt - a 'true' result is non-parallel. The 'ip' will also
  // be constrained to seg1. However, it's possible that 'ip' won't be inside
  // seg2, even when 'ip' hasn't been constrained (ie 'ip' is inside seg1).

#if defined(CLIPPER2_HI_PRECISION) && CLIPPER2_HI_PRECISION
  // caution: this will compromise performance
  // https://github.com/AngusJohnson/Clipper2/issues/317#issuecomment-1314023253
  // See also CPP/BenchMark/GetIntersectPtBenchmark.cpp
  #define CC_MIN(x,y) ((x)>(y)?(y):(x))
  #define CC_MAX(x,y) ((x)<(y)?(y):(x))
  template<typename T>
  inline bool GetLineIntersectPt(const Point<T>& ln1a, const Point<T>& ln1b,
    const Point<T>& ln2a, const Point<T>& ln2b, Point<T>& ip)
  {
    double ln1dy = static_cast<double>(ln1b.y - ln1a.y);
    double ln1dx = static_cast<double>(ln1a.x - ln1b.x);
    double ln2dy = static_cast<double>(ln2b.y - ln2a.y);
    double ln2dx = static_cast<double>(ln2a.x - ln2b.x);
    double det = (ln2dy * ln1dx) - (ln1dy * ln2dx);
    if (det == 0.0) return false;
    T bb0minx = CC_MIN(ln1a.x, ln1b.x);
    T bb0miny = CC_MIN(ln1a.y, ln1b.y);
    T bb0maxx = CC_MAX(ln1a.x, ln1b.x);
    T bb0maxy = CC_MAX(ln1a.y, ln1b.y);
    T bb1minx = CC_MIN(ln2a.x, ln2b.x);
    T bb1miny = CC_MIN(ln2a.y, ln2b.y);
    T bb1maxx = CC_MAX(ln2a.x, ln2b.x);
    T bb1maxy = CC_MAX(ln2a.y, ln2b.y);

    if constexpr (std::is_integral_v<T>)
    {
      int64_t originx = (CC_MIN(bb0maxx, bb1maxx) + CC_MAX(bb0minx, bb1minx)) >> 1;
      int64_t originy = (CC_MIN(bb0maxy, bb1maxy) + CC_MAX(bb0miny, bb1miny)) >> 1;
      double ln0c = (ln1dy * static_cast<double>(ln1a.x - originx)) +
        (ln1dx * static_cast<double>(ln1a.y - originy));
      double ln1c = (ln2dy * static_cast<double>(ln2a.x - originx)) +
        (ln2dx * static_cast<double>(ln2a.y - originy));
      double hitx = ((ln1dx * ln1c) - (ln2dx * ln0c)) / det;
      double hity = ((ln2dy * ln0c) - (ln1dy * ln1c)) / det;

      ip.x = originx + (T)nearbyint(hitx);
      ip.y = originy + (T)nearbyint(hity);
    }
    else
    {
      double originx = (CC_MIN(bb0maxx, bb1maxx) + CC_MAX(bb0minx, bb1minx)) / 2.0;
      double originy = (CC_MIN(bb0maxy, bb1maxy) + CC_MAX(bb0miny, bb1miny)) / 2.0;
      double ln0c = (ln1dy * static_cast<double>(ln1a.x - originx)) +
        (ln1dx * static_cast<double>(ln1a.y - originy));
      double ln1c = (ln2dy * static_cast<double>(ln2a.x - originx)) +
        (ln2dx * static_cast<double>(ln2a.y - originy));
      double hitx = ((ln1dx * ln1c) - (ln2dx * ln0c)) / det;
      double hity = ((ln2dy * ln0c) - (ln1dy * ln1c)) / det;

      ip.x = originx + static_cast<T>(hitx);
      ip.y = originy + static_cast<T>(hity);
    }
#ifdef USINGZ
    ip.z = 0;
#endif
    return true;
}
#else
  template<typename T>
  inline bool GetLineIntersectPt(const Point<T>& ln1a, const Point<T>& ln1b,
    const Point<T>& ln2a, const Point<T>& ln2b, Point<T>& ip)
  {
    // https://en.wikipedia.org/wiki/Line%E2%80%93line_intersection
    double dx1 = static_cast<double>(ln1b.x - ln1a.x);
    double dy1 = static_cast<double>(ln1b.y - ln1a.y);
    double dx2 = static_cast<double>(ln2b.x - ln2a.x);
    double dy2 = static_cast<double>(ln2b.y - ln2a.y);

    double det = dy1 * dx2 - dy2 * dx1;
    if (det == 0.0) return false;
    double t = ((ln1a.x - ln2a.x) * dy2 - (ln1a.y - ln2a.y) * dx2) / det;
    if (t <= 0.0) ip = ln1a;
    else if (t >= 1.0) ip = ln1b;
    else
    {
      ip.x = static_cast<T>(ln1a.x + t * dx1);
      ip.y = static_cast<T>(ln1a.y + t * dy1);
#ifdef USINGZ
      ip.z = 0;
#endif
    }
    return true;
  }
#endif

  template<typename T>
  inline Point<T> TranslatePoint(const Point<T>& pt, double dx, double dy)
  {
#ifdef USINGZ
    return Point<T>(pt.x + dx, pt.y + dy, pt.z);
#else
    return Point<T>(pt.x + dx, pt.y + dy);
#endif
  }


  template<typename T>
  inline Point<T> ReflectPoint(const Point<T>& pt, const Point<T>& pivot)
  {
#ifdef USINGZ
    return Point<T>(pivot.x + (pivot.x - pt.x), pivot.y + (pivot.y - pt.y), pt.z);
#else
    return Point<T>(pivot.x + (pivot.x - pt.x), pivot.y + (pivot.y - pt.y));
#endif
  }

  template<typename T>
  inline int GetSign(const T& val) 
  { 
    if (!val) return 0; 
    return (val > 0) ? 1 : -1;
  }

  inline bool SegmentsIntersect(const Point64& seg1a, const Point64& seg1b,
    const Point64& seg2a, const Point64& seg2b, bool inclusive = false)
  {
    double dy1 = static_cast<double>(seg1b.y - seg1a.y);
    double dx1 = static_cast<double>(seg1b.x - seg1a.x);
    double dy2 = static_cast<double>(seg2b.y - seg2a.y);
    double dx2 = static_cast<double>(seg2b.x - seg2a.x);
    double cp = dy1 * dx2 - dy2 * dx1;
    if (cp == 0) return false; // ie parallel segments

    if (inclusive)
    {
      //result **includes** segments that touch at an end point
      double t = ((seg1a.x - seg2a.x) * dy2 - (seg1a.y - seg2a.y) * dx2);
      if (t == 0) return true;
      if (t > 0)
      {
        if (cp < 0 || t > cp) return false;
      }
      else if (cp > 0 || t < cp) return false; // false when t more neg. than cp

      t = ((seg1a.x - seg2a.x) * dy1 - (seg1a.y - seg2a.y) * dx1);
      if (t == 0) return true;
      if (t > 0)  return (cp > 0 && t <= cp);
      else return (cp < 0 && t >= cp);        // true when t less neg. than cp
    }
    else 
    {
      //result **excludes** segments that touch at an end point
      double t = ((seg1a.x - seg2a.x) * dy2 - (seg1a.y - seg2a.y) * dx2);
      if (t == 0) return false;
      if (t > 0)
      {
        if (cp < 0 || t >= cp) return false;
      }
      else if (cp > 0 || t <= cp ) return false; // false when t more neg. than cp

      t = ((seg1a.x - seg2a.x) * dy1 - (seg1a.y - seg2a.y) * dx1);
      if (t == 0) return false;
      if (t > 0)  return (cp > 0 && t < cp);
      else return (cp < 0 && t > cp); // true when t less neg. than cp
    }
  }

  template<typename T>
  inline Point<T> GetClosestPointOnSegment(const Point<T>& offPt,
    const Point<T>& seg1, const Point<T>& seg2)
  {
    if (seg1.x == seg2.x && seg1.y == seg2.y) return seg1;
    double dx = static_cast<double>(seg2.x - seg1.x);
    double dy = static_cast<double>(seg2.y - seg1.y);
    double q =
      (static_cast<double>(offPt.x - seg1.x) * dx +
        static_cast<double>(offPt.y - seg1.y) * dy) /
      (Sqr(dx) + Sqr(dy));
    if (q < 0) q = 0; else if (q > 1) q = 1;
    if constexpr (std::is_integral_v<T>)
      return Point<T>(
        seg1.x + static_cast<T>(nearbyint(q * dx)),
        seg1.y + static_cast<T>(nearbyint(q * dy)));
    else
      return Point<T>(
        seg1.x + static_cast<T>(q * dx),
        seg1.y + static_cast<T>(q * dy));
  }

  enum class PointInPolygonResult { IsOn, IsInside, IsOutside };

  template <typename T>
  inline PointInPolygonResult PointInPolygon(const Point<T>& pt, const Path<T>& polygon)
  {
    if (polygon.size() < 3)
      return PointInPolygonResult::IsOutside;

    int val = 0;
    typename Path<T>::const_iterator cbegin = polygon.cbegin(), first = cbegin, curr, prev;
    typename Path<T>::const_iterator cend = polygon.cend();

    while (first != cend && first->y == pt.y) ++first;
    if (first == cend) // not a proper polygon
      return PointInPolygonResult::IsOutside;

    bool is_above = first->y < pt.y, starting_above = is_above;
    curr = first +1;
    while (true)
    {
      if (curr == cend)
      {
        if (cend == first || first == cbegin) break;
        cend = first;
        curr = cbegin;
      }

      if (is_above)
      {
        while (curr != cend && curr->y < pt.y) ++curr;
        if (curr == cend) continue;
      }
      else
      {
        while (curr != cend && curr->y > pt.y) ++curr;
        if (curr == cend) continue;
      }

      if (curr == cbegin)
        prev = polygon.cend() - 1; //nb: NOT cend (since might equal first)
      else
        prev = curr - 1;

      if (curr->y == pt.y)
      {
        if (curr->x == pt.x ||
          (curr->y == prev->y &&
            ((pt.x < prev->x) != (pt.x < curr->x))))
              return PointInPolygonResult::IsOn;
        ++curr;
        if (curr == first) break;
        continue;
      }

      if (pt.x < curr->x && pt.x < prev->x)
      {
        // we're only interested in edges crossing on the left
      }
      else if (pt.x > prev->x && pt.x > curr->x)
        val = 1 - val; // toggle val
      else
      {
        int d = CrossProductSign(*prev, *curr, pt);
        if (d == 0) return PointInPolygonResult::IsOn;
        if ((d < 0) == is_above) val = 1 - val;
      }
      is_above = !is_above;
      ++curr;
    }

    if (is_above != starting_above)
    {
      cend = polygon.cend();
      if (curr == cend) curr = cbegin;
      if (curr == cbegin) prev = cend - 1;
      else prev = curr - 1;
      int d = CrossProductSign(*prev, *curr, pt);
      if (d == 0) return PointInPolygonResult::IsOn;
      if ((d < 0) == is_above) val = 1 - val;
    }

    return (val == 0) ?
      PointInPolygonResult::IsOutside :
      PointInPolygonResult::IsInside;
  }

}  // namespace

#endif  // EATSTRACE_INTERNAL_CLIPPER_CORE_H

// --- third_party/clipper2/include/clipper2/clipper.engine.h ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  17 September 2024                                               *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2024                                         *
* Purpose   :  This is the main polygon clipping module                        *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/

#ifndef EATSTRACE_INTERNAL_CLIPPER_ENGINE_H
#define EATSTRACE_INTERNAL_CLIPPER_ENGINE_H

#include <queue>
#include <functional>
#include <memory>

namespace eatstrace_clipper2 {

	struct Scanline;
	struct IntersectNode;
	struct Active;
	struct Vertex;
	struct LocalMinima;
	struct OutRec;
	struct HorzSegment;

	//Note: all clipping operations except for Difference are commutative.
	enum class ClipType { NoClip, Intersection, Union, Difference, Xor };

	enum class PathType { Subject, Clip };
	enum class JoinWith { NoJoin, Left, Right };

	enum class VertexFlags : uint32_t {
		Empty = 0, OpenStart = 1, OpenEnd = 2, LocalMax = 4, LocalMin = 8
	};

	constexpr enum VertexFlags operator &(enum VertexFlags a, enum VertexFlags b)
	{
		return (enum VertexFlags)(uint32_t(a) & uint32_t(b));
	}

	constexpr enum VertexFlags operator |(enum VertexFlags a, enum VertexFlags b)
	{
		return (enum VertexFlags)(uint32_t(a) | uint32_t(b));
	}

	struct Vertex {
		Point64 pt;
		Vertex* next = nullptr;
		Vertex* prev = nullptr;
		VertexFlags flags = VertexFlags::Empty;
	};

	struct OutPt {
		Point64 pt;
		OutPt*	next = nullptr;
		OutPt*	prev = nullptr;
		OutRec* outrec;
		HorzSegment* horz = nullptr;

		OutPt(const Point64& pt_, OutRec* outrec_): pt(pt_), outrec(outrec_) {
			next = this;
			prev = this;
		}
	};

	class PolyPath;
	class PolyPath64;
	class PolyPathD;
	using PolyTree64 = PolyPath64;
	using PolyTreeD = PolyPathD;

	struct OutRec;
	typedef std::vector<OutRec*> OutRecList;

	//OutRec: contains a path in the clipping solution. Edges in the AEL will
	//have OutRec pointers assigned when they form part of the clipping solution.
	struct OutRec {
		size_t idx = 0;
		OutRec* owner = nullptr;
		Active* front_edge = nullptr;
		Active* back_edge = nullptr;
		OutPt* pts = nullptr;
		PolyPath* polypath = nullptr;
		OutRecList* splits = nullptr;
		OutRec* recursive_split = nullptr;
		Rect64 bounds = {};
		Path64 path;
		bool is_open = false;

		~OutRec() {
			if (splits) delete splits;
			// nb: don't delete the split pointers
			// as these are owned by ClipperBase's outrec_list_
		}
	};

	///////////////////////////////////////////////////////////////////
	//Important: UP and DOWN here are premised on Y-axis positive down
	//displays, which is the orientation used in Clipper's development.
	///////////////////////////////////////////////////////////////////

	struct Active {
		Point64 bot;
		Point64 top;
		int64_t curr_x = 0;		//current (updated at every new scanline)
		double dx = 0.0;
		int wind_dx = 1;			//1 or -1 depending on winding direction
		int wind_cnt = 0;
		int wind_cnt2 = 0;		//winding count of the opposite polytype
		OutRec* outrec = nullptr;
		//AEL: 'active edge list' (Vatti's AET - active edge table)
		//     a linked list of all edges (from left to right) that are present
		//     (or 'active') within the current scanbeam (a horizontal 'beam' that
		//     sweeps from bottom to top over the paths in the clipping operation).
		Active* prev_in_ael = nullptr;
		Active* next_in_ael = nullptr;
		//SEL: 'sorted edge list' (Vatti's ST - sorted table)
		//     linked list used when sorting edges into their new positions at the
		//     top of scanbeams, but also (re)used to process horizontals.
		Active* prev_in_sel = nullptr;
		Active* next_in_sel = nullptr;
		Active* jump = nullptr;
		Vertex* vertex_top = nullptr;
		LocalMinima* local_min = nullptr;  // the bottom of an edge 'bound' (also Vatti)
		bool is_left_bound = false;
		JoinWith join_with = JoinWith::NoJoin;
	};

	struct LocalMinima {
		Vertex* vertex;
		PathType polytype;
		bool is_open;
		LocalMinima(Vertex* v, PathType pt, bool open) :
			vertex(v), polytype(pt), is_open(open){}
	};

	struct IntersectNode {
		Point64 pt;
		Active* edge1;
		Active* edge2;
		IntersectNode() : pt(Point64(0,0)), edge1(NULL), edge2(NULL) {}
			IntersectNode(Active* e1, Active* e2, Point64& pt_) :
			pt(pt_), edge1(e1), edge2(e2) {}
	};

	struct HorzSegment {
		OutPt* left_op;
		OutPt* right_op = nullptr;
		bool left_to_right = true;
		HorzSegment() : left_op(nullptr) { }
		explicit HorzSegment(OutPt* op) : left_op(op) { }
	};

	struct HorzJoin {
		OutPt* op1 = nullptr;
		OutPt* op2 = nullptr;
		HorzJoin() {}
		explicit HorzJoin(OutPt* ltr, OutPt* rtl) : op1(ltr), op2(rtl) { }
	};

#ifdef USINGZ
	typedef std::function<void(const Point64& e1bot, const Point64& e1top,
		const Point64& e2bot, const Point64& e2top, Point64& pt)> ZCallback64;

	typedef std::function<void(const PointD& e1bot, const PointD& e1top,
		const PointD& e2bot, const PointD& e2top, PointD& pt)> ZCallbackD;
#endif

	typedef std::vector<HorzSegment> HorzSegmentList;
	typedef std::unique_ptr<LocalMinima> LocalMinima_ptr;
	typedef std::vector<LocalMinima_ptr> LocalMinimaList;
	typedef std::vector<IntersectNode> IntersectNodeList;

	// ReuseableDataContainer64 ------------------------------------------------

	class ReuseableDataContainer64 {
	private:
		friend class ClipperBase;
		LocalMinimaList minima_list_;
		std::vector<Vertex*> vertex_lists_;
		void AddLocMin(Vertex& vert, PathType polytype, bool is_open);
	public:
		virtual ~ReuseableDataContainer64();
		void Clear();
		void AddPaths(const Paths64& paths, PathType polytype, bool is_open);
	};

	// ClipperBase -------------------------------------------------------------

	class ClipperBase {
	private:
		ClipType cliptype_ = ClipType::NoClip;
		FillRule fillrule_ = FillRule::EvenOdd;
		FillRule fillpos = FillRule::Positive;
		int64_t bot_y_ = 0;
		bool minima_list_sorted_ = false;
		bool using_polytree_ = false;
		Active* actives_ = nullptr;
		Active *sel_ = nullptr;
		LocalMinimaList minima_list_;		//pointers in case of memory reallocs
		LocalMinimaList::iterator current_locmin_iter_;
		std::vector<Vertex*> vertex_lists_;
		std::priority_queue<int64_t> scanline_list_;
		IntersectNodeList intersect_nodes_;
        HorzSegmentList horz_seg_list_;
		std::vector<HorzJoin> horz_join_list_;
		void Reset();
		inline void InsertScanline(int64_t y);
		inline bool PopScanline(int64_t &y);
		inline bool PopLocalMinima(int64_t y, LocalMinima*& local_minima);
		void DisposeAllOutRecs();
		void DisposeVerticesAndLocalMinima();
		void DeleteEdges(Active*& e);
		inline void AddLocMin(Vertex &vert, PathType polytype, bool is_open);
		bool IsContributingClosed(const Active &e) const;
		inline bool IsContributingOpen(const Active &e) const;
		void SetWindCountForClosedPathEdge(Active &edge);
		void SetWindCountForOpenPathEdge(Active &e);
		void InsertLocalMinimaIntoAEL(int64_t bot_y);
		void InsertLeftEdge(Active &e);
		inline void PushHorz(Active &e);
		inline bool PopHorz(Active *&e);
		inline OutPt* StartOpenPath(Active &e, const Point64& pt);
		inline void UpdateEdgeIntoAEL(Active *e);
		void IntersectEdges(Active &e1, Active &e2, const Point64& pt);
		inline void DeleteFromAEL(Active &e);
		inline void AdjustCurrXAndCopyToSEL(const int64_t top_y);
		void DoIntersections(const int64_t top_y);
		void AddNewIntersectNode(Active &e1, Active &e2, const int64_t top_y);
		bool BuildIntersectList(const int64_t top_y);
		void ProcessIntersectList();
		void SwapPositionsInAEL(Active& edge1, Active& edge2);
		OutRec* NewOutRec();
		OutPt* AddOutPt(const Active &e, const Point64& pt);
		OutPt* AddLocalMinPoly(Active &e1, Active &e2,
			const Point64& pt, bool is_new = false);
		OutPt* AddLocalMaxPoly(Active &e1, Active &e2, const Point64& pt);
		void DoHorizontal(Active &horz);
		bool ResetHorzDirection(const Active &horz, const Vertex* max_vertex,
			int64_t &horz_left, int64_t &horz_right);
		void DoTopOfScanbeam(const int64_t top_y);
		Active *DoMaxima(Active &e);
		void JoinOutrecPaths(Active &e1, Active &e2);
		void FixSelfIntersects(OutRec* outrec);
		void DoSplitOp(OutRec* outRec, OutPt* splitOp);

		inline void AddTrialHorzJoin(OutPt* op);
		void ConvertHorzSegsToJoins();
		void ProcessHorzJoins();

		void Split(Active& e, const Point64& pt);
		inline void CheckJoinLeft(Active& e,
			const Point64& pt, bool check_curr_x = false);
		inline void CheckJoinRight(Active& e,
			const Point64& pt, bool check_curr_x = false);
	protected:
		bool preserve_collinear_ = true;
		bool reverse_solution_ = false;
		int error_code_ = 0;
		bool has_open_paths_ = false;
		bool succeeded_ = true;
		OutRecList outrec_list_; //pointers in case list memory reallocated
		bool ExecuteInternal(ClipType ct, FillRule ft, bool use_polytrees);
		void CleanCollinear(OutRec* outrec);
		bool CheckBounds(OutRec* outrec);
		bool CheckSplitOwner(OutRec* outrec, OutRecList* splits);
		void RecursiveCheckOwners(OutRec* outrec, PolyPath* polypath);
#ifdef USINGZ
		ZCallback64 zCallback_ = nullptr;
		void SetZ(const Active& e1, const Active& e2, Point64& pt);
#endif
		void CleanUp();  // unlike Clear, CleanUp preserves added paths
		void AddPath(const Path64& path, PathType polytype, bool is_open);
		void AddPaths(const Paths64& paths, PathType polytype, bool is_open);
	public:
		virtual ~ClipperBase();
		int ErrorCode() const { return error_code_; }
		void PreserveCollinear(bool val) { preserve_collinear_ = val; }
		bool PreserveCollinear() const { return preserve_collinear_;}
		void ReverseSolution(bool val) { reverse_solution_ = val; }
		bool ReverseSolution() const { return reverse_solution_; }
		void Clear();
		void AddReuseableData(const ReuseableDataContainer64& reuseable_data);
#ifdef USINGZ
		int64_t DefaultZ = 0;
#endif
	};

	// PolyPath / PolyTree --------------------------------------------------------

	//PolyTree: is intended as a READ-ONLY data structure for CLOSED paths returned
	//by clipping operations. While this structure is more complex than the
	//alternative Paths structure, it does preserve path 'ownership' - ie those
	//paths that contain (or own) other paths. This will be useful to some users.

	class PolyPath {
	protected:
		PolyPath* parent_;
	public:
		PolyPath(PolyPath* parent = nullptr): parent_(parent){}
		virtual ~PolyPath() {}
		//https://en.cppreference.com/w/cpp/language/rule_of_three
		PolyPath(const PolyPath&) = delete;
		PolyPath& operator=(const PolyPath&) = delete;

		unsigned Level() const
		{
			unsigned result = 0;
			const PolyPath* p = parent_;
			while (p) { ++result; p = p->parent_; }
			return result;
		}

		virtual PolyPath* AddChild(const Path64& path) = 0;

		virtual void Clear() = 0;
		virtual size_t Count() const { return 0; }

		const PolyPath* Parent() const { return parent_; }

		bool IsHole() const
		{
			unsigned lvl = Level();
			//Even levels except level 0
			return lvl && !(lvl & 1);
		}
	};

	typedef typename std::vector<std::unique_ptr<PolyPath64>> PolyPath64List;
	typedef typename std::vector<std::unique_ptr<PolyPathD>>  PolyPathDList;

	class PolyPath64 : public PolyPath {
	private:
		PolyPath64List childs_;
		Path64 polygon_;
	public:
		explicit PolyPath64(PolyPath64* parent = nullptr) : PolyPath(parent) {}
		explicit PolyPath64(PolyPath64* parent, const Path64& path) : PolyPath(parent) { polygon_ = path; }

		~PolyPath64() override {
			childs_.resize(0);
		}

		PolyPath64* operator [] (size_t index) const
		{
			return childs_[index].get(); //std::unique_ptr
		}

		PolyPath64* Child(size_t index) const
		{
			return childs_[index].get();
		}

		PolyPath64List::const_iterator begin() const { return childs_.cbegin(); }
		PolyPath64List::const_iterator end() const { return childs_.cend(); }

		PolyPath64* AddChild(const Path64& path) override
		{
			return childs_.emplace_back(std::make_unique<PolyPath64>(this, path)).get();
		}

		void Clear() override
		{
			childs_.resize(0);
		}

		size_t Count() const override
		{
			return childs_.size();
		}

		const Path64& Polygon() const { return polygon_; }

		double Area() const
		{
			return std::accumulate(childs_.cbegin(), childs_.cend(),
				eatstrace_clipper2::Area<int64_t>(polygon_),
				[](double a, const auto& child) {return a + child->Area(); });
		}

	};

	class PolyPathD : public PolyPath {
	private:
		PolyPathDList childs_;
		double scale_;
		PathD polygon_;
	public:
		explicit PolyPathD(PolyPathD* parent = nullptr) : PolyPath(parent)
		{
			scale_ = parent ? parent->scale_ : 1.0;
		}

		explicit PolyPathD(PolyPathD* parent, const Path64& path) : PolyPath(parent)
		{
			scale_ = parent ? parent->scale_ : 1.0;
			int error_code = 0;
			polygon_ = ScalePath<double, int64_t>(path, scale_, error_code);
		}

		explicit PolyPathD(PolyPathD* parent, const PathD& path) : PolyPath(parent)
		{
			scale_ = parent ? parent->scale_ : 1.0;
			polygon_ = path;
		}

		~PolyPathD() override {
			childs_.resize(0);
		}

		PolyPathD* operator [] (size_t index) const
		{
			return childs_[index].get();
		}

		PolyPathD* Child(size_t index) const
		{
			return childs_[index].get();
		}

		PolyPathDList::const_iterator begin() const { return childs_.cbegin(); }
		PolyPathDList::const_iterator end() const { return childs_.cend(); }

		void SetScale(double value) { scale_ = value; }
		double Scale() const { return scale_; }

		PolyPathD* AddChild(const Path64& path) override
		{
			return childs_.emplace_back(std::make_unique<PolyPathD>(this, path)).get();
		}

		PolyPathD* AddChild(const PathD& path)
		{
			return childs_.emplace_back(std::make_unique<PolyPathD>(this, path)).get();
		}

		void Clear() override
		{
			childs_.resize(0);
		}

		size_t Count() const override
		{
			return childs_.size();
		}

		const PathD& Polygon() const { return polygon_; }

		double Area() const
		{
			return std::accumulate(childs_.begin(), childs_.end(),
				eatstrace_clipper2::Area<double>(polygon_),
				[](double a, const auto& child) {return a + child->Area(); });
		}
	};

	class Clipper64 : public ClipperBase
	{
	private:
		void BuildPaths64(Paths64& solutionClosed, Paths64* solutionOpen);
		void BuildTree64(PolyPath64& polytree, Paths64& open_paths);
	public:
#ifdef USINGZ
		void SetZCallback(ZCallback64 cb) { zCallback_ = cb; }
#endif

		void AddSubject(const Paths64& subjects)
		{
			AddPaths(subjects, PathType::Subject, false);
		}
		void AddOpenSubject(const Paths64& open_subjects)
		{
			AddPaths(open_subjects, PathType::Subject, true);
		}
		void AddClip(const Paths64& clips)
		{
			AddPaths(clips, PathType::Clip, false);
		}

		bool Execute(ClipType clip_type,
			FillRule fill_rule, Paths64& closed_paths)
		{
			Paths64 dummy;
			return Execute(clip_type, fill_rule, closed_paths, dummy);
		}

		bool Execute(ClipType clip_type, FillRule fill_rule,
			Paths64& closed_paths, Paths64& open_paths)
		{
			closed_paths.clear();
			open_paths.clear();
			if (ExecuteInternal(clip_type, fill_rule, false))
					BuildPaths64(closed_paths, &open_paths);
			CleanUp();
			return succeeded_;
		}

		bool Execute(ClipType clip_type, FillRule fill_rule, PolyTree64& polytree)
		{
			Paths64 dummy;
			return Execute(clip_type, fill_rule, polytree, dummy);
		}

		bool Execute(ClipType clip_type,
			FillRule fill_rule, PolyTree64& polytree, Paths64& open_paths)
		{
			if (ExecuteInternal(clip_type, fill_rule, true))
			{
				open_paths.clear();
				polytree.Clear();
				BuildTree64(polytree, open_paths);
			}
			CleanUp();
			return succeeded_;
		}
	};

	class ClipperD : public ClipperBase {
	private:
		double scale_ = 1.0, invScale_ = 1.0;
#ifdef USINGZ
		ZCallbackD zCallbackD_ = nullptr;
#endif
		void BuildPathsD(PathsD& solutionClosed, PathsD* solutionOpen);
		void BuildTreeD(PolyPathD& polytree, PathsD& open_paths);
	public:
		explicit ClipperD(int precision = 2) : ClipperBase()
		{
			CheckPrecisionRange(precision, error_code_);
			// to optimize scaling / descaling precision
			// set the scale to a power of double's radix (2) (#25)
			scale_ = std::pow(std::numeric_limits<double>::radix,
				std::ilogb(std::pow(10, precision)) + 1);
			invScale_ = 1 / scale_;
		}

#ifdef USINGZ
		void SetZCallback(ZCallbackD cb) { zCallbackD_ = cb; }

		void ZCB(const Point64& e1bot, const Point64& e1top,
			const Point64& e2bot, const Point64& e2top, Point64& pt)
		{
			// de-scale (x & y)
			// temporarily convert integers to their initial float values
			// this will slow clipping marginally but will make it much easier
			// to understand the coordinates passed to the callback function
			PointD tmp = PointD(pt) * invScale_;
			PointD e1b = PointD(e1bot) * invScale_;
			PointD e1t = PointD(e1top) * invScale_;
			PointD e2b = PointD(e2bot) * invScale_;
			PointD e2t = PointD(e2top) * invScale_;
			zCallbackD_(e1b,e1t, e2b, e2t, tmp);
			pt.z = tmp.z; // only update 'z'
		}

		void CheckCallback()
		{
			if(zCallbackD_)
				// if the user defined float point callback has been assigned
				// then assign the proxy callback function
				ClipperBase::zCallback_ =
					std::bind(&ClipperD::ZCB, this, std::placeholders::_1,
					std::placeholders::_2, std::placeholders::_3,
					std::placeholders::_4, std::placeholders::_5);
			else
				ClipperBase::zCallback_ = nullptr;
		}

#endif

		void AddSubject(const PathsD& subjects)
		{
			AddPaths(ScalePaths<int64_t, double>(subjects, scale_, error_code_), PathType::Subject, false);
		}

		void AddOpenSubject(const PathsD& open_subjects)
		{
			AddPaths(ScalePaths<int64_t, double>(open_subjects, scale_, error_code_), PathType::Subject, true);
		}

		void AddClip(const PathsD& clips)
		{
			AddPaths(ScalePaths<int64_t, double>(clips, scale_, error_code_), PathType::Clip, false);
		}

		bool Execute(ClipType clip_type, FillRule fill_rule, PathsD& closed_paths)
		{
			PathsD dummy;
			return Execute(clip_type, fill_rule, closed_paths, dummy);
		}

		bool Execute(ClipType clip_type,
			FillRule fill_rule, PathsD& closed_paths, PathsD& open_paths)
		{
#ifdef USINGZ
			CheckCallback();
#endif
			if (ExecuteInternal(clip_type, fill_rule, false))
			{
				BuildPathsD(closed_paths, &open_paths);
			}
			CleanUp();
			return succeeded_;
		}

		bool Execute(ClipType clip_type, FillRule fill_rule, PolyTreeD& polytree)
		{
			PathsD dummy;
			return Execute(clip_type, fill_rule, polytree, dummy);
		}

		bool Execute(ClipType clip_type,
			FillRule fill_rule, PolyTreeD& polytree, PathsD& open_paths)
		{
#ifdef USINGZ
			CheckCallback();
#endif
			if (ExecuteInternal(clip_type, fill_rule, true))
			{
				polytree.Clear();
				polytree.SetScale(invScale_);
				open_paths.clear();
				BuildTreeD(polytree, open_paths);
			}
			CleanUp();
			return succeeded_;
		}

	};

}  // namespace

#endif  // EATSTRACE_INTERNAL_CLIPPER_ENGINE_H

// --- third_party/clipper2/include/clipper2/clipper.offset.h ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  22 January 2025                                                 *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2025                                         *
* Purpose   :  Path Offset (Inflate/Shrink)                                    *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/

#ifndef CLIPPER_OFFSET_H_
#define CLIPPER_OFFSET_H_

#include <optional>

namespace eatstrace_clipper2 {

enum class JoinType { Square, Bevel, Round, Miter };
//Square : Joins are 'squared' at exactly the offset distance (more complex code)
//Bevel  : Similar to Square, but the offset distance varies with angle (simple code & faster)

enum class EndType {Polygon, Joined, Butt, Square, Round};
//Butt   : offsets both sides of a path, with square blunt ends
//Square : offsets both sides of a path, with square extended ends
//Round  : offsets both sides of a path, with round extended ends
//Joined : offsets both sides of a path, with joined ends
//Polygon: offsets only one side of a closed path

typedef std::function<double(const Path64& path, const PathD& path_normals, size_t curr_idx, size_t prev_idx)> DeltaCallback64;

class ClipperOffset {
private:

	class Group {
	public:
		Paths64 paths_in;
    std::optional<size_t> lowest_path_idx{};
		bool is_reversed = false;
		JoinType join_type;
		EndType end_type;
		Group(const Paths64& _paths, JoinType _join_type, EndType _end_type);
	};

	int   error_code_ = 0;
	double delta_ = 0.0;
	double group_delta_ = 0.0;
	double temp_lim_ = 0.0;
	double steps_per_rad_ = 0.0;
	double step_sin_ = 0.0;
	double step_cos_ = 0.0;
	PathD norms;
	Path64 path_out;
	Paths64* solution = nullptr;
	PolyTree64* solution_tree = nullptr;
	std::vector<Group> groups_;
	JoinType join_type_ = JoinType::Bevel;
	EndType end_type_ = EndType::Polygon;

	double miter_limit_ = 0.0;
	double arc_tolerance_ = 0.0;
	bool preserve_collinear_ = false;
	bool reverse_solution_ = false;

#ifdef USINGZ
	ZCallback64 zCallback64_ = nullptr;
	void ZCB(const Point64& bot1, const Point64& top1,
		const Point64& bot2, const Point64& top2, Point64& ip);
#endif
	DeltaCallback64 deltaCallback64_ = nullptr;
	size_t CalcSolutionCapacity();
	bool CheckReverseOrientation();
	void DoBevel(const Path64& path, size_t j, size_t k);
	void DoSquare(const Path64& path, size_t j, size_t k);
	void DoMiter(const Path64& path, size_t j, size_t k, double cos_a);
	void DoRound(const Path64& path, size_t j, size_t k, double angle);
	void BuildNormals(const Path64& path);
	void OffsetPolygon(Group& group, const Path64& path);
	void OffsetOpenJoined(Group& group, const Path64& path);
	void OffsetOpenPath(Group& group, const Path64& path);
	void OffsetPoint(Group& group, const Path64& path, size_t j, size_t k);
	void DoGroupOffset(Group &group);
	void ExecuteInternal(double delta);
public:
	explicit ClipperOffset(double miter_limit = 2.0,
		double arc_tolerance = 0.0,
		bool preserve_collinear = false,
		bool reverse_solution = false) :
		miter_limit_(miter_limit), arc_tolerance_(arc_tolerance),
		preserve_collinear_(preserve_collinear),
		reverse_solution_(reverse_solution) { }

	~ClipperOffset() { Clear(); }

	int ErrorCode() const { return error_code_; }
	void AddPath(const Path64& path, JoinType jt_, EndType et_);
	void AddPaths(const Paths64& paths, JoinType jt_, EndType et_);
	void Clear() { groups_.clear(); norms.clear(); }
	
	void Execute(double delta, Paths64& sols_64);
	void Execute(double delta, PolyTree64& polytree);
	void Execute(DeltaCallback64 delta_cb, Paths64& paths);

	double MiterLimit() const { return miter_limit_; }
	void MiterLimit(double miter_limit) { miter_limit_ = miter_limit; }

	//ArcTolerance: needed for rounded offsets (See offset_triginometry2.svg)
	double ArcTolerance() const { return arc_tolerance_; }
	void ArcTolerance(double arc_tolerance) { arc_tolerance_ = arc_tolerance; }

	bool PreserveCollinear() const { return preserve_collinear_; }
	void PreserveCollinear(bool preserve_collinear){preserve_collinear_ = preserve_collinear;}
	
	bool ReverseSolution() const { return reverse_solution_; }
	void ReverseSolution(bool reverse_solution) {reverse_solution_ = reverse_solution;}

#ifdef USINGZ
	void SetZCallback(ZCallback64 cb) { zCallback64_ = cb; }
#endif
	void SetDeltaCallback(DeltaCallback64 cb) { deltaCallback64_ = cb; }

};

}
#endif /* CLIPPER_OFFSET_H_ */

// --- third_party/clipper2/include/clipper2/clipper.rectclip.h ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  5 July 2024                                                     *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2024                                         *
* Purpose   :  FAST rectangular clipping                                       *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/

#ifndef EATSTRACE_INTERNAL_CLIPPER_RECTCLIP_H
#define EATSTRACE_INTERNAL_CLIPPER_RECTCLIP_H

#include <queue>

namespace eatstrace_clipper2
{

  // Location: the order is important here, see StartLocsIsClockwise()
  enum class Location { Left, Top, Right, Bottom, Inside };

  class OutPt2;
  typedef std::vector<OutPt2*> OutPt2List;

  class OutPt2 {
  public:
    Point64 pt;
    size_t owner_idx = 0;
    OutPt2List* edge = nullptr;
    OutPt2* next = nullptr;
    OutPt2* prev = nullptr;
  };

  //------------------------------------------------------------------------------
  // RectClip64
  //------------------------------------------------------------------------------

  class RectClip64 {
  private:
    void ExecuteInternal(const Path64& path);
    Path64 GetPath(OutPt2*& op);
  protected:
    const Rect64 rect_;
    const Path64 rect_as_path_;
    const Point64 rect_mp_;
    Rect64 path_bounds_;
    std::deque<OutPt2> op_container_;
    OutPt2List results_;  // each path can be broken into multiples
    OutPt2List edges_[8]; // clockwise and counter-clockwise
    std::vector<Location> start_locs_;
    void CheckEdges();
    void TidyEdges(size_t idx, OutPt2List& cw, OutPt2List& ccw);
    void GetNextLocation(const Path64& path,
      Location& loc, size_t& i, size_t highI);
    OutPt2* Add(Point64 pt, bool start_new = false);
    void AddCorner(Location prev, Location curr);
    void AddCorner(Location& loc, bool isClockwise);
  public:
    explicit RectClip64(const Rect64& rect) :
      rect_(rect),
      rect_as_path_(rect.AsPath()),
      rect_mp_(rect.MidPoint()) {}
    Paths64 Execute(const Paths64& paths);
  };

  //------------------------------------------------------------------------------
  // RectClipLines64
  //------------------------------------------------------------------------------

  class RectClipLines64 : public RectClip64 {
  private:
    void ExecuteInternal(const Path64& path);
    Path64 GetPath(OutPt2*& op);
  public:
    explicit RectClipLines64(const Rect64& rect) : RectClip64(rect) {}
    Paths64 Execute(const Paths64& paths);
  };

} // Clipper2Lib namespace
#endif  // EATSTRACE_INTERNAL_CLIPPER_RECTCLIP_H

// --- third_party/clipper2/include/clipper2/clipper.minkowski.h ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  1 November 2023                                                 *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2023                                         *
* Purpose   :  Minkowski Sum and Difference                                    *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/

#ifndef EATSTRACE_INTERNAL_CLIPPER_MINKOWSKI_H
#define EATSTRACE_INTERNAL_CLIPPER_MINKOWSKI_H


namespace eatstrace_clipper2
{

  namespace detail
  {
    inline Paths64 Minkowski(const Path64& pattern, const Path64& path, bool isSum, bool isClosed)
    {
      size_t delta = isClosed ? 0 : 1;
      size_t patLen = pattern.size(), pathLen = path.size();
      if (patLen == 0 || pathLen == 0) return Paths64();
      Paths64 tmp;
      tmp.reserve(pathLen);

      if (isSum)
      {
        for (const Point64& p : path)
        {
          Path64 path2(pattern.size());
          std::transform(pattern.cbegin(), pattern.cend(),
            path2.begin(), [p](const Point64& pt2) {return p + pt2; });
          tmp.emplace_back(std::move(path2));
        }
      }
      else
      {
        for (const Point64& p : path)
        {
          Path64 path2(pattern.size());
          std::transform(pattern.cbegin(), pattern.cend(),
            path2.begin(), [p](const Point64& pt2) {return p - pt2; });
          tmp.emplace_back(std::move(path2));
        }
      }

      Paths64 result;
      result.reserve((pathLen - delta) * patLen);
      size_t g = isClosed ? pathLen - 1 : 0;
      for (size_t h = patLen - 1, i = delta; i < pathLen; ++i)
      {
        for (size_t j = 0; j < patLen; j++)
        {
          Path64 quad;
          quad.reserve(4);
          {
            quad.emplace_back(tmp[g][h]);
            quad.emplace_back(tmp[i][h]);
            quad.emplace_back(tmp[i][j]);
            quad.emplace_back(tmp[g][j]);
          }
          if (!IsPositive(quad))
            std::reverse(quad.begin(), quad.end());
          result.emplace_back(std::move(quad));
          h = j;
        }
        g = i;
      }
      return result;
    }

    inline Paths64 Union(const Paths64& subjects, FillRule fillrule)
    {
      Paths64 result;
      Clipper64 clipper;
      clipper.AddSubject(subjects);
      clipper.Execute(ClipType::Union, fillrule, result);
      return result;
    }

  } // namespace internal

  inline Paths64 MinkowskiSum(const Path64& pattern, const Path64& path, bool isClosed)
  {
    return detail::Union(detail::Minkowski(pattern, path, true, isClosed), FillRule::NonZero);
  }

  inline PathsD MinkowskiSum(const PathD& pattern, const PathD& path, bool isClosed, int decimalPlaces = 2)
  {
    int error_code = 0;
    double scale = pow(10, decimalPlaces);
    Path64 pat64 = ScalePath<int64_t, double>(pattern, scale, error_code);
    Path64 path64 = ScalePath<int64_t, double>(path, scale, error_code);
    Paths64 tmp = detail::Union(detail::Minkowski(pat64, path64, true, isClosed), FillRule::NonZero);
    return ScalePaths<double, int64_t>(tmp, 1 / scale, error_code);
  }

  inline Paths64 MinkowskiDiff(const Path64& pattern, const Path64& path, bool isClosed)
  {
    return detail::Union(detail::Minkowski(pattern, path, false, isClosed), FillRule::NonZero);
  }

  inline PathsD MinkowskiDiff(const PathD& pattern, const PathD& path, bool isClosed, int decimalPlaces = 2)
  {
    int error_code = 0;
    double scale = pow(10, decimalPlaces);
    Path64 pat64 = ScalePath<int64_t, double>(pattern, scale, error_code);
    Path64 path64 = ScalePath<int64_t, double>(path, scale, error_code);
    Paths64 tmp = detail::Union(detail::Minkowski(pat64, path64, false, isClosed), FillRule::NonZero);
    return ScalePaths<double, int64_t>(tmp, 1 / scale, error_code);
  }

} // Clipper2Lib namespace

#endif  // EATSTRACE_INTERNAL_CLIPPER_MINKOWSKI_H

// --- third_party/clipper2/include/clipper2/clipper.triangulation.h ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  6 December 2025                                                 *
* Release   :  BETA RELEASE                                                    *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2025                                         *
* Purpose   :  Delaunay Triangulation                                          *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/

#ifndef EATSTRACE_INTERNAL_CLIPPER_TRIANGULATION_H
#define EATSTRACE_INTERNAL_CLIPPER_TRIANGULATION_H

#include <stack>

namespace eatstrace_clipper2
{

  enum class TriangulateResult { success, fail, no_polygons, paths_intersect };

  // Triangulate - this function will not accept intesecting paths
  TriangulateResult Triangulate(const Paths64& pp, Paths64& solution, bool useDelaunay = true);
  TriangulateResult Triangulate(const PathsD& pp, int decPlaces, PathsD& solution, bool useDelaunay = true);

} // Clipper2Lib namespace
#endif  // EATSTRACE_INTERNAL_CLIPPER_TRIANGULATION_H

// --- third_party/clipper2/include/clipper2/clipper.h ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  5 March 2025                                                    *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2025                                         *
* Purpose   :  This module provides a simple interface to the Clipper Library  *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/

#ifndef EATSTRACE_INTERNAL_CLIPPER_H
#define EATSTRACE_INTERNAL_CLIPPER_H

#include <type_traits>

namespace eatstrace_clipper2 {

  inline Paths64 BooleanOp(ClipType cliptype, FillRule fillrule,
    const Paths64& subjects, const Paths64& clips)
  {
    Paths64 result;
    Clipper64 clipper;
    clipper.AddSubject(subjects);
    clipper.AddClip(clips);
    clipper.Execute(cliptype, fillrule, result);
    return result;
  }

  inline void BooleanOp(ClipType cliptype, FillRule fillrule,
    const Paths64& subjects, const Paths64& clips, PolyTree64& solution)
  {
    Paths64 sol_open;
    Clipper64 clipper;
    clipper.AddSubject(subjects);
    clipper.AddClip(clips);
    clipper.Execute(cliptype, fillrule, solution, sol_open);
  }

  inline PathsD BooleanOp(ClipType cliptype, FillRule fillrule,
    const PathsD& subjects, const PathsD& clips, int precision = 2)
  {
    int error_code = 0;
    CheckPrecisionRange(precision, error_code);
    PathsD result;
    if (error_code) return result;
    ClipperD clipper(precision);
    clipper.AddSubject(subjects);
    clipper.AddClip(clips);
    clipper.Execute(cliptype, fillrule, result);
    return result;
  }

  inline void BooleanOp(ClipType cliptype, FillRule fillrule,
    const PathsD& subjects, const PathsD& clips,
    PolyTreeD& polytree, int precision = 2)
  {
    polytree.Clear();
    int error_code = 0;
    CheckPrecisionRange(precision, error_code);
    if (error_code) return;
    ClipperD clipper(precision);
    clipper.AddSubject(subjects);
    clipper.AddClip(clips);
    clipper.Execute(cliptype, fillrule, polytree);
  }

  inline Paths64 Intersect(const Paths64& subjects, const Paths64& clips, FillRule fillrule)
  {
    return BooleanOp(ClipType::Intersection, fillrule, subjects, clips);
  }

  inline PathsD Intersect(const PathsD& subjects, const PathsD& clips, FillRule fillrule, int decimal_prec = 2)
  {
    return BooleanOp(ClipType::Intersection, fillrule, subjects, clips, decimal_prec);
  }

  inline Paths64 Union(const Paths64& subjects, const Paths64& clips, FillRule fillrule)
  {
    return BooleanOp(ClipType::Union, fillrule, subjects, clips);
  }

  inline PathsD Union(const PathsD& subjects, const PathsD& clips, FillRule fillrule, int decimal_prec = 2)
  {
    return BooleanOp(ClipType::Union, fillrule, subjects, clips, decimal_prec);
  }

  inline Paths64 Union(const Paths64& subjects, FillRule fillrule)
  {
    Paths64 result;
    Clipper64 clipper;
    clipper.AddSubject(subjects);
    clipper.Execute(ClipType::Union, fillrule, result);
    return result;
  }

  inline PathsD Union(const PathsD& subjects, FillRule fillrule, int precision = 2)
  {
    PathsD result;
    int error_code = 0;
    CheckPrecisionRange(precision, error_code);
    if (error_code) return result;
    ClipperD clipper(precision);
    clipper.AddSubject(subjects);
    clipper.Execute(ClipType::Union, fillrule, result);
    return result;
  }

  inline Paths64 Difference(const Paths64& subjects, const Paths64& clips, FillRule fillrule)
  {
    return BooleanOp(ClipType::Difference, fillrule, subjects, clips);
  }

  inline PathsD Difference(const PathsD& subjects, const PathsD& clips, FillRule fillrule, int decimal_prec = 2)
  {
    return BooleanOp(ClipType::Difference, fillrule, subjects, clips, decimal_prec);
  }

  inline Paths64 Xor(const Paths64& subjects, const Paths64& clips, FillRule fillrule)
  {
    return BooleanOp(ClipType::Xor, fillrule, subjects, clips);
  }

  inline PathsD Xor(const PathsD& subjects, const PathsD& clips, FillRule fillrule, int decimal_prec = 2)
  {
    return BooleanOp(ClipType::Xor, fillrule, subjects, clips, decimal_prec);
  }

  inline Paths64 InflatePaths(const Paths64& paths, double delta,
    JoinType jt, EndType et, double miter_limit = 2.0,
    double arc_tolerance = 0.0)
  {
    if (delta==0.0) return paths;
    ClipperOffset clip_offset(miter_limit, arc_tolerance);
    clip_offset.AddPaths(paths, jt, et);
    Paths64 solution;
    clip_offset.Execute(delta, solution);
    return solution;
  }

  inline PathsD InflatePaths(const PathsD& paths, double delta,
    JoinType jt, EndType et, double miter_limit = 2.0,
    int precision = 2, double arc_tolerance = 0.0)
  {
    int error_code = 0;
    CheckPrecisionRange(precision, error_code);
    if (delta==0.0) return paths;
    if (error_code) return PathsD();
    const double scale = std::pow(10, precision);
    ClipperOffset clip_offset(miter_limit, arc_tolerance * scale);
    clip_offset.AddPaths(ScalePaths<int64_t,double>(paths, scale, error_code), jt, et);
    if (error_code) return PathsD();
    Paths64 solution;
    clip_offset.Execute(delta * scale, solution);
    return ScalePaths<double, int64_t>(solution, 1 / scale, error_code);
  }
  
  template <typename T>
  inline Path<T> TranslatePath(const Path<T>& path, T dx, T dy)
  {
    Path<T> result;
    result.reserve(path.size());
    std::transform(path.begin(), path.end(), back_inserter(result),
      [dx, dy](const auto& pt) { return Point<T>(pt.x + dx, pt.y +dy); });
    return result;
  }

  inline Path64 TranslatePath(const Path64& path, int64_t dx, int64_t dy)
  {
    return TranslatePath<int64_t>(path, dx, dy);
  }

  inline PathD TranslatePath(const PathD& path, double dx, double dy)
  {
    return TranslatePath<double>(path, dx, dy);
  }

  template <typename T>
  inline Paths<T> TranslatePaths(const Paths<T>& paths, T dx, T dy)
  {
    Paths<T> result;
    result.reserve(paths.size());
    std::transform(paths.begin(), paths.end(), back_inserter(result),
      [dx, dy](const auto& path) { return TranslatePath(path, dx, dy); });
    return result;
  }

  inline Paths64 TranslatePaths(const Paths64& paths, int64_t dx, int64_t dy)
  {
    return TranslatePaths<int64_t>(paths, dx, dy);
  }

  inline PathsD TranslatePaths(const PathsD& paths, double dx, double dy)
  {
    return TranslatePaths<double>(paths, dx, dy);
  }

  inline Paths64 RectClip(const Rect64& rect, const Paths64& paths)
  {
    if (rect.IsEmpty() || paths.empty()) return Paths64();
    RectClip64 rc(rect);
    return rc.Execute(paths);
  }

  inline Paths64 RectClip(const Rect64& rect, const Path64& path)
  {
    if (rect.IsEmpty() || path.empty()) return Paths64();
    RectClip64 rc(rect);
    return rc.Execute(Paths64{ path });
  }

  inline PathsD RectClip(const RectD& rect, const PathsD& paths, int precision = 2)
  {
    if (rect.IsEmpty() || paths.empty()) return PathsD();
    int error_code = 0;
    CheckPrecisionRange(precision, error_code);
    if (error_code) return PathsD();
    const double scale = std::pow(10, precision);
    Rect64 r = ScaleRect<int64_t, double>(rect, scale);
    RectClip64 rc(r);
    Paths64 pp = ScalePaths<int64_t, double>(paths, scale, error_code);
    if (error_code) return PathsD(); // ie: error_code result is lost
    return ScalePaths<double, int64_t>(
      rc.Execute(pp), 1 / scale, error_code);
  }

  inline PathsD RectClip(const RectD& rect, const PathD& path, int precision = 2)
  {
    return RectClip(rect, PathsD{ path }, precision);
  }

  inline Paths64 RectClipLines(const Rect64& rect, const Paths64& lines)
  {
    if (rect.IsEmpty() || lines.empty()) return Paths64();
    RectClipLines64 rcl(rect);
    return rcl.Execute(lines);
  }

  inline Paths64 RectClipLines(const Rect64& rect, const Path64& line)
  {
    return RectClipLines(rect, Paths64{ line });
  }

  inline PathsD RectClipLines(const RectD& rect, const PathsD& lines, int precision = 2)
  {
    if (rect.IsEmpty() || lines.empty()) return PathsD();
    int error_code = 0;
    CheckPrecisionRange(precision, error_code);
    if (error_code) return PathsD();
    const double scale = std::pow(10, precision);
    Rect64 r = ScaleRect<int64_t, double>(rect, scale);
    RectClipLines64 rcl(r);
    Paths64 p = ScalePaths<int64_t, double>(lines, scale, error_code);
    if (error_code) return PathsD();
    p = rcl.Execute(p);
    return ScalePaths<double, int64_t>(p, 1 / scale, error_code);
  }

  inline PathsD RectClipLines(const RectD& rect, const PathD& line, int precision = 2)
  {
    return RectClipLines(rect, PathsD{ line }, precision);
  }

  namespace details
  {

    inline void PolyPathToPaths64(const PolyPath64& polypath, Paths64& paths)
    {
      paths.emplace_back(polypath.Polygon());
      for (const auto& child : polypath)
        PolyPathToPaths64(*child, paths);
    }

    inline void PolyPathToPathsD(const PolyPathD& polypath, PathsD& paths)
    {
      paths.emplace_back(polypath.Polygon());
      for (const auto& child : polypath)
        PolyPathToPathsD(*child, paths);
    }

    inline bool PolyPath64ContainsChildren(const PolyPath64& pp)
    {
      for (const auto& child : pp)
      {
        // return false if this child isn't fully contained by its parent

        // checking for a single vertex outside is a bit too crude since
        // it doesn't account for rounding errors. It's better to check
        // for consecutive vertices found outside the parent's polygon.

        int outsideCnt = 0;
        for (const Point64& pt : child->Polygon())
        {
          PointInPolygonResult result = PointInPolygon(pt, pp.Polygon());
          if (result == PointInPolygonResult::IsInside) --outsideCnt;
          else if (result == PointInPolygonResult::IsOutside) ++outsideCnt;
          if (outsideCnt > 1) return false;
          else if (outsideCnt < -1) break;
        }

        // now check any nested children too
        if (child->Count() > 0 && !PolyPath64ContainsChildren(*child))
          return false;
      }
      return true;
    }

    static void OutlinePolyPath(std::ostream& os,
      size_t idx, bool isHole, size_t count, const std::string& preamble)
    {
      std::string plural = (count == 1) ? "." : "s.";
      if (isHole)
        os << preamble << "+- Hole (" << idx << ") contains " << count <<
        " nested polygon" << plural << std::endl;
      else
        os << preamble << "+- Polygon (" << idx << ") contains " << count <<
          " hole" << plural << std::endl;
    }

    static void OutlinePolyPath64(std::ostream& os, const PolyPath64& pp,
      size_t idx, std::string preamble)
    {
      OutlinePolyPath(os, idx, pp.IsHole(), pp.Count(), preamble);
      for (size_t i = 0; i < pp.Count(); ++i)
        if (pp.Child(i)->Count())
          details::OutlinePolyPath64(os, *pp.Child(i), i, preamble + "  ");
    }

    static void OutlinePolyPathD(std::ostream& os, const PolyPathD& pp,
      size_t idx, std::string preamble)
    {
      OutlinePolyPath(os, idx, pp.IsHole(), pp.Count(), preamble);
      for (size_t i = 0; i < pp.Count(); ++i)
        if (pp.Child(i)->Count())
          details::OutlinePolyPathD(os, *pp.Child(i), i, preamble + "  ");
    }

    template<typename T, typename U>
    inline constexpr void MakePathGeneric(const T an_array,
      size_t array_size, std::vector<U>& result)
    {
      result.reserve(array_size / 2);
      for (size_t i = 0; i < array_size; i +=2)
#ifdef USINGZ
        result.emplace_back( an_array[i], an_array[i + 1], 0 );
#else
        result.emplace_back( an_array[i], an_array[i + 1] );
#endif
    }

    inline size_t GetNext(size_t current, size_t high,
      const std::vector<bool>& flags)
    {
      ++current;
      while (current <= high && flags[current]) ++current;
      if (current <= high) return current;
      current = 0;
      while (flags[current]) ++current;
      return current;
    }

    inline size_t GetPrior(size_t current, size_t high,
      const std::vector<bool>& flags)
    {
      if (current == 0) current = high;
      else --current;
      while (current > 0 && flags[current]) --current;
      if (!flags[current]) return current;
      current = high;
      while (flags[current]) --current;
      return current;
    }

  } // end details namespace

  inline std::ostream& operator<< (std::ostream& os, const PolyTree64& pp)
  {
    std::string plural = (pp.Count() == 1) ? " polygon." : " polygons.";
    os << std::endl << "Polytree with " << pp.Count() << plural << std::endl;
      for (size_t i = 0; i < pp.Count(); ++i)
        if (pp.Child(i)->Count())
          details::OutlinePolyPath64(os, *pp.Child(i), i, "  ");
    os << std::endl << std::endl;
    return os;
  }

  inline std::ostream& operator<< (std::ostream& os, const PolyTreeD& pp)
  {
    std::string plural = (pp.Count() == 1) ? " polygon." : " polygons.";
    os << std::endl << "Polytree with " << pp.Count() << plural << std::endl;
    for (size_t i = 0; i < pp.Count(); ++i)
      if (pp.Child(i)->Count())
        details::OutlinePolyPathD(os, *pp.Child(i), i, "  ");
    os << std::endl << std::endl;
    if (!pp.Level()) os << std::endl;
    return os;
  }

  inline Paths64 PolyTreeToPaths64(const PolyTree64& polytree)
  {
    Paths64 result;
    for (const auto& child : polytree)
      details::PolyPathToPaths64(*child, result);
    return result;
  }

  inline PathsD PolyTreeToPathsD(const PolyTreeD& polytree)
  {
    PathsD result;
    for (const auto& child : polytree)
      details::PolyPathToPathsD(*child, result);
    return result;
  }

  inline bool CheckPolytreeFullyContainsChildren(const PolyTree64& polytree)
  {
    for (const auto& child : polytree)
      if (child->Count() > 0 &&
        !details::PolyPath64ContainsChildren(*child))
          return false;
    return true;
  }

  template<typename T,
    typename std::enable_if<
      std::is_integral<T>::value &&
      !std::is_same<char, T>::value, bool
    >::type = true>
  inline Path64 MakePath(const std::vector<T>& list)
  {
    const auto size = list.size() - list.size() % 2;
    if (list.size() != size)
      DoError(non_pair_error_i);  // non-fatal without exception handling
    Path64 result;
    details::MakePathGeneric(list, size, result);
    return result;
  }

  template<typename T, std::size_t N,
    typename std::enable_if<
      std::is_integral<T>::value &&
      !std::is_same<char, T>::value, bool
    >::type = true>
  inline Path64 MakePath(const T(&list)[N])
  {
    // Make the compiler error on unpaired value (i.e. no runtime effects).
    static_assert(N % 2 == 0, "MakePath requires an even number of arguments");
    Path64 result;
    details::MakePathGeneric(list, N, result);
    return result;
  }

  template<typename T,
    typename std::enable_if<
      std::is_arithmetic<T>::value &&
      !std::is_same<char, T>::value, bool
    >::type = true>
  inline PathD MakePathD(const std::vector<T>& list)
  {
    const auto size = list.size() - list.size() % 2;
    if (list.size() != size)
      DoError(non_pair_error_i);  // non-fatal without exception handling
    PathD result;
    details::MakePathGeneric(list, size, result);
    return result;
  }

  template<typename T, std::size_t N,
    typename std::enable_if<
      std::is_arithmetic<T>::value &&
      !std::is_same<char, T>::value, bool
    >::type = true>
  inline PathD MakePathD(const T(&list)[N])
  {
    // Make the compiler error on unpaired value (i.e. no runtime effects).
    static_assert(N % 2 == 0, "MakePath requires an even number of arguments");
    PathD result;
    details::MakePathGeneric(list, N, result);
    return result;
  }

#ifdef USINGZ
  template<typename T2, std::size_t N>
  inline Path64 MakePathZ(const T2(&list)[N])
  {
    static_assert(N % 3 == 0 && std::numeric_limits<T2>::is_integer,
      "MakePathZ requires integer values in multiples of 3");
    std::size_t size = N / 3;
    Path64 result(size);
    for (size_t i = 0; i < size; ++i)
      result[i] = Point64(list[i * 3],
        list[i * 3 + 1], list[i * 3 + 2]);
    return result;
  }

  template<typename T2, std::size_t N>
  inline PathD MakePathZD(const T2(&list)[N])
  {
    static_assert(N % 3 == 0,
      "MakePathZD requires values in multiples of 3");
    std::size_t size = N / 3;
    PathD result(size);
    if constexpr (std::numeric_limits<T2>::is_integer)
      for (size_t i = 0; i < size; ++i)
        result[i] = PointD(list[i * 3],
          list[i * 3 + 1], list[i * 3 + 2]);
    else
      for (size_t i = 0; i < size; ++i)
        result[i] = PointD(list[i * 3], list[i * 3 + 1],
          static_cast<int64_t>(list[i * 3 + 2]));
    return result;
  }
#endif

  inline Path64 TrimCollinear(const Path64& p, bool is_open_path = false)
  {
    size_t len = p.size();
    if (len < 3)
    {
      if (!is_open_path || len < 2 || p[0] == p[1]) return Path64();
      else return p;
    }

    Path64 dst;
    dst.reserve(len);
    Path64::const_iterator srcIt = p.cbegin(), prevIt, stop = p.cend() - 1;

    if (!is_open_path)
    {
      while (srcIt != stop && IsCollinear(*stop, *srcIt, *(srcIt + 1)))
        ++srcIt;
      while (srcIt != stop && IsCollinear(*(stop - 1), *stop, *srcIt))
        --stop;
      if (srcIt == stop) return Path64();
    }

    prevIt = srcIt++;
    dst.emplace_back(*prevIt);
    for (; srcIt != stop; ++srcIt)
    {
      if (!IsCollinear(*prevIt, *srcIt, *(srcIt + 1)))
      {
        prevIt = srcIt;
        dst.emplace_back(*prevIt);
      }
    }

    if (is_open_path)
      dst.emplace_back(*srcIt);
    else if (!IsCollinear(*prevIt, *stop, dst[0]))
      dst.emplace_back(*stop);
    else
    {
      while (dst.size() > 2 &&
        IsCollinear(dst[dst.size() - 1], dst[dst.size() - 2], dst[0]))
          dst.pop_back();
      if (dst.size() < 3) return Path64();
    }
    return dst;
  }

  inline PathD TrimCollinear(const PathD& path, int precision, bool is_open_path = false)
  {
    int error_code = 0;
    CheckPrecisionRange(precision, error_code);
    if (error_code) return PathD();
    const double scale = std::pow(10, precision);
    Path64 p = ScalePath<int64_t, double>(path, scale, error_code);
    if (error_code) return PathD();
    p = TrimCollinear(p, is_open_path);
    return ScalePath<double, int64_t>(p, 1/scale, error_code);
  }

  template <typename T>
  inline double Distance(const Point<T> pt1, const Point<T> pt2)
  {
    return std::sqrt(DistanceSqr(pt1, pt2));
  }

  template <typename T>
  inline double Length(const Path<T>& path, bool is_closed_path = false)
  {
    double result = 0.0;
    if (path.size() < 2) return result;
    auto it = path.cbegin(), stop = path.end() - 1;
    for (; it != stop; ++it)
      result += Distance(*it, *(it + 1));
    if (is_closed_path)
      result += Distance(*stop, *path.cbegin());
    return result;
  }


  template <typename T>
  inline bool NearCollinear(const Point<T>& pt1, const Point<T>& pt2, const Point<T>& pt3, double sin_sqrd_min_angle_rads)
  {
    double cp = std::abs(CrossProduct(pt1, pt2, pt3));
    return (cp * cp) / (DistanceSqr(pt1, pt2) * DistanceSqr(pt2, pt3)) < sin_sqrd_min_angle_rads;
  }

  template <typename T>
  inline Path<T> Ellipse(const Rect<T>& rect, size_t steps = 0)
  {
    return Ellipse(rect.MidPoint(),
      static_cast<double>(rect.Width()) *0.5,
      static_cast<double>(rect.Height()) * 0.5, steps);
  }

  template <typename T>
  inline Path<T> Ellipse(const Point<T>& center,
    double radiusX, double radiusY = 0, size_t steps = 0)
  {
    if (radiusX <= 0) return Path<T>();
    if (radiusY <= 0) radiusY = radiusX;
    if (steps <= 2)
      steps = static_cast<size_t>(PI * sqrt((radiusX + radiusY) / 2));

    double si = std::sin(2 * PI / steps);
    double co = std::cos(2 * PI / steps);
    double dx = co, dy = si;
    Path<T> result;
    result.reserve(steps);
    result.emplace_back(center.x + radiusX, static_cast<double>(center.y));
    for (size_t i = 1; i < steps; ++i)
    {
      result.emplace_back(center.x + radiusX * dx, center.y + radiusY * dy);
      double x = dx * co - dy * si;
      dy = dy * co + dx * si;
      dx = x;
    }
    return result;
  }

  template <typename T>
  inline Path<T> SimplifyPath(const Path<T> &path,
    double epsilon, bool isClosedPath = true)
  {
    const size_t len = path.size(), high = len -1;
    const double epsSqr = Sqr(epsilon);
    if (len < 4) return Path<T>(path);

    std::vector<bool> flags(len);
    std::vector<double> distSqr(len);
    size_t prior = high, curr = 0, start, next, prior2;
    if (isClosedPath)
    {
      distSqr[0] = PerpendicDistFromLineSqrd(path[0], path[high], path[1]);
      distSqr[high] = PerpendicDistFromLineSqrd(path[high], path[0], path[high - 1]);
    }
    else
    {
      distSqr[0] = MAX_DBL;
      distSqr[high] = MAX_DBL;
    }
    for (size_t i = 1; i < high; ++i)
      distSqr[i] = PerpendicDistFromLineSqrd(path[i], path[i - 1], path[i + 1]);

    for (;;)
    {
      if (distSqr[curr] > epsSqr)
      {
        start = curr;
        do
        {
          curr = details::GetNext(curr, high, flags);
        } while (curr != start && distSqr[curr] > epsSqr);
        if (curr == start) break;
      }

      prior = details::GetPrior(curr, high, flags);
      next = details::GetNext(curr, high, flags);
      if (next == prior) break;

      // flag for removal the smaller of adjacent 'distances'
      if (distSqr[next] < distSqr[curr])
      {
        prior2 = prior;
        prior = curr;
        curr = next;
        next = details::GetNext(next, high, flags);
      }
      else
        prior2 = details::GetPrior(prior, high, flags);

      flags[curr] = true;
      curr = next;
      next = details::GetNext(next, high, flags);

      if (isClosedPath || ((curr != high) && (curr != 0)))
        distSqr[curr] = PerpendicDistFromLineSqrd(path[curr], path[prior], path[next]);
      if (isClosedPath || ((prior != 0) && (prior != high)))
        distSqr[prior] = PerpendicDistFromLineSqrd(path[prior], path[prior2], path[curr]);
    }
    Path<T> result;
    result.reserve(len);
    for (typename Path<T>::size_type i = 0; i < len; ++i)
      if (!flags[i]) result.emplace_back(path[i]);
    return result;
  }

  template <typename T>
  inline Paths<T> SimplifyPaths(const Paths<T> &paths,
    double epsilon, bool isClosedPath = true)
  {
    Paths<T> result;
    result.reserve(paths.size());
    for (const auto& path : paths)
      result.emplace_back(std::move(SimplifyPath(path, epsilon, isClosedPath)));
    return result;
  }

 
  template <typename T>
  inline bool Path2ContainsPath1(const Path<T>& path1, const Path<T>& path2)
  {
    // precondition: paths must not intersect, except for
    // transient (and presumed 'micro') path intersections 
    PointInPolygonResult pip = PointInPolygonResult::IsOn;
    for (const Point<T>& pt : path1)
    {
      switch (PointInPolygon(pt, path2))
      {
      case PointInPolygonResult::IsOutside: 
        if (pip == PointInPolygonResult::IsOutside) return false; 
        pip = PointInPolygonResult::IsOutside; 
        break;
      case PointInPolygonResult::IsInside:
        if (pip == PointInPolygonResult::IsInside) return true;
        pip = PointInPolygonResult::IsInside;
        break;
      default: 
        break;
      }
    }
    if (pip != PointInPolygonResult::IsInside) return false;
    // result is likely true but check midpoint
    Point<T> mp1 = GetBounds(path1).MidPoint();
    return PointInPolygon(mp1, path2) == PointInPolygonResult::IsInside;
  }

  template <typename T>
  inline void RDP(const Path<T> path, std::size_t begin,
    std::size_t end, double epsSqrd, std::vector<bool>& flags)
  {
    typename Path<T>::size_type idx = 0;
    double max_d = 0;
    while (end > begin && path[begin] == path[end]) flags[end--] = false;
    for (typename Path<T>::size_type i = begin + 1; i < end; ++i)
    {
      // PerpendicDistFromLineSqrd - avoids expensive Sqrt()
      double d = PerpendicDistFromLineSqrd(path[i], path[begin], path[end]);
      if (d <= max_d) continue;
      max_d = d;
      idx = i;
    }
    if (max_d <= epsSqrd) return;
    flags[idx] = true;
    if (idx > begin + 1) RDP(path, begin, idx, epsSqrd, flags);
    if (idx < end - 1) RDP(path, idx, end, epsSqrd, flags);
  }

  template <typename T>
  inline Path<T> RamerDouglasPeucker(const Path<T>& path, double epsilon)
  {
    const typename Path<T>::size_type len = path.size();
    if (len < 5) return Path<T>(path);
    std::vector<bool> flags(len);
    flags[0] = true;
    flags[len - 1] = true;
    RDP(path, 0, len - 1, Sqr(epsilon), flags);
    Path<T> result;
    result.reserve(len);
    for (typename Path<T>::size_type i = 0; i < len; ++i)
      if (flags[i])
        result.emplace_back(path[i]);
    return result;
  }

  template <typename T>
  inline Paths<T> RamerDouglasPeucker(const Paths<T>& paths, double epsilon)
  {
    Paths<T> result;
    result.reserve(paths.size());
    std::transform(paths.begin(), paths.end(), back_inserter(result),
      [epsilon](const auto& path)
      { return RamerDouglasPeucker<T>(path, epsilon); });
    return result;
  }

}  // end Clipper2Lib namespace

#endif  // EATSTRACE_INTERNAL_CLIPPER_H

// --- third_party/clipper2/src/clipper.engine.cpp ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  21 February 2026                                                *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2026                                         *
* Purpose   :  This is the main polygon clipping module                        *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/

#include <stdexcept>

// https://github.com/AngusJohnson/Clipper2/discussions/334
// #discussioncomment-4248602
#if defined(_MSC_VER) && ( defined(_M_AMD64) || defined(_M_X64) )
#include <xmmintrin.h>
#include <emmintrin.h>
#define fmin(a,b) _mm_cvtsd_f64(_mm_min_sd(_mm_set_sd(a),_mm_set_sd(b)))
#define fmax(a,b) _mm_cvtsd_f64(_mm_max_sd(_mm_set_sd(a),_mm_set_sd(b)))
#define nearbyint(a) _mm_cvtsd_si64(_mm_set_sd(a)) /* Note: expression type is (int64_t) */
#endif

namespace eatstrace_clipper2 {

  static const Rect64 invalid_rect = Rect64(false);

  // Every closed path (ie polygon) is made up of a series of vertices forming edge 
  // 'bounds' that alternate between ascending bounds (containing edges going up 
  // relative to the Y-axis) and descending bounds. 'Local Minima' refers to
  // vertices where ascending and descending bounds join at the bottom, and
  // 'Local Maxima' are where ascending and descending bounds join at the top.

  struct Scanline {
    int64_t y = 0;
    Scanline* next = nullptr;

    explicit Scanline(int64_t y_) : y(y_) {}
  };

  struct HorzSegSorter {
    inline bool operator()(const HorzSegment& hs1, const HorzSegment& hs2)
    {
      if (!hs1.right_op || !hs2.right_op) return (hs1.right_op);
      return  hs2.left_op->pt.x > hs1.left_op->pt.x;
    }
  };

  struct LocMinSorter {
    inline bool operator()(const LocalMinima_ptr& locMin1,
      const LocalMinima_ptr& locMin2)
    {
      if (locMin2->vertex->pt.y != locMin1->vertex->pt.y)
        return locMin2->vertex->pt.y < locMin1->vertex->pt.y;
      else
        return locMin2->vertex->pt.x > locMin1->vertex->pt.x;
    }
  };


  inline bool IsOdd(int val)
  {
    return (val & 1) ? true : false;
  }


  inline bool IsHotEdge(const Active& e)
  {
    return (e.outrec);
  }


  inline bool IsOpen(const Active& e)
  {
    return (e.local_min->is_open);
  }


  inline bool IsOpenEnd(const Vertex& v)
  {
    return (v.flags & (VertexFlags::OpenStart | VertexFlags::OpenEnd)) !=
      VertexFlags::Empty;
  }


  inline bool IsOpenEnd(const Active& ae)
  {
    return IsOpenEnd(*ae.vertex_top);
  }


  inline Active* GetPrevHotEdge(const Active& e)
  {
    Active* prev = e.prev_in_ael;
    while (prev && (IsOpen(*prev) || !IsHotEdge(*prev)))
      prev = prev->prev_in_ael;
    return prev;
  }

  inline bool IsFront(const Active& e)
  {
    return (&e == e.outrec->front_edge);
  }

  inline bool IsInvalidPath(OutPt* op)
  {
    return (!op || op->next == op);
  }

  /*******************************************************************************
    *  Dx:                             0(90deg)                                    *
    *                                  |                                           *
    *               +inf (180deg) <--- o ---> -inf (0deg)                          *
    *******************************************************************************/

  inline double GetDx(const Point64& pt1, const Point64& pt2)
  {
    double dy = double(pt2.y - pt1.y);
    if (dy != 0)
      return double(pt2.x - pt1.x) / dy;
    else if (pt2.x > pt1.x)
      return -std::numeric_limits<double>::max();
    else
      return std::numeric_limits<double>::max();
  }

  inline int64_t TopX(const Active& ae, const int64_t currentY)
  {
    if ((currentY == ae.top.y) || (ae.top.x == ae.bot.x)) return ae.top.x;
    else if (currentY == ae.bot.y) return ae.bot.x;
    else return ae.bot.x + static_cast<int64_t>(nearbyint(ae.dx * (currentY - ae.bot.y)));
    // nb: std::nearbyint (or std::round) substantially *improves* performance here
    // as it greatly improves the likelihood of edge adjacency in ProcessIntersectList().
  }


  inline bool IsHorizontal(const Active& e)
  {
    return (e.top.y == e.bot.y);
  }


  inline bool IsHeadingRightHorz(const Active& e)
  {
    return e.dx == -std::numeric_limits<double>::max();
  }


  inline bool IsHeadingLeftHorz(const Active& e)
  {
    return e.dx == std::numeric_limits<double>::max();
  }


  inline void SwapActives(Active*& e1, Active*& e2)
  {
    Active* e = e1;
    e1 = e2;
    e2 = e;
  }

  inline PathType GetPolyType(const Active& e)
  {
    return e.local_min->polytype;
  }

  inline bool IsSamePolyType(const Active& e1, const Active& e2)
  {
    return e1.local_min->polytype == e2.local_min->polytype;
  }

  inline void SetDx(Active& e)
  {
    e.dx = GetDx(e.bot, e.top);
  }

  inline Vertex* NextVertex(const Active& e)
  {
    if (e.wind_dx > 0)
      return e.vertex_top->next;
    else
      return e.vertex_top->prev;
  }

  //PrevPrevVertex: useful to get the (inverted Y-axis) top of the
  //alternate edge (ie left or right bound) during edge insertion.
  inline Vertex* PrevPrevVertex(const Active& ae)
  {
    if (ae.wind_dx > 0)
      return ae.vertex_top->prev->prev;
    else
      return ae.vertex_top->next->next;
  }


  inline Active* ExtractFromSEL(Active* ae)
  {
    Active* res = ae->next_in_sel;
    if (res)
      res->prev_in_sel = ae->prev_in_sel;
    ae->prev_in_sel->next_in_sel = res;
    return res;
  }


  inline void Insert1Before2InSEL(Active* ae1, Active* ae2)
  {
    ae1->prev_in_sel = ae2->prev_in_sel;
    if (ae1->prev_in_sel)
      ae1->prev_in_sel->next_in_sel = ae1;
    ae1->next_in_sel = ae2;
    ae2->prev_in_sel = ae1;
  }

  inline bool IsMaxima(const Vertex& v)
  {
    return ((v.flags & VertexFlags::LocalMax) != VertexFlags::Empty);
  }


  inline bool IsMaxima(const Active& e)
  {
    return IsMaxima(*e.vertex_top);
  }

  inline Vertex* GetCurrYMaximaVertex_Open(const Active& e)
  {
    Vertex* result = e.vertex_top;
    if (e.wind_dx > 0)
      while ((result->next->pt.y == result->pt.y) &&
        ((result->flags & (VertexFlags::OpenEnd |
          VertexFlags::LocalMax)) == VertexFlags::Empty))
            result = result->next;
    else
      while (result->prev->pt.y == result->pt.y &&
        ((result->flags & (VertexFlags::OpenEnd |
          VertexFlags::LocalMax)) == VertexFlags::Empty))
          result = result->prev;
    if (!IsMaxima(*result)) result = nullptr; // not a maxima
    return result;
  }

    inline Vertex* GetCurrYMaximaVertex(const Active& e)
  {
    Vertex* result = e.vertex_top;
    if (e.wind_dx > 0)
      while (result->next->pt.y == result->pt.y) result = result->next;
    else
      while (result->prev->pt.y == result->pt.y) result = result->prev;
    if (!IsMaxima(*result)) result = nullptr; // not a maxima
    return result;
  }

  Active* GetMaximaPair(const Active& e)
  {
    Active* e2;
    e2 = e.next_in_ael;
    while (e2)
    {
      if (e2->vertex_top == e.vertex_top) return e2;  // Found!
      e2 = e2->next_in_ael;
    }
    return nullptr;
  }

  inline int PointCount(OutPt* op)
  {
    OutPt* op2 = op;
    int cnt = 0;
    do
    {
      op2 = op2->next;
      ++cnt;
    } while (op2 != op);
    return cnt;
  }

  inline OutPt* DuplicateOp(OutPt* op, bool insert_after)
  {
    OutPt* result = new OutPt(op->pt, op->outrec);
    if (insert_after)
    {
      result->next = op->next;
      result->next->prev = result;
      result->prev = op;
      op->next = result;
    }
    else
    {
      result->prev = op->prev;
      result->prev->next = result;
      result->next = op;
      op->prev = result;
    }
    return result;
  }

  inline OutPt* DisposeOutPt(OutPt* op)
  {
    OutPt* result = op->next;
    op->prev->next = op->next;
    op->next->prev = op->prev;
    delete op;
    return result;
  }


  inline void DisposeOutPts(OutRec* outrec)
  {
    OutPt* op = outrec->pts;
    op->prev->next = nullptr;
    while (op)
    {
      OutPt* tmp = op;
      op = op->next;
      delete tmp;
    };
    outrec->pts = nullptr;
  }


  bool IntersectListSort(const IntersectNode& a, const IntersectNode& b)
  {
    //note different inequality tests ...
    return (a.pt.y == b.pt.y) ? (a.pt.x < b.pt.x) : (a.pt.y > b.pt.y);
  }


  inline void SetSides(OutRec& outrec, Active& start_edge, Active& end_edge)
  {
    outrec.front_edge = &start_edge;
    outrec.back_edge = &end_edge;
  }


  void SwapOutrecs(Active& e1, Active& e2)
  {
    OutRec* or1 = e1.outrec;
    OutRec* or2 = e2.outrec;
    if (or1 == or2)
    {
      Active* e = or1->front_edge;
      or1->front_edge = or1->back_edge;
      or1->back_edge = e;
      return;
    }
    if (or1)
    {
      if (&e1 == or1->front_edge)
        or1->front_edge = &e2;
      else
        or1->back_edge = &e2;
    }
    if (or2)
    {
      if (&e2 == or2->front_edge)
        or2->front_edge = &e1;
      else
        or2->back_edge = &e1;
    }
    e1.outrec = or2;
    e2.outrec = or1;
  }


  double Area(OutPt* op)
  {
    //https://en.wikipedia.org/wiki/Shoelace_formula
    double result = 0.0;
    OutPt* op2 = op;
    do
    {
      result += static_cast<double>(op2->prev->pt.y + op2->pt.y) *
        static_cast<double>(op2->prev->pt.x - op2->pt.x);
      op2 = op2->next;
    } while (op2 != op);
    return result * 0.5;
  }

  inline double AreaTriangle(const Point64& pt1,
    const Point64& pt2, const Point64& pt3)
  {
    return (static_cast<double>(pt3.y + pt1.y) * static_cast<double>(pt3.x - pt1.x) +
      static_cast<double>(pt1.y + pt2.y) * static_cast<double>(pt1.x - pt2.x) +
      static_cast<double>(pt2.y + pt3.y) * static_cast<double>(pt2.x - pt3.x));
  }

  void ReverseOutPts(OutPt* op)
  {
    if (!op) return;

    OutPt* op1 = op;
    OutPt* op2;

    do
    {
      op2 = op1->next;
      op1->next = op1->prev;
      op1->prev = op2;
      op1 = op2;
    } while (op1 != op);
  }

  inline void SwapSides(OutRec& outrec)
  {
    Active* e2 = outrec.front_edge;
    outrec.front_edge = outrec.back_edge;
    outrec.back_edge = e2;
    outrec.pts = outrec.pts->next;
  }

  inline OutRec* GetRealOutRec(OutRec* outrec)
  {
    while (outrec && !outrec->pts) outrec = outrec->owner;
    return outrec;
  }

  inline bool IsValidOwner(OutRec* outrec, OutRec* testOwner)
  {
    // prevent outrec owning itself either directly or indirectly
    while (testOwner && testOwner != outrec) testOwner = testOwner->owner;
    return !testOwner;
  }

  inline void UncoupleOutRec(Active ae)
  {
    OutRec* outrec = ae.outrec;
    if (!outrec) return;
    outrec->front_edge->outrec = nullptr;
    outrec->back_edge->outrec = nullptr;
    outrec->front_edge = nullptr;
    outrec->back_edge = nullptr;
  }


  inline bool PtsReallyClose(const Point64& pt1, const Point64& pt2)
  {
    return (std::llabs(pt1.x - pt2.x) < 2) && (std::llabs(pt1.y - pt2.y) < 2);
  }

  inline bool IsVerySmallTriangle(const OutPt& op)
  {
    return op.next->next == op.prev &&
      (PtsReallyClose(op.prev->pt, op.next->pt) ||
        PtsReallyClose(op.pt, op.next->pt) ||
        PtsReallyClose(op.pt, op.prev->pt));
  }

  inline bool IsValidClosedPath(const OutPt* op)
  {
    return op && (op->next != op) && (op->next != op->prev) &&
      !IsVerySmallTriangle(*op);
  }

  inline bool OutrecIsAscending(const Active* hotEdge)
  {
    return (hotEdge == hotEdge->outrec->front_edge);
  }

  inline void SwapFrontBackSides(OutRec& outrec)
  {
    Active* tmp = outrec.front_edge;
    outrec.front_edge = outrec.back_edge;
    outrec.back_edge = tmp;
    outrec.pts = outrec.pts->next;
  }

  inline bool EdgesAdjacentInAEL(const IntersectNode& inode)
  {
    return (inode.edge1->next_in_ael == inode.edge2) || (inode.edge1->prev_in_ael == inode.edge2);
  }

  inline bool IsJoined(const Active& e)
  {
    return e.join_with != JoinWith::NoJoin;
  }

  inline void SetOwner(OutRec* outrec, OutRec* new_owner)
  {
    //precondition1: new_owner is never null
    new_owner->owner = GetRealOutRec(new_owner->owner);
    OutRec* tmp = new_owner;
    while (tmp && tmp != outrec) tmp = tmp->owner;
    if (tmp) new_owner->owner = outrec->owner;
    outrec->owner = new_owner;
  }

  static PointInPolygonResult PointInOpPolygon(const Point64& pt, OutPt* op)
  {
    if (op == op->next || op->prev == op->next)
      return PointInPolygonResult::IsOutside;

    OutPt* op2 = op;
    do
    {
      if (op->pt.y != pt.y) break;
      op = op->next;
    } while (op != op2);
    if (op->pt.y == pt.y) // not a proper polygon
      return PointInPolygonResult::IsOutside;

    bool is_above = op->pt.y < pt.y, starting_above = is_above;
    int val = 0;
    op2 = op->next;
    while (op2 != op)
    {
      if (is_above)
        while (op2 != op && op2->pt.y < pt.y) op2 = op2->next;
      else
        while (op2 != op && op2->pt.y > pt.y) op2 = op2->next;
      if (op2 == op) break;

      // must have touched or crossed the pt.Y horizontal
      // and this must happen an even number of times

      if (op2->pt.y == pt.y) // touching the horizontal
      {
        if (op2->pt.x == pt.x || (op2->pt.y == op2->prev->pt.y &&
          (pt.x < op2->prev->pt.x) != (pt.x < op2->pt.x)))
          return PointInPolygonResult::IsOn;

        op2 = op2->next;
        if (op2 == op) break;
        continue;
      }

      if (pt.x < op2->pt.x && pt.x < op2->prev->pt.x);
      // do nothing because
      // we're only interested in edges crossing on the left
      else if ((pt.x > op2->prev->pt.x && pt.x > op2->pt.x))
        val = 1 - val; // toggle val
      else
      {
        int i = CrossProductSign(op2->prev->pt, op2->pt, pt);
        if (i == 0) return PointInPolygonResult::IsOn;
        if ((i < 0) == is_above) val = 1 - val;
      }
      is_above = !is_above;
      op2 = op2->next;
    }

    if (is_above != starting_above)
    {
      int i = CrossProductSign(op2->prev->pt, op2->pt, pt);
      if (i == 0) return PointInPolygonResult::IsOn;
      if ((i < 0) == is_above) val = 1 - val;
    }

    if (val == 0) return PointInPolygonResult::IsOutside;
    else return PointInPolygonResult::IsInside;
  }

  inline Path64 GetCleanPath(OutPt* op)
  {
    Path64 result;
    OutPt* op2 = op;
    while (op2->next != op &&
      ((op2->pt.x == op2->next->pt.x && op2->pt.x == op2->prev->pt.x) ||
        (op2->pt.y == op2->next->pt.y && op2->pt.y == op2->prev->pt.y))) op2 = op2->next;
    result.emplace_back(op2->pt);
    OutPt* prevOp = op2;
    op2 = op2->next;
    while (op2 != op)
    {
      if ((op2->pt.x != op2->next->pt.x || op2->pt.x != prevOp->pt.x) &&
        (op2->pt.y != op2->next->pt.y || op2->pt.y != prevOp->pt.y))
      {
        result.emplace_back(op2->pt);
        prevOp = op2;
      }
      op2 = op2->next;
    }
    return result;
  }

  inline bool Path2ContainsPath1(OutPt* op1, OutPt* op2)
  {
    // this function accommodates rounding errors that 
    // can cause path micro intersections
    PointInPolygonResult pip = PointInPolygonResult::IsOn;
    OutPt* op = op1;
    do {
      switch (PointInOpPolygon(op->pt, op2))
      {
      case PointInPolygonResult::IsOutside:
        if (pip == PointInPolygonResult::IsOutside) return false;
        pip = PointInPolygonResult::IsOutside;
        break;
      case PointInPolygonResult::IsInside:
        if (pip == PointInPolygonResult::IsInside) return true;
        pip = PointInPolygonResult::IsInside;
        break;
      default: break;
      }
      op = op->next;
    } while (op != op1);
    // result unclear, so try again using cleaned paths
    return Path2ContainsPath1(GetCleanPath(op1), GetCleanPath(op2)); // (#973)
  }

  void AddLocMin(LocalMinimaList& list,
    Vertex& vert, PathType polytype, bool is_open)
  {
    //make sure the vertex is added only once ...
    if ((VertexFlags::LocalMin & vert.flags) != VertexFlags::Empty) return;

    vert.flags = (vert.flags | VertexFlags::LocalMin);
    list.emplace_back(std::make_unique <LocalMinima>(&vert, polytype, is_open));
  }

  void AddPaths_(const Paths64& paths, PathType polytype, bool is_open,
    std::vector<Vertex*>& vertexLists, LocalMinimaList& locMinList)
  {
    const auto total_vertex_count =
      std::accumulate(paths.begin(), paths.end(), size_t(0),
        [](const auto& a, const Path64& path)
        {return a + path.size(); });
    if (total_vertex_count == 0) return;

    Vertex* allVertices = new Vertex[total_vertex_count], * v = allVertices;
    for (const Path64& path : paths)
    {
      //for each path create a circular double linked list of vertices
      Vertex* v0 = v, * curr_v = v, * prev_v = nullptr;

      if (path.empty())
        continue;

      v->prev = nullptr;
      int cnt = 0;
      for (const Point64& pt : path)
      {
        if (prev_v)
        {
          if (prev_v->pt == pt) continue; // ie skips duplicates
          prev_v->next = curr_v;
        }
        curr_v->prev = prev_v;
        curr_v->pt = pt;
        curr_v->flags = VertexFlags::Empty;
        prev_v = curr_v++;
        cnt++;
      }
      if (!prev_v || !prev_v->prev) continue;
      if (!is_open && prev_v->pt == v0->pt)
        prev_v = prev_v->prev;
      prev_v->next = v0;
      v0->prev = prev_v;
      v = curr_v; // ie get ready for next path
      if (cnt < 2 || (cnt == 2 && !is_open)) continue;

      //now find and assign local minima
      bool going_up, going_up0;
      if (is_open)
      {
        curr_v = v0->next;
        while (curr_v != v0 && curr_v->pt.y == v0->pt.y)
          curr_v = curr_v->next;
        going_up = curr_v->pt.y <= v0->pt.y;
        if (going_up)
        {
          v0->flags = VertexFlags::OpenStart;
          AddLocMin(locMinList , *v0, polytype, true);
        }
        else
          v0->flags = VertexFlags::OpenStart | VertexFlags::LocalMax;
      }
      else // closed path
      {
        prev_v = v0->prev;
        while (prev_v != v0 && prev_v->pt.y == v0->pt.y)
          prev_v = prev_v->prev;
        if (prev_v == v0)
          continue; // only open paths can be completely flat
        going_up = prev_v->pt.y > v0->pt.y;
      }

      going_up0 = going_up;
      prev_v = v0;
      curr_v = v0->next;
      while (curr_v != v0)
      {
        if (curr_v->pt.y > prev_v->pt.y && going_up)
        {
          prev_v->flags = (prev_v->flags | VertexFlags::LocalMax);
          going_up = false;
        }
        else if (curr_v->pt.y < prev_v->pt.y && !going_up)
        {
          going_up = true;
          AddLocMin(locMinList, *prev_v, polytype, is_open);
        }
        prev_v = curr_v;
        curr_v = curr_v->next;
      }

      if (is_open)
      {
        prev_v->flags = prev_v->flags | VertexFlags::OpenEnd;
        if (going_up)
          prev_v->flags = prev_v->flags | VertexFlags::LocalMax;
        else
          AddLocMin(locMinList, *prev_v, polytype, is_open);
      }
      else if (going_up != going_up0)
      {
        if (going_up0) AddLocMin(locMinList, *prev_v, polytype, false);
        else prev_v->flags = prev_v->flags | VertexFlags::LocalMax;
      }
    } // end processing current path

    vertexLists.emplace_back(allVertices);
  }

  //------------------------------------------------------------------------------
  // ReuseableDataContainer64 methods ...
  //------------------------------------------------------------------------------

  void ReuseableDataContainer64::AddLocMin(Vertex& vert, PathType polytype, bool is_open)
  {
    //make sure the vertex is added only once ...
    if ((VertexFlags::LocalMin & vert.flags) != VertexFlags::Empty) return;

    vert.flags = (vert.flags | VertexFlags::LocalMin);
    minima_list_.emplace_back(std::make_unique <LocalMinima>(&vert, polytype, is_open));
  }

  void ReuseableDataContainer64::AddPaths(const Paths64& paths,
    PathType polytype, bool is_open)
  {
    AddPaths_(paths, polytype, is_open, vertex_lists_, minima_list_);
  }

  ReuseableDataContainer64::~ReuseableDataContainer64()
  {
    Clear();
  }

  void ReuseableDataContainer64::Clear()
  {
    minima_list_.clear();
    for (auto v : vertex_lists_) delete[] v;
    vertex_lists_.clear();
  }

  //------------------------------------------------------------------------------
  // ClipperBase methods ...
  //------------------------------------------------------------------------------

  ClipperBase::~ClipperBase()
  {
    Clear();
  }

  void ClipperBase::DeleteEdges(Active*& e)
  {
    while (e)
    {
      Active* e2 = e;
      e = e->next_in_ael;
      delete e2;
    }
  }

  void ClipperBase::CleanUp()
  {
    DeleteEdges(actives_);
    scanline_list_ = std::priority_queue<int64_t>();
    intersect_nodes_.clear();
    DisposeAllOutRecs();
    horz_seg_list_.clear();
    horz_join_list_.clear();
  }


  void ClipperBase::Clear()
  {
    CleanUp();
    DisposeVerticesAndLocalMinima();
    current_locmin_iter_ = minima_list_.begin();
    minima_list_sorted_ = false;
    has_open_paths_ = false;
  }


  void ClipperBase::Reset()
  {
    if (!minima_list_sorted_)
    {
      std::stable_sort(minima_list_.begin(), minima_list_.end(), LocMinSorter()); //#594
      minima_list_sorted_ = true;
    }
    LocalMinimaList::const_reverse_iterator i;
    for (i = minima_list_.rbegin(); i != minima_list_.rend(); ++i)
      InsertScanline((*i)->vertex->pt.y);

    current_locmin_iter_ = minima_list_.begin();
    actives_ = nullptr;
    sel_ = nullptr;
    succeeded_ = true;
  }


#ifdef USINGZ
  void ClipperBase::SetZ(const Active& e1, const Active& e2, Point64& ip)
  {
    if (!zCallback_) return;
    // prioritize subject over clip vertices by passing
    // subject vertices before clip vertices in the callback
    if (GetPolyType(e1) == PathType::Subject)
    {
      if (ip == e1.bot) ip.z = e1.bot.z;
      else if (ip == e1.top) ip.z = e1.top.z;
      else if (ip == e2.bot) ip.z = e2.bot.z;
      else if (ip == e2.top) ip.z = e2.top.z;
      else ip.z = DefaultZ;
      zCallback_(e1.bot, e1.top, e2.bot, e2.top, ip);
    }
    else
    {
      if (ip == e2.bot) ip.z = e2.bot.z;
      else if (ip == e2.top) ip.z = e2.top.z;
      else if (ip == e1.bot) ip.z = e1.bot.z;
      else if (ip == e1.top) ip.z = e1.top.z;
      else ip.z = DefaultZ;
      zCallback_(e2.bot, e2.top, e1.bot, e1.top, ip);
    }
  }
#endif

  void ClipperBase::AddPath(const Path64& path, PathType polytype, bool is_open)
  {
    AddPaths(Paths64(1, path), polytype, is_open);
  }

  void ClipperBase::AddPaths(const Paths64& paths, PathType polytype, bool is_open)
  {
    if (is_open) has_open_paths_ = true;
    minima_list_sorted_ = false;
    AddPaths_(paths, polytype, is_open, vertex_lists_, minima_list_);
  }

  void ClipperBase::AddReuseableData(const ReuseableDataContainer64& reuseable_data)
  {
    // nb: reuseable_data will continue to own the vertices
    // and remains responsible for their clean up.
    succeeded_ = false;
    minima_list_sorted_ = false;
    LocalMinimaList::const_iterator i;
    for (i = reuseable_data.minima_list_.cbegin(); i != reuseable_data.minima_list_.cend(); ++i)
    {
      minima_list_.emplace_back(std::make_unique <LocalMinima>((*i)->vertex, (*i)->polytype, (*i)->is_open));
      if ((*i)->is_open) has_open_paths_ = true;
    }
  }

  void ClipperBase::InsertScanline(int64_t y)
  {
    scanline_list_.push(y);
  }


  bool ClipperBase::PopScanline(int64_t& y)
  {
    if (scanline_list_.empty()) return false;
    y = scanline_list_.top();
    scanline_list_.pop();
    while (!scanline_list_.empty() && y == scanline_list_.top())
      scanline_list_.pop();  // Pop duplicates.
    return true;
  }


  bool ClipperBase::PopLocalMinima(int64_t y, LocalMinima*& local_minima)
  {
    if (current_locmin_iter_ == minima_list_.end() || (*current_locmin_iter_)->vertex->pt.y != y) return false;
    local_minima = (current_locmin_iter_++)->get();
    return true;
  }

  void ClipperBase::DisposeAllOutRecs()
  {
    for (auto outrec : outrec_list_)
    {
      if (outrec->pts) DisposeOutPts(outrec);
      delete outrec;
    }
    outrec_list_.resize(0);
  }

  void ClipperBase::DisposeVerticesAndLocalMinima()
  {
    minima_list_.clear();
    for (auto v : vertex_lists_) delete[] v;
    vertex_lists_.clear();
  }


  void ClipperBase::AddLocMin(Vertex& vert, PathType polytype, bool is_open)
  {
    //make sure the vertex is added only once ...
    if ((VertexFlags::LocalMin & vert.flags) != VertexFlags::Empty) return;

    vert.flags = (vert.flags | VertexFlags::LocalMin);
    minima_list_.emplace_back(std::make_unique <LocalMinima>(&vert, polytype, is_open));
  }

  bool ClipperBase::IsContributingClosed(const Active& e) const
  {
    switch (fillrule_)
    {
    case FillRule::EvenOdd:
      break;
    case FillRule::NonZero:
      if (abs(e.wind_cnt) != 1) return false;
      break;
    case FillRule::Positive:
      if (e.wind_cnt != 1) return false;
      break;
    case FillRule::Negative:
      if (e.wind_cnt != -1) return false;
      break;
    // Should never happen, but adding this to stop a compiler warning
    default:
      break;
    }

    switch (cliptype_)
    {
    case ClipType::NoClip:
      return false;
    case ClipType::Intersection:
      switch (fillrule_)
      {
      case FillRule::Positive:
        return (e.wind_cnt2 > 0);
      case FillRule::Negative:
        return (e.wind_cnt2 < 0);
      default:
        return (e.wind_cnt2 != 0);
      }
      break;

    case ClipType::Union:
      switch (fillrule_)
      {
      case FillRule::Positive:
        return (e.wind_cnt2 <= 0);
      case FillRule::Negative:
        return (e.wind_cnt2 >= 0);
      default:
        return (e.wind_cnt2 == 0);
      }
      break;

    case ClipType::Difference:
      bool result;
      switch (fillrule_)
      {
      case FillRule::Positive:
        result = (e.wind_cnt2 <= 0);
        break;
      case FillRule::Negative:
        result = (e.wind_cnt2 >= 0);
        break;
      default:
        result = (e.wind_cnt2 == 0);
      }
      if (GetPolyType(e) == PathType::Subject)
        return result;
      else
        return !result;
      break;

    case ClipType::Xor: return true;  break;
    // Should never happen, but adding this to stop a compiler warning
    default:
      break;
    }
    return false;  // we should never get here
  }


  inline bool ClipperBase::IsContributingOpen(const Active& e) const
  {
    bool is_in_clip, is_in_subj;
    switch (fillrule_)
    {
    case FillRule::Positive:
      is_in_clip = e.wind_cnt2 > 0;
      is_in_subj = e.wind_cnt > 0;
      break;
    case FillRule::Negative:
      is_in_clip = e.wind_cnt2 < 0;
      is_in_subj = e.wind_cnt < 0;
      break;
    default:
      is_in_clip = e.wind_cnt2 != 0;
      is_in_subj = e.wind_cnt != 0;
    }

    switch (cliptype_)
    {
    case ClipType::Intersection: return is_in_clip;
    case ClipType::Union: return (!is_in_subj && !is_in_clip);
    default: return !is_in_clip;
    }
  }


  void ClipperBase::SetWindCountForClosedPathEdge(Active& e)
  {
    //Wind counts refer to polygon regions not edges, so here an edge's WindCnt
    //indicates the higher of the wind counts for the two regions touching the
    //edge. (NB Adjacent regions can only ever have their wind counts differ by
    //one. Also, open paths have no meaningful wind directions or counts.)

    Active* e2 = e.prev_in_ael;
    //find the nearest closed path edge of the same PolyType in AEL (heading left)
    PathType pt = GetPolyType(e);
    while (e2 && (GetPolyType(*e2) != pt || IsOpen(*e2))) e2 = e2->prev_in_ael;

    if (!e2)
    {
      e.wind_cnt = e.wind_dx;
      e2 = actives_;
    }
    else if (fillrule_ == FillRule::EvenOdd)
    {
      e.wind_cnt = e.wind_dx;
      e.wind_cnt2 = e2->wind_cnt2;
      e2 = e2->next_in_ael;
    }
    else
    {
      //NonZero, positive, or negative filling here ...
      //if e's WindCnt is in the SAME direction as its WindDx, then polygon
      //filling will be on the right of 'e'.
      //NB neither e2.WindCnt nor e2.WindDx should ever be 0.
      if (e2->wind_cnt * e2->wind_dx < 0)
      {
        //opposite directions so 'e' is outside 'e2' ...
        if (abs(e2->wind_cnt) > 1)
        {
          //outside prev poly but still inside another.
          if (e2->wind_dx * e.wind_dx < 0)
            //reversing direction so use the same WC
            e.wind_cnt = e2->wind_cnt;
          else
            //otherwise keep 'reducing' the WC by 1 (ie towards 0) ...
            e.wind_cnt = e2->wind_cnt + e.wind_dx;
        }
        else
          //now outside all polys of same polytype so set own WC ...
          e.wind_cnt = (IsOpen(e) ? 1 : e.wind_dx);
      }
      else
      {
        //'e' must be inside 'e2'
        if (e2->wind_dx * e.wind_dx < 0)
          //reversing direction so use the same WC
          e.wind_cnt = e2->wind_cnt;
        else
          //otherwise keep 'increasing' the WC by 1 (ie away from 0) ...
          e.wind_cnt = e2->wind_cnt + e.wind_dx;
      }
      e.wind_cnt2 = e2->wind_cnt2;
      e2 = e2->next_in_ael;  // ie get ready to calc WindCnt2
    }

    //update wind_cnt2 ...
    if (fillrule_ == FillRule::EvenOdd)
      while (e2 != &e)
      {
        if (GetPolyType(*e2) != pt && !IsOpen(*e2))
          e.wind_cnt2 = (e.wind_cnt2 == 0 ? 1 : 0);
        e2 = e2->next_in_ael;
      }
    else
      while (e2 != &e)
      {
        if (GetPolyType(*e2) != pt && !IsOpen(*e2))
          e.wind_cnt2 += e2->wind_dx;
        e2 = e2->next_in_ael;
      }
  }


  void ClipperBase::SetWindCountForOpenPathEdge(Active& e)
  {
    Active* e2 = actives_;
    if (fillrule_ == FillRule::EvenOdd)
    {
      int cnt1 = 0, cnt2 = 0;
      while (e2 != &e)
      {
        if (GetPolyType(*e2) == PathType::Clip)
          cnt2++;
        else if (!IsOpen(*e2))
          cnt1++;
        e2 = e2->next_in_ael;
      }
      e.wind_cnt = (IsOdd(cnt1) ? 1 : 0);
      e.wind_cnt2 = (IsOdd(cnt2) ? 1 : 0);
    }
    else
    {
      while (e2 != &e)
      {
        if (GetPolyType(*e2) == PathType::Clip)
          e.wind_cnt2 += e2->wind_dx;
        else if (!IsOpen(*e2))
          e.wind_cnt += e2->wind_dx;
        e2 = e2->next_in_ael;
      }
    }
  }

  bool IsValidAelOrder(const Active& resident, const Active& newcomer)
  {
    if (newcomer.curr_x != resident.curr_x)
        return newcomer.curr_x > resident.curr_x;

    //get the turning direction  a1.top, a2.bot, a2.top
    int i = CrossProductSign(resident.top, newcomer.bot, newcomer.top);
    if (i != 0) return i < 0;

    //edges must be collinear to get here
    //for starting open paths, place them according to
    //the direction they're about to turn
    if (!IsMaxima(resident) && (resident.top.y > newcomer.top.y))
    {
      return (CrossProductSign(newcomer.bot, resident.top, NextVertex(resident)->pt) <= 0);
    }
    else if (!IsMaxima(newcomer) && (newcomer.top.y > resident.top.y))
    {
      return (CrossProductSign(newcomer.bot, newcomer.top, NextVertex(newcomer)->pt) >= 0);
    }

    int64_t y = newcomer.bot.y;
    bool newcomerIsLeft = newcomer.is_left_bound;

    if (resident.bot.y != y || resident.local_min->vertex->pt.y != y)
      return newcomer.is_left_bound;
    //resident must also have just been inserted
    else if (resident.is_left_bound != newcomerIsLeft)
      return newcomerIsLeft;
    else if (IsCollinear(PrevPrevVertex(resident)->pt,
      resident.bot, resident.top)) return true;
    else
      //compare turning direction of the alternate bound
      return (CrossProductSign(PrevPrevVertex(resident)->pt,
        newcomer.bot, PrevPrevVertex(newcomer)->pt) > 0) == newcomerIsLeft;
  }


  void ClipperBase::InsertLeftEdge(Active& e)
  {
    Active* e2;
    if (!actives_)
    {
      e.prev_in_ael = nullptr;
      e.next_in_ael = nullptr;
      actives_ = &e;
    }
    else if (!IsValidAelOrder(*actives_, e))
    {
      e.prev_in_ael = nullptr;
      e.next_in_ael = actives_;
      actives_->prev_in_ael = &e;
      actives_ = &e;
    }
    else
    {
      e2 = actives_;
      while (e2->next_in_ael && IsValidAelOrder(*e2->next_in_ael, e))
        e2 = e2->next_in_ael;
      if (e2->join_with == JoinWith::Right)
        e2 = e2->next_in_ael;
      if (!e2) return; // should never happen and stops compiler warning :)
      e.next_in_ael = e2->next_in_ael;
      if (e2->next_in_ael) e2->next_in_ael->prev_in_ael = &e;
      e.prev_in_ael = e2;
      e2->next_in_ael = &e;
    }
  }


  void InsertRightEdge(Active& e, Active& e2)
  {
    e2.next_in_ael = e.next_in_ael;
    if (e.next_in_ael) e.next_in_ael->prev_in_ael = &e2;
    e2.prev_in_ael = &e;
    e.next_in_ael = &e2;
  }


  void ClipperBase::InsertLocalMinimaIntoAEL(int64_t bot_y)
  {
    LocalMinima* local_minima;
    Active* left_bound, * right_bound;
    //Add any local minima (if any) at BotY ...
    //nb: horizontal local minima edges should contain locMin.vertex.prev

    while (PopLocalMinima(bot_y, local_minima))
    {
      if ((local_minima->vertex->flags & VertexFlags::OpenStart) != VertexFlags::Empty)
      {
        left_bound = nullptr;
      }
      else
      {
        left_bound = new Active();
        left_bound->bot = local_minima->vertex->pt;
        left_bound->curr_x = left_bound->bot.x;
        left_bound->wind_dx = -1;
        left_bound->vertex_top = local_minima->vertex->prev;  // ie descending
        left_bound->top = left_bound->vertex_top->pt;
        left_bound->local_min = local_minima;
        SetDx(*left_bound);
      }

      if ((local_minima->vertex->flags & VertexFlags::OpenEnd) != VertexFlags::Empty)
      {
        right_bound = nullptr;
      }
      else
      {
        right_bound = new Active();
        right_bound->bot = local_minima->vertex->pt;
        right_bound->curr_x = right_bound->bot.x;
        right_bound->wind_dx = 1;
        right_bound->vertex_top = local_minima->vertex->next;  // ie ascending
        right_bound->top = right_bound->vertex_top->pt;
        right_bound->local_min = local_minima;
        SetDx(*right_bound);
      }

      //Currently LeftB is just the descending bound and RightB is the ascending.
      //Now if the LeftB isn't on the left of RightB then we need swap them.
      if (left_bound && right_bound)
      {
        if (IsHorizontal(*left_bound))
        {
          if (IsHeadingRightHorz(*left_bound)) SwapActives(left_bound, right_bound);
        }
        else if (IsHorizontal(*right_bound))
        {
          if (IsHeadingLeftHorz(*right_bound)) SwapActives(left_bound, right_bound);
        }
        else if (left_bound->dx < right_bound->dx)
          SwapActives(left_bound, right_bound);
      }
      else if (!left_bound)
      {
        left_bound = right_bound;
        right_bound = nullptr;
      }

      bool contributing;
      left_bound->is_left_bound = true;
      InsertLeftEdge(*left_bound);

      if (IsOpen(*left_bound))
      {
        SetWindCountForOpenPathEdge(*left_bound);
        contributing = IsContributingOpen(*left_bound);
      }
      else
      {
        SetWindCountForClosedPathEdge(*left_bound);
        contributing = IsContributingClosed(*left_bound);
      }

      if (right_bound)
      {
        right_bound->is_left_bound = false;
        right_bound->wind_cnt = left_bound->wind_cnt;
        right_bound->wind_cnt2 = left_bound->wind_cnt2;
        InsertRightEdge(*left_bound, *right_bound);  ///////
        if (contributing)
        {
          AddLocalMinPoly(*left_bound, *right_bound, left_bound->bot, true);
          if (!IsHorizontal(*left_bound))
            CheckJoinLeft(*left_bound, left_bound->bot);
        }

        while (right_bound->next_in_ael &&
          IsValidAelOrder(*right_bound->next_in_ael, *right_bound))
        {
          IntersectEdges(*right_bound, *right_bound->next_in_ael, right_bound->bot);
          SwapPositionsInAEL(*right_bound, *right_bound->next_in_ael);
        }

        if (IsHorizontal(*right_bound))
          PushHorz(*right_bound);
        else
        {
          CheckJoinRight(*right_bound, right_bound->bot);
          InsertScanline(right_bound->top.y);
        }
      }
      else if (contributing)
      {
        StartOpenPath(*left_bound, left_bound->bot);
      }

      if (IsHorizontal(*left_bound))
        PushHorz(*left_bound);
      else
        InsertScanline(left_bound->top.y);
    }  // while (PopLocalMinima())
  }


  inline void ClipperBase::PushHorz(Active& e)
  {
    e.next_in_sel = (sel_ ? sel_ : nullptr);
    sel_ = &e;
  }


  inline bool ClipperBase::PopHorz(Active*& e)
  {
    e = sel_;
    if (!e) return false;
    sel_ = sel_->next_in_sel;
    return true;
  }


  OutPt* ClipperBase::AddLocalMinPoly(Active& e1, Active& e2,
    const Point64& pt, bool is_new)
  {
    OutRec* outrec = NewOutRec();
    e1.outrec = outrec;
    e2.outrec = outrec;

    if (IsOpen(e1))
    {
      outrec->owner = nullptr;
      outrec->is_open = true;
      if (e1.wind_dx > 0)
        SetSides(*outrec, e1, e2);
      else
        SetSides(*outrec, e2, e1);
    }
    else
    {
      Active* prevHotEdge = GetPrevHotEdge(e1);
      //e.windDx is the winding direction of the **input** paths
      //and unrelated to the winding direction of output polygons.
      //Output orientation is determined by e.outrec.frontE which is
      //the ascending edge (see AddLocalMinPoly).
      if (prevHotEdge)
      {
        if (using_polytree_)
          SetOwner(outrec, prevHotEdge->outrec);
        if (OutrecIsAscending(prevHotEdge) == is_new)
          SetSides(*outrec, e2, e1);
        else
          SetSides(*outrec, e1, e2);
      }
      else
      {
        outrec->owner = nullptr;
        if (is_new)
          SetSides(*outrec, e1, e2);
        else
          SetSides(*outrec, e2, e1);
      }
    }

    OutPt* op = new OutPt(pt, outrec);
    outrec->pts = op;
    return op;
  }


  OutPt* ClipperBase::AddLocalMaxPoly(Active& e1, Active& e2, const Point64& pt)
  {
    if (IsJoined(e1)) Split(e1, pt);
    if (IsJoined(e2)) Split(e2, pt);

    if (IsFront(e1) == IsFront(e2))
    {
      if (IsOpenEnd(e1))
        SwapFrontBackSides(*e1.outrec);
      else if (IsOpenEnd(e2))
        SwapFrontBackSides(*e2.outrec);
      else
      {
        succeeded_ = false;
        return nullptr;
      }
    }

    OutPt* result = AddOutPt(e1, pt);
    if (e1.outrec == e2.outrec)
    {
      OutRec& outrec = *e1.outrec;
      outrec.pts = result;

      if (using_polytree_)
      {
        Active* e = GetPrevHotEdge(e1);
        if (!e)
          outrec.owner = nullptr;
        else
          SetOwner(&outrec, e->outrec);
        // nb: outRec.owner here is likely NOT the real
        // owner but this will be checked in RecursiveCheckOwners()
      }

      UncoupleOutRec(e1);
      result = outrec.pts;
      if (outrec.owner && !outrec.owner->front_edge)
        outrec.owner = GetRealOutRec(outrec.owner);
    }
    //and to preserve the winding orientation of outrec ...
    else if (IsOpen(e1))
    {
      if (e1.wind_dx < 0)
        JoinOutrecPaths(e1, e2);
      else
        JoinOutrecPaths(e2, e1);
    }
    else if (e1.outrec->idx < e2.outrec->idx)
      JoinOutrecPaths(e1, e2);
    else
      JoinOutrecPaths(e2, e1);
    return result;
  }

  void ClipperBase::JoinOutrecPaths(Active& e1, Active& e2)
  {
    //join e2 outrec path onto e1 outrec path and then delete e2 outrec path
    //pointers. (NB Only very rarely do the joining ends share the same coords.)
    OutPt* p1_st = e1.outrec->pts;
    OutPt* p2_st = e2.outrec->pts;
    OutPt* p1_end = p1_st->next;
    OutPt* p2_end = p2_st->next;
    if (IsFront(e1))
    {
      p2_end->prev = p1_st;
      p1_st->next = p2_end;
      p2_st->next = p1_end;
      p1_end->prev = p2_st;
      e1.outrec->pts = p2_st;
      e1.outrec->front_edge = e2.outrec->front_edge;
      if (e1.outrec->front_edge)
        e1.outrec->front_edge->outrec = e1.outrec;
    }
    else
    {
      p1_end->prev = p2_st;
      p2_st->next = p1_end;
      p1_st->next = p2_end;
      p2_end->prev = p1_st;
      e1.outrec->back_edge = e2.outrec->back_edge;
      if (e1.outrec->back_edge)
        e1.outrec->back_edge->outrec = e1.outrec;
    }

    //after joining, the e2.OutRec must contains no vertices ...
    e2.outrec->front_edge = nullptr;
    e2.outrec->back_edge = nullptr;
    e2.outrec->pts = nullptr;

    if (IsOpenEnd(e1))
    {
      e2.outrec->pts = e1.outrec->pts;
      e1.outrec->pts = nullptr;
    }
    else
      SetOwner(e2.outrec, e1.outrec);

    //and e1 and e2 are maxima and are about to be dropped from the Actives list.
    e1.outrec = nullptr;
    e2.outrec = nullptr;
  }

  OutRec* ClipperBase::NewOutRec()
  {
    OutRec* result = new OutRec();
    result->idx = outrec_list_.size();
    outrec_list_.emplace_back(result);
    result->pts = nullptr;
    result->owner = nullptr;
    result->polypath = nullptr;
    result->is_open = false;
    result->splits = nullptr;
    return result;
  }


  OutPt* ClipperBase::AddOutPt(const Active& e, const Point64& pt)
  {
    OutPt* new_op = nullptr;

    //Outrec.OutPts: a circular doubly-linked-list of POutPt where ...
    //op_front[.Prev]* ~~~> op_back & op_back == op_front.Next
    OutRec* outrec = e.outrec;
    bool to_front = IsFront(e);
    OutPt* op_front = outrec->pts;
    OutPt* op_back = op_front->next;

    if (to_front)
    {
      if (pt == op_front->pt)
        return op_front;
    }
    else if (pt == op_back->pt)
      return op_back;

    new_op = new OutPt(pt, outrec);
    op_back->prev = new_op;
    new_op->prev = op_front;
    new_op->next = op_back;
    op_front->next = new_op;
    if (to_front) outrec->pts = new_op;
    return new_op;
  }

  void ClipperBase::CleanCollinear(OutRec* outrec)
  {
    outrec = GetRealOutRec(outrec);
    if (!outrec || outrec->is_open) return;
    if (!IsValidClosedPath(outrec->pts))
    {
      DisposeOutPts(outrec);
      return;
    }

    OutPt* startOp = outrec->pts, * op2 = startOp;
    for (; ; )
    {
      //NB if preserveCollinear == true, then only remove 180 deg. spikes
      if (IsCollinear(op2->prev->pt, op2->pt, op2->next->pt) &&
        (op2->pt == op2->prev->pt ||
          op2->pt == op2->next->pt || !preserve_collinear_ ||
          DotProduct(op2->prev->pt, op2->pt, op2->next->pt) < 0))
      {

        if (op2 == outrec->pts) outrec->pts = op2->prev;

        op2 = DisposeOutPt(op2);
        if (!IsValidClosedPath(op2))
        {
          DisposeOutPts(outrec);
          return;
        }
        startOp = op2;
        continue;
      }
      op2 = op2->next;
      if (op2 == startOp) break;
    }
    FixSelfIntersects(outrec);
  }

  void ClipperBase::DoSplitOp (OutRec* outrec, OutPt* splitOp)
  {
    // splitOp.prev -> splitOp &&
    // splitOp.next -> splitOp.next.next are intersecting
    OutPt* prevOp = splitOp->prev;
    OutPt* nextNextOp = splitOp->next->next;
    outrec->pts = prevOp;

    Point64 ip;
    GetLineIntersectPt(prevOp->pt, splitOp->pt,
      splitOp->next->pt, nextNextOp->pt, ip);

#ifdef USINGZ
    if (zCallback_) zCallback_(prevOp->pt, splitOp->pt,
      splitOp->next->pt, nextNextOp->pt, ip);
#endif
    double area1 = Area(outrec->pts);
    double absArea1 = std::fabs(area1);
    if (absArea1 < 2)
    {
      DisposeOutPts(outrec);
      return;
    }

    double area2 = AreaTriangle(ip, splitOp->pt, splitOp->next->pt);
    double absArea2 = std::fabs(area2);

    // de-link splitOp and splitOp.next from the path
    // while inserting the intersection point
    if (ip == prevOp->pt || ip == nextNextOp->pt)
    {
      nextNextOp->prev = prevOp;
      prevOp->next = nextNextOp;
    }
    else
    {
      OutPt* newOp2 = new OutPt(ip, prevOp->outrec);
      newOp2->prev = prevOp;
      newOp2->next = nextNextOp;
      nextNextOp->prev = newOp2;
      prevOp->next = newOp2;
    }

    // area1 is the path's area *before* splitting, whereas area2 is
    // the area of the triangle containing splitOp & splitOp.next.
    // So the only way for these areas to have the same sign is if
    // the split triangle is larger than the path containing prevOp or
    // if there's more than one self-intersection.
    if (absArea2 >= 1 &&
      (absArea2 > absArea1 || (area2 > 0) == (area1 > 0)))
    {
      OutRec* newOr = NewOutRec();
      newOr->owner = outrec->owner;

      splitOp->outrec = newOr;
      splitOp->next->outrec = newOr;
      OutPt* newOp = new OutPt(ip, newOr);
      newOp->prev = splitOp->next;
      newOp->next = splitOp;
      newOr->pts = newOp;
      splitOp->prev = newOp;
      splitOp->next->next = newOp;

      if (using_polytree_)
      {
        if (Path2ContainsPath1(prevOp, newOp))
        {
          newOr->splits = new OutRecList();
          newOr->splits->emplace_back(outrec);
        }
        else
        {
          if (!outrec->splits) outrec->splits = new OutRecList();
          outrec->splits->emplace_back(newOr);
        }
      }
    }
    else
    {
      delete splitOp->next;
      delete splitOp;
    }
  }

  void ClipperBase::FixSelfIntersects(OutRec* outrec)
  {
    OutPt* op2 = outrec->pts;
    if (op2->prev == op2->next->next) 
      return; // because triangles can't self-intersect
    for (; ; )
    {
      if (SegmentsIntersect(op2->prev->pt,
        op2->pt, op2->next->pt, op2->next->next->pt))
      {
        if (op2 == outrec->pts || op2->next == outrec->pts)
          outrec->pts = outrec->pts->prev;
        DoSplitOp(outrec, op2);
        if (!outrec->pts) break;
        op2 = outrec->pts;
        if (op2->prev == op2->next->next)
          break; // again, because triangles can't self-intersect
        continue;
      }
      else
        op2 = op2->next;

      if (op2 == outrec->pts) break;
    }
  }


  inline void UpdateOutrecOwner(OutRec* outrec)
  {
    OutPt* opCurr = outrec->pts;
    for (; ; )
    {
      opCurr->outrec = outrec;
      opCurr = opCurr->next;
      if (opCurr == outrec->pts) return;
    }
  }


  OutPt* ClipperBase::StartOpenPath(Active& e, const Point64& pt)
  {
    OutRec* outrec = NewOutRec();
    outrec->is_open = true;

    if (e.wind_dx > 0)
    {
      outrec->front_edge = &e;
      outrec->back_edge = nullptr;
    }
    else
    {
      outrec->front_edge = nullptr;
      outrec->back_edge = &e;
    }

    e.outrec = outrec;

    OutPt* op = new OutPt(pt, outrec);
    outrec->pts = op;
    return op;
  }

  inline void TrimHorz(Active& horzEdge, bool preserveCollinear)
  {
    bool wasTrimmed = false;
    Point64 pt = NextVertex(horzEdge)->pt;
    while (pt.y == horzEdge.top.y)
    {
      //always trim 180 deg. spikes (in closed paths)
      //but otherwise break if preserveCollinear = true
      if (preserveCollinear &&
        ((pt.x < horzEdge.top.x) != (horzEdge.bot.x < horzEdge.top.x)))
        break;

      horzEdge.vertex_top = NextVertex(horzEdge);
      horzEdge.top = pt;
      wasTrimmed = true;
      if (IsMaxima(horzEdge)) break;
      pt = NextVertex(horzEdge)->pt;
    }

    if (wasTrimmed) SetDx(horzEdge); // +/-infinity
  }


  inline void ClipperBase::UpdateEdgeIntoAEL(Active* e)
  {
    e->bot = e->top;
    e->vertex_top = NextVertex(*e);
    e->top = e->vertex_top->pt;
    e->curr_x = e->bot.x;
    SetDx(*e);

    if (IsJoined(*e)) Split(*e, e->bot);

    if (IsHorizontal(*e))
    {
      if (!IsOpen(*e)) TrimHorz(*e, preserve_collinear_);
      return;
    }

    InsertScanline(e->top.y);
    CheckJoinLeft(*e, e->bot);
    CheckJoinRight(*e, e->bot, true); // (#500)
  }

  Active* FindEdgeWithMatchingLocMin(Active* e)
  {
    Active* result = e->next_in_ael;
    while (result)
    {
      if (result->local_min == e->local_min) return result;
      else if (!IsHorizontal(*result) && e->bot != result->bot) result = nullptr;
      else result = result->next_in_ael;
    }
    result = e->prev_in_ael;
    while (result)
    {
      if (result->local_min == e->local_min) return result;
      else if (!IsHorizontal(*result) && e->bot != result->bot) return nullptr;
      else result = result->prev_in_ael;
    }
    return result;
  }


  void ClipperBase::IntersectEdges(Active& e1, Active& e2, const Point64& pt)
  {
    //MANAGE OPEN PATH INTERSECTIONS SEPARATELY ...
    if (has_open_paths_ && (IsOpen(e1) || IsOpen(e2)))
    {
      if (IsOpen(e1) && IsOpen(e2)) return;
      Active* edge_o, * edge_c;
      if (IsOpen(e1))
      {
        edge_o = &e1;
        edge_c = &e2;
      }
      else
      {
        edge_o = &e2;
        edge_c = &e1;
      }
      if (IsJoined(*edge_c)) Split(*edge_c, pt); // needed for safety

      if (abs(edge_c->wind_cnt) != 1) return;
      switch (cliptype_)
      {
      case ClipType::Union:
        if (!IsHotEdge(*edge_c)) return;
        break;
      default:
        if (edge_c->local_min->polytype == PathType::Subject)
          return;
      }

      switch (fillrule_)
      {
      case FillRule::Positive: 
        if (edge_c->wind_cnt != 1) return; 
        break;
      case FillRule::Negative: 
        if (edge_c->wind_cnt != -1) return; 
        break;
      default: 
        if (std::abs(edge_c->wind_cnt) != 1) return; 
      }

#ifdef USINGZ
      OutPt* resultOp;
#endif
      //toggle contribution ...
      if (IsHotEdge(*edge_o))
      {
#ifdef USINGZ
        resultOp = AddOutPt(*edge_o, pt);
#else
        AddOutPt(*edge_o, pt);
#endif
        if (IsFront(*edge_o)) edge_o->outrec->front_edge = nullptr;
        else edge_o->outrec->back_edge = nullptr;
        edge_o->outrec = nullptr;
      }

      //horizontal edges can pass under open paths at a LocMins
      else if (pt == edge_o->local_min->vertex->pt &&
        !IsOpenEnd(*edge_o->local_min->vertex))
      {
        //find the other side of the LocMin and
        //if it's 'hot' join up with it ...
        Active* e3 = FindEdgeWithMatchingLocMin(edge_o);
        if (e3 && IsHotEdge(*e3))
        {
          edge_o->outrec = e3->outrec;
          if (edge_o->wind_dx > 0)
            SetSides(*e3->outrec, *edge_o, *e3);
          else
            SetSides(*e3->outrec, *e3, *edge_o);
          return;
        }
        else
#ifdef USINGZ
          resultOp = StartOpenPath(*edge_o, pt);
#else
          StartOpenPath(*edge_o, pt);
#endif
      }
      else
#ifdef USINGZ
        resultOp = StartOpenPath(*edge_o, pt);
#else
        StartOpenPath(*edge_o, pt);
#endif

#ifdef USINGZ
      if (zCallback_) SetZ(*edge_o, *edge_c, resultOp->pt);
#endif
      return;
    } // end of an open path intersection

    //MANAGING CLOSED PATHS FROM HERE ON

    if (IsJoined(e1)) Split(e1, pt);
    if (IsJoined(e2)) Split(e2, pt);

    //UPDATE WINDING COUNTS...

    int old_e1_windcnt, old_e2_windcnt;
    if (e1.local_min->polytype == e2.local_min->polytype)
    {
      if (fillrule_ == FillRule::EvenOdd)
      {
        old_e1_windcnt = e1.wind_cnt;
        e1.wind_cnt = e2.wind_cnt;
        e2.wind_cnt = old_e1_windcnt;
      }
      else
      {
        if (e1.wind_cnt + e2.wind_dx == 0)
          e1.wind_cnt = -e1.wind_cnt;
        else
          e1.wind_cnt += e2.wind_dx;
        if (e2.wind_cnt - e1.wind_dx == 0)
          e2.wind_cnt = -e2.wind_cnt;
        else
          e2.wind_cnt -= e1.wind_dx;
      }
    }
    else
    {
      if (fillrule_ != FillRule::EvenOdd)
      {
        e1.wind_cnt2 += e2.wind_dx;
        e2.wind_cnt2 -= e1.wind_dx;
      }
      else
      {
        e1.wind_cnt2 = (e1.wind_cnt2 == 0 ? 1 : 0);
        e2.wind_cnt2 = (e2.wind_cnt2 == 0 ? 1 : 0);
      }
    }

    switch (fillrule_)
    {
    case FillRule::EvenOdd:
    case FillRule::NonZero:
      old_e1_windcnt = abs(e1.wind_cnt);
      old_e2_windcnt = abs(e2.wind_cnt);
      break;
    default:
      if (fillrule_ == fillpos)
      {
        old_e1_windcnt = e1.wind_cnt;
        old_e2_windcnt = e2.wind_cnt;
      }
      else
      {
        old_e1_windcnt = -e1.wind_cnt;
        old_e2_windcnt = -e2.wind_cnt;
      }
      break;
    }

    const bool e1_windcnt_in_01 = old_e1_windcnt == 0 || old_e1_windcnt == 1;
    const bool e2_windcnt_in_01 = old_e2_windcnt == 0 || old_e2_windcnt == 1;

    if ((!IsHotEdge(e1) && !e1_windcnt_in_01) || 
      (!IsHotEdge(e2) && !e2_windcnt_in_01))
        return;

    //NOW PROCESS THE INTERSECTION ...
#ifdef USINGZ
    OutPt* resultOp = nullptr;
#endif
    //if both edges are 'hot' ...
    if (IsHotEdge(e1) && IsHotEdge(e2))
    {
      if ((old_e1_windcnt != 0 && old_e1_windcnt != 1) || (old_e2_windcnt != 0 && old_e2_windcnt != 1) ||
        (e1.local_min->polytype != e2.local_min->polytype && cliptype_ != ClipType::Xor))
      {
#ifdef USINGZ
        resultOp = AddLocalMaxPoly(e1, e2, pt);
        if (zCallback_ && resultOp) SetZ(e1, e2, resultOp->pt);
#else
        AddLocalMaxPoly(e1, e2, pt);
#endif
      }
      else if (IsFront(e1) || (e1.outrec == e2.outrec))
      {
        //this 'else if' condition isn't strictly needed but
        //it's sensible to split polygons that only touch at
        //a common vertex (not at common edges).

#ifdef USINGZ
        resultOp = AddLocalMaxPoly(e1, e2, pt);
        OutPt* op2 = AddLocalMinPoly(e1, e2, pt);
        if (zCallback_ && resultOp) SetZ(e1, e2, resultOp->pt);
        if (zCallback_) SetZ(e1, e2, op2->pt);
#else
        AddLocalMaxPoly(e1, e2, pt);
        AddLocalMinPoly(e1, e2, pt);
#endif
      }
      else
      {
#ifdef USINGZ
        resultOp = AddOutPt(e1, pt);
        OutPt* op2 = AddOutPt(e2, pt);
        if (zCallback_)
        {
          SetZ(e1, e2, resultOp->pt);
          SetZ(e1, e2, op2->pt);
        }
#else
        AddOutPt(e1, pt);
        AddOutPt(e2, pt);
#endif
        SwapOutrecs(e1, e2);
      }
    }
    else if (IsHotEdge(e1))
    {
#ifdef USINGZ
      resultOp = AddOutPt(e1, pt);
      if (zCallback_) SetZ(e1, e2, resultOp->pt);
#else
      AddOutPt(e1, pt);
#endif
      SwapOutrecs(e1, e2);
    }
    else if (IsHotEdge(e2))
    {
#ifdef USINGZ
      resultOp = AddOutPt(e2, pt);
      if (zCallback_) SetZ(e1, e2, resultOp->pt);
#else
      AddOutPt(e2, pt);
#endif
      SwapOutrecs(e1, e2);
    }
    else
    {
      int64_t e1Wc2, e2Wc2;
      switch (fillrule_)
      {
      case FillRule::EvenOdd:
      case FillRule::NonZero:
        e1Wc2 = abs(e1.wind_cnt2);
        e2Wc2 = abs(e2.wind_cnt2);
        break;
      default:
        if (fillrule_ == fillpos)
        {
          e1Wc2 = e1.wind_cnt2;
          e2Wc2 = e2.wind_cnt2;
        }
        else
        {
          e1Wc2 = -e1.wind_cnt2;
          e2Wc2 = -e2.wind_cnt2;
        }
        break;
      }

      if (!IsSamePolyType(e1, e2))
      {
#ifdef USINGZ
        resultOp = AddLocalMinPoly(e1, e2, pt, false);
        if (zCallback_) SetZ(e1, e2, resultOp->pt);
#else
        AddLocalMinPoly(e1, e2, pt, false);
#endif
      }
      else if (old_e1_windcnt == 1 && old_e2_windcnt == 1)
      {
#ifdef USINGZ
        resultOp = nullptr;
#endif
        switch (cliptype_)
        {
        case ClipType::Union:
          if (e1Wc2 <= 0 && e2Wc2 <= 0)
#ifdef USINGZ
            resultOp = AddLocalMinPoly(e1, e2, pt, false);
#else
            AddLocalMinPoly(e1, e2, pt, false);
#endif
          break;
        case ClipType::Difference:
          if (((GetPolyType(e1) == PathType::Clip) && (e1Wc2 > 0) && (e2Wc2 > 0)) ||
            ((GetPolyType(e1) == PathType::Subject) && (e1Wc2 <= 0) && (e2Wc2 <= 0)))
          {
#ifdef USINGZ
            resultOp = AddLocalMinPoly(e1, e2, pt, false);
#else
            AddLocalMinPoly(e1, e2, pt, false);
#endif
          }
          break;
        case ClipType::Xor:
#ifdef USINGZ
          resultOp = AddLocalMinPoly(e1, e2, pt, false);
#else
          AddLocalMinPoly(e1, e2, pt, false);
#endif
          break;
        default:
          if (e1Wc2 > 0 && e2Wc2 > 0)
#ifdef USINGZ
            resultOp = AddLocalMinPoly(e1, e2, pt, false);
#else
            AddLocalMinPoly(e1, e2, pt, false);
#endif
          break;
        }
#ifdef USINGZ
        if (resultOp && zCallback_) SetZ(e1, e2, resultOp->pt);
#endif
      }
    }
  }

  inline void ClipperBase::DeleteFromAEL(Active& e)
  {
    Active* prev = e.prev_in_ael;
    Active* next = e.next_in_ael;
    if (!prev && !next && (&e != actives_)) return;  // already deleted
    if (prev)
      prev->next_in_ael = next;
    else
      actives_ = next;
    if (next) next->prev_in_ael = prev;
    delete& e;
  }


  inline void ClipperBase::AdjustCurrXAndCopyToSEL(const int64_t top_y)
  {
    Active* e = actives_;
    sel_ = e;
    while (e)
    {
      e->prev_in_sel = e->prev_in_ael;
      e->next_in_sel = e->next_in_ael;
      e->jump = e->next_in_sel;
      // it is safe to ignore 'joined' edges here because
      // if necessary they will be split in IntersectEdges()
      e->curr_x = TopX(*e, top_y);
      e = e->next_in_ael;
    }
  }

  bool ClipperBase::ExecuteInternal(ClipType ct, FillRule fillrule, bool use_polytrees)
  {
    cliptype_ = ct;
    fillrule_ = fillrule;
    using_polytree_ = use_polytrees;
    Reset();
    int64_t y;
    if (ct == ClipType::NoClip || !PopScanline(y)) return true;

    while (succeeded_)
    {
      InsertLocalMinimaIntoAEL(y);
      Active* e;
      while (PopHorz(e)) DoHorizontal(*e);
      if (horz_seg_list_.size() > 0)
      {
        ConvertHorzSegsToJoins();
        horz_seg_list_.clear();
      }
      bot_y_ = y;  // bot_y_ == bottom of scanbeam
      if (!PopScanline(y)) break;  // y new top of scanbeam
      DoIntersections(y);
      DoTopOfScanbeam(y);
      while (PopHorz(e)) DoHorizontal(*e);
    }
    if (succeeded_) ProcessHorzJoins();
    return succeeded_;
  }

  inline void FixOutRecPts(OutRec* outrec)
  {
    OutPt* op = outrec->pts;
    do {
      op->outrec = outrec;
      op = op->next;
    } while (op != outrec->pts);
  }

  inline bool SetHorzSegHeadingForward(HorzSegment& hs, OutPt* opP, OutPt* opN)
  {
    if (opP->pt.x == opN->pt.x) return false;
    if (opP->pt.x < opN->pt.x)
    {
      hs.left_op = opP;
      hs.right_op = opN;
      hs.left_to_right = true;
    }
    else
    {
      hs.left_op = opN;
      hs.right_op = opP;
      hs.left_to_right = false;
    }
    return true;
  }

  inline bool UpdateHorzSegment(HorzSegment& hs)
  {
    OutPt* op = hs.left_op;
    OutRec* outrec = GetRealOutRec(op->outrec);
    bool outrecHasEdges = outrec->front_edge;
    int64_t curr_y = op->pt.y;
    OutPt* opP = op, * opN = op;
    if (outrecHasEdges)
    {
      OutPt* opA = outrec->pts, * opZ = opA->next;
      while (opP != opZ && opP->prev->pt.y == curr_y)
        opP = opP->prev;
      while (opN != opA && opN->next->pt.y == curr_y)
        opN = opN->next;
    }
    else
    {
      while (opP->prev != opN && opP->prev->pt.y == curr_y)
        opP = opP->prev;
      while (opN->next != opP && opN->next->pt.y == curr_y)
        opN = opN->next;
    }
    bool result =
      SetHorzSegHeadingForward(hs, opP, opN) &&
      !hs.left_op->horz;

    if (result)
      hs.left_op->horz = &hs;
    else
      hs.right_op = nullptr; // (for sorting)
    return result;
  }

  void ClipperBase::ConvertHorzSegsToJoins()
  {
    auto j = std::count_if(horz_seg_list_.begin(),
      horz_seg_list_.end(),
      [](HorzSegment& hs) { return UpdateHorzSegment(hs); });
    if (j < 2) return;

    std::stable_sort(horz_seg_list_.begin(), horz_seg_list_.end(), HorzSegSorter());

    HorzSegmentList::iterator hs1 = horz_seg_list_.begin(), hs2;
    HorzSegmentList::iterator hs_end = hs1 +j;
    HorzSegmentList::iterator hs_end1 = hs_end - 1;

    for (; hs1 != hs_end1; ++hs1)
    {
      for (hs2 = hs1 + 1; hs2 != hs_end; ++hs2)
      {
        if ((hs2->left_op->pt.x >= hs1->right_op->pt.x) ||
          (hs2->left_to_right == hs1->left_to_right) ||
          (hs2->right_op->pt.x <= hs1->left_op->pt.x)) continue;
        int64_t curr_y = hs1->left_op->pt.y;
        if (hs1->left_to_right)
        {
          while (hs1->left_op->next->pt.y == curr_y &&
            hs1->left_op->next->pt.x <= hs2->left_op->pt.x)
            hs1->left_op = hs1->left_op->next;
          while (hs2->left_op->prev->pt.y == curr_y &&
            hs2->left_op->prev->pt.x <= hs1->left_op->pt.x)
            hs2->left_op = hs2->left_op->prev;
          HorzJoin join = HorzJoin(
            DuplicateOp(hs1->left_op, true),
            DuplicateOp(hs2->left_op, false));
          horz_join_list_.emplace_back(join);
        }
        else
        {
          while (hs1->left_op->prev->pt.y == curr_y &&
            hs1->left_op->prev->pt.x <= hs2->left_op->pt.x)
            hs1->left_op = hs1->left_op->prev;
          while (hs2->left_op->next->pt.y == curr_y &&
            hs2->left_op->next->pt.x <= hs1->left_op->pt.x)
            hs2->left_op = hs2->left_op->next;
          HorzJoin join = HorzJoin(
            DuplicateOp(hs2->left_op, true),
            DuplicateOp(hs1->left_op, false));
          horz_join_list_.emplace_back(join);
        }
      }
    }
  }

  void MoveSplits(OutRec* fromOr, OutRec* toOr)
  {
    if (!toOr->splits) toOr->splits = new OutRecList();
    OutRecList::iterator orIter = fromOr->splits->begin();
    for (; orIter != fromOr->splits->end(); ++orIter)
      if (toOr != *orIter) // #987
        toOr->splits->emplace_back(*orIter);
    fromOr->splits->clear();
  }

  void ClipperBase::ProcessHorzJoins()
  {
    for (const HorzJoin& j : horz_join_list_)
    {
      OutRec* or1 = GetRealOutRec(j.op1->outrec);
      OutRec* or2 = GetRealOutRec(j.op2->outrec);

      OutPt* op1b = j.op1->next;
      OutPt* op2b = j.op2->prev;
      j.op1->next = j.op2;
      j.op2->prev = j.op1;
      op1b->prev = op2b;
      op2b->next = op1b;

      if (or1 == or2) // 'join' is really a split
      {
        or2 = NewOutRec();
        or2->pts = op1b;
        FixOutRecPts(or2);

        //if or1->pts has moved to or2 then update or1->pts!!
        if (or1->pts->outrec == or2)
        {
          or1->pts = j.op1;
          or1->pts->outrec = or1;
        }

        if (using_polytree_) //#498, #520, #584, D#576, #618
        {          
          if (Path2ContainsPath1(or1->pts, or2->pts))
          {
            //swap or1's & or2's pts
            OutPt* tmp = or1->pts;
            or1->pts = or2->pts;
            or2->pts = tmp;
            FixOutRecPts(or1);
            FixOutRecPts(or2);
            //or2 is now inside or1
            or2->owner = or1;
          }
          else if (Path2ContainsPath1(or2->pts, or1->pts))
          {
            or2->owner = or1;
          }
          else
            or2->owner = or1->owner;

          if (!or1->splits) or1->splits = new OutRecList();
          or1->splits->emplace_back(or2);
        }
        else
          or2->owner = or1;
      }
      else // joining, not splitting
      {
        or2->pts = nullptr;
        if (using_polytree_)
        {
          SetOwner(or2, or1);
          if (or2->splits) 
            MoveSplits(or2, or1); //#618
        }
        else
          or2->owner = or1;
      }
    }
  }

  void ClipperBase::DoIntersections(const int64_t top_y)
  {
    if (BuildIntersectList(top_y))
    {
      ProcessIntersectList();
      intersect_nodes_.clear();
    }
  }

  void ClipperBase::AddNewIntersectNode(Active& e1, Active& e2, int64_t top_y)
  {
    Point64 ip;
    if (!GetLineIntersectPt(e1.bot, e1.top, e2.bot, e2.top, ip))
      ip = Point64(e1.curr_x, top_y); //parallel edges

    //rounding errors can occasionally place the calculated intersection
    //point either below or above the scanbeam, so check and correct ...
    if (ip.y > bot_y_ || ip.y < top_y)
    {
      double abs_dx1 = std::fabs(e1.dx);
      double abs_dx2 = std::fabs(e2.dx);
      if (abs_dx1 > 100 && abs_dx2 > 100)
      {
        if (abs_dx1 > abs_dx2)
          ip = GetClosestPointOnSegment(ip, e1.bot, e1.top);
        else
          ip = GetClosestPointOnSegment(ip, e2.bot, e2.top);
      }
      else if (abs_dx1 > 100)
        ip = GetClosestPointOnSegment(ip, e1.bot, e1.top);
      else if (abs_dx2 > 100)
        ip = GetClosestPointOnSegment(ip, e2.bot, e2.top);
      else
      {
        if (ip.y < top_y) ip.y = top_y;
        else ip.y = bot_y_;
        if (abs_dx1 < abs_dx2) ip.x = TopX(e1, ip.y);
        else ip.x = TopX(e2, ip.y);
      }
    }
    intersect_nodes_.emplace_back(&e1, &e2, ip);
  }

  bool ClipperBase::BuildIntersectList(const int64_t top_y)
  {
    if (!actives_ || !actives_->next_in_ael) return false;

    //Calculate edge positions at the top of the current scanbeam, and from this
    //we will determine the intersections required to reach these new positions.
    AdjustCurrXAndCopyToSEL(top_y);
    //Find all edge intersections in the current scanbeam using a stable merge
    //sort that ensures only adjacent edges are intersecting. Intersect info is
    //stored in FIntersectList ready to be processed in ProcessIntersectList.
    //Re merge sorts see https://stackoverflow.com/a/46319131/359538

    Active* left = sel_, * right, * l_end, * r_end, * curr_base, * tmp;

    while (left && left->jump)
    {
      Active* prev_base = nullptr;
      while (left && left->jump)
      {
        curr_base = left;
        right = left->jump;
        l_end = right;
        r_end = right->jump;
        left->jump = r_end;
        while (left != l_end && right != r_end)
        {
          if (right->curr_x < left->curr_x)
          {
            tmp = right->prev_in_sel;
            for (; ; )
            {
              AddNewIntersectNode(*tmp, *right, top_y);
              if (tmp == left) break;
              tmp = tmp->prev_in_sel;
            }

            tmp = right;
            right = ExtractFromSEL(tmp);
            l_end = right;
            Insert1Before2InSEL(tmp, left);
            if (left == curr_base)
            {
              curr_base = tmp;
              curr_base->jump = r_end;
              if (!prev_base) sel_ = curr_base;
              else prev_base->jump = curr_base;
            }
          }
          else left = left->next_in_sel;
        }
        prev_base = curr_base;
        left = r_end;
      }
      left = sel_;
    }
    return intersect_nodes_.size() > 0;
  }

  void ClipperBase::ProcessIntersectList()
  {
    //We now have a list of intersections required so that edges will be
    //correctly positioned at the top of the scanbeam. However, it's important
    //that edge intersections are processed from the bottom up, but it's also
    //crucial that intersections only occur between adjacent edges.

    //First we do a quicksort so intersections proceed in a bottom up order ...
    std::sort(intersect_nodes_.begin(), intersect_nodes_.end(), IntersectListSort);
    //Now as we process these intersections, we must sometimes adjust the order
    //to ensure that intersecting edges are always adjacent ...

    IntersectNodeList::iterator node_iter, node_iter2;
    for (node_iter = intersect_nodes_.begin();
      node_iter != intersect_nodes_.end();  ++node_iter)
    {
      if (!EdgesAdjacentInAEL(*node_iter))
      {
        node_iter2 = node_iter + 1;
        while (!EdgesAdjacentInAEL(*node_iter2)) ++node_iter2;
        std::swap(*node_iter, *node_iter2);
      }

      IntersectNode& node = *node_iter;
      IntersectEdges(*node.edge1, *node.edge2, node.pt);
      SwapPositionsInAEL(*node.edge1, *node.edge2);

      node.edge1->curr_x = node.pt.x;
      node.edge2->curr_x = node.pt.x;
      CheckJoinLeft(*node.edge2, node.pt, true);
      CheckJoinRight(*node.edge1, node.pt, true);
    }
  }

  void ClipperBase::SwapPositionsInAEL(Active& e1, Active& e2)
  {
    //preconditon: e1 must be immediately to the left of e2
    Active* next = e2.next_in_ael;
    if (next) next->prev_in_ael = &e1;
    Active* prev = e1.prev_in_ael;
    if (prev) prev->next_in_ael = &e2;
    e2.prev_in_ael = prev;
    e2.next_in_ael = &e1;
    e1.prev_in_ael = &e2;
    e1.next_in_ael = next;
    if (!e2.prev_in_ael) actives_ = &e2;
  }

  inline OutPt* GetLastOp(const Active& hot_edge)
  {
    OutRec* outrec = hot_edge.outrec;
    OutPt* result = outrec->pts;
    if (&hot_edge != outrec->front_edge)
      result = result->next;
    return result;
  }

  void ClipperBase::AddTrialHorzJoin(OutPt* op)
  {
    if (op->outrec->is_open) return;
    horz_seg_list_.emplace_back(op);
  }

  bool ClipperBase::ResetHorzDirection(const Active& horz,
    const Vertex* max_vertex, int64_t& horz_left, int64_t& horz_right)
  {
    if (horz.bot.x == horz.top.x)
    {
      //the horizontal edge is going nowhere ...
      horz_left = horz.curr_x;
      horz_right = horz.curr_x;
      Active* e = horz.next_in_ael;
      while (e && e->vertex_top != max_vertex) e = e->next_in_ael;
      return e != nullptr;
    }
    else if (horz.curr_x < horz.top.x)
    {
      horz_left = horz.curr_x;
      horz_right = horz.top.x;
      return true;
    }
    else
    {
      horz_left = horz.top.x;
      horz_right = horz.curr_x;
      return false;  // right to left
    }
  }

  void ClipperBase::DoHorizontal(Active& horz)
    /*******************************************************************************
        * Notes: Horizontal edges (HEs) at scanline intersections (ie at the top or    *
        * bottom of a scanbeam) are processed as if layered.The order in which HEs     *
        * are processed doesn't matter. HEs intersect with the bottom vertices of      *
        * other HEs[#] and with non-horizontal edges [*]. Once these intersections     *
        * are completed, intermediate HEs are 'promoted' to the next edge in their     *
        * bounds, and they in turn may be intersected[%] by other HEs.                 *
        *                                                                              *
        * eg: 3 horizontals at a scanline:    /   |                     /           /  *
        *              |                     /    |     (HE3)o ========%========== o   *
        *              o ======= o(HE2)     /     |         /         /                *
        *          o ============#=========*======*========#=========o (HE1)           *
        *         /              |        /       |       /                            *
        *******************************************************************************/
  {
    Point64 pt;
    bool horzIsOpen = IsOpen(horz);
    int64_t y = horz.bot.y;
    Vertex* vertex_max;
    if (horzIsOpen)
      vertex_max = GetCurrYMaximaVertex_Open(horz);
    else
      vertex_max = GetCurrYMaximaVertex(horz);

    //// remove 180 deg.spikes and also simplify
    //// consecutive horizontals when PreserveCollinear = true
    //if (!horzIsOpen && vertex_max != horz.vertex_top)
    //  TrimHorz(horz, PreserveCollinear);

    int64_t horz_left, horz_right;
    bool is_left_to_right =
      ResetHorzDirection(horz, vertex_max, horz_left, horz_right);

    if (IsHotEdge(horz))
    {
#ifdef USINGZ
      OutPt* op = AddOutPt(horz, Point64(horz.curr_x, y, horz.bot.z));
#else
      OutPt* op = AddOutPt(horz, Point64(horz.curr_x, y));
#endif
      AddTrialHorzJoin(op);
    }

    while (true) // loop through consec. horizontal edges
    {
      Active* e;
      if (is_left_to_right) e = horz.next_in_ael;
      else e = horz.prev_in_ael;

      while (e)
      {
        if (e->vertex_top == vertex_max)
        {
          if (IsHotEdge(horz) && IsJoined(*e))
            Split(*e, e->top);

          //if (IsHotEdge(horz) != IsHotEdge(*e))
          //    DoError(undefined_error_i);

          if (IsHotEdge(horz))
          {
            while (horz.vertex_top != vertex_max)
            {
              AddOutPt(horz, horz.top);
              UpdateEdgeIntoAEL(&horz);
            }
            if (is_left_to_right)
              AddLocalMaxPoly(horz, *e, horz.top);
            else
              AddLocalMaxPoly(*e, horz, horz.top);
          }
          DeleteFromAEL(*e);
          DeleteFromAEL(horz);
          return;
        }

        //if horzEdge is a maxima, keep going until we reach
        //its maxima pair, otherwise check for break conditions
        if (vertex_max != horz.vertex_top || IsOpenEnd(horz))
        {
          //otherwise stop when 'ae' is beyond the end of the horizontal line
          if ((is_left_to_right && e->curr_x > horz_right) ||
            (!is_left_to_right && e->curr_x < horz_left)) break;

          if (e->curr_x == horz.top.x && !IsHorizontal(*e))
          {
            pt = NextVertex(horz)->pt;
            if (is_left_to_right)
            {
              //with open paths we'll only break once past horz's end
              if (IsOpen(*e) && !IsSamePolyType(*e, horz) && !IsHotEdge(*e))
              {
                if (TopX(*e, pt.y) > pt.x) break;
              }
              //otherwise we'll only break when horz's outslope is greater than e's
              else if (TopX(*e, pt.y) >= pt.x) break;
            }
            else
            {
              if (IsOpen(*e) && !IsSamePolyType(*e, horz) && !IsHotEdge(*e))
              {
                if (TopX(*e, pt.y) < pt.x) break;
              }
              else if (TopX(*e, pt.y) <= pt.x) break;
            }
          }
        }

        pt = Point64(e->curr_x, horz.bot.y);
        if (is_left_to_right)
        {
          IntersectEdges(horz, *e, pt);
          SwapPositionsInAEL(horz, *e);
          CheckJoinLeft(*e, pt);
          horz.curr_x = e->curr_x;
          e = horz.next_in_ael;
        }
        else
        {
          IntersectEdges(*e, horz, pt);
          SwapPositionsInAEL(*e, horz);
          CheckJoinRight(*e, pt);
          horz.curr_x = e->curr_x;
          e = horz.prev_in_ael;
        }

        if (horz.outrec)
        {
          //nb: The outrec containing the op returned by IntersectEdges
          //above may no longer be associated with horzEdge.
          AddTrialHorzJoin(GetLastOp(horz));
        }
      }

      //check if we've finished with (consecutive) horizontals ...
      if (horzIsOpen && IsOpenEnd(horz)) // ie open at top
      {
        if (IsHotEdge(horz))
        {
          AddOutPt(horz, horz.top);
          if (IsFront(horz))
            horz.outrec->front_edge = nullptr;
          else
            horz.outrec->back_edge = nullptr;
          horz.outrec = nullptr;
        }
        DeleteFromAEL(horz);
        return;
      }
      else if (NextVertex(horz)->pt.y != horz.top.y)
        break;

      //still more horizontals in bound to process ...
      if (IsHotEdge(horz))
        AddOutPt(horz, horz.top);
      UpdateEdgeIntoAEL(&horz);

      is_left_to_right =
        ResetHorzDirection(horz, vertex_max, horz_left, horz_right);
    }

    if (IsHotEdge(horz))
    {
      OutPt* op = AddOutPt(horz, horz.top);
      AddTrialHorzJoin(op);
    }

    UpdateEdgeIntoAEL(&horz); // end of an intermediate horiz.
  }

  void ClipperBase::DoTopOfScanbeam(const int64_t y)
  {
    sel_ = nullptr;  // sel_ is reused to flag horizontals (see PushHorz below)
    Active* e = actives_;
    while (e)
    {
      //nb: 'e' will never be horizontal here
      if (e->top.y == y)
      {
        e->curr_x = e->top.x;
        if (IsMaxima(*e))
        {
          e = DoMaxima(*e);  // TOP OF BOUND (MAXIMA)
          continue;
        }
        else
        {
          //INTERMEDIATE VERTEX ...
          if (IsHotEdge(*e)) AddOutPt(*e, e->top);
          UpdateEdgeIntoAEL(e);
          if (IsHorizontal(*e))
            PushHorz(*e);  // horizontals are processed later
        }
      }
      else // i.e. not the top of the edge
        e->curr_x = TopX(*e, y);

      e = e->next_in_ael;
    }
  }


  Active* ClipperBase::DoMaxima(Active& e)
  {
    Active* next_e, * prev_e, * max_pair;
    prev_e = e.prev_in_ael;
    next_e = e.next_in_ael;
    if (IsOpenEnd(e))
    {
      if (IsHotEdge(e)) AddOutPt(e, e.top);
      if (!IsHorizontal(e))
      {
        if (IsHotEdge(e))
        {
          if (IsFront(e))
            e.outrec->front_edge = nullptr;
          else
            e.outrec->back_edge = nullptr;
          e.outrec = nullptr;
        }
        DeleteFromAEL(e);
      }
      return next_e;
    }

    max_pair = GetMaximaPair(e);
    if (!max_pair) return next_e;  // eMaxPair is horizontal

    if (IsJoined(e)) Split(e, e.top);
    if (IsJoined(*max_pair)) Split(*max_pair, max_pair->top);

    //only non-horizontal maxima here.
    //process any edges between maxima pair ...
    while (next_e != max_pair)
    {
      IntersectEdges(e, *next_e, e.top);
      SwapPositionsInAEL(e, *next_e);
      next_e = e.next_in_ael;
    }

    if (IsOpen(e))
    {
      if (IsHotEdge(e))
        AddLocalMaxPoly(e, *max_pair, e.top);
      DeleteFromAEL(*max_pair);
      DeleteFromAEL(e);
      return (prev_e ? prev_e->next_in_ael : actives_);
    }

    // e.next_in_ael== max_pair ...
    if (IsHotEdge(e))
      AddLocalMaxPoly(e, *max_pair, e.top);

    DeleteFromAEL(e);
    DeleteFromAEL(*max_pair);
    return (prev_e ? prev_e->next_in_ael : actives_);
  }

  void ClipperBase::Split(Active& e, const Point64& pt)
  {
    if (e.join_with == JoinWith::Right)
    {
      e.join_with = JoinWith::NoJoin;
      e.next_in_ael->join_with = JoinWith::NoJoin;
      AddLocalMinPoly(e, *e.next_in_ael, pt, true);
    }
    else
    {
      e.join_with = JoinWith::NoJoin;
      e.prev_in_ael->join_with = JoinWith::NoJoin;
      AddLocalMinPoly(*e.prev_in_ael, e, pt, true);
    }
  }

  void ClipperBase::CheckJoinLeft(Active& e,
    const Point64& pt, bool check_curr_x)
  {
    Active* prev = e.prev_in_ael;
    if (!prev ||
      !IsHotEdge(e) || !IsHotEdge(*prev) ||
      IsHorizontal(e) || IsHorizontal(*prev) ||
      IsOpen(e) || IsOpen(*prev) ) return;
    if ((pt.y < e.top.y + 2 || pt.y < prev->top.y + 2) &&
      ((e.bot.y > pt.y) || (prev->bot.y > pt.y))) return; // avoid trivial joins

    if (check_curr_x)
    {
      if (PerpendicDistFromLineSqrd(pt, prev->bot, prev->top) > 0.25) return;
    }
    else if (e.curr_x != prev->curr_x) return;
    if (!IsCollinear(e.top, pt, prev->top)) return;

    if (e.outrec->idx == prev->outrec->idx)
      AddLocalMaxPoly(*prev, e, pt);
    else if (e.outrec->idx < prev->outrec->idx)
      JoinOutrecPaths(e, *prev);
    else
      JoinOutrecPaths(*prev, e);
    prev->join_with = JoinWith::Right;
    e.join_with = JoinWith::Left;
  }

  void ClipperBase::CheckJoinRight(Active& e,
    const Point64& pt, bool check_curr_x)
  {
    Active* next = e.next_in_ael;
    if (!next ||
      !IsHotEdge(e) || !IsHotEdge(*next) ||
      IsHorizontal(e) || IsHorizontal(*next) ||
      IsOpen(e) || IsOpen(*next)) return;
    if ((pt.y < e.top.y +2 || pt.y < next->top.y +2) &&
      ((e.bot.y > pt.y) || (next->bot.y > pt.y))) return; // avoid trivial joins

    if (check_curr_x)
    {
      if (PerpendicDistFromLineSqrd(pt, next->bot, next->top) > 0.35) return;
    }
    else if (e.curr_x != next->curr_x) return;
    if (!IsCollinear(e.top, pt, next->top)) return;

    if (e.outrec->idx == next->outrec->idx)
      AddLocalMaxPoly(e, *next, pt);
    else if (e.outrec->idx < next->outrec->idx)
      JoinOutrecPaths(e, *next);
    else
      JoinOutrecPaths(*next, e);

    e.join_with = JoinWith::Right;
    next->join_with = JoinWith::Left;
  }

  inline bool GetHorzExtendedHorzSeg(OutPt*& op, OutPt*& op2)
  {
    OutRec* outrec = GetRealOutRec(op->outrec);
    op2 = op;
    if (outrec->front_edge)
    {
      while (op->prev != outrec->pts &&
        op->prev->pt.y == op->pt.y) op = op->prev;
      while (op2 != outrec->pts &&
        op2->next->pt.y == op2->pt.y) op2 = op2->next;
      return op2 != op;
    }
    else
    {
      while (op->prev != op2 && op->prev->pt.y == op->pt.y)
        op = op->prev;
      while (op2->next != op && op2->next->pt.y == op2->pt.y)
        op2 = op2->next;
      return op2 != op && op2->next != op;
    }
  }

  bool BuildPath64(OutPt* op, bool reverse, bool isOpen, Path64& path)
  {
    if (!op || op->next == op || (!isOpen && op->next == op->prev))
      return false;

    path.resize(0);
    Point64 lastPt;
    OutPt* op2;
    if (reverse)
    {
      lastPt = op->pt;
      op2 = op->prev;
    }
    else
    {
      op = op->next;
      lastPt = op->pt;
      op2 = op->next;
    }
    path.emplace_back(lastPt);

    while (op2 != op)
    {
      if (op2->pt != lastPt)
      {
        lastPt = op2->pt;
        path.emplace_back(lastPt);
      }
      if (reverse)
        op2 = op2->prev;
      else
        op2 = op2->next;
    }

    if (!isOpen && path.size() == 3 && IsVerySmallTriangle(*op2)) return false;
    else return true;
  }

  bool ClipperBase::CheckBounds(OutRec* outrec)
  {
    if (!outrec->pts) return false;
    if (!outrec->bounds.IsEmpty()) return true;
    CleanCollinear(outrec);
    if (!outrec->pts ||
      !BuildPath64(outrec->pts, reverse_solution_, false, outrec->path)){
        return false;}
    outrec->bounds = GetBounds(outrec->path);
    return true;
  }

  bool ClipperBase::CheckSplitOwner(OutRec* outrec, OutRecList* splits)
  {
    // nb: use indexing (not an iterator) in case 'splits' is modified inside this loop (#1029)
    for (size_t idx = 0; idx < splits->size(); ++idx)
    {
      OutRec* split = (*splits)[idx]; 
      if (!split->pts && split->splits &&
        CheckSplitOwner(outrec, split->splits)) return true; //#942
      split = GetRealOutRec(split);
      if (!split || split == outrec || split->recursive_split == outrec) continue;
      split->recursive_split = outrec; // prevent infinite loops

      if (split->splits && CheckSplitOwner(outrec, split->splits))
        return true;    

      if (!CheckBounds(split) || !split->bounds.Contains(outrec->bounds) ||
        !Path2ContainsPath1(outrec->pts, split->pts)) continue;
     
      if (!IsValidOwner(outrec, split)) // split is owned by outrec! (#957)
          split->owner = outrec->owner;

      outrec->owner = split;
      return true;
      
    }
    return false;
  }

  void ClipperBase::RecursiveCheckOwners(OutRec* outrec, PolyPath* polypath)
  {
    // pre-condition: outrec will have valid bounds
    // post-condition: if a valid path, outrec will have a polypath

    if (outrec->polypath || outrec->bounds.IsEmpty()) return;
    while (outrec->owner)
    {
      if (outrec->owner->splits && CheckSplitOwner(outrec, outrec->owner->splits)) break;
      if (outrec->owner->pts && CheckBounds(outrec->owner) &&
        outrec->owner->bounds.Contains(outrec->bounds) &&
        Path2ContainsPath1(outrec->pts, outrec->owner->pts)) break;
      outrec->owner = outrec->owner->owner;
    }

    if (outrec->owner)
    {
      if (!outrec->owner->polypath)
        RecursiveCheckOwners(outrec->owner, polypath);
      outrec->polypath = outrec->owner->polypath->AddChild(outrec->path);
    }
    else
      outrec->polypath = polypath->AddChild(outrec->path);
  }

  void Clipper64::BuildPaths64(Paths64& solutionClosed, Paths64* solutionOpen)
  {
    solutionClosed.resize(0);
    solutionClosed.reserve(outrec_list_.size());
    if (solutionOpen)
    {
      solutionOpen->resize(0);
      solutionOpen->reserve(outrec_list_.size());
    }

    // nb: outrec_list_.size() may change in the following
    // while loop because polygons may be split during
    // calls to CleanCollinear which calls FixSelfIntersects
    for (size_t i = 0; i < outrec_list_.size(); ++i)
    {
      OutRec* outrec = outrec_list_[i];
      if (outrec->pts == nullptr) continue;

      Path64 path;
      if (solutionOpen && outrec->is_open)
      {
        if (BuildPath64(outrec->pts, reverse_solution_, true, path))
          solutionOpen->emplace_back(std::move(path));
      }
      else
      {
        // nb: CleanCollinear can add to outrec_list_
        CleanCollinear(outrec);
        //closed paths should always return a Positive orientation
        if (BuildPath64(outrec->pts, reverse_solution_, false, path))
          solutionClosed.emplace_back(std::move(path));
      }
    }
  }

  void Clipper64::BuildTree64(PolyPath64& polytree, Paths64& open_paths)
  {
    polytree.Clear();
    open_paths.resize(0);
    if (has_open_paths_)
      open_paths.reserve(outrec_list_.size());

    // outrec_list_.size() is not static here because
    // CheckBounds below can indirectly add additional
    // OutRec (via FixOutRecPts & CleanCollinear)
    for (size_t i = 0; i < outrec_list_.size(); ++i)
    {
      OutRec* outrec = outrec_list_[i];
      if (!outrec || !outrec->pts) continue;

      if (outrec->is_open)
      {
        Path64 path;
        if (BuildPath64(outrec->pts, reverse_solution_, true, path))
          open_paths.emplace_back(std::move(path));
        continue;
      }

      if (CheckBounds(outrec))
        RecursiveCheckOwners(outrec, &polytree);
    }
  }

  bool BuildPathD(OutPt* op, bool reverse, bool isOpen, PathD& path, double inv_scale)
  {
    if (!op || op->next == op || (!isOpen && op->next == op->prev))
      return false;

    path.resize(0);
    Point64 lastPt;
    OutPt* op2;
    if (reverse)
    {
      lastPt = op->pt;
      op2 = op->prev;
    }
    else
    {
      op = op->next;
      lastPt = op->pt;
      op2 = op->next;
    }
#ifdef USINGZ
    path.emplace_back(lastPt.x * inv_scale, lastPt.y * inv_scale, lastPt.z);
#else
    path.emplace_back(lastPt.x * inv_scale, lastPt.y * inv_scale);
#endif

    while (op2 != op)
    {
      if (op2->pt != lastPt)
      {
        lastPt = op2->pt;
#ifdef USINGZ
        path.emplace_back(lastPt.x * inv_scale, lastPt.y * inv_scale, lastPt.z);
#else
        path.emplace_back(lastPt.x * inv_scale, lastPt.y * inv_scale);
#endif

      }
      if (reverse)
        op2 = op2->prev;
      else
        op2 = op2->next;
    }
    if (path.size() == 3 && IsVerySmallTriangle(*op2)) return false;
    return true;
  }

  void ClipperD::BuildPathsD(PathsD& solutionClosed, PathsD* solutionOpen)
  {
    solutionClosed.resize(0);
    solutionClosed.reserve(outrec_list_.size());
    if (solutionOpen)
    {
      solutionOpen->resize(0);
      solutionOpen->reserve(outrec_list_.size());
    }

    // outrec_list_.size() is not static here because
    // CleanCollinear below can indirectly add additional
    // OutRec (via FixOutRecPts)
    for (std::size_t i = 0; i < outrec_list_.size(); ++i)
    {
      OutRec* outrec = outrec_list_[i];
      if (outrec->pts == nullptr) continue;

      PathD path;
      if (solutionOpen && outrec->is_open)
      {
        if (BuildPathD(outrec->pts, reverse_solution_, true, path, invScale_))
          solutionOpen->emplace_back(std::move(path));
      }
      else
      {
        CleanCollinear(outrec);
        //closed paths should always return a Positive orientation
        if (BuildPathD(outrec->pts, reverse_solution_, false, path, invScale_))
          solutionClosed.emplace_back(std::move(path));
      }
    }
  }

  void ClipperD::BuildTreeD(PolyPathD& polytree, PathsD& open_paths)
  {
    polytree.Clear();
    open_paths.resize(0);
    if (has_open_paths_)
      open_paths.reserve(outrec_list_.size());

    // outrec_list_.size() is not static here because
    // BuildPathD below can indirectly add additional OutRec //#607
    for (size_t i = 0; i < outrec_list_.size(); ++i)
    {
      OutRec* outrec = outrec_list_[i];
      if (!outrec || !outrec->pts) continue;
      if (outrec->is_open)
      {
        PathD path;
        if (BuildPathD(outrec->pts, reverse_solution_, true, path, invScale_))
          open_paths.emplace_back(std::move(path));
        continue;
      }

      if (CheckBounds(outrec))
        RecursiveCheckOwners(outrec, &polytree);
    }
  }

}  // namespace clipper2lib

// --- third_party/clipper2/src/clipper.offset.cpp ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  11 October 2025                                                 *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2025                                         *
* Purpose   :  Path Offset (Inflate/Shrink)                                    *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/


namespace eatstrace_clipper2 {

const double floating_point_tolerance = 1e-12;

// Clipper2 approximates arcs by using series of relatively short straight
//line segments. And logically, shorter line segments will produce better arc
// approximations. But very short segments can degrade performance, usually
// with little or no discernable improvement in curve quality. Very short
// segments can even detract from curve quality, due to the effects of integer
// rounding. Since there isn't an optimal number of line segments for any given
// arc radius (that perfectly balances curve approximation with performance),
// arc tolerance is user defined. Nevertheless, when the user doesn't define
// an arc tolerance (ie leaves alone the 0 default value), the calculated
// default arc tolerance (offset_radius / 500) generally produces good (smooth)
// arc approximations without producing excessively small segment lengths.
// See also: https://www.angusj.com/clipper2/Docs/Trigonometry.htm
const double arc_const = 0.002; // <-- 1/500


//------------------------------------------------------------------------------
// Miscellaneous methods
//------------------------------------------------------------------------------

void GetLowestClosedPathInfo(const Paths64& paths, std::optional<size_t>& idx, bool& is_neg_area)
{
	idx.reset();
	Point64 botPt = Point64(INT64_MAX, INT64_MIN);
	for (size_t i = 0; i < paths.size(); ++i)
	{
		double a = MAX_DBL;
		for (const Point64& pt : paths[i])
		{
			if ((pt.y < botPt.y) ||
				((pt.y == botPt.y) && (pt.x >= botPt.x))) continue;
			if (a == MAX_DBL) 
			{
				a = Area(paths[i]);
				if (a == 0) break; // invalid closed path, so break from inner loop
				is_neg_area = a < 0;
			}
      idx = i;
			botPt.x = pt.x;
			botPt.y = pt.y;
		}
	}
}

inline double Hypot(double x, double y)
{
	// given that this is an internal function, and given the x and y parameters
	// will always be coordinate values (or the difference between coordinate values),
	// x and y should always be within INT64_MIN to INT64_MAX. Consequently, 
	// there should be no risk that the following computation will overflow
	// see https://stackoverflow.com/a/32436148/359538
	return std::sqrt(x * x + y * y);
}

static PointD GetUnitNormal(const Point64& pt1, const Point64& pt2)
{
	if (pt1 == pt2) return PointD(0.0, 0.0);
	double dx = static_cast<double>(pt2.x - pt1.x);
	double dy = static_cast<double>(pt2.y - pt1.y);
	double inverse_hypot = 1.0 / Hypot(dx, dy);
	dx *= inverse_hypot;
	dy *= inverse_hypot;
	return PointD(dy, -dx);
}

inline bool AlmostZero(double value, double epsilon = 0.001)
{
	return std::fabs(value) < epsilon;
}

inline PointD NormalizeVector(const PointD& vec)
{
	double h = Hypot(vec.x, vec.y);
	if (AlmostZero(h)) return PointD(0,0);
	double inverseHypot = 1 / h;
	return PointD(vec.x * inverseHypot, vec.y * inverseHypot);
}

inline PointD GetAvgUnitVector(const PointD& vec1, const PointD& vec2)
{
	return NormalizeVector(PointD(vec1.x + vec2.x, vec1.y + vec2.y));
}

inline bool IsClosedPath(EndType et)
{
	return et == EndType::Polygon || et == EndType::Joined;
}

static inline Point64 GetPerpendic(const Point64& pt, const PointD& norm, double delta)
{
#ifdef USINGZ
	return Point64(pt.x + norm.x * delta, pt.y + norm.y * delta, pt.z);
#else
	return Point64(pt.x + norm.x * delta, pt.y + norm.y * delta);
#endif
}

inline PointD GetPerpendicD(const Point64& pt, const PointD& norm, double delta)
{
#ifdef USINGZ
	return PointD(pt.x + norm.x * delta, pt.y + norm.y * delta, pt.z);
#else
	return PointD(pt.x + norm.x * delta, pt.y + norm.y * delta);
#endif
}

inline void NegatePath(PathD& path)
{
	for (PointD& pt : path)
	{
		pt.x = -pt.x;
		pt.y = -pt.y;
#ifdef USINGZ
		pt.z = pt.z;
#endif
	}
}


//------------------------------------------------------------------------------
// ClipperOffset::Group methods
//------------------------------------------------------------------------------

ClipperOffset::Group::Group(const Paths64& _paths, JoinType _join_type, EndType _end_type):
	paths_in(_paths), join_type(_join_type), end_type(_end_type)
{
	bool is_joined =
		(end_type == EndType::Polygon) ||
		(end_type == EndType::Joined);
	for (Path64& p: paths_in)
	  StripDuplicates(p, is_joined);

	if (end_type == EndType::Polygon)
	{
		bool is_neg_area;
		GetLowestClosedPathInfo(paths_in, lowest_path_idx, is_neg_area);
		// the lowermost path must be an outer path, so if its orientation is negative,
		// then flag the whole group is 'reversed' (will negate delta etc.)
		// as this is much more efficient than reversing every path.
    is_reversed = lowest_path_idx.has_value() && is_neg_area;
	}
	else
	{
    lowest_path_idx.reset();
		is_reversed = false;
	}
}

//------------------------------------------------------------------------------
// ClipperOffset methods
//------------------------------------------------------------------------------

void ClipperOffset::AddPath(const Path64& path, JoinType jt_, EndType et_)
{
    groups_.emplace_back(Paths64(1, path), jt_, et_);
}

void ClipperOffset::AddPaths(const Paths64 &paths, JoinType jt_, EndType et_)
{
	if (paths.size() == 0) return;
    groups_.emplace_back(paths, jt_, et_);
}

void ClipperOffset::BuildNormals(const Path64& path)
{
	norms.clear();
	norms.reserve(path.size());
	if (path.size() == 0) return;
	Path64::const_iterator path_iter, path_stop_iter = --path.cend();
	for (path_iter = path.cbegin(); path_iter != path_stop_iter; ++path_iter)
        norms.emplace_back(GetUnitNormal(*path_iter,*(path_iter +1)));
    norms.emplace_back(GetUnitNormal(*path_stop_iter, *(path.cbegin())));
}

void ClipperOffset::DoBevel(const Path64& path, size_t j, size_t k)
{
	PointD pt1, pt2;
	if (j == k)
	{
		double abs_delta = std::abs(group_delta_);
#ifdef USINGZ
		pt1 = PointD(path[j].x - abs_delta * norms[j].x, path[j].y - abs_delta * norms[j].y, path[j].z);
		pt2 = PointD(path[j].x + abs_delta * norms[j].x, path[j].y + abs_delta * norms[j].y, path[j].z);
#else
		pt1 = PointD(path[j].x - abs_delta * norms[j].x, path[j].y - abs_delta * norms[j].y);
		pt2 = PointD(path[j].x + abs_delta * norms[j].x, path[j].y + abs_delta * norms[j].y);
#endif
	}
	else
	{
#ifdef USINGZ
		pt1 = PointD(path[j].x + group_delta_ * norms[k].x, path[j].y + group_delta_ * norms[k].y, path[j].z);
		pt2 = PointD(path[j].x + group_delta_ * norms[j].x, path[j].y + group_delta_ * norms[j].y, path[j].z);
#else
		pt1 = PointD(path[j].x + group_delta_ * norms[k].x, path[j].y + group_delta_ * norms[k].y);
		pt2 = PointD(path[j].x + group_delta_ * norms[j].x, path[j].y + group_delta_ * norms[j].y);
#endif
	}
    path_out.emplace_back(pt1);
    path_out.emplace_back(pt2);
}

void ClipperOffset::DoSquare(const Path64& path, size_t j, size_t k)
{
	PointD vec;
	if (j == k)
		vec = PointD(norms[j].y, -norms[j].x);
	else
		vec = GetAvgUnitVector(
			PointD(-norms[k].y, norms[k].x),
			PointD(norms[j].y, -norms[j].x));

	double abs_delta = std::abs(group_delta_);

	// now offset the original vertex delta units along unit vector
	PointD ptQ = PointD(path[j]);
	ptQ = TranslatePoint(ptQ, abs_delta * vec.x, abs_delta * vec.y);
	// get perpendicular vertices
	PointD pt1 = TranslatePoint(ptQ, group_delta_ * vec.y, group_delta_ * -vec.x);
	PointD pt2 = TranslatePoint(ptQ, group_delta_ * -vec.y, group_delta_ * vec.x);
	// get 2 vertices along one edge offset
	PointD pt3 = GetPerpendicD(path[k], norms[k], group_delta_);
	if (j == k)
	{
		PointD pt4 = PointD(pt3.x + vec.x * group_delta_, pt3.y + vec.y * group_delta_);
		PointD pt = ptQ;
		GetLineIntersectPt(pt1, pt2, pt3, pt4, pt);
		//get the second intersect point through reflecion
        path_out.emplace_back(ReflectPoint(pt, ptQ));
        path_out.emplace_back(pt);
	}
	else
	{
		PointD pt4 = GetPerpendicD(path[j], norms[k], group_delta_);
		PointD pt = ptQ;
		GetLineIntersectPt(pt1, pt2, pt3, pt4, pt);
        path_out.emplace_back(pt);
		//get the second intersect point through reflecion
        path_out.emplace_back(ReflectPoint(pt, ptQ));
	}
}

void ClipperOffset::DoMiter(const Path64& path, size_t j, size_t k, double cos_a)
{
	double q = group_delta_ / (cos_a + 1);
#ifdef USINGZ
    path_out.emplace_back(
		path[j].x + (norms[k].x + norms[j].x) * q,
		path[j].y + (norms[k].y + norms[j].y) * q,
        path[j].z);
#else
    path_out.emplace_back(
		path[j].x + (norms[k].x + norms[j].x) * q,
        path[j].y + (norms[k].y + norms[j].y) * q);
#endif
}

void ClipperOffset::DoRound(const Path64& path, size_t j, size_t k, double angle)
{
	if (deltaCallback64_) {
		// when deltaCallback64_ is assigned, group_delta_ won't be constant,
		// so we'll need to do the following calculations for *every* vertex.
		double abs_delta = std::fabs(group_delta_);
		double arcTol = (arc_tolerance_ > floating_point_tolerance ?
			std::min(abs_delta, arc_tolerance_) : abs_delta * arc_const);
		double steps_per_360 = std::min(PI / std::acos(1 - arcTol / abs_delta), abs_delta * PI);
		step_sin_ = std::sin(2 * PI / steps_per_360);
		step_cos_ = std::cos(2 * PI / steps_per_360);
		if (group_delta_ < 0.0) step_sin_ = -step_sin_;
		steps_per_rad_ = steps_per_360 / (2 * PI);
	}

	Point64 pt = path[j];
	PointD offsetVec = PointD(norms[k].x * group_delta_, norms[k].y * group_delta_);

	if (j == k) offsetVec.Negate();
#ifdef USINGZ
    path_out.emplace_back(pt.x + offsetVec.x, pt.y + offsetVec.y, pt.z);
#else
    path_out.emplace_back(pt.x + offsetVec.x, pt.y + offsetVec.y);
#endif
	int steps = static_cast<int>(std::ceil(steps_per_rad_ * std::abs(angle))); // #448, #456
	for (int i = 1; i < steps; ++i) // ie 1 less than steps
	{
		offsetVec = PointD(offsetVec.x * step_cos_ - step_sin_ * offsetVec.y,
			offsetVec.x * step_sin_ + offsetVec.y * step_cos_);
#ifdef USINGZ
        path_out.emplace_back(pt.x + offsetVec.x, pt.y + offsetVec.y, pt.z);
#else
        path_out.emplace_back(pt.x + offsetVec.x, pt.y + offsetVec.y);
#endif
	}
    path_out.emplace_back(GetPerpendic(path[j], norms[j], group_delta_));
}

void ClipperOffset::OffsetPoint(Group& group, const Path64& path, size_t j, size_t k)
{
	// Let A = change in angle where edges join
	// A == 0: ie no change in angle (flat join)
	// A == PI: edges 'spike'
	// sin(A) < 0: right turning
	// cos(A) < 0: change in angle is more than 90 degree

	if (path[j] == path[k]) return;

	double sin_a = CrossProduct(norms[j], norms[k]);
	double cos_a = DotProduct(norms[j], norms[k]);
	if (sin_a > 1.0) sin_a = 1.0;
	else if (sin_a < -1.0) sin_a = -1.0;

	if (deltaCallback64_) {
		group_delta_ = deltaCallback64_(path, norms, j, k);
		if (group.is_reversed) group_delta_ = -group_delta_;
	}
	if (std::fabs(group_delta_) <= floating_point_tolerance)
	{
        path_out.emplace_back(path[j]);
		return;
	}

	if (cos_a > -0.999 && (sin_a * group_delta_ < 0)) // test for concavity first (#593)
	{
		// is concave
		// by far the simplest way to construct concave joins, especially those joining very 
		// short segments, is to insert 3 points that produce negative regions. These regions 
		// will be removed later by the finishing union operation. This is also the best way 
		// to ensure that path reversals (ie over-shrunk paths) are removed.
#ifdef USINGZ
        path_out.emplace_back(GetPerpendic(path[j], norms[k], group_delta_), path[j].z);
        path_out.emplace_back(path[j]); // (#405, #873, #916)
        path_out.emplace_back(GetPerpendic(path[j], norms[j], group_delta_), path[j].z);
#else
        path_out.emplace_back(GetPerpendic(path[j], norms[k], group_delta_));
        path_out.emplace_back(path[j]); // (#405, #873, #916)
        path_out.emplace_back(GetPerpendic(path[j], norms[j], group_delta_));
#endif
	}
	else if (cos_a > 0.999 && join_type_ != JoinType::Round)
	{
		// almost straight - less than 2.5 degree (#424, #482, #526 & #724)
		DoMiter(path, j, k, cos_a);
	}
	else if (join_type_ == JoinType::Miter)
	{
		// miter unless the angle is sufficiently acute to exceed ML
		if (cos_a > temp_lim_ - 1) DoMiter(path, j, k, cos_a);
		else DoSquare(path, j, k);
	}
	else if (join_type_ == JoinType::Round)
		DoRound(path, j, k, std::atan2(sin_a, cos_a));
	else if ( join_type_ == JoinType::Bevel)
		DoBevel(path, j, k);
	else
		DoSquare(path, j, k);
}

void ClipperOffset::OffsetPolygon(Group& group, const Path64& path)
{
	path_out.clear();
	for (Path64::size_type j = 0, k = path.size() - 1; j < path.size(); k = j, ++j)
		OffsetPoint(group, path, j, k);	
    solution->emplace_back(path_out);
}

void ClipperOffset::OffsetOpenJoined(Group& group, const Path64& path)
{
	OffsetPolygon(group, path);
	Path64 reverse_path(path);
	std::reverse(reverse_path.begin(), reverse_path.end());

	//rebuild normals 
	std::reverse(norms.begin(), norms.end());
    norms.emplace_back(norms[0]);
	norms.erase(norms.begin());
	NegatePath(norms);

	OffsetPolygon(group, reverse_path);
}

void ClipperOffset::OffsetOpenPath(Group& group, const Path64& path)
{
	// do the line start cap
	if (deltaCallback64_) group_delta_ = deltaCallback64_(path, norms, 0, 0);

	if (std::fabs(group_delta_) <= floating_point_tolerance)
        path_out.emplace_back(path[0]);
	else
	{
		switch (end_type_)
		{
		case EndType::Butt:
			DoBevel(path, 0, 0);
			break;
		case EndType::Round:
			DoRound(path, 0, 0, PI);
			break;
		default:
			DoSquare(path, 0, 0);
			break;
		}
	}

	size_t highI = path.size() - 1;
	// offset the left side going forward
	for (Path64::size_type j = 1, k = 0; j < highI; k = j, ++j)
		OffsetPoint(group, path, j, k);

	// reverse normals
	for (size_t i = highI; i > 0; --i)
		norms[i] = PointD(-norms[i - 1].x, -norms[i - 1].y);
	norms[0] = norms[highI];

	// do the line end cap
	if (deltaCallback64_)
		group_delta_ = deltaCallback64_(path, norms, highI, highI);

	if (std::fabs(group_delta_) <= floating_point_tolerance)
        path_out.emplace_back(path[highI]);
	else
	{
		switch (end_type_)
		{
		case EndType::Butt:
			DoBevel(path, highI, highI);
			break;
		case EndType::Round:
			DoRound(path, highI, highI, PI);
			break;
		default:
			DoSquare(path, highI, highI);
			break;
		}
	}

	for (size_t j = highI -1, k = highI; j > 0; k = j, --j)
		OffsetPoint(group, path, j, k);
    solution->emplace_back(path_out);
}

void ClipperOffset::DoGroupOffset(Group& group)
{
	if (group.end_type == EndType::Polygon)
	{
		// a straight path (2 points) can now also be 'polygon' offset
		// where the ends will be treated as (180 deg.) joins
        if (!group.lowest_path_idx.has_value()) delta_ = std::abs(delta_);
		group_delta_ = (group.is_reversed) ? -delta_ : delta_;
	}
	else
		group_delta_ = std::abs(delta_);// *0.5;

	double abs_delta = std::fabs(group_delta_);
	join_type_	= group.join_type;
	end_type_ = group.end_type;

	if (group.join_type == JoinType::Round || group.end_type == EndType::Round)
	{
		// calculate the number of steps required to approximate a circle
		// (see https://www.angusj.com/clipper2/Docs/Trigonometry.htm)
		// arcTol - when arc_tolerance_ is undefined (0) then curve imprecision
		// will be relative to the size of the offset (delta). Obviously very
		//large offsets will almost always require much less precision.
		double arcTol = (arc_tolerance_ > floating_point_tolerance) ?
			std::min(abs_delta, arc_tolerance_) : abs_delta * arc_const;

		double steps_per_360 = std::min(PI / std::acos(1 - arcTol / abs_delta), abs_delta * PI);
		step_sin_ = std::sin(2 * PI / steps_per_360);
		step_cos_ = std::cos(2 * PI / steps_per_360);
		if (group_delta_ < 0.0) step_sin_ = -step_sin_;
		steps_per_rad_ = steps_per_360 / (2 * PI);
	}

	//double min_area = PI * Sqr(group_delta_);
	Paths64::const_iterator path_in_it = group.paths_in.cbegin();
	for ( ; path_in_it != group.paths_in.cend(); ++path_in_it)
	{
		Path64::size_type pathLen = path_in_it->size();
		path_out.clear();

		if (pathLen == 1) // single point
		{
			if (deltaCallback64_)
			{
				group_delta_ = deltaCallback64_(*path_in_it, norms, 0, 0);
				if (group.is_reversed) group_delta_ = -group_delta_;
				abs_delta = std::fabs(group_delta_);
			}

			if (group_delta_ < 1) continue;
			const Point64& pt = (*path_in_it)[0];
			//single vertex so build a circle or square ...
			if (group.join_type == JoinType::Round)
			{
				double radius = abs_delta;
                size_t steps = steps_per_rad_ > 0 ? static_cast<size_t>(std::ceil(steps_per_rad_ * 2 * PI)) : 0; //#617
				path_out = Ellipse(pt, radius, radius, steps);
#ifdef USINGZ
				for (auto& p : path_out) p.z = pt.z;
#endif
			}
			else
			{
				int d = (int)std::ceil(abs_delta);
				Rect64 r = Rect64(pt.x - d, pt.y - d, pt.x + d, pt.y + d);
				path_out = r.AsPath();
#ifdef USINGZ
				for (auto& p : path_out) p.z = pt.z;
#endif
			}

            solution->emplace_back(path_out);
			continue;
		} // end of offsetting a single point

		if ((pathLen == 2) && (group.end_type == EndType::Joined))
			end_type_ = (group.join_type == JoinType::Round) ?
			  EndType::Round :
			  EndType::Square;

		BuildNormals(*path_in_it);
		if (end_type_ == EndType::Polygon) OffsetPolygon(group, *path_in_it);
		else if (end_type_ == EndType::Joined) OffsetOpenJoined(group, *path_in_it);
		else OffsetOpenPath(group, *path_in_it);
	}
}

#ifdef USINGZ
void ClipperOffset::ZCB(const Point64& bot1, const Point64& top1,
	const Point64& bot2, const Point64& top2, Point64& ip)
{
	if (bot1.z && ((bot1.z == bot2.z) || (bot1.z == top2.z))) ip.z = bot1.z;
	else if (bot2.z && (bot2.z == top1.z)) ip.z = bot2.z;
	else if (top1.z && (top1.z == top2.z)) ip.z = top1.z;
	else if (zCallback64_) zCallback64_(bot1, top1, bot2, top2, ip);
}
#endif

size_t ClipperOffset::CalcSolutionCapacity()
{
	size_t result = 0;
	for (const Group& g : groups_)
		result += (g.end_type == EndType::Joined) ? g.paths_in.size() * 2 : g.paths_in.size();
	return result;
}

bool ClipperOffset::CheckReverseOrientation()
{
	// nb: this assumes there's consistency in orientation between groups
	bool is_reversed_orientation = false;
	for (const Group& g : groups_)
		if (g.end_type == EndType::Polygon)
		{
			is_reversed_orientation = g.is_reversed;
			break;
		}
	return is_reversed_orientation;
}

void ClipperOffset::ExecuteInternal(double delta)
{
	error_code_ = 0;
	if (groups_.size() == 0) return;
	solution->reserve(CalcSolutionCapacity());

	if (std::abs(delta) < 0.5) // ie: offset is insignificant
	{
		Paths64::size_type sol_size = 0;
		for (const Group& group : groups_) sol_size += group.paths_in.size();
		solution->reserve(sol_size);
		for (const Group& group : groups_)
			copy(group.paths_in.begin(), group.paths_in.end(), back_inserter(*solution));
	}
	else
	{

		temp_lim_ = (miter_limit_ <= 1) ?
			2.0 :
			2.0 / (miter_limit_ * miter_limit_);

		delta_ = delta;
		std::vector<Group>::iterator git;
		for (git = groups_.begin(); git != groups_.end(); ++git)
		{
			DoGroupOffset(*git);
			if (!error_code_) continue; // all OK
			solution->clear();
		}
	}

	if (!solution->size()) return;

	bool paths_reversed = CheckReverseOrientation();
	//clean up self-intersections ...
	Clipper64 c;
	c.PreserveCollinear(preserve_collinear_);
	//the solution should retain the orientation of the input
	c.ReverseSolution(reverse_solution_ != paths_reversed);
#ifdef USINGZ
	auto fp = std::bind(&ClipperOffset::ZCB, this, std::placeholders::_1,
		std::placeholders::_2, std::placeholders::_3,
		std::placeholders::_4, std::placeholders::_5);
	c.SetZCallback(fp);
#endif
	c.AddSubject(*solution);
	if (solution_tree)
	{
		if (paths_reversed)
			c.Execute(ClipType::Union, FillRule::Negative, *solution_tree);
		else
			c.Execute(ClipType::Union, FillRule::Positive, *solution_tree);
	}
	else
	{
		if (paths_reversed)
			c.Execute(ClipType::Union, FillRule::Negative, *solution);
		else
			c.Execute(ClipType::Union, FillRule::Positive, *solution);
	}
}

void ClipperOffset::Execute(double delta, Paths64& paths64)
{
	paths64.clear();
	solution = &paths64;
	solution_tree = nullptr;
	ExecuteInternal(delta);
}


void ClipperOffset::Execute(double delta, PolyTree64& polytree)
{
	polytree.Clear();
	solution_tree = &polytree;
	solution = new Paths64();
	ExecuteInternal(delta);
	delete solution;
	solution = nullptr;
}

void ClipperOffset::Execute(DeltaCallback64 delta_cb, Paths64& paths)
{
	deltaCallback64_ = delta_cb;
	Execute(1.0, paths);
}

} // namespace

// --- third_party/clipper2/src/clipper.rectclip.cpp ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  11 October 2025                                                 *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2025                                         *
* Purpose   :  FAST rectangular clipping                                       *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/


namespace eatstrace_clipper2 {

  //------------------------------------------------------------------------------
  // Miscellaneous methods
  //------------------------------------------------------------------------------

  inline bool Path1ContainsPath2(const Path64& path1, const Path64& path2)
  {
    int io_count = 0;
    // precondition: no (significant) overlap
    for (const Point64& pt : path2)
    {
      PointInPolygonResult pip = PointInPolygon(pt, path1);
      switch (pip)
      {
      case PointInPolygonResult::IsOutside: ++io_count; break;
      case PointInPolygonResult::IsInside: --io_count; break;
      default: continue;
      }
      if (std::abs(io_count) > 1) break;
    }
    return io_count <= 0;
  }

  inline bool GetLocation(const Rect64& rec,
    const Point64& pt, Location& loc)
  {
    if (pt.x == rec.left && pt.y >= rec.top && pt.y <= rec.bottom)
    {
      loc = Location::Left;
      return false;
    }
    else if (pt.x == rec.right && pt.y >= rec.top && pt.y <= rec.bottom)
    {
      loc = Location::Right;
      return false;
    }
    else if (pt.y == rec.top && pt.x >= rec.left && pt.x <= rec.right)
    {
      loc = Location::Top;
      return false;
    }
    else if (pt.y == rec.bottom && pt.x >= rec.left && pt.x <= rec.right)
    {
      loc = Location::Bottom;
      return false;
    }
    else if (pt.x < rec.left) loc = Location::Left;
    else if (pt.x > rec.right) loc = Location::Right;
    else if (pt.y < rec.top) loc = Location::Top;
    else if (pt.y > rec.bottom) loc = Location::Bottom;
    else loc = Location::Inside;
    return true;
  }

  inline bool IsHorizontal(const Point64& pt1, const Point64& pt2)
  {
    return pt1.y == pt2.y;
  }

  bool GetSegmentIntersection(const Point64& p1,
    const Point64& p2, const Point64& p3, const Point64& p4, Point64& ip)
  {
    int res1 = CrossProductSign(p1, p3, p4);
    int res2 = CrossProductSign(p2, p3, p4);
    if (res1 == 0)
    {
      ip = p1;
      if (res2 == 0) return false; // segments are collinear
      else if (p1 == p3 || p1 == p4) return true;
      //else if (p2 == p3 || p2 == p4) { ip = p2; return true; }
      else if (IsHorizontal(p3, p4)) return ((p1.x > p3.x) == (p1.x < p4.x));
      else return ((p1.y > p3.y) == (p1.y < p4.y));
    }
    else if (res2 == 0)
    {
      ip = p2;
      if (p2 == p3 || p2 == p4) return true;
      else if (IsHorizontal(p3, p4)) return ((p2.x > p3.x) == (p2.x < p4.x));
      else return ((p2.y > p3.y) == (p2.y < p4.y));
    }
    if ((res1 > 0) == (res2 > 0)) return false;

    int res3 = CrossProductSign(p3, p1, p2);
    int res4 = CrossProductSign(p4, p1, p2);
    if (res3 == 0)
    {
      ip = p3;
      if (p3 == p1 || p3 == p2) return true;
      else if (IsHorizontal(p1, p2)) return ((p3.x > p1.x) == (p3.x < p2.x));
      else return ((p3.y > p1.y) == (p3.y < p2.y));
    }
    else if (res4 == 0)
    {
      ip = p4;
      if (p4 == p1 || p4 == p2) return true;
      else if (IsHorizontal(p1, p2)) return ((p4.x > p1.x) == (p4.x < p2.x));
      else return ((p4.y > p1.y) == (p4.y < p2.y));
    }
    if ((res3 > 0) == (res4 > 0)) return false;

    // segments must intersect to get here
    return GetLineIntersectPt(p1, p2, p3, p4, ip);
  }

  inline bool GetIntersection(const Path64& rectPath,
    const Point64& p, const Point64& p2, Location& loc, Point64& ip)
  {
    // gets the intersection closest to 'p'
    // when Result = false, loc will remain unchanged
    switch (loc)
    {
    case Location::Left:
      if (GetSegmentIntersection(p, p2, rectPath[0], rectPath[3], ip)) return true;
      else if ((p.y < rectPath[0].y) && GetSegmentIntersection(p, p2, rectPath[0], rectPath[1], ip))
      {
        loc = Location::Top;
        return true;
      }
      else if (GetSegmentIntersection(p, p2, rectPath[2], rectPath[3], ip))
      {
        loc = Location::Bottom;
        return true;
      }
      else return false;

    case Location::Top:
      if (GetSegmentIntersection(p, p2, rectPath[0], rectPath[1], ip)) return true;
      else if ((p.x < rectPath[0].x) && GetSegmentIntersection(p, p2, rectPath[0], rectPath[3], ip))
      {
        loc = Location::Left;
        return true;
      }
      else if (GetSegmentIntersection(p, p2, rectPath[1], rectPath[2], ip))
      {
        loc = Location::Right;
        return true;
      }
      else return false;

    case Location::Right:
      if (GetSegmentIntersection(p, p2, rectPath[1], rectPath[2], ip)) return true;
      else if ((p.y < rectPath[1].y) && GetSegmentIntersection(p, p2, rectPath[0], rectPath[1], ip))
      {
        loc = Location::Top;
        return true;
      }
      else if (GetSegmentIntersection(p, p2, rectPath[2], rectPath[3], ip))
      {
        loc = Location::Bottom;
        return true;
      }
      else return false;

    case Location::Bottom:
      if (GetSegmentIntersection(p, p2, rectPath[2], rectPath[3], ip)) return true;
      else if ((p.x < rectPath[3].x) && GetSegmentIntersection(p, p2, rectPath[0], rectPath[3], ip))
      {
        loc = Location::Left;
        return true;
      }
      else if (GetSegmentIntersection(p, p2, rectPath[1], rectPath[2], ip))
      {
        loc = Location::Right;
        return true;
      }
      else return false;

    default: // loc == rInside
      if (GetSegmentIntersection(p, p2, rectPath[0], rectPath[3], ip))
      {
        loc = Location::Left;
        return true;
      }
      else if (GetSegmentIntersection(p, p2, rectPath[0], rectPath[1], ip))
      {
        loc = Location::Top;
        return true;
      }
      else if (GetSegmentIntersection(p, p2, rectPath[1], rectPath[2], ip))
      {
        loc = Location::Right;
        return true;
      }
      else if (GetSegmentIntersection(p, p2, rectPath[2], rectPath[3], ip))
      {
        loc = Location::Bottom;
        return true;
      }
      else return false;
    }
  }

  inline Location GetAdjacentLocation(Location loc, bool isClockwise)
  {
    int delta = (isClockwise) ? 1 : 3;
    return static_cast<Location>((static_cast<int>(loc) + delta) % 4);
  }

  inline bool HeadingClockwise(Location prev, Location curr)
  {
    return (static_cast<int>(prev) + 1) % 4 == static_cast<int>(curr);
  }

  inline bool AreOpposites(Location prev, Location curr)
  {
    return abs(static_cast<int>(prev) - static_cast<int>(curr)) == 2;
  }

  inline bool IsClockwise(Location prev, Location curr,
    const Point64& prev_pt, const Point64& curr_pt, const Point64& rect_mp)
  {
    if (AreOpposites(prev, curr))
      return CrossProductSign(prev_pt, rect_mp, curr_pt) < 0;
    else
      return HeadingClockwise(prev, curr);
  }

  inline OutPt2* UnlinkOp(OutPt2* op)
  {
    if (op->next == op) return nullptr;
    op->prev->next = op->next;
    op->next->prev = op->prev;
    return op->next;
  }

  inline OutPt2* UnlinkOpBack(OutPt2* op)
  {
    if (op->next == op) return nullptr;
    op->prev->next = op->next;
    op->next->prev = op->prev;
    return op->prev;
  }

  inline uint32_t GetEdgesForPt(const Point64& pt, const Rect64& rec)
  {
    uint32_t result = 0;
    if (pt.x == rec.left) result = 1;
    else if (pt.x == rec.right) result = 4;
    if (pt.y == rec.top) result += 2;
    else if (pt.y == rec.bottom) result += 8;
    return result;
  }

  inline bool IsHeadingClockwise(const Point64& pt1, const Point64& pt2, int edgeIdx)
  {
    switch (edgeIdx)
    {
    case 0: return pt2.y < pt1.y;
    case 1: return pt2.x > pt1.x;
    case 2: return pt2.y > pt1.y;
    default: return pt2.x < pt1.x;
    }
  }

  inline bool HasHorzOverlap(const Point64& left1, const Point64& right1,
    const Point64& left2, const Point64& right2)
  {
    return (left1.x < right2.x) && (right1.x > left2.x);
  }

  inline bool HasVertOverlap(const Point64& top1, const Point64& bottom1,
    const Point64& top2, const Point64& bottom2)
  {
    return (top1.y < bottom2.y) && (bottom1.y > top2.y);
  }

  inline void AddToEdge(OutPt2List& edge, OutPt2* op)
  {
    if (op->edge) return;
    op->edge = &edge;
    edge.emplace_back(op);
  }

  inline void UncoupleEdge(OutPt2* op)
  {
    if (!op->edge) return;
    for (size_t i = 0; i < op->edge->size(); ++i)
    {
      OutPt2* op2 = (*op->edge)[i];
      if (op2 == op)
      {
        (*op->edge)[i] = nullptr;
        break;
      }
    }
    op->edge = nullptr;
  }

  inline void SetNewOwner(OutPt2* op, size_t new_idx)
  {
    op->owner_idx = new_idx;
    OutPt2* op2 = op->next;
    while (op2 != op)
    {
      op2->owner_idx = new_idx;
      op2 = op2->next;
    }
  }

  //----------------------------------------------------------------------------
  // RectClip64
  //----------------------------------------------------------------------------

  OutPt2* RectClip64::Add(Point64 pt, bool start_new)
  {
    // this method is only called by InternalExecute.
    // Later splitting & rejoining won't create additional op's,
    // though they will change the (non-storage) results_ count.
    size_t curr_idx = results_.size();
    OutPt2* result;
    if (curr_idx == 0 || start_new)
    {
      result = &op_container_.emplace_back(OutPt2());
      result->pt = pt;
      result->next = result;
      result->prev = result;
      results_.emplace_back(result);
    }
    else
    {
      --curr_idx;
      OutPt2* prevOp = results_[curr_idx];
      if (prevOp->pt == pt)  return prevOp;
      result = &op_container_.emplace_back(OutPt2());
      result->owner_idx = curr_idx;
      result->pt = pt;
      result->next = prevOp->next;
      prevOp->next->prev = result;
      prevOp->next = result;
      result->prev = prevOp;
      results_[curr_idx] = result;
    }
    return result;
  }

  void RectClip64::AddCorner(Location prev, Location curr)
  {
    if (HeadingClockwise(prev, curr))
      Add(rect_as_path_[static_cast<size_t>(prev)]);
    else
      Add(rect_as_path_[static_cast<size_t>(curr)]);
  }

  void RectClip64::AddCorner(Location& loc, bool isClockwise)
  {
    if (isClockwise)
    {
      Add(rect_as_path_[static_cast<size_t>(loc)]);
      loc = GetAdjacentLocation(loc, true);
    }
    else
    {
      loc = GetAdjacentLocation(loc, false);
      Add(rect_as_path_[static_cast<size_t>(loc)]);
    }
  }

  void RectClip64::GetNextLocation(const Path64& path,
    Location& loc, size_t& i, size_t highI)
  {
    switch (loc)
    {
    case Location::Left:
      while (i <= highI && path[i].x <= rect_.left) ++i;
      if (i > highI) break;
      else if (path[i].x >= rect_.right) loc = Location::Right;
      else if (path[i].y <= rect_.top) loc = Location::Top;
      else if (path[i].y >= rect_.bottom) loc = Location::Bottom;
      else loc = Location::Inside;
      break;

    case Location::Top:
      while (i <= highI && path[i].y <= rect_.top) ++i;
      if (i > highI) break;
      else if (path[i].y >= rect_.bottom) loc = Location::Bottom;
      else if (path[i].x <= rect_.left) loc = Location::Left;
      else if (path[i].x >= rect_.right) loc = Location::Right;
      else loc = Location::Inside;
      break;

    case Location::Right:
      while (i <= highI && path[i].x >= rect_.right) ++i;
      if (i > highI) break;
      else if (path[i].x <= rect_.left) loc = Location::Left;
      else if (path[i].y <= rect_.top) loc = Location::Top;
      else if (path[i].y >= rect_.bottom) loc = Location::Bottom;
      else loc = Location::Inside;
      break;

    case Location::Bottom:
      while (i <= highI && path[i].y >= rect_.bottom) ++i;
      if (i > highI) break;
      else if (path[i].y <= rect_.top) loc = Location::Top;
      else if (path[i].x <= rect_.left) loc = Location::Left;
      else if (path[i].x >= rect_.right) loc = Location::Right;
      else loc = Location::Inside;
      break;

    case Location::Inside:
      while (i <= highI)
      {
        if (path[i].x < rect_.left) loc = Location::Left;
        else if (path[i].x > rect_.right) loc = Location::Right;
        else if (path[i].y > rect_.bottom) loc = Location::Bottom;
        else if (path[i].y < rect_.top) loc = Location::Top;
        else { Add(path[i]); ++i; continue; }
        break; //inner loop
      }
      break;
    } //switch
  }

  bool StartLocsAreClockwise(const std::vector<Location>& startlocs)
  {
    int result = 0;
    for (size_t i = 1; i < startlocs.size(); ++i)
    {
      int d = static_cast<int>(startlocs[i]) - static_cast<int>(startlocs[i - 1]);
      switch (d)
      {
        case -1: result -= 1; break;
        case 1: result += 1; break;
        case -3: result += 1; break;
        case 3: result -= 1; break;
      }
    }
    return result > 0;
  }

  void RectClip64::ExecuteInternal(const Path64& path)
  {
    if (path.size() < 1)
      return;

    size_t highI = path.size() - 1;
    Location prev = Location::Inside, loc;
    Location crossing_loc = Location::Inside;
    Location first_cross_ = Location::Inside;
    if (!GetLocation(rect_, path[highI], loc))
    {
      size_t i = highI;
      while (i > 0 && !GetLocation(rect_, path[i - 1], prev))
        --i;
      if (i == 0)
      {
        // all of path must be inside fRect
        for (const auto& pt : path) Add(pt);
        return;
      }
      if (prev == Location::Inside) loc = Location::Inside;
    }
    Location starting_loc = loc;

    ///////////////////////////////////////////////////
    size_t i = 0;
    while (i <= highI)
    {
      prev = loc;
      Location crossing_prev = crossing_loc;

      GetNextLocation(path, loc, i, highI);

      if (i > highI) break;
      Point64 ip, ip2;
      Point64 prev_pt = (i) ?
        path[static_cast<size_t>(i - 1)] :
        path[highI];

      crossing_loc = loc;
      if (!GetIntersection(rect_as_path_,
        path[i], prev_pt, crossing_loc, ip))
      {
        // ie remaining outside
        if (crossing_prev == Location::Inside)
        {
          bool isClockw = IsClockwise(prev, loc, prev_pt, path[i], rect_mp_);
          do {
            start_locs_.emplace_back(prev);
            prev = GetAdjacentLocation(prev, isClockw);
          } while (prev != loc);
          crossing_loc = crossing_prev; // still not crossed
        }
        else if (prev != Location::Inside && prev != loc)
        {
          bool isClockw = IsClockwise(prev, loc, prev_pt, path[i], rect_mp_);
          do {
            AddCorner(prev, isClockw);
          } while (prev != loc);
        }
        ++i;
        continue;
      }

      ////////////////////////////////////////////////////
      // we must be crossing the rect boundary to get here
      ////////////////////////////////////////////////////

      if (loc == Location::Inside) // path must be entering rect
      {
        if (first_cross_ == Location::Inside)
        {
          first_cross_ = crossing_loc;
          start_locs_.emplace_back(prev);
        }
        else if (prev != crossing_loc)
        {
          bool isClockw = IsClockwise(prev, crossing_loc, prev_pt, path[i], rect_mp_);
          do {
            AddCorner(prev, isClockw);
          } while (prev != crossing_loc);
        }
      }
      else if (prev != Location::Inside)
      {
        // passing right through rect. 'ip' here will be the second
        // intersect pt but we'll also need the first intersect pt (ip2)
        loc = prev;
        GetIntersection(rect_as_path_, prev_pt, path[i], loc, ip2);
        if (crossing_prev != Location::Inside && crossing_prev != loc) //579
          AddCorner(crossing_prev, loc);

        if (first_cross_ == Location::Inside)
        {
          first_cross_ = loc;
          start_locs_.emplace_back(prev);
        }

        loc = crossing_loc;
        Add(ip2);
        if (ip == ip2)
        {
          // it's very likely that path[i] is on rect
          GetLocation(rect_, path[i], loc);
          AddCorner(crossing_loc, loc);
          crossing_loc = loc;
          continue;
        }
      }
      else // path must be exiting rect
      {
        loc = crossing_loc;
        if (first_cross_ == Location::Inside)
          first_cross_ = crossing_loc;
      }

      Add(ip);

    } //while i <= highI
    ///////////////////////////////////////////////////

    if (first_cross_ == Location::Inside)
    {
      // path never intersects
      if (starting_loc != Location::Inside)
      {
        // path is outside rect
        // but being outside, it still may not contain rect
        if (path_bounds_.Contains(rect_) &&
          Path1ContainsPath2(path, rect_as_path_))
        {
          // yep, the path does fully contain rect
          // so add rect to the solution
          bool is_clockwise_path = StartLocsAreClockwise(start_locs_);
          for (size_t j = 0; j < 4; ++j)
          {
            size_t k = is_clockwise_path ? j : 3 - j; // reverses result path
            Add(rect_as_path_[k]);
            // we may well need to do some splitting later, so
            AddToEdge(edges_[k * 2], results_[0]);
          }
        }
      }
    }
    else if (loc != Location::Inside &&
      (loc != first_cross_ || start_locs_.size() > 2))
    {
      if (start_locs_.size() > 0)
      {
        prev = loc;
        for (auto loc2 : start_locs_)
        {
          if (prev == loc2) continue;
          AddCorner(prev, HeadingClockwise(prev, loc2));
          prev = loc2;
        }
        loc = prev;
      }
      if (loc != first_cross_)
        AddCorner(loc, HeadingClockwise(loc, first_cross_));
    }
  }

  void RectClip64::CheckEdges()
  {
    for (size_t i = 0; i < results_.size(); ++i)
    {
      OutPt2* op = results_[i];
      if (!op) continue;
      OutPt2* op2 = op;
      do
      {
        if (IsCollinear(op2->prev->pt, op2->pt, op2->next->pt))
        {
          if (op2 == op)
          {
            op2 = UnlinkOpBack(op2);
            if (!op2) break;
            op = op2->prev;
          }
          else
          {
            op2 = UnlinkOpBack(op2);
            if (!op2) break;
          }
        }
        else
          op2 = op2->next;
      } while (op2 != op);

      if (!op2)
      {
        results_[i] = nullptr;
        continue;
      }
      results_[i] = op; // safety first

      uint32_t edgeSet1 = GetEdgesForPt(op->prev->pt, rect_);
      op2 = op;
      do
      {
        uint32_t edgeSet2 = GetEdgesForPt(op2->pt, rect_);
        if (edgeSet2 && !op2->edge)
        {
          uint32_t combinedSet = (edgeSet1 & edgeSet2);
          for (int j = 0; j < 4; ++j)
          {
            if (combinedSet & (1 << j))
            {
              if (IsHeadingClockwise(op2->prev->pt, op2->pt, j))
                AddToEdge(edges_[j * 2], op2);
              else
                AddToEdge(edges_[j * 2 + 1], op2);
            }
          }
        }
        edgeSet1 = edgeSet2;
        op2 = op2->next;
      } while (op2 != op);
    }
  }

  void RectClip64::TidyEdges(size_t idx, OutPt2List& cw, OutPt2List& ccw)
  {
    if (ccw.empty()) return;
    bool isHorz = ((idx == 1) || (idx == 3));
    bool cwIsTowardLarger = ((idx == 1) || (idx == 2));
    size_t i = 0, j = 0;
    OutPt2* p1, * p2, * p1a, * p2a, * op, * op2;

    while (i < cw.size())
    {
      p1 = cw[i];
      if (!p1 || p1->next == p1->prev)
      {
        cw[i++] = nullptr;
        j = 0;
        continue;
      }

      size_t jLim = ccw.size();
      while (j < jLim &&
        (!ccw[j] || ccw[j]->next == ccw[j]->prev)) ++j;

      if (j == jLim)
      {
        ++i;
        j = 0;
        continue;
      }

      if (cwIsTowardLarger)
      {
        // p1 >>>> p1a;
        // p2 <<<< p2a;
        p1 = cw[i]->prev;
        p1a = cw[i];
        p2 = ccw[j];
        p2a = ccw[j]->prev;
      }
      else
      {
        // p1 <<<< p1a;
        // p2 >>>> p2a;
        p1 = cw[i];
        p1a = cw[i]->prev;
        p2 = ccw[j]->prev;
        p2a = ccw[j];
      }

      if ((isHorz && !HasHorzOverlap(p1->pt, p1a->pt, p2->pt, p2a->pt)) ||
        (!isHorz && !HasVertOverlap(p1->pt, p1a->pt, p2->pt, p2a->pt)))
      {
        ++j;
        continue;
      }

      // to get here we're either splitting or rejoining
      bool isRejoining = cw[i]->owner_idx != ccw[j]->owner_idx;

      if (isRejoining)
      {
        results_[p2->owner_idx] = nullptr;
        SetNewOwner(p2, p1->owner_idx);
      }

      // do the split or re-join
      if (cwIsTowardLarger)
      {
        // p1 >> | >> p1a;
        // p2 << | << p2a;
        p1->next = p2;
        p2->prev = p1;
        p1a->prev = p2a;
        p2a->next = p1a;
      }
      else
      {
        // p1 << | << p1a;
        // p2 >> | >> p2a;
        p1->prev = p2;
        p2->next = p1;
        p1a->next = p2a;
        p2a->prev = p1a;
      }

      if (!isRejoining)
      {
        size_t new_idx = results_.size();
        results_.emplace_back(p1a);
        SetNewOwner(p1a, new_idx);
      }

      if (cwIsTowardLarger)
      {
        op = p2;
        op2 = p1a;
      }
      else
      {
        op = p1;
        op2 = p2a;
      }
      results_[op->owner_idx] = op;
      results_[op2->owner_idx] = op2;

      // and now lots of work to get ready for the next loop

      bool opIsLarger, op2IsLarger;
      if (isHorz) // X
      {
        opIsLarger = op->pt.x > op->prev->pt.x;
        op2IsLarger = op2->pt.x > op2->prev->pt.x;
      }
      else       // Y
      {
        opIsLarger = op->pt.y > op->prev->pt.y;
        op2IsLarger = op2->pt.y > op2->prev->pt.y;
      }

      if ((op->next == op->prev) ||
        (op->pt == op->prev->pt))
      {
        if (op2IsLarger == cwIsTowardLarger)
        {
          cw[i] = op2;
          ccw[j++] = nullptr;
        }
        else
        {
          ccw[j] = op2;
          cw[i++] = nullptr;
        }
      }
      else if ((op2->next == op2->prev) ||
        (op2->pt == op2->prev->pt))
      {
        if (opIsLarger == cwIsTowardLarger)
        {
          cw[i] = op;
          ccw[j++] = nullptr;
        }
        else
        {
          ccw[j] = op;
          cw[i++] = nullptr;
        }
      }
      else if (opIsLarger == op2IsLarger)
      {
        if (opIsLarger == cwIsTowardLarger)
        {
          cw[i] = op;
          UncoupleEdge(op2);
          AddToEdge(cw, op2);
          ccw[j++] = nullptr;
        }
        else
        {
          cw[i++] = nullptr;
          ccw[j] = op2;
          UncoupleEdge(op);
          AddToEdge(ccw, op);
          j = 0;
        }
      }
      else
      {
        if (opIsLarger == cwIsTowardLarger)
          cw[i] = op;
        else
          ccw[j] = op;
        if (op2IsLarger == cwIsTowardLarger)
          cw[i] = op2;
        else
          ccw[j] = op2;
      }
    }
  }

  Path64 RectClip64::GetPath(OutPt2*& op)
  {
    if (!op || op->next == op->prev) return Path64();

    OutPt2* op2 = op->next;
    while (op2 && op2 != op)
    {
      if (IsCollinear(op2->prev->pt,
        op2->pt, op2->next->pt))
      {
        op = op2->prev;
        op2 = UnlinkOp(op2);
      }
      else
        op2 = op2->next;
    }
    op = op2; // needed for op cleanup
    if (!op2) return Path64();

    Path64 result;
    result.emplace_back(op->pt);
    op2 = op->next;
    while (op2 != op)
    {
      result.emplace_back(op2->pt);
      op2 = op2->next;
    }
    return result;
  }

  Paths64 RectClip64::Execute(const Paths64& paths)
  {
    Paths64 result;
    if (rect_.IsEmpty()) return result;

    for (const Path64& path : paths)
    {
      if (path.size() < 3) continue;
      path_bounds_ = GetBounds(path);
      if (!rect_.Intersects(path_bounds_))
        continue; // the path must be completely outside rect_
      else if (rect_.Contains(path_bounds_))
      {
        // the path must be completely inside rect_
        result.emplace_back(path);
        continue;
      }

      ExecuteInternal(path);
      CheckEdges();
      for (size_t i = 0; i < 4; ++i)
        TidyEdges(i, edges_[i * 2], edges_[i * 2 + 1]);

      for (OutPt2*& op :  results_)
      {
        Path64 tmp = GetPath(op);
        if (!tmp.empty())
          result.emplace_back(std::move(tmp));
      }

      //clean up after every loop
      op_container_ = std::deque<OutPt2>();
      results_.clear();
      for (OutPt2List &edge : edges_) edge.clear();
      start_locs_.clear();
    }
    return result;
  }

  //------------------------------------------------------------------------------
  // RectClipLines64
  //------------------------------------------------------------------------------

  Paths64 RectClipLines64::Execute(const Paths64& paths)
  {
    Paths64 result;
    if (rect_.IsEmpty()) return result;

    for (const auto& path : paths)
    {
      Rect64 pathrec = GetBounds(path);
      if (!rect_.Intersects(pathrec)) continue;

      ExecuteInternal(path);

      for (OutPt2*& op : results_)
      {
        Path64 tmp = GetPath(op);
        if (!tmp.empty())
          result.emplace_back(std::move(tmp));
      }
      results_.clear();

      op_container_ = std::deque<OutPt2>();
      start_locs_.clear();
    }
    return result;
  }

  void RectClipLines64::ExecuteInternal(const Path64& path)
  {
    if (rect_.IsEmpty() || path.size() < 2) return;

    results_.clear();
    op_container_ = std::deque<OutPt2>();
    start_locs_.clear();

    size_t i = 1, highI = path.size() - 1;

    Location prev = Location::Inside, loc;
    Location crossing_loc;
    if (!GetLocation(rect_, path[0], loc))
    {
      while (i <= highI && !GetLocation(rect_, path[i], prev)) ++i;
      if (i > highI)
      {
        // all of path must be inside fRect
        for (const auto& pt : path) Add(pt);
        return;
      }
      if (prev == Location::Inside) loc = Location::Inside;
      i = 1;
    }
    if (loc == Location::Inside) Add(path[0]);

    ///////////////////////////////////////////////////
    while (i <= highI)
    {
      prev = loc;
      GetNextLocation(path, loc, i, highI);
      if (i > highI) break;
      Point64 ip, ip2;
      Point64 prev_pt = path[static_cast<size_t>(i - 1)];

      crossing_loc = loc;
      if (!GetIntersection(rect_as_path_,
        path[i], prev_pt, crossing_loc, ip))
      {
        // ie remaining outside
        ++i;
        continue;
      }

      ////////////////////////////////////////////////////
      // we must be crossing the rect boundary to get here
      ////////////////////////////////////////////////////

      if (loc == Location::Inside) // path must be entering rect
      {
        Add(ip, true);
      }
      else if (prev != Location::Inside)
      {
        // passing right through rect. 'ip' here will be the second
        // intersect pt but we'll also need the first intersect pt (ip2)
        crossing_loc = prev;
        GetIntersection(rect_as_path_,
          prev_pt, path[i], crossing_loc, ip2);
        Add(ip2, true);
        Add(ip);
      }
      else // path must be exiting rect
      {
        Add(ip);
      }
    } //while i <= highI
    ///////////////////////////////////////////////////
  }

  Path64 RectClipLines64::GetPath(OutPt2*& op)
  {
    Path64 result;
    if (!op || op == op->next) return result;
    op = op->next; // starting at path beginning
    result.emplace_back(op->pt);
    OutPt2 *op2 = op->next;
    while (op2 != op)
    {
      result.emplace_back(op2->pt);
      op2 = op2->next;
    }
    return result;
  }

} // namespace

// --- third_party/clipper2/src/clipper.triangulation.cpp ---
/*******************************************************************************
* Author    :  Angus Johnson                                                   *
* Date      :  21 February 2026                                                *
* Release   :  BETA RELEASE                                                    *
* Website   :  https://www.angusj.com                                          *
* Copyright :  Angus Johnson 2010-2026                                         *
* Purpose   :  Constrained Delaunay Triangulation                              *
* License   :  https://www.boost.org/LICENSE_1_0.txt                           *
*******************************************************************************/


namespace eatstrace_clipper2
{

  enum class EdgeKind { loose, ascend, descend }; // ascend & descend are 'fixed' edges
  enum class IntersectKind { none, collinear, intersect };
  enum class EdgeContainsResult { neither, left, right };

  //forward definitions
  class Vertex2;
  class Edge;
  class Triangle;

  typedef std::vector<Vertex2*> VertexList;
  typedef std::vector<Edge*> EdgeList;

  class Vertex2 {
  public:
    Point64   pt;
    EdgeList  edges;
    bool      innerLM = false;
    Vertex2(const Point64& p64) : pt(p64) { edges.reserve(2); };
  };

  class Edge {
  public:
    Vertex2*  vL = nullptr;
    Vertex2*  vR = nullptr;
    Vertex2*  vB = nullptr;
    Vertex2*  vT = nullptr;
    EdgeKind  kind = EdgeKind::loose;
    Triangle* triA = nullptr;
    Triangle* triB = nullptr;
    bool      isActive = false;
    Edge*     nextE = nullptr;
    Edge*     prevE = nullptr;
  };

  class Triangle {
  public:
    Edge* edges[3];
    Triangle(Edge* e1, Edge* e2, Edge* e3)
    {
      edges[0] = e1;
      edges[1] = e2;
      edges[2] = e3;
    }
  };

  /////////////////////////////////////////////////////////////////////////////
  // Delaunay class declaration
  /////////////////////////////////////////////////////////////////////////////

  class Delaunay {
  private:
    VertexList                allVertices;
    EdgeList                  allEdges;
    std::vector<Triangle*>    allTriangles;
    std::stack<Edge*>         pendingDelaunayStack;
    std::stack<Edge*>         horzEdgeStack;
    std::stack<Vertex2*>      locMinStack;
    bool                      useDelaunay = true;
    Vertex2*                  lowermostVertex = nullptr;
    Edge*                     firstActive = nullptr;
    void AddPath(const Path64& path);
    bool AddPaths(const Paths64& paths);
    void CleanUp();
    bool FixupEdgeIntersects();
    void MergeDupOrCollinearVertices();
    void SplitEdge(Edge* longE, Edge* shortE);
    bool RemoveIntersection(Edge* e1, Edge* e2);
    Edge* CreateEdge(Vertex2* v1, Vertex2* v2, EdgeKind k);
    Triangle* CreateTriangle(Edge* e1, Edge* e2, Edge* e3);
    Edge* CreateInnerLocMinLooseEdge(Vertex2* vAbove);
    Edge* HorizontalBetween(Vertex2* v1, Vertex2* v2);
    void DoTriangulateLeft(Edge* edge, Vertex2* pivot, int64_t minY);
    void DoTriangulateRight(Edge* edge, Vertex2* pivot, int64_t minY);
    void AddEdgeToActives(Edge* edge);
    void RemoveEdgeFromActives(Edge* edge);
    void ForceLegal(Edge* edge);
  public:
    explicit Delaunay(bool delaunay = true) : useDelaunay(delaunay) {};
    ~Delaunay() { CleanUp(); };
    Paths64 Execute(const Paths64& paths, TriangulateResult& triResult);
  };

  /////////////////////////////////////////////////////////////////////////////
  // Miscellaneous functions
  /////////////////////////////////////////////////////////////////////////////

  static bool VertexListSort(const Vertex2* a, const Vertex2* b)
  {
    return (a->pt.y == b->pt.y) ? (a->pt.x < b->pt.x) : (a->pt.y > b->pt.y);
  }

  static bool EdgeListSort(const Edge* a, const Edge* b)
  {
    return (a->vL->pt.x < b->vL->pt.x);
  }

  static bool IsLooseEdge(const Edge& e)
  {
    return e.kind == EdgeKind::loose;
  }

  static bool IsLeftEdge(const Edge& e)
  {
    // left edge (bound) of a fill region
    // ie fills on the **right** side of the edge
    // precondition - e is never a 'loose' edge
    return e.kind == EdgeKind::ascend;
  }

  static bool IsRightEdge(const Edge& e)
  {
    // right edge (bound) of a fill region
    // but still fills on the **right** side of the edge
    // precondition - e is never a 'loose' edge
    return e.kind == EdgeKind::descend;
  }

  static bool IsHorizontal(const Edge& e)
  {
    return e.vB->pt.y == e.vT->pt.y;
  }

  static bool LeftTurning(const Point64& p1, const Point64& p2, const Point64& p3)
  {
    return CrossProductSign(p1, p2, p3) < 0;
  }

  static bool RightTurning(const Point64& p1, const Point64& p2, const Point64& p3)
  {
    return CrossProductSign(p1, p2, p3) > 0;
  }

  static bool EdgeCompleted(Edge* edge)
  {
    if (!edge->triA) return false;
    if (edge->triB) return true;
    return edge->kind != EdgeKind::loose;
  }

  static EdgeContainsResult EdgeContains(const Edge* edge, const Vertex2* v)
  {
    if (edge->vL == v) return EdgeContainsResult::left;
    else if (edge->vR == v) return EdgeContainsResult::right;
    else return EdgeContainsResult::neither;
  }

  static double GetAngle(const Point64& a, const Point64& b, const Point64& c)
  {
    //https://stackoverflow.com/a/3487062/359538
    double abx = static_cast<double>(b.x - a.x);
    double aby = static_cast<double>(b.y - a.y);
    double bcx = static_cast<double>(b.x - c.x);
    double bcy = static_cast<double>(b.y - c.y);
    double dp = (abx * bcx + aby * bcy);
    double cp = (abx * bcy - aby * bcx);
    return std::atan2(cp, dp); //range between -Pi and Pi
  }

  static double GetLocMinAngle(Vertex2* v)
  {
    // todo - recheck the result's sign compared to left vs right turning
    // (currently assumes left turning => positive values)
    // precondition - this function is called before processing locMin.
    //Assert(v->edges.size() == 2);
    int asc, des;
    if (v->edges[0]->kind == EdgeKind::ascend)
    {
      asc = 0;
      des = 1;
    }
    else
    {
      des = 0;
      asc = 1;
    }
    // winding direction - descending to ascending
    return GetAngle(v->edges[des]->vT->pt, v->pt, v->edges[asc]->vT->pt);
  }

  static void RemoveEdgeFromVertex(Vertex2* vert, Edge* edge)
  {
    auto it = std::find(vert->edges.begin(), vert->edges.end(), edge);
    if (it == vert->edges.end()) DoError(undefined_error_i);
    vert->edges.erase(it);
  }

  static bool FindLocMinIdx(const Path64& path, size_t len, size_t& idx)
  {
    if (len < 3) return false;
    size_t i0 = idx, n = (idx + 1) % len;
    while (path[n].y <= path[idx].y) 
    {
      idx = n; n = (n + 1) % len;
      if (idx == i0) return false; // fails if the path is completely horizontal
    }
    while (path[n].y >= path[idx].y)
    {
      idx = n; n = (n + 1) % len;
    }
    return true;
  }

  static size_t Prev(size_t& idx, size_t len)
  {
    if (idx == 0) return len - 1; else return idx - 1;
  }

  static size_t Next(size_t& idx, size_t len)
  {
    return (idx + 1) % len;
  }

  static Edge* FindLinkingEdge(const Vertex2* vert1, const Vertex2* vert2, bool preferAscending)
  {
    Edge* res = nullptr;
    for (auto e : vert1->edges)
    {
      if (e->vL == vert2 || e->vR == vert2)
      {
        if (e->kind == EdgeKind::loose ||
          ((e->kind == EdgeKind::ascend) == preferAscending)) return e;
        res = e;
      }
    }
    return res;
  }

  static Path64 PathFromTriangle(Triangle tri)
  { 
    Path64 res;
    res.reserve(3);
    res.push_back(tri.edges[0]->vL->pt);
    res.push_back(tri.edges[0]->vR->pt);
    const Edge& e = *tri.edges[1];
    if (e.vL->pt == res[0] || e.vL->pt == res[1]) 
      res.push_back(e.vR->pt);
    else
      res.push_back(e.vL->pt);
    return res;
  }

  static double InCircleTest(const Point64& ptA, const Point64& ptB, 
    const Point64& ptC, const Point64& ptD)
  {
    // Return the determinant value of 3 x 3 matrix ...
    // | ax-dx    ay-dy    Sqr(ax-dx)+Sqr(ay-dy) |
    // | bx-dx    by-dy    Sqr(bx-dx)+Sqr(by-dy) |
    // | cx-dx    cy-dy    Sqr(cx-dx)+Sqr(cy-dy) |

    // The *sign* of the return value is determined by
    // the orientation (CW vs CCW) of ptA, ptB & ptC.

    // precondition - ptA, ptB & ptC make a *non-empty* triangle
    double m00 = static_cast<double>(ptA.x - ptD.x);
    double m01 = static_cast<double>(ptA.y - ptD.y);
    double m02 = (Sqr(m00) + Sqr(m01));
    double m10 = static_cast<double>(ptB.x - ptD.x);
    double m11 = static_cast<double>(ptB.y - ptD.y);
    double m12 = (Sqr(m10) + Sqr(m11));
    double m20 = static_cast<double>(ptC.x - ptD.x);
    double m21 = static_cast<double>(ptC.y - ptD.y);
    double m22 = (Sqr(m20) + Sqr(m21));
    return m00 * (m11 * m22 - m21 * m12) -
      m10 * (m01 * m22 - m21 * m02) +
      m20 * (m01 * m12 - m11 * m02);
  }

  static double ShortestDistFromSegment(const Point64& pt, const Point64& segPt1, const Point64& segPt2)
  {
    // precondition: segPt1 <> segPt2
    double dx = static_cast<double>(segPt2.x - segPt1.x);
    double dy = static_cast<double>(segPt2.y - segPt1.y);
    //Assert((dx < > 0) or (dy < > 0)); // ie segPt1 <> segPt2

    double ax = static_cast<double>(pt.x - segPt1.x);
    double ay = static_cast<double>(pt.y - segPt1.y);
    //q = (ax * dx + ay * dy) / (dx * dx + dy * dy);
    double qNum = ax * dx + ay * dy;
    if (qNum < 0)  // pt is closest to seq1
      return DistanceSqr(pt, segPt1);
    else if (qNum > (Sqr(dx) + Sqr(dy))) // pt is closest to seq2
      return DistanceSqr(pt, segPt2);
    else
       return Sqr(ax * dy - dx * ay) / (dx * dx + dy * dy);
  }

  static IntersectKind SegsIntersect(const Point64 s1a, const Point64 s1b, 
    const Point64 s2a, const Point64 s2b)
  {
    //ignore segments sharing an end-point
    if (s1a == s2a || s1b == s2a || s1b == s2b) return IntersectKind::none;

    double dy1 = static_cast<double>(s1b.y - s1a.y);
    double dx1 = static_cast<double>(s1b.x - s1a.x);
    double dy2 = static_cast<double>(s2b.y - s2a.y);
    double dx2 = static_cast<double>(s2b.x - s2a.x);
    double cp = dy1 * dx2 - dy2 * dx1;
    if (cp == 0) return IntersectKind::collinear;

    double t = (static_cast<double>(s1a.x - s2a.x) * dy2 - 
      static_cast<double>(s1a.y - s2a.y) * dx2);    

    // nb: testing for t == 0 is unreliable due to float imprecision
    if (t >= 0)
    {
      if (cp < 0 || t >= cp) return IntersectKind::none;
    }
    else
    {
      if (cp > 0 || t <= cp) return IntersectKind::none;
    }

    // so far, the *segment* 's1' intersects the *line* through 's2',
    // but now make sure it also intersects the *segment* 's2'
    t = ((s1a.x - s2a.x) * dy1 - (s1a.y - s2a.y) * dx1);
    if (t >= 0)
    {
      if (cp > 0 && t < cp) return IntersectKind::intersect;
    }
    else
    { 
      if (cp < 0 && t > cp) return IntersectKind::intersect;
    }
    return IntersectKind::none;
  }
  
  /////////////////////////////////////////////////////////////////////////////
  // Delaunay class definitions
  /////////////////////////////////////////////////////////////////////////////

  void Delaunay::CleanUp()
  {
    for (auto v : allVertices) delete v;
    allVertices.resize(0);
    for (auto e : allEdges) delete e;
    allEdges.resize(0);
    for (auto t : allTriangles) delete t;
    allTriangles.resize(0);

    firstActive = nullptr;
    lowermostVertex = nullptr;
   }

  void Delaunay::ForceLegal(Edge* edge)
  {
    // don't try to make empty triangles legal
    if (!edge->triA || !edge->triB) return;

    // vertA will be assigned the vertex in edge's triangleA
    // that is NOT an end vertex of edge
    // Likewise, vertB will be assigned the vertex in edge's
    // triangleB that is NOT an end vertex of edge
    // If edge is rotated, vertA & vertB will become its end vertices.
    Vertex2* vertA = nullptr;
    Vertex2* vertB = nullptr;

    // Excluding 'edge', edgesA will contain two edges (one from
    // triangleA and one from triangleB) that touch edge.vL.
    // And edgesB will contain the two edges that touch edge.vR.
    
    Edge* edgesA[3] = { nullptr, nullptr, nullptr };
    Edge* edgesB[3] = { nullptr, nullptr, nullptr };
    for (int i = 0; i < 3; ++i)
    {
      if (edge->triA->edges[i] == edge) continue;
      switch (EdgeContains(edge->triA->edges[i], edge->vL))
      {
      case EdgeContainsResult::left:
        edgesA[1] = edge->triA->edges[i];
        vertA = edge->triA->edges[i]->vR;
        break;
      case EdgeContainsResult::right:
        edgesA[1] = edge->triA->edges[i];
        vertA = edge->triA->edges[i]->vL;
        break;
      default:
        edgesB[1] = edge->triA->edges[i];
      }
    }

    for (int i = 0; i < 3; ++i)
    {
      if (edge->triB->edges[i] == edge) continue;
      switch (EdgeContains(edge->triB->edges[i], edge->vL))
      {
      case EdgeContainsResult::left:
        edgesA[2] = edge->triB->edges[i];
        vertB = edge->triB->edges[i]->vR;
        break;
      case EdgeContainsResult::right:
        edgesA[2] = edge->triB->edges[i];
        vertB = edge->triB->edges[i]->vL;
        break;
      default:
        edgesB[2] = edge->triB->edges[i];
      }
    }

    // InCircleTest reqires edge.triangleA to be a valid triangle
    // if IsEmptyTriangle(edge.triangleA) then Exit; // slower
    if (CrossProductSign(vertA->pt, edge->vL->pt, edge->vR->pt) == 0) return;

    // ictResult - result sign is dependant on triangleA's orientation
    double ictResult = InCircleTest(vertA->pt, edge->vL->pt, edge->vR->pt, vertB->pt);
    if (ictResult == 0 || // if on or out of circle then exit
      (RightTurning(vertA->pt, edge->vL->pt, edge->vR->pt) == (ictResult < 0))) return;

    // TRIANGLES HERE ARE **NOT** DELAUNAY COMPLIANT, SO MAKE THEM SO.

    // NOTE: ONCE WE BEGIN DELAUNAY COMPLIANCE, vL & vR WILL
    // NO LONGER REPRESENT LEFT AND RIGHT VERTEX ORIENTATION.
    // THIS IS MINOR PERFORMANCE EFFICIENCY IS SAFE AS LONG AS
    // THE TRIANGULATE() METHOD IS CALLED ONCE ONLY ON A GIVEN
    // SET OF PATHS

    edge->vL = vertA;
    edge->vR = vertB;

    edge->triA->edges[0] = edge;
    for (int i = 1; i < 3; ++i)
    {
      edge->triA->edges[i] = edgesA[i];
      if (!edgesA[i]) DoError(undefined_error_i);
      if (IsLooseEdge(*edgesA[i]))
        pendingDelaunayStack.push(edgesA[i]);
      // since each edge has its own triangleA and triangleB, we have to be careful
      // to update the correct one ...
      if (edgesA[i]->triA == edge->triA || edgesA[i]->triB == edge->triA) continue;

      if (edgesA[i]->triA == edge->triB)
        edgesA[i]->triA = edge->triA;
      else if (edgesA[i]->triB == edge->triB)
        edgesA[i]->triB = edge->triA;
      else DoError(undefined_error_i);
    }

    edge->triB->edges[0] = edge;
    for (int i = 1; i < 3; ++i)
    {
      edge->triB->edges[i] = edgesB[i];
      if (!edgesB[i]) DoError(undefined_error_i);
      if (IsLooseEdge(*edgesB[i]))
        pendingDelaunayStack.push(edgesB[i]);
      // since each edge has its own triangleA and triangleB, we have to be careful
      // to update the correct one ...
      if (edgesB[i]->triA == edge->triB || edgesB[i]->triB == edge->triB) continue;

      if (edgesB[i]->triA == edge->triA)
        edgesB[i]->triA = edge->triB;
      else if (edgesB[i]->triB == edge->triA)
        edgesB[i]->triB = edge->triB;
      else DoError(undefined_error_i);
    }

  }

  Edge* Delaunay::CreateEdge(Vertex2* v1, Vertex2* v2, EdgeKind k)
  {
    Edge* res = allEdges.emplace_back(new Edge());
    if (v1->pt.y == v2->pt.y)
    {
      res->vB = v1; res->vT = v2;
    }
    else if (v1->pt.y < v2->pt.y)
    {
      res->vB = v2; res->vT = v1;
    }
    else
    {
      res->vB = v1; res->vT = v2;
    }

    if (v1->pt.x <= v2->pt.x)
    {
      res->vL = v1; res->vR = v2;
    }
    else
    {
      res->vL = v2; res->vR = v1;
    }
    res->kind = k;
    v1->edges.push_back(res);
    v2->edges.push_back(res);

    if (k == EdgeKind::loose)
    {
      pendingDelaunayStack.push(res);
      AddEdgeToActives(res);
    }
    return res;
  }

  Triangle* Delaunay::CreateTriangle(Edge* e1, Edge* e2, Edge* e3)
  {
    Triangle* res = allTriangles.emplace_back(new Triangle(e1, e2, e3));
    // nb: only expire loose edges when both sides of these edges have triangles.
    for (int i = 0; i < 3; ++i)       
      if (res->edges[i]->triA)
      {
        res->edges[i]->triB = res;
        // this is the edge's second triangle hence no longer active
        RemoveEdgeFromActives(res->edges[i]);
      }
      else
      {
        res->edges[i]->triA = res;
        // this is the edge's first triangle, so only remove
        // this edge from actives if it's a fixed edge.
        if (!IsLooseEdge(*res->edges[i])) 
          RemoveEdgeFromActives(res->edges[i]);
      }
    return res;
  }

  bool Delaunay::RemoveIntersection(Edge* e1, Edge* e2)
  {
    // find which vertex is closest to the other segment
    // (ie not the vertex closest to the intersection point) ...

    Vertex2* v = e1->vL;
    Edge* tmpE = e2;
    double d = ShortestDistFromSegment(e1->vL->pt, e2->vL->pt, e2->vR->pt);
    double d2 = ShortestDistFromSegment(e1->vR->pt, e2->vL->pt, e2->vR->pt);
    if (d2 < d) { d = d2; v = e1->vR; }
    d2 = ShortestDistFromSegment(e2->vL->pt, e1->vL->pt, e1->vR->pt);
    if (d2 < d) { d = d2; tmpE = e1; v = e2->vL; }
    d2 = ShortestDistFromSegment(e2->vR->pt, e1->vL->pt, e1->vR->pt);
    if (d2 < d) { d = d2; tmpE = e1; v = e2->vR; }
    if (d > 1.000)
      return false; // Oops - this is not just a simple 'rounding' intersection

    // split 'tmpE' into 2 edges at 'v'
    Vertex2* v2 = tmpE->vT;
    RemoveEdgeFromVertex(v2, tmpE);
    // replace v2 in tmpE with v
    if (tmpE->vL == v2) tmpE->vL = v; 
    else tmpE->vR = v;
    tmpE->vT = v;
    v->edges.push_back(tmpE);
    v->innerLM = false; // #47
    // left turning is angle positive
    if (tmpE->vB->innerLM && GetLocMinAngle(tmpE->vB) <= 0)
      tmpE->vB->innerLM = false; // #44, 52
    // finally create a new edge between v and v2 ...
    CreateEdge(v, v2, tmpE->kind);
    return true;
  }

  bool Delaunay::FixupEdgeIntersects()
  {
    // precondition - edgeList must be sorted - ascending on edge.vL.pt.x

    for (size_t i1 = 0; i1 < allEdges.size(); ++i1)
    {
      Edge* e1 = allEdges[i1];
      // nb: we can safely ignore edges newly created inside this for loop
      for (size_t i2 = i1 + 1; i2 < allEdges.size(); ++i2)
      {
        Edge* e2 = allEdges[i2];
        if (e2->vL->pt.x >= e1->vR->pt.x) 
          break; // all 'e' from now on are too far right

        // 'e2' is inside e1's horizontal region. If 'e2' is also inside
        // e1's vertical region, only then check for an intersection ...
        if (e2->vT->pt.y < e1->vB->pt.y && e2->vB->pt.y > e1->vT->pt.y &&
          (SegsIntersect(e2->vL->pt, e2->vR->pt,
            e1->vL->pt, e1->vR->pt) == IntersectKind::intersect))
        {
          if (!RemoveIntersection(e2, e1)) 
            return false; // oops!!
        }
        // nb: collinear edges are managed in MergeDupOrCollinearVertices below
      }
    }
    return true;
  }

  void Delaunay::SplitEdge(Edge* longE, Edge* shortE)
  {
    auto oldT = longE->vT, newT = shortE->vT;
    // remove longEdge from longEdge.vT.edges
    RemoveEdgeFromVertex(oldT, longE);
    // shorten longEdge
    longE->vT = newT;
    if (longE->vL == oldT) longE->vL = newT;
    else longE->vR = newT;
    // add shortened longEdge to newT.edges
    newT->edges.push_back(longE);
    // and create a new edge betweem newV, oldT
    CreateEdge(newT, oldT, longE->kind);
  }

  void Delaunay::MergeDupOrCollinearVertices()
  {
    // note: this procedure may add new edges and change the
    // number of edges connected with a given vertex, but it 
    // won't add or delete vertices (so it's safe to use iterators)
    auto vIter1 = allVertices.begin();
    for (auto vIter2 = allVertices.begin() + 1; vIter2 != allVertices.end(); ++vIter2)
    {
      if ((*vIter1)->pt != (*vIter2)->pt)
      {
        vIter1 = vIter2;
        continue;
      }

      // merge v1 & v2
      Vertex2* v1 = *vIter1, * v2 = *vIter2;
      if (!v1->innerLM || !v2->innerLM)
        v1->innerLM = false;

      // in all of v2's edges, replace links to v2 with links to v1
      for (auto e : v2->edges)
      {
        if (e->vB == v2) e->vB = v1;
        else e->vT = v1;
        if (e->vL == v2) e->vL = v1;
        else e->vR = v1;
      }
      // move all of v2's edges to v1
      std::copy(v2->edges.begin(), v2->edges.end(), back_inserter(v1->edges));
      v2->edges.resize(0);

      // excluding horizontals, if pv.edges contains two edges
      // that are *collinear* and share the same bottom coords
      // but have different lengths, split the longer edge at
      // the top of the shorter edge ...
      for (auto itE = v1->edges.begin(); itE != v1->edges.end(); ++itE)
      {
        if (IsHorizontal(*(*itE)) || (*itE)->vB != v1) continue;
        for (auto itE2 = itE + 1; itE2 != v1->edges.end(); ++itE2)
        {
          auto e1 = *itE, e2 = *itE2;
          if (e2->vB != v1 || e1->vT->pt.y == e2->vT->pt.y ||
            (CrossProductSign(e1->vT->pt, v1->pt, e2->vT->pt) != 0)) continue;
          // we have parallel edges, both heading up from v1.pt.
          // split the longer edge at the top of the shorter edge.
          if (e1->vT->pt.y < e2->vT->pt.y) SplitEdge(e1, e2);
          else SplitEdge(e2, e1);
          break; // because only two edges can be collinear
        }
      }
    }
  }

  Edge* Delaunay::CreateInnerLocMinLooseEdge(Vertex2* vAbove)
  {
    if (!firstActive) return nullptr; // oops!!

    int64_t xAbove = vAbove->pt.x;
    int64_t yAbove = vAbove->pt.y;

    // find the closest 'active' edge with a vertex that's not above vAbove
    Edge* e = firstActive, *eBelow = nullptr;
    double bestD = -1.0;
    while (e) 
    { 
      if (e->vL->pt.x <= xAbove && e->vR->pt.x >= xAbove &&
        e->vB->pt.y >= yAbove && e->vB != vAbove && e->vT != vAbove &&
        !LeftTurning(e->vL->pt, vAbove->pt, e->vR->pt))
      {
        double d = ShortestDistFromSegment(vAbove->pt, e->vL->pt, e->vR->pt);
        if (!eBelow || d < bestD) // compare e with eBelow
        {
          eBelow = e;
          bestD = d;
        }
      }
      e = e->nextE;
    }
    if (!eBelow) return nullptr; // oops!!

    // get the best vertex from 'eBelow'
    Vertex2* vBest = (eBelow->vT->pt.y <= yAbove) ? eBelow->vB : eBelow->vT;
    int64_t xBest = vBest->pt.x;
    int64_t yBest = vBest->pt.y;

    // make sure no edges intersect 'vAbove' and 'vBest' ...
    // todo: fActives is currently *unsorted* but consider making it
    // a tree structure based on each edge's left and right bounds
    e = firstActive;
    if (xBest < xAbove)
    {
      while (e)
      {
        if (e->vR->pt.x > xBest && e->vL->pt.x < xAbove &&
          e->vB->pt.y > yAbove && e->vT->pt.y < yBest &&
          (SegsIntersect(e->vB->pt, e->vT->pt,
            vBest->pt, vAbove->pt) == IntersectKind::intersect))
        {
          vBest = (e->vT->pt.y > yAbove) ? e->vT : e->vB;
          xBest = vBest->pt.x;
          yBest = vBest->pt.y;
        }
        e = e->nextE;
      }
    }
    else
    {
      while (e)
      {
        if (e->vR->pt.x < xBest && e->vL->pt.x > xAbove &&
          e->vB->pt.y > yAbove && e->vT->pt.y < yBest &&
          (SegsIntersect(e->vB->pt, e->vT->pt,
            vBest->pt, vAbove->pt) == IntersectKind::intersect))
        {
          vBest = e->vT->pt.y > yAbove ? e->vT : e->vB;
          xBest = vBest->pt.x;
          yBest = vBest->pt.y;
        }
        e = e->nextE;
      }
    }
    return CreateEdge(vBest, vAbove, EdgeKind::loose);
  }

  Edge* Delaunay::HorizontalBetween(Vertex2* v1, Vertex2* v2)
  {
    int64_t y = v1->pt.y, l, r;
    if (v1->pt.x > v2->pt.x)
    {
      l = v2->pt.x;
      r = v1->pt.x;
    } 
    else
    {
      l = v1->pt.x;
      r = v2->pt.x;
    }

    Edge* res = firstActive;
    while (res)
    {
      if (res->vL->pt.y == y && res->vR->pt.y == y &&
        res->vL->pt.x >= l && res->vR->pt.x <= r &&
        (res->vL->pt.x != l || res->vL->pt.x != r)) break;
      res = res->nextE;
    }
    return res;
  }

  void Delaunay::DoTriangulateLeft(Edge* edge, Vertex2* pivot, int64_t minY)
  {
    // precondition - pivot must be one end of edge (Usually .vB)
    //Assert(!EdgeCompleted(edge));
    Vertex2*  vAlt = nullptr;
    Edge*     eAlt = nullptr;
    Vertex2*  v = (edge->vB == pivot) ? edge->vT : edge->vB;

    for (auto e : pivot->edges)
    {
      if (e == edge || !e->isActive) continue;
      Vertex2* vX = e->vT == pivot ? e->vB : e->vT;
      if (vX == v) continue;

      int cps = CrossProductSign(v->pt, pivot->pt, vX->pt);
      if (cps == 0) //collinear paths
      {
        // if pivot is between v and vX then continue;
        // nb: this is important for both horiz and non-horiz collinear
        if ((v->pt.x > pivot->pt.x) == (pivot->pt.x > vX->pt.x)) continue;
      }
      // else if right-turning or not the best edge, then continue
      else if (cps > 0 || (vAlt && !LeftTurning(vX->pt, pivot->pt, vAlt->pt)))
        continue;
      vAlt = vX;
      eAlt = e;
    }

    if (!vAlt || vAlt->pt.y < minY) return;
    
    // Don't triangulate **across** fixed edges
    if (vAlt->pt.y < pivot->pt.y)
    {
      if (IsLeftEdge(*eAlt)) return;
    }
    else if (vAlt->pt.y > pivot->pt.y)
    {
      if (IsRightEdge(*eAlt)) return;
    }

    Edge* eX = FindLinkingEdge(vAlt, v, (vAlt->pt.y < v->pt.y));
    if (!eX)
    {
      // be very careful creating loose horizontals at minY
      if (vAlt->pt.y == v->pt.y && v->pt.y == minY &&
        HorizontalBetween(vAlt, v)) return;
      eX = CreateEdge(vAlt, v, EdgeKind::loose);
    }

    CreateTriangle(edge, eAlt, eX);
    if (!EdgeCompleted(eX))
      DoTriangulateLeft(eX, vAlt, minY);

  }

  void Delaunay::DoTriangulateRight(Edge* edge, Vertex2* pivot, int64_t minY)
  {
    // precondition - pivot must be one end of edge (Usually .vB)
    //Assert(!EdgeCompleted(edge));
    Vertex2* vAlt = nullptr;
    Edge* eAlt = nullptr;
    Vertex2* v = (edge->vB == pivot) ? edge->vT : edge->vB;

    for (auto e : pivot->edges)
    {
      if (e == edge || !e->isActive) continue;
      Vertex2* vX = e->vT == pivot ? e->vB : e->vT;
      if (vX == v) continue;

      int cps = CrossProductSign(v->pt, pivot->pt, vX->pt);
      if (cps == 0) //collinear paths
      {
        // if pivot is between v and vX then continue;
        // nb: this is important for both horiz and non-horiz collinear
        if ((v->pt.x > pivot->pt.x) == (pivot->pt.x > vX->pt.x)) continue;
      }
      // else if right-turning or not the best edge, then continue
      else if (cps < 0 || (vAlt && !RightTurning(vX->pt, pivot->pt, vAlt->pt)))
        continue;
      vAlt = vX;
      eAlt = e;
    }

    if (!vAlt || vAlt->pt.y < minY) return;

    // Don't triangulate **across** fixed edges
    if (vAlt->pt.y < pivot->pt.y)
    {
      if (IsRightEdge(*eAlt)) return;
    }
    else if (vAlt->pt.y > pivot->pt.y)
    {
      if (IsLeftEdge(*eAlt)) return;
    }

    Edge* eX = FindLinkingEdge(vAlt, v, (vAlt->pt.y > v->pt.y));
    if (!eX)
    {
      // be very careful creating loose horizontals at minY
      if (vAlt->pt.y == v->pt.y && v->pt.y == minY &&
        HorizontalBetween(vAlt, v)) return;
      eX = CreateEdge(vAlt, v, EdgeKind::loose);
    }

    CreateTriangle(edge, eX, eAlt);
    if (!EdgeCompleted(eX))
      DoTriangulateRight(eX, vAlt, minY);


  }

  void Delaunay::AddEdgeToActives(Edge* edge)
  {
    // nb: on occassions this method can get called twice for a given edge
    // This is because, in the Triangulate() method where vertex 'edges'
    // arrays are being parsed, edges can can be removed from the array
    // which changes the index of following edges.
    if (edge->isActive) return;

    edge->prevE = nullptr;
    edge->nextE = firstActive;
    edge->isActive = true;
    if (firstActive)
      firstActive->prevE = edge;
    firstActive = edge;
  }


  void Delaunay::RemoveEdgeFromActives(Edge* edge)
  {
    // first, remove the edge from its vertices
    RemoveEdgeFromVertex(edge->vB, edge);
    RemoveEdgeFromVertex(edge->vT, edge);

    // now remove the edge from double linked list (AEL)
    Edge* prev = edge->prevE;
    Edge* next = edge->nextE;
    if (next) next->prevE = prev;
    if (prev) prev->nextE = next;
    edge->isActive = false;
    if (firstActive == edge) firstActive = next;
  }

  Paths64 Delaunay::Execute(const Paths64& paths, TriangulateResult& triResult)
  {
    if (!AddPaths(paths))
    {
      triResult = TriangulateResult::no_polygons;
      return Paths64(); // oops!
    }

    // if necessary fix path orientation because the algorithm 
    // expects clockwise outer paths and counter-clockwise inner paths
    if (lowermostVertex->innerLM)
    {
      // the orientation of added paths must be wrong, so
      // 1. reverse innerLM flags ...
      Vertex2* lm;
      while (!locMinStack.empty())
      {
        lm = locMinStack.top();
        lm->innerLM = !lm->innerLM;
        locMinStack.pop();
      }
      // 2. swap edge kinds
      for (Edge* e : allEdges)
        if (e->kind == EdgeKind::ascend)
          e->kind = EdgeKind::descend;
        else
          e->kind = EdgeKind::ascend;
    }
    else
    {
      // path orientation is fine so ...
      while (!locMinStack.empty())
        locMinStack.pop();
    }

    std::sort(allEdges.begin(), allEdges.end(), EdgeListSort);
    if (!FixupEdgeIntersects())
    { 
      CleanUp();
      triResult = TriangulateResult::paths_intersect;
      return Paths64(); // oops!
    }

    std::sort(allVertices.begin(), allVertices.end(), VertexListSort);
    MergeDupOrCollinearVertices();
    
    int64_t currY = allVertices[0]->pt.y;
    for (auto vIt = allVertices.begin(); vIt != allVertices.end(); ++vIt)
    {
      Vertex2* v = *vIt;
      if (v->edges.empty()) continue;
      if (v->pt.y != currY)
      {
        // JOIN AN INNER LOCMIN WITH A SUITABLE EDGE BELOW
        while (!locMinStack.empty())
        {
          Vertex2* lm = locMinStack.top();
          locMinStack.pop();
          Edge* e = CreateInnerLocMinLooseEdge(lm);
          if (!e)
          {
            CleanUp();
            triResult = TriangulateResult::fail;
            return Paths64(); // oops!
          }

          if (IsHorizontal(*e))
          {
            if (e->vL == e->vB)
              DoTriangulateLeft(e, e->vB, currY); else
              DoTriangulateRight(e, e->vB, currY);
          }
          else
          {
            DoTriangulateLeft(e, e->vB, currY);
            if (!EdgeCompleted(e))
              DoTriangulateRight(e, e->vB, currY);
          }

          // and because adding locMin edges to Actives was delayed ..
          AddEdgeToActives(lm->edges[0]);
          AddEdgeToActives(lm->edges[1]);
        }

        while (!horzEdgeStack.empty())
        {
          Edge* e = horzEdgeStack.top();
          horzEdgeStack.pop();
          if (EdgeCompleted(e)) continue;
          if (e->vB == e->vL) // #45
          {
            if (IsLeftEdge(*e))
              DoTriangulateLeft(e, e->vB, currY);
          }
          else
            if (IsRightEdge(*e))
              DoTriangulateRight(e, e->vB, currY);
        }
        currY = v->pt.y;
      }

      for (int i = static_cast<int>(v->edges.size()) - 1; i >= 0; --i)
      {
        // the following line may look superfluous, but within this loop  
        // v->edges may be altered with additions and or deletions. 
        // So this line *is* necessary (and why we can't use an iterator).
        // Also, we need to use a *descending* index which is safe because
        // any additions will be loose edges which are ignored here.
        if (i >= static_cast<int>(v->edges.size())) continue;

        Edge* e = v->edges[i];
        if (EdgeCompleted(e) || IsLooseEdge(*e)) continue;

        if (v == e->vB)
        {
          if (IsHorizontal(*e))
            horzEdgeStack.push(e);
          // delay adding locMin edges to actives
          if (!v->innerLM)
            AddEdgeToActives(e);
        }
        else
        {
          if (IsHorizontal(*e))
            horzEdgeStack.push(e);
          else if (IsLeftEdge(*e))
            DoTriangulateLeft(e, e->vB, v->pt.y);
          else
            DoTriangulateRight(e, e->vB, v->pt.y);
        }
      } // for v->edges loop
      
      if (v->innerLM) locMinStack.push(v);

    } // for allVertices loop


    while (!horzEdgeStack.empty())
    {
      Edge* e = horzEdgeStack.top();
      horzEdgeStack.pop();
      if (!EdgeCompleted(e) && e->vB == e->vL) 
        DoTriangulateLeft(e, e->vB, currY);
    }

    if (useDelaunay)
    {
      // Convert triangles to Delaunay conforming
      while (!pendingDelaunayStack.empty())
      {
        Edge* e = pendingDelaunayStack.top();
        pendingDelaunayStack.pop();
        ForceLegal(e);
      }
    }

    Paths64 res;
    res.reserve(allTriangles.size());
    for (auto tri : allTriangles)
    {
      Path64 p = PathFromTriangle(*tri);
      int cps = CrossProductSign(p[0], p[1], p[2]);
      if (cps == 0) continue; // skip any empty triangles
      if (cps < 0) // ccw
        std::reverse(p.begin(), p.end());
      res.push_back(p);
    }

    CleanUp();
    triResult = TriangulateResult::success;
    return res;
  }

  static double DistSqr(const Point64& pt1, const Point64& pt2)
  {
    return Sqr(pt1.x - pt2.x) + Sqr(pt1.y - pt2.y);
  }

  void Delaunay::AddPath(const Path64& path)
  {
    size_t len = path.size(), i0 = 0, iPrev, iNext;
    // find the first locMin for the current path
    if (!FindLocMinIdx(path, len, i0)) return;
    iPrev = Prev(i0, len);
    while (path[iPrev] == path[i0]) iPrev = Prev(iPrev, len);
    iNext = Next(i0, len);

    // it is possible for a locMin here to simply be a
    // collinear spike that should be ignored, so ...
    size_t i = i0;
    while (CrossProductSign(path[iPrev], path[i], path[iNext]) == 0)
    {
      FindLocMinIdx(path, len, i);
      if (i == i0) return; // this is an entirely collinear path
      iPrev = Prev(i, len);
      while (path[iPrev] == path[i]) iPrev = Prev(iPrev, len);
      iNext = Next(i, len);
    }

    size_t vert_cnt = allVertices.size();

    // we are now at the first legitimate locMin
    Vertex2* v0 = allVertices.emplace_back(new Vertex2(path[i]));

    if (LeftTurning(path[iPrev], path[i], path[iNext]))
      v0->innerLM = true;
    Vertex2* vPrev = v0;
    i = iNext;

    for (;;)
    {
      // vPrev is a locMin here
      locMinStack.push(vPrev);
      // ? update lowermostVertex ...
      if (!lowermostVertex ||
        vPrev->pt.y > lowermostVertex->pt.y ||
        (vPrev->pt.y == lowermostVertex->pt.y &&
        vPrev->pt.x < lowermostVertex->pt.x)) 
          lowermostVertex = vPrev;

      iNext = Next(i, len);
      if (CrossProductSign(vPrev->pt, path[i], path[iNext]) == 0)
      {
        i = iNext;
        continue;
      }

      // ascend up next bound to LocMax
      while (path[i].y <= vPrev->pt.y)
      {
        Vertex2* v = allVertices.emplace_back(new Vertex2(path[i]));
        CreateEdge(vPrev, v, EdgeKind::ascend);
        vPrev = v;
        i = iNext;
        iNext = Next(i, len);

        while (CrossProductSign(vPrev->pt, path[i], path[iNext]) == 0)
        {
          i = iNext;
          iNext = Next(i, len);
        }
      }

      // Now at a locMax, so descend to next locMin
      Vertex2* vPrevPrev = vPrev;
      while (i != i0 && path[i].y >= vPrev->pt.y)
      {
        Vertex2* v = allVertices.emplace_back(new Vertex2(path[i]));
        CreateEdge(v, vPrev, EdgeKind::descend);
        vPrevPrev = vPrev;
        vPrev = v;
        i = iNext;
        iNext = Next(i, len);

        while (CrossProductSign(vPrev->pt, path[i], path[iNext]) == 0)
        {
          i = iNext;
          iNext = Next(i, len);
        }
      }

      // now at the next locMin
      if (i == i0) break; // break for(;;) loop
      if (LeftTurning(vPrevPrev->pt, vPrev->pt, path[i]))
        vPrev->innerLM = true;
    }
    CreateEdge(v0, vPrev, EdgeKind::descend);

    // finally, ignore this path if is not a polygon or too small
    len = allVertices.size() - vert_cnt;
    i = vert_cnt;
    if (len < 3 || (len == 3 &&      // or just a very tiny triangle
      ((DistSqr(allVertices[i]->pt, allVertices[i + 1]->pt) <= 1) ||
        (DistSqr(allVertices[i + 1]->pt, allVertices[i + 2]->pt) <= 1) ||
        (DistSqr(allVertices[i + 2]->pt, allVertices[i]->pt) <= 1))))
    {
      for (size_t j = vert_cnt; j < allVertices.size(); ++j)
        allVertices[j]->edges.clear(); // flag to ignore
    }
  }

  bool Delaunay::AddPaths(const Paths64& paths)
  {
    const auto total_vertex_count =
      std::accumulate(paths.begin(), paths.end(), size_t(0),
        [](const auto& a, const Path64& path)
        {return a + path.size(); });
    if (total_vertex_count == 0) return false;
    allVertices.reserve(allVertices.capacity() + total_vertex_count);
    allEdges.reserve(allEdges.capacity() + total_vertex_count);

    for (const Path64& path : paths)
      AddPath(path);
    return (allVertices.size() > 2);
  }

  TriangulateResult Triangulate(const Paths64& pp, Paths64& solution, bool useDelaunay)
  {
    TriangulateResult result;
    Delaunay d(useDelaunay);
    solution = d.Execute(pp, result);
    return result;
  }

  TriangulateResult Triangulate(const PathsD& pp, int decPlaces, PathsD& solution, bool useDelaunay)
  {
    int ec = 0;
    double scale;
    TriangulateResult result;
    if (decPlaces <= 0) scale = 1;
    else if (decPlaces > 8) scale = std::pow(10, 8);
    else scale = std::pow(10, decPlaces);
    Paths64 pp64 = ScalePaths<int64_t, double>(pp, scale, ec);

    Delaunay d(useDelaunay);
    Paths64 sol64 = d.Execute(pp64, result);
    solution = ScalePaths<double, int64_t>(sol64, 1 / scale, ec);
    return result;
  }

} // Clipper2Lib namespace

// --- src/core/tracer.cpp ---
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

double path_perimeter_mm(const eatstrace_clipper2::Path64& p) {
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

SubPath fit_closed_contour_to_cubics(const eatstrace_clipper2::Path64& path,
                                          double pixel_mm,
                                          bool preserve_corners,
                                          double corner_angle_deg,
                                          double bezier_error_mm) {
    SubPath sp;
    sp.closed = true;

    // Very light de-jitter simplification before corner detection & Schneider fitting
    const double dejitter_eps = std::max(0.015, pixel_mm * 0.30) * kTraceClipperScale;
    eatstrace_clipper2::Path64 clean = eatstrace_clipper2::SimplifyPath(path, dejitter_eps, true);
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

VectorPath paths64_to_vector_path(const eatstrace_clipper2::Paths64& paths,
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

    auto loops_to_clipper = [&](const std::vector<std::vector<GridPt>>& loops) -> eatstrace_clipper2::Paths64 {
        eatstrace_clipper2::Paths64 out;
        out.reserve(loops.size());
        for (const auto& loop : loops) {
            eatstrace_clipper2::Path64 p;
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
        eatstrace_clipper2::Paths64 paths;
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

        eatstrace_clipper2::Paths64 raw_paths = loops_to_clipper(loops);
        if (raw_paths.empty()) continue;

        eatstrace_clipper2::Paths64 clean = eatstrace_clipper2::Union(raw_paths, eatstrace_clipper2::FillRule::EvenOdd);
        if (clean.empty()) continue;

        // Filter speckles and simplify when in StraightLines mode
        // (CubicBezier mode retains higher-resolution vertices for Schneider fitting).
        eatstrace_clipper2::Paths64 final_paths;
        double max_outer_area_mm2 = 0.0;
        for (const auto& path : clean) {
            const double signed_a = eatstrace_clipper2::Area(path);
            const double area_s = std::abs(signed_a);
            if (area_s < min_area_scaled) {
                result.dropped_speckles++;
                continue;
            }
            eatstrace_clipper2::Path64 working = (opts.curve_mode == CurveMode::StraightLines)
                ? eatstrace_clipper2::SimplifyPath(path, simplify_eps, true)
                : path;
            if (working.size() < 3) continue;

            const double a_mm2 = std::abs(eatstrace_clipper2::Area(working)) / (kTraceClipperScale * kTraceClipperScale);
            if (a_mm2 < min_area_mm2) {
                result.dropped_speckles++;
                continue;
            }
            if (eatstrace_clipper2::Area(working) > 0.0) {
                max_outer_area_mm2 = std::max(max_outer_area_mm2, a_mm2);
            }
            final_paths.push_back(std::move(working));
        }

        // Configurable satellite pruning (much gentler than legacy 3.5 mm^2 so eyes/highlights survive)
        if (opts.satellite_min_mm2 > 1e-4 && max_outer_area_mm2 >= 35.0 && final_paths.size() > 1) {
            const double sat_min = std::max(opts.satellite_min_mm2, min_area_mm2);
            eatstrace_clipper2::Paths64 pruned;
            pruned.reserve(final_paths.size());
            for (auto& p : final_paths) {
                const double signed_a = eatstrace_clipper2::Area(p);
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
            total_area += std::abs(eatstrace_clipper2::Area(p)) / (kTraceClipperScale * kTraceClipperScale);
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
        eatstrace_clipper2::Paths64 all_combined;
        for (const auto& lyr : raw_layers) {
            all_combined.insert(all_combined.end(), lyr.paths.begin(), lyr.paths.end());
        }
        const eatstrace_clipper2::Paths64 total_silhouette =
            eatstrace_clipper2::Union(all_combined, eatstrace_clipper2::FillRule::NonZero);

        if (!total_silhouette.empty()) {
            const double trap_s = std::clamp(opts.seam_trap_mm, 0.0, 1.0) * kTraceClipperScale;
            for (size_t i = 0; i + 1 < raw_layers.size(); ++i) {
                eatstrace_clipper2::Paths64 expanded = eatstrace_clipper2::InflatePaths(
                    raw_layers[i].paths, trap_s,
                    eatstrace_clipper2::JoinType::Round, eatstrace_clipper2::EndType::Polygon, 2.0, 25.0);
                if (!expanded.empty()) {
                    eatstrace_clipper2::Paths64 clipped = eatstrace_clipper2::Intersect(
                        expanded, total_silhouette, eatstrace_clipper2::FillRule::NonZero);
                    if (!clipped.empty()) {
                        raw_layers[i].paths = std::move(clipped);
                    }
                }
            }
        }
    }

    // 8c. Optional overlap subtraction with tuck compensation (for embroidery)
    if (opts.subtract_overlaps && raw_layers.size() > 1) {
        eatstrace_clipper2::Paths64 upper_union;
        const double inset_scaled = -std::clamp(opts.overlap_comp_mm, 0.0, 1.0) * kTraceClipperScale;
        for (int i = static_cast<int>(raw_layers.size()) - 1; i >= 0; --i) {
            if (!upper_union.empty()) {
                eatstrace_clipper2::Paths64 cut_mask = (inset_scaled < -1.0)
                    ? eatstrace_clipper2::InflatePaths(upper_union, inset_scaled,
                                                eatstrace_clipper2::JoinType::Round,
                                                eatstrace_clipper2::EndType::Polygon, 2.0, 25.0)
                    : upper_union;
                if (!cut_mask.empty()) {
                    eatstrace_clipper2::Paths64 diff = eatstrace_clipper2::Difference(
                        raw_layers[static_cast<size_t>(i)].paths, cut_mask, eatstrace_clipper2::FillRule::EvenOdd);
                    eatstrace_clipper2::Paths64 filtered_p;
                    for (const auto& p : diff) {
                        if (std::abs(eatstrace_clipper2::Area(p)) >= min_area_scaled) {
                            filtered_p.push_back(p);
                        }
                    }
                    if (!filtered_p.empty()) {
                        raw_layers[static_cast<size_t>(i)].paths = std::move(filtered_p);
                    }
                }
            }
            eatstrace_clipper2::Paths64 next_union = upper_union;
            const auto& cur_paths = raw_layers[static_cast<size_t>(i)].paths;
            next_union.insert(next_union.end(), cur_paths.begin(), cur_paths.end());
            upper_union = eatstrace_clipper2::Union(next_union, eatstrace_clipper2::FillRule::NonZero);
        }
    }

    // 8d. Optional opaque backing silhouette behind all layers (eliminates inter-facet white gaps)
    if (opts.backing_silhouette && !opts.subtract_overlaps && raw_layers.size() > 1) {
        std::vector<uint8_t> sil_mask = fg_mask;
        morph_close_mask(sil_mask, w, h, 1, nullptr);
        auto sil_loops = extract_marching_squares_loops(sil_mask, w, h);
        eatstrace_clipper2::Paths64 sil_raw = loops_to_clipper(sil_loops);
        if (!sil_raw.empty()) {
            eatstrace_clipper2::Paths64 sil_clean = eatstrace_clipper2::Union(sil_raw, eatstrace_clipper2::FillRule::EvenOdd);
            eatstrace_clipper2::Paths64 sil_outer;
            double sil_area = 0.0;
            double sil_perim = 0.0;
            for (const auto& p : sil_clean) {
                const double signed_a = eatstrace_clipper2::Area(p);
                if (std::abs(signed_a) < min_area_scaled) continue; // Keep outer shells & real cutouts, drop micro-pinholes
                eatstrace_clipper2::Path64 working = (opts.curve_mode == CurveMode::StraightLines)
                    ? eatstrace_clipper2::SimplifyPath(p, simplify_eps, true)
                    : p;
                if (working.size() < 3) continue;
                sil_area += std::abs(eatstrace_clipper2::Area(working)) / (kTraceClipperScale * kTraceClipperScale);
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
