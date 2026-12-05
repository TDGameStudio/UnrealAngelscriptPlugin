#include "CQTest.h"
#include "RuntimeCompilerNamespaceExecutionUtils.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompiledLocalMetadataControlsPrivate
{
using namespace CompilerNamespaceExecutionUtils;
struct FLocalVisibilityObservation { int32 Inside=0,Outside=0,OutsideUpdated=0;bool ValuesMatch=true; };
static thread_local FLocalVisibilityObservation* LocalVisibilityObservation=nullptr;
static void ObserveLocalVisibility(asCContext* Context)
{
    if(!LocalVisibilityObservation||Context->GetVarCount(0)!=2||!Context->IsVarInScope(0,0))return;
    auto* Outer=static_cast<int32*>(Context->GetAddressOfVar(0,0));
    if(Context->IsVarInScope(1,0))
    {
        auto* Inner=static_cast<int32*>(Context->GetAddressOfVar(1,0));++LocalVisibilityObservation->Inside;
        LocalVisibilityObservation->ValuesMatch&=Outer&&Inner&&(*Outer==40||*Outer==42)&&*Inner==2;
    }
    else
    {
        ++LocalVisibilityObservation->Outside;
        if(Outer&&*Outer==42){++LocalVisibilityObservation->OutsideUpdated;}
        LocalVisibilityObservation->ValuesMatch&=Outer&&(*Outer==40||*Outer==42);
    }
}
static asCScriptFunction* FindEntry(FAngelscriptEngine& Owner,FName Name)
{
    const auto Module=Owner.GetModuleByModuleName(Name.ToString());if(!Module.IsValid()||!Module->ScriptModule)return nullptr;
    for(asUINT Index=0;Index<Module->ScriptModule->GetFunctionCount();++Index)
    {
        auto* Function=Module->ScriptModule->GetFunctionByIndex(Index);
        if(Function&&!FCStringAnsi::Strcmp(Function->GetName(),"Entry")&&Function->GetParamCount()==0&&!Function->GetObjectType())return static_cast<asCScriptFunction*>(Function);
    }
    return nullptr;
}
TEST_CLASS_WITH_FLAGS(CompiledLocalMetadataControls,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NamesTypesAndNestedScopesComeFromCompiledLocals)
    {
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* Owner=Runtime.Start();ASSERT_THAT(IsNotNull(Owner));if(!Owner)return;
        FAngelscriptEngineScope Scope(*Owner);FAngelscriptCompileTraceSummary Summary;
        const FName Name(TEXT("CompiledLocalMetadataTypes"));
        const FString Source=TEXT("int Entry(){int Outer=40;{float64 Wide=2.0;int Inner=int(Wide);Outer+=Inner;}return Outer;}");
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Runtime,ECompileType::FullReload,Name,TEXT("CompiledLocalMetadataTypes.as"),Source,true,Summary)));
        auto* Function=FindEntry(*Owner,Name);ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        ASSERT_THAT(AreEqual(asUINT(3),Function->GetVarCount()));
        const char* Expected[]={"Outer","Wide","Inner"};const int Types[]={asTYPEID_INT32,asTYPEID_DOUBLE,asTYPEID_INT32};
        for(asUINT Index=0;Index<3;++Index)
        {
            const char* Actual=nullptr;int Type=0;
            ASSERT_THAT(AreEqual(asSUCCESS,Function->GetVar(Index,&Actual,&Type)));
            ASSERT_THAT(IsNotNull(Actual));if(!Actual)return;
            ASSERT_THAT(AreEqual(FString(UTF8_TO_TCHAR(Expected[Index])),FString(UTF8_TO_TCHAR(Actual))));
            ASSERT_THAT(AreEqual(Types[Index],Type));
        }
        const auto& Vars=Function->scriptData->variables;
        ASSERT_THAT(IsTrue(Vars[0]->stackOffset>0&&Vars[1]->stackOffset>0&&Vars[2]->stackOffset>0));
        ASSERT_THAT(IsTrue(Vars[0]->stackOffset!=Vars[1]->stackOffset&&Vars[1]->stackOffset!=Vars[2]->stackOffset));
        ASSERT_THAT(IsTrue(Vars[0]->declaredAtProgramPos<Vars[1]->declaredAtProgramPos&&Vars[1]->declaredAtProgramPos<Vars[2]->declaredAtProgramPos));
        ASSERT_THAT(IsTrue(Vars[1]->scopeEndProgramPos==Vars[2]->scopeEndProgramPos&&Vars[1]->scopeEndProgramPos<Vars[0]->scopeEndProgramPos));
        int32 Value=0;ASSERT_THAT(IsTrue(CompilerSurfaceContractUtils::ExecuteIntFunction(&Runtime,FString(),Name,TEXT("int Entry()"),Value)));ASSERT_THAT(AreEqual(42,Value));
    }
    TEST_METHOD(RecompileReplacesLocalMetadataAndKeepsNewStorage)
    {
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* Owner=Runtime.Start();ASSERT_THAT(IsNotNull(Owner));if(!Owner)return;
        FAngelscriptEngineScope Scope(*Owner);FAngelscriptCompileTraceSummary Summary;const FName Name(TEXT("CompiledLocalMetadataReload"));
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Runtime,ECompileType::FullReload,Name,TEXT("CompiledLocalMetadataReload.as"),TEXT("int Entry(){int Before=7;return Before;}"),true,Summary)));
        auto* First=FindEntry(*Owner,Name);ASSERT_THAT(IsNotNull(First));if(!First)return;ASSERT_THAT(AreEqual(asUINT(1),First->GetVarCount()));
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Runtime,ECompileType::FullReload,Name,TEXT("CompiledLocalMetadataReload.as"),TEXT("int Entry(){int After=40;int Delta=2;return After+Delta;}"),true,Summary)));
        auto* Next=FindEntry(*Owner,Name);ASSERT_THAT(IsNotNull(Next));if(!Next)return;ASSERT_THAT(AreEqual(asUINT(2),Next->GetVarCount()));
        const char* Local=nullptr;ASSERT_THAT(AreEqual(asSUCCESS,Next->GetVar(0,&Local)));ASSERT_THAT(IsNotNull(Local));if(!Local)return;
        ASSERT_THAT(AreEqual(FString(TEXT("After")),FString(UTF8_TO_TCHAR(Local))));
        int32 Value=0;ASSERT_THAT(IsTrue(CompilerSurfaceContractUtils::ExecuteIntFunction(&Runtime,FString(),Name,TEXT("int Entry()"),Value)));ASSERT_THAT(AreEqual(42,Value));
    }
    TEST_METHOD(LiveContextReadsValuesAndHidesExitedInnerScope)
    {
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* Owner=Runtime.Start();ASSERT_THAT(IsNotNull(Owner));if(!Owner)return;
        FAngelscriptEngineScope Scope(*Owner);FAngelscriptCompileTraceSummary Summary;const FName Name(TEXT("CompiledLocalVisibility"));
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Runtime,ECompileType::FullReload,Name,TEXT("CompiledLocalVisibility.as"),TEXT("int Entry(){int Outer=40;{int Inner=2;if(Inner==2){Outer+=Inner;}}if(Outer==42){Outer+=0;}return Outer;}"),true,Summary)));
        auto* Function=FindEntry(*Owner,Name);ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        auto* Context=static_cast<asCContext*>(Owner->GetScriptEngine()->CreateContext());ASSERT_THAT(IsNotNull(Context));if(!Context)return;
        ON_SCOPE_EXIT{Context->Release();};FLocalVisibilityObservation Observation;
        TGuardValue<FLocalVisibilityObservation*> ObservationScope(LocalVisibilityObservation,&Observation);
        ASSERT_THAT(AreEqual(asSUCCESS,Context->SetLineCallback(&ObserveLocalVisibility)));
        ASSERT_THAT(AreEqual(asSUCCESS,Context->Prepare(Function)));
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Context->Execute()));
        ASSERT_THAT(AreEqual(42,int32(Context->GetReturnDWord())));
        ASSERT_THAT(IsTrue(Observation.Inside>0&&Observation.Outside>0&&Observation.OutsideUpdated>0&&Observation.ValuesMatch));
    }
};
}
#endif
