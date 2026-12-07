"""Regression guard ensuring UHT test-type headers are never duplicated across test tiers."""

from __future__ import annotations

import collections
import pathlib
import re
import unittest

PLUGIN_ROOT = pathlib.Path(__file__).resolve().parents[4]
UHT_HEADER_PATTERN = re.compile(
    r'#include\s+"[^"]+\.generated\.h"|^\s*U(?:CLASS|STRUCT|ENUM|INTERFACE)\s*\(',
    re.MULTILINE,
)


class TestUhtTestHeaderDedup(unittest.TestCase):
    def test_no_duplicate_uht_test_headers_across_tiers(self) -> None:
        roots = [
            PLUGIN_ROOT / "Source" / "AngelscriptTest",
            PLUGIN_ROOT / "Source" / "AngelscriptTestTypes",
            PLUGIN_ROOT / "Tests" / "AngelscriptCoreTests",
            PLUGIN_ROOT / "Tests" / "AngelscriptBindTests",
            PLUGIN_ROOT / "Tests" / "AngelscriptGameTests",
        ]
        by_name: dict[str, list[str]] = collections.defaultdict(list)
        for root in roots:
            if not root.exists():
                continue
            for header in root.rglob("*.h"):
                text = header.read_text(encoding="utf-8", errors="ignore")
                if UHT_HEADER_PATTERN.search(text):
                    by_name[header.name].append(str(header.relative_to(PLUGIN_ROOT)))

        duplicates = {name: paths for name, paths in sorted(by_name.items()) if len(paths) > 1}
        self.assertEqual(
            duplicates,
            {},
            f"Duplicate UHT test-type headers detected across test tiers (consolidate into Source/AngelscriptTestTypes/): {duplicates}",
        )


if __name__ == "__main__":
    unittest.main()
