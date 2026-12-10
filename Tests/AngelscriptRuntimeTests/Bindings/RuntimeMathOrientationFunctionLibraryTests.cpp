// Migrated from Legacy/FunctionLibraries/AngelscriptMathOrientationFunctionLibraryTests.cpp (all 2 methods).
#include "BindTestHarness.h"
#include "Bindings/RuntimeFunctionLibraryTestUtils.h"
#include "Math/Quat.h"
#include "Math/RotationMatrix.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeMathOrientationFunctionLibraryTestsPrivate
{
bool VectorsNear(const FVector& A, const FVector& B, double Tol = 1.e-3)
{
	return A.Equals(B, Tol);
}
bool RotatorsNear(const FRotator& A, const FRotator& B, double Tol = 0.05)
{
	return A.Equals(B, Tol);
}
bool QuatsNear(const FQuat& A, const FQuat& B, double Tol = 1.e-3)
{
	return A.Equals(B, Tol) || A.Equals(-B, Tol);
}
bool TransformsNear(const FTransform& A, const FTransform& B)
{
	return VectorsNear(A.GetLocation(), B.GetLocation(), 0.05)
		&& QuatsNear(A.GetRotation(), B.GetRotation(), 1.e-2)
		&& VectorsNear(A.GetScale3D(), B.GetScale3D(), 1.e-2);
}

struct FMathOrientationFixture : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void FactoriesAndTransformMutators()
	{
		::AngelscriptBindTest::FRuntimeTestModule Mod(*TestRunner, TEXT("ASMath_Orientation_FactoriesAndMutators"), TEXT(R"AS(
			FRotator GetAxesRotator()
			{
				return FRotator::MakeFromAxes(FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f));
			}
			FVector GetAxesForward() { return GetAxesRotator().GetForwardVector(); }
			FVector GetAxesForwardMember() { const FRotator Rotator = GetAxesRotator(); return Rotator.GetForwardVector(); }
			FVector GetAxesRight() { return GetAxesRotator().GetRightVector(); }
			FVector GetAxesRightMember() { const FRotator Rotator = GetAxesRotator(); return Rotator.GetRightVector(); }
			FVector GetAxesUp() { return GetAxesRotator().GetUpVector(); }
			FVector GetAxesUpMember() { const FRotator Rotator = GetAxesRotator(); return Rotator.GetUpVector(); }
			FRotator GetComposedRotator()
			{
				const FRotator A = FRotator(0.0f, 90.0f, 0.0f);
				const FRotator B = FRotator(45.0f, 0.0f, 0.0f);
				return A.Compose(B);
			}
			double GetRotatorAngularDistance()
			{
				const FRotator A = FRotator(0.0f, 0.0f, 0.0f);
				const FRotator B = FRotator(0.0f, 90.0f, 0.0f);
				return A.AngularDistance(B);
			}
			FQuat GetQuatFromX() { return FQuat::MakeFromX(FVector(1.0f, 1.0f, 0.0f)); }
			FQuat GetQuatFromY() { return FQuat::MakeFromY(FVector(-1.0f, 1.0f, 0.0f)); }
			FQuat GetQuatFromZ() { return FQuat::MakeFromZ(FVector(0.0f, 0.0f, 1.0f)); }
			FQuat GetQuatFromXY() { return FQuat::MakeFromXY(FVector(1.0f, 1.0f, 0.0f), FVector(-1.0f, 1.0f, 0.0f)); }
			FQuat GetQuatFromXZ() { return FQuat::MakeFromXZ(FVector(1.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f)); }
			FQuat GetQuatFromYX() { return FQuat::MakeFromYX(FVector(-1.0f, 1.0f, 0.0f), FVector(1.0f, 1.0f, 0.0f)); }
			FQuat GetQuatFromYZ() { return FQuat::MakeFromYZ(FVector(-1.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f)); }
			FQuat GetQuatFromZX() { return FQuat::MakeFromZX(FVector(0.0f, 0.0f, 1.0f), FVector(1.0f, 1.0f, 0.0f)); }
			FQuat GetQuatFromZY() { return FQuat::MakeFromZY(FVector(0.0f, 0.0f, 1.0f), FVector(-1.0f, 1.0f, 0.0f)); }
			FTransform GetBlendTransform()
			{
				FTransform Result;
				const FTransform A = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
				const FTransform B = FTransform(FRotator(-20.0f, 70.0f, 10.0f), FVector(-40.0f, 80.0f, 5.0f), FVector(0.5f, 1.5f, 1.0f));
				Result.Blend(A, B, 0.25f);
				return Result;
			}
			FTransform GetBlendWithTransform()
			{
				FTransform Result = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
				const FTransform Other = FTransform(FRotator(-20.0f, 70.0f, 10.0f), FVector(-40.0f, 80.0f, 5.0f), FVector(0.5f, 1.5f, 1.0f));
				Result.BlendWith(Other, 0.5f);
				return Result;
			}
			FTransform GetSetRotationTransform()
			{
				FTransform Result = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
				Result.SetRotation(FRotator(-30.0f, 15.0f, 45.0f));
				return Result;
			}
		)AS"));
		if (!Mod.IsValid()) return;

		const FVector CanonicalForward(1.0, 0.0, 0.0), CanonicalRight(0.0, 1.0, 0.0), CanonicalUp(0.0, 0.0, 1.0);
		const FRotator ComposeA(0.0, 90.0, 0.0), ComposeB(45.0, 0.0, 0.0);
		const FVector FactoryX(1.0, 1.0, 0.0), FactoryY(-1.0, 1.0, 0.0), FactoryZ(0.0, 0.0, 1.0);
		const FTransform TransformA(FRotator(10.0, 20.0, 30.0), FVector(100.0, -50.0, 25.0), FVector(1.25, 0.75, 2.0));
		const FTransform TransformB(FRotator(-20.0, 70.0, 10.0), FVector(-40.0, 80.0, 5.0), FVector(0.5, 1.5, 1.0));
		const FRotator ReplacementRotation(-30.0, 15.0, 45.0);

		auto EvalStruct = [&](const TCHAR* Decl, auto& Out) -> bool { return Mod.CallStruct(Decl, Out); };

		FRotator AxesRot, ComposedRot;
		FVector AxesF, AxesFM, AxesR, AxesRM, AxesU, AxesUM;
		double AngDist = 0.0;
		FQuat QX, QY, QZ, QXY, QXZ, QYX, QYZ, QZX, QZY;
		FTransform BlendT, BlendWithT, SetRotT;

		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FRotator GetAxesRotator()"), AxesRot)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FVector GetAxesForward()"), AxesF)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FVector GetAxesForwardMember()"), AxesFM)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FVector GetAxesRight()"), AxesR)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FVector GetAxesRightMember()"), AxesRM)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FVector GetAxesUp()"), AxesU)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FVector GetAxesUpMember()"), AxesUM)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FRotator GetComposedRotator()"), ComposedRot)));
		ASSERT_THAT(IsTrue(Mod.CallDouble(TEXT("double GetRotatorAngularDistance()"), AngDist)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromX()"), QX)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromY()"), QY)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromZ()"), QZ)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromXY()"), QXY)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromXZ()"), QXZ)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromYX()"), QYX)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromYZ()"), QYZ)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromZX()"), QZX)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FQuat GetQuatFromZY()"), QZY)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FTransform GetBlendTransform()"), BlendT)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FTransform GetBlendWithTransform()"), BlendWithT)));
		ASSERT_THAT(IsTrue(EvalStruct(TEXT("FTransform GetSetRotationTransform()"), SetRotT)));

		const FRotator ExpectedAxes = FMatrix(CanonicalForward, CanonicalRight, CanonicalUp, FVector::ZeroVector).Rotator();
		const FRotator ExpectedComposed = FRotator(FQuat(ComposeB) * FQuat(ComposeA));
		const double ExpectedAngDist = FMath::RadiansToDegrees(FQuat(FRotator::ZeroRotator).AngularDistance(FQuat(FRotator(0.0, 90.0, 0.0))));
		FTransform ExpBlend; ExpBlend.Blend(TransformA, TransformB, 0.25f);
		FTransform ExpBlendWith = TransformA; ExpBlendWith.BlendWith(TransformB, 0.5f);
		FTransform ExpSetRot = TransformA; ExpSetRot.SetRotation(ReplacementRotation.Quaternion());

		ASSERT_THAT(IsTrue(RotatorsNear(AxesRot, ExpectedAxes)));
		ASSERT_THAT(IsTrue(VectorsNear(AxesF, CanonicalForward)));
		ASSERT_THAT(IsTrue(VectorsNear(AxesFM, CanonicalForward)));
		ASSERT_THAT(IsTrue(VectorsNear(AxesR, CanonicalRight)));
		ASSERT_THAT(IsTrue(VectorsNear(AxesRM, CanonicalRight)));
		ASSERT_THAT(IsTrue(VectorsNear(AxesU, CanonicalUp)));
		ASSERT_THAT(IsTrue(VectorsNear(AxesUM, CanonicalUp)));
		ASSERT_THAT(IsTrue(RotatorsNear(ComposedRot, ExpectedComposed)));
		ASSERT_THAT(IsTrue(FMath::Abs(AngDist - ExpectedAngDist) <= 0.05));
		ASSERT_THAT(IsTrue(QuatsNear(QX, FRotationMatrix::MakeFromX(FactoryX).ToQuat())));
		ASSERT_THAT(IsTrue(QuatsNear(QY, FRotationMatrix::MakeFromY(FactoryY).ToQuat())));
		ASSERT_THAT(IsTrue(QuatsNear(QZ, FRotationMatrix::MakeFromZ(FactoryZ).ToQuat())));
		ASSERT_THAT(IsTrue(QuatsNear(QXY, FRotationMatrix::MakeFromXY(FactoryX, FactoryY).ToQuat())));
		ASSERT_THAT(IsTrue(QuatsNear(QXZ, FRotationMatrix::MakeFromXZ(FactoryX, FactoryZ).ToQuat())));
		ASSERT_THAT(IsTrue(QuatsNear(QYX, FRotationMatrix::MakeFromYX(FactoryY, FactoryX).ToQuat())));
		ASSERT_THAT(IsTrue(QuatsNear(QYZ, FRotationMatrix::MakeFromYZ(FactoryY, FactoryZ).ToQuat())));
		ASSERT_THAT(IsTrue(QuatsNear(QZX, FRotationMatrix::MakeFromZX(FactoryZ, FactoryX).ToQuat())));
		ASSERT_THAT(IsTrue(QuatsNear(QZY, FRotationMatrix::MakeFromZY(FactoryZ, FactoryY).ToQuat())));
		ASSERT_THAT(IsTrue(TransformsNear(BlendT, ExpBlend)));
		ASSERT_THAT(IsTrue(TransformsNear(BlendWithT, ExpBlendWith)));
		ASSERT_THAT(IsTrue(TransformsNear(SetRotT, ExpSetRot)));
		ASSERT_THAT(IsTrue(VectorsNear(SetRotT.GetLocation(), TransformA.GetLocation())));
		ASSERT_THAT(IsTrue(VectorsNear(SetRotT.GetScale3D(), TransformA.GetScale3D())));
	}

	void StaticDeltaAndRelativeHelpers()
	{
		::AngelscriptBindTest::FRuntimeTestModule Mod(*TestRunner, TEXT("ASMath_Orientation_StaticDelta"), TEXT(R"AS(
			int QuatDeltaRoundTrips()
			{
				const FQuat Origin = FQuat(FRotator(0.0f, 15.0f, 0.0f));
				const FQuat Target = FQuat(FRotator(10.0f, 75.0f, 5.0f));
				const FQuat Delta = FQuat::GetDelta(Origin, Target);
				return FQuat::ApplyDelta(Origin, Delta).Equals(Target, 0.001f) ? 1 : 0;
			}
			int QuatRelativeRoundTrips()
			{
				const FQuat Parent = FQuat(FRotator(0.0f, 45.0f, 0.0f));
				const FQuat Child = FQuat(FRotator(20.0f, 90.0f, 0.0f));
				const FQuat Relative = FQuat::GetRelative(Parent, Child);
				return FQuat::ApplyRelative(Parent, Relative).Equals(Child, 0.001f) ? 1 : 0;
			}
			int QuatAngularVelocityRoundTrips()
			{
				const FVector AngularVelocity = FVector(0.0f, 0.0f, 2.0f);
				const FQuat Delta = FQuat::MakeDeltaRotationFromAngularVelocity(AngularVelocity, 0.5f);
				const FVector RoundTrip = FQuat::MakeAngularVelocityFromDeltaRotation(Delta, 0.5f);
				return RoundTrip.Equals(AngularVelocity, 0.001f) ? 1 : 0;
			}
			int RotatorDeltaRoundTrips()
			{
				const FRotator Origin = FRotator(0.0f, 15.0f, 0.0f);
				const FRotator Target = FRotator(10.0f, 75.0f, 5.0f);
				const FRotator Delta = FRotator::GetDelta(Origin, Target);
				return FRotator::ApplyDelta(Origin, Delta).Equals(Target, 0.05f) ? 1 : 0;
			}
			int RotatorRelativeRoundTrips()
			{
				const FRotator Parent = FRotator(0.0f, 45.0f, 0.0f);
				const FRotator Child = FRotator(20.0f, 90.0f, 0.0f);
				const FRotator Relative = FRotator::GetRelative(Parent, Child);
				return FRotator::ApplyRelative(Parent, Relative).Equals(Child, 0.05f) ? 1 : 0;
			}
			int TransformDeltaRoundTrips()
			{
				const FTransform Origin = FTransform(FRotator(0.0f, 15.0f, 0.0f), FVector(10.0f, 0.0f, 0.0f), FVector::OneVector);
				const FTransform Target = FTransform(FRotator(10.0f, 75.0f, 5.0f), FVector(25.0f, -5.0f, 2.0f), FVector::OneVector);
				const FTransform Delta = FTransform::GetDelta(Origin, Target);
				return FTransform::ApplyDelta(Origin, Delta).Equals(Target, 0.01f) ? 1 : 0;
			}
			int TransformRelativeRoundTrips()
			{
				const FTransform Parent = FTransform(FRotator(0.0f, 45.0f, 0.0f), FVector(100.0f, 0.0f, 0.0f), FVector::OneVector);
				const FTransform Child = FTransform(FRotator(20.0f, 90.0f, 0.0f), FVector(150.0f, 40.0f, 10.0f), FVector(1.0f, 2.0f, 1.0f));
				const FTransform Relative = FTransform::GetRelative(Parent, Child);
				return FTransform::ApplyRelative(Parent, Relative).Equals(Child, 0.01f) ? 1 : 0;
			}
		)AS"));
		if (!Mod.IsValid()) return;

		for (const TCHAR* Decl : {
			TEXT("int QuatDeltaRoundTrips()"),
			TEXT("int QuatRelativeRoundTrips()"),
			TEXT("int QuatAngularVelocityRoundTrips()"),
			TEXT("int RotatorDeltaRoundTrips()"),
			TEXT("int RotatorRelativeRoundTrips()"),
			TEXT("int TransformDeltaRoundTrips()"),
			TEXT("int TransformRelativeRoundTrips()")})
		{
			int32 Val = 0;
			ASSERT_THAT(IsTrue(Mod.CallInt(Decl, Val)));
			ASSERT_THAT(AreEqual(1, Val));
		}
	}
};
}

TEST_CASE("AngelscriptBind.FunctionLibraries.MathOrientation.FactoriesAndTransformMutators", "[Bindings][FunctionLibraries]")
{
	RuntimeMathOrientationFunctionLibraryTestsPrivate::FMathOrientationFixture F; F.FactoriesAndTransformMutators();
}
TEST_CASE("AngelscriptBind.FunctionLibraries.MathOrientation.StaticDeltaAndRelativeHelpers", "[Bindings][FunctionLibraries]")
{
	RuntimeMathOrientationFunctionLibraryTestsPrivate::FMathOrientationFixture F; F.StaticDeltaAndRelativeHelpers();
}
#endif
