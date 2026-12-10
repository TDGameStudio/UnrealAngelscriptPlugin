#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Misc/Crc.h"
#if WITH_ANGELSCRIPT_TESTS
namespace BuilderMutableGlobalContractCoveragePrivate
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
struct FBindFixture_BuilderMutableGlobalContractCoverageTests_BuilderMutableGlobalContractCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
#if 0 // Whole old mutable-global rejection contract retained; current script globals have engine-owned storage.
	void CanonicalRejectedMutableGlobalSkipsAllocationAndAllowsRetry()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		asCScriptEngine* const ScriptEngine =
			static_cast<asCScriptEngine*>(Engine.GetScriptEngine());
		ASSERT_THAT(IsNotNull(
			ScriptEngine,
			TEXT("Mutable-global rejection test should retain its script engine")));
		if (ScriptEngine == nullptr)
		{
			return;
		}

		const asECompilerPipeline OriginalPipeline =
			ScriptEngine->GetCompilerPipeline();
		ASSERT_THAT(IsTrue(
			ScriptEngine->SetCompilerPipeline(asCOMPILER_PIPELINE_CANONICAL),
			TEXT("Mutable-global rejection test should select the CANONICAL pipeline")));
		ON_SCOPE_EXIT
		{
			ScriptEngine->SetCompilerPipeline(OriginalPipeline);
		};

		const FName ModuleName(TEXT("CanonicalRejectedMutableGlobal"));
		const FString ModuleNameString = ModuleName.ToString();
		const FString Filename(TEXT("CanonicalRejectedMutableGlobal.as"));
		const FString BrokenSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int RejectedMutableGlobal = 41;

			int Entry()
			{
				return RejectedMutableGlobal + 1;
			}
			)AS"));
		const FString FixedSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			const int AcceptedConstantGlobal = 41;

			int Entry()
			{
				return AcceptedConstantGlobal + 1;
			}
			)AS"));

		TArray<FAngelscriptCompilationEvent> Events;
		const FDelegateHandle ListenerHandle =
			FAngelscriptCompilationEvents::RegisterListener(
				[&Events](const FAngelscriptCompilationEvent& Event)
				{
					Events.Add(Event);
				});
		ON_SCOPE_EXIT
		{
			FAngelscriptCompilationEvents::UnregisterListener(ListenerHandle);
		};

		FAngelscriptCompileTraceSummary BrokenSummary;
		const bool bBrokenCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			Filename,
			BrokenSource,
			false,
			BrokenSummary,
			true);
		ASSERT_THAT(IsFalse(
			bBrokenCompiled,
			TEXT("CANONICAL should reject mutable globals without entering allocation")));
		ASSERT_THAT(AreEqual(
			ECompileResult::Error,
			BrokenSummary.CompileResult,
			TEXT("Mutable-global rejection should surface a compile error")));
		ASSERT_THAT(IsTrue(
			ContainsDiagnosticFragment(BrokenSummary.Diagnostics, TEXT("must be const")),
			TEXT("Mutable-global rejection should retain its product diagnostic")));

		const FAngelscriptCompilationEvent* GenerateFunctionsEvent =
			FindFirstEventForModule(
				Events,
				EAngelscriptCompilationEventType::CompileModuleGenerateFunctions,
				ModuleNameString);
		ASSERT_THAT(IsNotNull(
			GenerateFunctionsEvent,
			TEXT("Mutable-global rejection should reach its Stage 2 milestone")));
		if (GenerateFunctionsEvent != nullptr)
		{
			ASSERT_THAT(IsTrue(
				GenerateFunctionsEvent->bFailed,
				TEXT("Mutable-global rejection should fail at Stage 2")));
		}

		const FAngelscriptCompilationEvent* LayoutEvent =
			FindFirstEventForModule(
				Events,
				EAngelscriptCompilationEventType::CompileModuleLayout,
				ModuleNameString);
		ASSERT_THAT(IsNotNull(
			LayoutEvent,
			TEXT("Mutable-global rejection should retain a failed layout milestone")));
		if (LayoutEvent != nullptr)
		{
			ASSERT_THAT(IsTrue(
				LayoutEvent->bFailed,
				TEXT("Mutable-global rejection should not report layout success")));
		}

		const FAngelscriptCompilationEvent* CodeEvent =
			FindFirstEventForModule(
				Events,
				EAngelscriptCompilationEventType::CompileModuleCompileCode,
				ModuleNameString);
		ASSERT_THAT(IsNotNull(
			CodeEvent,
			TEXT("Mutable-global rejection should retain a failed code milestone")));
		if (CodeEvent != nullptr)
		{
			ASSERT_THAT(IsTrue(
				CodeEvent->bFailed && !CodeEvent->bJitHandoff,
				TEXT("Mutable-global rejection should not enter CodeGen or JIT")));
		}
		ASSERT_THAT(IsNull(
			FindFirstEventForModule(
				Events,
				EAngelscriptCompilationEventType::CompileModuleGlobals,
				ModuleNameString),
			TEXT("Mutable-global rejection must not initialize candidate globals")));

		if (TSharedPtr<FAngelscriptModuleDesc> FailedModule =
			Engine.GetModule(ModuleNameString))
		{
			ASSERT_THAT(IsNull(
				FailedModule->ScriptModule,
				TEXT("Mutable-global rejection should not publish an executable module")));
		}

		FAngelscriptCompileTraceSummary FixedSummary;
		const bool bFixedCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			Filename,
			FixedSource,
			false,
			FixedSummary);
		ASSERT_THAT(IsTrue(
			bFixedCompiled,
			TEXT("A valid same-name compile should recover after mutable-global rejection")));
		if (!bFixedCompiled)
		{
			return;
		}

		int32 FixedResult = 0;
		ASSERT_THAT(IsTrue(
			ExecuteIntFunction(
				&Engine,
				ModuleName,
				TEXT("int Entry()"),
				FixedResult),
			TEXT("Recovered mutable-global module should execute")));
		ASSERT_THAT(AreEqual(
			42,
			FixedResult,
			TEXT("Recovered mutable-global module should publish the fixed result")));

		}
	}
