from __future__ import annotations

import sys
import unittest
from pathlib import Path

TOOL_ROOT = Path(__file__).resolve().parents[1]
AUTHOR_ROOT = TOOL_ROOT.parents[1] / "TestCode" / "Authored"
TARRAY_ROOT = AUTHOR_ROOT / "Containers" / "TArray"
sys.path.insert(0, str(TOOL_ROOT))

from angelscript_test_codegen.container_parser import parse_source_file
from angelscript_test_codegen.model import SourceInput

PURE_JIT_FILES = (
    "Add.as",
    "AppendAndInsert.as",
    "Remove.as",
    "OrderAndSort.as",
    "QueryAndIndex.as",
    "CapacityAndCopy.as",
    "IteratorsAndForeach.as",
    "Advance.as",
)

FORBIDDEN_IN_PURE_JIT = (
    b"UCLASS(",
    b"USTRUCT(",
    b"UPROPERTY(",
    b"UFUNCTION(",
    b"UObject",
)


def _parse_tarray(path: Path):
    rel = path.relative_to(AUTHOR_ROOT).as_posix()
    file_tag = rel[: -len(".as")]
    return parse_source_file(
        SourceInput(
            full_path=path,
            relative_path=rel,
            file_tag=file_tag,
            output_relative_path=f"{file_tag}.generated.cpp",
            content=path.read_bytes(),
            content_sha256="",
            symbol_suffix="",
        )
    )


class TArrayAuthoredCorpusTests(unittest.TestCase):
    def test_pure_jit_files_exist_and_have_no_uobject_pollution(self) -> None:
        for name in PURE_JIT_FILES:
            path = TARRAY_ROOT / name
            self.assertTrue(path.is_file(), f"Missing pure JIT TArray file: {name}")
            parsed = _parse_tarray(path)
            self.assertIn("JIT", parsed.topics, f"{name} must carry @topic JIT")
            self.assertIn("GameTest", parsed.topics, f"{name} must carry @topic GameTest")
            for version in parsed.versions:
                for forbidden in FORBIDDEN_IN_PURE_JIT:
                    self.assertNotIn(
                        forbidden,
                        version.clean_source,
                        f"{name}::{version.tag} contains forbidden {forbidden!r} in pure JIT block",
                    )

    def test_uobject_and_roundtrip_files_exist(self) -> None:
        uobj = _parse_tarray(TARRAY_ROOT / "UObjectAndProperties.as")
        self.assertIn("UObject", uobj.topics)
        self.assertIn("GameTest", uobj.topics)
        self.assertNotIn("Positive", uobj.topics)
        self.assertNotIn("CompileFail", uobj.topics)
        self.assertNotIn("RuntimeFail", uobj.topics)
        rt = _parse_tarray(TARRAY_ROOT / "RoundTrip.as")
        self.assertIn("RoundTrip", rt.topics)
        self.assertIn("UObject", rt.topics)

    def test_failure_subdirectories_are_single_file_per_case(self) -> None:
        compile_fails = sorted((TARRAY_ROOT / "CompileFail").glob("*.as"))
        runtime_fails = sorted((TARRAY_ROOT / "RuntimeFail").glob("*.as"))
        self.assertEqual(len(compile_fails), 12)
        self.assertEqual(len(runtime_fails), 26)
        for path in compile_fails:
            parsed = _parse_tarray(path)
            self.assertIn("CompileFail", parsed.topics)
            self.assertEqual(len(parsed.versions), 1)
        for path in runtime_fails:
            parsed = _parse_tarray(path)
            self.assertIn("RuntimeFail", parsed.topics)
            self.assertEqual(len(parsed.versions), 1)


if __name__ == "__main__":
    unittest.main()
