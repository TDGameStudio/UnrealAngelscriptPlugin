#include "HotReload/AngelscriptRuntimeSourceWatcher.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "DirectoryWatcherModule.h"
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

FAngelscriptRuntimeSourceWatcher::FAngelscriptRuntimeSourceWatcher(FAngelscriptRuntime& InRuntime)
    : Runtime(InRuntime)
{
    check(IsInGameThread());
    SourceRootsHandle = Runtime.OnSourceRootsConfigured().AddRaw(this, &FAngelscriptRuntimeSourceWatcher::StartWatching);
    StoppingHandle = Runtime.OnStopping().AddRaw(this, &FAngelscriptRuntimeSourceWatcher::StopWatching);
    TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FAngelscriptRuntimeSourceWatcher::Tick));
    StartWatching();
}

FAngelscriptRuntimeSourceWatcher::~FAngelscriptRuntimeSourceWatcher()
{
    check(IsInGameThread());
    FTSTicker::RemoveTicker(TickHandle);
    Runtime.OnSourceRootsConfigured().Remove(SourceRootsHandle);
    Runtime.OnStopping().Remove(StoppingHandle);
    StopWatching();
}

void FAngelscriptRuntimeSourceWatcher::StartWatching()
{
    check(IsInGameThread());
    if (!WatchHandles.IsEmpty() || Runtime.GetSourceRoots().IsEmpty()
        || Runtime.GetState() == EAngelscriptRuntimeState::Stopped
        || Runtime.GetState() == EAngelscriptRuntimeState::Stopping) return;
    DirectoryWatcher = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>(TEXT("DirectoryWatcher")).Get();
    if (!DirectoryWatcher)
    {
        UE_LOG(Angelscript, Warning, TEXT("Automatic source watching could not acquire DirectoryWatcher."));
        return;
    }
    for (const FString& Input : Runtime.GetSourceRoots())
    {
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Input);
        FPaths::NormalizeDirectoryName(Root);
        if (WatchHandles.ContainsByPredicate([&Root](const auto& Item) { return Item.Key.Equals(Root, ESearchCase::IgnoreCase); })) continue;
        FDelegateHandle Handle;
        if (DirectoryWatcher->RegisterDirectoryChangedCallback_Handle(Root,
            IDirectoryWatcher::FDirectoryChanged::CreateRaw(this, &FAngelscriptRuntimeSourceWatcher::OnFilesChanged),
            Handle, IDirectoryWatcher::IncludeDirectoryChanges) && Handle.IsValid())
        {
            WatchHandles.Emplace(Root, Handle);
        }
        else
        {
            UE_LOG(Angelscript, Warning, TEXT("Automatic source watching could not register %s"), *Root);
        }
    }
    UE_LOG(Angelscript, Display, TEXT("[RuntimeSourceWatch] Watching roots=%d"), WatchHandles.Num());
}

void FAngelscriptRuntimeSourceWatcher::StopWatching()
{
    check(IsInGameThread());
    bPending = false;
    bStructuralDeferred = false;
    EarliestReloadTime = 0;
    if (DirectoryWatcher && FModuleManager::Get().IsModuleLoaded(TEXT("DirectoryWatcher")))
        for (const auto& Item : WatchHandles)
            DirectoryWatcher->UnregisterDirectoryChangedCallback_Handle(Item.Key, Item.Value);
    if (!WatchHandles.IsEmpty())
    {
        UE_LOG(Angelscript, Display, TEXT("[RuntimeSourceWatch] Stopped roots=%d"), WatchHandles.Num());
    }
    WatchHandles.Reset();
    DirectoryWatcher = nullptr;
}

void FAngelscriptRuntimeSourceWatcher::OnFilesChanged(const TArray<FFileChangeData>& Changes)
{
    check(IsInGameThread());
    if (Runtime.GetState() == EAngelscriptRuntimeState::Stopped
        || Runtime.GetState() == EAngelscriptRuntimeState::Stopping) return;
    for (const auto& Change : Changes)
    {
        if (Change.Action == FFileChangeData::FCA_RescanRequired
            || Change.Filename.EndsWith(TEXT(".as"), ESearchCase::IgnoreCase)
            || Change.Action == FFileChangeData::FCA_Removed
            || (Change.Action == FFileChangeData::FCA_Added && IFileManager::Get().DirectoryExists(*Change.Filename)))
        {
            bPending = true;
            bStructuralDeferred = false;
            EarliestReloadTime = FPlatformTime::Seconds() + 0.15;
        }
    }
}

bool FAngelscriptRuntimeSourceWatcher::Tick(float DeltaTime)
{
    check(IsInGameThread());
    if (!bPending || !Runtime.HasEngineInitialization() || !Runtime.CanReloadSources()
        || FPlatformTime::Seconds() < EarliestReloadTime) return true;
    const bool bPlaying = GEditor && (GEditor->PlayWorld || GEditor->IsSimulateInEditorInProgress());
    if (bStructuralDeferred && bPlaying) return true;
    bPending = false;
    bStructuralDeferred = false;
    auto Result = Runtime.ReloadSources();
    if (Result == EAngelscriptSourceReloadResult::RequiresStructuralReload)
    {
        if (bPlaying)
        {
            bPending = true;
            bStructuralDeferred = true;
            return true;
        }
        Result = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
    }
    if (Result == EAngelscriptSourceReloadResult::NotReady)
    {
        bPending = true;
        EarliestReloadTime = FPlatformTime::Seconds() + 0.15;
    }
    else if (Result == EAngelscriptSourceReloadResult::Failed)
    {
        UE_LOG(Angelscript, Error, TEXT("Automatic source reload failed: %s"), *Runtime.GetDiagnostic());
    }
    else if (Result == EAngelscriptSourceReloadResult::Applied)
    {
        UE_LOG(Angelscript, Display, TEXT("[RuntimeSourceWatch] Applied sources=%d modules=%d"), Runtime.GetDiscoveredSourceCount(), Runtime.GetPublishedModuleCount());
    }
    return true;
}
