#pragma once
#include "CoreMinimal.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "RuntimeScriptClassCoverageUtils.h"
#include "Misc/ScopeExit.h"
namespace CompilerReflectionSpecifierUtils
{
using namespace ScriptClassCoverageUtils;
struct FCurrentCompilerSpecifierRuntime
{
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
    explicit FCurrentCompilerSpecifierRuntime(FAutomationTestBase& Test):Runtime(Test){}
    FAngelscriptEngine* Start()
    {
        AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        if(!Runtime.Compile(TEXT("CompilerSpecifierSeed"),TEXT("CompilerSpecifierSeed.as"),TEXT("int CompilerSpecifierSeed(){return 1;}"),Observation))return nullptr;
        return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
    }
};
inline bool CompileModuleWithResult(FCurrentCompilerSpecifierRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,ECompileResult& Result)
{
    Result=ECompileResult::Error;if(!Fixture)return false;auto& Test=Fixture->Runtime.Test;
    if(!Test.TestEqual(TEXT("Original reflection specifier requests full publication"),Type,ECompileType::FullReload))return false;
    const FString Root=Fixture->Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture->Runtime.CompileIndex);
    const FString Path=FPaths::ConvertRelativePathToFull(Root/Filename);
    if(!Test.TestTrue(TEXT("Original reflection specifier path stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
        ||!Test.TestTrue(TEXT("Original reflection specifier directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
        ||!Test.TestTrue(TEXT("Complete original reflection specifier source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
    int32 Observed=0;
    const FDelegateHandle Hook=FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
    {
        if(Event.Type!=EAngelscriptCompilationEventType::PreprocessPostProcessCode)return;
        const auto& Actual=Event.PreprocessorSummary;
        for(const auto& File:Actual.Files)
            if(FPaths::IsSamePath(File.AbsoluteFilename,Path)&&File.ModuleName==ModuleName.ToString()
                &&File.ProcessedCodeCharacterCount>0&&Actual.Stage==EAngelscriptPreprocessorSummaryStage::PostProcessCode)++Observed;
    });
    ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
    const auto Reload=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural);
    if(Reload!=EAngelscriptSourceReloadResult::Applied){Test.AddInfo(Fixture->Runtime.CompiledOwner->GetDiagnostic());return false;}
    if(!Test.TestEqual(TEXT("Original reflection source actually preprocesses once"),Observed,1))return false;
    auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());
    const auto Module=Owner?Owner->GetModuleByModuleName(ModuleName.ToString()):nullptr;
    if(!Test.TestTrue(TEXT("Original reflection module is actually published"),Module.IsValid()&&Module->ScriptModule))return false;
    Result=ECompileResult::FullyHandled;return true;
}
}
#endif
