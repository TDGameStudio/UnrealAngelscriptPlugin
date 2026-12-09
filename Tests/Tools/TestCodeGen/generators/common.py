"""Shared builders for cohesive, non-fragmented prebaked `.as` test files."""

from __future__ import annotations

import re
from dataclasses import dataclass, field

_ANNOT_NAME_RE = re.compile(r"^[!-~]+$")
_TAG_NAME_RE = re.compile(r"^[A-Za-z][A-Za-z0-9_-]*$")


def _validate_annot_name(name: str) -> str:
    if not name or not _ANNOT_NAME_RE.fullmatch(name):
        raise ValueError(f"Invalid annotation name: {name!r}")
    return name


def annot_point(name: str) -> str:
    """Emit a deterministic inline `@point` marker."""
    return f"/** @point {_validate_annot_name(name)} */"


def annot_breakpoint(name: str) -> str:
    """Emit a deterministic inline `@breakpoint` marker."""
    return f"/** @breakpoint {_validate_annot_name(name)} */"


def annot_range_begin(name: str) -> str:
    """Emit a deterministic inline `@range-begin` marker."""
    return f"/** @range-begin {_validate_annot_name(name)} */"


def annot_range_end(name: str) -> str:
    """Emit a deterministic inline `@range-end` marker."""
    return f"/** @range-end {_validate_annot_name(name)} */"


def annot_range(name: str, text: str) -> str:
    """Wrap `text` in a matched, non-crossing `@range-begin`/`@range-end` span."""
    safe = _validate_annot_name(name)
    return f"/** @range-begin {safe} */{text}/** @range-end {safe} */"


@dataclass(frozen=True)
class PositiveCase:
    """One self-contained function inside a cohesive positive group."""
    name: str
    body_code: str
    expected_expr: str  # e.g. "42" or "true"
    call_expr: str | None = None  # defaults to f"{name}()"


@dataclass(frozen=True)
class PositiveGroup:
    """A cohesive `@begin` version block with shared helpers + cases + `int VerifyGroup()`."""
    version_tag: str
    summary: str
    cases: tuple[PositiveCase, ...]
    helpers_code: str = ""
    extra_topics: tuple[str, ...] = ()
    dual_opt_parity: bool = False


@dataclass(frozen=True)
class NegativeCase:
    """One `@begin` version block expected to fail compilation or throw at runtime."""
    version_tag: str
    summary: str
    source_code: str
    extra_topics: tuple[str, ...] = ()


@dataclass(frozen=True)
class VersionNode:
    """One `@begin` version block inside a `@parent` version-evolution tree `.as` file."""
    version_tag: str
    summary: str
    source_code: str
    parent: str | None = None
    extra_topics: tuple[str, ...] = ()


@dataclass(frozen=True)
class VersionTreeFile:
    """A complete `.as` file containing one or more `@parent` version-evolution trees."""
    filename: str  # e.g. "PropertyReloadMatrix.as" or "Subdir/Chain.as"
    summary: str
    nodes: tuple[VersionNode, ...]
    kind_topic: str = "GeneratedVersionTree"
    extra_topics: tuple[str, ...] = ()


@dataclass(frozen=True)
class ScenarioFile:
    """A scenario-named `.as` file emitted with explicit `@topic` metadata instead of rigid 3-file naming."""
    filename: str  # e.g. "CustomScenario.as" or "Subdir/Scenario.as"
    summary: str
    kind_topic: str  # e.g. "GeneratedPositive", "GeneratedCompileFail", "GeneratedRuntimeFail"
    positive_groups: tuple[PositiveGroup, ...] = ()
    negative_cases: tuple[NegativeCase, ...] = ()
    extra_topics: tuple[str, ...] = ()
    dual_opt_parity: bool = False


