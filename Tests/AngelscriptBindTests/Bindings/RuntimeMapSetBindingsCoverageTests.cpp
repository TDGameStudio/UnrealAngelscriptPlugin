#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeMapSetBindingsCoverageTests_MapSetBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void TMapContractSmoke()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASMap_ContractSmoke"), TEXT(R"AS(
			int VerifyTMapContractSmoke()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 4);
				Values.Add(FName("Alpha"), 7);

				int Existing = 0;
				if (!Values.Find(FName("Alpha"), Existing) || Existing != 7)
				{
					return 0;
				}

				int MissingSentinel = 99;
				if (Values.Find(FName("Missing"), MissingSentinel) || MissingSentinel != 99)
				{
					return 0;
				}

				int& Gamma = Values.FindOrAdd(FName("Gamma"));
				Gamma = 33;
				int& Delta = Values.FindOrAdd(FName("Delta"), 11);
				Delta += 1;

				int GammaValue = 0;
				int DeltaValue = 0;
				return Values.Num() == 3
					&& Values.Find(FName("Gamma"), GammaValue)
					&& Values.Find(FName("Delta"), DeltaValue)
					&& GammaValue == 33
					&& DeltaValue == 12 ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return;

		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTMapContractSmoke()"),
			TEXT("TMap Add/Find/FindOrAdd/ref-return bindings should dispatch"),
			1)));
	}

	void TMapMutationCollectionAndIterationSurface()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASMap_MutationCollectionIteration"), TEXT(R"AS(
			int VerifyTMapMutationAndAssignment()
			{
				TMap<FName, int> Source;
				if (!Source.IsEmpty())
				{
					return 0;
				}

				Source.Add(FName("Alpha"), 4);
				Source.Add(FName("Beta"), 8);

				TMap<FName, int> Assigned;
				Assigned = Source;
				if (!(Assigned == Source)
					|| !Assigned.Contains(FName("Alpha"))
					|| Assigned[FName("Beta")] != 8)
				{
					return 0;
				}

				int RemovedValue = -1;
				if (!Assigned.RemoveAndCopyValue(FName("Alpha"), RemovedValue)
					|| RemovedValue != 4
					|| Assigned.Contains(FName("Alpha")))
				{
					return 0;
				}

				if (Assigned.Remove(FName("Missing"))
					|| !Assigned.Remove(FName("Beta"))
					|| !Assigned.IsEmpty())
				{
					return 0;
				}

				Source.Reset();
				return Source.IsEmpty() ? 1 : 0;
			}

			int VerifyTMapKeysValuesAndEmpty()
			{
				TMap<int, FString> Values;
				Values.Add(1, "One");
				Values.Add(2, "Two");
				Values.Add(3, "Three");

				TArray<int> Keys;
				TArray<FString> OutValues;
				Values.GetKeys(Keys);
				Values.GetValues(OutValues);
				if (Keys.Num() != 3
					|| !Keys.Contains(1)
					|| !Keys.Contains(2)
					|| !Keys.Contains(3)
					|| OutValues.Num() != 3
					|| !OutValues.Contains("One")
					|| !OutValues.Contains("Two")
					|| !OutValues.Contains("Three"))
				{
					return 0;
				}

				Values.Empty(8);
				return Values.IsEmpty() && Values.Num() == 0 ? 1 : 0;
			}

			int SumConstTMap(const TMap<FName, int>&in Values)
			{
				int Sum = 0;
				TMapConstIterator<FName, int> It = Values.Iterator();
				while (It.CanProceed)
				{
					It.Proceed();
					Sum += It.GetValue();
				}
				return Sum;
			}

			int VerifyTMapIterationSurface()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 1);
				Values.Add(FName("Beta"), 2);
				Values.Add(FName("Gamma"), 3);
				int ConstIteratorSum = SumConstTMap(Values);

				int ForeachSum = 0;
				int ForeachCount = 0;
				foreach (int Value, FName Key : Values)
				{
					ForeachSum += Value;
					if (Key != NAME_None)
					{
						ForeachCount++;
					}
				}

				int IteratorCount = 0;
				TMapIterator<FName, int> It = Values.Iterator();
				while (It.CanProceed)
				{
					It.Proceed();
					IteratorCount++;
					if (It.GetKey() == FName("Beta"))
					{
						It.RemoveCurrent();
					}
					else
					{
						It.SetValue(It.GetValue() + 10);
					}
				}

				int Alpha = 0;
				int Gamma = 0;
				return ForeachSum == 6
					&& ConstIteratorSum == 6
					&& ForeachCount == 3
					&& IteratorCount == 3
					&& Values.Num() == 2
					&& !Values.Contains(FName("Beta"))
					&& Values.Find(FName("Alpha"), Alpha)
					&& Values.Find(FName("Gamma"), Gamma)
					&& Alpha == 11
					&& Gamma == 13 ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return;

		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTMapMutationAndAssignment()"),
			TEXT("TMap construction, assignment, equality, lookup, removal, and reset should dispatch"),
			1)));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTMapKeysValuesAndEmpty()"),
			TEXT("TMap GetKeys, GetValues, and Empty should preserve the collection contract"),
			1)));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTMapIterationSurface()"),
			TEXT("TMap foreach and explicit mutable iterator surfaces should dispatch"),
			1)));
	}

	void TSetContractSmoke()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASSet_ContractSmoke"), TEXT(R"AS(
			int VerifyTSetContractSmoke()
			{
				TSet<int> Values;
				Values.Add(4);
				Values.Add(4);
				Values.Add(7);
				if (Values.Num() != 2 || !Values.Contains(4) || !Values.Contains(7))
				{
					return 0;
				}

				TArray<int> MoreValues;
				MoreValues.Add(1);
				MoreValues.Add(7);
				Values.Append(MoreValues);
				if (Values.Num() != 3 || !Values.Contains(1))
				{
					return 0;
				}

				TSet<int> Copy = Values;
				Copy.Remove(4);
				return Values.Contains(4) && !Copy.Contains(4) && !(Values == Copy) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return;

		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTSetContractSmoke()"),
			TEXT("TSet Add/Contains/Append/copy/compare bindings should dispatch"),
			1)));
	}

	void TSetAdvancedContractSmoke()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASSetAdvanced_ContractSmoke"), TEXT(R"AS(
			int VerifyTSetAdvancedContractSmoke()
			{
				TArray<int> SourceArray;
				SourceArray.Add(4);
				SourceArray.Add(7);
				SourceArray.Add(7);

				TSet<int> Values;
				Values.Append(SourceArray);

				TSet<int> Extra;
				Extra.Add(1);
				Extra.Add(4);
				Values.Append(Extra);

				TSet<int> Copy = Values;
				Copy.Remove(4);

				TSet<int> Assigned;
				Assigned.Add(99);
				Assigned = Copy;
				Assigned.Empty(8);

				return Values.Num() == 3
					&& Values.Contains(1)
					&& Values.Contains(4)
					&& Values.Contains(7)
					&& Copy.Num() == 2
					&& !Copy.Contains(4)
					&& Assigned.IsEmpty() ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return;

		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTSetAdvancedContractSmoke()"),
			TEXT("TSet Append, copy, assignment, Remove, and Empty bindings should dispatch"),
			1)));
	}

	void TSetIterationResetAndEquality()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASSetAdvanced_IterationResetAndEquality"), TEXT(R"AS(
			int SumWithConstIterator(const TSet<int>&in Values)
			{
				TSetConstIterator<int> Iterator = Values.Iterator();
				int Sum = 0;
				int VisitCount = 0;
				while (Iterator.CanProceed)
				{
					Sum += Iterator.Proceed();
					VisitCount++;
				}
				return Sum * 10 + VisitCount;
			}

			int VerifyTSetIterationResetAndEquality()
			{
				TSet<int> Values;
				Values.Add(2);
				Values.Add(4);
				Values.Add(8);

				int RangeSum = 0;
				for (int Value : Values)
				{
					RangeSum += Value;
				}

				TSetIterator<int> Original = Values.Iterator();
				TSetIterator<int> Copied = Original;
				TSetIterator<int> Assigned = Values.Iterator();
				Assigned = Copied;

				int IteratorSum = 0;
				int IteratorVisitCount = 0;
				while (Original.CanProceed)
				{
					IteratorSum += Original.Proceed();
					IteratorVisitCount++;
				}
				while (Copied.CanProceed)
				{
					IteratorSum += Copied.Proceed();
					IteratorVisitCount++;
				}
				while (Assigned.CanProceed)
				{
					IteratorSum += Assigned.Proceed();
					IteratorVisitCount++;
				}

				TSet<int> Permuted;
				Permuted.Add(8);
				Permuted.Add(2);
				Permuted.Add(4);

				TSet<int> RemoveTarget = Values;
				bool bRemovedExisting = RemoveTarget.Remove(4);
				bool bRemovedMissing = RemoveTarget.Remove(99);

				TSet<int> ResetTarget = Values;
				ResetTarget.Reset();

				return RangeSum == 14
					&& IteratorSum == 42
					&& IteratorVisitCount == 9
					&& SumWithConstIterator(Values) == 143
					&& Values == Permuted
					&& bRemovedExisting
					&& !bRemovedMissing
					&& RemoveTarget.Num() == 2
					&& ResetTarget.IsEmpty() ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return;

		ASSERT_THAT(IsTrue(ExpectGlobalInt(
			*TestRunner,
			ModuleScope.GetModule(),
			TEXT("int VerifyTSetIterationResetAndEquality()"),
			TEXT("TSet range, mutable/const iterator, equality, Remove result, and Reset bindings should dispatch"),
			1)));
	}
};

TEST_CASE("AngelscriptBind.Bindings.MapSetBindingsCoverage.TMapContractSmoke", "[Bindings][MapSetBindingsCoverage]")
{
	FBindFixture_RuntimeMapSetBindingsCoverageTests_MapSetBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TMapContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetBindingsCoverage.TMapMutationCollectionAndIterationSurface", "[Bindings][MapSetBindingsCoverage]")
{
	FBindFixture_RuntimeMapSetBindingsCoverageTests_MapSetBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TMapMutationCollectionAndIterationSurface();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetBindingsCoverage.TSetContractSmoke", "[Bindings][MapSetBindingsCoverage]")
{
	FBindFixture_RuntimeMapSetBindingsCoverageTests_MapSetBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TSetContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetBindingsCoverage.TSetAdvancedContractSmoke", "[Bindings][MapSetBindingsCoverage]")
{
	FBindFixture_RuntimeMapSetBindingsCoverageTests_MapSetBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TSetAdvancedContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetBindingsCoverage.TSetIterationResetAndEquality", "[Bindings][MapSetBindingsCoverage]")
{
	FBindFixture_RuntimeMapSetBindingsCoverageTests_MapSetBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TSetIterationResetAndEquality();
}

#endif
