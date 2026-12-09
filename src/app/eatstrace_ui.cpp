#include "eatstrace_ui.hpp"
#include "terminus_aa_font.hpp"

#define CLAY_IMPLEMENTATION
#include "clay.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#if defined(__EMSCRIPTEN__)
#include <GL/gl.h>
#else
#if defined(_WIN32)
#include <GL/gl.h>
#elif defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif
#endif

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

namespace eatstrace_app {

namespace {

// Dark studio palette (0..255 Clay colors)
constexpr Clay_Color kColBg        = { 18,  20,  26, 255 };
constexpr Clay_Color kColTopbar    = { 24,  27,  36, 255 };
constexpr Clay_Color kColPanel     = { 28,  32,  42, 255 };
constexpr Clay_Color kColCard      = { 36,  41,  54, 255 };
constexpr Clay_Color kColCardHover = { 48,  55,  72, 255 };
constexpr Clay_Color kColBorder    = { 54,  62,  82, 255 };
constexpr Clay_Color kColAccent    = { 86, 156, 246, 255 };
constexpr Clay_Color kColAccentHi  = {112, 176, 255, 255 };
constexpr Clay_Color kColAccentBg  = { 38,  66, 108, 255 };
constexpr Clay_Color kColGreen     = { 72, 186, 128, 255 };
constexpr Clay_Color kColText      = {232, 236, 244, 255 };
constexpr Clay_Color kColMuted     = {146, 156, 176, 255 };
constexpr Clay_Color kColTrack     = { 20,  23,  30, 255 };

constexpr int kCanvasCustomTag = 1;
constexpr int kSwatchBaseTag   = 1000;

Clay_Dimensions measure_text_terminus(Clay_StringSlice text, Clay_TextElementConfig* cfg, void* /*userData*/) {
    const float scale = (cfg && cfg->fontSize > 0) ? (static_cast<float>(cfg->fontSize) / 16.0f) : 1.0f;
    const float spacing = (cfg ? static_cast<float>(cfg->letterSpacing) : 0.0f);
    const float adv = static_cast<float>(font::kAdvanceX) * scale;
    const float w = text.length > 0
        ? (static_cast<float>(text.length) * (adv + spacing) - spacing)
        : 0.0f;
    return { w, static_cast<float>(font::kGlyphH) * scale };
}

void clay_error_handler(Clay_ErrorData err) {
    std::fprintf(stderr, "[Clay] %.*s\n", err.errorText.length, err.errorText.chars);
}

// Batched 2D vertex buffer to avoid per-vertex WASM->JS overhead in WebGL.
struct UIVertex {
    float x, y;
    float u, v;
    uint8_t r, g, b, a;
};

struct UIBatch {
    std::vector<UIVertex> verts;

    void clear() { verts.clear(); }

    void push_tri(float x0, float y0, float x1, float y1, float x2, float y2, Clay_Color c) {
        const uint8_t r = static_cast<uint8_t>(c.r);
        const uint8_t g = static_cast<uint8_t>(c.g);
        const uint8_t b = static_cast<uint8_t>(c.b);
        const uint8_t a = static_cast<uint8_t>(c.a);
        verts.push_back({ x0, y0, 0.0f, 0.0f, r, g, b, a });
        verts.push_back({ x1, y1, 0.0f, 0.0f, r, g, b, a });
        verts.push_back({ x2, y2, 0.0f, 0.0f, r, g, b, a });
    }

    void push_quad(float x, float y, float w, float h, Clay_Color c,
                   float u0 = 0.0f, float v0 = 0.0f, float u1 = 0.0f, float v1 = 0.0f) {
        if (w <= 0.0f || h <= 0.0f || c.a <= 0.0f) return;
        const uint8_t r = static_cast<uint8_t>(c.r);
        const uint8_t g = static_cast<uint8_t>(c.g);
        const uint8_t b = static_cast<uint8_t>(c.b);
        const uint8_t a = static_cast<uint8_t>(c.a);
        const float x1 = x + w;
        const float y1 = y + h;
        verts.push_back({ x,  y,  u0, v0, r, g, b, a });
        verts.push_back({ x1, y,  u1, v0, r, g, b, a });
        verts.push_back({ x1, y1, u1, v1, r, g, b, a });
        verts.push_back({ x,  y,  u0, v0, r, g, b, a });
        verts.push_back({ x1, y1, u1, v1, r, g, b, a });
        verts.push_back({ x,  y1, u0, v1, r, g, b, a });
    }

    void push_rounded_rect(float x, float y, float w, float h, float rad, Clay_Color c) {
        if (w <= 0.0f || h <= 0.0f || c.a <= 0.0f) return;
        rad = std::min(rad, std::min(w * 0.5f, h * 0.5f));
        if (rad < 1.0f) {
            push_quad(x, y, w, h, c);
            return;
        }
        constexpr int kSegs = 4;
        constexpr float kHalfPi = 1.57079632679f;
        float ring_x[4 * (kSegs + 1)];
        float ring_y[4 * (kSegs + 1)];
        int count = 0;
        for (int i = 0; i <= kSegs; ++i) {
            const float a = -kHalfPi + (static_cast<float>(i) / kSegs) * kHalfPi;
            ring_x[count] = x + w - rad + std::cos(a) * rad;
            ring_y[count] = y + rad + std::sin(a) * rad;
            ++count;
        }
        for (int i = 0; i <= kSegs; ++i) {
            const float a = (static_cast<float>(i) / kSegs) * kHalfPi;
            ring_x[count] = x + w - rad + std::cos(a) * rad;
            ring_y[count] = y + h - rad + std::sin(a) * rad;
            ++count;
        }
        for (int i = 0; i <= kSegs; ++i) {
            const float a = kHalfPi + (static_cast<float>(i) / kSegs) * kHalfPi;
            ring_x[count] = x + rad + std::cos(a) * rad;
            ring_y[count] = y + h - rad + std::sin(a) * rad;
            ++count;
        }
        for (int i = 0; i <= kSegs; ++i) {
            const float a = 2.0f * kHalfPi + (static_cast<float>(i) / kSegs) * kHalfPi;
            ring_x[count] = x + rad + std::cos(a) * rad;
            ring_y[count] = y + rad + std::sin(a) * rad;
            ++count;
        }
        const float cx = x + w * 0.5f;
        const float cy = y + h * 0.5f;
        for (int i = 0; i < count; ++i) {
            const int next = (i + 1) % count;
            push_tri(cx, cy, ring_x[i], ring_y[i], ring_x[next], ring_y[next], c);
        }
    }

