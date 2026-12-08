cmake_minimum_required(VERSION 3.20)
project(eatstrace VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(EMSCRIPTEN)
    set(EATSTRACE_CLI_DEFAULT OFF)
    set(EATSTRACE_APP_DEFAULT ON)
    set(EATSTRACE_WASM_WORKER_DEFAULT OFF)
else()
    set(EATSTRACE_CLI_DEFAULT ON)
    set(EATSTRACE_APP_DEFAULT ON)
    set(EATSTRACE_WASM_WORKER_DEFAULT OFF)
endif()

option(EATSTRACE_BUILD_CLI         "Build standalone eatstrace-cli executable"                 ${EATSTRACE_CLI_DEFAULT})
option(EATSTRACE_BUILD_APP         "Build eatstrace native/WASM GUI studio (GLFW + GL + Clay)" ${EATSTRACE_APP_DEFAULT})
option(EATSTRACE_BUILD_WASM_WORKER "Build legacy Embind WASM worker module"                    ${EATSTRACE_WASM_WORKER_DEFAULT})

# ------------------------------------------------------------------------------
# 1. eatstrace_core (STATIC — dogfoods single_include/eatstrace_standalone.hpp)
#    Zero external dependencies; Clipper2 is bundled in an internal namespace.
# ------------------------------------------------------------------------------
add_library(eatstrace_core STATIC
    src/core/eatstrace_impl.cpp
)
add_library(eatstrace::core ALIAS eatstrace_core)

target_include_directories(eatstrace_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/single_include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

if(MSVC)
    target_compile_options(eatstrace_core PRIVATE /W4 /permissive- /wd4244 /wd4267 /wd4324 /wd4100)
    target_compile_definitions(eatstrace_core PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    target_compile_options(eatstrace_core PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# ------------------------------------------------------------------------------
# 2. eatstrace-cli (standalone console executable for scripting & batch work)
# ------------------------------------------------------------------------------
if(EATSTRACE_BUILD_CLI AND NOT EMSCRIPTEN)
    add_executable(eatstrace-cli
        src/cli/main.cpp
    )
    target_include_directories(eatstrace-cli PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
    )
    target_link_libraries(eatstrace-cli PRIVATE eatstrace::core)
    if(MSVC)
        target_compile_options(eatstrace-cli PRIVATE /W4 /permissive- /wd4244 /wd4267 /wd4100)
        target_compile_definitions(eatstrace-cli PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    else()
        target_compile_options(eatstrace-cli PRIVATE -Wall -Wextra)
    endif()
endif()

# ------------------------------------------------------------------------------
# 3. eatstrace (Native + WASM GUI Studio — GLFW + OpenGL/GLES2 + Clay)
# ------------------------------------------------------------------------------
if(EATSTRACE_BUILD_APP)
    if(EMSCRIPTEN)
        add_executable(eatstrace
            src/app/main.cpp
            src/app/eatstrace_ui.cpp
            src/app/monospace_font_8x16.cpp
        )
        target_include_directories(eatstrace PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/third_party/clay
            ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
        )
        target_link_libraries(eatstrace PRIVATE eatstrace::core)
        set_target_properties(eatstrace PROPERTIES
            OUTPUT_NAME "index"
            SUFFIX ".html"
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/dist-web"
            LINK_FLAGS "-O3 -sUSE_GLFW=3 -sLEGACY_GL_EMULATION=1 -sALLOW_MEMORY_GROWTH=1 -sNO_EXIT_RUNTIME=1 -sEXPORTED_FUNCTIONS=['_main','_malloc','_free','_eatstrace_load_image_bytes','_eatstrace_resize'] -sEXPORTED_RUNTIME_METHODS=['HEAPU8','lengthBytesUTF8','stringToUTF8','UTF8ToString'] --shell-file ${CMAKE_CURRENT_SOURCE_DIR}/web/app_shell.html"
        )
    else()
        include(FetchContent)
        set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

        FetchContent_Declare(
            glfw
            GIT_REPOSITORY https://github.com/glfw/glfw.git
            GIT_TAG 3.4
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(glfw)

        add_executable(eatstrace
            src/app/main.cpp
            src/app/eatstrace_ui.cpp
            src/app/monospace_font_8x16.cpp
        )
        target_include_directories(eatstrace PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/third_party/clay
            ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
        )
        target_link_libraries(eatstrace PRIVATE eatstrace::core glfw)

        if(WIN32)
            # Launch as a clean GUI window (no stray black console) while keeping standard main()
            set_target_properties(eatstrace PROPERTIES
                WIN32_EXECUTABLE TRUE
                LINK_FLAGS "/ENTRY:mainCRTStartup"
            )
            target_link_libraries(eatstrace PRIVATE opengl32 comdlg32 user32 gdi32)
        elseif(APPLE)
            target_link_libraries(eatstrace PRIVATE "-framework OpenGL")
        elseif(UNIX)
            target_link_libraries(eatstrace PRIVATE GL pthread dl m)
        endif()

        if(MSVC)
            target_compile_options(eatstrace PRIVATE /W4 /permissive- /wd4244 /wd4267 /wd4324 /wd4100)
            target_compile_definitions(eatstrace PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
        else()
            target_compile_options(eatstrace PRIVATE -Wall -Wextra -Wno-unused-parameter)
        endif()
    endif()
endif()

# ------------------------------------------------------------------------------
# 4. Optional legacy Embind WASM worker (for HTML-based web/ frontend)
# ------------------------------------------------------------------------------
if(EATSTRACE_BUILD_WASM_WORKER AND EMSCRIPTEN)
    add_executable(eatstrace_wasm
        src/wasm/bindings.cpp
    )
    target_link_libraries(eatstrace_wasm PRIVATE eatstrace::core)
    set_target_properties(eatstrace_wasm PROPERTIES
        OUTPUT_NAME "eatstrace_wasm"
        SUFFIX ".js"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/web"
    )
    target_link_options(eatstrace_wasm PRIVATE
        "--bind"
        "-O3"
        "-sMODULARIZE=1"
        "-sEXPORT_NAME=createEatsTraceModule"
        "-sENVIRONMENT=web,worker"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sINITIAL_MEMORY=33554432"
        "-sMAXIMUM_MEMORY=536870912"
        "-sFILESYSTEM=0"
    )
endif()
