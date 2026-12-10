#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Misc/Crc.h"
#if WITH_ANGELSCRIPT_TESTS
namespace BuilderRuntimeObservationCoveragePrivate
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
static asIScriptFunction* FindPlainIntSignature(asIScriptModule& Module,const char* Name,asUINT Count)
{
    asIScriptFunction* Found=nullptr;
    for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
    {
        auto* Function=Module.GetFunctionByIndex(Index);if(!Function||FCStringAnsi::Strcmp(Function->GetName(),Name)
            ||Function->GetObjectType()||Function->GetReturnTypeId()!=asTYPEID_INT32||Function->GetParamCount()!=Count)continue;
        const char* NS=Function->GetNamespace();if(NS&&*NS)continue;bool Matches=true;
        for(asUINT Param=0;Param<Count;++Param){int Type=0;asDWORD Flags=0;Matches&=Function->GetParam(Param,&Type,&Flags)==asSUCCESS&&Type==asTYPEID_INT32&&!(Flags&~asDWORD(asTM_CONST));}
        if(!Matches)continue;if(Found)return nullptr;Found=Function;
    }
    return Found;
}
static bool ExecuteIntFunction(FAngelscriptEngine* Engine,FName ModuleName,const FString& Declaration,int32& Out)
{
    if(!Engine||Declaration!=TEXT("int Entry()"))return false;const auto Module=Engine->GetModuleByModuleName(ModuleName.ToString());
    if(!Module.IsValid()||!Module->ScriptModule)return false;auto* Function=FindPlainIntSignature(*Module->ScriptModule,"Entry",0);if(!Function)return false;
    auto* Context=Engine->GetScriptEngine()->CreateContext();if(!Context)return false;ON_SCOPE_EXIT{Context->Release();};
    if(Context->Prepare(Function)!=asSUCCESS||Context->Execute()!=asEXECUTION_FINISHED)return false;Out=int32(Context->GetReturnDWord());return true;
}
struct FBindFixture_RuntimeBuilderRuntimeObservationCoverageTests_BuilderRuntimeObservationCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
			return Event.Type == EventType
				&& Event.ModuleNames.Contains(ModuleName);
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

static bool ContainsMessageFragment(const TArray<FString>& Messages, const TCHAR* Fragment)
{
	for (const FString& Message : Messages)
	{
		if (Message.Contains(Fragment))
		{
			return true;
		}
	}

	return false;
}

static bool ContainsDiagnosticFragment(const TArray<FAngelscriptCompileTraceDiagnosticSummary>& Diagnostics, const TCHAR* Fragment)
{
	for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Diagnostics)
	{
		if (Diagnostic.bIsError && Diagnostic.Message.Contains(Fragment))
		{
			return true;
		}
	}

	return false;
}

