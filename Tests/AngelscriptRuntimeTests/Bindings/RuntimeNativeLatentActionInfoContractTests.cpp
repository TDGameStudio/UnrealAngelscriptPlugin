#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Engine/LatentActionManager.h"
#include "Curves/CurveFloat.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeLatentActionInfoContractTests_NativeLatentActionInfoContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    void Invoke(const FString& Source,FLatentActionInfo& Value,UObject* Target)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeLatentActionInfoContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        auto& SDK=*Module.GetModule().GetEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);ASSERT_THAT(IsNotNull(Owner));
        asIScriptFunction* Function=nullptr;for(asUINT Index=0;Index<Module.GetModule().GetFunctionCount();++Index){auto* Candidate=Module.GetModule().GetFunctionByIndex(Index);if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"Run")==0){ASSERT_THAT(IsNull(Function));Function=Candidate;}}
        ASSERT_THAT(IsNotNull(Function));if(!Function || !Owner)return;
        ASSERT_THAT(AreEqual(asUINT(2),Function->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_INT32),Function->GetReturnTypeId()));
        int32 ValueType=0,ObjectType=0;asDWORD ValueFlags=0,ObjectFlags=0;
        ASSERT_THAT(IsTrue(Function->GetParam(0,&ValueType,&ValueFlags)>=0));ASSERT_THAT(IsTrue(Function->GetParam(1,&ObjectType,&ObjectFlags)>=0));
        auto* ValueInfo=SDK.GetTypeInfoById(ValueType);auto* ObjectInfo=SDK.GetTypeInfoById(ObjectType);ASSERT_THAT(IsNotNull(ValueInfo));ASSERT_THAT(IsNotNull(ObjectInfo));
        ASSERT_THAT(IsTrue(FCStringAnsi::Strcmp(ValueInfo->GetName(),"FLatentActionInfo")==0));ASSERT_THAT(IsTrue((ValueFlags&asTM_INOUTREF)==asTM_INOUTREF));
        ASSERT_THAT(IsTrue(FCStringAnsi::Strcmp(ObjectInfo->GetName(),"UObject")==0));ASSERT_THAT(IsTrue(!(ObjectFlags&asTM_INOUTREF)));
        FAngelscriptEngineScope Scope(*Owner,Target);asIScriptContext* Context=SDK.CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context)return;ON_SCOPE_EXIT{Context->Release();};
        ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgAddress(0,&Value)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(1,Target)));
        ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(1,int32(Context->GetReturnDWord())));
    }
