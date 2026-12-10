from __future__ import annotations

import re
import tempfile
import unittest
from pathlib import Path
from typing import Iterable

TOOL_ROOT = Path(__file__).resolve().parents[1]
AUTHOR_ROOT = TOOL_ROOT.parents[1] / "TestCode" / "Authored"

# Populated incrementally as Phases 3-9 migrate each authored directory.
ORGANIZED_AUTHORED_DIRS: tuple[str, ...] = (
    "Containers/TArray",
    "Containers/TMap",
    "Containers/TSet",
    "Containers/TOptional",
    "Containers/TObjectPtr",
    "Containers/TSoftObjectPtr",
    "Containers/TWeakObjectPtr",
    "Containers/TSubclassOf",
    "Containers/SoftObjectPath",
    "Diagnostics",
    "Performance",
    "Language",
    "Unreal",
    "CodeMode",
    "HotReload",
    "Debugger",
)

ALLOWED_HEADER_TAGS: frozenset[str] = frozenset(
    {
        "@summary",
        "@topic",
        "@begin",
        "@parent",
        "@end",
        "@expect",
    }
)

ALLOWED_INLINE_TAGS: frozenset[str] = frozenset(
    {
        "@point",
        "@breakpoint",
        "@range-begin",
        "@range-end",
    }
)

_TAG_PATTERN = re.compile(r"(?:^|(?<=\s))(@[A-Za-z][A-Za-z0-9_-]*)")
_LEADING_TAG_PATTERN = re.compile(r"^(@[A-Za-z][A-Za-z0-9_-]*)")
_TOC_LINE_PATTERN = re.compile(r"^[A-Za-z0-9_.-]+\s*//")
_DOC_COMMENT_PATTERN = re.compile(r"/\*\*.*?\*/", re.DOTALL)


def _normalize_lines(text: str) -> list[str]:
    if text.startswith("\ufeff"):
        text = text[1:]
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    return text.split("\n")


def _strip_doc_prefix(line: str) -> str:
    stripped = line.strip()
    if stripped.startswith("*"):
        stripped = stripped[1:]
        if stripped.startswith(" "):
            stripped = stripped[1:]
    return stripped.strip()


def _count_blank_lines(lines: list[str], start_index: int) -> tuple[int, int]:
    index = start_index
    while index < len(lines) and lines[index].strip() == "":
        index += 1
    return index - start_index, index


def _validate_header_block(
    lines: list[str],
    start_index: int,
    *,
    is_file_header: bool,
    source_name: str,
    violations: list[str],
) -> int | None:
    if start_index >= len(lines) or lines[start_index].strip() != "/**":
        line_no = start_index + 1
        violations.append(
            f"{source_name}:{line_no}: expected standalone '/**' opening a metadata header."
        )
        return None

    topic_line_count = 0
    index = start_index + 1
    while index < len(lines):
        raw_line = lines[index]
        if raw_line.strip() == "*/":
            if topic_line_count > 1:
                violations.append(
                    f"{source_name}:{start_index + 1}: header has {topic_line_count} @topic lines; "
                    "use a single comma-separated @topic line."
                )
            return index

        content = _strip_doc_prefix(raw_line)
        line_no = index + 1

        if is_file_header and content and not content.startswith("@"):
            if _TOC_LINE_PATTERN.match(content):
                violations.append(
                    f"{source_name}:{line_no}: redundant 'Name // summary' TOC line in file header."
                )

        leading_tag = _LEADING_TAG_PATTERN.match(content)
        if leading_tag:
            tag = leading_tag.group(1)
            if tag not in ALLOWED_HEADER_TAGS:
                violations.append(
                    f"{source_name}:{line_no}: disallowed header tag '{tag}'."
                )

        if content == "@topic" or content.startswith("@topic ") or content.startswith("@topic\t"):
            topic_line_count += 1
            topic_value = content[len("@topic") :].strip()
            if not topic_value or any(not part.strip() for part in topic_value.split(",")):
                violations.append(
                    f"{source_name}:{line_no}: @topic must contain non-empty comma-separated items."
                )

        index += 1

    violations.append(
        f"{source_name}:{start_index + 1}: unterminated metadata header (missing standalone '*/')."
    )
    return None


