#pragma once
#include "CoreMinimal.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "RuntimeCompilerStringMetadataUtils.h"
#include "Misc/ScopeExit.h"
namespace CompilerSurfaceContractUtils
{
using namespace ScriptClassCoverageUtils;
using FAngelscriptCompileTraceSummary=CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using FAngelscriptCompileTraceDiagnosticSummary=CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
struct FCurrentCompilerSurfaceRuntime : CompilerStringMetadataUtils::FCurrentCompilerStringRuntime
{
    explicit FCurrentCompilerSurfaceRuntime(FAutomationTestBase& Test):FCurrentCompilerStringRuntime(Test){}
};
inline bool CompileModuleWithSummary(FCurrentCompilerSurfaceRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors=false)
{
    if(!Fixture)return false;auto& Test=Fixture->Runtime.Test;
    if(Type==ECompileType::SoftReloadOnly)
    {
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());
        const auto Published=Owner->GetModuleByModuleName(ModuleName.ToString());
        if(!Test.TestFalse(TEXT("Legacy soft request is first publication of this original file"),Published.IsValid()))return false;
        Test.AddInfo(TEXT("OriginalCompilerSurfaceRequest: SoftReloadOnlyInitialModule;actual disk publication uses Structural"));
    }
    else if(!Test.TestEqual(TEXT("Original compiler surface request is full publication"),Type,ECompileType::FullReload))return false;
    return CompilerStringMetadataUtils::CompileModuleWithSummary(Fixture,ECompileType::FullReload,ModuleName,Filename,Source,UsePreprocessor,Summary,SuppressErrors);
}
inline bool ExecuteIntFunction(FCurrentCompilerSurfaceRuntime* Fixture,const FString& Filename,FName ModuleName,const FString& Declaration,int32& Out)
{return Fixture&&AngelscriptPreprocessorTestUtils::ExecuteIntFunction(&Fixture->Runtime,Filename,ModuleName,Declaration,Out);}
}
#endif
