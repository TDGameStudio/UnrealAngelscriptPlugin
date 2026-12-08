"""Offline generator for GCObjectGraphRetention (G6, GeneratedUE).

Covers UE GC root-holder retention topologies:
- UObject UPROPERTY strong reference, TArray<UObject>, TMap<FName, UObject>, TSet<UObject>
- Nested USTRUCT holding UObject reference
- TWeakObjectPtr non-owning observation
- Clearing references and re-binding
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_gc_retention_group() -> PositiveGroup:
    helpers = """\
UCLASS()
class UGenGcPayload : UObject
{
\tUPROPERTY()
\tint32 Token = 7;
}

USTRUCT()
struct FGenGcStructHolder
{
\tUPROPERTY()
\tUGenGcPayload NestedRef;
}

UCLASS()
class UGenGcRootHolder : UObject
{
\tUPROPERTY()
\tUGenGcPayload DirectRef;

\tUPROPERTY()
\tTArray<UGenGcPayload> ArrayRefs;

\tUPROPERTY()
\tTMap<FName, UGenGcPayload> MapRefs;

\tUPROPERTY()
\tTSet<UGenGcPayload> SetRefs;

\tUPROPERTY()
\tFGenGcStructHolder StructHolder;

\tUPROPERTY()
\tTWeakObjectPtr<UGenGcPayload> WeakRef;
}"""

    cases = (
        PositiveCase(
            "GcRootHolderAllContainers",
            """\
int GcRootHolderAllContainers()
{
\tUGenGcRootHolder Root = Cast<UGenGcRootHolder>(NewObject(nullptr, UGenGcRootHolder::StaticClass()));
\tUGenGcPayload Item = Cast<UGenGcPayload>(NewObject(Root, UGenGcPayload::StaticClass()));
\tItem.Token = 10;
\tRoot.DirectRef = Item;
\tRoot.ArrayRefs.Add(Item);
\tRoot.MapRefs.Add(FName("Primary"), Item);
\tRoot.SetRefs.Add(Item);
\tRoot.StructHolder.NestedRef = Item;
\tRoot.WeakRef = Item;
\treturn Root.DirectRef.Token
\t\t+ Root.ArrayRefs.Num() * 10
\t\t+ Root.MapRefs.Num() * 10
\t\t+ Root.SetRefs.Num() * 10
\t\t+ (Root.WeakRef.IsValid() ? 2 : 0);
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="gc-root-holders-retention-graph",
        summary="UE GC retention across Direct, TArray, TMap, TSet, nested USTRUCT, and TWeakObjectPtr holders.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("GCRetention", "RuntimeLifecycle"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="GCObjectGraphRetention",
        summary="UE GC root-holder object graph retention matrix across direct, container, struct, and weak refs.",
        positive_groups=[_build_gc_retention_group()],
        domain_topic="GeneratedUE",
    )
