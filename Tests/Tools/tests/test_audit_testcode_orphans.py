from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parents[1]
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import AuditTestCodeOrphans as audit  # noqa: E402


def _write(root: Path, rel: str, text: str) -> None:
    target = root / rel
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(text, encoding="utf-8")


class AuditTestCodeOrphansTests(unittest.TestCase):
    def test_synthetic_corpus_reports_zero_orphans_when_all_owned_or_whitelisted(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _write(
                root,
                "Authored/Language/Syntax/Sample.as",
                "/**\n * @summary Sample.\n * @topic Language, Syntax, CoreTest\n */\n\n"
                "/**\n * @begin Basic\n * @summary Basic.\n * @expect Run = 1\n */\n"
                "int Run() { return 1; }\n/** @end */\n",
            )
            _write(
                root,
                "Authored/Unreal/Core/VectorSample.as",
                "/**\n * @summary Vector.\n * @topic Unreal, CoreStructs, Vectors, GameTest\n */\n\n"
                "/**\n * @begin Vec\n * @summary Vec.\n */\n"
                "bool Vec() { return true; }\n/** @end */\n",
            )
            _write(
                root,
                "Authored/Unreal/Core/DeferredSample.as",
                "/**\n * @summary Deferred.\n * @topic Unreal, CoreStructs, Deferred\n */\n\n"
                "/**\n * @begin Later\n * @summary Later.\n */\n"
                "bool Later() { return true; }\n/** @end */\n",
            )
            _write(
                root,
                "TestSuite/Game/SampleSuite.as",
                "class USampleSuite : UAngelscriptTestSuite {}\n",
            )

            summary = audit.audit_testcode_root(root)
            self.assertEqual(summary.total_files, 4)
            self.assertEqual(summary.total_blocks, 3)
            self.assertEqual(summary.whitelisted_blocks, 1)
            self.assertEqual(summary.orphans, ())
            self.assertEqual(summary.legacy_tag_violations, ())

    def test_detects_missing_tier_topic_and_legacy_host_tags(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _write(
                root,
                "Authored/Language/Syntax/Orphan.as",
                "/**\n * @summary Orphan.\n * @topic Language, Syntax\n */\n\n"
                "/**\n * @begin Unowned\n * @summary Unowned.\n */\n"
                "int Run() { return 0; }\n/** @end */\n",
            )
            _write(
                root,
                "Authored/Containers/TArray/Legacy.as",
                "/**\n * @summary Legacy.\n * @topic Containers, TArray, GameHost, Positive\n */\n\n"
                "/**\n * @begin Old\n * @summary Old.\n */\n"
                "bool Old() { return true; }\n/** @end */\n",
            )

            summary = audit.audit_testcode_root(root)
            self.assertEqual(len(summary.orphans), 2)
            self.assertEqual(len(summary.legacy_tag_violations), 1)

    def test_live_testcode_corpus_has_zero_orphans_and_zero_legacy_tags(self) -> None:
        testcode_root = TOOLS_DIR.parent / "TestCode"
        summary = audit.audit_testcode_root(testcode_root)
        self.assertGreaterEqual(summary.total_files, 3300)
        self.assertEqual(summary.legacy_tag_violations, (), f"Legacy tag violations: {summary.legacy_tag_violations[:5]}")
        self.assertEqual(summary.orphans, (), f"Orphans found: {summary.orphans[:5]}")


if __name__ == "__main__":
    unittest.main()
