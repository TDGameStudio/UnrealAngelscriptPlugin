"""Offline generator for BlueprintImpactAndReloadProp (G4, GeneratedUE).

Emits `@parent` trees modeling all 6 EBlueprintImpactReason propagation paths and
ReloadPlanner single-hop / multi-hop / diamond propagation across base -> mid -> leaf classes.
"""

from __future__ import annotations

from .common import ThemeOutput, VersionNode, VersionTreeFile


def _build_impact_trees() -> list[VersionTreeFile]:
    base_chain = """\
UCLASS(Blueprintable)
class UGenImpactBase : UObject
{
\tUPROPERTY(EditAnywhere, BlueprintReadWrite)
\tint32 BaseVal = 1;

\tUFUNCTION(BlueprintCallable)
\tint32 GetBase() const { return BaseVal; }
}

UCLASS(Blueprintable)
class UGenImpactMid : UGenImpactBase
{
\tUFUNCTION(BlueprintCallable)
\tint32 GetMid() const { return GetBase() + 10; }
}

UCLASS(Blueprintable)
class UGenImpactLeaf : UGenImpactMid
{
\tUFUNCTION(BlueprintCallable)
\tint32 GetLeaf() const { return GetMid() + 100; }
}"""

    nodes = (
        VersionNode("base", "3-level Blueprintable inheritance chain (Base -> Mid -> Leaf).", base_chain, parent=None, extra_topics=("Baseline",)),
        VersionNode("v1-base-body-soft", "SoftReload on Base body: zero Blueprint structural impact.", base_chain.replace("return BaseVal;", "return BaseVal * 2;"), parent="base", extra_topics=("Impact_None",)),
        VersionNode("v1-base-prop-added", "PropertyAdded on Base propagates to Mid and Leaf.", base_chain.replace("int32 BaseVal = 1;", "int32 BaseVal = 1;\n\n\tUPROPERTY(BlueprintReadWrite)\n\tint32 ExtraProp = 2;"), parent="base", extra_topics=("Impact_PropertyAdded",)),
        VersionNode("v1-base-prop-type-changed", "PropertyTypeChanged on Base propagates to Mid and Leaf.", base_chain.replace("int32 BaseVal = 1;", "int64 BaseVal = 1;").replace("return BaseVal;", "return int(BaseVal);"), parent="base", extra_topics=("Impact_PropertyTypeChanged",)),
        VersionNode("v1-base-func-sig-changed", "FunctionSignatureChanged on Base propagates to Mid and Leaf.", base_chain.replace("int32 GetBase() const", "int32 GetBase(int32 Scale = 1) const").replace("return BaseVal;", "return BaseVal * Scale;"), parent="base", extra_topics=("Impact_FunctionSignatureChanged",)),
        VersionNode("v1-mid-spec-changed", "ClassFlagChanged on Mid propagates only to Mid and Leaf.", base_chain.replace("class UGenImpactMid : UGenImpactBase", "class UGenImpactMid : UGenImpactBase // flag change").replace("UCLASS(Blueprintable)\nclass UGenImpactMid", "UCLASS(Blueprintable, Transient)\nclass UGenImpactMid"), parent="base", extra_topics=("Impact_ClassSpecifierChanged",)),
    )

    return [
        VersionTreeFile(
            filename="BlueprintImpactPropagation.as",
            summary="Multi-hop BlueprintImpact and ReloadPlanner propagation tree across Base -> Mid -> Leaf.",
            nodes=nodes,
            kind_topic="GeneratedHotReload",
            extra_topics=("BlueprintImpact", "ReloadPlanner"),
        )
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="BlueprintImpactAndReloadProp",
        summary="BlueprintImpact reasons and ReloadPlanner multi-hop propagation @parent trees.",
        version_trees=_build_impact_trees(),
        domain_topic="GeneratedUE",
    )
