"""Offline generator for HotReloadPropertyMatrix (G4, GeneratedUE).

Emits `@parent` version-evolution trees covering property diff classification across
4 reload states (`NoReload`, `SoftReload`, `FullReload`, `LayoutBreak`):
- Add/remove/reorder UPROPERTY
- Type change (int32 -> int64, int32 -> float32, FString -> FName)
- Specifier transitions (EditAnywhere <-> VisibleAnywhere, BlueprintReadWrite <-> BlueprintReadOnly,
  Transient, SaveGame, Replicated, ReplicatedUsing, Category, Meta)
- Default value edits (SoftReload)
"""

from __future__ import annotations

from .common import ThemeOutput, VersionNode, VersionTreeFile


def _build_property_reload_trees() -> list[VersionTreeFile]:
    base_cls = """\
UCLASS()
class UGenHrPropHost : UObject
{
\tUPROPERTY(EditAnywhere, BlueprintReadWrite)
\tint32 Counter = 10;

\tUPROPERTY(EditAnywhere)
\tfloat32 Scale = 1.0f;
}"""

    transitions: list[tuple[str, str, str, str]] = [
        ("v1-noop-comment", "NoReload: comment-only edit.", "NoReload", base_cls + "\n// noop edit"),
        ("v1-default-value", "SoftReload: default value change only.", "SoftReload", base_cls.replace("= 10;", "= 25;")),
        ("v1-add-uprop", "FullReload: add new UPROPERTY field.", "FullReload", base_cls.replace("Scale = 1.0f;\n}", "Scale = 1.0f;\n\n\tUPROPERTY()\n\tbool bAdded = true;\n}")),
        ("v1-remove-uprop", "FullReload: remove existing UPROPERTY field.", "FullReload", "UCLASS()\nclass UGenHrPropHost : UObject\n{\n\tUPROPERTY(EditAnywhere, BlueprintReadWrite)\n\tint32 Counter = 10;\n}"),
        ("v1-reorder-uprop", "FullReload: swap UPROPERTY declaration order.", "FullReload", "UCLASS()\nclass UGenHrPropHost : UObject\n{\n\tUPROPERTY(EditAnywhere)\n\tfloat32 Scale = 1.0f;\n\n\tUPROPERTY(EditAnywhere, BlueprintReadWrite)\n\tint32 Counter = 10;\n}"),
        ("v1-type-int32-to-int64", "FullReload: widen int32 UPROPERTY to int64.", "FullReload", base_cls.replace("int32 Counter", "int64 Counter")),
        ("v1-type-int32-to-float32", "FullReload: change int32 UPROPERTY to float32.", "FullReload", base_cls.replace("int32 Counter = 10;", "float32 Counter = 10.0f;")),
        ("v1-spec-rw-to-ro", "FullReload: BlueprintReadWrite -> BlueprintReadOnly.", "FullReload", base_cls.replace("BlueprintReadWrite", "BlueprintReadOnly")),
        ("v1-spec-add-transient", "FullReload: add Transient specifier.", "FullReload", base_cls.replace("EditAnywhere, BlueprintReadWrite", "EditAnywhere, BlueprintReadWrite, Transient")),
        ("v1-spec-add-savegame", "FullReload: add SaveGame specifier.", "FullReload", base_cls.replace("EditAnywhere, BlueprintReadWrite", "EditAnywhere, BlueprintReadWrite, SaveGame")),
        ("v1-spec-add-replicated", "FullReload: add Replicated specifier.", "FullReload", base_cls.replace("EditAnywhere, BlueprintReadWrite", "EditAnywhere, BlueprintReadWrite, Replicated")),
        ("v1-spec-add-category", "SoftReload: metadata/category edit.", "SoftReload", base_cls.replace("EditAnywhere)", 'EditAnywhere, Category = "Tuning")')),
    ]

    nodes: list[VersionNode] = [
        VersionNode("base", "Baseline UGenHrPropHost with 2 UPROPERTY fields.", base_cls, parent=None, extra_topics=("Baseline",))
    ]
    for tag, desc, reload_cls, src in transitions:
        nodes.append(
            VersionNode(tag, desc, src, parent="base", extra_topics=(f"Reload_{reload_cls}",))
        )

    return [
        VersionTreeFile(
            filename="PropertyTransitions.as",
            summary="HotReload @parent transition tree for 12 UPROPERTY structural, type, specifier, and default edits.",
            nodes=tuple(nodes),
            kind_topic="GeneratedHotReload",
            extra_topics=("HotReloadProperty",),
        )
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="HotReloadPropertyMatrix",
        summary="HotReload @parent classification matrix for UPROPERTY additions, removals, reorders, types, and specifiers.",
        version_trees=_build_property_reload_trees(),
        domain_topic="GeneratedUE",
    )
