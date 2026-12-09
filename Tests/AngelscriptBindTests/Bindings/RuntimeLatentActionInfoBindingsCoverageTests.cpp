#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeLatentActionInfoBindingsCoverageTests_LatentActionInfoBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void FLatentActionInfoDefault()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASBodyInstance_Latent"), TEXT(R"AS(
			int LatentInfo_DefaultLinkage()
			{
				FLatentActionInfo Info;
				return Info.Linkage;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FLatentActionInfo not available, skipping"));
			return;
		}
		// UE 5.7: FLatentActionInfo default Linkage changed from 0 to -1
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int LatentInfo_DefaultLinkage()"), TEXT("Default FLatentActionInfo linkage"), -1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void FLatentActionInfoExplicitConstructor()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASBodyInstance_LatentExplicit"), TEXT(R"AS(
			int LatentInfo_ExplicitConstructor()
			{
				UObject CallbackTarget;
				FLatentActionInfo Info(7, 11, FName("Done"), CallbackTarget);
				return Info.Linkage + Info.UUID;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int LatentInfo_ExplicitConstructor()"), TEXT("Explicit FLatentActionInfo constructor should remain callable"), 18),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.LatentActionInfoBindingsCoverage.FLatentActionInfoDefault", "[Bindings][LatentActionInfoBindingsCoverage]")
{
	FBindFixture_RuntimeLatentActionInfoBindingsCoverageTests_LatentActionInfoBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FLatentActionInfoDefault();
}
TEST_CASE("AngelscriptBind.Bindings.LatentActionInfoBindingsCoverage.FLatentActionInfoExplicitConstructor", "[Bindings][LatentActionInfoBindingsCoverage]")
{
	FBindFixture_RuntimeLatentActionInfoBindingsCoverageTests_LatentActionInfoBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FLatentActionInfoExplicitConstructor();
}

#endif
