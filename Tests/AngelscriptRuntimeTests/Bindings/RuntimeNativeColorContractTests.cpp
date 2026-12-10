#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Math/Color.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeColorContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native color contract"),1)));
    }
    static FString ColorLiteral(const FColor& Value)
    { return FString::Printf(TEXT("FColor(%u,%u,%u,%u)"),Value.R,Value.G,Value.B,Value.A); }
    static FString LinearLiteral(const FLinearColor& Value)
    { return FString::Printf(TEXT("FLinearColor(float32(%.9g),float32(%.9g),float32(%.9g),float32(%.9g))"),double(Value.R),double(Value.G),double(Value.B),double(Value.A)); }
    void ByteChannelsAndDefaultAlphaUseIndependentNativeStorage()
    { ExpectRun(TEXT("int Run() { FColor Value(17,34,51); if(Value.R!=17 || Value.G!=34 || Value.B!=51 || Value.A!=255) return -1; Value.R=200; Value.G=150; Value.B=100; Value.A=50; return Value==FColor(200,150,100,50)?1:0; }")); }
    void LinearDefaultsAndCopiesPreserveFloat32ChannelsAndAlpha()
    { ExpectRun(TEXT("int Run() { FLinearColor Default; FLinearColor Value(0.25,0.5,0.75); const FLinearColor Snapshot=Value; Value.R=2.0; return Default==FLinearColor(0.0,0.0,0.0,1.0) && Snapshot==FLinearColor(0.25,0.5,0.75,1.0) && Value.R==2.0 && Value.G==0.5 && Value.B==0.75 && Value.A==1.0?1:0; }")); }
    void LinearArithmeticAndCompoundResultsKeepCopiesIndependent()
    { ExpectRun(TEXT("int Run() { FLinearColor Left(0.25,0.5,0.75,1.0); FLinearColor Right(0.5,0.25,0.25,0.5); FLinearColor Sum=Left+Right; Left+=Right; if(Left!=Sum) return -1; FLinearColor Snapshot=(Left*=0.5); Left-=Right; Left/=0.5; return Snapshot==FLinearColor(0.375,0.375,0.5,0.75) && Left==FLinearColor(-0.25,0.25,0.5,0.5)?1:0; }")); }
    void ArrayAndFunctionReturnsPreserveBothNativeValueWidths()
    { ExpectRun(TEXT("FColor ByteValue() { return FColor(17,34,51,68); } FLinearColor LinearValue() { return FLinearColor(0.25,0.5,0.75,1.0); } int Run() { TArray<FColor> Bytes; Bytes.Add(ByteValue()); FColor Copy=Bytes[0]; Copy.R=99; TArray<FLinearColor> Linear; Linear.Add(LinearValue()); FLinearColor Other=Linear[0]; Other.G=2.0; return Bytes.Contains(ByteValue()) && Bytes[0].R==17 && Copy.R==99 && Linear.Contains(LinearValue()) && Linear[0].G==0.5 && Other.G==2.0?1:0; }")); }
    void PackedViewMatchesNativeLayoutAndTypedChannelWrites()
    {
        const FColor Native(17,34,51,68),Changed(99,88,77,66);
        FString Source=TEXT("int Run() { FColor Value(17,34,51,68); FColor Packed(Value.DWColor); if(Value.DWColor!=uint32(__PACKED__) || Packed!=Value) return -1; Packed.DWColor=uint32(__CHANGED__); return Packed.R==99 && Packed.G==88 && Packed.B==77 && Packed.A==66 && Value==FColor(17,34,51,68)?1:0; }");
        Source.ReplaceInline(TEXT("__PACKED__"),*FString::Printf(TEXT("%u"),Native.DWColor()),ESearchCase::CaseSensitive);
        Source.ReplaceInline(TEXT("__CHANGED__"),*FString::Printf(TEXT("%u"),Changed.DWColor()),ESearchCase::CaseSensitive);
        ExpectRun(Source);
    }
    void SRGBConstructionAndRawConversionMatchNativeBaselines()
    {
        const FColor Native(128,64,32,200);
        const FLinearColor Raw=Native.ReinterpretAsLinear(),Gamma(Native);
        FString Source=TEXT("int Run() { FColor Byte(128,64,32,200); FLinearColor Raw=Byte.ReinterpretAsLinear(); FLinearColor Gamma(Byte); return Raw.Equals(__RAW__,0.000001f) && Gamma.Equals(__GAMMA__,0.000001f) && Raw.ToFColor(false)==__RAW_BYTES__ && Gamma.ToFColor(true)==__GAMMA_BYTES__?1:0; }");
        Source.ReplaceInline(TEXT("__RAW__"),*LinearLiteral(Raw),ESearchCase::CaseSensitive);
        Source.ReplaceInline(TEXT("__GAMMA__"),*LinearLiteral(Gamma),ESearchCase::CaseSensitive);
        Source.ReplaceInline(TEXT("__RAW_BYTES__"),*ColorLiteral(Raw.ToFColor(false)),ESearchCase::CaseSensitive);
        Source.ReplaceInline(TEXT("__GAMMA_BYTES__"),*ColorLiteral(Gamma.ToFColor(true)),ESearchCase::CaseSensitive);
        ExpectRun(Source);
    }
    void HexAndStringRoundTripsMatchNativeByteResults()
    {
        const FColor Native(17,34,51,68);
        const FString Text=Native.ToString(),Hex=Native.ToHex();
        FColor Parsed(91,92,93,94);
        const bool ParsedOk=Parsed.InitFromString(Text);
        FString Source=TEXT("int Run() { FColor Value(17,34,51,68); FColor Parsed(91,92,93,94); bool Valid=Parsed.InitFromString(\"__TEXT__\"); return Value.ToHex()==\"__HEX__\" && FColor::FromHex(\"__HEX__\")==Value && Valid==__VALID__ && Parsed==__PARSED__?1:0; }");
        Source.ReplaceInline(TEXT("__TEXT__"),*Text.ReplaceCharWithEscapedChar(),ESearchCase::CaseSensitive);
        Source.ReplaceInline(TEXT("__HEX__"),*Hex.ReplaceCharWithEscapedChar(),ESearchCase::CaseSensitive);
        Source.ReplaceInline(TEXT("__VALID__"),ParsedOk?TEXT("true"):TEXT("false"),ESearchCase::CaseSensitive);
        Source.ReplaceInline(TEXT("__PARSED__"),*ColorLiteral(Parsed),ESearchCase::CaseSensitive);
        ExpectRun(Source);
    }
    void ConstByteAndLinearChannelWritesRemainRejected()
    {
        for(const TCHAR* Source : {
            TEXT("int Run() { const FColor Value(1,2,3,4); Value.R=99; return 0; }"),
            TEXT("int Run() { const FLinearColor Value(0.25,0.5,0.75,1.0); Value.R=2.0; return 0; }")})
        {
            FRuntimeLiteralFixture Runtime(*TestRunner);
            FCompileObservation Observation;
            const bool Compiled=Runtime.Compile(FName(TEXT("ASNativeColorConst")),TEXT("ASNativeColorConst.as"),Source,Observation);
            ASSERT_THAT(IsFalse(Compiled));
            ASSERT_THAT(AreEqual(0,Observation.CompiledModuleCount));
            ASSERT_THAT(IsTrue(Observation.Diagnostics.ContainsByPredicate([](const FCompileDiagnosticObservation& Diagnostic)
            { return Diagnostic.bIsError && Diagnostic.Message.Contains(TEXT("assignment-requires-modifiable-lvalue"),ESearchCase::CaseSensitive); })));
        }
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeColorContracts.ByteChannelsAndDefaultAlphaUseIndependentNativeStorage", "[Bindings][NativeColorContracts]")
{
	FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 FixtureInstance;
	FixtureInstance.ByteChannelsAndDefaultAlphaUseIndependentNativeStorage();
}
TEST_CASE("AngelscriptBind.Bindings.NativeColorContracts.LinearDefaultsAndCopiesPreserveFloat32ChannelsAndAlpha", "[Bindings][NativeColorContracts]")
{
	FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 FixtureInstance;
	FixtureInstance.LinearDefaultsAndCopiesPreserveFloat32ChannelsAndAlpha();
}
TEST_CASE("AngelscriptBind.Bindings.NativeColorContracts.LinearArithmeticAndCompoundResultsKeepCopiesIndependent", "[Bindings][NativeColorContracts]")
{
	FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 FixtureInstance;
	FixtureInstance.LinearArithmeticAndCompoundResultsKeepCopiesIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.NativeColorContracts.ArrayAndFunctionReturnsPreserveBothNativeValueWidths", "[Bindings][NativeColorContracts]")
{
	FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 FixtureInstance;
	FixtureInstance.ArrayAndFunctionReturnsPreserveBothNativeValueWidths();
}
TEST_CASE("AngelscriptBind.Bindings.NativeColorContracts.PackedViewMatchesNativeLayoutAndTypedChannelWrites", "[Bindings][NativeColorContracts]")
{
	FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 FixtureInstance;
	FixtureInstance.PackedViewMatchesNativeLayoutAndTypedChannelWrites();
}
TEST_CASE("AngelscriptBind.Bindings.NativeColorContracts.SRGBConstructionAndRawConversionMatchNativeBaselines", "[Bindings][NativeColorContracts]")
{
	FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 FixtureInstance;
	FixtureInstance.SRGBConstructionAndRawConversionMatchNativeBaselines();
}
TEST_CASE("AngelscriptBind.Bindings.NativeColorContracts.HexAndStringRoundTripsMatchNativeByteResults", "[Bindings][NativeColorContracts]")
{
	FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 FixtureInstance;
	FixtureInstance.HexAndStringRoundTripsMatchNativeByteResults();
}
TEST_CASE("AngelscriptBind.Bindings.NativeColorContracts.ConstByteAndLinearChannelWritesRemainRejected", "[Bindings][NativeColorContracts]")
{
	FBindFixture_RuntimeNativeColorContractTests_NativeColorContracts_0 FixtureInstance;
	FixtureInstance.ConstByteAndLinearChannelWritesRemainRejected();
}

#endif