#endif
    void CurrentScriptGlobalsInitializeAndExecuteWithIsolatedOwners()
    {
        const FString Sources[] = {
            ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int RejectedMutableGlobal = 41;

			int Entry()
			{
				return RejectedMutableGlobal + 1;
			}
			)AS")),
            ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			const int AcceptedConstantGlobal = 41;

			int Entry()
			{
				return AcceptedConstantGlobal + 1;
			}
			)AS"))
        };
        for (int32 Index=0; Index<2; ++Index)
        {
            FString Diagnostic;
            auto Owner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
            ASSERT_THAT(IsTrue(bool(Owner),*Diagnostic));if(!Owner)return;
            FAngelscriptEngine& Engine=*Owner;FAngelscriptEngineScope Scope(Engine);
            auto* SDK=static_cast<asCScriptEngine*>(Engine.GetScriptEngine());
            ASSERT_THAT(IsNotNull(SDK));if(!SDK)return;
            const auto Previous=SDK->GetCompilerPipeline();
            ASSERT_THAT(IsTrue(SDK->SetCompilerPipeline(asCOMPILER_PIPELINE_CANONICAL)));
            ON_SCOPE_EXIT{SDK->SetCompilerPipeline(Previous);};
            TArray<FAngelscriptCompilationEvent> Events;
            const auto Listener=FAngelscriptCompilationEvents::RegisterListener(
                [&Events](const FAngelscriptCompilationEvent& Event){Events.Add(Event);});
            ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Listener);};
            const FName Name(TEXT("CanonicalRejectedMutableGlobal"));
            FAngelscriptCompileTraceSummary Summary;
            ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Engine,ECompileType::SoftReloadOnly,Name,
                TEXT("CanonicalRejectedMutableGlobal.as"),Sources[Index],false,Summary)));
            ASSERT_THAT(IsTrue(Summary.bCompileSucceeded));ASSERT_THAT(IsFalse(Summary.bUsedPreprocessor));
            ASSERT_THAT(AreEqual(1,Summary.CompiledModuleCount));
            ASSERT_THAT(IsFalse(Summary.Diagnostics.ContainsByPredicate(
                [](const FAngelscriptCompileTraceDiagnosticSummary& D){return D.bIsError;})));
            const auto Module=Engine.GetModuleByModuleName(Name.ToString());
            ASSERT_THAT(IsTrue(Module.IsValid()&&Module->ScriptModule));
            const auto* Globals=FindFirstEventForModule(Events,
                EAngelscriptCompilationEventType::CompileModuleGlobals,Name.ToString());
            ASSERT_THAT(IsNotNull(Globals));if(!Globals)return;
            ASSERT_THAT(IsFalse(Globals->bFailed));
            ASSERT_THAT(AreEqual(asSUCCESS,SDK->InitializeScriptGlobals(Diagnostic),*Diagnostic));
            int32 Result=MIN_int32;
            ASSERT_THAT(IsTrue(ExecuteIntFunction(&Engine,Name,TEXT("int Entry()"),Result)));
            ASSERT_THAT(AreEqual(42,Result));
            ASSERT_THAT(AreEqual(asSUCCESS,SDK->InitializeScriptGlobals(Diagnostic),*Diagnostic));
            ASSERT_THAT(IsTrue(ExecuteIntFunction(&Engine,Name,TEXT("int Entry()"),Result)));
            ASSERT_THAT(AreEqual(42,Result));
            TestRunner->AddInfo(FString::Printf(TEXT("CurrentScriptGlobalControl: source=%s;published=1;initialized=1;Entry42=1;repeat42=1;independentOwner=1"),
                Index==0?TEXT("mutable"):TEXT("constant")));
        }
    }

};

TEST_CASE("AngelscriptBind.NativeEngine.BuilderMutableGlobalContractCoverage.CurrentScriptGlobalsInitializeAndExecuteWithIsolatedOwners", "[NativeEngine][BuilderMutableGlobalContractCoverage]")
{
	FBindFixture_BuilderMutableGlobalContractCoverageTests_BuilderMutableGlobalContractCoverage_0 FixtureInstance;
	FixtureInstance.CurrentScriptGlobalsInitializeAndExecuteWithIsolatedOwners();
}

}
#endif
