#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "Core/AngelscriptEngine.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "HAL/PlatformTLS.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#if WITH_ANGELSCRIPT_TESTS
namespace BuilderParseEventControlsPrivate
{
static TSharedRef<FAngelscriptModuleDesc> MakeModule(const TCHAR* Name,const TCHAR* Source)
{
    auto Module=MakeShared<FAngelscriptModuleDesc>();Module->ModuleName=Name;auto& Section=Module->Code.AddDefaulted_GetRef();
    Section.RelativeFilename=Module->ModuleName+TEXT(".as");Section.AbsoluteFilename=FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/parse-event-control")/Section.RelativeFilename;
    Section.Code=Source;Section.CodeHash=int64(FCrc::StrCrc32(Source));Module->CodeHash=Section.CodeHash;return Module;
}
struct FBindFixture_RuntimeBuilderParseEventControls_BuilderParseEventControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ModulesEmitOneParseEachInDeterministicCallerOrder()
    {
        FString Diagnostic;auto Owner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);ASSERT_THAT(IsTrue(bool(Owner),*Diagnostic));if(!Owner)return;
        FAngelscriptEngineScope Scope(*Owner);const uint32 Caller=FPlatformTLS::GetCurrentThreadId();TArray<FAngelscriptCompilationEvent> Events;
        const auto Hook=FAngelscriptCompilationEvents::RegisterListener([&](const auto& Event){Events.Add(Event);});ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
        const auto Alpha=MakeModule(TEXT("ParseControlAlpha"),TEXT("int Alpha(){return 1;}"));const auto Beta=MakeModule(TEXT("ParseControlBeta"),TEXT("int Beta(){return 2;}"));
        TArray<TSharedRef<FAngelscriptModuleDesc>> Out;ASSERT_THAT(AreEqual(ECompileResult::FullyHandled,Owner->CompileModules(ECompileType::SoftReloadOnly,{Beta,Alpha},Out)));
        TArray<FAngelscriptCompilationEvent> Parses;for(const auto& Event:Events)if(Event.Type==EAngelscriptCompilationEventType::CompileModuleParse)Parses.Add(Event);
        ASSERT_THAT(AreEqual(2,Parses.Num()));if(Parses.Num()!=2)return;
        ASSERT_THAT(AreEqual(FString(TEXT("ParseControlAlpha")),Parses[0].ModuleNames[0]));ASSERT_THAT(AreEqual(FString(TEXT("ParseControlBeta")),Parses[1].ModuleNames[0]));
        for(const auto& Event:Parses){ASSERT_THAT(IsTrue(Event.bSucceeded&&!Event.bFailed&&Event.bOnGameThread));ASSERT_THAT(AreEqual(Caller,Event.ThreadId));ASSERT_THAT(AreEqual(1,Event.ModuleCount));ASSERT_THAT(AreEqual(1,Event.FileCount));ASSERT_THAT(AreEqual(0,Event.CompiledModuleCount));}
        ASSERT_THAT(IsTrue(Parses[0].CompilationRunId!=0&&Parses[0].CompilationRunId==Parses[1].CompilationRunId));
    }
    void FailedParseReportsFailureBeforeEndWithoutSuccessClaim()
    {
        FString Diagnostic;auto Owner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);ASSERT_THAT(IsTrue(bool(Owner),*Diagnostic));if(!Owner)return;
        FAngelscriptEngineScope Scope(*Owner);TArray<FAngelscriptCompilationEvent> Events;
        const auto Hook=FAngelscriptCompilationEvents::RegisterListener([&](const auto& Event){Events.Add(Event);});ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
        const auto Module=MakeModule(TEXT("ParseControlFailure"),TEXT("int Entry( { return 1; }"));TArray<TSharedRef<FAngelscriptModuleDesc>> Out;
        const auto Verbosity=Angelscript.GetVerbosity();UE_SET_LOG_VERBOSITY(Angelscript,Fatal);ON_SCOPE_EXIT{Angelscript.SetVerbosity(Verbosity);};
        ASSERT_THAT(AreEqual(ECompileResult::Error,Owner->CompileModules(ECompileType::SoftReloadOnly,{Module},Out)));
        const FAngelscriptCompilationEvent* Parse=nullptr;const FAngelscriptCompilationEvent* End=nullptr;
        for(const auto& Event:Events){if(Event.Type==EAngelscriptCompilationEventType::CompileModuleParse){ASSERT_THAT(IsNull(Parse));Parse=&Event;}if(Event.Type==EAngelscriptCompilationEventType::CompileEnd)End=&Event;}
        ASSERT_THAT(IsNotNull(Parse));ASSERT_THAT(IsNotNull(End));if(!Parse||!End)return;
        ASSERT_THAT(IsTrue(Parse->bFailed&&!Parse->bSucceeded));ASSERT_THAT(IsTrue(End->bFailed&&!End->bSucceeded));
        ASSERT_THAT(AreEqual(Parse->CompilationRunId,End->CompilationRunId));ASSERT_THAT(IsTrue(Parse<End));
        ASSERT_THAT(IsFalse(Owner->GetModuleByModuleName(TEXT("ParseControlFailure")).IsValid()));
    }
};

TEST_CASE("AngelscriptBind.Bindings.BuilderParseEventControls.ModulesEmitOneParseEachInDeterministicCallerOrder", "[Bindings][BuilderParseEventControls]")
{
	FBindFixture_RuntimeBuilderParseEventControls_BuilderParseEventControls_0 FixtureInstance;
	FixtureInstance.ModulesEmitOneParseEachInDeterministicCallerOrder();
}
TEST_CASE("AngelscriptBind.Bindings.BuilderParseEventControls.FailedParseReportsFailureBeforeEndWithoutSuccessClaim", "[Bindings][BuilderParseEventControls]")
{
	FBindFixture_RuntimeBuilderParseEventControls_BuilderParseEventControls_0 FixtureInstance;
	FixtureInstance.FailedParseReportsFailureBeforeEndWithoutSuccessClaim();
}

}
#endif
