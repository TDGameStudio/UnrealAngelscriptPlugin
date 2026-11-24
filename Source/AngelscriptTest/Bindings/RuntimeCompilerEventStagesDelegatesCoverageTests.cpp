#include "CQTest.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "Framework/RuntimeCompilerStateDiffTestUtils.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Compilation/AngelscriptCompilationContext.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Misc/Crc.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerEventStagesDelegatesCoveragePrivate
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
    if(Type!=ECompileType::SoftReloadOnly)return false;
    Engine->ResetDiagnostics();auto Module=MakeShared<FAngelscriptModuleDesc>();Module->ModuleName=ModuleName.ToString();
    auto& Section=Module->Code.AddDefaulted_GetRef();Section.RelativeFilename=FPaths::Combine(TEXT("Automation"),Filename);
    Section.AbsoluteFilename=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("AgentTemp/ue-integration/native-function-defaults"),Filename);
    Section.Code=Source;Section.CodeHash=static_cast<int64>(FCrc::StrCrc32(*Source));Module->CodeHash=Section.CodeHash;
    int32 TargetPreprocessCalls=0;
    const auto Hook=FAngelscriptPreprocessor::OnPostProcessCode.AddLambda([&](FAngelscriptPreprocessor& Processor)
    {for(const auto& File:Processor.GetSummary().Files)if(File.ModuleName==ModuleName.ToString())++TargetPreprocessCalls;});
    ON_SCOPE_EXIT{FAngelscriptPreprocessor::OnPostProcessCode.Remove(Hook);};
    TGuardValue<bool> Imports(Engine->bUseAutomaticImportMethod,false);auto* SDK=Engine->GetScriptEngine();
    const auto Previous=SDK->GetEngineProperty(asEP_AUTOMATIC_IMPORTS);SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,0);
    ON_SCOPE_EXIT{SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,Previous);};
    TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
    TArray<TSharedRef<FAngelscriptModuleDesc>> Inputs;
    if(UsePreprocessor)
    {
        if(!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Section.AbsoluteFilename),true)||!FFileHelper::SaveStringToFile(Source,*Section.AbsoluteFilename))return false;
        FAngelscriptPreprocessor Processor;Processor.AddFile(Filename,Section.AbsoluteFilename);if(!Processor.Preprocess())return false;
        Inputs=Processor.GetModulesToCompile();
    }
    else Inputs.Add(Module);
    Summary.ModuleDescCount=Inputs.Num();for(const auto& Input:Inputs)Summary.ModuleNames.Add(Input->ModuleName);
    const auto Verbosity=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Verbosity);};
    Summary.CompileResult=Engine->CompileModules(Type,Inputs,Compiled);Summary.CompiledModuleCount=Compiled.Num();
    Summary.bUsedPreprocessor=TargetPreprocessCalls>0;
    Summary.bCompileSucceeded=Summary.CompileResult==ECompileResult::FullyHandled||Summary.CompileResult==ECompileResult::PartiallyHandled;
    for(const auto& Pair:Engine->Diagnostics)Summary.Diagnostics.Append(Pair.Value.Diagnostics);
    return Summary.bCompileSucceeded;
}
TEST_CLASS_WITH_FLAGS(CompilerEventStagesDelegatesCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	struct FCompileDelegateCounters
	{
		FDelegateHandle PreCompileHandle;
		FDelegateHandle PostCompileHandle;
		FDelegateHandle PreGenerateClassesHandle;
		int32 PreCompileCount = 0;
		int32 PostCompileCount = 0;
		int32 PreGenerateClassesCount = 0;
		int32 PreGenerateClassesModuleCount = 0;
		FAngelscriptEngine* BoundEngine = nullptr;

		explicit FCompileDelegateCounters(FAngelscriptEngine& Engine)
			: BoundEngine(&Engine)
		{
			PreCompileHandle = Engine.GetPreCompile().AddRaw(this, &FCompileDelegateCounters::HandlePreCompile);
			PostCompileHandle = Engine.GetPostCompile().AddRaw(this, &FCompileDelegateCounters::HandlePostCompile);
			PreGenerateClassesHandle = Engine.GetPreGenerateClasses().AddRaw(this, &FCompileDelegateCounters::HandlePreGenerateClasses);
		}

		~FCompileDelegateCounters()
		{
			if (BoundEngine == nullptr)
			{
				return;
			}

			if (PreCompileHandle.IsValid())
			{
				BoundEngine->GetPreCompile().Remove(PreCompileHandle);
			}
			if (PostCompileHandle.IsValid())
			{
				BoundEngine->GetPostCompile().Remove(PostCompileHandle);
			}
			if (PreGenerateClassesHandle.IsValid())
			{
				BoundEngine->GetPreGenerateClasses().Remove(PreGenerateClassesHandle);
			}
		}

		void HandlePreCompile()
		{
			++PreCompileCount;
		}

		void HandlePostCompile()
		{
			++PostCompileCount;
		}

		void HandlePreGenerateClasses(const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules)
		{
			++PreGenerateClassesCount;
			PreGenerateClassesModuleCount += Modules.Num();
		}
	};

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
	TEST_METHOD(ExistingCompileDelegatesRemainCompatible)
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope EngineScope(Engine);

		const FName ModuleName(TEXT("CompilationEventsDelegates"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		FCompileDelegateCounters DelegateCounters(Engine);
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

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCompilationEventsDelegates : UObject
			{
				UFUNCTION()
				int Entry()
				{
					return 13;
				}
			}
			)AS"));

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			TEXT("CompilationEventsDelegates.as"),
			ScriptSource,
			true,
			Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Delegate compatibility compile should compile")));
		ASSERT_THAT(IsTrue(Summary.bCompileSucceeded, TEXT("Delegate compatibility summary should report success")));
		ASSERT_THAT(AreEqual(ECompileResult::PartiallyHandled, Summary.CompileResult, TEXT("Delegate compatibility compile should report the deferred full-reload result for annotated soft reload")));
		ASSERT_THAT(AreEqual(1, Summary.ModuleDescCount, TEXT("Delegate compatibility summary should describe one input module")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("Delegate compatibility summary should report one compiled module")));
		ASSERT_THAT(AreEqual(1, DelegateCounters.PreCompileCount, TEXT("Existing pre-compile delegate should still fire once")));
		ASSERT_THAT(AreEqual(1, DelegateCounters.PostCompileCount, TEXT("Existing post-compile delegate should still fire once")));
		ASSERT_THAT(AreEqual(1, DelegateCounters.PreGenerateClassesCount, TEXT("Existing pre-generate-classes delegate should still fire once")));
		ASSERT_THAT(AreEqual(1, DelegateCounters.PreGenerateClassesModuleCount, TEXT("Existing pre-generate-classes delegate should still carry the compiled module")));

		const FAngelscriptCompilationEvent* EndEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileEnd);
		ASSERT_THAT(IsNotNull(EndEvent, TEXT("Structured compile events should also be emitted")));
		if (EndEvent == nullptr)
		{
			return;
		}

		ExpectEndEventMatchesSummary(*EndEvent, Summary, ModuleName, TEXT("Legacy delegate compatibility Compile.End"));
	}

