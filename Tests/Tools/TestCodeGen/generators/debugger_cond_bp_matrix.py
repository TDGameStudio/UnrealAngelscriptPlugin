"""Offline generator for DebuggerCondBpMatrix (G5, GeneratedCore).

Emits conditional breakpoint probe functions with `@breakpoint` markers across all 6 relational
operators (`==`, `!=`, `<`, `<=`, `>`, `>=`) and nested member-path predicates.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput, annot_breakpoint


def _build_cond_bp_group() -> PositiveGroup:
    helpers = """\
struct CondBpState
{
\tint Step = 0;
\tint Threshold = 3;
}"""

    cases: list[PositiveCase] = []
    ops = [
        ("Eq", "==", 3, 1),
        ("Ne", "!=", 3, 4),
        ("Lt", "<", 3, 2),
        ("Le", "<=", 3, 3),
        ("Gt", ">", 3, 2),
        ("Ge", ">=", 3, 3),
    ]
    for label, op, thresh, expected_hits in ops:
        bp = annot_breakpoint(f"bp_cond_{label.lower()}")
        fn = f"CondBp_{label}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tCondBpState St;
\tSt.Threshold = {thresh};
\tint Hits = 0;
\tfor (int I = 1; I <= 5; ++I)
\t{{
\t\tSt.Step = I;
\t\t{bp}
\t\tif (St.Step {op} St.Threshold) ++Hits;
\t}}
\treturn Hits;
}}""",
                str(expected_hits),
            )
        )

    return PositiveGroup(
        version_tag="dbg-cond-bp-6-ops",
        summary="Conditional breakpoint matrix across ==, !=, <, <=, >, >= with struct field predicates.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Debugger", "ConditionalBreakpoints"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="DebuggerCondBpMatrix",
        summary="Conditional breakpoint matrix across 6 comparison operators and member paths.",
        positive_groups=[_build_cond_bp_group()],
        domain_topic="GeneratedCore",
    )