def _validate_body_doc_comments(
    lines: list[str],
    body_start: int,
    body_end: int,
    *,
    source_name: str,
    violations: list[str],
) -> None:
    if body_start >= body_end:
        return
    body_text = "\n".join(lines[body_start:body_end])
    for comment_match in _DOC_COMMENT_PATTERN.finditer(body_text):
        comment_text = comment_match.group(0)
        comment_start_line = body_start + 1 + body_text.count("\n", 0, comment_match.start())
        inner = comment_text[3:-2]
        for offset_line, raw_part in enumerate(inner.split("\n")):
            content = _strip_doc_prefix(raw_part)
            for tag_match in _TAG_PATTERN.finditer(content):
                tag = tag_match.group(1)
                if tag not in ALLOWED_INLINE_TAGS:
                    violations.append(
                        f"{source_name}:{comment_start_line + offset_line}: "
                        f"disallowed inline doc tag '{tag}' in code body."
                    )


def validate_authored_text(text: str, source_name: str = "<memory>") -> list[str]:
    """Validate an organized authored .as fixture against tag and formatting hygiene rules."""
    violations: list[str] = []
    lines = _normalize_lines(text)

    _, index = _count_blank_lines(lines, 0)
    if index >= len(lines):
        violations.append(f"{source_name}:1: authored file is empty.")
        return violations

    file_header_close = _validate_header_block(
        lines,
        index,
        is_file_header=True,
        source_name=source_name,
        violations=violations,
    )
    if file_header_close is None:
        return violations

    blank_count, index = _count_blank_lines(lines, file_header_close + 1)
    if index < len(lines) and blank_count != 1:
        violations.append(
            f"{source_name}:{file_header_close + 1}: expected exactly 1 blank line after file header '*/', "
            f"found {blank_count}."
        )

    while index < len(lines):
        case_header_close = _validate_header_block(
            lines,
            index,
            is_file_header=False,
            source_name=source_name,
            violations=violations,
        )
        if case_header_close is None:
            break

        body_start = case_header_close + 1
        end_index = body_start
        while end_index < len(lines) and lines[end_index].strip() != "/** @end */":
            end_index += 1

        if end_index >= len(lines):
            violations.append(
                f"{source_name}:{body_start + 1}: missing standalone '/** @end */' marker."
            )
            break

        _validate_body_doc_comments(
            lines,
            body_start,
            end_index,
            source_name=source_name,
            violations=violations,
        )

        blank_count, next_index = _count_blank_lines(lines, end_index + 1)
        if next_index < len(lines) and blank_count != 1:
            violations.append(
                f"{source_name}:{end_index + 1}: expected exactly 1 blank line after '/** @end */', "
                f"found {blank_count}."
            )
        index = next_index

    return violations


def validate_authored_file(path: Path, author_root: Path = AUTHOR_ROOT) -> list[str]:
    try:
        display_name = path.relative_to(author_root).as_posix()
    except ValueError:
        display_name = path.as_posix()
    return validate_authored_text(path.read_text(encoding="utf-8"), source_name=display_name)


def validate_organized_directories(
    dirs: Iterable[str] = ORGANIZED_AUTHORED_DIRS,
    author_root: Path = AUTHOR_ROOT,
) -> list[str]:
    violations: list[str] = []
    for relative_dir in dirs:
        target_dir = author_root / Path(relative_dir)
        if not target_dir.is_dir():
            violations.append(f"{relative_dir}: organized directory does not exist under {author_root}.")
            continue
        as_files = sorted(target_dir.rglob("*.as"))
        if not as_files:
            violations.append(f"{relative_dir}: organized directory contains no .as files.")
            continue
        for as_file in as_files:
            violations.extend(validate_authored_file(as_file, author_root=author_root))
    return violations


