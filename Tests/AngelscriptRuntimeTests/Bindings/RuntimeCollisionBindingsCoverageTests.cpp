#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeCollisionBindingsCoverageTests_CollisionBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void FCollisionQueryParamsDefault()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASCollision_QueryParams"), TEXT(R"AS(
			int CollisionQueryParams_DefaultTraceComplex()
			{
				FCollisionQueryParams Params;
				return Params.bTraceComplex ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FCollisionQueryParams not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int CollisionQueryParams_DefaultTraceComplex()"), TEXT("Default FCollisionQueryParams bTraceComplex is false"), 0),
			TEXT("ExpectGlobalInt should pass")));
	}

	void FCollisionShapeSphere()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASCollision_Shape"), TEXT(R"AS(
			int CollisionShape_MakeSphere()
			{
				FCollisionShape Shape = FCollisionShape::MakeSphere(50.0);
				return Shape.IsSphere() ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FCollisionShape not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int CollisionShape_MakeSphere()"), TEXT("MakeSphere creates sphere shape"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void FCollisionShapeBox()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASCollision_Box"), TEXT(R"AS(
			int CollisionShape_MakeBox()
			{
				FCollisionShape Shape = FCollisionShape::MakeBox(FVector(10.0, 20.0, 30.0));
				return Shape.IsBox() ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FCollisionShape::MakeBox not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int CollisionShape_MakeBox()"), TEXT("MakeBox creates box shape"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.CollisionBindingsCoverage.FCollisionQueryParamsDefault", "[Bindings][CollisionBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionBindingsCoverageTests_CollisionBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FCollisionQueryParamsDefault();
}
TEST_CASE("AngelscriptBind.Bindings.CollisionBindingsCoverage.FCollisionShapeSphere", "[Bindings][CollisionBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionBindingsCoverageTests_CollisionBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FCollisionShapeSphere();
}
TEST_CASE("AngelscriptBind.Bindings.CollisionBindingsCoverage.FCollisionShapeBox", "[Bindings][CollisionBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionBindingsCoverageTests_CollisionBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FCollisionShapeBox();
}

#endif