    void push_border(float x, float y, float w, float h, float bw, Clay_Color c) {
        if (bw <= 0.0f || c.a <= 0.0f) return;
        push_quad(x, y, w, bw, c);
        push_quad(x, y + h - bw, w, bw, c);
        push_quad(x, y, bw, h, c);
        push_quad(x + w - bw, y, bw, h, c);
    }

    void push_text_atlas(const char* chars, int len, float x, float y, float font_size, float spacing, Clay_Color c) {
        if (!chars || len <= 0 || c.a <= 0.0f) return;
        const float scale = (font_size > 0.0f) ? (font_size / 16.0f) : 1.0f;
        const float gw = static_cast<float>(font::kGlyphW) * scale;
        const float gh = static_cast<float>(font::kGlyphH) * scale;
        const float adv = static_cast<float>(font::kAdvanceX) * scale;
        const float inv_w = 1.0f / static_cast<float>(font::kAtlasW);
        const float inv_h = 1.0f / static_cast<float>(font::kAtlasH);
        float cursor_x = std::floor(x);
        const float base_y = std::floor(y);
        for (int i = 0; i < len; ++i) {
            const int ch = static_cast<int>(static_cast<uint8_t>(chars[i]));
            if (ch > font::kFirstChar && ch <= font::kLastChar) {
                const int idx = ch - font::kFirstChar;
                const int col = idx % font::kCols;
                const int row = idx / font::kCols;
                const float u0 = static_cast<float>(col * font::kCellW + font::kPad) * inv_w;
                const float v0 = static_cast<float>(row * font::kCellH + font::kPad) * inv_h;
                const float u1 = static_cast<float>(col * font::kCellW + font::kPad + font::kGlyphW) * inv_w;
                const float v1 = static_cast<float>(row * font::kCellH + font::kPad + font::kGlyphH) * inv_h;
                push_quad(std::floor(cursor_x), base_y, gw, gh, c, u0, v0, u1, v1);
            }
            cursor_x += adv + spacing;
        }
    }

    void flush(uint32_t texture_id = 0) {
        if (verts.empty()) return;
        if (texture_id != 0) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texture_id);
            glEnableClientState(GL_TEXTURE_COORD_ARRAY);
            glTexCoordPointer(2, GL_FLOAT, sizeof(UIVertex), &verts[0].u);
        } else {
            glDisable(GL_TEXTURE_2D);
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        }
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);
        glVertexPointer(2, GL_FLOAT, sizeof(UIVertex), &verts[0].x);
        glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(UIVertex), &verts[0].r);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size()));
        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_COLOR_ARRAY);
        if (texture_id != 0) {
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);
            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
        }
        verts.clear();
    }
};

UIBatch g_solid_batch;
UIBatch g_text_batch;

inline bool pt_in_box(float px, float py, Clay_BoundingBox b) {
    return px >= b.x && px <= b.x + b.width && py >= b.y && py <= b.y + b.height;
}

inline Clay_String make_clay_str(std::vector<std::string>& pool, std::string s) {
    pool.push_back(std::move(s));
    const std::string& ref = pool.back();
    return Clay_String{ false, static_cast<int32_t>(ref.size()), ref.c_str() };
}

} // namespace

EatsTraceUI::EatsTraceUI() {
    const uint32_t mem_size = Clay_MinMemorySize();
    clay_memory_.resize(mem_size);
    Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(mem_size, clay_memory_.data());
    Clay_Initialize(arena, Clay_Dimensions{ 1280.0f, 800.0f }, Clay_ErrorHandler{ clay_error_handler, nullptr });
    Clay_SetMeasureTextFunction(measure_text_terminus, nullptr);
    clay_initialized_ = true;
}

EatsTraceUI::~EatsTraceUI() {
    shutdown_gl();
}

