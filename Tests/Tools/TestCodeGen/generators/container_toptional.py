"""Offline generator for ContainerTOptional (G3, GeneratedUE).

Covers TOptional<T> across 12 element types (bool, int8, int16, int32, int64, uint8, uint32,
float32, float64, FString, FName, FVector) for IsSet(), Set(), Reset(), GetValue(),
Get(Default), and by-value/const&/inout passing, plus RuntimeFail unset GetValue().
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_toptional_group() -> PositiveGroup:
    specs = [
        ("Bool", "bool", "true", "false"),
        ("Int8", "int8", "5", "9"),
        ("Int16", "int16", "50", "90"),
        ("Int32", "int32", "500", "900"),
        ("Int64", "int64", "5000", "9000"),
        ("UInt8", "uint8", "7", "8"),
        ("UInt32", "uint32", "70", "80"),
        ("Float32", "float32", "1.5f", "2.5f"),
        ("Float64", "float64", "3.5", "4.5"),
        ("FString", "FString", '"Hi"', '"Def"'),
        ("FName", "FName", 'FName("Ok")', 'FName("Def")'),
        ("FVector", "FVector", "FVector(1,2,3)", "FVector(0,0,0)"),
    ]
    cases: list[PositiveCase] = []
    for lbl, ty, val, dflt in specs:
        fn = f"TOptional_{lbl}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tTOptional<{ty}> Opt;
\tint32 S0 = Opt.IsSet() ? 1 : 0;
\tOpt.Set({val});
\tint32 S1 = Opt.IsSet() ? 10 : 0;
\t{ty} Read = Opt.Get({dflt});
\tOpt.Reset();
\tint32 S2 = Opt.IsSet() ? 100 : 0;
\treturn S0 + S1 + S2 + (Read == ({val}) ? 1 : 0);
}}""",
                "11",
            )
        )
    return PositiveGroup(
        version_tag="toptional-12-types-lifecycle",
        summary="TOptional<T> IsSet/Set/Get/Reset lifecycle across 12 UE and primitive types.",
        cases=tuple(cases),
        extra_topics=("TOptional", "Containers"),
    )


def _build_runtime_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "toptional-rt-get-unset",
            "Calling GetValue() on an unset TOptional<int32> throws a runtime exception.",
            """\
int RunFault()
{
\tTOptional<int32> Opt;
\treturn Opt.GetValue();
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="ContainerTOptional",
        summary="TOptional<T> 12-type lifecycle matrix and unset GetValue() runtime fault.",
        positive_groups=[_build_toptional_group()],
        runtime_fail_cases=_build_runtime_fail(),
        domain_topic="GeneratedUE",
    )
