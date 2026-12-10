#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Compilation/AngelscriptCompilationContext.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "HAL/PlatformTLS.h"
#include "Misc/Crc.h"
#if WITH_ANGELSCRIPT_TESTS
namespace CompilerEventParseFailureCoveragePrivate
{
using FAngelscriptCompileTraceDiagnosticSummary=FAngelscriptEngine::FDiagnostic;
struct FAngelscriptCompileTraceSummary
{
    bool bUsedPreprocessor=false,bCompileSucceeded=false;ECompileType CompileType=ECompileType::Initial;ECompileResult CompileResult=ECompileResult::Error;
    int32 ModuleDescCount=0,CompiledModuleCount=0;TArray<FString> ModuleNames;TArray<FAngelscriptCompileTraceDiagnosticSummary> Diagnostics;
};
static bool CompileModuleWithSummary(FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors=false)
{
    Summary={};Summary.CompileType=Type;if(!Engine)return false;
    if(Type!=ECompileType::SoftReloadOnly||UsePreprocessor)return false;
    Engine->ResetDiagnostics();auto Module=MakeShared<FAngelscriptModuleDesc>();Module->ModuleName=ModuleName.ToString();
    auto& Section=Module->Code.AddDefaulted_GetRef();Section.RelativeFilename=FPaths::Combine(TEXT("Automation"),Filename);
    Section.AbsoluteFilename=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("AgentTemp/ue-integration/native-function-defaults"),Filename);
    Section.Code=Source;Section.CodeHash=static_cast<int64>(FCrc::StrCrc32(*Source));Module->CodeHash=Section.CodeHash;
    int32 TargetPreprocessCalls=0;
    const auto Hook=FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
    {if(Event.Type!=EAngelscriptCompilationEventType::PreprocessPostProcessCode)return;for(const auto& File:Event.PreprocessorSummary.Files)if(File.ModuleName==ModuleName.ToString())++TargetPreprocessCalls;});
    ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
    auto* SDK=Engine->GetScriptEngine();
    const auto Previous=SDK->GetEngineProperty(asEP_AUTOMATIC_IMPORTS);SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,0);
    ON_SCOPE_EXIT{SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,Previous);};
    TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
    TArray<TSharedRef<FAngelscriptModuleDesc>> Inputs={Module};Summary.ModuleDescCount=Inputs.Num();for(const auto& Input:Inputs)Summary.ModuleNames.Add(Input->ModuleName);
    const auto Verbosity=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Verbosity);};
    Summary.CompileResult=Engine->CompileModules(Type,Inputs,Compiled);Summary.CompiledModuleCount=Compiled.Num();
    Summary.bUsedPreprocessor=TargetPreprocessCalls>0;
    Summary.bCompileSucceeded=Summary.CompileResult==ECompileResult::FullyHandled||Summary.CompileResult==ECompileResult::PartiallyHandled;
    for(const auto& Pair:Engine->Diagnostics)Summary.Diagnostics.Append(Pair.Value.Diagnostics);
    return Summary.bCompileSucceeded;
}
struct FBindFixture_RuntimeCompilerEventParseFailureCoverageTests_CompilerEventParseFailureCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
	static const FAngelscriptCompilationEvent* FindFirstEvent(
		const TArray<FAngelscriptCompilationEvent>& Events,
		EAngelscriptCompilationEventType EventType)
	{
		return Events.FindByPredicate(
			[EventType](const FAngelscriptCompilationEvent& Event)
			{
				return Event.Type == EventType;
			});
	}

	static const FAngelscriptCompilationEvent* FindFirstEventForModule(
		const TArray<FAngelscriptCompilationEvent>& Events,
		EAngelscriptCompilationEventType EventType,
		const FString& ModuleName)
	{
		return Events.FindByPredicate(
			[EventType, &ModuleName](const FAngelscriptCompilationEvent& Event)
			{
				return Event.Type == EventType && Event.ModuleNames.Contains(ModuleName);
			});
	}

	static int32 FindFirstPhaseIndex(
		const TArray<FAngelscriptCompilationEvent>& Events,
		FName Phase)
	{
		for (int32 Index = 0; Index < Events.Num(); ++Index)
		{
			if (Events[Index].Phase == Phase)
			{
				return Index;
			}
		}

		return INDEX_NONE;
	}

	static bool SummaryHasDiagnosticMessage(
		const FAngelscriptCompileTraceSummary& Summary,
		const FString& Message)
	{
		return Summary.Diagnostics.ContainsByPredicate(
			[&Message](const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic)
			{
				return Diagnostic.Message == Message;
			});
	}

	void ExpectEndEventMatchesSummary(
		const FAngelscriptCompilationEvent& EndEvent,
		const FAngelscriptCompileTraceSummary& Summary,
		const FName ModuleName,
		const TCHAR* Context)
	{
		ASSERT_THAT(AreEqual(
			Summary.CompileType,
			EndEvent.CompileType,
			FString::Printf(TEXT("%s should carry the summary compile type"), Context)));
		ASSERT_THAT(AreEqual(
			Summary.CompileResult,
			EndEvent.CompileResult,
			FString::Printf(TEXT("%s should carry the summary compile result"), Context)));
		ASSERT_THAT(AreEqual(
			Summary.CompiledModuleCount,
			EndEvent.CompiledModuleCount,
			FString::Printf(TEXT("%s should carry the summary compiled module count"), Context)));
		ASSERT_THAT(AreEqual(
			Summary.Diagnostics.Num(),
			EndEvent.DiagnosticCount,
			FString::Printf(TEXT("%s should carry the summary diagnostic count"), Context)));
		ASSERT_THAT(AreEqual(
			Summary.bCompileSucceeded,
			EndEvent.bSucceeded,
			FString::Printf(TEXT("%s should mirror summary compile success"), Context)));
		ASSERT_THAT(AreEqual(
			!Summary.bCompileSucceeded,
			EndEvent.bFailed,
			FString::Printf(TEXT("%s should mirror summary compile failure"), Context)));
		ASSERT_THAT(IsTrue(
			EndEvent.ModuleNames.Contains(ModuleName.ToString()),
			FString::Printf(TEXT("%s should carry the compiled module name"), Context)));
		ASSERT_THAT(AreEqual(
			Summary.Diagnostics.Num(),
			EndEvent.Messages.Num(),
			FString::Printf(TEXT("%s should carry one message per summary diagnostic"), Context)));

		for (const FString& Message : EndEvent.Messages)
		{
			ASSERT_THAT(IsTrue(
				SummaryHasDiagnosticMessage(Summary, Message),
				FString::Printf(TEXT("%s diagnostic message should match summary: %s"), Context, *Message)));
		}
	}

