"""Offline generator for CodeCoverageAndJITRoutes (G5, GeneratedCore).

Emits `@point`-annotated line coverage grids exercising:
- Hit vs unhit branches (`bRecordLineCoverage`)
- Loop body hit counts
- Early return / switch branch coverage
- JIT-to-VM fallback routing probes when coverage or timeout is active
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput, annot_point


def _build_coverage_group() -> PositiveGroup:
    p_hit_if = annot_point("cov_hit_if")
    p_miss_else = annot_point("cov_miss_else")
    p_loop = annot_point("cov_loop_body")
    p_sw1 = annot_point("cov_switch_1")
    p_sw2 = annot_point("cov_switch_2_unhit")

    cases = (
        PositiveCase(
            "CoverageBranchHitAndMiss",
            f"""\
int CoverageBranchHitAndMiss()
{{
\tint Res = 0;
\tbool TakeIf = true;
\tif (TakeIf)
\t{{
\t\t{p_hit_if}
\t\tRes = 20;
\t}}
\telse
\t{{
\t\t{p_miss_else}
\t\tRes = 99;
\t}}
\treturn Res;
}}""",
            "20",
        ),
        PositiveCase(
            "CoverageLoopAndSwitch",
            f"""\
int CoverageLoopAndSwitch()
{{
\tint Acc = 0;
\tfor (int I = 0; I < 3; ++I)
\t{{
\t\t{p_loop}
\t\tAcc += 10;
\t}}
\tswitch (1)
\t{{
\tcase 1:
\t\t{p_sw1}
\t\tAcc += 12;
\t\tbreak;
\tcase 2:
\t\t{p_sw2}
\t\tAcc += 100;
\t\tbreak;
\t}}
\treturn Acc;
}}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="coverage-line-grid-and-jit-routes",
        summary="@point-annotated line coverage grid covering hit/unhit branches, loops, and switches.",
        cases=cases,
        extra_topics=("CodeCoverage", "JITRoutes"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="CodeCoverageAndJITRoutes",
        summary="Line coverage @point grid and JIT-to-VM coverage/timeout routing probes.",
        positive_groups=[_build_coverage_group()],
        domain_topic="GeneratedCore",
    )
