#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeIteratorBindingsCoverageTests_IteratorBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void SetIterator()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASIterator_SetIter"), TEXT(R"AS(
			int SetIter_SumElements()
			{
				TSet<int> Values;
				Values.Add(2);
				Values.Add(5);

				TSetIterator<int> It = Values.Iterator();
				int Sum = 0;
				while (It.CanProceed)
				{
					Sum += It.Proceed();
				}

				return (Sum == 7) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int SetIter_SumElements()"), TEXT("TSet iterator should sum all elements via CanProceed/Proceed"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void MapIterator()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASIterator_MapIter"), TEXT(R"AS(
			int MapIter_SumValuesAndCountKeys()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 5);

				TMapIterator<FName, int> It = Values.Iterator();
				int Sum = 0;
				int KeyCount = 0;
				while (It.CanProceed)
				{
					It.Proceed();
					if (It.GetKey() == FName("Alpha") || It.GetKey() == FName("Beta"))
					{
						KeyCount += 1;
					}
					Sum += It.GetValue();
				}

				return (Sum == 7 && KeyCount == 2) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MapIter_SumValuesAndCountKeys()"), TEXT("TMap iterator should sum values and enumerate keys"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void MapIteratorPairing()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASIterator_MapIterPair"), TEXT(R"AS(
			bool MatchesExpectedPair(FName Key, int Value)
			{
				if (Key == FName("Alpha"))
				{
					return Value == 2;
				}
				if (Key == FName("Beta"))
				{
					return Value == 9;
				}
				if (Key == FName("Gamma"))
				{
					return Value == 17;
				}
				return false;
			}

			int MapIterPair_EmptyMapDoesNotProceed()
			{
				TMap<FName, int> Empty;
				return (!Empty.Iterator().CanProceed) ? 1 : 0;
			}

			int MapIterPair_CopyPreservesCorrespondence()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 9);
				Values.Add(FName("Gamma"), 17);

				TMapIterator<FName, int> It = Values.Iterator();
				if (!It.CanProceed)
				{
					return 0;
				}

				It.Proceed();
				if (!MatchesExpectedPair(It.GetKey(), It.GetValue()))
				{
					return 0;
				}

				TMapIterator<FName, int> Copy = It;

				TMap<FName, int> OriginalRemaining;
				TMap<FName, int> CopyRemaining;

				OriginalRemaining.Add(It.GetKey(), It.GetValue());
				CopyRemaining.Add(Copy.GetKey(), Copy.GetValue());

				while (It.CanProceed)
				{
					It.Proceed();
					if (!MatchesExpectedPair(It.GetKey(), It.GetValue()))
					{
						return 0;
					}
					OriginalRemaining.Add(It.GetKey(), It.GetValue());
				}

				while (Copy.CanProceed)
				{
					Copy.Proceed();
					if (!MatchesExpectedPair(Copy.GetKey(), Copy.GetValue()))
					{
						return 0;
					}
					CopyRemaining.Add(Copy.GetKey(), Copy.GetValue());
				}

				if (It.CanProceed || Copy.CanProceed)
				{
					return 0;
				}

				if (OriginalRemaining.Num() != 3 || CopyRemaining.Num() != 3)
				{
					return 0;
				}

				int Value = 0;
				if (!OriginalRemaining.Find(FName("Alpha"), Value) || Value != 2)
				{
					return 0;
				}
				if (!OriginalRemaining.Find(FName("Beta"), Value) || Value != 9)
				{
					return 0;
				}
				if (!OriginalRemaining.Find(FName("Gamma"), Value) || Value != 17)
				{
					return 0;
				}

				if (!CopyRemaining.Find(FName("Alpha"), Value) || Value != 2)
				{
					return 0;
				}
				if (!CopyRemaining.Find(FName("Beta"), Value) || Value != 9)
				{
					return 0;
				}
				if (!CopyRemaining.Find(FName("Gamma"), Value) || Value != 17)
				{
					return 0;
				}

				return 1;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MapIterPair_EmptyMapDoesNotProceed()"), TEXT("empty TMap iterator should not proceed"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MapIterPair_CopyPreservesCorrespondence()"), TEXT("TMap iterator copy should preserve key/value correspondence and remaining state"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.IteratorBindingsCoverage.SetIterator", "[Bindings][IteratorBindingsCoverage]")
{
	FBindFixture_RuntimeIteratorBindingsCoverageTests_IteratorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.SetIterator();
}
TEST_CASE("AngelscriptBind.Bindings.IteratorBindingsCoverage.MapIterator", "[Bindings][IteratorBindingsCoverage]")
{
	FBindFixture_RuntimeIteratorBindingsCoverageTests_IteratorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.MapIterator();
}
TEST_CASE("AngelscriptBind.Bindings.IteratorBindingsCoverage.MapIteratorPairing", "[Bindings][IteratorBindingsCoverage]")
{
	FBindFixture_RuntimeIteratorBindingsCoverageTests_IteratorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.MapIteratorPairing();
}

#endif
