#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "app_state.hpp"
#include "eatstrace_ui.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#include <GLES2/gl2.h>
#else
#if defined(_WIN32)
#include <GL/gl.h>
#elif defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif
#endif

namespace {

eatstrace_app::AppState g_state;
eatstrace_app::EatsTraceUI g_ui;
GLFWwindow* g_window = nullptr;

double g_mouse_x = 0.0;
double g_mouse_y = 0.0;
bool g_left_down = false;
bool g_right_down = false;
float g_scroll_y = 0.0f;
double g_last_time = 0.0;

std::string default_svg_filename(const std::string& img_name) {
    std::filesystem::path p(img_name.empty() ? "traced" : img_name);
    p.replace_extension(".svg");
    return p.filename().string();
}

bool load_image_from_memory(const uint8_t* bytes, int len, const std::string& name) {
    if (!bytes || len <= 0) return false;
    int w = 0, h = 0, comp = 0;
    unsigned char* pixels = stbi_load_from_memory(bytes, len, &w, &h, &comp, 4);
    if (!pixels) {
        g_state.show_toast("FAILED TO DECODE IMAGE", 3.5);
        return false;
    }
    g_state.rgba.assign(pixels, pixels + static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
    stbi_image_free(pixels);
    g_state.image_w = w;
    g_state.image_h = h;
    g_state.image_name = name.empty() ? "dropped_image.png" : name;
    g_state.texture_dirty = true;
    g_state.trace_dirty = true;
    g_state.reset_view();
    g_state.show_toast("LOADED " + g_state.image_name, 2.2);
    return true;
}

#if !defined(__EMSCRIPTEN__)
bool load_image_from_file(const std::filesystem::path& path) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) {
        g_state.show_toast("COULD NOT OPEN FILE", 3.0);
        return false;
    }
    const auto sz = ifs.tellg();
    if (sz <= 0) return false;
    ifs.seekg(0, std::ios::beg);
    std::vector<uint8_t> buf(static_cast<size_t>(sz));
    if (!ifs.read(reinterpret_cast<char*>(buf.data()), sz)) return false;
    return load_image_from_memory(buf.data(), static_cast<int>(buf.size()), path.filename().string());
}
#endif

void handle_open_image() {
#if defined(__EMSCRIPTEN__)
    EM_ASM({
        if (window.eatstraceTriggerFileOpen) window.eatstraceTriggerFileOpen();
    });
#elif defined(_WIN32)
    wchar_t file_buf[MAX_PATH] = {};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = L"Images (*.png;*.jpg;*.jpeg;*.bmp;*.tga;*.gif)\0*.png;*.jpg;*.jpeg;*.bmp;*.tga;*.gif\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = file_buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) {
        load_image_from_file(std::filesystem::path(file_buf));
    }
#else
    g_state.show_toast("DRAG & DROP AN IMAGE ONTO THE WINDOW", 3.0);
#endif
}

void handle_save_svg() {
    if (g_state.svg_text.empty()) {
        g_state.show_toast("NO SVG TO SAVE YET", 2.5);
        return;
    }
    const std::string suggested = default_svg_filename(g_state.image_name);
#if defined(__EMSCRIPTEN__)
    EM_ASM({
        const svg = UTF8ToString($0);
        const name = UTF8ToString($1);
        const blob = new Blob([svg], { type: "image/svg+xml;charset=utf-8" });
        const url = URL.createObjectURL(blob);
        const a = document.createElement("a");
        a.href = url;
        a.download = name;
        document.body.appendChild(a);
        a.click();
        a.remove();
        URL.revokeObjectURL(url);
    }, g_state.svg_text.c_str(), suggested.c_str());
    g_state.show_toast("DOWNLOADED " + suggested, 2.4);
#elif defined(_WIN32)
    wchar_t file_buf[MAX_PATH] = {};
    const std::wstring wname(suggested.begin(), suggested.end());
    wcsncpy_s(file_buf, wname.c_str(), MAX_PATH - 1);

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = L"SVG Vector (*.svg)\0*.svg\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = file_buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"svg";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (GetSaveFileNameW(&ofn)) {
        std::filesystem::path out_path(file_buf);
        std::ofstream ofs(out_path, std::ios::binary);
        if (ofs) {
            ofs.write(g_state.svg_text.data(), static_cast<std::streamsize>(g_state.svg_text.size()));
            g_state.show_toast("SAVED " + out_path.filename().string(), 2.6);
        } else {
            g_state.show_toast("ERROR WRITING SVG FILE", 3.0);
        }
    }
