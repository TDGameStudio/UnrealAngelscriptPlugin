#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class ANGELSCRIPTRUNTIME_API FAngelscriptRuntimeModule : public FDefaultModuleImpl
{
public:
	FAngelscriptRuntimeModule();
	virtual ~FAngelscriptRuntimeModule() override;
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
