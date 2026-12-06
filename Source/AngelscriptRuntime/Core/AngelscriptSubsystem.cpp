#include "Core/AngelscriptSubsystem.h"
#include "Core/AngelscriptAsyncReloadCoordinator.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "Core/AngelscriptSourceProvider.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"
#if WITH_EDITOR
#include "Editor.h"
#include "Editor/EditorEngine.h"
#endif

UAngelscriptSubsystem::UAngelscriptSubsystem() = default;

UAngelscriptSubsystem::~UAngelscriptSubsystem()
{
	if (AsyncReloadCoordinator)
	{
		AsyncReloadCoordinator->CancelAll();
		AsyncReloadCoordinator.Reset();
	}
	if (Engine)
	{
		Engine->Stop();
		Engine.Reset();
	}
}

bool UAngelscriptSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsUnreachable() && Super::ShouldCreateSubsystem(Outer);
}

void UAngelscriptSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Engine = MakeUnique<FAngelscriptEngine>();
	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.SourceRoots = GetDefault<UAngelscriptSettings>()->RuntimeSourceRoots;
	Engine->Start(Request);

	UE_LOG(Angelscript, Display,
		TEXT("[SubsystemStartup] state=%d sources=%d modules=%d engineInitialized=%d: %s"),
		int32(Engine->GetState()),
		Engine->GetDiscoveredSourceCount(),
		Engine->GetPublishedModuleCount(),
		Engine->HasEngineInitialization(),
		*Engine->GetDiagnostic());

	FAngelscriptAsyncReloadConfig ReloadConfig;
	ReloadConfig.bUseBackgroundTask = true;
	ReloadConfig.PrepareCandidate = [this](uint64 Revision, const TSharedRef<TAtomic<bool>, ESPMode::ThreadSafe>& CancelFlag)
	{
		FAngelscriptAsyncReloadCandidate Candidate;
		Candidate.SourceRevision = Revision;
		if (!Engine || CancelFlag->Load())
		{
			Candidate.bCancelled = true;
			return Candidate;
		}
		// Off-GameThread Stage A: scan disk sources and run TLS-free preprocessor check
		// so syntax/preprocessor errors never stall GameThread or mutate UObjects.
		const TArray<FString> Roots = Engine->GetSourceRoots();
		FAngelscriptDiskSourceProvider DiskProvider;
		TArray<FAngelscriptSourceRoot> SourceRoots;
		for (const FString& Input : Roots)
		{
			const FString FullRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Input);
			if (!IFileManager::Get().DirectoryExists(*FullRoot))
			{
				Candidate.bCompileSucceeded = false;
				Candidate.Diagnostic = TEXT("Source directory does not exist: ") + FullRoot;
				return Candidate;
			}
			SourceRoots.Add(FAngelscriptSourceRoot::FromGameRoot(FullRoot));
		}
		if (CancelFlag->Load())
		{
			Candidate.bCancelled = true;
			return Candidate;
		}

		TArray<FAngelscriptSource> Sources;
		DiskProvider.FindSources(SourceRoots, false, false, Sources);
		Sources.Sort([](const FAngelscriptSource& A, const FAngelscriptSource& B) { return A.Path < B.Path; });
		for (FAngelscriptSource& Source : Sources)
		{
			if (CancelFlag->Load())
			{
				Candidate.bCancelled = true;
				return Candidate;
			}
			FString Text;
			if (!DiskProvider.LoadSourceText(Source, Text))
			{
				Candidate.bCompileSucceeded = false;
				Candidate.Diagnostic = TEXT("Could not read Runtime source: ") + Source.AbsoluteFilename;
				return Candidate;
			}
			Source.SourceText = FUtf8String(Text);
			Source.bHasSourceText = true;
		}

		if (Sources.IsEmpty())
		{
			Candidate.bCompileSucceeded = true;
			Candidate.bRequiresStructural = true;
			return Candidate;
		}

		FAngelscriptPreprocessorContext PreContext = FAngelscriptPreprocessorContext::CreateFromEngine(*Engine);
		TArray<FString> BgDiagnostics;
		FCriticalSection BgDiagLock;
		PreContext.DiagnosticSink = [&BgDiagnostics, &BgDiagLock](const FString& File, const FAngelscriptEngine::FDiagnostic& Diag)
		{
			if (Diag.bIsError)
			{
				FScopeLock Lock(&BgDiagLock);
				BgDiagnostics.Add(FString::Printf(TEXT("%s(%d:%d): %s"), *File, Diag.Row, Diag.Column, *Diag.Message));
			}
		};
		PreContext.StaticNameInterner = [](const FName&) { return 0; };

		FAngelscriptPreprocessor Preprocessor(PreContext);
		Preprocessor.SetSourceProvider(&DiskProvider);
		for (const FAngelscriptSource& Source : Sources)
		{
			Preprocessor.AddSource(Source);
		}
		if (!Preprocessor.Preprocess())
		{
			Candidate.bCompileSucceeded = false;
			Candidate.Diagnostic = TEXT("Async preprocess failed: ") + FString::Join(BgDiagnostics, TEXT("\n"));
			return Candidate;
		}

		Candidate.bCompileSucceeded = true;
		return Candidate;
	};
	ReloadConfig.CanCommitAtSafePoint = [this](bool bRequiresStructural)
	{
		if (!Engine || !Engine->CanReloadSources())
		{
			return false;
		}
#if WITH_EDITOR
		if (bRequiresStructural && GEditor && (GEditor->PlayWorld || GEditor->IsSimulateInEditorInProgress()))
		{
			return false;
		}
#endif
		return true;
	};
	ReloadConfig.CommitCandidate = [this](const FAngelscriptAsyncReloadCandidate& Candidate)
	{
		if (!Engine)
		{
			return EAngelscriptSourceReloadResult::NotReady;
		}
		const EAngelscriptSourceReloadMode Mode = Candidate.bRequiresStructural
			? EAngelscriptSourceReloadMode::Structural
			: EAngelscriptSourceReloadMode::Compatible;
		return Engine->ReloadSources(Mode);
	};
	ReloadConfig.OnOutcome = [this](EAngelscriptAsyncReloadTickOutcome Outcome, const FAngelscriptAsyncReloadCandidate& Candidate)
	{
		if (Outcome == EAngelscriptAsyncReloadTickOutcome::CompileFailed || Outcome == EAngelscriptAsyncReloadTickOutcome::CommitFailed)
		{
			const FString& Msg = !Candidate.Diagnostic.IsEmpty() ? Candidate.Diagnostic : (Engine ? Engine->GetDiagnostic() : FString());
			UE_LOG(Angelscript, Error, TEXT("[AsyncHotReload] Failed (rev=%llu): %s"), Candidate.SourceRevision, *Msg);
		}
		else if (Outcome == EAngelscriptAsyncReloadTickOutcome::Committed && Engine)
		{
			UE_LOG(Angelscript, Display, TEXT("[AsyncHotReload] Applied (rev=%llu, bg=%.2fms) sources=%d modules=%d"),
				Candidate.SourceRevision, Candidate.BackgroundDurationSeconds * 1000.0,
				Engine->GetDiscoveredSourceCount(), Engine->GetPublishedModuleCount());
		}
	};
	AsyncReloadCoordinator = MakeUnique<FAngelscriptAsyncReloadCoordinator>(MoveTemp(ReloadConfig));

	OnSubsystemInitialized().Broadcast(*this);
}

