"""Unit tests for the 13 offline Python procedural AngelScript generators."""

from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

TOOL_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOL_ROOT))

import generate_all
from angelscript_test_codegen.container_parser import parse_source_file
from angelscript_test_codegen.discovery import discover_sources


class GeneratedLanguageCorpusTests(unittest.TestCase):
    def test_all_13_themes_registered_and_non_empty(self) -> None:
        themes = generate_all.collect_active_themes()
        theme_names = {t.theme for t in themes}
        expected = {
            "ControlFlow",
            "Foreach",
            "Operators",
            "Expressions",
            "Conversions",
            "Functions",
            "Variables",
            "References",
            "Properties",
            "Inheritance",
            "Declarations",
            "Constructors",
            "Destructors",
        }
        self.assertEqual(expected, theme_names)
        for theme in themes:
            self.assertGreaterEqual(len(theme.positive_groups), 1, theme.theme)
            self.assertGreaterEqual(len(theme.compile_fail_cases), 1, theme.theme)

    def test_generated_as_files_are_deterministic_and_parse_cleanly(self) -> None:
        themes = generate_all.collect_active_themes()
        with tempfile.TemporaryDirectory() as d1, tempfile.TemporaryDirectory() as d2:
            root1 = Path(d1) / "Generated"
            root2 = Path(d2) / "Generated"
            generate_all.write_generated_corpus(root1, themes)
            generate_all.write_generated_corpus(root2, themes)

            sources1 = discover_sources(Path(d1))
            sources2 = discover_sources(Path(d2))
            self.assertGreaterEqual(len(sources1), 26)
            self.assertEqual(
                [(s.relative_path, s.content_sha256) for s in sources1],
                [(s.relative_path, s.content_sha256) for s in sources2],
            )
            for src in sources1:
                parsed = parse_source_file(src)
                self.assertGreaterEqual(len(parsed.versions), 1, src.relative_path)


if __name__ == "__main__":
    unittest.main()
