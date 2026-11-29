#pragma once

#include "CoreMinimal.h"
#include "Features/IModularFeature.h"
#include "Templates/UniquePtr.h"

struct FAngelscriptEngine;
class UPackage;

/** One synchronous reload attempt. Destruction detaches its engine callbacks. */
class IAngelscriptRuntimeReloadSession
{
public:
    virtual ~IAngelscriptRuntimeReloadSession() = default;
};

/** Editor-owned object/Blueprint replacement, without an Editor dependency in Runtime. */
class IAngelscriptRuntimeReloadService : public IModularFeature
{
public:
    static FName GetFeatureName() { return TEXT("AngelscriptRuntimeReload"); }
    virtual ~IAngelscriptRuntimeReloadService() = default;
    virtual TUniquePtr<IAngelscriptRuntimeReloadSession> BeginReload(
        FAngelscriptEngine& Context, FString& Diagnostic) = 0;
    virtual void NotifyRuntimeStopped(UPackage* ScriptPackage) {}
};
