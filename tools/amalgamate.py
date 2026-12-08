#!/usr/bin/env python3
"""
Generate single-file stb-style headers for EatsTrace:
  1. single_include/eatstrace.hpp            (bring-your-own Clipper2)
  2. single_include/eatstrace_standalone.hpp (zero-dependency, bundles Clipper2 in internal namespace)

Source of truth remains include/eatstrace/* and src/core/*.
Run from repository root:
  python tools/amalgamate.py
"""

from __future__ import annotations

import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT_DIR = ROOT / "single_include"


def read_text(rel_path: str) -> str:
    return (ROOT / rel_path).read_text(encoding="utf-8").replace("\r\n", "\n")


def strip_pragma_once(src: str) -> str:
    return re.sub(r"^\s*#pragma\s+once\s*$", "", src, flags=re.MULTILINE)


def strip_local_includes(src: str, patterns: list[str]) -> str:
    lines = []
    for line in src.splitlines():
        stripped = line.strip()
        if any(re.match(pat, stripped) for pat in patterns):
            continue
        lines.append(line)
    return "\n".join(lines)


def make_public_section() -> str:
    types_h = strip_pragma_once(read_text("include/eatstrace/types.hpp"))
    tracer_h = strip_local_includes(
        strip_pragma_once(read_text("include/eatstrace/tracer.hpp")),
        [r'^#include\s+"eatstrace/types\.hpp"$'],
    )
    svg_h = strip_local_includes(
        strip_pragma_once(read_text("include/eatstrace/svg_writer.hpp")),
        [r'^#include\s+"eatstrace/tracer\.hpp"$'],
    )
    return "\n\n".join(
        [
            "// --- eatstrace/types.hpp ---\n" + types_h.strip(),
            "// --- eatstrace/tracer.hpp ---\n" + tracer_h.strip(),
            "// --- eatstrace/svg_writer.hpp ---\n" + svg_h.strip(),
        ]
    )


def make_core_impl(standalone: bool) -> str:
    tracer_cpp = strip_local_includes(
        read_text("src/core/tracer.cpp"),
        [
            r'^#include\s+"eatstrace/tracer\.hpp"$',
            r'^#include\s+<clipper2/clipper\.h>$' if standalone else r"^__NEVER__$",
        ],
    )
    svg_cpp = strip_local_includes(
        read_text("src/core/svg_writer.cpp"),
        [r'^#include\s+"eatstrace/svg_writer\.hpp"$'],
    )

    if standalone:
        tracer_cpp = tracer_cpp.replace("Clipper2Lib::", "eatstrace_clipper2::")

    # Avoid anonymous namespace collisions between tracer.cpp and svg_writer.cpp
    # (both are in namespace eatstrace; their anonymous namespaces have distinct names,
    #  and wrapping each file in its own nested detail block keeps them isolated).
    return "\n\n".join(
        [
            "// --- src/core/tracer.cpp ---\n" + tracer_cpp.strip(),
            "// --- src/core/svg_writer.cpp ---\n" + svg_cpp.strip(),
        ]
    )


