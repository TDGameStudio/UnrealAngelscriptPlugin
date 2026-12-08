#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Compilation/AngelscriptCompilationContext.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Misc/Crc.h"
#if WITH_ANGELSCRIPT_TESTS
namespace CompilerEventObservationCoveragePrivate
{
using FAngelscriptCompileTraceDiagnosticSummary=FAngelscriptEngine::FDiagnostic;
struct FAngelscriptCompileTraceSummary
{
    bool bUsedPreprocessor=false,bCompileSucceeded=false;ECompileType CompileType=ECompileType::Initial;ECompileResult CompileResult=ECompileResult::Error;
    int32 ModuleDescCount=0,CompiledModuleCount=0;TArray<FString> ModuleNames;TArray<FAngelscriptCompileTraceDiagnosticSummary> Diagnostics;
};
static bool CompileModuleWithSummary(FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary)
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
    Summary.CompileResult=Engine->CompileModules(Type,Inputs,Compiled);Summary.CompiledModuleCount=Compiled.Num();
    Summary.bUsedPreprocessor=TargetPreprocessCalls>0;
    Summary.bCompileSucceeded=Summary.CompileResult==ECompileResult::FullyHandled||Summary.CompileResult==ECompileResult::PartiallyHandled;
    for(const auto& Pair:Engine->Diagnostics)Summary.Diagnostics.Append(Pair.Value.Diagnostics);
    return Summary.bCompileSucceeded;
}
struct FBindFixture_RuntimeCompilerEventObservationCoverageTests_CompilerEventObservationCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void NoListenerCompileIsSilentAndPreservesResult()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope EngineScope(Engine);

		const FName ModuleName(TEXT("CompilationEventsNoListener"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		ASSERT_THAT(IsFalse(
			FAngelscriptCompilationEvents::HasListeners(),
			TEXT("Compilation events should start with no listeners")));

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int Entry()
			{
				return 7;
			}
			)AS"));

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			TEXT("CompilationEventsNoListener.as"),
			ScriptSource,
			false,
			Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("No-listener compile should still compile")));
		ASSERT_THAT(IsTrue(Summary.bCompileSucceeded, TEXT("No-listener compile should mark the summary as successful")));
		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, Summary.CompileResult, TEXT("No-listener compile should keep the compile result")));
		ASSERT_THAT(AreEqual(ECompileType::SoftReloadOnly, Summary.CompileType, TEXT("No-listener compile should preserve requested compile type")));
		ASSERT_THAT(AreEqual(1, Summary.ModuleDescCount, TEXT("No-listener compile should describe one input module")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("No-listener compile should produce one compiled module")));
		ASSERT_THAT(IsTrue(Summary.ModuleNames.Contains(ModuleName.ToString()), TEXT("No-listener compile summary should carry module name")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("No-listener compile should keep diagnostics empty")));
		ASSERT_THAT(IsFalse(
			FAngelscriptCompilationEvents::HasListeners(),
			TEXT("No-listener compile should not leave structured listeners registered")));
	}

	void RegisteredListenerReceivesValueStyleCompileEvents()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope EngineScope(Engine);

		const FName ModuleName(TEXT("CompilationEventsListener"));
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

		ASSERT_THAT(IsTrue(
			FAngelscriptCompilationEvents::HasListeners(),
			TEXT("Compilation events should report a registered listener")));

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int Entry()
			{
				return 11;
			}
			)AS"));

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			TEXT("CompilationEventsListener.as"),
			ScriptSource,
			false,
			Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Listener compile should compile")));
		ASSERT_THAT(IsTrue(Events.Num() >= 2, TEXT("Listener should receive compilation events")));

		const FAngelscriptCompilationEvent* BeginEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileBegin);
		ASSERT_THAT(IsNotNull(BeginEvent, TEXT("Listener should receive Compile.Begin")));
		if (BeginEvent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FName(TEXT("Compile.Begin")), BeginEvent->Phase, TEXT("Compile.Begin phase name should be stable")));
		ASSERT_THAT(AreEqual(ECompileType::SoftReloadOnly, BeginEvent->CompileType, TEXT("Compile.Begin should carry compile type")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, BeginEvent->CompileResult, TEXT("Compile.Begin should not report a final compile result")));
		ASSERT_THAT(IsFalse(BeginEvent->bSucceeded, TEXT("Compile.Begin should not report compile success before compilation")));
		ASSERT_THAT(IsFalse(BeginEvent->bFailed, TEXT("Compile.Begin should not report compile failure before compilation")));
		ASSERT_THAT(AreEqual(1, BeginEvent->ModuleCount, TEXT("Compile.Begin should carry module count")));
		ASSERT_THAT(IsTrue(BeginEvent->ModuleNames.Contains(ModuleName.ToString()), TEXT("Compile.Begin should carry module name")));
		ASSERT_THAT(IsTrue(BeginEvent->CompilationRunId != 0, TEXT("Compile.Begin should carry a non-zero run id")));
		ASSERT_THAT(AreEqual(0, BeginEvent->CompiledModuleCount, TEXT("Compile.Begin should not report compiled modules before compilation")));

		const FAngelscriptCompilationEvent* EndEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileEnd);
		ASSERT_THAT(IsNotNull(EndEvent, TEXT("Listener should receive Compile.End")));
		if (EndEvent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FName(TEXT("Compile.End")), EndEvent->Phase, TEXT("Compile.End phase name should be stable")));
		ASSERT_THAT(AreEqual(BeginEvent->CompilationRunId, EndEvent->CompilationRunId, TEXT("Compile begin/end should share one run id")));
		ASSERT_THAT(AreEqual(1, EndEvent->ModuleCount, TEXT("Compile.End should carry one compiled module")));
		ExpectEndEventMatchesSummary(*EndEvent, Summary, ModuleName, TEXT("Compile.End"));
	}

	void CompilationContextIsScopedPerCompileRun()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope EngineScope(Engine);

		const FName FirstModuleName(TEXT("CompilationContextFirstRun"));
		const FName SecondModuleName(TEXT("CompilationContextSecondRun"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*FirstModuleName.ToString());
			Engine.DiscardModule(*SecondModuleName.ToString());
		};

		TArray<FAngelscriptCompilationEvent> Events;
		const FDelegateHandle ListenerHandle = FAngelscriptCompilationEvents::RegisterListener(
			[&Events](const FAngelscriptCompilationEvent& Event)
			{
				if (Event.Type == EAngelscriptCompilationEventType::CompileBegin || Event.Type == EAngelscriptCompilationEventType::CompileEnd)
				{
					Events.Add(Event);
				}
			});
		ON_SCOPE_EXIT
		{
			FAngelscriptCompilationEvents::UnregisterListener(ListenerHandle);
		};

		const FString FirstScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int FirstEntry()
			{
				return 23;
			}
			)AS"));

		FAngelscriptCompileTraceSummary FirstSummary;
		const bool bFirstCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			FirstModuleName,
			TEXT("CompilationContextFirstRun.as"),
			FirstScriptSource,
			false,
			FirstSummary);

		const FString SecondScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int SecondEntry()
			{
				return 29;
			}
			)AS"));

		FAngelscriptCompileTraceSummary SecondSummary;
		const bool bSecondCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			SecondModuleName,
			TEXT("CompilationContextSecondRun.as"),
			SecondScriptSource,
			false,
			SecondSummary);

		ASSERT_THAT(IsTrue(bFirstCompiled, TEXT("First context-scoping compile should compile")));
		ASSERT_THAT(IsTrue(bSecondCompiled, TEXT("Second context-scoping compile should compile")));
		ASSERT_THAT(IsTrue(FirstSummary.bCompileSucceeded, TEXT("First context-scoping summary should report success")));
		ASSERT_THAT(IsTrue(SecondSummary.bCompileSucceeded, TEXT("Second context-scoping summary should report success")));
		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, FirstSummary.CompileResult, TEXT("First context-scoping compile should be fully handled")));
		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, SecondSummary.CompileResult, TEXT("Second context-scoping compile should be fully handled")));
		ASSERT_THAT(AreEqual(1, FirstSummary.CompiledModuleCount, TEXT("First context-scoping summary should report one compiled module")));
		ASSERT_THAT(AreEqual(1, SecondSummary.CompiledModuleCount, TEXT("Second context-scoping summary should report one compiled module")));

		const FAngelscriptCompilationEvent* FirstBegin = FindFirstEventForModule(Events, EAngelscriptCompilationEventType::CompileBegin, FirstModuleName.ToString());
		const FAngelscriptCompilationEvent* FirstEnd = FindFirstEventForModule(Events, EAngelscriptCompilationEventType::CompileEnd, FirstModuleName.ToString());
		const FAngelscriptCompilationEvent* SecondBegin = FindFirstEventForModule(Events, EAngelscriptCompilationEventType::CompileBegin, SecondModuleName.ToString());
		const FAngelscriptCompilationEvent* SecondEnd = FindFirstEventForModule(Events, EAngelscriptCompilationEventType::CompileEnd, SecondModuleName.ToString());

		ASSERT_THAT(IsNotNull(FirstBegin, TEXT("First compile should emit a begin event")));
		ASSERT_THAT(IsNotNull(FirstEnd, TEXT("First compile should emit an end event")));
		if (FirstBegin == nullptr || FirstEnd == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(FirstBegin->CompilationRunId != 0, TEXT("First compile should carry a run id")));
		ASSERT_THAT(AreEqual(FirstBegin->CompilationRunId, FirstEnd->CompilationRunId, TEXT("First compile begin/end should share one run id")));
		ASSERT_THAT(IsFalse(FirstBegin->ModuleNames.Contains(SecondModuleName.ToString()), TEXT("First compile should not leak second module into begin summary")));
		ASSERT_THAT(IsFalse(FirstEnd->ModuleNames.Contains(SecondModuleName.ToString()), TEXT("First compile should not leak second module into end summary")));
		ExpectEndEventMatchesSummary(*FirstEnd, FirstSummary, FirstModuleName, TEXT("First context Compile.End"));

		ASSERT_THAT(IsNotNull(SecondBegin, TEXT("Second compile should emit a begin event")));
		ASSERT_THAT(IsNotNull(SecondEnd, TEXT("Second compile should emit an end event")));
		if (SecondBegin == nullptr || SecondEnd == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(SecondBegin->CompilationRunId != 0, TEXT("Second compile should carry a run id")));
		ASSERT_THAT(AreEqual(SecondBegin->CompilationRunId, SecondEnd->CompilationRunId, TEXT("Second compile begin/end should share one run id")));
		ASSERT_THAT(IsFalse(SecondBegin->ModuleNames.Contains(FirstModuleName.ToString()), TEXT("Second compile should not leak first module into begin summary")));
		ASSERT_THAT(IsFalse(SecondEnd->ModuleNames.Contains(FirstModuleName.ToString()), TEXT("Second compile should not leak first module into end summary")));
		ExpectEndEventMatchesSummary(*SecondEnd, SecondSummary, SecondModuleName, TEXT("Second context Compile.End"));
		ASSERT_THAT(AreNotEqual(SecondBegin->CompilationRunId, FirstBegin->CompilationRunId, TEXT("Each compile should receive a distinct run id")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.CompilerEventObservationCoverage.NoListenerCompileIsSilentAndPreservesResult", "[Bindings][CompilerEventObservationCoverage]")
{
	FBindFixture_RuntimeCompilerEventObservationCoverageTests_CompilerEventObservationCoverage_0 FixtureInstance;
	FixtureInstance.NoListenerCompileIsSilentAndPreservesResult();
}
TEST_CASE("AngelscriptBind.Bindings.CompilerEventObservationCoverage.RegisteredListenerReceivesValueStyleCompileEvents", "[Bindings][CompilerEventObservationCoverage]")
{
	FBindFixture_RuntimeCompilerEventObservationCoverageTests_CompilerEventObservationCoverage_0 FixtureInstance;
	FixtureInstance.RegisteredListenerReceivesValueStyleCompileEvents();
}
TEST_CASE("AngelscriptBind.Bindings.CompilerEventObservationCoverage.CompilationContextIsScopedPerCompileRun", "[Bindings][CompilerEventObservationCoverage]")
{
	FBindFixture_RuntimeCompilerEventObservationCoverageTests_CompilerEventObservationCoverage_0 FixtureInstance;
	FixtureInstance.CompilationContextIsScopedPerCompileRun();
}

}
#endif
