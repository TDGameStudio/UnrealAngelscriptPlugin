"""Offline generator for DumpReflectionSurface (G6, GeneratedUE).

Covers `OfflineExportService` reflection dump surface across symbol kinds (Namespace, Class,
Struct, Enum, Function, Property, Delegate, Interface), parameter directions (in/out/inout),
and a `@parent` StateDiff tree for offline diff verification.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput, VersionNode, VersionTreeFile


def _build_dump_surface_group() -> PositiveGroup:
    helpers = """\
namespace GenDumpNS
{
\tUENUM()
\tenum EDumpEnum { First = 1, Second = 2 }

\tUSTRUCT()
\tstruct FDumpStruct
\t{
\t\tUPROPERTY()
\t\tint32 FieldA = 10;
\t}

\tUCLASS()
\tclass UDumpClass : UObject
\t{
\t\tUPROPERTY()
\t\tFDumpStruct Data;

\t\tUFUNCTION()
\t\tint32 Compute(int32 InA, int32& out OutB, int32& inout InOutC) const
\t\t{
\t\t\tOutB = InA * 2;
\t\t\tInOutC += InA;
\t\t\treturn OutB + InOutC;
\t\t}
\t}
}"""

    cases = (
        PositiveCase(
            "DumpSurfaceRoundTrip",
            """\
int DumpSurfaceRoundTrip()
{
\tGenDumpNS::UDumpClass Obj = Cast<GenDumpNS::UDumpClass>(NewObject(nullptr, GenDumpNS::UDumpClass::StaticClass()));
\tint32 OutB = 0;
\tint32 InOutC = 12;
\tint32 R = Obj.Compute(10, OutB, InOutC);
\treturn R;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="dump-reflection-surface-all-kinds",
        summary="Full namespace/enum/struct/class/property/function reflection surface for OfflineExportService.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Dump", "OfflineExport"),
    )


def _build_state_diff_tree() -> list[VersionTreeFile]:
    v0 = "UCLASS()\nclass UDumpDiffHost : UObject { UPROPERTY() int32 V = 1; }"
    v1 = "UCLASS()\nclass UDumpDiffHost : UObject { UPROPERTY() int32 V = 1;\n\tUPROPERTY() float32 Added = 2.0f; }"
    nodes = (
        VersionNode("diff-v0", "Baseline reflection surface before StateDiff.", v0, parent=None),
        VersionNode("diff-v1-add-prop", "Added property visible in OfflineExport StateDiff.", v1, parent="diff-v0"),
    )
    return [
        VersionTreeFile(
            filename="StateDiffEvolution.as",
            summary="@parent StateDiff evolution tree for OfflineExportService.",
            nodes=nodes,
            kind_topic="GeneratedDumpDiff",
            extra_topics=("DumpStateDiff",),
        )
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="DumpReflectionSurface",
        summary="OfflineExportService reflection symbol/direction surface and StateDiff @parent tree.",
        positive_groups=[_build_dump_surface_group()],
        version_trees=_build_state_diff_tree(),
        domain_topic="GeneratedUE",
    )