public:
	void FailedCompileEmitsPairedEndEvent()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope EngineScope(Engine);

		const FName ModuleName(TEXT("CompilationEventsFailure"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		TArray<FAngelscriptCompilationEvent> Events;
		const FDelegateHandle ListenerHandle = FAngelscriptCompilationEvents::RegisterListener(
			[&Events](const FAngelscriptCompilationEvent& Event)
			{
				Events.Add(Event);
			});
		ON_SCOPE_EXIT
		{
			FAngelscriptCompilationEvents::UnregisterListener(ListenerHandle);
		};

		const FString BrokenScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int Entry()
			{
				return ;
			}
			)AS"));

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			TEXT("CompilationEventsFailure.as"),
			BrokenScriptSource,
			false,
			Summary,
			true);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Invalid script should not compile")));
		ASSERT_THAT(IsFalse(Summary.bCompileSucceeded, TEXT("Invalid script summary should report compile failure")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("Invalid script should report error result")));
		ASSERT_THAT(AreEqual(ECompileType::SoftReloadOnly, Summary.CompileType, TEXT("Invalid script summary should preserve requested compile type")));
		ASSERT_THAT(AreEqual(1, Summary.ModuleDescCount, TEXT("Invalid script summary should describe one attempted module")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("Invalid script summary should report the attempted module in its compiled module summary")));
		ASSERT_THAT(IsTrue(Summary.Diagnostics.Num() > 0, TEXT("Invalid script summary should collect diagnostics")));

		const int32 BeginIndex = FindFirstPhaseIndex(Events, TEXT("Compile.Begin"));
		const int32 EndIndex = FindFirstPhaseIndex(Events, TEXT("Compile.End"));
		ASSERT_THAT(IsTrue(BeginIndex != INDEX_NONE, TEXT("Failed compile should emit begin")));
		ASSERT_THAT(IsTrue(EndIndex != INDEX_NONE, TEXT("Failed compile should emit end")));
		ASSERT_THAT(IsTrue(EndIndex > BeginIndex, TEXT("Failed compile should emit end after begin")));

		const FAngelscriptCompilationEvent* EndEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileEnd);
		ASSERT_THAT(IsNotNull(EndEvent, TEXT("Failed compile should include Compile.End payload")));
		if (EndEvent == nullptr)
		{
			return;
		}

		ExpectEndEventMatchesSummary(*EndEvent, Summary, ModuleName, TEXT("Failed Compile.End"));
		ASSERT_THAT(IsTrue(EndEvent->Messages.Num() > 0, TEXT("Failed end event should carry diagnostic messages")));
	}

	void ParseEventsAreBroadcastFromMainThreadInDeterministicOrder()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope EngineScope(Engine);

		const FName ModuleName(TEXT("CompilationEventsParseMainThread"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		const uint32 MainThreadId = FPlatformTLS::GetCurrentThreadId();
		TArray<FAngelscriptCompilationEvent> Events;
		const FDelegateHandle ListenerHandle = FAngelscriptCompilationEvents::RegisterListener(
			[&Events](const FAngelscriptCompilationEvent& Event)
			{
				if (Event.Type == EAngelscriptCompilationEventType::CompileModuleParse
					|| Event.Type == EAngelscriptCompilationEventType::CompileEnd)
				{
					Events.Add(Event);
				}
			});
		ON_SCOPE_EXIT
		{
			FAngelscriptCompilationEvents::UnregisterListener(ListenerHandle);
		};

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int Entry()
			{
				return 19;
			}
			)AS"));

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			TEXT("CompilationEventsParseMainThread.as"),
			ScriptSource,
			false,
			Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Parse event compile should compile")));
		ASSERT_THAT(IsTrue(Summary.bCompileSucceeded, TEXT("Parse event compile should mark summary success")));
		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, Summary.CompileResult, TEXT("Parse event compile should finish fully handled")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("Parse event compile should produce one compiled module")));

		const FAngelscriptCompilationEvent* ParseEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileModuleParse);
		ASSERT_THAT(IsNotNull(ParseEvent, TEXT("One module should emit one parse event")));
		if (ParseEvent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(MainThreadId, ParseEvent->ThreadId, TEXT("Parse event should be emitted on the compile caller thread")));
		ASSERT_THAT(IsTrue(ParseEvent->bOnGameThread, TEXT("Parse event should be emitted on the game thread")));
		ASSERT_THAT(AreEqual(ECompileType::SoftReloadOnly, ParseEvent->CompileType, TEXT("Parse event should carry the requested compile type")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, ParseEvent->CompileResult, TEXT("Parse event should not report a final compile result")));
		ASSERT_THAT(IsTrue(ParseEvent->bSucceeded, TEXT("Parse event should report stage success")));
		ASSERT_THAT(IsFalse(ParseEvent->bFailed, TEXT("Parse event should not report stage failure")));
		ASSERT_THAT(AreEqual(1, ParseEvent->ModuleCount, TEXT("Parse event should carry one parsed module")));
		ASSERT_THAT(AreEqual(0, ParseEvent->CompiledModuleCount, TEXT("Parse event should not report final compiled module count")));
		ASSERT_THAT(IsTrue(ParseEvent->ModuleNames.Contains(ModuleName.ToString()), TEXT("Parse event should carry module name")));

		const FAngelscriptCompilationEvent* EndEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileEnd);
		ASSERT_THAT(IsNotNull(EndEvent, TEXT("Parse event compile should still emit a final result event")));
		if (EndEvent == nullptr)
		{
			return;
		}

		ExpectEndEventMatchesSummary(*EndEvent, Summary, ModuleName, TEXT("Parse event Compile.End"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.CompilerEventParseFailureCoverage.FailedCompileEmitsPairedEndEvent", "[Bindings][CompilerEventParseFailureCoverage]")
{
	FBindFixture_RuntimeCompilerEventParseFailureCoverageTests_CompilerEventParseFailureCoverage_0 FixtureInstance;
	FixtureInstance.FailedCompileEmitsPairedEndEvent();
}
TEST_CASE("AngelscriptBind.Bindings.CompilerEventParseFailureCoverage.ParseEventsAreBroadcastFromMainThreadInDeterministicOrder", "[Bindings][CompilerEventParseFailureCoverage]")
{
	FBindFixture_RuntimeCompilerEventParseFailureCoverageTests_CompilerEventParseFailureCoverage_0 FixtureInstance;
	FixtureInstance.ParseEventsAreBroadcastFromMainThreadInDeterministicOrder();
}

}
#endif
