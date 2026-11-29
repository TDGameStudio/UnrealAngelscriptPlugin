#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Math/Range.h"
#include "Math/RangeBound.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    void ExpectRun(const FString& Source)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeRangeContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native range contract"),1)));
    }
    static FString BoundLiteral(const FFloatRangeBound& Bound)
    {
        if(Bound.IsOpen())return TEXT("FFloatRangeBound::Open()");
        return FString::Printf(TEXT("FFloatRangeBound::%s(float32(%.9g))"),Bound.IsInclusive()?TEXT("Inclusive"):TEXT("Exclusive"),double(Bound.GetValue()));
    }
    static FString BoundLiteral(const FInt32RangeBound& Bound)
    {
        if(Bound.IsOpen())return TEXT("FInt32RangeBound::Open()");
        return FString::Printf(TEXT("FInt32RangeBound::%s(%d)"),Bound.IsInclusive()?TEXT("Inclusive"):TEXT("Exclusive"),Bound.GetValue());
    }
    static FString RangeLiteral(const FFloatRange& Range)
    { return FString::Printf(TEXT("FFloatRange(%s,%s)"),*BoundLiteral(Range.GetLowerBound()),*BoundLiteral(Range.GetUpperBound())); }
    static FString RangeLiteral(const FInt32Range& Range)
    { return FString::Printf(TEXT("FInt32Range(%s,%s)"),*BoundLiteral(Range.GetLowerBound()),*BoundLiteral(Range.GetUpperBound())); }
    template<typename RangeType>
    static FString ArrayChecks(const TCHAR* Name,const TArray<RangeType>& Values)
    {
        FString Source=FString::Printf(TEXT("if(%s.Num()!=%d) return -10;"),Name,Values.Num());
        for(int32 Index=0;Index<Values.Num();++Index)
            Source+=FString::Printf(TEXT("if(%s[%d]!=%s) return -20;"),Name,Index,*RangeLiteral(Values[Index]));
        return Source;
    }
    void BoundKindsAndFlippedInclusionPreserveValues()
    { ExpectRun(TEXT("int Run() { FFloatRangeBound Inclusive=FFloatRangeBound::Inclusive(1.25); FFloatRangeBound Exclusive=FFloatRangeBound::FlipInclusion(Inclusive); FInt32RangeBound Open=FInt32RangeBound::Open(); FInt32RangeBound Closed(7); return Inclusive.IsClosed() && Inclusive.IsInclusive() && Exclusive.IsExclusive() && Exclusive.GetValue()==1.25 && Open.IsOpen() && !Open.IsClosed() && Closed.IsInclusive() && Closed.GetValue()==7?1:0; }")); }
    void BoundCopiesAndRangeMutationKeepIndependentValues()
    { ExpectRun(TEXT("int Run() { FInt32Range Range=FInt32Range::Inclusive(2,8); FInt32RangeBound Copy=Range.GetLowerBound(); Copy.SetValue(4); if(Range.GetLowerBoundValue()!=2 || Copy.GetValue()!=4) return -1; Range.SetLowerBound(FInt32RangeBound::Exclusive(3)); Range.SetUpperBoundValue(10); FInt32RangeBound Upper=Range.GetUpperBound(); Upper.SetValue(9); return !Range.Contains(3) && Range.Contains(4) && Range.Contains(10) && Range.GetUpperBoundValue()==10 && Upper.GetValue()==9?1:0; }")); }
    void StaticFactoriesRespectOpenAndClosedEdgeValues()
    { ExpectRun(TEXT("int Run() { FFloatRange Above=FFloatRange::GreaterThan(2.0); FFloatRange Below=FFloatRange::LessThan(2.0); FInt32Range AtLeast=FInt32Range::AtLeast(2); FInt32Range AtMost=FInt32Range::AtMost(8); return !Above.Contains(2.0) && Above.Contains(2.5) && !Above.HasUpperBound() && !Below.Contains(2.0) && Below.Contains(1.5) && !Below.HasLowerBound() && AtLeast.Contains(2) && AtMost.Contains(8) && FInt32Range::All().Contains(-123456789) && FInt32Range::All().Contains(123456789) && FFloatRange::Empty().IsEmpty()?1:0; }")); }
    void IntervalsPreserveExpansionInclusionAndIntegerInterpolation()
    { ExpectRun(TEXT("int Run() { FFloatInterval Float(2.0,6.0); Float.Expand(1.0); Float.Include(8.0); FInt32Interval Int(3,7); Int.Expand(2); Int.Include(12); return Float.IsValid() && Float.Contains(1.0) && Float.Contains(8.0) && Float.Size()==7.0 && Float.Interpolate(0.5)==4.5 && Int.IsValid() && Int.Contains(1) && Int.Contains(12) && Int.Size()==11 && Int.Interpolate(0.5)==6?1:0; }")); }
    void RangeArraysAndFunctionReturnsKeepCopiesIndependent()
    { ExpectRun(TEXT("FInt32Range Make() { return FInt32Range::Inclusive(2,8); } int Run() { TArray<FInt32Range> Values; Values.Add(Make()); FInt32Range Copy=Values[0]; Copy.SetLowerBoundValue(4); return Values.Num()==1 && Values.Contains(Make()) && Values[0].Contains(2) && !Copy.Contains(2) && Copy.Contains(4) && Values[0]!=Copy?1:0; }")); }
    void IntervalArraysAndValueReturnsRetainIndependentStorage()
    { ExpectRun(TEXT("FFloatInterval Make() { return FFloatInterval(2.0,6.0); } int Run() { TArray<FFloatInterval> Values; Values.Add(Make()); FFloatInterval Copy=Values[0]; Copy.Expand(1.0); Copy.Include(10.0); return Values.Contains(Make()) && Values[0].Size()==4.0 && !Values[0].Contains(1.0) && Copy.Contains(1.0) && Copy.Contains(10.0) && Copy.Size()==9.0?1:0; }")); }
    void FloatRangeAlgebraMatchesEveryNativeArrayElementAndBound()
    {
        const FFloatRange Native(FFloatRangeBound::Inclusive(1.0f),FFloatRangeBound::Exclusive(5.0f));
        const FFloatRange Cut(2.0f,4.0f),Other(4.0f,7.0f),Overlap(3.0f,7.0f);
        const TArray<FFloatRange> Fold{Native,Overlap};
        FString Source=TEXT("int Run() { FFloatRange Value(FFloatRangeBound::Inclusive(1.0),FFloatRangeBound::Exclusive(5.0)); TArray<FFloatRange> Pieces=Value.Split(3.0); TArray<FFloatRange> Difference=FFloatRange::Difference(Value,FFloatRange(2.0,4.0)); TArray<FFloatRange> Union=FFloatRange::Union(Value,FFloatRange(4.0,7.0)); TArray<FFloatRange> Fold; Fold.Add(Value); Fold.Add(FFloatRange(3.0,7.0));");
        Source+=ArrayChecks(TEXT("Pieces"),Native.Split(3.0f));
        Source+=ArrayChecks(TEXT("Difference"),FFloatRange::Difference(Native,Cut));
        Source+=ArrayChecks(TEXT("Union"),FFloatRange::Union(Native,Other));
        Source+=FString::Printf(TEXT("return FFloatRange::Intersection(Value,FFloatRange(3.0,7.0))==%s && FFloatRange::Hull(Fold)==%s && FFloatRange::Intersection(Fold)==%s?1:0; }"),*RangeLiteral(FFloatRange::Intersection(Native,Overlap)),*RangeLiteral(FFloatRange::Hull(Fold)),*RangeLiteral(FFloatRange::Intersection(Fold)));
        ExpectRun(Source);
    }
    void Int32RangeAlgebraMatchesNativeDiscreteArrayContents()
    {
        const FInt32Range Native=FInt32Range::Inclusive(2,8),Cut=FInt32Range::Inclusive(4,6),Other=FInt32Range::Inclusive(7,10);
        const TArray<FInt32Range> Fold{Native,Other};
        FString Source=TEXT("int Run() { FInt32Range Value=FInt32Range::Inclusive(2,8); TArray<FInt32Range> Pieces=Value.Split(5); TArray<FInt32Range> Difference=FInt32Range::Difference(Value,FInt32Range::Inclusive(4,6)); TArray<FInt32Range> Union=FInt32Range::Union(Value,FInt32Range::Inclusive(7,10)); TArray<FInt32Range> Fold; Fold.Add(Value); Fold.Add(FInt32Range::Inclusive(7,10));");
        Source+=ArrayChecks(TEXT("Pieces"),Native.Split(5));
        Source+=ArrayChecks(TEXT("Difference"),FInt32Range::Difference(Native,Cut));
        Source+=ArrayChecks(TEXT("Union"),FInt32Range::Union(Native,Other));
        Source+=FString::Printf(TEXT("return FInt32Range::Intersection(Value,FInt32Range::Inclusive(7,10))==%s && FInt32Range::Hull(Fold)==%s && FInt32Range::Intersection(Fold)==%s?1:0; }"),*RangeLiteral(FInt32Range::Intersection(Native,Other)),*RangeLiteral(FInt32Range::Hull(Fold)),*RangeLiteral(FInt32Range::Intersection(Fold)));
        ExpectRun(Source);
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeRangeContracts.BoundKindsAndFlippedInclusionPreserveValues", "[Bindings][NativeRangeContracts]")
{
	FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 FixtureInstance;
	FixtureInstance.BoundKindsAndFlippedInclusionPreserveValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeRangeContracts.BoundCopiesAndRangeMutationKeepIndependentValues", "[Bindings][NativeRangeContracts]")
{
	FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 FixtureInstance;
	FixtureInstance.BoundCopiesAndRangeMutationKeepIndependentValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeRangeContracts.StaticFactoriesRespectOpenAndClosedEdgeValues", "[Bindings][NativeRangeContracts]")
{
	FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 FixtureInstance;
	FixtureInstance.StaticFactoriesRespectOpenAndClosedEdgeValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeRangeContracts.IntervalsPreserveExpansionInclusionAndIntegerInterpolation", "[Bindings][NativeRangeContracts]")
{
	FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 FixtureInstance;
	FixtureInstance.IntervalsPreserveExpansionInclusionAndIntegerInterpolation();
}
TEST_CASE("AngelscriptBind.Bindings.NativeRangeContracts.RangeArraysAndFunctionReturnsKeepCopiesIndependent", "[Bindings][NativeRangeContracts]")
{
	FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 FixtureInstance;
	FixtureInstance.RangeArraysAndFunctionReturnsKeepCopiesIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.NativeRangeContracts.IntervalArraysAndValueReturnsRetainIndependentStorage", "[Bindings][NativeRangeContracts]")
{
	FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 FixtureInstance;
	FixtureInstance.IntervalArraysAndValueReturnsRetainIndependentStorage();
}
TEST_CASE("AngelscriptBind.Bindings.NativeRangeContracts.FloatRangeAlgebraMatchesEveryNativeArrayElementAndBound", "[Bindings][NativeRangeContracts]")
{
	FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 FixtureInstance;
	FixtureInstance.FloatRangeAlgebraMatchesEveryNativeArrayElementAndBound();
}
TEST_CASE("AngelscriptBind.Bindings.NativeRangeContracts.Int32RangeAlgebraMatchesNativeDiscreteArrayContents", "[Bindings][NativeRangeContracts]")
{
	FBindFixture_RuntimeNativeRangeContractTests_NativeRangeContracts_0 FixtureInstance;
	FixtureInstance.Int32RangeAlgebraMatchesNativeDiscreteArrayContents();
}

#endif
