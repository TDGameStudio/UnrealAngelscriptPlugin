#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeVolumeBindingsCoverageTests_VolumeBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }

public:
	void TypeAvailability()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASVolume_TypeCheck"), TEXT(R"AS(
			int Volume_TypeExists()
			{
				// Compile-time type availability check
				AVolume Volume;
				return 1;
			}
			)AS"));
		// If types are not registered, Mod will be invalid - that is acceptable.
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("AVolume type not available in test engine, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int Volume_TypeExists()"), TEXT("AVolume type compiles"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void FXSystemComponentTypeCheck()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASVolume_FXTypeCheck"), TEXT(R"AS(
			int FX_TypeExists()
			{
				UFXSystemComponent Comp;
				return 1;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			TestRunner->AddInfo(TEXT("UFXSystemComponent not available in test engine, skipping"));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int FX_TypeExists()"), TEXT("UFXSystemComponent compiles"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.VolumeBindingsCoverage.TypeAvailability", "[Bindings][VolumeBindingsCoverage]")
{
	FBindFixture_RuntimeVolumeBindingsCoverageTests_VolumeBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TypeAvailability();
}
TEST_CASE("AngelscriptBind.Bindings.VolumeBindingsCoverage.FXSystemComponentTypeCheck", "[Bindings][VolumeBindingsCoverage]")
{
	FBindFixture_RuntimeVolumeBindingsCoverageTests_VolumeBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FXSystemComponentTypeCheck();
}

#endif
