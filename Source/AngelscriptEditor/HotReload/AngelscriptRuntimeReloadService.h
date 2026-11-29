#pragma once

#include "Runtime/AngelscriptRuntimeReloadService.h"

class FAngelscriptRuntimeReloadService final : public IAngelscriptRuntimeReloadService
{
public:
    TUniquePtr<IAngelscriptRuntimeReloadSession> BeginReload(
        FAngelscriptEngine& Context, FString& Diagnostic) override;
    void NotifyRuntimeStopped(UPackage* ScriptPackage) override;
};