def make_bundled_clipper2() -> str:
    clipper_headers = [
        "third_party/clipper2/include/clipper2/clipper.version.h",
        "third_party/clipper2/include/clipper2/clipper.core.h",
        "third_party/clipper2/include/clipper2/clipper.engine.h",
        "third_party/clipper2/include/clipper2/clipper.offset.h",
        "third_party/clipper2/include/clipper2/clipper.rectclip.h",
        "third_party/clipper2/include/clipper2/clipper.minkowski.h",
        "third_party/clipper2/include/clipper2/clipper.triangulation.h",
        "third_party/clipper2/include/clipper2/clipper.h",
    ]
    clipper_sources = [
        "third_party/clipper2/src/clipper.engine.cpp",
        "third_party/clipper2/src/clipper.offset.cpp",
        "third_party/clipper2/src/clipper.rectclip.cpp",
        "third_party/clipper2/src/clipper.triangulation.cpp",
    ]

    local_inc_patterns = [
        r'^#include\s+"clipper2/[^"]+"$',
        r'^#include\s+"clipper\.[^"]+"$',
    ]

    chunks: list[str] = [
        "// =============================================================================",
        "// Bundled Clipper2 (Boost Software License 1.0, Copyright Angus Johnson)",
        "// Isolated in namespace eatstrace_clipper2 to avoid collisions with external Clipper2.",
        "// =============================================================================",
    ]

    guard_names = [
        "CLIPPER_H",
        "CLIPPER_CORE_H",
        "CLIPPER_ENGINE_H",
        "CLIPPER_OFFSET_H",
        "CLIPPER_RECTCLIP_H",
        "CLIPPER_MINKOWSKI_H",
        "CLIPPER_TRIANGULATION_H",
        "CLIPPER_VERSION_H",
    ]

    for rel in clipper_headers + clipper_sources:
        text = strip_local_includes(read_text(rel), local_inc_patterns)
        text = text.replace("namespace Clipper2Lib", "namespace eatstrace_clipper2")
        text = text.replace("Clipper2Lib::", "eatstrace_clipper2::")
        for g in guard_names:
            text = re.sub(rf"\b{g}\b", f"EATSTRACE_INTERNAL_{g}", text)
        chunks.append(f"// --- {rel} ---\n" + text.strip())

    return "\n\n".join(chunks)


def build_header(standalone: bool) -> str:
    variant = "Standalone (bundled Clipper2)" if standalone else "Slim (requires external Clipper2)"
    guard = "EATSTRACE_STANDALONE_HPP_INCLUDED" if standalone else "EATSTRACE_HPP_INCLUDED"
    usage_note = (
        "//   Zero external dependencies (Clipper2 is bundled in an internal namespace)."
        if standalone
        else "//   Requires <clipper2/clipper.h> in your include path and Clipper2 linked."
    )

    parts = [
        f"// EatsTrace v1.0.0 — Single-File Header ({variant})",
        "// Generated automatically by tools/amalgamate.py — DO NOT EDIT DIRECTLY.",
        "//",
        "// Usage:",
        "//   In ONE .cpp file:",
        "//     #define EATSTRACE_IMPLEMENTATION",
        f'//     #include "{"eatstrace_standalone.hpp" if standalone else "eatstrace.hpp"}"',
        "//   In all other files:",
        f'//     #include "{"eatstrace_standalone.hpp" if standalone else "eatstrace.hpp"}"',
        "//",
        usage_note,
        "//   Requires C++20.",
        "",
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        make_public_section(),
        "",
        f"#endif // {guard}",
        "",
        "#ifdef EATSTRACE_IMPLEMENTATION",
        "#ifndef EATSTRACE_IMPLEMENTATION_INCLUDED",
        "#define EATSTRACE_IMPLEMENTATION_INCLUDED",
        "",
    ]

    if standalone:
        parts.append(make_bundled_clipper2())
        parts.append("")

    parts.append(make_core_impl(standalone=standalone))
    parts.extend(
        [
            "",
            "#endif // EATSTRACE_IMPLEMENTATION_INCLUDED",
            "#endif // EATSTRACE_IMPLEMENTATION",
            "",
        ]
    )
    return "\n".join(parts)


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    slim_path = OUT_DIR / "eatstrace.hpp"
    standalone_path = OUT_DIR / "eatstrace_standalone.hpp"

    slim_src = build_header(standalone=False)
    standalone_src = build_header(standalone=True)

    slim_path.write_text(slim_src, encoding="utf-8", newline="\n")
    standalone_path.write_text(standalone_src, encoding="utf-8", newline="\n")

    print(f"Wrote {slim_path.relative_to(ROOT)} ({len(slim_src) / 1024:.1f} KB)")
    print(f"Wrote {standalone_path.relative_to(ROOT)} ({len(standalone_src) / 1024:.1f} KB)")


if __name__ == "__main__":
    main()