@dataclass
class ThemeOutput:
    """All prebaked `.as` files emitted for one language or subsystem theme."""
    theme: str
    summary: str
    positive_groups: list[PositiveGroup] = field(default_factory=list)
    compile_fail_cases: list[NegativeCase] = field(default_factory=list)
    runtime_fail_cases: list[NegativeCase] = field(default_factory=list)
    version_trees: list[VersionTreeFile] = field(default_factory=list)
    scenario_files: tuple[ScenarioFile, ...] = ()
    domain_topic: str = ""  # "", "GeneratedCore", or "GeneratedUE"
    dual_opt_parity: bool = False


def _dedupe_topics(topics: list[str]) -> tuple[str, ...]:
    seen: set[str] = set()
    ordered: list[str] = []
    for topic in topics:
        if topic and topic not in seen:
            seen.add(topic)
            ordered.append(topic)
    return tuple(ordered)


def _format_file_header(
    summary: str,
    topics: tuple[str, ...],
    entries: list[tuple[str, str]],
) -> str:
    lines = [
        "/**",
        f" * @summary {summary}",
    ]
    if topics:
        lines.append(f" * @topic {', '.join(topics)}")
    lines.append(" *")
    for tag, desc in entries:
        lines.append(f" * {tag} // {desc}")
    lines.append(" */")
    return "\n".join(lines) + "\n"


def _theme_file_topics(theme_out: ThemeOutput, kind_topic: str, include_opt_parity: bool = False) -> tuple[str, ...]:
    topics = ["Generated", theme_out.theme, kind_topic]
    if theme_out.domain_topic:
        topics.append(theme_out.domain_topic)
    if include_opt_parity and theme_out.dual_opt_parity:
        topics.append("OptParity")
    return _dedupe_topics(topics)


def render_positive_as(theme_out: ThemeOutput) -> str:
    """Render `Tests/TestCode/Generated/<Theme>/Positive.as`."""
    topics = _theme_file_topics(theme_out, "GeneratedPositive", include_opt_parity=True)
    entries = [(g.version_tag, g.summary) for g in theme_out.positive_groups]
    parts = [
        _format_file_header(
            f"[Generated/{theme_out.theme}] {theme_out.summary} (Positive cohesive groups).",
            topics,
            entries,
        )
    ]
    for group in theme_out.positive_groups:
        group_topics = ["Generated", theme_out.theme, "GeneratedPositive"]
        if theme_out.domain_topic:
            group_topics.append(theme_out.domain_topic)
        if theme_out.dual_opt_parity or group.dual_opt_parity:
            group_topics.append("OptParity")
        group_topics.extend(group.extra_topics)
        begin_lines = [
            "/**",
            f" * @begin {group.version_tag}",
            f" * @summary {group.summary}",
        ]
        deduped_group_topics = _dedupe_topics(group_topics)
        if deduped_group_topics:
            begin_lines.append(f" * @topic {', '.join(deduped_group_topics)}")
        begin_lines.append(" */")
        parts.append("\n")
        parts.append("\n".join(begin_lines) + "\n")
        parts.append(f"// @generated by Tests/Tools/TestCodeGen/generators (Theme={theme_out.theme})\n")
        if group.helpers_code.strip():
            parts.append(group.helpers_code.strip("\r\n") + "\n\n")
        for case in group.cases:
            parts.append(case.body_code.strip("\r\n") + "\n\n")
        # Emit cohesive self-checking runner: returns 0 on 100% pass, or 1-based failing case index.
        runner = ["int VerifyGroup()", "{"]
        for idx, case in enumerate(group.cases, start=1):
            call = case.call_expr if case.call_expr is not None else f"{case.name}()"
            runner.append(f"\tif ({call} != ({case.expected_expr})) return {idx};")
        runner.append("\treturn 0;")
        runner.append("}")
        parts.append("\n".join(runner) + "\n")
        parts.append("/** @end */\n")
    return "".join(parts)


