#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeHitResultBindingsCoverageTests_HitResultBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void FHitResultDefault()
	{
		// `bBlockingHit` is a bitfield UPROPERTY which is not exposed via raw-field
		// binding; the autoaccessor synthesis that previously surfaced it was removed
		// in 2026-05-22-refactor-as-remove-autoaccessor. Switch to a bound non-bitfield
		// member (`Time`) which defaults to 1.0 in FHitResult's default constructor.
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASHitResult_Default"), TEXT(R"AS(
			int HitResult_DefaultTime()
			{
				FHitResult Hit;
				return (Hit.Time == 1.0) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FHitResult not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int HitResult_DefaultTime()"), TEXT("Default FHitResult constructor sets Time to 1.0"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void FHitResultDistance()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASHitResult_Distance"), TEXT(R"AS(
			int HitResult_DefaultDistance()
			{
				FHitResult Hit;
				return (Hit.Distance == 0.0) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FHitResult.Distance not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int HitResult_DefaultDistance()"), TEXT("Default FHitResult distance is 0"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void FOverlapResultDefault()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASHitResult_Overlap"), TEXT(R"AS(
			int OverlapResult_DefaultNoOverlap()
			{
				FOverlapResult Overlap;
				return (Overlap.ItemIndex == 0) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FOverlapResult not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int OverlapResult_DefaultNoOverlap()"), TEXT("Default FOverlapResult ItemIndex is 0"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.HitResultBindingsCoverage.FHitResultDefault", "[Bindings][HitResultBindingsCoverage]")
{
	FBindFixture_RuntimeHitResultBindingsCoverageTests_HitResultBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FHitResultDefault();
}
TEST_CASE("AngelscriptBind.Bindings.HitResultBindingsCoverage.FHitResultDistance", "[Bindings][HitResultBindingsCoverage]")
{
	FBindFixture_RuntimeHitResultBindingsCoverageTests_HitResultBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FHitResultDistance();
}
TEST_CASE("AngelscriptBind.Bindings.HitResultBindingsCoverage.FOverlapResultDefault", "[Bindings][HitResultBindingsCoverage]")
{
	FBindFixture_RuntimeHitResultBindingsCoverageTests_HitResultBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FOverlapResultDefault();
}

#endif
