#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/CriticalSection.h"
#include "Tasks/Task.h"
#include "Templates/Atomic.h"
#include "Templates/SharedPointer.h"

enum class EAngelscriptAsyncReloadTickOutcome : uint8
{
	Idle,
	WaitingForDebounce,
	CompilingInBackground,
	DeferredWaitingForSafePoint,
	DiscardedStaleCandidate,
	NoChanges,
	CompileFailed,
	Committed,
	CommitFailed,
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptAsyncReloadCandidate
{
	uint64 SourceRevision = 0;
	bool bCancelled = false;
	bool bNoChanges = false;
	bool bCompileSucceeded = false;
	bool bRequiresStructural = false;
	FString Diagnostic;
	double BackgroundDurationSeconds = 0.0;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptAsyncReloadConfig
{
	TFunction<FAngelscriptAsyncReloadCandidate(uint64 Revision, const TSharedRef<TAtomic<bool>, ESPMode::ThreadSafe>& CancelFlag)> PrepareCandidate;
	TFunction<bool(bool bRequiresStructural)> CanCommitAtSafePoint;
	TFunction<EAngelscriptSourceReloadResult(const FAngelscriptAsyncReloadCandidate& Candidate)> CommitCandidate;
	TFunction<void(EAngelscriptAsyncReloadTickOutcome Outcome, const FAngelscriptAsyncReloadCandidate& Candidate)> OnOutcome;
	bool bUseBackgroundTask = true;
};

/**
 * Two-stage async HotReload coordinator:
 * - Stage A runs disk read, hashing, preprocessing, and candidate validation off-GameThread.
 * - Stage B commits accepted candidates on GameThread safe points (outside VM execution and PIE for structural reloads).
 * Designed with injectable callbacks so every cancellation, debounce, and PIE-deferral edge case can be unit-tested deterministically.
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptAsyncReloadCoordinator final
{
public:
	explicit FAngelscriptAsyncReloadCoordinator(FAngelscriptAsyncReloadConfig InConfig);
	~FAngelscriptAsyncReloadCoordinator();
	FAngelscriptAsyncReloadCoordinator(const FAngelscriptAsyncReloadCoordinator&) = delete;
	FAngelscriptAsyncReloadCoordinator& operator=(const FAngelscriptAsyncReloadCoordinator&) = delete;

	uint64 NotifySourceChanged(double NowSeconds, double DebounceSeconds = 0.15);
	EAngelscriptAsyncReloadTickOutcome Tick(double NowSeconds);
	void CancelAll();

	uint64 GetLatestRevision() const { return LatestRevision; }
	bool IsBackgroundTaskRunning() const { return bBackgroundInFlight.Load(); }
	bool HasDeferredCandidate() const { return DeferredCandidate.IsSet(); }

private:
	void LaunchBackgroundPrepare(uint64 Revision);
	EAngelscriptAsyncReloadTickOutcome TryCommitOrDefer(FAngelscriptAsyncReloadCandidate&& Candidate);

	FAngelscriptAsyncReloadConfig Config;
	uint64 LatestRevision = 0;
	bool bPendingDispatch = false;
	double EarliestDispatchTime = 0.0;

	TAtomic<bool> bBackgroundInFlight{false};
	TSharedPtr<TAtomic<bool>, ESPMode::ThreadSafe> ActiveCancelFlag;
	UE::Tasks::FTask ActiveTask;

	mutable FCriticalSection CompletedLock;
	TOptional<FAngelscriptAsyncReloadCandidate> CompletedCandidate;
	TOptional<FAngelscriptAsyncReloadCandidate> DeferredCandidate;
};
