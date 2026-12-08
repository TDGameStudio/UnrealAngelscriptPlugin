"""Offline generator for ContainerNested (G3, GeneratedUE).

Covers deep nested UE containers:
- TArray<TArray<int32>>
- TMap<FName, TArray<int32>>
- TArray<TOptional<int32>>
- TMap<int32, TSet<FName>>
- Deep value-copy isolation across nested container levels.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_nested_containers_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "NestedArrayOfArrays",
            """\
int NestedArrayOfArrays()
{
\tTArray<TArray<int32>> Grid;
\tTArray<int32> Row0;
\tRow0.Add(10);
\tRow0.Add(20);
\tTArray<int32> Row1;
\tRow1.Add(12);
\tGrid.Add(Row0);
\tGrid.Add(Row1);
\treturn Grid[0][0] + Grid[0][1] + Grid[1][0];
}""",
            "42",
        ),
        PositiveCase(
            "NestedMapOfArrays",
            """\
int NestedMapOfArrays()
{
\tTMap<FName, TArray<int32>> Buckets;
\tTArray<int32> Vals;
\tVals.Add(7);
\tVals.Add(14);
\tVals.Add(21);
\tBuckets.Add(FName("Prime"), Vals);
\tTArray<int32> Out;
\tbool bFound = Buckets.Find(FName("Prime"), Out);
\treturn bFound ? (Out[0] + Out[1] + Out[2]) : -1;
}""",
            "42",
        ),
        PositiveCase(
            "NestedArrayOfOptionals",
            """\
int NestedArrayOfOptionals()
{
\tTArray<TOptional<int32>> Slots;
\tTOptional<int32> A;
\tA.Set(15);
\tTOptional<int32> B;
\tTOptional<int32> C;
\tC.Set(27);
\tSlots.Add(A);
\tSlots.Add(B);
\tSlots.Add(C);
\tint32 Sum = 0;
\tfor (const TOptional<int32>& S : Slots)
\t{
\t\tif (S.IsSet()) Sum += S.GetValue();
\t}
\treturn Sum;
}""",
            "42",
        ),
        PositiveCase(
            "NestedMapOfSetsCopyIsolation",
            """\
int NestedMapOfSetsCopyIsolation()
{
\tTMap<int32, TSet<FName>> M1;
\tTSet<FName> Tags;
\tTags.Add(FName("A"));
\tM1.Add(1, Tags);
\tTMap<int32, TSet<FName>> M2 = M1;
\tTSet<FName> Extra;
\tExtra.Add(FName("B"));
\tM2.Add(2, Extra);
\treturn M1.Num() * 10 + M2.Num();
}""",
            "12",
        ),
    )
    return PositiveGroup(
        version_tag="containers-nested-deep-matrix",
        summary="Nested TArray/TMap/TSet/TOptional compositions and deep copy isolation.",
        cases=cases,
        extra_topics=("NestedContainers", "Containers"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="ContainerNested",
        summary="Deep nested UE container compositions and copy-isolation semantics.",
        positive_groups=[_build_nested_containers_group()],
        domain_topic="GeneratedUE",
    )