#if 0 // Whole old logical function-row identity expectation is retained for contract reconciliation.
	TEST_METHOD(SuccessfulCompileEmitsOrderedStageEvents)
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope EngineScope(Engine);

		const FName ModuleName(TEXT("CompilationEventsStages"));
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

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			class FCompilationEventsStagesType
			{
				int Value;
			}

			int Entry()
			{
				return 17;
			}
			)AS"));

		const FAngelscriptStateSnapshot BeforeState = FAngelscriptStateDumpDiffTestHelper::Capture(Engine);

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			TEXT("CompilationEventsStages.as"),
			ScriptSource,
			false,
			Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Stage event compile should compile")));

		const FAngelscriptStateSnapshot AfterState = FAngelscriptStateDumpDiffTestHelper::Capture(Engine);
		FAngelscriptStateDumpDiffTestArtifacts StateArtifacts;
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::DumpDiffArtifacts(
				*TestRunner,
				TEXT("CompilerEventsSuccessfulCompile"),
				BeforeState,
				AfterState,
				StateArtifacts),
			TEXT("Successful compiler event test should dump before/after engine state artifacts")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("EngineCollection"),
				TEXT("ActiveModules"),
				TEXT("Count"),
				EAngelscriptStateDiffChangeType::Changed),
			TEXT("Compiler event state diff should include FAS active module impact")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsEngineInternal"),
				TEXT("ScriptEngine"),
				TEXT("ScriptModulesByNameCount"),
				EAngelscriptStateDiffChangeType::Changed),
			TEXT("Compiler event state diff should include AS engine module-name map impact")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsEngineInternal"),
				TEXT("ScriptEngine"),
				TEXT("AllScriptGlobalFunctionCount"),
				EAngelscriptStateDiffChangeType::Changed),
			TEXT("Compiler event state diff should include AS engine global function impact")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsEngineInternal"),
				TEXT("ScriptEngine"),
				TEXT("AllScriptDeclaredTypeCount"),
				EAngelscriptStateDiffChangeType::Changed),
			TEXT("Compiler event state diff should include AS engine declared-type impact")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsModuleInternal"),
				ModuleName.ToString(),
				TEXT("ScriptFunctionCount"),
				EAngelscriptStateDiffChangeType::Added),
			TEXT("Compiler event state diff should include compiled AS module internals")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsFunctionInternal"),
				FString::Printf(TEXT("%s::Entry"), *ModuleName.ToString()),
				TEXT("Declaration"),
				EAngelscriptStateDiffChangeType::Added),
			TEXT("Compiler event state diff should include compiled AS function internals")));

		ASSERT_THAT(IsTrue(Summary.bCompileSucceeded, TEXT("Stage event compile should mark summary success")));
		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, Summary.CompileResult, TEXT("Stage event compile should finish fully handled")));
		ASSERT_THAT(AreEqual(1, Summary.ModuleDescCount, TEXT("Stage event compile should describe one input module")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("Stage event compile should report one compiled module")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Stage event compile should not report diagnostics")));

		const FName ExpectedPhases[] = {
			TEXT("Compile.Begin"),
			TEXT("Compile.ModuleAssembly"),
			TEXT("Compile.ModuleParse"),
			TEXT("Compile.ModuleGenerateTypes"),
			TEXT("Compile.ModuleGenerateFunctions"),
			TEXT("Compile.ModuleLayout"),
			TEXT("Compile.ModuleCompileCode"),
			TEXT("Compile.ModuleGlobals"),
			TEXT("Compile.ClassGenerationHandoff"),
			TEXT("Compile.End"),
		};

		int32 PreviousIndex = INDEX_NONE;
		for (FName Phase : ExpectedPhases)
		{
			const int32 PhaseIndex = FindFirstPhaseIndex(Events, Phase);
			ASSERT_THAT(IsTrue(
				PhaseIndex != INDEX_NONE,
				FString::Printf(TEXT("Expected phase should be emitted: %s"), *Phase.ToString())));
			ASSERT_THAT(IsTrue(
				PhaseIndex > PreviousIndex,
				FString::Printf(TEXT("Expected phase should be ordered: %s"), *Phase.ToString())));
			PreviousIndex = PhaseIndex;
		}

		const FAngelscriptCompilationEvent* AssemblyEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileModuleAssembly);
		ASSERT_THAT(IsNotNull(AssemblyEvent, TEXT("Module assembly event should be emitted")));
		if (AssemblyEvent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(1, AssemblyEvent->ModuleCount, TEXT("Assembly event should carry one module")));
		ASSERT_THAT(AreEqual(0, AssemblyEvent->CompiledModuleCount, TEXT("Assembly event should not report compiled modules before compilation")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, AssemblyEvent->CompileResult, TEXT("Assembly event should leave the final compile result for Compile.End")));
		ASSERT_THAT(IsTrue(AssemblyEvent->bSucceeded, TEXT("Assembly event should report stage success")));
		ASSERT_THAT(IsFalse(AssemblyEvent->bFailed, TEXT("Assembly event should not report stage failure")));
		ASSERT_THAT(IsTrue(AssemblyEvent->ModuleNames.Contains(ModuleName.ToString()), TEXT("Assembly event should carry module name")));
		ASSERT_THAT(AreEqual(1, AssemblyEvent->FileCount, TEXT("Assembly event should carry one file")));

		const FAngelscriptCompilationEvent* CodeEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileModuleCompileCode);
		ASSERT_THAT(IsNotNull(CodeEvent, TEXT("Code compilation event should be emitted")));
		if (CodeEvent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FName(TEXT("Compile.ModuleCompileCode")), CodeEvent->Phase, TEXT("Code event should carry its stable phase")));
		ASSERT_THAT(AreEqual(1, CodeEvent->ModuleCount, TEXT("Code event should carry one module")));
		ASSERT_THAT(AreEqual(0, CodeEvent->CompiledModuleCount, TEXT("Code event should not report final compiled module count before Compile.End")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, CodeEvent->CompileResult, TEXT("Code event should not report a final compile result")));
		ASSERT_THAT(IsTrue(CodeEvent->bSucceeded, TEXT("Code event should report stage success")));
		ASSERT_THAT(IsFalse(CodeEvent->bFailed, TEXT("Code event should not report stage failure")));
		ASSERT_THAT(IsTrue(CodeEvent->ModuleNames.Contains(ModuleName.ToString()), TEXT("Code event should carry module name")));
		ASSERT_THAT(AreEqual(ECompileType::SoftReloadOnly, CodeEvent->CompileType, TEXT("Code event should expose compile type")));
		ASSERT_THAT(IsFalse(!CodeEvent->bJitAvailable && CodeEvent->bJitHandoff, TEXT("Code event should not report a JIT handoff when JIT is unavailable")));

		const FAngelscriptCompilationEvent* EndEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileEnd);
		ASSERT_THAT(IsNotNull(EndEvent, TEXT("Successful stage compile should emit Compile.End")));
		if (EndEvent == nullptr)
		{
			return;
		}

		ExpectEndEventMatchesSummary(*EndEvent, Summary, ModuleName, TEXT("Successful stage Compile.End"));
	}
