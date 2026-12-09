#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Core/FCpuProfilerTraceScoped.h"
#include "Components/SceneComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "UObject/StrongObjectPtr.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeNativeProfileScopeContractTests_NativeProfileScopeContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;asIScriptModule* Module=nullptr;
        explicit FProgram(FAutomationTestBase& Test):Fixture(Test)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            const bool Ready=Fixture.Compile(TEXT("ASNativeProfileScopeContracts"),TEXT("ASNativeProfileScopeContracts.as"),TEXT(R"AS(
                int Normal(){FCpuProfilerTraceScoped Outer(FName("ASNativeProfileOuter"));{FCpuProfilerTraceScoped Inner(FName("ASNativeProfileInner"));}return 17;}
                int Early(){FCpuProfilerTraceScoped Scope(FName("ASNativeProfileEarly"));return 23;}
                int Loop(){int Sum=0;for(int Index=0;Index<4;++Index){FCpuProfilerTraceScoped Scope(FName("ASNativeProfileLoop"));Sum+=Index;if(Index<2)continue;break;}return Sum;}
                int Fail(int Divisor){FCpuProfilerTraceScoped Scope(FName("ASNativeProfileFail"));return 1/Divisor;}
                int Stats(UObject Object)
                {
                    FStatID Stat(FName("ASNativeStats"));FScopeCycleCounter Outer(Stat);
                    {FScopeCycleCounter Inner(Object);}
                    {FScopeCycleCounter Empty(nullptr);}
                    return 31;
                }
                int StatsFail(UObject Object,int Divisor){FStatID Stat(FName("ASNativeStatsFail"));FScopeCycleCounter Outer(Stat);FScopeCycleCounter Inner(Object);return 1/Divisor;}
            )AS"),Observation);
            if(!Test.TestTrue(TEXT("Profile/stat native contracts compile through actual disk Runtime"),Ready))return;
            Module=Fixture.CompiledOwner->GetScriptEngine()->GetModule("ASNativeProfileScopeContracts");Test.TestNotNull(TEXT("Profile/stat native module published"),Module);
        }
        FAngelscriptEngine* Owner(){return Module?FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine()):nullptr;}
        asIScriptFunction* Find(FAutomationTestBase& Test,const ANSICHAR* Name)
        {
            if(!Module)return nullptr;asIScriptFunction* Found=nullptr;
            for(asUINT Index=0;Index<Module->GetFunctionCount();++Index)
            {auto* Function=Module->GetFunctionByIndex(Index);if(!Function || Function->GetObjectType() || *Function->GetNamespace() || FCStringAnsi::Strcmp(Function->GetName(),Name)!=0)continue;if(!Test.TestNull(TEXT("Unique profile/stat global function"),Found))return nullptr;Found=Function;}
            Test.TestNotNull(UTF8_TO_TCHAR(Name),Found);return Found;
        }
    };
    struct FCall
    {
        FAutomationTestBase& Test;FProgram& Program;asIScriptContext* Context=nullptr;
        FCall(FAutomationTestBase& InTest,FProgram& InProgram):Test(InTest),Program(InProgram)
        {if(Program.Module){FAngelscriptEngineScope Scope(*Program.Owner());Context=Program.Module->GetEngine()->CreateContext();Test.TestNotNull(TEXT("Actual native scope VM context"),Context);}}
        ~FCall(){if(Context){FAngelscriptEngineScope Scope(*Program.Owner());Context->Release();}}
        bool Prepare(const ANSICHAR* Name)
        {if(!Context)return false;FAngelscriptEngineScope Scope(*Program.Owner());auto* Function=Program.Find(Test,Name);return Function && Test.TestEqual(TEXT("Prepare actual native scope function"),Context->Prepare(Function),int32(asSUCCESS));}
        bool Run(int32 Expected=asEXECUTION_FINISHED)
        {FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Execute actual native scope function"),Context->Execute(),Expected);}
        bool Unprepare(){FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Unprepare actual native scope values"),Context->Unprepare(),int32(asSUCCESS));}
    };
#if CPUPROFILERTRACE_ENABLED
    struct FTraceDepth
    {
        uint32 Depth=0;bool Open=false;
        FTraceDepth(){Resume();}
        void Resume(){FCpuProfilerTrace::OutputResumeEvent(0,Depth);Open=true;}
        uint32 Suspend(){FCpuProfilerTrace::OutputSuspendEvent();Open=false;return Depth;}
        ~FTraceDepth(){if(Open)Suspend();}
    };
#endif
public:
    void NativeScopeConstructorsAndDestructorsRetainLifecycleAndNoDiscardMetadata()
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;auto* SDK=Program.Module->GetEngine();
        for(const ANSICHAR* Name:{"FCpuProfilerTraceScoped","FStatID","FScopeCycleCounter"})
        {
            auto* Type=SDK->GetTypeInfoByName(Name);ASSERT_THAT(IsNotNull(Type));if(!Type)return;
            int32 Constructors=0,Destructors=0;
            for(asUINT Index=0;Index<Type->GetBehaviourCount();++Index)
            {
                asEBehaviours Behaviour;auto* Function=static_cast<asCScriptFunction*>(Type->GetBehaviourByIndex(Index,&Behaviour));if(!Function)continue;
                if(Behaviour==asBEHAVE_CONSTRUCT && Function->GetParamCount()==1)
                {
                    int32 TypeId=0;asDWORD Flags=0;if(Function->GetParam(0,&TypeId,&Flags)<0)continue;const auto* Parameter=SDK->GetTypeInfoById(TypeId);if(!Parameter)continue;
                    const bool Counter=FCStringAnsi::Strcmp(Name,"FScopeCycleCounter")==0;
                    const bool Expected=Counter?(FCStringAnsi::Strcmp(Parameter->GetName(),"FStatID")==0 || FCStringAnsi::Strcmp(Parameter->GetName(),"UObject")==0):FCStringAnsi::Strcmp(Parameter->GetName(),"FName")==0;
                    if(Expected){++Constructors;ASSERT_THAT(IsTrue(Function->traits.GetTrait(asTRAIT_NODISCARD)));}
                }
                if(Behaviour==asBEHAVE_DESTRUCT)++Destructors;
            }
            ASSERT_THAT(AreEqual(FCStringAnsi::Strcmp(Name,"FScopeCycleCounter")==0?2:1,Constructors));ASSERT_THAT(AreEqual(1,Destructors));
        }
    }
    void CpuNestedEarlyReturnAndLoopScopesMatchNativeBalancedTraceDepth()
    {
#if CPUPROFILERTRACE_ENABLED
        {FTraceDepth Native;{FCpuProfilerTraceScoped Scope(FName(TEXT("NativeScopeCalibration")));ASSERT_THAT(AreEqual(uint32(1),Native.Suspend()));Native.Resume();}ASSERT_THAT(AreEqual(uint32(0),Native.Suspend()));}
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        const ANSICHAR* Names[]={"Normal","Early","Loop"};const int32 Expected[]={17,23,3};
        for(int32 Index=0;Index<3;++Index)
        {
            if(!Call.Prepare(Names[Index]))return;FTraceDepth Depth;if(!Call.Run())return;
            ASSERT_THAT(AreEqual(Expected[Index],int32(Call.Context->GetReturnDWord())));ASSERT_THAT(AreEqual(uint32(0),Depth.Suspend()));ASSERT_THAT(IsTrue(Call.Unprepare()));
        }
#else
        TestRunner->AddInfo(TEXT("Native CPU trace instrumentation is compiled out;no trace-depth acceptance claimed"));
#endif
    }
    void CpuExceptionCleansNativeScopeBeforeReturningAndContextCanRetry()
    {
#if CPUPROFILERTRACE_ENABLED
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        if(!Call.Prepare("Fail") || !TestRunner->TestEqual(TEXT("Actual native-scope zero divisor"),Call.Context->SetArgDWord(0,0),int32(asSUCCESS)))return;
        FTraceDepth Depth;if(!Call.Run(asEXECUTION_EXCEPTION))return;
        ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Call.Context->GetExceptionString())).Contains(TEXT("zero"),ESearchCase::IgnoreCase)));
        ASSERT_THAT(AreEqual(uint32(0),Depth.Suspend()));Depth.Resume();ASSERT_THAT(IsTrue(Call.Unprepare()));ASSERT_THAT(AreEqual(uint32(0),Depth.Suspend()));
        if(!Call.Prepare("Early"))return;FTraceDepth Retry;if(!Call.Run())return;ASSERT_THAT(AreEqual(23,int32(Call.Context->GetReturnDWord())));ASSERT_THAT(AreEqual(uint32(0),Retry.Suspend()));
