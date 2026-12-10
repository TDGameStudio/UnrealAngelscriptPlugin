#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    void ExpectRun(const TCHAR* Source)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeDateTimeContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native date-time contract"),1)));
    }
    void CalendarComponentsAndDateOutputsWriteIndependentValues()
    { ExpectRun(TEXT("int Run() { FDateTime Value(2024,2,29,23,58,57,123); int Year=-1; int Month=-2; int Day=-3; Value.GetDate(Year,Month,Day); FDateTime Date=Value.GetDate(); return Year==2024 && Month==2 && Day==29 && Date==FDateTime(2024,2,29) && Value.GetYear()==2024 && Value.GetMonth()==2 && Value.GetDay()==29 && Value.GetDayOfYear()==60 && Value.GetHour()==23 && Value.GetMinute()==58 && Value.GetSecond()==57 && Value.GetMillisecond()==123?1:0; }")); }
    void TwelveHourBoundariesAndLeapCenturyRulesUseNativeCalendar()
    { ExpectRun(TEXT("int Run() { FDateTime Midnight(2000,1,1,0); FDateTime Noon(2000,1,1,12); return Midnight.GetHour12()==12 && Midnight.IsMorning() && !Midnight.IsAfternoon() && Noon.GetHour12()==12 && Noon.IsAfternoon() && !Noon.IsMorning() && FDateTime::DaysInMonth(2024,2)==29 && FDateTime::DaysInMonth(1900,2)==28 && FDateTime::DaysInYear(2000)==366 && FDateTime::DaysInYear(1900)==365 && FDateTime::IsLeapYear(2000) && !FDateTime::IsLeapYear(1900)?1:0; }")); }
    void SignedUnixTimestampRoundTripsAcrossTheEpoch()
    { ExpectRun(TEXT("int Run() { FDateTime Epoch=FDateTime::FromUnixTimestamp(int64(0)); FDateTime Previous=FDateTime::FromUnixTimestamp(int64(-1)); FDateTime Next=FDateTime::FromUnixTimestamp(int64(86400)); return Epoch==FDateTime(1970,1,1) && Previous==FDateTime(1969,12,31,23,59,59) && Previous.ToUnixTimestamp()==int64(-1) && Next==FDateTime(1970,1,2) && Next.ToUnixTimestamp()==int64(86400) && FDateTime::MinValue().opCmp(Previous)<0 && Previous.opCmp(Epoch)<0 && Epoch.opCmp(Next)<0 && Next.opCmp(FDateTime::MaxValue())<0 && Epoch.opCmp(Epoch)==0 && Next.opCmp(Epoch)>0?1:0; }")); }
    void DateAndTimespanResultsPreserveArithmeticAndCompoundMutation()
    { ExpectRun(TEXT("int Run() { FDateTime Base(2024,2,28,6,7,8,9); FDateTime Next(2024,3,1,6,7,8,9); FTimespan Span=Next-Base; FDateTime Shifted=Base+Span; if(Shifted!=Next || Next-Span!=Base) return -1; Shifted-=Span; if(Shifted!=Base) return -2; Shifted+=Span; return Shifted==Next && Base==FDateTime(2024,2,28,6,7,8,9)?1:0; }")); }
    void ArraysAndFunctionReturnsPreserveIndependentDateTimeValues()
    { ExpectRun(TEXT("FDateTime Make() { return FDateTime(2024,2,29,12,34,56,789); } int Run() { TArray<FDateTime> Values; Values.Add(Make()); FDateTime Copy=Values[0]; Copy=FDateTime(2000,1,1); return Values.Num()==1 && Values[0]==Make() && Values.Contains(Make()) && Copy==FDateTime(2000,1,1) && Copy!=Values[0]?1:0; }")); }
    void IsoTimezoneAndFractionalSecondsFollowNativeUtcConversion()
    { ExpectRun(TEXT("int Run() { FDateTime Offset(2000,1,1); FDateTime Rounded(2000,1,1); bool First=FDateTime::ParseIso8601(\"2024-02-29T03:04:05.4+02:30\",Offset); bool Second=FDateTime::ParseIso8601(\"2024-02-29T00:34:05.459826919Z\",Rounded); return First && Second && Offset==FDateTime(2024,2,29,0,34,5,400) && Rounded==FDateTime(2024,2,29,0,34,5,460)?1:0; }")); }
    void ParseOutputsAndTemporaryFormattingPreserveSeparateNativeValues()
    { ExpectRun(TEXT("int Run() { FDateTime First(1999,1,2); FDateTime Second(1999,1,3); FDateTime Untouched(1999,1,4); bool A=FDateTime::ParseHttpDate(\"Thu, 29 Feb 2024 12:34:56 GMT\",First); bool B=FDateTime::ParseIso8601(\"2024-03-01T01:02:03.004Z\",Second); return A && B && First==FDateTime(2024,2,29,12,34,56) && Second==FDateTime(2024,3,1,1,2,3,4) && Untouched==FDateTime(1999,1,4) && FDateTime(2024,2,29,12,34,56).ToString(\"%Y-%m-%d %H:%M:%S\")==\"2024-02-29 12:34:56\"?1:0; }")); }
    void NativeValueOrderingSyntaxRemainsRejected()
    {
        for (const TCHAR* Operator : {TEXT("<"), TEXT("<="), TEXT(">"), TEXT(">=")})
        {
            FRuntimeLiteralFixture Runtime(*TestRunner);
            FCompileObservation Observation;
            const FString Source = FString::Printf(TEXT("bool Run() { FDateTime Left(2024,1,1); FDateTime Right(2024,1,2); return Left %s Right; }"), Operator);
            const bool Compiled = Runtime.Compile(FName(TEXT("ASNativeDateTimeOrdering")), TEXT("ASNativeDateTimeOrdering.as"), Source, Observation);
            ASSERT_THAT(IsFalse(Compiled, TEXT("Retain the existing native-value source ordering boundary")));
            ASSERT_THAT(AreEqual(0, Observation.CompiledModuleCount, TEXT("Reject before publishing a module")));
            ASSERT_THAT(IsTrue(Observation.Diagnostics.ContainsByPredicate([](const FCompileDiagnosticObservation& Diagnostic)
            {
                return Diagnostic.bIsError && Diagnostic.Message.Contains(TEXT("invalid-binary-operand-types"), ESearchCase::CaseSensitive);
            }), TEXT("Report the native ordering operand diagnostic")));
        }
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeDateTimeContracts.CalendarComponentsAndDateOutputsWriteIndependentValues", "[Bindings][NativeDateTimeContracts]")
{
	FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 FixtureInstance;
	FixtureInstance.CalendarComponentsAndDateOutputsWriteIndependentValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeDateTimeContracts.TwelveHourBoundariesAndLeapCenturyRulesUseNativeCalendar", "[Bindings][NativeDateTimeContracts]")
{
	FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 FixtureInstance;
	FixtureInstance.TwelveHourBoundariesAndLeapCenturyRulesUseNativeCalendar();
}
TEST_CASE("AngelscriptBind.Bindings.NativeDateTimeContracts.SignedUnixTimestampRoundTripsAcrossTheEpoch", "[Bindings][NativeDateTimeContracts]")
{
	FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 FixtureInstance;
	FixtureInstance.SignedUnixTimestampRoundTripsAcrossTheEpoch();
}
TEST_CASE("AngelscriptBind.Bindings.NativeDateTimeContracts.DateAndTimespanResultsPreserveArithmeticAndCompoundMutation", "[Bindings][NativeDateTimeContracts]")
{
	FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 FixtureInstance;
	FixtureInstance.DateAndTimespanResultsPreserveArithmeticAndCompoundMutation();
}
TEST_CASE("AngelscriptBind.Bindings.NativeDateTimeContracts.ArraysAndFunctionReturnsPreserveIndependentDateTimeValues", "[Bindings][NativeDateTimeContracts]")
{
	FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 FixtureInstance;
	FixtureInstance.ArraysAndFunctionReturnsPreserveIndependentDateTimeValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeDateTimeContracts.IsoTimezoneAndFractionalSecondsFollowNativeUtcConversion", "[Bindings][NativeDateTimeContracts]")
{
	FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 FixtureInstance;
	FixtureInstance.IsoTimezoneAndFractionalSecondsFollowNativeUtcConversion();
}
TEST_CASE("AngelscriptBind.Bindings.NativeDateTimeContracts.ParseOutputsAndTemporaryFormattingPreserveSeparateNativeValues", "[Bindings][NativeDateTimeContracts]")
{
	FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 FixtureInstance;
	FixtureInstance.ParseOutputsAndTemporaryFormattingPreserveSeparateNativeValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeDateTimeContracts.NativeValueOrderingSyntaxRemainsRejected", "[Bindings][NativeDateTimeContracts]")
{
	FBindFixture_RuntimeNativeDateTimeContractTests_NativeDateTimeContracts_0 FixtureInstance;
	FixtureInstance.NativeValueOrderingSyntaxRemainsRejected();
}

#endif