#endif
	TEST_METHOD(CurrentStableFunctionSnapshotAndOrderedStages)
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope EngineScope(Engine);

		const FName ModuleName(TEXT("CompilationEventsStages"));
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

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			class FCompilationEventsStagesType
			{
				int Value;
			}

			int Entry()
			{
				return 17;
			}
			)AS"));

		const FAngelscriptStateSnapshot BeforeState = FAngelscriptStateDumpDiffTestHelper::Capture(Engine);

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			TEXT("CompilationEventsStages.as"),
			ScriptSource,
			false,
			Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Stage event compile should compile")));

        const auto Published=Engine.GetModuleByModuleName(ModuleName.ToString());ASSERT_THAT(IsTrue(Published.IsValid()&&Published->ScriptModule));if(!Published.IsValid())return;
        asCScriptFunction* CurrentEntry=nullptr;
        for(asUINT Index=0;Index<Published->ScriptModule->GetFunctionCount();++Index)
        {
            auto* Function=Published->ScriptModule->GetFunctionByIndex(Index);
            if(Function&&!FCStringAnsi::Strcmp(Function->GetName(),"Entry")&&!Function->GetObjectType()&&Function->GetParamCount()==0)CurrentEntry=static_cast<asCScriptFunction*>(Function);
        }
        ASSERT_THAT(IsNotNull(CurrentEntry));if(!CurrentEntry)return;
        const FString CurrentEntryIdentity=CurrentEntry->GetStableKey().ToHexString()+TEXT("::Entry");
		const FAngelscriptStateSnapshot AfterState = FAngelscriptStateDumpDiffTestHelper::Capture(Engine);
		FAngelscriptStateDumpDiffTestArtifacts StateArtifacts;
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::DumpDiffArtifacts(
				*TestRunner,
				TEXT("CompilerEventsSuccessfulCompile"),
				BeforeState,
				AfterState,
				StateArtifacts),
			TEXT("Successful compiler event test should dump before/after engine state artifacts")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("EngineCollection"),
				TEXT("ActiveModules"),
				TEXT("Count"),
				EAngelscriptStateDiffChangeType::Changed),
			TEXT("Compiler event state diff should include FAS active module impact")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsEngineInternal"),
				TEXT("ScriptEngine"),
				TEXT("ScriptModulesByNameCount"),
				EAngelscriptStateDiffChangeType::Changed),
			TEXT("Compiler event state diff should include AS engine module-name map impact")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsEngineInternal"),
				TEXT("ScriptEngine"),
				TEXT("AllScriptGlobalFunctionCount"),
				EAngelscriptStateDiffChangeType::Changed),
			TEXT("Compiler event state diff should include AS engine global function impact")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsEngineInternal"),
				TEXT("ScriptEngine"),
				TEXT("AllScriptDeclaredTypeCount"),
				EAngelscriptStateDiffChangeType::Changed),
			TEXT("Compiler event state diff should include AS engine declared-type impact")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsModuleInternal"),
				ModuleName.ToString(),
				TEXT("ScriptFunctionCount"),
				EAngelscriptStateDiffChangeType::Added),
			TEXT("Compiler event state diff should include compiled AS module internals")));
		ASSERT_THAT(IsTrue(
			FAngelscriptStateDumpDiffTestHelper::ContainsDiff(
				StateArtifacts.Diff,
				TEXT("AsFunctionInternal"),
				CurrentEntryIdentity,
				TEXT("Declaration"),
				EAngelscriptStateDiffChangeType::Added),
			TEXT("Compiler event state diff should include compiled AS function internals")));

		ASSERT_THAT(IsTrue(Summary.bCompileSucceeded, TEXT("Stage event compile should mark summary success")));
		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, Summary.CompileResult, TEXT("Stage event compile should finish fully handled")));
		ASSERT_THAT(AreEqual(1, Summary.ModuleDescCount, TEXT("Stage event compile should describe one input module")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("Stage event compile should report one compiled module")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Stage event compile should not report diagnostics")));

		const FName ExpectedPhases[] = {
			TEXT("Compile.Begin"),
			TEXT("Compile.ModuleAssembly"),
			TEXT("Compile.ModuleParse"),
			TEXT("Compile.ModuleGenerateTypes"),
			TEXT("Compile.ModuleGenerateFunctions"),
			TEXT("Compile.ModuleLayout"),
			TEXT("Compile.ModuleCompileCode"),
			TEXT("Compile.ModuleGlobals"),
			TEXT("Compile.ClassGenerationHandoff"),
			TEXT("Compile.End"),
		};

		int32 PreviousIndex = INDEX_NONE;
		for (FName Phase : ExpectedPhases)
		{
			const int32 PhaseIndex = FindFirstPhaseIndex(Events, Phase);
			ASSERT_THAT(IsTrue(
				PhaseIndex != INDEX_NONE,
				FString::Printf(TEXT("Expected phase should be emitted: %s"), *Phase.ToString())));
			ASSERT_THAT(IsTrue(
				PhaseIndex > PreviousIndex,
				FString::Printf(TEXT("Expected phase should be ordered: %s"), *Phase.ToString())));
			PreviousIndex = PhaseIndex;
		}

		const FAngelscriptCompilationEvent* AssemblyEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileModuleAssembly);
		ASSERT_THAT(IsNotNull(AssemblyEvent, TEXT("Module assembly event should be emitted")));
		if (AssemblyEvent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(1, AssemblyEvent->ModuleCount, TEXT("Assembly event should carry one module")));
		ASSERT_THAT(AreEqual(0, AssemblyEvent->CompiledModuleCount, TEXT("Assembly event should not report compiled modules before compilation")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, AssemblyEvent->CompileResult, TEXT("Assembly event should leave the final compile result for Compile.End")));
		ASSERT_THAT(IsTrue(AssemblyEvent->bSucceeded, TEXT("Assembly event should report stage success")));
		ASSERT_THAT(IsFalse(AssemblyEvent->bFailed, TEXT("Assembly event should not report stage failure")));
		ASSERT_THAT(IsTrue(AssemblyEvent->ModuleNames.Contains(ModuleName.ToString()), TEXT("Assembly event should carry module name")));
		ASSERT_THAT(AreEqual(1, AssemblyEvent->FileCount, TEXT("Assembly event should carry one file")));

		const FAngelscriptCompilationEvent* CodeEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileModuleCompileCode);
		ASSERT_THAT(IsNotNull(CodeEvent, TEXT("Code compilation event should be emitted")));
		if (CodeEvent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FName(TEXT("Compile.ModuleCompileCode")), CodeEvent->Phase, TEXT("Code event should carry its stable phase")));
		ASSERT_THAT(AreEqual(1, CodeEvent->ModuleCount, TEXT("Code event should carry one module")));
		ASSERT_THAT(AreEqual(0, CodeEvent->CompiledModuleCount, TEXT("Code event should not report final compiled module count before Compile.End")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, CodeEvent->CompileResult, TEXT("Code event should not report a final compile result")));
		ASSERT_THAT(IsTrue(CodeEvent->bSucceeded, TEXT("Code event should report stage success")));
		ASSERT_THAT(IsFalse(CodeEvent->bFailed, TEXT("Code event should not report stage failure")));
		ASSERT_THAT(IsTrue(CodeEvent->ModuleNames.Contains(ModuleName.ToString()), TEXT("Code event should carry module name")));
		ASSERT_THAT(AreEqual(ECompileType::SoftReloadOnly, CodeEvent->CompileType, TEXT("Code event should expose compile type")));
		ASSERT_THAT(IsFalse(!CodeEvent->bJitAvailable && CodeEvent->bJitHandoff, TEXT("Code event should not report a JIT handoff when JIT is unavailable")));

		const FAngelscriptCompilationEvent* EndEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileEnd);
		ASSERT_THAT(IsNotNull(EndEvent, TEXT("Successful stage compile should emit Compile.End")));
		if (EndEvent == nullptr)
		{
			return;
		}

		ExpectEndEventMatchesSummary(*EndEvent, Summary, ModuleName, TEXT("Successful stage Compile.End"));
	}
    TEST_METHOD(CurrentFailedBodyDoesNotClaimLaterBuilderStages)
    {
        FString Diagnostic;auto Owner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);ASSERT_THAT(IsTrue(bool(Owner),*Diagnostic));if(!Owner)return;
        FAngelscriptEngineScope Scope(*Owner);TArray<FAngelscriptCompilationEvent> Events;
        const auto Hook=FAngelscriptCompilationEvents::RegisterListener([&](const auto& Event){Events.Add(Event);});ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
        FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsFalse(CompileModuleWithSummary(Owner.Get(),ECompileType::SoftReloadOnly,TEXT("BuilderLateStageFailure"),TEXT("BuilderLateStageFailure.as"),TEXT("int Entry(){return MissingLaterStageName;}"),false,Summary,true)));
        const auto* Parse=FindFirstEvent(Events,EAngelscriptCompilationEventType::CompileModuleParse);
        const auto* End=FindFirstEvent(Events,EAngelscriptCompilationEventType::CompileEnd);
        ASSERT_THAT(IsNotNull(Parse));ASSERT_THAT(IsNotNull(End));if(!Parse||!End)return;
        ASSERT_THAT(IsTrue(Parse->bSucceeded&&!Parse->bFailed&&End->bFailed&&!End->bSucceeded));
        ASSERT_THAT(AreEqual(Parse->CompilationRunId,End->CompilationRunId));
        for(const auto Type:{EAngelscriptCompilationEventType::CompileModuleGenerateTypes,EAngelscriptCompilationEventType::CompileModuleGenerateFunctions,EAngelscriptCompilationEventType::CompileModuleLayout,EAngelscriptCompilationEventType::CompileModuleCompileCode,EAngelscriptCompilationEventType::CompileModuleGlobals})
            ASSERT_THAT(IsNull(FindFirstEvent(Events,Type)));
    }
};
}
#endif
