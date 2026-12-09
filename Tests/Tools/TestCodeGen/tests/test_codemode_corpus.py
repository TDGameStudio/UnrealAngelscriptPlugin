"""Automated hygiene and metadata consistency tests for Tests/TestCode/Authored/CodeMode/."""

from __future__ import annotations

import re
import unittest
from pathlib import Path

TESTS_ROOT = Path(__file__).resolve().parents[3]
CODEMODE_ROOT = TESTS_ROOT / "TestCode" / "Authored" / "CodeMode"

TIER_EXPECTED_TOPICS = {
    "Shared": "CodeModeBind",
    "Game": "CodeModeGame",
    "Editor": "CodeModeEditor",
}


def _extract_file_topics(text: str) -> set[str]:
    match = re.search(r"/\*\*([\s\S]*?)\*/", text)
    if not match:
        return set()
    topics: set[str] = set()
    for raw_line in match.group(1).splitlines():
        line = re.sub(r"^\s*\*\s?", "", raw_line).strip()
        if line.startswith("@topic "):
            for part in line[len("@topic "):].split(","):
                token = part.strip()
                if token:
                    topics.add(token)
    return topics


class CodeModeCorpusHygieneTests(unittest.TestCase):
    def test_tiered_scripts_match_expected_tier_topic_and_status(self) -> None:
        topic_mismatches: list[str] = []
        status_errors: list[str] = []
        cap_missing_on_pending: list[str] = []

        for tier, expected_topic in TIER_EXPECTED_TOPICS.items():
            tier_dir = CODEMODE_ROOT / tier
            self.assertTrue(tier_dir.is_dir(), f"Missing tier directory: {tier_dir}")
            for script in sorted(tier_dir.rglob("*.as")):
                rel = script.relative_to(CODEMODE_ROOT).as_posix()
                topics = _extract_file_topics(script.read_text(encoding="utf-8", errors="replace"))

                if expected_topic not in topics:
                    topic_mismatches.append(f"{rel} (missing @topic {expected_topic})")

                has_supported = "Status:SupportedNow" in topics
                has_pending = "Status:PendingBind" in topics
                if has_supported == has_pending:
                    status_errors.append(f"{rel} (must have exactly one of Status:SupportedNow or Status:PendingBind)")

                if has_pending and not any(t.startswith("Cap:") for t in topics):
                    cap_missing_on_pending.append(rel)

        self.assertEqual(topic_mismatches, [], f"Folder/topic mismatches ({len(topic_mismatches)}): {topic_mismatches[:10]}")
        self.assertEqual(status_errors, [], f"Invalid Status:* tags ({len(status_errors)}): {status_errors[:10]}")
        self.assertEqual(cap_missing_on_pending, [], f"PendingBind scripts missing Cap:* tag ({len(cap_missing_on_pending)}): {cap_missing_on_pending[:10]}")

    def test_index_markdown_matches_disk_scripts_one_to_one(self) -> None:
        link_re = re.compile(r"\|\s*\[([^\]]+\.as)\]\(([^)]+\.as)\)\s*\|")
        for tier in TIER_EXPECTED_TOPICS:
            tier_dir = CODEMODE_ROOT / tier
            index_path = tier_dir / "Index.md"
            self.assertTrue(index_path.is_file(), f"Missing {index_path}")

            on_disk = {p.relative_to(tier_dir).as_posix() for p in tier_dir.rglob("*.as")}
            index_text = index_path.read_text(encoding="utf-8")
            indexed = {m.group(2) for m in link_re.finditer(index_text)}

            missing_in_index = sorted(on_disk - indexed)
            stale_in_index = sorted(indexed - on_disk)
            self.assertEqual(
                missing_in_index,
                [],
                f"{tier}/Index.md missing {len(missing_in_index)} scripts: {missing_in_index[:10]}",
            )
            self.assertEqual(
                stale_in_index,
                [],
                f"{tier}/Index.md has {len(stale_in_index)} stale links: {stale_in_index[:10]}",
            )

    def test_no_duplicate_script_basenames_across_codemode(self) -> None:
        seen: dict[str, str] = {}
        duplicates: list[str] = []
        for script in sorted(CODEMODE_ROOT.rglob("*.as")):
            rel = script.relative_to(CODEMODE_ROOT).as_posix()
            if script.name in seen:
                duplicates.append(f"{script.name}: {seen[script.name]} vs {rel}")
            else:
                seen[script.name] = rel
        self.assertEqual(duplicates, [], f"Duplicate CodeMode basenames: {duplicates[:10]}")


if __name__ == "__main__":
    unittest.main()
