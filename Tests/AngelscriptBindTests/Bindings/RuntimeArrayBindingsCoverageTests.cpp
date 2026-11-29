#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeArrayBindingsCoverageTests_ArrayBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    static bool CompileSummaryHasErrorContaining(const FCompileObservation& Summary,const FString& Expected)
    {
        for(const auto& Diagnostic:Summary.Diagnostics)
            if(Diagnostic.bIsError && Diagnostic.Message.Contains(Expected))return true;
        return false;
    }
public:
	void TArrayContractSmoke()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASTArray_ContractSmoke"), TEXT(R"AS(
			int VerifyTArrayContractSmoke()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				Values.Insert(9, 1);
				if (Values.Num() != 3 || Values[1] != 9)
				{
					return 0;
				}

				int Sum = 0;
				foreach (int Value : Values)
				{
					Sum += Value;
				}

				Values.RemoveSingle(9);
				return Sum == 12 && Values.Num() == 2 && Values.Contains(2) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return;

		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTArrayContractSmoke()"),
			TEXT("TArray construction, indexing, iteration, and mutation bindings should dispatch"),
			1)));
	}

	void TemplateNativeOperationsAndExplicitIterator()
	{

		const FString ScriptSource = TEXT(R"AS(
			int VerifyTemplateNativeOperationsAndExplicitIterator()
			{
				TArray<int> Values;
				Values.Add(10);
				Values.Add(20);
				Values.Add(30);

				const bool bAddedDuplicate = Values.AddUnique(20);
				const bool bAddedUnique = Values.AddUnique(40);
				Values.Swap(0, 2);

				const int LastValue = Values.Last();
				const int PreviousValue = Values.Last(1);
				const int FoundIndex = Values.FindIndex(20);

				int Sum = 0;
				{
					TArrayIterator<int> Iterator = Values.Iterator();
					while (Iterator.CanProceed)
					{
						Sum += Iterator.Proceed();
					}
				}

				TArray<int> MovedValues;
				MovedValues.MoveAssignFrom(Values);
				return !bAddedDuplicate
					&& bAddedUnique
					&& LastValue == 40
					&& PreviousValue == 10
					&& FoundIndex == 1
					&& Sum == 100
					&& Values.IsEmpty()
					&& MovedValues.Num() == 4 ? 1 : 0;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(
			*TestRunner,
			TEXT("ASTArray_TemplateNativeOperationsAndExplicitIterator"),
			ScriptSource);
		if (!ModuleScope.IsValid()) return;

		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTemplateNativeOperationsAndExplicitIterator()"),
			TEXT("TArray template-native operations and explicit iterator should preserve script-object injection"),
			1)));
	}


	void NestedArraysCompileAndExecuteThroughRuntime()
	{
		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASTArray_CurrentNestedSupport"), TEXT("int ReadNested() { TArray<TArray<int>> Values; TArray<int> Row; Row.Add(3); Row.Add(7); Values.Add(Row); return Values[0][1]; }"));
		ASSERT_THAT(IsTrue(Module.IsValid())); if (!Module.IsValid()) return;
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, Module.GetModule(), TEXT("int ReadNested()"), TEXT("Current Runtime compiles and executes nested native arrays"), 7)));
	}
	void NativeNameArrayQueriesUsePublishedEquality()
	{
		FScopedAngelscriptModule Module(*TestRunner,TEXT("ASTArray_NameEquality"),TEXT("int QueryNames() { TArray<FName> Values; Values.Add(FName(\"Alpha\")); Values.Add(FName(\"Beta\")); FName Query(\"ALPHA\"); int Direct=Values[0]==Query?100:0; return Direct+10*Values.FindIndex(Query)+Values.FindIndex(FName(\"Beta\")); }"));
		ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner,Module.GetModule(),TEXT("int QueryNames()"),TEXT("FName direct equality and array lookup agree"),101)));
	}
	void NativeVectorArrayQueriesUsePublishedEquality()
	{
		FScopedAngelscriptModule Module(*TestRunner,TEXT("ASTArray_VectorEquality"),TEXT("int QueryVectors() { TArray<FVector> Values; Values.Add(FVector(0.0,2.0,3.0)); Values.Add(FVector(4.0,5.0,6.0)); FVector Query(-0.0,2.0,3.0); int Direct=Values[0]==Query?100:0; return Direct+10*Values.FindIndex(Query)+Values.FindIndex(Values[1]); }"));
		ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner,Module.GetModule(),TEXT("int QueryVectors()"),TEXT("FVector direct equality and array lookup agree"),101)));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ArrayBindingsCoverage.TArrayContractSmoke", "[Bindings][ArrayBindingsCoverage]")
{
	FBindFixture_RuntimeArrayBindingsCoverageTests_ArrayBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TArrayContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayBindingsCoverage.TemplateNativeOperationsAndExplicitIterator", "[Bindings][ArrayBindingsCoverage]")
{
	FBindFixture_RuntimeArrayBindingsCoverageTests_ArrayBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TemplateNativeOperationsAndExplicitIterator();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayBindingsCoverage.NestedArraysCompileAndExecuteThroughRuntime", "[Bindings][ArrayBindingsCoverage]")
{
	FBindFixture_RuntimeArrayBindingsCoverageTests_ArrayBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NestedArraysCompileAndExecuteThroughRuntime();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayBindingsCoverage.NativeNameArrayQueriesUsePublishedEquality", "[Bindings][ArrayBindingsCoverage]")
{
	FBindFixture_RuntimeArrayBindingsCoverageTests_ArrayBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NativeNameArrayQueriesUsePublishedEquality();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayBindingsCoverage.NativeVectorArrayQueriesUsePublishedEquality", "[Bindings][ArrayBindingsCoverage]")
{
	FBindFixture_RuntimeArrayBindingsCoverageTests_ArrayBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NativeVectorArrayQueriesUsePublishedEquality();
}

#endif
