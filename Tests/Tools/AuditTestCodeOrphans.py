"""File-and-block orphan audit gate for Tests/TestCode/.

Accounts for every `.as` file under `Tests/TestCode/` (`Authored/`, `Generated/`,
`TestSuite/`) and every `@begin` case block inside `Authored/` and `Generated/`.

Ownership rules mirror the active C++ and script runners:
  - `TestSuite/Game/`          -> `AngelscriptGameTests` (`ScriptTestSuiteRunnerTests`)
  - `TestSuite/Editor/`        -> Editor TestSuite runner (`EditorTest` tier)
  - `Authored/CodeMode/`       -> `RunCodeModeTests` / `CodeModeEvalAndGuardTests`
  - `Authored/Containers/`     -> `AngelscriptGameTests` (`AuthoredContainerTests`)
  - `Authored/HotReload/`      -> `AngelscriptGameTests` (`AuthoredHotReloadTests`)
  - `Authored/Performance/`    -> `RunPerfTests` / `RunFullPerfSuite`
  - `Authored/Diagnostics/`    -> `AngelscriptRuntimeTests` / `AngelscriptCoreTests` diagnostics suites
  - `Authored/Debugger/`       -> `AngelscriptRuntimeTests` DAP debugger suites
  - `Authored/Language/`:
      - `@topic CoreTest`      -> `AngelscriptCoreTests` (`AuthoredLanguageCompileGateTests`)
      - `@topic RuntimeTest`   -> `AngelscriptRuntimeTests` (`AuthoredLanguageRuntimeExecutionTests`)
  - `Authored/Unreal/`:
      - `Unreal/Core/` (`CoreStructs` + `GameTest`) -> `AngelscriptGameTests` (9 semantic families + CompileFail)
      - `Unreal/RoundTrip/` (`RoundTrip` + `GameTest`) -> `AngelscriptGameTests` (`Authored.Unreal.RoundTrip`)
      - Non-Core `Unreal/` (`GameTest` / `RuntimeTest`) -> `AngelscriptGameTests` / `AngelscriptRuntimeTests`
  - `Generated/`               -> `Generated` matrix suites (`AngelscriptCoreTests` / `AngelscriptRuntimeTests` / `AngelscriptGameTests`)
  - Explicit whitelists        -> `@topic ManualOnly` or `@topic Deferred`

Usage:
  python AuditTestCodeOrphans.py [--json <path>] [--report-only]
"""

from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable

TOOLS_DIR = Path(__file__).resolve().parent
TESTCODEGEN_DIR = TOOLS_DIR / "TestCodeGen"
if str(TESTCODEGEN_DIR) not in sys.path:
    sys.path.insert(0, str(TESTCODEGEN_DIR))

from angelscript_test_codegen.container_parser import parse_source_file  # noqa: E402
from angelscript_test_codegen.model import CodegenError, SourceInput  # noqa: E402

CORE_STRUCT_FAMILIES: frozenset[str] = frozenset(
    {
        "Vectors",
        "RotatorsAndQuats",
        "TransformsAndMatrices",
        "Geometry",
        "Colors",
        "MathAndPrimitives",
        "StringsAndFormatting",
        "TimeAndGuid",
        "PlatformAndIO",
    }
)

WHITELIST_TOPICS: frozenset[str] = frozenset({"ManualOnly", "Deferred"})
TIER_TOPICS: frozenset[str] = frozenset({"CoreTest", "RuntimeTest", "GameTest", "EditorTest"})
FORBIDDEN_LEGACY_TOPICS: frozenset[str] = frozenset(
    {"CoreHost", "BindHost", "GameHost", "EditorHost", "Positive"}
)


@dataclass(frozen=True)
class OrphanEntry:
    relative_path: str
    case_tag: str | None
    reason: str


@dataclass(frozen=True)
class AuditSummary:
    total_files: int
    total_blocks: int
    owner_file_counts: dict[str, int]
    owner_block_counts: dict[str, int]
    whitelisted_blocks: int
    orphans: tuple[OrphanEntry, ...]
    legacy_tag_violations: tuple[OrphanEntry, ...]


