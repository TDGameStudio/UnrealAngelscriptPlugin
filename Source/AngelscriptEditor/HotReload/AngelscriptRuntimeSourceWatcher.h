#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "IDirectoryWatcher.h"

class FAngelscriptRuntime;

/** Watches one explicit Runtime owner's configured sources without a legacy Engine. */
class ANGELSCRIPTEDITOR_API FAngelscriptRuntimeSourceWatcher final
{
public:
    explicit FAngelscriptRuntimeSourceWatcher(FAngelscriptRuntime& InRuntime);
    ~FAngelscriptRuntimeSourceWatcher();
    FAngelscriptRuntimeSourceWatcher(const FAngelscriptRuntimeSourceWatcher&) = delete;
    FAngelscriptRuntimeSourceWatcher& operator=(const FAngelscriptRuntimeSourceWatcher&) = delete;

private:
    FAngelscriptRuntime& Runtime;
    IDirectoryWatcher* DirectoryWatcher = nullptr;
    TArray<TPair<FString, FDelegateHandle>> WatchHandles;
    FDelegateHandle SourceRootsHandle;
    FDelegateHandle StoppingHandle;
    FTSTicker::FDelegateHandle TickHandle;
    bool bPending = false;
    bool bStructuralDeferred = false;
    double EarliestReloadTime = 0;

    void StartWatching();
    void StopWatching();
    void OnFilesChanged(const TArray<FFileChangeData>& Changes);
    bool Tick(float DeltaTime);
};
