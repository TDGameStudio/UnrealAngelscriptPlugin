#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeQuatBindingsCoverageTests_QuatBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }

public:
	void Identity()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASQuat_Identity"), TEXT(R"AS(
			int Quat_IdentityRoundTrip()
			{
				FQuat Q = FQuat::Identity;
				return (Q.X == 0.0 && Q.Y == 0.0 && Q.Z == 0.0 && Q.W == 1.0) ? 1 : 0;
			}

			int Quat_IsIdentity()
			{
				FQuat Q = FQuat::Identity;
				return Q.IsIdentity() ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_IdentityRoundTrip()"), TEXT("Identity components are 0,0,0,1"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_IsIdentity()"), TEXT("Identity reports IsIdentity"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void NormalizeOps()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASQuat_NormalizeOps"), TEXT(R"AS(
			int Quat_NormalizeRecoversRotation()
			{
				FQuat Q = FQuat(FVector::UpVector, 1.5707963267948966) * 3.0;
				Q.Normalize();
				FQuat Expected = FQuat(FVector::UpVector, 1.5707963267948966);
				return (Q.AngularDistance(Expected) < 0.001) ? 1 : 0;
			}

			int Quat_IsNormalizedAfterNormalize()
			{
				FQuat Q = FQuat(FVector::UpVector, 1.5707963267948966) * 3.0;
				Q.Normalize();
				return Q.IsNormalized() ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_NormalizeRecoversRotation()"), TEXT("Normalize recovers quarter-turn"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_IsNormalizedAfterNormalize()"), TEXT("IsNormalized after Normalize"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void RotateVector()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASQuat_RotateVector"), TEXT(R"AS(
			int Quat_RotateVectorMatchesNative()
			{
				const FQuat QuarterTurn = FQuat(FVector::UpVector, 1.5707963267948966);
				FVector Rotated = QuarterTurn.RotateVector(FVector::ForwardVector);
				// Quarter turn around Z should map X(1,0,0) to Y(0,1,0)
				return (Rotated.Equals(FVector::RightVector, 0.01)) ? 1 : 0;
			}

			int Quat_UnrotateVectorRecoversOriginal()
			{
				const FQuat QuarterTurn = FQuat(FVector::UpVector, 1.5707963267948966);
				FVector Rotated = QuarterTurn.RotateVector(FVector::ForwardVector);
				FVector Unrotated = QuarterTurn.UnrotateVector(Rotated);
				return Unrotated.Equals(FVector::ForwardVector, 0.01) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_RotateVectorMatchesNative()"), TEXT("RotateVector quarter-turn"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_UnrotateVectorRecoversOriginal()"), TEXT("UnrotateVector recovers original"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void InverseAndDecomp()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASQuat_InverseAndDecomp"), TEXT(R"AS(
			int Quat_InverseUndoesRotation()
			{
				FQuat Q = FQuat(FVector::UpVector, 1.5707963267948966);
				FQuat Inv = Q.Inverse();
				FQuat Combined = Q * Inv;
				return Combined.IsIdentity(0.001) ? 1 : 0;
			}

			int Quat_ToAxisAndAngle_Axis()
			{
				FVector Axis;
				float64 Angle = 0.0;
				FQuat(FVector::UpVector, 1.5707963267948966).ToAxisAndAngle(Axis, Angle);
				return Axis.Equals(FVector::UpVector, 0.001) ? 1 : 0;
			}

			int Quat_ToAxisAndAngle_Angle()
			{
				FVector Axis;
				float64 Angle = 0.0;
				FQuat(FVector::UpVector, 1.5707963267948966).ToAxisAndAngle(Axis, Angle);
				return (FMath::Abs(Angle - 1.5707963267948966) < 0.001) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_InverseUndoesRotation()"), TEXT("Inverse undoes rotation"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_ToAxisAndAngle_Axis()"), TEXT("ToAxisAndAngle reports UpVector axis"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_ToAxisAndAngle_Angle()"), TEXT("ToAxisAndAngle reports half-pi angle"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void Conversions()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASQuat_Conversions"), TEXT(R"AS(
			int Quat_RotatorConversion()
			{
				FRotator R = FQuat(FVector::UpVector, 1.5707963267948966).Rotator();
				// Quarter turn around Z = 90 degrees Yaw
				return (FMath::Abs(R.Yaw - 90.0) < 0.1) ? 1 : 0;
			}

			int Quat_MakeFromEulerRotator()
			{
				FRotator R = FQuat::MakeFromEuler(FVector(10.0, 20.0, 30.0)).Rotator();
				// MakeFromEuler(Roll=10, Pitch=20, Yaw=30) should produce non-zero rotator
				return (FMath::Abs(R.Yaw) > 0.1 || FMath::Abs(R.Pitch) > 0.1 || FMath::Abs(R.Roll) > 0.1) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_RotatorConversion()"), TEXT("Rotator() matches 90-deg yaw"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_MakeFromEulerRotator()"), TEXT("MakeFromEuler produces non-identity"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void Interpolation()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASQuat_Interpolation"), TEXT(R"AS(
			int Quat_SlerpHalfWay()
			{
				FQuat Q = FQuat::Slerp(FQuat::Identity, FQuat(FVector::UpVector, 1.5707963267948966), 0.5);
				// Half slerp of 90-degree rotation should be 45-degree rotation
				FRotator R = Q.Rotator();
				return (FMath::Abs(R.Yaw - 45.0) < 0.5) ? 1 : 0;
			}

			int Quat_SlerpIsNormalized()
			{
				FQuat Q = FQuat::Slerp(FQuat::Identity, FQuat(FVector::UpVector, 1.5707963267948966), 0.5);
				return Q.IsNormalized() ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_SlerpHalfWay()"), TEXT("Slerp half-way is 45-deg"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Quat_SlerpIsNormalized()"), TEXT("Slerp result is normalized"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.QuatBindingsCoverage.Identity", "[Bindings][QuatBindingsCoverage]")
{
	FBindFixture_RuntimeQuatBindingsCoverageTests_QuatBindingsCoverage_0 FixtureInstance;
	FixtureInstance.Identity();
}
TEST_CASE("AngelscriptBind.Bindings.QuatBindingsCoverage.NormalizeOps", "[Bindings][QuatBindingsCoverage]")
{
	FBindFixture_RuntimeQuatBindingsCoverageTests_QuatBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NormalizeOps();
}
TEST_CASE("AngelscriptBind.Bindings.QuatBindingsCoverage.RotateVector", "[Bindings][QuatBindingsCoverage]")
{
	FBindFixture_RuntimeQuatBindingsCoverageTests_QuatBindingsCoverage_0 FixtureInstance;
	FixtureInstance.RotateVector();
}
TEST_CASE("AngelscriptBind.Bindings.QuatBindingsCoverage.InverseAndDecomp", "[Bindings][QuatBindingsCoverage]")
{
	FBindFixture_RuntimeQuatBindingsCoverageTests_QuatBindingsCoverage_0 FixtureInstance;
	FixtureInstance.InverseAndDecomp();
}
TEST_CASE("AngelscriptBind.Bindings.QuatBindingsCoverage.Conversions", "[Bindings][QuatBindingsCoverage]")
{
	FBindFixture_RuntimeQuatBindingsCoverageTests_QuatBindingsCoverage_0 FixtureInstance;
	FixtureInstance.Conversions();
}
TEST_CASE("AngelscriptBind.Bindings.QuatBindingsCoverage.Interpolation", "[Bindings][QuatBindingsCoverage]")
{
	FBindFixture_RuntimeQuatBindingsCoverageTests_QuatBindingsCoverage_0 FixtureInstance;
	FixtureInstance.Interpolation();
}

#endif