def classify_authored_block(
    rel_posix: str,
    file_topics: frozenset[str],
    block_topics: frozenset[str],
) -> tuple[str | None, str | None]:
    """Return `(owner_name, orphan_reason)` for one `@begin` block in `Authored/`."""
    effective = file_topics | block_topics
    if effective & WHITELIST_TOPICS:
        return ("Whitelisted", None)

    parts = rel_posix.split("/")
    # parts[0] == "Authored"
    domain = parts[1] if len(parts) > 1 else ""

    if domain == "CodeMode":
        return ("CodeMode", None)
    if domain == "Containers":
        if "GameTest" in effective or "EditorTest" in effective:
            return ("Containers", None)
        return (None, "Containers block missing GameTest/EditorTest tier topic")
    if domain == "HotReload":
        if "GameTest" in effective or "RuntimeTest" in effective:
            return ("HotReload", None)
        return (None, "HotReload block missing GameTest/RuntimeTest tier topic")
    if domain == "Performance":
        return ("Performance", None)
    if domain == "Diagnostics":
        return ("Diagnostics", None)
    if domain == "Debugger":
        return ("Debugger", None)
    if domain == "Language":
        if "CoreTest" in effective:
            return ("Language.Core", None)
        if "RuntimeTest" in effective:
            return ("Language.Runtime", None)
        if "GameTest" in effective:
            return ("Language.Game", None)
        return (None, "Language block missing CoreTest/RuntimeTest/GameTest tier topic")
    if domain == "Unreal":
        sub = parts[2] if len(parts) > 2 else ""
        if sub == "Core":
            if "CompileFail" in effective or "RuntimeFail" in effective:
                if "GameTest" in effective or "RuntimeTest" in effective:
                    return ("Unreal.Core.Negative", None)
                return (None, "Unreal/Core negative block missing GameTest/RuntimeTest")
            if "CoreStructs" in effective and (effective & CORE_STRUCT_FAMILIES) and "GameTest" in effective:
                return ("Unreal.Core.Family", None)
            return (None, "Unreal/Core positive block missing CoreStructs + semantic family + GameTest")
        if sub == "RoundTrip":
            if "RoundTrip" in effective and "GameTest" in effective:
                return ("Unreal.RoundTrip", None)
            return (None, "Unreal/RoundTrip block missing RoundTrip + GameTest")
        if effective & TIER_TOPICS:
            return ("Unreal.NonCore", None)
        return (None, "Unreal non-Core block missing tier topic (CoreTest/RuntimeTest/GameTest/EditorTest)")

    return (None, f"Unrecognized Authored domain '{domain}'")


def audit_testcode_root(testcode_root: Path) -> AuditSummary:
    """Audit all `.as` files under `testcode_root`."""
    as_files = sorted(testcode_root.rglob("*.as"))
    owner_file_counts: Counter[str] = Counter()
    owner_block_counts: Counter[str] = Counter()
    whitelisted_blocks = 0
    total_blocks = 0
    orphans: list[OrphanEntry] = []
    legacy_violations: list[OrphanEntry] = []

    for path in as_files:
        rel_posix = path.relative_to(testcode_root).as_posix()
        top = rel_posix.split("/", 1)[0]

        if top == "TestSuite":
            sub = rel_posix.split("/")[1] if "/" in rel_posix else ""
            owner = f"TestSuite.{sub}" if sub in ("Game", "Editor") else None
            if owner is None:
                orphans.append(OrphanEntry(rel_posix, None, "TestSuite file outside Game/ or Editor/"))
            else:
                owner_file_counts[owner] += 1
            continue

        if top == "Generated":
            raw = path.read_bytes()
            src = SourceInput(path, rel_posix, rel_posix[:-3], rel_posix, raw, "", "")
            try:
                parsed = parse_source_file(src)
            except CodegenError as exc:
                orphans.append(OrphanEntry(rel_posix, None, f"Parse error: {exc}"))
                continue
            owner_file_counts["Generated"] += 1
            owner_block_counts["Generated"] += len(parsed.versions)
            total_blocks += len(parsed.versions)
            continue

        if top == "Authored":
            raw = path.read_bytes()
            src = SourceInput(path, rel_posix, rel_posix[:-3], rel_posix, raw, "", "")
            try:
                parsed = parse_source_file(src)
            except CodegenError as exc:
                orphans.append(OrphanEntry(rel_posix, None, f"Parse error: {exc}"))
                continue

            file_topics = frozenset(parsed.topics)
            legacy_file = sorted(file_topics & FORBIDDEN_LEGACY_TOPICS)
            if legacy_file:
                legacy_violations.append(
                    OrphanEntry(rel_posix, None, f"Forbidden legacy file topic(s): {', '.join(legacy_file)}")
                )

            if not parsed.versions:
                orphans.append(OrphanEntry(rel_posix, None, "Authored file contains zero @begin blocks"))
                continue

            file_owners: set[str] = set()
            for version in parsed.versions:
                total_blocks += 1
                block_topics = frozenset(version.topics)
                legacy_block = sorted(block_topics & FORBIDDEN_LEGACY_TOPICS)
                if legacy_block:
                    legacy_violations.append(
                        OrphanEntry(
                            rel_posix,
                            version.tag,
                            f"Forbidden legacy block topic(s): {', '.join(legacy_block)}",
                        )
                    )
                owner, reason = classify_authored_block(rel_posix, file_topics, block_topics)
                if owner is None:
                    orphans.append(OrphanEntry(rel_posix, version.tag, reason or "Unowned block"))
                else:
                    owner_block_counts[owner] += 1
                    file_owners.add(owner)
                    if owner == "Whitelisted":
                        whitelisted_blocks += 1

            for owner in sorted(file_owners):
                owner_file_counts[owner] += 1
            continue

        orphans.append(OrphanEntry(rel_posix, None, f"File outside Authored/, Generated/, or TestSuite/ ('{top}')"))

    return AuditSummary(
        total_files=len(as_files),
        total_blocks=total_blocks,
        owner_file_counts=dict(sorted(owner_file_counts.items())),
        owner_block_counts=dict(sorted(owner_block_counts.items())),
        whitelisted_blocks=whitelisted_blocks,
        orphans=tuple(orphans),
        legacy_tag_violations=tuple(legacy_violations),
    )


