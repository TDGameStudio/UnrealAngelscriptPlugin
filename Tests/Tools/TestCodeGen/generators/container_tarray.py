"""Offline generator for ContainerTArray (G3, GeneratedUE).

Covers TArray<T> across 14 element types (bool, int8, int16, int32, int64, uint8, uint16,
uint32, uint64, float32, float64, FString, FName, FVector) x operations (Add, RemoveAt,
Contains, FindIndex, Reserve/Empty, Reset, Copy, by-value/const&/inout parameter passing)
plus RuntimeFail out-of-bounds access.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_tarray_types_group() -> PositiveGroup:
    elem_specs = [
        ("Bool", "bool", "true", "false"),
        ("Int8", "int8", "1", "2"),
        ("Int16", "int16", "10", "20"),
        ("Int32", "int32", "100", "200"),
        ("Int64", "int64", "1000", "2000"),
        ("UInt8", "uint8", "3", "4"),
        ("UInt16", "uint16", "30", "40"),
        ("UInt32", "uint32", "300", "400"),
        ("UInt64", "uint64", "3000", "4000"),
        ("Float32", "float32", "1.5f", "2.5f"),
        ("Float64", "float64", "3.5", "4.5"),
        ("FString", "FString", '"Alpha"', '"Beta"'),
        ("FName", "FName", 'FName("KeyA")', 'FName("KeyB")'),
        ("FVector", "FVector", "FVector(1, 2, 3)", "FVector(4, 5, 6)"),
    ]
    helpers: list[str] = []
    cases: list[PositiveCase] = []
    for label, ty, v1, v2 in elem_specs:
        helpers.append(
            f"int32 CountByConstRef_{label}(const TArray<{ty}>& InArr) {{ return InArr.Num(); }}"
        )
        helpers.append(
            f"void AppendInOut_{label}(TArray<{ty}>& Arr, {ty} Extra) {{ Arr.Add(Extra); }}"
        )
        fn = f"TArrayOps_{label}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tTArray<{ty}> Arr;
\tArr.Reserve(4);
\tArr.Add({v1});
\tAppendInOut_{label}(Arr, {v2});
\tint32 N1 = CountByConstRef_{label}(Arr);
\tbool bHas = Arr.Contains({v2});
\tArr.RemoveAt(0);
\tint32 N2 = Arr.Num();
\tArr.Empty();
\treturn N1 * 100 + (bHas ? 10 : 0) + N2 + Arr.Num();
}}""",
                "211",
            )
        )

    return PositiveGroup(
        version_tag="tarray-14-types-ops-and-directions",
        summary="TArray<T> across 14 element types with Add, Reserve, Contains, RemoveAt, Empty, const&, and inout.",
        helpers_code="\n".join(helpers),
        cases=tuple(cases),
        extra_topics=("TArray", "Containers"),
    )


def _build_runtime_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "tarray-rt-oob-read",
            "Reading TArray<int32> at out-of-bounds index throws runtime exception.",
            """\
int RunFault()
{
\tTArray<int32> Arr;
\tArr.Add(1);
\treturn Arr[5];
}""",
        ),
        NegativeCase(
            "tarray-rt-neg-index",
            "Indexing TArray<int32> at negative index throws runtime exception.",
            """\
int RunFault()
{
\tTArray<int32> Arr;
\tArr.Add(1);
\treturn Arr[-1];
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="ContainerTArray",
        summary="TArray<T> 14-type x operation/direction matrix and out-of-bounds runtime faults.",
        positive_groups=[_build_tarray_types_group()],
        runtime_fail_cases=_build_runtime_fail(),
        domain_topic="GeneratedUE",
    )
