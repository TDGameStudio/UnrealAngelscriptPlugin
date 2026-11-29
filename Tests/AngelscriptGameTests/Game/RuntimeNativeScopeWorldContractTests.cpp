#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "GameFramework/Actor.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeScopeWorldContractTests_NativeScopeWorldContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeScopeWorldContracts = FBindFixture_RuntimeNativeScopeWorldContractTests_NativeScopeWorldContracts_0;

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
    void CheckScope(const FString& Source,bool ExpectException=false)
    {
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
        AActor& Outer=Spawner.SpawnActor<AActor>();AActor& Other=Spawner.SpawnActor<AActor>();
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeScopeWorld"),Source);ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        asIScriptEngine& SDK=*Module.GetModule().GetEngine();FAngelscriptEngine* Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);ASSERT_THAT(IsNotNull(Owner));
        asIScriptFunction* Function=nullptr;for(asUINT Index=0;Index<Module.GetModule().GetFunctionCount();++Index){auto* Candidate=Module.GetModule().GetFunctionByIndex(Index);if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"Run")==0)Function=Candidate;}
        ASSERT_THAT(IsNotNull(Function));ASSERT_THAT(AreEqual(asUINT(2),Function->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_INT32),Function->GetReturnTypeId()));
        for(asUINT Index=0;Index<2;++Index){int32 Id=0;asDWORD Flags=0;ASSERT_THAT(IsTrue(Function->GetParam(Index,&Id,&Flags)>=0 && !(Flags&asTM_INOUTREF)));auto* Info=SDK.GetTypeInfoById(Id);ASSERT_THAT(IsNotNull(Info));ASSERT_THAT(IsTrue(FCStringAnsi::Strcmp(Info->GetName(),"UObject")==0));}
        UObject* BeforeAmbient=FAngelscriptEngine::GetAmbientWorldContext();UObject* BeforeOwner=Owner->GetCurrentWorldContextObject();
        {
            FAngelscriptEngineScope EngineScope(*Owner,&Outer);
            asIScriptContext* Context=SDK.CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};
            ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));
            ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(0,&Outer)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(1,&Other)));
            const int32 Status=Context->Execute();
            if(ExpectException){ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION),Status));ASSERT_THAT(IsTrue(Context->GetExceptionString()!=nullptr));}
            else {ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Status));ASSERT_THAT(AreEqual(1,int32(Context->GetReturnDWord())));}
            ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Unprepare()));
            ASSERT_THAT(IsTrue(Owner->GetCurrentWorldContextObject()==&Outer));ASSERT_THAT(IsTrue(FAngelscriptEngine::GetAmbientWorldContext()==&Outer));
            if(ExpectException)
            {
                asIScriptFunction* After=nullptr;
                for(asUINT Index=0;Index<Module.GetModule().GetFunctionCount();++Index){auto* Candidate=Module.GetModule().GetFunctionByIndex(Index);if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"After")==0)After=Candidate;}
                ASSERT_THAT(IsNotNull(After));ASSERT_THAT(AreEqual(asUINT(2),After->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_INT32),After->GetReturnTypeId()));
                ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(After)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(0,&Outer)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(1,&Other)));
                ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(1,int32(Context->GetReturnDWord())));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Unprepare()));
                ASSERT_THAT(IsTrue(Owner->GetCurrentWorldContextObject()==&Outer));ASSERT_THAT(IsTrue(FAngelscriptEngine::GetAmbientWorldContext()==&Outer));
            }
        }
        ASSERT_THAT(IsTrue(BeforeAmbient==FAngelscriptEngine::GetAmbientWorldContext()));ASSERT_THAT(IsTrue(BeforeOwner==Owner->GetCurrentWorldContextObject()));
    }
    void NullScopeClearsOnlyItsLifetimeAndRestoresTheActorContext()
    { CheckScope(TEXT("int Run(UObject Outer,UObject Other) { if(__WorldContext()!=Outer) return -1; { FAngelscriptGameThreadScopeWorldContext Scope(nullptr); if(__WorldContext()!=null || GetCurrentWorld()!=null) return -2; } return __WorldContext()==Outer && GetCurrentWorld()!=null?1:-3; }")); }
    void NestedNonNullScopesRestoreTheirImmediatePredecessor()
    { CheckScope(TEXT("int Run(UObject Outer,UObject Other) { { FAngelscriptGameThreadScopeWorldContext First(Other); if(__WorldContext()!=Other) return -1; { FAngelscriptGameThreadScopeWorldContext Empty(nullptr); if(__WorldContext()!=null) return -2; } if(__WorldContext()!=Other) return -3; { FAngelscriptGameThreadScopeWorldContext Back(Outer); if(__WorldContext()!=Outer) return -4; } if(__WorldContext()!=Other) return -5; } return __WorldContext()==Outer?1:-6; }")); }
    void EarlyReturnDestroysTheActiveNativeScope()
    { CheckScope(TEXT("int Inner() { FAngelscriptGameThreadScopeWorldContext Scope(nullptr); return __WorldContext()==null?7:-1; } int Run(UObject Outer,UObject Other) { int Result=Inner(); return Result==7 && __WorldContext()==Outer?1:0; }")); }
    void BreakAndContinueDestroyEachNativeScope()
    { CheckScope(TEXT("int Run(UObject Outer,UObject Other) { for(int Index=0;Index<3;++Index) { FAngelscriptGameThreadScopeWorldContext Scope(nullptr); if(__WorldContext()!=null) return -1; if(Index==0) continue; if(Index==1) break; } return __WorldContext()==Outer?1:0; }")); }
    void ExceptionUnprepareDestroysTheNativeScopeAndRestoresContext()
    { CheckScope(TEXT("int Zero() { return 0; } int Run(UObject Outer,UObject Other) { FAngelscriptGameThreadScopeWorldContext Scope(nullptr); return 1/Zero(); } int After(UObject Outer,UObject Other) { return __WorldContext()==Outer?1:0; }"),true); }
};

