"""Offline generator for AbiSretUE (G8, GeneratedUE).

Targets UE USTRUCT / math struct `sret` returns (FVector 24B, FQuat 32B, FTransform 96B,
custom USTRUCT 48B) combined with odd-byte parameters across UFUNCTION boundaries.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_sret_ue_group() -> PositiveGroup:
    helpers = """\
USTRUCT()
struct FGenSret48B
{
\tUPROPERTY()
\tFVector Pos = FVector(0, 0, 0);

\tUPROPERTY()
\tFVector Vel = FVector(0, 0, 0);
}

UCLASS()
class UGenSretHost : UObject
{
\tUFUNCTION()
\tFTransform MakeTransformWithOddArgs(uint8 Pad, int32 Scale, FVector BaseLoc) const
\t{
\t\treturn FTransform(BaseLoc + FVector(Scale + Pad, 0, 0));
\t}

\tUFUNCTION()
\tFGenSret48B Make48B(bool Flag, int32 Seed) const
\t{
\t\tFGenSret48B R;
\t\tR.Pos = FVector(Seed, Seed + 1, Seed + 2);
\t\tR.Vel = FVector(Flag ? 10 : 0, 2, 3);
\t\treturn R;
\t}
}"""

    cases = (
        PositiveCase(
            "UeSretFTransform96B",
            """\
int UeSretFTransform96B()
{
\tUGenSretHost H = Cast<UGenSretHost>(NewObject(nullptr, UGenSretHost::StaticClass()));
\tFTransform T = H.MakeTransformWithOddArgs(2, 10, FVector(10, 10, 10));
\tFVector L = T.GetLocation();
\treturn Cast<int>(L.X + L.Y + L.Z);
}""",
            "42",
        ),
        PositiveCase(
            "UeSretCustom48B",
            """\
int UeSretCustom48B()
{
\tUGenSretHost H = Cast<UGenSretHost>(NewObject(nullptr, UGenSretHost::StaticClass()));
\tFGenSret48B B = H.Make48B(true, 8);
\treturn Cast<int>(B.Pos.X + B.Pos.Y + B.Pos.Z + B.Vel.X + B.Vel.Y + B.Vel.Z);
}""",
            str(8 + 9 + 10 + 10 + 2 + 3),
        ),
    )
    return PositiveGroup(
        version_tag="abi-sret-ue-48b-and-96b",
        summary="UE 48B USTRUCT and 96B FTransform sret returns with odd-byte arguments.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("AbiSretUE", "RegressionB1B7"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="AbiSretUE",
        summary="UE USTRUCT and FTransform (96B) sret return ABI regression matrix.",
        positive_groups=[_build_sret_ue_group()],
        domain_topic="GeneratedUE",
    )
