#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "Core/AngelscriptEngine.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace CompilerOutOfScopeCoveragePrivate
{
using FAngelscriptCompileTraceDiagnosticSummary=FAngelscriptEngine::FDiagnostic;
struct FAngelscriptCompileTraceSummary
{
    bool bUsedPreprocessor=false,bCompileSucceeded=false;ECompileResult CompileResult=ECompileResult::Error;
    TArray<FAngelscriptEngine::FDiagnostic> Diagnostics;
};
static bool CompileModuleWithSummary(FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors=false)
{
    Summary={};if(!Engine)return false;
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
    const auto Verbosity=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Verbosity);};
    Summary.CompileResult=Engine->CompileModules(Type,{Module},Compiled);
    Summary.bUsedPreprocessor=TargetPreprocessCalls>0;
    Summary.bCompileSucceeded=Summary.CompileResult==ECompileResult::FullyHandled||Summary.CompileResult==ECompileResult::PartiallyHandled;
    for(const auto& Pair:Engine->Diagnostics)Summary.Diagnostics.Append(Pair.Value.Diagnostics);
    for(const auto& Diagnostic:Summary.Diagnostics)UE_LOG(LogTemp,Display,TEXT("ActualOutOfScopeDiagnostic: row=%d;column=%d;error=%d;message=%s"),Diagnostic.Row,Diagnostic.Column,Diagnostic.bIsError,*Diagnostic.Message);
    return Summary.bCompileSucceeded;
}
	static const FAngelscriptCompileTraceDiagnosticSummary* FindErrorDiagnosticContaining(
		const TArray<FAngelscriptCompileTraceDiagnosticSummary>& Diagnostics,
		const FString& Needle)
	{
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Diagnostics)
		{
			if (Diagnostic.bIsError && Diagnostic.Message.Contains(Needle))
			{
				return &Diagnostic;
			}
		}

		return nullptr;
	}
struct FBindFixture_CompilerOutOfScopeCoverageTests_CompilerOutOfScopeCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
#if 0 // Whole original diagnostic-text contract retained;current catalog4003 uses unresolved reference.
	void OutOfScopeUseRejected()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FName ModuleName(TEXT("CompilerVariableScopesOutOfScope"));
		const FString ScriptFilename = FPaths::Combine(
			FPaths::ProjectSavedDir(),
			TEXT("NegativeCompileIsolation"),
			TEXT("CompilerVariableScopesOutOfScope.as"));
		const FString ScriptSource = TEXT(R"AS(
int Entry()
{
	{
		int Inner = 2;
	}
	return Inner;
}
)AS");

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			ScriptFilename,
			ScriptSource,
			false,
			Summary,
			true);
		const FAngelscriptCompileTraceDiagnosticSummary* Diagnostic =
			FindErrorDiagnosticContaining(Summary.Diagnostics, TEXT("is not declared"));

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should reject out-of-scope locals")));
		ASSERT_THAT(IsFalse(Summary.bCompileSucceeded, TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should report bCompileSucceeded=false")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should surface ECompileResult::Error")));
		ASSERT_THAT(IsTrue(Summary.Diagnostics.Num() > 0, TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should capture at least one diagnostic")));
		ASSERT_THAT(IsNotNull(Diagnostic, TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should surface a scope diagnostic")));
		if (Diagnostic != nullptr)
		{
			ASSERT_THAT(IsTrue(Diagnostic->Message.Contains(TEXT("Inner")), TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should keep the missing variable name in the diagnostic")));
			ASSERT_THAT(IsTrue(Diagnostic->Row > 0, TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should report a non-zero row")));
			ASSERT_THAT(IsTrue(Diagnostic->Column > 0, TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should report a non-zero column")));
		}
		ASSERT_THAT(IsTrue(!Engine.GetModuleByModuleName(ModuleName.ToString()).IsValid(), TEXT("Compiler.VariableScopes.OutOfScopeUseRejected should not leave a compiled module behind")));

		}
	}
#endif
    void CurrentDiagnosticRejectsOutOfScopeReferenceWithoutPublishing()
    {
        FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;FAngelscriptEngineScope Scope(Engine);
        const FName ModuleName(TEXT("CompilerVariableScopesOutOfScope"));
        const FString Filename=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("NegativeCompileIsolation"),TEXT("CompilerVariableScopesOutOfScope.as"));
        FAngelscriptCompileTraceSummary Summary;
        const bool Compiled=CompileModuleWithSummary(&Engine,ECompileType::SoftReloadOnly,ModuleName,Filename,TEXT(R"AS(
int Entry()
{
	{
		int Inner = 2;
	}
	return Inner;
}
)AS"),false,Summary,true);
        ASSERT_THAT(IsFalse(Compiled));ASSERT_THAT(IsFalse(Summary.bCompileSucceeded));ASSERT_THAT(IsFalse(Summary.bUsedPreprocessor));
        ASSERT_THAT(AreEqual(ECompileResult::Error,Summary.CompileResult));ASSERT_THAT(IsTrue(Summary.Diagnostics.Num()>0));
        const auto* Error=Summary.Diagnostics.FindByPredicate([](const auto& Diagnostic)
        {return Diagnostic.bIsError&&Diagnostic.Message.StartsWith(TEXT("unresolved reference 'Inner'"));});
        ASSERT_THAT(IsNotNull(Error));if(!Error)return;
        ASSERT_THAT(AreEqual(7,Error->Row));ASSERT_THAT(AreEqual(9,Error->Column));
        ASSERT_THAT(IsFalse(Engine.GetModuleByModuleName(ModuleName.ToString()).IsValid()));
        const auto Seed=Engine.GetModuleByModuleName(TEXT("RuntimeCompilationAnchor"));
        ASSERT_THAT(IsTrue(Seed.IsValid()&&Seed->ScriptModule));
        TestRunner->AddInfo(FString::Printf(TEXT("CurrentOutOfScopeContract: unresolved reference Inner at%d:%d;modulePublished=0;seedRetained=1"),Error->Row,Error->Column));
    }

};

TEST_CASE("AngelscriptBind.NativeEngine.CompilerOutOfScopeCoverage.CurrentDiagnosticRejectsOutOfScopeReferenceWithoutPublishing", "[NativeEngine][CompilerOutOfScopeCoverage]")
{
	FBindFixture_CompilerOutOfScopeCoverageTests_CompilerOutOfScopeCoverage_0 FixtureInstance;
	FixtureInstance.CurrentDiagnosticRejectsOutOfScopeReferenceWithoutPublishing();
}

}
#endif
