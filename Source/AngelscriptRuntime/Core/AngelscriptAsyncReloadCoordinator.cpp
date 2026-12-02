#include "Core/AngelscriptAsyncReloadCoordinator.h"

#include "HAL/PlatformTime.h"

FAngelscriptAsyncReloadCoordinator::FAngelscriptAsyncReloadCoordinator(FAngelscriptAsyncReloadConfig InConfig)
	: Config(MoveTemp(InConfig))
{
}

FAngelscriptAsyncReloadCoordinator::~FAngelscriptAsyncReloadCoordinator()
{
	CancelAll();
}

uint64 FAngelscriptAsyncReloadCoordinator::NotifySourceChanged(double NowSeconds, double DebounceSeconds)
{
	check(IsInGameThread());
	++LatestRevision;
	bPendingDispatch = true;
	EarliestDispatchTime = NowSeconds + FMath::Max(0.0, DebounceSeconds);

	// Supersede any deferred candidate waiting for PIE/VM safe point.
	DeferredCandidate.Reset();

	if (ActiveCancelFlag.IsValid())
	{
		ActiveCancelFlag->Store(true);
	}
	return LatestRevision;
}

void FAngelscriptAsyncReloadCoordinator::LaunchBackgroundPrepare(uint64 Revision)
{
	if (!Config.PrepareCandidate)
	{
		return;
	}

	bPendingDispatch = false;
	ActiveCancelFlag = MakeShared<TAtomic<bool>, ESPMode::ThreadSafe>(false);

	if (!Config.bUseBackgroundTask)
	{
		const double StartSeconds = FPlatformTime::Seconds();
		FAngelscriptAsyncReloadCandidate Candidate = Config.PrepareCandidate(Revision, ActiveCancelFlag.ToSharedRef());
		Candidate.SourceRevision = Revision;
		Candidate.BackgroundDurationSeconds = FPlatformTime::Seconds() - StartSeconds;
		{
			FScopeLock Lock(&CompletedLock);
			CompletedCandidate = MoveTemp(Candidate);
		}
		return;
	}

	bBackgroundInFlight.Store(true);
	TSharedRef<TAtomic<bool>, ESPMode::ThreadSafe> CancelFlag = ActiveCancelFlag.ToSharedRef();
	auto PrepareFn = Config.PrepareCandidate;

	ActiveTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [this, Revision, CancelFlag, PrepareFn = MoveTemp(PrepareFn)]()
	{
		const double StartSeconds = FPlatformTime::Seconds();
		FAngelscriptAsyncReloadCandidate Candidate = PrepareFn(Revision, CancelFlag);
		Candidate.SourceRevision = Revision;
		Candidate.BackgroundDurationSeconds = FPlatformTime::Seconds() - StartSeconds;
		{
			FScopeLock Lock(&CompletedLock);
			CompletedCandidate = MoveTemp(Candidate);
		}
		bBackgroundInFlight.Store(false);
	});
}