def render_negative_as(
    theme: str,
    kind_topic: str,
    summary: str,
    cases: list[NegativeCase],
    domain_topic: str = "",
) -> str:
    """Render `CompileFail.as` or `RuntimeFail.as` for a theme."""
    base_topics = ["Generated", theme, kind_topic]
    if domain_topic:
        base_topics.append(domain_topic)
    topics = _dedupe_topics(base_topics)
    entries = [(c.version_tag, c.summary) for c in cases]
    parts = [_format_file_header(summary, topics, entries)]
    for case in cases:
        case_topics = list(topics)
        case_topics.extend(case.extra_topics)
        begin_lines = [
            "/**",
            f" * @begin {case.version_tag}",
            f" * @summary {case.summary}",
        ]
        deduped_case_topics = _dedupe_topics(case_topics)
        if deduped_case_topics:
            begin_lines.append(f" * @topic {', '.join(deduped_case_topics)}")
        begin_lines.append(" */")
        parts.append("\n")
        parts.append("\n".join(begin_lines) + "\n")
        parts.append(f"// @generated by Tests/Tools/TestCodeGen/generators (Theme={theme})\n")
        parts.append(case.source_code.strip("\r\n") + "\n")
        parts.append("/** @end */\n")
    return "".join(parts)


def _order_version_tree_dfs(nodes: tuple[VersionNode, ...]) -> list[tuple[VersionNode, int]]:
    """Order version nodes in DFS preorder with tree depth so `tag_tree.py` infers exact `@parent` edges."""
    by_tag: dict[str, VersionNode] = {}
    children: dict[str | None, list[VersionNode]] = {None: []}
    for node in nodes:
        if not _TAG_NAME_RE.fullmatch(node.version_tag):
            raise ValueError(f"Invalid version tag for tag_tree outline: {node.version_tag!r}")
        if node.version_tag in by_tag:
            raise ValueError(f"Duplicate version tag in VersionTreeFile: {node.version_tag!r}")
        by_tag[node.version_tag] = node
        children.setdefault(node.parent, []).append(node)

    for node in nodes:
        if node.parent is not None and node.parent not in by_tag:
            raise ValueError(f"Missing parent {node.parent!r} for version {node.version_tag!r}")

    ordered: list[tuple[VersionNode, int]] = []
    visited: set[str] = set()

    def visit(node: VersionNode, depth: int) -> None:
        if node.version_tag in visited:
            raise ValueError(f"Cycle detected in VersionTreeFile at {node.version_tag!r}")
        visited.add(node.version_tag)
        ordered.append((node, depth))
        for child in children.get(node.version_tag, ()):
            visit(child, depth + 1)

    for root in children.get(None, ()):
        visit(root, 0)

    if len(visited) != len(nodes):
        remaining = [n.version_tag for n in nodes if n.version_tag not in visited]
        raise ValueError(f"Cycle or unreachable nodes in VersionTreeFile: {remaining!r}")

    return ordered


def render_version_tree_as(
    theme: str,
    tree_file: VersionTreeFile,
    domain_topic: str = "",
) -> str:
    """Render a `@parent` version-evolution tree `.as` file compatible with `tag_tree.py`."""
    ordered = _order_version_tree_dfs(tree_file.nodes)
    base_topics = ["Generated", theme, tree_file.kind_topic]
    if domain_topic:
        base_topics.append(domain_topic)
    base_topics.extend(tree_file.extra_topics)
    file_topics = _dedupe_topics(base_topics)

    header_lines = [
        "/**",
        f" * @summary [Generated/{theme}] {tree_file.summary}",
    ]
    if file_topics:
        header_lines.append(f" * @topic {', '.join(file_topics)}")
    header_lines.append(" *")
    for node, depth in ordered:
        indent = "  " * depth
        header_lines.append(f" * {indent}{node.version_tag} // {node.summary}")
    header_lines.append(" */")

    parts = ["\n".join(header_lines) + "\n"]
    for node, _depth in ordered:
        node_topics = list(file_topics)
        node_topics.extend(node.extra_topics)
        begin_lines = [
            "/**",
            f" * @begin {node.version_tag}",
        ]
        if node.parent is not None:
            begin_lines.append(f" * @parent {node.parent}")
        begin_lines.append(f" * @summary {node.summary}")
        deduped_node_topics = _dedupe_topics(node_topics)
        if deduped_node_topics:
            begin_lines.append(f" * @topic {', '.join(deduped_node_topics)}")
        begin_lines.append(" */")
        parts.append("\n")
        parts.append("\n".join(begin_lines) + "\n")
        parts.append(f"// @generated by Tests/Tools/TestCodeGen/generators (Theme={theme})\n")
        parts.append(node.source_code.strip("\r\n") + "\n")
        parts.append("/** @end */\n")

    return "".join(parts)