void EatsTraceUI::init_gl() {
    if (gl_initialized_) return;
    glGenTextures(1, &raster_tex_);
    glBindTexture(GL_TEXTURE_2D, raster_tex_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Unpack pre-baked 4-bit anti-aliased Terminus font atlas (160x120) into RGBA texture
    constexpr int kAtlasW = font::kAtlasW;
    constexpr int kAtlasH = font::kAtlasH;
    constexpr int kPixels = kAtlasW * kAtlasH;
    std::vector<uint8_t> atlas(static_cast<size_t>(kPixels) * 4, 255);
    for (int i = 0; i < kPixels; i += 2) {
        const uint8_t packed = font::kTerminusAtlas4Bit[i / 2];
        const uint8_t a0 = static_cast<uint8_t>((packed & 0x0Fu) * 17u);
        const uint8_t a1 = static_cast<uint8_t>((packed >> 4) * 17u);
        atlas[static_cast<size_t>(i) * 4 + 3] = a0;
        atlas[static_cast<size_t>(i + 1) * 4 + 3] = a1;
    }
    glGenTextures(1, &font_tex_);
    glBindTexture(GL_TEXTURE_2D, font_tex_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kAtlasW, kAtlasH, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas.data());

    // Build 2x2 repeating checkerboard texture once (1 quad instead of 3,000 quads/frame)
    const uint8_t checker_px[16] = {
        28, 32, 41, 255,   37, 42, 54, 255,
        37, 42, 54, 255,   28, 32, 41, 255
    };
    glGenTextures(1, &checker_tex_);
    glBindTexture(GL_TEXTURE_2D, checker_tex_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, checker_px);

    glBindTexture(GL_TEXTURE_2D, 0);
    gl_initialized_ = true;
}

void EatsTraceUI::shutdown_gl() {
    if (gl_initialized_) {
        if (raster_tex_ != 0)  { glDeleteTextures(1, &raster_tex_);  raster_tex_ = 0; }
        if (font_tex_ != 0)    { glDeleteTextures(1, &font_tex_);    font_tex_ = 0; }
        if (checker_tex_ != 0) { glDeleteTextures(1, &checker_tex_); checker_tex_ = 0; }
    }
    gl_initialized_ = false;
}

bool EatsTraceUI::poll_action(UIAction& out) {
    if (actions_.empty()) return false;
    out = actions_.front();
    actions_.pop();
    return true;
}

void EatsTraceUI::upload_raster_texture(AppState& state) {
    if (!gl_initialized_ || !state.texture_dirty || state.rgba.empty() || state.image_w <= 0 || state.image_h <= 0) {
        return;
    }
    glBindTexture(GL_TEXTURE_2D, raster_tex_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, state.image_w, state.image_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, state.rgba.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    raster_tex_w_ = state.image_w;
    raster_tex_h_ = state.image_h;
    state.texture_dirty = false;
}

void EatsTraceUI::render_vector_layers(const AppState& state, float dst_x, float dst_y, float dst_w, float dst_h) {
    if (!state.result.ok || state.flat_layers.empty()) return;
    const float tw = static_cast<float>(std::max(1e-3, state.result.traced_width_mm));
    const float th = static_cast<float>(std::max(1e-3, state.result.traced_height_mm));
    const float sx = dst_w / tw;
    const float sy = dst_h / th;

    glPushMatrix();
    glTranslatef(dst_x, dst_y, 0.0f);
    glScalef(sx, sy, 1.0f);

    // Exact SVG fill-rule="evenodd" rendering via OpenGL stencil buffer:
    // For each layer: invert stencil bit for every subpath triangle fan, then fill bounding quad where stencil != 0.
    for (const auto& layer : state.flat_layers) {
        if (layer.subpaths.empty()) continue;

        if (!state.show_wireframe) {
            glEnable(GL_STENCIL_TEST);
            glClear(GL_STENCIL_BUFFER_BIT);

            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilOp(GL_KEEP, GL_KEEP, GL_INVERT);

            glEnableClientState(GL_VERTEX_ARRAY);
            for (const auto& sp : layer.subpaths) {
                const size_t n = sp.xy.size() / 2;
                if (n < 3) continue;
                glVertexPointer(2, GL_FLOAT, 0, sp.xy.data());
                glDrawArrays(GL_TRIANGLE_FAN, 0, static_cast<GLsizei>(n));
            }
            glDisableClientState(GL_VERTEX_ARRAY);

            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glStencilFunc(GL_NOTEQUAL, 0, 0xFF);
            glStencilOp(GL_ZERO, GL_ZERO, GL_ZERO);

            const float q[8] = {
                layer.min_x - 1.0f, layer.min_y - 1.0f,
                layer.max_x + 1.0f, layer.min_y - 1.0f,
                layer.max_x + 1.0f, layer.max_y + 1.0f,
                layer.min_x - 1.0f, layer.max_y + 1.0f
            };
            glColor4f(layer.color.r, layer.color.g, layer.color.b, layer.color.a);
            glEnableClientState(GL_VERTEX_ARRAY);
            glVertexPointer(2, GL_FLOAT, 0, q);
            glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
            glDisableClientState(GL_VERTEX_ARRAY);

            glDisable(GL_STENCIL_TEST);
        } else {
            glColor4f(layer.color.r, layer.color.g, layer.color.b, 1.0f);
            glLineWidth(1.5f);
            glEnableClientState(GL_VERTEX_ARRAY);
            for (const auto& sp : layer.subpaths) {
                const size_t n = sp.xy.size() / 2;
                if (n < 2) continue;
                glVertexPointer(2, GL_FLOAT, 0, sp.xy.data());
                glDrawArrays(GL_LINE_LOOP, 0, static_cast<GLsizei>(n));
            }
            glDisableClientState(GL_VERTEX_ARRAY);
        }
    }

    glPopMatrix();
}

void EatsTraceUI::render_canvas_viewport(AppState& state, float vx, float vy, float vw, float vh, float fb_h) {
    if (vw <= 4.0f || vh <= 4.0f) return;

    auto set_scissor = [&](float x, float y, float w, float h) {
        const int sx = std::max(0, static_cast<int>(std::floor(x)));
        const int sy = std::max(0, static_cast<int>(std::floor(fb_h - (y + h))));
        const int sw = std::max(0, static_cast<int>(std::ceil(w)));
        const int sh = std::max(0, static_cast<int>(std::ceil(h)));
        glScissor(sx, sy, sw, sh);
    };

    glEnable(GL_SCISSOR_TEST);
    set_scissor(vx, vy, vw, vh);

    // Single-quad repeating checkerboard background (1 draw call instead of 3,000)
    UIBatch bg_batch;
    bg_batch.push_quad(vx, vy, vw, vh, { 255, 255, 255, 255 }, 0.0f, 0.0f, vw / 32.0f, vh / 32.0f);
    bg_batch.flush(checker_tex_);

    // Compute fitted image rectangle
    const float src_w = static_cast<float>(std::max(1, state.image_w));
    const float src_h = static_cast<float>(std::max(1, state.image_h));
    const float pad = 44.0f;
    const float avail_w = std::max(32.0f, vw - pad * 2.0f);
    const float avail_h = std::max(32.0f, vh - pad * 2.0f);
    const float base_scale = std::min(avail_w / src_w, avail_h / src_h);
    const float draw_w = src_w * base_scale * state.zoom;
    const float draw_h = src_h * base_scale * state.zoom;
    const float draw_x = vx + (vw - draw_w) * 0.5f + state.pan_x;
    const float draw_y = vy + (vh - draw_h) * 0.5f + state.pan_y;

    auto draw_raster = [&]() {
        if (raster_tex_ == 0 || raster_tex_w_ <= 0) return;
        UIBatch rb;
        rb.push_quad(draw_x, draw_y, draw_w, draw_h, { 255, 255, 255, 255 }, 0.0f, 0.0f, 1.0f, 1.0f);
        rb.flush(raster_tex_);
    };

    // Subtle artboard border
    {
        UIBatch border_b;
        border_b.push_border(draw_x - 1.0f, draw_y - 1.0f, draw_w + 2.0f, draw_h + 2.0f, 1.0f, { 74, 84, 110, 180 });
        border_b.flush();
    }

    if (state.view_mode == ViewMode::Raster) {
        draw_raster();
    } else if (state.view_mode == ViewMode::Vector) {
        render_vector_layers(state, draw_x, draw_y, draw_w, draw_h);
    } else {
        // Split-wipe: left = Raster, right = Vector
        const float split_x = vx + vw * std::clamp(state.split_ratio, 0.05f, 0.95f);

        set_scissor(vx, vy, std::max(0.0f, split_x - vx), vh);
        draw_raster();

        set_scissor(split_x, vy, std::max(0.0f, (vx + vw) - split_x), vh);
        render_vector_layers(state, draw_x, draw_y, draw_w, draw_h);

        // Split divider line, handle, and corner labels (batched)
        set_scissor(vx, vy, vw, vh);
        UIBatch ov_solid;
        UIBatch ov_text;
        ov_solid.push_quad(split_x - 1.0f, vy, 2.0f, vh, kColAccent);
        ov_solid.push_rounded_rect(split_x - 14.0f, vy + vh * 0.5f - 18.0f, 28.0f, 36.0f, 6.0f, kColAccent);
        ov_text.push_text_atlas("<>", 2, split_x - 8.0f, vy + vh * 0.5f - 8.0f, 16.0f, 0.0f, { 16, 20, 28, 255 });

        ov_solid.push_rounded_rect(vx + 12.0f, vy + vh - 34.0f, 76.0f, 22.0f, 4.0f, { 18, 20, 26, 200 });
        ov_text.push_text_atlas("RASTER", 6, vx + 24.0f, vy + vh - 30.0f, 14.0f, 0.0f, kColMuted);

        ov_solid.push_rounded_rect(vx + vw - 88.0f, vy + vh - 34.0f, 76.0f, 22.0f, 4.0f, { 18, 20, 26, 200 });
        ov_text.push_text_atlas("VECTOR", 6, vx + vw - 76.0f, vy + vh - 30.0f, 14.0f, 0.0f, kColAccentHi);

        ov_solid.flush();
        ov_text.flush(font_tex_);
    }

    // Bottom hint + toast overlay (batched)
    {
        UIBatch ov_solid;
        UIBatch ov_text;
        if (vw >= 460.0f) {
            const char* hint = "DROP PNG/JPG ANYWHERE  |  WHEEL: ZOOM  |  DRAG: PAN / SPLIT";
            const int hint_len = static_cast<int>(std::strlen(hint));
            const float hint_w = static_cast<float>(hint_len) * 7.0f;
            ov_text.push_text_atlas(hint, hint_len, vx + (vw - hint_w) * 0.5f, vy + vh - 22.0f, 14.0f, 0.0f, { 130, 140, 162, 210 });
        }

        if (state.toast_timer > 0.0 && !state.toast_msg.empty()) {
            const float tw = static_cast<float>(state.toast_msg.size()) * 8.0f + 28.0f;
            const float tx = vx + (vw - tw) * 0.5f;
            const float ty = vy + 52.0f;
            ov_solid.push_rounded_rect(tx, ty, tw, 30.0f, 6.0f, { 26, 36, 52, 235 });
            ov_solid.push_border(tx, ty, tw, 30.0f, 1.0f, kColAccent);
            ov_text.push_text_atlas(state.toast_msg.c_str(), static_cast<int>(state.toast_msg.size()), tx + 14.0f, ty + 7.0f, 16.0f, 0.0f, kColText);
        }
        ov_solid.flush();
        ov_text.flush(font_tex_);
    }

    glDisable(GL_SCISSOR_TEST);
}

void EatsTraceUI::update_and_render(AppState& state,
                                    float fb_w,
                                    float fb_h,
                                    float mouse_x,
                                    float mouse_y,
                                    bool mouse_down,
                                    bool right_down,
                                    float scroll_y,
                                    float dt) {
    if (!clay_initialized_) return;
    if (!gl_initialized_) init_gl();

    if (state.toast_timer > 0.0) {
        state.toast_timer = std::max(0.0, state.toast_timer - static_cast<double>(dt));
    }

    upload_raster_texture(state);
    if (active_slider_ < 0) {
        state.run_trace_if_dirty();
    }

    const bool just_pressed = mouse_down && !prev_mouse_down_;
    const bool just_released = !mouse_down && prev_mouse_down_;
    const float dx = mouse_x - prev_mouse_x_;
    const float dy = mouse_y - prev_mouse_y_;

    if (just_released) {
        active_slider_ = -1;
        dragging_split_ = false;
        panning_canvas_ = false;
    }
    if (!right_down && prev_right_down_) {
        panning_canvas_ = false;
    }

    // Responsive breakpoint: < 780px switches to stacked mobile layout + tabbed bottom sheet
    const bool is_compact = (fb_w < 780.0f);
    const float btn_h        = is_compact ? 32.0f : 26.0f;
    const float top_btn_h    = is_compact ? 32.0f : 30.0f;
    const float track_h      = is_compact ? 22.0f : 14.0f;
    const float split_grab_r = is_compact ? 28.0f : 18.0f;

    // Canvas pan/zoom/split interaction (using previous frame's Clay canvas bounding box)
    const Clay_BoundingBox canvas_box = { canvas_x_, canvas_y_, canvas_w_, canvas_h_ };
    const bool over_canvas = pt_in_box(mouse_x, mouse_y, canvas_box);

    if (over_canvas && std::abs(scroll_y) > 0.001f) {
        const float factor = (scroll_y > 0.0f) ? 1.15f : (1.0f / 1.15f);
        state.zoom = std::clamp(state.zoom * factor, 0.25f, 16.0f);
    }

    if (just_pressed && over_canvas && active_slider_ < 0) {
        // Avoid grabbing canvas when clicking top-left overlay toolbar
        const bool over_toolbar = (mouse_y < canvas_y_ + (is_compact ? 48.0f : 44.0f) && mouse_x < canvas_x_ + 420.0f);
        if (!over_toolbar) {
            const float split_x = canvas_x_ + canvas_w_ * state.split_ratio;
            if (state.view_mode == ViewMode::Split && std::abs(mouse_x - split_x) < split_grab_r) {
                dragging_split_ = true;
            } else {
                panning_canvas_ = true;
            }
        }
    }
    if (right_down && !prev_right_down_ && over_canvas) {
        panning_canvas_ = true;
    }
    if (dragging_split_ && mouse_down && canvas_w_ > 10.0f) {
        state.split_ratio = std::clamp((mouse_x - canvas_x_) / canvas_w_, 0.05f, 0.95f);
    }
    if (panning_canvas_ && (mouse_down || right_down)) {
        state.pan_x += dx;
        state.pan_y += dy;
    }

    // Prepare Clay frame
    frame_strings_.clear();
    frame_strings_.reserve(96);
    Clay_SetLayoutDimensions(Clay_Dimensions{ fb_w, fb_h });
    Clay_SetPointerState(Clay_Vector2{ mouse_x, mouse_y }, mouse_down);
    const float ui_scroll_y = (!over_canvas) ? (scroll_y * 18.0f) : 0.0f;
    Clay_UpdateScrollContainers(is_compact && active_slider_ < 0 && !dragging_split_,
                                Clay_Vector2{ 0.0f, ui_scroll_y }, dt);

    Clay_BeginLayout();

    auto clicked_id = [&](Clay_ElementId id) -> bool {
        return just_pressed && Clay_PointerOver(id);
    };

    auto slider_row = [&](int slider_idx, const char* label, const std::string& val_text, float norm01, auto on_change) {
        Clay_ElementId track_id = Clay_GetElementIdWithIndex(CLAY_STRING("SliderTrack"), static_cast<uint32_t>(slider_idx));
        const Clay_ElementData ed = Clay_GetElementData(track_id);
        if (just_pressed && ed.found && pt_in_box(mouse_x, mouse_y, ed.boundingBox)) {
            active_slider_ = slider_idx;
        }
        if (active_slider_ == slider_idx && mouse_down && ed.found && ed.boundingBox.width > 1.0f) {
            const float t = std::clamp((mouse_x - ed.boundingBox.x) / ed.boundingBox.width, 0.0f, 1.0f);
            on_change(t);
        }

        CLAY_AUTO_ID({
            .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) }, .childGap = 4, .layoutDirection = CLAY_TOP_TO_BOTTOM }
        }) {
            CLAY_AUTO_ID({
                .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) }, .layoutDirection = CLAY_LEFT_TO_RIGHT }
            }) {
                CLAY_TEXT(make_clay_str(frame_strings_, label), CLAY_TEXT_CONFIG({ .textColor = kColMuted, .fontSize = 15 }));
                CLAY_AUTO_ID({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(1) } } }) {}
                CLAY_TEXT(make_clay_str(frame_strings_, val_text), CLAY_TEXT_CONFIG({ .textColor = kColText, .fontSize = 15 }));
            }
            CLAY(track_id, {
                .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(track_h) }, .padding = { 3, 3, 2, 2 } },
                .backgroundColor = kColTrack,
                .cornerRadius = CLAY_CORNER_RADIUS(4),
                .border = { .color = (active_slider_ == slider_idx) ? kColAccent : kColBorder, .width = { 1, 1, 1, 1, 0 } }
            }) {
                const float fill_pct = std::clamp(norm01, 0.02f, 1.0f);
                CLAY_AUTO_ID({
                    .layout = { .sizing = { CLAY_SIZING_PERCENT(fill_pct), CLAY_SIZING_GROW(0) } },
                    .backgroundColor = (active_slider_ == slider_idx) ? kColAccentHi : kColAccent,
                    .cornerRadius = CLAY_CORNER_RADIUS(3)
                }) {}
            }
        }
    };

    auto toggle_btn = [&](const char* id_str, const std::string& label, bool active, auto on_click) {
        Clay_ElementId eid = Clay_GetElementId(make_clay_str(frame_strings_, id_str));
        const bool hovered = Clay_PointerOver(eid);
        if (clicked_id(eid)) on_click();
        CLAY(eid, {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(btn_h) },
                .padding = { 8, 8, 0, 0 },
                .childAlignment = { .x = CLAY_ALIGN_X_LEFT, .y = CLAY_ALIGN_Y_CENTER }
            },
            .backgroundColor = active ? kColAccentBg : (hovered ? kColCardHover : kColCard),
            .cornerRadius = CLAY_CORNER_RADIUS(5),
            .border = { .color = active ? kColAccent : kColBorder, .width = { 1, 1, 1, 1, 0 } }
        }) {
            CLAY_TEXT(make_clay_str(frame_strings_, label), CLAY_TEXT_CONFIG({
                .textColor = active ? kColText : kColMuted,
                .fontSize = 15
            }));
        }
    };

    auto emit_tab_pill = [&](const char* id_str, const char* label, bool active, auto on_click) {
        Clay_ElementId tid = Clay_GetElementId(make_clay_str(frame_strings_, id_str));
        const bool hov = Clay_PointerOver(tid);
        if (clicked_id(tid)) on_click();
        CLAY(tid, {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(30) },
                .padding = { 4, 4, 0, 0 },
                .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
            },
            .backgroundColor = active ? kColAccentBg : (hov ? kColCardHover : kColTrack),
            .cornerRadius = CLAY_CORNER_RADIUS(4),
            .border = { .color = active ? kColAccent : kColBorder, .width = { 1, 1, 1, 1, 0 } }
        }) {
            CLAY_TEXT(make_clay_str(frame_strings_, label), CLAY_TEXT_CONFIG({
                .textColor = active ? kColText : kColMuted,
                .fontSize = 14
            }));
        }
    };

    // Shared control groups (used by both Desktop Sidebar and Mobile Bottom Sheet)
    auto emit_presets_section = [&]() {
        CLAY_TEXT(CLAY_STRING("STYLE PRESET"), CLAY_TEXT_CONFIG({ .textColor = kColAccent, .fontSize = 15 }));
        auto preset_row = [&](eatstrace::TracePreset p0, const char* n0, eatstrace::TracePreset p1, const char* n1) {
            CLAY_AUTO_ID({
                .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) }, .childGap = 6, .layoutDirection = CLAY_LEFT_TO_RIGHT }
            }) {
                auto pbtn = [&](eatstrace::TracePreset p, const char* name) {
                    Clay_ElementId pid = Clay_GetElementId(make_clay_str(frame_strings_, std::string("Preset_") + name));
                    const bool active = (state.opts.preset == p);
                    const bool hov = Clay_PointerOver(pid);
                    if (clicked_id(pid)) state.apply_preset(p);
                    CLAY(pid, {
                        .layout = {
                            .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(is_compact ? 34.0f : 28.0f) },
                            .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
                        },
                        .backgroundColor = active ? kColAccentBg : (hov ? kColCardHover : kColCard),
                        .cornerRadius = CLAY_CORNER_RADIUS(5),
                        .border = { .color = active ? kColAccent : kColBorder, .width = { 1, 1, 1, 1, 0 } }
                    }) {
                        CLAY_TEXT(make_clay_str(frame_strings_, name), CLAY_TEXT_CONFIG({
                            .textColor = active ? kColText : kColMuted,
                            .fontSize = 15
                        }));
                    }
                };
                pbtn(p0, n0);
                pbtn(p1, n1);
            }
        };
        preset_row(eatstrace::TracePreset::FlatVector,   "FLAT VECTOR", eatstrace::TracePreset::LowPoly,    "LOW-POLY");
        preset_row(eatstrace::TracePreset::BadgeSticker, "BADGE",       eatstrace::TracePreset::Embroidery, "EMBROIDERY");

        // Palette swatches
        CLAY_TEXT(CLAY_STRING("TRACED PALETTE"), CLAY_TEXT_CONFIG({ .textColor = kColAccent, .fontSize = 15 }));
        CLAY_AUTO_ID({
            .layout = {
                .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) },
                .childGap = 4,
                .layoutDirection = CLAY_LEFT_TO_RIGHT
            }
        }) {
            const size_t max_swatches = std::min<size_t>(state.result.layers.size(), 12);
            const float sw_sz = is_compact ? 22.0f : 18.0f;
            for (size_t i = 0; i < max_swatches; ++i) {
                const auto& c = state.result.layers[i].color;
                Clay_Color sw = { c.r * 255.0f, c.g * 255.0f, c.b * 255.0f, 255.0f };
                CLAY_AUTO_ID({
                    .layout = { .sizing = { CLAY_SIZING_FIXED(sw_sz), CLAY_SIZING_FIXED(sw_sz) } },
                    .backgroundColor = sw,
                    .cornerRadius = CLAY_CORNER_RADIUS(3),
                    .border = { .color = kColBorder, .width = { 1, 1, 1, 1, 0 } }
                }) {}
            }
        }
    };

    auto emit_trace_section = [&]() {
        CLAY_TEXT(CLAY_STRING("TRACE SETTINGS"), CLAY_TEXT_CONFIG({ .textColor = kColAccent, .fontSize = 15 }));

        char vbuf[32];
        std::snprintf(vbuf, sizeof(vbuf), "%d", state.opts.max_colors);
        slider_row(0, "COLORS", vbuf, (state.opts.max_colors - 2.0f) / 22.0f, [&](float t) {
            const int v = 2 + static_cast<int>(std::round(t * 22.0f));
            if (v != state.opts.max_colors) { state.opts.max_colors = v; state.trace_dirty = true; }
        });

        std::snprintf(vbuf, sizeof(vbuf), "%d px", state.opts.max_image_dim);
        slider_row(1, "MAX DIM", vbuf, (state.opts.max_image_dim - 256.0f) / 1280.0f, [&](float t) {
            const int v = 256 + static_cast<int>(std::round(t * 10.0f)) * 128;
            if (v != state.opts.max_image_dim) { state.opts.max_image_dim = v; state.trace_dirty = true; }
        });

        std::snprintf(vbuf, sizeof(vbuf), "%.2f", state.opts.bezier_error_mm);
        slider_row(2, "CURVE FIT", vbuf, static_cast<float>((state.opts.bezier_error_mm - 0.05) / 0.55), [&](float t) {
            const double v = 0.05 + static_cast<double>(t) * 0.55;
            if (std::abs(v - state.opts.bezier_error_mm) > 0.008) {
                state.opts.bezier_error_mm = v;
                state.opts.simplify_tolerance_mm = v * 0.8;
                state.trace_dirty = true;
            }
        });

        std::snprintf(vbuf, sizeof(vbuf), "%.0f deg", state.opts.corner_angle_deg);
        slider_row(3, "CORNER ANGLE", vbuf, static_cast<float>((state.opts.corner_angle_deg - 20.0) / 90.0), [&](float t) {
            const double v = std::round(20.0 + static_cast<double>(t) * 90.0);
            if (std::abs(v - state.opts.corner_angle_deg) >= 1.0) { state.opts.corner_angle_deg = v; state.trace_dirty = true; }
        });

        std::snprintf(vbuf, sizeof(vbuf), "%.2f mm", state.opts.seam_trap_mm);
        slider_row(4, "SEAM TRAP", vbuf, static_cast<float>(state.opts.seam_trap_mm / 0.50), [&](float t) {
            const double v = std::round(static_cast<double>(t) * 50.0) / 100.0;
            if (std::abs(v - state.opts.seam_trap_mm) >= 0.009) { state.opts.seam_trap_mm = v; state.trace_dirty = true; }
        });
    };

    auto emit_pipeline_section = [&]() {
        CLAY_TEXT(CLAY_STRING("PIPELINE"), CLAY_TEXT_CONFIG({ .textColor = kColAccent, .fontSize = 15 }));

        const bool is_bezier = (state.opts.curve_mode == eatstrace::CurveMode::CubicBezier);
        toggle_btn("TglCurves", is_bezier ? "CURVES: CUBIC BEZIER" : "CURVES: STRAIGHT POLY", is_bezier, [&]() {
            state.opts.curve_mode = is_bezier ? eatstrace::CurveMode::StraightLines : eatstrace::CurveMode::CubicBezier;
            state.trace_dirty = true;
        });

        const char* flt_label = (state.opts.pre_filter == eatstrace::PreFilterMode::Bilateral) ? "FILTER: OKLAB BILATERAL"
                              : (state.opts.pre_filter == eatstrace::PreFilterMode::Median3x3) ? "FILTER: 3X3 MEDIAN"
                                                                                               : "FILTER: NONE";
        toggle_btn("TglFilter", flt_label, state.opts.pre_filter != eatstrace::PreFilterMode::None, [&]() {
            if (state.opts.pre_filter == eatstrace::PreFilterMode::Bilateral) state.opts.pre_filter = eatstrace::PreFilterMode::Median3x3;
            else if (state.opts.pre_filter == eatstrace::PreFilterMode::Median3x3) state.opts.pre_filter = eatstrace::PreFilterMode::None;
            else state.opts.pre_filter = eatstrace::PreFilterMode::Bilateral;
            state.trace_dirty = true;
        });

        toggle_btn("TglBg", state.opts.remove_background ? "REMOVE BG: ON" : "REMOVE BG: OFF", state.opts.remove_background, [&]() {
            state.opts.remove_background = !state.opts.remove_background;
            state.trace_dirty = true;
        });

        toggle_btn("TglBacking", state.opts.backing_silhouette ? "BACKING LAYER: ON" : "BACKING LAYER: OFF", state.opts.backing_silhouette, [&]() {
            state.opts.backing_silhouette = !state.opts.backing_silhouette;
            state.trace_dirty = true;
        });

        toggle_btn("TglSubtract", state.opts.subtract_overlaps ? "SUBTRACT OVERLAPS: ON" : "SUBTRACT OVERLAPS: OFF", state.opts.subtract_overlaps, [&]() {
            state.opts.subtract_overlaps = !state.opts.subtract_overlaps;
            state.trace_dirty = true;
        });
    };

    auto emit_canvas_viewport = [&]() {
        CLAY(CLAY_ID("CanvasViewport"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) },
                .padding = { is_compact ? uint16_t(8) : uint16_t(12), is_compact ? uint16_t(8) : uint16_t(12), 10, 10 },
                .childGap = is_compact ? uint16_t(4) : uint16_t(6),
                .layoutDirection = CLAY_LEFT_TO_RIGHT
            },
            .custom = { .customData = reinterpret_cast<void*>(static_cast<uintptr_t>(kCanvasCustomTag)) }
        }) {
            auto view_btn = [&](const char* id_str, const char* label, bool active, auto on_click) {
                Clay_ElementId vid = Clay_GetElementId(make_clay_str(frame_strings_, id_str));
                const bool hov = Clay_PointerOver(vid);
                if (clicked_id(vid)) on_click();
                const uint16_t pad_x = is_compact ? 7 : 10;
                CLAY(vid, {
                    .layout = {
                        .sizing = { CLAY_SIZING_FIT(0), CLAY_SIZING_FIXED(btn_h) },
                        .padding = { pad_x, pad_x, 0, 0 },
                        .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
                    },
                    .backgroundColor = active ? kColAccentBg : (hov ? kColCardHover : Clay_Color{ 24, 28, 38, 220 }),
                    .cornerRadius = CLAY_CORNER_RADIUS(4),
                    .border = { .color = active ? kColAccent : kColBorder, .width = { 1, 1, 1, 1, 0 } }
                }) {
                    CLAY_TEXT(make_clay_str(frame_strings_, label), CLAY_TEXT_CONFIG({
                        .textColor = active ? kColText : kColMuted,
                        .fontSize = is_compact ? uint16_t(14) : uint16_t(16)
                    }));
                }
            };

            view_btn("ViewSplit",  "SPLIT",                     state.view_mode == ViewMode::Split,  [&]() { state.view_mode = ViewMode::Split; });
            view_btn("ViewVector", is_compact ? "VEC" : "VECTOR", state.view_mode == ViewMode::Vector, [&]() { state.view_mode = ViewMode::Vector; });
            view_btn("ViewRaster", is_compact ? "RAS" : "RASTER", state.view_mode == ViewMode::Raster, [&]() { state.view_mode = ViewMode::Raster; });
            view_btn("ViewWire",   "WIRE",                      state.show_wireframe,                [&]() { state.show_wireframe = !state.show_wireframe; });
            view_btn("ViewReset",  "100%",                      false,                               [&]() { state.reset_view(); });
        }
    };

    // Root vertical layout: Topbar + Main Workspace
    CLAY(CLAY_ID("Root"), {
        .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) }, .layoutDirection = CLAY_TOP_TO_BOTTOM },
        .backgroundColor = kColBg
    }) {
        // --- Top Bar ---
        CLAY(CLAY_ID("Topbar"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(48) },
                .padding = { is_compact ? uint16_t(8) : uint16_t(14), is_compact ? uint16_t(8) : uint16_t(14), 0, 0 },
                .childGap = is_compact ? uint16_t(6) : uint16_t(10),
                .childAlignment = { .x = CLAY_ALIGN_X_LEFT, .y = CLAY_ALIGN_Y_CENTER },
                .layoutDirection = CLAY_LEFT_TO_RIGHT
            },
            .backgroundColor = kColTopbar,
            .border = { .color = kColBorder, .width = { 0, 0, 0, 1, 0 } }
        }) {
            CLAY_TEXT(CLAY_STRING("EATSTRACE"), CLAY_TEXT_CONFIG({
                .textColor = kColAccentHi,
                .fontSize = is_compact ? uint16_t(16) : uint16_t(18)
            }));

            if (!is_compact) {
                char stats_buf[160];
                std::snprintf(stats_buf, sizeof(stats_buf), "%s  |  %dx%d  |  %zu layers  |  %.1f KB  |  %.0f ms",
                              state.image_name.c_str(),
                              state.image_w, state.image_h,
                              state.result.layers.size(),
                              static_cast<double>(state.svg_text.size()) / 1024.0,
                              state.trace_ms);
                CLAY_TEXT(make_clay_str(frame_strings_, stats_buf), CLAY_TEXT_CONFIG({ .textColor = kColMuted, .fontSize = 16 }));
            }

            CLAY_AUTO_ID({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(1) } } }) {}

            auto top_btn = [&](const char* id_name, const char* txt, bool primary, UIActionKind act) {
                Clay_ElementId bid = Clay_GetElementId(make_clay_str(frame_strings_, id_name));
                const bool hov = Clay_PointerOver(bid);
                if (clicked_id(bid)) actions_.push({ act });
                Clay_Color bg = primary ? (hov ? kColAccentHi : kColAccent) : (hov ? kColCardHover : kColCard);
                Clay_Color fg = primary ? Clay_Color{ 14, 18, 26, 255 } : kColText;
                const uint16_t pad_x = is_compact ? 8 : 12;
                CLAY(bid, {
                    .layout = {
                        .sizing = { CLAY_SIZING_FIT(0), CLAY_SIZING_FIXED(top_btn_h) },
                        .padding = { pad_x, pad_x, 0, 0 },
                        .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
                    },
                    .backgroundColor = bg,
                    .cornerRadius = CLAY_CORNER_RADIUS(5),
                    .border = { .color = primary ? kColAccentHi : kColBorder, .width = { 1, 1, 1, 1, 0 } }
                }) {
                    CLAY_TEXT(make_clay_str(frame_strings_, txt), CLAY_TEXT_CONFIG({
                        .textColor = fg,
                        .fontSize = is_compact ? uint16_t(14) : uint16_t(16)
                    }));
                }
            };

            top_btn("BtnOpen", is_compact ? "OPEN" : "OPEN IMAGE", false, UIActionKind::OpenImage);
            top_btn("BtnCopy", is_compact ? "COPY" : "COPY SVG",   false, UIActionKind::CopySvg);
            top_btn("BtnSave", is_compact ? "SVG"  : "SAVE .SVG",  true,  UIActionKind::SaveSvg);
        }

        // --- Workspace (Desktop: Sidebar + Canvas | Mobile: Canvas + Tabbed Bottom Sheet) ---
        CLAY(CLAY_ID("Workspace"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) },
                .layoutDirection = is_compact ? CLAY_TOP_TO_BOTTOM : CLAY_LEFT_TO_RIGHT
            }
        }) {
            if (!is_compact) {
                // Desktop: Scrollable Left Sidebar
                CLAY(CLAY_ID("Sidebar"), {
                    .layout = {
                        .sizing = { CLAY_SIZING_FIXED(284), CLAY_SIZING_GROW(0) },
                        .padding = { 12, 12, 12, 12 },
                        .childGap = 10,
                        .layoutDirection = CLAY_TOP_TO_BOTTOM
                    },
                    .backgroundColor = kColPanel,
                    .clip = { .vertical = true, .childOffset = Clay_GetScrollOffset() },
                    .border = { .color = kColBorder, .width = { 0, 1, 0, 0, 0 } }
                }) {
                    emit_presets_section();
                    emit_trace_section();
                    emit_pipeline_section();
                }

                emit_canvas_viewport();
            } else {
                // Mobile: Full-Width Canvas on Top
                emit_canvas_viewport();

                // Mobile: Tab Bar + Collapse Toggle
                CLAY(CLAY_ID("MobileTabBar"), {
                    .layout = {
                        .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(38) },
                        .padding = { 6, 6, 4, 4 },
                        .childGap = 4,
                        .childAlignment = { .x = CLAY_ALIGN_X_LEFT, .y = CLAY_ALIGN_Y_CENTER },
                        .layoutDirection = CLAY_LEFT_TO_RIGHT
                    },
                    .backgroundColor = kColTopbar,
                    .border = { .color = kColBorder, .width = { 0, 0, 1, 1, 0 } }
                }) {
                    emit_tab_pill("TabPresets", "PRESETS",
                                  !state.mobile_sheet_collapsed && state.mobile_tab == MobileTab::Presets,
                                  [&]() { state.mobile_tab = MobileTab::Presets; state.mobile_sheet_collapsed = false; });
                    emit_tab_pill("TabTrace", "TRACE",
                                  !state.mobile_sheet_collapsed && state.mobile_tab == MobileTab::Trace,
                                  [&]() { state.mobile_tab = MobileTab::Trace; state.mobile_sheet_collapsed = false; });
                    emit_tab_pill("TabPipe", "PIPELINE",
                                  !state.mobile_sheet_collapsed && state.mobile_tab == MobileTab::Pipeline,
                                  [&]() { state.mobile_tab = MobileTab::Pipeline; state.mobile_sheet_collapsed = false; });

                    Clay_ElementId tgid = CLAY_ID("TabToggle");
                    const bool hov = Clay_PointerOver(tgid);
                    if (clicked_id(tgid)) state.mobile_sheet_collapsed = !state.mobile_sheet_collapsed;
                    CLAY(tgid, {
                        .layout = {
                            .sizing = { CLAY_SIZING_FIXED(34), CLAY_SIZING_FIXED(30) },
                            .childAlignment = { .x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER }
                        },
                        .backgroundColor = hov ? kColCardHover : kColCard,
                        .cornerRadius = CLAY_CORNER_RADIUS(4),
                        .border = { .color = kColBorder, .width = { 1, 1, 1, 1, 0 } }
                    }) {
                        CLAY_TEXT(make_clay_str(frame_strings_, state.mobile_sheet_collapsed ? "^" : "v"),
                                  CLAY_TEXT_CONFIG({ .textColor = kColText, .fontSize = 14 }));
                    }
                }

                // Mobile: Collapsible Scrollable Bottom Sheet
                if (!state.mobile_sheet_collapsed) {
                    CLAY(CLAY_ID("BottomSheet"), {
                        .layout = {
                            .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_PERCENT(0.42f) },
                            .padding = { 10, 10, 10, 10 },
                            .childGap = 8,
                            .layoutDirection = CLAY_TOP_TO_BOTTOM
                        },
                        .backgroundColor = kColPanel,
                        .clip = { .vertical = true, .childOffset = Clay_GetScrollOffset() }
                    }) {
                        switch (state.mobile_tab) {
                            case MobileTab::Presets:  emit_presets_section();  break;
                            case MobileTab::Trace:    emit_trace_section();    break;
                            case MobileTab::Pipeline: emit_pipeline_section(); break;
                        }
                    }
                }
            }
        }
    }

    Clay_RenderCommandArray cmds = Clay_EndLayout(dt);

    // Setup 2D orthographic GL projection (top-left origin)
    glViewport(0, 0, static_cast<GLsizei>(fb_w), static_cast<GLsizei>(fb_h));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, static_cast<double>(fb_w), static_cast<double>(fb_h), 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Execute Clay render commands using batched vertex arrays (minimal GL/WebGL draw calls)
    g_solid_batch.clear();
    g_text_batch.clear();
    auto flush_ui_batches = [&]() {
        g_solid_batch.flush();
        g_text_batch.flush(font_tex_);
    };

    for (int32_t i = 0; i < cmds.length; ++i) {
        const Clay_RenderCommand* cmd = Clay_RenderCommandArray_Get(&cmds, i);
        const Clay_BoundingBox b = cmd->boundingBox;
        switch (cmd->commandType) {
            case CLAY_RENDER_COMMAND_TYPE_RECTANGLE: {
                const auto& r = cmd->renderData.rectangle;
                g_solid_batch.push_rounded_rect(b.x, b.y, b.width, b.height, r.cornerRadius.topLeft, r.backgroundColor);
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_BORDER: {
                const auto& br = cmd->renderData.border;
                const float bw = static_cast<float>(std::max({ br.width.left, br.width.right, br.width.top, br.width.bottom }));
                if (br.width.left > 0 && br.width.right > 0 && br.width.top > 0 && br.width.bottom > 0) {
                    g_solid_batch.push_border(b.x, b.y, b.width, b.height, bw, br.color);
                } else {
                    if (br.width.top > 0)    g_solid_batch.push_quad(b.x, b.y, b.width, static_cast<float>(br.width.top), br.color);
                    if (br.width.bottom > 0) g_solid_batch.push_quad(b.x, b.y + b.height - br.width.bottom, b.width, static_cast<float>(br.width.bottom), br.color);
                    if (br.width.left > 0)   g_solid_batch.push_quad(b.x, b.y, static_cast<float>(br.width.left), b.height, br.color);
                    if (br.width.right > 0)  g_solid_batch.push_quad(b.x + b.width - br.width.right, b.y, static_cast<float>(br.width.right), b.height, br.color);
                }
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_TEXT: {
                const auto& t = cmd->renderData.text;
                g_text_batch.push_text_atlas(t.stringContents.chars,
                                             t.stringContents.length,
                                             b.x, b.y,
                                             static_cast<float>(t.fontSize),
                                             static_cast<float>(t.letterSpacing),
                                             t.textColor);
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_CUSTOM: {
                const uintptr_t tag = reinterpret_cast<uintptr_t>(cmd->renderData.custom.customData);
                if (tag == static_cast<uintptr_t>(kCanvasCustomTag)) {
                    flush_ui_batches();
                    canvas_x_ = b.x;
                    canvas_y_ = b.y;
                    canvas_w_ = b.width;
                    canvas_h_ = b.height;
                    render_canvas_viewport(state, b.x, b.y, b.width, b.height, fb_h);
                }
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_SCISSOR_START: {
                flush_ui_batches();
                glEnable(GL_SCISSOR_TEST);
                const int sx = std::max(0, static_cast<int>(std::floor(b.x)));
                const int sy = std::max(0, static_cast<int>(std::floor(fb_h - (b.y + b.height))));
                const int sw = std::max(0, static_cast<int>(std::ceil(b.width)));
                const int sh = std::max(0, static_cast<int>(std::ceil(b.height)));
                glScissor(sx, sy, sw, sh);
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_SCISSOR_END: {
                flush_ui_batches();
                glDisable(GL_SCISSOR_TEST);
                break;
            }
            default:
                break;
        }
    }
    flush_ui_batches();

    prev_mouse_down_ = mouse_down;
    prev_right_down_ = right_down;
    prev_mouse_x_ = mouse_x;
    prev_mouse_y_ = mouse_y;
}

} // namespace eatstrace_app
