from __future__ import annotations

import hashlib
import re
import sys
import unittest
from collections import defaultdict
from pathlib import Path

TOOL_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOL_ROOT))

from angelscript_test_codegen.container_parser import parse_source_file
from angelscript_test_codegen.discovery import discover_sources

AUTHORED_ROOT = TOOL_ROOT.parents[1] / "TestCode" / "Authored"

TOKEN_RE = re.compile(
    r'("""[\s\S]*?"""|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|/\*[\s\S]*?\*/|//[^\r\n]*)',
    re.MULTILINE,
)
BAD_REF_QUAL_RE = re.compile(r"&\s*(in|out|inout)\b|&\s*(InOut|In|Out)\s+[A-Za-z_]")
IS_NULL_RE = re.compile(r"(!is|\bis)\s+null\b")
DANGLING_SUMMARY_RE = re.compile(
    r"\b(the|a|an|of|to|in|on|at|for|with|by|from|and|or|as|is|are|that|this|its|their|when|where|which|into|through|over|under|between|after|before|expected|returns|throws)\s*$",
    re.IGNORECASE,
)


def is_compile_fail(file_tag: str, version_tag: str) -> bool:
    ft = file_tag.lower()
    vt = version_tag.lower()
    return "compilefail" in ft or "parsefail" in ft or "compilefail" in vt or "parsefail" in vt


class AuthoredCorpusHygieneTests(unittest.TestCase):
    def test_no_comment_drop_migration_artifacts(self) -> None:
        violations: list[str] = []
        for src in discover_sources(AUTHORED_ROOT):
            if not src.file_tag.startswith("Unreal/"):
                continue
            parsed = parse_source_file(src)
            for ver in parsed.versions:
                text = ver.clean_source.decode("utf-8")
                if "*/\n//\n\n " in text or "*/\r\n//\r\n\r\n " in text:
                    violations.append(f"{src.file_tag}::{ver.tag} (blank-after-slash-comment)")
                    continue
                lines = text.splitlines()
                idx = next((i for i, l in enumerate(lines) if l.strip() == "*/"), -1)
                if idx >= 0 and idx + 1 < len(lines):
                    nxt = lines[idx + 1].strip()
                    if nxt in ("delegate", "event"):
                        violations.append(f"{src.file_tag}::{ver.tag} (bare {nxt} keyword)")
        self.assertEqual([], violations, f"Found comment-drop migration artifacts: {violations[:10]}")

    def test_no_capitalized_reference_qualifiers(self) -> None:
        violations: list[str] = []
        for src in discover_sources(AUTHORED_ROOT):
            text = src.content.decode("utf-8")
            parts = TOKEN_RE.split(text)
            for idx in range(0, len(parts), 2):
                m = BAD_REF_QUAL_RE.search(parts[idx])
                if m:
                    violations.append(f"{src.file_tag} ({m.group(0)})")
                    break
        self.assertEqual([], violations, f"Found capitalized ref qualifiers: {violations[:10]}")

    def test_no_removed_is_null_in_positive_corpus(self) -> None:
        violations: list[str] = []
        for src in discover_sources(AUTHORED_ROOT):
            if not (src.file_tag.startswith("Unreal/") or src.file_tag.startswith("Containers/")):
                continue
            if is_compile_fail(src.file_tag, ""):
                continue
            parsed = parse_source_file(src)
            for ver in parsed.versions:
                if is_compile_fail(src.file_tag, ver.tag):
                    continue
                text = ver.clean_source.decode("utf-8")
                parts = TOKEN_RE.split(text)
                for idx in range(0, len(parts), 2):
                    if IS_NULL_RE.search(parts[idx]):
                        violations.append(f"{src.file_tag}::{ver.tag}")
                        break
        self.assertEqual([], violations, f"Found removed is-null syntax: {violations[:10]}")

    def test_no_truncated_summaries(self) -> None:
        violations: list[str] = []
        for src in discover_sources(AUTHORED_ROOT):
            parsed = parse_source_file(src)
            for ver in parsed.versions:
                s = (ver.summary or "").strip()
                if not s:
                    continue
                if (
                    DANGLING_SUMMARY_RE.search(s)
                    or s.endswith((",", ":", ";", "-", "/"))
                    or (len(s) > 15 and not s.endswith((".", "!", "?", ")", '"', "'", "`", "]")))
                ):
                    violations.append(f"{src.file_tag}::{ver.tag} -> {s!r}")
        self.assertEqual([], violations, f"Found truncated @summary headers: {violations[:10]}")

    def test_no_exact_duplicate_snippets(self) -> None:
        by_hash: dict[str, list[str]] = defaultdict(list)
        for src in discover_sources(AUTHORED_ROOT):
            parsed = parse_source_file(src)
            for ver in parsed.versions:
                h = hashlib.sha256(ver.clean_source.strip()).hexdigest()
                by_hash[h].append(f"{src.file_tag}::{ver.tag}")
        dups = [keys for keys in by_hash.values() if len(keys) > 1]
        self.assertEqual([], dups, f"Found exact duplicate snippets: {dups[:10]}")

    def test_no_legacy_migration_markdown_in_authored_language(self) -> None:
        migration_dir = AUTHORED_ROOT / "Language" / "Migration"
        self.assertFalse(migration_dir.exists(), f"Legacy migration docs still present: {migration_dir}")


if __name__ == "__main__":
    unittest.main()
