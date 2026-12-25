#!/usr/bin/env python3
"""
Static sanity check for Overload shader sources (.ovfx / .ovfxh).

The engine compiles shaders with the GPU driver, which is not available on every machine
(or in CI). This script performs the checks that do not need a driver:

  * every ":Shaders/..." include resolves to an existing file (no include cycles),
  * every stage of every shader has a #version directive before its code,
  * braces, parenthesis and brackets are balanced in each expanded stage,
  * no C++ syntax leaked into GLSL (static_cast<>, std::, '->', 'auto', 'constexpr').

Usage: Tests/Shaders/check_shaders.py [shader folder]
Exit code is 0 when everything looks fine, 1 otherwise.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ENGINE_ROOT_MARKER = ":"  # Engine resource paths start with ':'


def strip_comments(source: str) -> str:
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.DOTALL)
    return re.sub(r"//[^\n]*", "", source)


class ShaderChecker:
    def __init__(self, engine_root: Path) -> None:
        self.engine_root = engine_root
        self.errors: list[str] = []

    def error(self, path: Path, message: str) -> None:
        self.errors.append(f"{path}: {message}")

    def resolve_include(self, include: str) -> Path | None:
        if not include.startswith(ENGINE_ROOT_MARKER):
            return None
        return self.engine_root / include[len(ENGINE_ROOT_MARKER):]

    def expand(self, path: Path, stack: tuple[Path, ...] = ()) -> str:
        if path in stack:
            self.error(path, "include cycle detected: " + " -> ".join(str(p) for p in stack + (path,)))
            return ""

        resolved = path if path.is_absolute() else self.engine_root / path

        if not resolved.exists():
            self.error(path, f"included file does not exist ({resolved})")
            return ""

        lines: list[str] = []

        for number, line in enumerate(resolved.read_text(encoding="utf-8", errors="replace").splitlines(), start=1):
            match = re.match(r'\s*#include\s+"([^"]+)"', line)

            if match:
                include = match.group(1)
                include_path = self.resolve_include(include)

                if include_path is None:
                    self.error(resolved, f"line {number}: include must use an engine path (:Shaders/...), got {include!r}")
                    continue

                lines.append(self.expand(include_path, stack + (resolved,)))
            else:
                lines.append(line)

        return "\n".join(lines)

    def check_balance(self, path: Path, stage: str, source: str) -> None:
        pairs = {"(": ")", "[": "]", "{": "}"}
        closing = {value: key for key, value in pairs.items()}
        stack: list[tuple[str, int]] = []
        line = 1

        for character in source:
            if character == "\n":
                line += 1
            elif character in pairs:
                stack.append((character, line))
            elif character in closing:
                if not stack or stack[-1][0] != closing[character]:
                    self.error(path, f"{stage}: unmatched {character!r} at line {line}")
                    return
                stack.pop()

        for character, start_line in stack:
            self.error(path, f"{stage}: unclosed {character!r} opened at line {start_line}")

    CPP_LEAKS = {
        r"static_cast\s*<": "static_cast<> is not valid GLSL",
        r"\bstd::": "std:: is not valid GLSL",
        r"->": "'->' is not valid GLSL (use '.')",
        r"\bauto\s+\w+\s*=": "GLSL has no 'auto'",
        r"\bconstexpr\b": "GLSL has no 'constexpr' (use 'const')",
        r"\bnullptr\b": "GLSL has no 'nullptr'",
    }

    def check_cpp_leaks(self, path: Path, stage: str, source: str) -> None:
        for pattern, message in self.CPP_LEAKS.items():
            match = re.search(pattern, source)

            if match:
                line = source.count("\n", 0, match.start()) + 1
                self.error(path, f"{stage}: {message} (line {line})")

    def check_shader(self, path: Path) -> None:
        raw = path.read_text(encoding="utf-8", errors="replace")
        stages: dict[str, list[str]] = {}
        current: str | None = None

        for line in raw.splitlines():
            marker = re.match(r"\s*#shader\s+(vertex|fragment)\s*$", line)

            if marker:
                current = marker.group(1)
                stages[current] = []
                continue

            if current is not None:
                stages[current].append(line)

        if not stages:
            self.error(path, "no '#shader vertex' or '#shader fragment' section found")
            return

        for stage, lines in stages.items():
            # Includes are expanded inside the stage so the checks see the final GLSL
            stage_source = self.expand_stage(path, "\n".join(lines))

            if "#version" not in stage_source:
                self.error(path, f"{stage}: missing #version directive")

            cleaned = strip_comments(stage_source)
            self.check_balance(path, stage, cleaned)
            self.check_cpp_leaks(path, stage, cleaned)

            if "void main" not in cleaned:
                self.error(path, f"{stage}: no main() entry point")

    def expand_stage(self, path: Path, stage_source: str) -> str:
        result: list[str] = []

        for line in stage_source.splitlines():
            match = re.match(r'\s*#include\s+"([^"]+)"', line)

            if match:
                include_path = self.resolve_include(match.group(1))

                if include_path is None:
                    self.error(path, f"include must use an engine path, got {match.group(1)!r}")
                    continue

                result.append(self.expand(include_path, (path,)))
            else:
                result.append(line)

        return "\n".join(result)


def main() -> int:
    shader_root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2] / "Resources" / "Engine"
    shader_root = shader_root.resolve()

    if not shader_root.exists():
        print(f"Shader root does not exist: {shader_root}")
        return 1

    checker = ShaderChecker(shader_root)
    shaders = sorted(list(shader_root.rglob("*.ovfx")) + list(shader_root.rglob("*.ovfxh")))

    for shader in shaders:
        if shader.suffix == ".ovfxh":
            # Headers have no stage; only check that their includes resolve and that they are balanced
            expanded = strip_comments(checker.expand(shader))
            checker.check_balance(shader, "header", expanded)
            checker.check_cpp_leaks(shader, "header", expanded)
        else:
            checker.check_shader(shader)

    for error in checker.errors:
        print("ERROR:", error)

    print(f"Checked {len(shaders)} shader file(s): {'OK' if not checker.errors else f'{len(checker.errors)} error(s)'}")

    return 0 if not checker.errors else 1


if __name__ == "__main__":
    sys.exit(main())
