#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Misc/Guid.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeGuidContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native GUID contract"),1)));
    }
    void PartsConstructorPreservesHighUnsignedSlots()
    { ExpectRun(TEXT("int Run() { FGuid Value(uint32(0xffffffff),uint32(0x80000000),uint32(0x12345678),uint32(0x87654321)); return Value[0]==uint32(0xffffffff) && Value[1]==uint32(0x80000000) && Value[2]==uint32(0x12345678) && Value[3]==uint32(0x87654321)?1:0; }")); }
    void MutableAndConstIndexReferencesKeepAllFourSlotsIndependent()
    { ExpectRun(TEXT("int Run() { FGuid Value(1,2,3,4); Value[1]=uint32(0xffffffff); const FGuid Read=Value; FGuid Copy=Read; Copy[3]=99; return Read[0]==1 && Read[1]==uint32(0xffffffff) && Read[2]==3 && Read[3]==4 && Copy[3]==99 && Value[3]==4?1:0; }")); }
    void StringConstructionAndTemporaryParsingPreserveAllBits()
    { ExpectRun(TEXT("int Run() { FGuid Expected(uint32(0x00112233),uint32(0x44556677),uint32(0x8899aabb),uint32(0xccddeeff)); FGuid Constructed(\"00112233-4455-6677-8899-aabbccddeeff\"); FGuid Parsed(91,92,93,94); bool Valid=FGuid::Parse(\"00112233445566778899aabbccddeeff\",Parsed); return Valid && Parsed==Expected && Constructed==Expected?1:0; }")); }
    void ParseOutputsKeepOtherValuesAndFailureSentinelsIndependent()
    { ExpectRun(TEXT("int Run() { FGuid First(1,2,3,4); FGuid Second(91,92,93,94); FGuid Sentinel=Second; FGuid Untouched(11,12,13,14); bool A=FGuid::Parse(\"00112233445566778899aabbccddeeff\",First); bool B=FGuid::Parse(\"not-a-guid\",Second); bool C=FGuid::ParseExact(\"00112233-4455-6677-8899-aabbccddeeff\",EGuidFormats::Digits,Second); return A && !B && !C && First==FGuid(uint32(0x00112233),uint32(0x44556677),uint32(0x8899aabb),uint32(0xccddeeff)) && Second==Sentinel && Untouched==FGuid(11,12,13,14)?1:0; }")); }
    void ArraysAndFunctionReturnsKeepIndependentGuidValues()
    { ExpectRun(TEXT("FGuid Make() { return FGuid(1,2,3,4); } int Run() { TArray<FGuid> Values; Values.Add(Make()); FGuid Copy=Values[0]; Copy[0]=99; return Values.Num()==1 && Values[0]==Make() && Values.Contains(Make()) && Copy!=Values[0] && Values[0][0]==1 && Copy[0]==99 && Values[0].GetTypeHash()==Make().GetTypeHash()?1:0; }")); }
    void InvalidationAndFactoryResultsPreserveCopiesHashesAndExplicitComparison()
    { ExpectRun(TEXT("int Run() { FGuid Generated=FGuid::NewGuid(); FGuid Snapshot=Generated; uint32 Hash=Generated.GetTypeHash(); FGuid Copy=Generated; Copy.Invalidate(); FGuid Low(1,2,3,4); FGuid High(1,2,3,5); return Generated.IsValid() && !Copy.IsValid() && Generated==Snapshot && Generated.GetTypeHash()==Hash && Copy!=Snapshot && Low.opCmp(High)<0 && High.opCmp(Low)>0 && Low.opCmp(Low)==0?1:0; }")); }
    void AllEightFormatEnumsMatchNativeFormattingAndExactParseResults()
    {
        const FGuid Native(0xffffffff,0x80000000,0x12345678,0x87654321);
        struct FFormatCase { EGuidFormats NativeFormat; const TCHAR* ScriptName; };
        const FFormatCase Formats[] = {
            {EGuidFormats::Digits,TEXT("Digits")},
            {EGuidFormats::DigitsWithHyphens,TEXT("DigitsWithHyphens")},
            {EGuidFormats::DigitsWithHyphensInBraces,TEXT("DigitsWithHyphensInBraces")},
            {EGuidFormats::DigitsWithHyphensInParentheses,TEXT("DigitsWithHyphensInParentheses")},
            {EGuidFormats::HexValuesInBraces,TEXT("HexValuesInBraces")},
            {EGuidFormats::UniqueObjectGuid,TEXT("UniqueObjectGuid")},
            {EGuidFormats::Short,TEXT("Short")},
            {EGuidFormats::Base36Encoded,TEXT("Base36Encoded")},
        };
        FString Source=TEXT("int Run() { FGuid Value(uint32(0xffffffff),uint32(0x80000000),uint32(0x12345678),uint32(0x87654321));");
        for(const FFormatCase& Format : Formats)
        {
            const FString Expected=Native.ToString(Format.NativeFormat);
            FGuid Parsed(91,92,93,94);
            const bool ExpectedParsed=FGuid::ParseExact(Expected,Format.NativeFormat,Parsed);
            Source+=FString::Printf(TEXT("{ FString Text=Value.ToString(EGuidFormats::%s); if(Text!=\"%s\") return -1; FGuid Out(91,92,93,94); bool Valid=FGuid::ParseExact(Text,EGuidFormats::%s,Out); if(Valid!=%s || Out!=FGuid(uint32(%u),uint32(%u),uint32(%u),uint32(%u))) return -2; }"),
                Format.ScriptName,*Expected.ReplaceCharWithEscapedChar(),Format.ScriptName,ExpectedParsed?TEXT("true"):TEXT("false"),Parsed[0],Parsed[1],Parsed[2],Parsed[3]);
        }
        Source+=TEXT("return 1; }");
        ExpectRun(Source);
    }
    void ConstIndexWritesAndNativeRelationalSyntaxStayRejected()
    {
        struct FRejectedCase { const TCHAR* Expression; const TCHAR* Diagnostic; };
        const FRejectedCase Cases[] = {
            {TEXT("int Run() { const FGuid Value(1,2,3,4); Value[0]=99; return 0; }"),TEXT("assignment-requires-modifiable-lvalue")},
            {TEXT("bool Run() { FGuid Left(1,2,3,4); FGuid Right(1,2,3,5); return Left<Right; }"),TEXT("invalid-binary-operand-types")},
            {TEXT("bool Run() { FGuid Left(1,2,3,4); FGuid Right(1,2,3,5); return Left<=Right; }"),TEXT("invalid-binary-operand-types")},
            {TEXT("bool Run() { FGuid Left(1,2,3,4); FGuid Right(1,2,3,5); return Left>Right; }"),TEXT("invalid-binary-operand-types")},
            {TEXT("bool Run() { FGuid Left(1,2,3,4); FGuid Right(1,2,3,5); return Left>=Right; }"),TEXT("invalid-binary-operand-types")},
        };
        for(const FRejectedCase& Case : Cases)
        {
            FRuntimeLiteralFixture Runtime(*TestRunner);
            FCompileObservation Observation;
            const bool Compiled=Runtime.Compile(FName(TEXT("ASNativeGuidBoundary")),TEXT("ASNativeGuidBoundary.as"),Case.Expression,Observation);
            ASSERT_THAT(IsFalse(Compiled));
            ASSERT_THAT(AreEqual(0,Observation.CompiledModuleCount));
            ASSERT_THAT(IsTrue(Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
            { return Diagnostic.bIsError && Diagnostic.Message.Contains(Case.Diagnostic,ESearchCase::CaseSensitive); })));
        }
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeGuidContracts.PartsConstructorPreservesHighUnsignedSlots", "[Bindings][NativeGuidContracts]")
{
	FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 FixtureInstance;
	FixtureInstance.PartsConstructorPreservesHighUnsignedSlots();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGuidContracts.MutableAndConstIndexReferencesKeepAllFourSlotsIndependent", "[Bindings][NativeGuidContracts]")
{
	FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 FixtureInstance;
	FixtureInstance.MutableAndConstIndexReferencesKeepAllFourSlotsIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGuidContracts.StringConstructionAndTemporaryParsingPreserveAllBits", "[Bindings][NativeGuidContracts]")
{
	FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 FixtureInstance;
	FixtureInstance.StringConstructionAndTemporaryParsingPreserveAllBits();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGuidContracts.ParseOutputsKeepOtherValuesAndFailureSentinelsIndependent", "[Bindings][NativeGuidContracts]")
{
	FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 FixtureInstance;
	FixtureInstance.ParseOutputsKeepOtherValuesAndFailureSentinelsIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGuidContracts.ArraysAndFunctionReturnsKeepIndependentGuidValues", "[Bindings][NativeGuidContracts]")
{
	FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 FixtureInstance;
	FixtureInstance.ArraysAndFunctionReturnsKeepIndependentGuidValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGuidContracts.InvalidationAndFactoryResultsPreserveCopiesHashesAndExplicitComparison", "[Bindings][NativeGuidContracts]")
{
	FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 FixtureInstance;
	FixtureInstance.InvalidationAndFactoryResultsPreserveCopiesHashesAndExplicitComparison();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGuidContracts.AllEightFormatEnumsMatchNativeFormattingAndExactParseResults", "[Bindings][NativeGuidContracts]")
{
	FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 FixtureInstance;
	FixtureInstance.AllEightFormatEnumsMatchNativeFormattingAndExactParseResults();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGuidContracts.ConstIndexWritesAndNativeRelationalSyntaxStayRejected", "[Bindings][NativeGuidContracts]")
{
	FBindFixture_RuntimeNativeGuidContractTests_NativeGuidContracts_0 FixtureInstance;
	FixtureInstance.ConstIndexWritesAndNativeRelationalSyntaxStayRejected();
}

#endif