def main(argv: Iterable[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Audit Tests/TestCode/ for unowned orphan .as files and @begin blocks.")
    parser.add_argument(
        "--root",
        type=Path,
        default=TOOLS_DIR.parent / "TestCode",
        help="Path to Tests/TestCode root directory.",
    )
    parser.add_argument("--json", type=Path, default=None, help="Optional JSON report output path.")
    parser.add_argument("--report-only", action="store_true", help="Exit 0 even if orphans are found.")
    args = parser.parse_args(list(argv) if argv is not None else None)

    summary = audit_testcode_root(args.root)
    print(f"TestCode Orphan Audit: {summary.total_files} files, {summary.total_blocks} @begin blocks")
    print("Files by owner:")
    for owner, count in summary.owner_file_counts.items():
        blocks = summary.owner_block_counts.get(owner, 0)
        print(f"  {owner:24s}: {count:5d} files, {blocks:5d} blocks")
    print(f"Whitelisted blocks (ManualOnly/Deferred): {summary.whitelisted_blocks}")
    print(f"Orphans: {len(summary.orphans)}")
    print(f"Legacy tag violations: {len(summary.legacy_tag_violations)}")

    for entry in summary.orphans[:30]:
        loc = f"{entry.relative_path}::{entry.case_tag}" if entry.case_tag else entry.relative_path
        print(f"  [ORPHAN] {loc} -> {entry.reason}")
    for entry in summary.legacy_tag_violations[:30]:
        loc = f"{entry.relative_path}::{entry.case_tag}" if entry.case_tag else entry.relative_path
        print(f"  [LEGACY] {loc} -> {entry.reason}")

    if args.json is not None:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        payload = {
            "total_files": summary.total_files,
            "total_blocks": summary.total_blocks,
            "owner_file_counts": summary.owner_file_counts,
            "owner_block_counts": summary.owner_block_counts,
            "whitelisted_blocks": summary.whitelisted_blocks,
            "orphans": [
                {"relative_path": o.relative_path, "case_tag": o.case_tag, "reason": o.reason}
                for o in summary.orphans
            ],
            "legacy_tag_violations": [
                {"relative_path": v.relative_path, "case_tag": v.case_tag, "reason": v.reason}
                for v in summary.legacy_tag_violations
            ],
        }
        args.json.write_text(json.dumps(payload, indent=2), encoding="utf-8")

    if args.report_only:
        return 0
    return 0 if (not summary.orphans and not summary.legacy_tag_violations) else 1


if __name__ == "__main__":
    raise SystemExit(main())