TEST_CASE("AngelscriptBind.Game.NativeScopeWorldContracts.NullScopeClearsOnlyItsLifetimeAndRestoresTheActorContext", "[Game][NativeScopeWorldContracts]")
{
	FBindFixture_RuntimeNativeScopeWorldContractTests_NativeScopeWorldContracts_0 FixtureInstance;
	FixtureInstance.NullScopeClearsOnlyItsLifetimeAndRestoresTheActorContext();
}
TEST_CASE("AngelscriptBind.Game.NativeScopeWorldContracts.NestedNonNullScopesRestoreTheirImmediatePredecessor", "[Game][NativeScopeWorldContracts]")
{
	FBindFixture_RuntimeNativeScopeWorldContractTests_NativeScopeWorldContracts_0 FixtureInstance;
	FixtureInstance.NestedNonNullScopesRestoreTheirImmediatePredecessor();
}
TEST_CASE("AngelscriptBind.Game.NativeScopeWorldContracts.EarlyReturnDestroysTheActiveNativeScope", "[Game][NativeScopeWorldContracts]")
{
	FBindFixture_RuntimeNativeScopeWorldContractTests_NativeScopeWorldContracts_0 FixtureInstance;
	FixtureInstance.EarlyReturnDestroysTheActiveNativeScope();
}
TEST_CASE("AngelscriptBind.Game.NativeScopeWorldContracts.BreakAndContinueDestroyEachNativeScope", "[Game][NativeScopeWorldContracts]")
{
	FBindFixture_RuntimeNativeScopeWorldContractTests_NativeScopeWorldContracts_0 FixtureInstance;
	FixtureInstance.BreakAndContinueDestroyEachNativeScope();
}
TEST_CASE("AngelscriptBind.Game.NativeScopeWorldContracts.ExceptionUnprepareDestroysTheNativeScopeAndRestoresContext", "[Game][NativeScopeWorldContracts]")
{
	FBindFixture_RuntimeNativeScopeWorldContractTests_NativeScopeWorldContracts_0 FixtureInstance;
	FixtureInstance.ExceptionUnprepareDestroysTheNativeScopeAndRestoresContext();
}

#endif