public:
	void RuntimeCompileRunsObservableBuilderStages()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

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

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			TEXT("BuilderIntegrationRuntimeStages"),
			TEXT("BuilderIntegrationRuntimeStages.as"),
			TEXT(R"AS(
int BuilderIntegrationAdd(int Delta)
{
	return 40 + Delta;
}

int Entry()
{
	return BuilderIntegrationAdd(2);
}
)AS"),
			false,
			Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Builder integration compile should succeed")));
		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, Summary.CompileResult, TEXT("Builder integration compile should be fully handled")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("Builder integration compile should produce one compiled module")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Builder integration compile should not emit diagnostics")));

		const FName ExpectedPhases[] = {
			TEXT("Compile.ModuleAssembly"),
			TEXT("Compile.ModuleParse"),
			TEXT("Compile.ModuleGenerateTypes"),
			TEXT("Compile.ModuleGenerateFunctions"),
			TEXT("Compile.ModuleLayout"),
			TEXT("Compile.ModuleCompileCode"),
			TEXT("Compile.ModuleGlobals"),
		};

		int32 PreviousIndex = INDEX_NONE;
		for (FName Phase : ExpectedPhases)
		{
			const int32 PhaseIndex = FindFirstPhaseIndex(Events, Phase);
			if (this->Assert.IsTrue(PhaseIndex != INDEX_NONE, FString::Printf(TEXT("Builder runtime phase should be emitted: %s"), *Phase.ToString())))
			{
				ASSERT_THAT(IsTrue(PhaseIndex > PreviousIndex, FString::Printf(TEXT("Builder runtime phase should be ordered: %s"), *Phase.ToString())));
				PreviousIndex = PhaseIndex;
			}
		}

		const FAngelscriptCompilationEvent* CodeEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileModuleCompileCode);
		if (this->Assert.IsNotNull(CodeEvent, TEXT("Builder integration compile should emit codegen event")))
		{
			ASSERT_THAT(IsTrue(CodeEvent->ModuleNames.Contains(TEXT("BuilderIntegrationRuntimeStages")), TEXT("Codegen event should carry module name")));
			ASSERT_THAT(IsFalse(CodeEvent->bLoadedPrecompiledCode, TEXT("Codegen event should report the builder path rather than precompiled bypass")));
			ASSERT_THAT(AreEqual(ECompileType::SoftReloadOnly, CodeEvent->CompileType, TEXT("Codegen event should carry compile type")));
		}

		int32 EntryResult = 0;
		const bool bExecuted = ExecuteIntFunction(
			&Engine,
			TEXT("BuilderIntegrationRuntimeStages"),
			TEXT("int Entry()"),
			EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Builder integration compile should execute Entry through runtime engine")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(42, EntryResult, TEXT("Builder integration compile should execute builder-produced bytecode")));
		}

		}
	}

	void RuntimeCompileFailureReportsBuilderDiagnostics()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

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

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			TEXT("BuilderIntegrationRuntimeFailure"),
			TEXT("BuilderIntegrationRuntimeFailure.as"),
			TEXT(R"AS(
int Entry()
{
	GhostBuilderType Value;
	return 42;
}
)AS"),
			false,
			Summary,
			true);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Builder integration invalid script should fail")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("Builder integration invalid script should report error result")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("Builder integration invalid script should report the attempted module count")));
		ASSERT_THAT(IsTrue(
			ContainsDiagnosticFragment(Summary.Diagnostics, TEXT("GhostBuilderType")),
			TEXT("Builder integration invalid script should capture unknown-type diagnostic")));

		const FAngelscriptCompilationEvent* EndEvent = FindFirstEvent(Events, EAngelscriptCompilationEventType::CompileEnd);
		if (this->Assert.IsNotNull(EndEvent, TEXT("Builder integration invalid script should emit Compile.End")))
		{
			ASSERT_THAT(IsTrue(EndEvent->bFailed, TEXT("Builder integration invalid script should mark end event failed")));
			ASSERT_THAT(IsFalse(EndEvent->bSucceeded, TEXT("Builder integration invalid script should not mark end event succeeded")));
			ASSERT_THAT(AreEqual(ECompileResult::Error, EndEvent->CompileResult, TEXT("Builder integration invalid script should carry error result")));
			ASSERT_THAT(IsTrue(
				EndEvent->DiagnosticCount > 0 || ContainsMessageFragment(EndEvent->Messages, TEXT("GhostBuilderType")),
				TEXT("Builder integration invalid script should expose failure diagnostics on end event")));
		}

		if (TSharedPtr<FAngelscriptModuleDesc> FailedModule = Engine.GetModule(TEXT("BuilderIntegrationRuntimeFailure")))
		{
			ASSERT_THAT(IsNull(
				FailedModule->ScriptModule,
				TEXT("Builder integration invalid script should not leave executable script module state behind")));
		}

		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.BuilderRuntimeObservationCoverage.RuntimeCompileRunsObservableBuilderStages", "[Bindings][BuilderRuntimeObservationCoverage]")
{
	FBindFixture_RuntimeBuilderRuntimeObservationCoverageTests_BuilderRuntimeObservationCoverage_0 FixtureInstance;
	FixtureInstance.RuntimeCompileRunsObservableBuilderStages();
}
TEST_CASE("AngelscriptBind.Bindings.BuilderRuntimeObservationCoverage.RuntimeCompileFailureReportsBuilderDiagnostics", "[Bindings][BuilderRuntimeObservationCoverage]")
{
	FBindFixture_RuntimeBuilderRuntimeObservationCoverageTests_BuilderRuntimeObservationCoverage_0 FixtureInstance;
	FixtureInstance.RuntimeCompileFailureReportsBuilderDiagnostics();
}

}
#endif
