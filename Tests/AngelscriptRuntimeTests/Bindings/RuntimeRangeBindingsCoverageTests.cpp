#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeRangeBindingsCoverageTests_RangeBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void FloatRangeAndIntervalValues()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASRange_FloatValues"), TEXT(R"AS(
			int FloatRangeAndIntervalValues()
			{
				FFloatRangeBound Lower = FFloatRangeBound::Inclusive(1.0);
				FFloatRangeBound Upper = FFloatRangeBound::Exclusive(5.0);
				FFloatRange Range(Lower, Upper);
				if (!Lower.IsClosed() || Lower.GetValue() != 1.0 || !Upper.IsExclusive()
					|| !Range.Contains(1.0) || Range.Contains(5.0))
				{
					return 10;
				}

				TArray<FFloatRange> Pieces = Range.Split(3.0);
				TArray<FFloatRange> Difference = FFloatRange::Difference(Range, FFloatRange(2.0, 4.0));
				TArray<FFloatRange> Union = FFloatRange::Union(Range, FFloatRange(4.0, 7.0));
				FFloatRange Intersection = FFloatRange::Intersection(Range, FFloatRange(3.0, 7.0));
				if (Pieces.Num() != 2 || Difference.Num() != 2 || Union.Num() != 1
					|| !Intersection.Contains(3.0) || Intersection.Contains(5.0))
				{
					return 20;
				}

				FFloatInterval Interval(2.0, 6.0);
				Interval.Expand(1.0);
				Interval.Include(8.0);
				return Interval.IsValid() && Interval.Contains(1.0) && Interval.Contains(8.0)
					&& Interval.Size() == 7.0 && Interval.Interpolate(0.5) == 4.5 ? 1 : 30;
			}
			)AS"));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, ModuleScope.GetModule(), TEXT("int FloatRangeAndIntervalValues()"), TEXT("Float range and interval bindings should preserve bounds and range algebra"), 1),
			TEXT("Float range and interval bindings should be callable from AngelScript")));
	}

	void Int32RangeAndIntervalValues()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASRange_Int32Values"), TEXT(R"AS(
			int Int32RangeAndIntervalValues()
			{
				FInt32Range Range = FInt32Range::Inclusive(2, 6);
				if (!Range.Contains(2) || !Range.Contains(6) || Range.Contains(7)
					|| !Range.Adjoins(FInt32Range::Exclusive(6, 10)))
				{
					return 10;
				}

				FInt32RangeBound Bound = FInt32RangeBound::Open();
				if (!Bound.IsOpen())
				{
					return 20;
				}

				FInt32Interval Interval(3, 7);
				Interval.Expand(2);
				Interval.Include(12);
				return Interval.IsValid() && Interval.Contains(1) && Interval.Contains(12)
					&& Interval.Size() == 11 && Interval.Interpolate(0.5) == 6 ? 1 : 30;
			}
			)AS"));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, ModuleScope.GetModule(), TEXT("int Int32RangeAndIntervalValues()"), TEXT("Int32 range and interval bindings should preserve discrete range semantics"), 1),
			TEXT("Int32 range and interval bindings should be callable from AngelScript")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.RangeBindingsCoverage.FloatRangeAndIntervalValues", "[Bindings][RangeBindingsCoverage]")
{
	FBindFixture_RuntimeRangeBindingsCoverageTests_RangeBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FloatRangeAndIntervalValues();
}
TEST_CASE("AngelscriptBind.Bindings.RangeBindingsCoverage.Int32RangeAndIntervalValues", "[Bindings][RangeBindingsCoverage]")
{
	FBindFixture_RuntimeRangeBindingsCoverageTests_RangeBindingsCoverage_0 FixtureInstance;
	FixtureInstance.Int32RangeAndIntervalValues();
}

#endif