public:
    void DefaultFieldsMatchTheCurrentNativeConstructor()
    {
        FLatentActionInfo Native;
        const FString Source=FString::Printf(TEXT("int Run(FLatentActionInfo& Info,UObject Target) { FLatentActionInfo Local; return Local.Linkage==%d && Local.UUID==%d && Local.ExecutionFunction==FName(\"%s\") && Local.CallbackTarget.Get()==nullptr && Info.Linkage==Local.Linkage && Info.UUID==Local.UUID?1:0; }"),Native.Linkage,Native.UUID,*Native.ExecutionFunction.ToString().ReplaceCharWithEscapedChar());
        Invoke(Source,Native,nullptr);ASSERT_THAT(AreEqual(INDEX_NONE,Native.Linkage));ASSERT_THAT(AreEqual(INDEX_NONE,Native.UUID));ASSERT_THAT(IsTrue(Native.ExecutionFunction.IsNone()));ASSERT_THAT(IsNull(Native.CallbackTarget.Get()));
    }
    void ExplicitConstructionPreservesNegativeIdsNameAndObjectIdentity()
    {
        TStrongObjectPtr<UCurveFloat> Target(NewObject<UCurveFloat>());FLatentActionInfo Value;
        Invoke(TEXT("int Run(FLatentActionInfo& Info,UObject Target) { Info=FLatentActionInfo(-17,2147483647,FName(\"Done_42\"),Target); return Info.Linkage==-17 && Info.UUID==2147483647 && Info.ExecutionFunction==FName(\"Done_42\") && Info.CallbackTarget.Get()==Target?1:0; }"),Value,Target.Get());
        ASSERT_THAT(AreEqual(-17,Value.Linkage));ASSERT_THAT(AreEqual(MAX_int32,Value.UUID));ASSERT_THAT(AreEqual(FName(TEXT("Done_42")),Value.ExecutionFunction));ASSERT_THAT(IsTrue(Value.CallbackTarget.Get()==Target.Get()));
    }
    void AllFourFieldWritesReachNativeStorage()
    {
        TStrongObjectPtr<UCurveFloat> Target(NewObject<UCurveFloat>());FLatentActionInfo Value;
        Invoke(TEXT("int Run(FLatentActionInfo& Info,UObject Target) { Info.Linkage=91; Info.UUID=-52; Info.ExecutionFunction=FName(\"Resume_9\"); Info.CallbackTarget=Target; return Info.Linkage==91 && Info.UUID==-52 && Info.ExecutionFunction==FName(\"Resume_9\") && Info.CallbackTarget.Get()==Target?1:0; }"),Value,Target.Get());
        ASSERT_THAT(AreEqual(91,Value.Linkage));ASSERT_THAT(AreEqual(-52,Value.UUID));ASSERT_THAT(AreEqual(FName(TEXT("Resume_9")),Value.ExecutionFunction));ASSERT_THAT(IsTrue(Value.CallbackTarget.Get()==Target.Get()));
    }
    void CopyAndArrayValuesKeepIndependentNativeFields()
    {
        TStrongObjectPtr<UCurveFloat> Target(NewObject<UCurveFloat>());FLatentActionInfo Value(7,11,TEXT("Original"),Target.Get());
        Invoke(TEXT("int Run(FLatentActionInfo& Info,UObject Target) { FLatentActionInfo Copy=Info; TArray<FLatentActionInfo> Values; Values.Add(Copy); Copy.Linkage=99; Copy.UUID=100; Copy.ExecutionFunction=FName(\"Copy\"); Copy.CallbackTarget=nullptr; Values[0].UUID=23; return Info.Linkage==7 && Info.UUID==11 && Info.ExecutionFunction==FName(\"Original\") && Info.CallbackTarget.Get()==Target && Values.Num()==1 && Values[0].Linkage==7 && Values[0].UUID==23 && Values[0].ExecutionFunction==FName(\"Original\") && Values[0].CallbackTarget.Get()==Target && Copy.Linkage==99 && Copy.UUID==100 && Copy.CallbackTarget.Get()==nullptr?1:0; }"),Value,Target.Get());
        ASSERT_THAT(AreEqual(7,Value.Linkage));ASSERT_THAT(AreEqual(11,Value.UUID));ASSERT_THAT(AreEqual(FName(TEXT("Original")),Value.ExecutionFunction));ASSERT_THAT(IsTrue(Value.CallbackTarget.Get()==Target.Get()));
    }
    void CallbackResetPreservesOtherNativeFieldsAndCopy()
    {
        TStrongObjectPtr<UCurveFloat> Target(NewObject<UCurveFloat>());FLatentActionInfo Value(13,31,TEXT("Keep"),Target.Get());
        Invoke(TEXT("int Run(FLatentActionInfo& Info,UObject Target) { FLatentActionInfo Copy=Info; Info.CallbackTarget=nullptr; return Info.Linkage==13 && Info.UUID==31 && Info.ExecutionFunction==FName(\"Keep\") && Info.CallbackTarget.Get()==nullptr && Copy.CallbackTarget.Get()==Target && Copy.Linkage==Info.Linkage && Copy.UUID==Info.UUID?1:0; }"),Value,Target.Get());
        ASSERT_THAT(AreEqual(13,Value.Linkage));ASSERT_THAT(AreEqual(31,Value.UUID));ASSERT_THAT(AreEqual(FName(TEXT("Keep")),Value.ExecutionFunction));ASSERT_THAT(IsNull(Value.CallbackTarget.Get()));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeLatentActionInfoContracts.DefaultFieldsMatchTheCurrentNativeConstructor", "[Bindings][NativeLatentActionInfoContracts]")
{
	FBindFixture_RuntimeNativeLatentActionInfoContractTests_NativeLatentActionInfoContracts_0 FixtureInstance;
	FixtureInstance.DefaultFieldsMatchTheCurrentNativeConstructor();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLatentActionInfoContracts.ExplicitConstructionPreservesNegativeIdsNameAndObjectIdentity", "[Bindings][NativeLatentActionInfoContracts]")
{
	FBindFixture_RuntimeNativeLatentActionInfoContractTests_NativeLatentActionInfoContracts_0 FixtureInstance;
	FixtureInstance.ExplicitConstructionPreservesNegativeIdsNameAndObjectIdentity();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLatentActionInfoContracts.AllFourFieldWritesReachNativeStorage", "[Bindings][NativeLatentActionInfoContracts]")
{
	FBindFixture_RuntimeNativeLatentActionInfoContractTests_NativeLatentActionInfoContracts_0 FixtureInstance;
	FixtureInstance.AllFourFieldWritesReachNativeStorage();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLatentActionInfoContracts.CopyAndArrayValuesKeepIndependentNativeFields", "[Bindings][NativeLatentActionInfoContracts]")
{
	FBindFixture_RuntimeNativeLatentActionInfoContractTests_NativeLatentActionInfoContracts_0 FixtureInstance;
	FixtureInstance.CopyAndArrayValuesKeepIndependentNativeFields();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLatentActionInfoContracts.CallbackResetPreservesOtherNativeFieldsAndCopy", "[Bindings][NativeLatentActionInfoContracts]")
{
	FBindFixture_RuntimeNativeLatentActionInfoContractTests_NativeLatentActionInfoContracts_0 FixtureInstance;
	FixtureInstance.CallbackResetPreservesOtherNativeFieldsAndCopy();
}

#endif
