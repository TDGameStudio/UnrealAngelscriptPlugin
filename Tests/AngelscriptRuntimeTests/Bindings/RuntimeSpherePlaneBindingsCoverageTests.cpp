#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeSpherePlaneBindingsCoverageTests_SpherePlaneBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void FSphereBasics()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASSphere3f_Sphere"), TEXT(R"AS(
			int Sphere_CenterPreserved()
			{
				FSphere S = FSphere(FVector(1,2,3), 5.0);
				return (S.Center.X == 1.0 && S.Center.Y == 2.0 && S.Center.Z == 3.0) ? 1 : 0;
			}

			int Sphere_RadiusPreserved()
			{
				FSphere S = FSphere(FVector(0,0,0), 12.5);
				return (S.W == 12.5) ? 1 : 0;
			}

			int Sphere_IsInsideTrue()
			{
				FSphere S = FSphere(FVector(0,0,0), 10.0);
				return S.IsInside(FVector(1,1,1)) ? 1 : 0;
			}

			int Sphere_IsInsideFalse()
			{
				FSphere S = FSphere(FVector(0,0,0), 1.0);
				return S.IsInside(FVector(10,10,10)) ? 0 : 1;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int Sphere_CenterPreserved()"), TEXT("Sphere center preserved"), 1 },
			{ TEXT("int Sphere_RadiusPreserved()"), TEXT("Sphere radius preserved"), 1 },
			{ TEXT("int Sphere_IsInsideTrue()"),    TEXT("Point inside sphere"), 1 },
			{ TEXT("int Sphere_IsInsideFalse()"),   TEXT("Point outside sphere"), 1 },
		};
		ASSERT_THAT(IsTrue(
			ExpectGlobalInts(*TestRunner, M,  Cases),
			TEXT("ExpectGlobalInts should pass")));
	}

	void FSphere3fBasics()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASSphere3f_Sphere3f"), TEXT(R"AS(
			int Sphere3f_CenterPreserved()
			{
				FSphere3f S = FSphere3f(FVector3f(1.0f,2.0f,3.0f), 5.0f);
				return (S.Center.X == 1.0f && S.Center.Y == 2.0f && S.Center.Z == 3.0f) ? 1 : 0;
			}

			int Sphere3f_RadiusPreserved()
			{
				FSphere3f S = FSphere3f(FVector3f(0.0f,0.0f,0.0f), 12.5f);
				return (S.W == 12.5f) ? 1 : 0;
			}

			int Sphere3f_EqualsCopy()
			{
				FSphere3f S = FSphere3f(FVector3f(1.0f,2.0f,3.0f), 5.0f);
				FSphere3f Copy = FSphere3f(S);
				return S.Equals(Copy) ? 1 : 0;
			}

			int Sphere3f_Intersects()
			{
				FSphere3f A = FSphere3f(FVector3f(0.0f,0.0f,0.0f), 10.0f);
				FSphere3f B = FSphere3f(FVector3f(1.0f,1.0f,1.0f), 1.0f);
				return A.Intersects(B) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int Sphere3f_CenterPreserved()"), TEXT("Sphere3f center preserved"), 1 },
			{ TEXT("int Sphere3f_RadiusPreserved()"), TEXT("Sphere3f radius preserved"), 1 },
			{ TEXT("int Sphere3f_EqualsCopy()"),      TEXT("Sphere3f copy compares equal"), 1 },
			{ TEXT("int Sphere3f_Intersects()"),      TEXT("Sphere3f intersection succeeds"), 1 },
		};
		ASSERT_THAT(IsTrue(
			ExpectGlobalInts(*TestRunner, M,  Cases),
			TEXT("ExpectGlobalInts should pass")));
	}

	void FPlaneBasics()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASSphere3f_Plane"), TEXT(R"AS(
			int Plane_NormalPreserved()
			{
				FPlane P = FPlane(FVector(0,0,5), FVector(0,0,1));
				return (P.X == 0.0 && P.Y == 0.0 && P.Z == 1.0) ? 1 : 0;
			}

			int Plane_WPreserved()
			{
				FPlane P = FPlane(FVector(0,0,5), FVector(0,0,1));
				return (P.W == 5.0) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int Plane_NormalPreserved()"), TEXT("Plane point+normal constructor preserves normal"), 1 },
			{ TEXT("int Plane_WPreserved()"),      TEXT("Plane point+normal constructor computes W"), 1 },
		};
		ASSERT_THAT(IsTrue(
			ExpectGlobalInts(*TestRunner, M,  Cases),
			TEXT("ExpectGlobalInts should pass")));
	}

	void FPlane4fBasics()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASSphere3f_Plane4f"), TEXT(R"AS(
			int Plane4f_NormalPreserved()
			{
				FPlane4f P = FPlane4f(FVector3f(0.0f,0.0f,5.0f), FVector3f(0.0f,0.0f,1.0f));
				FVector3f N = P.GetNormal();
				return (N.X == 0.0f && N.Y == 0.0f && N.Z == 1.0f) ? 1 : 0;
			}

			int Plane4f_OriginPreserved()
			{
				FPlane4f P = FPlane4f(FVector3f(0.0f,0.0f,5.0f), FVector3f(0.0f,0.0f,1.0f));
				FVector3f O = P.GetOrigin();
				return (O.X == 0.0f && O.Y == 0.0f && O.Z == 5.0f) ? 1 : 0;
			}

			int Plane4f_PlaneDotOrigin()
			{
				FPlane4f P = FPlane4f(FVector3f(0.0f,0.0f,5.0f), FVector3f(0.0f,0.0f,1.0f));
				return (P.PlaneDot(FVector3f(0.0f,0.0f,5.0f)) == 0.0f) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int Plane4f_NormalPreserved()"), TEXT("Plane4f point+normal constructor preserves normal"), 1 },
			{ TEXT("int Plane4f_OriginPreserved()"), TEXT("Plane4f point+normal constructor preserves origin"), 1 },
			{ TEXT("int Plane4f_PlaneDotOrigin()"),  TEXT("Plane4f PlaneDot is zero at the origin point"), 1 },
		};
		ASSERT_THAT(IsTrue(
			ExpectGlobalInts(*TestRunner, M,  Cases),
			TEXT("ExpectGlobalInts should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.SpherePlaneBindingsCoverage.FSphereBasics", "[Bindings][SpherePlaneBindingsCoverage]")
{
	FBindFixture_RuntimeSpherePlaneBindingsCoverageTests_SpherePlaneBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FSphereBasics();
}
TEST_CASE("AngelscriptBind.Bindings.SpherePlaneBindingsCoverage.FSphere3fBasics", "[Bindings][SpherePlaneBindingsCoverage]")
{
	FBindFixture_RuntimeSpherePlaneBindingsCoverageTests_SpherePlaneBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FSphere3fBasics();
}
TEST_CASE("AngelscriptBind.Bindings.SpherePlaneBindingsCoverage.FPlaneBasics", "[Bindings][SpherePlaneBindingsCoverage]")
{
	FBindFixture_RuntimeSpherePlaneBindingsCoverageTests_SpherePlaneBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FPlaneBasics();
}
TEST_CASE("AngelscriptBind.Bindings.SpherePlaneBindingsCoverage.FPlane4fBasics", "[Bindings][SpherePlaneBindingsCoverage]")
{
	FBindFixture_RuntimeSpherePlaneBindingsCoverageTests_SpherePlaneBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FPlane4fBasics();
}

#endif