#else
    std::ofstream ofs(suggested, std::ios::binary);
    if (ofs) {
        ofs.write(g_state.svg_text.data(), static_cast<std::streamsize>(g_state.svg_text.size()));
        g_state.show_toast("SAVED " + suggested, 2.6);
    }
#endif
}

void handle_copy_svg() {
    if (g_state.svg_text.empty()) {
        g_state.show_toast("NO SVG TO COPY YET", 2.5);
        return;
    }
#if defined(__EMSCRIPTEN__)
    EM_ASM({
        const svg = UTF8ToString($0);
        if (navigator.clipboard && navigator.clipboard.writeText) {
            navigator.clipboard.writeText(svg).catch(function(){});
        }
    }, g_state.svg_text.c_str());
#else
    glfwSetClipboardString(g_window, g_state.svg_text.c_str());
#endif
    g_state.show_toast("COPIED SVG TO CLIPBOARD", 2.2);
}

void cursor_pos_cb(GLFWwindow* /*w*/, double x, double y) {
    g_mouse_x = x;
    g_mouse_y = y;
}

void mouse_btn_cb(GLFWwindow* /*w*/, int button, int action, int /*mods*/) {
    if (button == GLFW_MOUSE_BUTTON_LEFT)  g_left_down = (action == GLFW_PRESS);
    if (button == GLFW_MOUSE_BUTTON_RIGHT) g_right_down = (action == GLFW_PRESS);
}

void scroll_cb(GLFWwindow* /*w*/, double /*xoff*/, double yoff) {
    g_scroll_y += static_cast<float>(yoff);
}

#if !defined(__EMSCRIPTEN__)
void drop_cb(GLFWwindow* /*w*/, int count, const char** paths) {
    if (count > 0 && paths && paths[0]) {
        load_image_from_file(std::filesystem::path(paths[0]));
    }
}
#endif

void key_cb(GLFWwindow* /*w*/, int key, int /*scancode*/, int action, int mods) {
    if (action != GLFW_PRESS) return;
    const bool ctrl = (mods & GLFW_MOD_CONTROL) != 0;
    if (ctrl && key == GLFW_KEY_O) { handle_open_image(); return; }
    if (ctrl && key == GLFW_KEY_S) { handle_save_svg();   return; }
    if (ctrl && key == GLFW_KEY_C) { handle_copy_svg();   return; }

    if (key == GLFW_KEY_1) g_state.apply_preset(eatstrace::TracePreset::FlatVector);
    else if (key == GLFW_KEY_2) g_state.apply_preset(eatstrace::TracePreset::LowPoly);
    else if (key == GLFW_KEY_3) g_state.apply_preset(eatstrace::TracePreset::BadgeSticker);
    else if (key == GLFW_KEY_4) g_state.apply_preset(eatstrace::TracePreset::Embroidery);
    else if (key == GLFW_KEY_R) g_state.reset_view();
    else if (key == GLFW_KEY_W) g_state.show_wireframe = !g_state.show_wireframe;
}