EAngelscriptAsyncReloadTickOutcome FAngelscriptAsyncReloadCoordinator::TryCommitOrDefer(
	FAngelscriptAsyncReloadCandidate&& Candidate)
{
	if (Candidate.bCancelled || Candidate.SourceRevision != LatestRevision)
	{
		if (Config.OnOutcome)
		{
			Config.OnOutcome(EAngelscriptAsyncReloadTickOutcome::DiscardedStaleCandidate, Candidate);
		}
		return EAngelscriptAsyncReloadTickOutcome::DiscardedStaleCandidate;
	}

	if (Candidate.bNoChanges)
	{
		if (Config.OnOutcome)
		{
			Config.OnOutcome(EAngelscriptAsyncReloadTickOutcome::NoChanges, Candidate);
		}
		return EAngelscriptAsyncReloadTickOutcome::NoChanges;
	}

	if (!Candidate.bCompileSucceeded)
	{
		if (Config.OnOutcome)
		{
			Config.OnOutcome(EAngelscriptAsyncReloadTickOutcome::CompileFailed, Candidate);
		}
		return EAngelscriptAsyncReloadTickOutcome::CompileFailed;
	}

	const bool bCanCommit = !Config.CanCommitAtSafePoint || Config.CanCommitAtSafePoint(Candidate.bRequiresStructural);
	if (!bCanCommit)
	{
		DeferredCandidate = MoveTemp(Candidate);
		return EAngelscriptAsyncReloadTickOutcome::DeferredWaitingForSafePoint;
	}

	EAngelscriptSourceReloadResult Result = EAngelscriptSourceReloadResult::Applied;
	if (Config.CommitCandidate)
	{
		Result = Config.CommitCandidate(Candidate);
	}

	if (Result == EAngelscriptSourceReloadResult::RequiresStructuralReload && !Candidate.bRequiresStructural)
	{
		Candidate.bRequiresStructural = true;
		const bool bCanCommitStructural = !Config.CanCommitAtSafePoint || Config.CanCommitAtSafePoint(true);
		if (!bCanCommitStructural)
		{
			DeferredCandidate = MoveTemp(Candidate);
			return EAngelscriptAsyncReloadTickOutcome::DeferredWaitingForSafePoint;
		}
		if (Config.CommitCandidate)
		{
			Result = Config.CommitCandidate(Candidate);
		}
	}

	if (Result == EAngelscriptSourceReloadResult::NotReady)
	{
		DeferredCandidate = MoveTemp(Candidate);
		return EAngelscriptAsyncReloadTickOutcome::DeferredWaitingForSafePoint;
	}

	const EAngelscriptAsyncReloadTickOutcome FinalOutcome =
		(Result == EAngelscriptSourceReloadResult::Applied || Result == EAngelscriptSourceReloadResult::NoChanges)
			? EAngelscriptAsyncReloadTickOutcome::Committed
			: EAngelscriptAsyncReloadTickOutcome::CommitFailed;
	if (Config.OnOutcome)
	{
		Config.OnOutcome(FinalOutcome, Candidate);
	}
	return FinalOutcome;
}

EAngelscriptAsyncReloadTickOutcome FAngelscriptAsyncReloadCoordinator::Tick(double NowSeconds)
{
	check(IsInGameThread());

	TOptional<FAngelscriptAsyncReloadCandidate> ReadyCandidate;
	{
		FScopeLock Lock(&CompletedLock);
		if (CompletedCandidate.IsSet())
		{
			ReadyCandidate = MoveTemp(CompletedCandidate);
			CompletedCandidate.Reset();
		}
	}

	if (ReadyCandidate.IsSet())
	{
		const EAngelscriptAsyncReloadTickOutcome Outcome = TryCommitOrDefer(MoveTemp(ReadyCandidate.GetValue()));
		if (Outcome != EAngelscriptAsyncReloadTickOutcome::DiscardedStaleCandidate)
		{
			return Outcome;
		}
	}

	if (DeferredCandidate.IsSet())
	{
		FAngelscriptAsyncReloadCandidate Pending = MoveTemp(DeferredCandidate.GetValue());
		DeferredCandidate.Reset();
		const EAngelscriptAsyncReloadTickOutcome Outcome = TryCommitOrDefer(MoveTemp(Pending));
		if (Outcome != EAngelscriptAsyncReloadTickOutcome::DiscardedStaleCandidate)
		{
			return Outcome;
		}
	}

	if (bBackgroundInFlight.Load())
	{
		return EAngelscriptAsyncReloadTickOutcome::CompilingInBackground;
	}

	if (bPendingDispatch)
	{
		if (NowSeconds < EarliestDispatchTime)
		{
			return EAngelscriptAsyncReloadTickOutcome::WaitingForDebounce;
		}
		LaunchBackgroundPrepare(LatestRevision);
		if (!Config.bUseBackgroundTask)
		{
			// Synchronous mode completed immediately; consume right away.
			return Tick(NowSeconds);
		}
		return EAngelscriptAsyncReloadTickOutcome::CompilingInBackground;
	}

	return EAngelscriptAsyncReloadTickOutcome::Idle;
}

void FAngelscriptAsyncReloadCoordinator::CancelAll()
{
	check(IsInGameThread());
	bPendingDispatch = false;
	DeferredCandidate.Reset();
	if (ActiveCancelFlag.IsValid())
	{
		ActiveCancelFlag->Store(true);
	}
	if (ActiveTask.IsValid())
	{
		ActiveTask.Wait();
		ActiveTask = UE::Tasks::FTask();
	}
	bBackgroundInFlight.Store(false);
	{
		FScopeLock Lock(&CompletedLock);
		CompletedCandidate.Reset();
	}
}
