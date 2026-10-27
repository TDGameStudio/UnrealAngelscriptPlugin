#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FAngelscriptRuntime;

class ANGELSCRIPTRUNTIME_API FAngelscriptRuntimeModule : public FDefaultModuleImpl
{
public:
	FAngelscriptRuntimeModule();
	virtual ~FAngelscriptRuntimeModule() override;
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	static FAngelscriptRuntime* GetRuntime();

private:
	TUniquePtr<FAngelscriptRuntime> Runtime;
	FDelegateHandle LoadingPhaseHandle;
	FDelegateHandle EngineInitHandle;
	FDelegateHandle EnginePreExitHandle;
};