class AuthoredHygieneSelfTests(unittest.TestCase):
    def test_valid_organized_file_passes(self) -> None:
        source = (
            "/**\n"
            " * @summary Clean organized container fixture.\n"
            " * @topic Containers, TArray, GameTest, JIT\n"
            " */\n"
            "\n"
            "/**\n"
            " * @begin FirstCase\n"
            " * @summary First test case with inline annotations.\n"
            " * @topic Containers, TArray\n"
            " */\n"
            "bool FirstCase(AActor@ Actor)\n"
            "{\n"
            "    int32 Value = /** @point init */1;\n"
            "    /** @breakpoint check */return /** @range-begin expr */Value == 1/** @range-end expr */;\n"
            "}\n"
            "/** @end */\n"
            "\n"
            "/**\n"
            " * @begin SecondCase\n"
            " * @parent FirstCase\n"
            " * @summary Derived case.\n"
            " */\n"
            "bool SecondCase()\n"
            "{\n"
            "    return true;\n"
            "}\n"
            "/** @end */\n"
        )
        self.assertEqual([], validate_authored_text(source, "Containers/TArray/Valid.as"))

    def test_rejects_version_tag_in_headers(self) -> None:
        source = (
            "/**\n"
            " * @version v1\n"
            " * @summary Legacy file header with @version.\n"
            " */\n"
            "\n"
            "/**\n"
            " * @version LegacyCase\n"
            " * @summary Legacy case header with @version.\n"
            " */\n"
            "int LegacyCase() { return 0; }\n"
            "/** @end */\n"
        )
        violations = validate_authored_text(source, "LegacyVersion.as")
        self.assertEqual(2, len(violations))
        self.assertTrue(all("@version" in item for item in violations))

    def test_rejects_legacy_pseudo_tags_in_headers(self) -> None:
        legacy_tags = ("@Kind", "@Covers", "@Inputs", "@Return", "@Param", "@Boundary", "@function")
        for legacy_tag in legacy_tags:
            with self.subTest(tag=legacy_tag):
                source = (
                    "/**\n"
                    " * @summary File summary.\n"
                    f" * {legacy_tag} LegacyValue\n"
                    " */\n"
                    "\n"
                    "/**\n"
                    " * @begin CaseA\n"
                    " * @summary Case summary.\n"
                    " */\n"
                    "int CaseA() { return 1; }\n"
                    "/** @end */\n"
                )
                violations = validate_authored_text(source, "LegacyTag.as")
                self.assertEqual(1, len(violations))
                self.assertIn(legacy_tag, violations[0])

    def test_rejects_disallowed_tag_in_body_doc_comment(self) -> None:
        source = (
            "/**\n"
            " * @summary Body doc comment check.\n"
            " */\n"
            "\n"
            "/**\n"
            " * @begin CaseA\n"
            " * @summary Case summary.\n"
            " */\n"
            "/** @Param x Bad legacy tag in body */\n"
            "int CaseA(int x) { return x; }\n"
            "/** @end */\n"
        )
        violations = validate_authored_text(source, "BodyTag.as")
        self.assertEqual(1, len(violations))
        self.assertIn("@Param", violations[0])

    def test_rejects_toc_name_double_slash_summary_in_file_header(self) -> None:
        source = (
            "/**\n"
            " * @summary File with redundant TOC.\n"
            " * @topic Containers, TArray\n"
            " *\n"
            " * AddAndOrder // Add appends int32 values in insertion order.\n"
            " */\n"
            "\n"
            "/**\n"
            " * @begin AddAndOrder\n"
            " * @summary Add appends int32 values in insertion order.\n"
            " */\n"
            "bool AddAndOrder() { return true; }\n"
            "/** @end */\n"
        )
        violations = validate_authored_text(source, "RedundantToc.as")
        self.assertEqual(1, len(violations))
        self.assertIn("TOC", violations[0])

    def test_requires_single_blank_line_after_file_header(self) -> None:
        zero_blank = (
            "/**\n"
            " * @summary Missing blank line after file header.\n"
            " */\n"
            "/**\n"
            " * @begin CaseA\n"
            " * @summary Case summary.\n"
            " */\n"
            "int CaseA() { return 1; }\n"
            "/** @end */\n"
        )
        zero_violations = validate_authored_text(zero_blank, "ZeroBlankHeader.as")
        self.assertEqual(1, len(zero_violations))
        self.assertIn("found 0", zero_violations[0])

        two_blanks = (
            "/**\n"
            " * @summary Too many blank lines after file header.\n"
            " */\n"
            "\n"
            "\n"
            "/**\n"
            " * @begin CaseA\n"
            " * @summary Case summary.\n"
            " */\n"
            "int CaseA() { return 1; }\n"
            "/** @end */\n"
        )
        two_violations = validate_authored_text(two_blanks, "TwoBlankHeader.as")
        self.assertEqual(1, len(two_violations))
        self.assertIn("found 2", two_violations[0])

    def test_requires_single_blank_line_after_end_marker_except_eof(self) -> None:
        zero_blank = (
            "/**\n"
            " * @summary Missing blank line after @end.\n"
            " */\n"
            "\n"
            "/**\n"
            " * @begin CaseA\n"
            " * @summary First case.\n"
            " */\n"
            "int CaseA() { return 1; }\n"
            "/** @end */\n"
            "/**\n"
            " * @begin CaseB\n"
            " * @summary Second case.\n"
            " */\n"
            "int CaseB() { return 2; }\n"
            "/** @end */\n"
        )
        zero_violations = validate_authored_text(zero_blank, "ZeroBlankEnd.as")
        self.assertEqual(1, len(zero_violations))
        self.assertIn("/** @end */", zero_violations[0])
        self.assertIn("found 0", zero_violations[0])

        two_blanks = (
            "/**\n"
            " * @summary Extra blank line after @end.\n"
            " */\n"
            "\n"
            "/**\n"
            " * @begin CaseA\n"
            " * @summary First case.\n"
            " */\n"
            "int CaseA() { return 1; }\n"
            "/** @end */\n"
            "\n"
            "\n"
            "/**\n"
            " * @begin CaseB\n"
            " * @summary Second case.\n"
            " */\n"
            "int CaseB() { return 2; }\n"
            "/** @end */\n"
        )
        two_violations = validate_authored_text(two_blanks, "TwoBlankEnd.as")
        self.assertEqual(1, len(two_violations))
        self.assertIn("/** @end */", two_violations[0])
        self.assertIn("found 2", two_violations[0])

    def test_rejects_multiple_topic_lines_in_header(self) -> None:
        multi_topic_file_header = (
            "/**\n"
            " * @summary Multi-line topics in file header.\n"
            " * @topic Containers\n"
            " * @topic TArray\n"
            " */\n"
            "\n"
            "/**\n"
            " * @begin CaseA\n"
            " * @summary Multi-line topics in case header.\n"
            " * @topic Containers\n"
            " * @topic TArray\n"
            " */\n"
            "int CaseA() { return 1; }\n"
            "/** @end */\n"
        )
        violations = validate_authored_text(multi_topic_file_header, "MultiTopic.as")
        self.assertEqual(2, len(violations))
        self.assertTrue(all("@topic" in item for item in violations))

    def test_validate_organized_directories_helper(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            good_dir = root / "Containers" / "Good"
            good_dir.mkdir(parents=True)
            (good_dir / "Clean.as").write_text(
                "/**\n"
                " * @summary Clean file.\n"
                " * @topic Containers, Good\n"
                " */\n"
                "\n"
                "/**\n"
                " * @begin Clean\n"
                " * @summary Clean case.\n"
                " */\n"
                "int Clean() { return 1; }\n"
                "/** @end */\n",
                encoding="utf-8",
            )
            self.assertEqual([], validate_organized_directories(("Containers/Good",), author_root=root))

            bad_dir = root / "Containers" / "Bad"
            bad_dir.mkdir(parents=True)
            (bad_dir / "Dirty.as").write_text(
                "/**\n"
                " * @version v1\n"
                " * @summary Dirty file.\n"
                " */\n"
                "/**\n"
                " * @begin Dirty\n"
                " * @summary Dirty case.\n"
                " */\n"
                "int Dirty() { return 0; }\n"
                "/** @end */\n",
                encoding="utf-8",
            )
            violations = validate_organized_directories(("Containers/Bad",), author_root=root)
            self.assertEqual(2, len(violations))


class OrganizedAuthoredHygieneTests(unittest.TestCase):
    def test_organized_authored_directories_are_hygienic(self) -> None:
        violations = validate_organized_directories(ORGANIZED_AUTHORED_DIRS, author_root=AUTHOR_ROOT)
        self.assertEqual([], violations, "\n".join(violations))


if __name__ == "__main__":
    unittest.main()
