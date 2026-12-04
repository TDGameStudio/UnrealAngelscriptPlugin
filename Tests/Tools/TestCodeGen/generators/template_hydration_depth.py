"""Offline generator for TemplateHydrationDepth (G8, GeneratedUE).

Targets historical template instantiation & hydration regressions:
- 1..3 levels of nested UE template types (`TArray<int32>`, `TArray<TArray<int32>>`, `TArray<TArray<TArray<int32>>>`)
- Isomorphic template instantiations (`TArray<int32>` vs `TArray<uint32>`) verifying distinct ExecutionHash/CALLSYS bindings.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_template_hydration_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "TemplateDepth1And2",
            """\
int TemplateDepth1And2()
{
\tTArray<int32> L1;
\tL1.Add(20);
\tTArray<TArray<int32>> L2;
\tL2.Add(L1);
\treturn L2[0][0] + L1[0];
}""",
            "40",
        ),
        PositiveCase(
            "TemplateDepth3Cube",
            """\
int TemplateDepth3Cube()
{
\tTArray<int32> Inner;
\tInner.Add(42);
\tTArray<TArray<int32>> Mid;
\tMid.Add(Inner);
\tTArray<TArray<TArray<int32>>> Outer;
\tOuter.Add(Mid);
\treturn Outer[0][0][0];
}""",
            "42",
        ),
        PositiveCase(
            "TemplateIsomorphicIntVsUInt",
            """\
int TemplateIsomorphicIntVsUInt()
{
\tTArray<int32> SignedArr;
\tSignedArr.Add(-10);
\tSignedArr.Add(30);
\tTArray<uint32> UnsignedArr;
\tUnsignedArr.Add(22);
\treturn SignedArr[0] + SignedArr[1] + int(UnsignedArr[0]);
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="template-hydration-depth-1-to-3",
        summary="1..3-level nested template hydration and isomorphic signed/unsigned template pairs.",
        cases=cases,
        extra_topics=("TemplateHydration", "RegressionB1B7"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="TemplateHydrationDepth",
        summary="1..3-level nested template hydration and isomorphic template instantiation matrix.",
        positive_groups=[_build_template_hydration_group()],
        domain_topic="GeneratedUE",
    )
