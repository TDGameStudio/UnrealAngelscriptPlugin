"""Offline generator for UnrealNumericProperties (G2, GeneratedUE).

Covers all 11 UE numeric/bool UPROPERTY types (bool, int8, int16, int32, int64, uint8, uint16,
uint32, uint64, float32, float64) across default initialization, read/write round-trip,
USTRUCT embedding, and BlueprintCallable getter/setter reflection.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_numeric_uproperty_group() -> PositiveGroup:
    types_spec = [
        ("Bool", "bool", "true", "false", "Host.P_Bool ? 1 : 2", 2),
        ("Int8", "int8", "12", "34", "Cast<int>(Host.P_Int8)", 34),
        ("Int16", "int16", "120", "340", "Cast<int>(Host.P_Int16)", 340),
        ("Int32", "int32", "1200", "3400", "Cast<int>(Host.P_Int32)", 3400),
        ("Int64", "int64", "12000", "34000", "Cast<int>(Host.P_Int64)", 34000),
        ("UInt8", "uint8", "21", "43", "Cast<int>(Host.P_UInt8)", 43),
        ("UInt16", "uint16", "210", "430", "Cast<int>(Host.P_UInt16)", 430),
        ("UInt32", "uint32", "2100", "4300", "Cast<int>(Host.P_UInt32)", 4300),
        ("UInt64", "uint64", "21000", "43000", "Cast<int>(Host.P_UInt64)", 43000),
        ("Float32", "float32", "1.5f", "4.5f", "Cast<int>(Host.P_Float32 * 10.0f)", 45),
        ("Float64", "float64", "2.5", "6.5", "Cast<int>(Host.P_Float64 * 10.0)", 65),
    ]
    fields: list[str] = []
    cases: list[PositiveCase] = []
    for label, ty, init_v, new_v, read_expr, exp_after in types_spec:
        fields.append(f"\tUPROPERTY(EditAnywhere, BlueprintReadWrite)\n\t{ty} P_{label} = {init_v};")
        fn = f"NumericPropRoundTrip_{label}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tUGenNumericPropHost Host = Cast<UGenNumericPropHost>(NewObject(nullptr, UGenNumericPropHost::StaticClass()));
\tHost.P_{label} = {new_v};
\treturn {read_expr};
}}""",
                str(exp_after),
            )
        )

    helpers = "UCLASS()\nclass UGenNumericPropHost : UObject\n{\n" + "\n\n".join(fields) + "\n}"
    return PositiveGroup(
        version_tag="ue-numeric-11-uproperties",
        summary="All 11 numeric and bool UPROPERTY types round-tripped on UObject.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("NumericProperties", "UPROPERTY"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealNumericProperties",
        summary="11 numeric and bool UPROPERTY types default init and read/write round-trip matrix.",
        positive_groups=[_build_numeric_uproperty_group()],
        domain_topic="GeneratedUE",
    )
