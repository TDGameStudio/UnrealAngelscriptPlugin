"""Offline generator for DumpReflectionSurface (G6, GeneratedUE).

Covers reflection dump surface across symbol kinds (Namespace, Enum, Struct, Class, Property,
Function) and parameter directions (in, out, inout).
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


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
\t\tint32 Compute(int32 InA, int32& OutB, int32& InOutC) const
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


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="DumpReflectionSurface",
        summary="Reflection symbol and parameter-direction surface for OfflineExportService.",
        positive_groups=[_build_dump_surface_group()],
        domain_topic="GeneratedUE",
    )
