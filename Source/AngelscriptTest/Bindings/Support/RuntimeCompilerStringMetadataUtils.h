#pragma once
#include "CoreMinimal.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "RuntimeScriptClassCoverageUtils.h"
#include "Misc/ScopeExit.h"
namespace CompilerStringMetadataUtils
{
using namespace ScriptClassCoverageUtils;
struct FCurrentCompilerStringRuntime
{
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
    explicit FCurrentCompilerStringRuntime(FAutomationTestBase& Test):Runtime(Test){}
    FAngelscriptEngine* Start()
    {
        AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        if(!Runtime.Compile(TEXT("CompilerStringSeed"),TEXT("CompilerStringSeed.as"),TEXT("int CompilerStringSeed(){return 1;}"),Observation))return nullptr;
        return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
    }
    FString Write(const FString& Relative,const FString& Contents)
    {
        auto& Test=Runtime.Test;const FString Root=Runtime.Root/FString::Printf(TEXT("Compile-%d"),Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/Relative);
        if(!Test.TestTrue(TEXT("Original compiler string source stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original compiler string source directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original compiler string source reaches disk"),FFileHelper::SaveStringToFile(Contents,*Path)))return FString();
        return Path;
    }
};
struct FAngelscriptCompileTraceDiagnosticSummary
{
    FString Section;int32 Row=0;int32 Column=0;bool bIsError=false;bool bIsInfo=false;FString Message;
};
struct FAngelscriptCompileTraceSummary
{
    bool bUsedPreprocessor=false;bool bCompileSucceeded=false;ECompileResult CompileResult=ECompileResult::Error;
    int32 ModuleDescCount=0;int32 CompiledModuleCount=0;TArray<FString> ModuleNames;
    TArray<FAngelscriptCompileTraceDiagnosticSummary> Diagnostics;
};
inline bool CompileModuleWithSummary(FCurrentCompilerStringRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors=false)
{
    Summary=FAngelscriptCompileTraceSummary();if(!Fixture)return false;auto& Test=Fixture->Runtime.Test;
    if(!Test.TestEqual(TEXT("Original compiler string case requests full publication"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original compiler string case requests preprocessing"),UsePreprocessor))return false;
    const FString Path=Fixture->Write(Filename,Source);if(Path.IsEmpty())return false;
    auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());Owner->ResetDiagnostics();int32 Observed=0;
    const auto Hook=FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
    {
        if(Event.Type!=EAngelscriptCompilationEventType::PreprocessPostProcessCode)return;
        const auto& Actual=Event.PreprocessorSummary;
        for(const auto& File:Actual.Files)
            if(FPaths::IsSamePath(File.AbsoluteFilename,Path)&&File.ModuleName==ModuleName.ToString()
                &&File.ProcessedCodeCharacterCount>0&&Actual.Stage==EAngelscriptPreprocessorSummaryStage::PostProcessCode)
            {Summary.bUsedPreprocessor=true;++Observed;Summary.ModuleNames.AddUnique(File.ModuleName);}
    });
    ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
    const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
    const auto Reload=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural);
    Summary.bCompileSucceeded=Reload==EAngelscriptSourceReloadResult::Applied;
    Summary.CompileResult=Summary.bCompileSucceeded?ECompileResult::FullyHandled:ECompileResult::Error;
    Summary.ModuleDescCount=Summary.ModuleNames.Num();
    for(const FString& Name:Summary.ModuleNames)
    {const auto Module=Owner->GetModuleByModuleName(Name);if(Module.IsValid()&&Module->ScriptModule)++Summary.CompiledModuleCount;}
    for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)
        Summary.Diagnostics.Add({Pair.Key,D.Row,D.Column,D.bIsError,D.bIsInfo,D.Message});
    if(Summary.Diagnostics.IsEmpty()&&!Fixture->Runtime.CompiledOwner->GetDiagnostic().IsEmpty())
        Summary.Diagnostics.Add({Path,0,0,!Summary.bCompileSucceeded,false,Fixture->Runtime.CompiledOwner->GetDiagnostic()});
    Test.TestEqual(TEXT("Complete original compiler string file actually preprocesses once"),Observed,1);
    return Summary.bCompileSucceeded;
}
inline bool ExecuteIntFunction(FCurrentCompilerStringRuntime* Fixture,const FString& Filename,FName ModuleName,const FString& Declaration,int32& Out)
{return Fixture&&AngelscriptPreprocessorTestUtils::ExecuteIntFunction(&Fixture->Runtime,Filename,ModuleName,Declaration,Out);}
}
#endif
