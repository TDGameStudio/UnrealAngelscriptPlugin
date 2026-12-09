"""Offline generator for UStructDelegateContainerMatrix (G2, GeneratedUE).

Covers:
1. USTRUCT holding primitives, nested USTRUCTs, TArray<int32>, TMap<FName, int32>, and TSet<int32>.
2. USTRUCT value-copy isolation and UFUNCTION const& / inout reference parameter passing.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_ustruct_container_group() -> PositiveGroup:
    helpers = """\
USTRUCT()
struct FGenInnerData
{
\tUPROPERTY()
\tint32 Key = 0;

\tUPROPERTY()
\tfloat32 Weight = 1.0f;
}

USTRUCT()
struct FGenCompositeStruct
{
\tUPROPERTY()
\tTArray<int32> Scores;

\tUPROPERTY()
\tTMap<FName, int32> Lookup;

\tUPROPERTY()
\tTSet<int32> UniqueIds;

\tUPROPERTY()
\tFGenInnerData Inner;
}

UCLASS()
class UGenStructHost : UObject
{
\tUPROPERTY()
\tFGenCompositeStruct Payload;

\tUFUNCTION()
\tint32 Summarize(const FGenCompositeStruct& Data) const
\t{
\t\tint32 Sum = Data.Inner.Key + Data.UniqueIds.Num();
\t\tfor (int32 V : Data.Scores) Sum += V;
\t\treturn Sum;
\t}

\tUFUNCTION()
\tvoid ScaleInnerKey(FGenInnerData& InOutInner, int32 Factor) const
\t{
\t\tInOutInner.Key = InOutInner.Key * Factor;
\t}
}"""

    cases = (
        PositiveCase(
            "UStructContainerRoundTrip",
            """\
int UStructContainerRoundTrip()
{
\tUGenStructHost Host = Cast<UGenStructHost>(NewObject(nullptr, UGenStructHost::StaticClass()));
\tHost.Payload.Inner.Key = 10;
\tHost.Payload.Scores.Add(5);
\tHost.Payload.Scores.Add(7);
\tHost.Payload.UniqueIds.Add(100);
\tHost.Payload.UniqueIds.Add(200);
\tHost.Payload.Lookup.Add(FName("Alpha"), 18);
\tint32 Found = 0;
\tHost.Payload.Lookup.Find(FName("Alpha"), Found);
\treturn Host.Summarize(Host.Payload) + Found;
}""",
            str(10 + 2 + 5 + 7 + 18),
        ),
        PositiveCase(
            "UStructValueCopyIsolation",
            """\
int UStructValueCopyIsolation()
{
\tFGenCompositeStruct A;
\tA.Scores.Add(11);
\tFGenCompositeStruct B = A;
\tB.Scores.Add(22);
\treturn A.Scores.Num() * 10 + B.Scores.Num();
}""",
            "12",
        ),
        PositiveCase(
            "UStructInOutRefMutation",
            """\
int UStructInOutRefMutation()
{
\tUGenStructHost Host = Cast<UGenStructHost>(NewObject(nullptr, UGenStructHost::StaticClass()));
\tFGenInnerData Local;
\tLocal.Key = 7;
\tHost.ScaleInnerKey(Local, 6);
\treturn Local.Key;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="ue-ustruct-containers-and-copy",
        summary="USTRUCT embedding TArray/TMap/TSet/nested USTRUCT and value-copy isolation.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("USTRUCT", "Containers"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UStructDelegateContainerMatrix",
        summary="USTRUCT with UE containers, value-copy isolation, and UFUNCTION const-ref parameter passing.",
        positive_groups=[_build_ustruct_container_group()],
        domain_topic="GeneratedUE",
    )
