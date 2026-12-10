#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Misc/ScopeExit.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeDebugBindingsCoverageTests_DebugBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void Callstack()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASDebug_Callstack"), TEXT(R"AS(
			bool StackContains(const TArray<FString>& Stack, const FString& Needle)
			{
				for (int Index = 0; Index < Stack.Num(); ++Index)
				{
					if (Stack[Index].Contains(Needle))
					{
						return true;
					}
				}
				return false;
			}

			int Callstack_ProbeCallstack()
			{
				TArray<FString> Stack = GetAngelscriptCallstack();
				FString Formatted = FormatAngelscriptCallstack();
				if (Stack.Num() < 3)
				{
					return 0;
				}
				if (!StackContains(Stack, "Callstack_ProbeCallstack"))
				{
					return 0;
				}
				if (!StackContains(Stack, "Callstack_EntryCallstack"))
				{
					return 0;
				}
				if (!Formatted.Contains("Callstack_ProbeCallstack"))
				{
					return 0;
				}
				if (!Formatted.Contains("Callstack_EntryCallstack"))
				{
					return 0;
				}
				return 1;
			}

			int Callstack_EntryCallstack()
			{
				return Callstack_ProbeCallstack();
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Callstack_EntryCallstack()"), TEXT("GetAngelscriptCallstack and FormatAngelscriptCallstack should capture the full call chain"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.DebugBindingsCoverage.Callstack", "[Bindings][DebugBindingsCoverage]")
{
	FBindFixture_RuntimeDebugBindingsCoverageTests_DebugBindingsCoverage_0 FixtureInstance;
	FixtureInstance.Callstack();
}

#endif
