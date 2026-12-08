"""Offline generator for LoweringSyntaxStress (G8, GeneratedUE).

Targets historical lowering & syntax collision regressions:
- Single-statement (braceless) range-for loops (`for (int32 V : Arr) Sum += V;`)
- Compile-time `FString::Format(...)` combined with ternary `?:` and namespace `::` colons
- Chained method calls and nested ternary lowering
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_lowering_stress_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "BracelessRangeFor",
            """\
int BracelessRangeFor()
{
\tTArray<int32> Arr;
\tArr.Add(10);
\tArr.Add(12);
\tArr.Add(20);
\tint32 Sum = 0;
\tfor (int32 V : Arr) Sum += V;
\treturn Sum;
}""",
            "42",
        ),
        PositiveCase(
            "FormatStringWithTernaryAndNamespace",
            """\
int FormatStringWithTernaryAndNamespace()
{
\tbool bFlag = true;
\tint32 N = 7;
\tFString S = FString::Format("R={}", bFlag ? N * 6 : 0);
\treturn S == "R=42" ? 42 : 0;
}""",
            "42",
        ),
        PositiveCase(
            "NestedTernaryAndCompoundLowering",
            """\
int NestedTernaryAndCompoundLowering()
{
\tint32 A = 1;
\tint32 B = 2;
\tint32 R = (A == 1) ? ((B == 2) ? 42 : 10) : 0;
\treturn R;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="lowering-syntax-braceless-for-fstring",
        summary="Single-statement range-for, f-string ternary/colon lowering, and nested ternary stress.",
        cases=cases,
        extra_topics=("LoweringStress", "RegressionB1B7"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="LoweringSyntaxStress",
        summary="Lowering syntax collision stress matrix (braceless range-for, f-string colons, nested ternary).",
        positive_groups=[_build_lowering_stress_group()],
        domain_topic="GeneratedUE",
    )
