"""Semantic quality & anti-scaffold gate for hand-authored Tests/TestCode/Authored/ corpus.

Ensures hand-authored .as files under Tests/TestCode/Authored/ represent real,
topic-relevant AngelScript code rather than bulk-stamped numbered template
scaffolds (e.g. FT1_*_Data, UW3_*, UCC_*, AHR_*, DBG_*, Diag_*_AS*, etc.).
"""

from __future__ import annotations

import pathlib
import re
import unittest

AUTHORED_ROOT = pathlib.Path(__file__).resolve().parents[3] / "TestCode" / "Authored"

SYNTHETIC_SCAFFOLD_PATTERN = re.compile(
    r"\b(?:"
    r"[FCUA]T\d+_|"
    r"[FCUA]W\d+_\d+_|"
    r"[FCUA]CC_\d+_|"
    r"Verify_CC_\d+_|"
    r"AHR_\d+_|"
    r"F?DBG_\d+_|"
    r"Diag_\d+_AS\d+_|"
    r"F?REG_\d+_|"
    r"F?CLI_\d+_|"
    r"JIT_\d+_|"
    r"(?:COV|NAV|PERF|MFS|MC|MM|FRW|RW|RT|SDK|MOD|TF|ED|GP|DUMP)_\d+_|"
    r"[FCUA](?:COV|NAV|PERF|MFS|MC|MM|RW|RT|SDK|MOD|TF|ED|GP|DUMP)_\d+_|"
    r"Run_(?:T\d+|JIT|REG|CLI|COV|NAV|PERF|MFS|MC|MM|RW|RT|SDK|MOD|TF|ED|GP|DUMP)_\d+_|"
    r"Verify_(?:PERF|JIT|CC)_\d+_|"
    r"[FCUA]U[DF]_\d+_|"
    r"Verify_U[DF]_\d+_|"
    r"InvalidSpecifier_\d+"
    r")"
)


class AuthoredSemanticQualityTests(unittest.TestCase):
    def test_no_synthetic_numbered_scaffold_files_in_authored_corpus(self) -> None:
        authored_root = AUTHORED_ROOT
        self.assertTrue(authored_root.is_dir(), f"Missing authored root: {authored_root}")
        as_files = sorted(authored_root.rglob("*.as"))
        self.assertGreater(len(as_files), 1000)
        offenders: list[str] = []
        for as_file in as_files:
            text = as_file.read_text(encoding="utf-8", errors="ignore")
            rel = as_file.relative_to(authored_root).as_posix()
            match = SYNTHETIC_SCAFFOLD_PATTERN.search(text)
            if match is not None:
                offenders.append(f"{rel} ({match.group(0)})")
        self.assertEqual(
            offenders,
            [],
            f"Found {len(offenders)} synthetic numbered scaffold files in Authored/ "
            f"(first 10: {offenders[:10]})",
        )


if __name__ == "__main__":
    unittest.main()