def render_scenario_file_as(
    theme_out: ThemeOutput,
    scenario: ScenarioFile,
) -> str:
    """Render a scenario-named `.as` file with `@topic` metadata for positive groups and/or negative cases."""
    if not scenario.filename.endswith(".as"):
        raise ValueError(f"ScenarioFile filename must end with '.as': {scenario.filename!r}")
    if not scenario.positive_groups and not scenario.negative_cases:
        raise ValueError(f"ScenarioFile {scenario.filename!r} must contain at least one positive group or negative case")

    base_topics = ["Generated", theme_out.theme, scenario.kind_topic]
    if theme_out.domain_topic:
        base_topics.append(theme_out.domain_topic)
    if scenario.kind_topic == "GeneratedPositive" and (theme_out.dual_opt_parity or scenario.dual_opt_parity):
        base_topics.append("OptParity")
    base_topics.extend(scenario.extra_topics)
    file_topics = _dedupe_topics(base_topics)

    entries: list[tuple[str, str]] = [
        (g.version_tag, g.summary) for g in scenario.positive_groups
    ]
    entries.extend((c.version_tag, c.summary) for c in scenario.negative_cases)

    parts = [
        _format_file_header(
            f"[Generated/{theme_out.theme}] {scenario.summary}",
            file_topics,
            entries,
        )
    ]

    for group in scenario.positive_groups:
        group_topics = list(file_topics)
        if scenario.kind_topic == "GeneratedPositive" and (
            theme_out.dual_opt_parity or scenario.dual_opt_parity or group.dual_opt_parity
        ):
            group_topics.append("OptParity")
        group_topics.extend(group.extra_topics)
        begin_lines = [
            "/**",
            f" * @begin {group.version_tag}",
            f" * @summary {group.summary}",
        ]
        deduped_group_topics = _dedupe_topics(group_topics)
        if deduped_group_topics:
            begin_lines.append(f" * @topic {', '.join(deduped_group_topics)}")
        begin_lines.append(" */")
        parts.append("\n")
        parts.append("\n".join(begin_lines) + "\n")
        parts.append(f"// @generated by Tests/Tools/TestCodeGen/generators (Theme={theme_out.theme})\n")
        if group.helpers_code.strip():
            parts.append(group.helpers_code.strip("\r\n") + "\n\n")
        for case in group.cases:
            parts.append(case.body_code.strip("\r\n") + "\n\n")
        runner = ["int VerifyGroup()", "{"]
        for idx, case in enumerate(group.cases, start=1):
            call = case.call_expr if case.call_expr is not None else f"{case.name}()"
            runner.append(f"\tif ({call} != ({case.expected_expr})) return {idx};")
        runner.append("\treturn 0;")
        runner.append("}")
        parts.append("\n".join(runner) + "\n")
        parts.append("/** @end */\n")

    for case in scenario.negative_cases:
        case_topics = list(file_topics)
        case_topics.extend(case.extra_topics)
        begin_lines = [
            "/**",
            f" * @begin {case.version_tag}",
            f" * @summary {case.summary}",
        ]
        deduped_case_topics = _dedupe_topics(case_topics)
        if deduped_case_topics:
            begin_lines.append(f" * @topic {', '.join(deduped_case_topics)}")
        begin_lines.append(" */")
        parts.append("\n")
        parts.append("\n".join(begin_lines) + "\n")
        parts.append(f"// @generated by Tests/Tools/TestCodeGen/generators (Theme={theme_out.theme})\n")
        parts.append(case.source_code.strip("\r\n") + "\n")
        parts.append("/** @end */\n")

    return "".join(parts)
