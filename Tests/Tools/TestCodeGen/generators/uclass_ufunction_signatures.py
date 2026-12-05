"""Offline generator for UClassUFunctionSignatures (G2, GeneratedUE).

Covers UCLASS/UFUNCTION parameter & return signature matrix across:
- Value, const&, out, inout directions
- Primitive, FString, FName, FVector, UObject, USTRUCT, TArray<int32> types
- Default argument values on UFUNCTIONs
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_signatures_group() -> PositiveGroup:
    helpers = """\
USTRUCT()
struct FGenSigPair
{
\tUPROPERTY()
\tint32 A = 0;

\tUPROPERTY()
\tint32 B = 0;
}

UCLASS()
class UGenSigHost : UObject
{
\tUFUNCTION()
\tint32 SigValAndDefault(int32 A, int32 B = 7) const { return A + B; }

\tUFUNCTION()
\tvoid SigOutStruct(int32 Seed, FGenSigPair& out OutPair) const
\t{
\t\tOutPair.A = Seed;
\t\tOutPair.B = Seed * 2;
\t}

\tUFUNCTION()
\tint32 SigInOutArray(TArray<int32>& inout Arr) const
\t{
\t\tArr.Add(9);
\t\tint32 Total = 0;
\t\tfor (int32 V : Arr) Total += V;
\t\treturn Total;
\t}

\tUFUNCTION()
\tint32 SigStringAndName(const FString& S, FName N) const
\t{
\t\treturn S.Len() + (N != NAME_None ? 10 : 0);
\t}

\tUFUNCTION()
\tFVector SigVectorAdd(const FVector& A, const FVector& B) const
\t{
\t\treturn A + B;
\t}
}"""

    cases = (
        PositiveCase(
            "SigDefaultParam",
            """\
int SigDefaultParam()
{
\tUGenSigHost H = Cast<UGenSigHost>(NewObject(nullptr, UGenSigHost::StaticClass()));
\treturn H.SigValAndDefault(5) + H.SigValAndDefault(5, 10);
}""",
            "27",
        ),
        PositiveCase(
            "SigOutUSTRUCT",
            """\
int SigOutUSTRUCT()
{
\tUGenSigHost H = Cast<UGenSigHost>(NewObject(nullptr, UGenSigHost::StaticClass()));
\tFGenSigPair P;
\tH.SigOutStruct(14, P);
\treturn P.A + P.B;
}""",
            "42",
        ),
        PositiveCase(
            "SigInOutTArray",
            """\
int SigInOutTArray()
{
\tUGenSigHost H = Cast<UGenSigHost>(NewObject(nullptr, UGenSigHost::StaticClass()));
\tTArray<int32> Data;
\tData.Add(3);
\tData.Add(4);
\treturn H.SigInOutArray(Data) * 10 + Data.Num();
}""",
            "163",
        ),
        PositiveCase(
            "SigFStringFName",
            """\
int SigFStringFName()
{
\tUGenSigHost H = Cast<UGenSigHost>(NewObject(nullptr, UGenSigHost::StaticClass()));
\treturn H.SigStringAndName("Hello", n"Tag");
}""",
            "15",
        ),
        PositiveCase(
            "SigFVectorReturn",
            """\
int SigFVectorReturn()
{
\tUGenSigHost H = Cast<UGenSigHost>(NewObject(nullptr, UGenSigHost::StaticClass()));
\tFVector R = H.SigVectorAdd(FVector(1, 2, 3), FVector(4, 5, 6));
\treturn Cast<int>(R.X + R.Y + R.Z);
}""",
            "21",
        ),
    )
    return PositiveGroup(
        version_tag="ue-ufunction-signature-matrix",
        summary="UFUNCTION parameter/return signatures across defaults, out USTRUCT, inout TArray, FString/FName, and FVector.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("UFUNCTION", "Signatures"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UClassUFunctionSignatures",
        summary="UCLASS/UFUNCTION parameter direction, default argument, container, and struct signature matrix.",
        positive_groups=[_build_signatures_group()],
        domain_topic="GeneratedUE",
    )
