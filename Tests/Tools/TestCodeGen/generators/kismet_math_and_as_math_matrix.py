"""Offline generator for KismetMathAndAsMathMatrix (G9, GeneratedUE).

Covers stateless pure math FunctionLibraries:
- AngelscriptMathLibrary (`FMath::SinCos`, `FMath::Modf`, `FMath::Wrap`, `FMath::WrapIndex`,
  `FMath::LerpShortestPath`, `FVector` mixins, `FRotator`/`FQuat`/`FTransform` `MakeFrom*`,
  `GetDelta`, `ApplyDelta`).
- UKismetMathLibrary core pure subset (`Clamp`, `FClamp`, `Lerp`, `NormalizeToRange`,
  `MapRangeClamped`, `VSize`, `Dot_VectorVector`, `Cross_VectorVector`, `FindLookAtRotation`,
  `RLerp`, `MakeTransform`, `ComposeTransforms`, seeded `FRandomStream`).
- UBlueprintSpringMathLibrary (`CriticalSpringDampFloat`, `CriticalSpringDampVector`,
  `CriticalSpringDampQuat`).
- UImportanceSamplingLibrary (`RandomSobolFloat`, `NextSobolFloat`).
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_as_math_library_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "AsMathSinCosAndModf",
            """\
int AsMathSinCosAndModf()
{
\tfloat32 Sin32 = 0.0f;
\tfloat32 Cos32 = 0.0f;
\tFMath::SinCos(Sin32, Cos32, 0.0f);
\tif (FMath::Abs(Sin32) > 0.001f || FMath::Abs(Cos32 - 1.0f) > 0.001f) return 1;

\tfloat64 Sin64 = 0.0;
\tfloat64 Cos64 = 0.0;
\tFMath::SinCos(Sin64, Cos64, 0.0);
\tif (FMath::Abs(Sin64) > 0.0001 || FMath::Abs(Cos64 - 1.0) > 0.0001) return 2;

\tfloat32 IntPart32 = 0.0f;
\tfloat32 Frac32 = FMath::Modf(3.25f, IntPart32);
\tif (FMath::Abs(IntPart32 - 3.0f) > 0.001f || FMath::Abs(Frac32 - 0.25f) > 0.001f) return 3;

\tfloat64 IntPart64 = 0.0;
\tfloat64 Frac64 = FMath::Modf(7.75, IntPart64);
\tif (FMath::Abs(IntPart64 - 7.0) > 0.0001 || FMath::Abs(Frac64 - 0.75) > 0.0001) return 4;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "AsMathWrapAndWrapIndex",
            """\
int AsMathWrapAndWrapIndex()
{
\tfloat64 W64 = FMath::Wrap(12.5, 0.0, 10.0);
\tif (FMath::Abs(W64 - 2.5) > 0.0001) return 1;
\tfloat32 W32 = FMath::Wrap(-2.5f, 0.0f, 10.0f);
\tif (FMath::Abs(W32 - 7.5f) > 0.001f) return 2;

\tif (FMath::WrapIndex(12, 0, 10) != 2) return 3;
\tif (FMath::WrapIndex(-1, 0, 10) != 9) return 4;
\tif (FMath::WrapIndex(uint32(13), uint32(0), uint32(5)) != uint32(3)) return 5;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "AsMathLerpShortestPath",
            """\
int AsMathLerpShortestPath()
{
\tFRotator A(0.0, 350.0, 0.0);
\tFRotator B(0.0, 10.0, 0.0);
\tFRotator Mid = FMath::LerpShortestPath(A, B, 0.5);
\tfloat64 NormYaw = FMath::Abs(Mid.Yaw);
\tif (NormYaw > 1.0 && FMath::Abs(NormYaw - 360.0) > 1.0) return 1;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "AsMathFVectorMixins",
            """\
int AsMathFVectorMixins()
{
\tFVector V(3.0, 4.0, 12.0);
\tFVector Up(0.0, 0.0, 1.0);
\tif (FMath::Abs(V.Size2D(Up) - 5.0) > 0.001) return 1;

\tFVector Other(6.0, 8.0, 99.0);
\tif (FMath::Abs(V.Dist2D(Other, Up) - 5.0) > 0.001) return 2;

\tFVector Proj = V.PointPlaneProject(FVector(0.0, 0.0, 2.0), Up);
\tif (FMath::Abs(Proj.X - 3.0) > 0.001 || FMath::Abs(Proj.Y - 4.0) > 0.001 || FMath::Abs(Proj.Z - 2.0) > 0.001) return 3;

\tFVector Constrained = V.ConstrainToPlane(Up);
\tif (FMath::Abs(Constrained.Z) > 0.001 || FMath::Abs(Constrained.X - 3.0) > 0.001) return 4;

\tFVector Moved = FVector(0.0, 0.0, 0.0).MoveTowards(FVector(10.0, 0.0, 0.0), 4.0);
\tif (FMath::Abs(Moved.X - 4.0) > 0.001) return 5;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "AsMathRotatorQuatTransformFactoriesAndDelta",
            """\
int AsMathRotatorQuatTransformFactoriesAndDelta()
{
\tFRotator RFromAxes = FRotator::MakeFromAxes(FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, 1.0));
\tif (FMath::Abs(RFromAxes.Pitch) > 0.01 || FMath::Abs(RFromAxes.Yaw) > 0.01 || FMath::Abs(RFromAxes.Roll) > 0.01) return 1;

\tFRotator ROrigin(0.0, 30.0, 0.0);
\tFRotator RTarget(0.0, 75.0, 0.0);
\tFRotator RDelta = FRotator::GetDelta(ROrigin, RTarget);
\tFRotator RApplied = FRotator::ApplyDelta(ROrigin, RDelta);
\tif (FMath::Abs(RApplied.Yaw - 75.0) > 0.05) return 2;

\tFQuat QFromX = FQuat::MakeFromX(FVector(0.0, 1.0, 0.0));
\tFVector RotatedX = QFromX.RotateVector(FVector(1.0, 0.0, 0.0));
\tif (FMath::Abs(RotatedX.Y - 1.0) > 0.001) return 3;

\tFQuat QOrigin = FQuat::MakeFromXY(FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0));
\tFQuat QTarget = FQuat::MakeFromXY(FVector(0.0, 1.0, 0.0), FVector(-1.0, 0.0, 0.0));
\tFQuat QDelta = FQuat::GetDelta(QOrigin, QTarget);
\tFQuat QApplied = FQuat::ApplyDelta(QOrigin, QDelta);
\tif (QApplied.AngularDistance(QTarget) > 0.001) return 4;

\tFTransform TIdentity = FTransform::MakeFromXY(FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0));
\tif (TIdentity.GetLocation().Size() > 0.001) return 5;

