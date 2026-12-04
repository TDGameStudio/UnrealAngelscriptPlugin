"""Offline generator for HotReloadFunctionMatrix (G4, GeneratedUE).

Emits `@parent` version-evolution trees covering UFUNCTION and script method diff classification:
- Body-only edit (SoftReload)
- Parameter count/type/direction change (FullReload)
- Return type change (FullReload)
- Add/remove UFUNCTION (FullReload)
- Specifier changes: BlueprintCallable <-> BlueprintPure, BlueprintEvent, CallInEditor, Constness
"""

from __future__ import annotations

from .common import ThemeOutput, VersionNode, VersionTreeFile


def _build_function_reload_trees() -> list[VersionTreeFile]:
    base_cls = """\
UCLASS()
class UGenHrFuncHost : UObject
{
\tUFUNCTION(BlueprintCallable)
\tint32 Compute(int32 A, int32 B) const
\t{
\t\treturn A + B;
\t}
}"""

    transitions: list[tuple[str, str, str, str]] = [
        ("v1-body-only", "SoftReload: change function body arithmetic only.", "SoftReload", base_cls.replace("return A + B;", "return A * 2 + B;")),
        ("v1-add-param", "FullReload: add third parameter.", "FullReload", base_cls.replace("(int32 A, int32 B)", "(int32 A, int32 B, int32 C = 0)")),
        ("v1-remove-param", "FullReload: remove second parameter.", "FullReload", base_cls.replace("(int32 A, int32 B)", "(int32 A)").replace("A + B", "A")),
        ("v1-param-type-widen", "FullReload: change int32 param to int64.", "FullReload", base_cls.replace("int32 B", "int64 B").replace("A + B", "A + int(B)")),
        ("v1-param-ref-out", "FullReload: change value param to out ref.", "FullReload", base_cls.replace("int32 B", "int32& out B").replace("return A + B;", "B = A; return A;")),
        ("v1-return-type-change", "FullReload: change return type int32 -> float32.", "FullReload", base_cls.replace("int32 Compute", "float32 Compute").replace("A + B", "float32(A + B)")),
        ("v1-spec-callable-to-pure", "FullReload: BlueprintCallable -> BlueprintPure.", "FullReload", base_cls.replace("BlueprintCallable", "BlueprintPure")),
        ("v1-spec-add-bpevent", "FullReload: add BlueprintEvent specifier.", "FullReload", base_cls.replace("BlueprintCallable", "BlueprintEvent")),
        ("v1-add-ufunction", "FullReload: add second UFUNCTION.", "FullReload", base_cls[:-1] + "\n\tUFUNCTION(BlueprintCallable)\n\tint32 Extra() const { return 7; }\n}"),
        ("v1-remove-const", "FullReload: drop const qualifier on method.", "FullReload", base_cls.replace(") const", ")")),
    ]

    nodes: list[VersionNode] = [
        VersionNode("base", "Baseline UGenHrFuncHost with Compute(int32, int32).", base_cls, parent=None, extra_topics=("Baseline",))
    ]
    for tag, desc, reload_cls, src in transitions:
        nodes.append(
            VersionNode(tag, desc, src, parent="base", extra_topics=(f"Reload_{reload_cls}",))
        )

    return [
        VersionTreeFile(
            filename="FunctionTransitions.as",
            summary="HotReload @parent transition tree for 10 UFUNCTION body, signature, and specifier edits.",
            nodes=tuple(nodes),
            kind_topic="GeneratedHotReload",
            extra_topics=("HotReloadFunction",),
        )
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="HotReloadFunctionMatrix",
        summary="HotReload @parent classification matrix for UFUNCTION body, parameter, return, and specifier diffs.",
        version_trees=_build_function_reload_trees(),
        domain_topic="GeneratedUE",
    )
