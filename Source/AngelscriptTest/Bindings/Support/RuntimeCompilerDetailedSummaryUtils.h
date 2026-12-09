#pragma once
#include "CoreMinimal.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "RuntimeScriptClassCoverageUtils.h"
#include "Misc/ScopeExit.h"
namespace CompilerDetailedSummaryUtils
{
using namespace ScriptClassCoverageUtils;
struct FCurrentCompilerDetailedRuntime
{
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
    explicit FCurrentCompilerDetailedRuntime(FAutomationTestBase& Test):Runtime(Test){}
    FAngelscriptEngine* Start()
    {
        AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        if(!Runtime.Compile(TEXT("CompilerDetailedSeed"),TEXT("CompilerDetailedSeed.as"),TEXT("int CompilerDetailedSeed(){return 1;}"),Observation))return nullptr;
        return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
    }
    FString Write(const FString& Relative,const FString& Source)
    {
        auto& Test=Runtime.Test;const FString Root=Runtime.Root/FString::Printf(TEXT("Compile-%d"),Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/Relative);
        if(!Test.TestTrue(TEXT("Original compiler file stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original compiler fixture directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original compiler source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return FString();
        return Path;
    }
};
struct FAngelscriptCompileTraceSummary
{
    bool bUsedPreprocessor=false;
    bool bCompileSucceeded=false;
    ECompileResult CompileResult=ECompileResult::Error;
    TArray<AngelscriptPreprocessorTestUtils::FCompileDiagnosticObservation> Diagnostics;
};
inline bool CompileModuleWithSummary(FCurrentCompilerDetailedRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors=false)
{
    Summary=FAngelscriptCompileTraceSummary();if(!Fixture)return false;auto& Test=Fixture->Runtime.Test;
    if(!Test.TestEqual(TEXT("Original detailed compiler case requests full publication"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original detailed compiler case requests preprocessing"),UsePreprocessor))return false;
    const FString Path=Fixture->Write(Filename,Source);if(Path.IsEmpty())return false;
    auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());Owner->ResetDiagnostics();
    int32 Observed=0;TArray<FString> ActualModules;
    const FDelegateHandle Hook=FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
    {
        if(Event.Type!=EAngelscriptCompilationEventType::PreprocessPostProcessCode)return;
        const auto& Actual=Event.PreprocessorSummary;
        for(const auto& File:Actual.Files)
            if(FPaths::IsSamePath(File.AbsoluteFilename,Path)&&File.ProcessedCodeCharacterCount>0
                &&Actual.Stage==EAngelscriptPreprocessorSummaryStage::PostProcessCode)
            {Summary.bUsedPreprocessor=true;++Observed;ActualModules.AddUnique(File.ModuleName);}
    });
    ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
    const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
    const auto Reload=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural);
    Summary.bCompileSucceeded=Reload==EAngelscriptSourceReloadResult::Applied;
    Summary.CompileResult=Summary.bCompileSucceeded?ECompileResult::FullyHandled:ECompileResult::Error;
    for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)Summary.Diagnostics.Add({D.Message,D.bIsError});
    if(Summary.Diagnostics.IsEmpty()&&!Fixture->Runtime.CompiledOwner->GetDiagnostic().IsEmpty())Summary.Diagnostics.Add({Fixture->Runtime.CompiledOwner->GetDiagnostic(),!Summary.bCompileSucceeded});
    Test.TestEqual(TEXT("Original detailed compiler source actually preprocesses once"),Observed,1);
    Test.TestEqual(TEXT("Original source produces one observed actual module"),ActualModules.Num(),1);
    Test.AddInfo(TEXT("OriginalCompilerRequestedModule: ")+ModuleName.ToString());
    // Legacy preprocessed BuildModulesForSummary derived the actual module
    // from Filename. Keep that behavior when the diagnostic ModuleName alias
    // differs from the original nested source path (the naming case).
    const auto Published=Owner->GetModuleByFilenameOrModuleName(Path,ModuleName.ToString());
    Test.TestTrue(TEXT("Actual source-derived compiler module is published"),Published.IsValid()&&Published->ScriptModule);
    return Summary.bCompileSucceeded;
}
}
#endif
