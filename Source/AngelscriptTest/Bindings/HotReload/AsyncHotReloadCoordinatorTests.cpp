#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptAsyncReloadCoordinator.h"
#include "HAL/Event.h"
#include "HAL/PlatformProcess.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAsyncHotReloadCoordinatorTest,
	"Angelscript.UnitTest.HotReload.Async.CoordinatorHandlesCancellationErrorsAndPIEDeferral",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAsyncHotReloadCoordinatorTest::RunTest(const FString& Parameters)
{
	// Case 1: Rapid saves supersede older revision and commit only the latest revision.
	{
		TArray<uint64> CommittedRevisions;
		FEvent* FirstTaskStarted = FPlatformProcess::GetSynchEventFromPool(true);
		FEvent* ReleaseFirstTask = FPlatformProcess::GetSynchEventFromPool(true);
		ON_SCOPE_EXIT
		{
			FPlatformProcess::ReturnSynchEventToPool(FirstTaskStarted);
			FPlatformProcess::ReturnSynchEventToPool(ReleaseFirstTask);
		};

		FAngelscriptAsyncReloadConfig Config;
		Config.bUseBackgroundTask = true;
		Config.PrepareCandidate = [FirstTaskStarted, ReleaseFirstTask](
			uint64 Revision,
			const TSharedRef<TAtomic<bool>, ESPMode::ThreadSafe>& CancelFlag)
		{
			FAngelscriptAsyncReloadCandidate Candidate;
			Candidate.SourceRevision = Revision;
			if (Revision == 1)
			{
				FirstTaskStarted->Trigger();
				ReleaseFirstTask->Wait(2000);
				if (CancelFlag->Load())
				{
					Candidate.bCancelled = true;
					return Candidate;
				}
			}
			Candidate.bCompileSucceeded = true;
			return Candidate;
		};
		Config.CanCommitAtSafePoint = [](bool) { return true; };
		Config.CommitCandidate = [&CommittedRevisions](const FAngelscriptAsyncReloadCandidate& Candidate)
		{
			CommittedRevisions.Add(Candidate.SourceRevision);
			return EAngelscriptSourceReloadResult::Applied;
		};

		FAngelscriptAsyncReloadCoordinator Coordinator(MoveTemp(Config));
		Coordinator.NotifySourceChanged(1.0, 0.15);
		TestEqual(TEXT("Debouncing before 1.15s"), Coordinator.Tick(1.05), EAngelscriptAsyncReloadTickOutcome::WaitingForDebounce);
		TestEqual(TEXT("Dispatches revision 1 at 1.20s"), Coordinator.Tick(1.20), EAngelscriptAsyncReloadTickOutcome::CompilingInBackground);
		TestTrue(TEXT("Background worker started revision 1"), FirstTaskStarted->Wait(2000));

		// Rapid save arrives while revision 1 is compiling.
		Coordinator.NotifySourceChanged(1.25, 0.15);
		ReleaseFirstTask->Trigger();

		// Wait for revision 1 to finish and get discarded, then revision 2 to compile and commit.
		EAngelscriptAsyncReloadTickOutcome LastOutcome = EAngelscriptAsyncReloadTickOutcome::Idle;
		for (int32 Step = 0; Step < 200; ++Step)
		{
			LastOutcome = Coordinator.Tick(2.0 + Step * 0.01);
			if (LastOutcome == EAngelscriptAsyncReloadTickOutcome::Committed)
			{
				break;
			}
			FPlatformProcess::Sleep(0.005f);
		}
		TestEqual(TEXT("Latest revision eventually committed"), LastOutcome, EAngelscriptAsyncReloadTickOutcome::Committed);
		TestEqual(TEXT("Only one revision committed"), CommittedRevisions.Num(), 1);
		if (CommittedRevisions.Num() == 1)
		{
			TestEqual(TEXT("Committed revision is latest (2)"), CommittedRevisions[0], uint64(2));
		}
	}

	// Case 2: Background compile failure delivers diagnostic with zero GameThread commit.
	{
		int32 CommitCount = 0;
		FString ObservedError;
		FAngelscriptAsyncReloadConfig Config;
		Config.bUseBackgroundTask = false;
		Config.PrepareCandidate = [](uint64 Revision, const TSharedRef<TAtomic<bool>, ESPMode::ThreadSafe>&)
		{
			FAngelscriptAsyncReloadCandidate Candidate;
			Candidate.SourceRevision = Revision;
			Candidate.bCompileSucceeded = false;
			Candidate.Diagnostic = TEXT("Simulated syntax error in background compile");
			return Candidate;
		};
		Config.CommitCandidate = [&CommitCount](const FAngelscriptAsyncReloadCandidate&)
		{
			++CommitCount;
			return EAngelscriptSourceReloadResult::Applied;
		};
		Config.OnOutcome = [&ObservedError](EAngelscriptAsyncReloadTickOutcome Outcome, const FAngelscriptAsyncReloadCandidate& Candidate)
		{
			if (Outcome == EAngelscriptAsyncReloadTickOutcome::CompileFailed)
			{
				ObservedError = Candidate.Diagnostic;
			}
		};

		FAngelscriptAsyncReloadCoordinator Coordinator(MoveTemp(Config));
		Coordinator.NotifySourceChanged(10.0, 0.15);
		TestEqual(TEXT("Compile failure reported directly"), Coordinator.Tick(10.20), EAngelscriptAsyncReloadTickOutcome::CompileFailed);
		TestEqual(TEXT("Zero GameThread commits on compile failure"), CommitCount, 0);
		TestTrue(TEXT("Diagnostic forwarded"), ObservedError.Contains(TEXT("syntax error")));
	}

	// Case 3: Structural candidate compiled during PIE is deferred and committed immediately after PIE without recompiling.
	{
		bool bInPIE = true;
		int32 PrepareCount = 0;
		int32 CommitCount = 0;
		FAngelscriptAsyncReloadConfig Config;
		Config.bUseBackgroundTask = false;
		Config.PrepareCandidate = [&PrepareCount](uint64 Revision, const TSharedRef<TAtomic<bool>, ESPMode::ThreadSafe>&)
		{
			++PrepareCount;
			FAngelscriptAsyncReloadCandidate Candidate;
			Candidate.SourceRevision = Revision;
			Candidate.bCompileSucceeded = true;
			Candidate.bRequiresStructural = true;
			return Candidate;
		};
		Config.CanCommitAtSafePoint = [&bInPIE](bool bRequiresStructural)
		{
			return !(bRequiresStructural && bInPIE);
		};
		Config.CommitCandidate = [&CommitCount](const FAngelscriptAsyncReloadCandidate&)
		{
			++CommitCount;
			return EAngelscriptSourceReloadResult::Applied;
		};

		FAngelscriptAsyncReloadCoordinator Coordinator(MoveTemp(Config));
		Coordinator.NotifySourceChanged(20.0, 0.15);
		TestEqual(TEXT("Structural reload deferred during PIE"), Coordinator.Tick(20.20), EAngelscriptAsyncReloadTickOutcome::DeferredWaitingForSafePoint);
		TestTrue(TEXT("Deferred candidate retained"), Coordinator.HasDeferredCandidate());
		TestEqual(TEXT("No commit while in PIE"), CommitCount, 0);
		TestEqual(TEXT("Prepared once"), PrepareCount, 1);

		bInPIE = false;
		TestEqual(TEXT("Committed immediately after PIE ends"), Coordinator.Tick(20.25), EAngelscriptAsyncReloadTickOutcome::Committed);
		TestEqual(TEXT("Committed once"), CommitCount, 1);
		TestEqual(TEXT("Reused compiled candidate without recompiling"), PrepareCount, 1);
	}

	return !HasAnyErrors();
}
#endif
