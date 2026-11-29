#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Misc/Timespan.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeTimespanContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native timespan contract"),1)));
    }
    void ConstructorsPreserveSignedTicksAndFractionalResolution()
    { ExpectRun(TEXT("int Run() { FTimespan Signed(int64(-15000001)); FTimespan Time(1,2,3); FTimespan Detailed(1,2,3,4,500000000); return Signed.GetTicks()==int64(-15000001) && Signed.GetDuration().GetTicks()==int64(15000001) && Time.GetTotalSeconds()==3723.0 && Detailed.GetDays()==1 && Detailed.GetHours()==2 && Detailed.GetMinutes()==3 && Detailed.GetSeconds()==4 && Detailed.GetFractionTicks()==5000000 && Detailed.GetFractionMicro()==500000 && Detailed.GetFractionMilli()==500 && Detailed.GetFractionNano()==500000000?1:0; }")); }
    void ScalarFactoriesPreserveMicrosecondsAndFractionalMilliseconds()
    { ExpectRun(TEXT("int Run() { return FTimespan::FromDays(1.5).GetTotalHours()==36.0 && FTimespan::FromHours(0.5).GetTotalMinutes()==30.0 && FTimespan::FromMicroseconds(1.5).GetTicks()==int64(15) && FTimespan::FromMilliseconds(1.5).GetTicks()==int64(15000) && FTimespan::FromSeconds(1.25).GetTicks()==int64(12500000)?1:0; }")); }
    void ModuloPreservesBothOperandsAndNativeSignedRemainders()
    { ExpectRun(TEXT("int Run() { FTimespan Left=FTimespan::FromSeconds(17.0); FTimespan Right=FTimespan::FromSeconds(5.0); FTimespan Result=Left%Right; FTimespan Negative=FTimespan::FromSeconds(-17.0)%Right; return Result==FTimespan::FromSeconds(2.0) && Negative==FTimespan::FromSeconds(-2.0) && Left==FTimespan::FromSeconds(17.0) && Right==FTimespan::FromSeconds(5.0)?1:0; }")); }
    void CompoundModuloReturnsTheReceiverAndKeepsCopiesIndependent()
    { ExpectRun(TEXT("int Run() { FTimespan Value=FTimespan::FromSeconds(17.0); FTimespan Copy=(Value%=FTimespan::FromSeconds(5.0)); Copy+=FTimespan::FromSeconds(3.0); return Value==FTimespan::FromSeconds(2.0) && Copy==FTimespan::FromSeconds(5.0)?1:0; }")); }
    void DateArithmeticCrossesLeapDayAndPreservesTheDeltaValue()
    { ExpectRun(TEXT("int Run() { FDateTime Base(2024,2,28,12); FTimespan Delta=FTimespan::FromDays(2.25); FDateTime End=Base+Delta; if(End!=FDateTime(2024,3,1,18) || End-Base!=Delta) return -1; End-=Delta; return End==Base && Delta.GetTotalHours()==54.0?1:0; }")); }
    void ArraysAndFunctionReturnsKeepDurationValuesIndependent()
    { ExpectRun(TEXT("FTimespan Make() { return FTimespan::FromSeconds(3.5); } int Run() { TArray<FTimespan> Values; Values.Add(Make()); FTimespan Copy=Values[0]; Copy*=2.0; return Values.Num()==1 && Values[0]==Make() && Values.Contains(Make()) && Copy==FTimespan::FromSeconds(7.0) && Values[0]!=Copy?1:0; }")); }
    void ScalarArithmeticAndDurationPreserveSignedValues()
    { ExpectRun(TEXT("int Run() { FTimespan Value=FTimespan::FromSeconds(-7.5)/2.5; Value*=4.0; Value+=FTimespan::FromSeconds(2.0); Value-=FTimespan::FromSeconds(1.0); return Value==FTimespan::FromSeconds(-11.0) && Value.GetDuration()==FTimespan::FromSeconds(11.0) && FTimespan::Ratio(Value.GetDuration(),FTimespan::FromSeconds(2.0))==5.5 && FTimespan::MaxValue().opCmp(FTimespan::MinValue())>0?1:0; }")); }
    void FormattedStringReturnsAndTemporaryValuesMatchNativeBaseline()
    {
        const FString Expected = FTimespan(1,2,3,4,500000000).ToString(TEXT("%d|%h|%m|%s"));
        FString Source = TEXT(R"AS(
            FString Format(FTimespan Value) { return Value.ToString("%d|%h|%m|%s"); }
            int Run() { FTimespan Value(1,2,3,4,500000000); FString Result=Format(Value); return Result=="__EXPECTED__" && FTimespan(1,2,3,4,500000000).ToString("%d|%h|%m|%s")=="__EXPECTED__" && FTimespan::Zero().IsZero() && FTimespan::Zero().GetTicks()==int64(0)?1:0; }
        )AS");
        Source.ReplaceInline(TEXT("__EXPECTED__"),*Expected.ReplaceCharWithEscapedChar(),ESearchCase::CaseSensitive);
        ExpectRun(Source);
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeTimespanContracts.ConstructorsPreserveSignedTicksAndFractionalResolution", "[Bindings][NativeTimespanContracts]")
{
	FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 FixtureInstance;
	FixtureInstance.ConstructorsPreserveSignedTicksAndFractionalResolution();
}
TEST_CASE("AngelscriptBind.Bindings.NativeTimespanContracts.ScalarFactoriesPreserveMicrosecondsAndFractionalMilliseconds", "[Bindings][NativeTimespanContracts]")
{
	FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 FixtureInstance;
	FixtureInstance.ScalarFactoriesPreserveMicrosecondsAndFractionalMilliseconds();
}
TEST_CASE("AngelscriptBind.Bindings.NativeTimespanContracts.ModuloPreservesBothOperandsAndNativeSignedRemainders", "[Bindings][NativeTimespanContracts]")
{
	FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 FixtureInstance;
	FixtureInstance.ModuloPreservesBothOperandsAndNativeSignedRemainders();
}
TEST_CASE("AngelscriptBind.Bindings.NativeTimespanContracts.CompoundModuloReturnsTheReceiverAndKeepsCopiesIndependent", "[Bindings][NativeTimespanContracts]")
{
	FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 FixtureInstance;
	FixtureInstance.CompoundModuloReturnsTheReceiverAndKeepsCopiesIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.NativeTimespanContracts.DateArithmeticCrossesLeapDayAndPreservesTheDeltaValue", "[Bindings][NativeTimespanContracts]")
{
	FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 FixtureInstance;
	FixtureInstance.DateArithmeticCrossesLeapDayAndPreservesTheDeltaValue();
}
TEST_CASE("AngelscriptBind.Bindings.NativeTimespanContracts.ArraysAndFunctionReturnsKeepDurationValuesIndependent", "[Bindings][NativeTimespanContracts]")
{
	FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 FixtureInstance;
	FixtureInstance.ArraysAndFunctionReturnsKeepDurationValuesIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.NativeTimespanContracts.ScalarArithmeticAndDurationPreserveSignedValues", "[Bindings][NativeTimespanContracts]")
{
	FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 FixtureInstance;
	FixtureInstance.ScalarArithmeticAndDurationPreserveSignedValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeTimespanContracts.FormattedStringReturnsAndTemporaryValuesMatchNativeBaseline", "[Bindings][NativeTimespanContracts]")
{
	FBindFixture_RuntimeNativeTimespanContractTests_NativeTimespanContracts_0 FixtureInstance;
	FixtureInstance.FormattedStringReturnsAndTemporaryValuesMatchNativeBaseline();
}

#endif
