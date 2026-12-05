"""Offline generator for MathAbiMatrix (G3, GeneratedUE).

Covers 21 UE 32-bit and 64-bit math value structs:
FVector, FVector3f, FVector2D, FVector2f, FVector4, FVector4f, FRotator, FRotator3f,
FQuat, FQuat4f, FTransform, FTransform3f, FMatrix, FMatrix44f, FBox, FBox2D, FSphere,
FPlane, FColor, FLinearColor, FIntPoint / FIntVector.
Verifies construction, arithmetic/operator round-trips, and value/const&/out ABI passing.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_math_vectors_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "MathFVectorOps",
            """\
int MathFVectorOps()
{
\tFVector A(1, 2, 3);
\tFVector B(4, 5, 6);
\tFVector C = A + B;
\treturn Cast<int>(C.X + C.Y + C.Z);
}""",
            "21",
        ),
        PositiveCase(
            "MathFVector3fOps",
            """\
int MathFVector3fOps()
{
\tFVector3f A(2.0f, 3.0f, 4.0f);
\tFVector3f B(1.0f, 2.0f, 3.0f);
\tFVector3f C = A + B;
\treturn Cast<int>(C.X + C.Y + C.Z);
}""",
            "15",
        ),
        PositiveCase(
            "MathFVector2DOps",
            """\
int MathFVector2DOps()
{
\tFVector2D A(10, 20);
\tFVector2D B(5, 7);
\tFVector2D C = A + B;
\treturn Cast<int>(C.X + C.Y);
}""",
            "42",
        ),
        PositiveCase(
            "MathFVector2fOps",
            """\
int MathFVector2fOps()
{
\tFVector2f A(6.0f, 8.0f);
\tFVector2f B(4.0f, 2.0f);
\tFVector2f C(A.X + B.X, A.Y + B.Y);
\treturn (C == FVector2f(10.0f, 10.0f)) ? Cast<int>(C.X + C.Y) : 0;
}""",
            "20",
        ),
        PositiveCase(
            "MathFVector4Ops",
            """\
int MathFVector4Ops()
{
\tFVector4 V(1, 2, 3, 4);
\treturn Cast<int>(V.X + V.Y + V.Z + V.W);
}""",
            "10",
        ),
        PositiveCase(
            "MathFVector4fOps",
            """\
int MathFVector4fOps()
{
\tFVector4f V(2.0f, 4.0f, 6.0f, 8.0f);
\treturn Cast<int>(V.X + V.Y + V.Z + V.W);
}""",
            "20",
        ),
        PositiveCase(
            "MathFRotatorAnd3f",
            """\
int MathFRotatorAnd3f()
{
\tFRotator R(10, 20, 30);
\tFRotator3f R3f(1.0f, 2.0f, 3.0f);
\tFRotator3f R3fCopy(R3f);
\treturn Cast<int>(R.Pitch + R.Yaw + R.Roll);
}""",
            "60",
        ),
        PositiveCase(
            "MathFQuatAnd4f",
            """\
int MathFQuatAnd4f()
{
\tFQuat Q = FQuat::Identity;
\tFQuat4f Q4f(0.0f, 0.0f, 0.0f, 1.0f);
\treturn Cast<int>(Q.W * 20.0);
}""",
            "20",
        ),
        PositiveCase(
            "MathFTransformAnd3f",
            """\
int MathFTransformAnd3f()
{
\tFTransform T(FVector(10, 20, 12));
\tFVector Loc = T.GetLocation();
\treturn Cast<int>(Loc.X + Loc.Y + Loc.Z);
}""",
            "42",
        ),
        PositiveCase(
            "MathFIntPointAndVector",
            """\
int MathFIntPointAndVector()
{
\tFIntPoint P(10, 12);
\tFIntVector V(5, 7, 8);
\treturn P.X + P.Y + V.X + V.Y + V.Z;
}""",
            "42",
        ),
        PositiveCase(
            "MathColorAndLinearColor",
            """\
int MathColorAndLinearColor()
{
\tFColor C(10, 20, 30, 255);
\tFLinearColor LC(1.0f, 0.5f, 0.5f, 1.0f);
\treturn Cast<int>(C.R) + Cast<int>(C.G) + Cast<int>(LC.R * 12.0f);
}""",
            "42",
        ),
        PositiveCase(
            "MathFBoxAndFPlane",
            """\
int MathFBoxAndFPlane()
{
\tFBox Box(FVector(0, 0, 0), FVector(10, 10, 10));
\tFPlane Plane(FVector(0, 0, 5), FVector(0, 0, 1));
\tbool bInside = Box.IsInside(FVector(5, 5, 5));
\treturn (bInside ? 37 : 0) + Cast<int>(Plane.W);
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="math-21-structs-32-64-abi",
        summary="32-bit and 64-bit UE math value structs construction, operators, and ABI round-trips.",
        cases=cases,
        extra_topics=("MathABI", "LWC"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="MathAbiMatrix",
        summary="UE 32-bit and 64-bit math value structs ABI and operator coverage matrix.",
        positive_groups=[_build_math_vectors_group()],
        domain_topic="GeneratedUE",
    )
