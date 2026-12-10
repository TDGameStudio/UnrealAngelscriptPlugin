#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "FunctionLibraries/AngelscriptMathLibrary.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;

struct FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	static asIScriptModule* CompileQuatExpression(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		return Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)
			? Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name)) : nullptr;
	}


	// Helper
	template <typename T>
	void ExpectGlobalReturn(asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		T Result{};
		if constexpr (std::is_same_v<T, float>)
		{
			Result = static_cast<float>(Invoker.CallAndReturn<double>(0.0));
		}
		else if constexpr (std::is_same_v<T, bool>
			|| std::is_same_v<T, int32>
			|| std::is_same_v<T, double>)
		{
			Result = Invoker.CallAndReturn<T>(T{});
		}
		else
		{
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
		}
		TestRunner->TestEqual(Message, Result, Expected);
	}

	// Helper for FQuat with tolerance
	void ExpectQuatNearlyEqual(asIScriptModule* Module, const TCHAR* Declaration, const FQuat& Expected, const TCHAR* Message, double Tolerance = 0.001)
	{
		FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		FQuat Result = FQuat::Identity;
		ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
		TestRunner->TestTrue(Message, Result.Equals(Expected, Tolerance));
	}

	// Helper for FVector with tolerance
	void ExpectVectorNearlyEqual(asIScriptModule* Module, const TCHAR* Declaration, const FVector& Expected, const TCHAR* Message, double Tolerance = 0.001)
	{
		FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		FVector Result = FVector::ZeroVector;
		ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
		TestRunner->TestTrue(Message, Result.Equals(Expected, Tolerance));
	}

	// Helper for FRotator with tolerance
	void ExpectRotatorNearlyEqual(asIScriptModule* Module, const TCHAR* Declaration, const FRotator& Expected, const TCHAR* Message, double Tolerance = 0.001)
	{
		FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		FRotator Result;
		ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
		TestRunner->TestTrue(Message, Result.Equals(Expected, Tolerance));
	}

	// -------------------------------------------------------------------------
	// FQuat construction: default, parameterized, constants, from rotator.

	void QuatConstruction()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FQuat ConstructDefault()
		{
			return FQuat();
		}

		FQuat ConstructFourParams()
		{
			return FQuat(0, 0, 0, 1);
		}

		FQuat ConstructIdentity()
		{
			return FQuat::Identity;
		}

		FQuat ConstructFromRotator()
		{
			return FQuat(FRotator(0, 90, 0));
		}

		FQuat ConstructFromAxisAngle()
		{
			FVector axis = FVector::UpVector;
			float angleRad = 1.5708; // 90 degrees in radians
			return FQuat(axis, angleRad);
		}
		)AS");
		asIScriptModule* Module = CompileQuatExpression(Runtime, TEXT("ASCovFQuatExpr_Construct"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FQuat expression publishes a module"), Module)) return;

		ExpectQuatNearlyEqual(Module, TEXT("FQuat ConstructDefault()"), FQuat::Identity, TEXT("FQuat() default"));
		ExpectQuatNearlyEqual(Module, TEXT("FQuat ConstructFourParams()"), FQuat(0, 0, 0, 1), TEXT("FQuat(0,0,0,1)"));
		ExpectQuatNearlyEqual(Module, TEXT("FQuat ConstructIdentity()"), FQuat::Identity, TEXT("FQuat::Identity"));
		ExpectQuatNearlyEqual(Module, TEXT("FQuat ConstructFromRotator()"), FQuat(FRotator(0, 90, 0)), TEXT("FQuat from FRotator"), 0.01);
		ExpectQuatNearlyEqual(Module, TEXT("FQuat ConstructFromAxisAngle()"), FQuat(FVector::UpVector, 1.5708f), TEXT("FQuat from axis-angle"), 0.01);
	}

	// -------------------------------------------------------------------------
	// FQuat member access: X, Y, Z, W.
	// -------------------------------------------------------------------------
	void QuatMemberAccess()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float GetX()
		{
			FQuat q = FQuat(0.1, 0.2, 0.3, 0.9);
			return q.X;
		}

		float GetY()
		{
			FQuat q = FQuat(0.1, 0.2, 0.3, 0.9);
			return q.Y;
		}

		float GetZ()
		{
			FQuat q = FQuat(0.1, 0.2, 0.3, 0.9);
			return q.Z;
		}

		float GetW()
		{
			FQuat q = FQuat(0.1, 0.2, 0.3, 0.9);
			return q.W;
		}

		FQuat SetX()
		{
			FQuat q = FQuat::Identity;
			q.X = 0.5;
			return q;
		}

		FQuat SetY()
		{
			FQuat q = FQuat::Identity;
			q.Y = 0.5;
			return q;
		}

		FQuat SetZ()
		{
			FQuat q = FQuat::Identity;
			q.Z = 0.5;
			return q;
		}

		FQuat SetW()
		{
			FQuat q = FQuat::Identity;
			q.W = 0.5;
			return q;
		}
		)AS");
		asIScriptModule* Module = CompileQuatExpression(Runtime, TEXT("ASCovFQuatExpr_MemberAccess"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FQuat expression publishes a module"), Module)) return;

		ExpectGlobalReturn<float>(Module, TEXT("float GetX()"), 0.1f, TEXT("FQuat.X getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetY()"), 0.2f, TEXT("FQuat.Y getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetZ()"), 0.3f, TEXT("FQuat.Z getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetW()"), 0.9f, TEXT("FQuat.W getter"));

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat SetX()"));
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FQuat.X setter"), Result.X, 0.5, 0.001);
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat SetY()"));
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FQuat.Y setter"), Result.Y, 0.5, 0.001);
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat SetZ()"));
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FQuat.Z setter"), Result.Z, 0.5, 0.001);
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat SetW()"));
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FQuat.W setter"), Result.W, 0.5, 0.001);
		}
	}

	// -------------------------------------------------------------------------
	// FQuat operators: multiplication (composition).
	// -------------------------------------------------------------------------
	void QuatMultiplicationOperator()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FQuat MultiplyQuats()
		{
			FQuat q1 = FQuat(FRotator(0, 45, 0));
			FQuat q2 = FQuat(FRotator(0, 45, 0));
			return q1 * q2;
		}

		FVector RotateVectorWithOperator()
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			FVector v = FVector(1, 0, 0);
			return q * v;
		}
		)AS");
		asIScriptModule* Module = CompileQuatExpression(Runtime, TEXT("ASCovFQuatExpr_Multiply"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FQuat expression publishes a module"), Module)) return;

		// Multiply two quaternions (should result in 90-degree yaw rotation)
		{
			FQuat q1 = FQuat(FRotator(0, 45, 0));
			FQuat q2 = FQuat(FRotator(0, 45, 0));
			FQuat Expected = q1 * q2;
			ExpectQuatNearlyEqual(Module, TEXT("FQuat MultiplyQuats()"), Expected, TEXT("quat * quat"), 0.01);
		}

		// Rotate vector with quaternion operator
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			FVector Expected = q.RotateVector(FVector(1, 0, 0));
			ExpectVectorNearlyEqual(Module, TEXT("FVector RotateVectorWithOperator()"), Expected, TEXT("quat * vector"), 0.01);
		}
	}

	// -------------------------------------------------------------------------
	// FQuat methods: Inverse, Normalize.
	// -------------------------------------------------------------------------
	void QuatInverseAndNormalize()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FQuat InverseQuat()
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			return q.Inverse();
		}

		FQuat NormalizeQuat()
		{
			FQuat q = FQuat(0.1, 0.2, 0.3, 0.9);
			return q.GetNormalized();
		}

		bool IsNormalized()
		{
			FQuat q = FQuat::Identity;
			return q.IsNormalized();
		}

		bool IsIdentityQuat()
		{
			FQuat q = FQuat::Identity;
			return q.IsIdentity();
		}
		)AS");
		asIScriptModule* Module = CompileQuatExpression(Runtime, TEXT("ASCovFQuatExpr_InverseNormalize"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FQuat expression publishes a module"), Module)) return;

		// Inverse
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			FQuat Expected = q.Inverse();
			ExpectQuatNearlyEqual(Module, TEXT("FQuat InverseQuat()"), Expected, TEXT("FQuat.Inverse()"), 0.01);
		}

		// Normalize
		{
			FQuat q = FQuat(0.1, 0.2, 0.3, 0.9);
			FQuat Expected = q.GetNormalized();
			ExpectQuatNearlyEqual(Module, TEXT("FQuat NormalizeQuat()"), Expected, TEXT("FQuat.GetNormalized()"), 0.01);
		}

		ExpectGlobalReturn<bool>(Module, TEXT("bool IsNormalized()"), true, TEXT("FQuat.IsNormalized()"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool IsIdentityQuat()"), true, TEXT("FQuat.IsIdentity()"));
	}

	// -------------------------------------------------------------------------
	// FQuat methods: RotateVector, UnrotateVector.
	// -------------------------------------------------------------------------
	void QuatRotateVector()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector RotateForwardBy90()
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			FVector v = FVector(1, 0, 0);
			return q.RotateVector(v);
		}

		FVector UnrotateVector()
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			FVector v = FVector(0, 1, 0);
			return q.UnrotateVector(v);
		}
		)AS");
		asIScriptModule* Module = CompileQuatExpression(Runtime, TEXT("ASCovFQuatExpr_RotateVector"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FQuat expression publishes a module"), Module)) return;

		// RotateVector - rotate (1,0,0) by 90 degrees yaw should give approximately (0,1,0)
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			FVector Expected = q.RotateVector(FVector(1, 0, 0));
			ExpectVectorNearlyEqual(Module, TEXT("FVector RotateForwardBy90()"), Expected, TEXT("FQuat.RotateVector()"), 0.01);
		}

		// UnrotateVector
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			FVector Expected = q.UnrotateVector(FVector(0, 1, 0));
			ExpectVectorNearlyEqual(Module, TEXT("FVector UnrotateVector()"), Expected, TEXT("FQuat.UnrotateVector()"), 0.01);
		}
	}

	// -------------------------------------------------------------------------
	// FQuat conversion: Rotator, Euler, GetAxisX/Y/Z.
	// -------------------------------------------------------------------------
	void QuatConversionMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FRotator QuatToRotator()
		{
			FQuat q = FQuat(FRotator(0, 90, 0));
			return q.Rotator();
		}

		FVector QuatEuler()
		{
			FQuat q = FQuat(FRotator(10, 20, 30));
			return q.Euler();
		}

		FVector GetForwardAxis()
		{
			FQuat q = FQuat(FRotator(0, 0, 0));
			return q.GetAxisX();
		}

		FVector GetRightAxis()
		{
			FQuat q = FQuat(FRotator(0, 0, 0));
			return q.GetAxisY();
		}

		FVector GetUpAxis()
		{
			FQuat q = FQuat(FRotator(0, 0, 0));
			return q.GetAxisZ();
		}
		)AS");
		asIScriptModule* Module = CompileQuatExpression(Runtime, TEXT("ASCovFQuatExpr_Conversion"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FQuat expression publishes a module"), Module)) return;

		// Rotator()
		ExpectRotatorNearlyEqual(Module, TEXT("FRotator QuatToRotator()"), FRotator(0, 90, 0), TEXT("FQuat.Rotator()"), 0.1);

		// Euler()
		{
			FQuat q = FQuat(FRotator(10, 20, 30));
			FVector Expected = q.Euler();
			ExpectVectorNearlyEqual(Module, TEXT("FVector QuatEuler()"), Expected, TEXT("FQuat.Euler()"), 0.1);
		}

		// GetAxisX/Y/Z
		ExpectVectorNearlyEqual(Module, TEXT("FVector GetForwardAxis()"), FVector::ForwardVector, TEXT("FQuat.GetAxisX()"), 0.01);
		ExpectVectorNearlyEqual(Module, TEXT("FVector GetRightAxis()"), FVector::RightVector, TEXT("FQuat.GetAxisY()"), 0.01);
		ExpectVectorNearlyEqual(Module, TEXT("FVector GetUpAxis()"), FVector::UpVector, TEXT("FQuat.GetAxisZ()"), 0.01);
	}

	// -------------------------------------------------------------------------
	// FQuat static methods: Slerp, MakeFromEuler.
	// -------------------------------------------------------------------------
	void QuatStaticMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FQuat SlerpQuats()
		{
			FQuat q1 = FQuat::Identity;
			FQuat q2 = FQuat(FRotator(0, 90, 0));
			return FQuat::Slerp(q1, q2, 0.5);
		}

		FQuat MakeFromEuler()
		{
			FVector euler = FVector(10, 20, 30);
			return FQuat::MakeFromEuler(euler);
		}

		FQuat FindBetweenVectors()
		{
			FVector v1 = FVector::ForwardVector;
			FVector v2 = FVector::RightVector;
			return FQuat::FindBetweenVectors(v1, v2);
		}
		)AS");
		asIScriptModule* Module = CompileQuatExpression(Runtime, TEXT("ASCovFQuatExpr_Static"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FQuat expression publishes a module"), Module)) return;

		// Slerp
		{
			FQuat q1 = FQuat::Identity;
			FQuat q2 = FQuat(FRotator(0, 90, 0));
			FQuat Expected = FQuat::Slerp(q1, q2, 0.5f);
			ExpectQuatNearlyEqual(Module, TEXT("FQuat SlerpQuats()"), Expected, TEXT("FQuat::Slerp()"), 0.01);
		}

		// MakeFromEuler
		{
			FQuat Expected = FQuat::MakeFromEuler(FVector(10, 20, 30));
			ExpectQuatNearlyEqual(Module, TEXT("FQuat MakeFromEuler()"), Expected, TEXT("FQuat::MakeFromEuler()"), 0.01);
		}

		// FindBetweenVectors
		{
			FQuat Expected = FQuat::FindBetweenVectors(FVector::ForwardVector, FVector::RightVector);
			ExpectQuatNearlyEqual(Module, TEXT("FQuat FindBetweenVectors()"), Expected, TEXT("FQuat::FindBetweenVectors()"), 0.01);
		}
	}

	void QuatAdvancedOperatorsAndMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		bool CopyAssignAndEquality()
		{
			FQuat Source = FQuat(FVector::UpVector, 1.5707963267948966);
			FQuat Copy(Source);
			FQuat Assigned;
			Assigned = Copy;
			return Assigned == Source && Assigned.Equals(Source, 0.001);
		}

		bool CompoundAndScalarOperators()
		{
			FQuat QuarterTurn = FQuat(FVector::UpVector, 1.5707963267948966);
			FQuat Working = FQuat::Identity;
			Working *= QuarterTurn;
			FQuat Inflated = Working * 2.0;
			Inflated /= 2.0;
			FQuat AddedThenSubtracted = (Working + FQuat::Identity) - FQuat::Identity;
			return Inflated.Equals(QuarterTurn, 0.001)
				&& AddedThenSubtracted.Equals(QuarterTurn, 0.001);
		}

		bool AxisAngleAndDirectionMethods()
		{
			FQuat QuarterTurn = FQuat(FVector::UpVector, 1.5707963267948966);
			FVector Axis;
			float64 Angle = 0.0;
			QuarterTurn.ToAxisAndAngle(Axis, Angle);
			return Axis.Equals(FVector::UpVector, 0.001)
				&& FMath::Abs(Angle - 1.5707963267948966) < 0.001
				&& QuarterTurn.GetForwardVector().Equals(QuarterTurn.GetAxisX(), 0.001)
				&& QuarterTurn.Vector().Equals(QuarterTurn.GetAxisX(), 0.001);
		}

		bool InterpolationAndErrorMethods()
		{
			FQuat Start = FQuat::Identity;
			FQuat End = FQuat(FVector::UpVector, 1.5707963267948966);
			FQuat Fast = FQuat::FastLerp(Start, End, 0.5).GetNormalized();
			FQuat Full = FQuat::SlerpFullPath(Start, End, 0.5);
			float64 Error = FQuat::Error(Fast, Full);
			return Fast.IsNormalized()
				&& Full.IsNormalized()
				&& Error < 0.1
				&& FQuat::ErrorAutoNormalize(Fast * 2.0, Full * 3.0) < 0.1;
		}

		bool SwingTwistAndTangents()
		{
			FQuat Rotation = FQuat(FVector::UpVector, 1.5707963267948966);
			FQuat Swing;
			FQuat Twist;
			Rotation.ToSwingTwist(FVector::UpVector, Swing, Twist);

			FQuat Tangent;
			FQuat::CalcTangents(FQuat::Identity, Rotation, FQuat(FVector::UpVector, 3.1415926535897932), 0.0, Tangent);

			return Twist.IsNormalized()
				&& Swing.IsNormalized()
				&& FMath::Abs(Rotation.GetTwistAngle(FVector::UpVector) - 1.5707963267948966) < 0.001
				&& !Tangent.ContainsNaN();
		}
		)AS");
		asIScriptModule* Module = CompileQuatExpression(Runtime, TEXT("ASCovFQuatExpr_AdvancedOps"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FQuat expression publishes a module"), Module)) return;

		ASSERT_THAT(IsNotNull(Module, TEXT("advanced FQuat expression module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("bool CopyAssignAndEquality()"));
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("copy construction, assignment, and equality should work")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("bool CompoundAndScalarOperators()"));
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("compound quaternion and scalar operators should work")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("bool AxisAngleAndDirectionMethods()"));
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("axis-angle and direction accessors should work")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("bool InterpolationAndErrorMethods()"));
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("interpolation and error helpers should work")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("bool SwingTwistAndTangents()"));
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("swing/twist and tangent helpers should work")));
		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.QuatExpressionCoverage.QuatConstruction", "[Bindings][QuatExpressionCoverage]")
{
	FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 FixtureInstance;
	FixtureInstance.QuatConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.QuatExpressionCoverage.QuatMemberAccess", "[Bindings][QuatExpressionCoverage]")
{
	FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 FixtureInstance;
	FixtureInstance.QuatMemberAccess();
}
TEST_CASE("AngelscriptBind.Bindings.QuatExpressionCoverage.QuatMultiplicationOperator", "[Bindings][QuatExpressionCoverage]")
{
	FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 FixtureInstance;
	FixtureInstance.QuatMultiplicationOperator();
}
TEST_CASE("AngelscriptBind.Bindings.QuatExpressionCoverage.QuatInverseAndNormalize", "[Bindings][QuatExpressionCoverage]")
{
	FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 FixtureInstance;
	FixtureInstance.QuatInverseAndNormalize();
}
TEST_CASE("AngelscriptBind.Bindings.QuatExpressionCoverage.QuatRotateVector", "[Bindings][QuatExpressionCoverage]")
{
	FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 FixtureInstance;
	FixtureInstance.QuatRotateVector();
}
TEST_CASE("AngelscriptBind.Bindings.QuatExpressionCoverage.QuatConversionMethods", "[Bindings][QuatExpressionCoverage]")
{
	FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 FixtureInstance;
	FixtureInstance.QuatConversionMethods();
}
TEST_CASE("AngelscriptBind.Bindings.QuatExpressionCoverage.QuatStaticMethods", "[Bindings][QuatExpressionCoverage]")
{
	FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 FixtureInstance;
	FixtureInstance.QuatStaticMethods();
}
TEST_CASE("AngelscriptBind.Bindings.QuatExpressionCoverage.QuatAdvancedOperatorsAndMethods", "[Bindings][QuatExpressionCoverage]")
{
	FBindFixture_RuntimeQuatExpressionCoverageTests_QuatExpressionCoverage_0 FixtureInstance;
	FixtureInstance.QuatAdvancedOperatorsAndMethods();
}


#endif
