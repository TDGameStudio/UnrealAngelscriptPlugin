"""Unit tests for the 81 offline Python procedural AngelScript generators (13 baseline + 68 G1-G9)."""

from __future__ import annotations

import hashlib
import sys
import tempfile
import unittest
from pathlib import Path

TOOL_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOL_ROOT))

import generate_all
from angelscript_test_codegen.container_parser import parse_source_file
from angelscript_test_codegen.discovery import discover_sources
from angelscript_test_codegen.model import SourceInput
from angelscript_test_codegen.tag_tree import check_tag_tree, extract_file_header_outline
from generators.common import (
    NegativeCase,
    PositiveCase,
    PositiveGroup,
    ScenarioFile,
    ThemeOutput,
    VersionNode,
    VersionTreeFile,
    annot_breakpoint,
    annot_point,
    annot_range,
    render_version_tree_as,
)


class GeneratedLanguageCorpusTests(unittest.TestCase):
    def test_all_81_themes_registered_across_domains(self) -> None:
        all_themes = generate_all.collect_active_themes()
        self.assertEqual(len(all_themes), 81)
        theme_names = [t.theme for t in all_themes]
        self.assertEqual(len(theme_names), len(set(theme_names)), "Duplicate theme names found")

        legacy_themes = generate_all.collect_active_themes(["core_legacy"])
        self.assertEqual(len(legacy_themes), 13)
        expected_legacy = {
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
        self.assertEqual(expected_legacy, {t.theme for t in legacy_themes})
        for theme in legacy_themes:
            self.assertEqual(theme.domain_topic, "", theme.theme)

        expanded = [t for t in all_themes if t.theme not in expected_legacy]
        self.assertEqual(len(expanded), 68)
        for theme in expanded:
            self.assertIn(theme.domain_topic, {"GeneratedCore", "GeneratedUE", "GeneratedJITParity"}, theme.theme)
            total_units = (
                len(theme.positive_groups)
                + len(theme.compile_fail_cases)
                + len(theme.runtime_fail_cases)
                + len(theme.version_trees)
                + len(theme.scenario_files)
            )
            self.assertGreaterEqual(total_units, 1, theme.theme)

    def test_domain_resolution_and_invalid_domain(self) -> None:
        g1 = generate_all.resolve_domain_modules(["G1"])
        self.assertEqual(len(g1), 16)
        g2_g3 = generate_all.resolve_domain_modules(["G2,G3"])
        self.assertEqual(len(g2_g3), 17)
        g9 = generate_all.resolve_domain_modules(["G9"])
        self.assertEqual(len(g9), 5)
        with self.assertRaises(ValueError):
            generate_all.resolve_domain_modules(["NonExistentDomain"])

    def test_version_tree_and_inline_annotations_validate(self) -> None:
        tree = VersionTreeFile(
            filename="SampleTree.as",
            summary="Sample @parent tree with inline annotations.",
            nodes=(
                VersionNode(
                    "root",
                    "Root version",
                    f"int F() {{ {annot_breakpoint('bp0')} return {annot_range('expr', '1 + 2')}; }}",
                    parent=None,
                ),
                VersionNode(
                    "child-a",
                    "Child A",
                    f"int F() {{ {annot_point('p1')} return 42; }}",
                    parent="root",
                ),
                VersionNode(
                    "grandchild-a1",
                    "Grandchild A1",
                    "int F() { return 99; }",
                    parent="child-a",
                ),
            ),
        )
        rendered = render_version_tree_as("SampleTheme", tree, domain_topic="GeneratedCore")
        raw = rendered.encode("utf-8")
        src = SourceInput(
            full_path=Path("Generated/SampleTheme/SampleTree.as"),
            relative_path="Generated/SampleTheme/SampleTree.as",
            file_tag="Generated/SampleTheme/SampleTree",
            output_relative_path="Generated/SampleTheme/SampleTree.generated.cpp",
            content=raw,
            content_sha256=hashlib.sha256(raw).hexdigest(),
            symbol_suffix="000000000000",
        )
        parsed = parse_source_file(src)
        self.assertEqual(len(parsed.versions), 3)
        self.assertEqual(len(parsed.versions[0].annotations.breakpoints), 1)
        self.assertEqual(len(parsed.versions[0].annotations.ranges), 1)
        self.assertEqual(len(parsed.versions[1].annotations.points), 1)

        outline = extract_file_header_outline(rendered)
        versions = tuple((v.tag, v.parent) for v in parsed.versions)
        diags = check_tag_tree(outline, versions, require_tree=True, require_comments=True, source_path=src.relative_path)
        self.assertEqual(diags, ())

    def test_generated_as_files_are_deterministic_and_parse_cleanly(self) -> None:
        themes = generate_all.collect_active_themes()
        with tempfile.TemporaryDirectory() as d1, tempfile.TemporaryDirectory() as d2:
            root1 = Path(d1) / "Generated"
            root2 = Path(d2) / "Generated"
            generate_all.write_generated_corpus(root1, themes)
            generate_all.write_generated_corpus(root2, themes)

            sources1 = discover_sources(Path(d1))
            sources2 = discover_sources(Path(d2))
            self.assertGreaterEqual(len(sources1), 100)
            self.assertEqual(
                [(s.relative_path, s.content_sha256) for s in sources1],
                [(s.relative_path, s.content_sha256) for s in sources2],
            )
            for src in sources1:
                parsed = parse_source_file(src)
                self.assertGreaterEqual(len(parsed.versions), 1, src.relative_path)
                outline = extract_file_header_outline(src.content.decode("utf-8"))
                versions = tuple((v.tag, v.parent) for v in parsed.versions)
                diags = check_tag_tree(
                    outline,
                    versions,
                    require_tree=True,
                    require_comments=True,
                    source_path=src.relative_path,
                )
                self.assertEqual(diags, (), f"Tag tree error in {src.relative_path}: {diags}")

    def test_scenario_file_rendering_and_discovery(self) -> None:
        pos_scenario = ScenarioFile(
            filename="CustomArithmeticScenario.as",
            summary="Scenario-named positive file decoupled from Positive.as.",
            kind_topic="GeneratedPositive",
            positive_groups=(
                PositiveGroup(
                    version_tag="custom-add-group",
                    summary="Verify simple addition in scenario-named file.",
                    cases=(
                        PositiveCase(
                            "AddTwo",
                            "int AddTwo() { return 20 + 22; }",
                            "42",
                        ),
                    ),
                ),
            ),
            extra_topics=("CustomScenarioTopic",),
            dual_opt_parity=True,
        )
        neg_scenario = ScenarioFile(
            filename="Subdir/RejectionScenario.as",
            summary="Scenario-named compile-fail file decoupled from CompileFail.as.",
            kind_topic="GeneratedCompileFail",
            negative_cases=(
                NegativeCase(
                    version_tag="reject-unknown-symbol",
                    summary="Reject unresolved identifier in scenario-named file.",
                    source_code="int Bad() { return MissingIdentifier; }",
                    extra_topics=("AS4003",),
                ),
            ),
        )
        theme = ThemeOutput(
            theme="ScenarioSample",
            summary="Sample theme emitting ScenarioFile entries.",
            scenario_files=(pos_scenario, neg_scenario),
            domain_topic="GeneratedCore",
        )
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "Generated"
            stats = generate_all.write_generated_corpus(root, [theme])
            self.assertEqual(stats["files"], 2)
            self.assertEqual(stats["scenario_files"], 2)
            self.assertEqual(stats["positive_groups"], 1)
            self.assertEqual(stats["positive_cases"], 1)
            self.assertEqual(stats["compile_fail"], 1)

            sources = discover_sources(Path(tmp))
            rel_paths = [s.relative_path for s in sources]
            self.assertEqual(
                rel_paths,
                [
                    "Generated/ScenarioSample/CustomArithmeticScenario.as",
                    "Generated/ScenarioSample/Subdir/RejectionScenario.as",
                ],
            )

            pos_parsed = parse_source_file(sources[0])
            self.assertIn("GeneratedPositive", pos_parsed.topics)
            self.assertIn("CustomScenarioTopic", pos_parsed.topics)
            self.assertIn("OptParity", pos_parsed.topics)
            self.assertEqual(len(pos_parsed.versions), 1)
            self.assertEqual(pos_parsed.versions[0].tag, "custom-add-group")

            neg_parsed = parse_source_file(sources[1])
            self.assertIn("GeneratedCompileFail", neg_parsed.topics)
            self.assertEqual(len(neg_parsed.versions), 1)
            self.assertIn("AS4003", neg_parsed.versions[0].topics)

            for src in sources:
                parsed = parse_source_file(src)
                outline = extract_file_header_outline(src.content.decode("utf-8"))
                versions = tuple((v.tag, v.parent) for v in parsed.versions)
                diags = check_tag_tree(
                    outline,
                    versions,
                    require_tree=True,
                    require_comments=True,
                    source_path=src.relative_path,
                )
                self.assertEqual(diags, (), f"Tag tree error in {src.relative_path}: {diags}")

    def test_version_tree_files_have_known_consumers_no_new_orphans(self) -> None:
        # Known VersionTreeFile themes consumed by C++ runners (JITParity, HotReload/Graph).
        known_consumed_themes = {
            "JITParity",
            "HotReloadPropertyMatrix",
            "HotReloadFunctionMatrix",
            "HotReloadTypeMatrix",
            "HotReloadMethodSigMatrix",
            "HotReloadClassStructHierarchy",
            "HotReloadEnumAndDefaultMatrix",
            "BlueprintImpactAndReloadProp",
            "CacheV2InvalidationMatrix",
            "MultiModuleGraphMatrix",
            "KahnParallelWaveStress",
        }
        unknown_orphans: list[tuple[str, str]] = []
        for theme in generate_all.collect_active_themes():
            for vt in theme.version_trees:
                if theme.theme in known_consumed_themes:
                    continue
                unknown_orphans.append((theme.theme, vt.filename))
        self.assertEqual(
            unknown_orphans,
            [],
            f"Unregistered VersionTreeFile(s) without known C++ consumer: {unknown_orphans}",
        )

    def test_on_disk_generated_corpus_uses_unified_topic_format(self) -> None:
        generated_root = TOOL_ROOT.parents[1] / "TestCode" / "Generated"
        sources = discover_sources(generated_root)
        self.assertEqual(len(sources), 148)
        for src in sources:
            text = src.content.decode("utf-8")
            parsed = parse_source_file(src)
            self.assertIn("Generated", parsed.topics, src.relative_path)
            self.assertNotIn(" * @version ", text, f"Unexpected @version in {src.relative_path}")
            for version in parsed.versions:
                self.assertIn("Generated", version.topics, f"{src.relative_path}::{version.tag}")
            # Verify every metadata header uses at most one comma-separated @topic line.
            lines = text.splitlines()
            i = 0
            while i < len(lines):
                if lines[i].strip() == "/**":
                    topic_lines = 0
                    i += 1
                    while i < len(lines) and lines[i].strip() != "*/":
                        if lines[i].strip().startswith("* @topic"):
                            topic_lines += 1
                        i += 1
                    self.assertLessEqual(
                        topic_lines,
                        1,
                        f"Multiple @topic lines in header of {src.relative_path}",
                    )
                i += 1


if __name__ == "__main__":
    unittest.main()
