from __future__ import annotations

import sys
import unittest
from pathlib import Path

TOOL_ROOT = Path(__file__).resolve().parents[1]
REPO_ROOT = TOOL_ROOT.parents[1]
sys.path.insert(0, str(TOOL_ROOT))

from angelscript_test_codegen.container_parser import parse_source_file
from angelscript_test_codegen.model import SourceInput

AUTHOR_ROOT = TOOL_ROOT.parents[1] / "TestCode" / "Authored"


def make_source(relative_path: str, content: bytes, full_path: Path) -> SourceInput:
    file_tag = relative_path[: -len(".as")]
    return SourceInput(
        full_path=full_path,
        relative_path=relative_path,
        file_tag=file_tag,
        output_relative_path=f"{file_tag}.generated.cpp",
        content=content,
        content_sha256="",
        symbol_suffix="",
    )


def parse_author(relative_path: str):
    path = AUTHOR_ROOT / Path(relative_path)
    return parse_source_file(make_source(relative_path, path.read_bytes(), path))


class TArrayAddTypeDirectionTests(unittest.TestCase):
    def test_AddAndOrderFStringParses(self) -> None:
        parsed = parse_author("Containers/TArray/AddAndOrderFString.as")
        self.assertEqual("Containers/TArray/AddAndOrderFString", parsed.source.file_tag)
        self.assertEqual("v1", parsed.format_version)
        parentless = [version for version in parsed.versions if version.parent is None]
        self.assertEqual(1, len(parentless))
        self.assertEqual("AddAndOrderFString", parentless[0].tag)
        self.assertIn(b"TArray<FString>", parentless[0].clean_source)
        self.assertIn(b"Add", parentless[0].clean_source)

    def test_FillByAddParses(self) -> None:
        parsed = parse_author("Containers/TArray/FillByAdd.as")
        self.assertEqual("Containers/TArray/FillByAdd", parsed.source.file_tag)
        parentless = [version for version in parsed.versions if version.parent is None]
        self.assertEqual(1, len(parentless))
        self.assertEqual("FillByAdd", parentless[0].tag)
        self.assertIn(b"TArray<int32>&out", parentless[0].clean_source)

    def test_ReadAddOrderParses(self) -> None:
        parsed = parse_author("Containers/TArray/ReadAddOrder.as")
        parentless = [version for version in parsed.versions if version.parent is None]
        self.assertEqual(1, len(parentless))
        self.assertEqual("ReadAddOrder", parentless[0].tag)
        self.assertIn(b"const TArray<int32>&in", parentless[0].clean_source)

    def test_AppendWithAddParses(self) -> None:
        parsed = parse_author("Containers/TArray/AppendWithAdd.as")
        parentless = [version for version in parsed.versions if version.parent is None]
        self.assertEqual(1, len(parentless))
        self.assertEqual("AppendWithAdd", parentless[0].tag)
        self.assertIn(b"TArray<int32>&inout", parentless[0].clean_source)

    def test_ExistingAddAndOrderControl(self) -> None:
        parsed = parse_author("Containers/TArray/AddAndOrder.as")
        self.assertEqual("Containers/TArray/AddAndOrder", parsed.source.file_tag)
        parentless = [version for version in parsed.versions if version.parent is None]
        self.assertEqual(1, len(parentless))
        self.assertEqual("AddAndOrder", parentless[0].tag)


if __name__ == "__main__":
    unittest.main()
