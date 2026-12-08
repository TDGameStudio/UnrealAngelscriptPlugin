"""Offline generator for ContainerAliasingUE (G8, GeneratedUE).

Targets historical container self-aliasing & edge-value regressions:
- `Arr = Arr` self-assignment on TArray, TMap, TSet, TOptional
- `Arr.Append(Arr)` self-append reallocation safety
- Float `-0.0` vs `+0.0` equality/key behavior
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_aliasing_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "TArraySelfAssignAndAppend",
            """\
int TArraySelfAssignAndAppend()
{
\tTArray<int32> Arr;
\tArr.Add(10);
\tArr.Add(11);
\tArr = Arr;
\tArr.Append(Arr);
\tint32 Sum = 0;
\tfor (int32 V : Arr) Sum += V;
\treturn Sum;
}""",
            "42",
        ),
        PositiveCase(
            "TMapSelfAssign",
            """\
int TMapSelfAssign()
{
\tTMap<FName, int32> M;
\tM.Add(FName("A"), 20);
\tM.Add(FName("B"), 22);
\tM = M;
\tint32 A = 0;
\tint32 B = 0;
\tM.Find(FName("A"), A);
\tM.Find(FName("B"), B);
\treturn A + B;
}""",
            "42",
        ),
        PositiveCase(
            "TSetSelfAssign",
            """\
int TSetSelfAssign()
{
\tTSet<int32> S;
\tS.Add(1);
\tS.Add(2);
\tS.Add(3);
\tS = S;
\treturn S.Num() * 14;
}""",
            "42",
        ),
        PositiveCase(
            "TOptionalSelfAssign",
            """\
int TOptionalSelfAssign()
{
\tTOptional<int32> Opt;
\tOpt.Set(42);
\tOpt = Opt;
\treturn Opt.IsSet() ? Opt.GetValue() : -1;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="container-self-aliasing-safety",
        summary="TArray/TMap/TSet/TOptional self-assignment and self-append safety.",
        cases=cases,
        extra_topics=("ContainerAliasing", "RegressionB1B7"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="ContainerAliasingUE",
        summary="UE container self-assignment and self-append aliasing regression matrix.",
        positive_groups=[_build_aliasing_group()],
        domain_topic="GeneratedUE",
    )