\tFTransform TOrigin(FVector(10.0, 0.0, 0.0));
\tFTransform TTarget(FVector(25.0, 5.0, -3.0));
\tFTransform TDelta = FTransform::GetDelta(TOrigin, TTarget);
\tFTransform TApplied = FTransform::ApplyDelta(TOrigin, TDelta);
\tif (TApplied.GetLocation().Distance(TTarget.GetLocation()) > 0.001) return 6;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="as-math-library-and-mixins",
        summary="AngelscriptMathLibrary scalar helpers, FVector mixins, and FRotator/FQuat/FTransform factory and delta round-trips.",
        cases=cases,
        extra_topics=("MathLibrary", "KismetMath"),
    )


def _build_kismet_math_core_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "KismetMathScalarClampLerpRange",
            """\
int KismetMathScalarClampLerpRange()
{
\tif (UKismetMathLibrary::Clamp(15, 0, 10) != 10) return 1;
\tif (UKismetMathLibrary::Clamp(-5, 0, 10) != 0) return 2;
\tif (FMath::Abs(UKismetMathLibrary::FClamp(12.5, 0.0, 10.0) - 10.0) > 0.0001) return 3;
\tif (FMath::Abs(UKismetMathLibrary::Lerp(10.0, 30.0, 0.25) - 15.0) > 0.0001) return 4;
\tif (FMath::Abs(UKismetMathLibrary::NormalizeToRange(15.0, 10.0, 20.0) - 0.5) > 0.0001) return 5;
\tif (FMath::Abs(UKismetMathLibrary::MapRangeClamped(25.0, 0.0, 10.0, 100.0, 200.0) - 200.0) > 0.0001) return 6;
\tif (FMath::Abs(UKismetMathLibrary::MapRangeClamped(5.0, 0.0, 10.0, 100.0, 200.0) - 150.0) > 0.0001) return 7;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetMathVectorAndRotationOps",
            """\
int KismetMathVectorAndRotationOps()
{
\tif (FMath::Abs(UKismetMathLibrary::VSize(FVector(3.0, 4.0, 0.0)) - 5.0) > 0.0001) return 1;
\tif (FMath::Abs(UKismetMathLibrary::Dot_VectorVector(FVector(1.0, 2.0, 3.0), FVector(4.0, 5.0, 6.0)) - 32.0) > 0.0001) return 2;

\tFVector Cross = UKismetMathLibrary::Cross_VectorVector(FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0));
\tif (FMath::Abs(Cross.Z - 1.0) > 0.0001) return 3;

\tFRotator LookAt = UKismetMathLibrary::FindLookAtRotation(FVector(0.0, 0.0, 0.0), FVector(0.0, 100.0, 0.0));
\tif (FMath::Abs(LookAt.Yaw - 90.0) > 0.05) return 4;

