#!/usr/bin/env python3
"""Compile and run *opted-in* standalone C11 examples from Docs/Modules.

Opt in by placing the exact marker below immediately before a fenced C block:
    <!-- cosmeron-c11-test -->
    ```c
    ... complete translation unit with main ...
    ```

Most API-reference examples are illustrative *fragments*. They must not be
silently treated as standalone programs by this checker.
"""
from __future__ import annotations

import argparse
import pathlib
import re
import shlex
import subprocess
import sys
import tempfile

TEST_MARKER = "<!-- cosmeron-c11-test -->"


def extract_test_blocks(content: str) -> list[str]:
    blocks: list[str] = []
    pos = 0
    n = len(content)
    while True:
        idx = content.find(TEST_MARKER, pos)
        if idx == -1:
            break
        cursor = idx + len(TEST_MARKER)
        while cursor < n and content[cursor].isspace():
            cursor += 1
        if not content.startswith("```c", cursor):
            pos = cursor
            continue
        cursor += 4
        while cursor < n and content[cursor] in (" ", "\t", "\r"):
            cursor += 1
        if cursor >= n or content[cursor] != "\n":
            pos = cursor
            continue
        body_start = cursor + 1
        end = content.find("\n```", body_start)
        if end == -1:
            pos = body_start
            continue
        blocks.append(content[body_start:end])
        pos = end + 4
    return blocks


def collect_examples(folder: pathlib.Path) -> list[tuple[pathlib.Path, int, str]]:
    examples = []
    for markdown in sorted(folder.glob("*.md")):
        content = markdown.read_text(encoding="utf-8")
        blocks = extract_test_blocks(content)
        if content.count(TEST_MARKER) != len(blocks):
            raise ValueError(
                f"{markdown}: marker without a following fenced C source block"
            )
        for index, block in enumerate(blocks, start=1):
            if not re.search(r"\bint\s+main\s*\(", block):
                raise ValueError(f"{markdown}: example {index} must define int main(...)")
            examples.append((markdown, index, block))
    return examples


PUBLIC_GRAPHICS_PACKAGES = {
    "Canvas", "FIGlet", "Font", "GUI", "Pseudo3DRoad",
    "Rasterization", "Raycasting", "Sprite", "Surface",
    "Terminal", "UI", "Window",
}


def validate_doc_coverage(root: pathlib.Path) -> None:
    """Require documentation for every first-class module and graphics package."""
    codespace = root / "Codespace" / "Cosmeron"
    core = {
        p.name for p in (codespace / "Core").iterdir()
        if p.is_dir() and p.name != "Module"
    }
    module_dir = codespace / "Core" / "Module"
    if module_dir.is_dir():
        core |= {p.stem for p in module_dir.glob("*.h")}
    modules = {
        p.name for p in (codespace / "Modules").iterdir()
        if p.is_dir() and p.name != "Graphics"
    }
    graphics_root = codespace / "Modules" / "Graphics"
    graphics = {
        name for name in PUBLIC_GRAPHICS_PACKAGES
        if (graphics_root / name).is_dir()
    }
    expected = core | modules | graphics
    module_docs = root / "Docs" / "en" / "Modules"
    present = {p.stem for p in module_docs.glob("*.md")}
    missing = sorted(expected - present)
    if missing:
        raise ValueError("Missing module documentation: " + ", ".join(missing))

    for name in sorted(expected):
        content = (module_docs / (name + ".md")).read_text(encoding="utf-8")
        counts = {
            heading: len(re.findall("^### " + heading + "$", content, re.MULTILINE))
            for heading in ("Syntax", "Parameters", "Return value", "Remarks", "Example")
        }
        # Error documents type aliases and X-macros, not just runtime functions:
        # its standalone type section does not have a Parameters heading.
        if name == "Error":
            continue
        if counts["Syntax"] == 0 or len(set(counts.values())) != 1:
            raise ValueError(f"{name}.md has incomplete reference sections: {counts}")
    print(f"OK: documentation files and sections checked for {len(expected)} APIs.")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="cc", help="C compiler (default: cc)")
    parser.add_argument("--min-tests", type=int, default=1)
    parser.add_argument(
        "--root",
        type=pathlib.Path,
        default=pathlib.Path(__file__).resolve().parents[2],
        help="Cosmeron repository root",
    )
    args = parser.parse_args()
    root = args.root.resolve()
    try:
        validate_doc_coverage(root)
        examples = collect_examples(root / "Docs" / "en" / "Modules")
    except (OSError, ValueError) as error:
        print(f"Documentation error: {error}", file=sys.stderr)
        return 1

    if len(examples) < args.min_tests:
        print(
            f"Only {len(examples)} tagged documentation examples found "
            f"(minimum {args.min_tests})",
            file=sys.stderr,
        )
        return 1

    compiler = shlex.split(args.cc)
    if not compiler:
        parser.error("--cc must specify a compiler")
    with tempfile.TemporaryDirectory(prefix="cosmeron-doc-test-") as work:
        temp = pathlib.Path(work)
        for number, (markdown, index, code) in enumerate(examples):
            source = temp / f"example-{number}.c"
            target = temp / f"example-{number}"
            source.write_text(code + "\n", encoding="utf-8")
            title = f"{markdown.relative_to(root)} (example {index})"
            command = compiler + [
                "-std=c11",
                "-Wall",
                "-Wextra",
                "-Wpedantic",
                "-Werror",
                "-D_POSIX_C_SOURCE=200809L",
                "-I",
                str(root / "Codespace"),
                str(source),
                "-o",
                str(target),
            ]
            print(f"Compiling {title}", flush=True)
            build = subprocess.run(command, cwd=root, check=False)
            if build.returncode != 0:
                return build.returncode
            print(f"Running   {title}", flush=True)
            result = subprocess.run([str(target)], cwd=root, check=False)
            if result.returncode != 0:
                return result.returncode

    print(f"OK: {len(examples)} C11 documentation examples compiled and ran.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
