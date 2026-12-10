#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeColorBindingsCoverageTests_ColorBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void FColorConstruction()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASColor_FColorCtor"), TEXT(R"AS(
			int FColor_RedComponent()
			{
				FColor C = FColor(255, 128, 64, 255);
				return C.R;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FColor not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int FColor_RedComponent()"), TEXT("FColor red component is 255"), 255),
			TEXT("ExpectGlobalInt should pass")));
	}

	void FLinearColorConstruction()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASColor_FLinearCtor"), TEXT(R"AS(
			int FLinearColor_IsBlack()
			{
				FLinearColor C = FLinearColor(0.0, 0.0, 0.0, 1.0);
				return (C.R == 0.0 && C.G == 0.0 && C.B == 0.0) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FLinearColor not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int FLinearColor_IsBlack()"), TEXT("FLinearColor black check"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void FColorToLinearColor()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASColor_ToLinear"), TEXT(R"AS(
			int FColor_ToLinearConversion()
			{
				FColor C = FColor(255, 0, 0, 255);
				FLinearColor LC = C.ReinterpretAsLinear();
				return (LC.R > 0.0) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("FColor.ReinterpretAsLinear not available, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int FColor_ToLinearConversion()"), TEXT("FColor to linear has non-zero red"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ColorBindingsCoverage.FColorConstruction", "[Bindings][ColorBindingsCoverage]")
{
	FBindFixture_RuntimeColorBindingsCoverageTests_ColorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FColorConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.ColorBindingsCoverage.FLinearColorConstruction", "[Bindings][ColorBindingsCoverage]")
{
	FBindFixture_RuntimeColorBindingsCoverageTests_ColorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FLinearColorConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.ColorBindingsCoverage.FColorToLinearColor", "[Bindings][ColorBindingsCoverage]")
{
	FBindFixture_RuntimeColorBindingsCoverageTests_ColorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FColorToLinearColor();
}

#endif
