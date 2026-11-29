#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeArraySyntaxBindingsCoverageTests_ArraySyntaxBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    static FCompileObservation CompileScriptExpectingFailure(FAutomationTestBase& Test,
        FName Name,const FString& Source,bool& Compiled)
    {
        FRuntimeLiteralFixture Runtime(Test); FCompileObservation Observation;
        Compiled=Runtime.Compile(Name,Name.ToString()+TEXT(".as"),Source,Observation);
        return Observation;
    }
public:
	void TArraySyntaxContractSmoke()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASTArraySyntaxCompat_ContractSmoke"), TEXT(R"AS(
			int VerifyTArraySyntaxContractSmoke()
			{
				int[] Values;
				Values.Add(1);
				Values.Add(2);
				Values.Insert(9, 1);

				int Sum = 0;
				foreach (int Value : Values)
				{
					Sum += Value;
				}

				int[] Copy = Values;
				Copy.RemoveSingle(9);
				return Values.Num() == 3
					&& Values[1] == 9
					&& Sum == 12
					&& Copy.Num() == 2
					&& Copy.Contains(2) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return;

		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTArraySyntaxContractSmoke()"),
			TEXT("int[] syntax should route to TArray construction, mutation, foreach, copy, and Contains bindings"),
			1)));
	}




};

TEST_CASE("AngelscriptBind.Bindings.ArraySyntaxBindingsCoverage.TArraySyntaxContractSmoke", "[Bindings][ArraySyntaxBindingsCoverage]")
{
	FBindFixture_RuntimeArraySyntaxBindingsCoverageTests_ArraySyntaxBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TArraySyntaxContractSmoke();
}

#endif