\tFRotator Blended = UKismetMathLibrary::RLerp(FRotator(0.0, 0.0, 0.0), FRotator(0.0, 90.0, 0.0), 0.5f, true);
\tif (FMath::Abs(Blended.Yaw - 45.0) > 0.05) return 5;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetMathTransformCompose",
            """\
int KismetMathTransformCompose()
{
\tFTransform A = UKismetMathLibrary::MakeTransform(FVector(10.0, 0.0, 0.0), FRotator(0.0, 0.0, 0.0), FVector(1.0, 1.0, 1.0));
\tFTransform B = UKismetMathLibrary::MakeTransform(FVector(0.0, 20.0, 5.0), FRotator(0.0, 0.0, 0.0), FVector(1.0, 1.0, 1.0));
\tFTransform Composed = UKismetMathLibrary::ComposeTransforms(A, B);
\tFVector Loc = Composed.GetLocation();
\tif (FMath::Abs(Loc.X - 10.0) > 0.001 || FMath::Abs(Loc.Y - 20.0) > 0.001 || FMath::Abs(Loc.Z - 5.0) > 0.001) return 1;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetMathSeededRandomStream",
            """\
int KismetMathSeededRandomStream()
{
\tFRandomStream StreamA = UKismetMathLibrary::MakeRandomStream(424242);
\tFRandomStream StreamB = UKismetMathLibrary::MakeRandomStream(424242);
\tint32 IntA = UKismetMathLibrary::RandomIntegerFromStream(StreamA, 1000);
\tint32 IntB = UKismetMathLibrary::RandomIntegerFromStream(StreamB, 1000);
\tif (IntA != IntB || IntA < 0 || IntA >= 1000) return 1;

\tfloat32 FloatA = UKismetMathLibrary::RandomFloatFromStream(StreamA);
\tfloat32 FloatB = UKismetMathLibrary::RandomFloatFromStream(StreamB);
\tif (FMath::Abs(FloatA - FloatB) > 0.00001f || FloatA < 0.0f || FloatA > 1.0f) return 2;

\tUKismetMathLibrary::ResetRandomStream(StreamA);
\tint32 IntA2 = UKismetMathLibrary::RandomIntegerFromStream(StreamA, 1000);
\tif (IntA2 != IntA) return 3;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="kismet-math-core-pure-subset",
        summary="UKismetMathLibrary core pure scalar, vector, rotator, transform, and seeded FRandomStream functions.",
        cases=cases,
        extra_topics=("MathLibrary", "KismetMath"),
    )


def _build_spring_and_sobol_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "SpringMathCriticalDampFloatVectorQuat",
            """\
int SpringMathCriticalDampFloatVectorQuat()
{
\tfloat32 X = 0.0f;
\tfloat32 V = 0.0f;
\tUBlueprintSpringMathLibrary::CriticalSpringDampFloat(X, V, 10.0f, 0.1f, 0.2f);
\tif (X <= 0.0f || X >= 10.0f || V <= 0.0f) return 1;

\tFVector VecX(0.0, 0.0, 0.0);
\tFVector VecV(0.0, 0.0, 0.0);
\tUBlueprintSpringMathLibrary::CriticalSpringDampVector(VecX, VecV, FVector(10.0, 20.0, 0.0), 0.1f, 0.2f);
\tif (VecX.X <= 0.0 || VecX.Y <= 0.0 || VecV.X <= 0.0) return 2;

\tFQuat QuatX = FQuat::Identity;
\tFVector AngVel(0.0, 0.0, 0.0);
\tFQuat TargetQ = FQuat::MakeFromX(FVector(0.0, 1.0, 0.0));
\tUBlueprintSpringMathLibrary::CriticalSpringDampQuat(QuatX, AngVel, TargetQ, 0.1f, 0.2f);
\tif (QuatX.AngularDistance(TargetQ) >= FQuat::Identity.AngularDistance(TargetQ)) return 3;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "ImportanceSamplingSobolSequence",
            """\
int ImportanceSamplingSobolSequence()
{
\tfloat32 S0 = UImportanceSamplingLibrary::RandomSobolFloat(0, 0, 0.25f);
\tfloat32 S1 = UImportanceSamplingLibrary::NextSobolFloat(1, 0, S0);
\tif (S0 < 0.0f || S0 > 1.0f) return 1;
\tif (S1 < 0.0f || S1 > 1.0f) return 2;

\tfloat32 RepeatS0 = UImportanceSamplingLibrary::RandomSobolFloat(0, 0, 0.25f);
\tif (FMath::Abs(S0 - RepeatS0) > 0.00001f) return 3;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="spring-math-and-importance-sampling",
        summary="UBlueprintSpringMathLibrary critically damped springs and UImportanceSamplingLibrary Sobol sequence determinism.",
        cases=cases,
        extra_topics=("MathLibrary", "SpringMath"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="KismetMathAndAsMathMatrix",
        summary="Stateless pure AngelscriptMathLibrary, UKismetMathLibrary, UBlueprintSpringMathLibrary, and UImportanceSamplingLibrary coverage matrix.",
        positive_groups=[
            _build_as_math_library_group(),
            _build_kismet_math_core_group(),
            _build_spring_and_sobol_group(),
        ],
        domain_topic="GeneratedUE",
    )