void UAngelscriptSubsystem::Deinitialize()
{
	OnSubsystemDeinitializing().Broadcast(*this);
	if (AsyncReloadCoordinator)
	{
		AsyncReloadCoordinator->CancelAll();
		AsyncReloadCoordinator.Reset();
	}
	if (Engine)
	{
		Engine->Stop();
		Engine.Reset();
	}
	Super::Deinitialize();
}

UWorld* UAngelscriptSubsystem::GetTickableGameObjectWorld() const
{
	return nullptr;
}

ETickableTickType UAngelscriptSubsystem::GetTickableTickType() const
{
	return IsTemplate() ? ETickableTickType::Never : FTickableGameObject::GetTickableTickType();
}

bool UAngelscriptSubsystem::IsAllowedToTick() const
{
	return !IsTemplate() && Engine && (Engine->CanTick() || (AsyncReloadCoordinator && Engine->CanReloadSources()));
}

bool UAngelscriptSubsystem::IsTickableInEditor() const
{
	return true;
}

bool UAngelscriptSubsystem::IsTickableWhenPaused() const
{
	return true;
}

void UAngelscriptSubsystem::Tick(float DeltaTime)
{
	if (AsyncReloadCoordinator)
	{
		AsyncReloadCoordinator->Tick(FPlatformTime::Seconds());
	}
	if (Engine && Engine->CanTick())
	{
		Engine->Tick(DeltaTime);
	}
}

void UAngelscriptSubsystem::NotifySourcesChanged(double DebounceSeconds)
{
	if (AsyncReloadCoordinator && FAngelscriptThreadingPolicy::ShouldUseAsyncHotReload())
	{
		AsyncReloadCoordinator->NotifySourceChanged(FPlatformTime::Seconds(), DebounceSeconds);
	}
}

TStatId UAngelscriptSubsystem::GetStatId() const
{
	return GetStatID();
}

EAngelscriptSourceReloadResult UAngelscriptSubsystem::ReloadSources(EAngelscriptSourceReloadMode Mode)
{
	if (!Engine)
	{
		return EAngelscriptSourceReloadResult::NotReady;
	}
	return Engine->ReloadSources(Mode);
}

EAngelscriptRuntimeReloadRequestStatus UAngelscriptSubsystem::RequestRuntimeReload()
{
	return Engine && Engine->GetState() != EAngelscriptEngineState::Stopped
		? EAngelscriptRuntimeReloadRequestStatus::Disabled
		: EAngelscriptRuntimeReloadRequestStatus::ShuttingDown;
}

UAngelscriptSubsystem* UAngelscriptSubsystem::Get()
{
	return GEngine ? GEngine->GetEngineSubsystem<UAngelscriptSubsystem>() : nullptr;
}

FAngelscriptEngine* UAngelscriptSubsystem::GetPrimaryEngine()
{
	UAngelscriptSubsystem* Subsystem = Get();
	return Subsystem ? Subsystem->GetEngine() : nullptr;
}

FOnAngelscriptSubsystemLifecycle& UAngelscriptSubsystem::OnSubsystemInitialized()
{
	static FOnAngelscriptSubsystemLifecycle Delegate;
	return Delegate;
}

FOnAngelscriptSubsystemLifecycle& UAngelscriptSubsystem::OnSubsystemDeinitializing()
{
	static FOnAngelscriptSubsystemLifecycle Delegate;
	return Delegate;
}
