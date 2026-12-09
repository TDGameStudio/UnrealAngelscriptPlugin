#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeStatsBindingsCoverageTests_StatsBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void StatAndScopeConstructorsRemainScriptVisible()
	{
		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASStats_Constructors"), TEXT(R"AS(
			int ExerciseStatsBindings()
			{
				FStatID Stat(FName("DirectBindStats"));
				FScopeCycleCounter Counter(Stat);
				return 1;
			}
			)AS"));

		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("Stats value types and constructors should compile from script")));
		if (!Module.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(
				*TestRunner,
				Module.GetModule(),
				TEXT("int ExerciseStatsBindings()"),
				TEXT("Stats constructors and destructors should execute successfully"),
				1),
			TEXT("Stats scoped values should execute and tear down successfully")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.StatsBindingsCoverage.StatAndScopeConstructorsRemainScriptVisible", "[Bindings][StatsBindingsCoverage]")
{
	FBindFixture_RuntimeStatsBindingsCoverageTests_StatsBindingsCoverage_0 FixtureInstance;
	FixtureInstance.StatAndScopeConstructorsRemainScriptVisible();
}

#endif
