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
        // A directory watch belongs to that directory's native identity. Watch
        // its parent so deleting and recreating the configured root is visible.
        FString WatchRoot = FPaths::IsDrive(Root) ? Root : FPaths::GetPath(Root);
        if (WatchRoot.IsEmpty()) WatchRoot = Root;
        while (!IFileManager::Get().DirectoryExists(*WatchRoot))
        {
            FString Parent = FPaths::GetPath(WatchRoot);
            FPaths::NormalizeDirectoryName(Parent);
            if (Parent.IsEmpty() || Parent == WatchRoot) break;
            WatchRoot = MoveTemp(Parent);
        }
        if (WatchHandles.ContainsByPredicate([&WatchRoot](const auto& Item) { return FPaths::IsSamePath(Item.Key, WatchRoot); })) continue;
        FDelegateHandle Handle;
        if (DirectoryWatcher->RegisterDirectoryChangedCallback_Handle(WatchRoot,
            IDirectoryWatcher::FDirectoryChanged::CreateRaw(this, &FAngelscriptRuntimeSourceWatcher::OnFilesChanged),
            Handle, IDirectoryWatcher::IncludeDirectoryChanges) && Handle.IsValid())
        {
            WatchHandles.Emplace(WatchRoot, Handle);
        }
        else
        {
            UE_LOG(Angelscript, Warning, TEXT("Automatic source watching could not register %s"), *WatchRoot);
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
        bool bRelevant = Change.Action == FFileChangeData::FCA_RescanRequired;
        if (!bRelevant)
        {
            FString Path = FPaths::ConvertRelativePathToFull(Change.Filename);
            FPaths::NormalizeFilename(Path);
            const bool bDirectoryChange = Change.Action == FFileChangeData::FCA_Removed
                || (Change.Action == FFileChangeData::FCA_Added && IFileManager::Get().DirectoryExists(*Path));
            for (const FString& Input : Runtime.GetSourceRoots())
            {
                FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Input);
                FPaths::NormalizeDirectoryName(Root);
                // Ancestor watches also see siblings. Only the configured
                // source tree, or a directory containing it, can request work.
                if ((FPaths::IsUnderDirectory(Path, Root)
                        && (Path.EndsWith(TEXT(".as"), ESearchCase::IgnoreCase) || bDirectoryChange))
                    || (bDirectoryChange && FPaths::IsUnderDirectory(Root, Path)))
                {
                    bRelevant = true;
                    break;
                }
            }
        }
        if (bRelevant)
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
