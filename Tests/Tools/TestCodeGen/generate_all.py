#!/usr/bin/env python3
"""Regenerate all procedural `.as` corpora under `Tests/TestCode/Generated/`.

Usage:
    python generate_all.py            # Regenerate Tests/TestCode/Generated/ only
    python generate_all.py --sync     # Regenerate Generated/ AND run codegen.py generate
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

TOOL_ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOL_ROOT))

from generators.common import ThemeOutput, render_negative_as, render_positive_as


def collect_active_themes() -> list[ThemeOutput]:
    """Import and run all implemented theme generator modules."""
    from generators import control_flow, expressions, foreach, operators

    themes: list[ThemeOutput] = [
        control_flow.build_theme(),
        foreach.build_theme(),
        operators.build_theme(),
        expressions.build_theme(),
    ]

    # Wave 2 & Wave 3 themes are registered automatically as they are added.
    for mod_name in (
        "conversions",
        "functions",
        "variables",
        "references",
        "properties",
        "inheritance",
        "declarations",
        "constructors",
        "destructors",
    ):
        try:
            mod = __import__(f"generators.{mod_name}", fromlist=["build_theme"])
            themes.append(mod.build_theme())
        except ModuleNotFoundError:
            pass

    return themes


def write_generated_corpus(generated_dir: Path, themes: list[ThemeOutput]) -> dict[str, int]:
    if generated_dir.exists():
        shutil.rmtree(generated_dir)
    generated_dir.mkdir(parents=True, exist_ok=True)

    stats = {"themes": 0, "files": 0, "positive_groups": 0, "positive_cases": 0, "compile_fail": 0, "runtime_fail": 0}
    for theme in themes:
        theme_dir = generated_dir / theme.theme
        theme_dir.mkdir(parents=True, exist_ok=True)
        stats["themes"] += 1

        if theme.positive_groups:
            (theme_dir / "Positive.as").write_text(
                render_positive_as(theme), encoding="utf-8", newline="\n"
            )
            stats["files"] += 1
            stats["positive_groups"] += len(theme.positive_groups)
            stats["positive_cases"] += sum(len(g.cases) for g in theme.positive_groups)

        if theme.compile_fail_cases:
            (theme_dir / "CompileFail.as").write_text(
                render_negative_as(
                    theme.theme,
                    "GeneratedCompileFail",
                    f"[Generated/{theme.theme}] {theme.summary} (Compile-fail cases).",
                    theme.compile_fail_cases,
                ),
                encoding="utf-8",
                newline="\n",
            )
            stats["files"] += 1
            stats["compile_fail"] += len(theme.compile_fail_cases)

        if theme.runtime_fail_cases:
            (theme_dir / "RuntimeFail.as").write_text(
                render_negative_as(
                    theme.theme,
                    "GeneratedRuntimeFail",
                    f"[Generated/{theme.theme}] {theme.summary} (Runtime-fault cases).",
                    theme.runtime_fail_cases,
                ),
                encoding="utf-8",
                newline="\n",
            )
            stats["files"] += 1
            stats["runtime_fail"] += len(theme.runtime_fail_cases)

    return stats


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Generate procedural AngelScript test corpora.")
    parser.add_argument("--sync", action="store_true", help="Also run codegen.py generate after generating.")
    args = parser.parse_args(argv)

    generated_dir = TOOL_ROOT.parents[1] / "TestCode" / "Generated"
    themes = collect_active_themes()
    stats = write_generated_corpus(generated_dir, themes)
    print(
        f"Generated {stats['themes']} themes -> {stats['files']} .as files "
        f"({stats['positive_groups']} positive groups / {stats['positive_cases']} positive cases, "
        f"{stats['compile_fail']} compile-fail, {stats['runtime_fail']} runtime-fail)."
    )

    if args.sync:
        result = subprocess.run([sys.executable, str(TOOL_ROOT / "codegen.py"), "generate"])
        return result.returncode
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
