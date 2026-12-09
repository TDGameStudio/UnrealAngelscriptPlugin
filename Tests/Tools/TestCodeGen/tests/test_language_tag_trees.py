from __future__ import annotations

import sys
import unittest
from pathlib import Path

TOOL_ROOT = Path(__file__).resolve().parents[1]
AUTHOR_ROOT = TOOL_ROOT.parents[1] / "TestCode" / "Authored"
sys.path.insert(0, str(TOOL_ROOT))

from test_authored_hygiene import AUTHOR_ROOT, validate_organized_directories


class LanguageTagTreeTests(unittest.TestCase):
    def test_every_language_author_matches_unified_hygiene(self) -> None:
        violations = validate_organized_directories(("Language",), author_root=AUTHOR_ROOT)
        self.assertEqual([], violations, "\n".join(violations))


if __name__ == "__main__":
    unittest.main()
