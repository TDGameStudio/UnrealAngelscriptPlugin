#pragma once
#include "CoreMinimal.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "RuntimeCompilerSurfaceContractUtils.h"
namespace CompilerNamespaceExecutionUtils
{
using namespace CompilerSurfaceContractUtils;
inline bool CompileAnnotatedModuleFromMemory(FCurrentCompilerSurfaceRuntime* Fixture,FName ModuleName,const FString& Filename,const FString& Source)
{
    FAngelscriptCompileTraceSummary Summary;
    return CompileModuleWithSummary(Fixture,ECompileType::FullReload,ModuleName,Filename,Source,true,Summary);
}
inline bool ExecuteIntFunction(FCurrentCompilerSurfaceRuntime* Fixture,FName ModuleName,const FString& Declaration,int32& Out)
{return CompilerSurfaceContractUtils::ExecuteIntFunction(Fixture,FString(),ModuleName,Declaration,Out);}
}
#endif