void main_loop_frame() {
    const double now = glfwGetTime();
    const float dt = static_cast<float>(std::clamp(now - g_last_time, 0.001, 0.1));
    g_last_time = now;

    int win_w = 1280, win_h = 800;
    int fb_w = 1280, fb_h = 800;
    glfwGetWindowSize(g_window, &win_w, &win_h);
    glfwGetFramebufferSize(g_window, &fb_w, &fb_h);
    if (fb_w <= 0 || fb_h <= 0) {
#if defined(__EMSCRIPTEN__)
        glfwPollEvents();
#else
        glfwWaitEvents();
#endif
        return;
    }

    const float scale_x = (win_w > 0) ? (static_cast<float>(fb_w) / static_cast<float>(win_w)) : 1.0f;
    const float scale_y = (win_h > 0) ? (static_cast<float>(fb_h) / static_cast<float>(win_h)) : 1.0f;

    glClearColor(0.07f, 0.08f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    g_ui.update_and_render(
        g_state,
        static_cast<float>(fb_w),
        static_cast<float>(fb_h),
        static_cast<float>(g_mouse_x) * scale_x,
        static_cast<float>(g_mouse_y) * scale_y,
        g_left_down,
        g_right_down,
        g_scroll_y,
        dt
    );
    g_scroll_y = 0.0f;

    eatstrace_app::UIAction act;
    while (g_ui.poll_action(act)) {
        switch (act.kind) {
            case eatstrace_app::UIActionKind::OpenImage: handle_open_image(); break;
            case eatstrace_app::UIActionKind::SaveSvg:   handle_save_svg();   break;
            case eatstrace_app::UIActionKind::CopySvg:   handle_copy_svg();   break;
            default: break;
        }
    }

    glfwSwapBuffers(g_window);
    glfwPollEvents();
}

} // namespace

#if defined(__EMSCRIPTEN__)
extern "C" {

EMSCRIPTEN_KEEPALIVE
void eatstrace_load_image_bytes(const uint8_t* data, int len, const char* name) {
    load_image_from_memory(data, len, name ? std::string(name) : std::string("dropped_image.png"));
}

EMSCRIPTEN_KEEPALIVE
void eatstrace_resize(int w, int h) {
    if (g_window && w > 0 && h > 0) {
        glfwSetWindowSize(g_window, w, h);
    }
}

} // extern "C"
#endif

int main(int argc, char** argv) {
    if (!glfwInit()) {
        std::fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_STENCIL_BITS, 8);
    glfwWindowHint(GLFW_SAMPLES, 4);

    int init_w = 1280;
    int init_h = 800;
#if defined(__EMSCRIPTEN__)
    init_w = EM_ASM_INT({ return Math.max(320, window.innerWidth || 1280); });
    init_h = EM_ASM_INT({ return Math.max(240, window.innerHeight || 800); });
#endif

    g_window = glfwCreateWindow(init_w, init_h, "EatsTrace — Raster to SVG Studio", nullptr, nullptr);
    if (!g_window) {
        std::fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);

    glfwSetCursorPosCallback(g_window, cursor_pos_cb);
    glfwSetMouseButtonCallback(g_window, mouse_btn_cb);
    glfwSetScrollCallback(g_window, scroll_cb);
    glfwSetKeyCallback(g_window, key_cb);
#if !defined(__EMSCRIPTEN__)
    glfwSetDropCallback(g_window, drop_cb);
#endif

    g_ui.init_gl();
    g_last_time = glfwGetTime();

    bool loaded_initial = false;
#if !defined(__EMSCRIPTEN__)
    if (argc >= 2 && argv[1] && argv[1][0] != '\0') {
        loaded_initial = load_image_from_file(std::filesystem::path(argv[1]));
    }
#endif
    if (!loaded_initial) {
        g_state.generate_demo_image();
    }

#if defined(__EMSCRIPTEN__)
    emscripten_set_main_loop(main_loop_frame, 0, 1);
#else
    while (!glfwWindowShouldClose(g_window)) {
        main_loop_frame();
    }
    g_ui.shutdown_gl();
    glfwDestroyWindow(g_window);
    glfwTerminate();
#endif
    return 0;
}
