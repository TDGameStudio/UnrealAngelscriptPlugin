#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Math/RandomStream.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeRandomStreamBindingsCoverageTests_RandomStreamBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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

	static FString ToScriptFloatLiteral(double Value)
	{
		FString Literal = FString::Printf(TEXT("%.17g"), Value);
		if (!Literal.Contains(TEXT(".")) && !Literal.Contains(TEXT("e")) && !Literal.Contains(TEXT("E")))
		{
			Literal += TEXT(".0");
		}
		return Literal;
	}

public:
	void IntSeedSequence()
	{

		// Compute native expectations
		FRandomStream Native(123);
		const int32 ExpInitialSeed = Native.GetInitialSeed();
		const int32 ExpCurrentSeed = Native.GetCurrentSeed();
		const uint32 ExpUnsigned = Native.GetUnsignedInt();
		const int32 ExpRange = Native.RandRange(1, 1000);
		const double ExpFraction = Native.GetFraction();
		const double ExpDoubleRange = Native.FRandRange(0.0, 10.0);
		const int32 ExpPostSeed = Native.GetCurrentSeed();

		FRandomStream NativeCopy = Native;
		const int32 ExpCopyNext = NativeCopy.RandRange(1, 1000);
		const int32 ExpStreamNext = Native.RandRange(1, 1000);

		FString IntSeedSequenceSource = TEXT(R"AS(
			bool NearlyEqual(float64 A, float64 B)
			{
				return FMath::Abs(A - B) <= 0.000001;
			}

			int IntSeed_InitialSeed()
			{
				FRandomStream S(123);
				return (S.GetInitialSeed() == __EXP_INITIAL_SEED__) ? 1 : 0;
			}

			int IntSeed_CurrentSeed()
			{
				FRandomStream S(123);
				return (S.GetCurrentSeed() == __EXP_CURRENT_SEED__) ? 1 : 0;
			}

			int IntSeed_GetUnsignedInt()
			{
				FRandomStream S(123);
				return (S.GetUnsignedInt() == __EXP_UNSIGNED__) ? 1 : 0;
			}

			int IntSeed_RandRange()
			{
				FRandomStream S(123);
				S.GetUnsignedInt();
				return (S.RandRange(1, 1000) == __EXP_RANGE__) ? 1 : 0;
			}

			int IntSeed_GetFraction()
			{
				FRandomStream S(123);
				S.GetUnsignedInt();
				S.RandRange(1, 1000);
				return NearlyEqual(S.GetFraction(), __EXP_FRACTION__) ? 1 : 0;
			}

			int IntSeed_FRandRange()
			{
				FRandomStream S(123);
				S.GetUnsignedInt();
				S.RandRange(1, 1000);
				S.GetFraction();
				return NearlyEqual(S.RandRange(0.0, 10.0), __EXP_DOUBLE_RANGE__) ? 1 : 0;
			}

			int IntSeed_PostSequenceSeed()
			{
				FRandomStream S(123);
				S.GetUnsignedInt();
				S.RandRange(1, 1000);
				S.GetFraction();
				S.RandRange(0.0, 10.0);
				return (S.GetCurrentSeed() == __EXP_POST_SEED__) ? 1 : 0;
			}

			int IntSeed_CopyParity()
			{
				FRandomStream S(123);
				S.GetUnsignedInt();
				S.RandRange(1, 1000);
				S.GetFraction();
				S.RandRange(0.0, 10.0);

				FRandomStream Copy = S;
				int CopyNext = Copy.RandRange(1, 1000);
				int StreamNext = S.RandRange(1, 1000);
				if (CopyNext != __EXP_COPY_NEXT__)
				{
					return 0;
				}
				if (StreamNext != __EXP_STREAM_NEXT__)
				{
					return 0;
				}
				if (CopyNext != StreamNext)
				{
					return 0;
				}
				return 1;
			}
			)AS");

		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_INITIAL_SEED__"), *LexToString(ExpInitialSeed), ESearchCase::CaseSensitive);
		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_CURRENT_SEED__"), *LexToString(ExpCurrentSeed), ESearchCase::CaseSensitive);
		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_UNSIGNED__"), *LexToString(ExpUnsigned), ESearchCase::CaseSensitive);
		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_RANGE__"), *LexToString(ExpRange), ESearchCase::CaseSensitive);
		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_FRACTION__"), *ToScriptFloatLiteral(ExpFraction), ESearchCase::CaseSensitive);
		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_DOUBLE_RANGE__"), *ToScriptFloatLiteral(ExpDoubleRange), ESearchCase::CaseSensitive);
		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_POST_SEED__"), *LexToString(ExpPostSeed), ESearchCase::CaseSensitive);
		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_COPY_NEXT__"), *LexToString(ExpCopyNext), ESearchCase::CaseSensitive);
		IntSeedSequenceSource.ReplaceInline(TEXT("__EXP_STREAM_NEXT__"), *LexToString(ExpStreamNext), ESearchCase::CaseSensitive);

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASRandomStream_IntSeedSequence"), IntSeedSequenceSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_InitialSeed()"), TEXT("GetInitialSeed parity"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_CurrentSeed()"), TEXT("GetCurrentSeed parity"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_GetUnsignedInt()"), TEXT("GetUnsignedInt parity"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_RandRange()"), TEXT("RandRange parity"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_GetFraction()"), TEXT("GetFraction parity"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_FRandRange()"), TEXT("FRandRange parity"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_PostSequenceSeed()"), TEXT("post-sequence seed parity"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_CopyParity()"), TEXT("copy produces identical sequence"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void IntSeedReset()
	{

		// Compute native expectation
		FRandomStream Native(123);
		Native.GetUnsignedInt();
		Native.RandRange(1, 1000);
		Native.GetFraction();
		Native.FRandRange(0.0, 10.0);
		Native.RandRange(1, 1000);
		Native.Reset();
		const int32 ExpResetValue = Native.RandRange(1, 1000);

		FString IntSeedResetSource = TEXT(R"AS(
			int IntSeed_Reset()
			{
				FRandomStream S(123);
				S.GetUnsignedInt();
				S.RandRange(1, 1000);
				S.GetFraction();
				S.RandRange(0.0, 10.0);
				S.RandRange(1, 1000);
				S.Reset();
				return (S.RandRange(1, 1000) == __EXP_RESET__) ? 1 : 0;
			}
			)AS");
		IntSeedResetSource.ReplaceInline(TEXT("__EXP_RESET__"), *LexToString(ExpResetValue), ESearchCase::CaseSensitive);

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASRandomStream_IntSeedReset"), IntSeedResetSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int IntSeed_Reset()"), TEXT("Reset restores initial sequence"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void UintSeedSequence()
	{

		FRandomStream Native(uint32(123));
		const int32 ExpInitialSeed = Native.GetInitialSeed();
		const int32 ExpCurrentSeed = Native.GetCurrentSeed();
		const uint32 ExpUnsigned = Native.GetUnsignedInt();
		Native.Reset();
		const int32 ExpResetValue = Native.RandRange(1, 1000);

		FString UintSeedSequenceSource = TEXT(R"AS(
			int UintSeed_InitialSeed()
			{
				FRandomStream S(uint32(123));
				return (S.GetInitialSeed() == __EXP_INITIAL_SEED__) ? 1 : 0;
			}

			int UintSeed_CurrentSeed()
			{
				FRandomStream S(uint32(123));
				return (S.GetCurrentSeed() == __EXP_CURRENT_SEED__) ? 1 : 0;
			}

			int UintSeed_GetUnsignedInt()
			{
				FRandomStream S(uint32(123));
				return (S.GetUnsignedInt() == __EXP_UNSIGNED__) ? 1 : 0;
			}

			int UintSeed_Reset()
			{
				FRandomStream S(uint32(123));
				S.GetUnsignedInt();
				S.Reset();
				return (S.RandRange(1, 1000) == __EXP_RESET__) ? 1 : 0;
			}
			)AS");
		UintSeedSequenceSource.ReplaceInline(TEXT("__EXP_INITIAL_SEED__"), *LexToString(ExpInitialSeed), ESearchCase::CaseSensitive);
		UintSeedSequenceSource.ReplaceInline(TEXT("__EXP_CURRENT_SEED__"), *LexToString(ExpCurrentSeed), ESearchCase::CaseSensitive);
		UintSeedSequenceSource.ReplaceInline(TEXT("__EXP_UNSIGNED__"), *LexToString(ExpUnsigned), ESearchCase::CaseSensitive);
		UintSeedSequenceSource.ReplaceInline(TEXT("__EXP_RESET__"), *LexToString(ExpResetValue), ESearchCase::CaseSensitive);

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASRandomStream_UintSeedSequence"), UintSeedSequenceSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int UintSeed_InitialSeed()"), TEXT("uint32 seed GetInitialSeed"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int UintSeed_CurrentSeed()"), TEXT("uint32 seed GetCurrentSeed"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int UintSeed_GetUnsignedInt()"), TEXT("uint32 seed GetUnsignedInt"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int UintSeed_Reset()"), TEXT("uint32 seed Reset"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void NameSeedSequence()
	{

		FRandomStream Native;
		Native.Initialize(FName(TEXT("RandomSeedName")));
		const int32 ExpCurrentSeed = Native.GetCurrentSeed();
		const int32 ExpFirstRange = Native.RandRange(1, 1000);

		FString NameSeedSequenceSource = TEXT(R"AS(
			int NameSeed_CurrentSeed()
			{
				FRandomStream S;
				S.Initialize(FName("RandomSeedName"));
				return (S.GetCurrentSeed() == __EXP_CURRENT_SEED__) ? 1 : 0;
			}

			int NameSeed_RandRange()
			{
				FRandomStream S;
				S.Initialize(FName("RandomSeedName"));
				return (S.RandRange(1, 1000) == __EXP_FIRST_RANGE__) ? 1 : 0;
			}
			)AS");
		NameSeedSequenceSource.ReplaceInline(TEXT("__EXP_CURRENT_SEED__"), *LexToString(ExpCurrentSeed), ESearchCase::CaseSensitive);
		NameSeedSequenceSource.ReplaceInline(TEXT("__EXP_FIRST_RANGE__"), *LexToString(ExpFirstRange), ESearchCase::CaseSensitive);

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASRandomStream_NameSeedSequence"), NameSeedSequenceSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int NameSeed_CurrentSeed()"), TEXT("FName seed GetCurrentSeed"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int NameSeed_RandRange()"), TEXT("FName seed RandRange"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.RandomStreamBindingsCoverage.IntSeedSequence", "[Bindings][RandomStreamBindingsCoverage]")
{
	FBindFixture_RuntimeRandomStreamBindingsCoverageTests_RandomStreamBindingsCoverage_0 FixtureInstance;
	FixtureInstance.IntSeedSequence();
}
TEST_CASE("AngelscriptBind.Bindings.RandomStreamBindingsCoverage.IntSeedReset", "[Bindings][RandomStreamBindingsCoverage]")
{
	FBindFixture_RuntimeRandomStreamBindingsCoverageTests_RandomStreamBindingsCoverage_0 FixtureInstance;
	FixtureInstance.IntSeedReset();
}
TEST_CASE("AngelscriptBind.Bindings.RandomStreamBindingsCoverage.UintSeedSequence", "[Bindings][RandomStreamBindingsCoverage]")
{
	FBindFixture_RuntimeRandomStreamBindingsCoverageTests_RandomStreamBindingsCoverage_0 FixtureInstance;
	FixtureInstance.UintSeedSequence();
}
TEST_CASE("AngelscriptBind.Bindings.RandomStreamBindingsCoverage.NameSeedSequence", "[Bindings][RandomStreamBindingsCoverage]")
{
	FBindFixture_RuntimeRandomStreamBindingsCoverageTests_RandomStreamBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NameSeedSequence();
}

#endif
