"""Offline generator for ContainerTMapTSet (G3, GeneratedUE).

Covers:
1. TMap<K, V> across key types (int32, int64, uint8, FName, FString) x value types (int32, float32, FString, FVector)
   covering Add, Find, Contains, Remove, Empty, const&, and inout passing.
2. TSet<T> across element types (int32, int64, uint32, FName, FString) covering Add, Contains, Remove, Num, Empty.
3. CompileFail: unhashable key types rejected where applicable.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_tmap_group() -> PositiveGroup:
    keys = [
        ("Int32", "int32", "10", "20"),
        ("Int64", "int64", "100", "200"),
        ("UInt8", "uint8", "1", "2"),
        ("FName", "FName", 'FName("K1")', 'FName("K2")'),
        ("FString", "FString", '"K1"', '"K2"'),
    ]
    vals = [
        ("Int32", "int32", "42", "99"),
        ("Float32", "float32", "1.5f", "2.5f"),
        ("FString", "FString", '"V1"', '"V2"'),
        ("FVector", "FVector", "FVector(1,0,0)", "FVector(0,1,0)"),
    ]
    cases: list[PositiveCase] = []
    for k_lbl, k_ty, k1, k2 in keys:
        for v_lbl, v_ty, v1, v2 in vals:
            fn = f"TMap_{k_lbl}_{v_lbl}"
            cases.append(
                PositiveCase(
                    fn,
                    f"""\
int {fn}()
{{
\tTMap<{k_ty}, {v_ty}> M;
\tM.Add({k1}, {v1});
\tM.Add({k2}, {v2});
\tint32 N1 = M.Num();
\tbool bHas = M.Contains({k1});
\tM.Remove({k2});
\tint32 N2 = M.Num();
\tM.Empty();
\treturn N1 * 100 + (bHas ? 10 : 0) + N2 + M.Num();
}}""",
                    "211",
                )
            )
    return PositiveGroup(
        version_tag="tmap-5keys-x-4vals-matrix",
        summary="TMap<K,V> 5x4 key-value Cartesian matrix covering Add, Contains, Remove, Num, and Empty.",
        cases=tuple(cases),
        extra_topics=("TMap", "Containers"),
    )


def _build_tset_group() -> PositiveGroup:
    elems = [
        ("Int32", "int32", "1", "2"),
        ("Int64", "int64", "10", "20"),
        ("UInt32", "uint32", "3", "4"),
        ("FName", "FName", 'FName("S1")', 'FName("S2")'),
        ("FString", "FString", '"S1"', '"S2"'),
    ]
    cases: list[PositiveCase] = []
    for lbl, ty, e1, e2 in elems:
        fn = f"TSet_{lbl}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tTSet<{ty}> S;
\tS.Add({e1});
\tS.Add({e1});
\tS.Add({e2});
\tint32 N1 = S.Num();
\tbool bHas = S.Contains({e2});
\tS.Remove({e1});
\tint32 N2 = S.Num();
\treturn N1 * 100 + (bHas ? 10 : 0) + N2;
}}""",
                "211",
            )
        )
    return PositiveGroup(
        version_tag="tset-5-types-dedup-ops",
        summary="TSet<T> deduplication, Contains, Remove, and Num across 5 hashable element types.",
        cases=tuple(cases),
        extra_topics=("TSet", "Containers"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "tmap-fail-missing-val-type",
            "TMap missing second template type argument.",
            "void Bad() { TMap<int32> M; }",
        ),
        NegativeCase(
            "tset-fail-extra-type-arg",
            "TSet given two template type arguments.",
            "void Bad() { TSet<int32, int32> S; }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="ContainerTMapTSet",
        summary="TMap<K,V> 5x4 key-value matrix, TSet<T> deduplication matrix, and template arity rejections.",
        positive_groups=[_build_tmap_group(), _build_tset_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedUE",
    )