#else
        TestRunner->AddInfo(TEXT("Native CPU trace instrumentation is compiled out;no trace-depth acceptance claimed"));
#endif
    }
    void StatsObjectNullAndNestedConstructorsExecuteAndExceptionContextCanRetry()
    {
        TStrongObjectPtr<UObject> Object(NewObject<USceneComponent>(GetTransientPackage()));FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        for(UObject* Target:{Object.Get(),static_cast<UObject*>(nullptr)})
        {
            if(!Call.Prepare("Stats") || !TestRunner->TestEqual(TEXT("Actual stat object or nullptr argument"),Call.Context->SetArgObject(0,Target),int32(asSUCCESS)) || !Call.Run())return;
            ASSERT_THAT(AreEqual(31,int32(Call.Context->GetReturnDWord())));ASSERT_THAT(IsTrue(Call.Unprepare()));
        }
        if(!Call.Prepare("StatsFail") || !TestRunner->TestEqual(TEXT("Actual stat exception object"),Call.Context->SetArgObject(0,Object.Get()),int32(asSUCCESS)) || !TestRunner->TestEqual(TEXT("Actual stat zero divisor"),Call.Context->SetArgDWord(1,0),int32(asSUCCESS)) || !Call.Run(asEXECUTION_EXCEPTION))return;
        ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Call.Context->GetExceptionString())).Contains(TEXT("zero"),ESearchCase::IgnoreCase)));ASSERT_THAT(IsTrue(Call.Unprepare()));
        if(!Call.Prepare("Stats") || !TestRunner->TestEqual(TEXT("Retry native stat object"),Call.Context->SetArgObject(0,Object.Get()),int32(asSUCCESS)) || !Call.Run())return;ASSERT_THAT(AreEqual(31,int32(Call.Context->GetReturnDWord())));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeProfileScopeContracts.NativeScopeConstructorsAndDestructorsRetainLifecycleAndNoDiscardMetadata", "[Bindings][NativeProfileScopeContracts]")
{
	FBindFixture_RuntimeNativeProfileScopeContractTests_NativeProfileScopeContracts_0 FixtureInstance;
	FixtureInstance.NativeScopeConstructorsAndDestructorsRetainLifecycleAndNoDiscardMetadata();
}
TEST_CASE("AngelscriptBind.Bindings.NativeProfileScopeContracts.CpuNestedEarlyReturnAndLoopScopesMatchNativeBalancedTraceDepth", "[Bindings][NativeProfileScopeContracts]")
{
	FBindFixture_RuntimeNativeProfileScopeContractTests_NativeProfileScopeContracts_0 FixtureInstance;
	FixtureInstance.CpuNestedEarlyReturnAndLoopScopesMatchNativeBalancedTraceDepth();
}
TEST_CASE("AngelscriptBind.Bindings.NativeProfileScopeContracts.CpuExceptionCleansNativeScopeBeforeReturningAndContextCanRetry", "[Bindings][NativeProfileScopeContracts]")
{
	FBindFixture_RuntimeNativeProfileScopeContractTests_NativeProfileScopeContracts_0 FixtureInstance;
	FixtureInstance.CpuExceptionCleansNativeScopeBeforeReturningAndContextCanRetry();
}
TEST_CASE("AngelscriptBind.Bindings.NativeProfileScopeContracts.StatsObjectNullAndNestedConstructorsExecuteAndExceptionContextCanRetry", "[Bindings][NativeProfileScopeContracts]")
{
	FBindFixture_RuntimeNativeProfileScopeContractTests_NativeProfileScopeContracts_0 FixtureInstance;
	FixtureInstance.StatsObjectNullAndNestedConstructorsExecuteAndExceptionContextCanRetry();
}

#endif
