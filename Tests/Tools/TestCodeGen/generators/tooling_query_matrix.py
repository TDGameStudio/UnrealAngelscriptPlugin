"""Offline generator for ToolingQueryMatrix (G5, GeneratedCore).

Emits `@point` and `@range` annotated fixtures for `asCToolingSession` and `AngelscriptCLI`:
- Hover / type query points
- Go-to-definition / find-references spans
- Completion trigger points (member dot, namespace `::`, local scope)
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput, annot_point, annot_range


def _build_tooling_group() -> PositiveGroup:
    r_cls = annot_range("def_cls", "ToolTarget")
    r_field = annot_range("def_field", "Value")
    r_method = annot_range("def_method", "Compute")
    p_member = annot_point("hover_member_call")
    p_local = annot_point("hover_local_var")
    r_ref = annot_range("ref_call", "Compute")

    helpers = f"""\
namespace ToolNS
{{
\tclass {r_cls}
\t{{
\t\tint {r_field} = 20;
\t\tint {r_method}(int Delta) const {{ return Value + Delta; }}
\t}}
}}"""

    cases = (
        PositiveCase(
            "ToolingQueryRoundTrip",
            f"""\
int ToolingQueryRoundTrip()
{{
\tToolNS::ToolTarget Target;
\tint {p_local}LocalDelta = 22;
\tint Res = Target.{p_member}{r_ref}(LocalDelta);
\treturn Res;
}}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="tooling-hover-def-ref-matrix",
        summary="Tooling hover/definition/reference/completion @point and @range fixture.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Tooling", "CLI"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="ToolingQueryMatrix",
        summary="asCToolingSession and AngelscriptCLI hover, definition, and reference @point/@range matrix.",
        positive_groups=[_build_tooling_group()],
        domain_topic="GeneratedCore",
    )
